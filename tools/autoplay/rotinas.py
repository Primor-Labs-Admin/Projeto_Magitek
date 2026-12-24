"""Rotinas do jogador automatico (carregadas no daemon: ./ap rotinas.py). Enderecos USA 1.0 conferidos em jogo em 2026-12-22."""

# ---- lib
def tile(x,y): return E.r8(0x10000+((y&255)<<8)+(x&255))
def props(x,y):
    t=tile(x,y); return E.r8(0x7600+t), E.r8(0x7700+t)
def pos(): return E.r8(0xAF),E.r8(0xB0)
def mapid(): return E.r16(0x1F64)&0x1FF
def ascii(r=14, cx=None, cy=None):
    px,py=pos(); cx=px if cx is None else cx; cy=py if cy is None else cy
    print('mapa',mapid(),'pos',px,py)
    print('    '+''.join('%x'%(x&15) for x in range(cx-r*2,cx+r*2+1)))
    for y in range(cy-r,cy+r+1):
        s=''
        for x in range(cx-r*2,cx+r*2+1):
            a,b=props(x,y)
            if (x,y)==(px,py): c='@'
            elif (a&7)==7: c='#'
            elif a&4: c='='
            elif (a&3)==1: c='.'
            elif (a&3)==2: c=','
            elif (a&3)==3: c=':'
            else: c='?'
            s+=c
        print('%3d '%y+s)
S.G.update(tile=tile,props=props,pos=pos,mapid=mapid,ascii=ascii)

# ---- nomes (lidos da ROM em memoria; nada do jogo fica no repositorio)
def _txt(b):
    o=[]
    for v in b:
        if 0x80<=v<=0x99: o.append(chr(65+v-0x80))
        elif 0x9A<=v<=0xB3: o.append(chr(97+v-0x9A))
        elif 0xB4<=v<=0xBD: o.append(chr(48+v-0xB4))
        elif v in(0xFE,0xFF): o.append(' ')
        else: o.append({0xBE:'!',0xBF:'?',0xC1:':',0xC3:"'",0xC4:'-',0xC5:'.'}.get(v,'~'))
    return ''.join(o).strip()
ITEMS=[_txt(E.rom[0x12B300+13*i+1:0x12B300+13*i+13]) for i in range(256)]
MONS=[_txt(E.rom[0xFC050+10*i:0xFC050+10*i+10]) for i in range(384)]
def status():
    for c in range(16):
        b=0x1600+37*c
        if E.r8(b)==c and E.r16(b+0xB) and E.r8(b+8)<99 and (E.r8(0x1850+c)&7):
            print('pers',c,'nv',E.r8(b+8),'pv',E.r16(b+9),'/',E.r16(b+0xB),'pm',E.r16(b+0xD),'/',E.r16(b+0xF),'eq',[ITEMS[E.r8(b+0x1F+i)] if E.r8(b+0x1F+i)!=0xFF else '-' for i in range(6)])
    print('gil',E.r8(0x1860)|E.r8(0x1861)<<8|E.r8(0x1862)<<16)
    print('itens',[(ITEMS[E.r8(0x1869+j)],E.r8(0x1969+j)) for j in range(256) if E.r8(0x1869+j)!=0xFF and E.r8(0x1969+j)])
S.G.update(status=status,ITEMS=ITEMS,MONS=MONS)

# ---- lib2
R=E.rom
def exits(m=None):
    m=mapid() if m is None else m
    out=[]
    b=0x1FBB00; p0=R[b+2*m]|R[b+2*m+1]<<8; p1=R[b+2*m+2]|R[b+2*m+3]<<8
    for o in range(b+p0,b+p1,6):
        x,y,d,dx,dy=R[o],R[o+1],R[o+2]|R[o+3]<<8,R[o+4],R[o+5]
        out.append((x,y,1,'p',d&0x1FF,dx,dy))
    b=0x2DF480; p0=R[b+2*m]|R[b+2*m+1]<<8; p1=R[b+2*m+2]|R[b+2*m+3]<<8
    for o in range(b+p0,b+p1,7):
        x,y,ln,d,dx,dy=R[o],R[o+1],R[o+2],R[o+3]|R[o+4]<<8,R[o+5],R[o+6]
        out.append((x,y,(ln&0x7F)+1,'v' if ln&0x80 else 'h',d&0x1FF,dx,dy))
    return out
