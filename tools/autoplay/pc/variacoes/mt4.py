S.abre('var_novo2'); refresh(); f0=E.frames
while E.frames-f0<3000:
    if menu_slot() is not None: break
    E.run(0,4)
s=E.r8(0x62CA)&3; L=[E.r8(0x202E+12*s+3*q) for q in range(4)]; print(s,L,E.frames-f0,sel(s,0)); E.draw(); E.shot(RUN+'/r0.png')
for i in (1,2,3): E.press('A',4,24); E.draw(); E.shot(RUN+'/r%d.png'%i)
print(var_corre(900,None,29),S.G['vcmd'],mhp()[:4],bhp())
