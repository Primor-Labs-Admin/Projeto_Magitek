S.abre('narshe2'); refresh(); print(mapid(),pos(),ORDER,flag(0x6b),saidas(),npcs())
for e in saidas():
    S.abre('narshe2'); refresh(); print(e[:3],str(q_(entra,e[0],e[1]))[:60]); E.run(0,40); (q_(segue,3000) if not idle() else 0); print(mapid(),pos(),mode(),saidas()[:12],flush=True)
