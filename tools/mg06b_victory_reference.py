#!/usr/bin/env python3
"""Compare fixed WRAM scopes against hash-verified Snes9x 1.63 R04 captures.
Optional --core replays original controller route from each pre-capture.
The offline mode is NOT a fresh emulator run. No private payload is output.
"""
import argparse, ctypes as c, hashlib, json, sys, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT));sys.path.insert(0,str(ROOT/'tests'))
from studio_import import read_rom, SHA
from magitek.native_host import MagitekNativeHost
from magitek.libretro_host import LibretroHost
from test_mgas_victory import Receipt
from test_mgas_victory_finish import Tables, Finish, api
from import_shared_assets import build_pack
CORE_SHA='370989f3d3873442299a6389718abb3bd369246daa1103b81f57c249bc1731b3'
PAIRS=(('guard_reward_xp','guard_victory_field'),('lobo_reward_xp','lobo_victory_field'),('third_guard_reward','third_guard_victory'))
# Saved character records, gil, item lists, magic/skills, globals, Veldt bits.
# Do not include field map, timer, event or other unrelated state in acceptance.
RANGES=((0x1600,0x1850),(0x1860,0x1863),(0x1869,0x1a69),(0x1a6e,0x1d4d),(0x1dc9,0x1e1d))
SCOPE=sorted({i for a,b in RANGES for i in range(a,b)})
def sha(b):return hashlib.sha256(b).hexdigest()
def require(ok,msg):
    if not ok:raise RuntimeError(str(msg))
def raw_wram(data):
    require(data.startswith(b'#!s9xsnp:0014\n'),'unrecognized save-state format')
    pos=14;found=None
    while pos<len(data):
        tag=data[pos:pos+3];header=data[pos:pos+11]
        require(len(header)==11 and header[3:4]==b':' and header[10:11]==b':' and header[4:10].isdigit(),'invalid chunk header')
        n=int(header[4:10]);pos+=11;require(pos+n<=len(data),'truncated chunk')
        if tag==b'RAM':
            require(found is None and n==131072,'invalid RAM chunk');found=data[pos:pos+n]
        pos+=n
    require(found is not None,'missing RAM chunk');return found

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--rom',required=True,type=Path);p.add_argument('--fixtures',required=True,type=Path);p.add_argument('--core',type=Path);p.add_argument('--out',type=Path);a=p.parse_args()
    rom=read_rom(a.rom);require(sha(rom)==SHA,'ROM identity');pack=build_pack(rom)
    route_path=ROOT/'fixtures/r04_route.json';route=json.loads(route_path.read_text());branches={b['name']:b for b in route['branches']}
    if a.core:require(sha(a.core.read_bytes())==CORE_SHA,'core identity')
    results=[]
    with zipfile.ZipFile(a.fixtures) as z:
        m=json.loads(z.read('fixtures/r04/manifest.json'));require(m['rom_sha256']==SHA and m['core_sha256']==CORE_SHA and m['anchor_verified'],'reference identity')
        require(sha(route_path.read_bytes())==m['route_sha256'],'route identity')
        fs={f['id']:f for f in m['fixtures']}
        def capture(name):
            f=fs[name];data=z.read('fixtures/r04/'+f['save_state_path']);require(sha(data)==f['hashes']['save_state_path'],'state hash');w=raw_wram(data);require(sha(w)==f['hashes']['wram'],'WRAM hash');return f,data,w
        for pre_name,post_name in PAIRS:
            p,ss,pre=capture(pre_name);q,_,post=capture(post_name)
            if a.core:
                require(p['branch']==q['branch'],'route branch');h=LibretroHost(a.core)
                try:
                    h.load_rom(rom);h.load_state(ss);require(h.read_wram()==pre,'initial emulator WRAM')
                    for step in branches[p['branch']]['steps'][p['after_step']:q['after_step']]:h.step(tuple(step['buttons']),step['frames'])
                    require(h.read_wram()==post,'fresh Snes9x replay diverged')
                finally:h.close()
            variants=[]
            for source in (rom,pack):
                n=MagitekNativeHost();n.load_wram(pre);n.set_context(4,p['frame']);l=api(n);t=Tables();xp=Receipt();receipt=Finish();s=c.byref(n.state)
                require(l.magitek_victory_tables(source,len(source),c.byref(t))==1,'tables')
                require(l.magitek_battle_win_rewards(s,c.byref(xp))==1,'XP/gil')
                require(l.magitek_battle_finish_victory(s,c.byref(t),c.byref(xp),c.byref(receipt))==1,'finish')
                variants.append(bytes(n.state.wram))
            require(variants[0]==variants[1],'ROM/MGAS mismatch');w=variants[0];diff=[i for i in SCOPE if w[i]!=post[i]]
            require(not diff,('scope mismatch',pre_name,[hex(i) for i in diff]))
            results.append(dict(pre=pre_name,post=post_name,scope_bytes=len(SCOPE),scope_mismatches=len(diff),save_mirror_bytes=2560,save_mirror_mismatches=sum(w[i]!=post[i] for i in range(0x1600,0x2000)),rom_mgas_equal=True))
    report=dict(reference='Snes9x 1.63 R04 hash-verified archived captures',fresh_emulator_replay=bool(a.core),scope='ordinary victory reward/save fields only, not field graphics or termination',cases=results)
    text=json.dumps(report,indent=2)+'\n';print(text,end='')
    if a.out:a.out.write_text(text)
if __name__=='__main__':main()
