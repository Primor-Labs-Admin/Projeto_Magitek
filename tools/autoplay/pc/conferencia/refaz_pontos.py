"""refaz_pontos.py BASE P1 P2 ...: refaz as entradas de BASE ate o ultimo ponto e, em cada ponto do caminho, compara WRAM/SRAM e mostra os enderecos diferentes"""
import sys,os,zipfile,json,time,ctypes as C
sys.path.insert(0,os.environ['AP']); import apd
def abre(n):
    z=zipfile.ZipFile(apd.RUN+'/pontos/%s.zip'%n); return z.read('estado.state'),json.loads(z.read('log.json')),z.read('inicio.srm')
def carrega(e,b): e.l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]; assert e._give(e.l.bench_state_load,b)==1
b,ps=sys.argv[1],sys.argv[2:]; sb,lb,srm=abre(b); e=apd.Emu(srm); A={}
for p in ps: s,l,_=abre(p); carrega(e,s); A[p]=(e.wram(),e.sram(),sum(n for _,n in l),l)
carrega(e,sb); p=sum(n for _,n in lb); L=A[ps[-1]][3]; f=0; alvos=[(A[q][2],q) for q in ps]
for m,n in L:
    a=max(f,p); f+=n
    while a<f:
        k=min([f-a]+[x-a for x,_ in alvos if x>a]); e.run(m,k); a+=k
        for x,q in alvos:
            if x==a:
                w=e.wram(); d=[i for i in range(0x20000) if w[i]!=A[q][0][i]]; print(q,x,'wram difere em',len(d),[hex(i) for i in d[:20]],'sram igual',e.sram()==A[q][1],flush=True)
