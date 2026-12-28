def runic7(c,s):
    b_magia_amigo(s,'Cure 2',ORDER.index(6)); E.run(0,200); s=var_menu(6,5000)
    if s is None or not ac_cmd(11,1)(6,s): return False
    S.G['mp0']=(s,bpm(s)); f0=E.frames
    while E.frames-f0<900 and E.r8(0x3A7C)!=11: E.run(0,2)
    E.run(0,60); s2=var_menu(0,3000)
    if s2 is None: return False
    return faz(0,s2,('magia','Fire'))
print(str(var('Comando Runic absorvendo','var_gru2',6,runic7,prova=lambda v,C,I:bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500,nota='a Celes absorve o Fire da Terra: PM sobe'))[:300],S.G.get('mp0'))
