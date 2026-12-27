import ctypes as _C
"""atravessa a torre do Kefka com 3 grupos (estatuas e Guardian ja vencidos, chaves zeradas), seguindo torre-rastro-20261224.txt"""
def est(): return mapid(),pos(),E.r8(0x1A6D)
def morto():
    n=len([1 for i in range(4) if E.r8(0x3ED8+2*i)<16]); return n>0 and all(h==0 for h in bhp()[:n])
if not hasattr(S,'bf_torre0'): S.bf_torre0=S.G['bfight']
FOGE=[1]
def bf_seguro(*a,**k):
    """foge (ate 1500 quadros); se nao der, luta; derrota volta ao comeco da luta com outra espera"""
    if not inbattle(): return S.bf_torre0(*a,**k)
    st=foto_estado(); nm=mons(); m0=mapid(); r=None
    for t in range(5):
        if t: volta_estado(st); E.run(0,13*t)
        f0=E.frames
        if FOGE[0] and t<3 and not set(nm)&{'Guardian','Doom','Goddess','Poltrgeist'}:
            while inbattle() and E.frames-f0<(1500,900,2500,300)[t] and not morto(): E.run('L+R',20)
            if inbattle() and morto(): open(VARDIR+'torre3.log','a').write('fugindo morreu %s %d\n'%(nm,t)); continue
        if inbattle():
            S.G['plano']=S.G['plano_q']=pl_chefao if t%2 or set(nm)&{'Guardian','Doom','Goddess','Poltrgeist'} else pl_torre
            r=S.bf_torre0(maxf=40000)
        E.run(0,30)
        if mapid()==m0 and any(E.r16(0x1609+37*c) for c in ORDER): return r
        open(VARDIR+'torre3.log','a').write('%s derrota %s %s mapa %d grupo %s\n'%(_time.strftime('%H:%M:%S'),nm,t,mapid(),ORDER))
    return r
S.G['bfight']=bf_seguro
def solta(n=80):
    for z in range(n):
        if inbattle() or mode(4)=='batalha':
            E.run(0,40)
            if inbattle(): S.G['bfight'](maxf=40000)
            E.run(0,60); continue
        if idle():
            E.run(0,16)
            if idle(): break
        E.press('A',2,16)
    refresh()
    if any(hp(c)[0]<.6*hp(c)[1] for c in ORDER): q_(cuida,.8)
def Pp(x,y):
    """entra pela porta (x,y)"""
    a=est()
    for k in range(9):
        r=q_(entra,x,y); solta(); b=est()
        if b[0]!=a[0] or (abs(b[1][0]-x)+abs(b[1][1]-y)>4 and abs(b[1][0]-a[1][0])+abs(b[1][1]-a[1][1])>6): break
    ok=b[0]!=a[0] or (abs(b[1][0]-x)+abs(b[1][1]-y)>4 and abs(b[1][0]-a[1][0])+abs(b[1][1]-a[1][1])>6)
    if b[2]!=a[2]: raise RuntimeError('grupo mudou (derrota)')
    print('  P',(x,y),a,'->',b,'ok' if ok else 'FALHOU %s'%str(r)[:80],[hp(c)[0] for c in ORDER],flush=True)
    if not ok: raise RuntimeError('porta %s'%str((x,y)))
