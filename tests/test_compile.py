import sys, unittest, subprocess, tempfile, pathlib, shutil
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
import openshell_compile as c
class CompileTests(unittest.TestCase):
    def setUp(self): self.files={n:(ROOT/n).read_bytes() for n in c.ALLOWED}; self.path='/sandbox/catai-import-'+'a'*24
    def test_command(self):
        args=c.command(self.path,self.files)
        self.assertEqual(args[-4],self.path)
        self.assertEqual(args[3], 'catai-dev')
        self.assertIn('-fsyntax-only',c.SCRIPT)
        self.assertIn(c.digest(self.files[c.ALLOWED[0]]),args)
    def test_invalid_path(self):
        with self.assertRaises(ValueError): c.command('/sandbox/../etc',self.files)
    def test_missing_file(self):
        with self.assertRaises(ValueError): c.command(self.path,{})
    def test_shell_syntax(self): subprocess.run(['bash','-n'],input=c.SCRIPT.encode(),check=True)
    @unittest.skipUnless(shutil.which('g++'),'g++ unavailable')
    def test_harness(self):
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d)/'check.cpp'; p.write_text(c.HARNESS)
            subprocess.run(['g++','-std=c++20','-fsyntax-only','-I',str(ROOT/'include'),str(p)],check=True)
if __name__=='__main__': unittest.main()
