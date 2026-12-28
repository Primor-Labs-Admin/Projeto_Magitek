class Achou2(Exception): pass
def guarda(nome,c):
    def pl(c1,s):
        ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
        print('luta',mons(),mhp()[:6],ORDER,flush=True); print(salva(nome)); raise Achou2()
    return pl
def base_andando(ponto,nome,c,g=None,voltas=25):
    """anda pela sala ate cair numa luta e guarda o ponto 'nome' no primeiro menu"""
    if _os.path.exists(RUN+'/pontos/%s.zip'%nome): return 'ja existe'
    S.abre(ponto); refresh()
    if g: print(gr(g))
    ev={a[:2] for a in triggers()}|{(e[0]+(i if e[3] in('p','h') else 0),e[1]+(0 if e[3] in('p','h') else i)) for e in exits() for i in range(e[2])}
    p0=pos(); r={p for p in regiao() if p not in ev}; d={p0:0}; q=deque([p0])
    while q:
        x,y=q.popleft()
        for i,j in ((0,1),(1,0),(-1,0),(0,-1)):
            n=(x+i,y+j)
            if n in r and n not in d and d[x,y]<9: d[n]=d[x,y]+1; q.append(n)
    a=max(d,key=d.get); print('entre',p0,a); S.G['evita']=ev; S.G['plano']=guarda(nome,c)
    try:
        for t in range(voltas):
            for p in (a,p0):
                corre_(p)
                if mode()!='campo' or not idle(): segue(9000)
    except Achou2: return 'ok'
    finally: S.G['plano']=pl_torre; S.G['evita']=set()
    return 'sem luta'
S.G['base_andando']=base_andando
S.abre('itens_torre44'); refresh(); print(bin(E.r8(0x1D4C)))
print(base_andando('itens_torre44','var_gmog',10))
if _os.path.exists(RUN+'/pontos/var_gmog.zip'):
    for e in (1,0,2):
        r=var('Danca Earth Blues','var_gmog',10,ac_pos(4,1,e,2),cmd=19,maxf=1800); print(e,str(r)[:200])
        if r[0]=='ok' or r=='ja existe': break
