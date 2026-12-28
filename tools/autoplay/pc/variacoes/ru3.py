S.abre('var_c1'); refresh(); print(ORDER,[w for w in ('Excalibur','Ogre Nix','Scimitar','Falchion','Crystal','Enhancer','Break Blade','Epee','Blizzard','Flame Sabre','ThunderBlade','Atma Weapon','Illumina','Ragnarok','MithrilBlade','RegalCutlass') if islot(w) is not None],slots_(6),{c:slots_(c)[0] for c in ORDER})
w=next((w for w in ('Enhancer','Falchion','Crystal','Epee','Break Blade','Crystal','ThunderBlade','Blizzard','Flame Sabre','MithrilBlade') if islot(w) is not None),None)
print(w,q_(equipa,6,0,w),slots_(6)); a=mp(6)
abre_menu(1); cur(ORDER.index(6)); E.press('A',4,60); cur(1); E.press('A',4,60); l=list(E.mem(0x9D89,54)); cur(l.index(SP.index('Cure 2')),2); E.press('A',4,50); cur(ORDER.index(0))
for k in range(6): E.press('A',4,70)
E.run(0,20); fecha(); print('PM',a,mp(6)); E.run(0,30)
if ate_luta((134,33),(135,33)):
    ORDER[:]=[E.r8(0x3ED8+2*q) for q in range(4)]; s=var_menu(6); print(mons(),mhp()[:5],s,bpm(s),salva('var_gru2'))
    print(str(var('Comando Runic absorvendo','var_gru2',6,runic6,prova=lambda v,C,I:11 in C and bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500,nota='a Celes absorve o Fire da Terra'))[:300],S.G.get('mp0'))
