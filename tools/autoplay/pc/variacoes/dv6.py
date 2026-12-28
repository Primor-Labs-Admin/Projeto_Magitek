import random as _rnd
T_=E.rom[0xFD00:0xFE00]
def des3(base,c,ajudas,seg=100,ks=(1,),sem=0):
    """ataque desesperado com o sorteio previsto: o golpe sai quando a tabela C0FD00 no indice $BE+k tem o meio byte baixo 0. As ajudantes gastam sorteios ate cair num indice bom"""
    q,n=DES[c]; nome='Ataque desesperado '+n; _rnd.seed(sem)
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    t0=_time.time(); S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; H=[]; vis=set()
    i=ORDER.index(c); quase=lambda: E.r8(0x3EE5+2*i)&2 and bhp()[i]>0 and inbattle(); fila=[foto_estado()]; nt=0
    while fila and _time.time()-t0<seg:
        st=fila.pop(_rnd.randrange(len(fila))); volta_estado(st)
        s=var_menu(c,2000)
        if s is None or not quase(): continue
        r0=foto_estado(); b=E.r8(0xBE); k=next((k for k in ks if T_[(b+k)&255]&15==0),None)
        if k and (b,k) not in vis:
            vis.add((b,k)); nt+=1; sel(s,0); E.press('A',4,20); E.press('A',4,2); ok=False; tr=[]
            for z in range(500):
                E.run(0,2); x=E.r8(0xBE)
                if not tr or tr[-1][1]!=x: tr.append((z,x,E.r8(0x3A7C),E.r8(0x3A7D)))
                if E.r8(0x3F2F)>>i&1: ok=True; break
                if not inbattle(): break
            if ok: g=var_corre(700); return grava_var(nome,base,'golpe %d, sorteio %d+%d, vistos %s'%(q,b,k,g)),nt,bhp(),mhp()[:3],g
            H.append((b,k,tr[:6]))
        for a in ajudas:
            mg=['defende']+[x for x in ('Slow','Sleep','Stop','Scan','Mute','Haste','Safe') if a<12 and E.r8(0x1A6E+54*a+SP.index(x))==255]
            for m in _rnd.sample(mg,min(2,len(mg))):
                volta_estado(r0); sa=var_menu(a,1500)
                if sa is None: break
                r=faz(a,sa,('magia',m) if m!='defende' else ('defende',)); E.run(0,20+_rnd.randrange(60))
                for z in range(40):
                    E.run(0,10)
                    if menu_slot() is not None: break
                if quase(): fila.append(foto_estado())
        fila=fila[-30:]
    return 'nao saiu',nt,H[-6:],bhp(),len(fila),int(_time.time()-t0)
S.G['des3']=des3
