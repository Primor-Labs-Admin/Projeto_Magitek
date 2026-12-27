V_='var_veldt23064703'
def base_r(nome):
    if _os.path.exists(RUN+'/pontos/%s.zip'%nome): return 'ja existe'
    S.abre(V_); refresh(); a=wpos(); print(a,ORDER,len(rages()))
    for t in range(12):
        if not ate_luta((221,102),(222,102)): return 'sem luta'
        ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
        if 11 in ORDER:
            s=var_menu(11); print(mons(),mhp()[:4],s,bhp())
            if s is not None and sum(mhp()[:6])>1500: return salva(nome)
        with _cl.redirect_stdout(_io.StringIO()):
            if inbattle(): S.G['bfight'](maxf=30000)
            E.run(0,60); segue(3000) if not idle() and mode()!='mundo' else 0; refresh(); cuida(.8)
    return 'nao achei'
print(base_r('var_gr4')); S.abre('var_gr4'); refresh(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; s=var_menu(11); print(s,[E.r8(0x202E+12*s+3*i) for i in range(4)],mons(),mhp()[:6],bhp())
l=list(E.mem(0x257E,256)); print(l[:40],len([x for x in l if x<255]),sorted(rages())[:40]); sel(s,0); E.press('A',4,40); E.draw(); E.shot(RUN+'/r0.png')
