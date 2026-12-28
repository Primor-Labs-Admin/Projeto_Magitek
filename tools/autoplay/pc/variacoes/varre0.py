def varre(base,seg=150,maxd=4):
    t0=_time.time(); A=alvos_que_faltam(); S.abre(base); refresh(); blocked.clear(); fila=[(0,foto_estado())]; vis=set(); feito=set(); H=[]; salas=0
    while fila and _time.time()-t0<seg:
        d,st=fila.pop(0); volta_estado(st); refresh(); blocked.clear(); r=regiao(); k=(mapid(),min(r) if r else pos())
        if k in vis: continue
        vis.add(k); salas+=1; m=mapid()
        for rot,mm,tipo,n,xy in A:
            if mm!=m or (mm,tipo,n,xy) in feito: continue
            if tipo=='npc' and not any(q[0]==n for q in npcs()): continue
            volta_estado(st); refresh(); S.G['pare']=1
            try:
                if tipo=='npc': ok=fala2(n)
                else:
                    if not any((xy[0]+i,xy[1]+j) in r for i,j in ((0,0),(0,1),(1,0),(-1,0),(0,-1))): continue
                    q_(andar,xy,120); ok=True
                    if idle(): E.press('UP',3,10); E.press('A',4,40)
                if mode()!='menu' and not idle() and E.r8(0x56F)<2: q_(cena,3000)
                E.run(0,30); S.G['pare']=0
                if mode()=='menu': feito.add((mm,tipo,n,xy)); H.append((rot,grava_loja(base)))
                elif E.r8(0x56F)>=2 and E.r8(0xBA): feito.add((mm,tipo,n,xy)); h=[]; congela(h); H.append((rot,len(h)))
                else: H.append((rot,'nada',ok,hex(E.r16(0xD0))))
            except Exception as e:
                if 'Interr' in repr(e): raise
                H.append((rot,repr(e)[:60]))
            finally: S.G['pare']=0
            print('  ',base,m,H[-1],flush=True)
        if d>=maxd: continue
        volta_estado(st); refresh(); L=[e for e in saidas() if e[2] not in (0,1,511)]
        for e in L:
            volta_estado(st); refresh(); a=pos()
            try: q_(entra,e[0],e[1])
            except Exception as x:
                if 'Interr' in repr(x): raise
                continue
            E.run(0,30)
            if not idle(): q_(segue,3000)
            if mapid()!=m or abs(pos()[0]-e[0])+abs(pos()[1]-e[1])>2: fila.append((d+1,foto_estado()))
    return base,'salas',salas,'na fila',len(fila),H,int(_time.time()-t0)
