t9=_time.time()
for rod in range(1,40):
    S.G['SEM_D']=rod
    for b,c in (('var_d4',3),('var_d4',12),('var_d4',6),('var_d2s',5),('var_d2',2),('var_d3m',10),('var_d1',1),('var_d1',0)):
        if _time.time()-t9>3300: break
        try: r=desesperado(b,c,60)
        except Exception as e:
            if 'Interrompido' in repr(e): raise
            r=repr(e)[:150]
        if r!='ja existe': open(VARDIR+'desesp.log','a').write('%d %s %d %s\n'%(rod,b,c,str(r)[:200]))
