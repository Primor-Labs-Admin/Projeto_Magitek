# acha no Veldt uma luta fraca (nivel ate 20) e guarda var_dvN_luta
def fraca(n,seg=50,nmax=20):
    if _os.path.exists(RUN+'/pontos/var_dv%d_luta.zip'%n): return 'ja'
    S.abre('var_dv%d_mundo'%n); refresh(); t0=_time.time(); H=[]
    while _time.time()-t0<seg:
        if not ate_luta((221,102),(222,102)): return 'sem luta',wpos(),mode(),H
        f=E.r16(0x11E0); ms=forma_mons(f); lv=[E.rom[0xF0000+32*m+16] for m in ms]; H.append((f,[MONS[m] for m in ms],lv))
        if max(lv)<=nmax and 1: return salva('var_dv%d_luta'%n),H
        f0=E.frames
        while inbattle() and E.frames-f0<4000: E.run('L+R',30)
        if inbattle():
            with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
        E.run(0,60)
        if not idle() and mode(4)!='mundo': segue(3000)
        refresh()
    return 'tempo',H
for n in (1,3):
    S.abre('var_dv%d_mundo'%n); refresh(); print(ORDER,[(c,[SP[i] for i in range(54) if E.r8(0x1A6E+54*c+i)==255 and SP[i] in ('W Wind','Demi','Quartr','Scan','Stop','Slow','Sleep')],slots_(c)) for c in ORDER if c<12],wpos()); print(fraca(n),flush=True)
