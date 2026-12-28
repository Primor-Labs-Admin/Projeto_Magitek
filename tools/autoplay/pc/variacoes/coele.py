def passo(x,y,lim=20000):
    """entra pela saida (x,y), segue cenas e lutas"""
    m=mapid(); 
    for t in range(5):
        q_(entra,x,y); E.run(0,40)
        if not idle(): q_(segue,lim)
        refresh()
        if mapid()!=m or t>3: break
    print('passo',(x,y),'->',E.frames,mapid(),pos(),mode(),int(idle()),ORDER,hex(E.r16(0xD0)),saidas() if mode()=='campo' else '',flush=True); return mapid()!=m
S.G['passo']=passo
def decola6():
    for k in range(4):
        q_(andar,(14,6),60); E.press('LEFT',4,16); S.G['pare']=1; E.press('A',5,40)
        for i in range(12):
            if E.r8(0x56F)>=2 and E.r8(0xBA): break
            if idle(): break
            E.run(0,20)
        S.G['pare']=0; print(k,pos(),E.r8(0x56F),hex(E.r16(0xD0)))
        if E.r8(0x56F)>=2: (esc(0) if E.r16(0xD0)!=0x527 else esc(1)); E.run(0,250)
        if mode()!='mundo': q_(segue,2000)
        if mode()=='mundo': return True
    return False
def bj_grupo(ids):
    """Blackjack no ar: X, desce a sala de baixo, fala com o NPC da troca, escolhe o grupo e volta ao conves"""
    E.press('X',4,200); segue(3000); refresh(); print('conves',mapid(),pos())
    if mapid()==6: passo(20,6)
    if mapid()==7: passo(40,18)
    n=[q for q in npcs() if 22<=q[0]<=33]; print(n)
    for q in n:
        S.G['pare']=1; r=q_(fala,q[0]); S.G['pare']=0
        if E.r8(0x56F)>=2: esc(1); break
    for i in range(100):
        if mode()=='menu': break
        E.run(0,20)
    E.run(0,120); D=[c for c in range(14) if E.r16(0x1EDE)>>c&1]; print(mode(),D,salva('var_bjmenu%d'%E.frames)); E.draw(); E.shot(RUN+'/bj.png')
    grupo(ids,D); E.run(0,20); E.press('START',5,120)
    for i in range(60):
        if mode()!='menu': break
        E.press('A',4,20)
    q_(segue,4000); refresh(); print(mapid(),pos(),ORDER)
    if mapid()==7: passo(50,50); passo(40,10)
    return mapid(),ORDER
S.abre('var_co0'); refresh(); passo(5,17); E.run(0,60); refresh(); print(mode(),wpos(),onde_nave(),embarca()); print(salva('var_co1'))
if mode()=='mundo': print(bj_grupo([11,0,4,5]),salva('var_co2')); print(decola6(),mode()); r=pousa(215,118); print(r); E.run(0,60); refresh(); print(wpos(),ORDER,salva('var_co3'))
