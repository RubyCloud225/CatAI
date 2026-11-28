#!/usr/bin/env python3
"""Operator-only syntax and compile-time checks of the two-header snapshot."""
import argparse
import os
import selectors
import subprocess
import sys
import time
from openshell_import import ALLOWED, SANDBOX
from openshell_patch import read_snapshot, digest, SNAPSHOT

LIMIT = 256 * 1024

def bounded(args, seconds=75):
    binary = next((p for p in ('/opt/homebrew/bin/openshell', '/usr/local/bin/openshell') if os.access(p, os.X_OK)), None)
    if binary is None: raise RuntimeError('OpenShell executable unavailable')
    p = subprocess.Popen([binary, *args], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    data = bytearray(); deadline = time.monotonic() + seconds
    try:
        with selectors.DefaultSelector() as sel:
            sel.register(p.stdout, selectors.EVENT_READ)
            while True:
                remaining = deadline - time.monotonic()
                if remaining <= 0: raise RuntimeError('Local deadline exceeded; remote termination unverified')
                if not sel.select(remaining): raise RuntimeError('Local deadline exceeded; remote termination unverified')
                chunk = os.read(p.stdout.fileno(), 8192)
                if not chunk: break
                data.extend(chunk)
                if len(data) > LIMIT: raise RuntimeError('Output ceiling exceeded; remote termination unverified')
        return p.wait(timeout=max(.1, deadline-time.monotonic())), bytes(data).decode('utf-8', 'replace')
    finally:
        if p.poll() is None: p.kill(); p.wait()
        p.stdout.close()

def read_run(args):
    code, out = bounded(args, 25)
    if code: raise RuntimeError('Snapshot read failed')
    return out

HARNESS = r'''#include "catai/Comfort.hpp"
static_assert(catai::comfort_modes.size() == 3);
static_assert(catai::comfort_modes[0].rate == 8);
static_assert(catai::comfort_modes[1].rate == 10);
static_assert(catai::comfort_modes[2].rate == 15);
static_assert(catai::comfort_modes[1].work == 20 && catai::comfort_modes[1].rest == 15);
void check_interface() {
    catai::Profile p{};
    catai::apply_comfort(p, catai::comfort_modes[1]);
    (void)catai::find_comfort("balanced");
}
'''
SCRIPT = r'''set -eu
umask 077
export PATH=/usr/bin:/bin
unset CPATH CPLUS_INCLUDE_PATH C_INCLUDE_PATH COMPILER_PATH GCC_EXEC_PREFIX LIBRARY_PATH LD_PRELOAD LD_LIBRARY_PATH
# Each limit must succeed or no compilation starts.
ulimit -S -c 0; ulimit -H -c 0
ulimit -S -t 30; ulimit -H -t 30
ulimit -S -v 786432; ulimit -H -v 786432
ulimit -S -u 64; ulimit -H -u 64
ulimit -S -n 128; ulimit -H -n 128
ulimit -S -f 65536; ulimit -H -f 65536
for p in "$1" "$1/include" "$1/include/catai"; do test -d "$p" && test ! -L "$p" || exit 70; done
for f in Comfort.hpp Profile.hpp; do
  p="$1/include/catai/$f"; test -f "$p" && test ! -L "$p" && test "$(stat -c %h -- "$p")" = 1 || exit 70
done
# A private, fresh staging directory; compile only these two reviewed copies.
work=$(mktemp -d /sandbox/catai-compile.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/include/catai"
cp -- "$1/include/catai/Comfort.hpp" "$1/include/catai/Profile.hpp" "$work/include/catai/"
printf '%s  %s\n' "$2" "$work/include/catai/Comfort.hpp" "$3" "$work/include/catai/Profile.hpp" | /usr/bin/sha256sum -c - >/dev/null
compiler=''
for c in /usr/bin/g++ /usr/bin/clang++; do if test -x "$c"; then compiler="$c"; break; fi; done
if test -z "$compiler"; then echo 'CATAI_COMPILER_UNAVAILABLE'; exit 69; fi
printf '%s\n' "$4" > "$work/check.cpp"
cd "$work"
echo 'CATAI_COMPILE_STARTED'
if "$compiler" -std=c++20 -fsyntax-only -Wall -Wextra -pedantic-errors -I "$work/include" "$work/check.cpp"; then
  echo 'CATAI_COMPILE_COMPLETED'
else
  rc=$?
  printf 'CATAI_COMPILER_EXIT:%s\n' "$rc"
  exit "$rc"
fi
'''

# Fixed benchmark assertions, separate from candidate source. No model-supplied harness.
BENCHMARK_ASSERTIONS = r'''static_assert(catai::total_duration(catai::comfort_modes[0]) == 35);
static_assert(catai::total_duration(catai::comfort_modes[1]) == 35);
static_assert(catai::total_duration(catai::comfort_modes[2]) == 50);
static_assert(catai::total_duration(catai::Comfort{"synthetic", 99, 7, 11}) == 18);
'''

def command(path, files, *, benchmark=False):
    if not SNAPSHOT.fullmatch(path) or set(files) != set(ALLOWED): raise ValueError('Invalid snapshot')
    return ['sandbox','exec','-n',SANDBOX,'--timeout','60','--no-tty','--','/bin/bash','-c',SCRIPT,'catai-compile',path,*(digest(files[n]) for n in ALLOWED),HARNESS + (BENCHMARK_ASSERTIONS if benchmark else "")]

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('snapshot'); args=ap.parse_args()
    try:
        files=read_snapshot(args.snapshot,read_run)
        for n in ALLOWED: print(n, digest(files[n]))
        print('Review restrictive sandbox policy and authenticated gateway. Close CatAI inference first. This runs a compiler only, not generated programs.')
        if input('Type COMPILE to approve: ')!='COMPILE': return 1
        if read_snapshot(args.snapshot,read_run)!=files: raise ValueError('Snapshot changed after approval')
        code,out=bounded(command(args.snapshot,files))
        # Escape terminal controls in untrusted diagnostics.
        print('Compiler diagnostics (untrusted):')
        for line in out.split('\n'): print(ascii(line))
        if code or out.splitlines().count('CATAI_COMPILE_COMPLETED')!=1 or out.splitlines().count('CATAI_COMPILE_STARTED')!=1:
            raise RuntimeError('Compilation not verified; inspect diagnostics (compiler may be absent)')
        print('[CatAI: SUCCESS] Syntax and fixed compile-time assertions passed; no runtime tests performed')
        return 0
    except (ValueError,RuntimeError,OSError,subprocess.SubprocessError,EOFError) as e:
        print('[CatAI: ERROR]',ascii(str(e))); return 1
if __name__=='__main__': sys.exit(main())
