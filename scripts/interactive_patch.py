#!/usr/bin/env python3
"""Fixed operator-only bridge. Model text is data, never executable arguments."""
import contextlib
import io
import json
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import openshell_patch as patch
from openshell_import import ALLOWED, runner, transfer

MAX_REQUEST = 128 * 1024
MAX_MODEL = 16 * 1024
MAX_SOURCE = 2048  # deliberately small for the current local context budget


class ProposalRejected(ValueError):
    """Untrusted model output rejected before any candidate transfer."""
    def __init__(self, message, *, kind="proposal-rejected", original_sha256="", replacement_sha256=""):
        super().__init__(message)
        self.kind = kind
        self.original_sha256 = original_sha256
        self.replacement_sha256 = replacement_sha256


def fingerprint(snapshot, files, proposal):
    return patch.digest(json.dumps([snapshot, sorted((k, patch.digest(v)) for k, v in files.items()), proposal],
                                   sort_keys=True, ensure_ascii=True).encode())


def handle(req, run=runner, upload=transfer):
    if req.get('op') in ('strategy-retrieve','strategy-retain','strategy-status'):
        from interactive_strategy import handle as strategy_handle
        return strategy_handle(req)
    if req.get('op') in ('fifo-start','fifo-review','fifo-verify'):
        from interactive_fifo import handle as fifo_handle
        return fifo_handle(req)
    if req.get('op') in ('verify-prepare','compile','benchmark-compile','test','verify'):
        from interactive_verify import handle as verify_handle
        return verify_handle(req)
    op = req['op']; snapshot = req['snapshot']; target = req['target']
    if target not in ALLOWED or not isinstance(snapshot, str) or not patch.SNAPSHOT.fullmatch(snapshot):
        raise ValueError('Invalid snapshot or target')
    if op not in ('prepare', 'repair-prepare', 'benchmark-prepare', 'validate', 'apply'):
        raise ValueError('Unknown operation')
    files = patch.read_snapshot(snapshot, run)
    original = files[target]
    if len(original) > MAX_SOURCE:
        raise ValueError('Source exceeds interactive proposal limit of 2048 bytes')
    if op == 'repair-prepare' or req.get('source_token'):
        # Match the exact verification snapshot, including the other source file.
        from openshell_compile import ALLOWED as ordered
        token = patch.digest(json.dumps([snapshot, [patch.digest(files[n]) for n in ordered]]).encode())
        if (req.get('token') if op == 'repair-prepare' else req.get('source_token')) != token:
            raise ValueError('Failed snapshot changed; re-verification required')
    if op == 'benchmark-prepare':
        # Fixed synthetic fixture only: no arbitrary mutation or upload here.
        from openshell_regression import PINNED
        from openshell_compile import ALLOWED as ordered
        hashes = [patch.digest(files[n]) for n in ordered]
        if target != 'include/catai/Comfort.hpp' or tuple(hashes) != PINNED:
            raise ProposalRejected('Benchmark requires both original pinned headers')
        source = original.decode()
        anchor = 'inline const Comfort* find_comfort'
        if source.count(anchor) != 1:
            raise ValueError('Unexpected pinned fixture layout')
        defect = ('inline constexpr int total_duration(const Comfort& c) '
                  '{ return c.work + c.resst; }\n')
        replacement = source.replace(anchor, defect + anchor, 1)
        token = patch.digest(json.dumps([snapshot, hashes]).encode())
        return {'original': source, 'original_sha256': patch.digest(original),
                'source_token': token,
                'model': json.dumps({'replacement': replacement,
                                     'explanation': 'Fixed benchmark fixture: intentional misspelled member; not model output.'}),
                'message': 'Fixed compile-error fixture prepared; no upload performed'}
    if op in ('prepare', 'repair-prepare'):
        return {'original': original.decode(), 'original_sha256': patch.digest(original), 'message': 'Exact sandbox source retrieved; not an amendment'}
    if not isinstance(req['original'], str) or req['original'].encode() != original:
        raise ValueError('Stale source: prepare a fresh proposal')
    try:
        raw = req['model']
        if not isinstance(raw, str) or len(raw.encode()) > MAX_MODEL:
            raise ValueError('Model proposal exceeds limit')
        model = json.loads(raw, object_pairs_hook=patch.unique_pairs)
        if not isinstance(model, dict) or set(model) != {'replacement', 'explanation'}:
            raise ValueError('Model must return exactly replacement and explanation as JSON')
        proposal = dict(target=target, original_sha256=patch.digest(original), original=original.decode(), **model)
        p, old, new = patch.parse(json.dumps(proposal).encode())
    except patch.NoChange as exc:
        if op != 'validate':
            raise
        raise ProposalRejected(str(exc), kind='no-change', original_sha256=exc.original_sha256,
                               replacement_sha256=exc.replacement_sha256) from exc
    except (ValueError, UnicodeError, RecursionError) as exc:
        if op != "validate":
            raise
        raise ProposalRejected(str(exc)) from exc
    patch.validate(p, old, files)
    token = fingerprint(snapshot, files, p)
    if op == 'validate':
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf): patch.review(p, old, new)
        candidate_review = '\n'.join(n + ' ' + patch.digest(new if n == target else files[n]) for n in ALLOWED)
        return {'review': buf.getvalue(), 'candidate_review': candidate_review, 'token': token, 'message': 'Schema and source verified; not compiled or tested'}
    if req.get('token') != token:
        raise ValueError('Reviewed snapshot or proposal changed; validate again')
    if patch.read_snapshot(snapshot, run) != files:
        raise ValueError('Snapshot changed during apply')
    candidate = dict(files); candidate[target] = new
    log = io.StringIO()
    try:
        with contextlib.redirect_stdout(log):
            dest = upload(candidate)
    except Exception as exc:
        raise RuntimeError("Candidate transfer failed; remote cleanup unverified. " + log.getvalue()[-500:]) from exc
    if not isinstance(dest, str) or not patch.SNAPSHOT.fullmatch(dest):
        raise ValueError('Unexpected candidate destination')
    return {'message': 'Candidate uploaded and checksum-verified; not compiled or tested', 'candidate': dest}


def main():
    try:
        if len(sys.argv) != 2: raise ValueError('Expected one private request file')
        with open(sys.argv[1], 'rb') as f: raw = f.read(MAX_REQUEST+1)
        if len(raw) > MAX_REQUEST: raise ValueError('Request too large')
        req = json.loads(raw, object_pairs_hook=patch.unique_pairs)
        result = handle(req)
        print(json.dumps({'ok': True, **result}, ensure_ascii=True))
        return 0
    except ProposalRejected as e:
        print(json.dumps({"ok": False, "message": str(e)[:1024], "kind": e.kind, "original_sha256": e.original_sha256, "replacement_sha256": e.replacement_sha256}, ensure_ascii=True))
        return 0
    except Exception as e:
        print(json.dumps({'ok': False, 'message': str(e)[:1024]}, ensure_ascii=True))
        return 1

if __name__ == '__main__': sys.exit(main())
