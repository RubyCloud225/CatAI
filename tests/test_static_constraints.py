import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
from static_constraints import analyze

class StaticConstraints(unittest.TestCase):
    def rules(self,s): return {x['rule'] for x in analyze(s.encode())['findings']}
    def test_lock(self): self.assertIn('SC-001',self.rules('std::lock_guard<std::mutex> lock(m); cv.wait(lock);'))
    def test_good_lock(self): self.assertNotIn('SC-001',self.rules('std::unique_lock<std::mutex> lock(m); cv.wait(lock);'))
    def test_reference(self):
        source = Path(__file__).resolve().parents[1]/'benchmarks/fifo/queue.hpp'
        self.assertEqual(analyze(source.read_bytes())['findings'], [])
    def test_sibling_scope(self):
        self.assertNotIn('SC-001', self.rules('void a(){std::lock_guard lock(m);} void b(){std::unique_lock lock(m); cv.wait(lock);}'))
    def test_inner_shadow(self):
        self.assertNotIn('SC-001', self.rules('std::lock_guard lock(m); {std::unique_lock lock(m); cv.wait(lock);}'))
    def test_scope_restore(self):
        self.assertIn('SC-001', self.rules('std::lock_guard lock(m); {std::unique_lock lock(m);} cv.wait(lock);'))
    def test_nested_scope(self):
        self.assertIn('SC-001', self.rules('std::lock_guard lock(m); {cv.wait(lock);}'))
    def test_brace_init(self):
        self.assertIn('SC-001', self.rules('std::lock_guard lock{m}; cv.wait(lock);'))
    def test_reverse_siblings(self):
        self.assertIn('SC-001', self.rules('void a(){std::unique_lock lock(m);} void b(){std::lock_guard lock(m); cv.wait(lock);}'))
    def test_predicate(self): self.assertIn('SC-002',self.rules('cv.wait(lock, [this]() { return q.empty() && closed; });'))
    def test_good_predicate(self): self.assertNotIn('SC-002',self.rules('cv.wait(lock, [&] { return closed || !q.empty(); });'))
    def test_const(self): self.assertIn('SC-003',self.rules('std::mutex m; bool closed() const { std::lock_guard<std::mutex> lock(m); return c; }'))
    def test_mutable(self): self.assertNotIn('SC-003',self.rules('mutable std::mutex m; bool closed() const { std::lock_guard<std::mutex> lock(m); return c; }'))
    def test_exception(self): self.assertIn('SC-011',self.rules('if(e.what() == "closed") {}'))
    def test_drain(self): self.assertIn('SC-009',self.rules('while (!q.isClosed()) {}'))
    def test_comments(self): self.assertFalse(self.rules('// cv.wait(lock, [&] { return q.empty(); });\n"e.what() == foo";'))
    def test_unsupported(self): self.assertEqual(analyze(b'#define X 1')['status'],'unsupported')
    def test_limits(self):
        for s in (b'',b'x'*65537,b'x\0'):
            with self.assertRaises(ValueError): analyze(s)
    def test_no_pass(self):
        r=analyze(b'int x;'); self.assertEqual(r['compiler'],'not-tested'); self.assertEqual(r['behavior'],'not-tested'); self.assertEqual(r['status'],'review-required')
    def test_line(self): self.assertEqual(analyze(b'\nif(e.what()=="closed") {}')['findings'][0]['line'],2)
if __name__=='__main__': unittest.main()
