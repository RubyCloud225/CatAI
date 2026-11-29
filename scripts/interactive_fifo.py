"""Fixed-fixture bridge; no model text is ever executed."""
import json
import fifo_benchmark as bench
from fifo_repair import Repair, digest


def handle(req, run=bench.remote):
    op = req['op']
    state = Repair()
    if op == 'fifo-start':
        state.record('behavior-error', *run('behavior-error'))
        return {'prompt': state.prompt().replace('Return ONLY the replacement C++ statement for the queue insertion statement in enqueue, on one line, without Markdown.', 'Return ONLY JSON with exactly two string fields: replacement (one C++ insertion statement in enqueue) and explanation. No Markdown.'), 'evidence': json.dumps(state.evidence, sort_keys=True)}
    # Reconstruct only the expected pinned failure evidence, then compare it.
    source, harness = bench.fixture('behavior-error')
    expected = {'source_sha256': digest(source), 'harness_sha256': digest(harness),
                'exit_code': 21, 'results': [('FAIL ' if i == 0 else 'PASS ') + label
                                            for i, label in enumerate(bench.LABELS)]}
    if json.loads(req['original']) != expected:
        raise ValueError('Behavioural evidence mismatch')
    state.evidence = expected
    state.failed.add(digest(source))
    # Native grammar produces replacement/explanation JSON, not executable arguments.
    try:
        from openshell_patch import unique_pairs
        model = json.loads(req['model'], object_pairs_hook=unique_pairs)
        if not isinstance(model, dict) or set(model) != {'replacement', 'explanation'} or not all(isinstance(v, str) for v in model.values()):
            raise ValueError('Invalid proposal schema')
        state.propose(model['replacement'])
    except (ValueError, UnicodeError, RecursionError) as exc:
        return {'status': 'rejected', 'message': str(exc)[:512]}
    if op == 'fifo-review':
        return {'status': 'reviewed', 'message': 'Exact pinned reference matched; execution not yet performed'}
    if op != 'fifo-verify':
        raise ValueError('Unknown FIFO operation')
    state.record('baseline', *run('baseline'))
    return {'status': 'verified', 'evidence': json.dumps(state.evidence, sort_keys=True)}
