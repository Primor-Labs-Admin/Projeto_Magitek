import falas as _fl
print(_fl.fala(R,0x4bc)[:200],'|',_fl.fala(R,0x4bb)[:100])
S.abre('esc_4b9_1865832'); refresh(); esc(1)
ult=None
for i in range(400):
    E.press('A',4,16); x=(mapid(),mode(),hex(E.r16(0xD0)) if E.r8(0xBA) else '-',E.r8(0x56F))
    if x!=ult: print(i,E.frames,x,pos(),wpos(),idle()); ult=x
E.draw(); E.shot(RUN+'/r0.png')
