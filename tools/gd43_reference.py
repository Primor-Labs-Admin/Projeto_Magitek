#!/usr/bin/env python3
"""Scoped GD35 differential experiments using pinned private reference fixtures.
Background-only diagnostic: camera, palette and animation counters come from
reference WRAM; no sprites, color math, HDMA bands, windows, or event mutation.
Movement uses static map tiles, captured initial object occupancy, fixed Z.
"""
from pathlib import Path
import argparse,hashlib,json,sys
import numpy as np
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from magitek.libretro_host import LibretroHost
from magitek.native_host import MagitekNativeHost
from magitek.r04_observe import observe,le
from magitek.r04_compare import compare_snapshots
from r04_diff_audit import CASES,scope
from studio_scene import *
from studio_animation import bg12_graphics

def sha(b):return hashlib.sha256(b).hexdigest()

def crop_wrap(im,x,y,width,height):
    a=np.asarray(im.convert('RGBA')); xx=(np.arange(width)+x)%a.shape[1]; yy=(np.arange(height)+y)%a.shape[0]
    return Image.fromarray(a[np.ix_(yy,xx)],'RGBA')

def main_screen_rows(wram,height):
    # InitHDMATbl and InitMaskHDMATbl: 27 indirect strips, first 7 lines,
    # following 26 x 8. Bottom remainder is not part of the field viewport.
    rows=[]
    for i in range(27):
        at=0x7dbd+3*i; count=wram[at]&127;ptr=word(wram,at+1)
        if count not in (7,8) or not wram[at]&128 or ptr+2*count>65536:
            raise ValueError('Unsupported screen designation HDMA table')
        rows.extend(wram[ptr:ptr+2*count:2])
    return np.asarray((rows+[0]*height)[:height],dtype=np.uint8)

