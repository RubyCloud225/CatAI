import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest
from contextlib import redirect_stdout
import io

spec = importlib.util.spec_from_file_location('imp', Path(__file__).resolve().parents[1] / 'scripts/openshell_import.py')
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)

class TestImport(unittest.TestCase):
    def test_snapshot(self):
        with tempfile.TemporaryDirectory() as t:
            p = Path(t)/m.ALLOWED[0]
            p.parent.mkdir(parents=True)
            p.write_text('test\n')
            self.assertEqual(m.snapshot(t, m.ALLOWED[0]), b'test\n')
            with self.assertRaises(ValueError): m.snapshot(t, '../secret')
            p.unlink(); p.symlink_to('/etc/passwd')
            with self.assertRaises(OSError): m.snapshot(t, m.ALLOWED[0])
            p.unlink(); p.write_bytes(b'x' * (m.CAP+1))
            with self.assertRaises(ValueError): m.snapshot(t, m.ALLOWED[0])
    def test_transfer(self):
        calls = []; uploaded = {}
        def fake(args):
            calls.append(args)
            if args[1]=='upload': uploaded[args[4]] = Path(args[3]).read_bytes()
            if '/usr/bin/sha256sum' in args:
                target=args[-1]; return hashlib.sha256(uploaded[target]).hexdigest()+'  '+target+'\n'
            return ''
        with redirect_stdout(io.StringIO()): dest=m.transfer({m.ALLOWED[0]:b'hello\n'},fake)
        self.assertEqual(len(calls),4)
        self.assertTrue(all(a[2 if a[1]=='upload' else 3]=='catai-dev' for a in calls))
        self.assertEqual(uploaded,{dest+'/'+m.ALLOWED[0]:b'hello\n'})
    def test_bad_checksum(self):
        with redirect_stdout(io.StringIO()) as out:
            with self.assertRaises(RuntimeError): m.transfer({m.ALLOWED[0]:b'hello'},lambda args: '')
        self.assertNotIn('[CatAI: SUCCESS]',out.getvalue())

if __name__=='__main__': unittest.main()
