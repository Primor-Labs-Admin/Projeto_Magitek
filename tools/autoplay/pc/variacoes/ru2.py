if not _os.path.exists(RUN+'/pontos/var_gru.zip'):
    S.abre('var_veldt21073276'); refresh(); a=mp(6); abre_menu(1); cur(ORDER.index(6)); E.press('A',4,60); cur(1); E.press('A',4,60)
    l=list(E.mem(0x9D89,54)); i=l.index(SP.index('Cure 2')); cur(i,2); E.press('A',4,50); cur(ORDER.index(11))
    for k in range(6): E.press('A',4,70)
    fecha(); print('PM',a,mp(6),slots_(6)[:2])
    for t in range(14):
        if not ate_luta((221,102),(222,102)): break
        ORDER[:]=[E.r8(0x3ED8+2*q) for q in range(4)]
        s=var_menu(6) if 6 in ORDER and 0 in ORDER else None; print(mons(),mhp()[:5],s)
        if s is not None and sum(mhp()[:6])>1200: print(salva('var_gru')); break
        with _cl.redirect_stdout(_io.StringIO()):
            f0=E.frames
            while inbattle() and E.frames-f0<5000: E.run('L+R',30)
            if inbattle(): S.G['bfight'](maxf=30000)
            E.run(0,60); refresh()
def runic6(c,s):
    if not ac_cmd(11,0)(6,s): return False
    S.G['mp0']=(s,bpm(s)); E.run(0,30); s2=var_menu(0,3000)
    if s2 is None: return False
    return faz(0,s2,('magia','Fire'))
if _os.path.exists(RUN+'/pontos/var_gru.zip'): print(str(var('Comando Runic absorvendo','var_gru',6,runic6,prova=lambda v,C,I:11 in C and bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500,nota='a Celes absorve o Fire da Terra'))[:300],S.G.get('mp0'))
