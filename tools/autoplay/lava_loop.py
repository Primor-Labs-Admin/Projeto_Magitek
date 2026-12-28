def lava_loop(alvo, dest, n=8):
    lg=open('/tmp/nv/lava.log','a')
    for t in range(n):
        if mode()=='batalha': bfight(); E.run(0,150); cura_campo(0.6)
        if mapid()!=385: return ('saiu', mapid(), pos())
        print(t, pos(), hex(E.r8(0x1EBE)), E.r16(0x1F6E), [hp(c)[0] for c in ORDER], file=lg, flush=True)
        r=busca_curta(alvo, dest)
        if r.startswith("!"): r=busca_tempo(alvo, dest)
        if r.startswith('!'): print(r[:200], file=lg, flush=True); return r[:200]
        res=segue_tempo(r); print(len(r), res, file=lg, flush=True)
        E.run(0,30)
S.G.update(lava_loop=lava_loop)
