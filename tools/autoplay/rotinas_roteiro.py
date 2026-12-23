def face_talk(tx,ty):
    # fala com o que estiver em (tx,ty): fica adjacente (ou a 2 passos, balcao), vira e aperta A
    x,y=pos()
    for d,(dx,dy,btn) in DIRS.items():
        pass
    m0=mapid()
    r=walk(lambda x,y: abs(x-tx)+abs(y-ty)==1)
    if r!='chegou': return r
    x,y=pos(); d=[k for k,(dx,dy,_) in DIRS.items() if (x+dx,y+dy)==(tx,ty)][0]
    E.run(DIRS[d][2],6); E.run(0,6); E.press('A',4,30)
    if idle(): return 'nada'
    return advance(8000)
def npcpos():
    # posicoes atuais dos objetos (RAM): $086A/$086D por objeto (29 bytes), em tiles*16
    out=[]
    for i in range(16,48):
        b=i*41
        fl=E.r8(0x0867+b)
        if fl&0x80: out.append((i,E.r16(0x086A+b)>>4,E.r16(0x086D+b)>>4))
    return out
S.G.update(face_talk=face_talk,npcpos=npcpos)
def advance(maxf=6000, btn='A'):
    f0=E.frames; dl=set()
    while E.frames-f0<maxf:
        E.run(0,30)
        if idle(): break
        E.run(btn,3); E.run(0,6); dl.add(E.r16(0xD0))
        if inbattle(): return 'batalha', sorted(dl)
    return 'ok' if idle() else 'ainda em evento', sorted(dl)
S.G.update(advance=advance)
def room(d,at):
    r=to(d,at=at); 
    if not idle(): advance()
    E.run(0,30); print('sala',d,at,r,pos(),npcpos()); sweep(); chestall()
def banon():
    print(npcpos())
S.G.update(room=room,banon=banon)
def order():
    chars=[(c,(E.r8(0x1850+c)>>3)&3) for c in range(16) if E.r8(0x1850+c)&7]
    return [c for c,_ in sorted(chars,key=lambda t:t[1])]
def refresh(): ORDER[:]=order()
def act(c, boss):
    P=lambda b,w=12: E.press(b,4,w)
    if c==14: P('DOWN'); P('A',16); P('A'); 
    elif c==4: P('DOWN'); P('A',16); P('A'); P('A')
    elif c==0 and boss and mp(0)>=4: P('DOWN'); P('A',30); P('DOWN',24); P('DOWN',24); P('DOWN',24); P('A',24); P('A')
    elif c==5 and boss: P('DOWN'); P('A',24); P('LEFT',8); P('RIGHT',8); P('LEFT',8); P('A',20)
    else: P('A'); P('A')
def fight(maxr=900, boss=None):
    boss=S.G.get('isboss',0) if boss is None else boss
    for i in range(maxr):
        if not inbattle(): break
        s=E.r8(0x62CA)
        c=ORDER[s] if s<len(ORDER) else 0
        act(c,boss)
    E.run(0,150)
    return i
S.G.update(order=order,refresh=refresh,fight=fight,act=act)
def mons():
    return [MONS[E.r16(0x2001+2*s)] for s in range(6) if E.r16(0x2001+2*s)<384 and E.r16(0x3C24+2*s)]
def ride(maxf=9000):
    f0=E.frames; n=0
    while E.frames-f0<maxf:
        if inbattle():
            m=mons(); b=any(x in ('Ultros',) for x in m)
            print('batalha q',E.frames,m,[hp(c) for c in ORDER])
            fight(boss=b); n+=1
            print('  fim',[hp(c) for c in ORDER],mode())
            if all(hp(c)[0]==0 for c in ORDER): return 'derrota'
            if b: return 'chefe vencido?'
            continue
        E.run('A',3); E.run(0,20)
    return 'tempo'
S.G.update(mons=mons,ride=ride)
def bhp(): return [E.r16(0x3BF4+2*s) for s in range(4)]
def fight(maxr=900, boss=None):
    boss=S.G.get('isboss',0) if boss is None else boss
    for i in range(maxr):
        if not inbattle(): break
        E.press('B',3,5); E.press('B',3,8)
        s=E.r8(0x62CA)
        c=ORDER[s] if s<len(ORDER) else 0
        act(c,boss)
    E.run(0,150)
    return i
