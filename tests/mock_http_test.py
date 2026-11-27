from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
import subprocess, threading, json, time, signal
from pathlib import Path
binary=str(Path('build/catai').resolve()); started=threading.Event()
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
        assert data['options']=={'num_ctx':2048,'num_predict':1024,'num_thread':2,'num_batch':32,'temperature':0.6}
        if data['prompt']=='cancel': started.set(); time.sleep(4)
        self.send({'done':True,'response':'mock answer','eval_count':10,'eval_duration':2000000000})
    def log_message(self,*args):pass
server=ThreadingHTTPServer(('127.0.0.1',11434),Handler); threading.Thread(target=server.serve_forever,daemon=True).start()
try:
    for args,expected in [(['--models'],'cat-ai-advanced-eco:latest'),(['--prompt','test'],'mock answer'),(['--unload'],'Unload request completed')]:
        p=subprocess.run([binary,*args],capture_output=True,text=True,timeout=5); assert p.returncode==0 and expected in p.stdout,(p.stdout,p.stderr); print('PASS',args)
    p=subprocess.Popen([binary,'--prompt','cancel'],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True); assert started.wait(3); p.send_signal(signal.SIGINT); out,err=p.communicate(timeout=3); assert p.returncode==130,(p.returncode,out,err); print('PASS active HTTP cancellation')
finally:server.shutdown();server.server_close()
