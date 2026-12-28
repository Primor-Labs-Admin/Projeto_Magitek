def l38():
    base='var_rua_eq_marandaeq'
    for k in range(5):
        S.abre(base); refresh(); E.run(0,1+97*k); blocked.clear(); q_(andar,(7,15),200); r=q_(entra,6,12); E.run(0,40); print(k,mapid(),pos(),flush=True)
        if mapid()==290:
            fala2(16); E.run(0,40)
            if mode()=='menu': return grava_loja(base)
