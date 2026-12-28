def b_magia_em(s,nome,g_=0,m_=0):
    """magia com a mira pedida: g_ = mascara do grupo ($7B7D), m_ = mascara dos inimigos ($7B7E)"""
    i=lista_magia(s).get(SP.index(nome))
    if i is None or not sel(s,2 if E.r8(0x202E+12*s+6)==2 else 1): return False
    E.press('A',4,34)
    for k in range(120):
        r=E.r8(0x8913+s)+E.r8(0x891B+s); c=E.r8(0x8917+s)
        if (r,c)==(i//2,i%2): break
        E.press('RIGHT' if c<i%2 else 'LEFT' if c>i%2 else 'DOWN' if r<i//2 else 'UP',3,9)
    else: volta_menu(); return False
    E.press('A',4,24)
    for k in range(20):
        if (E.r8(0x7B7D),E.r8(0x7B7E))==(g_,m_): E.press('A',4,20); return True
        E.press(('DOWN','RIGHT','UP','LEFT')[(k//4)%4] if m_ else 'RIGHT' if E.r8(0x7B7E) and k<4 else 'DOWN',4,14)
    volta_menu(); volta_menu(); return False
S.G['b_magia_em']=b_magia_em
vivo_=lambda: [m for m in range(6) if mon_em(m) is not None]
def espera_(n=60):
    for z in range(n):
        E.run(0,10)
        if menu_slot() is not None and E.r8(0x3A7D)==255: break
def prep3(n,alvos,suf,seg=100,sobra='Gabbldegak'):
    """deixa so um inimigo fraco, preso com Stop, e baixa a vida dos alvos para menos de 1/8 (sem magias que envenenam)"""
    p='var_dv%d%s_des'%(n,suf)
    if _os.path.exists(RUN+'/pontos/%s.zip'%p): return 'ja'
    S.abre('var_dv%d_luta'%n); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; t0=_time.time(); H=[]
    tem=lambda c,s: c<12 and E.r8(0x1A6E+54*c+SP.index(s))==255
    quase=lambda c: E.r8(0x3EE5+2*ORDER.index(c))&2
    preso=lambda: all(E.r8(0x3EF8+8+2*m)&0x10 for m in vivo_())
    F=['Flare','Pearl','Fire 3','Bolt 3','Ice 3','Fire 2','Bolt 2','Ice 2','Fire','Ice','Bolt']
    while _time.time()-t0<seg and inbattle():
        falta=[c for c in alvos if not quase(c)]
        if not falta and E.r8(0x3A3F)>=3 and preso(): return salva(p),ORDER,bhp(),mhp(),E.r8(0x3A3F),H
        if menu_slot() is None: E.run(0,6); continue
        s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s); ok=False; V=vivo_(); st=foto_estado()
        if d<12 and len(V)>1:
            m=next((m for m in V if MONS[mon_em(m)]!=sobra),V[-1])
            for sp in ('Fire 3','Bolt 3','Ice 3'):
                if tem(d,sp) and b_magia_em(s,sp,0,1<<m): ok=True; H.append((d,sp,'inimigo',m)); espera_(); break
        elif d<12 and not preso() and tem(d,'Stop'):
            ok=b_magia_em(s,'Stop',0,1<<V[0]); H.append((d,'Stop',ok)); espera_()
        elif falta and d<12:
            v0=bhp(); q=max(falta,key=lambda c:v0[ORDER.index(c)]); i=ORDER.index(q); best=None
            for sp in [x for x in F if tem(d,x)]:
                volta_estado(st)
                if b_magia_em(s,sp,1<<i,0) is not True: continue
                for z in range(60):
                    E.run(0,10)
                    if bhp()[i]!=v0[i]: break
                E.run(0,40); v=bhp()
                if v[i]<v0[i]-min(400,v0[i]*.25) and all(v[ORDER.index(c)]>0 for c in alvos): ok=True; H.append((d,sp,q,v)); break
            if not ok and d in (1,4):
                volta_estado(st)
                if b_bate_amigo(s,i) is not False:
                    for z in range(60):
                        E.run(0,10)
                        if bhp()[i]!=v0[i]: break
                    E.run(0,40); v=bhp(); H.append((d,'bate',q,v)); ok=v[i]<v0[i] and v[i]>0
        if not ok: volta_estado(st); faz(d,s,('defende',)); E.run(0,20)
    return 'nao deu',ORDER,bhp(),mhp(),E.r8(0x3A3F),H[-8:]
KS=(1,2,3,4,5,6,7,8)
def des4(base,c,seg=100,sem=0):
    """a partir de prep3: as ajudantes lancam magias leves (o Stop volta quando acaba) e, com a tela parada e o sorteio seguinte bom, ataca"""
    q,n=DES[c]; nome='Ataque desesperado '+n; _rnd.seed(sem)
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    t0=_time.time(); S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; H=[]; vis=set()
    i=ORDER.index(c); quase=lambda: E.r8(0x3EE5+2*i)&2 and bhp()[i]>0 and inbattle(); fila=[foto_estado()]; nt=0; est=0
    tem=lambda a,s: a<12 and E.r8(0x1A6E+54*a+SP.index(s))==255
    while fila and _time.time()-t0<seg:
        st=fila.pop(_rnd.randrange(len(fila))); volta_estado(st); est+=1
        # ajudante: gasta sorteios
        while menu_slot() is None and inbattle(): E.run(0,6)
        s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s)
        if d!=c:
            V=vivo_(); 
            if not V: continue
            pr=all(E.r8(0x3EF8+8+2*m)&0x10 for m in V); mg=[x for x in ('Slow','Sleep','Scan','Mute','Stop') if tem(d,x)]; op=mg if d<12 else []
            if not pr and tem(d,'Stop'): op=['Stop']
            for m in (_rnd.sample(op,min(2,len(op))) or [None]):
                volta_estado(st)
                if m is None: faz(d,s,('defende',))
                elif not b_magia_em(s,m,0,1<<V[0]): continue
                espera_()
                if quase(): fila.append(foto_estado())
            fila=fila[-20:]; continue
        if not quase(): continue
        u=E.r8(0xBE); q0=0
        for z in range(60):
            E.run(0,10); x=E.r8(0xBE); q0=q0+1 if x==u and E.r8(0x3A7D)==255 else 0; u=x
            if q0>=6: break
        if menu_slot() is None or E.r8(0x3ED8+2*(E.r8(0x62CA)&3))!=c or not quase(): continue
        s=E.r8(0x62CA)&3; b=E.r8(0xBE); L=[k for k in KS if T_[(b+k)&255]&15==0]
        if L and b not in vis or not H:
            vis.add(b); nt+=1; r0=foto_estado(); sel(s,0); E.press('A',4,20); E.press('A',4,2); ok=False; tr=[]
            for z in range(400):
                E.run(0,1); x=E.r8(0xBE)
                if not tr or tr[-1][1:]!=(x,E.r8(0x3A7C),E.r8(0x3A7D)): tr.append((z,x,E.r8(0x3A7C),E.r8(0x3A7D)))
                if E.r8(0x3F2F)>>i&1: ok=True; break
                if not inbattle(): break
            if ok: g=var_corre(700); return grava_var(nome,base,'golpe %d, sorteio %d+%s, vistos %s'%(q,b,L,g)),nt,bhp(),mhp()[:3],g,tr
            H.append((b,L,tr[:8])); volta_estado(r0)
        # nao serviu: defende e segue
        faz(c,s,('defende',)); E.run(0,20)
        if quase(): fila.append(foto_estado())
    return 'nao saiu',nt,H[-14:],bhp(),len(fila),est,len(vis),int(_time.time()-t0)
S.G.update(KS=KS,vivo_=vivo_,espera_=espera_,prep3=prep3,des4=des4)
