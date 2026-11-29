import json
import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'scripts'))
import interactive_strategy as bridge
import strategy_memory as memory
import fifo_benchmark as bench

class StrategyBridge(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(); self.addCleanup(self.temp.cleanup)
        self.path=Path(self.temp.name)/'memory.json'
    def call(self, op, **fields):
        return bridge.handle(dict(op=op, **fields), self.path)['text']
    def pair(self):
        e=memory.expected_record()['evidence']
        return dict(original=json.dumps(e['behavior-error']), model=json.dumps(e['baseline']))
    def test_real_evidence(self):
        e=memory.learn(bench.local)['evidence']
        self.assertEqual(self.call('strategy-retain',original=json.dumps(e['behavior-error']),model=json.dumps(e['baseline'])), 'Stored verified FIFO strategy')
        self.assertIn('optional',self.call('strategy-retrieve',original='Write a thread-safe FIFO queue'))
    def test_empty(self):
        self.assertEqual(self.call('strategy-retrieve',original='Write a thread-safe FIFO queue'),'')
        self.assertFalse(self.path.exists())
    def test_irrelevant(self):
        self.call('strategy-retain',**self.pair())
        self.assertEqual(self.call('strategy-retrieve',original='Explain Hamiltonian evolution'),'')
    def test_tamper(self):
        pair=self.pair();pair['model']='{}'
        with self.assertRaises(ValueError):self.call('strategy-retain',**pair)
        self.assertFalse(self.path.exists())
    def test_duplicate(self):
        self.call('strategy-retain',**self.pair())
        self.assertIn('already',self.call('strategy-retain',**self.pair()))
    def test_unknown(self):
        with self.assertRaises(ValueError):self.call('run-code')
    def test_status(self):
        self.assertIn('No verified',self.call('strategy-status'))
        self.call('strategy-retain',**self.pair())
        self.assertIn('stored',self.call('strategy-status'))
if __name__=='__main__': unittest.main()
