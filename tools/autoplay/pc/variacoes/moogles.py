
N_=1; PT_=0
"""roda no daemon: vai aos NPCs e gatilhos das perguntas e lojas que faltam, a partir do ponto salvo mais proximo (mapas.tsv).
PARTE/N_ dividem o trabalho entre os jogos auxiliares"""
import lojas as _lj, bisect as _bis
if callable(S.G.get('foge')): S.G['foge']=0
if 'pct_cache' not in S.G: S.G['pct_cache']=None
def _temvar(nome): return _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome))
MAPAS={}
for l in open(VARDIR+'mapas.tsv'):
    x=l.rstrip('\n').split('\t')
    if x[5]=='campo': MAPAS.setdefault(int(x[2]),[]).append((x[0],int(x[1]),(int(x[3]),int(x[4])),set(int(a) for a in x[6].split())))
def entradas_rom():
    """(mapa de origem, x, y, mapa destino) das tabelas de saidas curtas e longas"""
    o=[]
    for base,tam,ml in ((0x1FBB00,6,0),(0x2DF480,7,1)):
        for m in range(415):
            a=R[base+2*m]|R[base+2*m+1]<<8; b=R[base+2*m+2]|R[base+2*m+3]<<8
            for i in range(a,b,tam):
                e=R[base+i:base+i+tam]; d=(e[3]|e[4]<<8)&0x1ff if ml else (e[2]|e[3]<<8)&0x1ff; o.append((m,e[0],e[1],d))
    return o
ENT=entradas_rom()
def congela(H,prof=0):
    """a pergunta esta na tela: guarda o ponto e grava todas as respostas, inclusive das perguntas seguintes"""
    d=E.r16(0xD0); n=E.r8(0x56F); nome='esc_%x_%d'%(d,E.frames)
    if all(_temvar('Escolha %x.%d'%(d,k)) for k in range(n)): return
    E.run(0,20)
    if not _os.path.exists(RUN+'/pontos/%s.zip'%nome): salva(nome); open(VARDIR+'escolhas.tsv','a').write('%x\t%d\t%d\t%d\t%d\t%s\n'%(d,E.frames,n,E.r8(0x56E),mapid(),nome))
    for k in range(n):
        try: r=var_escolha(d,k,nome)
        except Exception as e: r='ERRO '+repr(e)[:100]
        H.append('%x.%d %s'%(d,k,str(r)[:60])); print('   ',H[-1],flush=True)
        if prof<7 and E.r8(0x56F)>=2 and E.r8(0xBA) and E.r16(0xD0)!=d and mode()!='batalha': congela(H,prof+1)
def grava_loja(base):
    E.run(0,40); k=E.r8(0x201); nome='Loja %03d'%k; l=[a for a,b in loja(k)]
    if _temvar(nome): fecha(); return nome+' ja existe'
    cur(0,3); E.press('A',4,60)
    for i in range(len(l)): cur(i); E.run(0,40)
    E.press('B',4,50); cur(1,3); E.press('A',4,60); E.press('B',4,50); fecha(); E.run(0,60)
    return nome,grava_var(nome,base,'%s'%', '.join(str(i if isinstance(i,str) else ITEMS[i]) for i in l))