def Cc(x,y):
    """anda ate a casa (x,y)"""
    a=est()
    for k in range(6):
        m0=mapid(); S.G['evita']=S.G['avoid']={(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() for i in range(e[2])}
        try: r=q_(andar if k%2==0 else corre_,(x,y))
        finally: S.G['evita']=S.G['avoid']=set()
        solta()
        if mapid()!=m0: break
        if pos()==(x,y): break
    print('  C',(x,y),a,'->',est(),flush=True)
    if E.r8(0x1A6D)!=a[2]: raise RuntimeError('grupo mudou')
    if pos()!=(x,y): raise RuntimeError('casa %s %s'%((x,y),r))
def Gg(n):
    r=gr(n); solta(); print('G',n,est(),flush=True)
_Pp=Pp; _Cc=Cc
def refaz_(f):
    def g(x,y):
        a=est(); st=foto_estado()
        for t in range(12):
            if t: volta_estado(st); refresh(); E.run(0,29*t); print('  refaz',t,flush=True)
            try: return f(x,y)
            except RuntimeError as e:
                if est()[2]==a[2] and mapid()!=5: raise
        raise RuntimeError('derrotas demais')
    return g
Pp=refaz_(_Pp); Cc=refaz_(_Cc)
def anda_(d,n):
    for k in range(n): E.run(d,16); E.run(0,30); solta()
    print('  anda',d,est(),flush=True)
def passos(l,x=None):
    """passos exatos (U D L R); cada um repete ate a posicao mudar"""
    m=mapid()
    for d in l:
        a=pos()
        if mapid()!=m: break
        for k in range(8):
            E.run({'U':'UP','D':'DOWN','L':'LEFT','R':'RIGHT'}[d],10); E.run(0,14); solta()
            if pos()!=a or mapid()!=m: break
    if mapid()!=m or pos()==(90,7): E.run(0,90); solta(); E.run(0,30)
    print('  passos',l,est(),flush=True)
    if x and pos()!=x: raise RuntimeError('passos %s'%(x,))
def empurra():
    """peso na frente (para baixo): vira e aperta A"""
    E.run('DOWN',6); E.run(0,6); E.press('A',5,60); solta()
def bit(*b): print('   bits',{hex(x):E.r8(0x1E80+x//8)>>(x%8)&1 for x in b},flush=True)
def alavanca(d,b,n=6):
    for k in range(n):
        E.run(d,3); E.run(0,6); E.run('A',8); E.run(0,40); solta()
        if E.r8(0x1E80+b//8)>>(b%8)&1: break
    bit(b)
TRECHOS=[
 ('a',lambda:(Gg(1),Pp(18,20),Pp(21,19),Pp(32,50),Pp(6,48))),
 ('b',lambda:(Gg(2),Pp(39,27),Pp(5,60),Pp(81,60),Pp(109,8),Cc(5,12),anda_('UP',4),Pp(0,7),Pp(17,50),passos('LLDDD',(87,12)),bit(0x62))),
 ('c',lambda:(Gg(1),Pp(85,19),Pp(31,27),Pp(57,54),Cc(27,53))),
 ('d',lambda:(Gg(2),passos('UUURRR'),Pp(23,47),Pp(52,2),Pp(77,31),Pp(55,40),Cc(4,12),bit(0x2c8))),
 ('e',lambda:(Gg(3),passos('DLD'),Pp(48,36),Pp(39,58),Pp(52,47),Pp(30,12),Cc(8,14),anda_('UP',1),Pp(28,28),Pp(29,57),Cc(34,53),alavanca('LEFT',0x7f))),
 ('f',lambda:(Gg(1),Pp(29,36))),
 ('g',lambda:(Gg(3),Pp(37,51),Pp(52,2),q_(cuida,.95),Pp(87,31),q_(cuida,.95))),
 ('g2',lambda:(Gg(3),Pp(63,40),Cc(12,12),bit(0x80,0x2cc))),
 ('h',lambda:(Gg(1),Pp(8,11),passos('U'*10,(39,9)),passos('LLLL',(35,9)),bit(0x65),passos('D'*8),Pp(35,18),Gg(2),passos('DDDDD',(4,17)),Gg(1),empurra(),passos('D',(4,7)),bit(0x63),Gg(3),passos('DDDDD',(12,17)))),
 ('i',lambda:(Gg(2),Pp(8,11),passos('U'*10,(39,9)),passos('RRRR',(43,9)),bit(0x66),passos('D'*8),Pp(43,18),empurra(),passos('D',(12,7)),bit(0x64))),
 ('j',lambda:(Gg(3),Pp(8,11),passos('U'*10,(39,9)),bit(0x2cd))),
 ('k',lambda:(Gg(1),Pp(4,5),passos('U'*11,(35,6)),bit(0x2c5))),
 ('l',lambda:(Gg(2),Pp(12,5),passos('U'*11,(43,6)),bit(0x67,0x71))),
 ('m',lambda:(Gg(3),q_(cuida,.95),passos('UUUUU'),q_(cuida,.95),chefe3('UUUU',0xbc))),
 ('n',lambda:(Gg(1),passos('D'*11),Pp(35,18),Gg(3),passos('DDDDD') if mapid()==291 else 0,Pp(12,17) if mapid()==291 else 0,passos('D'*15),Pp(39,20) if mapid()==355 else 0,empurra(),passos('D',(8,6)),bit(0xd0))),
 ('o',lambda:(Gg(1),Pp(2,5),Pp(31,8),Pp(6,9),q_(cuida,.95),salva_('o1'),Cc(64,14),chefe3('UUU',0x72))),
 ('p',lambda:(Gg(2),passos('D'*11),Pp(43,18),Pp(14,5),Pp(47,8),Pp(18,9),q_(cuida,.95),Cc(12,34),chefe3('UUU',0x73))),
 ('q',lambda:(Gg(3),Pp(8,4),passos('U'*15) if mapid()==355 else 0,Pp(12,4),Pp(33,32),q_(cuida,.95),salva_('q1'),chefe3('',0x74))),
 ('q2',lambda:(Gg(3),Cc(30,18),chefe3('UUUUU',0x74))),
 ('r',lambda:(Gg(3),passos('U'*9),E.run(0,60),solta(),Pp(82,46),Gg(1),passos('L') if pos()[0]==65 else 0,passos('U'*12),Gg(2),passos('U'*12))),
]
def salva_(x): print('  ',salva(PRE_[0]+'_'+x),est(),flush=True)
PRE_=['']
def chefe3(l,b):
    """anda pela direcao l ate a luta do chefe (se ainda viver) e confere a marca b"""
    for d in l:
        if E.r8(0x1E80+b//8)>>(b%8)&1 and b!=0xbc: break
        E.run({'U':'UP','D':'DOWN','L':'LEFT','R':'RIGHT'}[d],16); E.run(0,20); solta()
    print('  chefe',est(),[hp(c) for c in ORDER],flush=True); bit(b)
def torre(pre,seg=500):
    S.G['bfight']=bf_seguro
    try: return _torre(pre,seg)
    finally: S.G['bfight']=S.bf_torre0; S.G['plano']=pl_torre; S.G['plano_q']=None
def _torre(pre,seg):
    """continua do ultimo trecho pronto"""
    t0=_time.time(); i=0; PRE_[0]=pre
    while i<len(TRECHOS) and _os.path.exists(RUN+'/pontos/%s_%s.zip'%(pre,TRECHOS[i][0])): i+=1
    S.abre('%s_%s'%(pre,TRECHOS[i-1][0]) if i else pre+'0'); refresh()
    for n,f in TRECHOS[i:]:
        if _time.time()-t0>seg: return 'tempo',n
        print('== trecho',n,flush=True)
        try: com_ramos(f)()
        except RuntimeError as e:
            print('PAROU',n,e,est()); planta(max(0,pos()[0]-30),max(0,pos()[1]-22),pos()[0]+30,pos()[1]+22); print(alc()); return 'parou'
        print(salva('%s_%s'%(pre,n)),flush=True)
    return 'fim'
