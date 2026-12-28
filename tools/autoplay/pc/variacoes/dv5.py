def des2(base,c,ajuda,seg=100):
    """ataque desesperado a partir de uma luta com inimigos fracos; a ajudante gasta sorteios com magias leves e cada tentativa sai de um estado diferente"""
    q,n=DES[c]; nome='Ataque desesperado '+n
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    t0=_time.time(); H=[]; S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
    i=ORDER.index(c); quase=lambda: E.r8(0x3EE5+2*i)&2 and bhp()[i]>0; mg=[x for x in ('Slow','Sleep','Stop','Scan') if E.r8(0x1A6E+54*ajuda+SP.index(x))==255]
    if not quase(): return 'vida alta',bhp()
    st=foto_estado(); passo=0
    while _time.time()-t0<seg:
        volta_estado(st); s=var_menu(c,2500)
        if s is None or not quase(): H.append('x'); break
        r0=foto_estado()
        for e in range(3):
            volta_estado(r0); E.run(0,1+11*e); b0=E.r8(0xBE); sel(s,0); E.press('A',4,20); E.press('A',4,2); ok=False
            for z in range(400):
                E.run(0,2)
                if E.r8(0x3F2F)>>i&1: ok=True; break
                if E.r8(0x3A7D)==2*i and E.r8(0x3A7C)==0 and z>120: break
                if not inbattle(): break
            if ok: g=var_corre(700); return grava_var(nome,base,'golpe %d, tentativa %d, vistos %s'%(q,len(H)+1,g)),len(H),bhp(),mhp()[:3],g
            H.append(b0)
        volta_estado(st); sa=var_menu(ajuda,2500)
        if sa is None or not quase(): H.append('a'); break
        faz(ajuda,sa,('magia',mg[passo%len(mg)])); passo+=1; E.run(0,30); st=foto_estado()
    return 'nao saiu',len(H),H[-40:],bhp(),passo
S.G['des2']=des2
for c in (10,3,12): print(des2('var_dv3_des',c,8,60),flush=True)
