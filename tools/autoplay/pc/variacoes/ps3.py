for b in ('volta_ini_trem1','volta_ini_trem3'):
    S.abre(b); refresh(); T=[(t[0],t[1]) for t in triggers() if t[1]==8]; r=regiao(); print(b,pos(),T,[t for t in T if t in r])
    for t in T:
        if t not in r: continue
        S.abre(b); refresh(); blocked.clear(); q_(andar,t,80); E.run(0,60); (q_(segue,3000) if not idle() else 0); E.run(0,40); refresh()
        if mapid()!=142: print(b,t,mapid(),pos(),mode(),[n for n in npcs() if n[0]>15],[(q[0],q[1]) for q in triggers()][:10],flush=True)
