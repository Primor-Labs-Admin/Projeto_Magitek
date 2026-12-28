S.abre('var_lapide2'); refresh(); S.G['pare']=1; q_(andar,(12,40),60); print(pos(),idle(),E.r8(0x56F))
for i in range(6):
    if E.r8(0x56F)>=2: break
    E.press('UP',6,14)
    if idle(): E.press('A',4,40)
    if not idle() and E.r8(0x56F)<2: q_(cena,3000)
    print(pos(),E.r8(0x56F),hex(E.r16(0xD0)))
if E.r16(0xD0)==0x9dc: esc(0); q_(cena,3000)
print(hex(E.r16(0xD0)),E.r8(0x56F))
S.G['pare']=0; H=[]
if E.r8(0x56F)>=2: congela(H)
print(len(H))