def triggers(m=None):
    m=mapid() if m is None else m
    b=0x40000; p0=R[b+2*m]|R[b+2*m+1]<<8; p1=R[b+2*m+2]|R[b+2*m+3]<<8
    return [(R[o],R[o+1],R[o+2]|R[o+3]<<8|R[o+4]<<16) for o in range(b+p0,b+p1,5)]
def chests(m=None):
    m=mapid() if m is None else m
    b=0x2D82F4; p0=R[b+2*m]|R[b+2*m+1]<<8; p1=R[b+2*m+2]|R[b+2*m+3]<<8
    return [(R[o],R[o+1],R[o+2]|R[o+3]<<8,R[o+4]) for o in range(b+0x1A0*2+p0-0,b+0x1A0*2+p1,5)] if False else [(R[o],R[o+1],(R[o+2]|R[o+3]<<8)&0x1FF,R[o+3]>>1,R[o+4]) for o in range(0x2D8634+p0,0x2D8634+p1,5)]
def npcs(m=None):
    m=mapid() if m is None else m
    b=0x41A10; p0=R[b+2*m]|R[b+2*m+1]<<8; p1=R[b+2*m+2]|R[b+2*m+3]<<8
    out=[]
    for o in range(b+p0,b+p1,9):
        ev=(R[o]|R[o+1]<<8|R[o+2]<<16)&0x3FFFF
        out.append((R[o+4]&0x7F|((R[o+5]&0x3F)<<0)*0, R[o+4]&0x7F, R[o+5]&0x3F, ev, R[o+6]))
    return out
S.G.update(exits=exits,triggers=triggers,chests=chests,npcs=npcs)

# ---- lib3
from collections import deque
DIRS={'U':(0,-1,'UP'),'D':(0,1,'DOWN'),'L':(-1,0,'LEFT'),'R':(1,0,'RIGHT')}
blocked=set()
def evp(): return E.r8(0xE5)|E.r8(0xE6)<<8|E.r8(0xE7)<<16
def idle(): return evp()==0xCA0000
def zc(a,b):
    # compat de nivel entre tiles
    if (b&7)==7: return False
    if a&4 or b&4: return True
    return bool((a&3)&(b&3)) or (a&3)==0 or (b&3)==0
DB={'R':(1,2),'L':(2,1),'D':(4,8),'U':(8,4)}
def dirok(x,y,nx,ny,d):
    return bool(props(x,y)[1]&DB[d][0]) and bool(props(nx,ny)[1]&DB[d][1])
def bfs(sx,sy,goal):
    AV=S.G.get('avoid',set())
    q=deque([(sx,sy)]); prev={(sx,sy):None}
    while q:
        x,y=q.popleft()
        if goal(x,y):
            p=[]; c=(x,y)
            while prev[c]: c,d=prev[c][0],prev[c][1]; p.append(d)
            return p[::-1]
        a=props(x,y)[0]
        cand=[(d,x+dx,y+dy) for d,(dx,dy,_) in DIRS.items()]
        for d,sx_,ax,ay,bit in (('R',1,1,-1,0x40),('L',-1,-1,1,0x40),('L',-1,-1,-1,0x80),('R',1,1,1,0x80)):
            if (a&bit and (a&7)!=7) or (props(x+ax,y+ay)[0]&bit and (props(x+ax,y+ay)[0]&7)!=7 and (props(x+sx_,y)[0]&7)==7): cand.insert(0,(d,x+ax,y+ay))
        for d,nx,ny in cand:
            if not(0<=nx<256 and 0<=ny<256) or (nx,ny) in prev or (mapid(),x,y,d) in blocked or ((nx,ny) in AV and not goal(nx,ny)): continue
            if (abs(nx-x)+abs(ny-y)==1 and not dirok(x,y,nx,ny,d)): continue
            if zc(a,props(nx,ny)[0]) or goal(nx,ny): prev[(nx,ny)]=((x,y),d); q.append((nx,ny))
    return None
