lores=lambda:{i for i in range(24) if E.r8(0x1D29+i//8)>>(i%8)&1}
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

def gt(seg=70):
    S.abre('opc_b_ebot5'); refresh(); print(ORDER,pos(),npcs(),[hp(c) for c in ORDER],sorted(lores()))
    t1=_time.time()
    while _time.time()-t1<60:
        if inbattle():
            E.run(0,60)
            if E.r16(0x11E0)==464: break
            with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
            E.run(0,60); continue
        if not idle():
            if E.r8(0x56F)>=2 and E.r8(0xBA): print('pergunta',hex(E.r16(0xD0)),E.r8(0x56F)); esc(0)
            else: E.press('A',4,20)
            continue
        refresh()
        if any(hp(c)[0]<.8*hp(c)[1] for c in ORDER): q_(cuida,.9)
        if pos()[1]>6: E.run('UP',16); E.run(0,4)
        else: E.press('UP',4,8); E.press('A',4,30)
    print(inbattle(),pos(),E.r16(0x11E0),mons(),[hp(c) for c in ORDER])
    if E.r16(0x11E0)!=464 or not inbattle(): E.draw(); E.shot(RUN+'/gt.png'); return
    print(salva('var_hidon0'))
    E.run(0,100); st=foto_estado(); t0=_time.time()
    for t in range(6):
        if _time.time()-t0>seg: break
        volta_estado(st); E.run(0,1+41*t); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; r=espera_lore(22,40); print(t,r,mons(),bhp(),flush=True)
        if r[0] and bhp()[ORDER.index(7)]>0: 
            print(salva('var_gt_visto')); 
            with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](boss=True,maxf=40000)
            E.run(0,100); q_(segue,4000); refresh(); print(sorted(lores()),mode(),mapid(),[hp(c) for c in ORDER])
            if 22 in lores(): print(salva('var_gt_aprendeu')); return
print(gt())
