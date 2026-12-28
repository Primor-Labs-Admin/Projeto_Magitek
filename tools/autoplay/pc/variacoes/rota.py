def rota(alvo,seg=100,maxd=8,proib=(0,1,511)):
    """busca em largura pelas salas (saidas alcancaveis a pe) ate o mapa alvo; luta no caminho; deixa o jogo la"""
    t0=_time.time(); fila=[(0,(),foto_estado())]; vis=set(); H=[]
    while fila and _time.time()-t0<seg:
        d,cam,st=fila.pop(0); volta_estado(st); refresh(); blocked.clear(); r=regiao(); k=(mapid(),pos())
        if k in vis: continue
        vis.add(k); m=mapid(); L=[e for e in saidas() if e[2] not in proib]; L.sort(key=lambda e:e[2]!=alvo)
        for e in L:
            volta_estado(st); refresh()
            for t in range(6):
                try: q_(entra,e[0],e[1])
                except Exception as x:
                    if 'Interr' in repr(x): raise
                E.run(0,30)
                if not idle() or inbattle(): q_(segue,20000); refresh(); 
                if mapid()!=m or abs(pos()[0]-e[0])+abs(pos()[1]-e[1])>9 and t>2: break
                if mapid()==5: break
            if mapid()==5: continue
            if any(hp(c)[0]<.5*hp(c)[1] for c in ORDER): q_(cuida,.8)
            if mapid()==alvo: return True,cam+((m,e[0],e[1]),),pos()
            H.append((m,e[:2],mapid(),pos())); fila.append((d+1,cam+((m,e[0],e[1]),),foto_estado()))
    return False,H[-25:],len(vis),len(fila)
S.G['rota']=rota
