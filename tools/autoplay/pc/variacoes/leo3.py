def cmd_mao(nome,base,cmd,conf=2,espera=3000,maxf=1500):
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; f0=E.frames
    while E.frames-f0<espera:
        s=menu_slot()
        if s is not None:
            s=E.r8(0x62CA)&3; L=[E.r8(0x202E+12*s+3*q) for q in range(4)]
            if cmd in L: break
            E.press('X',3,12)
        E.run(0,4)
    else: return 'sem menu'
    a=(mhp()[:4],bhp()); print(L,s)
    if not sel(s,L.index(cmd)): return 'nao seleciona'
    for i in range(conf): E.press('A',4,24)
    v=var_corre(maxf,None,cmd); C=S.G['vcmd']; b=(mhp()[:4],bhp())
    return cmd in C and grava_var(nome,base,'golpes %s comandos %s'%(v,C)),v,C,a,b
S.G['cmd_mao']=cmd_mao
print(cmd_mao('Comando Shock','var_leo',27))
S.abre('var_liga'); E.run(0,1500); E.press('A',4,300); E.press('UP',4,30); E.press('A',4,300); f0=E.frames; seq=[]
t0=_time.time()
while E.frames-f0<30000 and _time.time()-t0<75:
    E.press('A',4,26); m=mode(4)
    if not seq or seq[-1][1]!=(m,mapid()): seq.append((E.frames,(m,mapid())))
    if m=='batalha' or (m=='campo' and idle() and mapid()!=3): break
print(seq[-8:],pos()); E.draw(); E.shot(RUN+'/r0.png'); refresh()
if seq[-1][1][0]!='menu': print(salva('var_novo1'),mapid(),pos(),idle(),ORDER,npcs()[:8])
