import pathlib,sys,tempfile,subprocess,unittest,shutil
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
import openshell_regression as r
class RegressionTests(unittest.TestCase):
    def setUp(self):
        self.files={n:(ROOT/n).read_bytes() for n in r.ALLOWED}; self.path='/sandbox/catai-import-'+'a'*24
    def test_route(self): self.assertEqual(r.command(self.path,self.files,'baseline')[3],'catai-dev')
    def test_unpinned(self):
        self.files[r.ALLOWED[0]]+=b'\n'
        with self.assertRaises(ValueError): r.command(self.path,self.files,'baseline')
    def test_path(self):
        with self.assertRaises(ValueError): r.command('/etc',self.files,'baseline')
    def test_mode(self):
        with self.assertRaises(ValueError): r.command(self.path,self.files,'other')
    def test_shell(self): subprocess.run(['bash','-n'],input=r.SCRIPT.encode(),check=True)
    def test_false_success(self): self.assertFalse(r.verified('baseline',0,'CATAI_COMPILE_COMPLETED\n'))
    @unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('g++'), 'Linux guest fixture requires Linux resource limits and utilities')
    def test_fixtures(self):
        # Execute only the pinned known fixture locally for offline testing, never model code.
        for mode in r.MODES:
            with self.subTest(mode=mode), tempfile.TemporaryDirectory() as d:
                p=pathlib.Path(d); (p/'include/catai').mkdir(parents=True)
                for n,b in self.files.items(): (p/n).write_bytes(b)
                # Test identical guest script using private temporary directory in place of /sandbox.
                script=r.SCRIPT.replace('/sandbox/catai-compile.XXXXXXXX',str(p/'catai-compile.XXXXXXXX'))
                res=subprocess.run(['bash','-c',script,'fixture',d,*r.PINNED,r.HARNESS,mode],capture_output=True,text=True,timeout=45)
                self.assertTrue(r.verified(mode,res.returncode,res.stdout+res.stderr),res.stdout+res.stderr)
                self.assertEqual({n:(p/n).read_bytes() for n in r.ALLOWED},self.files)
    @unittest.skipUnless(sys.platform == 'darwin' and shutil.which('clang++'), 'macOS native fixture requires clang++')
    def test_native_macos_fixtures(self):
        # Native smoke tests only: never substitute for guest resource acceptance.
        for mode in r.MODES:
            with self.subTest(mode=mode), tempfile.TemporaryDirectory() as d:
                p=pathlib.Path(d); (p/'include/catai').mkdir(parents=True)
                for n,b in self.files.items(): (p/n).write_bytes(b)
                self.assertEqual(tuple(r.digest(self.files[n]) for n in r.ALLOWED),r.PINNED)
                if mode=='timeout':
                    with self.assertRaises(subprocess.TimeoutExpired):
                        subprocess.run(['/bin/sleep','10'],timeout=1,check=True)
                    continue
                header=p/r.ALLOWED[0]
                if mode=='compile-error':
                    header.write_bytes(header.read_bytes()+b'\n#error CATAI_FIXED_NEGATIVE_FIXTURE\n')
                elif mode=='behavior-error':
                    original=header.read_bytes()
                    changed=original.replace(b'p.cooling_seconds=c.rest',b'p.cooling_seconds=c.work')
                    self.assertNotEqual(original,changed); header.write_bytes(changed)
                (p/'check.cpp').write_text(r.HARNESS)
                res=subprocess.run([shutil.which('clang++'),'-std=c++20','-Wall','-Wextra','-pedantic-errors','-I',str(p/'include'),str(p/'check.cpp'),'-o',str(p/'check')],capture_output=True,text=True,timeout=30)
                if mode=='compile-error':
                    self.assertNotEqual(res.returncode,0); self.assertIn('CATAI_FIXED_NEGATIVE_FIXTURE',res.stderr); continue
                self.assertEqual(res.returncode,0,res.stderr)
                run=subprocess.run([str(p/'check')],capture_output=True,text=True,timeout=5)
                self.assertEqual(run.returncode,1 if mode=='behavior-error' else 0,run.stdout+run.stderr)
                self.assertEqual(run.stdout.splitlines(),['PASS B01 presets',('FAIL' if mode=='behavior-error' else 'PASS')+' B02 apply','PASS B03 lookup','PASS B04 unrelated fields'])
                self.assertEqual({n:(ROOT/n).read_bytes() for n in r.ALLOWED},self.files)
if __name__=='__main__': unittest.main()
