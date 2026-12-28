S.abre('volta_ini_trem5'); refresh(); print(mapid(),pos(),npcs(),saidas(),[(t[0],t[1],hex(t[2])) for t in triggers()])
for e in saidas():
    S.abre('volta_ini_trem5'); refresh(); q_(entra,e[0],e[1]); E.run(0,40); print(e[:3],mapid(),pos(),mode(),npcs(),flush=True)
