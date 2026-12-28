def lado(H):
    b='volta_ini_trem4'
    for k in range(14):
        S.abre(b); refresh(); E.run(0,1+61*k); x,y=next((q[1],q[2]) for q in npcs() if q[0]==29); dx=(1,-1)[k%2]
        blocked.clear(); S.G['pare']=1; q_(andar,(x+dx,y),120)
        x,y=next((q[1],q[2]) for q in npcs() if q[0]==29); p=pos(); d={(1,0):'LEFT',(-1,0):'RIGHT',(0,1):'UP',(0,-1):'DOWN'}.get((p[0]-x,p[1]-y))
        if d and idle(): E.press(d,3,10); E.press('A',5,40); (q_(cena,3000) if not idle() and E.r8(0x56F)<2 else 0)
        S.G['pare']=0; print(k,p,(x,y),d,idle(),E.r8(0x56F),hex(E.r16(0xD0)),flush=True)
        if E.r8(0x56F)>=2 and E.r16(0xD0)==0x2d0:
            st=foto_estado(); congela(H); volta_estado(st); refresh(); esc(0); E.run(0,150); print(mode()); return grava_loja(b) if mode()=='menu' else 'sem menu'
