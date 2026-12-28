def portas(base,L):
    for xy,n in L:
        S.abre(base); refresh(); blocked.clear()
        try: r=q_(entra,*xy)
        except Exception as e:
            if 'Interr' in repr(e): raise
            r=repr(e)[:80]
        E.run(0,40); (q_(segue,3000) if not idle() else 0); m=mapid(); ok=fala2(n) if any(q[0]==n for q in npcs()) else 'sem npc'
        if ok is True and mode()!='menu' and E.r8(0x56F)<2 and not idle(): q_(cena,3000)
        E.run(0,40); print(base,xy,str(r)[:60],m,pos(),ok,mode(),hex(E.r16(0xD0)),grava_loja(base) if mode()=='menu' else '-',flush=True)
