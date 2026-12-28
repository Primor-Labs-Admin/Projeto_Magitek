exec(open(VARDIR+'dv2.py').read().split('for n in (1,3)')[0])
if not _os.path.exists(RUN+'/pontos/var_dv3b_mundo.zip'):
    S.abre('var_dv3_mundo'); refresh(); print(reliquia(10,0,'Earrings') if slots_(10)[4]=='Moogle Charm' else '',slots_(10)); E.run(0,60); print(wpos(),mode(),salva('var_dv3b_mundo'))
def fraca3(seg=60,nmax=30):
    if _os.path.exists(RUN+'/pontos/var_dv3_luta.zip'): return 'ja'
    S.abre('var_dv3b_mundo'); refresh(); t0=_time.time(); H=[]
    while _time.time()-t0<seg:
        if not ate_luta((221,102),(222,102)): return 'sem luta',wpos(),mode(),H
        f=E.r16(0x11E0); ms=forma_mons(f); lv=[E.rom[0xF0000+32*m+16] for m in ms]; H.append((f,[MONS[m] for m in ms],lv))
        if max(lv)<=nmax: return salva('var_dv3_luta'),H
        f0=E.frames
        while inbattle() and E.frames-f0<4000: E.run('L+R',30)
        if inbattle():
            with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
        E.run(0,60)
        if not idle() and mode(4)!='mundo': segue(3000)
        refresh()
    return 'tempo',H
print(fraca3())
def prep(n,alvos,seg=100):
    """segura os inimigos com Stop e baixa a vida dos alvos com Demi, ate todos ficarem abaixo de 1/8 e o relogio da luta passar de 3"""
    if _os.path.exists(RUN+'/pontos/var_dv%d_des.zip'%n): return 'ja'
    S.abre('var_dv%d_luta'%n); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; t0=_time.time(); H=[]; vez=0
    tem=lambda c,s: c<12 and E.r8(0x1A6E+54*c+SP.index(s))==255
    quase=lambda c: E.r8(0x3EE5+2*ORDER.index(c))&2
    while _time.time()-t0<seg and inbattle():
        falta=[c for c in alvos if not quase(c)]
        if not falta and E.r8(0x3A3F)>=3: return salva('var_dv%d_des'%n),bhp(),mhp(),E.r8(0x3A3F),H
        if menu_slot() is None: E.run(0,6); continue
        s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s); vivos=[m for m in range(6) if mon_em(m) is not None]
        parado=all(E.r8(0x3EF8+8+2*m)&0x10 for m in vivos); vez+=1
        if tem(d,'Stop') and not parado and vez<3: a=('magia','Stop'); r=faz(d,s,a)
        elif falta and tem(d,'Demi'): a=('demi',falta[vez%len(falta)]); r=b_magia_amigo(s,'Demi',ORDER.index(a[1]))
        else: a=('defende',); r=faz(d,s,a)
        H.append((d,a,bhp())); E.run(0,30)
    return 'nao deu',bhp(),mhp(),E.r8(0x3A3F),H[-8:]
S.G['prep']=prep
print(prep(1,[0,1,6],80)); print(prep(3,[10,3,12],80))
