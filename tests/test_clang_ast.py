#!/usr/bin/env python3

import json
import sys
import unittest

from pathlib import Path
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

import clang_ast as ast


def sample_ast():

    return {
        "kind": "FunctionDecl",
        "id": "function-1",
        "name": "example",
        "type": {
            "qualType": "int (int)"
        },
        "inner": [
            {
                "kind": "ParmVarDecl",
                "id": "parameter-1",
                "name": "value",
                "type": {
                    "qualType": "int"
                },
            },
            {
                "kind": "DeclRefExpr",
                "referencedDecl": {
                    "id": "parameter-1",
                    "name": "value",
                },
            },
        ],
    }


class TestClangAST(unittest.TestCase):

    def test_single_root(self):

        payload = json.dumps(sample_ast()).encode()
        roots = ast.parse_ast(payload)

        self.assertEqual(len(roots), 1)
        self.assertEqual(roots[0]["kind"], "FunctionDecl")

    def test_multiple_roots(self):

        root = json.dumps(sample_ast())
        payload = f"{root}\n{root}".encode()

        self.assertEqual(
            len(ast.parse_ast(payload)), 2
        )

    def test_empty_output(self):

        with self.assertRaises(ast.ASTError):
            ast.parse_ast(b"")

    def test_malformed_json(self):

        with self.assertRaises(ast.ASTError):
            ast.parse_ast(b'{"kind":')

    def test_invalid_encoding(self):

        with self.assertRaises(ast.ASTError):
            ast.parse_ast(b"\xff")

    def test_invalid_root(self):

        with self.assertRaises(ast.ASTError):
            ast.parse_ast(b"[]")

    def test_missing_node_kind(self):

        with self.assertRaises(ast.ASTError):
            ast.parse_ast(b"{}")

    def test_output_capacity(self):

        with patch.object(ast, "MAX_AST_BYTES", 10):
            with self.assertRaises(ast.ASTError):
                ast.parse_ast(b"x" * 11)

    def test_walk(self):

        nodes = list(ast.walk([sample_ast()]))
        self.assertEqual(len(nodes), 3)

    def test_depth_limit(self):

        root = {
            "kind": "CompoundStmt",
            "inner": [
                {
                    "kind": "ReturnStmt",
                    "inner": [
                        {"kind": "DeclRefExpr"}
                    ],
                }
            ],
        }

        with patch.object(ast, "MAX_DEPTH", 1):
            with self.assertRaises(ast.ASTError):
                list(ast.walk([root]))

    def test_node_limit(self):

        with patch.object(ast, "MAX_NODES", 2):
            with self.assertRaises(ast.ASTError):
                list(ast.walk([sample_ast()]))

    def test_declaration_index(self):

        declarations = ast.declaration_index(
            [sample_ast()]
        )

        self.assertIn("function-1", declarations)
        self.assertIn("parameter-1", declarations)

    def test_reference_resolution(self):

        root = sample_ast()
        declarations = ast.declaration_index([root])
        reference = root["inner"][1]

        resolved = ast.resolve_reference(
            reference, declarations
        )

        self.assertEqual(resolved["id"], "parameter-1")

    def test_shadowing(self):

        roots = [
            {
                "kind": "VarDecl",
                "id": "outer",
                "name": "lock",
                "type": {
                    "qualType": "std::lock_guard"
                },
            },
            {
                "kind": "VarDecl",
                "id": "inner",
                "name": "lock",
                "type": {
                    "qualType": "std::unique_lock"
                },
            },
        ]

        declarations = ast.declaration_index(roots)

        reference = {
            "kind": "DeclRefExpr",
            "referencedDecl": {
                "id": "inner",
                "name": "lock",
            },
        }

        resolved = ast.resolve_reference(
            reference, declarations
        )

        self.assertEqual(
            ast.qualified_type(resolved),
            "std::unique_lock",
        )

    def test_unresolved_reference(self):

        reference = {
            "referencedDecl": {
                "id": "missing"
            }
        }

        self.assertIsNone(
            ast.resolve_reference(reference, {})
        )

    def test_qualified_type(self):

        self.assertEqual(
            ast.qualified_type(sample_ast()),
            "int (int)",
        )

    def test_source_location(self):

        node = {
            "loc": {
                "file": "<stdin>",
                "offset": 6,
                "line": 2,
                "col": 3,
            }
        }

        location = ast.source_location(node)

        self.assertEqual(location["line"], 2)
        self.assertEqual(location["column"], 3)

    def test_source_location_reconstruction(self):

        node = {
            "range": {
                "begin": {
                    "offset": 6
                }
            }
        }

        location = ast.source_location(
            node, b"abc\nxyz"
        )

        self.assertEqual(location["line"], 2)
        self.assertEqual(location["column"], 3)

    def test_reviewed_fixture(self):

        self.assertEqual(
            ast.load_fixture(),
            ast.REVIEWED_SOURCE,
        )

    def test_unreviewed_source_rejected(self):

        with self.assertRaises(ast.ASTError):
            ast.run_compiler(
                b"int main() { return 0; }"
            )

    def test_compiler_command(self):

        command = ast.compiler_command()

        self.assertIn("catai-analysis", command)
        self.assertIn("-fsyntax-only", command[-1])
        self.assertIn("-ast-dump=json", command[-1])

    def test_unverified_behavior_status(self):

        result = ast.ASTResult(
            source_sha256="test",
            compiler_returncode=0,
            diagnostics="",
            roots=[sample_ast()],
            elapsed_ms=1,
        )

        report = ast.summarise(result)

        self.assertEqual(report["behavior"], "not-tested")

        self.assertFalse(
            report["generated_code_execution"]
        )


if __name__ == "__main__":
    unittest.main()
