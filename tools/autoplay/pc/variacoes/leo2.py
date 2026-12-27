S.abre('var_leo'); refresh(); 
for i in range(4): E.run(0,(5,150,300,600)[i]); E.draw(); E.shot(RUN+'/r%d.png'%i); print(i,E.r8(0x62CA),E.r8(0x7BCA),menu_slot(),[E.r8(0x3ED8+2*q) for q in range(4)],bhp(),mhp()[:3])
