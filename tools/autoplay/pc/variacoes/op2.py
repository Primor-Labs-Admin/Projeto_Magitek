S.abre('esc_4b9_1865832'); refresh(); esc(1); print(E.frames,mapid(),mode(),pos())
for i in range(4):
    for k in range(5): E.run(0,100); 
    E.draw(); E.shot(RUN+'/r%d.png'%i); print(i,mapid(),mode(),pos(),hex(E.r16(0xD0)),E.r8(0xBA),hex(evp()),hex(E.pcbank()),idle())
