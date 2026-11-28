#!/usr/bin/env python3
"""Operator-only verification bridge. Runtime remains pinned to reviewed fixtures."""
import json
import re
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import openshell_compile as c
import openshell_regression as r
from openshell_patch import unique_pairs

def handle(req, read=c.read_snapshot, run=c.read_run, execute=c.bounded):
    op, path = req['op'], req['snapshot']
    if op not in ('verify-prepare','compile','benchmark-compile','test','verify') or not isinstance(path,str) or not c.SNAPSHOT.fullmatch(path):
        raise ValueError('Invalid verification request')
    files=read(path,run)
    hashes=[c.digest(files[n]) for n in c.ALLOWED]
    token=c.digest(json.dumps([path,hashes]).encode())
    pinned=tuple(hashes)==r.PINNED
    review='\n'.join(n+' '+h for n,h in zip(c.ALLOWED,hashes))
    if op=='verify-prepare':
        return dict(token=token,review=review,runtime='allowed' if pinned else 'locked')
    if req.get('token')!=token: raise ValueError('Snapshot changed after review')
    if op=='test' and not pinned: raise ValueError('Runtime locked for unpinned source')
    diagnostics=[]
    def result(status):
        if read(path,run)!=files: raise RuntimeError('Original snapshot changed')
        return dict(status=status,diagnostics='\n'.join(diagnostics)[:4096],review=review)
    if op in ('compile','benchmark-compile','verify'):
        code,out=execute(c.command(path,files,benchmark=op=='benchmark-compile')); diagnostics.append(out)
        lines=out.splitlines()
        if code or lines.count('CATAI_COMPILE_STARTED')!=1 or lines.count('CATAI_COMPILE_COMPLETED')!=1:
            if (code==1 and lines.count('CATAI_COMPILE_STARTED')==1 and 'CATAI_COMPILE_COMPLETED' not in lines
                    and lines.count('CATAI_COMPILER_EXIT:1')==1
                    and re.search(r'(?:Comfort\.hpp|Profile\.hpp|check\.cpp):\d+(?::\d+)?: (?:fatal )?error:',out)
                    and not re.search(r'internal compiler error|killed signal|out of memory|cannot allocate memory|no space left|permission denied|resource temporarily unavailable',out,re.I)):
                return result('compile-failed')
            raise RuntimeError('Compilation outcome unverified: '+out[:1000])
        if op in ('compile','benchmark-compile'): return result('compiled')
        if not pinned: return result('compiled-runtime-locked')
    code,out=execute(r.command(path,files,'baseline')); diagnostics.append(out)
    if not r.verified('baseline',code,out): raise RuntimeError('Regression outcome unverified: '+out[:1000])
    return result('tests-passed' if op=='test' else 'verified')

def main():
    try:
        if len(sys.argv)!=2: raise ValueError('Expected request file')
        with open(sys.argv[1],'rb') as f: raw=f.read(131073)
        if len(raw)>131072: raise ValueError('Request too large')
        print(json.dumps(dict(ok=True,**handle(json.loads(raw,object_pairs_hook=unique_pairs))),ensure_ascii=True)); return 0
    except Exception as e:
        print(json.dumps(dict(ok=False,message=str(e)[:1024]),ensure_ascii=True)); return 1
if __name__=='__main__': sys.exit(main())
