def rec(H):
    for k in range(4):
        S.abre('volta_ini_trem3'); refresh(); blocked.clear(); q_(andar,(58,8),80); E.run(0,60+37*k); (q_(segue,3000) if not idle() else 0); E.run(0,40); refresh()
        r=toca(22,0); print(r,flush=True)
        if E.r8(0x56F)>=2:
            st=foto_estado(); congela(H); volta_estado(st); refresh(); esc(0); q_(segue,3000); refresh(); E.run(0,40); print(ORDER,pos()); salva('var_fant')
            for n in (23,27,28,24,25):
                if any(q[0]==n for q in npcs()):
                    S.G['pare']=1; x=toca(n,0); print(n,x,inbattle(),flush=True); S.G['pare']=0
                    if E.r8(0x56F)>=2: esc(1)
                    if not idle() and not inbattle(): 
                        for i in range(40):
                            if inbattle(): break
                            E.press('A',4,30)
                    if inbattle(): E.run(0,200); return [E.r8(0x3ED8+2*i) for i in range(4)],mons(),salva('var_fant_luta')
            return 'sem luta'
