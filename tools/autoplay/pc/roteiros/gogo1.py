print(S.abre('opc_gogo0')); refresh(); S.G['plano']=pl_torre; S.G['pos_luta']=.6; S.G['evita']=set()
print(reliquia(10,1,'Sprint Shoes'),reliquia(10,0,'Moogle Charm'))
GATS=triggers(); GUARDAS=(16,17,18)
print(entra(6,20)); print(ate(50,32))
print(busca3(lambda:pos()==(44,32) and idle(),seg=60)[0]); print(abre(43,32))
def lado41():
    # da direita (row 32/48) ate a fileira 28 e desce em 40 quando o guarda 16 esta a esquerda
    global GUARDAS
    GUARDAS=(18,); print(busca3(lambda:pos()==(40,28) and idle(),seg=40)[0],pos())
    def m0():
        if guarda(16)>37: return
        salta_b('DOWN'); salta_b('DOWN')
    print(tenta(m0,lambda:pos()==(40,32) and idle(),seg=30,lim=9000),pos())
lado41(); corre_((41,32)); print(abre(42,32),pos())
corre_((37,32))
def queda():
    if abs(guarda(16)-37)>1: return
    salta_b('UP',2)
    for k in range(80):
        if not idle(): break
        E.run(0,4)
    segue(4000); E.run(0,60)
print(tenta(queda,lambda:pos()[1]<20 and idle(),seg=30,lim=9000),pos())
print(bau_a(40,13),bau_a(35,16)); print(ate(46,17)); print(entra(52,13)); print(log_ok(),E.frames); print(salva('opc_b_gogo1'))
