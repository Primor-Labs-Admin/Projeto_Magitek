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
    import os; p=os.environ.get('AP_ESTADOS','/mnt/project-files/magitek/estados')+'/ff6-estado-%s.zip'%nome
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
    if inv_index('Elixir') is not None and r<0.4: return use_battle(me,who,'Elixir')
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

def order():
    g=E.r8(0x1A6D)
    m=[(E.r8(0x1850+c)>>3&3,c) for c in range(16) if E.r8(0x1850+c)&7==g and E.r8(0x1850+c)&0x40]
    return [c for _,c in sorted(m)]
def refresh(): ORDER[:]=order()
S.G.update(order=order,refresh=refresh)

def narshe(maxn=25, goal=None):
    goal=goal or (lambda a,b:(a,b) in ((19,36),(18,37),(20,37),(19,38)))
    for n in range(maxn):
        E.run(0,30)
        if mapid()!=22: return 'saiu do mapa %d'%mapid()
        if mode()=='batalha':
            refresh(); m=mons(); bfight(any('Kefka' in x for x in m),40000); E.run(0,240); print('batalha',ORDER,m,[hp(c)[0] for c in ORDER],E.frames); continue
        if not idle(): E.run('A',3); E.run(0,20); continue
        k=[(x,y) for i,x,y in npcpos() if i==16]
        blocked.clear(); refresh()
        r=walk(goal,8)
        if r=='chegou' and k:
            x,y=pos(); d='DOWN' if k[0][1]>y else 'UP' if k[0][1]<y else 'RIGHT' if k[0][0]>x else 'LEFT'
            E.press(d,8,10); E.press('A',4,40)
        print('passo',n,r,pos(),k,E.r8(0x1A6D),flush=True)
    return 'continua'
S.G.update(narshe=narshe)

def act(c,boss):
    if c==11:
        E.press('A',4,30); E.press('A',4,30); E.run(0,20); return
    return _act2(c,boss)
S.G.update(act=act)

def act(c,boss):
    if c==11:
        E.press('A',4,30); E.press('A',4,30); E.run(0,20); return
    return _act2(c,boss)
def go2(goal,maxn=80):
    for n in range(maxn):
        if mapid()!=22: return 'fim %d'%mapid()
        S.G.setdefault('rastro',[]).append((E.frames,E.r8(0x1A6D),pos(),idle(),mode(),[(n,x,y) for n,x,y in npcpos() if 16<n<40 and y<=10]))
        if mode()=='batalha':
            refresh(); m=mons(); bfight(any('Kefka' in x for x in m),40000); E.run(0,240)
            print('batalha',ORDER,m,[hp(c)[0] for c in ORDER],E.frames,flush=True); continue
        if not idle(): E.run('A',3); E.run(0,12); continue
        if S.G.get('grp') and E.r8(0x1A6D)!=S.G['grp']: return 'limite outro grupo'
        x,y=pos()
        if goal(x,y): return 'chegou'
        S.G['avoid']=set(); blocked.clear()
        p=bfs(x,y,goal); S.G['avoid']=set()
        if not p: E.run(0,30); continue
        for d in p[:4]:
            E.press(DIRS[d][2],16,2)
            if mode()=='batalha' or not idle(): break
    return 'limite %s'%(pos(),)
S.G.update(act=act,go2=go2)

def go2(goal,budget=4000):
    f0=E.frames; log=[]
    while E.frames-f0<budget:
        if mapid()!=22: return 'fim %d'%mapid()
        S.G.setdefault('rastro',[]).append((E.frames,E.r8(0x1A6D),pos(),idle(),mode(),[(n,x,y) for n,x,y in npcpos() if 16<n<40 and y<=10]))
        if mode()=='batalha':
            refresh(); m=mons(); bfight(any('Kefka' in x for x in m),6000); E.run(0,240)
            print('batalha',ORDER,m,[hp(c)[0] for c in ORDER],E.frames,'quem',S.G.get('quem'),'soldados perto',[(n,x,y) for n,x,y in npcpos() if 16<n<40 and 5<y<12]); return 'batalha'
        if not idle(): E.run('A',3); E.run(0,12); continue
        if S.G.get('grp') and E.r8(0x1A6D)!=S.G['grp']: return 'limite outro grupo'
        x,y=pos()
        if goal(x,y): return 'chegou'
        blocked.clear(); p=bfs(x,y,goal)
        if not p: E.run(0,30); continue
        for d in p[:4]:
            E.press(DIRS[d][2],16,2)
            if mode()=='batalha' or not idle(): break
    return 'limite %s'%(pos(),)
S.G.update(go2=go2)

def war(frames=12000):
    G=lambda a,b:(a,b) in ((19,36),(18,37),(20,37),(19,38))
    f0=E.frames
    while E.frames-f0<frames and mapid()==22:
        if idle() and mode()!='batalha' and E.r8(0x1A6D)!=1:
            E.press('Y',4,60); continue
        r=go2(G,800)
        if r!='batalha' and not r.startswith('limite'): break
        print(E.frames-f0,r,pos(),E.r8(0x1A6D),[hp(c)[0] for c in (0,4,5,6,1,2,11)])
    print(mapid(),pos(),mode(),npcpos()[:3])
S.G.update(war=war)

def act(c,boss):
    if c==11:
        E.press('A',4,40); E.press('A',4,40); E.run(0,20); return
    return _act2(c,boss)