def step(d):
    """um passo; devolve 'ok','bloq','mapa','evento'"""
    m0=mapid(); p0=pos(); btn=DIRS[d][2]
    for i in range(40):
        E.run(btn,1)
        if mapid()!=m0: return 'mapa'
        if pos()!=p0: break
        if not idle(): return 'evento'
    else: return 'bloq'
    # termina o movimento: segura ate alinhar (16 quadros por tile andando)
    return 'ok'
def settle(n=120):
    for i in range(n):
        E.run(0,1)
def goto(tx,ty,maxsteps=400,near=False):
    """anda ate (tx,ty). para em troca de mapa/evento. devolve motivo"""
    m0=mapid()
    goal=(lambda x,y:(x,y)==(tx,ty)) if not near else (lambda x,y:abs(x-tx)+abs(y-ty)==1)
    for n in range(maxsteps):
        x,y=pos()
        if goal(x,y): return 'chegou'
        p=bfs(x,y,goal)
        if not p: return 'sem caminho de %d,%d'%(x,y)
        d=p[0]; r=step(d)
        if r=='bloq': blocked.add((m0,x,y,d)); continue
        if r in('mapa','evento'):
            return r
        if not idle(): return 'evento'
    return 'limite'
def view(name='/tmp/ap/s.png'):
    E.draw(); E.shot(name); print('q',E.frames,'mapa',mapid(),'pos',pos(),'ev',hex(evp()))
def mash(n=10,b='A',gap=12):
    for i in range(n): E.press(b,3,gap)
S.G.update(dirok=dirok,DB=DB,DIRS=DIRS,blocked=blocked,evp=evp,idle=idle,zc=zc,bfs=bfs,step=step,goto=goto,view=view,mash=mash,settle=settle)

# ---- lib5
def wpos(): return E.r8(0xE0),E.r8(0xE2)
wblocked=set()
def wstep(d):
    p0=wpos(); btn=DIRS[d][2]
    for i in range(30):
        E.run(btn,1)
        if wpos()!=p0: return 'ok'
        if mapid()!=0 and mapid()!=1: return 'mapa'
    return 'bloq'
def mode(n=12):
    import collections
    c=collections.Counter()
    for i in range(n): E.run(0,1); c[E.pcbank()]+=1
    b=c[0xC1]+c[0xC2]; 
    if c[0xC1]>=n/2: return 'batalha'
    if c[0xEE]>=n*0.4: return 'mundo'
    if c[0xC3]>=n*0.4: return 'menu'
    if c[0xC0]>=n*0.4: return 'campo'
    return str(dict(c))
def inbattle(): return mode()=='batalha'
def fight(maxr=400):
    for i in range(maxr):
        if not inbattle(): break
        mash(5)
    E.run(0,150)
    return i
def wgoto(tx,ty,maxsteps=300):
    from collections import deque
    fails=0
    for n in range(maxsteps):
        s=wpos()
        if s==(tx,ty): return 'chegou'
        q=deque([s]); prev={s:None}; found=None
        while q:
            c=q.popleft()
            if c==(tx,ty): found=c; break
            if abs(c[0]-s[0])>40 or abs(c[1]-s[1])>40: continue
            for d,(dx,dy,_) in DIRS.items():
                nc=((c[0]+dx)&255,(c[1]+dy)&255)
                if nc in prev or (c,d) in wblocked: continue
                prev[nc]=(c,d); q.append(nc)
        if not found: return 'sem caminho'
        c=found
        while prev[c][0]!=s: c=prev[c][0]
        d=prev[c][1]
        r=wstep(d)
        if r=='mapa': E.run(0,90); return 'mapa %d'%mapid()
        if r=='bloq':
            E.run(0,100)
            if mapid() not in (0,1): return 'mapa %d pos %s'%(mapid(),pos())
        if r=='bloq' and inbattle():
            fight(); S.G['nbat']=S.G.get('nbat',0)+1; continue
        if r=='bloq':
            # batalha ou parede? testa outra direcao perpendicular rapidamente
            E.run(0,20); w=wpos(); moved=False
            for d2 in 'UDLR':
                if d2!=d and (s,d2) not in wblocked:
                    if wstep(d2)=='ok': moved=True; break
            if not moved: return 'parado em %s (batalha/evento?)'%(wpos(),)
            wblocked.add((s,d))
    return 'limite'