S.G.update(bhp=bhp,fight=fight)
def ride(maxf=9000):
    f0=E.frames
    while E.frames-f0<maxf:
        if inbattle():
            m=mons(); print('batalha q',E.frames,m,[hp(c) for c in ORDER])
            if 'Ultros' in m: return 'ultros'
            fight(boss=False); print('  fim',bhp(),mode()); continue
        if mapid()==5: return 'gameover'
        E.run('A',3); E.run(0,20)
    return 'tempo'
def ub(turns=10):
    for i in range(turns):
        if not inbattle(): break
        fight(1,True)
    print('ultros',mhp()[0],'grupo',bhp(),'menu',E.r8(0x62CA),mode(),E.frames)
S.G.update(ride=ride,ub=ub)
import ctypes as _C
def menu_slot():
    E.draw(); px=_C.string_at(E.l.bench_pixels(),256*224*4)
    for y in range(155,212):
        n=0
        for x in range(100,170):
            i=(y*256+x)*4
            if px[i]>200 and px[i+1]>170 and px[i+2]<100: n+=1
        if n>3: return max(0,min(3,(y-160)//12))
    return None
def bfight(boss=False, maxf=20000, stop=None):
    f0=E.frames; idle_=0; acts=0
    while E.frames-f0<maxf and inbattle():
        s=menu_slot()
        if s is None:
            E.run(0,8); idle_+=1
            if idle_>12: E.press('B',3,6); E.press('A',3,10); idle_=0
            continue
        idle_=0
        c=ORDER[s] if s<len(ORDER) else 0
        act(c,boss); acts+=1
        if stop and acts>=stop: break
    if not inbattle(): E.run(0,150)
    return acts
S.G.update(menu_slot=menu_slot,bfight=bfight)
def act(c, boss):
    P=lambda b,w=14: E.press(b,4,w)
    E.run(0,10)
    if c==14: P('DOWN'); P('A',20); P('A')
    elif c==4: P('DOWN'); P('A',24); P('A',20); P('A')
    elif c==0 and boss and mp(0)>=4: P('DOWN'); P('A',30); P('DOWN',24); P('DOWN',24); P('DOWN',24); P('A',24); P('A')
    elif c==5 and boss: P('DOWN'); P('A',26); P('LEFT',10); P('RIGHT',10); P('LEFT',10); P('A',24); P('A')
    else: P('A',20); P('A')
    E.run(0,20)
S.G.update(act=act)
def story(maxf=30000, boss=False):
    f0=E.frames
    while E.frames-f0<maxf:
        if inbattle():
            refresh(); m=mons(); bfight(boss,20000)
            print('batalha',m,bhp(),E.frames)
            if mapid()==5: return 'gameover'
            continue
        if idle():
            E.run(0,60)
            if idle() and not inbattle(): return 'livre'
            continue
        E.run('A',3); E.run(0,14)
    return 'tempo'
S.G.update(story=story)
def estado(nome):
    """estado instantaneo no formato da pagina (zip com estado.state)"""
    import zipfile, ctypes as C
    L=E.l; L.bench_state_dump.restype=C.c_void_p
    b=C.string_at(L.bench_state_dump(), L.bench_state_size())
    p='/mnt/project-files/magitek/estados/ff6-estado-%s.zip'%nome
    z=zipfile.ZipFile(p,'w',zipfile.ZIP_STORED); z.writestr('estado.state',b); z.close()
    return len(b)
S.G.update(estado=estado)
def bmax(): return [E.r16(0x3C1C+2*s) for s in range(4)]
def inv_index(name):
    for j in range(256):
        it=E.r8(0x1869+j)
        if it!=0xFF and E.r8(0x1969+j) and ITEMS[it]==name: return j
def need_heal(frac=0.45):
    h,m=bhp(),bmax(); worst=None
    for s in range(len(ORDER)):
        if m[s] and h[s]<frac*m[s]:
            r=h[s]/m[s]
            if worst is None or r<worst[0]: worst=(r,s,h[s],m[s])
    return worst
def target(me,who):
    for k in range((who-me)%len(ORDER)): E.press('DOWN',4,14)
    E.press('A',4,20)
def use_battle(me,who,name):
    j=inv_index(name)
    if j is None: return False
    E.press('DOWN',4,18); E.press('DOWN',4,18); E.press('A',4,34)
    for k in range(j): E.press('DOWN',4,12)
    E.press('A',4,20); E.press('A',4,30); target(me,who); S.G['usou']=S.G.get('usou',[])+[(name,who,E.frames)]
    return True
def cure_battle(me,who):
    E.press('DOWN',4,18); E.press('A',4,34); E.press('A',4,30); target(me,who); S.G['usou']=S.G.get('usou',[])+[('Cure',who,E.frames)]
def try_heal(c,me):
    w=need_heal()
    if w is None or c==14: return False
    r,who,h,m=w
    if h==0: return use_battle(me,who,'Fenix Down')
    if c==0 and mp(0)>=5: cure_battle(me,who); return True
    if m-h>150 and inv_index('Potion') is not None: return use_battle(me,who,'Potion')
    return use_battle(me,who,'Tonic')
def bfight(boss=False, maxf=20000, stop=None):
    f0=E.frames; idle_=0; acts=0
    while E.frames-f0<maxf and inbattle():
        s=menu_slot()
        if s is None:
            E.run(0,8); idle_+=1
            if idle_>12: E.press('B',3,6); E.press('A',3,10); idle_=0
            continue
        idle_=0
        c=ORDER[s] if s<len(ORDER) else 0
        E.run(0,10)
        if try_heal(c,s): E.run(0,20)
        else: act(c,boss)
        acts+=1
        if stop and acts>=stop: break
    if not inbattle(): E.run(0,150)
    return acts
S.G.update(bmax=bmax,inv_index=inv_index,need_heal=need_heal,target=target,use_battle=use_battle,cure_battle=cure_battle,try_heal=try_heal,bfight=bfight)
def fight(maxr=0, boss=None):
    refresh(); return bfight(S.G.get('isboss',0) if boss is None else boss, 40000)
def lowhp(fr=0.45):
    return any(hp(c)[0]<fr*hp(c)[1] for c in ORDER)
S.G.update(fight=fight,lowhp=lowhp)
def go(dest,at=None):
    r=T(to,dest,at=at); 
    if not idle() and not inbattle(): advance()
    E.run(0,30); print('->',dest,r,'agora',mapid(),pos(), [hp(c)[0] for c in ORDER], E.frames); reach_q(); 
    print('  saidas', [(e[0],e[1],'->',e[4],e[5],e[6]) for e in exits()], 'trig', [(x,y) for x,y,e in triggers()])
S.G.update(go=go)
MAZE=[(111,25),(111,24),(110,24),(110,23),(109,23),(108,23),(107,23),(106,23),(106,22),(106,21),(106,20),(107,20),(108,20),(109,20),(109,19),(109,18),(109,17),(110,17),(111,17),(112,17),(112,18),(112,19),(112,20),(113,20),(113,21),(113,22),(113,23),(114,23),(115,23),(116,23),(116,22),(116,21),(116,20),(116,19),(116,18),(116,17),(116,16),(115,16),(114,16),(113,16),(112,16),(112,15),(112,14),(112,13),(111,13),(111,12),(111,11),(111,10)]
def follow(path):
    for t in path:
        x,y=pos()
        if (x,y)==t: continue
        d=[k for k,(dx,dy,_) in DIRS.items() if (x+dx,y+dy)==t]
        if not d: return 'fora %s %s'%((x,y),t)
        r=step(d[0]); E.run(0,24)
        S.G.setdefault("trace",[]).append((t,r,pos(),hex(evp())))
        if not idle(): 
            advance(3000)
        if inbattle() or mode()=='batalha': return 'batalha em %s'%(t,)
        if mapid()!=49: return 'mapa %d em %s'%(mapid(),t)
    return 'fim %s'%(pos(),)
S.G.update(follow=follow,MAZE=MAZE)
def tap(d):
    p0=pos(); E.run(DIRS[d][2],3); E.run(0,28)
    return 'ok' if pos()!=p0 else 'bloq'
def follow(path):
    for t in path:
        x,y=pos()
        if (x,y)==t: continue
        d=[k for k,(dx,dy,_) in DIRS.items() if (x+dx,y+dy)==t]
        if not d: return 'fora %s %s'%((x,y),t)
        r=tap(d[0])
        if not idle(): advance(3000)
        if inbattle() or mode()=='batalha': return 'batalha em %s'%(t,)
        if mapid()!=49: return 'mapa %d em %s'%(mapid(),t)
        if pos()!=t: return 'desvio %s queria %s'%(pos(),t)
    return 'fim %s'%(pos(),)
S.G.update(tap=tap,follow=follow)
def tap(d):
    p0=pos()
    for i in range(3):
        E.run(DIRS[d][2],6); E.run(0,26)
        if pos()!=p0: return 'ok'
    return 'bloq'
S.G.update(tap=tap)
def optimum(n=1):
    E.run(0,40); E.press('X',4,70); E.press('DOWN',4,12); E.press('DOWN',4,12); E.press('A',4,40)
    for i in range(n):
        if i: E.press('R',4,30)
        if i==0: E.press('A',4,40)
        E.press('RIGHT',4,12); E.press('A',4,40)
    for k in range(5): E.press('B',4,30)
    E.run(0,60)
S.G.update(optimum=optimum)
def go(dest,at=None):
    for k in range(3):
        blocked.clear(); r=T(to,dest,at=at)
        if str(r).startswith('sem caminho'): E.run(0,120); continue
        break
    if not idle() and not inbattle(): advance()
    E.run(0,30); print('->',dest,r,'agora',mapid(),pos(), [hp(c)[0] for c in ORDER], E.frames); reach_q(); 
    print('  saidas', [(e[0],e[1],'->',e[4],e[5],e[6]) for e in exits()])
S.G.update(go=go)
def go(dest,at=None):
    for k in range(3):
        blocked.clear(); S.G['avoid']={(x,y) for i,x,y in npcpos() if x or y}
        r=T(to,dest,at=at)
        if str(r).startswith('sem caminho'): E.run(0,120); continue
        break
    S.G['avoid']=set()
    if not idle() and not inbattle(): advance()
    E.run(0,30); print('->',dest,r,'agora',mapid(),pos(), [hp(c)[0] for c in ORDER], E.frames); reach_q(); 
    print('  saidas', [(e[0],e[1],'->',e[4],e[5],e[6]) for e in exits()])
S.G.update(go=go)
def bfs(sx,sy,goal):
    AV=S.G.get('avoid',set())
    t0=props(sx,sy)[0]; z0=(E.r8(0xB2)&3 or 3) if t0&4 else (t0&3 or 3)
    start=(sx,sy,z0)
    q=deque([start]); prev={start:None}
    while q:
        node=q.popleft(); x,y,z=node
        if goal(x,y):
            p=[]; c=node
            while prev[c]: c,d=prev[c][0],prev[c][1]; p.append(d)
            return p[::-1]
        a=props(x,y)[0]
        cand=[(d,x+dx,y+dy) for d,(dx,dy,_) in DIRS.items()]
        for d,sx_,ax,ay,bit in (('R',1,1,-1,0x40),('L',-1,-1,1,0x40),('L',-1,-1,-1,0x80),('R',1,1,1,0x80)):
            if (a&bit and (a&7)!=7) or (props(x+ax,y+ay)[0]&bit and (props(x+ax,y+ay)[0]&7)!=7 and (props(x+sx_,y)[0]&7)==7): cand.insert(0,(d,x+ax,y+ay))
        for d,nx,ny in cand:
            if not(0<=nx<256 and 0<=ny<256) or (mapid(),x,y,d) in blocked or ((nx,ny) in AV and not goal(nx,ny)): continue
            if (abs(nx-x)+abs(ny-y)==1 and not dirok(x,y,nx,ny,d)): continue
            b=props(nx,ny)[0]
            ok=True; nz=z
            if (b&7)==7: ok=False
            elif b&4: nz=z
            else:
                lv=b&3
                if lv in (1,2):
                    if not z&lv: ok=False
                    nz=lv
                else: nz=3 if lv==3 else z
            if not (ok or goal(nx,ny)): continue
            n=(nx,ny,nz)
            if n in prev: continue
            prev[n]=(node,d); q.append(n)
    return None
S.G.update(bfs=bfs)
def go(dest,at=None):
    for k in range(3):
        blocked.clear(); S.G['avoid']={(x,y) for i,x,y in npcpos() if x or y} if k==0 else set()
        r=T(to,dest,at=at)
        if str(r).startswith('sem caminho'): E.run(0,120); continue
        break
    S.G['avoid']=set()
    if not idle() and not inbattle(): advance()
    E.run(0,30); print('->',dest,r,'agora',mapid(),pos(), [hp(c)[0] for c in ORDER], E.frames); reach_q(); 
    print('  saidas', [(e[0],e[1],'->',e[4],e[5],e[6]) for e in exits()])
S.G.update(go=go)
def steal_fight(maxf=20000):
    t0=E.frames; n=0
    while mode()=='batalha' and E.frames-t0<maxf:
        if menu_slot() is not None:
            E.run(0,10)
            if bhp()[0]<90 and inv_index('Tonic') is not None:
                use_battle(0,0,'Tonic'); continue
            E.press('DOWN',4,10); E.press('A',4,20); E.press('A',4,30); n+=1
        else:
            E.press('A',2,6)
    return n, mode()
S.G.update(steal_fight=steal_fight)
def steal_fight(maxf=20000):
    t0=E.frames; n=0; w=0
    while mode()=='batalha' and E.frames-t0<maxf:
        if menu_slot() is not None:
            w=0; E.run(0,10)
            E.press('DOWN',4,12); E.press('A',4,24); E.press('A',4,60); n+=1
        else:
            E.run(0,8); w+=1
            if w>30: E.press('A',3,10); w=0
    return n, mode()
S.G.update(steal_fight=steal_fight)
def look(): print('mapa',mapid(),pos(),'npcs',[(i,x,y) for i,x,y in npcpos() if x or y]); view()
S.G.update(look=look)
def step(d):
    m0=mapid(); p0=pos(); btn=DIRS[d][2]
    for i in range(40):
        E.run(btn,1)
        if mapid()!=m0: return 'mapa'
        if pos()!=p0: break
        if not idle(): return 'evento'
    else: return 'bloq'
    E.run(btn,1)
    for i in range(30):
        p=pos(); E.run(0,6)
        if mapid()!=m0 or not idle(): break
        if pos()==p: break
    return 'ok'
S.G.update(step=step)
def step(d):
    m0=mapid(); p0=pos(); btn=DIRS[d][2]
    for i in range(40):
        E.run(btn,1)
        if mapid()!=m0: return 'mapa'
        if pos()!=p0: break
        if not idle(): return 'evento'
    else: return 'bloq'
    E.run(btn,1)
    st=0; p=pos()
    for i in range(60):
        E.run(0,1); st+=1
        if pos()!=p: p=pos(); st=0
        if st>=14 or mapid()!=m0 or not idle(): break
    return 'ok'
S.G.update(step=step)
def walk(goal, maxsteps=300):
    m0=mapid()
    for n in range(maxsteps):
        x,y=pos()
        if goal(x,y): return 'chegou'
        p=bfs(x,y,goal)
        if not p:
            E.run(0,60)
            if inbattle(): fight(); continue
            return 'sem caminho de %d,%d'%(x,y)
        r=step(p[0])
        if mapid()!=m0: E.run(0,100); return 'mapa %d pos %s'%(mapid(),pos())
        if inbattle() or mode()=='batalha':
            if S.G.get('manual'): return 'batalha'
            fight(); continue
        if r=='bloq': blocked.add((m0,x,y,p[0])); E.run(0,20); continue
        if r=='evento' or not idle(): return 'evento'
    return 'limite'
S.G.update(walk=walk)
def try_heal(c,me):
    w=need_heal()
    if w is None or c==14: return False
    r,who,h,m=w
    if c==6:
        if h>0 and mp(6)>=5:
            E.press('DOWN',4,18); E.press('DOWN',4,18); E.press('A',4,34); E.press('A',4,30); target(me,who)
            S.G['usou']=S.G.get('usou',[])+[('Cure',who,E.frames)]; return True
        return False
    if c==1: return False
    if h==0: return use_battle(me,who,'Fenix Down')
    if c==0 and mp(0)>=5: cure_battle(me,who); return True
    if m-h>150 and inv_index('Potion') is not None: return use_battle(me,who,'Potion')
    return use_battle(me,who,'Tonic')
def act(c, boss):
    P=lambda b,w=14: E.press(b,4,w)
    E.run(0,10)
    if c==14: P('DOWN'); P('A',20); P('A')
    elif c==4: P('DOWN'); P('A',24); P('A',20); P('A')
    elif c==6 and boss: P('DOWN',18); P('A',30)
    elif c==0 and boss and mp(0)>=4: P('DOWN'); P('A',30); P('DOWN',24); P('DOWN',24); P('DOWN',24); P('A',24); P('A')
    elif c==5 and boss: P('DOWN'); P('A',26); P('LEFT',10); P('RIGHT',10); P('LEFT',10); P('A',24); P('A')
    else: P('A',20); P('A')
    E.run(0,20)
S.G.update(act=act,try_heal=try_heal)
def walk(goal, maxsteps=500):
    m0=mapid()
    for n in range(maxsteps):
        x,y=pos()
        if goal(x,y): return 'chegou'
        p=bfs(x,y,goal)
        if not p:
            E.run(0,60)
            if mode()=='batalha': refresh(); bfight(False,30000); E.run(0,200); continue
            return 'sem caminho de %d,%d'%(x,y)
        r=step(p[0])
        if r=='evento' or not idle():
            for k in range(30):
                if mode()=='batalha' or idle(): break
                E.run(0,8)
        if mode()=='batalha':
            if S.G.get('manual'): return 'batalha'
            refresh(); bfight(False,30000); E.run(0,200); continue
        if mapid()!=m0: E.run(0,100); return 'mapa %d pos %s'%(mapid(),pos())
        if r=='bloq': blocked.add((m0,x,y,p[0])); E.run(0,20); continue
        if not idle(): return 'evento'
    return 'limite'
def go_to(dest,at=None):
    for k in range(4):
        if mapid()==dest: break
        blocked.clear(); go(dest,at); E.run(0,100)
        if mode()=='batalha': refresh(); bfight(False,30000); E.run(0,200)
    return mapid()==dest
S.G.update(walk=walk, go_to=go_to)
def scene(maxf=60000):
    f0=E.frames; st=0
    while E.frames-f0<maxf:
        if mode()=='batalha':
            refresh(); m=mons(); bfight(False,30000); E.run(0,200); print('batalha',m,bhp(),E.frames)
            continue
        if idle():
            E.run(0,40)
            if idle() and mode()!='batalha': return 'livre'
            continue
        if evp()==0x8F0000: E.run(0,60); E.press('START',4,120); continue
        E.run('A',3); E.run(0,20)
    return 'tempo'
def gotrig(x,y):
    blocked.clear(); r=goto(x,y); print('->',(x,y),r,pos(),mapid(), scene()); refresh(); print(' grupo',ORDER,pos(),mapid())
S.G.update(scene=scene,gotrig=gotrig)

# itens em batalha: o inventario da batalha fica em $2686 (5 bytes por item)
def inv_index(name):
    ids={'Tonic':0xE8,'Potion':0xE9,'X-Potion':0xEA,'Fenix Down':0xF0,'Elixir':0xEE}
    for i in range(256):
        if E.r8(0x2686+5*i)==ids.get(name) and E.r8(0x2686+5*i+3)>0: return i
    return None
def use_battle(me,who,name):
    j=inv_index(name)
    if j is None: return False
    E.press('DOWN',4,18); E.press('DOWN',4,18); E.press('A',4,34)
    for k in range(70): E.press('UP',2,4)
    E.press('DOWN',4,20)
    for k in range(j): E.press('DOWN',4,12)
    E.press('A',4,20); E.press('A',4,30); target(me,who); S.G['usou']=S.G.get('usou',[])+[(name,who,E.frames)]
    return True
def try_heal(c,me):
    w=need_heal()
    if w is None or c==14: return False
    r,who,h,m=w
    if c==6:
        if h>0 and mp(6)>=5:
            E.press('DOWN',4,18); E.press('DOWN',4,18); E.press('A',4,34); E.press('A',4,30); target(me,who)
            S.G['usou']=S.G.get('usou',[])+[('Cure',who,E.frames)]; return True
        return False
    if c==1: return False
    if h==0: return use_battle(me,who,'Fenix Down')
    if c==0 and mp(0)>=5: cure_battle(me,who); return True
    if m-h>120 and inv_index('Potion') is not None: return use_battle(me,who,'Potion')
    if inv_index('Tonic') is not None: return use_battle(me,who,'Tonic')
    if r<0.25 and inv_index('X-Potion') is not None: return use_battle(me,who,'X-Potion')
    return False
S.G.update(inv_index=inv_index,use_battle=use_battle,try_heal=try_heal)

# na armadura Magitek: comando -> lista de raios -> alvo
_act0=S.G.get('_act0') or act
def act(c,boss):
    if not S.G.get('mtk'): return _act0(c,boss)
    P=lambda b,w=14: E.press(b,4,w)
    w=need_heal()
    P('A',30)
    if w is not None and w[2]>0: P('DOWN',18); P('DOWN',18)
    P('A',24); P('A'); E.run(0,20)
_th0=S.G.get('_th0') or try_heal
def try_heal(c,me):
    if S.G.get('mtk'): return False
    return _th0(c,me)
S.G.update(act=act,_act0=_act0,try_heal=try_heal,_th0=_th0)

# floresta/trem: ir ate a saida e descrever o mapa novo
def nx(x,y):
    blocked.clear(); r=walk(lambda a,b:(a,b)==(x,y)); E.run(0,40); s=scene(30000); refresh(); look()
    print('->',(x,y),r,s,'mapa',mapid(),pos(),ORDER,[hp(c)[0] for c in ORDER])
    print(' saidas',[(e[0],e[1],'->',e[4],e[5],e[6]) for e in exits()],' trig',[(a,b) for a,b,e in triggers()])
S.G.update(nx=nx)

_nx0=nx
def nx(x,y):
    S.G['avoid']={(e[0],e[1]) for e in exits()}-{(x,y)}
    try: _nx0(x,y)
    finally: S.G['avoid']=set()
S.G.update(nx=nx)

def lw(n=30,d='LEFT'):
    m=mapid()
    for k in range(n):
        E.press(d,16,8)
        if not idle() or mapid()!=m: break
    E.run(0,30)
    s=scene(60000); refresh(); look()
    print('lw',mapid(),pos(),s,[hp(c)[0] for c in ORDER],[(x,y) for x,y,e in triggers()])
S.G.update(lw=lw)

_act1=S.G.get('_act1') or act
def act(c,boss):
    if not S.G.get('gt'): return _act1(c,boss)
    P=lambda b,w=14: E.press(b,4,w)
    E.run(0,10)
    if c==5: P('DOWN'); P('A',30); P('LEFT',8); P('RIGHT',8); P('LEFT',8); P('A',24); P('A')
    elif c==2: P('DOWN'); P('A',60); P('A',20)
    else: P('A',20); P('A')
    E.run(0,20)
S.G.update(act=act,_act1=_act1)

def bossfight(maxf=60000):
    f0=E.frames; calm=0
    while E.frames-f0<maxf:
        if mode()=='batalha': refresh(); bfight(True,3000); calm=0; E.run(0,20)
        elif idle():
            calm+=1; E.run(0,40)
            if calm>8: break
        else: calm=0; E.run('A',3); E.run(0,30)
    print('boss fim',mapid(),pos(),mode(),bhp(),E.frames)
S.G.update(bossfight=bossfight)

def gau_hunt(maxb=12):
    refresh()
    dirs=['D','U']
    for b in range(maxb):
        # andar na Veldt ate ter batalha
        for k in range(60):
            if mode()=='batalha': break
            d=['DOWN','UP','LEFT','RIGHT'][(k//3)%2 + (2 if b%2 else 0)]
            E.press(d,20,2)
        if mode()!='batalha': return 'sem batalha'
        E.run(0,200); refresh()
        t0=E.frames; seen=0
        while mode()=='batalha' and E.frames-t0<20000:
            if mons():
                s=menu_slot()
                if s is None: E.run(0,10)
                else: act(ORDER[s],False)
                continue
            # sem monstros: se o menu voltar, o Gau apareceu
            if menu_slot() is not None: return 'GAU'
            E.run(0,20); seen+=1
            if seen%12==0: E.press('A',4,20)
        print('batalha',b+1,'fim',[hp(c)[0] for c in ORDER],E.frames); E.run(0,200)
    return 'limite'
S.G.update(gau_hunt=gau_hunt)

# Gau (11): so defende (direita mostra Def.)
_act2=S.G.get('_act2') or act
def act(c,boss):
    if c==11:
        E.press('RIGHT',4,16); E.press('A',4,20); E.run(0,20); return
    return _act2(c,boss)
S.G.update(act=act,_act2=_act2)

_th3=S.G.get('_th3') or try_heal
def try_heal(c,me):
    if c==11: return False
    return _th3(c,me)
def use_battle(me,who,name):
    j=inv_index(name)
    if j is None: return False
    E.press('DOWN',4,18); E.press('DOWN',4,18); E.press('A',4,34)
    for k in range(40): E.press('UP',2,3)
    E.press('DOWN',4,14)
    for k in range(j): E.press('DOWN',4,8)
    E.press('A',4,16); E.press('A',4,24); target(me,who); S.G['usou']=S.G.get('usou',[])+[(name,who,E.frames)]
    return True
S.G.update(try_heal=try_heal,_th3=_th3,use_battle=use_battle)
