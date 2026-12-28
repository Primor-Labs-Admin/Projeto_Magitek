lores=lambda:{i for i in range(24) if E.r8(0x1D29+i//8)>>(i%8)&1}
if not _os.path.exists(RUN+'/pontos/var_bg0.zip'):
    S.abre('var_veldt28500087'); refresh(); print(wpos(),onde_nave(),178 in rages(),sorted(lores())); print(embarca())
    E.press('X',4,200); segue(3000); refresh(); print(novo_grupo([11,7,6,0]),ORDER); print(decola()); r=pousa(221,102); E.run(0,100); refresh(); q_(cuida,.9); print(mode(),wpos(),ORDER,[hp(c) for c in ORDER],salva('var_bg0'))
S.abre('var_bg0'); refresh(); t0=_time.time(); k=0
while _time.time()-t0<200 and 6 not in lores():
    if not ate_luta((221,102),(222,102)): print('sem luta'); break
    k+=1; ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4) if E.r8(0x3ED8+2*i)<16]; E.run(0,40)
    s=var_menu(11,2500); l=[x for x in E.mem(0x257E,256) if x<255]; print(k,mons(),mhp()[:3],s,bhp(),flush=True)
    if s is None or 178 not in l:
        while inbattle() and _time.time()-t0<200: E.run('L+R',30)
    else:
        r=ac_pos(l.index(178),0,1,2)(11,s); v=False; f0=E.frames
        while inbattle() and E.frames-f0<9000:
            if E.r8(0x3410)==0x91 and not v: v=True; print('Big Guard visto',E.frames,flush=True); f1=E.frames
            if v and E.frames-f1>300: break
            if menu_slot() is not None:
                s2=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s2); faz(d,s2,('defende',))
            E.run(0,2)
        if v: print(salva('var_bg_luta'))
        with _cl.redirect_stdout(_io.StringIO()):
            if inbattle(): S.G['bfight'](maxf=30000)
    E.run(0,60)
    if not idle() and mode(4)!='mundo': q_(segue,3000)
    refresh(); q_(cuida,.7); print(sorted(lores()),mode(),[hp(c)[0] for c in ORDER],flush=True)
if 6 in lores(): print(salva('var_bg1'))
