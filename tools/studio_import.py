"""Local-only FF3 USA 1.0 resource previews; never distributes ROM data."""
import argparse, hashlib, json, zipfile, re
from pathlib import Path
from PIL import Image
SHA='0f51b4fca41b7fd509e4b8f9d543151f68efa5e97b08493e4b2a0c06f5d8d5e2'
NAMES='Terra Locke Cyan Shadow Edgar Sabin Celes Strago Relm Setzer Mog Gau Gogo Umaro Soldier Imp Leo Banon Esper_Terra Merchant Ghost Kefka Gestahl'.split()
PALETTES=[2,1,4,4,0,0,0,3,3,4,5,3,3,5]
def read_rom(path):
    if zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            files=[x for x in z.infolist() if x.filename.lower().endswith(('.sfc','.smc')) and x.file_size in (3145728,3146240)]
            if len(files)!=1: raise ValueError('Expected exactly one ROM')
            b=z.read(files[0])
    else: b=Path(path).read_bytes()
    if len(b)==3146240: b=b[512:]
    if hashlib.sha256(b).hexdigest()!=SHA: raise ValueError('ROM not FF3 USA 1.0')
    return b
def word(b,p): return int.from_bytes(b[p:p+2],'little')
def decode_tile(data):
    if len(data)!=32: raise ValueError('4bpp tile must contain 32 bytes')
    return [sum(((data[(p//2)*16+y*2+p%2]>>(7-x))&1)<<p for p in range(4)) for y in range(8) for x in range(8)]
def palette(b,n):
    if not 0<=n<32: raise ValueError('palette')
    return [(v*255//31,w*255//31,z*255//31,255 if i else 0) for i,(v,w,z) in enumerate([(c&31,(c>>5)&31,(c>>10)&31) for c in [word(b,0x268000+n*32+i*2) for i in range(16)]])]
def sprite_ptr(b,i): return word(b,0xd0f2+2*i)|b[0xd23c+2*i]<<16
def decode_lzss(data,limit=65536):
    if len(data)<2: raise ValueError('short LZSS header')
    end=word(data,0)
    if not 2<=end<=len(data): raise ValueError('invalid LZSS length')
    ring=bytearray(2048); pos=2014; p=2; result=bytearray()
    while p<end:
        flag=data[p]; p+=1
        for bit in range(8):
            if p>=end: break
            if flag & (1<<bit):
                value=data[p]; p+=1; seq=[value]
                for v in seq:
                    ring[pos]=v; pos=(pos+1)&2047; result.append(v)
            else:
                if p+2>end: raise ValueError('truncated LZSS reference')
                token=word(data,p); p+=2
                for j in range((token>>11)+3):
                    v=ring[(token+j)&2047]; ring[pos]=v; pos=(pos+1)&2047; result.append(v)
            if len(result)>limit: raise ValueError('LZSS output limit')
    return bytes(result)
def extract(b,out):
    out.mkdir(parents=True,exist_ok=True); actors=[]
    for i,name in enumerate(NAMES):
        addr=sprite_ptr(b,i); end=sprite_ptr(b,i+1); size=end-addr
        if not 0xd50000<=addr<end<=0xd83000 or size%32: raise ValueError('unexpected sprite pointer')
        tiles=size//32; pal=PALETTES[i] if i<len(PALETTES) else 0
        colors=palette(b,pal); im=Image.new('RGBA',(128,((tiles+15)//16)*8)); start=addr-0xc00000
        for t in range(tiles):
            tile=Image.new('RGBA',(8,8)); tile.putdata([colors[j] for j in decode_tile(b[start+t*32:start+t*32+32])]); im.paste(tile,((t%16)*8,(t//16)*8))
        f=f'actor_{i:02x}.png'; im.save(out/f); actors.append(dict(id=i,name=name,address=f'{addr:06X}',tiles=tiles,palette=pal,palette_confirmed=i<len(PALETTES),image=f))
    maps=[dict(id=i,address=f'{0xed8f00+33*i:06X}',raw=b[0x2d8f00+33*i:0x2d8f00+33*(i+1)].hex(),tile_property_index=b[0x2d8f00+33*i+4]) for i in range(415)]
    layouts={}
    for m in maps:
        prop=bytes.fromhex(m['raw']); idx=word(prop,13)&1023; width=16<<(prop[23]>>6); height=16<<((prop[23]>>4)&3)
        m.update(layout=idx,width=width,height=height)
        if not 0<idx<350: continue
        if idx not in layouts:
            ptr=int.from_bytes(b[0x19cd90+idx*3:0x19cd93+idx*3],'little')+0x19d1b0
            if not 0x19d1b0<=ptr<0x1e0000: raise ValueError('layout pointer')
            layouts[idx]=decode_lzss(b[ptr:0x1e0000],16384)
        data=layouts[idx]
        # A tile-ID visualization, never a reconstructed background.
        if len(data)<width*height: continue
        im=Image.new('RGB',(width,height)); im.putdata([((v*53)%256,(v*97)%256,(v*193)%256) for v in data[:width*height]])
        f=f'map_{m["id"]:03x}.png'; im.save(out/f); m['image']=f
    # Event preview: map startup pointers, not an interpreter.
    events=[dict(map=i,offset=int.from_bytes(b[0x11fa00+i*3:0x11fa03+i*3],'little')) for i in range(415)]
    result=dict(rom_sha256=SHA,actors=actors,maps=maps,events=events)
    (out/'catalog.json').write_text(json.dumps(result,indent=2),encoding='utf8');return result
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('rom',type=Path);p.add_argument('--out',type=Path,default=Path('studio/local_assets'));a=p.parse_args();r=extract(read_rom(a.rom),a.out);print({k:len(r[k]) for k in ('actors','maps','events')})
