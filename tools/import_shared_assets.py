#!/usr/bin/env python3
"""Private FF3 USA1.0 asset pack. No ROM or generated pack is released."""
import argparse, hashlib, os, struct, tempfile
from pathlib import Path
from studio_import import read_rom, SHA
# M02/M06/M08/M09 of Magitek Bible 2.0; match GD190 table readers.
# type, label, file offset, length
TABLES = (
    (1, 'formations_with_lookahead', 0xF6200, 576*15+1),
    (2, 'monster_properties', 0xF0000, 384*32),
    (3, 'formation_aux', 0xF5900, 576*4),
    (4, 'magic_properties', 0x46AC0, 256*14),
    (5, 'item_properties', 0x185000, 256*30),
    (6, 'shops', 0x47AC0, 128*9),
    (7, 'map_properties', 0x2D8F00, 415*33),
    (8, 'initial_character_properties', 0x2D7CA0, 64*22),
    (9, 'rng_table', 0xFD00, 256),
    (10, 'monster_ai_pointers', 0xF8400, 384*2),
    (11, 'monster_ai_scripts', 0xF8700, 0x3950),
    (12, 'command_wait', 0x2067B, 32),
    # M04; KB S269:L143-153. Event range is opaque (includes initial-animation pointers).
    (13, 'battle_animation_scripts', 0x100000, 0x7FB2),
    (14, 'battle_animation_properties', 0x107FB2, 406*14),
    (15, 'battle_event_pointers', 0x109800, 33*2),
    (16, 'battle_event_data', 0x109842, 0xCF4A-0x9842),
    (17, 'battle_animation_frames', 0x110141, 0xEAD8-0x0141),
    (18, 'battle_animation_pointers', 0x11EAD8, 0xF000-0xEAD8),
)

def build_pack(rom):
    if len(rom) != 3145728 or hashlib.sha256(rom).hexdigest()!=SHA:
        raise ValueError('FF3 USA 1.0 required')
    header=b'MGAS'+struct.pack('<II',1,len(TABLES))+bytes.fromhex(SHA)
    offset=len(header)+16*len(TABLES); directory=bytearray(); payload=bytearray()
    for typ,name,start,length in TABLES:
        block=rom[start:start+length]
        if len(block)!=length: raise ValueError(name)
        directory+=struct.pack('<IIII',typ,0,offset,length)
        payload+=block; offset+=length
    data=header+directory+payload
    return data+hashlib.sha256(data).digest()

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('rom',type=Path);p.add_argument('out',type=Path);a=p.parse_args()
    if a.out.suffix.lower()!='.mgas': p.error('output must be .mgas')
    if a.out.exists(): p.error('refusing to overwrite existing asset pack')
    data=build_pack(read_rom(a.rom));a.out.parent.mkdir(parents=True,exist_ok=True)
    fd,temp=tempfile.mkstemp(prefix='.magitek-',dir=a.out.parent)
    try:
        with os.fdopen(fd,'wb') as f: f.write(data);f.flush();os.fsync(f.fileno())
        os.link(temp,a.out) # atomic no-clobber; same directory
    finally: os.unlink(temp)
    print(f'{len(TABLES)} sections, {len(data)} bytes, SHA256 {hashlib.sha256(data).hexdigest()}; private local data only')
if __name__=='__main__':main()
