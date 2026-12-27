def fala2(n):
    x,y=next(((q[1],q[2]) for q in npcs() if q[0]==n),(0,0)); m=mapid()
    for dx,dy,d in ((0,1,'UP'),(0,2,'UP'),(2,0,'LEFT'),(-2,0,'RIGHT'),(0,-2,'DOWN'),(0,3,'UP'),(1,0,'LEFT'),(-1,0,'RIGHT')):
        a=(x+dx,y+dy); blocked.clear()
        if pos()!=a and not bfs(*pos(),lambda u,v:(u,v)==a): continue
        q_(andar,a,80)
        if pos()!=a or mapid()!=m: continue
        E.press(d,3,12); E.press('A',5,40)
        if not idle(): return True
    return False
def fora_casa():
    e=next(((e[0],e[1]) for e in saidas() if e[2]==157),None)
    if e: q_(entra,*e); E.run(0,40); refresh()
    return mapid()
def dorme():
    """estalagem de Mobliz (157 -> 160)"""
    q_(entra,22,36); E.run(0,40); refresh()
    for n in [q[0] for q in npcs() if q[0]>15]:
        fala2(n)
        for i in range(40):
            if E.r8(0x56F)>=2 and E.r8(0xBA): break
            if idle(): break
            E.run(0,15)
            if i%4==3 and E.r8(0x56F)<2: E.press('A',4,10)
        if E.r8(0x56F)>=2:
            esc(0); segue(6000); break
        if not idle(): segue(3000)
    E.run(0,60); refresh(); r=[hp(c) for c in ORDER]; return r,gil(),fora_casa()
def compra_mob(l):
    q_(entra,26,21); E.run(0,40); refresh(); fala2(16); E.run(0,60)
    for i in range(10):
        if mode()=='menu': break
        E.press('A',4,40)
    r=compra(l) if mode()=='menu' else 'sem loja'; fecha(); E.run(0,60)
    for i in range(8):
        if mode()=='campo' and idle(): break
        E.press('B',4,60)
    refresh(); return r,fora_casa()
def mobliz(l=()):
    """do Veldt: entra em Mobliz, dorme, compra e volta"""
    for k in range(5):
        if mapid()==157: break
        q_(wgoto,220,115); E.run(0,60); refresh()
        if mode()=='campo' and not idle(): segue(3000)
    r=[dorme()]
    if l: r.append(compra_mob(l))
    for k in range(3):
        if mapid()!=157: break
        q_(andar,(18,41),100); E.run('DOWN',40); E.run(0,120); refresh()
        if mode()!='mundo' and not idle(): segue(3000)
    refresh(); return r,mode(),wpos()
S.G.update(mobliz=mobliz,dorme=dorme)
def print2(*a,**k): pass
def pl_gau(c,s):
    a=cura_acao(c,s,.45)
    if a: return a
    if c==11: return ('defende',)
    if c==5: return ('blitz','Suplex' if max([h for h in mhp()[:6] if h<65535]+[0])>200 else 'AuraBolt')
    return ('ataque',)
S.G['pl_gau']=pl_gau
def temt(n):
    return next((E.r8(0x1969+j) for j in range(256) if E.r8(0x1869+j)==ITEMS.index(n)),0)
def foge_(lim=5000):
    """formacao fraca: vence; forte: foge. Depois cura com pocoes e, se nao bastar, Tent"""
    f0=E.frames; h=sum(x for x in mhp()[:6] if x<60000); forte=h>1100 or 'Intangir' in mons()
    while forte and inbattle() and E.frames-f0<lim: E.run('L+R',30)
    if inbattle(): q_(S.G['bfight'],20000)
    E.run(0,60)
    if not idle() and mode(4)!='mundo': q_(segue,3000)
    refresh()
    v=lambda: min(hp(c)[0]/hp(c)[1] for c in ORDER)
    if v()<.6:
        l=[('Fenix Down',4)] if temt('Fenix Down')<2 and gil()>2500 else []
        l+=[('Potion',8)] if temt('Potion')<4 and gil()>5000 else []
        q_(mobliz,l); refresh()
    S.G['nn']=S.G.get('nn',0)+1
    if S.G['nn']%6==0: print('   ',S.G['nn'],E.r8(0x1FA5),ORDER,[hp(c)[0] for c in ORDER],[E.r8(0x1608+37*c) for c in ORDER],{n:temt(n) for n in ('Potion','Fenix Down','Tent','Tonic')},gil(),flush=True)
