"""refaz_lutas.py PONTO_FINAL SAIDA [NPROC]: repassa as entradas gravadas ate PONTO_FINAL (em trechos, a partir dos pontos do caminho)
e reanota cada luta ganha no formato de ff6/inimigos/lutas.txt (o quadro e o do fim da luta, com folga de ate 40)"""
import sys,os,zipfile,json,glob,ctypes as C
from multiprocessing import Pool
sys.path.insert(0,os.environ['AP']); import apd
P=apd.RUN+'/pontos/%s.zip'
def log(n): return json.loads(zipfile.ZipFile(P%n).read('log.json'))
def norm(l):
    o=[]
    for m,n in l:
        if n<=0: continue
        if o and o[-1][0]==m: o[-1][1]+=n
        else: o.append([m,n])
    return o
def trecho(a):
    ini,f0,f1,L=a; z=zipfile.ZipFile(P%ini); e=apd.Emu(z.read('inicio.srm')); e.l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]; assert e._give(e.l.bench_state_load,z.read('estado.state'))==1
    R=e.rom; o=0xFC050; nomes=json.load(open('/tmp/opencode/mons.json')); f=0; prox=f0+40; bat=False; ult=None; out=[]; a=f0
    r8=e.r8; r16=e.r16
    for m,n in L:
        x=max(f,a); f+=n
        while x<min(f,f1):
            k=min(min(f,f1)-x,1 if x>=prox else prox-x); e.run(m,k); x+=k
            if x>prox: 
                cont.append(e.pcbank() in (0xC1,0xC2))
                if len(cont)==8:
                    b=sum(cont)>=4; prox=x+32; cont=[]
                    if b:
                        fm=r16(0x11E0); ms=[nomes[r16(0x2001+2*s)] for s in range(6) if r16(0x2001+2*s)<384 and r16(0x3C24+2*s)]
                        if ms and fm<576: ult=(fm,ms)
                    elif bat and ult:
                        mp=r16(0x1F64)&0x1FF
                        if mp!=5 and any(r16(0x1609+37*c) for c in range(14) if r8(0x1850+c)&7 and r8(0x1850+c)&7==r8(0x1A6D)): out.append((x,mp,)+ult)
                        ult=None
                    bat=b
            elif x==prox: cont=[]
        if f>=f1: break
        a=max(a,f)
    return out,ini,f1
if __name__=='__main__':
    fim,saida=sys.argv[1:3]; np=int(sys.argv[3]) if len(sys.argv)>3 else 6; L=norm(log(fim)); tot=sum(n for _,n in L); ac=[]; s=0
    for m,n in L: s+=n; ac.append(s)
    import bisect
    cand=[]
    for p in glob.glob(P%'*'):
        q=os.path.basename(p)[:-4]
        try: l=norm(log(q))
        except Exception: continue
        t=sum(n for _,n in l); k=len(l)
        if t<tot and k>1 and l[:-1]==L[:k-1] and l[-1][0]==L[k-1][0] and l[-1][1]<=L[k-1][1]: cand.append((t,q))
    cand.sort(); seg=[]; ult=-10**9
    for t,q in cand:
        if t-ult>=300000 or not seg: seg.append((t,q)); ult=t
    print(len(cand),'pontos no caminho;',len(seg),'trechos de',seg[0],'a',tot,flush=True)
    T=[(q,t,seg[i+1][0] if i+1<len(seg) else tot,L) for i,(t,q) in enumerate(seg)]; res=[]
    with Pool(np) as pool:
        for o,ini,f1 in pool.imap_unordered(trecho,T): res+=o; print(ini,f1,len(o),flush=True)
    res.sort(); open(saida,'w').writelines('%d\tmapa %d\tform %d\t%s\n'%(x,m,f,', '.join(ms)) for x,m,f,ms in res); print('FIM',len(res),flush=True)
