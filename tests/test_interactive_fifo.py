import json
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'scripts'))
import interactive_fifo as bridge
import fifo_benchmark as bench

class NativeFIFO(unittest.TestCase):
    def setUp(self):
        self.calls=[]
        def run(case):
            self.calls.append(case)
            return (21 if case=='behavior-error' else 0), 'COMPILED\n'+'\n'.join(('FAIL ' if case=='behavior-error' and i==0 else 'PASS ')+n for i,n in enumerate(bench.LABELS))
        self.run=run
        self.start=bridge.handle({'op':'fifo-start'},run)
    def request(self, op, replacement='queue_.push_back(value);'):
        return dict(op=op,original=self.start['evidence'],model=json.dumps(dict(replacement=replacement,explanation='FIFO')))
    def test_start(self):
        self.assertIn('FAIL FIFO-01', self.start['prompt'])
        self.assertEqual(self.calls,['behavior-error'])
    def test_review_no_execution(self):
        self.assertEqual(bridge.handle(self.request('fifo-review'),self.run)['status'],'reviewed')
        self.assertEqual(self.calls,['behavior-error'])
    def test_verify(self):
        self.assertEqual(bridge.handle(self.request('fifo-verify'),self.run)['status'],'verified')
        self.assertEqual(self.calls,['behavior-error','baseline'])
    def test_rejected(self):
        for bad in ['queue_.push_front(value);','std::abort();','queue_.push_back(value);\nextra']:
            self.assertEqual(bridge.handle(self.request('fifo-verify',bad),self.run)['status'],'rejected')
        self.assertEqual(self.calls,['behavior-error'])
    def test_tampered_evidence(self):
        r=self.request('fifo-verify');r['original']='{}'
        with self.assertRaises(ValueError):bridge.handle(r,self.run)
        self.assertEqual(self.calls,['behavior-error'])
    def test_bad_schema(self):
        r=self.request('fifo-review');r['model']='{"replacement":"x","replacement":"y","explanation":"z"}'
        self.assertEqual(bridge.handle(r,self.run)['status'],'rejected')
    def test_bad_outcome(self):
        with self.assertRaises(RuntimeError):bridge.handle(self.request('fifo-verify'),lambda case:(0,'COMPILED'))

if __name__=='__main__':unittest.main()
