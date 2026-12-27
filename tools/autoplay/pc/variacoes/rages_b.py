"""roda no daemon: grava uma variacao por rage conhecido na luta-base. A parte (0,1,2) vem do numero do jogo auxiliar"""
def grava_rages(base,parte,n,seg):
    t0=_time.time(); H=[]
    S.abre(base); refresh(); l=[x for x in E.mem(0x257E,256) if x<255]
    for j,k in enumerate(l):
        if j%n!=parte: continue
        if _time.time()-t0>seg: H.append('tempo'); break
        nome='Rage '+MONS[k]
        if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): continue
        r=None
        for t in range(3):
            r=var(nome,base,11,ac_pos(j,0,t%2,2),prova=lambda v,C,I,k=k:(16 in C or 44 in C) and E.r8(0x33A8+2*ORDER.index(11))==k,maxf=1300+1300*min(t,1),nota='rage %d'%k)
            if r[0]=='ok' or r=='ja existe': break
        if r[0]!='ok': H.append((j,k,MONS[k],str(r)[:90],E.r8(0x33A8+2*ORDER.index(11))))
    return H,_time.time()-t0
print(grava_rages(BASE_R if 'BASE_R' in globals() else 'var_gr1',{'3':0,'5':1,'6':2}[RUN[-1]],3,560))
