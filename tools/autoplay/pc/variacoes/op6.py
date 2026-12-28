b='tr_1897312'; n='Historia Opera: tempo esgotado'
S.abre(b); refresh(); f0=E.frames; ult=None; esgotou=False; parado=0
while E.frames-f0<45000:
    E.run(0,60)
    if E.r8(0xBA) or not idle(): E.press('A',4,16); parado=0
    else: parado+=1
    x=(mapid(),mode(4)); 
    if x!=ult: print(E.frames-f0,x,pos(),hex(E.r16(0xD0)),flush=True); ult=x; parado=0
    if ult[0]==235 and E.frames-f0>15000: esgotou=True
    if esgotou and (mapid() not in (235,231) and parado>3 or parado>25): break
print(E.frames-f0,mapid(),pos(),mode()); E.draw(); E.shot(RUN+'/r0.png')
if esgotou: print(grava_var(n,b,'parado na viga ate o relogio zerar; mapa final %d'%mapid()))