def tenta(base,m,tipo,n,xy,cam=()):
    """abre 'base', passa pelas portas 'cam' e aciona o alvo. Devolve o que aconteceu"""
    S.abre(base); refresh(); PEND.clear(); blocked.clear()
    if E.r8(0x56F)>=2 or not idle(): q_(segue,2000)
    for x,y in cam:
        a=mapid(),pos(); q_(entra,x,y); E.run(0,40)
        if mapid()==a[0] and abs(pos()[0]-x)+abs(pos()[1]-y)<4 or (mapid(),pos())==a: return 'porta fechada'
    if mapid()!=m: return 'mapa errado %d'%mapid()
    H=[]; S.G['pare']=1
    try:
        for t in range(3):
            if tipo=='npc':
                if not any(q[0]==n for q in npcs()): return 'sem npc'
                r=q_(fala,n)
                if r=='nao consegui':      # vendedor atras de balcao: fala a duas casas
                    x,y=next(((q[1],q[2]) for q in npcs() if q[0]==n),(0,0))
                    for dx,dy,d in ((2,0,'LEFT'),(-2,0,'RIGHT'),(0,-2,'DOWN'),(0,2,'UP'),(0,3,'UP')):
                        a=(x+dx,y+dy); blocked.clear()
                        if pos()!=a and not bfs(*pos(),lambda u,v:(u,v)==a): continue
                        q_(andar,a,80)
                        if pos()!=a or mapid()!=m: continue
                        E.press(d,3,12); E.press('A',5,40)
                        if not idle(): r='falou; '+str(q_(cena,3000)); break
            else:
                r=q_(andar,xy,150)
                if pos()!=xy:
                    if abs(pos()[0]-xy[0])+abs(pos()[1]-xy[1])>1:
                        for dx,dy in ((0,1),(1,0),(-1,0),(0,-1)):
                            q_(andar,(xy[0]+dx,xy[1]+dy),150)
                            if abs(pos()[0]-xy[0])+abs(pos()[1]-xy[1])==1: break
                    if abs(pos()[0]-xy[0])+abs(pos()[1]-xy[1])!=1: return 'nao chego',pos()
                    dx,dy=xy[0]-pos()[0],xy[1]-pos()[1]; d='RIGHT' if dx>0 else 'LEFT' if dx<0 else 'DOWN' if dy>0 else 'UP'
                    E.run(M[d],16); E.run(0,10)
                if idle():
                    for d in ('UP','DOWN','LEFT','RIGHT'):
                        E.press(d,2,8); E.press('A',4,30)
                        if not idle(): break
                r=q_(cena,3000) if not idle() else 'nada'
            E.run(0,10)
            if mode()=='menu': H.append(str(grava_loja(base))); return H
            if E.r8(0x56F)>=2 and E.r8(0xBA): congela(H); return H or 'pergunta ja gravada %x'%E.r16(0xD0)
            if mapid()!=m: return 'mudou de mapa'
        return 'falou sem pergunta',str(r)[-50:]
    finally: S.G['pare']=0
def alvos_que_faltam():
    al=_lj.alvos(); K=[x[0] for x in al]; o=[]
    f={}
    for l in open(VARDIR+'lista.tsv'):
        x=l.rstrip('\n').split('\t')
        if x[0]=='Escolha':
            d,k=x[1].split('->')[0].split()[0].split('.') if 0 else x[1].split()[0].split('.')
            if not _temvar('Escolha %s.%s'%(d,k)): f[int(d,16)]=x[6]
    for d,s in f.items():
        g=re.match(r'mapa (\d+) (npc (\d+)|gatilho) \((\d+),(\d+)\)',s)
        if g: o.append(('esc %x'%d,int(g[1]),'npc' if g[3] else 'gatilho',int(g[3] or 0),(int(g[4]),int(g[5]))))
    for i in range(0xA0000,0xCE600):
        if R[i]==0x9B and R[i+1]<87 and not _temvar('Loja %03d'%R[i+1]):
            j=_bis.bisect_right(K,i-0xA0000)-1
            for x in al:
                if x[0]==K[j] and x[1]=='npc' and i-0xA0000-K[j]<400: o.append(('loja %d'%R[i+1],x[2],'npc',x[5],(x[3],x[4])))
    return o
