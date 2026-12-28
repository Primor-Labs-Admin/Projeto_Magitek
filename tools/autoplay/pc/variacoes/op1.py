def opera(nome,quer_erro):
    if _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(nome)): return 'ja existe'
    B='esc_4b9_1865832'; S.abre(B); refresh(); f0=E.frames; H=[]
    for t in range(30):
        if E.r8(0x56F)>=2 and E.r8(0xBA):
            d=E.r16(0xD0); k={0x4b9:1,0x4ba:0,0x4bd:0}.get(d,0); H.append((hex(d),k)); esc(k)
        S.G['pare']=1
        try: r=q_(cena,4000)
        except Exception as e: r=repr(e)
        finally: S.G['pare']=0
        H.append((str(r)[:60],mapid(),pos(),mode(),E.frames-f0)); 
        if not E.r8(0x56F) and idle(): break
        if E.frames-f0>30000: break
    return H
print(opera('teste',1))
E.draw(); E.shot(RUN+'/r0.png')
