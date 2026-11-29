import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'scripts'))
import strategy_memory as m
import fifo_benchmark as bench

class StrategyMemory(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(); self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name)/'memory.json'
    def test_real_fixtures_and_restart(self):
        r = m.learn(bench.local)
        self.assertTrue(m.save(self.path, r))
        self.assertEqual(m.load(self.path), r)
        self.assertIn('optional', m.retrieve(self.path, 'Write a thread-safe FIFO queue'))
    def test_failure(self):
        with self.assertRaises(RuntimeError): m.learn(lambda case: (0, 'COMPILED'))
        self.assertFalse(self.path.exists())
    def test_no_match(self):
        m.save(self.path, m.expected_record())
        self.assertIsNone(m.retrieve(self.path, 'Explain quantum mechanics'))
        self.assertIsNone(m.retrieve(self.path, 'What is a FIFO queue?'))
    def test_empty(self):
        self.assertIsNone(m.retrieve(self.path, 'concurrent FIFO queue'))
    def test_duplicate(self):
        r=m.expected_record(); self.assertTrue(m.save(self.path,r)); self.assertFalse(m.save(self.path,r))
    def test_tamper(self):
        m.save(self.path,m.expected_record()); self.path.write_text('{}')
        with self.assertRaises(ValueError): m.load(self.path)
    def test_symlink(self):
        target=self.path.with_name('target'); target.write_text('{}'); self.path.symlink_to(target)
        with self.assertRaises(OSError): m.load(self.path)
    def test_permissions(self):
        m.save(self.path,m.expected_record()); self.path.chmod(0o644)
        with self.assertRaises(ValueError): m.load(self.path)
    def test_oversize(self):
        m.save(self.path,m.expected_record()); self.path.write_bytes(b'x'*(m.MAX_BYTES+1))
        with self.assertRaises(ValueError): m.load(self.path)

if __name__=='__main__': unittest.main()