S.G.update(mode=mode,inbattle=inbattle,fight=fight,wpos=wpos,wstep=wstep,wgoto=wgoto,wblocked=wblocked)

# ---- lib8
import heapq
wimp=S.G.get('wimp',set()); wpas=S.G.get('wpas',set())
def wtile(x,y): return E.r8(0x10000+((y&255)<<8)+(x&255))
def wgoto(tx,ty,maxsteps=400):
    avoid=({(e[0],e[1]) for e in exits(0)}|{(e[0],e[1]) for e in triggers(0)})-{(tx,ty)}
    for n in range(maxsteps):
        s=wpos()
        if mapid() not in (0,1): return 'mapa %d'%mapid()
        if s==(tx,ty):
            E.run(0,150); return 'chegou mapa %d pos %s'%(mapid(),pos())
        pq=[(0,s)]; prev={s:None}; dist={s:0}; found=False
        while pq:
            c0,c=heapq.heappop(pq)
            if c==(tx,ty): found=True; break
            if c0>dist[c]: continue
            for d,(dx,dy,_) in DIRS.items():
                nc=((c[0]+dx)&255,(c[1]+dy)&255)
                t=wtile(*nc)
                if t in wimp or nc in avoid or (c,d) in wblocked: continue
                if abs(nc[0]-s[0])>60 or abs(nc[1]-s[1])>60: continue
                w=c0+(1 if t in wpas else 4)
                if w<dist.get(nc,1e9): dist[nc]=w; prev[nc]=(c,d); heapq.heappush(pq,(w,nc))
        if not found: return 'sem caminho de %s'%(s,)
        c=(tx,ty)
        while prev[c][0]!=s: c=prev[c][0]
        d=prev[c][1]; dx,dy,_=DIRS[d]; nt=wtile(s[0]+dx,s[1]+dy)
        r=wstep(d)
        if r=='ok': wpas.add(nt); continue
        E.run(0,100)
        if mapid() not in (0,1): return 'mapa %d pos %s'%(mapid(),pos())
        if inbattle():
            fight(); S.G['nbat']=S.G.get('nbat',0)+1; continue
        if wpos()!=s: continue
        if nt in wpas: wblocked.add((s,d))
        else: wimp.add(nt)
    return 'limite'
S.G.update(wgoto=wgoto,wimp=wimp,wpas=wpas,wtile=wtile)

# ---- lib7
def advance(maxf=3600, btn='A'):
    """avanca falas/eventos ate o controle voltar"""
    f0=E.frames; dl=set(); calm=0
    while E.frames-f0<maxf:
        E.run(btn,3); E.run(0,9)
        dl.add(E.r16(0xD0))
        if idle():
            calm+=1
            if calm>=3: break
        else: calm=0
    return 'ok' if idle() else 'ainda em evento', sorted(dl)
S.G.update(advance=advance)

