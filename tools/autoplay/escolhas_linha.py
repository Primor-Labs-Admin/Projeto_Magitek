"""escolhas_linha.py PONTO_FINAL [NPROC]: refaz a partida gravada e congela um ponto (esc_FALA_QUADRO) em cada pergunta com opcoes que aparece.
Saida: ff6/variacoes/escolhas.tsv = fala, quadro, opcoes, opcao escolhida na partida, mapa, ponto. Trechos albrook-relm0 usam o nucleo que os repete."""
import sys,os,zipfile,json,glob,re,subprocess,ctypes as C
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,os.environ['AP']); RAIZ=os.environ['MAGITEK']+'/ff6/'; P=os.environ['AP_RUN']+'/pontos/%s.zip'; SAI=RAIZ+'variacoes/escolhas.tsv'
def log(n): return json.loads(zipfile.ZipFile(P%n).read('log.json'))
def norm(l):
    o=[]
    for m,n in l:
        if n<=0: continue
        if o and o[-1][0]==m: o[-1][1]+=n
        else: o.append([m,n])
    return o
def trecho(ini,f0,f1,fim):
    try: os.close(os.open(RAIZ+'variacoes/reservas/%d'%f0,os.O_CREAT|os.O_EXCL))     # outro processo ja pegou este trecho
    except FileExistsError: print('FEZ (outro)'); return
    import apd,falas; L=norm(log(fim)); srm=zipfile.ZipFile(P%fim).read('inicio.srm'); e=apd.Emu(srm); l=e.l; l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]; l.bench_state_dump.restype=C.c_void_p
    if ini!='-': assert e._give(l.bench_state_load,zipfile.ZipFile(P%ini).read('estado.state'))==1
    ops={}
    def nops(d):
        if d not in ops:
            try: ops[d]=falas.fala(e.rom,d).count('{15') if d<3000 else 0
            except Exception: ops[d]=0
        return ops[d]
    f=0; a=f0; ab=None; feito=[]
    for i,(m,n) in enumerate(L):
        x=max(f,a); f+=n
        while x<min(f,f1):
            k=min(min(f,f1)-x,8-(x%8)); e.run(m,k); x+=k
            if x%8: continue
            q=e.r8(0x56F); d=e.r16(0xD0); ok=2<=q<=6 and e.r8(0xBA) and e.pcbank() not in (0xC1,0xC2) and nops(d)==q
            if ab:
                if ok and d==ab[0]: ab[3]=e.r8(0x56E)
                elif not e.r8(0xBA) or d!=ab[0]:
                    open(SAI,'a').write('%x\t%d\t%d\t%d\t%d\t%s\n'%tuple(ab)); ab=None
            if ok and not ab:
                nome='esc_%x_%d'%(d,x); ab=[d,x,q,e.r8(0x56E),e.r16(0x1F64)&0x1ff,nome]
                if len(glob.glob(P%('esc_%x_*'%d)))<3 and not os.path.exists(P%nome):
                    b=C.string_at(l.bench_state_dump(),l.bench_state_size()); lg=[list(y) for y in L[:i]]+[[m,n-(f-x)]]
                    z=zipfile.ZipFile(P%nome+'.tmp%d'%os.getpid(),'w',zipfile.ZIP_DEFLATED); z.writestr('estado.state',b); z.writestr('inicio.srm',srm); z.writestr('log.json',json.dumps(lg)); z.close(); os.replace(P%nome+'.tmp%d'%os.getpid(),P%nome)
        if f>=f1: break
        a=max(a,f)
    print('FEZ',ini,f0,f1)
if __name__=='__main__':
    if len(sys.argv)==5: trecho(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]); sys.exit()
    fim=sys.argv[1]; np=int(sys.argv[2]) if len(sys.argv)>2 else 4; L=norm(log(fim)); tot=sum(n for _,n in L); T=[('-',0,1992232,'nucleo2')]
    # albrook -> relm0: pares seguidos, no nucleo que repete
    ps=[l.rstrip('\n').split('\t') for l in open(RAIZ+'conferencia/albrook-relm0-limpo.tsv')][1:]; at=None
    for x in ps:
        a,fa,b,fb,nu=x[0],int(x[1]),x[2],int(x[3]),x[4]
        if nu=='NENHUM': at=None; continue
        if at and at[3]==nu and at[2]==fa and fb-at[1]<350000: at[2]=fb
        else: at=[a,fa,fb,nu]; T.append(at)
    c=[]; F=zipfile.ZipFile(P%fim).read('log.json'); L0=json.loads(F); ac=[0]
    for m,n in L0: ac.append(ac[-1]+n)
    for p in glob.glob(P%'*'):     # compara o texto do log, sem abrir o JSON (sao mais de mil)
        q=os.path.basename(p)[:-4]
        if q.startswith(('var_','esc_','volta','nuvem')): continue
        try: r=zipfile.ZipFile(p).read('log.json')
        except Exception: continue
        i=r.rindex(b'['); k=r.count(b'[')-1
        if len(r)<len(F) and F.startswith(r[:i]):
            t=ac[k-1]+json.loads(r[i:-1])[1]
            if 8143794<=t<tot: c.append((t,q))
    c.sort(); s=[]
    for t,q in c:
        if not s or t-s[-1][0]>=300000: s.append((t,q))
    T+=[(q,t,s[i+1][0] if i+1<len(s) else tot,'nucleo2') for i,(t,q) in enumerate(s)]
    print(len(T),'trechos',flush=True)
    def um(x):
        r=subprocess.run([sys.executable,__file__,x[0],str(x[1]),str(x[2]),fim],env=dict(os.environ,AP_NUCLEO=RAIZ+x[3]),capture_output=True,text=True); return x,'FEZ' in r.stdout,r.stderr[-300:]
    with ThreadPoolExecutor(np) as ex:
        for x,ok,er in ex.map(um,T): print(x,'ok' if ok else 'ERRO '+er,flush=True)
    print('FIM',flush=True)
