"""Nucleo ORIGINAL: refaz um pacote de 2 trechos (rotinas_pc.pacote) e compara WRAM e estado com os pontos do caminho.
Uso: confere_trechos.py PACOTE PONTO_BASE INICIO FIM   (INICIO/FIM = pontos; INICIO=PONTO_BASE usa o estado do proprio pacote)
     confere_trechos.py PACOTE PONTO_BASE --listar"""
import sys,os,json,glob,zipfile,time
import numpy as np
A=os.path.expanduser('~/magitek/ff6'); sys.path.insert(0,A+'/../repo/tools'); import bancada_replay as br
pac,base,ini=sys.argv[1:4]; z=zipfile.ZipFile(pac)
par=lambda t:np.array(br.parse_trecho(z.read(t).decode()),dtype=np.uint16); m1,m2=par('trecho-001.txt'),par('trecho-002.txt')
def log(n):
    L=json.loads(zipfile.ZipFile(A+'/run/pontos/%s.zip'%n).read('log.json')); return np.repeat(np.array([x[0] for x in L],dtype=np.uint16),[x[1] for x in L])
b=log(base); P={base:0}
for f in glob.glob(A+'/run/pontos/%s*.zip'%os.environ.get('PREFIXO','')):
    n=os.path.basename(f)[:-4]; a=log(n); k=len(a)-len(b)
    if 0<k<=len(m2) and np.array_equal(a[:len(b)],b) and np.array_equal(a[len(b):],m2[:k]): P[n]=k
o=sorted(P,key=P.get)
if ini=='--listar': print(len(m2),[(n,P[n]) for n in o]); sys.exit()
fim=sys.argv[4]; est=lambda n:zipfile.ZipFile(A+'/run/pontos/%s.zip'%n).read('estado.state')
c=br.Core(A+'/conferencia/libbench.so',open(A+'/rom/ff3_usa_1.0.sfc','rb').read()); assert c.load_sram(z.read('trecho-001-inicio.srm'))==1
for k in m1: c.frame(int(k))
assert c.load_state(z.read('trecho-002-inicio.state') if ini==base else est(ini))==1
off=None; f=P[ini]; t0=time.time(); ruim=0
for n in o:
    if not P[ini]<P[n]<=P[fim]: continue
    for k in m2[f:P[n]]: c.frame(int(k))
    f=P[n]; s=est(n); w=c.wram(); e=c.state()
    if off is None: off=e.find(w)
    x=np.frombuffer(s,np.uint8); d=int((np.frombuffer(w,np.uint8)!=x[off:off+0x20000]).sum()); y=int((np.frombuffer(e,np.uint8)!=x).sum()) if len(e)==len(s) else -1
    ruim+=d>0; print('%s quadro %d: WRAM difere em %d, estado inteiro em %d'%(n,f,d,y),flush=True)
if P[fim]==len(m2): print('save do pacote igual',c.sram()==z.read('save-atual.srm'))
print('FIM',ini,'->',fim,'pontos diferentes',ruim,'%.0f s'%(time.time()-t0))
