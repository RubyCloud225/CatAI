#!/usr/bin/env python3
"""Bounded, text-only advisory checks for C++ blocking queue candidates.
No compiler, subprocess, include resolution, or candidate execution.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

LIMIT = 65536
# Preserve line positions; comments and literals cannot manufacture matches.
TOKEN = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|::|&&|\|\||==|!=|[^\s]', re.ASCII)

def analyze(source):
    if not isinstance(source, bytes) or not 0 < len(source) <= LIMIT:
        raise ValueError('Candidate must be 1..65536 bytes')
    text = source.decode('utf-8', errors='strict')
    if '\0' in text: raise ValueError('NUL in source')
    # Raw strings, macros and line splicing require a real C++ lexer.
    unsupported = bool(re.search(r'\bR"|\\\r?\n|^\s*#\s*(?:define|if|ifdef|ifndef|elif|else|endif)\b|```', text, re.M))
    findings = []
    def result():
        return {'schema':1,'source_sha256':hashlib.sha256(source).hexdigest(),
                'scope':'advisory blocking-queue lexical patterns',
                'status':'unsupported' if unsupported else 'review-required',
                'findings':findings,'compiler':'not-tested','behavior':'not-tested'}
    if unsupported: return result()
    tokens=[]
    for m in TOKEN.finditer(text):
        t=m.group()
        if t.startswith(('//','/*')): continue
        tokens.append(('<literal>' if t.startswith(('"',"'")) else t,m.start()))
    flat=' '.join(t for t,_ in tokens)
    # map matches back to source lines without retaining candidate text in evidence
    offsets=[]; pos=0
    for t, original in tokens:
        offsets.append((pos,original)); pos+=len(t)+1
    import bisect
    starts=[p for p,_ in offsets]
    def add(rule, match, message):
        idx=bisect.bisect_right(starts, match.start())-1
        line=text.count('\n',0,offsets[idx][1])+1
        f={'rule':rule,'line':line,'severity':'warning','message':message}
        if f not in findings: findings.append(f)
    # Only direct, recognizable syntax; no dataflow or alias claims.
    # Track only visible, preceding declarations in active brace scopes.
    # This is a lexical approximation, not a C++ name resolver.
    scopes = [{}]
    events = re.compile(
        r'(?P<decl>\b(?P<kind>lock_guard|unique_lock|scoped_lock) '
        r'(?:< std :: mutex > )?(?P<name>\w+) (?=[({]))'
        r'|(?P<wait>\bwait \( (?P<arg>\w+) (?:,|\)))'
        r'|(?P<open>\{)|(?P<close>\})')
    for m in events.finditer(flat):
        if m.group('decl'):
            scopes[-1][m.group('name')] = m.group('kind')
        elif m.group('open'):
            scopes.append({})
        elif m.group('close'):
            if len(scopes) > 1:
                scopes.pop()
        elif m.group('wait'):
            name = m.group('arg')
            kind = next((scope[name] for scope in reversed(scopes)
                         if name in scope), None)
            if kind == 'lock_guard':
                add('SC-001',m,'Possible lock_guard passed to wait; inspect scope and require unique_lock for std::condition_variable.')
    for m in re.finditer(r'\bwait \( [^;{}]{0,180} \{ return ([^;{}]{1,240}) ;',flat):
        expr=m.group(1)
        if re.search(r'(?<![\w!])\b\w+ \. empty \( \)',expr) and not re.search(r'! \w+ \. empty \( \)',expr):
            add('SC-002',m,'Positive empty() in wait predicate: for a blocking consumer verify closed || !queue.empty(); producer predicates may differ.')
    for m in re.finditer(r'\b(?:bool|int|auto) \w+ \( \) const \{ (?:std :: )?(?:unique_lock|lock_guard) (?:< std :: mutex > )?\w+ \( (\w+) \)',flat):
        name=m.group(1)
        if re.search(r'(?<!mutable )\bstd :: mutex '+re.escape(name)+r' ;',flat):
            add('SC-003',m,'Const observer appears to lock a non-mutable mutex; inspect declaration and scope.')
    for m in re.finditer(r'\bwhat \( \) (?:==|!=) <literal>',flat):
        add('SC-011',m,'Exception what() compared to a literal: pointer comparison, not string contents.')
    for m in re.finditer(r'\b(?:while|if) \( ! \w+ \. (?:isClosed|is_closed) \( \) \)',flat):
        add('SC-009',m,'Closure-only loop guard may abandon queued data; inspect draining contract.')
    return result()

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('candidate',type=Path); a=p.parse_args()
    try:
        with a.candidate.open('rb') as f: data=f.read(LIMIT+1)
        print(json.dumps(analyze(data),indent=2)); return 0
    except (OSError,ValueError) as e:
        p.exit(2,f'Analysis unavailable: {e}\n')
if __name__=='__main__': raise SystemExit(main())
