def vai_loja(base,m,n,xy,seg=80):
    C=busca_sala(base,m,xy,seg=seg,maxd=5); print('CAMINHO',C)
    if C is None: return 'sem caminho'
    S.abre(base); refresh()
    for x,y in C: q_(entra,x,y); E.run(0,40); (q_(segue,3000) if not idle() else 0)
    ok=fala2(n); (q_(cena,3000) if mode()!='menu' and not idle() and E.r8(0x56F)<2 else 0); E.run(0,40)
    if mode()=='menu': return grava_loja(base)
    if E.r8(0x56F)>=2: H=[]; congela(H); return H
    return 'sem menu',ok,pos(),mode(),hex(E.r16(0xD0))
print(vai_loja('var_rua_eq_figaro',59,24,(10,15))); print(vai_loja('var_rua_eq_figaro',59,25,(44,16)))
