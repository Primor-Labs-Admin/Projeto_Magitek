import glob as _gl
Q=sorted(int(_os.path.basename(p)[3:-4]) for p in _gl.glob(RUN+'/pontos/tr_1*.zip') if len(_os.path.basename(p))==14)
Q=[q for q in Q if q>1886000]; print(Q)
for q in Q:
    S.abre('tr_%d'%q); refresh(); print(q,mapid(),pos(),idle(),mode(),[E.r8(0x1188+i) for i in range(8)],ORDER,flush=True)
b=[q for q in Q if q<1901000]
S.abre('tr_%d'%b[-1]); refresh(); f0=E.frames; ult=None
while E.frames-f0<26000:
    E.run(0,60)
    if inbattle(): break
    if E.r8(0xBA) or not idle(): E.press('A',4,16)
    x=(mapid(),mode())
    if x!=ult: print(E.frames-f0,x,pos(),[E.r8(0x1188+i) for i in range(4)],hex(E.r16(0xD0)),flush=True); ult=x
    if mapid()==0: break
E.draw(); E.shot(RUN+'/r0.png')
