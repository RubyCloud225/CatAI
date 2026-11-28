#!/usr/bin/env python3
"""Run only reviewed synthetic FIFO fixtures, locally or in catai-dev."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile
import sys
from openshell_compile import bounded
from openshell_import import SANDBOX
ROOT = Path(__file__).resolve().parent.parent / 'benchmarks/fifo'
PINS = {'queue.hpp':'21e6f35653ee78a744c810e09346189e1b9a86f558e1ee1433d80dca9d28234b', 'check.cpp':'b6b5b85e45442515ad80037ec4ff6e2b343b6921aa6ed4e345c38516e8161aee'}
CASES = ('baseline','compile-error','behavior-error')
LABELS = ('FIFO-01 order and drain','FIFO-02 reject after close','FIFO-03 negative data','FIFO-04 repeated close','FIFO-05 blocked consumer wake','FIFO-06 concurrent delivery')
def fixture(mode):
    if mode not in CASES: raise ValueError('Unknown fixture')
    files = {n:(ROOT/n).read_bytes() for n in PINS}
    if any(hashlib.sha256(v).hexdigest()!=PINS[n] for n,v in files.items()): raise ValueError('Fixture checksum mismatch; generated source execution locked')
    if mode=='compile-error': files['queue.hpp'] += b'\n#error CATAI_FIFO_FIXED_ERROR\n'
    if mode=='behavior-error': files['queue.hpp'] = files['queue.hpp'].replace(b'queue_.push_back(value)',b'queue_.push_front(value)')
    return tuple(files[n].decode('ascii') for n in PINS)
def verified(mode, rc, out):
    lines=out.splitlines()
    if mode=='compile-error': return rc==20 and 'CATAI_FIFO_FIXED_ERROR' in out and 'COMPILED' not in lines
    expected=['FAIL '+n if mode=='behavior-error' and n==LABELS[0] else 'PASS '+n for n in LABELS]
    return rc==(21 if mode=='behavior-error' else 0) and lines.count('COMPILED')==1 and all(lines.count(n)==1 for n in expected) and not any(n.startswith(('PASS ','FAIL ')) and n not in expected for n in lines)
SCRIPT=r'''set -eu
umask 077
export PATH=/usr/bin:/bin
unset CPATH CPLUS_INCLUDE_PATH C_INCLUDE_PATH COMPILER_PATH GCC_EXEC_PREFIX LIBRARY_PATH LD_PRELOAD LD_LIBRARY_PATH
ulimit -S -c 0; ulimit -H -c 0
ulimit -S -t 30; ulimit -H -t 30
ulimit -S -v 786432; ulimit -H -v 786432
ulimit -S -u 64; ulimit -H -u 64
ulimit -S -n 128; ulimit -H -n 128
ulimit -S -f 65536; ulimit -H -f 65536
work=$(mktemp -d /sandbox/catai-fifo.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
printf '%s' "$1" > queue.hpp
printf '%s' "$2" > check.cpp
printf '%s  queue.hpp\n%s  check.cpp\n' "$3" "$4" | /usr/bin/sha256sum -c - >/dev/null
rc=0
/usr/bin/timeout -k 2s 30s /usr/bin/g++ -std=c++20 -pthread -Wall -Wextra -pedantic-errors check.cpp -o check || rc=$?
if test "$rc" != 0; then exit 20; fi
echo COMPILED
rc=0
/usr/bin/timeout -k 1s 5s ./check || rc=$?
if test "$rc" = 1; then exit 21; fi
exit "$rc"
'''
def remote(mode):
    sources=fixture(mode)
    return bounded(['sandbox','exec','-n',SANDBOX,'--timeout','60','--no-tty','--','/bin/bash','-c',SCRIPT,'fifo',*sources,*(hashlib.sha256(s.encode('ascii')).hexdigest() for s in sources)])
def local(mode):
    sources=fixture(mode)
    with tempfile.TemporaryDirectory(prefix='catai-fifo-') as temp:
        p=Path(temp)
        for n,s in zip(PINS,sources): (p/n).write_text(s,encoding='ascii')
        r=subprocess.run(['c++','-std=c++20','-pthread','-Wall','-Wextra','-pedantic-errors','check.cpp','-o','check'],cwd=p,capture_output=True,text=True,timeout=30)
        if r.returncode: return 20,r.stdout+r.stderr
        r=subprocess.run([str(p/'check')],cwd=p,capture_output=True,text=True,timeout=5)
        return (21 if r.returncode==1 else r.returncode),'COMPILED\n'+r.stdout+r.stderr

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('--case',choices=CASES,default='baseline'); ap.add_argument('--local',action='store_true',help='Offline fixed fixtures only; not sandbox acceptance'); a=ap.parse_args()
    try:
        fixture(a.case)
        print('Fixed reviewed source only:',a.case)
        for n,h in PINS.items(): print(n,h)
        if not a.local:
            print('Close CatAI inference; review authenticated gateway and restrictive catai-dev policy. No model-generated code permitted.')
            if input('Type FIFO to approve: ')!='FIFO': return 1
        rc,out=(local if a.local else remote)(a.case)
        for line in out.splitlines(): print(ascii(line))
        if not verified(a.case,rc,out): raise RuntimeError('Expected fixture outcome not verified')
        print('[CatAI: SUCCESS] Expected fixture outcome verified' + (' (offline only)' if a.local else ''))
        return 0
    except (OSError,ValueError,RuntimeError,subprocess.SubprocessError,EOFError) as e:
        print('[CatAI: ERROR]',ascii(str(e))); return 1
if __name__=='__main__': sys.exit(main())
