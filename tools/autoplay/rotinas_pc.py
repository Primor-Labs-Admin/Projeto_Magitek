"""Rotinas do turno no PC (dezembro de 2026). Carregar depois de rotinas.py e rotinas_roteiro.py."""

BT={'U':'UP','D':'DOWN','L':'LEFT','R':'RIGHT','A':'A','B':'B','X':'X','Y':'Y','l':'L','r':'R','S':'START'}
def aperta(seq,w=14):
    """seq como 'X D D A A' (U D L R A B X Y l r S); numero depois de : e a espera, ex 'A:60'"""
    for t in seq.split():
        b,_,n=t.partition(':')
        E.press(BT[b],4,int(n) if n else w)
def tela(seq='',w=14):
    if seq: aperta(seq,w)
    E.run(0,10); view()
def imp(c): return bool(E.r8(0x1614+37*c)&0x20)
S.G.update(aperta=aperta,tela=tela,imp=imp)

def caminho_curto(logf, alvo, ini=None):
    """caminho mais curto no grafo da varredura (.ar); alvo(m,x,y)->bool. Tenta outros niveis se o $B2 atual nao estiver no grafo"""
    from collections import deque, defaultdict
    G=defaultdict(list)
    for l in open(logf+'.ar'):
        a=l.split()
        if len(a)!=9: continue
        s=tuple(map(int,a[:4])); t=tuple(map(int,a[5:]))
        if t!=s: G[s].append((a[4],t))
    ini=ini or (mapid(),pos()[0],pos()[1],E.r8(0xB2))
    if alvo(*ini[:3]): return ''
    for b in dict.fromkeys((ini[3],1,2,3,0)):
        i=ini[:3]+(b,); prev={i:None}; q=deque([i])
        while q:
            s=q.popleft()
            if alvo(*s[:3]) and s!=i:
                c=[]
                while prev[s]: s,d=prev[s]; c.append(d)
                return ''.join(c[::-1])
            for d,t in G[s]:
                if t not in prev: prev[t]=(s,d); q.append(t)
    return None
def varre(nome, mapas, maxd=400):
    """varredura em copias; grava RUN/nome, .ar, .cam. Carregue varre_mapa.py antes"""
    S.G['VARRE']=tuple(mapas); dfs_tudo(RUN+'/'+nome, maxd)