def corre_alvos(parte,n,seg=560):
    t0=_time.time(); vis=set(); A=alvos_que_faltam(); print(len(A),'alvos')
    for i,(rot,m,tipo,k,xy) in enumerate(A):
        if i%3!=PT_ or (m,tipo,k,xy) in vis: continue
        if _time.time()-t0>seg: print('tempo'); break
        vis.add((m,tipo,k,xy)); C=[]
        P_=sorted(MAPAS.get(m,[]),key=lambda p:(not p[0].startswith('var_rua_eq'),p[1]))
        P_=[p for p in P_ if tipo!='npc' or k in p[3]]
        if P_: C+=[(p[0],()) for p in (P_[0],P_[len(P_)//2],P_[-1])]
        for a,x,y,d in ENT:
            if d==m and a!=m and a>2:
                Q=sorted(MAPAS.get(a,[]),key=lambda p:(not p[0].startswith('var_rua_eq'),p[1]))
                if Q: C+=[(p[0],((x,y),)) for p in {Q[0],Q[len(Q)//2],Q[-1]} ] if 0 else [(Q[j][0],((x,y),)) for j in sorted({0,len(Q)//2,len(Q)-1})]
        for a,x,y,d in ENT:
            if d==m and a!=m and a>2:
                for a2,x2,y2,d2 in ENT:
                    if d2==a and a2 not in (a,m) and a2>2:
                        Q=sorted(MAPAS.get(a2,[]),key=lambda p:(not p[0].startswith('var_rua_eq'),p[1]))
                        if Q: C+=[(Q[j][0],((x2,y2),(x,y))) for j in sorted({0,len(Q)-1})]
        C=[(p_[0],((x,y),)) for p_ in P_[:1]+P_[-1:] for a,x,y,d in ENT if a==m and d==m][:14]+C if P_ else C
        C=list(dict.fromkeys(C))[:26]; H=[]
        for b,cam in C:
            try: r=tenta(b,m,tipo,k,xy,cam)
            except Exception as e:
                if 'Interrompido' in repr(e): raise
                r='ERRO '+repr(e)[:80]
            H.append((b,cam,r))
            if isinstance(r,list) or str(r).startswith('pergunta ja'): break
        print(rot,m,tipo,k,xy,'->',H[-1] if H and isinstance(H[-1][2],list) else [(h[0],str(h[2])[:50]) for h in H][:5],flush=True)
    print('FIM')
def fala2(n):
    x,y=next(((q[1],q[2]) for q in npcs() if q[0]==n),(0,0)); m=mapid()
    for dx,dy,d in ((0,1,'UP'),(2,0,'LEFT'),(-2,0,'RIGHT'),(0,-2,'DOWN'),(0,2,'UP'),(0,3,'UP'),(1,0,'LEFT'),(-1,0,'RIGHT')):
        a=(x+dx,y+dy); blocked.clear()
        if pos()!=a and not bfs(*pos(),lambda u,v:(u,v)==a): continue
        q_(andar,a,80)
        if pos()!=a or mapid()!=m: continue
        E.press(d,3,12); E.press('A',5,40)
        if not idle(): return True
    return False
def varre(base,seg=150,maxd=4):
    t0=_time.time(); A=alvos_que_faltam(); S.abre(base); refresh(); blocked.clear(); fila=[(0,foto_estado())]; vis=set(); feito=set(); H=[]; salas=0
    while fila and _time.time()-t0<seg:
        d,st=fila.pop(0); volta_estado(st); refresh(); blocked.clear(); r=regiao(); k=(mapid(),min(r) if r else pos())
        if k in vis: continue
        vis.add(k); salas+=1; m=mapid()
        for rot,mm,tipo,n,xy in A:
            if mm!=m or (mm,tipo,n,xy) in feito: continue
            if tipo=='npc' and not any(q[0]==n for q in npcs()): continue
            volta_estado(st); refresh(); S.G['pare']=1
            try:
                if tipo=='npc': ok=fala2(n)
                else:
                    if not any((xy[0]+i,xy[1]+j) in r for i,j in ((0,0),(0,1),(1,0),(-1,0),(0,-1))): continue
                    q_(andar,xy,120); ok=True
                    if idle(): E.press('UP',3,10); E.press('A',4,40)
                if mode()!='menu' and not idle() and E.r8(0x56F)<2: q_(cena,3000)
                E.run(0,30); S.G['pare']=0
                if mode()=='menu': feito.add((mm,tipo,n,xy)); H.append((rot,grava_loja(base)))
                elif E.r8(0x56F)>=2 and E.r8(0xBA): feito.add((mm,tipo,n,xy)); h=[]; congela(h); H.append((rot,len(h)))
                else: H.append((rot,'nada',ok,hex(E.r16(0xD0))))
            except Exception as e:
                if 'Interr' in repr(e): raise
                H.append((rot,repr(e)[:60]))
            finally: S.G['pare']=0
            print('  ',base,m,H[-1],flush=True)
        if d>=maxd: continue
        volta_estado(st); refresh(); L=[e for e in saidas() if e[2] not in (0,1,511)]
        for e in L:
            volta_estado(st); refresh(); a=pos()
            try: q_(entra,e[0],e[1])
            except Exception as x:
                if 'Interr' in repr(x): raise
                continue
            E.run(0,30)
            if not idle(): q_(segue,3000)
            if mapid()!=m or abs(pos()[0]-e[0])+abs(pos()[1]-e[1])>2: fila.append((d+1,foto_estado()))
    return base,'salas',salas,'na fila',len(fila),H,int(_time.time()-t0)
def loja_em(base,cam,n):
    S.abre(base); refresh(); blocked.clear()
    for x,y in cam:
        m=mapid()
        for t in range(3):
            if mapid()==m: q_(entra,x,y); E.run(0,40)
            if not idle(): q_(segue,3000)
            refresh()
        if mapid()==m: return 'nao entrou',mapid(),pos()
    for t in range(3):
        S.G['pare']=1; ok=fala2(n); 
        if mode()!='menu' and not idle() and E.r8(0x56F)<2: q_(cena,3000)
        S.G['pare']=0; E.run(0,30)
        if mode()=='menu': return grava_loja(base)
        if E.r8(0x56F)>=2 and E.r8(0xBA): h=[]; congela(h); return h
    return 'sem menu',ok,mapid(),pos(),npcs(),hex(E.r16(0xD0))
S.G['loja_em']=loja_em
def gat_em(base,cam,xy):
    S.abre(base); refresh(); blocked.clear()
    for x,y in cam:
        m=mapid(); q_(entra,x,y); E.run(0,40)
        if not idle(): q_(segue,3000)
        refresh()
        if mapid()==m: return 'nao entrou',m,pos()
    S.G['pare']=1; r=q_(andar,xy,150)
    if idle() and pos()!=xy and abs(pos()[0]-xy[0])+abs(pos()[1]-xy[1])==1:
        d='RIGHT' if xy[0]>pos()[0] else 'LEFT' if xy[0]<pos()[0] else 'DOWN' if xy[1]>pos()[1] else 'UP'; E.run(d,20); E.run(0,20)
    if not idle() and E.r8(0x56F)<2: q_(cena,3000)
    S.G['pare']=0; E.run(0,30)
    if E.r8(0x56F)>=2 and E.r8(0xBA): h=[]; congela(h); return h
    return 'sem pergunta',r,mapid(),pos(),hex(E.r16(0xD0)),mode()
S.G['gat_em']=gat_em
def pega(n,seg=100):
    """vai ate o NPC n (que anda) e fala; luta no caminho e continua"""
    t0=_time.time()
    while _time.time()-t0<seg:
        if not idle():
            if E.r8(0x56F)>=2 and E.r8(0xBA): return 'pergunta'
            q_(segue,3000); refresh(); E.run(0,20)
            if any(hp(c)[0]<.5*hp(c)[1] for c in ORDER): q_(cuida,.8)
            continue
        l=[(q[1],q[2]) for q in npcs() if q[0]==n]
        if not l: return 'sumiu',mapid(),pos()
        x,y=l[0]; p=pos(); d={(1,0):'LEFT',(-1,0):'RIGHT',(0,1):'UP',(0,-1):'DOWN'}.get((p[0]-x,p[1]-y))
        if d:
            E.press(d,3,10); E.press('A',5,40)
            for i in range(60):
                if E.r8(0x56F)>=2 and E.r8(0xBA): return 'pergunta'
                if inbattle(): return 'luta'
                if idle(): break
                E.run(0,10)
                if i%6==5 and E.r8(0x56F)<2: E.press('A',3,10)
            continue
        blocked.clear(); S.G['pare']=1
        try: q_(andar,min(((x+1,y),(x-1,y),(x,y+1),(x,y-1)),key=lambda a:abs(a[0]-p[0])+abs(a[1]-p[1])),40)
        finally: S.G['pare']=0
    return 'tempo',mapid(),pos(),l
S.G['pega']=pega
def npc_em(base,cam,n,seg=50):
    S.abre(base); refresh(); blocked.clear()
    for x,y in cam:
        m=mapid(); q_(entra,x,y); E.run(0,60); q_(segue,3000) if not idle() else 0; refresh()
        if mapid()==m: return 'nao entrou',m,pos()
    for t in range(3):
        r=pega(n,seg)
        if mode()=='menu': return grava_loja(base)
        if E.r8(0x56F)>=2 and E.r8(0xBA): h=[]; congela(h); return h
        if r!='luta' and 'tempo' in str(r): break
    return 'sem',r,mapid(),pos(),hex(E.r16(0xD0))
S.G['npc_em']=npc_em
def aperta(xy,dire):
    """vai ate xy, vira para dire e aperta A; congela a pergunta se abrir"""
    S.G['pare']=1; r=q_(andar,xy,150)
    if pos()!=xy: S.G['pare']=0; return 'nao cheguei',pos(),xy
    E.press(dire,2,14)
    for t in range(3):
        E.press('A',6,30)
        if not idle() and E.r8(0x56F)<2: q_(cena,1500)
        if E.r8(0x56F)>=2 and E.r8(0xBA): S.G['pare']=0; h=[]; congela(h); return h
    S.G['pare']=0; return 'nada',pos(),hex(E.r16(0xD0)),idle()
S.G['aperta']=aperta
def fl(b): return E.r8(0x1E80+b//8)>>(b%8)&1
S.G['fl']=fl
def passo(x,y,lim=20000):
    """entra pela saida (x,y), segue cenas e lutas"""
    m=mapid(); 
    for t in range(5):
        q_(entra,x,y); E.run(0,40)
        if not idle(): q_(segue,lim)
        refresh()
        if mapid()!=m or t>3: break
    print('passo',(x,y),'->',E.frames,mapid(),pos(),mode(),int(idle()),ORDER,hex(E.r16(0xD0)),saidas() if mode()=='campo' else '',flush=True); return mapid()!=m
S.G['passo']=passo
def nomeia():
    """menu de nome: Start confirma o nome padrao"""
    for t in range(6):
        if mode()!='menu': return True
        E.press('START',4,60)
    return mode()
def anda_cena(lim=20000):
    for t in range(6):
        if mode()=='menu': nomeia()
        E.run(0,30)
        if idle(): break
        q_(segue,lim)
        if idle(): break
    refresh(); return E.frames,mapid(),pos(),mode(),idle(),ORDER,npcs(),saidas() if mode()=='campo' else ''
S.G.update(nomeia=nomeia,anda_cena=anda_cena)
def espera(seg=90):
    t0=_time.time(); n=0; u=None; f9=E.frames
    while _time.time()-t0<seg and E.frames-f9<60000:
        if inbattle() or mode(4)=='batalha':
            n+=1; E.run(0,60); m=mons(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4) if E.r8(0x3ED8+2*i)<16]; print(n,m,mhp()[:6],bhp(),E.frames,flush=True); q_(S.G['bfight'],30000); E.run(0,60); refresh(); print('   fim',E.frames,mapid(),mode(),ORDER,[hp(c)[0] for c in ORDER],npcs()[12:22],flush=True)
            if mapid()!=51: break
            continue
        if not idle(): r=q_(segue,8000); refresh(); print('seg',r,mapid(),pos())
        if mapid()!=51 or 1 not in ORDER: break
        N={i:(x,y) for i,x,y in npcs()}
        k=(pos(),tuple(N.get(i) for i in range(18,25)))
        if k!=u: print(E.frames,k) if n<1 or E.frames%8==0 else 0; u=k
        E.run(0,40)
    return n,mapid(),pos(),mode(),ORDER
S.abre('var_fz6'); refresh(); anda_cena(); print(espera()); print(salva('var_fz7c')); E.draw(); view()
