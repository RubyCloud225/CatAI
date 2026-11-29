import sys
from pathlib import Path
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
import compare_correctness as c

class Comparison(unittest.TestCase):
    def setUp(self):
        self.p=c.make_plan(1,lambda t,m: '' if m=='A' else 'reviewed' if m=='C' or 'FIFO' in t else '')
        self.r=self.p['runs'][0]
        self.metrics=dict(reasoning_tokens=10,answer_tokens=20,inference_ms=100,cooling_cycles=0)
        self.review=dict.fromkeys(self.r['criteria'],'unknown')
    def test_balanced(self):
        self.assertEqual(len(self.p['runs']),9)
        self.assertEqual([r['mode'] for r in self.p['runs']],list('ABCBCACAB'))
    def test_same_prompt(self):
        for r in self.p['runs']: self.assertTrue(r['prompt'].startswith(c.TASKS[r['task']]))
    def test_missing_memory(self):
        with self.assertRaises(ValueError): c.make_plan(1,lambda t,m:'')
    def test_unknown_not_pass(self):
        x=c.record(self.r,b'int x;',self.metrics,self.review); a=c.summary(self.p,[x])['A']; self.assertEqual(a['review_unknown'],1); self.assertEqual(a['behavior_verified'],0); self.assertIsNone(a['ms_per_verified_solution'])
    def test_review_pass_not_verified(self):
        x=c.record(self.r,b'int x;',self.metrics,dict.fromkeys(self.review,'pass')); a=c.summary(self.p,[x])['A']; self.assertEqual(a['review_pass'],1); self.assertEqual(a['compiler_verified'],0)
    def test_fail_precedes_unknown(self):
        self.review['lock_type']='fail'; x=c.record(self.r,b'x',self.metrics,self.review); self.assertEqual(c.summary(self.p,[x])['A']['review_fail'],1)
    def test_duplicate(self):
        x=c.record(self.r,b'x',self.metrics,self.review)
        with self.assertRaises(ValueError): c.summary(self.p,[x,x])
    def test_forged_verified(self):
        x=c.record(self.r,b'x',self.metrics,self.review); x['behavior']='pass'
        with self.assertRaises(ValueError): c.summary(self.p,[x])
    def test_invalid_inputs(self):
        with self.assertRaises(ValueError): c.record(self.r,b'',self.metrics,self.review)
        with self.assertRaises(ValueError): c.record(self.r,b'x',self.metrics,{})
        with self.assertRaises(ValueError): c.record(self.r,b'x',dict(self.metrics,inference_ms=-1),self.review)

if __name__=='__main__': unittest.main()
