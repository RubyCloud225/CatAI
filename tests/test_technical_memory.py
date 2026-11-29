import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'scripts'))
import technical_memory as t
import interactive_strategy as bridge
import strategy_memory as m

class TechnicalMemory(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup)
        self.p = Path(tmp.name)/'constraints.json'
    def test_real_probes(self):
        self.assertEqual(t.learn(), t.expected_record())
    def test_failed_probe(self):
        with self.assertRaises(ValueError): t.learn(lambda s: (0,''))
    def test_wrong_diagnostic(self):
        with self.assertRaises(ValueError): t.learn(lambda s: (0,'') if s==t.POSITIVE else (1,'missing header'))
    def test_no_arbitrary_source(self):
        with self.assertRaises(ValueError): t.compile_probe('int main() {}')
    def test_persistence(self):
        self.assertTrue(t.save(self.p,t.expected_record())); self.assertFalse(t.save(self.p,t.expected_record()))
        self.assertIn('unique_lock',t.retrieve(self.p,'C++ condition variable'))
        self.assertIsNone(t.retrieve(self.p,'Explain quantum mechanics'))
        self.assertIsNone(t.retrieve(self.p,'Python condition variable'))
    def test_tamper(self):
        t.save(self.p,t.expected_record()); self.p.write_text('{}')
        with self.assertRaises(ValueError): t.load(self.p)
    def test_symlink(self):
        self.p.symlink_to(self.p.with_name('missing'))
        with self.assertRaises(OSError): t.load(self.p)
    def test_bridge_combines(self):
        t.save(self.p,t.expected_record()); p=self.p.with_name('strategies.json'); m.save(p,m.expected_record())
        text=bridge.handle({'op':'strategy-retrieve','original':'Write a C++20 thread-safe FIFO queue'},p)['text']
        self.assertIn('unique_lock',text); self.assertIn('optional',text); self.assertLessEqual(len(text),1024)
    def test_bridge_constraint_only(self):
        t.save(self.p,t.expected_record())
        self.assertIn('unique_lock',bridge.handle({'op':'strategy-retrieve','original':'Write C++ condition variable code'},self.p.with_name('strategies.json'))['text'])
if __name__=='__main__': unittest.main()
