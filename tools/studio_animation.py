# SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md
"""Field animation data and deterministic visual phase selection.

Sources: ffvi-main/src/field/anim.asm, obj.asm. `ticks` counts animation
DMA invocations, not wall-clock frames. No IRQ or palette animation scheduler.
"""
from studio_field import region, word, decompress

def counter_phase(speed,ticks,mask):
    if not 0<=speed<=65535 or type(ticks) is not int or ticks<0: raise ValueError('animation counter')
    return ((speed*ticks)&0xffff&mask)>>9

def bg12_descriptors(b,index,count=16):
    if not 0<=index<20 or count not in (8,16): raise ValueError('BG12 animation index/count')
    start=0x91ff+word(b,0x91d5+2*index)
    return [(word(b,start+i*10),tuple(word(b,start+i*10+2+j*2) for j in range(4))) for i in range(count)]

def bg12_graphics(b,p,vram,ticks=0,counters=None):
    """Apply initial 16*128-byte transfer and the first eight cyclic transfers.

    Original table entries can be shorter than the sixteen entries read by
    InitBG12Anim. Preserve contiguous ROM reads, but refuse a source span
    outside the documented animation graphics region.
    """
    if len(vram)!=32768 or type(ticks) is not int or ticks<0: raise ValueError('VRAM/ticks')
    if counters is not None and (len(counters)!=8 or any(not 0<=x<=65535 for x in counters)): raise ValueError("BG12 counters")
    result=bytearray(vram)
    for i,(speed,frames) in enumerate(bg12_descriptors(b,p[27]&31)):
        frame=0
        if p[27] and i<8:
            frame=((counters[i]&0x600)>>9) if counters is not None else counter_phase(speed,ticks,0x600)
        off=frames[frame]
        if off+128>0x8000: raise ValueError(f'BG12 animation source out of range: {off:04x}')
        dest=0x5000+i*128
        result[dest:dest+128]=region(b,0x260000+off,128)
    return bytes(result)

def bg3_graphics(b,p,raw,ticks=0,counter=None):
    if type(ticks) is not int or ticks<0: raise ValueError('ticks')
    idx=p[27]>>5
    if counter is not None and not 0<=counter<=65535: raise ValueError("BG3 counter")
    if not idx or (not ticks and counter is None): return raw
    if idx>6: raise ValueError('BG3 animation index')
    start=0x97ad+word(b,0x979f+(idx-1)*2)
    speed,size=word(b,start),word(b,start+2)
    phase=((counter&0xe00)>>9) if counter is not None else counter_phase(speed,ticks,0xe00)
    off=word(b,start+4+phase*2)
    frames=decompress(b,0x26cdc0,0x26cda0,idx-1,6,3,0x26f200)
    if off+size>len(frames) or 64+size>len(raw): raise ValueError('BG3 animation range')
    return raw[:64]+frames[off:off+size]+raw[64+size:]

MOVE=((4,5,4,3),(0x47,0x48,0x47,0x46),(1,2,1,0),(7,8,7,6))
STOP=(4,0x47,1,7)
SPECIAL=(0,0,0x32,0x28,0,0,0,0)
def walk_pose(facing,x_pixel,y_pixel,vx,vy,*,walking=True,diagonal_tile=False,vblank=0,ladder=False,previous=None):
    """No-vehicle UpdateObjFrame subset; static prior pose preserved when idle."""
    if not 0<=facing<=3: raise ValueError('facing')
    if ladder: facing=0
    if not walking or not (vx or vy): return STOP[facing] if previous is None else previous
    if diagonal_tile and vx and vy: phase=(vblank>>2)&3
    else: phase=((x_pixel if vx else y_pixel)>>3)&3
    return MOVE[facing][phase]

def special_pose(frame_counter,speed,kind,base):
    if not 0<=speed<4 or not 0<=kind<4 or not 0<=base<8 or frame_counter<0: raise ValueError('special animation')
    phase=(frame_counter&255)>>(2+speed)
    variant=(0,(phase&1)*64,phase&1,phase&3)[kind]
    return SPECIAL[base]+variant
