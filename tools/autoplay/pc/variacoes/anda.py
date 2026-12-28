def LL(*a): print(*a,flush=True)
def L_():
    if inbattle() or mode(4)=='batalha': S.G['bfight'](maxf=30000)
    if not idle(): segue(6000)
    E.run(0,20)
    if not idle(): segue(6000)
    refresh()
def onde(): 
    LL('  em',E.frames,mapid(),pos() if mode()!='mundo' else wpos(),mode(),ORDER,[(hp(c),mp(c)) for c in ORDER],hex(E.r16(0xD0)))
def vai_(x,y):
    q_(andar,(x,y),200); q_(L_); onde()
def sai_(x,y):
    m=mapid(); q_(entra,x,y); E.run(0,60); q_(L_); onde(); return mapid()!=m
if not hasattr(S,'bf_anda0'): S.bf_anda0=S.G['bfight']
def bf_foge(*a,**k):
    """foge primeiro; derrota volta ao comeco da luta"""
    if not inbattle(): return S.bf_anda0(*a,**k)
    st=foto_estado()
    for t in range(6):
        if t: volta_estado(st); E.run(0,17*t)
        f0=E.frames
        while inbattle() and E.frames-f0<(2500 if t<4 else 600): 
            E.run('L+R',20)
            if bhp() and all(h in (0,65535) for h in bhp()): break
        if inbattle() and any(0<h<65535 for h in bhp()): luta(pl_torre,maxf=20000)
        E.run(0,40)
        if mapid()!=5 and any(E.r16(0x1609+37*c) for c in ORDER): return 'ok'
    return 'derrota'
