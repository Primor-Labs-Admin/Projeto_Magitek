masc=E.rom[0x17EE1:0x17EE7]
def roda_(k,sim):
    for w in range(140):
        if REEL[k][((E.r8(0x7B8C+k)-9)&255)>>4]==sim: break
        E.run(0,1)
    E.press('A',2,38); return REEL[k][E.r8(0x7B8C+k)>>4]
def jok(seg=100):
    """usa o Slot ate o sorteio permitir a trinca de setes; os outros defendem ou curam. Devolve (ok, motivo, usos)"""
    t0=_time.time(); n=0; H=[]
    while _time.time()-t0<seg:
        if not E.r8(0x2F2F) or not inbattle(): return False,'acabou',n,H[-3:]
        if menu_slot() is None: E.run(0,4); continue
        s=E.r8(0x62CA)&3; d=E.r8(0x3ED8+2*s)
        if d!=9:
            f=bhp(); L=lista_magia(s); a=('defende',)
            if min(f)<1500 and max(f)>0 and L.get(SP.index('Cure 2')) is not None: a=('magia','Cure 2')
            faz(d,s,a); E.run(0,12); continue
        v=E.rom[0xFD00+E.r8(0x72)]; ok=v&masc[0]==0; q=(0,0,0) if ok else (0,4,5)
        if not sel(s,[E.r8(0x202E+12*s+3*i) for i in range(4)].index(15)): H.append('sel'); E.run(0,10); continue
        E.press('A',4,20); r=tuple(roda_(k,q[k]) for k in range(3)); E.press('A',4,2); n+=1; H.append((E.r8(0x72),hex(v),r,mhp()[:3]))
        if ok and r==(0,0,0): 
            for z in range(1500):
                E.run(0,2)
                if not any(0<x<60000 for x in mhp()[:6]): E.run(0,300); return True,'777',n,H[-2:]
            return False,'777 sem efeito',n,H[-2:]
    return False,'tempo',n,H[-3:]
S.abre('var_dv2_mundo'); refresh(); t0=_time.time(); k=0; E.run(0,97)
while _time.time()-t0<840:
    if not ate_luta((221,102),(222,102)): print('sem luta'); break
    k+=1; f=E.r16(0x11E0); ms=forma_mons(f); pv=sum(E.rom[0xF0000+32*m+8]|E.rom[0xF0000+32*m+9]<<8 for m in ms)
    if pv>3000:
        E.run(0,60); nome='var_dvk%d'%E.frames; salva(nome); ORDER[:]=[E.r8(0x3ED8+2*i) for i in range(4)]; r=jok(90)
        open(VARDIR+'j777c.log','a').write('%s f%d %s pv%d %s %s\n'%(nome,f,[MONS[m] for m in ms],pv,bhp(),str(r)))
        if r[0]: print(grava_var('Slot Joker Doom',nome,'777 apos %d usos do Slot'%r[2])); break
        S.abre(nome); refresh()
        try: _os.remove(RUN+'/pontos/%s.zip'%nome)
        except Exception: pass
    f0=E.frames
    while inbattle() and E.frames-f0<4000: E.run('L+R',30)
    if inbattle():
        with _cl.redirect_stdout(_io.StringIO()): S.G['bfight'](maxf=30000)
    E.run(0,60)
    if not idle() and mode(4)!='mundo': segue(3000)
    refresh()
    if mode()!='mundo' or abs(wpos()[0]-221)>4: S.abre('var_dv2_mundo'); refresh(); E.run(0,31*k)
    if any(hp(c)[0]<.6*hp(c)[1] for c in ORDER): q_(cuida,.8)
print(k)
