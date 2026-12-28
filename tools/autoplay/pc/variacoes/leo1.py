S.abre('var_leo'); refresh(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; print(ORDER,mons(),mhp()[:4],bhp(),menu_slot())
for e in (0,1):
    r=var('Comando Shock','var_leo',15,ac_cmd(27,e),cmd=27,maxf=1800); print(str(r)[:250])
    if r[0]=='ok' or r=='ja existe': break
S.abre('var_liga'); E.run(0,1500); E.press('A',4,300); E.draw(); E.shot(RUN+'/r0.png'); E.press('UP',4,30); E.press('UP',4,30); E.draw(); E.shot(RUN+'/r1.png'); E.press('A',4,200); E.draw(); E.shot(RUN+'/r2.png'); E.run(0,1500); E.draw(); E.shot(RUN+'/r3.png')
