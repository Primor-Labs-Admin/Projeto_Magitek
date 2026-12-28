visto=lambda f:E.r8(0x1DDD+f//8)>>(f%8)&1
def colhe(forms,seg=80):
    """anda no lugar numa sala ate as formacoes 'forms' (uma de cada conjunto) terem aparecido"""
    t0=_time.time(); m=mapid(); H=[]; e=S.G.get('evita',set())
    EX={(e_[0]+i,e_[1]) if e_[3] in ('p','h') else (e_[0],e_[1]+i) for e_ in exits() for i in range(e_[2])}|{a_[:2] for a_ in triggers()}
    longe=lambda c: all(abs(c[0]-x)+abs(c[1]-y)>3 for x,y in EX)
    amb=[tuple(c) for c in regiao() if longe(c)]; p0=pos()
    for c in sorted(amb,key=lambda c:abs(c[0]-p0[0])+abs(c[1]-p0[1]))[:12]:
        if sum((c[0]+a,c[1]+b) in amb for a,b in ((1,0),(-1,0),(0,1),(0,-1)))<2: continue
        q_(andar,c,40)
        if not idle(): q_(segue,3000)
        refresh()
        if mapid()==m and pos()==c: break
    p=pos(); viz=[c for c in amb if abs(c[0]-p[0])+abs(c[1]-p[1])==1]
    if not viz: return 'preso',p
    q=viz[0]; D={(1,0):'RIGHT',(-1,0):'LEFT',(0,1):'DOWN',(0,-1):'UP'}; k=0
    while _time.time()-t0<seg and mapid()==m and any(not any(visto(f) for f in g) for g in forms):
        a=pos(); t=q if a!=q else p; d=(t[0]-a[0],t[1]-a[1])
        if d not in D: q_(andar,p,30); refresh(); 
        else: E.run(D[d],8); E.run(0,10)
        if inbattle() or mode(4)=='batalha':
            E.run(0,60); f=E.r16(0x11E0); n=mons(); k+=1
            novo=any(f in g and not visto(f) for g in forms)
            if not novo:
                f0=E.frames
                while inbattle() and E.frames-f0<2500: E.run('L+R',30)
            if inbattle():
                with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
            E.run(0,60)
            if not idle(): q_(segue,3000)
            refresh(); H.append((f,n if novo else '',visto(f) if f<512 else '-'))
            if mapid()!=m: return 'mudou de mapa',mapid(),H
            if any(hp(c)[0]<.5*hp(c)[1] for c in ORDER): q_(cuida,.8)
            if pos() not in (p,q): p=pos(); viz=[c for c in regiao() if abs(c[0]-p[0])+abs(c[1]-p[1])==1]; q=tuple(viz[0]) if viz else q
    return [any(visto(f) for f in g) for g in forms],k,H
S.G.update(colhe=colhe,visto=visto)
