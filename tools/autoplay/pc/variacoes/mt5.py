for c in (4,2,3,5):
    r=cmd_mao('Comando MagiTek','var_novo2',29,c); print(c,str(r)[:200])
    if r=='ja existe' or r[0]=='ok': break
print('runic3',flush=True)
S.abre('var_g1'); refresh(); print([NM[E.r8(0x3ED8+2*i)] for i in range(4)],mons(),mhp()[:5])
def runic4(c,s):
    b_magia_amigo(s,'Cure 2',ORDER.index(6)); E.run(0,200); s=var_menu(6,5000)
    if s is None: print('sem menu 6',mhp()[:5],bhp()); return False
    b=bpm(s); print('pm',b)
    if not ac_cmd(11,0)(6,s): return False
    s2=var_menu(0,3000); S.G['mp0']=(s,b)
    if s2 is None: print('sem menu 0'); return False
    return faz(0,s2,('magia','Fire'))
print(str(var('Comando Runic absorvendo','var_g1',6,runic4,prova=lambda v,C,I:11 in C and bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500))[:300],S.G.get('mp0'))
