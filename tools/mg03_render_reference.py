#!/usr/bin/env python3
"""Scoped private Snes9x pixel differential. No images or asset data emitted."""
import argparse, ctypes as c, json
from pathlib import Path
import numpy as np
from gd210_reference import CORE_SHA, ANCHOR_SHA, ANCHOR_WRAM, sha, require
from magitek.libretro_host import LibretroHost
from magitek.native_host import MagitekNativeHost
from studio_import import read_rom, SHA
from import_shared_assets import build_pack


def run(rom, core, anchor):
    r=read_rom(rom);ss=anchor.read_bytes()
    require(sha(r)==SHA and sha(core.read_bytes())==CORE_SHA and sha(ss)==ANCHOR_SHA,'identity')
    h=LibretroHost(core)
    try:
        h.load_rom(r);h.load_state(ss);require(sha(h.read_wram())==ANCHOR_WRAM,'anchor WRAM')
        h.step((),1);w=h.read_wram();image=h.last_frame_rgb
        require(image.shape==(224,256,3),'frame shape')
        pack=build_pack(r);native=MagitekNativeHost();f=native.lib.magitek_render_monster
        f.argtypes=[c.c_void_p,c.c_size_t,c.c_uint,c.c_uint,c.c_void_p,c.c_size_t];f.restype=c.c_int
        records=[]
        # S3617 and sprite.asm: use the actual monster IDs and positions,
        # no position search. Scope excludes transparent/background pixels.
        for slot in range(6):
            i=int.from_bytes(w[0x2001+2*slot:0x2003+2*slot],'little')
            if i==65535:continue
            x,y=w[0x80c3+2*slot],w[0x80cf+2*slot]
            require((w[0x80f3+2*slot]^w[0x617e+2*slot])&1==0,'fixture not unflipped')
            a=(c.c_uint8*(128*128*4))();b=type(a)()
            require(f(r,len(r),i,0,a,len(a))==1 and f(pack,len(pack),i,0,b,len(b))==1,'sprite')
            require(bytes(a)==bytes(b),'ROM/MGAS pixels')
            rgba=np.ctypeslib.as_array(b).reshape((128,128,4));yy,xx=np.where(rgba[:,:,3])
            require(len(xx)>0 and x+xx.max()<256 and y+yy.max()<224,'sprite extent')
            err=np.abs(image[y+yy,x+xx].astype('int16')-rgba[yy,xx,:3])
            # Snes9x host expands 5/6-bit RGB using floor scaling, while
            # native expands BGR555 by bit replication. Bound fixed at 2.
            require(int(err.max())<=2,'pixel mismatch')
            records.append({'slot':slot,'id':i,'x':x,'y':y,'opaque_pixels':len(xx),'max_channel_delta':int(err.max())})
        require(len(records)==4 and sum(v['opaque_pixels'] for v in records)==5848,'scope')
        return {'rom_sha256':SHA,'core_sha256':CORE_SHA,'anchor_sha256':ANCHOR_SHA,
                'relative_frame':43,'width':256,'height':224,'scope':'opaque monster pixels only; original WRAM coordinates',
                'tolerance_per_rgb_channel':2,'opaque_pixels':5848,'outside_tolerance':0,'slots':records,
                'rom_mgas_identical':True,'full_composite_compared':False}
    finally:h.close()

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for v in ('rom','core','anchor','report'):p.add_argument('--'+v,type=Path,required=True)
    a=p.parse_args();r=run(a.rom,a.core,a.anchor);a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(r,indent=2)+'\n');print(json.dumps(r,indent=2))
