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
