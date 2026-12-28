S.abre('var_coin2'); refresh(); S.G['pare']=1; print(q_(andar,(14,6),100),pos(),E.r8(0x56F))
for d in ('UP','DOWN','LEFT','RIGHT'):
    if E.r8(0x56F)>=2: break
    E.press(d,2,8)
    if pos()!=(14,6): q_(andar,(14,6),60)
    E.press('A',4,50); print(d,pos(),E.r8(0x56F),hex(E.r16(0xD0)),idle())
S.G['pare']=0
if E.r8(0x56F)>=2:
    print(q_(segue,6000,[1]) ,mode(),mapid(),av())
    for x,y in ((84,60),(90,60),(80,70),(100,90),(84,113),(60,40)):
        p=q_(pousa,x,y); print(x,y,str(p)[:80],mode(),wpos(),mapid())
        if mode()=='mundo': break
    if mode()=='mundo': print(salva('var_coin3'),ORDER)
E.draw(); E.shot(RUN+'/r0.png')
