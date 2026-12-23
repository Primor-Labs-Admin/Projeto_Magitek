"""Rotinas do turno no PC (dezembro de 2026). Carregar depois de rotinas.py e rotinas_roteiro.py."""

BT={'U':'UP','D':'DOWN','L':'LEFT','R':'RIGHT','A':'A','B':'B','X':'X','Y':'Y','l':'L','r':'R','S':'START'}
def aperta(seq,w=14):
    """seq como 'X D D A A' (U D L R A B X Y l r S); numero depois de : e a espera, ex 'A:60'"""
    for t in seq.split():
        b,_,n=t.partition(':')
        E.press(BT[b],4,int(n) if n else w)
def tela(seq='',w=14):
    if seq: aperta(seq,w)
    E.run(0,10); view()
def imp(c): return bool(E.r8(0x1614+37*c)&0x20)
S.G.update(aperta=aperta,tela=tela,imp=imp)

def caminho_curto(logf, alvo, ini=None):
    """caminho mais curto no grafo gravado pela varredura (arquivo .ar).
    alvo(m,x,y) -> bool; ini = (m,x,y,b2), padrao: onde o grupo esta"""
    from collections import deque, defaultdict
    G=defaultdict(list)
    for l in open(logf+'.ar'):
        a=l.split(); s=tuple(map(int,a[:4])); t=tuple(map(int,a[5:]))
        if t!=s: G[s].append((a[4],t))
    ini=ini or (mapid(),pos()[0],pos()[1],E.r8(0xB2))
    prev={ini:None}; q=deque([ini])
    while q:
        s=q.popleft()
        if alvo(*s[:3]) and s!=ini:
            c=[]; 
            while prev[s]: s,d=prev[s]; c.append(d)
            return ''.join(c[::-1])
        for d,t in G[s]:
            if t not in prev: prev[t]=(s,d); q.append(t)
    return None
def varre(nome, mapas, maxd=400):
    """varredura em copias (em segundo plano no shell); grava RUN/nome.log, .ar, .cam"""
    import os
    for suf in ('.log','.ar','.cam','.log.seen'):
        if os.path.exists(RUN+'/'+nome+suf if suf!='.log' else RUN+'/'+nome+'.log'): pass
    S.G['VARRE']=tuple(mapas)
    dfs_tudo(RUN+'/'+nome, maxd)
S.G.update(caminho_curto=caminho_curto,varre=varre)
