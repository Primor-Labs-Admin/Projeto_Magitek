"""Refaz uma gravacao no nucleo original e compara a memoria (WRAM) com pontos salvos, em vez de so o save.
Uso: confere_memoria.py LIB ROM PACOTE SAIDA [--so-listar]"""
import sys,os,json,glob,zipfile,time
import numpy as np
sys.path.insert(0,os.path.expanduser('~/magitek/repo/tools'))
import bancada_replay as br
lib,rom,pac,saida=sys.argv[1:5]
aqui=os.path.expanduser('~/magitek/ff6')
z=zipfile.ZipFile(pac); m=np.array(br.parse_trecho(z.read('trecho-001.txt').decode()),dtype=np.uint16)
alvos=[]; fora=[]
for f in sorted(glob.glob(aqui+'/conferencia/pontos_nuvem/*.zip')):
    q=int(os.path.basename(f).split('-')[0])
    if q<=len(m): alvos.append((q,'nuvem:'+os.path.basename(f)[:-4],zipfile.ZipFile(f).read('estado.state')))
for f in glob.glob(aqui+'/run/pontos/*.zip'):
    p=zipfile.ZipFile(f)
    if p.read('inicio.srm')!=z.read('trecho-001-inicio.srm'): continue
    L=json.loads(p.read('log.json')); a=np.repeat(np.array([x[0] for x in L],dtype=np.uint16),[x[1] for x in L])
    n=os.path.basename(f)[:-4]
    if len(a)>len(m): continue
    d=np.nonzero(a!=m[:len(a)])[0]
    if len(d): fora.append((n,len(a),int(d[0]))); continue
    alvos.append((len(a),'pc:'+n,p.read('estado.state')))
alvos.sort(key=lambda t:t[0])
out=open(saida,'w',buffering=1)
print('quadros',len(m),'alvos',[(q,n) for q,n,_ in alvos],'fora do caminho',fora,file=out)
if '--so-listar' in sys.argv: sys.exit()
core=br.Core(lib,open(rom,'rb').read()); assert core.load_sram(z.read('trecho-001-inicio.srm'))==1
off=None; best={}; t0=time.time(); W=120
quer={}
for i,(q,n,s) in enumerate(alvos):
    j=range(q-W,q+W+1) if n.startswith('nuvem') else [q]
    for f in j: quer.setdefault(f,[]).append(i)
def compara(f):
    global off
    w=core.wram(); st=core.state()
    if off is None: off=st.find(w); assert off>=0; print('wram em',off,'do estado',file=out)
    a=np.frombuffer(w,np.uint8)
    for i in quer[f]:
        q,n,s=alvos[i]; b=np.frombuffer(s,np.uint8)[off:off+0x20000]; d=np.nonzero(a!=b)[0]
        if i not in best or len(d)<best[i][0]: best[i]=(len(d),f,[hex(x) for x in d[:12]],sum(x!=y for x,y in zip(st,s)) if len(d)<50 else None)
        if f==max(k for k in quer if i in quer[k]):
            r=best.pop(i); print('%s quadro %d: %d bytes de WRAM diferentes no quadro %d, estado inteiro %s, %s'%(n,q,r[0],r[1],r[3],r[2]),file=out)
for f,k in enumerate(m):
    if f in quer: compara(f)
    core.frame(int(k))
    if f%100000==0 and f: print('andamento',f,'%.0f q/s'%(f/(time.time()-t0)),file=out)
if len(m) in quer: compara(len(m))
print('FIM save igual',core.sram()==z.read('save-atual.srm'),'%.0f s'%(time.time()-t0),file=out)
