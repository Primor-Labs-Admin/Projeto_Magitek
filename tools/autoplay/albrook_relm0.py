"""albrook_relm0.py: testa cada par de pontos seguidos de albrook a relm0, nos dois nucleos (nucleo2 = atual, nucleo = antigo, SlowROM).
Refaz as entradas do primeiro ate o segundo e compara WRAM e SRAM. Saida: albrook-relm0.tsv"""
import sys,os,zipfile,json,glob,subprocess
from concurrent.futures import ThreadPoolExecutor
RUN=os.environ['AP_RUN']; RAIZ=os.environ['MAGITEK']+'/ff6/'; P=RUN+'/pontos/%s.zip'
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
    sb,lb,srm=le(a); s2,l2,_=le(b); e=apd.Emu(srm); e.l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]
    if e._give(e.l.bench_state_load,s2)!=1: print('estado-nao-abre'); return
    w2,r2=e.wram(),e.sram()
    if e._give(e.l.bench_state_load,sb)!=1: print('estado-nao-abre'); return
    p=sum(n for _,n in lb); f=0
    for m,n in l2:
        x=max(f,p); f+=n
        if f>x: e.run(m,f-x)
    w=e.wram(); d=[i for i in range(0x20000) if w[i]!=w2[i]]; print(len(d),e.sram()==r2,' '.join(hex(i) for i in d[:8]))
if __name__=='__main__':
    if len(sys.argv)==3: um(*sys.argv[1:]); sys.exit()
    L=norm(le('relm0')[1]); tot=sum(n for _,n in L); c=[]
    for p in glob.glob(P%'*'):
        q=os.path.basename(p)[:-4]
        if q.startswith(('volta','itens','opc','nuvem')): continue
        l=norm(json.loads(zipfile.ZipFile(p).read('log.json'))); t=sum(n for _,n in l); k=len(l)
        if 1992232<=t<=tot and (q=='relm0' or l[:-1]==L[:k-1] and l[-1][0]==L[k-1][0] and l[-1][1]<=L[k-1][1]): c.append((t,q))
    c.sort(); pares=[]; 
    for i in range(len(c)-1):
        if c[i][0]!=c[i+1][0]: pares.append((c[i],c[i+1]))
    print(len(c),'pontos,',len(pares),'pares',c[0],c[-1],flush=True)
    def t(x):
        (fa,a),(fb,b)=x; r={}
        for nu in ('nucleo2','nucleo'):
            q=subprocess.run([sys.executable,__file__,a,b],env=dict(os.environ,AP_NUCLEO=RAIZ+nu),capture_output=True,text=True); r[nu]=(q.stdout.strip() or 'erro '+q.stderr.strip()[-80:])
            if r[nu].startswith('0 True'): break
        return a,fa,b,fb,r
    o=open(RAIZ+'conferencia/albrook-relm0.tsv','w'); o.write('de\tquadro\tate\tquadro\tnucleo_que_repete\tdiferenca_nucleo2\tdiferenca_nucleo_antigo\n'); ok=0
    with ThreadPoolExecutor(7) as ex:
        for a,fa,b,fb,r in ex.map(t,pares):
            q=[n for n in r if r[n].startswith('0 True')]; ok+=bool(q); o.write('%s\t%d\t%s\t%d\t%s\t%s\t%s\n'%(a,fa,b,fb,q[0] if q else 'NENHUM',r.get('nucleo2',''),r.get('nucleo','-'))); o.flush()
    print('FIM',ok,'de',len(pares),flush=True)
