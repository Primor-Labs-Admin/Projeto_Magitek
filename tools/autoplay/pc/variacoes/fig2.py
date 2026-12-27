S.abre('volta_lojas_nikeah'); refresh(); print(q_(sai_mundo),mode(),wpos()); q_(embarca) if not no_ar() else 0; print(mode(),mapid(),av())
q_(decola) if mapid() in (6,7,11,12) else 0; print(mode(),av())
for x,y in ((60,84),(60,80),(70,80),(66,86),(58,72),(72,72),(56,84),(76,84),(64,70),(80,78)):
    p=q_(pousa,x,y); print((x,y),str(p)[:100],mode(),wpos(),mapid())
    if isinstance(p,tuple) and p[0] is True: break
r=q_(mundo,64,77); print(r,wpos()); E.run(M['UP'],40); E.run(0,60); (q_(segue,3000) if mode()=='campo' and not idle() else 0); refresh(); print(mode(),mapid(),pos())
if mode()=='campo' and mapid()>12:
    p='var_rua_eq_figaro'; print(salva(p)); open(VARDIR+'mapas.tsv','a').write('%s\t%d\t%d\t%d\t%d\tcampo\t%s\n'%(p,E.frames,mapid(),pos()[0],pos()[1],' '.join(str(n[0]) for n in npcs()))); print(alc())
E.draw(); E.shot(RUN+'/r1.png')
