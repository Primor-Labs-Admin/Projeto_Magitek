"""confere.py: refaz cada variacao a partir do ponto-base (so botoes) e compara WRAM e SRAM com o ponto gravado. Saida: conferidas.tsv (pula o que ja esta la)"""
import sys,os,zipfile,json,subprocess
from concurrent.futures import ThreadPoolExecutor
D=os.path.dirname(os.path.abspath(__file__))+'/'; P=os.environ['AP_RUN']+'/pontos/%s.zip'
def le(n): z=zipfile.ZipFile(P%n); return z.read('estado.state'),json.loads(z.read('log.json')),z.read('inicio.srm')
def norm(l):
    o=[]
    for m,n in l:
        if n<=0: continue
        if o and o[-1][0]==m: o[-1][1]+=n
        else: o.append([m,n])
    return o
def um(a,b):
    import ctypes as C; sys.path.insert(0,os.environ['AP']); import apd
    sb,lb,srm=le(a); s2,l2,_=le(b); x,y=norm(lb),norm(l2); k=len(x)
    if not (x[:-1]==y[:k-1] and x[-1][0]==y[k-1][0] and x[-1][1]<=y[k-1][1]): print('RES base-fora-do-caminho'); return
    e=apd.Emu(srm); e.l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]
    if e._give(e.l.bench_state_load,s2)!=1: print('RES estado-nao-abre'); return
    w2,r2=e.wram(),e.sram(); e._give(e.l.bench_state_load,sb); p=sum(n for _,n in lb); f=0
    for m,n in l2:
        i=max(f,p); f+=n
        if f>i: e.run(m,f-i)
    w=e.wram(); print('RES',sum(w[i]!=w2[i] for i in range(0x20000)),e.sram()==r2,f-p)
if len(sys.argv)==3: um(*sys.argv[1:]); sys.exit()
ja=set(l.split('\t')[0] for l in open(D+'conferidas.tsv')) if os.path.exists(D+'conferidas.tsv') else set()
L=[l.rstrip('\n').split('\t') for l in open(D+'feitas.tsv')]; L=[x for x in L if x[2] not in ja]
def t(x):
    q=subprocess.run([sys.executable,__file__,x[1],x[2]],capture_output=True,text=True); r=[l[4:] for l in q.stdout.splitlines() if l.startswith('RES ')]; return x,(r or ['erro '+q.stderr.strip()[-100:].replace('\n',' ')])[-1]
n=0
with ThreadPoolExecutor(int(os.environ.get('N','4'))) as ex, open(D+'conferidas.tsv','a') as o:
    for x,r in ex.map(t,L):
        ok=r.startswith('0 True'); n+=ok; o.write('%s\t%s\t%s\n'%(x[2],'sim' if ok else 'NAO',r)); o.flush()
        if not ok: print(x[:3],r,flush=True)
print('FIM',n,'de',len(L))
