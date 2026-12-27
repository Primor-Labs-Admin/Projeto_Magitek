def base_lore(nome,ponto,mundo=True,maxn=8):
    if _os.path.exists(RUN+'/pontos/%s.zip'%nome): return 'ja'
    S.abre(ponto); refresh(); PEND.clear()
    for t in range(maxn):
        if mundo: ate_luta((221,102),(222,102))
        else:
            for i in range(400):
                E.run('LEFT' if i//2%2 else 'RIGHT',16); E.run(0,2)
                if inbattle(): break
        E.run(0,100)
        if not inbattle(): return 'sem luta',mapid(),pos(),mode()
        if 7 in [E.r8(0x3ED8+2*i) for i in range(4)] and sum(x for x in mhp()[:6] if x<60000)>2500: return salva(nome),mons(),mhp()
        with _cl.redirect_stdout(_io.StringIO()):
            f0=E.frames
            while inbattle() and E.frames-f0<4000: E.run('L+R',30)
            if inbattle(): S.G['bfight'](maxf=30000)
        E.run(0,60)
        if not idle() and mode(4)!='mundo': q_(segue,3000)
        refresh()
    return 'fracas'
def lore(k,b):
    r=None
    for ex_ in (1,2,3):
        r=var('Lore %02d'%k,b,7,ac_pos(k,1,ex_,1),quer=0x8B+k,maxf=1800)
        if r=='ja existe' or r[0]=='ok': break
    return r
S.G.update(base_lore=base_lore,lore=lore)