def inv(): return {E.r8(0x1869+j):E.r8(0x1969+j) for j in range(256) if E.r8(0x1869+j)!=0xFF}
def abre(cx,cy):
    """ja ao lado do bau: vira, abre e confere pela marca do bau"""
    b=[c[2] for c in chests() if c[:2]==(cx,cy)]
    ab=lambda: b and (E.r8(0x1E40+b[0]//8)>>(b[0]%8))&1
    if ab(): return 'ja aberto'
    r=None
    for k in range(3):
        x,y=pos(); d=[k for k,(dx,dy,_) in DIRS.items() if (x+dx,y+dy)==(cx,cy)]
        if not d: return 'longe do bau %s'%((x,y),)
        i0=inv(); g0=E.r16(0x1860); E.press(DIRS[d[0]][2],3,10); E.press('A',4,40); solta(60); assenta()
        i1=inv(); r=[ITEMS[k] for k in i1 if i1[k]!=i0.get(k,0)] or 'gil %d'%(E.r16(0x1860)-g0)
        if ab(): return r
    return 'nao abriu %s'%(r,)
def bau_v(L,cx,cy,m=None):
    """vai pelo grafo L ate o lado do bau e abre"""
    m=mapid() if m is None else m
    p=caminho_curto(L, lambda a,x,y: a==m and abs(x-cx)+abs(y-cy)==1)
    if p is None: return 'sem caminho'
    r=rota(p)
    return 'derrota? '+r if mapid() in (5,22) else abre(cx,cy)
def vai_v(L,alvo):
    p=caminho_curto(L, alvo)
    return 'sem caminho' if p is None else rota(p)
S.G.update(caminho_curto=caminho_curto,varre=varre,inv=inv,abre=abre,bau_v=bau_v,vai_v=vai_v)
SP=[_txt(E.rom[0x26F567+7*i+1:0x26F567+7*i+7]) for i in range(54)]
def cur(i,cols=1,lim=300):
    """leva o cursor da lista ate o indice i (cols = colunas)"""
    for k in range(lim):
        a=E.r8(0x4B)
        if a==i: return True
        if cols>1 and a%cols!=i%cols: b='RIGHT' if a%cols<i%cols else 'LEFT'
        else: b='DOWN' if a<i else 'UP'
        E.press(b,3,9)
    return E.r8(0x4B)==i
def fecha():
    for k in range(8):
        if mode()!='menu' and idle(): break
        E.press('B',4,30)
    E.run(0,60); return mode()
def abre_menu(op):
    """abre o menu do campo e entra na opcao (0 Item 1 Skills 2 Equip 3 Relic 4 Status 5 Config 6 Save)"""
    E.run(0,30)
    for k in range(6):
        E.press('X',4,80)
        if mode()=='menu': break
    refresh(); ok=cur(op); E.press('A',4,40); return ok
def magia(quem,nome,alvos,ate=0.95,max_=12):
    """no menu do campo, 'quem' lanca 'nome' em cada alvo ate passar de 'ate' do PV"""
    abre_menu(1); cur(ORDER.index(quem)); E.press('A',4,60); cur(1); E.press('A',4,60)
    l=list(E.mem(0x9D89,54)); i=SP.index(nome)
    if i not in l or E.r8(0x1A6E+54*quem+i)!=255: fecha(); return 'nao sabe'
    cur(l.index(i),2); E.press('A',4,50); r=[]
    for t in alvos:
        j=ORDER.index(t); cur(j)
        for k in range(max_):
            h,m=hp(t)
            if h==0 or h>=ate*m or E.r8(0x4B)!=j: break
            p=mp(quem); E.press('A',4,70)
            if mp(quem)==p: break
    fecha(); return [hp(c) for c in ORDER],mp(quem)
def usa(nome,quem,vezes=1):
    """no menu do campo, usa um item em alguem"""
    j=islot(nome)
    if j is None: return 'sem '+nome
    abre_menu(0); cur(j); E.press('A',4,20); E.press('A',4,40); cur(ORDER.index(quem))
    for k in range(vezes): E.press('A',4,60)
    fecha(); return hp(quem)
S.G.update(SP=SP,cur=cur,fecha=fecha,abre_menu=abre_menu,magia=magia,usa=usa)

ESPERS=['Ramuh','Ifrit','Shiva','Siren','Terrato','Shoat','Maduin','Bismark','Stray','Palidor','Tritoch','Odin','Raiden','Bahamut','Alexandr','Crusader','Ragnarok','Kirin','ZoneSeek','Carbunkl','Phantom','Sraphim','Golem','Unicorn','Fenrir','Starlet','Phoenix']

def esper(quem,n):
    """equipa o esper n (0 Ramuh 1 Ifrit 2 Shiva 3 Siren 8 Stray 17 Kirin...)"""
    abre_menu(1); cur(ORDER.index(quem)); E.press('A',4,60); cur(0); E.press('A',4,60)
    l=list(E.mem(0x9D89,27))
    if n not in l: fecha(); return 'nao tem'
    cur(l.index(n),2); E.press('A',4,60); E.press('A',4,60); fecha()
    return E.r8(0x161E+37*quem)==n
S.G.update(esper=esper)
def cuida(fr=0.6):
    """cura de campo: magia de quem souber Cure, depois Potion; Tincture se a Celes ficar sem PM"""
    refresh()
    for c in ORDER:
        if hp(c)[0]==0 and E.r8(0x1614+37*c)&2 and islot('Revivify') is not None: usa('Revivify',c)
        if hp(c)[0]==0 and islot('Fenix Down') is not None and not E.r8(0x1614+37*c)&0x42: usa('Fenix Down',c)
    if any(hp(c)[0]<fr*hp(c)[1] for c in ORDER):
        for q in ORDER:
            sp='Cure 2' if E.r8(0x1A6E+54*q+SP.index('Cure 2'))==255 else 'Cure'
            if q!=2 and E.r8(0x1A6E+54*q+45)==255 and mp(q)>=25 and any(hp(c)[0]<0.8*hp(c)[1] for c in ORDER): magia(q,sp,ORDER,0.85)
        for c in ORDER:
            h,m=hp(c)
            if h<fr*m and islot('Potion') is not None: usa('Potion',c,max(1,min(4,(m-h)//250)))
    return [hp(c)[0] for c in ORDER],[mp(c) for c in ORDER]
cura_magica=cuida
def pega(L,*bs):
    for b in bs:
        m=mapid(); r=bau_v(L,b[1],b[2],b[0]); print(b,r,mapid(),pos(),cuida(),E.frames)
S.G.update(cuida=cuida,cura_magica=cuida,pega=pega)

def otimo(*quem):
    """Equip > Optimum para cada personagem (ids); padrao: todo o grupo"""
    refresh()
    for c in (quem or tuple(ORDER)):
        abre_menu(2); cur(ORDER.index(c)); E.press('A',4,60); cur(1,4); E.press('A',4,50); fecha()
        print(c,[ITEMS[E.r8(0x161F+37*c+i)] if E.r8(0x161F+37*c+i)!=255 else '-' for i in range(6)])
S.G.update(otimo=otimo)

def bau_w(cx,cy,evita=True,lim=6):
    """vai ate o bau pelo mapa calculado (sem grafo), evitando gatilhos, e abre"""
    r=None
    for k in range(lim):
        S.G['avoid']={(x,y) for x,y,e in triggers()} if evita else set()
        blocked.clear()
        try: r=walk(lambda x,y:abs(x-cx)+abs(y-cy)==1)
        finally: S.G['avoid']=set()
        assenta()
        if mode()=='batalha' or r=='evento': continue
        if abs(pos()[0]-cx)+abs(pos()[1]-cy)==1: return abre(cx,cy)
        break
    return r
S.G.update(bau_w=bau_w)


# ---- LUTA. Uma so decisao por turno: acao(c,s) -> tupla; faz(c,s,tupla) aperta os botoes.
BLITZ={'Pummel':['LEFT','RIGHT','LEFT'],'AuraBolt':['DOWN','DOWN+LEFT','LEFT'],'Suplex':['X','Y','DOWN','UP'],
       'Fire Dance':['LEFT','DOWN+LEFT','DOWN','DOWN+RIGHT','RIGHT']}
def vivos(): return sum(1 for h in mhp() if 0<h<65535)
def bpm(s): return E.r16(0x3C08+2*s)
def lista_magia(s):
    """indice na grade (2 colunas) de cada magia pronta para usar; o 1o item da lista e o esper"""
    b=0x208E+0x13C*s+4; return {E.r8(b+4*i):i for i in range(54) if E.r8(b+4*i)<54 and not E.r8(b+4*i+1)&0x80}
def volta_menu():
    for k in range(4): E.press('B',3,10)
def b_item(s,quem,nome):
    j=inv_index(nome)
    if j is None or not sel(s,3): return False
    E.press('A',4,34); p=lambda: E.r8(0x8947+s)+E.r8(0x894F+s)
    for k in range(400):
        if p()==j:
            E.run(0,8)
            if p()==j: break
            continue
        E.press('DOWN' if p()<j else 'UP',3,7)
    else: volta_menu(); return False
    E.press('A',4,16); E.press('A',4,24); target(s,quem); return True
use_battle=b_item
def b_magia(s,nome,quem=None):
    """quem=None: alvo padrao (inimigo). $8913 rolagem, $8917 coluna, $891B linha"""
    i=lista_magia(s).get(SP.index(nome))
    if i is None or not sel(s,2): return False
    E.press('A',4,34)
    for k in range(120):
        r=E.r8(0x8913+s)+E.r8(0x891B+s); c=E.r8(0x8917+s)
        if (r,c)==(i//2,i%2): break
        E.press('RIGHT' if c<i%2 else 'LEFT' if c>i%2 else 'DOWN' if r<i//2 else 'UP',3,9)
    else: volta_menu(); return False
    E.press('A',4,24)
    if quem is None: E.press('A',4,20)
    else: target(s,quem)
    return True
def b_blitz(s,nome):
    sel(s,1); E.press('A',4,30)
    for b in BLITZ[nome]: E.run(b,5); E.run(0,3 if '+' not in b else 1)
    E.press('A',4,24); return True
def b_simples(s,k,n=2):
    sel(s,k); E.press('A',4,24)
    for i in range(n-1): E.press('A',4,16)
    return True
def b_esper(s):
    sel(s,2); E.press('A',4,34)
    for k in range(30):
        if E.r8(0x8913+s)+E.r8(0x891B+s)==0: break
        E.press('UP',3,9)
    E.press('UP',4,20); E.press('A',4,20); E.press('A',4,20); return True
def faz(c,s,a):
    t=a[0]
    if t=='item': return b_item(s,a[2],a[1])
    if t=='magia': return b_magia(s,a[1],a[2] if len(a)>2 else None)
    if t=='blitz': return b_blitz(s,a[1])
    if t=='tools': return b_simples(s,1,3)
    if t=='runic': return b_simples(s,1,2)
    if t=='esper': return b_esper(s)
    return b_simples(s,0,2)
def cura_acao(c,s,fr=0.5):
    """acao de cura se alguem precisa; Dried Meat nao entra"""
    w=need_heal(fr)
    if w is None or c==11: return None
    r,quem,h,m=w
    if h==0: return ('item','Fenix Down',quem) if inv_index('Fenix Down') is not None else None
    for n in ('Cure 2','Cure'):
        if c in (0,6,1) and SP.index(n) in lista_magia(s) and bpm(s)>=25: return ('magia',n,quem)
    for n in ('Potion','Tonic'):
        if inv_index(n) is not None: return ('item',n,quem)
    if r<0.3 and inv_index('X-Potion') is not None: return ('item','X-Potion',quem)
def padrao(c,s):
    """turno comum contra inimigos do caminho"""
    a=cura_acao(c,s)
    if a: return a
    if c==4: return ('tools',)
    if c==5: return ('blitz','Fire Dance' if vivos()>1 and E.r8(0x1608+37*5)>=15 else 'AuraBolt')
    if c==2: return ('swdtech',)
    return ('ataque',)
def luta(plano=None,maxf=60000,log=False):
    """conduz a batalha ate o fim. plano(c,s)->acao (None = padrao)"""
    f0=E.frames; par=0
    while E.frames-f0<maxf and inbattle():
        if menu_slot() is None:
            E.run(0,8); par+=1
            if par%60==0: volta_menu()
            if (par%4==3 and not any(0<h<65535 for h in mhp())) or par%25==24: E.press('A',3,10)
            continue
        par=0; ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; s=E.r8(0x62CA)&3; c=ORDER[s]
        if c==255: E.press('B',3,10); continue
        a=(plano and plano(c,s)) or padrao(c,s); antes=(mhp()[:4],bhp())
        if not faz(c,s,a): faz(c,s,('ataque',))
        E.run(0,20)
        if log: print(E.frames-f0,c,a,antes,flush=True)
    if not inbattle(): E.run(0,150); refresh()
    return mode()
def bfight(boss=False,maxf=20000,stop=None): return luta(S.G.get('plano'),maxf)
S.G.update(BLITZ=BLITZ,vivos=vivos,bpm=bpm,lista_magia=lista_magia,volta_menu=volta_menu,b_item=b_item,use_battle=b_item,b_magia=b_magia,
    b_blitz=b_blitz,b_simples=b_simples,b_esper=b_esper,faz=faz,cura_acao=cura_acao,padrao=padrao,luta=luta,bfight=bfight,plano=None)

def reliquia(quem,slot,nome):
    """Relic > Equip: poe a reliquia 'nome' no espaco slot (0/1)"""
    refresh(); abre_menu(3); cur(ORDER.index(quem)); E.press('A',4,60); E.press('A',4,40); cur(slot); E.press('A',4,40)
    l=list(E.mem(0x9D8A,E.r8(0x9D89))); j=islot(nome)   # $9D89 = quantidade
    if j is None or j not in l: fecha(); return 'nao tem'
    cur(l.index(j)); E.press('A',4,50)
    for k in range(3): E.press('B',4,40)
    for k in range(4):              # se o equipamento mudar, o jogo pode abrir a tela de equipar
        if mode()!='menu': break
        E.press('B',4,40)
    fecha(); return [ITEMS[E.r8(0x1623+37*quem+i)] if E.r8(0x1623+37*quem+i)!=255 else '-' for i in (0,1)]
S.G.update(reliquia=reliquia)

# ---- escolha pelo elemento: 1 fogo 2 gelo 4 raio 8 veneno 10 vento 20 sagrado 40 terra 80 agua
def fator(el):
    """media, nos inimigos vivos, do efeito do elemento (fraco 2, meio .5, nulo 0, absorve -1)"""
    r=[]
    for m in range(6):
        if not 0<mhp()[m]<65535 or not E.r8(0x2F2F)>>m&1: continue
        i=8+2*m
        if not el: r.append(1); continue
        r.append(-1 if E.r8(0x3BCC+i)&el else 0 if E.r8(0x3BCD+i)&el else 2 if E.r8(0x3BE0+i)&el else .5 if E.r8(0x3BE1+i)&el else 1)
    return sum(r)/len(r) if r else 1
def elem_arma(c):
    w=E.r8(0x161F+37*c); return E.rom[0x185000+30*w+15] if w!=255 else 0
FORCA={'Fire':(21,1),'Ice':(25,2),'Bolt':(20,4),'Poison':(25,8),'Fire 2':(60,1),'Ice 2':(62,2),'Bolt 2':(61,4),'Bio':(53,8),
       'Fire 3':(121,1),'Ice 3':(122,2),'Bolt 3':(120,4),'Pearl':(108,0x20),'Flare':(60,0)}
def ataque(c,s,chefe=True):
    """melhor golpe do personagem agora"""
    fa=sum(E.rom[0x185000+30*w+20] for w in (E.r8(0x161F+37*c),E.r8(0x1620+37*c)) if w!=255 and E.rom[0x185000+30*w]&7==1)
    op=[(max(30,min(110,fa/3))*max(-.5,fator(elem_arma(c))),('ataque',))]
    if c==4: op.append((48,('tools',)))
    if c==5:
        nv=E.r8(0x1608+37*5); op.append((60*fator(0x20),('blitz','AuraBolt')))
        if nv>=10 and chefe: op.append((55,('blitz','Suplex')))
        if nv>=15 and vivos()>1: op.append((90*fator(1),('blitz','Fire Dance')))
    if c==2: op.append((45,('swdtech',)))
    if chefe or vivos()>2:
        l=lista_magia(s)
        for n,(p,el) in FORCA.items():
            if SP.index(n) in l and bpm(s)>=30: op.append((p*1.3*(1.4 if c in(0,6) else 1)*fator(el)*(1 if chefe else .7),('magia',n)))
    return max(op,key=lambda t:t[0])[1]
def contra_chefe(c,s): return cura_acao(c,s,S.G.get('limiar',.5)) or ataque(c,s,True)
S.G.update(fator=fator,elem_arma=elem_arma,ataque=ataque,contra_chefe=contra_chefe)

def cena(lim=50000):
    """passa a cena sem lutar; devolve 'livre', 'luta ...' (a luta fica aberta), 'derrota', 'mundo' ou 'limite'"""
    f0=E.frames
    while E.frames-f0<lim:
        md=mode(6)
        if md=='batalha' and any(0<h<65535 for h in mhp()): return 'luta %s'%mons()
        if mapid()==5 and not any(hp(c)[0] for c in ORDER): return 'derrota'
        if md=='campo' and idle():
            E.run(0,60)
            if idle() and mode()=='campo': refresh(); return 'livre'
            continue
        E.press('A',3,20)
    return 'limite'
def onde():
    refresh(); print(E.frames,'mapa',mapid(),pos(),mode(),hex(evp()),ORDER,[(hp(c),mp(c)) for c in ORDER]); print(' npcs',npcs())
    print(' saidas',[(e[0],e[1],e[2],e[3],'->',e[4],e[5],e[6]) for e in exits()],'trig',[(x,y,hex(e)) for x,y,e in triggers()]); view()
S.G.update(cena=cena,onde=onde)
def fala(n,lim=6):
    """encosta no NPC n, vira, aperta A e passa a cena"""
    m=mapid()
    for k in range(lim):
        q=[(x,y) for i,x,y in npcs() if i==n]
        if not q: return 'sumiu'
        x,y=q[0]
        for dx,dy,d in ((0,1,'UP'),(-1,0,'RIGHT'),(1,0,'LEFT'),(0,-1,'DOWN'),(0,2,'UP')):
            a=(x+dx,y+dy); blocked.clear()
            if pos()!=a and not bfs(*pos(),lambda u,v:(u,v)==a): continue
            andar(a,lim=60)
            if mapid()!=m: return 'mapa %d'%mapid()
            if pos()!=a: continue
            E.press(d,4,14); E.press('A',5,40)
            if not idle(): return 'falou; '+cena()
    return 'nao consegui'
S.G['fala']=fala

import math
def av():
    """aeronave: casa x,y no mapa-mundi e angulo (0 norte, 90 oeste, 180 sul, 270 leste)"""
    return dict(x=(E.r16(0x34)&0xFFF)/16,y=(E.r16(0x38)&0xFFF)/16,ang=E.r16(0x73)%360,m=mode(),mapa=mapid())
def voa(tx,ty,perto=0.7,maxf=9000):
    """voa ate a casa (tx,ty); nao pousa. Devolve (chegou, estado)"""
    f0=E.frames
    while E.frames-f0<maxf:
        a=av()
        if a['m']!='mundo': return False,a
        dx=(tx+.5-a['x']+128)%256-128; dy=(ty+.5-a['y']+128)%256-128; d=math.hypot(dx,dy)
        if d<perto: E.run(0,40); return True,av()
        q=math.degrees(math.atan2(-dx,-dy))%360; e=(q-a['ang']+180)%360-180
        tol=4 if d>12 else 8
        if abs(e)>tol: E.run(M['LEFT' if e>0 else 'RIGHT'],max(1,min(20,int(abs(e)/3)))); E.run(0,14)
        else: E.run(M['A'],30 if d>25 else 8 if d>6 else 3); E.run(0,0 if d>25 else 6)
    return False,av()
S.G.update(av=av,voa=voa)

import importlib.util as _iu, os as _os
_sp=_iu.spec_from_file_location('falas',_os.environ['AP']+'/falas.py'); falas=_iu.module_from_spec(_sp); _sp.loader.exec_module(falas)
def cena(lim=50000,mostra=True):
    """passa a cena sem lutar, imprimindo as falas; devolve 'livre', 'luta ...', 'derrota', 'escolha' nao e tratada (aceita a 1a)"""
    f0=E.frames; ult=None
    while E.frames-f0<lim:
        md=mode(6)
        if mostra and md!='batalha' and E.r8(0xBA) and E.r16(0xD0)!=ult:
            ult=E.r16(0xD0)
            if ult<0xC00: print('  %x: %s'%(ult,falas.fala(E.rom,ult).replace('\n',' ')[:260]))
        if md=='batalha' and any(0<h<65535 for h in mhp()): return 'luta %s'%mons()
        if mapid()==5 and not any(hp(c)[0] for c in ORDER): return 'derrota'
        if md=='menu': return 'menu'
        if md=='mundo' and idle(): return 'mundo'
        if md=='campo' and idle():
            E.run(0,60)
            if idle() and mode()=='campo': refresh(); return 'livre'
            continue
        E.press('A',3,20)
    return 'limite'
S.G.update(cena=cena,falas=falas)

def lojas(mapa=None):
    """lojas do jogo pela ROM: (mapa, numero, x, y do NPC). Evento 9B nn = abre a loja nn"""
    r=[]
    for m in ([mapa] if mapa is not None else range(415)):
        b=0x41A10; p0=R[b+2*m]|R[b+2*m+1]<<8; p1=R[b+2*m+2]|R[b+2*m+3]<<8
        for o in range(b+p0,b+p1,9):
            ev=0xA0000+((R[o]|R[o+1]<<8|R[o+2]<<16)&0x3FFFF); t=R[ev:ev+24]
            for i in range(20):
                if t[i]==0x9B and t[i+2]==0xFE: r.append((m,t[i+1],R[o+4]&0x7F,R[o+5]&0x3F)); break
                if t[i]==0xFE: break
    return r
def loja(n):
    """itens e precos da loja n"""
    b=0x47AC0+9*n; return [(ITEMS[i],R[0x185000+30*i+28]|R[0x185000+30*i+29]<<8) for i in R[b+1:b+9] if i!=255]
S.G.update(lojas=lojas,loja=loja,R=E.rom)

def andar(t,cura=250,lim=150):
    """anda ate t desviando dos NPCs; se um NPC fechar a passagem, espera ele sair"""
    par=0; nao=set(); fal=0; m0=mapid()
    for n in range(lim):
        if mapid()!=m0: return 'mudou de mapa %d'%mapid()
        lutou=assenta()
        if mapid()!=m0: return 'mudou de mapa %d'%mapid()
        if mapid() in (5,22): return 'parou mapa %d'%mapid()
        if lutou: refresh()
        if lutou and any(hp(c)[0]<cura for c in ORDER): cuida()
        p0=pos()
        if p0==t: return 'chegou'
        gente={(x,y) for i,x,y in npcs() if (x,y)!=p0 and i>15}|S.G.get('evita',set())-{t}
        blocked.clear(); blocked.update(nao); S.G['avoid']=gente
        try: p=bfs(*p0, lambda a,b:(a,b)==t)
        finally: S.G['avoid']=set()
        if not p:
            if not bfs(*p0, lambda a,b:(a,b)==t): return 'sem caminho %s'%(pos(),)
            E.run(0,40); par+=1
            if par>40: return 'NPC no caminho %s'%(pos(),)
            continue
        E.press(DIRS[p[0]][2],5,14)
        if pos()==p0 and idle():
            E.press(DIRS[p[0]][2],12,40)
            if pos()==p0 and idle() and mode()=='campo':
                fal+=1
                if fal>1: nao.add((mapid(),p0[0],p0[1],p[0])); fal=0   # parede que o calculo nao viu
        else: fal=0
    return 'limite %s'%(pos(),)
S.G.update(andar=andar)

def foto(nome): E.draw(); E.shot(RUN+'/%s.png'%nome)
S.G.update(foto=foto)

def gil(): return E.r16(0x1860)|E.r8(0x1862)<<16
def _quanto(q,mx=99):
    """tela 'How many?': comeca em 1; cima +10, direita +1"""
    for k in range((q-1)//10): E.press('UP',3,10)
    for k in range((q-1)%10): E.press('RIGHT',3,10)
    E.press('A',4,70)
def _loja_topo():
    for k in range(4):
        E.press('B',4,40)
        if mode()!='menu': return False
        if E.r8(0x26)==0x25: return True
    return True
def compra(**k): pass
def compra(pedidos):
    """dentro da loja, no menu BUY/SELL/EXIT: pedidos=[(nome,quantidade)]"""
    l=[a for a,b in loja(E.r8(0x201))]; r=[]
    cur(0,3); E.press('A',4,60)
    for n,q in pedidos:
        if n not in l: r.append((n,'nao vende')); continue
        i0=inv().get(ITEMS.index(n),0); cur(l.index(n)); E.press('A',4,50); _quanto(q); r.append((n,inv().get(ITEMS.index(n),0)-i0))
    E.press('B',4,50); return r,gil()
def vende(pedidos):
    """dentro da loja, no menu BUY/SELL/EXIT: vende [(nome,quantidade)]"""
    r=[]; cur(1,3); E.press('A',4,60)
    for n,q in pedidos:
        j=islot(n)
        if j is None: continue
        q=min(q,E.r8(0x1969+j)); cur(j); E.press('A',4,50); _quanto(q); r.append((n,q,gil()))
    E.press('B',4,50); return r
S.G.update(gil=gil,_quanto=_quanto,compra=compra,vende=vende)

def hp(c):
    """PV atual e maximo; os 2 bits altos do maximo sao o bonus do equipamento (01 +25%, 10 +50%, 11 +12,5%)"""
    v=E.r16(0x160B+37*c); m=v&0x3FFF; return E.r16(0x1609+37*c), m+[0,m//4,m//2,m//8][v>>14]
S.G.update(hp=hp)

_cena0=cena
ESC=[]
def cena(lim=50000,mostra=True,esc=None):
    """como antes, mas responde as escolhas: esc=[indice,...] (0 = primeira). Sem lista, aceita a primeira"""
    if esc is not None: ESC[:]=esc
    f0=E.frames; ult=None
    while E.frames-f0<lim:
        md=mode(6)
        if md=='campo' and E.r8(0x56F)>=2 and E.r8(0xBA):
            E.run(0,40)
            if not ESC and S.G.get('pare'): return 'escolha %x: %s'%(E.r16(0xD0),falas.fala(E.rom,E.r16(0xD0)).replace('\n',' '))
            alvo=ESC.pop(0) if ESC else 0
            if mostra: print('  %x: %s\n   -> escolha %d'%(E.r16(0xD0),falas.fala(E.rom,E.r16(0xD0)).replace('\n',' ')[:260],alvo))
            for k in range(12):
                if E.r8(0x56E)==alvo: break
                E.press('DOWN',3,12)
            ult=E.r16(0xD0); n0=E.r8(0x56F)
            for k in range(8):     # o A so vale quando o texto terminou
                E.press('A',4,40)
                if E.r8(0x56F)!=n0 or E.r16(0xD0)!=ult or not E.r8(0xBA): break
            continue
        if mostra and md!='batalha' and E.r8(0xBA) and E.r16(0xD0)!=ult:
            ult=E.r16(0xD0)
            if ult<0xC00: print('  %x: %s'%(ult,falas.fala(E.rom,ult).replace('\n',' ')[:260]))
        if md=='batalha' and any(0<h<65535 for h in mhp()): return 'luta %s'%mons()
        if mapid()==5 and not any(hp(c)[0] for c in ORDER): return 'derrota'
        if md=='menu': return 'menu'
        if md=='mundo' and idle(): return 'mundo'
        if md=='campo' and idle():
            E.run(0,60)
            if idle() and mode()=='campo': refresh(); return 'livre'
            continue
        E.press('A',3,20)
    return 'limite'
S.G.update(cena=cena,ESC=ESC)

def grupo(ids,disp):
    """tela Lineup com 1 grupo: ids = quem entra; disp = ordem dos personagens mostrados em cima"""
    P=lambda b: E.press(b,4,16)
    for i,c in enumerate(ids):
        for k in range(3): P('UP')
        for k in range(9): P('LEFT')
        for k in range(disp.index(c)%8): P('RIGHT')
        if disp.index(c)>7: P('DOWN')
        P('A')
        for k in range(1 if disp.index(c)>7 else 2): P('DOWN')
        for k in range(3): P('LEFT')
        if i%2: P('RIGHT')
        if i//2: P('DOWN')
        P('A')
    foto('grupo')
S.G.update(grupo=grupo)

def decola():
    """no conves (mapa 6): leme = pisar em (14,6), virar a ESQUERDA e apertar A"""
    for k in range(3):
        andar((14,6)); E.press('LEFT',4,16); E.press('A',5,40); r=cena(6000)
        E.run(0,120)
        if mode()=='mundo': return True,av()
    return False,r
S.G.update(decola=decola)

def wprop(x,y):
    """tile do mundo da Balance: bit 0x02 aeronave nao pousa, 0x10 nao se anda, 0x40 pode haver batalha"""
    t=wtile(x&255,y&255); return R[0x2E9B14+2*t+(0x200 if mapid()==1 else 0)]
def pousa(x,y):
    """voa ate (x,y) e pousa"""
    if wprop(x,y)&0x02: return 'nao pousa ai'
    r=voa(x,y,0.45); a=av(); E.press('B',5,300); return r[0],a,mode(),wpos()
def mundo(tx,ty,lim=500,livre=False):
    """anda pelo mapa-mundi usando as propriedades dos tiles; luta no caminho"""
    ev={(e[0],e[1]) for e in exits(mapid())}|{(e[0],e[1]) for e in triggers(mapid())}
    for n in range(lim):
        if mapid() not in (0,1): return 'mapa %d'%mapid()
        s=wpos()
        if s==(tx,ty):
            E.run(0,30)
            if mapid() in (0,1) and mode()=='mundo' and wpos()!=(tx,ty): continue   # passou direto
            E.run(0,90); return 'chegou %d'%mapid()
        q=deque([(tx,ty)]); nxt={(tx,ty):None}
        while q and s not in nxt:
            c=q.popleft()
            for d,(dx,dy,_) in DIRS.items():
                p=((c[0]-dx)&255,(c[1]-dy)&255)
                if p in nxt or wprop(*p)&0x10 or (p in ev and p!=s and not livre): continue
                nxt[p]=d; q.append(p)
        if s not in nxt:
            if not livre: livre=True; continue   # so ha caminho por cima de um gatilho
            return "sem caminho %s"%(s,)
        if wstep(nxt[s])=='ok': continue
        E.run(0,100)
        if mode()=='batalha':
            r=luta()
            if mapid()==5 or bphp()==[0]*4: return 'derrota?'
            refresh()
            if any(hp(c)[0]<0.5*hp(c)[1] for c in ORDER): cuida()
    return 'limite'
S.G.update(wprop=wprop,pousa=pousa,mundo=mundo,deque=deque)

def embarca(x,y):
    """volta a pe ate a aeronave pousada em (x,y) e levanta voo"""
    r=mundo(x,y)
    if not r.startswith('chegou'): return r
    E.press('A',5,200); return av()
S.G.update(embarca=embarca)

def onde_nave():
    """casa em que a aeronave ficou pousada ($1F62/$1F63)"""
    return E.r8(0x1F62),E.r8(0x1F63)
def embarca(x=None,y=None):
    """volta a pe ate a aeronave (padrao: onde ela ficou) e levanta voo; luta se aparecer batalha"""
    if x is None: x,y=onde_nave()
    for k in range(6):
        E.run(0,40)
        if mode()=='batalha': luta(); E.run(0,60)
        r=mundo(x,y)
        if not r.startswith('chegou'): return r
        y0=E.r16(0x38); E.press('A',5,150)
        if mode()=='mundo': return av()
    return 'nao subiu'
S.G.update(embarca=embarca,onde_nave=onde_nave)

def bau_a(cx,cy):
    """anda ate o lado do bau (com andar) e abre"""
    r='sem caminho'
    for dx,dy in ((0,1),(-1,0),(1,0),(0,-1)):
        t=(cx+dx,cy+dy); blocked.clear()
        if pos()!=t and not bfs(*pos(),lambda a,b:(a,b)==t): continue
        r=andar(t)
        if r=='chegou': return abre(cx,cy)
        if mapid() in (5,22): return r
    return r
S.G.update(bau_a=bau_a)

import ctypes as _C, time as _time
LOGB=[None]   # inicio do trecho do log guardado em cada foto; as buscas em largura fixam um valor unico para todos os ramos
def foto_estado():
    """estado completo + rabo do log. Fora de busca o rabo e so a ultima entrada (quem volta e sempre um antepassado)"""
    L=E.l; L.bench_state_dump.restype=_C.c_void_p; b=max(0,len(E.log)-1) if LOGB[0] is None else LOGB[0]
    return _C.string_at(L.bench_state_dump(),L.bench_state_size()),b,[tuple(x) for x in E.log[b:]],E.frames
def volta_estado(s):
    b,n,u,f=s; E.l.bench_state_load.argtypes=[_C.c_void_p,_C.c_uint32]
    assert E._give(E.l.bench_state_load,b)==1
    E.log[n:]=[list(x) for x in u]; E.frames=f
def com_ramos(f):
    """para buscas que pulam entre ramos: cada foto guarda o log inteiro desde o comeco da busca (sem isto a gravacao sai com pedacos de outro ramo)"""
    def g(*a,**k):
        v=LOGB[0]
        if v is None: LOGB[0]=max(0,len(E.log)-1)
        try: return f(*a,**k)
        finally: LOGB[0]=v
    g.__doc__=f.__doc__; return g
def log_ok():
    """a soma das entradas gravadas tem de ser igual ao contador de quadros"""
    return sum(n for _,n in E.log)==E.frames
def salva(nome):
    """S.salva, mas recusa gravar se a gravacao estiver torta"""
    assert log_ok(), 'LOG TORTO: %d quadros no log, %d no jogo'%(sum(n for _,n in E.log),E.frames)
    return S.salva(nome)
S.G.update(LOGB=LOGB,com_ramos=com_ramos,log_ok=log_ok,salva=salva)
@com_ramos
def busca(alvo,espera=(26,),chave=None,seg=80,maxn=4000):
    """busca em largura com estados completos do jogo (sem escrever na memoria): acoes = U D L R ou espera de n quadros.
    alvo() -> bool. Devolve a lista de acoes e DEIXA o jogo no estado encontrado (as entradas ficam na gravacao)."""
    chave=chave or (lambda:(mapid(),pos(),E.r8(0xB2)))
    chave0=(mapid(),); s0=foto_estado(); q=deque([(s0,[])]); vis={chave()}; t0=_time.time(); n=0; fim=set()
    while q and n<maxn and _time.time()-t0<seg:
        s,cam=q.popleft(); n+=1
        for a in list('UDLR')+list(espera):
            volta_estado(s)
            if isinstance(a,int): E.run(0,a)
            else:
                m,p=mapid(),pos(); E.press(DIRS[a][2],5,11)
                if (mapid(),pos())==(m,p): continue
            for w in range(40):
                if idle() or mapid()!=chave0[0]: break
                E.run(0,8)
            if alvo(): return cam+[a]
            if not idle() or mapid()!=chave0[0] or E.pcbank() in (0xC1,0xC2) and mode(6)=='batalha': fim.add((pos(),hex(evp()))); continue
            k=chave()
            if k in vis: continue
            vis.add(k); q.append((foto_estado_(s0),cam+[a]))
    volta_estado(s0); return None,n,sorted(vis,key=str)[:400],list(fim)[:20]
def foto_estado_(s0): return foto_estado()
S.G.update(foto_estado=foto_estado,volta_estado=volta_estado,foto_estado_=foto_estado_,busca=busca)

S.G.setdefault('f0',0)
def kk(): return (pos(),E.r8(0x1EBE),(E.frames-S.G['f0'])//24%12)
def vai_c(f,nome='',seg=45,lim=10,cura=0.55):
    """busca com estados completos ate f(x,y); se uma batalha barrar todos os caminhos, luta e busca de novo"""
    m=mapid()
    for k in range(lim):
        r=busca(lambda: f(*pos()) and idle() and mapid()==m,chave=kk,seg=seg)
        if f(*pos()): print(nome,'ok',pos(),E.frames,flush=True); return True
        # passo que gera batalha: anda entre quadrados conhecidos ate a luta comecar
        bons={k_[0] for k_ in r[2]}; ok=False; s=foto_estado()
        for i in range(60):
            p=pos(); d=[d for d,(dx,dy,_) in DIRS.items() if (p[0]+dx,p[1]+dy) in bons]
            E.press(DIRS[d[i%len(d)]][2] if d else 'LEFT',5,11)
            if not idle():
                E.run(0,150)
                if mode()=='batalha': luta(); ok=True; assenta(); break
                if mapid()!=m: break
        print(nome,'luta' if ok else 'sem luta',sorted(bons)[-12:],pos(),mapid(),[hp(c)[0] for c in ORDER],flush=True)
        if mapid()!=m or not ok: return False
        refresh()
        if any(hp(c)[0]<cura*hp(c)[1] for c in ORDER): cuida(0.7)
    return False
S.G.update(kk=kk,vai_c=vai_c)

@com_ramos
def busca2(alvo,nota=None,chave=None,espera=26,seg=60,maxn=6000):
    """busca em largura com estados completos. Batalha no caminho nao mata a busca: se nada chega ao alvo, vai ate a batalha
    de maior nota(x,y), luta e devolve 'luta'. Queda/teleporte (salto >2 quadrados no mesmo mapa) e descartada."""
    chave=chave or kk; m0=mapid(); s0=foto_estado(); q=deque([(s0,())]); vis={chave()}; t0=_time.time(); n=0; bat=None; mel=None
    while q and n<maxn and _time.time()-t0<seg:
        s,cam=q.popleft(); n+=1
        for a in ('U','L','R','D',espera):
            volta_estado(s); p=pos()
            if a==espera: E.run(0,a)
            else:
                E.press(DIRS[a][2],5,11)
                if (mapid(),pos())==(m0,p): continue
            for w in range(40):
                if idle() or mapid()!=m0: break
                E.run(0,8)
                if E.pcbank() in (0xC1,0xC2) and mode(6)=='batalha': break
            if alvo(): return 'ok'
            if mapid()!=m0: continue
            if not idle():
                if mode(6)=='batalha':
                    v=nota(*p) if nota else n
                    if bat is None or v>bat[0]: bat=(v,s,a,p)
                continue
            if abs(pos()[0]-p[0])+abs(pos()[1]-p[1])>2: continue
            k=chave()
            if k in vis: continue
            vis.add(k); q.append((foto_estado(),cam+(a,)))
            if nota and (mel is None or nota(*pos())>mel[0]): mel=(nota(*pos()),pos())
    if bat:
        volta_estado(bat[1]); a=bat[2]
        if a==espera: E.run(0,a)
        else: E.press(DIRS[a][2],5,11)
        for w in range(40):
            if idle(): break
            E.run(0,8)
            if E.pcbank() in (0xC1,0xC2) and mode(6)=='batalha': break
        r=luta(); assenta(); refresh(); return 'luta %s %s melhor %s n=%d'%(bat[3],r,mel,n)
    volta_estado(s0); return 'nada n=%d melhor %s em %s'%(n,mel,sorted({k[0] for k in vis}))
def vai_c(f,nome='',nota=None,seg=60,lim=10,cura=0.55):
    m=mapid()
    for k in range(lim):
        r=busca2(lambda: f(*pos()) and idle() and mapid()==m,nota,seg=seg); print(nome,r,pos(),E.frames,[hp(c)[0] for c in ORDER],flush=True)
        if r=='ok': return True
        if not r.startswith('luta') or mapid()!=m: return False
        if any(hp(c)[0]<cura*hp(c)[1] for c in ORDER): print(cuida(0.7),flush=True)
    return False
S.G.update(busca2=busca2,vai_c=vai_c)

def chave_(x,y,d='UP'):
    """pisa em (x,y), vira para d e aperta A (alavancas da caverna)"""
    r=andar((x,y),lim=300)
    if pos()!=(x,y): return r
    E.press(d,4,14); E.press('A',8,40); z=cena(6000); E.run(0,60); return z
S.G.update(chave_=chave_)

PEND={}
def cura_acao(c,s,fr=0.55):
    """cura sem repetir: quem ja esta para receber cura/Fenix ha menos de ~12 s fica de fora"""
    if c==11: return None
    h=bhp(); mx=bmax(); o=[E.r8(0x3ED8+2*i) for i in range(4)]; agora=E.frames
    al=[(h[i]/max(1,mx[i]),i) for i in range(4) if o[i]<16 and mx[i] and not (0<=agora-PEND.get(i,-10**9)<(900 if h[i]==0 else 500))]
    caidos=[i for r,i in al if h[i]==0]; feridos=sorted((r,i) for r,i in al if h[i]>0 and r<fr)
    l=lista_magia(s)
    def r_(a,i): PEND[i]=agora; return a+(i,)
    if feridos and feridos[0][0]<0.35 or feridos and not caidos:
        r,i=feridos[0]
        for n in ('Cure 2','Cure'):
            if SP.index(n) in l and bpm(s)>=(40 if n=='Cure 2' else 8): return r_(('magia',n),i)
        if inv_index('Potion') is not None: return r_(('item','Potion'),i)
        if r<0.35 and inv_index('X-Potion') is not None: return r_(('item','X-Potion'),i)
    if caidos:
        if SP.index('Life') in l and bpm(s)>=30: return r_(('magia','Life'),caidos[0])
        if inv_index('Fenix Down') is not None: return r_(('item','Fenix Down'),caidos[0])
    return None
def resumo(): return {ITEMS[k]:v for k,v in inv().items() if ITEMS[k] in('Potion','Fenix Down','Tent','Ether','Tincture','X-Potion')}
_luta0=luta
def bfight(boss=False,maxf=20000,stop=None):
    n=mons(); h=bhp(); f=E.frames; r=_luta0(S.G.get('plano'),maxf)
    if E.frames-f>100: print('   LUTA',n,h,'->',[hp(c)[0] for c in ORDER],'PM',[mp(c) for c in ORDER],E.frames-f,resumo(),flush=True)
    return r
def equipa(quem,slot,nome):
    """Equip > Equip: slot 0 mao direita 1 mao esquerda 2 cabeca 3 corpo"""
    abre_menu(2); cur(ORDER.index(quem)); E.press('A',4,60); cur(0,4); E.press('A',4,50); cur(slot); E.press('A',4,40)
    l=list(E.mem(0x9D8A,E.r8(0x9D89))); j=islot(nome)
    if j is None or j not in l: fecha(); return 'nao tem'
    cur(l.index(j)); E.press('A',4,50); fecha(); return [ITEMS[E.r8(0x161F+37*quem+i)] if E.r8(0x161F+37*quem+i)!=255 else '-' for i in range(6)]
S.G.update(cura_acao=cura_acao,PEND=PEND,resumo=resumo,bfight=bfight,equipa=equipa)

USOU={}
def padrao(c,s):
    """turno comum: cura, depois esper no 1o turno contra grupo forte, depois o melhor golpe"""
    a=cura_acao(c,s)
    if a: return a
    tot=sum(h for h in mhp() if 0<h<65535)
    if tot>S.G.get('esper_min',2000) and vivos()>1 and not E.r8(0x3F2E)>>s&1 and E.r8(0x161E+37*c)<27 and bpm(s)>=60 and USOU.get(s)!=S.G.get('lutaid'):
        USOU[s]=S.G.get('lutaid'); return ('esper',)
    return ataque(c,s,tot>1500)
_bf1=bfight
def bfight(boss=False,maxf=20000,stop=None):
    if S.G.get('lutafim',0)<E.frames-60: S.G['lutaid']=E.frames
    r=_bf1(boss,maxf,stop); S.G['lutafim']=E.frames; return r
S.G.update(padrao=padrao,USOU=USOU,bfight=bfight)

def descansa():
    """usa Tent (em save point ou no mapa-mundi) se valer a pena"""
    abre_menu(0); j=islot('Tent')
    if j is None: fecha(); return 'sem Tent'
    cur(j); E.press('A',4,20); E.press('A',4,40); E.run(0,500); fecha(); return [(hp(c)[0],mp(c)) for c in ORDER]
S.G.update(descansa=descansa)

def segue(lim=200000,esc=None):
    """passa cenas e lutas em sequencia ate o controle voltar (ou derrota/menu)"""
    f0=E.frames
    if esc is not None: ESC[:]=esc
    while E.frames-f0<lim:
        r=cena(40000)
        if not r.startswith('luta'): return r
        if any(1<h<65535 for h in mhp()): bfight(maxf=40000)
        else: luta(maxf=40000)
        if mapid()==5 and not any(hp(c)[0] for c in ORDER): return 'derrota'
    return 'limite'
S.G.update(segue=segue)

def rap(n,flag=None):
    """conversa rapida com o NPC n (corre, vira, A, passa a fala, luta se precisar)"""
    m=mapid()
    for k in range(8):
        q=[(x,y) for i,x,y in npcs() if i==n]
        if not q: return 'sumiu'
        x,y=q[0]; gente={(a,b) for i,a,b in npcs() if i>15 and (a,b)!=pos()}; S.G['avoid']=gente
        op=[]
        try:
            for dx,dy,d in ((0,1,'UP'),(-1,0,'RIGHT'),(1,0,'LEFT'),(0,-1,'DOWN')):
                a=(x+dx,y+dy); blocked.clear()
                if props(*a)[0]&7==7 and pos()!=a: continue
                p=[] if pos()==a else bfs(*pos(),lambda u,v:(u,v)==a)
                if p is not None and a not in gente: op.append((len(p),a,d))
        finally: S.G['avoid']=set()
        if not op: E.run(0,16); continue
        l,a,d=min(op); r=corre_(a)
        if mapid()!=m: return 'mapa'
        if pos()!=a: continue
        E.run(0,6 if k==0 else 14); E.press(d,4,4 if k==0 else 14); E.press('A',4,6)
        if idle(): E.run(0,6)
        if idle(): continue
        for w in range(700):
            if idle():
                E.run(0,3)
                if idle(): break
            if E.pcbank() in (0xC1,0xC2) and mode(6)=='batalha': bfight(maxf=30000); continue
            if flag and E.r8(0x1E80+flag//8)>>(flag%8)&1: E.run(0,4)
            else: E.press('A',2,9)
        if flag is None or E.r8(0x1E80+flag//8)>>(flag%8)&1: return 'ok'
    return 'nao'
def corre_(t,lim=200):
    """corre ate t sem parar, desviando de NPC"""
    preso=0; nao=set()
    for i in range(lim):
        if pos()==t: return 'chegou'
        if not idle():
            if mode(4)=='batalha': bfight(maxf=30000)
            else: E.press('A',3,6)
            continue
        g=(({(a,b) for i_,a,b in npcs() if i_>15 and (a,b)!=pos()}-{a_[:2] for a_ in triggers() if a_[2]==0x29aeb})|S.G.get('evita',set()))-{t}
        S.G['avoid']=g; blocked.clear(); blocked.update(nao)
        try: p=bfs(*pos(),lambda a,b:(a,b)==t)
        finally: S.G['avoid']=set()
        if not p: E.run(0,10); preso+=1; 
        if not p and preso>15: return 'sem caminho'
        if not p: continue
        a=pos(); d=DIRS[p[0]][2]; m=mapid()
        for f in range(30):
            E.run(d,1)
            if pos()!=a or not idle() or mapid()!=m: break
        if pos()!=a and mapid()==m and (props(*a)[0]&0xC0 and props(*a)[0]&7!=7 or props(*pos())[0]&7==7 or props(*pos())[0]&0xC0): E.run(0,14)   # escada diagonal: x muda antes de y
        if mapid()!=m or abs(pos()[0]-a[0])+abs(pos()[1]-a[1])>5: return 'mapa'
        if pos()==a:
            preso+=1
            if idle(): nao.add((m,a[0],a[1],p[0]))
        if preso>25: return 'preso'
    return 'limite'
def passa(x,y):
    """corre pela saida (x,y) e espera a sala nova"""
    m=mapid()
    for k in range(6):
        r=corre_((x,y)); p=pos()
        if r in ('mapa','chegou') or mapid()!=m: break
    for i in range(60):
        E.run(0,4)
        if abs(pos()[0]-x)+abs(pos()[1]-y)>2 and idle() and pos()!=(0,0): break
    E.run(0,6); return r,mapid(),pos()
S.G.update(rap=rap,corre_=corre_,passa=passa)

def nome():
    """tela de dar nome: aceita o padrao"""
    E.press('START',4,60); E.run(0,60); return mode()
import io as _io, contextlib as _cl
def regiao():
    with _cl.redirect_stdout(_io.StringIO()): return reach()
EXPL={}
def explorador(parar=None,mapas=None,evitar=(),lim=60,baus=True,novo=True,cura=0.6):
    """explora salas por exits: pega baus, entra na saida ainda nao vista, recua pelo grafo conhecido.
    parar() -> True encerra; evitar = {(mapa,x,y)} de saidas proibidas; mapas = mapas permitidos como destino"""
    if novo: EXPL.clear()
    G=EXPL
    for n in range(lim):
        if parar and parar(): return 'parou'
        if mode()!='campo' or not idle():
            r=segue(30000)
            if r!='livre': return r
        t=regiao(); m=mapid(); k=(m,min(t)); g=G.setdefault(k,{'ex':{},'bau':set()})
        for e in exits():
            q=[(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for i in range(e[2])]; q=[c for c in q if c in t]
            if q and (m,e[0],e[1]) not in evitar and (not mapas or e[4] in mapas): g['ex'].setdefault((e[0],e[1]),[q[0],None])
        if baus:
            for b in chests():
                if b[:2] in g['bau'] or (E.r8(0x1E40+b[2]//8)>>(b[2]%8))&1: continue
                if any((b[0]+dx,b[1]+dy) in t for dx,dy in ((0,1),(0,-1),(1,0),(-1,0))):
                    g['bau'].add(b[:2]); print('  bau',m,b[:2],bau_a(*b[:2]),flush=True)
                    if mapid()!=m: break
            if mapid()!=m: continue
        if any(hp(c)[0]<cura*hp(c)[1] for c in ORDER): print('  cura',cuida(0.75),flush=True)
        # proxima saida: nova aqui, ou caminho ate uma regiao com saida nova
        q=deque([(k,[])]); v={k}; plano=None
        while q:
            r_,c=q.popleft(); novas=[x for x,d in G.get(r_,{'ex':{}})['ex'].items() if d[1] is None]
            if novas:
                if r_==k: p=pos(); novas.sort(key=lambda x:abs(x[0]-p[0])+abs(x[1]-p[1]))
                plano=c+[novas[0]]; break
            for x,d in G.get(r_,{'ex':{}})['ex'].items():
                if d[1] and d[1] not in v: v.add(d[1]); q.append((d[1],c+[x]))
        if not plano: return 'tudo visto (%d regioes)'%len(G)
        x=plano[0]; al=g['ex'][x][0]; p0=(mapid(),pos()); r=porta(al)
        if mode()!='campo' or not idle(): print('  cena',segue(30000),flush=True)
        if mapid()==m and abs(pos()[0]-al[0])+abs(pos()[1]-al[1])<=1: g['ex'][x][1]=k; print('  saida nao abriu',x,r,flush=True); continue
        t=regiao(); g['ex'][x][1]=(mapid(),min(t)); print('  %s %s -> %s %s PV %s'%(m,x,mapid(),pos(),[hp(c)[0] for c in ORDER]),flush=True)
        if mapid() in (0,1,511): return 'mundo'
    return 'limite'
S.G.update(nome=nome,regiao=regiao,explorador=explorador,EXPL=EXPL)

FLV=[]
def flutua(ordem=(),fim=None,lim=40,novo=False,evitar=()):
    """Continente Flutuante: pega baus e pisa nos gatilhos alcancaveis ainda nao usados (o mais perto primeiro)"""
    if novo: FLV.clear()
    for n in range(lim):
        r=segue(60000) if mode()!='campo' or not idle() else 'livre'
        if r!='livre' or mode()!='campo': return r
        m=mapid()
        if fim and fim(): return 'fim'
        if any(hp(c)[0]<.6*hp(c)[1] for c in ORDER): print('  cura',cuida(0.8),flush=True)
        t=regiao()
        for b in chests():
            if (E.r8(0x1E40+b[2]//8)>>(b[2]%8))&1 or ('b',)+b[:2] in FLV: continue
            if any((b[0]+dx,b[1]+dy) in t for dx,dy in ((0,1),(0,-1),(1,0),(-1,0))): FLV.append(('b',)+b[:2]); print('  bau',b[:2],bau_a(*b[:2]),flush=True)
        T=[a[:2] for a in triggers() if a[:2] in t and (m,)+a[:2] not in FLV and a[:2] not in evitar]
        if not T: return 'sem gatilho'
        p=pos(); T.sort(key=lambda a:(a not in ordem,abs(a[0]-p[0])+abs(a[1]-p[1]))); g=T[0]
        S.G['evita']={a[:2] for a in triggers()}-{g}; r=corre_(g); S.G['evita']=set()
        E.run(0,30); r2=segue(60000); FLV.append((m,)+g)
        print('  gatilho',g,r,r2,'->',mapid(),pos(),mode(),[hp(c)[0] for c in ORDER],flush=True)
    return 'limite'
S.G.update(flutua=flutua,FLV=FLV)

ARREM=['Murasame','Flame Sabre','Blizzard','ThunderBlade','Tempest','Imperial','Guardian']
def lista_throw():
    """itens arremessaveis, na ordem em que aparecem no comando Throw"""
    o=[]
    for i in range(256):
        a=E.r8(0x2686+5*i)
        if a!=255 and E.r8(0x2689+5*i) and E.rom[0x185000+30*a]&0x10: o.append(a)
    return o
def b_throw(s,nome):
    l=[NOMEI(a) for a in lista_throw()]
    if nome not in l: return False
    sel(s,1); E.press('A',4,40)
    for k in range(l.index(nome)): E.press('DOWN',3,12)
    E.press('A',4,20); E.press('A',4,20); return True
_faz0=faz
def faz(c,s,a):
    if a[0]=='throw': return b_throw(s,a[1])
    return _faz0(c,s,a)
def tem_b(n): return inv_index(n) is not None
def pl_atma(c,s):
    """chefes longos: espers, arremessos do Shadow, Elixir para quem cura/ataca sem PM"""
    h=bhp(); mx=bmax(); chefe=max([x for x in mhp() if x<65535] or [0])>5000
    if not chefe: return cura_acao(c,s,.45) or ataque(c,s,False)
    if S.G['nb'].get('eli',0)<4 and tem_b('Elixir'):
        for i in range(4):
            if ORDER[i] in (0,1,6) and h[i]>0 and bpm(i)<45 and h[i]<.7*mx[i] and c!=0: S.G['nb']['eli']=S.G['nb'].get('eli',0)+1; return ('item','Elixir',i)
    a=cura_acao(c,s,.55 if c!=0 else .4)
    if a: return a
    if not S.G['nb'].get(c) and bpm(s)>60 and E.r8(0x161E+37*c)<27: S.G['nb'][c]=1; return ('esper',)
    if c==3:
        l=[NOMEI(x) for x in lista_throw()]
        for n in ARREM:
            if n in l: return ('throw',n)
    if c==5: return ('blitz','AuraBolt')
    return ataque(c,s,True)
S.G.update(faz=faz,b_throw=b_throw,lista_throw=lista_throw,pl_atma=pl_atma,ARREM=ARREM)
NOMEI=lambda a: ITEMS[a]
def inv_index(name):
    """posicao do item na lista (na batalha, pela lista da batalha)"""
    b=mode()=='batalha'
    for j in range(256):
        it,q=(E.r8(0x2686+5*j),E.r8(0x2689+5*j)) if b else (E.r8(0x1869+j),E.r8(0x1969+j))
        if it!=0xFF and q and ITEMS[it]==name: return j
S.G.update(NOMEI=NOMEI,inv_index=inv_index)
def com_log(p,LG):
    def f(c,s):
        a=p(c,s); LG.append((E.frames,c,a,max([x for x in mhp() if x<65535] or [0]),bhp(),[bpm(i) for i in range(4)])); return a
    return f
S.G['com_log']=com_log

def flag(f): return (E.r8(0x1E80+f//8)>>(f%8))&1
def pesca(rodadas=12):
    """ilha solitaria: pega so os peixes bons (NPC 17 e 18 do mapa 398) e da ao Cid ate ele sarar"""
    for r in range(rodadas):
        if mapid()==397: porta((100,46))
        if mapid()==396: porta((8,14))
        E.run(0,20); tem=[n[0] for n in npcs() if n[0] in (17,18)]; print('  peixes',[n for n in npcs() if n[0]>16],flush=True)
        for i in tem:
            for k in range(12):
                n=[x for x in npcs() if x[0]==i]
                if not n or flag(0x1D2+i-17): break
                fala(i)
            print('  peixe',i,flag(0x1D2+i-17),flush=True)
        porta((4,1))
        if not (flag(0x1D2) or flag(0x1D3)): E.run(0,20); continue
        porta((8,6)); E.run(0,20); print(fala(16)); print(segue(20000),'cid',E.r16(0x1FC2+14),flush=True)
        if flag(0xB3) or flag(0xB4): return 'Cid bom' if flag(0xB3) else 'Cid morreu'
    return 'limite'
S.G.update(flag=flag,pesca=pesca)
def cid(): return E.r16(0x1FC2+14)
def caca(i,fl,lim=2500):
    """persegue um NPC que anda ate pegar (flag fl acende)"""
    f0=E.frames
    while E.frames-f0<lim:
        if flag(fl): return True
        n=[x for x in npcs() if x[0]==i]
        if not n: return False
        x,y=pos(); dx,dy=n[0][1]-x,n[0][2]-y
        if abs(dx)+abs(dy)<=1:
            b='RIGHT' if dx>0 else 'LEFT' if dx<0 else 'DOWN' if dy>0 else 'UP'
            E.run(M[b],2); E.run(0,1); E.run(M['A'],3); E.run(0,5)
            if not idle(): segue(3000)
            continue
        t=(n[0][1],n[0][2]); c=bfs(x,y,lambda a,b:abs(a-t[0])+abs(b-t[1])<=1)
        if not c: E.run(0,6); continue
        E.run(M[{'U':'UP','D':'DOWN','L':'LEFT','R':'RIGHT'}[c[0]]],8); E.run(0,1)
    return False
def pesca(rodadas=12):
    for r in range(rodadas):
        if mapid()==397: porta((100,46))
        if mapid()==396: porta((8,14))
        E.run(0,10); tem=[n[0] for n in npcs() if n[0] in (17,18)]; print('  peixes',[n for n in npcs() if n[0]>16],cid(),flush=True)
        for i in tem: print('  peixe',i,caca(i,0x1D2+i-17),cid(),flush=True)
        porta((4,1))
        if not (flag(0x1D2) or flag(0x1D3)): E.run(0,10); continue
        porta((8,6)); E.run(0,10); print(fala(16)); print(segue(20000),'cid',cid(),flush=True)
        if flag(0xB3) or flag(0xB4): return 'Cid bom' if flag(0xB3) else 'Cid morreu'
    return 'limite'
S.G.update(cid=cid,caca=caca,pesca=pesca)
def pesca(rodadas=14):
    """ilha solitaria: falar com Cid sorteia os peixes (flags 0x369 = +32, 0x36A = +16); so desce com os dois bons"""
    f0=E.frames
    for r in range(rodadas):
        if mapid()==397:
            for k in range(12):
                if flag(0x369) and flag(0x36A): break
                fala(16); segue(6000)
                if flag(0xB3) or flag(0xB4): return 'Cid bom' if flag(0xB3) else 'Cid morreu'
            porta((100,46))
        if mapid()==396: porta((8,14))
        E.run(0,6); a=cid()
        for i in (18,17):
            if any(n[0]==i for n in npcs()): caca(i,0x1D2+i-17)
        porta((4,1)); porta((8,6)); fala(16); segue(6000); print('  rodada',r,'praia',a,'depois',cid(),E.frames-f0,flush=True)
        if flag(0xB3) or flag(0xB4): return 'Cid bom' if flag(0xB3) else 'Cid morreu'
    return 'limite'
S.G['pesca']=pesca

def sai_casa(m0):
    """volta ao mapa m0 pela saida ou gatilho mais perto"""
    for k in range(3):
        if mapid()==m0: break
        p=pos(); q=sorted([a[:2] for a in exits() if a[4] in (m0,511)]+[a[:2] for a in triggers()],key=lambda a:abs(a[0]-p[0])+abs(a[1]-p[1]))
        if not q: break
        q=q[min(k,len(q)-1)]
        if corre_((q[0],q[1]-1)).startswith('chegou'): E.press('DOWN',16,30)
        else: porta(q)
        if mode()!='campo' or not idle(): segue(3000)
    E.run(0,40)
def vai_loja(porta_xy,npc_perto=None,lista=None):
    """entra pela porta, fala com o balconista, mostra a loja, compra lista [(item,qtd)] e sai"""
    m0=mapid(); r=passa(*porta_xy); E.run(0,40)
    if mapid()==m0: return 'nao entrou',r
    for i in ([npc_perto] if npc_perto else [n[0] for n in npcs() if n[0]>15]):
        if mode()=='campo': fala(i)
        if mode()=='menu': break
        if not idle(): segue(3000)
    o=None
    if mode()=='menu':
        o=loja(E.r8(0x201)); 
        if lista: o=(o,compra([(a,b) for a,b in lista if a in [k[0] for k in o]]))
        fecha()
    sai_casa(m0)
    return o,mapid(),pos()
S.G.update(vai_loja=vai_loja,sai_casa=sai_casa)
_bfight1=bfight
def bfight(boss=False,maxf=20000,stop=None):
    """igual a anterior; S.G['pos_luta']=x (0..1) cura com Potion/Cure logo depois de cada luta"""
    r=_bfight1(boss,maxf,stop); x=S.G.get('pos_luta',0)
    if x and not S.G.get('_cur'):
        for k in range(30):
            if mode()=='campo' and idle(): break
            E.run(0,10)
        else: return r
        if mapid()!=5 and any(0<hp(c)[0]<x*hp(c)[1] for c in ORDER):
            S.G['_cur']=1
            try: cuida(x)
            finally: S.G['_cur']=0
    return r
S.G['bfight']=bfight

_bfight2=bfight
def bfight(boss=False,maxf=20000,stop=None):
    """S.G['foge']=quadros: segura L+R antes de lutar"""
    n=S.G.get('foge',0); f0=E.frames
    if n:
        while inbattle() and E.frames-f0<n: E.run(M['L']|M['R'],20)
        if not inbattle(): print('   fugiu',E.frames-f0,[hp(c)[0] for c in ORDER],flush=True); E.run(0,60); return mode()
    return _bfight2(boss,maxf,stop)
S.G['bfight']=bfight

def quem(m=None):
    """NPCs visiveis do mapa: numero, posicao e primeiras falas do evento"""
    m=mapid() if m is None else m; b=0x41A10; p0=R[b+2*m]|R[b+2*m+1]<<8; p1=R[b+2*m+2]|R[b+2*m+3]<<8; vis={n[0]:n[1:] for n in npcs()} if m==mapid() else {}
    for i,o in enumerate(range(b+p0,b+p1,9)):
        n=16+i; f=0x300+((R[o+2]>>6)|(R[o+3]<<2)); on=flag(f)
        if not on and m==mapid(): continue
        q=((R[o]|R[o+1]<<8|R[o+2]<<16)&0x3FFFF); t=R[0xA0000+q:0xA0000+q+60]; l=[]
        for j in range(len(t)-2):
            if t[j]==0x4B: 
                d=(t[j+1]|t[j+2]<<8)&0x1FFF
                if 0<d<0xC00: l.append('%x:%s'%(d,falas.fala(E.rom,d)[:70].replace('\n',' ')))
            if t[j]==0xFE and l: break
        print(n,vis.get(n,(R[o+4]&0x7F,R[o+5]&0x3F)),hex(q),hex(f),' | '.join(l[:3]) or bytes(t[:12]).hex(' '))
S.G['quem']=quem

def aperta(x,y,d='UP',n=3):
    """pisa em (x,y), vira para d e aperta A (alavancas, tartarugas, placas)"""
    r=corre_((x,y))
    if pos()!=(x,y): return r
    for k in range(n):
        E.press(d,2,8)
        if pos()!=(x,y): break
        E.press('A',4,30)
        if not idle(): break
    s=segue(9000); return r,s,mapid(),pos()
def pr(q):
    """porta com resumo"""
    r=porta(q)
    if not idle() or mode()!='campo': print('  cena',segue(60000))
    print(' ',q,r[-1],'->',mapid(),pos(),[hp(c)[0] for c in ORDER],flush=True)
S.G.update(aperta=aperta,pr=pr)

def limpa():
    """tira zumbi (Revivify), pedra (Soft/Remedy), veneno (Antidote) e reergue caidos"""
    for c in ORDER:
        st=E.r8(0x1614+37*c)
        if st&2 and islot('Revivify') is not None: usa('Revivify',c)
        if st&0x40 and islot('Soft') is not None: usa('Soft',c)
        if st&4 and islot('Antidote') is not None: usa('Antidote',c)
        if st&1 and islot('Eyedrop') is not None: usa('Eyedrop',c)
        if st&0x20 and islot('Green Cherry') is not None: usa('Green Cherry',c)
_cuida1=cuida
def cuida(fr=0.6):
    if any(E.r8(0x1614+37*c)&0x66 for c in ORDER): limpa()
    return _cuida1(fr)
S.G.update(limpa=limpa,cuida=cuida,cura_magica=cuida)

def treina(n,a,b,plano=None,cura=.55):
    """anda entre a e b ate vencer n lutas; plano economico; devolve niveis, PM e magias novas"""
    pl=S.G.get('plano'); S.G['plano']=plano or pl_treino; k=[0]; b0=S.G['bfight']; pc=S.G.get('pos_luta',0); S.G['pos_luta']=cura
    def bf(*x,**y): k[0]+=1; return b0(*x,**y)
    S.G['bfight']=bf
    try:
        while k[0]<n and mapid()!=5:
            corre_(a); corre_(b)
            if mode()!='campo' or not idle(): segue(9000)
    finally: S.G['bfight']=b0; S.G['plano']=pl; S.G['pos_luta']=pc
    return k[0],[(c,E.r8(0x1608+37*c),hp(c),mp(c),{SP[i]:E.r8(0x1A6E+54*c+i) for i in range(54) if 0<E.r8(0x1A6E+54*c+i)<255}) for c in ORDER]
def pl_treino(c,s):
    a=cura_acao(c,s,.4)
    if a: return a
    if c==5: return ('blitz','Fire Dance') if vivos()>1 else ('blitz','AuraBolt')
    if c==4: return ('tools',) if vivos()>1 else ('ataque',)
    return ('ataque',)
S.G.update(treina=treina,pl_treino=pl_treino)

_cura2=cura_acao
def cura_acao(c,s,fr=0.55):
    """igual a anterior, mas trata zumbi com Revivify e nao gasta Fenix nele"""
    z=[i for i in range(4) if E.r8(0x3ED8+2*i)<16 and E.r8(0x3EE4+2*i)&2]
    if not z: return _cura2(c,s,fr)
    agora=E.frames
    for i in z:
        if not 0<=agora-PEND.get(i,-10**9)<900 and inv_index('Revivify') is not None: PEND[i]=agora; return ('item','Revivify',i)
    for i in z: PEND[i]=agora
    return _cura2(c,s,fr)
S.G['cura_acao']=cura_acao

def daryl_sai():
    for q in ((100,29),(122,29)): pr(q)
    print(aperta(79,6,'DOWN')); 
    for k in range(4):
        if not flag(0x2B5): break
        aperta(70,8,n=1)
    pr((69,6))
    for q in ((56,10),(37,10),(13,10)): pr(q)
    print(passa(8,14)); E.run(0,200); return mode(),wpos()
def daryl_entra():
    print(mundo(25,52)); E.run(0,200)
    for q in ((8,8),(13,24),(37,22)): pr(q)
    print(aperta(56,14,'DOWN'))
    for k in range(4):
        if flag(0x2B5): break
        aperta(70,8,n=1)
    print(aperta(71,9,'RIGHT')); pr((79,3)); return mapid(),pos()
S.G.update(daryl_sai=daryl_sai,daryl_entra=daryl_entra)

def viaja(tx,ty,raio=5):
    """da aeronave voando (ou parada) ate a cidade (tx,ty): voa, pousa perto e entra a pe"""
    if mode()=='mundo' and E.r8(0x20)==0 and av()['x']==wpos()[0] and not S.G.get('voando'): pass
    P=[]
    for r in range(1,raio+1):
        for x in range(tx-r,tx+r+1):
            for y in range(ty-r,ty+r+1):
                if max(abs(x-tx),abs(y-ty))==r and not wprop(x&255,y&255)&0x12: P.append((x&255,y&255))
    for p in P[:12]:
        # precisa haver caminho a pe
        q=deque([p]); v={p}; ok=False
        while q and len(v)<3000:
            c=q.popleft()
            if c==(tx,ty): ok=True; break
            for d,(dx,dy,_) in DIRS.items():
                n=((c[0]+dx)&255,(c[1]+dy)&255)
                if n not in v and not wprop(*n)&0x10: v.add(n); q.append(n)
        if not ok: continue
        r=pousa(*p)
        if mode()=='mundo' and wpos()==p: 
            print('  pousou',p,r[0]); r=mundo(tx,ty); E.run(0,200); return r,mapid(),pos()
        print('  tentativa',p,r)
    return 'nao deu'
S.G['viaja']=viaja

def decola():
    """no convés da Falcon (mapa 11): vai ao timao e levanta voo"""
    if mode()=='mundo': return av()
    if mapid()==12: porta((17,45)) if any(e[:2]==(17,45) for e in exits()) else None
    corre_((15,8)); E.press('LEFT',3,12); S.G['pare']=1; E.press('A',4,60); segue(3000,[0]); S.G['pare']=0
    for k in range(20):
        if mode()=='mundo': break
        E.press('A',4,30)
    E.run(0,120); return av()
S.G['decola']=decola

def troca(ids,i=None):
    """na sala da aeronave (mapa 12): fala com alguem do grupo parado e forma o grupo ids"""
    n=[x[0] for x in npcs() if x[0]>15 and x[0]<30]
    disp=[c for c in range(14) if E.r16(0x1EDE)>>c&1]
    for k in (n if i is None else [i]):
        S.G['pare']=1; r=fala(k); S.G['pare']=0
        if 'escolha' not in str(r): continue
        segue(3000,[1]); E.run(0,90)
        if mode()!='menu': continue
        grupo(ids,disp); E.press('START',4,60); 
        for q in range(10):
            if mode()=='campo': break
            E.run(0,30)
        segue(3000); refresh(); return ORDER
    return 'nao deu'
S.G['troca']=troca

# ---- gravacao em trechos (24/12): cada pacote comeca num estado conferido, entao a conferencia custa so o trecho novo
def _txt_log(log,ini,titulo):
    o=['# '+titulo,'# motor: C']; f=0
    for m,n in log:
        a=max(f,ini); b=f+n; f=b
        if b>a and m: o.append('%d %d %s'%(a-ini,b-ini,' '.join(k for i,k in enumerate(['B','Y','SELECT','START','UP','DOWN','LEFT','RIGHT','A','X','L','R']) if m>>i&1)))
    o.append('# fim quadros=%d'%(f-ini)); return '\n'.join(o)+'\n'
def pacote(caminho,base):
    """pacote com 2 trechos: 001 = 3000 quadros desde o console ligado (passa do titulo); 002 = do ponto 'base' ate agora"""
    if _os.path.exists(caminho): return 'JA EXISTE'
    assert log_ok(),'LOG TORTO'
    b=zipfile.ZipFile(RUN+'/pontos/%s.zip'%base); lb=json.loads(b.read('log.json')); ini=sum(n for _,n in lb); k=len(lb)
    assert E.log[:k-1]==lb[:-1] and E.log[k-1][0]==lb[-1][0] and E.log[k-1][1]>=lb[-1][1], 'o ponto base nao esta no caminho desta gravacao'
    c=[]; f=0
    for m,n in E.log:
        if f>=3000: break
        n=min(n,3000-f); c.append([m,n]); f+=n
    z=zipfile.ZipFile(caminho,'w',zipfile.ZIP_DEFLATED)
    z.writestr('trecho-001-inicio.srm',E.srm0); z.writestr('trecho-001.txt',_txt_log(c,0,'trecho 1: console ligado do zero, so para ligar o FastROM'))
    z.writestr('trecho-002-inicio.state',b.read('estado.state')); z.writestr('trecho-002.txt',_txt_log(E.log,ini,'trecho 2: do ponto %s (quadro %d da campanha)'%(base,ini)))
    z.writestr('save-atual.srm',E.sram()); z.writestr('LEIA-ME.txt','Gravacao de partida (jogador automatico). Trecho 2 comeca no estado do ponto %s. Nao contem a ROM.\n'%base); z.close()
    return E.frames-ini
def pack(caminho): return 'use pacote(caminho, ponto_base)'
_estado0=estado
def estado(nome):
    if _os.path.exists(_os.environ['AP_ESTADOS']+'/ff6-estado-%s.zip'%nome): return 'JA EXISTE'
    return _estado0(nome)
S.G.update(pacote=pacote,pack=pack,estado=estado)

def mnome(m):
    """nome do mapa m, pela ROM"""
    i=R[0x2D8F00+33*m]; p=R[0x268400+2*i]|R[0x268401+2*i]<<8; o=''
    for v in R[0x0EF100+p:0x0EF100+p+30]:
        if v==0: break
        o+=chr(65+v-0x20) if 0x20<=v<=0x39 else chr(97+v-0x3a) if 0x3a<=v<=0x53 else ' '
    return o
def sai_mundo(lim=6):
    """do mapa atual para o mapa-mundi pela saida 511 mais perto"""
    ruim=set()
    for k in range(lim):
        if mapid() in (0,1) and mode()=='mundo': return True
        c=[(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() if e[4]==511 for i in range(e[2])]
        p=pos(); b=None
        for q in sorted(c,key=lambda q:abs(q[0]-p[0])+abs(q[1]-p[1])):
            if q in ruim: continue
            blocked.clear(); s=bfs(*p,lambda a,b:(a,b)==q)
            if s is not None: b=q; break
        if not b: return 'sem saida'
        ruim|={q for q in c if abs(q[0]-b[0])+abs(q[1]-b[1])<12}; m=mapid(); corre_(b)
        for d in ('DOWN','UP','LEFT','RIGHT'):
            if mapid()!=m or mode()=='mundo': break
            E.press(d,16,60)
        E.run(0,60)
        if mode()!='mundo' and not idle(): segue(5000)
    return mode()=='mundo'
def novo_grupo(ids):
    """da aeronave voando (ou a pe no mapa-mundi): entra, troca o grupo na sala e volta ao conves"""
    if mapid() in (0,1):
        E.press('X',4,200); segue(3000)
        if mapid()!=11: return 'nao estou na aeronave',mapid(),mode()
    if mapid()==11: corre_((24,8)); E.run(0,100)
    r=troca(ids); return r,mapid(),pos()
S.G.update(mnome=mnome,sai_mundo=sai_mundo,novo_grupo=novo_grupo)
_porta0=porta
def porta(p,lim=150):
    """como antes, mas desvia das outras saidas do mapa"""
    ev=S.G.get('evita',set()); m=mapid()
    S.G['evita']=ev|{(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() for i in range(e[2])}-{tuple(p)}
    try:
        blocked.clear(); S.G['avoid']=S.G['evita']; ok=bfs(*pos(),lambda a,b:(a,b)==tuple(p)); S.G['avoid']=set()
        if ok is None: S.G['evita']=ev
        return _porta0(p,lim)
    finally: S.G['evita']=ev
S.G['porta']=porta

def grupos(*gs):
    """tela Lineup com 2 ou 3 grupos: gs = listas de personagens; disp pela ordem de $1EDE. Nao aperta START"""
    P=lambda b: E.press(b,4,16)
    disp=[c for c in range(14) if E.r16(0x1EDE)>>c&1]
    for g,ids in enumerate(gs):
        for i,c in enumerate(ids):
            for k in range(3): P('UP')
            for k in range(9): P('LEFT')
            j=disp.index(c)
            for k in range(j%8): P('RIGHT')
            if j>7: P('DOWN')
            P('A')
            for k in range(1 if j>7 else 2): P('DOWN')
            for k in range(8): P('LEFT')
            for k in range(2*g+i%2): P('RIGHT')
            if i//2: P('DOWN')
            P('A')
    foto('grupo'); return disp
S.G.update(grupos=grupos)
def gr(n):
    """troca (botao Y) ate o grupo n"""
    for k in range(4):
        if E.r8(0x1A6D)==n: break
        E.press('Y',4,90); segue(2000)
    refresh(); return E.r8(0x1A6D)==n,mapid(),pos(),list(ORDER)
S.G['gr']=gr
def planta(x0=0,y0=0,x1=63,y1=63):
    """mapa da sala: @ grupo, E saida, T gatilho, B bau, # parede, o alcancavel agora, . resto"""
    t=regiao(); ex={(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() for i in range(e[2])}; tr={a[:2] for a in triggers()}; bs={b[:2] for b in chests()}
    print('    '+''.join(str(x//10) if x%10==0 else ' ' for x in range(x0,x1+1))); print('    '+''.join(str(x%10) for x in range(x0,x1+1)))
    for y in range(y0,y1+1):
        l=''
        for x in range(x0,x1+1):
            c=(x,y); a=props(x,y)[0]; ok=c in t
            l+='@' if c==pos() else ('E' if ok else 'e') if c in ex else ('T' if ok else 't') if c in tr else 'B' if c in bs else '#' if a&7==7 else '/' if a&0x40 and ok else '\\' if a&0x80 and ok else 'o' if ok else '.'
        print('%3d '%y+l)
    print([(n[0],n[1],n[2]) for n in npcs() if n[0]>15])
S.G['planta']=planta

PERIGO={}   # mapa -> eventos (offset) de gatilhos que nao se deve pisar (espinhos, pedras que caem)
PERIGO[315]={0x227b3,0x228e7,0x22963,0x2280e,0x2284b,0x22a1f,0x22aac,0x22af0,0x29aeb}
ESPINHO={0x227b3:0x2a4,0x228e7:0x2a9,0x22963:0x2d1}   # espinhos recolhidos quando a marca esta acesa
def ate(x,y,tudo=False):
    """corre ate (x,y) sem pisar em saidas nem nos gatilhos perigosos (tudo=True: em nenhum gatilho)"""
    P=PERIGO.get(mapid(),set())-{ev for ev,f in ESPINHO.items() if flag(f)}
    S.G['evita']={a[:2] for a in triggers() if tudo or a[2] in P}|{(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() for i in range(e[2])}-{(x,y)}
    try:
        m=mapid()
        for k in range(4):
            r=corre_((x,y)); E.run(0,100 if r=='mapa' or mapid()!=m else 12)
            if not idle() or mode()!='campo': r=segue(9000)
            if r!='chegou' or pos()==(x,y) or mapid()!=m: break
        if mapid()!=m: E.run(0,120)
        if not idle() or mode()!='campo': r=r,segue(9000)
        E.run(0,30)
    finally: S.G['evita']=set()
    return r,mapid(),pos(),[hp(c)[0] for c in ORDER]
S.G.update(ate=ate,PERIGO=PERIGO,ESPINHO=ESPINHO)
PERIGO[313]={0x2286a}

def pl_eco(c,s):
    """economico: cura so quem esta mal; magia so com PM de sobra (mais de 55%); o resto com golpes que nao gastam"""
    a=cura_acao(c,s,.4)
    if a: return a
    if c==5: return ('blitz','Fire Dance' if vivos()>1 else 'AuraBolt')
    if c==4: return ('tools',)
    if bpm(s)>.55*max(1,E.r16(0x160F+37*c)&0x3FFF): return ataque(c,s,sum(h for h in mhp() if 0<h<65535)>2500)
    return ('ataque',)
S.G['pl_eco']=pl_eco
def pm(alvo=.5,meu=.35):
    """repoe PM com Tincture/Ether em quem cura e esta abaixo de 'meu'"""
    for c in ORDER:
        mx=E.r16(0x160F+37*c)&0x3FFF
        for n in ('Tincture','Ether'):
            k=0
            while c in (0,6,8,7,1) and mp(c)<meu*mx and islot(n) is not None and k<4: usa(n,c); k+=1
    return [mp(c) for c in ORDER]
S.G['pm']=pm
def salta(x,y,d):
    """vai ao gatilho de salto (x,y), vira para d e salta; devolve onde caiu"""
    r=ate(x,y)
    if pos()==(x,y): E.press({'U':'UP','D':'DOWN','L':'LEFT','R':'RIGHT'}[d],5,30); segue(4000)
    E.run(0,40); return r[0],mapid(),pos()
S.G['salta']=salta
def saidas():
    """saidas do mapa que da para alcancar agora: [(x,y,destino,dx,dy,passos)]"""
    o=[]; todas={(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() for i in range(e[2])}
    for e in exits():
        b=None
        for i in range(e[2]):
            t=(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i)
            blocked.clear(); S.G['avoid']=todas-{t}; s=bfs(*pos(),lambda a,c:(a,c)==t); S.G['avoid']=set()
            if s is not None and (b is None or len(s)<b[5]): b=(t[0],t[1],e[4],e[5],e[6],len(s))
        if b: o.append(b)
    return o
def vai_mapa(alvo,seg=100):
    """anda por portas ainda nao usadas ate chegar ao mapa alvo (busca em profundidade a pe)"""
    t0=_time.time(); vis=S.G.setdefault('vm_vis',set())
    while _time.time()-t0<seg:
        if mapid()==alvo: vis.clear(); return 'chegou',mapid(),pos()
        s=[e for e in saidas() if e[5]>0]; n=[e for e in s if (mapid(),e[0],e[1]) not in vis and e[2]!=511]
        n.sort(key=lambda e:(e[2]!=alvo,e[5]))
        if not n: return 'sem saida nova',mapid(),pos(),s
        e=n[0]; m=mapid(); vis.add((m,e[0],e[1])); r=ate(e[0],e[1]); E.run(0,60); print('  ',m,e,r[0],mapid(),pos())
        for x in exits():   # a porta de volta fica por ultimo
            if abs(x[0]-pos()[0])+abs(x[1]-pos()[1])<=2: vis.add((mapid(),x[0],x[1]))
    return 'tempo',mapid(),pos()
S.G.update(saidas=saidas,vai_mapa=vai_mapa)

# ---- Deserto de Maranda (mapa-mundi 1, ~(65,190)): Hoover e Cactrot dao 10.000 gil e 5-10 pontos de magia por luta
def ate_luta(a,b,lim=300):
    """no mapa-mundi, vai e volta entre a e b ate comecar uma luta"""
    for i in range(lim):
        s=wpos(); t=b if i//6%2 else a
        E.run('LEFT' if t[0]<s[0] else 'RIGHT' if t[0]>s[0] else 'UP' if t[1]<s[1] else 'DOWN' if t[1]>s[1] else 'LEFT',16)
        if mode(4)!='mundo':
            E.run(0,120)
            if mode()=='batalha': return True
    return False
def pl_cac(c,s):
    """Cactrot: 3 de vida, cada golpe certeiro tira 1; ferramentas e SwdTech nao erram"""
    if mons()==['Cactrot']: return ('tools',) if c==4 else ('swdtech',) if c==2 else ('blitz','AuraBolt') if c==5 else ('ataque',)
def treina_w(n,a,b,plano=None,seg=105,cura=.75,pmmin=.3):
    """n lutas no mapa-mundi, curando entre elas; Tent quando o PM ou a vida cai. Para em derrota ou no tempo"""
    t0=_time.time(); k=0; g0=gil(); f0=E.frames
    while k<n and _time.time()-t0<seg:
        if not ate_luta(a,b): return 'sem luta',k
        luta(plano or (lambda c,s: pl_cac(c,s) or padrao(c,s)),maxf=25000); k+=1
        if mode()=='batalha': return 'luta longa',k,mons()
        if mapid()==5 or not any(hp(c)[0] for c in ORDER): return 'derrota',k
        refresh(); mal=sum(1 for c in ORDER if hp(c)[0]<cura*hp(c)[1])
        if any(mp(c)<pmmin*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER) and islot('Tent') is not None:
            for c in ORDER:
                if hp(c)[0]==0: usa('Fenix Down',c)
            descansa()
        elif mal: cuida(cura)
    return k,gil()-g0,E.frames-f0,resumo(),[(NM[c],E.r8(0x1608+37*c),hp(c),mp(c)) for c in ORDER]
S.G.update(ate_luta=ate_luta,pl_cac=pl_cac,treina_w=treina_w)
NM=['Terra','Locke','Cyan','Shadow','Edgar','Sabin','Celes','Strago','Relm','Setzer','Mog','Gau','Gogo','Umaro']
def ficha(ids=range(14),mag=True):
    """nivel, vida, PM, esper, equipamento e magias de cada um"""
    for c in ids:
        o=37*c
        if not (E.r16(0x1EDE)>>c)&1: continue
        print(c,NM[c],'nv',E.r8(0x1608+o),'pv',hp(c),'pm',mp(c),E.r16(0x160F+o)&0x3FFF,'esp',ESPERS[E.r8(0x161E+o)] if E.r8(0x161E+o)<27 else '-',[ITEMS[E.r8(0x161F+o+i)] if E.r8(0x161F+o+i)!=255 else '-' for i in range(6)])
        if c<12 and mag: print('    ',[SP[i] for i in range(54) if E.r8(0x1A6E+54*c+i)==255],{SP[i]:E.r8(0x1A6E+54*c+i) for i in range(54) if 0<E.r8(0x1A6E+54*c+i)<255})
S.G.update(NM=NM,ficha=ficha)
def troca(ids,i=None):
    """na sala da aeronave (mapa 12): forma o grupo ids. A pergunta 6DC (tirar equipamento) recebe 'nao fazer nada'"""
    n=[x[0] for x in npcs() if 15<x[0]<30]; disp=[c for c in range(14) if E.r16(0x1EDE)>>c&1]
    for k in (n if i is None else [i]):
        S.G['pare']=1; r=fala(k); S.G['pare']=0
        if 'escolha' not in str(r): continue
        if 'escolha 528' not in str(r): segue(3000,[2]); continue
        segue(3000,[1]); E.run(0,90)
        if mode()!='menu': continue
        grupo(ids,disp); E.press('START',4,60)
        for q in range(10):
            if mode()=='campo': break
            E.run(0,30)
        segue(3000); refresh(); return list(ORDER)
    return 'nao deu'
S.G['troca']=troca
def veste(c,esp=None,arma=None,escudo=None,rel=()):
    """Optimum e depois troca o que for pedido; rel = ate 2 reliquias; esp = nome do esper"""
    refresh()
    with _cl.redirect_stdout(_io.StringIO()): otimo(c)
    if arma: equipa(c,0,arma)
    if escudo: equipa(c,1,escudo)
    for i,r in enumerate(rel):
        if r: reliquia(c,i,r)
    if esp: esper(c,ESPERS.index(esp))
    print(NM[c],[ITEMS[E.r8(0x161F+37*c+i)] if E.r8(0x161F+37*c+i)!=255 else '-' for i in range(6)],esp,flush=True)
S.G['veste']=veste
def despe():
    """tira o equipamento de quem esta fora do grupo (pergunta 6DC, 1a resposta)"""
    if mapid()==11: corre_((24,8)); E.run(0,100)
    for k in [x[0] for x in npcs() if x[0]>15]:
        S.G['pare']=1; r=str(fala(k)); S.G['pare']=0
        if 'escolha 6dc' in r: segue(3000,[0]); return 'ok',k
        if 'escolha' in r: segue(3000,[0])
    return 'nao achei'
S.G['despe']=despe
def despe():
    """tira o equipamento de quem esta fora do grupo: NPC 30 da sala da aeronave (pergunta 6DC, 1a resposta)"""
    if mapid()==11: corre_((24,8)); E.run(0,100)
    for k in range(4):
        S.G['pare']=1; r=str(fala(30)); S.G['pare']=0
        if 'escolha 6dc' in r: segue(3000,[0]); return 'ok'
        if 'escolha' in r: segue(3000,[0]); continue
        q={(50,26),(36,38),(8,53),(23,44)}&{x[:2] for x in saidas()}
        if q: porta(sorted(q,key=lambda a:abs(a[0]-pos()[0])+abs(a[1]-pos()[1]))[0]); E.run(0,60)
    return 'nao achei'
S.G['despe']=despe
_padrao1=padrao
def padrao(c,s): return pl_cac(c,s) or _padrao1(c,s)
S.G['padrao']=padrao
def sessao(ids,roupas):
    """da beira do deserto: volta a aeronave, forma o grupo ids, tira o equipamento dos outros, veste (dict id->args de veste) e volta ao deserto"""
    print(embarca()); 
    with _cl.redirect_stdout(_io.StringIO()): r=novo_grupo(ids); d=despe()
    print(r,d)
    for c in ids: veste(c,*roupas.get(c,()))
    with _cl.redirect_stdout(_io.StringIO()): q=porta((17,43)); decola()
    p=pousa(60,189); E.run(0,200); print(p[0],mode(),wpos()); descansa(); return mundo(62,190),list(ORDER)
S.G['sessao']=sessao
def treina_w(n,a,b,plano=None,seg=105,cura=.75,pmmin=.3):
    """n lutas no mapa-mundi, curando entre elas; Tent quando o PM cai. Derrota: volta ao estado de antes da luta e tenta com outro tempo"""
    t0=_time.time(); k=0; g0=gil(); f0=E.frames; der=0
    while k<n and _time.time()-t0<seg:
        s=foto_estado()
        if not ate_luta(a,b): return 'sem luta',k
        luta(plano or padrao,maxf=25000)
        if mode()=='batalha' or mapid()==5 or not any(hp(c)[0] for c in ORDER) or wpos()[0] not in range(min(a[0],b[0])-3,max(a[0],b[0])+4):
            der+=1; volta_estado(s); refresh(); E.run(0,40+37*der)
            if der>8: return 'muitas derrotas',k
            continue
        k+=1; refresh(); mal=sum(1 for c in ORDER if hp(c)[0]<cura*hp(c)[1])
        if any(mp(c)<pmmin*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER) and islot('Tent') is not None:
            for c in ORDER:
                if hp(c)[0]==0: usa('Fenix Down',c)
            descansa()
        elif mal: cuida(cura)
    return k,'derrotas desfeitas',der,gil()-g0,E.frames-f0,resumo(),[(NM[c],E.r8(0x1608+37*c),hp(c),mp(c)) for c in ORDER]
S.G['treina_w']=treina_w
def pl_trit(c,s):
    """Tritoch: a vida so aparece depois dos lobos; so o fogo serve (Fire 3 e Fire Dance)"""
    a=cura_acao(c,s,.4)
    if a: return a
    if c==5: return ('blitz','Fire Dance')
    l=lista_magia(s)
    for n,p in (('Fire 3',51),('Fire 2',20),('Fire',4)):
        if SP.index(n) in l and bpm(s)>=p: return ('magia',n)
    return ('ataque',)
S.G['pl_trit']=pl_trit
def ensina(n): return [(E.rom[0x186E00+11*n+2*i],E.rom[0x186E00+11*n+2*i+1]) for i in range(5) if E.rom[0x186E00+11*n+2*i+1]!=255]
VALOR={'Ultima':400,'Cure 3':60,'Life 2':45,'Cure 2':60,'Life':30,'Fire 3':40,'Ice 3':40,'Bolt 3':40,'Fire 2':12,'Ice 2':12,'Bolt 2':12,'Osmose':25,'Life 3':15,'Haste2':10,'Regen':6,'Cure':15,'Remedy':5,'Dispel':5,'Rflect':3,'Shell':3,'Safe':3,'X-Zone':3}
def nota_esper(c,n):
    r=0
    for t,m in ensina(n):
        k=E.r8(0x1A6E+54*c+m)
        if k!=255: r+=VALOR.get(SP[m],1)*min(1,.35+t/max(1,100-k))
    return r
def roda_esper(so=None):
    """troca o esper de quem ja aprendeu tudo do seu (ou quem esta sem); cada esper so pode estar com um"""
    m=[]
    for c in ORDER:
        if c>11 or (so and c not in so): continue
        a=E.r8(0x161E+37*c)
        if a<27 and nota_esper(c,a)>0: continue
        us={E.r8(0x161E+37*k) for k in range(12) if k!=c}
        op=[(nota_esper(c,n),n) for n in range(27) if E.r8(0x1A69+n//8)>>(n%8)&1 and n not in us and n!=a]
        if op and max(op)[0]>0: n=max(op)[1]; m.append((NM[c],ESPERS[n],esper(c,n)))
    return m
S.G.update(ensina=ensina,VALOR=VALOR,nota_esper=nota_esper,roda_esper=roda_esper)
def treina_w(n,a,b,plano=None,seg=105,cura=.75,pmmin=.3,roda=True):
    """n lutas no mapa-mundi, curando entre elas; Tent quando o PM cai. Derrota: volta ao estado de antes da luta e tenta com outro tempo"""
    t0=_time.time(); k=0; g0=gil(); f0=E.frames; der=0; tr=[]
    while k<n and _time.time()-t0<seg:
        if roda: tr+=roda_esper()
        s=foto_estado()
        if not ate_luta(a,b): return 'sem luta',k
        luta(plano or padrao,maxf=25000)
        if mode()=='batalha' or mapid()==5 or not any(hp(c)[0] for c in ORDER) or wpos()[0] not in range(min(a[0],b[0])-3,max(a[0],b[0])+4):
            der+=1; volta_estado(s); refresh(); E.run(0,40+37*der)
            if der>8: return 'muitas derrotas',k
            continue
        k+=1; refresh(); mal=sum(1 for c in ORDER if hp(c)[0]<cura*hp(c)[1])
        if any(mp(c)<pmmin*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER) and islot('Tent') is not None:
            for c in ORDER:
                if hp(c)[0]==0: usa('Fenix Down',c)
            descansa()
        elif mal: cuida(cura)
    return k,'derrotas desfeitas',der,gil()-g0,E.frames-f0,resumo(),tr,[(NM[c],E.r8(0x1608+37*c),hp(c),mp(c)) for c in ORDER]
S.G['treina_w']=treina_w
_faz1=faz
def faz(c,s,a):
    """Gau nao tem Fight: sem magia ele defende (direita + A)"""
    if c==11 and a[0]=='ataque':
        E.press('RIGHT',4,16); E.press('A',4,16); return True
    return _faz1(c,s,a)
S.G['faz']=faz
def entra(x,y):
    """entra na saida (x,y); se a casa da saida for porta fechada, encosta por um vizinho alcancavel e empurra (2 toques)"""
    m=mapid(); t=regiao()
    if (x,y) in t: q_(porta,(x,y))
    if mapid()==m:
        for dx,dy,d in ((0,1,'UP'),(0,-1,'DOWN'),(-1,0,'RIGHT'),(1,0,'LEFT')):
            v=(x+dx,y+dy)
            if v not in t: continue
            S.G['evita']={(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() for i in range(e[2])}-{(x,y)}
            try: r=corre_(v)
            finally: S.G['evita']=set()
            for k in range(3):
                if mapid()!=m or abs(pos()[0]-x)+abs(pos()[1]-y)>3: break
                E.press(d,10,40)
                if not idle() or mode()!='campo': segue(9000)
            if mapid()!=m or abs(pos()[0]-x)+abs(pos()[1]-y)>3: break
    E.run(0,60)
    if not idle() or mode()!='campo': segue(9000)
    return mapid(),pos(),[(hp(c)[0],mp(c)) for c in ORDER]
def alc():
    """saidas, baus e gatilhos ao alcance (contando portas fechadas encostadas na area alcancavel)"""
    t=regiao(); v=lambda c:c in t or any((c[0]+a,c[1]+b) in t for a,b in ((0,1),(0,-1),(1,0),(-1,0)))
    ex=[(e[0]+i,e[1],e[4],e[5],e[6]) if e[3] in ('p','h') else (e[0],e[1]+i,e[4],e[5],e[6]) for e in exits() for i in range(e[2])]
    return dict(saidas=[e for e in ex if v(e[:2])],baus=[b[:2] for b in chests() if v(b[:2]) and not (E.r8(0x1E40+b[2]//8)>>(b[2]%8))&1],gat=[(a,b,hex(c)) for a,b,c in triggers() if v((a,b))])
def q_(f,*a):
    with _cl.redirect_stdout(_io.StringIO()): return f(*a)
S.G.update(entra=entra,alc=alc,q_=q_)
FORCA['Ultima']=(150,0)
def pl_torre(c,s):
    """torre do Kefka: cura; Ultima/nivel 3 quando o grupo inimigo e forte; senao golpes sem PM"""
    a=cura_acao(c,s,S.G.get('limiar',.5))
    if a: return a
    pl=pl_cac(c,s)
    if pl: return pl
    tot=sum(h for h in mhp() if 0<h<65535); l=lista_magia(s); mx=max(1,E.r16(0x160F+37*c)&0x3FFF)
    cus=E.r8(0x208E+0x13C*s+4+4*l[SP.index('Ultima')]+3) if SP.index('Ultima') in l else 999
    if tot>S.G.get('forte',9000) and cus<=80 and bpm(s)>=cus: return ('magia','Ultima')
    if tot>6000 and bpm(s)>.3*mx: return ataque(c,s,True)
    if c==5: return ('blitz','Fire Dance' if vivos()>1 else 'AuraBolt')
    if c==11: return ataque(c,s,True) if bpm(s)>40 else ('ataque',)
    return ('ataque',)
_bfight3=bfight
def bfight(boss=False,maxf=20000,stop=None):
    """rede de seguranca: derrota volta ao comeco da mesma luta e tenta de novo, com outro tempo e gastando mais"""
    s=foto_estado(); n=mons()
    for k in range(S.G.get('tentativas',5)):
        S.G['forte']=9000 if k==0 else 3000; r=_bfight3(boss,maxf,stop)
        if not (mapid()==5 or not any(hp(c)[0] for c in ORDER)): S.G['forte']=9000; return r
        print('   derrota desfeita',k,n,flush=True); volta_estado(s); refresh(); PEND.clear(); E.run(0,11+17*k)
    S.G['forte']=9000; return _bfight3(boss,maxf,stop)
S.G.update(pl_torre=pl_torre,bfight=bfight)
def ponto_save():
    """vai ao ponto de salvamento da sala (evento 0x29aeb), usa Tent e grava o jogo pelo menu nao: so descansa"""
    q=[(a,b) for a,b,c in triggers() if c==0x29aeb]
    if not q: return 'sem save'
    x,y=q[0]; t=regiao(); corre_((x,y)); E.run(0,24)
    if not idle(): segue(3000)
    for dx,dy,d in (() if pos()==(x,y) else ((1,0,'LEFT'),(-1,0,'RIGHT'),(0,1,'UP'),(0,-1,'DOWN'))):
        if (x+dx,y+dy) not in t: continue
        corre_((x+dx,y+dy)); E.run(d,20); E.run(0,20)
        if not idle(): segue(3000)
        if pos()==(x,y): break
    if pos()!=(x,y): return 'nao pisei',pos()
    for c in ORDER:
        if hp(c)[0]==0: usa('Fenix Down',c)
    return descansa()
S.G['ponto_save']=ponto_save
_cura3=cura_acao
def cura_acao(c,s,fr=0.55):
    """igual a anterior, mas usa Cure 3 quando o personagem sabe e tem PM"""
    a=_cura3(c,s,fr)
    if a and a[0] in('magia','item') and a[1] in('Cure 2','Cure','Potion','X-Potion') and SP.index('Cure 3') in lista_magia(s) and bpm(s)>=40: return ('magia','Cure 3',a[2])
    return a
def pl_chefao(c,s):
    """chefes da torre: cura abaixo de 55%, Ultima com todos, depois o melhor golpe; Tincture em quem ficou sem PM"""
    a=cura_acao(c,s,.55)
    if a: return a
    l=lista_magia(s); cus=40 if c==6 else 80
    if SP.index('Ultima') in l and bpm(s)>=cus: return ('magia','Ultima')
    if c!=5 and bpm(s)<60 and inv_index('Elixir') is not None and S.G.get('elixir_ok') and c in (0,6,7,8): return ('item','Elixir',s)
    if c==5: return ('blitz','AuraBolt' if vivos()==1 and fator(0x20)>=1 else 'Fire Dance' if vivos()>1 else 'Suplex')
    if c==11: return ataque(c,s,True) if bpm(s)>40 else ('ataque',)
    return ataque(c,s,True)
S.G.update(cura_acao=cura_acao,pl_chefao=pl_chefao)
def ver():
    """o que da para alcancar, NPCs, gatilhos, saidas e baus da sala"""
    print(alc()); quem(); print('gat',[(a,b,hex(c)) for a,b,c in triggers()],'sai',[e[:7] for e in exits()],'bau',chests())
S.G['ver']=ver
def anda(d,n=1):
    """n passos longos na direcao d (UP/DOWN/LEFT/RIGHT), passando cena que aparecer"""
    for k in range(n):
        E.run(d,16); E.run(0,6)
        if not idle() and mode()!='batalha': break
def chefe_(d,passos=4,mostra=40):
    """anda na direcao d ate a luta do chefe comecar, luta com pl_chefao (com a rede de seguranca) e passa a cena"""
    pl=S.G.get('plano'); LG=[]; S.G['plano']=com_log(pl_chefao,LG); r=None
    try:
        for k in range(passos):
            anda(d)
            if not idle() or mode()!='campo': break
        if mode()!='batalha': r=cena(12000)
        if mode()=='batalha': r=mons(); print(r,mhp(),flush=True); bfight(maxf=60000)
        r=r,segue(9000)
    finally: S.G['plano']=pl
    f0=LG[0][0] if LG else 0
    for x in LG[-mostra:]: print(x[0]-f0,NM[x[1]],x[2],x[3],x[4],x[5])
    return r,mapid(),pos(),[(hp(c)[0],mp(c)) for c in ORDER]
S.G.update(anda=anda,chefe_=chefe_)

# ---- 24/12, opcionais (Gogo, Umaro, inimigos novos)
_faz2=faz
def faz(c,s,a):
    """acao nova: ('defende',) = direita + A"""
    if a[0]=='defende': E.press('RIGHT',4,16); E.press('A',4,16); return True
    return _faz2(c,s,a)
S.G['faz']=faz
def pl_engole(c,s):
    """Zone Eater: ninguem ataca, so cura quem esta mal, ate ele engolir os quatro"""
    return cura_acao(c,s,.35) or ('defende',)
S.G['pl_engole']=pl_engole
_bfight4=bfight
def bfight(boss=False,maxf=20000,stop=None):
    """anota em ff6/inimigos/lutas.txt a formacao e os monstros de cada luta ganha"""
    f=E.r16(0x11E0); n=mons(); x0=[E.r8(0x3EB8)]; r=_bfight4(boss,maxf,stop)
    if S.G['LOGB'][0] is None and mapid()!=5 and any(hp(c)[0] for c in ORDER) and S.G.get('ultnota')!=(E.frames,f):
        S.G['ultnota']=(E.frames,f); open(_os.environ['MAGITEK']+'/ff6/inimigos/lutas.txt','a').write('%d\tmapa %d\tform %d\t%s\n'%(E.frames,mapid(),f,', '.join(n)))
    return r
S.G['bfight']=bfight
S.G['plano']=pl_torre; S.G['pos_luta']=.6
def salta_a(d):
    """pontes da caverna do Gogo: virado para d (UP/DOWN/LEFT/RIGHT) e com A apertado no gatilho, pula 2 casas"""
    p=pos(); E.press(d,4,4) if E.r8(0x1EB6)&15!={"UP":1,"RIGHT":2,"DOWN":4,"LEFT":8}[d] else None; E.press("A",4,4)
    for k in range(60):
        if idle(): break
        E.run(0,4)
    return p,pos()
S.G['salta_a']=salta_a
GUARDAS=(16,17,18)
@com_ramos
def busca3(alvo,espera=20,seg=80,maxn=20000,salto=2):
    """busca em largura com estados completos em mapa 276: andar, pular (direcao + A) e esperar. Deixa o jogo no alvo; senao volta ao comeco"""
    s0=foto_estado(); m0=mapid(); f0=E.frames; q=deque([(s0,())]); vis=set(); t0=_time.time(); n=0; fora=set(); nl=0
    while q and n<maxn and _time.time()-t0<seg:
        s,cam=q.popleft(); n+=1
        for a in ('U','L','R','D','JU','JD','JL','JR',espera):
            volta_estado(s); p=pos()
            if a==espera: E.run(0,a)
            elif a[0]=='J':
                if not any(t[:2]==p for t in GATS): continue
                r=salta_a(DIRS[a[1]][2])
                if pos()==p: continue
            else:
                E.press(DIRS[a][2],5,11)
                if (mapid(),pos())==(m0,p): continue
            for w in range(30):
                if idle() or mapid()!=m0: break
                E.run(0,8)
                if E.pcbank() in (0xC1,0xC2): break
            if alvo(): return 'ok',cam+(a,)
            if mapid()!=m0 or not idle(): fora.add((p,a,mapid())); continue
            if abs(pos()[0]-p[0])+abs(pos()[1]-p[1])>salto: fora.add((p,a,pos())); continue
            k=(pos(),tuple((x,y,E.r8(0x87F+41*i)) for i,x,y in npcs() if i in GUARDAS))
            if k in vis: continue
            vis.add(k); q.append((foto_estado(),cam+(a,)))
    volta_estado(s0); return 'nada',n,sorted({k[0] for k in vis}),sorted(fora,key=str)[:30]
S.G['busca3']=busca3
def tenta(macro,ok,espera=12,lim=200,seg=90):
    """repete: esperar k*espera quadros e fazer macro(); fica com a primeira tentativa em que ok() vale; senao volta ao comeco"""
    s=foto_estado(); t0=_time.time()
    for k in range(lim):
        volta_estado(s); E.run(0,espera)
        if mode(4)=='batalha' or not idle(): segue(9000)
        s=foto_estado(); macro()
        if ok(): return 'ok',k,E.frames
        if _time.time()-t0>seg: break
    volta_estado(s); return 'nada',k
def guarda(i): return [x for n,x,y in npcs() if n==i][0]
S.G.update(tenta=tenta,guarda=guarda)
def salta_b(d,n=5):
    """salta_a depois de corrida: repete ate sair do lugar (o passo anterior ainda pode estar terminando)"""
    y=pos()
    for k in range(n):
        salta_a(d)
        if pos()!=y: break
    return y,pos()
S.G['salta_b']=salta_b
def teto(*pontos):
    """sala 280, teto que cai a cada 520 quadros: pontos = casas seguras em ordem; ('b',x,y) abre o bau vizinho da casa atual e volta"""
    def fim_queda():
        for k in range(200):
            if not idle(): break
            E.run(0,4)
        for k in range(200):
            if idle():
                E.run(0,2)
                if idle(): return
            E.run(0,4)
    for p in pontos:
        a=pos(); fim_queda(); f=E.frames
        if p[0]=='b': r=bau_a(*p[1:]); r=r,corre_(a)
        else: r=corre_(p)
        print('  ',p,r,mapid(),pos(),E.frames-f,flush=True)
        if mapid()!=280: return r
    return mapid(),pos()
S.G['teto']=teto
def vencidos():
    """nomes dos inimigos ja vencidos segundo ff6/inimigos/lutas.txt"""
    p=_os.environ['MAGITEK']+'/ff6/inimigos/lutas.txt'; r=set()
    if _os.path.exists(p):
        for l in open(p): r|={n.strip() for n in l.split('\t')[3].split(',')}
    return r
def cacada(alvos,a,b,seg=100,plano=None,cura=.6,pmmin=.3,item=True):
    """anda entre a e b (sala ou mapa-mundi) ate todos os 'alvos' (nomes) terem sido vencidos; repoe PM com Tincture"""
    t0=_time.time(); pl=S.G.get('plano'); S.G['plano']=plano or pl_torre; pc=S.G.get('pos_luta',0); S.G['pos_luta']=cura; m=mapid(); k=0; falta=set(alvos)-vencidos(); ev=S.G.get('evita',set())
    if m>1: S.G['evita']={a_[:2] for a_ in triggers()}|{(e[0]+i,e[1]) if e[3] in ('p','h') else (e[0],e[1]+i) for e in exits() for i in range(e[2])}
    try:
        while falta and _time.time()-t0<seg:
            if mapid() in (0,1):
                if not ate_luta(a,b): return 'sem luta',falta
                bfight(maxf=30000); E.run(0,60); refresh()
                if any(mp(c)<pmmin*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER if c<12):
                    for c in ORDER:
                        if hp(c)[0]==0: usa('Fenix Down',c)
                    descansa()
                elif any(hp(c)[0]<cura*hp(c)[1] for c in ORDER): cuida(.8)
            else:
                corre_(a); corre_(b)
                if mode()!='campo' or not idle(): segue(9000)
            if mapid()!=m: return 'saiu',mapid(),falta
            if item and mapid()>1: pm(.6,pmmin)
            k+=1; falta=set(alvos)-vencidos()
    finally: S.G['plano']=pl; S.G['pos_luta']=pc; S.G['evita']=ev
    return k,'falta',falta,[(hp(c)[0],mp(c)) for c in ORDER],resumo()
S.G.update(vencidos=vencidos,cacada=cacada)
def vai_mapa(alvo,seg=100,novo=False,evita=()):
    """anda por portas ate chegar ao mapa alvo; prefere porta nunca usada, depois a menos usada; nunca sai para o mapa-mundi (511)"""
    t0=_time.time(); us=S.G.setdefault('vm_us',{}); 
    if novo: us.clear()
    while _time.time()-t0<seg:
        if mapid()==alvo: return 'chegou',mapid(),pos()
        s=[e for e in saidas() if e[2]!=511 and e[2] not in evita and e[5]>0]
        if not s: return 'sem saida',mapid(),pos()
        e=min(s,key=lambda e:(us.get((mapid(),e[0],e[1]),0),e[2]!=alvo,e[5])); m=mapid(); us[m,e[0],e[1]]=us.get((m,e[0],e[1]),0)+1; r=ate(e[0],e[1])
        E.run(0,60); print('  ',m,e[:3],r[0],mapid(),pos(),flush=True)
        if mapid()==m and pos()==(e[0],e[1]): entra(e[0],e[1])
        for x in exits():
            if abs(x[0]-pos()[0])+abs(x[1]-pos()[1])<=2: k=(mapid(),x[0],x[1]); us[k]=us.get(k,0)+1
    return 'tempo',mapid(),pos()
S.G['vai_mapa']=vai_mapa
def warp():
    """sai da caverna com Warp Stone (ou magia Warp) e espera o mapa-mundi"""
    if islot('Warp Stone') is not None: abre_menu(0); cur(islot('Warp Stone')); E.press('A',4,20); E.press('A',4,60); E.run(0,400)
    else:
        c=[c for c in ORDER if c<12 and E.r8(0x1A6E+54*c+SP.index('Warp'))==255 and hp(c)[0]][0]
        abre_menu(1); cur(ORDER.index(c)); E.press('A',4,60); cur(1); E.press('A',4,60); l=list(E.mem(0x9D89,54)); cur(l.index(SP.index('Warp')),2); E.press('A',4,50); E.press('A',4,60); E.run(0,400)
    if mode()=='menu': fecha()
    segue(3000); E.run(0,100); return mode(),mapid(),pos(),wpos()
S.G['warp']=warp
def wclasse(x,y):
    """segundo byte da propriedade da casa do mapa-mundi (tem o tipo de terreno do encontro)"""
    t=wtile(x&255,y&255); return R[0x2E9B15+2*t+(0x200 if mapid()==1 else 0)]
def zonas(sx,sy):
    """setor 32x32 do mapa-mundi: para cada tipo de terreno com encontro, quantas casas e um par vizinho com aeroporto perto"""
    c={}
    for x in range(32*sx,32*sx+32):
        for y in range(32*sy,32*sy+32):
            p=wprop(x,y)
            if p&0x40 and not p&0x10: c.setdefault(wclasse(x,y),[]).append((x,y,not p&2))
    return c
S.G.update(wclasse=wclasse,zonas=zonas)
def alvo_mundo(sx,sy,cl):
    """par de casas vizinhas do terreno cl no setor, e casa de pouso ligada a pe: (a,b,pouso)"""
    z=[(x,y) for x,y,_ in zonas(sx,sy).get(cl,[])]; Z=set(z); m=None; ev={e[:2] for e in exits(1)}|{t[:2] for t in triggers(1)}
    for x,y in z:
        for b in ((x+1,y),):
            if b not in Z or (x,y) in ev or b in ev: continue
            q=deque([((x,y),0)]); v={(x,y)}
            while q:
                c,d=q.popleft()
                if not wprop(*c)&0x12 and c not in ev and all(not wprop(c[0]+i,c[1]+j)&2 for i in (-1,0,1) for j in (-1,0,1)):
                    if m is None or d<m[0]: m=(d,(x,y),b,c)
                    break
                if d>14: break
                for dx,dy,_ in DIRS.values():
                    n=((c[0]+dx)&255,(c[1]+dy)&255)
                    if n not in v and not wprop(*n)&0x10 and n not in ev: v.add(n); q.append((n,d+1))
            if m and m[0]==0: return m[1:]
    return m and m[1:]
def no_ar(): return mode()=='mundo' and wpos()==(0,0)
def caca_mundo(sx,sy,cl,alvos,seg=90,plano=None):
    """voa ao setor, pousa perto do terreno cl e luta ate vencer os alvos; depois sobe na aeronave"""
    if not set(alvos)-vencidos(): return 'ja vencidos'
    if mapid() in (11,12): print(decola())
    if not no_ar(): print(embarca())
    t=alvo_mundo(sx,sy,cl)
    if not t: return 'sem terreno'
    a,b,p=t; r=pousa(*p); print('  pouso',p,r[0],mode(),wpos(),'caca em',a,b,flush=True); refresh()
    if mode()!='mundo' or wpos()==(0,0): return 'nao pousou',r
    if any(E.r8(0x1614+37*c)&0x67 for c in ORDER): limpa()
    if any(hp(c)[0]<.7*hp(c)[1] or mp(c)<.5*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER): print('  tenda',descansa())
    if wpos()!=a: mundo(*a)
    r=cacada(alvos,a,b,seg=seg,plano=plano); print('  ',r[:3]); embarca(); return r
S.G.update(alvo_mundo=alvo_mundo,no_ar=no_ar,caca_mundo=caca_mundo)
CLASSE={0:(4,0),1:(1,),2:(2,),3:(5,3)}   # tipo da tabela de grupos -> terrenos (wclasse) do mapa-mundi, conferido em luta em 24/12
def _form(f):
    d=R[0xF6200+15*f:0xF6200+15*f+15]; return [MONS[d[2+s]|((d[14]>>s&1)<<8)] for s in range(6) if d[1]>>s&1]
def _grupo(g):
    o=[]
    for k,p in enumerate((80,80,80,16)):
        x=R[0xF4800+8*g+2*k]|R[0xF4801+8*g+2*k]<<8; q=(4 if x&0x8000 else 1); o+=[((x&0x7FFF)+j,p/q/256) for j in range(q)]
    return o
def onde_mundo(n):
    """setores do Mundo da Ruina em que o inimigo n aparece e em que ha terreno alcancavel: [(chance,sx,sy,classe)]"""
    o=[]
    for sy in range(8):
        for sx in range(8):
            for t in range(4):
                p=sum(q for f,q in _grupo(R[0xF5400+256+32*sy+4*sx+t]) if n in _form(f))
                if not p: continue
                for cl in CLASSE[t]:
                    if alvo_mundo(sx,sy,cl): o.append((round(p,2),sx,sy,cl))
    return sorted(o,reverse=True)
_limpa1=limpa
def limpa():
    """como antes; sem o remedio certo usa Remedy"""
    _limpa1()
    for c in ORDER:
        if E.r8(0x1614+37*c)&0x65 and islot('Remedy') is not None: usa('Remedy',c)
S.G.update(onde_mundo=onde_mundo,limpa=limpa)
def fila(lista,seg=95):
    """lista de (alvos,sx,sy,classe); executa enquanto houver tempo; chame de novo para continuar"""
    t0=_time.time()
    for al,sx,sy,cl in lista:
        r=seg-(_time.time()-t0)
        if r<15: return 'continua'
        if set(al)-vencidos(): print(al,caca_mundo(sx,sy,cl,al,seg=min(r-8,60))[:3],flush=True); refresh()
    return 'fila pronta; falta',[a for l in lista for a in l[0] if a not in vencidos()]
S.G['fila']=fila
F1=[(['TumbleWeed'],5,1,4),(['Gilomantis'],3,5,4),(['Peepers','EarthGuard'],3,5,2),(['Buffalax'],5,5,5),(['Black Drgn'],5,5,2),(['Harpy'],7,7,4),(['GloomShell','Prussian'],7,7,5),(['Maliga'],3,3,5),(['Latimeria'],3,3,1),(['Sand Horse'],2,2,2)]
S.G['F1']=F1
def ve(nome='s'):
    """captura fiel: 4 quadros seguidos com desenho ligado (com 1 so a imagem sai a anterior)"""
    E.l.bench_skip(0); E.run(0,4); E.l.bench_skip(1); E.shot(RUN+'/%s.png'%nome); print('mapa',mapid(),pos(),hex(evp()))
S.G['ve']=ve

def vizinhos():
    """NPCs a que da para chegar agora"""
    t=regiao(); return [n[:3] for n in npcs() if n[0]>15 and any((n[1]+a,n[2]+b) in t for a,b in ((0,1),(1,0),(0,-1),(-1,0)))]
S.G['vizinhos']=vizinhos
@com_ramos
def quebra(alvo,extra=(),seg=95,maxn=400,ver=False):
    """quebra-cabeca de alavancas: busca em largura; cada acao vai a um gatilho/bau/NPC ao alcance e aperta A virado para cima (ou so pisa).
    alvo() -> bool. Chave = marcas de evento 0x000-0x37F + regiao. Deixa o jogo no alvo"""
    m0=mapid(); s0=foto_estado(); t0=_time.time(); fl=lambda: E.mem(0x1E80,0x70)+E.mem(0x1E40,0x30)
    def reg(): return frozenset(regiao())
    q=deque([(s0,())]); vis={(fl(),min(reg()),len(reg()))}; n=0
    while q and n<maxn and _time.time()-t0<seg:
        s,cam=q.popleft(); volta_estado(s); t=reg(); n+=1; ac=[]
        for a,b,c in triggers():
            if (a,b) in t: ac.append((a,b,'A'))
        for b in chests():
            for dx,dy,d in ((0,1,'UP'),(-1,0,'RIGHT'),(1,0,'LEFT'),(0,-1,'DOWN')):
                if (b[0]+dx,b[1]+dy) in t: ac.append((b[0]+dx,b[1]+dy,d)); break
        for i,x,y in npcs():
            if i<16: continue
            for dx,dy,d in ((0,1,'UP'),(-1,0,'RIGHT'),(1,0,'LEFT'),(0,-1,'DOWN')):
                if (x+dx,y+dy) in t: ac.append((x+dx,y+dy,d)); break
        for a in ac+list(extra):
            volta_estado(s); r=corre_(a[:2],lim=60); E.run(0,10)
            if pos()==tuple(a[:2]) and mapid()==m0: E.press('UP' if a[2]=='A' else a[2],3,8); E.press('A',4,30)
            for k in range(60):
                if idle() and mode(2)=='campo': break
                if mode(4)=='batalha': bfight(maxf=30000)
                else: E.press('A',3,12)
            if mapid()!=m0 and not alvo(): continue
            if alvo(): return 'ok',n,cam+(a,)
            t2=reg(); k=(fl(),min(t2),len(t2))
            if k in vis: continue
            vis.add(k); q.append((foto_estado(),cam+(a,)))
            if ver: print(cam+(a,),len(t2),flush=True)
    volta_estado(s0); return 'nada',n,len(vis)
S.G['quebra']=quebra
def liga(x,y,f=None,v=1,d='UP',n=6):
    """fica em (x,y), vira para d e aperta A ate a marca f valer v (sem f: uma vez)"""
    for k in range(n):
        if f is not None and flag(f)==v: return 'ok',k
        corre_((x,y)); E.run(0,16+k)
        if pos()!=(x,y): continue
        E.press(d,4,14); E.press('A',5,50); segue(9000)
        if f is None: return 'apertei',mapid(),pos()
    return 'nao',pos()
S.G['liga']=liga
_faz3=faz
def faz(c,s,a):
    """acao nova: ('tek','RIGHT') = armadura Magitek, 2o raio (Bolt Beam); ('tek','') = 1o"""
    if a[0]=='tek':
        sel(s,0); E.press('A',4,34)
        for b in a[1].split():
            E.press(b,4,12)
        E.press('A',4,24); E.press('A',4,20); return True
    return _faz3(c,s,a)
def pl_tek(c,s):
    """grupo de armadura: cura; Bolt 3 com PM de sobra; senao Bolt Beam (tudo nas cavernas do sonho e fraco a raio)"""
    a=cura_acao(c,s,.45)
    if a: return a
    if bpm(s)>.4*(E.r16(0x160F+37*c)&0x3FFF) and SP.index('Bolt 3') in lista_magia(s): return ('magia','Bolt 3')
    return ('tek','RIGHT')
S.G.update(faz=faz,pl_tek=pl_tek)
def b_bate_amigo(s,quem):
    """Fight mirando alguem do proprio grupo (para expulsar o Wrexsoul)"""
    sel(s,0); E.press('A',4,24); target(s,quem); return True
_faz4=faz
def faz(c,s,a):
    if a[0]=='bate': return b_bate_amigo(s,a[1])
    return _faz4(c,s,a)
S.G['faz']=faz
WX={}
def pl_wrex(c,s):
    """Wrexsoul: visivel (bit 0 de $3A75) -> Ultima; escondido -> Doom em quem do grupo ainda nao foi testado desde que ele sumiu"""
    vis=E.r8(0x3A75)&1; h=bhp(); viv=[i for i in range(4) if E.r8(0x3ED8+2*i)<16 and h[i]>0]; l=lista_magia(s); cai=[i for i in range(4) if E.r8(0x3ED8+2*i)<16 and h[i]==0]
    if vis:
        WX.clear()
        if len(viv)<2 or (cai and mhp()[0]>9000): return cura_acao(c,s,.3) or ('magia','Ultima')
        a=cura_acao(c,s,.35)
        if a: return a
        return ('magia','Ultima') if SP.index('Ultima') in l and bpm(s)>=(40 if c==6 else 80) else ataque(c,s,True)
    if len(viv)<2: return cura_acao(c,s,.3) or ('defende',)
    if cai and len(viv)==2 and E.frames-WX.get('t',0)>200: 
        a=cura_acao(c,s,.2)
        if a: return a
    al=[i for i in viv if i not in WX or E.frames-WX[i]>2500]
    if al and SP.index('Doom') in l and E.frames-WX.get('t',-999)>300:
        i=min(al,key=lambda i:(i==s,h[i])); WX[i]=E.frames; WX['t']=E.frames; return ('mata','Doom',i)
    return ('defende',)
S.G.update(pl_wrex=pl_wrex,WX=WX)
def b_magia_amigo(s,nome,quem):
    """magia de ataque mirando alguem do grupo: leva o cursor (mascara $7B7D grupo, $7B7E inimigos) ate ele"""
    i=lista_magia(s).get(SP.index(nome))
    if i is None or not sel(s,2): return False
    E.press('A',4,34)
    for k in range(120):
        r=E.r8(0x8913+s)+E.r8(0x891B+s); c=E.r8(0x8917+s)
        if (r,c)==(i//2,i%2): break
        E.press('RIGHT' if c<i%2 else 'LEFT' if c>i%2 else 'DOWN' if r<i//2 else 'UP',3,9)
    else: volta_menu(); return False
    E.press('A',4,24)
    for k in range(14):
        g,m=E.r8(0x7B7D),E.r8(0x7B7E)
        if g==1<<quem and not m: E.press('A',4,20); return True
        E.press('RIGHT' if m and k<4 else 'DOWN',4,14)
    S.G['mirou']=(g,m); volta_menu(); volta_menu(); return False
_faz5=faz
def faz(c,s,a):
    if a[0]=='mata': return b_magia_amigo(s,a[1],a[2])
    return _faz5(c,s,a)
S.G.update(faz=faz,b_magia_amigo=b_magia_amigo)
def rota(ps):
    """passa pelas saidas da lista, na ordem: [(x,y),...]; para na primeira que falhar"""
    for p in ps:
        m=mapid(); a=pos(); r=ate(*p); E.run(0,40)
        if mapid()==m and pos()==tuple(p): entra(*p); E.run(0,40)
        if not idle(): segue(9000)
        refresh(); print('  ',m,p,'->',mapid(),pos(),r[0],flush=True)
        if r[0]=='sem caminho' and mapid()==m or mapid()==m and abs(pos()[0]-p[0])+abs(pos()[1]-p[1])<=1: return 'parou',p
    return 'ok',mapid(),pos()
S.G['rota']=rota
def paciente(t,seg=60):
    """vai ate t mesmo com NPCs andando no caminho: um passo por vez quando ha rota ignorando NPC, esperando a casa vagar"""
    t0=_time.time(); m=mapid()
    while _time.time()-t0<seg and mapid()==m and pos()!=tuple(t):
        if not idle():
            segue(5000); continue
        blocked.clear(); p=bfs(*pos(),lambda a,b:(a,b)==tuple(t))
        if not p: return 'sem caminho',pos()
        a=pos(); E.run(DIRS[p[0]][2],10)
        if pos()==a: E.run(0,8)
    E.run(0,20); return mapid(),pos()
S.G['paciente']=paciente
def ebot(seg=100,alvo=22):
    """Ebot's Rock: pisa nos teletransportes, apanha coral (NPC do 404) ate 'alvo' (variavel 7, $1FC2+14)"""
    t0=_time.time(); n=0; cor=lambda: E.r16(0x1FC2+14)
    while _time.time()-t0<seg and cor()<alvo and flag(0x55d):
        t=regiao()
        if mapid()==404:
            for i,x,y in npcs():
                if i<16 or i>20 or not any((x+a,y+b) in t for a,b in ((0,1),(1,0),(-1,0),(0,-1))): continue
                c0=cor(); r=fala(i); segue(3000)
                if cor()!=c0: print('  coral',cor(),mapid(),pos(),flush=True)
        g=[a[:2] for a in triggers() if a[2]!=0x29aeb and a[:2] in t and (mapid(),a[:2]) not in ((405,(7,24)),)]
        if not g: return 'sem gatilho',mapid(),pos()
        p=pos(); q=g[n%len(g)]; corre_(q); E.run(0,30); segue(4000); E.run(0,60); refresh(); n+=1
        if mapid()==405 and (23,19) in regiao(): S.G['eb23']=S.G.get('eb23',0)+1
        if any(hp(c)[0]<.55*hp(c)[1] for c in ORDER): cuida(.8)
        pm(.6,.4)
    return n,cor(),mapid(),pos()
S.G['ebot']=ebot
def pl_mago(c,s):
    """torre dos fanaticos (so magia): cura; Osmose quando o PM baixa; Ultima contra grupo forte ou urna; senao a melhor magia"""
    a=cura_acao(c,s,S.G.get('limiar',.5))
    if a and a[0]!='item': return a
    l=lista_magia(s); mx=max(1,E.r16(0x160F+37*c)&0x3FFF); cus=E.r8(0x208E+0x13C*s+4+4*l[SP.index('Ultima')]+3) if SP.index('Ultima') in l else 999
    tot=sum(h for h in mhp() if 0<h<65535)
    refl=any(0<mhp()[m]<65535 and E.r8(0x3EF8+8+2*m)&0x80 for m in range(6))   # Rflect no inimigo: Ultima ignora
    if refl and bpm(s)>=cus: return ('magia','Ultima')
    if refl: return ('item','Tincture',s) if inv_index('Tincture') is not None else ('defende',)
    if bpm(s)<.55*mx and SP.index('Osmose') in l: return ('magia','Osmose')
    if ('Magic Urn' in mons() or tot>6500) and bpm(s)>=cus: return ('magia','Ultima')
    for n in ('Fire 3','Bolt 3','Ice 3','Pearl'):
        if SP.index(n) in l and fator({'Fire 3':1,'Ice 3':2,'Bolt 3':4,'Pearl':0x20}[n])>=1 and bpm(s)>60: return ('magia',n)
    return ('magia','Ultima') if bpm(s)>=cus else ('magia','Osmose')
S.G['pl_mago']=pl_mago
def sobe_torre():
    """torre dos fanaticos: da casa (7,2) para a direita sobe a escada diagonal ate (8,1)"""
    m=mapid(); corre_((7,2)); E.run(0,16)
    for k in range(8):
        E.run('RIGHT',24); E.run(0,20)
        if not idle() or mode(3)!='campo': segue(9000)
        if mapid()!=m: break
        corre_((7,2)); E.run(0,16)
    E.run(0,40); refresh(); return mapid(),pos()
S.G['sobe_torre']=sobe_torre
@com_ramos
def passos(alvo,seg=60,maxn=3000,mapas=None,passo=16):
    """busca em largura com passos de verdade (serve para escada diagonal e camada): alvo() -> bool; deixa o jogo la"""
    m0=mapid(); s0=foto_estado(); t0=_time.time(); q=deque([(s0,'')]); vis={(pos(),E.r8(0xB2))}; n=0
    while q and n<maxn and _time.time()-t0<seg:
        s,c=q.popleft(); n+=1
        for d in ('UP','RIGHT','LEFT','DOWN'):
            volta_estado(s); a=pos(); E.run(d,passo); E.run(0,6)
            if alvo(): E.run(0,40); return 'ok',c+d[0]
            if mapid()!=m0 or not idle() or mode()!='campo': continue
            k=(pos(),E.r8(0xB2))
            if k in vis: continue
            vis.add(k); q.append((foto_estado(),c+d[0]))
    volta_estado(s0); return 'nada',n,sorted(vis)[:80]
S.G['passos']=passos
_sel0=sel
def sel(s,k):
    """na torre dos fanaticos (mapas 359-370) a Magic fica no lugar da Fight"""
    if k==2 and 359<=mapid()<=370:
        l=[E.r8(0x202E+12*s+3*i) for i in range(4)]
        if 2 in l: k=l.index(2)
    return _sel0(s,k)
S.G['sel']=sel
def reabre(nome):
    """S.abre + refresh, e tira de lutas.txt as lutas posteriores ao ponto (ramo descartado)"""
    r=S.abre(nome); refresh(); S.G['evita']=set(); PEND.clear(); p=_os.environ['MAGITEK']+'/ff6/inimigos/lutas.txt'
    l=open(p).read().splitlines(1); k=[x for x in l if int(x.split('\t')[0])<=E.frames]
    if len(k)<len(l):     # nada se perde: o que sai da linha atual vai para lutas-cortadas.txt
        with open(p.replace('lutas.txt','lutas-cortadas.txt'),'a') as g: g.write('# cortadas ao reabrir %s\n'%nome); g.writelines(l[len(k):] if l[:len(k)]==k else [x for x in l if x not in k])
        open(p,'w').writelines(k)
    return r,len(l)-len(k)
S.G['reabre']=reabre
def andar_torre():
    """torre dos fanaticos: sai pela escada de cima (8,1) do andar"""
    m=mapid(); 
    for k in range(4):
        r=corre_((7,2)) if (7,2) in regiao() else corre_((6,2)); E.run(0,10)
        if mapid()!=m: break
        r=passos(lambda: mapid()!=m,seg=20,maxn=60); print('  sobe',r)
        if r[0]=='ok': break
    E.run(0,60); refresh(); return mapid(),pos()
S.G['andar_torre']=andar_torre
_mago0=pl_mago
def pl_mago(c,s):
    """como antes, mas trata pedra (Soft) e usa Ultima sempre que o PM deixa: os magos dai refletem, somem e petrificam"""
    st=[E.r8(0x3EE4+2*i) for i in range(4)]; h=bhp()
    pet=[i for i in range(4) if st[i]&0x40 and E.r8(0x3ED8+2*i)<16]
    viv=[i for i in range(4) if h[i]>0 and i not in pet and E.r8(0x3ED8+2*i)<16]
    if pet and inv_index('Soft') is not None and E.frames-S.G.get('t_soft',-999)>240: S.G['t_soft']=E.frames; return ('item','Soft',pet[0])
    l=lista_magia(s); cus=E.r8(0x208E+0x13C*s+4+4*l[SP.index('Ultima')]+3) if SP.index('Ultima') in l else 999
    mx=max(1,E.r16(0x160F+37*c)&0x3FFF)
    a=cura_acao(c,s,.4)
    if a and a[0]!='item': return a
    if bpm(s)>=max(cus,.25*mx): return ('magia','Ultima')
    return _mago0(c,s)
S.G['pl_mago']=pl_mago
def andar_torre():
    """torre dos fanaticos: do andar atual vai ao patamar (5,2) e sobe pela diagonal ate o proximo andar"""
    m=mapid(); prox={362:363,363:359,359:360,360:361,361:364}[m]
    r=corre_((5,2)); r2=passos(lambda: mapid()==prox,seg=40,maxn=200); E.run(0,90); refresh(); return r,r2[:2],mapid(),pos()
S.G['andar_torre']=andar_torre
def desce_torre(alvo):
    corre_((7,28) if (7,28) in regiao() else (8,28)); r=passos(lambda: mapid()==alvo,seg=30,maxn=200); E.run(0,90); refresh(); return r[:2],mapid(),pos()
S.G['desce_torre']=desce_torre
def pl_mm(c,s):
    """MagiMaster: quem nao reflete (Mog) mantem Life 3 em si; o resto Ultima. Perto do fim ninguem ataca se faltar o Life 3"""
    l=lista_magia(s); h=bhp(); m=ORDER.index(10) if 10 in ORDER else 3
    l3=E.r8(0x3EF9+2*m)&4
    if s==m and not l3 and SP.index('Life 3') in l and bpm(s)>=50: return ('magia','Life 3',m)
    if h[m]==0 and s!=m: return ('magia','Life 2',m) if SP.index('Life 2') in l and bpm(s)>=60 else ('magia','Life',m)
    if not l3 and mhp()[0]<14000 and h[m]>0: return ('magia','Osmose') if s!=m else ('defende',)
    return pl_mago(c,s)
S.G['pl_mm']=pl_mm
_cura4=cura_acao
def cura_acao(c,s,fr=0.55):
    """quem esta com Rflect recebe item em vez de Cure/Life (a magia voltaria para o inimigo)"""
    a=_cura4(c,s,fr)
    if a and a[0]=='magia' and len(a)>2 and isinstance(a[2],int) and a[2]<4 and E.r8(0x3EF8+2*a[2])&0x80:
        morto=bhp()[a[2]]==0
        for n in (('Fenix Down',) if morto else ('X-Potion','Potion')):
            if inv_index(n) is not None: return ('item',n,a[2])
    return a
S.G['cura_acao']=cura_acao
def dois():
    """caverna da Fenix: o que cada um dos 2 grupos alcanca; volta ao grupo de antes"""
    g=E.r8(0x1A6D)
    for k in (1,2):
        r=gr(k); print('G%d'%k,r[1:3],{a:b for a,b in alc().items() if b},[n for n in npcs() if n[0]>15 and any((n[1]+a,n[2]+b) in regiao() for a,b in ((0,1),(1,0),(-1,0),(0,-1)))],flush=True)
    gr(g)
S.G['dois']=dois
@com_ramos
def buscag(alvo,seg=100,maxn=600,ver=True,evitar=(),prof=30):
    """caverna de 2 grupos: busca em largura por saidas e gatilhos (pisando neles vindo de cada lado, que os saltos dependem da direcao).
    alvo() -> bool testado apos cada acao. So move o grupo atual. Deixa o jogo no alvo"""
    s0=foto_estado(); t0=_time.time(); fl=lambda: E.mem(0x1ED4,8)
    def reg(): return regiao()
    def ch(): r=reg(); return (mapid(),min(r),fl())
    q=deque([(s0,())]); vis={ch()}; n=0
    if alvo(): return 'ok',0,()
    while q and n<maxn and _time.time()-t0<seg:
        s,cam=q.popleft(); volta_estado(s); refresh(); r=reg(); m=mapid(); n+=1
        T={a[:2] for a in triggers() if a[2]!=0x29aeb}; ac=[('s',e[0],e[1]) for e in saidas()]
        for (x,y) in sorted(T):
            for dx,dy,d in ((-1,0,'RIGHT'),(1,0,'LEFT'),(0,1,'UP'),(0,-1,'DOWN')):
                if (x+dx,y+dy) in r and (m,x,y) not in evitar: ac.append(('g',x,y,x+dx,y+dy,d))
        for a in ac:
            volta_estado(s); S.G['evita']=set(T)-{(a[1],a[2])}
            if a[0]=='s': corre_((a[1],a[2]),lim=90); 
            else:
                if corre_((a[3],a[4]),lim=90)!='chegou' or mapid()!=m: continue
                E.run(0,6); E.run(a[5],20)
            S.G['evita']=set(); E.run(0,30)
            for k in range(80):
                if idle() and mode(2)=='campo': break
                if mode(4)=='batalha': bfight(maxf=30000)
                else: E.press('A',3,10)
            if a[0]=='s' and mapid()==m and pos()==(a[1],a[2]): E.run('DOWN',20); E.run(0,40)
            E.run(0,20); refresh(); k=ch()
            if alvo(): return 'ok',n,cam+(a,)
            if k in vis or len(cam)>prof: continue
            vis.add(k); q.append((foto_estado(),cam+(a,)))
            if ver: print(n,cam[-2:]+(a,),mapid(),pos(),flush=True)
        if _time.time()-t0>seg: break
    volta_estado(s0); refresh(); S.G['evita']=set(); return 'nada',n,len(vis)
S.G['buscag']=buscag
def perto(i): 
    q=[(x,y) for n,x,y in npcs() if n==i]; r=regiao()
    return any((q[0][0]+a,q[0][1]+b) in r for a,b in ((0,1),(1,0),(-1,0),(0,-1))) if q else False
S.G['perto']=perto
@com_ramos
def buscag2(alvo,seg=100,maxn=2000,ver=True,g0=None):
    """como buscag, mas tambem troca de grupo (botao Y). Chave = lugar dos 2 grupos (botao pisado ou regiao) + marcas"""
    s0=foto_estado(); t0=_time.time(); fl=lambda: bytes(E.mem(0x1ED4,8))
    def lug():
        p=pos(); T={a[:2] for a in triggers() if a[2] in (0x22705,0x2274d,0x22771,0x22795,0x228c9,0x22945,0x22987,0x229cf,0x2290b,0x22934,0x22aac,0x22af0)}; return (mapid(),p if p in T else min(regiao()))
    def nota(L): L=dict(L); L[E.r8(0x1A6D)]=lug(); return L
    L0=nota({}); o=3-E.r8(0x1A6D); gr(o); L0=nota(L0); volta_estado(s0); refresh()
    key=lambda L:(tuple(sorted(L.items())),fl())     # quem esta com o controle nao importa
    q=deque([(s0,(),L0)]); vis={key(L0)}; n=0
    while q and n<maxn and _time.time()-t0<seg:
        s,cam,L=q.popleft(); n+=1
        for g in (1,2):
            volta_estado(s); refresh()
            if E.r8(0x1A6D)!=g: 
                if not gr(g)[0]: continue
            sg=foto_estado()
            if alvo(): return 'ok',n,cam+(('y',g),)
            r=regiao(); m=mapid(); IN=(0x29aeb,0x22729,0x227b3,0x228d8,0x22954,0x229ab,0x229f7,0x22963,0x228e7,0x2286a); T={a[:2] for a in triggers() if a[2] not in IN}; TT={a[:2] for a in triggers() if a[2]!=0x29aeb}; p=pos()
            ac=[('s',e[0],e[1]) for e in saidas()]
            if p in T:   # sair do botao
                pass
            for (x,y) in sorted(T):
                for dx,dy,d in ((-1,0,'RIGHT'),(1,0,'LEFT'),(0,1,'UP'),(0,-1,'DOWN')):
                    if (x+dx,y+dy) in r and (x,y)!=p: ac.append(('g',x,y,x+dx,y+dy,d))
            for a in ac:
                if _time.time()-t0>seg: break
                volta_estado(sg); refresh(); S.G['evita']=TT-{(a[1],a[2])}-{b[:2] for b in triggers() if b[2] in (0x227b3,0x228d8,0x227a4,0x228e7,0x22963,0x22954)}-({(p[0]+i_,p[1]+j_) for i_,j_ in ((0,1),(1,0),(-1,0),(0,-1))} if p in T else set())
                if a[0]=='s': corre_((a[1],a[2]),lim=90)
                else:
                    if corre_((a[3],a[4]),lim=90)!='chegou' or mapid()!=m: S.G['evita']=set(); continue
                    E.run(0,6); E.run(a[5],20)
                S.G['evita']=set(); E.run(0,30)
                for k in range(80):
                    if idle() and mode(2)=='campo': break
                    if mode(4)=='batalha': bfight(maxf=30000)
                    else: E.press('A',3,10)
                if a[0]=='s' and mapid()==m and pos()==(a[1],a[2]): E.run('DOWN',20); E.run(0,40)
                E.run(0,20+(60 if mapid()!=m else 0)); refresh(); L2=nota(L); k=key(L2)
                if alvo(): return 'ok',n,cam+((g,)+a,)
                if k in vis: continue
                vis.add(k); q.append((foto_estado(),cam+((g,)+a,),L2))
                if ver: print(n,len(q),(g,)+a,mapid(),pos(),L2,flush=True)
    volta_estado(s0); refresh(); S.G['evita']=set(); return 'nada',n,len(vis),len(q)
S.G['buscag2']=buscag2
def ga(x,y,sx=None,sy=None,d=None,livre=()):
    """caverna da Fenix: pisa no gatilho (x,y) (vindo de (sx,sy) na direcao d) ou, sem d, usa a saida (x,y), sem pisar nos outros gatilhos"""
    m=mapid(); p=pos(); TT={a[:2] for a in triggers() if a[2]!=0x29aeb}
    S.G['evita']=TT-{(x,y)}-set(livre)-({(p[0]+i,p[1]+j) for i,j in ((0,1),(1,0),(-1,0),(0,-1))} if p in TT else set())
    if d is None: r=corre_((x,y),lim=150)
    else: r=corre_((sx,sy),lim=150); E.run(0,6); E.run(d,20) if r=='chegou' else None
    S.G['evita']=set(); E.run(0,50)
    if not idle(): segue(9000)
    if d is None and mapid()==m and pos()==(x,y): E.run('DOWN',20); E.run(0,40); 
    if mapid()!=m: E.run(0,60)
    refresh(); return r,mapid(),pos()
S.G['ga']=ga
_ga0=ga
def ga(x,y,sx=None,sy=None,d=None,livre=None):
    """como antes, com as bordas de botao e os espinhos sempre liberados"""
    B=(0x227b3,0x228d8,0x227a4,0x228e7,0x22963,0x22954,0x229ab,0x229f7,0x22729,0x2286a)
    return _ga0(x,y,sx,sy,d,tuple(a[:2] for a in triggers() if a[2] in B)+tuple(livre or ()))
def g2(x,y,dd=None):
    """pisa no gatilho (x,y) vindo do lado que der (ou so na direcao dd); insiste se uma luta cortar"""
    for d,a,b in (('RIGHT',-1,0),('LEFT',1,0),('UP',0,1),('DOWN',0,-1)):
        if (dd is None or d==dd) and (x+a,y+b) in regiao():
            for k in range(3):
                r=ga(x,y,x+a,y+b,d)
                if pos()!=(x+a,y+b): break
            if r[0]=='chegou': return d,r
    return 'fora de alcance'
S.G.update(ga=ga,g2=g2)
def cacaqui(alvos,seg=100,cura=.6,plano=None):
    """caca na sala atual, andando entre os dois pontos mais distantes que o grupo alcanca (sem pisar em gatilho nem saida)"""
    if not set(alvos)-vencidos(): return 'ja vencidos'
    ev={a[:2] for a in triggers()}|{(e[0]+(i if e[3] in('p','h') else 0),e[1]+(0 if e[3] in('p','h') else i)) for e in exits() for i in range(e[2])}
    a=pos(); r={p for p in regiao() if p not in ev}; d={a:0}; q=deque([a]) 
    while q:
        x,y=q.popleft()
        for i,j in ((0,1),(1,0),(-1,0),(0,-1)):
            n=(x+i,y+j)
            if n in r and n not in d and d[x,y]<14: d[n]=d[x,y]+1; q.append(n)
    lo={p for p in d if not any((p[0]+i,p[1]+j) in ev for i in (-2,-1,0,1,2) for j in (-2,-1,0,1,2))}; d={p:v for p,v in d.items() if p in lo} or d
    b=max(d,key=d.get); a=min(d,key=d.get); a=next((p for p in d if d[p]==3),a); print('  caca',mapid(),a,b,alvos,flush=True)
    c=cacada(set(alvos),b,a,seg=seg,cura=cura,plano=plano); refresh(); return c
S.G['cacaqui']=cacaqui

# ---- 27/12: todos os itens
def lojinha(porta_xy,npc,lista):
    """da rua: entra pela porta, fala com o balconista npc, compra [(item,qtd)] e volta a rua pela saida mais perto"""
    m0=mapid(); entra(*porta_xy); E.run(0,40)
    if mapid()==m0: return 'nao entrou',pos()
    return lojinha2(npc,lista),volta_rua(m0)
def lojinha2(npc,lista):
    for k in range(4):
        r=fala(npc)
        if mode()=='menu': break
        if not idle(): segue(3000)
    if mode()!='menu': return 'sem menu',r,pos()
    E.run(0,30); o=[a for a,b in loja(E.r8(0x201))]; r=compra([(a,b) for a,b in lista if a in o]); fecha(); return r
def volta_rua(m0):
    for k in range(6):
        if mapid()==m0 or mapid() in (0,1): break
        s=[e for e in saidas() if e[2] in (m0,511)] or saidas()
        if not s: return 'preso',mapid(),pos()
        e=min(s,key=lambda e:e[5]); entra(e[0],e[1])
    E.run(0,60); refresh(); return mapid(),pos()
S.G.update(lojinha=lojinha,lojinha2=lojinha2,volta_rua=volta_rua)
def cidade(x,y):
    """de onde estiver (cidade, mapa-mundi ou aeronave) ate a cidade (x,y) do mapa-mundi, de aeronave"""
    if mapid()>1 and mapid() not in (11,12):
        r=sai_mundo(); print('  sai',r)
        if r is not True: return 'nao sai',mapid(),pos()
    if mapid() in (11,12): decola()
    elif not no_ar(): embarca()
    r=viaja(x,y); E.run(0,60); refresh(); return r
S.G['cidade']=cidade
def volta_rua(m0):
    """sai da loja pela saida (ou, sem saida, pelo gatilho de porta) mais perto"""
    ml=mapid()     # a rua pode ter outro numero (Thamasa 344 -> 343): basta sair da sala da loja
    for k in range(6):
        if mapid() in (m0,0,1) or mapid()!=ml: break
        s=[e for e in saidas() if e[2] in (m0,511)] or saidas()
        if s: e=min(s,key=lambda e:e[5]); entra(e[0],e[1])
        else:
            t=regiao(); p=pos(); g=[a[:2] for a in triggers() if a[:2] in t]
            if not g: return 'preso',mapid(),pos()
            corre_(min(g,key=lambda a:abs(a[0]-p[0])+abs(a[1]-p[1]))); E.run(0,40); segue(4000)
    E.run(0,60); refresh(); return mapid(),pos()
S.G['volta_rua']=volta_rua
def leilao(vezes=1,seg=100):
    """casa de leiloes de Jidoor (mapa 200): fala com o NPC 27 e cobre todo lance; para com ZoneSeek (18) e Golem (22)"""
    t0=_time.time(); r=[]
    tem=lambda e: E.r8(0x1A69+e//8)>>(e%8)&1
    for v in range(vezes):
        if (tem(18) and tem(22)) or _time.time()-t0>seg: break
        i0=inv(); g0=gil(); S.G['pare']=1
        try:
            fala(27)
            for k in range(20):
                q=q_(cena,20000)
                if 'escolha' not in q: break
                E.run(0,30)
                for j in range(12):
                    if E.r8(0x56E)==0: break
                    E.press('DOWN',3,12)
                E.press('A',4,60)
        finally: S.G['pare']=0
        i1=inv(); r.append((g0-gil(),[ITEMS[k] for k in i1 if i1[k]!=i0.get(k,0)],tem(18),tem(22),E.frames)); print(r[-1],q,flush=True)
        if q!='livre': return q
    return tem(18),tem(22),gil()
S.G['leilao']=leilao
def leiloes(seg=100):
    """da rua de Jidoor (198): entra, cobre um lote, sai e repete ate ter ZoneSeek e Golem"""
    t0=_time.time(); tem=lambda e: E.r8(0x1A69+e//8)>>(e%8)&1
    while _time.time()-t0<seg and not (tem(18) and tem(22)):
        if mapid()!=200: q_(entra,26,27)
        if mapid()!=200: return 'nao entrou',mapid(),pos()
        q_(leilao,1); print(tem(18),tem(22),gil(),E.frames,flush=True); q_(volta_rua,198)
    return tem(18),tem(22),gil()
S.G['leiloes']=leiloes
VEST=_os.environ['MAGITEK']+'/ff6/itens/vestidos.json'   # {'i<id>' ou 'e<id>': [nome do personagem, quadro]}
def vestidos():
    try: d=json.load(open(VEST))
    except Exception: d={}
    return {k:v for k,v in d.items() if v[1]<=E.frames}
def anota_vestidos():
    """registra o que esta no corpo agora (todos os 14) e devolve o que e novo"""
    d=vestidos(); n=[]
    for c in range(14):
        if not E.r16(0x1EDE)>>c&1: continue
        for k in range(6):
            i=E.r8(0x161F+37*c+k)
            if i!=255 and 'i%d'%i not in d: d['i%d'%i]=[NM[c],E.frames]; n.append(ITEMS[i])
        e=E.r8(0x161E+37*c)
        if e<27 and 'e%d'%e not in d: d['e%d'%e]=[NM[c],E.frames]; n.append(ESPERS[e])
    json.dump(d,open(VEST,'w')); return n
def tipo_(i): return R[0x185000+30*i]&7
def quem_pode(i): q=R[0x185001+30*i]|R[0x185002+30*i]<<8; return [c for c in range(14) if q>>c&1]
def a_vestir():
    d=vestidos(); return [i for i in inv() if i<231 and 1<=tipo_(i)<=5 and quem_pode(i) and 'i%d'%i not in d]
def slots_(c): return [ITEMS[E.r8(0x161F+37*c+k)] if E.r8(0x161F+37*c+k)!=255 else '-' for k in range(6)]
def leva(nome=None,mostra=True):
    """uma leva: distribui no grupo atual o que ainda nao foi vestido (reliquias primeiro) e um esper novo para cada um; salva um ponto 'nome'"""
    refresh(); anota_vestidos(); A=a_vestir(); A.sort(key=lambda i:len(quem_pode(i))); us={}; pl={}
    for i in A:
        t=tipo_(i); cap={1:1,2:1,3:1,4:1,5:2}[t]
        for c in sorted((c for c in ORDER if c in quem_pode(i)),key=lambda c:sum(us.get((c,x),0) for x in (1,2,3,4,5))):
            if us.get((c,t),0)<cap and not(c==13 and t!=5) and not(c==1 and t in (3,5) and slots_(1)[1]=='Cursed Shld'): us[c,t]=us.get((c,t),0)+1; pl.setdefault(c,[]).append(i); break
    d=vestidos(); us_={E.r8(0x161E+37*k) for k in range(12)}
    ES=[e for e in range(27) if E.r8(0x1A69+e//8)>>(e%8)&1 and 'e%d'%e not in d and e not in us_]
    for c in ORDER:
        if c<12 and ES: q_(esper,c,ES.pop(0))
        L=pl.get(c,[]); s=0
        for i in [i for i in L if tipo_(i)==5]: q_(reliquia,c,s,ITEMS[i]); s+=1
        for i in [i for i in L if tipo_(i)!=5]: q_(equipa,c,{1:0,3:1,4:2,2:3}[tipo_(i)],ITEMS[i])
        if mostra and (L or c<12): print('   ',NM[c],slots_(c),ESPERS[E.r8(0x161E+37*c)] if E.r8(0x161E+37*c)<27 else '-',' faltou' if any(ITEMS[i] not in slots_(c) for i in L) else '',[ITEMS[i] for i in L if ITEMS[i] not in slots_(c)],flush=True)
    n=anota_vestidos()
    if n and nome: salva(nome)
    return n
def levas(pref,seg=100):
    """levas ate este grupo nao ter mais nada a vestir nem esper a rodar"""
    t0=_time.time(); k=1
    while _time.time()-t0<seg:
        while _os.path.exists(RUN+'/pontos/%s%d.zip'%(pref,k)): k+=1
        n=leva('%s%d'%(pref,k)); print(k,len(n),n,E.frames,flush=True)
        if not n: return 'nada novo',[ITEMS[i] for i in a_vestir()]
    return 'continua',[ITEMS[i] for i in a_vestir()]
S.G.update(VEST=VEST,vestidos=vestidos,anota_vestidos=anota_vestidos,tipo_=tipo_,quem_pode=quem_pode,a_vestir=a_vestir,slots_=slots_,leva=leva,levas=levas)
def novo_grupo(ids):
    """da aeronave voando (ou a pe no mapa-mundi): entra, troca o grupo na sala e volta ao conves; espera a sala carregar"""
    if mapid() in (0,1):
        E.press('X',4,200); segue(3000)
        if mapid()!=11: return 'nao estou na aeronave',mapid(),mode()
    if mapid()==11: corre_((24,8))
    for k in range(30):
        E.run(0,20)
        if mapid()==12 and pos()!=(24,8) and idle(): break
    r=troca(ids); return r,mapid(),pos()
S.G['novo_grupo']=novo_grupo
ROUPA={1:('Unicorn',None,'Cursed Shld',('Ribbon','Sneak Ring')),6:('Starlet',None,None,('Gem Box','Gold Hairpin')),0:('Bahamut',None,None,('Gold Hairpin','Earrings')),
  5:('Phoenix',None,None,('Earrings','Earrings')),2:('Crusader',None,None,('Ribbon','Earrings')),4:('Alexandr',None,None,('Earrings','Earrings')),7:('Shiva',None,None,('Earrings','Earrings')),
  8:('Phantom',None,None,('Earrings','Earrings')),10:('Carbunkl',None,None,('Moogle Charm','Earrings')),3:(None,None,None,('Earrings','Earrings')),9:(None,None,None,('Ribbon','Earrings')),11:(None,None,None,('Earrings','Ribbon'))}
def forma(ids,roupas=None):
    """troca o grupo na aeronave, tira o equipamento dos outros e veste os quatro para lutar (Locke sempre com o Cursed Shld)"""
    r=q_(novo_grupo,ids)
    if sorted(ORDER)!=sorted(ids): return 'nao trocou',r,ORDER
    print('despe',q_(despe))
    for c in [c for c in (1,)+tuple(ids) if c in ids]:
        if c in (12,13): continue
        if c==1 and slots_(1)[1]=='Cursed Shld' or True: veste(c,*(roupas or {}).get(c,ROUPA.get(c,())))
    return list(ORDER),mapid(),pos()
S.G.update(ROUPA=ROUPA,forma=forma)
# ---- roubos com o Locke
def mon_em(m):
    """id do monstro na casa m (0-5) se estiver vivo e presente"""
    return E.r16(0x2001+2*m) if 0<mhp()[m]<65535 and E.r8(0x2F2F)>>m&1 else None
def rouba_de(i):
    """(raro, comum) que o monstro i carrega"""
    return R[0xF3000+4*i],R[0xF3001+4*i]
def qtd_b(it): return sum(E.r8(0x2689+5*j) for j in range(256) if E.r8(0x2686+5*j)==it)+sum(1 for k in range(4) if E.r8(0x32F4+2*k)==it)
QUERO=set()   # ids dos itens que se quer roubar
def alvo_roubo():
    """(casa, item) do proximo roubo que interessa na luta atual"""
    for m in range(6):
        i=mon_em(m)
        if i is None or i>=384 or E.r8(0x3308+8+2*m)==255 and E.r8(0x3309+8+2*m)==255: continue
        for it in rouba_de(i):
            if it!=255 and it in QUERO: return m,it
def b_rouba(s,m):
    if not sel(s,1): return False
    E.press('A',4,20)
    for k in range(24):
        if k and E.r8(0x7B7E)==1<<m and not E.r8(0x7B7D):     # a mascara so vale depois do 1o toque (antes e a do turno anterior)
            E.run(0,6)
            if E.r8(0x7B7E)==1<<m: E.press('A',4,10); return True
        E.press(('DOWN','LEFT','UP','DOWN','RIGHT','LEFT')[k%6],4,12)
    volta_menu(); return False
RLOG=[]
def rouba_ate(s,m,it,lim=80,passo=7,espera=1500):
    """a partir deste menu do Locke, tenta o roubo com esperas diferentes ate sair o item 'it'; as tentativas falhas sao desfeitas"""
    s0=foto_estado(); q0=qtd_b(it)
    for k in range(lim):
        if k: volta_estado(s0); E.run(0,passo*k)
        if not inbattle() or (E.r8(0x62CA)&3)!=s: continue
        if not b_rouba(s,m): continue
        f0=E.frames
        while E.frames-f0<espera and E.r8(0xB5)==5: E.run(0,2)
        while E.frames-f0<espera and E.r8(0xB5)!=5 and E.pcbank() in (0xC1,0xC2,0): E.run(0,2)     # $B5 = 5 quando o roubo acontece
        E.run(0,4)
        if qtd_b(it)>q0: print('      ROUBOU',ITEMS[it],'de',MONS[E.r16(0x2001+2*m)],'tentativa',k+1,E.frames,flush=True); QUERO.discard(it); return True
    volta_estado(s0); return False
_faz6=faz
def faz(c,s,a):
    if a[0]=='rouba':
        if rouba_ate(s,a[1],a[2]): return True
        S.G['desiste']=S.G.get('desiste',set())|{(E.r16(0x2001+2*a[1]),a[2])}; return _faz6(c,s,('defende',))
    return _faz6(c,s,a)
def pl_rouba(c,s):
    """enquanto houver o que roubar: Locke rouba, os outros curam ou defendem; depois luta normal"""
    t=alvo_roubo()
    if not t or 1 not in ORDER or hp_b(1)==0 or (E.r16(0x2001+2*t[0]),t[1]) in S.G.get('desiste',set()): return pl_torre(c,s)
    if c==1: return ('rouba',)+t
    return cura_acao(c,s,.45) or ('defende',)
def hp_b(c): return bhp()[ORDER.index(c)] if c in ORDER else 0
S.G.update(mon_em=mon_em,rouba_de=rouba_de,qtd_b=qtd_b,QUERO=QUERO,alvo_roubo=alvo_roubo,b_rouba=b_rouba,rouba_ate=rouba_ate,faz=faz,pl_rouba=pl_rouba,hp_b=hp_b)
def quero(*nomes): QUERO.clear(); QUERO.update(ITEMS.index(n) for n in nomes if n); S.G['desiste']=set(); return len(QUERO)
S.G['quero']=quero
def ladrao(nomes,a=None,b=None,seg=100,cura=.6,parar=None):
    """anda entre a e b (sala ou mapa-mundi) roubando os itens 'nomes' ate acabar; sem a/b usa dois pontos da sala longe de gatilhos e saidas"""
    t0=_time.time(); quero(*nomes); m=mapid(); pl=S.G.get('plano'); pc=S.G.get('pos_luta',0); ev0=S.G.get('evita',set()); S.G['plano']=pl_rouba; S.G['pos_luta']=cura; k=0
    ev=set() if m in (0,1) else {x[:2] for x in triggers()}|{(e[0]+(i if e[3] in('p','h') else 0),e[1]+(0 if e[3] in('p','h') else i)) for e in exits() for i in range(e[2])}
    if a is None:
        p0=pos(); r={p for p in regiao() if p not in ev}; d={p0:0}; q=deque([p0])
        while q:
            x,y=q.popleft()
            for i,j in ((0,1),(1,0),(-1,0),(0,-1)):
                n=(x+i,y+j)
                if n in r and n not in d and d[x,y]<9: d[n]=d[x,y]+1; q.append(n)
        lo={p:v for p,v in d.items() if not any((p[0]+i,p[1]+j) in ev for i in (-1,0,1) for j in (-1,0,1))} or d
        b=max(lo,key=lo.get); a=min(lo,key=lo.get)
    S.G['evita']=ev
    try:
        while QUERO and _time.time()-t0<seg and not (parar and parar()):
            if m in (0,1):
                if not ate_luta(a,b): return 'sem luta',wpos()
                S.G['bfight'](maxf=60000); E.run(0,60); refresh()
                if any(hp(c)[0]<cura*hp(c)[1] for c in ORDER): cuida(.8)
            else:
                corre_(a); corre_(b)
                if mode()!='campo' or not idle(): segue(9000)
            if mapid()!=m: return 'saiu',mapid()
            refresh()
            if any(mp(c)<.25*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER if c<12):
                if m in (0,1): descansa()
                else: pm(.6,.3)
            k+=1
    finally: S.G['plano']=pl; S.G['pos_luta']=pc; S.G['evita']=ev0
    return k,'falta',[ITEMS[i] for i in QUERO],[(hp(c)[0],mp(c)) for c in ORDER],E.frames
S.G['ladrao']=ladrao
def queda_ate(it,n0,maxt=40):
    """na luta atual: vence e, se o item 'it' nao cair, volta ao comeco dela e tenta com outra espera"""
    s=foto_estado()
    for k in range(maxt):
        if k: volta_estado(s); refresh(); PEND.clear(); E.run(0,5+9*k)
        with _cl.redirect_stdout(_io.StringIO()): luta(S.G.get('plano_q') or pl_torre,maxf=30000)
        for w in range(30):
            if mode()!='batalha': break
            E.press('A',3,20)
        if mapid()==5 or mode()=='batalha' or not any(hp(c)[0] for c in ORDER): continue
        if inv().get(it,0)>n0: print('      CAIU',ITEMS[it],'tentativa',k+1,E.frames,flush=True); return True
    return False
def queda(nome,monstro,a=None,b=None,seg=100,cura=.6):
    """procura lutas com 'monstro' e insiste ate o item cair; as outras lutas sao vencidas normalmente"""
    it=ITEMS.index(nome); n0=inv().get(it,0); t0=_time.time(); bf0=S.G['bfight']
    def bf(*x,**y):
        if monstro in mons() and inv().get(it,0)<=n0:
            r=queda_ate(it,n0); 
            if r: E.run(0,60); refresh(); return mode()
        return bf0(*x,**y)
    S.G['bfight']=bf
    try: return ladrao([nome],a,b,seg,cura,parar=lambda: inv().get(it,0)>n0),'tem',inv().get(it,0)
    finally: S.G['bfight']=bf0
def maldicao(): return E.r8(0x1DD5)
S.G.update(queda_ate=queda_ate,queda=queda,maldicao=maldicao)
def formas_com(itens):
    """formacoes (0-511) em que algum monstro carrega (para roubo) um dos itens"""
    q={ITEMS.index(n) for n in itens}; o=set()
    for f in range(512):
        d=R[0xF6200+15*f:0xF6200+15*f+15]
        for s in range(6):
            if d[1]>>s&1 and set(rouba_de(d[2+s]|((d[14]>>s&1)<<8)))&q: o.add(f)
    return o
def veldt(nomes,a,b,seg=100,cura=.6,maxl=None):
    """Veldt: luta em sequencia; quando cai num grupo de 8 formacoes que tem o que se quer, refaz o comeco da luta ate vir a formacao certa"""
    quero(*nomes); t0=_time.time(); k=0; pl=S.G.get('plano'); S.G['plano']=pl_rouba; V={f for f in range(512) if E.r8(0x1DDD+f//8)>>(f&7)&1}; hist=[]
    try:
        while (QUERO or maxl) and _time.time()-t0<seg and (maxl is None or k<maxl):
            F=(formas_com([ITEMS[i] for i in QUERO])&V) if QUERO else set(); G={f//8 for f in F}
            s=foto_estado()
            for t in range(1):     # a formacao depende do numero de lutas, nao da espera: insistir nao adianta
                if t: volta_estado(s); refresh(); E.run(0,3+5*t)
                if not ate_luta(a,b): return 'sem luta',wpos()
                f=E.r16(0x11E0)
                if f//8 not in G or f in F: break
            hist.append((f,t)); S.G['bfight'](maxf=60000); E.run(0,60); refresh(); k+=1
            if mapid() not in (0,1): return 'saiu',mapid()
            if any(hp(c)[0]<cura*hp(c)[1] for c in ORDER): cuida(.8)
            if any(mp(c)<.25*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER if c<12):
                for c in ORDER:
                    if hp(c)[0]==0: usa('Fenix Down',c)
                descansa()
    finally: S.G['plano']=pl
    return k,'falta',[ITEMS[i] for i in QUERO],hist,'maldicao',maldicao(),E.frames
S.G.update(formas_com=formas_com,veldt=veldt)
def ladrao_mundo(nomes,sx,sy,t,seg=200):
    """voa ao setor (sx,sy), pousa no terreno do tipo t (0-3 da tabela de grupos) e rouba 'nomes'"""
    if mapid() in (11,12): decola()
    elif not no_ar(): embarca()
    for cl in CLASSE[t]:
        z=alvo_mundo(sx,sy,cl)
        if z: break
    else: return 'sem terreno'
    a,b,p=z; r=pousa(*p); E.run(0,60); refresh(); print('  pouso',p,r[0],wpos(),'entre',a,b,flush=True)
    if wpos()!=a: mundo(*a)
    return ladrao(nomes,a,b,seg=seg)
S.G['ladrao_mundo']=ladrao_mundo
def aposta(nome,quem,tent=25,maxf=30000,seg=200):
    """Coliseu (mapa 413): aposta 'nome' com o lutador 'quem' (id); derrota e desfeita ate a tela de escolher o lutador e repetida com outra espera"""
    i=ITEMS.index(nome); r=R[0x1FB600+4*i:0x1FB604+4*i]; pre=r[2]; t0=_time.time()
    if islot(nome) is None: return 'sem '+nome
    if any(hp(c)[0]<.8*hp(c)[1] for c in ORDER): q_(cuida,.9)
    n0=inv().get(pre,0); S.G['pare']=1; q_(fala,25)
    if not E.r8(0x56F): S.G['pare']=0; return 'sem conversa',pos()
    esc(0); q_(cena,3000); S.G['pare']=0
    if mode()!='menu': return 'sem menu'
    cur(islot(nome)); E.press('A',4,90); 
    for k in range(6):
        if E.r8(0x4B)==ORDER.index(quem): break
        E.press('RIGHT',3,12)
    s=foto_estado(); H=[]
    for k in range(tent):
        if _time.time()-t0>seg: break
        if k: volta_estado(s); E.run(0,3+7*k)
        E.press('A',4,60); f0=E.frames; viu=False
        while E.frames-f0<maxf:
            E.run(0,30); m=mode(4)
            if viu and bhp()[0]==0 and m=='batalha':     # caiu: nao precisa ver o resto
                E.run(0,40)
                if bhp()[0]==0: break
            if m=='batalha': viu=True
            elif viu and m=='campo' and idle(): break
            elif viu and m!='batalha': E.press('A',3,10)
            if viu and m=='batalha' and (not any(0<h<65535 for h in mhp()) or bhp()[0]==0): E.press('A',3,10)
        H.append((mhp()[0],bhp()[0],E.frames-f0)); E.run(0,60); refresh()
        if inv().get(pre,0)>n0: 
            if not idle() or mode()!='campo': segue(3000)
            print('   GANHOU',ITEMS[pre],'com',nome,'contra',MONS[r[0]],'tentativa',k+1,E.frames,flush=True); return True
    print('   perdeu; PV do monstro, meu, quadros:',H[:12]); volta_estado(s)
    for k in range(3): E.press('B',4,60)
    segue(3000); return False
def esc(n):
    """responde a escolha aberta com a opcao n"""
    E.run(0,30)
    for k in range(12):
        if E.r8(0x56E)==n: break
        E.press('DOWN',3,12)
    E.press('A',4,60)
S.G.update(aposta=aposta,esc=esc)
def quebra_maldicao(a,b,seg=400):
    """lutas curtas entre a e b ate o Cursed Shld do Locke virar Paladin Shld"""
    t0=_time.time(); pl=S.G.get('plano'); S.G['plano']=lambda c,s: cura_acao(c,s,.35) or ('ataque',); k=0
    try:
        while E.r8(0x161F+37+1)==102 and _time.time()-t0<seg:
            if not ate_luta(a,b): return 'sem luta'
            q_(S.G['bfight'],False,60000); E.run(0,30); refresh(); k+=1
            if any(hp(c)[0]<.5*hp(c)[1] for c in ORDER): cuida(.8)
    finally: S.G['plano']=pl
    return k,maldicao(),slots_(1),E.frames
S.G['quebra_maldicao']=quebra_maldicao
def chefe_queda(nome,d,passos=5,maxt=40):
    """anda na direcao d ate a luta do chefe e repete a luta ate cair o item 'nome'"""
    it=ITEMS.index(nome); n0=inv().get(it,0); S.G['plano_q']=pl_chefao; bf0=S.G['bfight']; r=[None]
    def bf(*x,**y):
        print('  chefe',mons(),mhp(),flush=True); r[0]=queda_ate(it,n0,maxt); E.run(0,60); refresh(); return mode()
    S.G['bfight']=bf
    try:
        for k in range(passos):
            anda(d)
            if not idle() or mode()!='campo': break
        if mode()!='batalha': cena(12000)
        if mode()=='batalha': bf()
    finally: S.G['bfight']=bf0; S.G['plano_q']=None
    segue(9000); refresh(); return r[0],inv().get(it,0),mapid(),pos(),[(hp(c)[0],mp(c)) for c in ORDER]
S.G['chefe_queda']=chefe_queda
def troca_mao(s,j,mao=0):
    """menu Item em batalha: poe o item da posicao j do saco na mao (0 direita, 1 esquerda) de quem esta na casa s; fecha o menu no fim"""
    if not sel(s,3): return 'sem menu'
    p=lambda: E.r8(0x8947+s)+E.r8(0x894F+s)
    E.press('A',4,34)
    for k in range(300):
        if p()==0: break
        E.press('UP',3,7)
    E.press('UP',4,40)
    if mao: E.press('RIGHT',4,16)
    E.press('A',4,30); E.press('DOWN',4,40)
    for k in range(400):
        if p()==j:
            E.run(0,8)
            if p()==j: break
            continue
        E.press('DOWN' if p()<j else 'UP',3,7)
    E.press('A',4,40)
    for k in range(4): E.press('B',4,30)
    return p()
S.G['troca_mao']=troca_mao
def decola_bj(op=1):
    """Blackjack (mapa 6): no leme, responde 'op' (1 = levantar voo quando ha tres opcoes, 0 quando ha duas)"""
    for k in range(4):
        corre_((14,6)); E.press('LEFT',4,16); E.press('A',5,60); segue(3000,[op]); E.run(0,160)
        if mode()=='mundo': return av()
    return 'nao subiu',mode(),pos()
def compra_pos(x,y,lista):
    """na loja: acha o balconista que fica em (x,y) (ou o mais perto) e compra"""
    n=min((n for n in npcs() if n[0]>15),key=lambda n:abs(n[1]-x)+abs(n[2]-y)); return lojinha2(n[0],lista)
S.G.update(decola_bj=decola_bj,compra_pos=compra_pos)
def item_monstro(s,nome):
    """em batalha: usa um item num inimigo (alvo passa dos aliados para a esquerda)"""
    j=inv_index(nome)
    if j is None or not sel(s,3): return False
    p=lambda: E.r8(0x8947+s)+E.r8(0x894F+s); E.press('A',4,34)
    for k in range(400):
        if p()==j:
            E.run(0,8)
            if p()==j: break
            continue
        E.press('DOWN' if p()<j else 'UP',3,7)
    E.press('A',4,16); E.press('A',4,24)
    for k in range(6):
        if E.r8(0x7B7E): break
        E.press('LEFT',4,14)
    ve('alvo'); r=E.r8(0x7B7D),E.r8(0x7B7E); E.press('A',4,20); return r
S.G['item_monstro']=item_monstro
def pl_intangir(c,s):
    """Intangir so revida (Meteo) depois de apanhar: Dispel, Regen em todos, e so o Sabin bate (Suplex ignora defesa, ~1500), com todos de vida cheia; no resto do tempo espera o Regen"""
    if 'Intangir' not in mons(): return pl_torre(c,s)
    b=bhp(); mx=[E.r16(0x3C1C+2*i) for i in range(4)]; st3=[E.r8(0x3EF8+2*i) for i in range(4)]
    for i in range(4):
        if b[i]==0 and ORDER[i]!=255:
            if c==0 and bpm(s)>=30: return ('magia','Life',i)
            return ('item','Revivify' if False else 'Fenix Down',i)
    if c==1:
        if E.r8(0x3EE4+8)&0x10: return ('magia','Dispel')
        for i in range(4):
            if not st3[i]&2 and bpm(s)>=10: return ('magia','Regen',i)
        return ('defende',)
    if c==5 and not E.r8(0x3EE4+8)&0x10 and all(b[i]>=.97*mx[i] and st3[i]&2 for i in range(4)): return ('blitz','Suplex')
    baixo=[i for i in range(4) if b[i]<.45*mx[i]]
    if baixo and inv_index('Potion') is not None: return ('item','Potion',min(baixo,key=lambda i:b[i]/mx[i]))
    return ('defende',)
S.G['pl_intangir']=pl_intangir
def pl_intstop(c,s):
    """Intangir: Terra o mantem parado com Stop (invisivel, a magia nunca erra); parado ele nao revida. So se bate com ele parado"""
    if 'Intangir' not in mons(): return pl_u(c,s)
    b=bhp(); mx=[E.r16(0x3C1C+2*i) for i in range(4)]; par=E.r8(0x3EF8+8)&0x10; t=E.r8(0x3AF1+8)
    LGI.append((E.frames,NM[c],mhp()[0],b,hex(E.r8(0x3EF8+8)),t))
    if c==0:
        if (not par or t<7) and bpm(s)>=10: return ('magia','Stop')
        if bpm(s)<40 and inv_index('Tincture') is not None: return ('item','Tincture',s)
    for i in range(4):
        if b[i]==0 and ORDER[i]!=255: return ('item','Fenix Down',i)
    m=min(range(4),key=lambda i:b[i]/max(1,mx[i]))
    if b[m]<.5*mx[m]: return ('item','Potion',m)
    if par and t>=4 and c!=0: return ('blitz','Suplex') if c==5 else ('ataque',)
    return ('defende',)
S.G['pl_intstop']=pl_intstop; S.G['LGI']=[]
def chance(m,n):
    """chance de cada luta sorteada no mapa m trazer o inimigo n"""
    return round(sum(p for f,p in _grupo(R[0xF5600+m]) if n in _form(f)),2)
def caca_aqui(alvos,seg=100,plano=None,**k):
    """vai e volta entre duas casas livres perto de onde esta ate vencer os alvos"""
    from collections import deque
    ev={a[:2] for a in triggers()}|{e[:2] for e in exits()}; t=regiao()-ev; p=pos(); z=sorted(t,key=lambda q:abs(q[0]-p[0])+abs(q[1]-p[1]))
    best=None
    for a in z[:60]:
        for dx,dy in ((6,0),(0,6),(4,0),(0,4),(2,0),(0,2)):
            if all((a[0]+(i if dx else 0),a[1]+(i if dy else 0)) in t for i in range(max(dx,dy)+1)): best=(a,(a[0]+dx,a[1]+dy)); break
        if best: break
    if not best: return 'sem reta',len(t)
    return best,cacada(alvos,*best,seg=seg,plano=plano,**k)
S.G.update(chance=chance,caca_aqui=caca_aqui)
def usa(nome,quem,vezes=1):
    """no menu do campo, usa um item em alguem (a posicao vem de $1850, que pode ter buracos quando alguem saiu do grupo)"""
    j=islot(nome)
    if j is None: return 'sem '+nome
    abre_menu(0); cur(j); E.press('A',4,20); E.press('A',4,40); cur(E.r8(0x1850+quem)>>3&3)
    for k in range(vezes): E.press('A',4,60)
    fecha(); return hp(quem)
S.G['usa']=usa
# ---- quarta parte: variacoes curtas a partir de um ponto-base no meio da luta
VARDIR=_os.environ['MAGITEK']+'/ff6/variacoes/'
def slug(t): return ''.join(ch.lower() if ch.isalnum() else '_' for ch in t).strip('_')
def var_menu(c,maxf=3000):
    """espera a vez do personagem c (os outros defendem). Devolve a casa dele ou None"""
    f0=E.frames
    while E.frames-f0<maxf:
        if mode(4)!='batalha' and mode(6)!='batalha' and mode()!='batalha': return None
        if menu_slot() is None: E.run(0,6); continue
        s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s)
        if d==c: return s
        faz(d,s,('defende',)); E.run(0,16)
    return None
def var_corre(maxf=900,quer=None):
    """deixa a acao acontecer; devolve os numeros de golpe vistos em $3410 (muda a cada golpe executado)"""
    v=[]; f0=E.frames
    while E.frames-f0<maxf:
        E.run(0,4); x=E.r8(0x3410)
        if x!=255 and (not v or v[-1]!=x): v.append(x)
        if quer is not None and x==quer: E.run(0,300); return v
    return v
def var(nome,base,c,acao,quer=None,maxf=900,nota=''):
    """grava uma variacao: base (em luta) -> menu de c -> acao -> efeito. Registra em ff6/variacoes/feitas.tsv"""
    p='var_'+slug(nome)
    if _os.path.exists(RUN+'/pontos/%s.zip'%p): return 'ja existe'
    S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
    s=var_menu(c)
    if s is None: return 'sem menu'
    a0=(mhp()[:4],bhp(),bpm(s)); r=acao(c,s) if callable(acao) else faz(c,s,acao)
    if r is False: return 'nao fez'
    v=var_corre(maxf,quer); a1=(mhp()[:4],bhp(),bpm(s))
    if quer is not None and quer not in v: return 'nao saiu',v,a0,a1
    salva(p); g='ff6-var-%s.zip'%p[4:]; pacote(_os.environ['MAGITEK']+'/ff6/gravacoes/variacoes/'+g,base)
    open(VARDIR+'feitas.tsv','a').write('%s\t%s\t%s\t%s\t%s\n'%(nome,base,p,g,nota or 'golpes %s'%v)); return 'ok',v,a0,a1
S.G.update(VARDIR=VARDIR,slug=slug,var_menu=var_menu,var_corre=var_corre,var=var)
def var_esper(n,c=0,base='var_c1'):
    """grava a invocacao do esper n: equipa no mapa-mundi (var_c1), acha luta e invoca"""
    nome='Esper '+ESPERS[n]; p='var_'+slug(nome)
    if _os.path.exists(RUN+'/pontos/%s.zip'%p): return 'ja existe'
    S.abre(base); refresh(); PEND.clear()
    for d in ORDER:
        if d!=c and E.r8(0x161E+37*d)==n:       # outro ja esta com ele: troca pelo de c
            c=d
    if E.r8(0x161E+37*c)!=n and esper(c,n) is not True: return 'nao equipou'
    z=((134,33),(135,33)); E.run(0,30)
    if not ate_luta(*z): return 'sem luta'
    ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; s=var_menu(c)
    if s is None: return 'sem menu'
    a0=(mhp()[:4],bhp(),bpm(s)); b_esper(s); v=var_corre(2400,54+n); a1=(mhp()[:4],bhp(),bpm(s))
    if 54+n not in v: return 'nao saiu',v,a0,a1
    E.run(0,500); a1=(mhp()[:4],bhp(),bpm(s)); salva(p); g='ff6-var-%s.zip'%p[4:]; pacote(_os.environ['MAGITEK']+'/ff6/gravacoes/variacoes/'+g,base)
    open(VARDIR+'feitas.tsv','a').write('%s\t%s\t%s\t%s\tgolpes %s\n'%(nome,base,p,g,v)); return 'ok',v,a0,a1
S.G['var_esper']=var_esper
def ac_swd(n):
    """SwdTech de nivel n (0-7): aperta A quando o medidor ($7B82, 32 por nivel) chega la"""
    def f(c,s):
        if not sel(s,1): return False
        E.press('A',4,2)
        for k in range(1300):
            if E.r8(0x7B81) and E.r8(0x7B82)>>5==n and E.r8(0x7B82)&31>3: E.press('A',4,16); return True
            E.run(0,1)
        return False
    return f
def ac_pos(k,cmd=1,extra=1,por_linha=2):
    """abre o comando da casa cmd e escolhe a posicao k da lista (por_linha colunas)"""
    def f(c,s):
        if not sel(s,cmd): return False
        E.press('A',4,34)
        for i in range(k//por_linha): E.press('DOWN',3,9)
        for i in range(k%por_linha): E.press('RIGHT',3,9)
        E.l.bench_skip(0); E.run(0,3); E.l.bench_skip(1); E.shot(RUN+'/pos.png')
        E.press('A',4,24)
        for i in range(extra): E.press('A',4,20)
        return True
    return f
S.G.update(ac_swd=ac_swd,ac_pos=ac_pos)
def var_corre(maxf=900,quer=None,cmd=None):
    """deixa a acao acontecer; anota golpes ($3410), itens ($3411) e comandos ($3A7C). Com quer/cmd, para 300 quadros depois de ve-los"""
    v=[]; f0=E.frames; S.G['vcmd']=C=[]; S.G['vitem']=I=[]; fim=None
    while E.frames-f0<maxf:
        E.run(0,2); x=E.r8(0x3410); y=E.r8(0x3A7C); i=E.r8(0x3411)
        if x!=255 and (not v or v[-1]!=x): v.append(x)
        if y not in C: C.append(y)
        if i!=255 and i not in I: I.append(i)
        if fim is None and (quer is not None or cmd is not None) and (quer is None or x==quer) and (cmd is None or y==cmd): fim=E.frames+400
        if fim and E.frames>=fim: return v
    return v
def var(nome,base,c,acao,quer=None,maxf=1500,nota='',cmd=None,prova=None):
    """grava uma variacao: base (em luta) -> menu de c -> acao -> efeito. So grava com prova: golpe 'quer', comando 'cmd' ou prova()"""
    p='var_'+slug(nome)
    if _os.path.exists(RUN+'/pontos/%s.zip'%p): return 'ja existe'
    if quer is None and cmd is None and prova is None: return 'sem prova pedida'
    S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
    s=var_menu(c)
    if s is None: return 'sem menu'
    a0=(mhp()[:4],bhp(),bpm(s)); r=acao(c,s) if callable(acao) else faz(c,s,acao)
    if r is False: return 'nao fez'
    v=var_corre(maxf,quer,cmd); a1=(mhp()[:4],bhp(),bpm(s)); C=S.G['vcmd']; I=S.G['vitem']
    if (quer is not None and quer not in v) or (cmd is not None and cmd not in C) or (prova is not None and not prova(v,C,I)): return 'nao saiu',v,C,I,a0,a1
    salva(p); g='ff6-var-%s.zip'%p[4:]; pacote(_os.environ['MAGITEK']+'/ff6/gravacoes/variacoes/'+g,base)
    open(VARDIR+'feitas.tsv','a').write('%s\t%s\t%s\t%s\t%s\n'%(nome,base,p,g,nota+' golpes %s comandos %s itens %s'%(v,C,[ITEMS[i] for i in I]))); return 'ok',v,C,I,a0,a1
S.G.update(var_corre=var_corre,var=var)
def ac_slot(w,cmd=1):
    """slots do Setzer: para as tres rodas com esperas w=(a,b,c)"""
    def f(c,s):
        if not sel(s,cmd): return False
        E.press('A',4,20)
        for x in w: E.run(0,x); E.press('A',4,12)
        E.shot(RUN+'/slot.png'); return True
    return f
S.G['ac_slot']=ac_slot
def segue_grafo(L,alvo,lim=40):
    """anda ate alvo(m,x,y) pelo grafo L (varredura .ar), passo a passo; luta no caminho e recalcula a rota depois de cada desvio"""
    for v in range(lim):
        p=caminho_curto(L,alvo)
        if p is None: return 'sem caminho',mapid(),pos()
        if p=='': return 'ok',mapid(),pos()
        for d in p:
            m,a=mapid(),pos(); E.press(DIRS[d][2],6,10)
            for w in range(120):
                if idle(): break
                if inbattle() or mode(6)=='batalha': break
                E.run(0,8)
            if not idle():
                r=segue(30000); refresh()
                if 'derrota' in str(r) or mapid() in (5,22): return 'derrota',mapid(),pos()
                if any(hp(c)[0]<.5*hp(c)[1] for c in ORDER): cuida(0.75)
                break
            if (mapid(),pos())==(m,a): break
    return 'limite',mapid(),pos()
def inv_(): return {E.r8(0x1869+i):E.r8(0x1969+i) for i in range(256) if E.r8(0x1869+i)!=255}
S.G.update(segue_grafo=segue_grafo,inv_=inv_)
REEL=[[E.rom[0x2A800+32*k+2*i] for i in range(16)] for k in range(3)]   # 0 sete 1 dragao 2 barra 3 nave 4 chocobo 5 diamante
def ac_slots(alvo,cmd=1,lim=30):
    """slots do Setzer mirando alvo=(a,b,c). O sorteio e a tabela C0FD00[$72] lida ao parar a 1a roda; $72 anda a cada uso.
    A trinca do simbolo k so fecha se sorteio & mascara[k]==0; ate la gasta usos com combinacao qualquer (Lagomorph)"""
    masc=E.rom[0x17EE1:0x17EE7]
    def roda(k,sim):
        for w in range(140):
            if REEL[k][((E.r8(0x7B8C+k)-9)&255)>>4]==sim: break
            E.run(0,1)
        E.press('A',2,38); return REEL[k][E.r8(0x7B8C+k)>>4]
    def f(c,s):
        for n in range(lim):
            v=E.rom[0xFD00+E.r8(0x72)]; ok=len(set(alvo))>1 or v&masc[alvo[0]]==0; q=alvo if ok else (0,4,5)
            if not sel(s,cmd): return False
            E.press('A',4,20); r=tuple(roda(k,q[k]) for k in range(3)); E.press('A',4,2); S.G['rodas']=(n,hex(v),r)
            if ok and r==tuple(alvo): return True
            s=var_menu(c)
            if s is None: return False
        return False
    return f
S.G.update(REEL=REEL,ac_slots=ac_slots)
def NOMEG(i):
    """nome do golpe i (magia, esper, ou tabela de ataques)"""
    t=lambda b:''.join(chr(65+v-0x80) if 0x80<=v<=0x99 else chr(97+v-0x9a) if 0x9a<=v<=0xb3 else chr(48+v-0xb4) if 0xb4<=v<=0xbd else {0xbf:'?',0xbe:'!',0xc4:'-',0xc5:'.',0xc3:"'"}.get(v,' ') for v in b).strip()
    return SP[i] if i<54 else ESPERS[i-54] if i<81 else t(E.rom[0x26F7B9+10*(i-81):0x26F7B9+10*(i-81)+10])
S.G['NOMEG']=NOMEG
def var_rel(nome,base,c,rels,acao,cmd=None,quer=None,prova=None,maxf=2000,nota='',antes=None,guarda=True):
    """variacao que comeca no mapa-mundi: veste rels [(casa,reliquia)] em c, acha luta e faz a acao. A base e o ponto do mapa-mundi"""
    p='var_'+slug(nome)
    if _os.path.exists(RUN+'/pontos/%s.zip'%p): return 'ja existe'
    S.abre(base); refresh(); PEND.clear()
    for q,(k,r) in enumerate(rels): 
        x=reliquia(c,k,r)
        if r not in str(x): return 'nao vestiu',r,x
    if antes: antes()
    if not ate_luta((134,33),(135,33)): return 'sem luta'
    ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; s=var_menu(c)
    if s is None: return 'sem menu'
    S.G['menu4']=[E.r8(0x202E+12*s+3*i) for i in range(4)]; a0=(mhp()[:4],bhp()); r=acao(c,s)
    if r is False: return 'nao fez',S.G['menu4']
    v=var_corre(maxf,quer,cmd); a1=(mhp()[:4],bhp()); C=S.G['vcmd']; I=S.G['vitem']
    if (quer is not None and quer not in v) or (cmd is not None and cmd not in C) or (prova is not None and not prova(v,C,I)): E.draw(); E.shot(RUN+'/r0.png'); return 'nao saiu',v,C,I,a0,a1,S.G['menu4']
    if guarda:
        salva(p); g='ff6-var-%s.zip'%p[4:]; pacote(_os.environ['MAGITEK']+'/ff6/gravacoes/variacoes/'+g,base)
        open(VARDIR+'feitas.tsv','a').write('%s\t%s\t%s\t%s\t%s\n'%(nome,base,p,g,nota+' golpes %s comandos %s'%(v,C)))
    return 'ok',v,C,I,a0,a1
S.G['var_rel']=var_rel
def grava_var(nome,base,nota=''):
    """fecha uma variacao feita a mao: ponto, pacote e linha em feitas.tsv"""
    p='var_'+slug(nome); g='ff6-var-%s.zip'%p[4:]
    if _os.path.exists(RUN+'/pontos/%s.zip'%p): return 'ja existe'
    salva(p); pacote(_os.environ['MAGITEK']+'/ff6/gravacoes/variacoes/'+g,base); open(VARDIR+'feitas.tsv','a').write('%s\t%s\t%s\t%s\t%s\n'%(nome,base,p,g,nota)); return 'ok'
def var_item(nome,base,quem):
    """item no menu do campo: usa em 'quem'; prova = a quantidade caiu ou o estado do personagem mudou"""
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug('Item no menu '+nome)): return 'ja existe'
    S.abre(base); refresh(); PEND.clear(); f=lambda:(hp(quem),mp(quem),E.r8(0x1614+37*quem)); j=islot(nome)
    if j is None: return 'sem '+nome
    a=f(); n=E.r8(0x1969+j); usa(nome,quem); E.run(0,60); j=islot(nome); d=0 if j is None else E.r8(0x1969+j); b=f()
    if d==n and a==b: return 'nao mudou',a
    return grava_var('Item no menu '+nome,base,'em %s: %s -> %s, restam %d'%(NM[quem],a,b,d)),a,b,n,d
S.G.update(grava_var=grava_var,var_item=var_item)
def var_lojas(rua,mundo_ruina=True,seg=250,prof=2):
    """grava uma variacao por loja alcancavel a partir do ponto 'rua' (na rua da cidade): entra, percorre Buy e Sell, sai do menu"""
    import lojas as _lj
    t0=_time.time(); S.abre(rua); refresh(); PEND.clear(); m0=mapid(); tr={(x[2],x[5]) for x in _lj.alvos() if x[1]=='npc'}; out=[]
    al=_lj.alvos(); K=[x[0] for x in al]; alvo=set()
    for i in range(0xA0000,0xCE600):
        if R[i]==0x9B and R[i+1]<87:
            j=_bis.bisect_right(K,i-0xA0000)-1
            for x in al:
                if x[0]==K[j] and x[1]=='npc' and i-0xA0000-K[j]<210: alvo.add((x[2],x[5]))
    LM={m for m,n in alvo}
    def loja_aqui(n):
        for k in range(3):
            S.G['pare']=0; r=fala(n)
            if mode()=='menu': break
            if not idle(): segue(3000)
        if mode()!='menu': return 'sem menu %s'%str(r)[:60]
        E.run(0,40); k=E.r8(0x201); nome='Loja %03d'%k; l=[a for a,b in loja(k)]
        if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): fecha(); return nome+' ja existe'
        cur(0,3); E.press('A',4,60)
        for i in range(len(l)): cur(i); E.run(0,40)
        E.press('B',4,50); cur(1,3); E.press('A',4,60)
        for i in range(6): E.press('DOWN',4,14)
        E.press('B',4,50); fecha(); E.run(0,40)
        return nome,grava_var(nome,rua,'mapa %d npc %d: %s'%(mapid(),n,', '.join(l)))
    vistos=set(); fila=[()]
    while fila and _time.time()-t0<seg:
        cam=fila.pop(0); S.abre(rua); refresh(); PEND.clear(); ok=True
        for x,y in cam:
            m=mapid(); entra(x,y); E.run(0,40)
            if mapid()==m: ok=False; break
        if not ok or (mapid(),pos()) in vistos or mapid() in (0,1): continue
        vistos.add((mapid(),pos())); st=foto_estado()
        for m,n in sorted(alvo):
            if m==mapid() and any(q[0]==n for q in npcs()):
                volta_estado(st); refresh()
                try: r=loja_aqui(n)
                except Exception as e: r='erro '+repr(e)[:90]
                out.append((cam,m,n,r)); print('  ',cam,m,n,r,flush=True)
        volta_estado(st); refresh()
        if len(cam)<prof: fila+=[cam+((e[0],e[1]),) for e in saidas() if e[2] not in (511,m0) and (e[2] in LM or prof>2) and (e[2]!=mapid() or prof>2)]
    return len(out),int(_time.time()-t0)
import bisect as _bis
S.G['var_lojas']=var_lojas
DES={0:(240,'Terra Riot Blade'),1:(241,'Locke Mirager'),2:(242,'Cyan Back Blade'),3:(243,'Shadow Shadow Fang'),4:(244,'Edgar Royal Shock'),5:(245,'Sabin Tiger Break'),6:(246,'Celes Spin Edge'),7:(247,'Strago Sabre Soul'),8:(248,'Relm Star Prism'),9:(249,'Setzer Red Card'),10:(250,'Mog Moogle Rush'),12:(251,'Gogo Punishing Meteor')}
def desesperado(base,c,seg=100,cmd0=0,ajuda=None):
    """ataque desesperado (codigo C2/15C8): $3A3F>=3 (luta ja durou), bit 2 de $3EE5 (vida<1/8), 1 em 16, uma vez por luta ($3F2F). So botoes.
    'ajuda' lanca magias (Stop, Scan, Slow) entre as tentativas: mexe no sorteio e segura o inimigo"""
    q,n=DES[c]; nome='Ataque desesperado '+n
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    t0=_time.time(); H=[]; S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
    i=ORDER.index(c); quase=lambda: E.r8(0x3EE5+2*i)&2 and bhp()[i]>0
    if not quase(): return 'vida alta ou caiu',bhp(),E.r8(0x3A3F)
    if ajuda is None: ajuda=max((d for d in ORDER if d<12 and d!=c),key=lambda d:bhp()[ORDER.index(d)])
    st=foto_estado()
    for k in range(400):
        if _time.time()-t0>seg: break
        volta_estado(st); E.run(0,1+7*(k%5)+S.G.get('SEM_D',0)*3); ok=True
        for j in range(k%13):
            s=var_menu(ajuda,1500)
            if s is None or not quase(): ok=False; break
            faz(ajuda,s,('magia',('Stop','Slow','Scan','Stop')[(j+k)%4])); E.run(0,20)
        s=var_menu(c,1500) if ok else None
        if s is None or not quase(): H.append('x'); continue
        sel(s,cmd0); E.press('A',4,20); E.press('A',4,2); ok=False
        for z in range(400):
            E.run(0,2)
            if E.r8(0x3F2F)>>i&1: ok=True; break
            if E.r8(0x3A7D)==2*i and E.r8(0x3A7C)==0 and z>120: break
        if ok: g=var_corre(700); return grava_var(nome,base,'golpe %d, tentativa %d, vistos %s'%(q,k+1,g)),k,bhp(),mhp()[:3],g
        H.append(E.r8(0x3410))
    return 'nao saiu',len(H),H[-12:],bhp()
S.G.update(DES=DES,desesperado=desesperado)
def base_des(base,nome,ventou=6,para=None):
    """na luta de 'base': para o inimigo com Stop, espera o relogio e lanca W Wind (vida de todos a 1/16); grava o ponto 'nome'"""
    S.abre(base); refresh(); PEND.clear(); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; f0=E.frames
    for c in (para or [d for d in ORDER if d<12 and E.r8(0x1A6E+54*d+SP.index('Stop'))==255][:3]):
        s=var_menu(c)
        if s is None: return 'sem menu'
        faz(c,s,('magia','Stop')); var_corre(260)
        if E.r8(0x3EF8+8)&0x10: break
    while E.r8(0x3A3F)<3 and E.frames-f0<15000 and inbattle():
        if menu_slot() is not None: s=E.r8(0x62CA)&3; faz(E.r8(0x3ED8+2*s),s,('defende',))
        E.run(0,10)
    s=var_menu(ventou)
    if s is None: return 'sem menu do vento'
    r=faz(ventou,s,('magia','W Wind')); var_corre(700,SP.index('W Wind')); return salva(nome),bhp(),mhp()[:3],E.r8(0x3A3F)
S.G['base_des']=base_des
def forma_mons(f):
    b=E.rom[0xF6200+15*f:0xF6200+15*f+15]; return [b[2+i]|((b[14]>>i)&1)<<8 for i in range(6) if b[1]>>i&1 and b[2+i]!=255]
def rages(): return {8*i+j for i in range(32) for j in range(8) if E.r8(0x1D2C+i)>>j&1}
def salta_veldt(a,b,seg=100,maxl=9999):
    """Veldt com o Gau: se a formacao tem rage novo, Leap; com o Gau e sem novidade, foge; sem o Gau, vence as lutas ate ele voltar. Derrota (rages somem) volta a foto de antes"""
    t0=_time.time(); H=[]; k=0; n0=len(rages()); der=0
    while _time.time()-t0<seg and k<maxl:
        refresh(); tem=11 in ORDER; st=foto_estado(); r0=len(rages())
        if not ate_luta(a,b): return 'sem luta',wpos(),H
        k+=1; f=E.r16(0x11E0); novo=[m for m in forma_mons(f) if m<255 and m not in rages()]; ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; tipo='.'
        if tem and novo:
            s=var_menu(11,6000); tipo='L'
            if s is not None and sel(s,1):
                E.press('A',4,20); E.press('A',4,20)
                for i in range(200):
                    if not inbattle(): break
                    E.run(0,20)
        elif tem or 'Cactrot' in mons() or der and k%2:
            tipo='f'; f0=E.frames
            while inbattle() and E.frames-f0<5000: E.run('L+R',30)
        if inbattle():
            with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
        E.run(0,60)
        if not idle() and mode(4)!='mundo': segue(3000)
        refresh()
        if len(rages())<r0 or mapid() not in (0,1) or abs(wpos()[0]-a[0])>4 or not any(hp(c)[0] for c in ORDER):
            der+=1; volta_estado(st); refresh(); E.run(0,40+31*der); H.append((f,'X',r0)); k-=1
            if der>12: return 'derrotas demais',H
            continue
        H.append((f,tipo,len(rages())))
        if any(hp(c)[0]<.55*hp(c)[1] for c in ORDER):
            with _cl.redirect_stdout(_io.StringIO()): cuida(.8)
        if any(mp(c)<.25*(E.r16(0x160F+37*c)&0x3FFF) for c in ORDER if c<12) or any(hp(c)[0]==0 for c in ORDER):
            with _cl.redirect_stdout(_io.StringIO()):
                for c in ORDER:
                    if hp(c)[0]==0: usa('Fenix Down',c)
                descansa()
    return k,len(rages())-n0,'novos; total',len(rages()),H,11 in ORDER,E.frames
S.G.update(forma_mons=forma_mons,rages=rages,salta_veldt=salta_veldt)
def var_escolha(d,k,base,lim=5000):
    """responde a pergunta d (numero da fala) com a opcao k a partir do ponto 'base' (a pergunta ja na tela) e segue a cena ate a proxima pergunta, luta, menu ou controle"""
    nome='Escolha %x.%d'%(d,k)
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    S.abre(base); refresh(); PEND.clear(); f0=E.frames
    for i in range(60):
        if E.r8(0x56F)>k and E.r8(0xBA): break
        E.run(0,10)
    E.run(0,40); n0=E.r8(0x56F)
    if E.r16(0xD0)!=d or n0<=k: return 'pergunta fora da tela',hex(E.r16(0xD0)),n0
    for q in range(4*n0):
        if E.r8(0x56E)==k: break
        E.press('DOWN' if q<2*n0 else 'RIGHT',3,12)
    if E.r8(0x56E)!=k: return 'cursor nao chega',E.r8(0x56E)
    fe=False
    for q in range(10):
        E.press('A',4,36)
        if E.r8(0x56F)!=n0 or E.r16(0xD0)!=d or not E.r8(0xBA): fe=True; break
    if not fe: return 'nao fechou'
    b=_io.StringIO(); S.G['pare']=1
    try:
        with _cl.redirect_stdout(b): r=cena(lim)
    finally: S.G['pare']=0
    E.run(0,90); fl=re.findall(r'(?m)^  ([0-9a-f]+):',b.getvalue()); nota='mapa %d; depois: %s; falas %s'%(mapid(),str(r).replace('\t',' ').replace('\n',' ')[:80],' '.join(fl[:12]))
    return grava_var(nome,base,nota),E.frames-f0,nota
def todas_escolhas(seg=100):
    """grava as respostas que faltam de todas as perguntas ja congeladas em escolhas.tsv"""
    t0=_time.time(); vis={}
    for l in open(VARDIR+'escolhas.tsv'):
        x=l.rstrip('\n').split('\t'); vis.setdefault(int(x[0],16),(int(x[2]),x[5],int(x[3])))
    for d,(n,b,fe) in sorted(vis.items()):
        for k in range(n):
            if _time.time()-t0>seg: return 'tempo'
            if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug('Escolha %x.%d'%(d,k))) or not _os.path.exists(RUN+'/pontos/%s.zip'%b): continue
            try: r=var_escolha(d,k,b)
            except Exception as e: r='ERRO '+repr(e)[:120]
            print('%x.%d'%(d,k),b,str(r)[:230],flush=True)
    return 'fim'
import re
S.G.update(var_escolha=var_escolha,todas_escolhas=todas_escolhas)
