exec(open('/tmp/nv/boss.py').read().split("def chefe2")[0].replace("pass\n",""))
def item(me,who,name):
    j=inv_index(name)
    if j is None: return False
    E.press('UP',4,18); E.press('A',4,34)
    for k in range(40): E.press('UP',2,3)
    E.press('DOWN',4,14)
    for k in range(j): E.press('DOWN',4,8)
    E.press('A',4,16); E.press('A',4,24); target(me,who); return True
def rake():
    E.run(0,10); E.press('DOWN',4,14); E.press('A',4,30)
    for k in range(3): E.press('DOWN',4,18)
    E.press('A',4,24); E.press('A',4,24); E.run(0,20); print('rake',flush=True)
def chefe3(maxf=3000):
    f0=E.frames; idl=0
    while E.frames-f0<maxf and inbattle():
        if menu_slot() is None:
            E.run(0,8); idl+=1
            if idl%60==0: E.press('B',3,10); E.press('B',3,10)
            if idl%90==89: E.press('A',3,10)
            continue
        idl=0
        ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]
        s=E.r8(0x62CA)&3; c=ORDER[s]
        if c==255: E.press('B',3,10); continue
        for k in range(3): E.press('B',3,8)
        if menu_slot() is None: continue
        h,m=bhp(),bmax()
        mortos=[i for i in range(3) if h[i]==0]
        fracos=sorted([i for i in range(3) if 0<h[i]<0.45*m[i]], key=lambda i:h[i])
        mp7=E.r16(0x3C08+2*2)
        if c==7 and h[s]>=0.25*m[s] and mp7>=22: rake()
        elif c==7 and h[s]>=0.25*m[s] and item(s,s,'Tincture'): print('tintura',flush=True)
        elif h[2]==0 and s!=2 and item(s,2,'Fenix Down'): print('fenix strago',flush=True)
        elif 0<h[2]<0.6*m[2] and item(s,2,'Potion'): print('pocao strago',h[2],flush=True)
        elif mortos and item(s,mortos[0],'Fenix Down'): print('fenix',mortos[0],flush=True)
        elif fracos and item(s,fracos[0],'Potion'): print('pocao',fracos[0],h[fracos[0]],flush=True)
        elif c not in USOU and c!=7: invoca(s); USOU.add(c); print('invocou',c,flush=True)
        elif c==7 and mp(7)>=22:
            E.run(0,10); E.press('DOWN',4,14); E.press('A',4,30)
            for k in range(3): E.press('DOWN',4,18)
            E.press('A',4,24); E.press('A',4,24); E.run(0,20)
        else: act(99,False)
    if not inbattle(): E.run(0,60)
USOU=set()
S.G.update(item=item,chefe3=chefe3,USOU=USOU)
E.run(0,ESPERA); E.press('UP',16,30); E.run(0,60); r=cena(200); print(r,mode())
for k in range(20):
    if mode()!='batalha': break
    chefe3(3000); print(k,[E.r16(0x3BF4+2*i) for i in range(3)],mhp()[:2],mp(7),mapid(),flush=True)
view('/tmp/nv/a.png'); print(mapid(),mode())
