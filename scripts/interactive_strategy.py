"""Local strategy bridge. Never runs a candidate or accepts model advice."""
import json
import strategy_memory as memory
import technical_memory as technical
import generalization_memory as general
from openshell_patch import unique_pairs


def handle(req, path=None):
    constraint_path = technical.DEFAULT if path is None else path.with_name('constraints.json')
    general_path = general.DEFAULT if path is None else path.with_name('concurrency.json')
    path = memory.DEFAULT if path is None else path
    op = req['op']
    if op == 'strategy-status':
        return {'text': '\n'.join((
            'Verified FIFO strategy stored' if memory.load(path) else 'No verified FIFO strategy stored',
            'Verified lock constraint stored' if technical.load(constraint_path) else 'No verified lock constraint stored',
            'Verified concurrency constraints stored' if general.load(general_path) else 'No verified concurrency constraints stored'))}
    if op == 'strategy-retrieve':
        query = req['original']
        # Prefer complete, specific technical guidance; never truncate a rule.
        advice = (technical.retrieve(constraint_path, query),
                  general.retrieve(general_path, query), memory.retrieve(path, query))
        selected = []
        for item in advice:
            if item and len('\n'.join(selected + [item]).encode('utf-8')) <= 1024:
                selected.append(item)
        return {'text': '\n'.join(selected)}
    if op != 'strategy-retain':
        raise ValueError('Unknown strategy operation')
    evidence = {case: json.loads(req[field], object_pairs_hook=unique_pairs)
                for case, field in [('behavior-error', 'original'), ('baseline', 'model')]}
    record = memory.expected_record()
    if evidence != record['evidence']:
        raise ValueError('Verified evidence pair required')
    return {'text': 'Stored verified FIFO strategy' if memory.save(path, record) else 'Verified FIFO strategy already stored'}
