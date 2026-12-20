"""Local UI + the actual compiled C switch engine, with simulated hardware only."""
from pathlib import Path
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
import ctypes as C,json,time,threading,argparse,sys,re
ROOT=Path(__file__).resolve().parents[1]
VERSION=re.search(r'SK_VERSION "([^"]+)"',(ROOT/'src/version.h').read_text()).group(1)
class Observation(C.Structure):
    _fields_=[(s,C.c_int) for s in 'known shadow kraken game_busy operation_busy mounts shadow_ready kraken_ready'.split()]
class Core(C.Structure):
    _fields_=[(s,C.c_int) for s in 'phase target previous delay stable active'.split()]+[('deadline',C.c_uint64),('message',C.c_char*256)]
CALL=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_int);NOTE=C.CFUNCTYPE(None,C.c_void_p,C.c_char_p)
class Actions(C.Structure):_fields_=[('context',C.c_void_p),('prepare',CALL),('stop',CALL),('launch',CALL),('notify',NOTE),('stop_other',CALL)]
class Engine:
    def __init__(self,language=2):
        name='shadowkraken-core.dll' if sys.platform=='win32' else 'libshadowkraken-core.dylib' if sys.platform=='darwin' else 'libshadowkraken-core.so'
        self.lib=C.CDLL(str(ROOT/'build'/name))
        self.lib.sk_set_console_language.argtypes=[C.c_int];self.lib.sk_set_console_language(language)
        self.lib.sk_locale_tag.restype=C.c_char_p
        self.lib.sk_init.argtypes=[C.POINTER(Core),C.c_int]
        self.lib.sk_request.argtypes=[C.POINTER(Core),C.POINTER(Observation),C.c_int]
        self.lib.sk_can_keep.argtypes=[C.POINTER(Observation)]
        self.lib.sk_request_keep.argtypes=self.lib.sk_request.argtypes
        self.lib.sk_tick.argtypes=[C.POINTER(Core),C.POINTER(Observation),C.c_uint64,C.POINTER(Actions)]
        self.lib.sk_busy.argtypes=[C.POINTER(Core)]
        self.core=Core();self.lib.sk_init(C.byref(self.core),3)
        self.obs=Observation(1,1,0,0,0,2,1,0)
        self.lock=threading.RLock();self.notifications=[];self.events=[]
        self.stop_at=None;self.start_at=None;self.stop_other_at=None
        self.stop_other_result=0
        self.callbacks=[CALL(self.prepare),CALL(self.stop),CALL(self.launch),NOTE(self.notify),CALL(self.stop_other)]
        self.actions=Actions(None,*self.callbacks)
    def prepare(self,_,target):self.events.append(('prepare',target));return 0
    def stop(self,_,target):self.events.append(('stop',target));self.stop_at=time.monotonic()+.65;return 0
    def stop_other(self,_,target):
        self.events.append(('stop_other',target))
        if self.stop_other_result==0:self.stop_other_at=(time.monotonic()+.65,target)
        return self.stop_other_result
    def launch(self,_,target):self.events.append(('launch',target));self.start_at=(time.monotonic()+.65,target);return 0
    def notify(self,_,text):self.notifications.append(text.decode())
    def tick(self,now=None):
        with self.lock:
            sec=time.monotonic()
            if self.stop_at and sec>=self.stop_at:self.obs.shadow=self.obs.kraken=self.obs.mounts=0;self.stop_at=None
            if self.stop_other_at and sec>=self.stop_other_at[0]:
                if self.stop_other_at[1]==1:self.obs.shadow=self.obs.shadow_ready=0
                else:self.obs.kraken=self.obs.kraken_ready=0
                self.stop_other_at=None
            if self.start_at and sec>=self.start_at[0]:
                target=self.start_at[1];self.obs.shadow=int(target==1);self.obs.kraken=int(target==2);self.obs.shadow_ready=self.obs.shadow;self.obs.kraken_ready=self.obs.kraken;self.start_at=None
            self.lib.sk_tick(C.byref(self.core),C.byref(self.obs),int(sec*1000) if now is None else now,C.byref(self.actions))
    def state(self):
        o=self.obs;s=self.core
        blocked=bool(o.game_busy or o.operation_busy or o.shadow>1 or o.kraken>1 or (o.shadow and o.kraken) or (not o.shadow and not o.kraken and o.mounts))
        return dict(version=VERSION,language=self.lib.sk_locale_tag().decode(),simulation=True,known=bool(o.known),active='both' if o.shadow and o.kraken else 'shadow' if o.shadow else 'kraken' if o.kraken else 'none',busy=bool(self.lib.sk_busy(C.byref(s))),blocked=blocked,game_busy=bool(o.game_busy),can_close_game=False,can_keep=bool(self.lib.sk_can_keep(C.byref(o))),game_name='',delay=s.delay,phase=s.phase,mounts=o.mounts,message=bytes(s.message).decode(),error=bytes(s.message).decode() if s.phase==6 else '',notifications=self.notifications[-5:])
