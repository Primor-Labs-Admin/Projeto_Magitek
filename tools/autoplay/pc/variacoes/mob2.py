def cartas():
    S.abre('var_rua_eq_mobliz'); refresh(); H=[]
    fl=lambda:[flag(i) for i in range(0x27e,0x28e)]
    def casa(x,y,ns):
        q_(entra,x,y); E.run(0,30); r=None
        for n in ns:
            if any(q[0]==n for q in npcs()): 
                S.G['pare']=1; fala2(n); 
                if not idle() and E.r8(0x56F)<2: q_(cena,3000)
                S.G['pare']=0; r=hex(E.r16(0xD0)); print('   ',mapid(),n,r,E.r8(0x56F),fl(),flush=True)
                if E.r8(0x56F)>=2: return r
        return r
    def fora():
        x,y,p={165:(11,26,(11,25)),163:(50,17,(50,16))}[mapid()]
        for i in range(4):
            q_(andar,p,120); E.run(M['DOWN'],40); E.run(0,60)
            if not idle(): q_(segue,3000)
            if mapid()==157: refresh(); return
        print('preso',mapid(),pos())
    for k in range(6):
        casa(6,20,(17,18)); fora()
        r=casa(16,16,(16,))
        if E.r8(0x56F)>=2:
            st=foto_estado(); congela(H); volta_estado(st); refresh(); esc(0); segue(3000); print(k,r,gil(),fl(),flush=True)
        fora()
        q_(entra,26,21); E.run(0,30); fala2(16); print('loja',mode(),flush=True)
        for i in range(8):
            if mode()=='campo' and idle(): break
            E.press('B',4,60)
        refresh(); q_(entra,*next((e[0],e[1]) for e in saidas() if e[2]==157)); E.run(0,40); print('rua',mapid(),pos(),fl(),flush=True)
    return H
S.abre('var_rua_eq_mobliz'); refresh(); print(len(com_ramos(cartas)()))
