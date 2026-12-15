import ctypes, json, os, sys
from pathlib import Path
import pytest
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'tools')]
from studio_scene import *
from studio_animation import *
from magitek.native_host import MagitekNativeHost

@pytest.fixture(scope='module')
def rom():
    path=os.getenv('MAGITEK_TEST_ROM')
    if not path: pytest.skip('Private ROM unavailable')
    return read_rom(Path(path))

def test_2bpp_bitplanes():
    b=bytes([0x80,0x40]+[0]*14)
    assert decode_2bpp(b)[:8]==[1,2,0,0,0,0,0,0]
    with pytest.raises(ValueError): decode_2bpp(b[:-1])

def test_animated_counter_wrap():
    assert [counter_phase(256,t,0x600) for t in range(9)]==[0,0,1,1,2,2,3,3,0]
    assert counter_phase(0xffff,2,0x600)==3
    with pytest.raises(ValueError):counter_phase(1,-1,0x600)

@pytest.mark.parametrize('i',range(20))
def test_bg12_real_animation(rom,i):
    p=bytes(27)+bytes([i])+bytes(5); v=bytes(32768)
    desc=bg12_descriptors(rom,i); assert len(desc)==16
    initial=bg12_graphics(rom,p,v,0)
    for k,(_,f) in enumerate(desc):
        assert initial[0x5000+k*128:0x5080+k*128]==rom[0x260000+f[0]:0x260000+f[0]+128]
    for ticks in (1,2,64,255,256):
        out=bg12_graphics(rom,p,v,ticks)
        assert out[:0x5000]==v[:0x5000] and out[0x5800:]==v[0x5800:]
        assert out[0x5400:0x5800]==initial[0x5400:0x5800]

@pytest.mark.parametrize('i',range(1,7))
def test_bg3_real_animation(rom,i):
    p=bytes(27)+bytes([i<<5])+bytes(5);raw=bytes(4160)
    start=0x97ad+word(rom,0x979f+(i-1)*2)
    size=word(rom,start+2);speed=word(rom,start)
    frames=decompress(rom,0x26cdc0,0x26cda0,i-1,6,3,0x26f200)
    for t in range(1,33):
        out=bg3_graphics(rom,p,raw,t);off=word(rom,start+4+2*counter_phase(speed,t,0xe00))
        assert out[:64]==raw[:64] and out[64:64+size]==frames[off:off+size] and out[64+size:]==raw[64+size:]

def test_walk_pose():
    assert [walk_pose(0,0,i,0,1) for i in (0,8,16,24)]==[4,5,4,3]
    assert [walk_pose(1,i,0,1,0) for i in (0,8,16,24)]==[0x47,0x48,0x47,0x46]
    assert walk_pose(2,1,16,0,1,ladder=True)==4
    assert walk_pose(0,0,0,0,0,previous=17)==17
    assert walk_pose(3,0,0,1,1,diagonal_tile=True,vblank=12)==6

def test_special_pose():
    assert [special_pose(i,0,1,0) for i in (0,3,4,8)]==[0,0,64,0]
    assert special_pose(32,3,2,2)==0x33
    assert special_pose(12,0,3,3)==0x2b
    with pytest.raises(ValueError): special_pose(0,4,0,0)

def test_graph_real(rom):
    g=graph(map_records(rom));assert len(g['nodes'])==415 and len(g['edges'])==1281
    assert sum(not e['target_in_catalog'] for e in g['edges'])==74
    assert route(g,19,39)==[19,39]
    assert route(g,19,19)==[19]
    with pytest.raises(ValueError):route(g,19,512)

def test_graph_directed_and_external():
    g=graph([{'id':0,'short':[{'target':1},{'target':99}],'long':[]},{'id':1,'short':[],'long':[]}]);assert route(g,0,1)==[0,1] and route(g,1,0) is None

def test_npc_flags(rom):
    m=map_records(rom);alln=[n for x in m for n in x['npcs']];assert len(alln)==2193
    for n in alln:
        r=bytes.fromhex(n['raw']);assert n['switch']==((word(r,2)>>6)&255)
        assert n['palette']==(r[2]>>2)&7
    n=alln[0]; w=bytearray(131072); assert not npc_enabled(n,w)
    w[0x1ee0+(n['switch']>>3)]|=1<<(n['switch']&7);assert npc_enabled(n,w)
    with pytest.raises(ValueError):npc_enabled(n,w[:-1])

@pytest.mark.parametrize('i',[19,39])
def test_bg3_and_priority(rom,i):
    p=region(rom,0x2d8f00+i*33,33)
    im=bg3(rom,p); assert im.getbbox() and im.size[0]%16==0
    c,third,errs=composite(rom,p,2); assert c.getbbox() and third is not None and not errs
    for layer in (0,1):
        both=render_layer(rom,p,layer,animation_ticks=2)[0]
        lo=render_layer(rom,p,layer,False,2)[0];hi=render_layer(rom,p,layer,True,2)[0]
        from PIL import ImageChops
        black=Image.new("RGBA",both.size,(0,0,0,255))
        a=Image.alpha_composite(black,Image.alpha_composite(lo,hi)).convert("RGB")
        b=Image.alpha_composite(black,both).convert("RGB")
        assert ImageChops.difference(a,b).getbbox() is None

