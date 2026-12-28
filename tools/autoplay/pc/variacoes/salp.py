def salp(m,xy=None,n=7):
    """sai do mapa atual para o mapa m pela saida alcancavel (saidas()); xy escolhe qual; luta no caminho"""
    a=(mapid(),pos()); m0=mapid()
    for t in range(n):
        refresh(); blocked.clear(); L=[e for e in saidas() if e[2]==m and (xy is None or abs(e[0]-xy[0])+abs(e[1]-xy[1])<5)]
        if not L:
            for d in ('DOWN','UP','LEFT','RIGHT'): E.run(d,18); E.run(0,20); refresh(); 
            if mapid()==m and mapid()!=m0: break
            continue
        q_(entra,L[0][0],L[0][1]); E.run(0,40)
        if not idle() or inbattle(): q_(segue,20000)
        if mapid()==m and (m!=m0 or pos()!=a[1] and abs(pos()[0]-L[0][0])+abs(pos()[1]-L[0][1])>4): break
    E.run(0,30); refresh(); return mapid()==m,mapid(),pos()
S.G['salp']=salp
