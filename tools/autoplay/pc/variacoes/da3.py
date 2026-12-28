if not _os.path.exists(RUN+'/pontos/var_mog44.zip'):
    S.abre('itens_torre43'); refresh(); i=slots_(10)[4:].index('Moogle Charm')
    for n in ('Peace Ring','Guard Ring','Zephyr Cape','White Cape','RunningShoes','Cure Ring','Hyper Wrist','Atlas Armlet','Earrings','Fairy Ring','Jewel Ring','Star Pendant','Sprint Shoes','True Knight','Black Belt','Barrier Ring','Gold Hairpin'):
        if islot(n) is not None: print(n,reliquia(10,i,n))
        if 'Moogle Charm' not in slots_(10): break
    print(slots_(10)); print(salva('var_mog44') if 'Moogle Charm' not in slots_(10) else 'nao trocou')
print(base_andando('var_mog44','var_gmog',10))
if _os.path.exists(RUN+'/pontos/var_gmog.zip'):
    for e in (1,0,2):
        r=var('Danca Earth Blues','var_gmog',10,ac_pos(4,1,e,2),cmd=19,maxf=1800); print(e,str(r)[:200])
        if r[0]=='ok' or r=='ja existe': break
