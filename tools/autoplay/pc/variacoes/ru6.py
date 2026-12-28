S.abre('var_gru2'); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*q) for q in range(4)]; s=var_menu(6); print(runic7(6,s)); f0=E.frames; u=None
for i in range(1500):
    E.run(0,2); x=((E.r8(0x3A7D),E.r8(0x3A7C)),E.r8(0x3410),[bpm(q) for q in range(4)],mhp()[:3],bhp())
    if x!=u: print(E.frames-f0,x); u=x
    if i in (150,260,400,600): E.draw(); E.shot(RUN+'/r%d.png'%(150,260,400,600).index(i))
