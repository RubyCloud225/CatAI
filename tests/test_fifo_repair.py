import sys
from pathlib import Path
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parent.parent/'scripts'))
import fifo_repair as r
import fifo_benchmark as b

class RepairTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.failure = b.local('behavior-error')
        cls.success = b.local('baseline')
    def ready(self):
        s = r.Repair(); s.record('behavior-error', *self.failure); return s
    def test_feedback(self):
        s = self.ready(); self.assertIn('FAIL FIFO-01', s.prompt()); self.assertIn(r.digest(b.fixture('behavior-error')[0]), s.prompt())
    def test_correction(self):
        s = self.ready(); case = s.propose('queue_.push_back(value);'); s.record(case, *self.success); self.assertTrue(s.complete)
    def test_repeat(self):
        s = self.ready()
        with self.assertRaisesRegex(ValueError, 'Previously failed'): s.propose('queue_.push_front(value);')
    def test_unreviewed_and_budget(self):
        s = self.ready()
        for _ in range(2):
            with self.assertRaisesRegex(ValueError, 'Unreviewed'): s.propose('queue_.emplace_back(value);')
        with self.assertRaises(ValueError): s.propose('queue_.push_back(value);')
    def test_invalid_evidence(self):
        s = r.Repair()
        with self.assertRaises(RuntimeError): s.record('behavior-error', 21, 'FAIL FIFO-01')
        with self.assertRaises(ValueError): s.prompt()
    def test_no_feedback(self):
        with self.assertRaises(ValueError): r.Repair().propose('queue_.push_back(value);')
    def test_multiline(self):
        with self.assertRaises(ValueError): self.ready().propose('queue_.push_back(value);\nextra();')
if __name__ == '__main__': unittest.main()
