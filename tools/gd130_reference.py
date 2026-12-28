"""GD130: structures, scopes and helpers of the physical hit comparisons."""
import ctypes as c
from magitek.native_host import MagitekNativeHost

class Hit(c.Structure):
    _fields_ = [(n,c.c_uint16) for n in ('targets','base_damage','damage','hp_before','hp_after')] + [(n,c.c_uint8) for n in ('actor','attack','hit_rate','hit_roll','critical_roll','variance_roll','rng_calls')]

def api(n):
    for name in ('magitek_battle_monster_hit_frame','magitek_battle_ordinary_frame'):
        f=getattr(n.lib,name);f.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.POINTER(Hit)];f.restype=c.c_int
    f=n.lib.magitek_battle_finish_ordinary_hit;f.argtypes=[c.c_void_p,c.c_uint];f.restype=c.c_int
    return n.lib

def fields():
    # Fixed structural scope, not selected based on observed mismatches.
    return sorted(set([0xe,0xbe,0x3a6c,0x3a3e,0x3a3f,0x3a91,0x3a44,0x3a45,0x3a7a,0x3a7b,0x3a7c,0x3a7d]
        + list(range(0x3218,0x322c)) + list(range(0x3aa0,0x3ab4)) + [0x3ab5+2*i for i in range(10)]
        + [0x322c+2*i for i in range(10)] + list(range(0x3a64,0x3a6a)) + list(range(0x32cc,0x32e0))
        + list(range(0x3184,0x3204)) + list(range(0x3adc,0x3b04)) + list(range(0x3dc0,0x3dd4))
        + list(range(0x3e4c,0x3e60)) + list(range(0x3bf4,0x3c08))))

def hit_fields():
    # Extend the clock scope with combat records written by this implementation.
    return sorted(set(fields()+[0x3ec9,0x3a4c,0x3a82,0x3a83]+list(range(0x3a30,0x3a32))
        +list(range(0x3a4e,0x3a50))+list(range(0x3ab4,0x3ac8)) + list(range(0x3204,0x3218))
        +[base+2*i for base in (0x327c,0x3290,0x32a5,0x32e0,0x3d48,0x3d5d) for i in range(10)]))

def delta(n,w,offsets):
    return [dict(offset=hex(p),native=n.state.wram[p],reference=w[p]) for p in offsets if n.state.wram[p]!=w[p]]

def load(n,w,frame):
    n.load_wram(w);n.set_context(4,frame)
