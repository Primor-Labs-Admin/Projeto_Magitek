"""rota_trem.py INI FIM: refaz e mostra o caminho (mapa, posicoes de virada, aperto de A, falas, lutas)"""
import sys,os,zipfile,json,ctypes as C
sys.path.insert(0,os.environ['AP']); import apd
P=os.environ['AP_RUN']+'/pontos/%s.zip'; ini,fim=sys.argv[1:3]
def log(n): return json.loads(zipfile.ZipFile(P%n).read('log.json'))
srm=zipfile.ZipFile(P%fim).read('inicio.srm'); L=log(fim); e=apd.Emu(srm); l=e.l; l.bench_state_load.argtypes=[C.c_void_p,C.c_uint32]
f0=sum(n for _,n in log(ini)); assert e._give(l.bench_state_load,zipfile.ZipFile(P%ini).read('estado.state'))==1
f=0; x=f0; mp=None; tr=[]; fala=None; lu=0; sw=e.mem(0x1E80,0xE0)
def solta():
    global tr
    if tr: print('   ',' '.join('%d,%d'%p for p in tr)); tr=[]
for m,n in L:
    f+=n
    while x<f:
        k=min(f-x,8); e.run(m,k); x+=k
        b=e.r8(0x3F46) if 0 else 0
        M=e.r16(0x1F64)&0x1ff; p=(e.r8(0xAF),e.r8(0xB0)); 
        if M!=mp: solta(); print('MAPA',M,'quadro',x); mp=M
        if not tr or p!=tr[-1]:
            if len(tr)>1 and ((tr[-1][0]==tr[-2][0]==p[0]) or (tr[-1][1]==tr[-2][1]==p[1])): tr[-1]=p
            else: tr.append(p)
        t=e.r16(0xD0)
        if e.r8(0xBA) and t!=fala: solta(); print('    fala %x em %s'%(t,p)); fala=t
        s=e.mem(0x1E80,0xE0)
        if s!=sw:
            d=[hex(8*i+j)+('+' if s[i]>>j&1 else '-') for i in range(0xE0) for j in range(8) if (s[i]^sw[i])>>j&1]; solta(); print('    bits',d,'em',p,'botao',hex(m)); sw=s
