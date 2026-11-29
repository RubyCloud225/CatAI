#!/usr/bin/env python3
"""Matched CatAI coding trials. Records operator source review, never executes candidates."""
import argparse
import hashlib
import json
from pathlib import Path
import os
import strategy_memory as strategy
import interactive_strategy as bridge

TASKS = {
    'fifo': 'Write a C++20 class for a thread-safe FIFO queue with graceful shutdown. Include comments and an example of its usage.',
    'mailbox': 'Write a C++20 blocking message mailbox with send, receive and close operations. Support multiple producer and consumer threads. Ensure pending messages can be received after closure, and that blocked consumers wake safely. Include an example.',
    'buffer': 'Write a C++20 bounded producer-consumer buffer with blocking push and pop, positive fixed capacity, and close. Reject pushes after close, drain pending items, and wake both blocked producers and consumers on close. Include an example.',
}
COMMON = ('lock_type','readiness_predicate','shared_state_lock','drain_after_close','reject_after_close','wake_consumers','termination_result','const_correctness','headers_and_api','thread_lifetime')
MODES = ('A','B','C')
CONFIG = {'model':'same local GGUF for every run','reasoning':'balanced','adaptive_reasoning':'off','strategy':'off (frozen guidance appended manually)','memory':'off','rate':10,'work_seconds':20,'rest_seconds':15,'recovery_seconds':10,'context':8192,'reasoning_tokens':1024,'answer_tokens':4096}

def sha(data): return hashlib.sha256(data).hexdigest()

def guidance(task, mode):
    if mode == 'A': return ''
    if mode == 'B': return strategy.retrieve(strategy.DEFAULT, task) or ''
    return bridge.handle({'op':'strategy-retrieve','original':task})['text']

def make_plan(repeats=1, retrieve=guidance):
    if type(repeats) is not int or not 1 <= repeats <= 10: raise ValueError('repeats must be 1..10')
    runs=[]
    frozen={(t,m):retrieve(p,m) for t,p in TASKS.items() for m in MODES}
    if not all(isinstance(v,str) and len(v.encode())<=1024 for v in frozen.values()): raise ValueError('Invalid guidance')
    if frozen['fifo','B']=='' or any(not frozen[t,'C'] for t in TASKS): raise ValueError('Populate all three verified knowledge stores first')
    for rep in range(repeats):
        for i,(task,prompt) in enumerate(TASKS.items()):
            offset=(rep+i)%3
            for mode in MODES[offset:]+MODES[:offset]:
                advice=frozen[task,mode]
                text=prompt+ ('\n\nReviewed programming guidance (verify independently):\n'+advice if advice else '')
                runs.append({'id':f'{rep+1:02d}-{task}-{mode}','task':task,'mode':mode,'prompt':text,'prompt_sha256':sha(text.encode()),'guidance_bytes':len(advice.encode()),'criteria':list(COMMON)+(['capacity_bound','wake_producers'] if task=='buffer' else [])})
    return {'schema':1,'configuration':CONFIG,'runs':runs}

def record(run, candidate, metrics, review):
    if not candidate or len(candidate)>65536: raise ValueError('Candidate must be 1..65536 bytes')
    if set(metrics)!= {'reasoning_tokens','answer_tokens','inference_ms','cooling_cycles'} or any(type(v) is not int or v<0 for v in metrics.values()) or not metrics['inference_ms']: raise ValueError('Invalid metrics')
    if set(review)!=set(run['criteria']) or any(v not in ('pass','fail','unknown') for v in review.values()): raise ValueError('Every criterion requires pass/fail/unknown')
    return {'id':run['id'],'prompt_sha256':run['prompt_sha256'],'candidate_sha256':sha(candidate),'metrics':metrics,'review':review,'compiler':'not-tested','behavior':'not-tested','review_origin':'operator-source-review'}

def summary(plan, records):
    by_id={r['id']:r for r in plan['runs']}; seen=set(); out={}
    for m in MODES:
        out[m]={'planned':sum(r['mode']==m for r in by_id.values()),'recorded':0,'review_pass':0,'review_fail':0,'review_unknown':0,'compiler_verified':0,'behavior_verified':0,'total_tokens':0,'inference_ms':0,'cooling_cycles':0,'ms_per_verified_solution':None}
    for r in records:
        rid=r['id']; run=by_id[rid]
        if rid in seen or r['prompt_sha256']!=run['prompt_sha256'] or r['compiler']!='not-tested' or r['behavior']!='not-tested' or r['review_origin']!='operator-source-review': raise ValueError('Invalid or duplicate result')
        seen.add(rid)
        if set(r['review'])!=set(run['criteria']) or any(v not in ('pass','fail','unknown') for v in r['review'].values()): raise ValueError('Invalid review')
        a=out[run['mode']]; a['recorded']+=1
        vals=r['review'].values(); a['review_fail' if 'fail' in vals else 'review_unknown' if 'unknown' in vals else 'review_pass']+=1
        x=r['metrics']; a['total_tokens']+=x['reasoning_tokens']+x['answer_tokens']; a['inference_ms']+=x['inference_ms']; a['cooling_cycles']+=x['cooling_cycles']
    return out

def dump(path,obj):
    with path.open('x',encoding='utf-8') as f: json.dump(obj,f,indent=2); f.write('\n')

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--dir',type=Path,default=Path.home()/'.catai'/'comparison-107e'); sub=p.add_subparsers(dest='cmd',required=True)
    a=sub.add_parser('plan'); a.add_argument('--repeats',type=int,default=1)
    sub.add_parser('list'); a=sub.add_parser('prompt'); a.add_argument('id'); a=sub.add_parser('template'); a.add_argument('id'); a=sub.add_parser('record'); a.add_argument('id'); a.add_argument('candidate',type=Path); a.add_argument('assessment',type=Path); sub.add_parser('summary')
    args=p.parse_args(); os.umask(0o077); root=args.dir; planfile=root/'plan.json'
    try:
        if args.cmd=='plan':
            if not all((strategy.load(strategy.DEFAULT), bridge.technical.load(bridge.technical.DEFAULT), bridge.general.load(bridge.general.DEFAULT))): raise ValueError('Populate all three verified knowledge stores first')
            plan=make_plan(args.repeats); root.mkdir(mode=0o700,parents=True,exist_ok=True); dump(planfile,plan); print(f'Created {len(plan["runs"])} trials in {root}'); return 0
        plan=json.loads(planfile.read_text()); runs={r['id']:r for r in plan['runs']}
        if args.cmd=='list':
            for r in runs.values(): print(r['id'],f'guidance={r["guidance_bytes"]} bytes')
        elif args.cmd=='summary': print(json.dumps(summary(plan,[json.loads(f.read_text()) for f in sorted(root.glob('result-*.json'))]),indent=2))
        else:
            r=runs[args.id]
            if args.cmd=='prompt': print(r['prompt'])
            elif args.cmd=='template': print(json.dumps({'metrics':{'reasoning_tokens':0,'answer_tokens':0,'inference_ms':0,'cooling_cycles':0},'review':dict.fromkeys(r['criteria'],'unknown')},indent=2))
            else:
                a=json.loads(args.assessment.read_text()); result=record(r,args.candidate.read_bytes(),a['metrics'],a['review']); dump(root/f'result-{r["id"]}.json',result); print('Recorded source review only; candidate not executed')
        return 0
    except (OSError,ValueError,KeyError,TypeError) as e: print('[CatAI: ERROR]',ascii(str(e))); return 1

if __name__=='__main__': raise SystemExit(main())
