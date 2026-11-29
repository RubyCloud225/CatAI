#!/usr/bin/env python3
"""Reviewed C++ concurrency constraints with fixed syntax-only evidence."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import technical_memory as storage

DEFAULT = Path.home() / '.catai' / 'concurrency.json'
PREDICATE = '''constexpr bool ready(bool empty, bool closed) { return !empty || closed; }
static_assert(!ready(true,false), "empty open must wait");
static_assert(ready(false,false), "data available");
static_assert(ready(true,true), "empty closed must wake");
static_assert(ready(false,true), "closed with data must wake");
'''
CONST_MUTEX = '''#include <mutex>
struct State {
    mutable std::mutex mutex;
    bool closed = false;
    bool is_closed() const { std::lock_guard<std::mutex> lock(mutex); return closed; }
};
'''
PROBES = {
    'predicate-good': PREDICATE,
    'predicate-bad': PREDICATE.replace('!empty || closed','empty || closed'),
    'const-good': CONST_MUTEX,
    'const-bad': CONST_MUTEX.replace('mutable std::mutex','std::mutex'),
}
PREDICATE_ADVICE = ('Blocking queue consumer: wait on `closed || !queue.empty()`; after wake, return empty only if drained, '
                    'else remove one item. Bounded producers need a separate capacity predicate. Truth-table verified only.')
CONST_ADVICE = ('Const C++ observers locking a member need a mutable mutex or a non-const method (compile-checked).')


def expected_record():
    return {'schema': 1, 'id': 'cpp20-concurrency-transfer-v1', 'probes': {
        name: {'sha256': hashlib.sha256(source.encode('ascii')).hexdigest(),
               'outcome': 'accepted' if name.endswith('-good') else 'rejected'}
        for name, source in PROBES.items()}}


def compile_probe(name):
    if name not in PROBES:
        raise ValueError('Only fixed reviewed probes permitted')
    with tempfile.TemporaryDirectory(prefix='catai-transfer-') as tmp:
        p = Path(tmp)/'probe.cpp'
        p.write_text(PROBES[name], encoding='ascii')
        r = subprocess.run(['c++','-std=c++20','-fsyntax-only','-pedantic-errors',str(p)],
                           cwd=tmp,capture_output=True,text=True,timeout=30,
                           env={**os.environ,'LC_ALL':'C'})
        return r.returncode, r.stderr


def learn(run=compile_probe):
    for name in PROBES:
        rc, diagnostic = run(name)
        if name.endswith('-good'):
            valid = rc == 0
        elif name == 'predicate-bad':
            valid = rc == 1 and 'empty open must wait' in diagnostic and 'data available' in diagnostic
        else:
            d = diagnostic.lower()
            valid = rc == 1 and 'const' in d and 'mutex' in d and ('qualifier' in d or 'binding' in d or 'bind' in d or 'conversion' in d or 'constructor' in d)
        if not valid:
            raise ValueError('Unexpected compiler outcome: '+name)
    return expected_record()


def load(path):
    return storage.load(path, expected_record())


def save(path, record):
    return storage.save(path, record, expected_record())


def retrieve(path, query):
    if len(query) > 4096:
        raise ValueError('Query too long')
    q = query.lower()
    words = set(re.findall(r'[a-z0-9]+',q))
    if not ('c++' in q or 'std::' in q):
        return None
    queue = bool(words & {'queue','queues','buffer','buffers','mailbox','mailboxes'})
    blocking = bool(words & {'blocking','bounded','concurrent','thread','threads','shutdown','close','closure','producer','consumer'})
    cv = 'condition_variable' in q or 'condition variable' in q
    observer = bool(words & {'const','observer','observers','getter','getters','is_closed'}) and bool(words & {'mutex','locking','lock','thread','concurrent'})
    guidance = []
    if queue and (blocking or cv): guidance.append(PREDICATE_ADVICE)
    if observer or (queue and blocking): guidance.append(CONST_ADVICE)
    if not guidance or load(path) is None: return None
    return '\n'.join(guidance)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--store',type=Path,default=DEFAULT)
    sub = p.add_subparsers(dest='command',required=True)
    sub.add_parser('learn'); sub.add_parser('status')
    r=sub.add_parser('retrieve'); r.add_argument('query')
    a=p.parse_args()
    try:
        if a.command=='learn':
            if input('Type LEARN to compile four fixed syntax-only probes: ')!='LEARN': return 1
            print('Stored verified concurrency constraints' if save(a.store,learn()) else 'Already stored; fresh probes passed')
        elif a.command=='status': print(json.dumps(load(a.store),indent=2))
        else: print(retrieve(a.store,a.query) or 'No relevant verified concurrency constraint')
        return 0
    except (OSError,ValueError,subprocess.SubprocessError,EOFError) as e:
        print('[CatAI: ERROR]',ascii(str(e))); return 1

if __name__=='__main__': raise SystemExit(main())
