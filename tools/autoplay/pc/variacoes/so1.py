if not _os.path.exists(RUN+'/pontos/var_col3.zip'):
    S.abre('var_c3'); refresh(); print(ORDER); print(embarca()); print(q_(cidade,50,17),mapid(),pos()); print(salva('var_col3') if mapid()==413 else '-')
S.abre('var_col3'); refresh(); print(pos(),[e[:7] for e in exits()],[n for n in npcs() if n[0]==18])
S.G['pare']=1; r=fala(18); S.G['pare']=0; print(r,pos(),E.r8(0x56F),hex(E.r16(0xD0)))
E.draw(); E.shot(RUN+'/r0.png')