# ---- lib9
def walk(goal, maxsteps=800):
    m0=mapid(); nb=0
    for n in range(maxsteps):
        x,y=pos()
        if goal(x,y): return 'chegou'
        p=bfs(x,y,goal)
        if not p:
            E.run(0,60)
            if inbattle():
                fight(); S.G['nbat']=S.G.get('nbat',0)+1
                if lowhp(): return 'pv baixo'
                continue
            return 'sem caminho de %d,%d'%(x,y)
        r=step(p[0])
        if r=='ok':
            nx,ny=pos()
            if abs(nx-x)+abs(ny-y)<=2: continue
            E.run(0,100)
            if not inbattle() and abs(pos()[0]-x)+abs(pos()[1]-y)>2: return 'mapa %d pos %s'%(mapid(),pos())
            r='bloq'
        if r=='mapa': E.run(0,100); return 'mapa %d pos %s'%(mapid(),pos())
        E.run(0,200)
        if inbattle():
            if S.G.get('manual'): return 'batalha'
            fight(); S.G['nbat']=S.G.get('nbat',0)+1; nb+=1
            if lowhp(): return 'pv baixo'
            continue
        if mapid()!=m0: return 'mapa %d pos %s'%(mapid(),pos())
        if inbattle():
            if S.G.get('manual'): return 'batalha'
            fight(); S.G['nbat']=S.G.get('nbat',0)+1; nb+=1
            if lowhp(): return 'pv baixo'
            continue
        if not idle(): return 'evento'
        if pos()==(x,y): blocked.add((m0,x,y,p[0]))
    return 'limite'
def lowhp(fr=0.45):
    for c in range(16):
        b=0x1600+37*c
        if E.r8(0x1850+c)&7 and E.r16(b+0xB) and E.r8(b+8)<99 and E.r16(b+9)<fr*E.r16(b+0xB): return True
    return False
def goto(tx,ty,near=False):
    av=set()
    for e in exits():
        for i in range(e[2]): av.add((e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i))
    S.G['avoid']=av
    try: return _goto(tx,ty,near)
    finally: S.G['avoid']=set()
def _goto(tx,ty,near=False):
    return walk((lambda x,y:(x,y)==(tx,ty)) if not near else (lambda x,y:abs(x-tx)+abs(y-ty)==1))
def to(dest,pick=None,at=None):
    ex=[e for e in exits() if e[4]==dest and (at is None or (e[0],e[1])==at)]
    if pick is not None: ex=[ex[pick]]
    tiles=set()
    for x,y,ln,k,d,dx,dy in ex:
        for i in range(ln): tiles.add((x+i,y) if k in('p','h') else (x,y+i))
    m0=mapid()
    r=walk(lambda a,b:(a,b) in tiles)
    if r=='chegou':
        E.run(0,60); p0=pos()
        if mapid()==m0 and pos() in tiles:
            for d in 'UDLR':
                step(d); E.run(0,60)
                if mapid()!=m0 or abs(pos()[0]-p0[0])+abs(pos()[1]-p0[1])>2: break
        E.run(0,60); return 'mapa %d pos %s'%(mapid(),pos())
    return r
def reach():
    x,y=pos(); from collections import deque
    q=deque([(x,y)]); seen={(x,y)}
    while q:
        cx,cy=q.popleft(); a=props(cx,cy)[0]
        cand=[(d,cx+dx,cy+dy) for d,(dx,dy,_) in DIRS.items()]
        for d,sx_,ax,ay,bit in (('R',1,1,-1,0x40),('L',-1,-1,1,0x40),('L',-1,-1,-1,0x80),('R',1,1,1,0x80)):
            if (a&bit and (a&7)!=7) or (props(cx+ax,cy+ay)[0]&bit and (props(cx+ax,cy+ay)[0]&7)!=7 and (props(cx+sx_,cy)[0]&7)==7): cand.insert(0,(d,cx+ax,cy+ay))
        for d,nx,ny in cand:
            if not(0<=nx<256 and 0<=ny<256) or (nx,ny) in seen: continue
            if abs(nx-cx)+abs(ny-cy)==1 and not dirok(cx,cy,nx,ny,d): continue
            if zc(a,props(nx,ny)[0]): seen.add((nx,ny)); q.append((nx,ny))
    ex=[]
    for e in exits():
        ts=[(e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i) for i in range(e[2])]
        if any(t in seen for t in ts): ex.append(e)
    print('mapa',mapid(),'pos',pos(),'alcanca',len(seen),'tiles; saidas:',[(e[0],e[1],'->',e[4],e[5],e[6]) for e in ex])
    print(' baus perto:',[(c[0],c[1],ITEMS[c[4]]) for c in chests() if any((c[0]+dx,c[1]+dy) in seen for dx,dy in((0,1),(0,-1),(1,0),(-1,0)))], 'trig:',[(x,y,hex(e)) for x,y,e in triggers() if (x,y) in seen])
    return seen
