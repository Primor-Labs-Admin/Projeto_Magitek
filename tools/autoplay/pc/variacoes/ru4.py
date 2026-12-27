S.abre('var_gru2'); refresh(); ORDER[:]=[E.r8(0x3ED8+2*q) for q in range(4)]; s=var_menu(6); print(s,[E.r8(0x202E+12*s+3*q) for q in range(4)],[E.r8(0x202F+12*s+3*q) for q in range(4)]); print(sel(s,1)); E.run(0,6); E.draw(); E.shot(RUN+'/r0.png'); E.press('A',4,20); E.draw(); E.shot(RUN+'/r1.png'); f0=E.frames; u=None
E.run(0,200); E.draw(); E.shot(RUN+'/r2.png')
for i in range(500):
    E.run(0,2); x=(E.r8(0x3A7D),E.r8(0x3A7C))
    if x!=u: print(E.frames-f0,x); u=x
E.draw(); E.shot(RUN+'/r3.png')
