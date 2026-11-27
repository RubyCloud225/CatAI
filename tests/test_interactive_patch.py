import json, sys, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
import interactive_patch as p

class TestBridge(unittest.TestCase):
    def setUp(self):
        self.files = {k:'original\n' for k in p.ALLOWED}
        self.req = dict(op='prepare', snapshot='/sandbox/catai-import-'+'a'*24,target=p.ALLOWED[0])
        self.uploaded=[]
    def run_remote(self,args):
        return next(v for k,v in self.files.items() if args[-1].endswith(k))
    def upload(self,files):
        self.uploaded.append(files)
        return '/sandbox/catai-import-'+'b'*24
    def handle(self): return p.handle(self.req,self.run_remote,self.upload)
    def proposal(self):
        self.req.update(op='validate',original='original\n',model=json.dumps(dict(replacement='changed\n',explanation='test')))
    def test_repair_binding(self):
        import openshell_compile as c
        files = {k:v.encode() for k,v in self.files.items()}
        token = p.patch.digest(json.dumps([self.req['snapshot'],[p.patch.digest(files[n]) for n in c.ALLOWED]]).encode())
        self.req.update(op='repair-prepare',token=token,source_token=token)
        self.assertEqual(self.handle()['original'],'original\n')
        self.proposal(); self.files[p.ALLOWED[1]]='stale\n'
        self.assertRaises(ValueError,self.handle)
        self.req.update(op='repair-prepare');self.assertRaises(ValueError,self.handle)
    def test_prepare(self): self.assertEqual(self.handle()['original'],'original\n')
    def test_roundtrip(self):
        self.proposal();r=self.handle();self.assertIn('changed',r['review']);self.assertFalse(self.uploaded)
        self.req.update(op='apply',token=r['token']);self.assertTrue(self.handle()['candidate']);self.assertEqual(self.uploaded[0][p.ALLOWED[0]],b'changed\n');self.assertEqual(self.uploaded[0][p.ALLOWED[1]],b'original\n')
    def test_stale(self):
        self.proposal();self.files[p.ALLOWED[0]]='changed\n';self.assertRaises(ValueError,self.handle)
    def test_other_file_changed(self):
        self.proposal();r=self.handle();self.files[p.ALLOWED[1]]='changed\n';self.req.update(op='apply',token=r['token']);self.assertRaises(ValueError,self.handle);self.assertFalse(self.uploaded)
    def test_missing_approval(self):
        self.proposal();self.req.update(op='apply');self.assertRaises(ValueError,self.handle);self.assertFalse(self.uploaded)
    def test_duplicate(self):
        self.proposal();self.req['model']='{"replacement":"a","replacement":"b","explanation":"x"}';self.assertRaises(ValueError,self.handle)
    def test_unexpected_field(self):
        self.proposal();self.req['model']='{"replacement":"a","explanation":"x","target":"evil"}';self.assertRaises(ValueError,self.handle)
    def test_malformed_model_is_recoverable(self):
        self.proposal();self.req['model']='{"replacement":"broken" "explanation":"x"}'
        with self.assertRaises(p.ProposalRejected): self.handle()
        self.assertFalse(self.uploaded)
        self.proposal();self.assertTrue(self.handle()['token'])
    def test_apply_malformed_not_recoverable(self):
        self.proposal();self.req.update(op='apply',model='{')
        with self.assertRaises(ValueError) as e: self.handle()
        self.assertNotIsInstance(e.exception,p.ProposalRejected)
        self.assertFalse(self.uploaded)
    def test_bridge_exit_classification(self):
        from unittest.mock import patch as mock
        import tempfile,contextlib,io
        with tempfile.NamedTemporaryFile(mode='w') as f:
            json.dump(self.req,f);f.flush()
            for exc,code in [(p.ProposalRejected('bad JSON'),0),(RuntimeError('gateway disconnected'),1)]:
                with mock.object(sys,'argv',['bridge',f.name]),mock.object(p,'handle',side_effect=exc),contextlib.redirect_stdout(io.StringIO()) as out:
                    self.assertEqual(p.main(),code)
                    self.assertFalse(json.loads(out.getvalue())['ok'])
                    self.assertEqual(json.loads(out.getvalue()).get('kind'),'proposal-rejected' if code==0 else None)
    def test_path(self): self.req['target']='../../etc/passwd';self.assertRaises(ValueError,self.handle)
    def test_large(self): self.files[p.ALLOWED[0]]='x'*2049;self.assertRaises(ValueError,self.handle)
if __name__=='__main__':unittest.main()
