_s=open(VARDIR+'dv3.py').read(); _s=_s[_s.index('def fraca3'):_s.index('print(fraca3())')].replace("'var_dv3b_mundo'","'var_dv2_mundo'").replace('var_dv3_luta','var_dv2_luta'); exec(_s); print(fraca3(40))
S.abre('var_dv2_luta'); refresh(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; T=E.rom[0xFD00:0xFE00]; i=E.r8(0x72)
print(ORDER,mons(),mhp(),bhp(),'72=',i,'proximo bom em',[k for k in range(256) if T[(i+k)&255]&0x1f==0][:6],[[E.r8(0x202E+12*s+3*q) for q in range(4)] for s in range(4)])
S.G['rodas']=None
r=var('Slot Joker Doom','var_dv2_luta',9,ac_slots((0,0,0),1,40),prova=lambda v,C,I:sum(x for x in mhp()[:6] if x<60000)==0 or 0x94 in v,maxf=1500,nota='sete-sete-sete')
print(str(r)[:400],S.G['rodas'],mhp(),bhp()); E.draw(); view()
