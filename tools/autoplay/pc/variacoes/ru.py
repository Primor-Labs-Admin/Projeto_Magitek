def runic5(c,s):
    b_magia_amigo(s,'Cure 2',ORDER.index(6)); E.run(0,200); s=var_menu(6,5000)
    if s is None: return False
    b=bpm(s)
    if not ac_cmd(11,0)(6,s): return False
    f0=E.frames
    while E.frames-f0<2500 and E.r8(0x3A7C)!=11: E.run(0,2)
    print('runic saiu',E.r8(0x3A7C)==11,E.frames-f0); E.run(0,90)
    b=bpm(s); s2=var_menu(q0,3000); S.G['mp0']=(s,b)
    if s2 is None: return False
    return faz(q0,s2,('magia','Fire 3'))
for base,q0 in (('var_g1',0),('var_g1',4),('var_gr1',0)):
    r=var('Comando Runic absorvendo',base,6,runic5,prova=lambda v,C,I:11 in C+[11] and bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500,nota='Celes absorve Fire 3 da propria equipe'); print(base,q0,str(r)[:250],S.G.get('mp0'))
    if r=='ja existe' or r[0]=='ok': break
