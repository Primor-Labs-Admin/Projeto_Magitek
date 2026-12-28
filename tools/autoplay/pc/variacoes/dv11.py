def des6(base,c,seg=100,sem=0,ajuda=True):
    """o teste do ataque desesperado usa o primeiro sorteio do comando Fight: T[BE+1]&15==0. Varia a espera antes de confirmar (veneno/regen gastam sorteios) e, entre rodadas, as ajudantes agem"""
    q,n=DES[c]; nome='Ataque desesperado '+n; _rnd.seed(sem)
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    t0=_time.time(); S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; H=[]
    i=ORDER.index(c); quase=lambda: E.r8(0x3EE5+2*i)&2 and bhp()[i]>0 and inbattle(); fila=[foto_estado()]; nt=0; vis=set(); motivo=[]
    tem=lambda a,s: a<12 and E.r8(0x1A6E+54*a+SP.index(s))==255
    while fila and _time.time()-t0<seg:
        st=fila.pop(_rnd.randrange(len(fila))); volta_estado(st)
        while menu_slot() is None and inbattle(): E.run(0,4)
        s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s)
        if d==c and quase():
            q0=0; u=E.r8(0xBE)
            for z in range(120):
                E.run(0,5); x=E.r8(0xBE); q0=q0+1 if x==u and E.r8(0x3A7D)==255 else 0; u=x
                if q0>=4: break
            if menu_slot()!=s or not quase(): continue
            r0=foto_estado()
            for e in (0,_rnd.randrange(8,60),_rnd.randrange(60,150)):
                volta_estado(r0); E.run(0,e)
                if menu_slot()!=s or not quase(): break
                sel(s,[E.r8(0x202E+12*s+3*q) for q in range(4)].index(0)); E.press('A',4,14); E.press('A',4,0); a=E.r8(0xBE); ok=False; nt+=1
                for z in range(700):
                    E.run(0,1); x=E.r8(0xBE)
                    if E.r8(0x3F2F)>>i&1: ok=True; break
                    if E.r8(0x3A7C)==0 and x!=a: vis.add((a+1)&255); break
                    a=x
                else: motivo.append((E.r8(0x3A7C),E.r8(0x3A7D),bhp()[i]))
                if ok: g=var_corre(900); return grava_var(nome,base,'golpe %d, espera %d, vistos %s'%(q,e,g)),nt,bhp(),mhp()[:3],g
            volta_estado(r0)
        V=vivo_()
        if not V: continue
        mg=[x for x in ('Slow','Sleep','Scan','Mute','Stop') if tem(d,x)] if d!=c and d<12 else []
        if mg and not all(E.r8(0x3EF8+8+2*m)&0x10 for m in V) and tem(d,'Stop'): mg=['Stop']
        st=foto_estado()
        for m in _rnd.sample(mg,min(2,len(mg))) or [None]:
            volta_estado(st)
            if m is None: faz(d,s,('defende',)); E.run(0,16)
            elif not b_magia_em(s,m,0,1<<V[0]): continue
            else: E.run(0,16)
            if quase(): fila.append(foto_estado())
        fila=fila[-16:]
    return 'nao saiu',nt,len(vis),sorted(vis),[b for b in vis if T_[b]&15==0],motivo[-5:],bhp(),len(fila)
S.G['des6']=des6
