# procura no Veldt uma luta que dure 16 usos do Slot; tenta em cada uma
def cura_():
    pass
S.abre('var_dv2_mundo'); refresh(); t0=_time.time(); H=[]; k=0
base0=None
while _time.time()-t0<840:
    if not ate_luta((221,102),(222,102)): print('sem luta'); break
    k+=1; f=E.r16(0x11E0); ms=forma_mons(f); pv=sum(E.rom[0xF0000+32*m+8]|E.rom[0xF0000+32*m+9]<<8 for m in ms); lv=max(E.rom[0xF0000+32*m+16] for m in ms); st=foto_estado()
    if pv>6000:
        nome='var_dvj%d'%E.frames; salva(nome); S.G['rodas']=None
        log0=(list(E.log),E.frames)
        r=var('Slot Joker Doom',nome,9,ac_slots((0,0,0),1,40),prova=lambda v,C,I:sum(x for x in mhp()[:6] if x<60000)==0 and S.G['rodas'][2]==(0,0,0),maxf=1500,nota='sete-sete-sete')
        open(VARDIR+'j777.log','a').write('%s f%d %s pv%d nv%d %s %s %s\n'%(nome,f,[MONS[m] for m in ms],pv,lv,S.G['rodas'],bhp(),str(r)[:100]))
        if r[0]=='ok': print('CONSEGUI'); break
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