def test_all_bg3_layouts(rom):
    cache={}; hits=0; empty=0
    for i in range(415):
        p=region(rom,0x2d8f00+i*33,33)
        try: ids,w,h,_=layer_layout(rom,p,2,cache)
        except ValueError as e:
            assert str(e)=='empty layout';empty+=1;continue
        raw=decompress(rom,0x268780,0x26cd60,(word(p,10)>>4)&63,19,3,0x26cd60)
        assert len(raw)==4160 and len(ids)==w*h;hits+=1
    assert (hits,empty)==(135,280)

def init(n,mapid,x,y):
    n.lib.magitek_field_init(ctypes.byref(n.state),mapid,x,y)

def test_native_collision_optin():
    n=MagitekNativeHost();init(n,19,1,1);tiles=bytes(9); props=bytearray(512);props[0]=3;props[256]=15
    # A destination NPC blocks a regular tile; no movement or step increment.
    occupied=bytearray(9);occupied[5]=1
    n.step_map(('RIGHT',),19,tiles,3,3,props,2,occupied)
    assert n.snapshot()['position']==(1,1) and int.from_bytes(bytes(n.state.wram[0x1866:0x1869]),'little')==0
    # Permit right movement; release input and complete the existing tile motion.
    n.step_map(('RIGHT',),19,tiles,3,3,props,2)
    for _ in range(15): n.step_map((),19,tiles,3,3,props,2)
    assert n.snapshot()['position']==(2,1)
    assert int.from_bytes(bytes(n.state.wram[0x1866:0x1869]),'little')==1
    n.step_map(('RIGHT',),19,tiles,3,3,props,2)
    assert n.snapshot()['position']==(2,1)

def test_native_bad_map_atomic():
    n=MagitekNativeHost();init(n,19,1,1);b=bytes(n.state)
    for args in [(20,bytes(9),3,3,bytes(512),2,None),(19,bytes(8),3,3,bytes(512),2,None),(19,bytes(9),3,3,bytes(511),2,None),(19,bytes(9),3,3,bytes(512),2,bytes(1))]:
        with pytest.raises(ValueError):n.step_map(('UP',),*args)
        assert bytes(n.state)==b

def test_real_map_collision(rom):
    p=region(rom,0x2d8f00+19*33,33);tiles,w,h,_=layer_layout(rom,p,0);props=terrain(rom,p[4])
    n=MagitekNativeHost(); f=n.lib.magitek_probe_map_move;f.argtypes=[ctypes.c_char_p,ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint8,ctypes.c_uint8,ctypes.c_uint8];f.restype=ctypes.c_int
    chosen={}
    for y in range(1,h-1):
        for x in range(1,w-1):
            ans=f(tiles,len(tiles),w,h,props,len(props),x,y,2,0,2)
            if ans in (0,1):chosen.setdefault(ans,(x,y))
            if len(chosen)==2:break
        if len(chosen)==2:break
    assert len(chosen)==2
    for allowed,(x,y) in chosen.items():
        init(n,19,x,y)
        for _ in range(16): n.step_map(('RIGHT',),19,tiles,w,h,props,2)
        assert n.snapshot()['position']==(x+allowed,y)

def test_height_both_levels_is_valid():
    n=MagitekNativeHost();init(n,19,1,1);props=bytearray(512);props[0]=3;props[256]=15
    for _ in range(16):n.step_map(('RIGHT',),19,bytes(9),3,3,props,3)
    assert n.snapshot()['position']==(2,1)

def test_reference_window_and_rgb565():
    from gd35_reference import main_screen_rows,rgb565_ref
    w=bytearray(131072)
    for i in range(27):
        n=7 if not i else 8; at=0x7dbd+3*i;w[at]=0x80|n;w[at+1:at+3]=(0x8173 if not i else 0x8163).to_bytes(2,'little')
    w[0x8163:0x8173]=bytes([23,19])*8
    rows=main_screen_rows(w,224);assert list(rows[:7])==[0]*7 and list(rows[7:215])==[23]*208 and list(rows[215:])==[0]*9
    assert rgb565_ref(31|(31<<5)|(31<<10))==(255,250,255)
    w[0x7dbd]=0
    with pytest.raises(ValueError):main_screen_rows(w,224)

def test_gd35_private_bank():
    import hashlib
    path=os.getenv('MAGITEK_GD35_BANK')
    if not path:pytest.skip('GD35 private reference bank unavailable')
    p=Path(path);m=json.loads((p/'manifest.json').read_text());f={x['id']:x for x in m['fixtures']}
    assert len(f)==7 and m['reference_replays']==2
    assert len({x['hashes']['save_state_path'] for x in f.values()})==7
    for x in f.values():
        for k in ('save_state_path','sram_path','reference_screenshot'):assert hashlib.sha256((p/x[k]).read_bytes()).hexdigest()==x['hashes'][k]
    assert f['bridge_wall_approach']['observation']['object_xy_fixed']==f['bridge_wall_blocked']['observation']['object_xy_fixed']
    assert f['bridge_east_turn']['observation']['party_tile']!=f['bridge_east_turn']['observation']['object_xy_tile']
    assert f['bridge_event_start']['observation']['event_ptr']==0xcc9d1c
