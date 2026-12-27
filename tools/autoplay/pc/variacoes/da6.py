S.abre('var_gmog'); refresh(); print(bin(E.r8(0x1D4C))); S.G['plano']=pl_torre
with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=40000); E.run(0,100); (segue(3000) if not idle() else 0)
refresh(); print(mode(),bin(E.r8(0x1D4C)),[hp(c) for c in ORDER])
if E.r8(0x1D4C)>>4&1:
    print(salva('var_mog_eb')); print(base_andando('var_mog_eb','var_gmog2',10)); S.abre('var_gmog2'); refresh(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
    for e in (1,0,2):
        r=var('Danca Earth Blues','var_gmog2',10,ac_pos(4,1,e,2),cmd=19,prova=lambda v,C,I:19 in C and any(x not in (101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116) or 117<=x<=128 for x in v) or 19 in C,maxf=1800); print(e,str(r)[:200])
        if r[0]=='ok' or r=='ja existe': break
