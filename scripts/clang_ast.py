#!/usr/bin/env python3

"""CatAI bounded Clang AST extraction.
P0-010.7F.2.03 — fixed reviewed fixtures only.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import selectors
import signal
import subprocess
import time

from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterator


ROOT = Path(__file__).resolve().parents[1]
SANDBOX = "catai-analysis"

MAX_SOURCE_BYTES = 64 * 1024
MAX_AST_BYTES = 16 * 1024 * 1024
MAX_DIAGNOSTIC_BYTES = 256 * 1024
MAX_NODES = 100_000
MAX_DEPTH = 256
TIMEOUT_SECONDS = 30

FIXTURE = ROOT / "benchmarks/semantic/declarations.cpp"

REVIEWED_SOURCE = b"""namespace catai_semantic {

int add(int a, int b) {
    return a + b;
}

int shadowing(int value) {
    int result = value;

    {
        int value = 42;
        result += value;
    }

    return result;
}

class State {
private:
    int value_ = 0;

public:
    void set(int value) {
        value_ = value;
    }

    int get() const {
        return value_;
    }
};

bool consumer_ready(bool closed, bool empty) {
    return closed || !empty;
}

bool incorrect_consumer_ready(bool closed, bool empty) {
    return closed && empty;
}

}
"""


class ASTError(RuntimeError):
    """AST extraction or validation failure."""


@dataclass(frozen=True)
class ASTResult:
    source_sha256: str
    compiler_returncode: int
    diagnostics: str
    roots: list[dict[str, Any]]
    elapsed_ms: int


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_fixture() -> bytes:
    with FIXTURE.open("rb") as stream:
        source = stream.read(MAX_SOURCE_BYTES + 1)

    if len(source) > MAX_SOURCE_BYTES:
        raise ASTError("Source capacity exceeded")

    if source != REVIEWED_SOURCE:
        raise ASTError("Fixture differs from reviewed source")

    return source


def walk(
    roots: list[dict[str, Any]],
) -> Iterator[dict[str, Any]]:

    stack = [(node, 0) for node in reversed(roots)]
    count = 0

    while stack:
        node, depth = stack.pop()

        if depth > MAX_DEPTH:
            raise ASTError("AST depth exceeded")

        if not isinstance(node, dict):
            raise ASTError("Invalid AST node")

        count += 1

        if count > MAX_NODES:
            raise ASTError("AST node capacity exceeded")

        yield node

        children = node.get("inner", [])

        if not isinstance(children, list):
            raise ASTError("Invalid AST children")

        for child in reversed(children):
            stack.append((child, depth + 1))


def parse_ast(payload: bytes) -> list[dict[str, Any]]:

    if len(payload) > MAX_AST_BYTES:
        raise ASTError("AST output capacity exceeded")

    try:
        text = payload.decode("utf-8", errors="strict")
    except UnicodeError as exc:
        raise ASTError("Invalid AST encoding") from exc

    decoder = json.JSONDecoder()
    roots = []
    position = 0

    while position < len(text):

        while position < len(text) and text[position].isspace():
            position += 1

        if position == len(text):
            break

        try:
            root, position = decoder.raw_decode(text, position)
        except (ValueError, RecursionError) as exc:
            raise ASTError("Invalid AST JSON") from exc

        if not isinstance(root, dict):
            raise ASTError("Invalid AST root")

        if not isinstance(root.get("kind"), str):
            raise ASTError("Missing AST root kind")

        roots.append(root)

        if len(roots) > MAX_NODES:
            raise ASTError("AST root capacity exceeded")

    if not roots:
        raise ASTError("Empty AST output")

    for _ in walk(roots):
        pass

    return roots


def declaration_index(
    roots: list[dict[str, Any]],
) -> dict[str, dict[str, Any]]:

    declarations = {}

    for node in walk(roots):

        kind = node.get("kind", "")
        identity = node.get("id")

        if (
            isinstance(kind, str)
            and kind.endswith("Decl")
            and isinstance(identity, str)
        ):
            declarations[identity] = node

    return declarations


def resolve_reference(
    node: dict[str, Any],
    declarations: dict[str, dict[str, Any]],
) -> dict[str, Any] | None:

    reference = node.get("referencedDecl")

    if not isinstance(reference, dict):
        return None

    identity = reference.get("id")

    if not isinstance(identity, str):
        return None

    return declarations.get(identity)


def qualified_type(node: dict[str, Any]) -> str | None:

    type_info = node.get("type", {})

    if not isinstance(type_info, dict):
        return None

    value = type_info.get("qualType")

    return value if isinstance(value, str) else None


def source_location(
    node: dict[str, Any],
    source: bytes | None = None,
) -> dict[str, Any]:

    location = node.get("loc")

    if not location:
        location = node.get("range", {}).get("begin", {})

    offset = location.get("offset")
    line = location.get("line")
    column = location.get("col")

    if (
        source is not None
        and isinstance(offset, int)
        and 0 <= offset <= len(source)
        and not location.get("includedFrom")
        and location.get("file", "<stdin>") == "<stdin>"
    ):
        line = source.count(b"\n", 0, offset) + 1
        previous_newline = source.rfind(b"\n", 0, offset)
        column = offset - previous_newline

    return {
        "file": location.get("file"),
        "line": line,
        "column": column,
        "offset": offset,
    }


def compiler_command() -> list[str]:

    remote_command = r"""
set -eu

