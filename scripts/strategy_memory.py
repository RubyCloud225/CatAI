#!/usr/bin/env python3
"""Opt-in local strategy memory for the reviewed FIFO benchmark only."""
import argparse
import json
import os
from pathlib import Path
import re
import stat
import tempfile
import sys
import subprocess
import fifo_benchmark as bench
from fifo_repair import Repair

MAX_BYTES = 8192
DEFAULT = Path.home() / '.catai' / 'strategies.json'
ADVICE = (
    'For a C++ concurrent FIFO with graceful close, insert at the back and remove from the front. '
    'Protect queue and closure state with one mutex; wait on closed-or-nonempty. '
    'Drain remaining items after close, reject further enqueue, notify all waiters on close, '
    'and use an optional result rather than an integer sentinel.'
)


def expected_record():
    evidence = {}
    for case in ('behavior-error', 'baseline'):
        source, harness = bench.fixture(case)
        from fifo_repair import digest
        evidence[case] = {'source_sha256': digest(source), 'harness_sha256': digest(harness),
                          'exit_code': 21 if case == 'behavior-error' else 0,
                          'results': [('FAIL ' if case == 'behavior-error' and i == 0 else 'PASS ') + label
                                      for i, label in enumerate(bench.LABELS)]}
    return {'schema': 1, 'strategy': 'cpp-concurrent-fifo-v1', 'evidence': evidence,
            'scope': 'reviewed fixed FIFO fixtures; finite behavioural tests'}


def learn(run):
    """Obtain fresh independent evidence; never accept model-generated claims."""
    state = Repair()
    state.record('behavior-error', *run('behavior-error'))
    failure = state.evidence
    case = state.propose('queue_.push_back(value);')
    state.record(case, *run(case))
    record = expected_record()
    if record['evidence'] != {'behavior-error': failure, 'baseline': state.evidence}:
        raise ValueError('Evidence mismatch')
    return record


def load(path):
    try:
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    except FileNotFoundError:
        return None
    with os.fdopen(fd, 'rb') as f:
        info = os.fstat(f.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_uid != os.getuid() or info.st_mode & 0o077:
            raise ValueError('Memory must be a private regular file owned by this user')
        raw = f.read(MAX_BYTES + 1)
    if len(raw) > MAX_BYTES:
        raise ValueError('Memory size limit exceeded')
    record = json.loads(raw)
    if record != expected_record():
        raise ValueError('Memory schema or pinned evidence mismatch')
    return record


def save(path, record):
    if record != expected_record():
        raise ValueError('Invalid record')
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    info = path.parent.lstat()
    if not stat.S_ISDIR(info.st_mode) or info.st_uid != os.getuid() or info.st_mode & 0o077:
        raise ValueError('Memory directory must be private and owned by this user')
    if load(path) == record:
        return False
    fd, temp = tempfile.mkstemp(prefix='.strategy-', dir=path.parent)
    try:
        with os.fdopen(fd, 'w') as f:
            json.dump(record, f, sort_keys=True, indent=2)
            f.write('\n'); f.flush(); os.fsync(f.fileno())
        os.replace(temp, path)
    finally:
        if os.path.exists(temp): os.unlink(temp)
    return True


def retrieve(path, query):
    if len(query) > 4096:
        raise ValueError('Query too long')
    words = set(re.findall(r'[a-z0-9]+', query.lower()))
    if not ('fifo' in words and ('queue' in words or 'queues' in words) and
            words.intersection({'concurrent', 'thread', 'threads', 'shutdown', 'close', 'closure', 'mutex'})):
        return None
    if load(path) is None:
        return None
    return 'Reviewed strategy (fixed FIFO benchmark only; verify new code independently): ' + ADVICE


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--store', type=Path, default=DEFAULT)
    sub = p.add_subparsers(dest='command', required=True)
    sub.add_parser('learn')
    sub.add_parser('status')
    q = sub.add_parser('retrieve'); q.add_argument('query')
    a = p.parse_args()
    try:
        if a.command == 'learn':
            print('Close CatAI inference; review authenticated gateway and restrictive catai-dev policy.')
            if input('Type LEARN to run both pinned fixtures and persist evidence: ') != 'LEARN': return 1
            record = learn(bench.remote)
            print('Stored verified fixture evidence' if save(a.store, record) else 'Already stored; fresh verification passed')
        elif a.command == 'status':
            r = load(a.store)
            print(json.dumps(r, indent=2) if r else 'No verified strategy stored')
        else:
            print(retrieve(a.store, a.query) or 'No relevant verified strategy')
        return 0
    except (OSError, ValueError, RuntimeError, EOFError, subprocess.SubprocessError) as exc:
        print('[CatAI: ERROR]', ascii(str(exc))); return 1

if __name__ == '__main__': sys.exit(main())