def go3(goal,budget=1500,av=2):
    f0=E.frames
    while E.frames-f0<budget:
        if mapid()!=22: return 'fim %d'%mapid()
        S.G.setdefault('rastro',[]).append((E.frames,E.r8(0x1A6D),pos(),idle(),mode(),[(n,x,y) for n,x,y in npcpos() if 16<n<40 and y<=10]))
        if mode()=='batalha':
            refresh(); m=mons(); 
            f1=E.frames
            while mode()=='batalha' and E.frames-f1<20000:
                bfight(any('Kefka' in x for x in m),3000); E.run(0,120)
            print('batalha',ORDER,m,[hp(c)[0] for c in ORDER],E.frames,'quem',S.G.get('quem'),'soldados perto',[(n,x,y) for n,x,y in npcpos() if 16<n<40 and 5<y<12]); return 'batalha'
        if not idle(): E.run('A',3); E.run(0,12); continue
        if S.G.get('grp') and E.r8(0x1A6D)!=S.G['grp']: return 'limite outro grupo'
        x,y=pos()
        if goal(x,y): return 'chegou'
        sold=[(a,b) for i,a,b in npcpos() if i not in (16,37) and 8<b<36]
        p=None
        for r in range(av,-1,-1):
            S.G['avoid']={(a+dx,b+dy) for a,b in sold for dx in range(-r,r+1) for dy in range(-r,r+1) if abs(dx)+abs(dy)<=r}-{(x,y)}
            blocked.clear(); p=bfs(x,y,goal)
            if p: break
        S.G['avoid']=set()
        if not p: E.run(0,30); continue
        for d in p[:2]:
            E.press(DIRS[d][2],16,2)
            if mode()=='batalha' or not idle(): break
    return 'limite %s'%(pos(),)
def war2_(frames=8000):
    G=lambda a,b:(a,b) in ((19,36),(18,37),(20,37),(19,38))
    f0=E.frames
    while E.frames-f0<frames and mapid()==22:
        if idle() and mode()!='batalha' and E.r8(0x1A6D)!=1:
            E.press('Y',4,60); continue
        S.G['grp']=1; r=go3(G,600); S.G['grp']=None
        print(E.frames-f0,r,pos(),E.r8(0x1A6D),[hp(c)[0] for c in (0,4,5,6,1,2,11)])
        if r!='batalha' and not r.startswith('limite'): break
    print(mapid(),pos(),mode(),npcpos()[:4])
S.G.update(act=act,go3=go3,war2_=war2_)

def act(c,boss):
    if c==11:
        E.press('RIGHT',4,20); E.press('A',4,30); E.run(0,20); return
    return _act2(c,boss)
S.G.update(act=act)

def try_heal(c,me):
    w=need_heal()
    if w is None or c not in (0,6): return False
    r,who,h,m=w
    if h==0 or mp(c)<5: return False
    if c==6: E.press('DOWN',4,18); E.press('DOWN',4,18)
    else: E.press('DOWN',4,18)
    E.press('A',4,34); E.press('A',4,30); target(me,who); return True
S.G.update(try_heal=try_heal)

