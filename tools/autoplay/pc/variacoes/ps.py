def toca(n,k):
    x,y=next((q[1],q[2]) for q in npcs() if q[0]==n); blocked.clear(); S.G['pare']=1
    for dx,dy in ((0,1),(1,0),(-1,0),(0,-1)):
        q_(andar,(x+dx,y+dy),100)
        x,y=next((q[1],q[2]) for q in npcs() if q[0]==n); p=pos(); d={(1,0):'LEFT',(-1,0):'RIGHT',(0,1):'UP',(0,-1):'DOWN'}.get((p[0]-x,p[1]-y))
        if d and idle():
            E.press(d,3,10); E.press('A',5,40); (q_(cena,3000) if not idle() and E.r8(0x56F)<2 else 0); break
        if not idle(): break
    S.G['pare']=0; return p,(x,y),d,E.r8(0x56F),hex(E.r16(0xD0)),mode()
def fant(H):
    for b in ('volta_ini_trem4','volta_ini_trem5'):
        S.abre(b); refresh(); ns=[q[0] for q in npcs() if q[0]>15 and q[0]!=29]
        for n in ns:
            S.abre(b); refresh()
            if not any(q[0]==n for q in npcs()): continue
            r=toca(n,0); print(b,n,r,flush=True)
            if E.r8(0x56F)>=2:
                st=foto_estado(); (congela(H) if not H else 0); volta_estado(st); refresh(); esc(0); q_(segue,3000); refresh(); print(ORDER,[E.r8(0x1600+37*c) for c in range(16)],pos())
                if len(ORDER)>2: return salva('var_fant')
