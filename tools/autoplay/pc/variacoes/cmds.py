def ac_cmd(i,conf=1):
    def f(c,s):
        L=[E.r8(0x202E+12*s+3*q) for q in range(4)]
        if i not in L or not sel(s,L.index(i)): return False
        for q in range(1+conf): E.press('A',4,20)
        return True
    return f
print('fight',str(var('Comando Fight','var_g1',0,ac_cmd(0),cmd=0,maxf=900))[:150])
print('leap',str(var('Comando Leap','var_gr2',11,ac_cmd(17,1),cmd=17,maxf=900))[:150])
def runic(c,s):
    if not ac_cmd(11,0)(c,s): return False
    a=bpm(s); S.G['mp0']=(s,a); s2=var_menu(0)
    if s2 is None: return False
    r=faz(0,s2,('magia','Fire')); return r
S.abre('var_gr2'); refresh(); print([NM[E.r8(0x3ED8+2*i)] for i in range(4)],[[E.r8(0x202E+12*s+3*q) for q in range(4)] for s in range(4)])
print('runic',str(var('Comando Runic absorvendo','var_gr2',6,runic,prova=lambda v,C,I:11 in C and bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500))[:220], S.G.get('mp0'))
