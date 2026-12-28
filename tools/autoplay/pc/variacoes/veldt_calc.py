"""Veldt sem sorte: a formacao depende so de $1FA2/$1FA3 (sorteio, +1 por luta de qualquer lugar) e $1FA5 (bloco, +1 por luta no Veldt).
veldt_prev(alvos,fora) simula 'fora' lutas em outro terreno e depois o Veldt; plano_veldt diz quantas lutas fora encurtam o caminho"""
def veldt_seq(fora=0,n=80,st=None):
    a2,a3,a5=st or (E.r8(0x1FA2),E.r8(0x1FA3),E.r8(0x1FA5)); o=[]; tb=0xFD00
    def rnd():
        nonlocal a2,a3
        a2=(a2+1)&255
        if a2==0: a3=(a3+0x17)&255
        return (R[tb+a2]+a3)&255
    for i in range(fora): rnd()
    B=[E.r8(0x1DDD+i) for i in range(64)]
    for i in range(n):
        a5=(a5+1)&255; g=a5&63
        while not B[g]: g=(g+1)&63
        a5=g; k=rnd()&7
        while not B[g]>>k&1: k=(k+1)&7
        o.append(8*g+k)
    return o
def plano_veldt(alvos,maxf=12,n=120):
    r=[]
    for f in range(maxf+1):
        s=veldt_seq(f,n); q=[i for i,x in enumerate(s) if x in alvos]
        if q: r.append((f+q[0]+1,f,q[0]+1,s[q[0]]))
    return sorted(r)[:4]
S.G.update(veldt_seq=veldt_seq,plano_veldt=plano_veldt)
