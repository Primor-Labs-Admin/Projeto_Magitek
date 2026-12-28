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
lores=lambda:{i for i in range(24) if E.r8(0x1D29+i//8)>>(i%8)&1}

def cura_ou_defende(s,d):
    f=bhp(); L=lista_magia(s) if d<12 else {}
    mortos=[i for i in range(4) if f[i]==0]
    if mortos and L.get(SP.index('Life 2')) is not None and faz(d,s,('magia','Life 2',mortos[0])) is not False: return 'life'
    for sp in ('Cure 3','Cure 2'):
        if L.get(SP.index(sp)) is not None and min(x for x in f if x)<(3300 if len(vivo_())==1 else 2300): faz(d,s,('magia',sp)); return sp
    faz(d,s,('defende',)); return 'def'
def gt(seg=850):
    t0=_time.time(); S.abre('var_hidon0'); refresh(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; st=foto_estado()
    for t in range(60):
        if _time.time()-t0>seg: return 'tempo'
        volta_estado(st); E.run(0,1+41*t); v=set(); u=None; f0=E.frames; H=[]
        while inbattle() and E.frames-f0<30000:
            x=E.r8(0x3410)
            if x!=255 and x!=u: v.add(x); u=x
            if 161 in v:
                E.run(0,260); break
            if menu_slot() is None: E.run(0,3); continue
            s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s); V=vivo_(); f=bhp()
            pq=[m for m in V if MONS[mon_em(m)]=='Hidonite']; r=None
            if pq and d<12 and min(f)>1500 and (sum(x>2500 for x in f)>2 or d in (0,6)):
                for sp in ('Ice 3','Bolt 3','Fire 3'):
                    if lista_magia(s).get(SP.index(sp)) is not None and b_magia_em(s,sp,0,1<<pq[0]): r=(sp,pq[0]); break
            if r is None: r=cura_ou_defende(s,d)
            H.append((d,r,f)); E.run(0,20)
        print(t,161 in v,bhp(),mhp(),flush=True)
        if 161 in v and bhp()[ORDER.index(7)]>0:
            print(salva('var_gt_visto'))
            with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](boss=True,maxf=40000)
            E.run(0,100); q_(segue,4000); refresh(); print(sorted(lores()),mode(),mapid(),[hp(c) for c in ORDER])
            if 22 in lores(): return salva('var_gt_aprendeu')
print(gt())
