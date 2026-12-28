S.abre('var_liga'); E.run(0,1500); E.press('A',4,300); E.press('UP',4,30); E.press('UP',4,30); E.draw(); E.shot(RUN+'/r0.png'); E.press('A',4,300); f0=E.frames
seq=[]
while E.frames-f0<40000:
    E.press('A',4,26); m=mode(4)
    if not seq or seq[-1][1]!=(m,mapid()): seq.append((E.frames,(m,mapid())))
    if m=='campo' and idle() and E.frames-f0>2000: break
    if m=='batalha' : break
print(seq[-8:],pos()); E.draw(); E.shot(RUN+'/r1.png'); refresh()
if mode(4)!='batalha':
    print(salva('var_novo0'),mapid(),pos(),idle(),ORDER,npcs())
