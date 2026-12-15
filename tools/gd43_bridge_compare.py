#!/usr/bin/env python3
"""Additional real-map collision cases; legacy vs opt-in C99 path."""
from gd35_reference import *
BRIDGE_CASES=[('bridge_wall_approach',('UP',),32),('bridge_wall_blocked',('RIGHT',),16),('bridge_east_turn',('UP',),48),('bridge_upper_crossing',('UP',),32)]
def run_bridge(rom,core,bank):
    b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256'];fs={f['id']:f for f in m['fixtures']};h=LibretroHost(core);report=[]
    try:
        h.load_rom(b,str(rom))
        for id,btn,frames in BRIDGE_CASES:
            fx=fs[id];ss=(bank/fx['save_state_path']).read_bytes();assert sha(ss)==fx['hashes']['save_state_path'];h.load_state(ss);h.frame_count=fx['frame'];w0=h.read_wram();assert sha(w0)==fx['hashes']['wram'];h.step(btn,frames);wr=h.read_wram();rr=observe(wr,'field');assert rr['active_map']==39 and rr['event_ptr']==0xca0000 and not wr[0x84]
            ref=scope(wr,rr['active_map'],rr['party_tile']);mid=39;p=region(b,0x2d8f00+mid*33,33);tiles,w,ht,_=layer_layout(b,p,0);props=terrain(b,p[4]);occ=captured_occupancy(w0,w,ht)
            res={'id':id,'inputs':btn,'frames':frames,'reference':{'position':rr['party_tile'],'fixed':rr['object_xy_fixed'],'steps':rr['saved_steps']}}
            for mode in ('legacy','map_collision','timed'):
                n=MagitekNativeHost();n.load_wram(w0);n.set_context(2,fx['frame'])
                if mode=='legacy':n.step(btn,frames)
                else:
                    for _ in range(frames):n.step_map(btn,mid,tiles,w,ht,props,w0[0xb2],occ,timed=mode=='timed')
                oo=observe(bytes(n.state.wram),'field');nat=scope(bytes(n.state.wram),oo['active_map'],oo['party_tile']);c=compare_snapshots(id,ref,nat,required_dimensions=('maps','position','movement','inventory','character_states'));res[mode]={'position':oo['party_tile'],'fixed':oo['object_xy_fixed'],'steps':oo['saved_steps'],'status':c['status'],'divergences':c['divergences']}
            report.append(res)
    finally:h.close()
    return report
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();r=run_bridge(a.rom,a.core,a.bank);a.report.write_text(json.dumps(r,indent=2)+'\n');print([(x['id'],x['legacy']['status'],x['map_collision']['status']) for x in r])