ulimit -c 0
ulimit -t 30
ulimit -v 786432
ulimit -n 128
ulimit -u 64

exec /usr/bin/timeout -k 2s 30s \
    clang++ \
    -std=c++20 \
    -x c++ \
    -fsyntax-only \
    -fno-color-diagnostics \
    -ferror-limit=10 \
    -Xclang -ast-dump=json \
    -Xclang -ast-dump-filter=catai_semantic \
    -
"""

    return [
        "openshell",
        "sandbox",
        "exec",
        "-n",
        SANDBOX,
        "--no-tty",
        "--",
        "/bin/bash",
        "-c",
        remote_command,
    ]


def run_compiler(
    source: bytes,
) -> tuple[int, bytes, bytes, int]:

    if source != REVIEWED_SOURCE:
        raise ASTError("Unreviewed source rejected")

    started = time.monotonic()
    deadline = started + TIMEOUT_SECONDS

    try:
        process = subprocess.Popen(
            compiler_command(),
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            start_new_session=True,
        )
    except OSError as exc:
        raise ASTError(
            f"Compiler transport unavailable: {exc}"
        ) from exc

    output = bytearray()
    diagnostics = bytearray()
    selector = selectors.DefaultSelector()

    try:
        process.stdin.write(source)
        process.stdin.close()

        selector.register(
            process.stdout,
            selectors.EVENT_READ,
            (output, MAX_AST_BYTES),
        )

        selector.register(
            process.stderr,
            selectors.EVENT_READ,
            (diagnostics, MAX_DIAGNOSTIC_BYTES),
        )

        while selector.get_map():

            remaining = deadline - time.monotonic()

            if remaining <= 0:
                raise ASTError("AST extraction timed out")

            events = selector.select(remaining)

            for key, _ in events:

                buffer, limit = key.data
                chunk = os.read(key.fd, 65536)

                if not chunk:
                    selector.unregister(key.fileobj)
                    continue

                if len(buffer) + len(chunk) > limit:
                    raise ASTError(
                        "Compiler output capacity exceeded"
                    )

                buffer.extend(chunk)

        remaining = deadline - time.monotonic()

        if remaining <= 0:
            raise ASTError("Compiler deadline exceeded")

        try:
            returncode = process.wait(timeout=remaining)
        except subprocess.TimeoutExpired as exc:
            raise ASTError("Compiler timed out") from exc

    finally:
        selector.close()

        if process.poll() is None:
            try:
                os.killpg(process.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass

            process.wait()

        for stream in (
            process.stdin,
            process.stdout,
            process.stderr,
        ):
            if stream is not None:
                stream.close()

    elapsed_ms = int(
        (time.monotonic() - started) * 1000
    )

    return (
        returncode,
        bytes(output),
        bytes(diagnostics),
        elapsed_ms,
    )


def extract_fixture() -> ASTResult:

    source = load_fixture()

    returncode, output, diagnostics, elapsed = (
        run_compiler(source)
    )

    diagnostic_text = diagnostics.decode(
        "utf-8",
        errors="replace",
    )

    if returncode != 0:
        raise ASTError(
            f"Clang failed ({returncode}): "
            f"{diagnostic_text[:4096]}"
        )

    roots = parse_ast(output)

    return ASTResult(
        source_sha256=sha256(source),
        compiler_returncode=returncode,
        diagnostics=diagnostic_text,
        roots=roots,
        elapsed_ms=elapsed,
    )


def summarise(result: ASTResult) -> dict[str, Any]:

    nodes = list(walk(result.roots))
    declarations = declaration_index(result.roots)

    references = [
        node for node in nodes
        if node.get("kind") == "DeclRefExpr"
    ]

    resolved = sum(
        resolve_reference(node, declarations) is not None
        for node in references
    )

    functions = [
        {
            "name": node.get("name"),
            "type": qualified_type(node),
            "location": source_location(
                node,
                REVIEWED_SOURCE,
            ),
        }
        for node in nodes
        if node.get("kind") in (
            "FunctionDecl",
            "CXXMethodDecl",
        )
        and not node.get("isImplicit")
    ]

    return {
        "schema": 1,
        "stage": "P0-010.7F.2.03",
        "sandbox": SANDBOX,
        "source_sha256": result.source_sha256,
        "scope": "reviewed-fixed-fixture",
        "compiler": "syntax-pass",
        "behavior": "not-tested",
        "ast_roots": len(result.roots),
        "ast_nodes": len(nodes),
        "declarations": len(declarations),
        "references": len(references),
        "resolved_references": resolved,
        "unresolved_references": len(references) - resolved,
        "functions": functions,
        "diagnostics": result.diagnostics,
        "elapsed_ms": result.elapsed_ms,
        "generated_code_execution": False,
    }


def main() -> int:

    parser = argparse.ArgumentParser(
        description="CatAI fixed-fixture Clang AST engine"
    )

    parser.add_argument(
        "--raw",
        action="store_true",
        help="Display complete parsed AST",
    )

    args = parser.parse_args()

    print("Fixed reviewed fixture only.")
    print("Generated-code execution remains disabled.")

    if input("Type ANALYSE to continue: ").strip() != "ANALYSE":
        print("Analysis cancelled")
        return 1

    try:
        result = extract_fixture()

        report = (
            result.roots
            if args.raw
            else summarise(result)
        )

        print(json.dumps(report, indent=2))
        return 0

    except (ASTError, OSError) as exc:
        print(f"AST analysis unavailable: {exc}")
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
