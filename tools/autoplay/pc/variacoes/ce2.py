for nome,n in (('Cenario Locke primeiro',16),('Cenario Sabin primeiro',17),('Cenario Terra primeiro',18)):
    S.abre('var_cenarios'); refresh(); segue(3000); refresh(); x,y=next((q[1],q[2]) for q in npcs() if q[0]==n)
    m0=mapid(); blocked.clear(); S.G['pare']=1; r=q_(andar,(x,y-1),60); print(nome,pos(),(x,y),idle()); E.press('DOWN',4,12); E.press('A',5,60); S.G['pare']=0
    print('  ',idle(),E.r8(0x56F),hex(E.r16(0xD0)),mapid())
    if E.r8(0x56F)>=2: esc(0)
    f0=E.frames
    while mapid()==m0 and E.frames-f0<6000: E.run(0,110); E.press('A',4,10)
    E.run(0,240); E.draw(); E.shot(RUN+'/ce%d.png'%n); print('  ',mapid(),pos(),hex(E.r16(0xD0)),E.frames-f0)
    if mapid()!=m0: print(grava_var('Historia '+nome,'var_cenarios','escolhido na tela dos tres cenarios; abre no mapa %d'%mapid()),flush=True)
