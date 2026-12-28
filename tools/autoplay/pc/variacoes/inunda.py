def inunda(alvo,seg=60,maxn=1500,dirs=('UP','DOWN','LEFT','RIGHT')):
    """busca em largura de verdade (aperta o direcional e ve onde para), para mapas com pontes e desniveis; alvo = funcao de teste"""
    t0=_time.time(); fila=deque([foto_estado()]); vis={(mapid(),pos())}
    while fila and len(vis)<maxn and _time.time()-t0<seg:
        s=fila.popleft()
        for d in dirs:
            volta_estado(s); E.run(d,16); E.run(0,8)
            if not idle() and not inbattle(): S.G['pare']=1; q_(cena,3000); S.G['pare']=0
            if inbattle(): q_(segue,20000); refresh()
            k=(mapid(),pos())
            if alvo(): return True,k,len(vis)
            if k not in vis: vis.add(k); fila.append(foto_estado())
    volta_estado(s); return False,len(vis),sorted(vis)[-20:]
S.G['inunda']=inunda
