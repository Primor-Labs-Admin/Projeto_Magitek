for n in (15,30,45,60,75,90,105):
    S.abre('var_over_%d'%n); refresh()
    print(n,E.frames,ORDER,[hp(c)[0] for c in ORDER],[E.r8(x) for x in (0x1FA2,0x1FA3,0x1FA5)],plano_veldt({75,78},0,400),veldt_seq(0,4),flush=True)
