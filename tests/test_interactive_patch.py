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
    def benchmark(self):
        self.files = {k:(Path(__file__).resolve().parents[1]/k).read_text() for k in p.ALLOWED}
        self.req.update(op='benchmark-prepare')
        return self.handle()
    def test_benchmark_fixed_fault_and_approval(self):
        r=self.benchmark(); original=self.files[p.ALLOWED[0]]
        model=json.loads(r['model']); expected=original.replace('inline const Comfort* find_comfort',
            'inline constexpr int total_duration(const Comfort& c) { return c.work + c.resst; }\ninline const Comfort* find_comfort',1)
        self.assertEqual(model['replacement'],expected)
        self.assertEqual(r['original'],original); self.assertEqual(len(r['source_token']),64)
        self.assertFalse(self.uploaded)
        self.req.update(op='validate',original=r['original'],model=r['model'],source_token=r['source_token'])
        review=self.handle();self.assertIn('c.resst',review['review']);self.assertFalse(self.uploaded)
        self.req.update(op='apply',token=review['token']);self.assertTrue(self.handle()['candidate'])
        self.assertEqual(self.uploaded[0][p.ALLOWED[0]],expected.encode())
        self.assertEqual(self.uploaded[0][p.ALLOWED[1]],self.files[p.ALLOWED[1]].encode())
        self.assertEqual(self.files[p.ALLOWED[0]],original)
    def test_benchmark_requires_both_pinned_headers(self):
        self.benchmark(); self.files[p.ALLOWED[1]]+='// changed\n'
        with self.assertRaises(p.ProposalRejected): self.handle()
        self.assertFalse(self.uploaded)
    def test_benchmark_rechecks_both_hashes(self):
        r=self.benchmark(); self.files[p.ALLOWED[1]]+='// changed\n'
        self.req.update(op='validate',original=r['original'],model=r['model'],source_token=r['source_token'])
        with self.assertRaises(ValueError): self.handle()
        self.assertFalse(self.uploaded)
    def test_benchmark_actual_compiler(self):
        import shutil, tempfile, subprocess
        compiler=shutil.which('c++')
        if compiler is None: self.skipTest('C++ compiler unavailable')
        r=self.benchmark(); broken=json.loads(r['model'])['replacement']
        with tempfile.TemporaryDirectory() as d:
            root=Path(d)
            for k,v in self.files.items():
                f=root/k; f.parent.mkdir(parents=True,exist_ok=True); f.write_text(v)
            f=root/p.ALLOWED[0]; f.write_text(broken)
            import openshell_compile as c
            check=root/'check.cpp';check.write_text(c.HARNESS+c.BENCHMARK_ASSERTIONS)
            args=[compiler,'-std=c++20','-fsyntax-only','-I',str(root/'include'),str(check)]
            failed=subprocess.run(args,capture_output=True,text=True,timeout=30)
            self.assertNotEqual(failed.returncode,0); self.assertIn('resst',failed.stderr)
            f.write_text(broken.replace('c.resst','c.rest'))
            fixed=subprocess.run(args,capture_output=True,text=True,timeout=30)
            self.assertEqual(fixed.returncode,0,fixed.stderr)
            f.write_text(broken.replace('c.work + c.resst','c.work'))
            wrong=subprocess.run(args,capture_output=True,text=True,timeout=30)
            self.assertNotEqual(wrong.returncode,0); self.assertIn('static assertion',wrong.stderr.lower())
            f.write_text(self.files[p.ALLOWED[0]])
            missing=subprocess.run(args,capture_output=True,text=True,timeout=30)
            self.assertNotEqual(missing.returncode,0); self.assertIn('total_duration',missing.stderr)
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
    def test_no_change_hashes(self):
        self.proposal(); self.req['model']=json.dumps(dict(replacement='original\n',explanation='unchanged'))
        with self.assertRaises(p.ProposalRejected) as e: self.handle()
        self.assertEqual(e.exception.kind,'no-change')
        self.assertEqual(e.exception.original_sha256,p.patch.digest(b'original\n'))
        self.assertEqual(e.exception.original_sha256,e.exception.replacement_sha256)
        self.assertFalse(self.uploaded)
        self.req.update(op='apply')
        with self.assertRaises(p.patch.NoChange): self.handle()
        self.assertFalse(self.uploaded)
    def test_different_aggregate_not_no_change(self):
        self.files[p.ALLOWED[0]]='std::array<Comfort,3> a{{{{"cool",8,15,20}}}};\n'
        self.req.update(op='validate',original=self.files[p.ALLOWED[0]],model=json.dumps(dict(
            replacement='std::array<Comfort,3> a{{"cool",8,15,20}};\n',explanation='different but not necessarily valid C++')))
        result=self.handle()
        self.assertIn(p.patch.digest(self.files[p.ALLOWED[0]].encode()),result['review'])
        self.assertTrue(result['token']); self.assertFalse(self.uploaded)
        expected = '\n'.join(n+' '+p.patch.digest((json.loads(self.req['model'])['replacement'] if n==self.req['target'] else self.files[n]).encode()) for n in p.ALLOWED)
        self.assertEqual(result['candidate_review'],expected)
    def test_prepare_hash(self):
        self.assertEqual(self.handle()['original_sha256'],p.patch.digest(b'original\n'))
    def test_path(self): self.req['target']='../../etc/passwd';self.assertRaises(ValueError,self.handle)
    def test_large(self): self.files[p.ALLOWED[0]]='x'*2049;self.assertRaises(ValueError,self.handle)
if __name__=='__main__':unittest.main()
