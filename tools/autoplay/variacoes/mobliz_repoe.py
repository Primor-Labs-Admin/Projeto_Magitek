def fala2(n):
    x,y=next(((q[1],q[2]) for q in npcs() if q[0]==n),(0,0)); m=mapid()
    for dx,dy,d in ((0,1,'UP'),(0,2,'UP'),(2,0,'LEFT'),(-2,0,'RIGHT'),(0,-2,'DOWN'),(0,3,'UP'),(1,0,'LEFT'),(-1,0,'RIGHT')):
        a=(x+dx,y+dy); blocked.clear()
        if pos()!=a and not bfs(*pos(),lambda u,v:(u,v)==a): continue
        q_(andar,a,80)
        if pos()!=a or mapid()!=m: continue
        E.press(d,3,12); E.press('A',5,40)
        if not idle(): return True
    return False
def fora_casa():
    e=next(((e[0],e[1]) for e in saidas() if e[2]==157),None)
    if e: q_(entra,*e); E.run(0,40); refresh()
    return mapid()
def dorme():
    """estalagem de Mobliz (157 -> 160)"""
    q_(entra,22,36); E.run(0,40); refresh()
    for n in [q[0] for q in npcs() if q[0]>15]:
        fala2(n)
        for i in range(40):
            if E.r8(0x56F)>=2 and E.r8(0xBA): break
            if idle(): break
            E.run(0,15)
            if i%4==3 and E.r8(0x56F)<2: E.press('A',4,10)
        if E.r8(0x56F)>=2:
            esc(0); segue(6000); break
        if not idle(): segue(3000)
    E.run(0,60); refresh(); r=[hp(c) for c in ORDER]; return r,gil(),fora_casa()
def compra_mob(l):
    q_(entra,26,21); E.run(0,40); refresh(); fala2(16); E.run(0,60)
    for i in range(10):
        if mode()=='menu': break
        E.press('A',4,40)
    r=compra(l) if mode()=='menu' else 'sem loja'; fecha(); E.run(0,60)
    for i in range(8):
        if mode()=='campo' and idle(): break
        E.press('B',4,60)
    refresh(); return r,fora_casa()
def mobliz(l=()):
    """do Veldt: entra em Mobliz, dorme, compra e volta"""
    for k in range(5):
        if mapid()==157: break
        q_(wgoto,220,115); E.run(0,60); refresh()
        if mode()=='campo' and not idle(): segue(3000)
    r=[dorme()]
    if l: r.append(compra_mob(l))
    for k in range(3):
        if mapid()!=157: break
        q_(andar,(18,41),100); E.run('DOWN',40); E.run(0,120); refresh()
        if mode()!='mundo' and not idle(): segue(3000)
    refresh(); return r,mode(),wpos()
S.G.update(mobliz=mobliz,dorme=dorme)
