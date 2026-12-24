"""Opt-in background reconstruction after a native encounter return.
No original scroll/PPU, object sprites, color math, interrupt or fade timing.
Keep generated images private; return in-memory RGBA only.
"""
from studio_scene import composite, region

def reload_field_scene(state, rom, ticks=0):
    if state.mode != 2 or state.wram[0x56] or state.wram[0x84] or len(rom)!=0x300000:
        raise ValueError('resident native field required')
    map_id=int.from_bytes(bytes(state.wram[0x82:0x84]),'little')&511
    if not 3<=map_id<415:raise ValueError('unsupported submap')
    scene,_,errors=composite(rom,region(rom,0x2d8f00+map_id*33,33),ticks)
    # Missing BG3 is legitimate on many maps; other errors must be explicit.
    if any(error!='BG3: empty layout' for error in errors):raise ValueError('; '.join(errors))
    return scene
