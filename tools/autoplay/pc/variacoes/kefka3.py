def pl_tres(c,s):
    """Kefka com 3: Life 2 em quem caiu, Life 3 em quem ainda nao tem, cura cedo, Ultima"""
    b=bhp(); l=lista_magia(s); m=lambda n,k: SP.index(n) in l and bpm(s)>=k
    n=[i for i in range(4) if E.r8(0x3ED8+2*i)<16]; eco=.03 if c==6 else 1
    vv=[i for i in n if 0<b[i]<60000]; M=E.mem(0x3C1C,8); mx=lambda i:M[2*i]|M[2*i+1]<<8
    mal=[i for i in n if b[i]==0]
    if mal:
        i=mal[0]
        if m('Life 2',60*eco+1): return ('magia','Life 2',i)
        return ('item','Fenix Down',i) if inv_index('Fenix Down') is not None else None
    if inv_index('Megalixir') is not None and min(b[i]/max(1,mx(i)) for i in vv)<.3 and E.r16(0x11E0)==514: return ('item','Megalixir',s)
    fr=[i for i in vv if b[i]<.62*mx(i)]
    if fr:
        a=cura_acao(c,s,.62)
        if a: return a
    if m('Life 3',50*eco+1):
        sem=[i for i in n if not E.r8(0x3EF9+2*i)&4 and E.frames-S.G.setdefault('l3',{}).get(i,-9999)>500]
        if sem and (c==6 or bpm(s)>200): S.G['l3'][sem[0]]=E.frames; return ('magia','Life 3',sem[0])
    if m('Ultima',80*eco+1): return ('magia','Ultima')
    if bpm(s)<80 and inv_index('Elixir') is not None: return ('item','Elixir',s)
    return pl_chefao(c,s)
S.G['pl_final']=pl_tres; S.G['pl_tres']=pl_tres
