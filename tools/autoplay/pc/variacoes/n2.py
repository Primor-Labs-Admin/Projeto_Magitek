S.abre('var_coin1'); refresh(); print(q_(porta,(10,29))[:2],mapid(),pos()); print(q_(porta,(50,50))[:2],mapid(),pos()); print(q_(porta,(40,10))[:2],mapid(),pos())
S.G['pare']=0; r=q_(andar,(14,7),200); print(r,pos(),mapid(),E.r8(0x56F)); 
S.G['pare']=1; E.run(M['UP'],16); E.run(0,40); print(pos(),E.r8(0x56F),hex(E.r16(0xD0))); S.G['pare']=0
if E.r8(0x56F)<2: E.press('A',4,60); print(E.r8(0x56F),hex(E.r16(0xD0)))
E.draw(); E.shot(RUN+'/r0.png'); print(salva('var_coin2'))
