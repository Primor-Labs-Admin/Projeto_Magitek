S.abre('daryl4'); refresh(); print(pos(),ORDER,alc(),[flag(i) for i in (0xC2,0xC3,0xC4,0xC5)])
if not _os.path.exists(RUN+'/pontos/var_letras.zip'):
    for x,y in ((75,38),(79,38),(79,43),(75,43)):
        for a,b,d in ((0,0,'UP'),(0,1,'UP')):
            q_(andar,(x+a,y+b),200)
            if pos()==(x+a,y+b): 
                E.press('UP',6,14); E.press('A',4,40); q_(segue,2000) if not idle() else 0
        print((x,y),pos(),[flag(i) for i in (0xC2,0xC3,0xC4,0xC5)])
    if all(flag(i) for i in (0xC2,0xC3,0xC4,0xC5)): print(salva('var_letras'))
if _os.path.exists(RUN+'/pontos/var_letras.zip'):
    C_=busca_sala('var_letras',299,(12,39),seg=170,maxd=9); print('CAMINHO',C_)
    if C_ is not None:
        S.abre('var_letras'); refresh()
        for x,y in C_: q_(entra,x,y); E.run(0,40); (q_(segue,3000) if not idle() else 0)
        q_(andar,(12,41),150); print(mapid(),pos(),salva('var_lapide2'))
