for i,b in enumerate(('itens_torre44','itens_torre43','itens_torre45','itens_salvo3')):
    S.abre(b); refresh(); gr(3); E.run(0,30); print(b,mode(),idle(),pos(),ORDER,mapid()); abre_menu(3); E.run(0,20); cur(ORDER.index(10)); E.press('A',4,60); E.draw(); E.shot(RUN+'/r%d.png'%i); fecha()
