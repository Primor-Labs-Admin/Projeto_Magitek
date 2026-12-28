S.abre('var_liga'); E.run(0,1500); E.press('A',4,300); E.press('UP',4,30); E.press('UP',4,30); E.press('A',4,200)
for i in range(4):
    for k in range(20): E.run(0,100)
    E.draw(); E.shot(RUN+'/r%d.png'%i); print(i,E.frames,mode(4),mapid(),pos(),E.r8(0xBA),hex(evp()),hex(E.pcbank()),E.r8(0x56F))
