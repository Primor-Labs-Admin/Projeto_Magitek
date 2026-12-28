S.abre('var_coin1'); refresh(); print(q_(andar,(8,36),300),pos(),mapid())
for i in range(20):
    if mode()=='mundo': break
    E.run(M['DOWN'],16); E.run(0,20)
refresh(); E.run(0,60); print(mode(),mapid(),wpos(),ORDER)
if mode()=='mundo':
    a=wpos()
    for d in ((1,0),(-1,0),(0,1),(0,-1),(2,0),(0,2)):
        r=ate_luta(a,(a[0]+d[0],a[1]+d[1])); print(d,r)
        if r or inbattle(): break
    ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; s=var_menu(9); print(mons(),mhp()[:4],s,[[E.r8(0x202E+12*q+3*i) for i in range(4)] for q in range(4)])
    if s is not None: print(salva('var_gcoin')); print(str(var('Comando GP Rain','var_gcoin',9,ac_cmd(24),cmd=24,maxf=1500))[:300])
E.draw(); E.shot(RUN+'/r0.png')
