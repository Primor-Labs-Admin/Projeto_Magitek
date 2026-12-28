S.abre('var_gmog'); refresh(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; s=var_menu(10); L=[E.r8(0x202E+12*s+3*q) for q in range(4)]; print(s,L); sel(s,L.index(19)); E.press('A',4,34); E.draw(); E.shot(RUN+'/r0.png')
for lin in (2,1):
  for e in (1,0,2):
    r=var('Danca Earth Blues','var_gmog',10,ac_pos(4,L.index(19),e,lin),cmd=19,maxf=1800); print(lin,e,str(r)[:200])
    if r[0]=='ok' or r=='ja existe': break
  if r[0]=='ok' or r=='ja existe': break
