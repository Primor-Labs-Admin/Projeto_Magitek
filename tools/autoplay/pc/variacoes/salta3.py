T3=[]
def salta3(a,b,alvos,seg=100,maxl=9999):
    """Veldt com o Gau: se a formacao tem rage novo, Leap; com o Gau e sem novidade, foge; sem o Gau, vence as lutas ate ele voltar. Derrota (rages somem) volta a foto de antes"""
    t0=_time.time(); H=[]; k=0; n0=len(rages()); der=0
    while _time.time()-t0<seg and k<maxl and alvos-rages():
        refresh(); tem=11 in ORDER; st=foto_estado(); r0=len(rages())
        if not ate_luta(a,b): return 'sem luta',wpos(),H
        if tem:
            VF={x for x in range(512) if E.r8(0x1DDD+x//8)>>(x&7)&1 and any(m in alvos and m not in rages() for m in forma_mons(x))}
            for z in range(24):
                f=E.r16(0x11E0)
                if f in VF or f//8 not in {x//8 for x in VF}: break
                T3.append(f); volta_estado(st); refresh(); E.run(0,7+11*z)
                if z%2: E.run('B',4); E.run(0,5+z)
                if not ate_luta(a,b): break
        k+=1; f=E.r16(0x11E0); novo=[m for m in forma_mons(f) if m in alvos and m not in rages()]; ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; tipo='.'
        if tem and novo:
            s=var_menu(11,6000); tipo='L'
            if s is not None and sel(s,1):
                E.press('A',4,20); E.press('A',4,20)
                for i in range(200):
                    if not inbattle(): break
                    E.run(0,20)
        elif tem or 'Cactrot' in mons() or 'Intangir' in mons() or f==210 or der and k%2:
            tipo='f'; f0=E.frames
            while inbattle() and E.frames-f0<5000: E.run('L+R',30)
        if inbattle():
            with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
        E.run(0,60)
        if not idle() and mode(4)!='mundo': segue(3000)
        refresh()
        if len(rages())<r0 or mapid() not in (0,1) or abs(wpos()[0]-a[0])>4 or not any(hp(c)[0] for c in ORDER):
            der+=1; volta_estado(st); refresh(); E.run(0,40+31*der); H.append((f,'X',r0)); k-=1
            if der>12: return 'derrotas demais',H
            continue
        H.append((f,tipo,len(rages())))
        if any(hp(c)[0]<.55*hp(c)[1] for c in ORDER):
            with _cl.redirect_stdout(_io.StringIO()): cuida(.8)
        if any(mp(c)<.25*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER if c<12) or any(hp(c)[0]==0 for c in ORDER):
            with _cl.redirect_stdout(_io.StringIO()):
                for c in ORDER:
                    if hp(c)[0]==0: usa('Fenix Down',c)
                descansa()
    return k,len(rages())-n0,'novos; total',len(rages()),H,11 in ORDER,E.frames
S.G['salta3']=salta3
