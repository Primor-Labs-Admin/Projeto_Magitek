def ordem_final(l,tem):
    """tela 'Determine order': escolhe a ordem l; tem = personagens na lista (pela ordem do id); depois End"""
    def ir(k):
        for i in range(40):
            y=E.r8(0x4E)
            if y==k: return True
            E.press('DOWN' if y<k else 'UP',4,12)
    for c in l: ir(tem.index(c)+1); E.press('A',4,20)
    E.draw(); E.shot(RUN+'/ordem.png'); ir(13); E.press('A',4,30)
def final(base,l,nome,nota,tem):
    """da tela de ordem ate o THE END"""
    f1='var_kv_'+slug(nome)
    if not _os.path.exists(RUN+'/pontos/%s.zip'%f1):
        S.abre(base); E.run(0,20); ordem_final(l,tem)
        for i in range(200):
            if inbattle(): break
            E.press('A',2,20)
        E.run(0,60); st=foto_estado(); assert inbattle(),'a luta nao abriu'
        print('comeca',mons(),mhp(),bhp(),flush=True); ok=False
        for t in range(6):
            if t: volta_estado(st); E.run(0,29*t)
            f0=E.frames; ult=None; mt=0
            while E.frames-f0<150000:
                if inbattle():
                    luta(S.G.get('pl_final') or pl_chefao,maxf=6000); m=(E.r16(0x11E0),tuple(mons())); 
                    if m!=ult: ult=m; print(E.frames-f0,m,mhp()[:6],bhp(),[E.r8(0x3ED8+2*i) for i in range(4)],flush=True)
                    if bhp() and all(h==0 for h in bhp()[:4]) : 
                        E.run(0,300)
                        if all(h==0 for h in bhp()[:4]): break
                else:
                    E.press('A',2,20)
                    if mapid() in (5,): break
                    if not inbattle(): mt+=1
                    else: mt=0
                    if mt>120: ok=bool(ult) and ult[0]==514; break
            print('tentativa',t,ok,mapid(),E.frames-f0,flush=True)
            if ok: break
        if not ok: return 'perdeu'
        print(salva(f1),flush=True)
    else: S.abre(f1)
    f0=E.frames; t0=_time.time()
    while E.frames-f0<141000: E.press('A',4,26)
    E.draw(); view(); return E.frames-f0,mapid(),grava_var('Historia '+nome,base,nota)
