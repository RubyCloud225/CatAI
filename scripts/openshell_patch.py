#!/usr/bin/env python3
"""Operator-reviewed JSON replacement in a fresh isolated source snapshot."""
import argparse
import difflib
import hashlib
import json
import re
import sys
from openshell_import import ALLOWED, CAP, remote, runner, transfer

MAX_JSON = 512 * 1024
SNAPSHOT = re.compile(r'/sandbox/catai-import-[0-9a-f]{24}')

def digest(data):
    return hashlib.sha256(data).hexdigest()

def source_bytes(text):
    if not isinstance(text, str):
        raise ValueError('Source must be a string')
    data = text.encode('utf-8')
    if not data or len(data) > CAP or any(c < 32 and c not in (9,10,13) or c == 127 for c in data):
        raise ValueError('Empty, oversized or non-text source denied')
    if any(ord(c) in (0x202a,0x202b,0x202c,0x202d,0x202e,0x2066,0x2067,0x2068,0x2069) for c in text):
        raise ValueError('Bidirectional control characters denied')
    return data

def unique_pairs(pairs):
    result = {}
    for k,v in pairs:
        if k in result: raise ValueError('Duplicate JSON key')
        result[k] = v
    return result

class NoChange(ValueError):
    def __init__(self, old, new):
        super().__init__("No change")
        self.original_sha256 = digest(old)
        self.replacement_sha256 = digest(new)

def parse(raw):
    if len(raw)>MAX_JSON: raise ValueError('Proposal too large')
    p=json.loads(raw.decode('utf-8'),object_pairs_hook=unique_pairs)
    if not isinstance(p,dict) or set(p)!= {'target','original_sha256','original','replacement','explanation'}:
        raise ValueError('Unexpected proposal schema')
    if p['target'] not in ALLOWED: raise ValueError('Target denied')
    if not isinstance(p['original_sha256'],str) or not re.fullmatch('[0-9a-f]{64}',p['original_sha256']): raise ValueError('Invalid SHA256')
    if not isinstance(p['explanation'],str) or len(p['explanation'])>2048: raise ValueError('Invalid explanation')
    old,new=source_bytes(p['original']),source_bytes(p['replacement'])
    if digest(old)!=p['original_sha256']: raise ValueError('Original checksum mismatch')
    if old==new: raise NoChange(old,new)
    return p,old,new

def read_snapshot(path, run):
    if not SNAPSHOT.fullmatch(path): raise ValueError('Invalid snapshot path')
    files={}
    for name in ALLOWED:
        target=path+'/'+name
        # Fixed allowlisted paths only. Refuse links and nonregular files in the guest.
        out=remote(run,'/bin/bash','-c','set -eu; for p in "$1" "$1/include" "$1/include/catai" "$2"; do test ! -L "$p"; done; test -f "$2"; test "$(stat -c %h -- "$2")" = 1; head -c 65537 -- "$2"','catai-read',path,target)
        files[name]=source_bytes(out)
    return files

def validate(p,old,files):
    if files.get(p['target'])!=old: raise ValueError('Stale source: snapshot differs from proposal')

def review(p,old,new):
    print('Target:',p['target'],'| original SHA256:',digest(old),'| replacement SHA256:',digest(new))
    print('Model explanation (unverified):',ascii(p['explanation']))
    diff=difflib.unified_diff(old.decode().splitlines(keepends=True),new.decode().splitlines(keepends=True),fromfile='original/'+p['target'],tofile='candidate/'+p['target'])
    for line in diff: print(ascii(line),end='\n')

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('snapshot'); ap.add_argument('proposal'); ap.add_argument('--apply',action='store_true')
    args=ap.parse_args()
    try:
        with open(args.proposal,'rb') as f: p,old,new=parse(f.read(MAX_JSON+1))
        files=read_snapshot(args.snapshot,runner); validate(p,old,files); review(p,old,new)
        print('[CatAI: SUCCESS] Proposal matches remote source; not compiled or tested')
        if not args.apply: return 0
        if input('Review gateway/policy and diff; type PATCH to create a new candidate snapshot: ')!='PATCH':
            print('Cancelled; no upload performed'); return 1
        # Re-read both files to detect changes since review; transfer exact reviewed bytes.
        if read_snapshot(args.snapshot,runner)!=files: raise ValueError('Snapshot changed after review')
        candidate=dict(files); candidate[p['target']]=new
        dest=transfer(candidate)
        print('[CatAI: SUCCESS] Candidate snapshot created:',dest,'| compilation not performed')
        return 0
    except (OSError,ValueError,RuntimeError,EOFError,UnicodeError) as e:
        print('[CatAI: ERROR]',ascii(str(e))); return 1
    except Exception as e:
        print('[CatAI: ERROR] Operation failed:',ascii(str(e))); return 1

if __name__=='__main__': sys.exit(main())
