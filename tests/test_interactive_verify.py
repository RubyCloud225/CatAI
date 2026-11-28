import pathlib,sys,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
import interactive_verify as v
class VerifyTests(unittest.TestCase):
    def setUp(self):
        self.files={n:(ROOT/n).read_bytes() for n in v.c.ALLOWED}; self.path='/sandbox/catai-import-'+'a'*24; self.calls=[]
    def read(self,*args): return dict(self.files)
    def execute(self,args):
        self.calls.append(args)
        if args[-1]=='baseline': return 0,'LIMITS cpu=30 vm=786432 processes=64 fd=128 file=65536\nCATAI_COMPILE_STARTED\nCATAI_COMPILE_COMPLETED\nPASS B01 presets\nPASS B02 apply\nPASS B03 lookup\nPASS B04 unrelated fields\nCATAI_RUNTIME_EXIT:0\n'
        return 0,'CATAI_COMPILE_STARTED\nCATAI_COMPILE_COMPLETED\n'
    def call(self,op,token='',execute=None): return v.handle(dict(op=op,snapshot=self.path,token=token),read=self.read,execute=execute or self.execute)
    def test_verify(self):
        p=self.call('verify-prepare'); self.assertEqual(self.call('verify',p['token'])['status'],'verified'); self.assertEqual(len(self.calls),2)
    def test_benchmark_compile_fixed_harness_only(self):
        self.files[v.c.ALLOWED[0]]+=b'\n'; p=self.call('verify-prepare')
        self.assertEqual(p['runtime'],'locked')
        self.assertEqual(self.call('benchmark-compile',p['token'])['status'],'compiled')
        self.assertEqual(len(self.calls),1)
        self.assertEqual(self.calls[0][-1],v.c.HARNESS+v.c.BENCHMARK_ASSERTIONS)
        self.assertIn('== 18',self.calls[0][-1])
    def test_stale(self):
        p=self.call('verify-prepare'); self.files[v.c.ALLOWED[0]]+=b'\n'
        with self.assertRaises(ValueError): self.call('compile',p['token'])
        self.assertEqual(self.calls,[])
    def test_unpinned(self):
        self.files[v.c.ALLOWED[0]]+=b'\n'; p=self.call('verify-prepare'); self.assertEqual(p['runtime'],'locked')
        with self.assertRaises(ValueError): self.call('test',p['token'])
        self.assertEqual(self.call('verify',p['token'])['status'],'compiled-runtime-locked'); self.assertEqual(len(self.calls),1)
    def test_failure(self):
        p=self.call('verify-prepare'); self.assertEqual(self.call('verify',p['token'],lambda _: (1,'CATAI_COMPILE_STARTED\nComfort.hpp:2:3: error: sample\nCATAI_COMPILER_EXIT:1\n'))['status'],'compile-failed')
    def test_infrastructure(self):
        p=self.call('verify-prepare')
        with self.assertRaises(RuntimeError): self.call('compile',p['token'],lambda _: (69,'CATAI_COMPILER_UNAVAILABLE'))
    def test_incomplete_or_infrastructure_exit(self):
        p=self.call('verify-prepare')
        for text in ('CATAI_COMPILE_STARTED\nerror: transport',
                     'CATAI_COMPILE_STARTED\nComfort.hpp:2:3: error: sample\nCATAI_COMPILER_EXIT:1\nKilled signal',
                     'CATAI_COMPILE_STARTED\nCATAI_COMPILER_EXIT:1'):
            with self.assertRaises(RuntimeError): self.call('compile',p['token'],lambda _: (1,text))
    def test_mutation(self):
        p=self.call('verify-prepare')
        def mutate(args): self.files[v.c.ALLOWED[0]]+=b'\n'; return self.execute(args)
        with self.assertRaises(RuntimeError): self.call('compile',p['token'],mutate)
if __name__=='__main__': unittest.main()
