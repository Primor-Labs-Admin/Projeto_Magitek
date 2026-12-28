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
