refresh(); GATS=triggers(); print(ate(50,32))
def vai28(x):
    def m():
        if abs(guarda(18)-48)<2: return
        corre_((48,32),lim=4); salta_b('UP',2)
        if pos()!=(48,30): return
        salta_b('UP',2)
    print(tenta(m,lambda:pos()[1]==28 and idle(),seg=25,lim=9000),pos()); print(corre_((x,28)),pos())
def d44():
    if abs(guarda(18)-44)<2: return
    salta_b('DOWN',2); salta_b('DOWN',2)
def u44():
    if abs(guarda(18)-44)<2: return
    salta_b('UP',2); salta_b('UP',2)
vai28(44); print(tenta(d44,lambda:pos()==(44,32) and idle(),seg=20,lim=9000),pos())
print(abre(43,32)); print(tenta(u44,lambda:pos()==(44,28) and idle(),seg=20,lim=9000),pos())
corre_((40,28))
def m0():
    if guarda(16)>37: return
    salta_b('DOWN'); salta_b('DOWN')
print(tenta(m0,lambda:pos()==(40,32) and idle(),seg=20,lim=9000),pos()); corre_((37,32))
def m1():
    if guarda(16)<39: return
    salta_b('UP',2)
    if pos()!=(37,30): return
    corre_((33,30),lim=6)
    if pos()[1]==30 and pos()[0]<=34: salta_b('UP')
print(tenta(m1,lambda: pos()[1]==28 and pos()[0]<35 and idle(),seg=30,lim=9000),pos())
print(corre_((31,28)))
def m2():
    if guarda(16)<35 or guarda(17)<33: return
    salta_b('DOWN')
    if pos()[1]!=30: return
    salta_b('DOWN')
    if pos()[1]!=32: return
    corre_((29,32),lim=6); salta_b('LEFT')
print(tenta(m2,lambda: pos()[0]<=27 and idle(),seg=30,lim=9000),pos()); print(bau_a(25,31)); corre_((27,32))
def m3():
    if guarda(17)<33 or guarda(16)<36: return
    salta_b('RIGHT')
    if pos()!=(29,32): return
    corre_((31,32),lim=4); salta_b('UP')
    if pos()[1]==30: salta_b('UP')
print(tenta(m3,lambda: pos()[1]==28 and idle(),seg=30,lim=9000),pos()); print(entra(21,33)); print(log_ok(),salva('opc_b_gogo2'))
