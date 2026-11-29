#!/usr/bin/env python3
"""Reviewed C++20 constraints, promoted only after fixed compiler probes."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import tempfile

DEFAULT = Path.home() / '.catai' / 'constraints.json'
MAX_BYTES = 8192
PREFIX = '#include <mutex>\n#include <condition_variable>\nvoid probe(std::mutex& m, std::condition_variable& cv, bool& ready) {\n'
POSITIVE = PREFIX + 'std::unique_lock<std::mutex> lock(m);\ncv.wait(lock, [&]{ return ready; });\n}\n'
NEGATIVE = PREFIX + 'std::lock_guard<std::mutex> lock(m);\ncv.wait(lock, [&]{ return ready; });\n}\n'
ADVICE = ('C++20 technical constraint: std::condition_variable::wait requires '
          'std::unique_lock<std::mutex>, not std::lock_guard. Use the predicate '
          'over mutex-protected state; include <mutex> and <condition_variable>. '
          'Fixed compile probes verified the lock-type requirement, not runtime correctness.')


def expected_record():
    return {'schema': 1, 'id': 'cpp20-condition-variable-wait-lock',
            'positive_sha256': hashlib.sha256(POSITIVE.encode()).hexdigest(),
            'negative_sha256': hashlib.sha256(NEGATIVE.encode()).hexdigest(),
            'positive': 'accepted', 'negative': 'rejected-lock-type'}


def compile_probe(source):
    if source not in (POSITIVE, NEGATIVE):
        raise ValueError('Only fixed reviewed probes permitted')
    with tempfile.TemporaryDirectory(prefix='catai-constraint-') as tmp:
        p = Path(tmp) / 'probe.cpp'
        p.write_text(source, encoding='ascii')
        r = subprocess.run(['c++', '-std=c++20', '-fsyntax-only', '-pedantic-errors', str(p)],
                           cwd=tmp, capture_output=True, text=True, timeout=30,
                           env={**os.environ, 'LC_ALL': 'C'})
        return r.returncode, r.stderr


def learn(run=compile_probe):
    good, _ = run(POSITIVE)
    bad, diagnostic = run(NEGATIVE)
    if good != 0 or bad != 1 or not all(x in diagnostic for x in ('wait', 'lock_guard', 'unique_lock')):
        raise ValueError('Expected positive and negative compiler outcomes not established')
    return expected_record()


def load(path, expected=None):
    expected = expected_record() if expected is None else expected
    try:
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    except FileNotFoundError:
        return None
    with os.fdopen(fd, 'rb') as f:
        info = os.fstat(f.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_uid != os.getuid() or info.st_mode & 0o077:
            raise ValueError('Constraint store must be private and regular')
        raw = f.read(MAX_BYTES + 1)
    if len(raw) > MAX_BYTES:
        raise ValueError('Constraint store too large')
    record = json.loads(raw)
    if record != expected:
        raise ValueError('Constraint evidence mismatch')
    return record


def save(path, record, expected=None):
    expected = expected_record() if expected is None else expected
    if record != expected:
        raise ValueError('Invalid constraint evidence')
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    info = path.parent.lstat()
    if not stat.S_ISDIR(info.st_mode) or info.st_uid != os.getuid() or info.st_mode & 0o077:
        raise ValueError('Constraint directory must be private')
    if load(path, expected) == record:
        return False
    fd, temp = tempfile.mkstemp(prefix='.constraint-', dir=path.parent)
    try:
        with os.fdopen(fd, 'w') as f:
            json.dump(record, f, sort_keys=True, indent=2)
            f.write('\n'); f.flush(); os.fsync(f.fileno())
        os.replace(temp, path)
    finally:
        if os.path.exists(temp): os.unlink(temp)
    return True


def retrieve(path, query):
    if len(query) > 4096: raise ValueError('Query too long')
    q = query.lower()
    words = set(re.findall(r'[a-z0-9]+', q))
    relevant = ('condition_variable' in q or 'condition variable' in q or
                (bool(words & {'queue','queues','buffer','buffers','mailbox','mailboxes'}) and bool(words & {'thread','threads','concurrent','shutdown','blocking','bounded','producer','consumer'})))
    if not relevant or not ('c++' in q or 'std::' in q): return None
    return ADVICE if load(path) else None


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--store', type=Path, default=DEFAULT)
    sub = p.add_subparsers(dest='command', required=True)
    sub.add_parser('learn'); sub.add_parser('status')
    r = sub.add_parser('retrieve'); r.add_argument('query')
    a = p.parse_args()
    try:
        if a.command == 'learn':
            if input('Type LEARN to compile two fixed local syntax-only probes: ') != 'LEARN': return 1
            record = learn()
            print('Stored verified technical constraint' if save(a.store, record) else 'Already stored; fresh probes passed')
        elif a.command == 'status': print(json.dumps(load(a.store), indent=2))
        else: print(retrieve(a.store, a.query) or 'No relevant verified technical constraint')
        return 0
    except (OSError, ValueError, subprocess.SubprocessError, EOFError) as e:
        print('[CatAI: ERROR]', ascii(str(e))); return 1

if __name__ == '__main__': raise SystemExit(main())