S.G.update(walk=walk,lowhp=lowhp,goto=goto,to=to,reach=reach)

# ---- lib10
def bau(cx,cy):
    r=goto(cx,cy,near=True)
    if r!='chegou': return r
    x,y=pos(); d=[k for k,(dx,dy,_) in DIRS.items() if (x+dx,y+dy)==(cx,cy)][0]
    E.run(DIRS[d][2],6); E.run(0,6)
    inv0={E.r8(0x1869+j):E.r8(0x1969+j) for j in range(256) if E.r8(0x1869+j)!=0xFF}
    E.press('A',4,30); a=advance(600)
    inv1={E.r8(0x1869+j):E.r8(0x1969+j) for j in range(256) if E.r8(0x1869+j)!=0xFF}
    return 'ganhou '+str([ITEMS[k] for k in inv1 if inv1[k]!=inv0.get(k,0)]), a
S.G.update(bau=bau)

# ---- lib11
ORDER=[4,1,0]   # ordem do grupo no menu; Terra (0) cura
def hp(c): return E.r16(0x1609+37*c), E.r16(0x160B+37*c)
def mp(c): return E.r16(0x160D+37*c)
def cure_targets():
    for i,c in enumerate(ORDER):
        if i: E.press('DOWN',4,10)
        for k in range(8):
            h,m=hp(c)
            if h>=m-25 or mp(0)<5: break
            E.press('A',4,40)
    for k in range(5): E.press('B',4,25)
    E.run(0,60)
def heal():
    E.run(0,40); E.press('X',4,70); E.press('DOWN',4,10); E.press('A',4,20); E.press('DOWN',4,10); E.press('DOWN',4,10); E.press('A',4,40)
    E.press('A',4,30); E.press('A',4,30); cure_targets()
    return [hp(c) for c in ORDER], mp(0)
S.G.update(heal=heal,hp=hp,mp=mp,cure_targets=cure_targets,ORDER=ORDER)

