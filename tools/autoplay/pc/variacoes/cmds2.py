def runic2(c,s):
    a=bpm(s)
    if not faz(6,s,('magia','Ice 3')): return False
    s=var_menu(6,4000)
    if s is None: return False
    b=bpm(s)
    if not ac_cmd(11,0)(6,s): return False
    s2=var_menu(0,3000); S.G['mp0']=(s,b)
    if s2 is None: return False
    return faz(0,s2,('magia','Fire'))
print('runic',str(var('Comando Runic absorvendo','var_gr2',6,runic2,prova=lambda v,C,I:11 in C and bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500))[:260], S.G.get('mp0'),bpm(S.G['mp0'][0]))
for n in ('leo1','pos_leo','volta_coin_0','opc_b_trem1','volta_ini_trem0','volta_ini_trem1','volta_ini_trem2','nuvem_sabin_trem'):
    S.abre(n); refresh(); print(n,E.frames,mapid(),pos(),mode(),idle(),[(NM[c] if c<len(NM) else c,slots_(c)[4:],[E.r8(0x1616+37*c+q) for q in range(4)]) for c in ORDER],npcs()[:14],[t[:2] for t in triggers()][:6],flush=True)
