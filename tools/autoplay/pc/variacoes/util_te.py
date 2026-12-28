def olha(l=''):
    refresh(); E.draw(); view(); print(l,E.frames,'mapa',mapid(),pos(),mode(),'livre',idle(),'luta',inbattle(),ORDER,[(hp(c),mp(c)) for c in ORDER],'ev',hex(E.r32(0xE5)&0xffffff) if hasattr(E,'r32') else '','fala',hex(E.r16(0xD0)),E.r8(0x56F),flush=True)
    if mode()=='campo':
        print(' saidas',saidas()); print(' npcs',npcs(),flush=True)
S.G['olha']=olha