# ---- lib12
def heal_any():
    if mp(0)>=10: heal(); return True
    did=False
    for i,c in enumerate(ORDER):
        h,m=hp(c)
        if h==0:
            if islot('Fenix Down') is not None: use('Fenix Down',i); did=True
            h,m=hp(c)
        if h<0.6*m:
            if m-h>150 and islot('Potion') is not None: use('Potion',i); did=True
            elif islot('Tonic') is not None: use('Tonic',i,min(3,(m-h)//50)); did=True
    return did
def T(fn,*a,**k):
    for i in range(12):
        r=fn(*a,**k)
        if r=='pv baixo':
            if not heal_any(): return 'pv baixo e sem cura'
            continue
        return r
S.G.update(T=T,heal_any=heal_any)

# ---- lib13
def legs(*L):
    for dest,at in L:
        r=T(to,dest,at=at); print(dest,at,'=>',r)
        if not str(r).startswith('mapa'):
            if r=='evento': print(advance())
            break
        if not idle(): print(advance())
    reach(); print('pv',[hp(c) for c in ORDER],'pm',mp(0),'bat',S.G.get('nbat'),'q',E.frames)
S.G.update(legs=legs)

# ---- lib14
def islot(name):
    for j in range(256):
        if E.r8(0x1869+j)!=0xFF and E.r8(0x1969+j) and ITEMS[E.r8(0x1869+j)]==name: return j
def use(name, who, times=1):
    """campo: usa item em personagem (indice na ordem do grupo)"""
    j=islot(name)
    if j is None: return 'sem '+name
    E.run(0,40); E.press('X',4,70); E.press('A',4,40)
    for i in range(j): E.press('DOWN',4,10)
    E.press('A',4,20); E.press('A',4,30)
    for i in range(who): E.press('DOWN',4,10)
    for i in range(times): E.press('A',4,40)
    for k in range(5): E.press('B',4,25)
    E.run(0,60)
    return [hp(c) for c in ORDER]
S.G.update(use=use,islot=islot)

# ---- lib15
def fight(maxr=500):
    for i in range(maxr):
        if not inbattle(): break
        c=ORDER[E.r8(0x62CA)] if E.r8(0x62CA)<len(ORDER) else 0
        if c==4 and S.G.get('tools',1):
            E.press('DOWN',3,8); E.press('A',3,14); E.press('A',3,10); E.press('A',3,10)
        else:
            E.press('A',3,10); E.press('A',3,10)
    E.run(0,150)
    return i
S.G.update(fight=fight)

# ---- lib16
import zipfile, json
def pack(path):
    z=zipfile.ZipFile(path,'w',zipfile.ZIP_STORED)
    z.writestr('trecho-001-inicio.state',E.state0) if E.state0 else z.writestr('trecho-001-inicio.srm',E.srm0)
    z.writestr('trecho-001.txt',E.trecho_txt())
    z.writestr('save-atual.srm',E.sram())
    z.writestr('LEIA-ME.txt',"Pacote de gravação da Bancada FF6 (Projeto Magitek), feito pelo jogador automático.\n\ntrecho-001.txt: o que foi apertado, quadro a quadro.\ntrecho-001-inicio.srm: save de onde o trecho começou (console ligado do zero).\nsave-atual.srm: o save do cartucho no fim.\n\nNão contém a ROM.\n")
    z.close(); json.dump(E.log,open('/tmp/ap/log.json','w')); return E.frames
S.G.update(pack=pack)

# ---- lib17
def mhp(): return [E.r16(0x3BFC+2*s) for s in range(6)]
def bphp(): return [E.r16(0x3BF4+2*s) for s in range(4)]
def boss(frames=600):
    f0=E.frames
    while E.frames-f0<frames and inbattle():
        s=E.r8(0x62CA)
        if s==0:
            if mhp()[1]==0 and mhp()[2]==0: E.press('DOWN',4,12); E.press('A',4,16); E.press('DOWN',4,12); E.press('A',4,12); E.press('A',4,12)
            else: E.press('DOWN',4,12); E.press('A',4,16); E.press('A',4,12); E.press('A',4,12)
        elif s==2 and E.r16(0x3C08+2*2)>=4:
            E.press('DOWN',4,12); E.press('A',4,20); E.press('DOWN',4,10); E.press('DOWN',4,10); E.press('A',4,14); E.press('A',4,12)
        else:
            E.press('A',4,12); E.press('A',4,12)
    print('monstros',mhp(),'grupo',bphp(),'pm',[E.r16(0x3C08+2*i) for i in range(3)],mode())
S.G.update(boss=boss,mhp=mhp,bphp=bphp)

# ---- lib18
import ctypes, zlib
def region(x0,y0,x1,y1):
    E.draw(); px=ctypes.string_at(E.l.bench_pixels(),256*224*4)
    return zlib.crc32(b''.join(px[(y*256+x0)*4:(y*256+x1)*4] for y in range(y0,y1)))
S.G.update(region=region)

# ---- lib19
def tent():
    j=islot('Tent')
    E.run(0,40); E.press('X',4,70); E.press('A',4,40)
    for i in range(j): E.press('DOWN',4,10)
    E.press('A',4,20); E.press('A',4,40); E.run(0,500)
    for k in range(3): E.press('B',4,30)
    E.run(0,60)
def save():
    E.run(0,40); E.press('X',4,70)
    for i in range(6): E.press('DOWN',4,10)
    E.press('A',4,50); E.press('A',4,40); E.press('A',4,90)
    for k in range(4): E.press('B',4,30)
    E.run(0,60)
S.G.update(tent=tent,save=save)