def curar():
    refresh()
    for i,c in enumerate(ORDER):
        h,m=hp(c)
        if h==0 and islot('Fenix Down') is not None: use('Fenix Down',i)
        h,m=hp(c)
        if h<0.7*m:
            if m-h>150 and islot('Potion') is not None: use('Potion',i)
            elif islot('Tonic') is not None: use('Tonic',i,max(1,(m-h)//60))
def lineup(g1,g2,g3):
    def P(b): E.press(b,4,14)
    def place(col,g,i):
        for k in range(12): P('LEFT')
        for k in range(col): P('RIGHT')
        P('A'); P('DOWN'); P('DOWN')
        for k in range(12): P('LEFT')
        for k in range(2*g+i%2): P('RIGHT')
        if i//2: P('DOWN')
        P('A')
        for k in range(3): P('UP')
    cols={0:0,1:1,2:2,4:3,5:4,6:5,11:6}
    for g,L in enumerate((g1,g2,g3)):
        for i,c in enumerate(L): place(cols[c],g,i)
    E.press('START',4,120); E.run(0,200); print(scene(30000), mapid(), pos())
def mv(tx,ty,budget=600):
    r=go3(lambda a,b:(a,b)==(tx,ty),budget,av=0); print(E.r8(0x1A6D),r,pos(),mode())
def guard():
    E.press('Y',4,60); mv(21,7); E.press('Y',4,60); mv(20,8); E.press('Y',4,60); print('ativo',E.r8(0x1A6D),pos())
def war3_(frames=8000):
    G=lambda a,b:(a,b) in ((19,36),(18,37),(20,37),(19,38))
    f0=E.frames
    while E.frames-f0<frames and mapid()==22:
        if idle() and mode()!='batalha' and E.r8(0x1A6D)!=1:
            E.press('Y',4,60); continue
        if idle() and mode()!='batalha': cura_todos(); curar()
        S.G['grp']=1; r=go3(G,600); S.G['grp']=None
        print(E.frames-f0,r,pos(),E.r8(0x1A6D),[hp(c)[0] for c in (0,1,2,4,5,6,11)])
        if r=='chegou':
            k=[(x,y) for i,x,y in npcpos() if i==16][0]; x,y=pos()
            d='DOWN' if k[1]>y else 'UP' if k[1]<y else 'RIGHT' if k[0]>x else 'LEFT'
            E.press(d,8,10); E.press('A',4,60)
        elif r!='batalha' and not r.startswith('limite'): break
    print(mapid(),pos(),mode(),npcpos()[:4])
S.G.update(curar=curar,lineup=lineup,mv=mv,guard=guard,war3_=war3_)

def bfight(boss=False, maxf=20000, stop=None):
    f0=E.frames; idle_=0; acts=0
    while E.frames-f0<maxf and inbattle():
        s=menu_slot()
        if s is None:
            E.run(0,8); idle_+=1
            if idle_%40==0: E.press('A',3,10)
            if idle_%150==0: E.press('B',3,10); E.press('B',3,10)
            continue
        idle_=0
        c=ORDER[s] if s<len(ORDER) else 0
        E.run(0,6)
        if try_heal(c,s): E.run(0,20)
        else: act(c,boss)
        acts+=1
        if acts%25==0: E.press('B',3,10); E.press('B',3,10); E.press('UP',3,10); E.press('UP',3,10)
        if stop and acts>=stop: break
    if not inbattle(): E.run(0,150)
    return acts
S.G.update(bfight=bfight)

def try_heal(c,me):
    w=need_heal(0.5)
    if w is None or c==11: return False
    r,who,h,m=w
    if h==0:
        if inv_index('Fenix Down') is not None: return use_battle(me,who,'Fenix Down')
        return False
    if c in (0,6) and mp(c)>=5:
        if c==6: E.press('DOWN',4,18); E.press('DOWN',4,18)
        else: E.press('DOWN',4,18)
        E.press('A',4,34); E.press('A',4,30); target(me,who); return True
    if inv_index('Potion') is not None: return use_battle(me,who,'Potion')
    if inv_index('Tonic') is not None: return use_battle(me,who,'Tonic')
    if inv_index('Elixir') is not None and r<0.4: return use_battle(me,who,'Elixir')
    return False
S.G.update(try_heal=try_heal)

def fileiras():
    refresh()
    want=[i for i,c in enumerate(ORDER) if c!=2 and not E.r8(0x1850+c)&0x20]
    if want:
        E.press('X',4,90); E.press('LEFT',4,20)
        for k in range(4): E.press('UP',4,10)
        at=0
        for i in want:
            while at<i: E.press('DOWN',4,14); at+=1
            E.press('A',4,20); E.press('A',4,30)
        for k in range(3): E.press('B',4,30)
        E.run(0,40)
    print(ORDER,[hex(E.r8(0x1850+c)) for c in ORDER])
def all_back():
    for k in range(3):
        fileiras(); E.press('Y',4,60)
S.G.update(fileiras=fileiras,all_back=all_back)

def bfight(boss=False, maxf=20000, stop=None):
    f0=E.frames; idle_=0; acts=0
    while E.frames-f0<maxf and inbattle():
        s=menu_slot()
        if s is None:
            E.run(0,8); idle_+=1
            if idle_%40==0: E.press('A',3,10)
            if idle_%150==0: E.press('B',3,10); E.press('B',3,10)
            continue
        idle_=0
        c=ORDER[s] if s<len(ORDER) else 0
        E.press('B',3,5); E.press('B',3,8)
        s2=menu_slot()
        if s2 is None: continue
        c=ORDER[s2] if s2<len(ORDER) else 0
        if try_heal(c,s2): E.run(0,20)
        else: act(c,boss)
        acts+=1
        if stop and acts>=stop: break
    if not inbattle(): E.run(0,150)
    return acts
S.G.update(bfight=bfight)

def sel(s,k):
    # cursor do menu de batalha do slot s esta em $890F+s (0=Fight,1=habilidade,2=Magic,3=Item)
    for i in range(6):
        if E.r8(0x890F+s)==k: return True
        E.press('DOWN',3,8)
    return False
def use_battle(me,who,name):
    j=inv_index(name)
    if j is None or not sel(me,3): return False
    E.press('A',4,34)
    for k in range(40): E.press('UP',2,3)
    E.press('DOWN',4,14)
    for k in range(j): E.press('DOWN',4,8)
    E.press('A',4,16); E.press('A',4,24); target(me,who); S.G['usou']=S.G.get('usou',[])+[(name,who,E.frames)]
    return True
def try_heal(c,me):
    w=need_heal(0.5)
    if w is None or c==11: return False
    r,who,h,m=w
    if h==0: return use_battle(me,who,'Fenix Down') if inv_index('Fenix Down') is not None else False
    if c in (0,6) and E.r16(0x3C08+2*me)>=5 and sel(me,2):
        E.press('A',4,34); E.press('A',4,30); target(me,who); return True
    if inv_index('Potion') is not None: return use_battle(me,who,'Potion')
    if inv_index('Tonic') is not None: return use_battle(me,who,'Tonic')
    if inv_index('Elixir') is not None and r<0.4: return use_battle(me,who,'Elixir')
    return False
def act(c,boss):
    if menu_slot() is None: return
    s=E.r8(0x62CA)&3
    P=lambda b,w=14: E.press(b,4,w)
    if c==11:                                            # Rage: primeiro da lista
        sel(s,0); P('A',30)
        for k in range(12): E.press('UP',2,3)
        P('A',20); P('A')
    elif c==4: sel(s,1); P('A',24); P('A',20); P('A')          # Tools: AutoCrossbow
    elif c==5: sel(s,1); P('A',30); P('LEFT',8); P('RIGHT',8); P('LEFT',8); P('A',24); P('A')  # Pummel

    elif c==2: sel(s,1); P('A',60); P('A',20)        # SwdTech
    else: sel(s,0); P('A',20); P('A')
    E.run(0,20)
def bfight(boss=False, maxf=20000, stop=None):
    f0=E.frames; idle_=0; acts=0
    while E.frames-f0<maxf and inbattle():
        s=menu_slot()
        if s is None:
            E.run(0,8); idle_+=1
            if idle_%60==0: E.press('B',3,10); E.press('B',3,10)
            if (idle_%4==3 and (not any(mhp()) or all(E.r16(0x3BF4+2*i) in (0,65535) for i in range(4)))) or idle_%90==89: E.press("A",3,10)
            continue
        idle_=0
        c=ORDER[s] if s<len(ORDER) else 0
        if not try_heal(c,s): act(c,boss)
        else: E.run(0,20)
        acts+=1
        if stop and acts>=stop: break
    if not inbattle(): E.run(0,150)
    return acts
S.G.update(sel=sel,use_battle=use_battle,try_heal=try_heal,act=act,bfight=bfight)

def target(me,who):
    pres=[s for s in range(4) if E.r8(0x3ED8+2*s)!=255]
    if me in pres and who in pres:
        for k in range((pres.index(who)-pres.index(me))%len(pres)): E.press('DOWN',4,14)
    E.press('A',4,20)
def bfight(boss=False, maxf=20000, stop=None):
    f0=E.frames; idle_=0; acts=0
    while E.frames-f0<maxf and inbattle():
        if menu_slot() is None:
            E.run(0,8); idle_+=1
            if idle_%60==0: E.press('B',3,10); E.press('B',3,10)
            if (idle_%4==3 and (not any(mhp()) or all(E.r16(0x3BF4+2*i) in (0,65535) for i in range(4)))) or idle_%90==89: E.press('A',3,10)
            continue
        idle_=0
        ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; S.G["quem"]=list(ORDER)
        s=E.r8(0x62CA)&3; c=ORDER[s]
        if c==255: E.press('B',3,10); continue
        if not try_heal(c,s): act(c,boss)
        else: E.run(0,20)
        acts+=1
        if stop and acts>=stop: break
    if not inbattle(): E.run(0,150); refresh()
    return acts
S.G.update(target=target,bfight=bfight)

def cura_todos():
    def precisa(): return any(hp(c)[0]<0.7*hp(c)[1] for c in (0,1,2,4,5,6,11)) and any(islot(n) is not None for n in ('Potion','Tonic'))
    if precisa():
        for k in range(3):
            E.press('Y',4,60); curar()
    for k in range(3):
        if E.r8(0x1A6D)!=1: E.press('Y',4,60)
    refresh()
S.G.update(cura_todos=cura_todos)

def cura_magica():
    refresh()
    def baixo(t): return 0<hp(t)[0]<0.75*hp(t)[1]
    for i,c in enumerate(ORDER):
        if c not in (0,6) or hp(c)[0]==0 or mp(c)<5 or not any(baixo(t) for t in ORDER) or not idle() or mode()=="batalha": continue
        E.press('X',4,90)
        pass
        E.press('DOWN',4,20); E.press('A',4,40)        # Skills
        for k in range(i): E.press('DOWN',4,16)
        E.press('A',4,60); E.press('A',4,60); E.press('A',4,60)   # quem, Magic, Cure
        at=0
        for j,t in enumerate(ORDER):
            if not baixo(t): continue
            while at<j: E.press('DOWN',4,16); at+=1
            for k in range(6):
                if not baixo(t) or mp(c)<5: break
                E.press('A',4,70)
        for k in range(6): E.press('B',4,40)
        E.run(0,40)
def cura_todos():
    def precisa(): return any(0<hp(c)[0]<0.75*hp(c)[1] for c in (0,1,2,4,5,6,11))
    if precisa():
        for k in range(3):
            E.press('Y',4,60); cura_magica(); curar()
    for k in range(3):
        if E.r8(0x1A6D)!=1: E.press('Y',4,60)
    refresh()
S.G.update(cura_todos=cura_todos,cura_magica=cura_magica)

def cura_todos():
    def baixo(c): return 0<hp(c)[0]<0.5*hp(c)[1]
    if any(baixo(c) for c in (0,1,2,4,5,6,11)) and idle() and mode()!='batalha':
        lugar={2:(18,14),3:(23,12)}
        for k in range(3):
            E.press('Y',4,60)
            g=E.r8(0x1A6D)
            if not idle() or mode()=='batalha': break
            refresh()
            if any(baixo(c) for c in ORDER):
                p=pos(); cura_magica(); curar()
                if g in lugar and pos()!=lugar[g]: print('grupo',g,'saiu do lugar',p,pos()); mv(*lugar[g])
    for k in range(3):
        if E.r8(0x1A6D)!=1 and idle(): E.press('Y',4,60)
    refresh()
S.G.update(cura_todos=cura_todos)

def ir(g,tgt,vezes=30):
    for k in range(vezes):
        if mapid()!=22: return 'fim'
        for i in range(3):
            if idle() and mode()!='batalha' and E.r8(0x1A6D)!=g: E.press('Y',4,60)
        S.G['grp']=g; r=go3(lambda a,b:(a,b)==tgt,900,av=1); S.G['grp']=None
        E.run(0,60)
        if r=='chegou' and E.r8(0x1A6D)==g: print('grupo',g,'em',pos()); return 'ok'
    print('grupo',g,'parou em',pos(),r)
S.G.update(ir=ir)

_bf=bfight
def bfight(boss=False,maxf=20000,stop=None):
    # guarda o ultimo estado da luta (quem, PV, inimigos) para saber como terminou
    m=mons(); t0=E.frames
    n=_bf(boss,min(maxf,600),stop)
    while not stop and inbattle() and E.frames-t0<maxf:
        S.G['ultima']=([E.r8(0x3ED8+2*i) for i in range(4)],[E.r16(0x3BF4+2*i) for i in range(4)],mhp(),m,E.frames)
        n+=_bf(boss,600,stop)
    if not inbattle(): S.G.setdefault('lutas',[]).append(S.G.get('ultima'))
    return n
S.G.update(bfight=bfight)

def rapido(tgt,lim=900):
    # anda o grupo ativo sem checagens demoradas; para se comecar luta
    f0=E.frames
    while E.frames-f0<lim:
        x,y=pos()
        if (x,y)==tgt: return 'ok'
        blocked.clear(); p=bfs(x,y,lambda a,b:(a,b)==tgt)
        if not p: return 'sem caminho %s'%(pos(),)
        for d in p[:4]:
            E.press(DIRS[d][2],16,1)
        if pos()==(x,y):
            if mode()=='batalha': return 'batalha'
            E.run(0,8)
    return 'limite %s'%(pos(),)
S.G.update(rapido=rapido)

def vai(g):
    for i in range(4):
        if E.r8(0x1A6D)==g: break
        E.press('Y',3,45)
    E.run(0,6)
S.G.update(vai=vai)

def rumo(frames=12000):
    # grupo 1 vai ate o Kefka, curando quando precisa
    G=lambda a,b:(a,b) in ((19,36),(18,37),(20,37))
    f0=E.frames; r=None
    while E.frames-f0<frames and mapid()==22:
        if mode()=='batalha': bfight(any('Kefka' in x for x in mons()),3000); continue
        if idle() and E.r8(0x1A6D)!=1: vai(1); continue
        if idle() and any(0<hp(c)[0]<0.6*hp(c)[1] for c in ORDER): cura_magica(); curar(); continue
        S.G['grp']=1; r=go3(G,200,av=2); S.G['grp']=None
        if r=='chegou' and E.r8(0x1A6D)==1: break
    print(r,mapid(),pos(),E.r8(0x1A6D),mode(),[hp(c)[0] for c in (0,1,2,4,5,6,11)],'mp',mp(0),mp(6),E.frames)
S.G.update(rumo=rumo)

def intruso():
    # soldados que passaram para cima das passagens: o grupo leste vai pega-los e volta
    def acima(): return [(x,y) for n,x,y in npcpos() if 16<n<37 and y<=12 and x>=18]
    for k in range(6):
        if mapid()!=22 or not acima(): break
        vai(3); tgt=acima()[0]
        x,y=pos(); blocked.clear(); p=bfs(x,y,lambda a,b:abs(a-tgt[0])+abs(b-tgt[1])<=1)
        if p is None: break
        for d in p[:4]:
            E.press(DIRS[d][2],16,1)
            if mode()=='batalha' or not idle(): break
        E.run(0,30)
        if mode()=='batalha' or not idle(): E.run(0,120); bfight(False,20000); E.run(0,100)
    if mapid()==22 and idle(): vai(3); print('volta',rapido((23,12)),pos())
    vai(1); refresh()
S.G.update(intruso=intruso)

def corrida(atraso=0, quadros=60000):
    lineup([5,0,6],[4,1],[2,11]); all_back(); E.run(0,atraso)
    vai(1); print(rapido((18,18))); vai(2); print(rapido((18,14))); vai(3); print(rapido((23,12)))
    vai(1); refresh()
    return segue(quadros)
def segue(quadros=60000):
    G=lambda a,b:(a,b) in ((19,36),(18,37),(20,37))
    f0=E.frames
    while E.frames-f0<quadros and mapid()==22:
        if mode()=='batalha':
            m=mons()
            if any('Kefka' in x for x in m): S.ck('kf'); print('KEFKA', E.frames); return 'kefka'
            bfight(False,20000); E.run(0,100); continue
        if not idle(): E.run('A',3); E.run(0,12); continue
        if any(16<n<37 and y<=12 and x>=18 for n,x,y in npcpos()): intruso(); continue
        if E.r8(0x1A6D)!=1: vai(1); refresh(); continue
        refresh()
        if any(0<hp(c)[0]<0.6*hp(c)[1] for c in ORDER) and any(c in (0,6) and mp(c)>=5 for c in ORDER): cura_magica(); refresh()
        S.G['grp']=1; r=go3(G,200,av=2); S.G['grp']=None
        if r=='chegou':
            k=[(x,y) for i,x,y in npcpos() if i==16][0]; x,y=pos()
            d='DOWN' if k[1]>y else 'UP' if k[1]<y else 'RIGHT' if k[0]>x else 'LEFT'
            E.press(d,8,10); E.press('A',4,90); E.run(0,200)
    return 'mapa %d q %d'%(mapid(),E.frames-f0)
S.G.update(corrida=corrida,segue=segue)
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
S.G.update(wgoto=wgoto)

def alcance():
    from collections import deque
    x,y=pos(); q=deque([(x,y)]); seen={(x,y)}
    ex={}
    for e in exits():
        for i in range(e[2]): ex[(e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i)]=e
    tr={(a,b) for a,b,c in triggers()}
    while q:
        cx,cy=q.popleft()
        if (cx,cy) in ex and (cx,cy)!=(x,y): continue
        a=props(cx,cy)[0]
        cand=[(d,cx+dx,cy+dy) for d,(dx,dy,_) in DIRS.items()]
        for d,sx_,ax,ay,bit in (('R',1,1,-1,0x40),('L',-1,-1,1,0x40),('L',-1,-1,-1,0x80),('R',1,1,1,0x80)):
            if (a&bit and (a&7)!=7) or (props(cx+ax,cy+ay)[0]&bit and (props(cx+ax,cy+ay)[0]&7)!=7 and (props(cx+sx_,cy)[0]&7)==7): cand.insert(0,(d,cx+ax,cy+ay))
        for d,nx,ny in cand:
            if not(0<=nx<128 and 0<=ny<128) or (nx,ny) in seen: continue
            if abs(nx-cx)+abs(ny-cy)==1 and not dirok(cx,cy,nx,ny,d): continue
            if zc(a,props(nx,ny)[0]): seen.add((nx,ny)); q.append((nx,ny))
    return [(p,ex[p][4],ex[p][5],ex[p][6]) for p in sorted(seen) if p in ex], sorted(seen&tr), len(seen)
S.G.update(alcance=alcance)

def perto(p):
    ex,_,_=alcance()
    c=[e for e in ex if e[1]!=511]
    return min(c,key=lambda e:abs(e[0][0]-p[0])+abs(e[0][1]-p[1])) if c else None
def explora(alvo=(226,),lim=900):
    used=S.G.setdefault('usadas',set()); f0=[E.frames]
    def vai_porta(porta,dest):
        for k in range(3):
            r=to(dest,at=porta)
            if mode()=='batalha': bfight(False,20000); E.run(0,100); continue
            return r
    def dfs(d):
        if d>30: return False
        here=mapid(); ex,tr,n=alcance()
        x,y=pos(); v=perto((x,y))
        if v and abs(v[0][0]-x)+abs(v[0][1]-y)<=2: used.add((here,v[0]))
        for p,dest,dx,dy in ex:
            if dest==511 or (here,p) in used: continue
            if len(used)>lim: return False
            used.add((here,p))
            r=vai_porta(p,dest); E.run(0,40)
            if mapid()!=dest: print('nao passou',here,p,'->',dest,r,mapid(),pos()); 
            if mapid()==here and abs(pos()[0]-dx)+abs(pos()[1]-dy)>3: continue
            m2=mapid(); p2=pos(); print('  '*d,here,p,'=>',m2,p2,'q',E.frames,flush=True)
            if m2 in alvo: print('ACHEI',m2,p2); return True
            if dfs(d+1): return True
            v=perto((x,y))
            b=[e for e in alcance()[0] if e[1]==here and abs(e[2]-p[0])+abs(e[3]-p[1])<=2]
            if not b: print('sem volta de',mapid(),pos()); return False
            used.add((mapid(),b[0][0])); vai_porta(b[0][0],here); E.run(0,40)
            if mapid()!=here: print('volta falhou',mapid(),pos()); return False
        return False
    return dfs(0)
S.G.update(explora=explora,perto=perto)

def tateia(lim=400):
    # anda de verdade e anota por onde da para ir (sem confiar no mapa calculado)
    ex=set()
    for e in exits():
        for i in range(e[2]): ex.add((e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i))
    seen=set(); portas=set(); pulos=[]; m0=mapid()
    OPO={'L':'R','R':'L','U':'D','D':'U'}
    def passo(d):
        p=pos(); E.press(DIRS[d][2],5,30)
        if mode()=='batalha': bfight(False,20000); E.run(0,100)
        for i in range(60):
            if idle(): break
            E.run('A',3); E.run(0,12)
        return pos()!=p
    stack=[(pos(),iter('LRUD'),None)]; seen.add(pos()); n=0
    while stack and n<lim and mapid()==m0:
        p,it,vinda=stack[-1]
        d=next(it,None)
        if d is None:
            stack.pop()
            if vinda: passo(OPO[vinda])
            continue
        if pos()!=p: stack.pop(); continue
        dx,dy,_=DIRS[d]
        if (p[0]+dx,p[1]+dy) in ex: portas.add((p[0]+dx,p[1]+dy)); continue
        if (p[0]+dx,p[1]+dy) in seen: continue
        if not passo(d): continue
        n+=1; q=pos()
        if abs(q[0]-p[0])+abs(q[1]-p[1])>2: pulos.append((p,d,q))
        if mapid()!=m0: break
        if q in seen: passo(OPO[d]); continue
        seen.add(q); stack.append((q,iter('LRUD'),d))
    print('tateou',len(seen),'portas',sorted(portas),'pulos',pulos,'mapa',mapid(),pos())
    print(sorted(seen,key=lambda t:(t[1],t[0])))
S.G.update(tateia=tateia)

def passos(tgt,lim=80):
    # segue o caminho calculado um quadrado por toque (funciona nas escadas)
    m0=mapid()
    for k in range(lim):
        if mapid()!=m0: E.run(0,120); return 'mapa %d %s'%(mapid(),pos())
        if pos()==tgt: return 'chegou'
        blocked.clear(); S.G['avoid']=set()
        p=bfs(*pos(), lambda a,b:(a,b)==tgt)
        if not p: return 'sem caminho %s'%(pos(),)
        a=pos(); E.press(DIRS[p[0]][2],5,30)
        if mode()=='batalha': bfight(False,20000); E.run(0,100); continue
        for i in range(60):
            if idle(): break
            E.run('A',3); E.run(0,12)
        if pos()==a and mapid()==m0:
            E.press(DIRS[p[0]][2],12,60)
            if pos()==a and mapid()==m0: return 'parado em %s indo %s'%(a,p[0])
    return 'limite %s'%(pos(),)
S.G.update(passos=passos)

def assenta():
    # espera o passo terminar de verdade: a batalha demora a aparecer depois do passo
    lutou=False
    f0=E.frames
    for i in range(300):
        if E.frames-f0>40000: break
        if idle() and pos()!=(0,0): break
        if mode()=='batalha': bfight(False,20000); E.run(0,150); lutou=True; continue
        E.run('A',3); E.run(0,20)
    return lutou
S.G.update(assenta=assenta)

def rota(cam,cura=300):
    # refaz um caminho descoberto na varredura, jogando de verdade (com batalhas)
    for n,d in enumerate(cam):
        m=mapid(); p=pos(); E.press(DIRS[d][2],5,30)
        if mapid()==m and pos()==p:
            alvo=(p[0]+DIRS[d][0],p[1]+DIRS[d][1])
            for e in exits():
                for i in range(e[2]):
                    if alvo==((e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i)): E.press(DIRS[d][2],20,60); E.run(0,200)
        lutou=assenta()
        porta=False
        if mapid()==m:
            for e in exits():
                for i in range(e[2]):
                    if pos()==((e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i)): porta=True
        if porta:
            for i in range(20):
                if mapid()!=m: break
                E.run(0,20)
            lutou=assenta() or lutou
        if mapid()!=m or abs(pos()[0]-p[0])+abs(pos()[1]-p[1])>1:
            for i in range(12):
                a=(mapid(),pos()); E.run(0,50)
                lutou=assenta() or lutou
                if (mapid(),pos())==a and idle(): break
        if lutou:
            if mapid() in (5,22): return 'derrota? mapa %d passo %d'%(mapid(),n)
            if any(0<=hp(c)[0]<cura for c in (1,4,5,6)): refresh(); cura_magica()
    return 'fim %d %s'%(mapid(),pos())
def caminho(log,texto):
    for l in open(log):
        if texto in l and 'LENTO' not in l: return l.split(' cam ')[1].strip()
S.G.update(rota=rota,caminho=caminho)

def andar(t,cura=250,lim=80):
    for n in range(lim):
        lutou=assenta()
        if mapid() in (5,22): return 'parou mapa %d'%mapid()
        if lutou and any(hp(c)[0]<cura for c in (1,4,5,6)): refresh(); cura_magica()
        if pos()==t: return 'chegou'
        blocked.clear(); p=bfs(*pos(), lambda a,b:(a,b)==t)
        if not p: return 'sem caminho %s'%(pos(),)
        a=pos(); E.press(DIRS[p[0]][2],5,30); E.run(0,20)
        if pos()==a and idle(): E.press(DIRS[p[0]][2],12,60)
    return 'limite %s'%(pos(),)
S.G.update(andar=andar)

def conversa(n=200):
    idl=0
    for i in range(n):
        E.press('A',4,40)
        if mode()=='menu': return 'menu'
        idl=idl+1 if idle() else 0
        if idl>4: break
    return i
S.G.update(conversa=conversa)

def porta(p,lim=150):
    # vai ate uma saida (mesmo andando por cima dela) e informa onde caiu
    m0=mapid()
    r=andar(p,lim=lim)
    E.run(0,100)
    if mapid()==m0:
        for d in ('UP','DOWN','LEFT','RIGHT'):
            if abs(pos()[0]-p[0])+abs(pos()[1]-p[1])<=1: E.press(d,20,100)
            if mapid()!=m0: break
    E.run(0,100)
    return mapid(),pos(),idle(),r
S.G.update(porta=porta)

def passo_(d,n=1):
    # passos simples, sem apertar nada em cenas
    for i in range(n):
        a=pos(); E.press(d,5,30)
        if not idle(): return 'cena'
        if pos()==a: E.press(d,12,60)
    return pos()
S.G.update(passo_=passo_)

def filme(n=8,passo=90,apertar=True,nome='f'):
    import shutil
    for i in range(n):
        E.run(0,passo); view(); shutil.copy(RUN+'/s.png',RUN+'/%s%d.png'%(nome,i))
        if apertar: E.press('A',4,10)
S.G.update(filme=filme)

def ate_escolha(n=60,passo=60):
    for i in range(n):
        E.run(0,passo)
        if E.r8(0x56F)>=2: E.run(0,60); view(); return 'escolha %d sel %d'%(E.r8(0x56F),E.r8(0x56E))
        E.press('A',4,10)
    view(); return 'sem escolha, ev %x'%evp()
S.G.update(ate_escolha=ate_escolha)

def npcs():
    r=[]
    for n in range(0,48):
        b=0x0867+41*n
        if E.r8(b)&0x40: r.append((n,E.r16(b+3)>>4,E.r16(b+6)>>4))
    return r
S.G.update(npcs=npcs)

def falar_com(n,tent=8):
    for k in range(tent):
        q=[(x,y) for i,x,y in npcs() if i==n]
        if not q: return 'sumiu'
        x,y=q[0]
        for adj,d in (((x,y+1),'UP'),((x-1,y),'RIGHT'),((x+1,y),'LEFT'),((x,y-1),'DOWN')):
            blocked.clear()
            if not bfs(*pos(), lambda a,b:(a,b)==adj) and pos()!=adj: continue
            andar(adj,lim=40)
            if pos()!=adj: continue
            E.press(d,3,20); E.press('A',4,60)
            if not idle(): 
                conversa(300); return 'falou %s'%((x,y),)
    return 'nao consegui %s'%(pos(),)
S.G.update(falar_com=falar_com)

def ir_(t,lim=40):
    for i in range(lim):
        if not idle(): return 'cena'
        if pos()==t: return 'chegou'
        blocked.clear(); p=bfs(*pos(), lambda a,b:(a,b)==t)
        if not p: return 'sem caminho'
        a=pos(); E.press(DIRS[p[0]][2],5,30)
        if pos()==a and idle(): E.press(DIRS[p[0]][2],12,60)
        if pos()==a: return 'parado'
    return 'limite'
S.G.update(ir_=ir_)

def solta(n=40):
    for i in range(n):
        E.run(0,40)
        if idle():
            E.run(0,60)
            if idle(): return True
        E.press('A',4,10)
    return False
def segue_ator(n=19):
    q=[(x,y) for i,x,y in npcs() if i==n]
    if not q: return 'sumiu'
    x,y=q[0]
    for adj,d in (((x-1,y),'RIGHT'),((x+1,y),'LEFT'),((x,y+1),'UP'),((x,y-1),'DOWN')):
        r=ir_(adj)
        if r=='cena': return 'cena'
        if pos()==adj:
            E.press(d,3,20); E.press('A',4,60)
            if not idle(): return 'falou %s'%((x,y),)
    return 'nada %s %s'%(pos(),(x,y))
S.G.update(solta=solta,segue_ator=segue_ator)

def solta(n=80):
    for i in range(n):
        if idle():
            E.run(0,12)
            if idle(): return True
        E.press('A',4,8)
    return False
def danca(nvezes=3):
    for k in range(nvezes):
        r=segue_ator(); print(k,r,E.frames)
        if not r.startswith('falou'): return r
        solta()
    return 'ok'
S.G.update(solta=solta,danca=danca)

def ir_(t,lim=80):
    # andar segurando a direcao (sem pausas entre os quadrados)
    for i in range(lim):
        if not idle(): return 'cena'
        if pos()==t: return 'chegou'
        blocked.clear(); p=bfs(*pos(), lambda a,b:(a,b)==t)
        if not p: return 'sem caminho'
        a=pos(); d=DIRS[p[0]][2]
        for f in range(40):
            E.run(d,1)
            if pos()!=a or not idle(): break
        if pos()==a and idle(): return 'parado'
    return 'limite'
def segue_ator(n=19):
    q=[(x,y) for i,x,y in npcs() if i==n]
    if not q: return 'sumiu'
    x,y=q[0]
    for adj,d in (((x-1,y),'RIGHT'),((x+1,y),'LEFT'),((x,y+1),'UP'),((x,y-1),'DOWN')):
        r=ir_(adj)
        if r=='cena': return 'cena'
        if pos()==adj:
            for k in range(20):
                E.run(d,3); E.press('A',3,5)
                if not idle(): return 'falou %s'%((x,y),)
    return 'nada %s %s'%(pos(),(x,y))
S.G.update(ir_=ir_,segue_ator=segue_ator)

def rapida(t,fim=None):
    # corre ate um quadrado (ou porta) e espera a troca de sala
    m=mapid(); r=ir_(t)
    for i in range(30):
        if mapid()!=m: break
        if pos()==t: E.run(0,10)
        else: break
    for i in range(40):
        E.run(0,8)
        if idle() and mapid()!=m: break
    return r,mapid(),pos()
S.G.update(rapida=rapida)

def corre(t,n=12):
    for k in range(n):
        r=ir_(t)
        if r=='chegou': return r
        if r in ('cena','parado'):
            E.run(0,20)
            if mode()=='batalha': bfight(False,20000); E.run(0,60); assenta()
            elif not idle(): assenta()
    return '%s %s'%(r,pos())
S.G.update(corre=corre)

def invoca(s):
    sel(s,2); E.press('A',4,30); E.press('UP',4,20); E.press('A',4,20); E.press('A',4,20); E.run(0,20)
def chefe(plano,maxf=30000,log=False):
    # plano: {personagem: quantas invocacoes de esper}; depois ataca
    f0=E.frames; idle_=0; usados={}
    while E.frames-f0<maxf and inbattle():
        if menu_slot() is None:
            E.run(0,8); idle_+=1
            if idle_%60==0: E.press('B',3,10); E.press('B',3,10)
            if idle_%90==89: E.press('A',3,10)
            continue
        idle_=0
        ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
        s=E.r8(0x62CA)&3; c=ORDER[s]
        if c==255: E.press('B',3,10); continue
        if usados.get(c,0)<plano.get(c,0):
            invoca(s); usados[c]=usados.get(c,0)+1
            if log: print('invocou',c,mhp()[:1],E.frames-f0)
        else:
            for k in range(3): E.press('B',3,8)
            if menu_slot() is None: continue
            if not try_heal(c,s): act(c,True)
            else: E.run(0,20)
    if not inbattle(): E.run(0,200); refresh()
    return mode(),mapid()
S.G.update(invoca=invoca,chefe=chefe)
