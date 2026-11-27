import sys,json,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
import openshell_patch as p
class PatchTests(unittest.TestCase):
    def proposal(self):
        return dict(target=p.ALLOWED[0],original_sha256=p.digest(b'a\n'),original='a\n',replacement='b\n',explanation='test')
    def parse(self,d): return p.parse(json.dumps(d).encode())
    def test_valid(self):
        d,a,b=self.parse(self.proposal()); p.validate(d,a,{d['target']:a}); self.assertEqual(b,b'b\n')
    def test_stale(self):
        d,a,b=self.parse(self.proposal()); self.assertRaises(ValueError,p.validate,d,a,{d['target']:b})
    def test_bad_hash(self):
        d=self.proposal();d['original_sha256']='0'*64;self.assertRaises(ValueError,self.parse,d)
    def test_path(self):
        d=self.proposal();d['target']='../../etc/passwd';self.assertRaises(ValueError,self.parse,d)
    def test_controls(self):
        d=self.proposal();d['replacement']='\x1b[32m';self.assertRaises(ValueError,self.parse,d)
    def test_duplicate(self): self.assertRaises(ValueError,p.parse,b'{"target":1,"target":2}')
    def test_noop(self):
        d=self.proposal();d['replacement']=d['original'];self.assertRaises(ValueError,self.parse,d)
    def test_snapshot_path(self): self.assertRaises(ValueError,p.read_snapshot,'/sandbox/../etc',lambda x: '')
    def test_read(self):
        calls=[]
        def run(args): calls.append(args);return 'a\n'
        self.assertEqual(len(p.read_snapshot('/sandbox/catai-import-'+'a'*24,run)),2); self.assertEqual(len(calls),2)
    def test_oversize(self):
        d=self.proposal();d['replacement']='x'*(p.CAP+1);self.assertRaises(ValueError,self.parse,d)
if __name__=='__main__': unittest.main()
