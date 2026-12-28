def fala2(n):
    x,y=next(((q[1],q[2]) for q in npcs() if q[0]==n),(0,0)); m=mapid()
    for dx,dy,d in ((0,1,'UP'),(2,0,'LEFT'),(-2,0,'RIGHT'),(0,-2,'DOWN'),(0,2,'UP'),(0,3,'UP'),(1,0,'LEFT'),(-1,0,'RIGHT')):
        a=(x+dx,y+dy); blocked.clear()
        if pos()!=a and not bfs(*pos(),lambda u,v:(u,v)==a): continue
        q_(andar,a,80)
        if pos()!=a or mapid()!=m: continue
        E.press(d,3,12); E.press('A',5,40)
        if not idle(): return True
    return False
def sonhos(seg=480):
    t0=_time.time(); S.abre('var_col3'); refresh(); print(q_(entra,28,2),pos(),mapid()); f0=E.frames; vis=[]; k=0
    while len(vis)<4 and _time.time()-t0<seg:
        k+=1; st=foto_estado(); fl=[flag(0x24+i) for i in range(4)]
        S.G['pare']=1; r=fala2(18); q_(cena,3000) if not idle() and E.r8(0x56F)<2 else 0; S.G['pare']=0
        if E.r8(0x56F)<2: return 'sem pergunta',pos(),hex(E.r16(0xD0)),vis
        esc(0); b=_io.StringIO()
        with _cl.redirect_stdout(b):
            for i in range(30):
                segue(4000)
                if idle() and mapid()==413 and mode()=='campo': break
        fs=re.findall(r'(?m)^  ([0-9a-f]+): ',b.getvalue()); nf=[flag(0x24+i) for i in range(4)]
        sonho=any(0x1cb<=int(x,16)<=0x1d9 for x in fs) or nf!=fl
        print(k,sonho,fl,nf,fs[:20],mapid(),pos(),E.frames-f0,flush=True)
        if sonho: vis.append(fs[:3])
        else:
            volta_estado(st); refresh(); E.run(0,17+13*k)
    E.run(0,60); return len(vis),vis,E.frames-f0,grava_var('Historia Sonhos do Shadow','var_col3','%d sonhos em sequencia na estalagem do Coliseu: %s'%(len(vis),vis))
S.abre('var_col3'); refresh(); print(com_ramos(sonhos)())
