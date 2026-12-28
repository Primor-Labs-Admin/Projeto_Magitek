ALVO_HP=450; MIN_HP=90
def rage_linha(V,nome,a,b,alvos):
    """do ponto V (Gau no Veldt), abre uma luta-base com o Gau e grava os rages 'alvos'"""
    if not _os.path.exists(RUN+'/pontos/%s.zip'%nome):
        S.abre(V); refresh(); ok=False; q_(cuida,.95); q_(descansa) if islot('Tent') is not None or islot('Sleeping Bag') is not None else 0; refresh(); print([hp(c) for c in ORDER])
        for t in range(25):
            if not ate_luta(a,b): return 'sem luta'
            ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4) if E.r8(0x3ED8+2*i)<16]
            if 11 in ORDER:
                s=var_menu(11); n=mons(); print(n,mhp()[:4],s,bhp(),flush=True)
                if s is not None and sum(h for h in mhp()[:6] if h<60000)>=ALVO_HP and 'Intangir' not in n and min(h for h in bhp()[:len(ORDER)])>MIN_HP: ok=True; print(salva(nome)); break
            f0=E.frames
            with _cl.redirect_stdout(_io.StringIO()):
                if 11 in ORDER or 'Intangir' in mons():
                    while inbattle() and E.frames-f0<4000: E.run('L+R',30)
                if inbattle(): S.G['bfight'](maxf=30000)
                E.run(0,60); segue(3000) if not idle() and mode()!='mundo' else 0; refresh(); cuida(.8)
        if not ok: return 'sem base'
    H=[]; S.abre(nome); refresh(); l=[x for x in E.mem(0x257E,256) if x<255]
    for k in alvos:
        if k not in l: H.append((MONS[k],'nao sabe')); continue
        j=l.index(k); r=None
        for t in (1,2):
            r=var('Rage '+MONS[k],nome,11,ac_pos(j,0,t,2),prova=lambda v,C,I,k=k:(16 in C or 44 in C) and E.r8(0x33A8+2*ORDER.index(11))==k,maxf=1300+1300*min(t,1),nota='rage %d'%k)
            if r[0]=='ok' or r=='ja existe': break
        H.append((MONS[k],str(r)[:90]))
    return H

S.G['bfight']=lambda *a,**k: S.G['BF_ORIG'](*a,**k); S.G['tentativas']=3; S.G['plano']=pl_gau
print(com_ramos(rage_linha)('var_telstar','var_grt',(219,115),(219,114),[68]))
