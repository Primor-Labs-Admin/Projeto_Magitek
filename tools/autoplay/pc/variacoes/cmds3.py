def runic3(c,s):
    if not b_magia_amigo(s,'Cure 2',ORDER.index(6)): pass
    E.run(0,60); s=var_menu(6,4000)
    if s is None: return False
    b=bpm(s)
    if not ac_cmd(11,0)(6,s): return False
    s2=var_menu(0,3000); S.G['mp0']=(s,b)
    if s2 is None: return False
    return faz(0,s2,('magia','Fire'))
print('runic',str(var('Comando Runic absorvendo','var_gr2',6,runic3,prova=lambda v,C,I:11 in C and bpm(S.G['mp0'][0])>S.G['mp0'][1],maxf=1500))[:260], S.G.get('mp0'))
if not _os.path.exists(RUN+'/pontos/var_coin1.zip'):
    S.abre('volta_coin_0'); refresh(); print(q_(embarca),mapid(),pos()); print(q_(decola),mode(),av())
    for x,y in ((84,60),(90,60),(80,70),(100,90),(84,113)):
        p=q_(pousa,x,y); print(x,y,p,mode(),wpos(),mapid())
        if mode()=='mundo': break
    print(salva('var_coin1'))
