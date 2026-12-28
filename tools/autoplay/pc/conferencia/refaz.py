"""refaz.py PONTO_BASE PONTO_FINAL: carrega o estado do ponto base num emulador novo, repete so as entradas gravadas e compara a memoria (WRAM) e a SRAM com o ponto final."""
import sys,os,zipfile,json,hashlib,time,ctypes as C
sys.path.insert(0,os.environ['AP']); import apd
def abre(n):
    z=zipfile.ZipFile(apd.RUN+'/pontos/%s.zip'%n); return z.read('estado.state'),json.loads(z.read('log.json')),z.read('inicio.srm')
def carrega(e,b): e.l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]; assert e._give(e.l.bench_state_load,b)==1
b,f=sys.argv[1:3]; sb,lb,srm=abre(b); sf,lf,_=abre(f); e=apd.Emu(srm)
carrega(e,sf); alvo=(hashlib.sha256(e.wram()).hexdigest(),hashlib.sha256(e.sram()).hexdigest())
carrega(e,sb); ini=sum(n for _,n in lb); p=0; t=time.time()
for m,n in lf:
    a=max(p,ini); p+=n
    while a<p: k=min(p-a,60000); e.run(m,k); a+=k
r=(hashlib.sha256(e.wram()).hexdigest(),hashlib.sha256(e.sram()).hexdigest())
print(json.dumps(dict(base=b,fim=f,quadros=p-ini,segundos=round(time.time()-t),wram_igual=r[0]==alvo[0],sram_igual=r[1]==alvo[1])),flush=True)
