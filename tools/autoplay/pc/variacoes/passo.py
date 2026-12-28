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