def volta_gau(a,b,seg=300):
    """vence lutas no Veldt ate o Gau voltar"""
    t0=_time.time()
    while 11 not in ORDER and _time.time()-t0<seg:
        st=foto_estado()
        if not ate_luta(a,b): return False
        if 'Intangir' in mons() or 'Cactrot' in mons(): foge_(); continue
        q_(S.G['bfight'],30000); E.run(0,60); q_(segue,3000) if not idle() and mode(4)!='mundo' else 0; refresh()
        if not any(hp(c)[0] for c in ORDER) or mapid()>1: volta_estado(st); E.run(0,31); refresh(); continue
        q_(cuida,.8)
    return 11 in ORDER
def veldt_alvo(base,k,ab,fora_,nome,seg=500):
    """vai de 'base' ate aprender o rage k. ab=(a,b) casas no Veldt; fora_=(pouso,a,b) terreno com encontro fora do Veldt"""
    t0=_time.time(); S.abre(base); refresh(); q_(cuida,.9); q_(descansa); refresh()
    if 11 not in ORDER: print('sem o Gau; traz de volta',volta_gau(*ab),salva(nome+'g'),flush=True)
    F={f for f in range(512) if E.r8(0x1DDD+f//8)>>(f&7)&1 and k in forma_mons(f)}
    P=plano_veldt(F,30 if fora_ else 0,300); print('formacoes',F,'planos',P,flush=True)
    if not P: return 'sem plano'
    n=P[0][1]
    if n:
        print(embarca(),pousa(*fora_[0]),wpos(),flush=True); E.run(0,60); refresh(); a5=E.r8(0x1FA5); i=0
        while i<n:
            if not ate_luta(*fora_[1:]): return 'sem luta fora',wpos()
            i+=1; print('fora',i,E.r16(0x11E0),mons(),flush=True); foge_()
            if E.r8(0x1FA5)!=a5: return 'era Veldt'
        print(embarca(),pousa(*ab[0]),wpos(),salva(nome+'f'),flush=True); E.run(0,60); refresh(); q_(cuida,.9)
        if wpos() not in ab: q_(mundo,*ab[0])
    while _time.time()-t0<seg:
        P=plano_veldt(F,0,300); S.G['nlv']=S.G.get('nlv',0)+1
        if S.G['nlv']%15==0: print('  salvo',salva('%s_%d'%(nome,S.G['nlv'])),P[:1],flush=True)
        st=foto_estado(); prox=veldt_seq(0,1)[0]
        if not ate_luta(*ab): return 'sem luta'
        f=E.r16(0x11E0)
        if f!=prox: print('  esperava',prox,'veio',f,P)
        if f in F and 11 in [E.r8(0x3ED8+2*i) for i in range(4)]:
            ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; s=var_menu(11,6000); print('ALVO',f,mons(),s,flush=True)
            if s is not None and sel(s,1):
                E.press('A',4,20); E.press('A',4,20)
                for i in range(200):
                    if not inbattle(): break
                    E.run(0,20)
            E.run(0,60); q_(segue,3000) if not idle() and mode(4)!='mundo' else 0; refresh(); print(salva(nome+'l'),ORDER,flush=True)
            r=volta_gau(ab[0],ab[1]); refresh(); print('Gau voltou',r,k in rages(),salva(nome),flush=True); return r and k in rages()
        foge_()
        if mapid()>1 or not any(hp(c)[0] for c in ORDER): volta_estado(st); E.run(0,23); refresh(); print('  derrota desfeita',f,mons(),flush=True)
    return 'tempo',plano_veldt(F,0,160)

S.G['bfight']=lambda *a,**k: S.G['BF_ORIG'](*a,**k); S.G['tentativas']=3; S.G['plano']=pl_gau; S.G['fugir']=0

S.G['nlv']=0; S.G['nn']=0
print(com_ramos(veldt_alvo)('var_overc',15,((219,115),(219,114)),None,'var_overd',3400))
