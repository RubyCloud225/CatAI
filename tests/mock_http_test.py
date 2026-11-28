from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
import subprocess, threading, json, time, signal, tempfile, sys, re
from pathlib import Path
binary=str(Path(sys.argv[1] if len(sys.argv)>1 else 'build/catai').resolve()); started=threading.Event()
seen_prompts=[]
class Handler(BaseHTTPRequestHandler):
    def send(self,obj):
        data=json.dumps(obj).encode(); self.send_response(200); self.send_header('Content-Length',str(len(data))); self.end_headers()
        try:self.wfile.write(data)
        except (BrokenPipeError,ConnectionResetError):pass
    def do_GET(self):
        assert self.path=='/api/tags'; self.send({'models':[{'name':'cat-ai-advanced-eco:latest'}]})
    def do_POST(self):
        assert self.path=='/api/generate'; data=json.loads(self.rfile.read(int(self.headers['Content-Length']))); assert data['model']=='cat-ai-advanced-eco' and data['keep_alive']==0 and data['stream'] is False
        if 'prompt' not in data: self.send({'done':True,'done_reason':'unload'}); return
        assert data['options'] in [{'num_ctx':2048,'num_predict':1024,'num_thread':2,'num_batch':32,'temperature':0.6},{'num_ctx':2048,'num_predict':512,'num_thread':2,'num_batch':16,'temperature':0.6}]
        seen_prompts.append(data['prompt'])
        if data['prompt']=='cancel': started.set(); time.sleep(4)
        self.send({'done':True,'response':'mock answer','thinking':'mock reasoning','done_reason':'stop','eval_count':10,'eval_duration':2000000000})
    def log_message(self,*args):pass
server=ThreadingHTTPServer(('127.0.0.1',11434),Handler); threading.Thread(target=server.serve_forever,daemon=True).start()
try:
    for args,expected in [(['--models'],'cat-ai-advanced-eco:latest'),(['--prompt','test'],'mock answer'),(['--unload'],'Unload request completed')]:
        p=subprocess.run([binary,*args],capture_output=True,text=True,timeout=5); assert p.returncode==0 and expected in p.stdout,(p.stdout,p.stderr); print('PASS',args)
    for flags,show in [([],True),(['--show-thinking'],True),(['--hide-thinking'],False)]:
        p=subprocess.run([binary,'--prompt','test','--no-color',*flags],capture_output=True,text=True,timeout=5)
        assert p.returncode==0 and ('mock reasoning' in p.stdout)==show and 'mock answer' in p.stdout
        assert re.match(r'^CatAI \d+\.\d+\.\d+ \| P0-',p.stdout) and ('\x1b' not in p.stdout)
        if show: assert p.stdout.index('mock reasoning') < p.stdout.index('mock answer')
        print('PASS reasoning visibility',flags)
    p=subprocess.run([binary,'--interactive','--no-color'],input='/security\n/thinking off\ntest\n/thinking on\ntest\n/report\n/exit\n',capture_output=True,text=True,timeout=15)
    assert p.returncode==0 and p.stdout.count('mock answer')==2 and p.stdout.count('mock reasoning')==1 and 'NOT sandboxed' in p.stdout and 'requests: 2 | complete: 2' in p.stdout,(p.stdout,p.stderr)
    assert 'Previous user: test' in seen_prompts[-1] and 'mock answer' in seen_prompts[-1] and 'mock reasoning' not in seen_prompts[-1], seen_prompts
    print('PASS interactive session and compact history forwarding')
    with tempfile.TemporaryDirectory() as folder:
        p=subprocess.run([binary,'--interactive','--no-color'],cwd=folder,input='Aurora\n/session save demo\n/exit\n',capture_output=True,text=True,timeout=15)
        assert p.returncode==0 and 'Saved private compressed conversation: demo' in p.stdout,(p.stdout,p.stderr)
        p=subprocess.run([binary,'--interactive','--no-color'],cwd=folder,input='/session load demo\nrecall\n/exit\n',capture_output=True,text=True,timeout=15)
        assert p.returncode==0 and 'Conversation replaced from saved excerpts: demo' in p.stdout and 'Previous user: Aurora' in seen_prompts[-1],(p.stdout,p.stderr,seen_prompts)
        print('PASS explicit compressed session restore across processes')
    with tempfile.TemporaryDirectory() as folder:
        before=len(seen_prompts)
        p=subprocess.run([binary,'--interactive','--no-color'],cwd=folder,input='/paste\nProject Aurora\nMaximum workers: four\n/end\n  /session save aurora  \n/session new\n/session load aurora\n/report\n/exit\n',capture_output=True,text=True,timeout=15)
        assert p.returncode==0 and 'Saved private compressed conversation: aurora' in p.stdout and 'Conversation replaced from saved excerpts: aurora' in p.stdout and 'requests: 1 | complete: 1' in p.stdout,(p.stdout,p.stderr)
        assert seen_prompts[before:]==['Project Aurora\nMaximum workers: four\n'],seen_prompts[before:]
        print('PASS multiline paste and command isolation')
    p=subprocess.Popen([binary,'--prompt','cancel'],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True); assert started.wait(3); p.send_signal(signal.SIGINT); out,err=p.communicate(timeout=3); assert p.returncode==130,(p.returncode,out,err); print('PASS active HTTP cancellation')
finally:server.shutdown();server.server_close()
