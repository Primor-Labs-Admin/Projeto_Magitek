def f():
    S.abre('var_fant'); refresh(); t0=_time.time(); print(ORDER,mapid(),pos(),saidas()); n=0
    a,b=pos(),None
    while _time.time()-t0<200 and not inbattle():
        for d in ('RIGHT','LEFT'):
            for i in range(4):
                E.run(d,16); E.run(0,2); n+=1
                if inbattle() or not idle(): break
            if inbattle(): break
        if not idle() and not inbattle(): 
            E.run(0,60)
            if not inbattle() and not idle(): print('evento',hex(E.r16(0xD0)),E.r8(0x56F)); q_(segue,3000); refresh()
    print('luta?',inbattle(),n,mapid(),pos())
    if not inbattle(): return
    E.run(0,200); print([E.r8(0x3ED8+2*i) for i in range(4)],mons(),[[hex(E.r8(0x202E+12*s+3*q)) for q in range(4)] for s in range(4)])
    print(salva('var_fant_luta')); E.draw(); view()
f()