def rgb565_ref(c):
    # Snes9x reference core supplies RGB565; its green channel carries
    # the SNES 5-bit green component shifted left one bit.
    return ((c&31)*255//31,((c>>5)&31)*2*255//63,((c>>10)&31)*255//31)

def background_viewport(b,p,wram,width,height):
    if len(wram)!=131072 or width!=256 or height!=224:raise ValueError('standard 256x224 field viewport required')
    colors=[rgb565_ref(word(wram,0x7400+i*2)) for i in range(128)]
    row_masks=main_screen_rows(wram,height)
    enabled=int(np.bitwise_or.reduce(row_masks))
    counters=[word(wram,0x1069+13*i) for i in range(8)]
    vram=bg12_graphics(b,p,graphics(b,p),counters=counters)
    planes={};errors=[]
    for layer in (0,1):
        if not enabled&(1<<layer):continue
        for high in (False,True):
            try:planes[layer,high]=render_layer(b,p,layer,high,graphics_override=vram,colors_override=colors)[0]
            except ValueError as e:errors.append(f'BG{layer+1}: {e}')
    if enabled&1 and (0,False) not in planes:raise ValueError('BG1 unavailable')
    if enabled&4:
        try:planes[2,bool(p[2]&128)]=bg3(b,p,counter=word(wram,0x10d1),colors_override=colors)
        except ValueError as e:errors.append(f'BG3: {e}')
    canvas=Image.new('RGBA',(width,height),(*colors[0],255))
    offsets=[(word(wram,0x5c+4*2*i)-8,word(wram,0x60+4*2*i)+word(wram,0x74c+2*i)+1) for i in range(3)]
    # Mode 1 BG3 high priority with $2105 bit 3 set; BG3 low is behind BG1/BG2.
    for key in [(2,False),(1,False),(0,False),(1,True),(0,True),(2,True)]:
        if key in planes:
            arr=np.array(crop_wrap(planes[key],*offsets[key[0]],width,height))
            arr[(row_masks&(1<<key[0]))==0,:,3]=0
            # Default field window 1: $2100 setup uses WH0=8, WH1=247,
            # main screen window masks enabled. Special windows not modeled.
            arr[:,:8,3]=0;arr[:,248:,3]=0
            canvas.alpha_composite(Image.fromarray(arr,'RGBA'))
    brightness=wram[0x4c]>>4
    a=np.asarray(canvas.convert('RGB')).astype(np.uint16)
    if brightness==0:a[:]=0
    elif brightness<15:a=(a*(brightness+1))//16
    return Image.fromarray(a.astype(np.uint8),'RGB'),offsets,errors

def captured_occupancy(wram,w,h):
    # Original object map pointer is (y << 8)|x after masking ($86/$87).
    if not 1<=w<=128 or not 1<=h<=128:raise ValueError('map dimensions')
    result=bytearray(w*h)
    for y in range(h):
        for x in range(w):
            p=0x2000+((y&wram[0x87])<<8)+(x&wram[0x86])
            if not 0x2000<=p<0x6000:raise ValueError('object map span outside documented WRAM')
            result[y*w+x]=not bool(wram[p]&128)
    return bytes(result)

def compare_images(ref,native):
    a=np.asarray(ref.convert('RGB')).astype(np.int16);b=np.asarray(native.convert('RGB')).astype(np.int16)
    if a.shape!=b.shape:raise ValueError('image dimensions differ')
    d=np.abs(a-b)
    return dict(pixels=a.shape[0]*a.shape[1],exact_rgb_fraction=float(np.mean(np.all(d==0,axis=2))),mean_absolute_rgb_error=float(np.mean(d)),max_rgb_error=int(d.max()))

def run(rom,core,bank,private_out):
    b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256']
    fs={x['id']:x for x in m['fixtures']};h=LibretroHost(core);rows=[];visual=[]
    if private_out:private_out.mkdir(parents=True,exist_ok=True)
    try:
        h.load_rom(b,str(rom))
        for fid,buttons,frames,kind in CASES:
            fx=fs[fid];state=(bank/fx['save_state_path']).read_bytes();assert sha(state)==fx['hashes']['save_state_path'];h.load_state(state);h.frame_count=fx['frame'];w0=h.read_wram();assert sha(w0)==fx['hashes']['wram']
            ref0=observe(w0,'field');mid=ref0['active_map'];p=region(b,0x2d8f00+33*mid,33)
            # Background-only sample on three snapshots; stored screenshot exact hash checked.
            if fid in ('town_control','menu_closed','north_bridge_0027'):
                imgfile=bank/fx['reference_screenshot'];assert sha(imgfile.read_bytes())==fx['hashes']['reference_screenshot']
                ref=Image.open(imgfile).convert('RGB');view,offsets,errors=background_viewport(b,p,w0,*ref.size)
                metrics=compare_images(ref,view);visual.append(dict(id=fid,map=mid,offsets=offsets,errors=errors,**metrics))
                if private_out:view.save(private_out/(fid+'_bg_only.png'))
            native=MagitekNativeHost();native.load_wram(w0);native.load_sram(h.read_sram());native.set_context(2,fx['frame']);
            h.step(buttons,frames);wr=h.read_wram();r=observe(wr,'field');stable=(r['event_ptr']==0xca0000 and wr[0x84]==0 and r['active_map']>=3)
            ref=scope(wr,r['active_map'],r['party_tile']) if stable else {};issue=None
            try:
                tiles,w,ht,_=layer_layout(b,p,0);props=terrain(b,p[4]);occ=captured_occupancy(w0,w,ht);z=w0[0xb2]
                for _ in range(frames):native.step_map(buttons,mid,tiles,w,ht,props,z,occ,timed=True)
                ns=native.snapshot();nat=scope(bytes(native.state.wram),ns['maps'],list(ns['position']) if ns['position'] is not None else None)
            except ValueError as e:issue=str(e);nat={}
            comp=compare_snapshots(fid,ref,nat,required_dimensions=('maps','position','movement','inventory','character_states'))
            rows.append(dict(id=fid,kind=kind,frames=frames,reference_map=r['active_map'],reference_pos=r['party_tile'],reference_field_stable=stable,native_pos=native.snapshot()['position'],error=issue,comparison=comp))
    finally:h.close()
    return dict(movement_scope='Static ROM map, initial captured occupancy and experimental live height; no dynamic map edits or transitions',cases=len(rows),scoped_matches=sum(x['comparison']['status']=='match' for x in rows),divergent=sum(x['comparison']['status']=='divergent' for x in rows),incomplete=sum(x['comparison']['status']=='incomplete' for x in rows),rows=rows,visual_scope='Reference-conditioned background-only with normal field window/row masks and RGB565 reference palette; no sprites, color math, or wavy scrolling; compared to full SNES frames, no pixel-equivalence claim',visual=visual)

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--report',type=Path,required=True);p.add_argument('--private-out',type=Path);a=p.parse_args();r=run(a.rom,a.core,a.bank,a.private_out);a.report.write_text(json.dumps(r,indent=2)+'\n');print(json.dumps({k:v for k,v in r.items() if k!='rows'},indent=2));print([(x['id'],x['comparison']['status'],x['error']) for x in r['rows']])
