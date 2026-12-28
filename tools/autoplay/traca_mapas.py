"""traca_mapas.py INI FIM ATE NUCLEO [CADA]: refaz a gravacao de FIM a partir de INI e escreve cada troca de mapa; com CADA, congela um ponto (tr_QUADRO) a cada CADA quadros com o jogador no controle"""
import sys,os,zipfile,json,ctypes as C
if not os.environ.get('CM'):
    os.environ.update(CM='1',AP_NUCLEO=os.environ['MAGITEK']+'/ff6/'+sys.argv[4]); os.execv(sys.executable,[sys.executable]+sys.argv)
sys.path.insert(0,os.environ['AP']); import apd
P=os.environ['AP_RUN']+'/pontos/%s.zip'; ini,fim,ate=sys.argv[1],sys.argv[2],int(sys.argv[3]); cada=int(sys.argv[5]) if len(sys.argv)>5 else 0
def log(n): return json.loads(zipfile.ZipFile(P%n).read('log.json'))
def norm(l):
    o=[]
    for m,n in l:
        if n<=0: continue
        if o and o[-1][0]==m: o[-1][1]+=n
        else: o.append([m,n])
    return o
srm=zipfile.ZipFile(P%fim).read('inicio.srm'); L=norm(log(fim)); e=apd.Emu(srm); l=e.l; l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]; l.bench_state_dump.restype=C.c_void_p
f0=sum(n for _,n in log(ini)); assert e._give(l.bench_state_load,zipfile.ZipFile(P%ini).read('estado.state'))==1
f=0; x=f0; ult=None; prox=f0+cada
for i,(m,n) in enumerate(L):
    f+=n
    while x<f:
        k=min(f-x,8-x%8); e.run(m,k); x+=k; a=(e.r16(0x1F64)&0x1ff,e.r8(0x1A6D))
        if a!=ult: print(x,a,'fala %x'%e.r16(0xD0) if e.r8(0xBA) else '',flush=True); ult=a
        if cada and x>=prox and x%8==0:
            s='tr_%d'%x; prox=x+cada; z=zipfile.ZipFile(P%s,'w',zipfile.ZIP_DEFLATED); z.writestr('estado.state',C.string_at(l.bench_state_dump(),l.bench_state_size())); z.writestr('inicio.srm',srm); z.writestr('log.json',json.dumps([list(y) for y in L[:i]]+[[m,n-(f-x)]])); z.close()
    if x>ate: break
