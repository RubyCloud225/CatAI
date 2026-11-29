#!/usr/bin/env python3
"""Operator-mediated behavioural feedback for pinned FIFO fixtures only."""
import argparse
import hashlib
import json
import sys
import subprocess
from dataclasses import dataclass, field
import fifo_benchmark as bench

MAX_ATTEMPTS = 2

def digest(text):
    return hashlib.sha256(text.encode('ascii')).hexdigest()

@dataclass
class Repair:
    attempts: int = 0
    failed: set = field(default_factory=set)
    evidence: dict = field(default_factory=dict)
    complete: bool = False

    def record(self, case, rc, output):
        if self.complete or case not in ('baseline', 'behavior-error'):
            raise ValueError('Unexpected repair state')
        if not bench.verified(case, rc, output):
            raise RuntimeError('Unverified execution outcome; stop repair')
        source, harness = bench.fixture(case)
        self.evidence = {'source_sha256': digest(source), 'harness_sha256': digest(harness),
                         'exit_code': rc, 'results': [line for line in output.splitlines()
                         if line.startswith(('PASS ', 'FAIL '))]}
        if case == 'behavior-error':
            self.failed.add(digest(source))
        else:
            self.complete = True

    def prompt(self):
        if not self.evidence or self.complete or self.attempts >= MAX_ATTEMPTS:
            raise ValueError('No eligible repair')
        source, _ = bench.fixture('behavior-error')
        return ('Correct this C++20 FIFO queue using the independent test evidence. '
                'Preserve the interface and all other code. FIFO means insertion order is preserved, '
                'including draining after closure. Return ONLY the replacement C++ statement for '
                'the queue insertion statement in enqueue, on one line, without Markdown.\n'
                + json.dumps(self.evidence, sort_keys=True) + '\n' + source)

    def propose(self, statement):
        if not self.evidence or self.complete or self.attempts >= MAX_ATTEMPTS:
            raise ValueError('No eligible repair')
        self.attempts += 1
        source, _ = bench.fixture('behavior-error')
        original = 'queue_.push_front(value);'
        if len(statement) > 128 or not statement.isascii() or '\n' in statement or '\r' in statement:
            raise ValueError('Invalid replacement statement')
        if source.count(original) != 1:
            raise RuntimeError('Fixture anchor mismatch')
        candidate = source.replace(original, statement.strip(), 1)
        if digest(candidate) in self.failed:
            raise ValueError('Previously failed source rejected')
        # Never compile or execute candidate text. Only select the pinned fixture
        # if the entire proposed source is byte-identical to it.
        reference, _ = bench.fixture('baseline')
        if candidate != reference:
            raise ValueError('Unreviewed candidate; runtime execution locked')
        return 'baseline'

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--local', action='store_true', help='Fixed fixtures only; not sandbox acceptance')
    args = parser.parse_args()
    run = bench.local if args.local else bench.remote
    state = Repair()
    try:
        if not args.local:
            print('Close CatAI inference and review authenticated gateway and catai-dev policy.')
        if input('Type FIFO to approve fixed failing fixture: ') != 'FIFO': return 1
        state.record('behavior-error', *run('behavior-error'))
        while state.attempts < MAX_ATTEMPTS:
            print('\n--- COPY PROMPT INTO CatAI (separate terminal) ---\n' + state.prompt())
            print('--- END PROMPT ---')
            print('Close inference before continuing. Attempt', state.attempts+1, '/', MAX_ATTEMPTS)
            try:
                case = state.propose(input('Paste model replacement statement: '))
            except ValueError as exc:
                print('[REJECTED]', str(exc)); continue
            if input('Type VERIFY to execute pinned reference only: ') != 'VERIFY': return 1
            state.record(case, *run(case))
            print(json.dumps(state.evidence, indent=2))
            print('[CatAI: SUCCESS] Pinned behavioural correction verified; attempts:', state.attempts)
            return 0
        print('[CatAI: ERROR] Correction budget exhausted'); return 1
    except (ValueError, RuntimeError, OSError, EOFError, subprocess.SubprocessError) as exc:
        print('[CatAI: ERROR]', ascii(str(exc))); return 1

if __name__ == '__main__': sys.exit(main())
