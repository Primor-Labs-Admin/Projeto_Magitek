#!/usr/bin/env python3
"""Rebuild private GD150 reference trace (frames 42..799, no inputs)."""
import argparse,json
from pathlib import Path
from gd35_extend_bank import read_rom,sha,LibretroHost

def capture(rom,core,bank,out):
    b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text())
    assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256']
    a=next(x for x in m['fixtures'] if x['id']=='bridge_ordinary_loop_anchor');ss=(bank/a['save_state_path']).read_bytes();assert sha(ss)==a['hashes']['save_state_path']
    h=LibretroHost(core)
    try:
        h.load_rom(b,str(rom));h.load_state(ss);w=h.read_wram();assert sha(w)==a['hashes']['wram']
        with out.open('xb') as f:
            f.write(w)
            for _ in range(43,800):h.step((),1);f.write(h.read_wram())
    finally:h.close()
    return sha(out.read_bytes())
if __name__=='__main__':
    p=argparse.ArgumentParser();[p.add_argument('--'+x,type=Path,required=True) for x in ('rom','core','bank','out')];a=p.parse_args();print(capture(a.rom,a.core,a.bank,a.out))
