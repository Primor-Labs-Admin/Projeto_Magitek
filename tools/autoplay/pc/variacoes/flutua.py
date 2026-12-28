def flutua(base,alvo=(70,29),seg=280):
    t0=_time.time(); S.abre(base); refresh(); usados={}; n=0; falhou={}; ini=mapid()
    while _time.time()-t0<seg:
        if mapid()!=ini: return 'mudou',mapid(),pos()
        T=[(a,b) for a,b,_ in triggers(ini)]; R_=regiao(); 
        ac=[t for t in T if t in R_]
        if alvo in ac and falhou.get(alvo)!=len(usados): g=alvo
        else:
            ac=[t for t in ac if t!=pos() and t!=alvo]
            if not ac: return 'sem gatilho',pos()
            g=min(ac,key=lambda t:(usados.get(t,0),abs(t[0]-alvo[0])+abs(t[1]-alvo[1])))
        S.G['pare']=1; r=q_(andar,g,300); n+=1; usados[g]=usados.get(g,0)+1
        if 'sem caminho' in str(r): falhou[g]=len(usados); usados[g]+=3
        for k in range(6):
            if inbattle() or mode(4)=='batalha': q_(S.G['bfight'],30000); E.run(0,40)
            if E.r8(0x56F)>=2 and E.r8(0xBA): S.G['pare']=0; return 'pergunta',hex(E.r16(0xD0)),pos()
            if idle(): break
            q_(cena,3000)
        S.G['pare']=0; refresh(); print(n,g,r,pos(),[hp(c)[0] for c in ORDER],len(R_),E.frames,flush=True)
        if mapid()==5 or not any(hp(c)[0] for c in ORDER): return 'derrota'
        if any(hp(c)[0]<.5*hp(c)[1] for c in ORDER): q_(cuida,.8)
        if n>70: return 'demais'
    return 'tempo',pos()
