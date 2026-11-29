import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
import generalization_memory as g
import technical_memory as t
import strategy_memory as m
import interactive_strategy as b

class Generalization(unittest.TestCase):
    def setUp(self):
        d=tempfile.TemporaryDirectory(); self.addCleanup(d.cleanup)
        self.p=Path(d.name)/'concurrency.json'
    def test_real_probes(self): self.assertEqual(g.learn(),g.expected_record())
    def test_wrong_diagnostic(self):
        with self.assertRaises(ValueError): g.learn(lambda n:(0,'') if n.endswith('-good') else (1,'missing header'))
    def test_arbitrary_probe(self):
        with self.assertRaises(ValueError): g.compile_probe('arbitrary source')
    def test_transfer(self):
        g.save(self.p,g.expected_record())
        for q in ('Write C++20 blocking mailbox','Implement C++ producer consumer bounded buffer','Write C++ concurrent queue'):
            self.assertIn('!queue.empty()',g.retrieve(self.p,q))
        self.assertIn('mutable mutex',g.retrieve(self.p,'Implement C++ const mutex observer'))
    def test_scope(self):
        g.save(self.p,g.expected_record())
        for q in ('Python blocking queue','Explain C++ quantum physics','C++ static array','C++ nonblocking arithmetic'):
            self.assertIsNone(g.retrieve(self.p,q))
    def test_persistence(self):
        self.assertTrue(g.save(self.p,g.expected_record())); self.assertFalse(g.save(self.p,g.expected_record()))
        self.assertEqual(g.load(self.p),g.expected_record())
        self.p.write_text('{}')
        with self.assertRaises(ValueError): g.load(self.p)
    def test_missing(self): self.assertIsNone(g.retrieve(self.p,'C++ blocking queue'))
    def test_bridge(self):
        g.save(self.p,g.expected_record()); t.save(self.p.with_name('constraints.json'),t.expected_record())
        path=self.p.with_name('strategies.json'); m.save(path,m.expected_record())
        for q in ('Write a C++20 thread-safe FIFO queue','Write a C++ blocking mailbox'):
            s=b.handle({'op':'strategy-retrieve','original':q},path)['text']
            self.assertIn('unique_lock',s); self.assertIn('!queue.empty()',s); self.assertLessEqual(len(s.encode()),1024)
            if 'FIFO' in q: self.assertIn('optional',s)
        self.assertIn('Verified concurrency constraints stored',b.handle({'op':'strategy-status'},path)['text'])
    def test_symlink(self):
        self.p.symlink_to(self.p.with_name('missing'))
        with self.assertRaises(OSError): g.load(self.p)
if __name__=='__main__': unittest.main()
