RU={'5':[('marandaeq',66,226)]}[RUN[-1]]
for nome,x,y in RU:
    p='var_rua_eq_'+nome
    if _os.path.exists(RUN+'/pontos/%s.zip'%p): continue
    try:
        S.abre('volta_lojas_nikeah'); refresh(); r=q_(cidade,x,y); q_(segue,3000) if not idle() and mode()=='campo' else 0; refresh(); print(nome,str(r)[:120],mode(),mapid(),pos(),wpos(),flush=True)
        if mode()=='campo' and mapid()>12:
            print(salva(p)); open(VARDIR+'mapas.tsv','a').write('%s\t%d\t%d\t%d\t%d\tcampo\t%s\n'%(p,E.frames,mapid(),pos()[0],pos()[1],' '.join(str(n[0]) for n in npcs())))
    except Exception as e:
        if 'Interr' in repr(e): raise
        print(nome,repr(e)[:150])
