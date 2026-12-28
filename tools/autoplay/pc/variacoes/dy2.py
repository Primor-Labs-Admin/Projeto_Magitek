def busca_sala(base,m,alvo,seg=150,maxd=7):
    """BFS por portas ate a sala do mapa m em que o grupo chega ao lado de 'alvo'; devolve a lista de portas"""
    t0=_time.time(); S.abre(base); refresh(); blocked.clear(); fila=[((),foto_estado())]; vis=set()
    while fila and _time.time()-t0<seg:
        cam,st=fila.pop(0); volta_estado(st); refresh(); blocked.clear(); r=regiao(); k=(mapid(),min(r) if r else pos())
        if k in vis: continue
        vis.add(k); print(len(cam),mapid(),pos(),len(r),[e[:2]+e[2:3] for e in saidas()][:8],flush=True)
        if mapid()==m and any((alvo[0]+i,alvo[1]+j) in r for i,j in ((0,0),(0,1),(1,0),(-1,0),(0,-1))): return cam
        if len(cam)>=maxd: continue
        for e in saidas():
            if e[2] in (0,1,511): continue
            volta_estado(st); refresh(); a=(mapid(),pos())
            try: q_(entra,e[0],e[1])
            except Exception as x: 
                if 'Interr' in repr(x): raise
                continue
            E.run(0,30)
            if not idle(): q_(segue,3000)
            if abs(pos()[0]-e[0])+abs(pos()[1]-e[1])>2 or mapid()!=a[0]: fila.append((cam+(e[:2],),foto_estado()))
    return None
C_=busca_sala('opc_b_dar21',299,(12,39)); print('CAMINHO',C_)
if C_ is not None:
    S.abre('opc_b_dar21'); refresh()
    for x,y in C_: q_(entra,x,y); E.run(0,40); (q_(segue,3000) if not idle() else 0)
    print(mapid(),pos()); q_(andar,(12,41),150); print(pos(),[(t[0],t[1],hex(t[2])) for t in triggers()]); print(salva('var_lapide'))
E.draw(); E.shot(RUN+'/r0.png')
