o18=0x867+0x29*18
def fora():
    S.abre('var_merc0'); refresh()
    for d in ('DOWN','RIGHT','RIGHT','DOWN'): 
        if mapid()==115: E.run(d,18); E.run(0,10)
    E.run(0,120); refresh(); return mode(),wpos(),idle()
print(fora())
for k in range(6):
    if mode()!='mundo': break
    a=wpos(); E.run('RIGHT',7); E.run(0,20); print(a,wpos(),mode())
for i in range(100):
    if mode()=='campo' and mapid()==115: break
    E.run(0,4)
print(mode(),mapid(),pos()); T=[]
print(salva('var_merc1') if mapid()==115 else '')
for i in range(60):
    if mapid()==115: T.append((pos(),[(n[1],n[2]) for n in npcs() if n[0]==18],hex(E.r8(o18)),idle()))
    E.run(0,15)
print(T[::3]);  E.draw(); view()
