def guarda(nome):
    import json
    estado('nuvem-'+nome)
    pack('/mnt/project-files/magitek/nuvem/trecho-%s.zip'%nome)

    return E.frames
S.G.update(guarda=guarda)
def sai_albrook():
    passo_('DOWN',8); E.run(0,200)
    E.press('LEFT',5,30)
    S.G['avoid']={(x,y) for i,x,y in npcs() if (x,y)!=pos()}
    blocked.clear(); ir_((1,0),lim=60); S.G['avoid']=set(); E.run(0,300)
    print(mapid(),wpos(),mode())
S.G.update(sai_albrook=sai_albrook)
def inv_index(name):
    # na batalha a lista de itens fica em $2686 (5 bytes por item), na ordem em que o menu mostra
    if mode(4)=='batalha':
        for j in range(256):
            it=E.r8(0x2686+5*j)
            if it!=0xFF and E.r8(0x2689+5*j) and ITEMS[it]==name: return j
        return None
    return islot(name)
S.G.update(inv_index=inv_index)
def cura_campo(min_=0.7):
    refresh()
    for i,c in enumerate(ORDER):
        for k in range(4):
            h,m=hp(c)
            if h==0 or h>=min_*m or islot('Potion') is None or not idle(): break
            use('Potion',i)
    return [hp(c)[0] for c in ORDER]
S.G.update(cura_campo=cura_campo)
_cm=cura_magica
def cura_magica():
    _cm(); cura_campo(0.6)
S.G.update(cura_magica=cura_magica)
_luta=bfight
def bfight(boss=False,maxf=20000,stop=None):
    # batalha comum: foge segurando L+R; se nao der (chefe), luta
    if not boss and not stop and not S.G.get('lutar'):
        for k in range(150):
            if not inbattle(): break
            E.run('L+R',30)
            if k%10==9: E.press('B',3,6)
        if not inbattle(): E.run(0,150); refresh(); return 0
    return _luta(boss,maxf,stop)
S.G.update(bfight=bfight)
def vai_setzer():
    r=None
    for k in range(8):
        if pos()==(52,40) or mapid()!=240 or any('Crane' in x for x in mons()) and mode()=='batalha': break
        blocked.clear(); r=ir_((52,40),lim=200)
        for i in range(200):
            if mode()=='batalha':
                if any('Crane' in x for x in mons()): return 'guindastes'
                bfight(False,20000); E.run(0,150); continue
            if idle(): break
            E.press('A',4,30)
    for i in range(200):
        if mode()=='batalha' and any('Crane' in x for x in mons()): return 'guindastes'
        if idle(): blocked.clear(); ir_((45,39),lim=10)
        E.press('A',4,40)
    return r,pos(),mode()
S.G.update(vai_setzer=vai_setzer)

def chefe2(plano, maxf=60000, at=True):
    # chefe: cada personagem invoca o esper `plano[c]` vezes e depois ataca
    f0=E.frames; usados={}; idle_=0; hist=[]
    while E.frames-f0<maxf and mode(4)=='batalha':
        if menu_slot() is None:
            E.run(0,8); idle_+=1
            if idle_%60==0: E.press('B',3,10); E.press('B',3,10)
            if idle_%45==44: E.press('A',3,10)
            continue
        idle_=0
        ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
        s=E.r8(0x62CA)&3; c=ORDER[s]
        if c==255: E.press('B',3,10); continue
        for k in range(3): E.press('B',3,8)
        if menu_slot() is None: continue
        if usados.get(c,0)<plano.get(c,0): invoca(s); usados[c]=usados.get(c,0)+1
        elif at: act(c,True)
        else: sel(s,0); E.press('A',4,20); E.press('A',4,14)
        hist.append((c,[E.r16(0x3BF4+2*i) for i in range(4)],mhp()[:2]))
    return hist
S.G.update(chefe2=chefe2)
