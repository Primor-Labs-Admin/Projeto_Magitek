# leva o grupo do Strago ao Veldt e procura quem usa os lores que faltam: Enuo (CleanSweep), Mover (Big Guard), Muus e Junk (Pep Up)
ALVOF={306:2,307:2,429:6,241:18,242:18,243:18,401:18,529:18}
lores=lambda:{i for i in range(24) if E.r8(0x1D29+i//8)>>(i%8)&1}
def lv_ida():
    if _os.path.exists(RUN+'/pontos/var_dv2_mundo.zip'): return 'ja'
    S.abre('var_g2_nave'); refresh(); PEND.clear(); q_(porta,(17,43)); q_(decola); print(pousa(221,102)); E.run(0,100); refresh(); print(ORDER,slots_(7))
    return salva('var_dv2_mundo') if mode()=='mundo' and abs(wpos()[0]-221)<4 else 'nao pousou'
def espera_lore(l,seg=60):
    """so defende ate o inimigo usar o lore l (golpe 139+l); devolve se viu"""
    t0=_time.time(); q=0x8B+l; v=set(); u=None
    while inbattle() and _time.time()-t0<seg:
        x=E.r8(0x3410)
        if x!=255 and x!=u: v.add(x); u=x
        if q in v: E.run(0,300); return True,v
        if menu_slot() is not None:
            s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s); f=bhp()
            if any(0<h<900 for h in f) and lista_magia(s).get(SP.index('Cure 2')): faz(d,s,('magia','Cure 2'))
            else: faz(d,s,('defende',))
        E.run(0,3)
    return False,v
def lv(base,seg=500):
    t0=_time.time(); S.abre(base); refresh(); n=0; ult=base
    while _time.time()-t0<seg:
        falta={429,537,539} if 6 not in lores() else set()
        if not falta: break
        if not ate_luta((221,102),(222,102)): print('sem luta',wpos(),mode()); break
        n+=1; f=E.r16(0x11E0); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
        if f in falta:
            st=foto_estado(); b0=S.G.get('nbase',0)
            for t in range(4):
                volta_estado(st); E.run(0,1+37*t); r=espera_lore(ALVOF[f],70); print('alvo',f,mons(),r,flush=True)
                if not r[0]: continue
                if inbattle():
                    with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
                E.run(0,60)
                if not idle() and mode(4)!='mundo': segue(3000)
                refresh(); 
                if ALVOF[f] in lores(): ult='var_lv_%d'%E.frames; print('APRENDEU',ALVOF[f],salva(ult),flush=True); break
            else: volta_estado(st)
        if inbattle():
            f0=E.frames
            while inbattle() and E.frames-f0<4000: E.run('L+R',30)
            if inbattle():
                with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
        E.run(0,60)
        if not idle() and mode(4)!='mundo': segue(3000)
        refresh()
        if mode()!='mundo' or abs(wpos()[0]-221)>4: print('derrota, volto',flush=True); S.abre(ult); refresh(); E.run(0,40+n); continue
        if any(hp(c)[0]<.7*hp(c)[1] for c in ORDER):
            with _cl.redirect_stdout(_io.StringIO()): cuida(.8)
        if n%30==0: ult='var_lvm_%d'%E.frames; salva(ult)
        if n%30==0: print(n,f,E.frames,[hp(c)[0] for c in ORDER],sorted(lores()),flush=True)
    return n,ult,sorted(lores()),salva('var_lvf_%d'%E.frames)
S.G.update(espera_lore=espera_lore)
print(lv('var_lv_17197533'))
