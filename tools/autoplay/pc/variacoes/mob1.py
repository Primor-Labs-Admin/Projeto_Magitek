S.abre('var_rua_eq_mobliz'); refresh(); print(gil(),[e[:5] for e in exits()])
for m in (157,158,159,160,161,162,163,164):
    pass
for e in saidas():
    if e[2] in (0,1,511): continue
    S.abre('var_rua_eq_mobliz'); refresh(); q_(entra,e[0],e[1]); E.run(0,30); print(e[:3],mapid(),pos(),npcs()[:12],[(t[0],t[1],hex(t[2])) for t in triggers()][:6],flush=True)
