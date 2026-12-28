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
import math
def apos(): return E.r16(0x34)/16.0, E.r16(0x38)/16.0
def voa(tx,ty,perto=1.5,maxn=120):
    d=lambda a,b: ((a-b+128)%256)-128
    def rumo(n=8):
        a=apos(); E.run('A',n); b=apos(); return d(b[0],a[0]), d(b[1],a[1])
    for k in range(maxn):
        p=apos(); dx,dy=d(tx,p[0]),d(ty,p[1]); dist=math.hypot(dx,dy)
        if dist<=perto: E.run(0,60); return 'ok',apos(),k
        v=rumo(6 if dist<8 else 12)
        if abs(v[0])+abs(v[1])<0.05: continue
        p=apos(); dx,dy=d(tx,p[0]),d(ty,p[1]); dist=math.hypot(dx,dy)
        ang=(math.degrees(math.atan2(dx,-dy)-math.atan2(v[0],-v[1]))+180)%360-180
        if abs(ang)>6: E.run('RIGHT' if ang>0 else 'LEFT', max(1,int(abs(ang)/2.3)))
        if abs(ang)<40 and dist>6: E.run('A', int(min(40,(dist-4)/0.36)))
        elif dist<=6: E.run('A', max(1,int(dist/0.5)))
    return 'nao',apos()
S.G.update(apos=apos,voa=voa)
def pousa(tx,ty):
    for dx,dy in ((0,0),(0,2),(-2,0),(2,0),(0,-2),(-3,2),(3,2),(0,4),(-4,0),(4,0),(-4,4),(4,4),(0,6),(-6,0),(6,0),(0,-4)):
        r=voa(tx+dx,ty+dy,perto=.7); E.run('B',4); E.run(0,300); w=wpos()
        if w!=(0,0): return w
    return None
def decola():
    E.press('A',8,200); E.run(0,200); return apos()
S.G.update(pousa=pousa,decola=decola)
_bf2=bfight
def bfight(boss=False,maxf=30000,stop=None):
    if S.G.get('forte'):
        f0=E.frames; refresh(); print('luta', mons(), [hp(c)[0] for c in ORDER])
        _luta(True,maxf,stop); E.run(0,150); refresh(); print('  fim', mapid(), [hp(c)[0] for c in ORDER]); return 0
    return _bf2(boss,maxf,stop)
S.G.update(bfight=bfight)
def vai(t,lim=300):
    for k in range(14):
        while mode()=='batalha':
            bfight(); E.run(0,100)
        if mapid()==5: return 'derrota'
        m=mapid(); blocked.clear(); r=ir_(t,lim=lim); E.run(0,80)
        if mode()=='batalha': continue
        if mapid()!=m or pos()==t: break
        if r=='sem caminho' and mode()=='campo' and idle(): break
    cura_campo(0.75)
    print(t,r,mapid(),pos(),[hp(c)[0] for c in ORDER])
def pega(x,y):
    for dx,dy,f in ((0,1,'UP'),(1,0,'LEFT'),(-1,0,'RIGHT'),(0,-1,'DOWN')):
        vai((x+dx,y+dy))
        if pos()==(x+dx,y+dy) and mode()=='campo':
            E.press(f,4,20); E.press('A',4,90); E.press('A',4,60); print('bau',(x,y)); return
S.G.update(vai=vai,pega=pega)
