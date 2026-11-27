#!/usr/bin/env python3
"""Operator-only regression of pinned non-confidential CatAI fixtures."""
import argparse
import subprocess
import sys
from openshell_compile import bounded, read_run, SCRIPT as COMPILE_SCRIPT
from openshell_patch import read_snapshot, digest, SNAPSHOT
from openshell_import import ALLOWED, SANDBOX

PINNED = ('8ecf7e24197b2660c56fe43fd32f0b0737ef6a1450d63a81c520b13d56d4fc45',
          '98daf8de6e5eaa8797f4883f39dc1df5751353cdfa19e27fd91f80536bba4dad')
MODES = ('baseline', 'compile-error', 'behavior-error', 'timeout')
HARNESS = r'''#include "catai/Comfort.hpp"
#include <iostream>
using namespace catai;
bool check(bool ok, const char* name) {
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
    return ok;
}
int main() {
    bool ok = true;
    constexpr Comfort expected[] = {{"cool",8,15,20},{"balanced",10,20,15},{"performance",15,45,5}};
    bool presets = comfort_modes.size()==3, applied=true, preserved=true, lookup=true;
    for (const auto& e: expected) {
        const auto* c = find_comfort(e.name);
        if (!c) { presets=false; lookup=false; applied=false; continue; }
        presets &= c->name==e.name && c->rate==e.rate && c->work==e.work && c->rest==e.rest;
        Profile p = profiles[5]; p.adaptive_pacing=false; p.detect_stagnation=false;
        p.interval_seconds=99; p.cooling_seconds=98;
        const auto before=p;
        apply_comfort(p,*c);
        applied &= p.interval_seconds==e.work && p.cooling_seconds==e.rest && p.adaptive_pacing;
        preserved &= p.name==before.name && p.model==before.model && p.context==before.context &&
          p.max_tokens==before.max_tokens && p.threads==before.threads && p.batch==before.batch &&
          p.temperature==before.temperature && p.cpu_only==before.cpu_only &&
          p.cooldown_seconds==before.cooldown_seconds && p.gpu_layers==before.gpu_layers &&
          p.reasoning_tokens==before.reasoning_tokens && p.answer_tokens==before.answer_tokens &&
          p.detect_stagnation==before.detect_stagnation;
    }
    ok &= check(presets,"B01 presets");
    ok &= check(applied,"B02 apply");
    ok &= check(lookup && !find_comfort("invalid") && !find_comfort("") && !find_comfort("Cool"),"B03 lookup");
    ok &= check(preserved,"B04 unrelated fields");
    return ok ? 0 : 1;
}
'''
# Reuse the reviewed staging, path, checksum and hard-limit setup. No model source executes.
SCRIPT = COMPILE_SCRIPT[:COMPILE_SCRIPT.index('printf \'%s\\n\' "$4"')]+r'''printf '%s\n' "$4" > "$work/check.cpp"
cd "$work"
# Only pinned sources are accepted; modifications below are fixed test fixtures.
case "$5" in
 baseline) ;;
 compile-error) printf '\n#error CATAI_FIXED_NEGATIVE_FIXTURE\n' >> include/catai/Comfort.hpp ;;
 behavior-error) sed -i 's/p.cooling_seconds=c.rest/p.cooling_seconds=c.work/' include/catai/Comfort.hpp ;;
 timeout) ;;
 *) exit 70 ;;
esac
printf 'LIMITS cpu=%s vm=%s processes=%s fd=%s file=%s\n' "$(ulimit -Ht)" "$(ulimit -Hv)" "$(ulimit -Hu)" "$(ulimit -Hn)" "$(ulimit -Hf)"
if test "$5" = timeout; then
  rc=0; /usr/bin/timeout -k 1s 1s /usr/bin/sleep 10 || rc=$?
  test "$rc" = 124 || exit 71
  echo CATAI_TIMEOUT_OBSERVED; exit 0
fi
echo CATAI_COMPILE_STARTED
rc=0
/usr/bin/timeout -k 2s 30s "$compiler" -std=c++20 -Wall -Wextra -pedantic-errors -I "$work/include" "$work/check.cpp" -o "$work/check" || rc=$?
if test "$rc" != 0; then echo "CATAI_COMPILE_FAILED:$rc"; exit 20; fi
echo CATAI_COMPILE_COMPLETED
rc=0
/usr/bin/timeout -k 1s 5s "$work/check" || rc=$?
echo "CATAI_RUNTIME_EXIT:$rc"
if test "$rc" != 0; then exit 21; fi
'''

def command(path, files, mode):
    if not SNAPSHOT.fullmatch(path) or set(files)!=set(ALLOWED) or mode not in MODES:
        raise ValueError('Invalid fixture request')
    if tuple(digest(files[n]) for n in ALLOWED)!=PINNED:
        raise ValueError('Only the pinned baseline fixture may execute; model candidates remain locked')
    return ['sandbox','exec','-n',SANDBOX,'--timeout','60','--no-tty','--','/bin/bash','-c',SCRIPT,'catai-regression',path,*PINNED,HARNESS,mode]

def verified(mode, code, output):
    lines=output.splitlines()
    def once(s): return lines.count(s)==1
    if not once('LIMITS cpu=30 vm=786432 processes=64 fd=128 file=65536'): return False
    if mode=='timeout': return code==0 and once('CATAI_TIMEOUT_OBSERVED')
    if not once('CATAI_COMPILE_STARTED'): return False
    if mode=='compile-error':
        return code==20 and once('CATAI_COMPILE_FAILED:1') and 'CATAI_FIXED_NEGATIVE_FIXTURE' in output and 'CATAI_COMPILE_COMPLETED' not in lines
    if not once('CATAI_COMPILE_COMPLETED'): return False
    if mode=='behavior-error':
        return code==21 and once('CATAI_RUNTIME_EXIT:1') and once('FAIL B02 apply') and all(once('PASS '+s) for s in ('B01 presets','B03 lookup','B04 unrelated fields'))
    return mode=='baseline' and code==0 and once('CATAI_RUNTIME_EXIT:0') and all(once('PASS '+s) for s in ('B01 presets','B02 apply','B03 lookup','B04 unrelated fields'))

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('snapshot'); ap.add_argument('--case',choices=MODES,default='baseline'); a=ap.parse_args()
    try:
        files=read_snapshot(a.snapshot,read_run); args=command(a.snapshot,files,a.case)
        for n in ALLOWED: print(n,digest(files[n]))
        print('Fixed fixture:',a.case,'| Review catai-dev policy and gateway. Close CatAI inference. Only pinned synthetic test code executes.')
        if input('Type TEST to approve: ')!='TEST': return 1
        if read_snapshot(a.snapshot,read_run)!=files: raise ValueError('Snapshot changed after review')
        code,out=bounded(args)
        for line in out.splitlines(): print(ascii(line))
        if read_snapshot(a.snapshot,read_run)!=files: raise RuntimeError('Original snapshot changed')
        if not verified(a.case,code,out): raise RuntimeError('Expected test outcome not verified')
        print('[CatAI: SUCCESS] Expected fixture outcome verified:',a.case,'| original snapshot unchanged')
        return 0
    except (ValueError,RuntimeError,OSError,subprocess.SubprocessError,EOFError) as e:
        print('[CatAI: ERROR]',ascii(str(e))); return 1
if __name__=='__main__': sys.exit(main())
