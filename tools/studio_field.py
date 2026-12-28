# SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md
"""Local-only static field reconstruction. No hardware timing or event execution.
Offsets checked against ffvi-main notes/rom-map.txt and src/field/{map,obj,entrance,player}.asm.
"""
from pathlib import Path
from functools import lru_cache
import json, argparse
from PIL import Image
from studio_import import read_rom, word, decode_tile, decode_lzss, palette, sprite_ptr, NAMES, PALETTES, SHA

FIELD_PALETTES=PALETTES+[0,0,0,3,8,1,0,3,3]
# Soldier palette 0 is a selected documented variant; 1 also exists.

def u24(b,p): return int.from_bytes(b[p:p+3],'little')
def rgb(c): return tuple(((c>>s)&31)*255//31 for s in (0,5,10))
def region(b,p,n):
    if p<0 or n<0 or p+n>len(b): raise ValueError('out of ROM')
    return b[p:p+n]
def decompress(b,base,table,index,count,stride,end,expected=None):
    if not 0<=index<count: raise ValueError('table index')
    p=base+int.from_bytes(region(b,table+index*stride,stride),'little')
    if not base<=p<end: raise ValueError('compressed pointer')
    v=decode_lzss(b[p:end],16384)
    if expected is not None and len(v)!=expected: raise ValueError(f'length {len(v)} != {expected}')
    return v

def pose(b,actor,position,pal):
    if not 0<=actor<len(NAMES) or not 0<=position<128: raise ValueError('actor/pose')
    start=sprite_ptr(b,actor)-0xc00000; end=sprite_ptr(b,actor+1)-0xc00000
    idx=position&63
    if idx>=58: raise ValueError('undefined formation')
    offsets=[word(b,0xce3a+idx*12+i*2) for i in range(6)]
    if any(x+32>end-start for x in offsets): raise ValueError('pose exceeds sprite data')
    colors=palette(b,pal); im=Image.new('RGBA',(16,32))
    # DMA writes offsets 0,1,4,5 into VRAM tiles 0,1,2,3,
    # then offsets 2,3 into tiles 16,17. Upper OBJ starts at tile 0,
    # lower OBJ at tile 2. Its last 8px are transparent padding.
    top=Image.new('RGBA',(16,16)); bottom=Image.new('RGBA',(16,16))
    for target,order in ((top,(0,1,2,3)),(bottom,(4,5))):
        for i,o in enumerate(order):
            t=Image.new('RGBA',(8,8)); t.putdata([colors[v] for v in decode_tile(region(b,start+offsets[o],32))]); target.paste(t,((i%2)*8,(i//2)*8))
    if b[0xcd3a+position]&64: top=top.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    if b[0xcdba+position]&64: bottom=bottom.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    im.paste(top,(0,0));im.paste(bottom,(0,16));return im

def records(b,table,base,low,high,count,size):
    ptr=[base+word(b,table+2*i) for i in range(count+1)]
    if any(not low<=x<=high for x in ptr) or any(a>z or (z-a)%size for a,z in zip(ptr,ptr[1:])): raise ValueError(f'invalid record table {table:x}: {ptr[0]:x}..{ptr[-1]:x}')
    return [[region(b,p,size) for p in range(a,z,size)] for a,z in zip(ptr,ptr[1:])]

def entrance(r,long=False):
    i=3 if long else 2; m=word(r,i)
    v=dict(x=r[0],y=r[1],target=m&511,flags=m>>8,dx=r[i+2],dy=r[i+3],raw=r.hex())
    if long: v.update(vertical=bool(r[2]&128),length=r[2]&127)
    return v

def trigger_at(r,x,y):
    if 'length' not in r: return (x,y)==(r['x'],r['y'])
    return (x==r['x'] and r['y']<=y<=r['y']+r['length']) if r['vertical'] else (y==r['y'] and r['x']<=x<=r['x']+r['length'])

def decode_npc(r):
    if len(r)!=9: raise ValueError('NPC record size')
    return dict(x=r[4]&127,y=r[5]&63,gfx=r[6],event=u24(r,0)&0x3ffff,
                switch=(word(r,2)>>6)&255,palette=(r[2]>>2)&7,scroll_bg2=bool(r[2]&32),
                special_graphics=bool(r[4]&128),speed=r[5]>>6,movement=r[7]&15,
                sprite_priority=(r[7]>>4)&3,vehicle_or_anim_speed=r[7]>>6,
                facing=r[8]&3,react_none=bool(r[8]&4),layer_priority=(r[8]>>3)&3,
                anim_frame=r[8]>>5,anim_type=r[8]&3,raw=r.hex())

def npc_enabled(npc,wram):
    """Initial visibility only, from InitNPCs -> GetNPCSwitch0."""
    if len(wram)!=131072 or not 0<=npc['switch']<256: raise ValueError('NPC switch context')
    i=npc['switch'];return bool(wram[0x1ee0+(i>>3)]&(1<<(i&7)))

def map_records(b):
    npc=records(b,0x41a10,0x41a10,0x41d52,0x46ac0,416-1,9)
    event=records(b,0x40000,0x40000,0x40342,0x41a10,415,5)
    chest=records(b,0x2d82f4,0x2d8634,0x2d8634,0x2d8e5b,415,5)
    short=records(b,0x1fbb00,0x1fbb00,0x1fbf02,0x1fda00,415,6)
    long=records(b,0x2df480,0x2df480,0x2df882,0x2dfe00,415,7)
    return [dict(id=i,npcs=[decode_npc(r) for r in npc[i]],events=[dict(x=r[0],y=r[1],pointer=u24(r,2),raw=r.hex()) for r in event[i]],chests=[dict(x=r[0],y=r[1],switch=word(r,2),content=r[4],raw=r.hex()) for r in chest[i]],short=[entrance(r) for r in short[i]],long=[entrance(r,True) for r in long[i]]) for i in range(415)]

def graphics(b,p):
    ids=[p[7]&127,(word(p,7)>>7)&127,(word(p,8)>>6)&127,(word(p,9)>>5)&127]
    v=bytearray(32768)
    for i,(idx,dest) in enumerate(zip(ids,(0,0x2000,0x3000,0x4000))):
        if i==3 and ids[2]==idx: continue
        if idx>=82: raise ValueError('graphics id')
        start=0x1fdb00+u24(b,0x1fda00+idx*3)
        if not 0x1fdb00<=start<0x25f400: raise ValueError('graphics pointer')
        v[dest:dest+0x2000]=region(b,start,0x2000)
    return bytes(v)

def layer_layout(b,p,layer,cache=None):
    if not 0<=layer<=2: raise ValueError('layer')
    idx=(word(p,13)&1023) if layer==0 else ((word(p,14)>>2)&1023) if layer==1 else ((word(p,15)>>4)&1023)
    packed=p[23] if layer<2 else p[24]; shift=0 if layer==1 else 4
    w=16<<((packed>>(shift+2))&3); h=16<<((packed>>shift)&3)
    if not idx: raise ValueError('empty layout')
    if cache is not None and idx in cache: layout=cache[idx]
    else:
        layout=decompress(b,0x19d1b0,0x19cd90,idx,350,3,0x1e0000)
        if cache is not None: cache[idx]=layout
    if len(layout)<w*h: raise ValueError('short layout')
    return layout[:w*h],w,h,idx

def render_layer(b,p,layer,priority=None,animation_ticks=None,graphics_override=None,colors_override=None):
    if layer not in (0,1): raise ValueError('BG1/BG2 only')
    layout,w,h,_=layer_layout(b,p,layer)
    tileset=((word(p,11)>>2)&127) if layer==0 else ((p[12]>>1)&127)
    ts=decompress(b,0x1e0000,0x1fba00,tileset,75,3,0x1fb400,2048)
    if p[25]>=48: raise ValueError('map palette')
    colors=[rgb(word(b,0x2dc480+p[25]*256+i*2)) for i in range(128)] if colors_override is None else colors_override
    if len(colors)!=128: raise ValueError("palette size")
    v=graphics(b,p) if graphics_override is None else graphics_override
    if len(v)!=32768: raise ValueError("graphics size")
    if animation_ticks is not None:
        from studio_animation import bg12_graphics
        v=bg12_graphics(b,p,v,animation_ticks)
    @lru_cache(None)
    def tile(attr):
        if priority is not None and bool(attr&0x2000)!=priority: return Image.new("RGBA",(8,8))
        n=attr&1023; pal=(attr>>10)&7
        t=Image.new('RGBA',(8,8));t.putdata([(*colors[pal*16+c],255 if c else 0) for c in decode_tile(v[n*32:n*32+32])])
        if attr&0x4000:t=t.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        if attr&0x8000:t=t.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        return t
    @lru_cache(None)
    def metatile(n):
        im=Image.new('RGBA',(16,16))
        for q in range(4):
            j=n+q*256; attr=ts[j]|ts[1024+j]<<8
            im.paste(tile(attr),((q%2)*8,(q//2)*8))
        return im
    im=Image.new('RGBA',(w*16,h*16))
    for j,n in enumerate(layout[:w*h]): im.paste(metatile(n),((j%w)*16,(j//w)*16))
    return im,layout[:w*h],w,h

def terrain(b,index): return decompress(b,0x19a800,0x19cd10,index,42,2,0x19cd10,512)

def run(b,out,selected=None):
    out.mkdir(parents=True,exist_ok=True)
    actors=[]; maps=[]; rec=map_records(b); layout_cache={}
    for i,name in enumerate(NAMES):
        pal=FIELD_PALETTES[i]
        sheet=Image.new('RGBA',(16*9,32*2)); ids=[]
        for k,pos in enumerate([0,1,2,3,4,5,6,7,8,64,65,66,67,68,69,70,71,72]):
            try: im=pose(b,i,pos,pal)
            except ValueError: continue
            sheet.paste(im,(k%9*16,k//9*32)); ids.append(pos)
        f=f'poses_{i:02x}.png';sheet.save(out/f);actors.append(dict(id=i,name=name,image=f,positions=ids,palette=pal,palette_provisional=False,palette_variants=[0,1] if i==14 else [pal]))
    for i in range(415):
        p=region(b,0x2d8f00+i*33,33); m=rec[i]; m['errors']=[]
        try:
            m['terrain']=terrain(b,p[4]).hex(); m['terrain_index']=p[4]
        except ValueError as e: m['errors'].append(f'terrain: {e}')
        m['layers']=[]
        for layer in range(3):
            try:
                ids,w,h,idx=layer_layout(b,p,layer,layout_cache)
                m['layers'].append(dict(layer=layer+1,layout=idx,width=w,height=h,tiles=ids.hex()))
                if layer==0: m.update(width=w,height=h,tiles=ids.hex())
            except ValueError as e: m['errors'].append(f'layout{layer+1}: {e}')
        if selected is not None and i not in selected:
            maps.append(m); continue
        for layer in range(2):
            try:
                im,ids,w,h=render_layer(b,p,layer); f=f'bg{layer+1}_{i:03x}.png';im.save(out/f,compress_level=1);m[f'bg{layer+1}']=f
                if layer==0:
                    m.update(width=w,height=h,tiles=ids.hex())
                    # Terrain catalog already loaded above.
            except ValueError as e: m['errors'].append(f'BG{layer+1}: {e}')
        maps.append(m)
    catalog=dict(rom_sha256=SHA,actors=actors,maps=maps,scope='static BG1/BG2 separately; no BG3, animation, priority compositing or dynamic events')
    (out/'field_catalog.json').write_text(json.dumps(catalog,ensure_ascii=False),encoding='utf8')
    return dict(actors=len(actors),poses=sum(len(x['positions']) for x in actors),bg1=sum('bg1' in x for x in maps),bg2=sum('bg2' in x for x in maps),terrain_maps=sum('terrain' in x for x in maps),layout_maps=sum(bool(x['layers']) for x in maps),layout_layers=sum(len(x['layers']) for x in maps),unique_layouts=len(layout_cache),bg1_layout_maps=sum('tiles' in x for x in maps),**{k:sum(len(x[k]) for x in maps) for k in ('npcs','chests','short','long','events')})
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('rom',type=Path);p.add_argument('--out',type=Path,default=Path('studio/local_assets'));p.add_argument('--maps',nargs='+',type=lambda s:int(s,0),help='Optional subset of map IDs; default all');a=p.parse_args();print(json.dumps(run(read_rom(a.rom),a.out,None if a.maps is None else set(a.maps)),indent=2))
