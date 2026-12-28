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
def pega(n,seg=100):
    """vai ate o NPC n (que anda) e fala; luta no caminho e continua"""
    t0=_time.time()
    while _time.time()-t0<seg:
        if not idle():
            if E.r8(0x56F)>=2 and E.r8(0xBA): return 'pergunta'
            q_(segue,3000); refresh(); E.run(0,20)
            if any(hp(c)[0]<.5*hp(c)[1] for c in ORDER): q_(cuida,.8)
            continue
        l=[(q[1],q[2]) for q in npcs() if q[0]==n]
        if not l: return 'sumiu',mapid(),pos()
        x,y=l[0]; p=pos(); d={(1,0):'LEFT',(-1,0):'RIGHT',(0,1):'UP',(0,-1):'DOWN'}.get((p[0]-x,p[1]-y))
        if d:
            E.press(d,3,10); E.press('A',5,40)
            for i in range(60):
                if E.r8(0x56F)>=2 and E.r8(0xBA): return 'pergunta'
                if inbattle(): return 'luta'
                if idle(): break
                E.run(0,10)
                if i%6==5 and E.r8(0x56F)<2: E.press('A',3,10)
            continue
        blocked.clear(); S.G['pare']=1
        try: q_(andar,min(((x+1,y),(x-1,y),(x,y+1),(x,y-1)),key=lambda a:abs(a[0]-p[0])+abs(a[1]-p[1])),40)
        finally: S.G['pare']=0
    return 'tempo',mapid(),pos(),l
S.G['pega']=pega
def seguro(alvo,ok,nome,tent=8,plano=None):
    """tenta alvo() com esperas diferentes ate ok() e o grupo inteiro vivo"""
    st=foto_estado()
    for t in range(tent):
        volta_estado(st); S.G['varia']=t; E.run(0,37*t+1); refresh()
        try: r=alvo()
        except Exception as e: r=repr(e)[:80]
        refresh(); print(' ',t,r,mapid(),pos(),ORDER,[hp(c)[0] for c in ORDER],flush=True)
        if ok(): print(salva(nome),flush=True); return True
    return False
_LT=[]
if 'BF_ORIG' not in S.G:
    import gc as _gc
    _fs=[f for f in _gc.get_objects() if type(f) is type(onde) and f.__name__=='bfight']
    S.G['BF_ORIG']=max(_fs,key=lambda f:f.__code__.co_firstlineno); print('bfight original linha',S.G['BF_ORIG'].__code__.co_firstlineno,len(_fs))
def bfv(boss=False,maxf=20000,stop=None):
    n=mons(); h=bhp()[:3]; r=S.G['BF_ORIG'](boss,maxf,stop); print('   luta',n,h,'->',[hp(c)[0] for c in ORDER],mapid(),flush=True)
    if mapid()!=5: q_(cuida,.6)
    return r
S.G['bfight']=bfv; S.G['pos_luta']=.5
vivos_=lambda:mapid() not in (5,9) and ORDER[0]!=13 and all(hp(c)[0] for c in ORDER)
def olha(l=''):
    refresh(); E.draw(); view(); print(l,E.frames,'mapa',mapid(),pos(),mode(),'livre',idle(),'luta',inbattle(),ORDER,[(hp(c),mp(c)) for c in ORDER],'ev',hex(E.r32(0xE5)&0xffffff) if hasattr(E,'r32') else '','fala',hex(E.r16(0xD0)),E.r8(0x56F),flush=True)
    if mode()=='campo':
        print(' saidas',saidas()); print(' npcs',npcs(),flush=True)
S.G['olha']=olha
class Morreu(Exception): pass
def bf_te(boss=False,maxf=20000,stop=None):
    """luta em pedacos; se o grupo cair, levanta Morreu em vez de seguir no jogo"""
    n=mons(); h=bhp()[:3]; f0=E.frames
    if S.G.get('fugir') and not boss:
        while inbattle() and E.frames-f0<S.G['fugir']:
            E.run('L+R',30)
            if bhp() and all(x in (0,65535) for x in bhp()): break
    while inbattle() and E.frames-f0<40000:
        S.G["BF_ORIG"](boss,6000,stop)
        if inbattle() and all(x in (0,65535) for x in bhp()): E.run(0,200)
        if inbattle() and all(x in (0,65535) for x in bhp()): print('   MORREU',n,h,flush=True); raise Morreu(str(n))
    E.run(0,20)
    if mapid() in (5,9) or not any(hp(c)[0] for c in ORDER): raise Morreu(str(n))
    print('   luta',n,h,'->',[hp(c)[0] for c in ORDER],mapid(),E.frames-f0,flush=True)
    return 'ok'
S.G['bfight']=bf_te; S.G['fugir']=0
def repete(f,ok,nome,n=8):
    """repete f() com esperas diferentes ate ok(); salva"""
    st=foto_estado()
    for t in range(n):
        if t: volta_estado(st); E.run(0,41*t)
        refresh()
        try: r=f()
        except Morreu as e: r='morreu '+str(e)
        except Exception as e:
            if 'nterromp' in repr(e): raise
            r=repr(e)[:90]
        refresh(); print('T',t,str(r)[:80],mapid(),pos(),[hp(c) for c in ORDER],E.frames,flush=True)
        if ok(): print(salva(nome),flush=True); return True
    volta_estado(st); refresh(); return False
def toca_l(d,n=1):
    E.press(d,3,12)
    for i in range(n):
        E.press('A',5,50)
        if not idle(): segue(20000); break
    refresh()
S.G['tentativas']=3