ENGINE=Engine()
class Handler(BaseHTTPRequestHandler):
    def log_message(self,*_):pass
    def respond(self,status,data,mime='application/json'):
        if not isinstance(data,bytes):data=json.dumps(data,ensure_ascii=False).encode()
        self.send_response(status);self.send_header('Content-Type',mime);self.send_header('Content-Length',str(len(data)));self.send_header('Cache-Control','no-store');self.end_headers();self.wfile.write(data)
    def do_GET(self):
        path=self.path.split('?')[0]
        with ENGINE.lock:
            if path=='/api/state':return self.respond(200,ENGINE.state())
        files={'/':('index.html','text/html; charset=utf-8'),'/app.js':('app.js','application/javascript'),'/locales.js':('locales.js','application/javascript'),'/shadow.png':('shadow.png','image/png'),'/kraken.png':('kraken.png','image/png'),'/icon.png':('icon.png','image/png')}
        if path in files:
            name,mime=files[path];return self.respond(200,(ROOT/'web'/name).read_bytes(),mime)
        self.respond(404,{'error':'Introuvable'})
    def do_POST(self):
        if self.headers.get('X-ShadowKraken')!='1':return self.respond(403,{'error':'Commande refusée'})
        try:
            size=int(self.headers.get('Content-Length','0'));assert 0<size<2048
            data=json.loads(self.rfile.read(size))
        except Exception:return self.respond(400,{'error':'JSON invalide'})
        with ENGINE.lock:
            if self.path=='/api/switch':
                code=ENGINE.lib.sk_request(C.byref(ENGINE.core),C.byref(ENGINE.obs),{'shadow':1,'kraken':2}.get(data.get('target'),0))
                return self.respond(code,ENGINE.state() if code==202 else {'error':'Basculement refusé'})
            if self.path=='/api/keep':
                code=ENGINE.lib.sk_request_keep(C.byref(ENGINE.core),C.byref(ENGINE.obs),{'shadow':1,'kraken':2}.get(data.get('target'),0))
                return self.respond(code,ENGINE.state() if code==202 else {'error':'Demande refusée'})
            if self.path=='/api/delay':
                delay=data.get('delay')
                if type(delay) is not int or not 0<=delay<=15:return self.respond(400,{'error':'Délai invalide'})
                if ENGINE.lib.sk_busy(C.byref(ENGINE.core)):return self.respond(409,{'error':'Basculement en cours'})
                ENGINE.core.delay=delay;return self.respond(200,ENGINE.state())
        return self.respond(404,{'error':'Introuvable'})
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--port',type=int,default=18099);p.add_argument('--language',type=int,default=2);args=p.parse_args();ENGINE.lib.sk_set_console_language(args.language)
    def loop():
        while True:ENGINE.tick();time.sleep(.1)
    threading.Thread(target=loop,daemon=True).start()
    print(f'Simulation locale : http://127.0.0.1:{args.port}',flush=True)
    ThreadingHTTPServer(('127.0.0.1',args.port),Handler).serve_forever()
