import sys
from pathlib import Path
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'scripts'))
import fifo_benchmark as f
class FIFO(unittest.TestCase):
    def test_baseline(self): self.assertTrue(f.verified('baseline',*f.local('baseline')))
    def test_compile_failure(self): self.assertTrue(f.verified('compile-error',*f.local('compile-error')))
    def test_behavior_failure(self): self.assertTrue(f.verified('behavior-error',*f.local('behavior-error')))
    def test_changed_fixture_denied(self):
        with patch.dict(f.PINS,{'queue.hpp':'0'*64}):
            with self.assertRaises(ValueError): f.fixture('baseline')
    def test_missing_evidence(self): self.assertFalse(f.verified('baseline',0,'COMPILED\n'))
    def test_unknown_case(self):
        with self.assertRaises(ValueError): f.fixture('candidate')
if __name__=='__main__': unittest.main()
