print([(SP[i],hex(E.rom[0x46AC0+14*i]),E.rom[0x46AC0+14*i+6]) for i in range(24)])
for n in (1,3):
    S.abre('var_dv%d_luta'%n); refresh(); print(n,[E.r8(0x3ED8+2*i) for i in range(4)],[(c,[SP[i] for i in range(24) if E.r8(0x1A6E+54*c+i)==255]) for c in ORDER if c<12],[hp(c) for c in ORDER])
def prep2(n,alvos,seg=100):
    """baixa a vida dos alvos com magia de fogo/gelo/raio mirada neles: a mais forte que nao mata, medida por tentativa (foto antes de cada magia)"""
    if _os.path.exists(RUN+'/pontos/var_dv%d_des.zip'%n): return 'ja'
    S.abre('var_dv%d_luta'%n); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; t0=_time.time(); H=[]; parou=0
    tem=lambda c,s: c<12 and E.r8(0x1A6E+54*c+SP.index(s))==255
    quase=lambda c: E.r8(0x3EE5+2*ORDER.index(c))&2
    F=['Fire 3','Bolt 3','Ice 3','Fire 2','Bolt 2','Ice 2','Poison','Fire','Ice','Bolt']
    while _time.time()-t0<seg and inbattle():
        falta=[c for c in alvos if not quase(c)]
        if not falta and E.r8(0x3A3F)>=3: return salva('var_dv%d_des'%n),ORDER,bhp(),mhp(),E.r8(0x3A3F),H
        if menu_slot() is None: E.run(0,6); continue
        s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s); ok=False
        if falta and d<12:
            st=foto_estado(); v0=bhp(); q=max(falta,key=lambda c:v0[ORDER.index(c)]); i=ORDER.index(q)
            for sp in [x for x in F if tem(d,x)]:
                volta_estado(st)
                if b_magia_amigo(s,sp,i) is not True: continue
                for z in range(60):
                    E.run(0,10)
                    if bhp()[i]!=v0[i]: break
                E.run(0,40); v=bhp()
                if v[i]<v0[i] and all(v[ORDER.index(c)]>0 for c in alvos): ok=True; H.append((d,sp,q,v)); break
            if not ok: volta_estado(st)
        if not ok: faz(d,s,('defende',)); E.run(0,20)
    return 'nao deu',ORDER,bhp(),mhp(),E.r8(0x3A3F),H[-8:]
S.G['prep2']=prep2
print(prep2(1,[0,1,6],55)); print(prep2(3,[10,3,12],55))
