"""MGAS/ROM animation equivalence; synthetic tests run in public CI.
No extracted asset, ROM, or emulator state is bundled here.
"""
import ctypes as c
import hashlib, struct
import pytest
from studio_import import SHA
from test_gd170_animation_and_queue import Anim, anim_api, anim_run
from test_gd190_hit_paths import Group, AnimFrame, group_api
from test_gd130_hit import state, step, synthetic_rom
from test_trs_assets import rom, pack


def make_pack(*sections):
    header=b'MGAS'+struct.pack('<II',1,len(sections))+bytes.fromhex(SHA)
    directory=bytearray(); payload=bytearray()
    for kind,data in sections:
        directory+=struct.pack('<IIII',kind,0,44+16*len(sections)+len(payload),len(data))
        payload+=data
    b=header+directory+payload
    return b+hashlib.sha256(b).digest()


def scripts(*patches):
    b=bytearray(0x7fb2)
    for p, data in patches:b[p:p+len(data)]=data
    return make_pack((13,b))


@pytest.mark.parametrize('header,ticks',[(0,[1,2,3]),(0x10,[1,3,5]),(0x30,[1,5,9])])
def test_synthetic_mgas_rate(header,ticks):
    p=scripts((0,bytes((header,0,4,5,6,255))))
    a,frames,end=anim_run(anim_api(),p,0)
    assert frames==list(zip(ticks,(4,5,6))) and end==ticks[-1]+(header>>4)+1 and not a.active


@pytest.mark.parametrize('bad', ['missing','short','digest','truncated'])
def test_invalid_pack_atomic(bad):
    p=scripts((0,b'\x00\x00\x01\xff'));l=anim_api();a=Anim()
    assert l.magitek_anim_start(c.byref(a),p,len(p),0,0,0,0)==0
    before=bytes(a)
    malformed={'missing':make_pack((14,b'x')),'short':make_pack((13,b'\0'*16)),
        'digest':p[:-1]+bytes((p[-1]^1,)),'truncated':p[:-1]}[bad]
    assert l.magitek_anim_start(c.byref(a),malformed,len(malformed),0,0,0,0)==-1
    assert l.magitek_anim_step(c.byref(a),malformed,len(malformed))==-1 and bytes(a)==before


@pytest.mark.parametrize('opcode', [b'\xfa\xb2\x7f',b'\xbf\xff\xff',b'\xf8\xb2\x7f\x00\x00'])
def test_jump_outside_script_atomic(opcode):
    p=scripts((0,b'\0\0'+opcode));l=anim_api();a=Anim()
    assert l.magitek_anim_start(c.byref(a),p,len(p),0,0,0,0)==0
    before=bytes(a);assert l.magitek_anim_step(c.byref(a),p,len(p))==-2 and bytes(a)==before


def test_mgas_operand_boundary():
    p=scripts((0x7faf,b'\0\0\x81'));l=anim_api();a=Anim()
    assert l.magitek_anim_start(c.byref(a),p,len(p),0x7fb0,0,0,0)==-1
    assert l.magitek_anim_start(c.byref(a),p,len(p),0x7faf,0,0,0)==0
    before=bytes(a);assert l.magitek_anim_step(c.byref(a),p,len(p))==-2 and bytes(a)==before


def test_scheduler_atomic_and_single_clock(synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=group_api(n);g=Group();o=AnimFrame()
    p=scripts((0,b'\0\0\x01\xff'),(16,b'\x10\0\x02\x03\xff'),(32,b'\0\0\xfe'))
    for slot,pc in ((0,0),(2,16),(7,32)):
        assert l.magitek_anim_start(c.byref(g.threads[slot]),p,len(p),pc,1,0,0)==0
    before=(bytes(n.state),bytes(g),bytes(o))
    assert l.magitek_battle_anim_group_frame(c.byref(n.state),c.byref(g),p,len(p),c.byref(o))==5
    assert (bytes(n.state),bytes(g),bytes(o))==before
    g.threads[7].active=0;frame=n.state.frame_count;rng=w[0xbe]
    masks=[]
    for tick in range(1,6):
        assert l.magitek_battle_anim_group_frame(c.byref(n.state),c.byref(g),p,len(p),c.byref(o)) in (0,1)
        masks.append((o.active_mask,o.displayed_mask,o.ended_mask))
        assert n.state.frame_count==frame+tick and w[0xbe]==rng
    assert masks==[(5,5,0),(4,0,1),(4,4,0),(4,0,0),(0,0,4)]
    assert w[0x3aac]==0x41 # no premature renderer release


@pytest.mark.parametrize('monster,needs_step,magitek', [(1,0,0),(0,1,0),(0,0,0),(0,0,1)])
def test_real_script_equivalence(rom,pack,monster,needs_step,magitek):
    l=anim_api();a,b=Anim(),Anim()
    for t,data in ((a,rom),(b,pack)):
        assert l.magitek_anim_start(c.byref(t),data,len(data),0x6b40,monster,needs_step,magitek)==0
    assert bytes(a)==bytes(b)
    for tick in range(100):
        r=l.magitek_anim_step(c.byref(a),rom,len(rom));q=l.magitek_anim_step(c.byref(b),pack,len(pack))
        assert r==q and bytes(a)==bytes(b) and r>=0
        if r==2:return
    pytest.fail('unterminated script')


def test_real_scheduler_equivalence(rom,pack,synthetic_rom):
    a,aw=state();b,bw=state();assert step(a,synthetic_rom)[0]==step(b,synthetic_rom)[0]==1
    ga,gb=Group(),Group();oa,ob=AnimFrame(),AnimFrame();l=group_api(a)
    for i,m,mag in [(0,1,0),(2,0,0),(7,0,1)]:
        for g,d in ((ga,rom),(gb,pack)):
            assert l.magitek_anim_start(c.byref(g.threads[i]),d,len(d),0x6b40,m,0,mag)==0
    for tick in range(25):
        ra=l.magitek_battle_anim_group_frame(c.byref(a.state),c.byref(ga),rom,len(rom),c.byref(oa))
        rb=l.magitek_battle_anim_group_frame(c.byref(b.state),c.byref(gb),pack,len(pack),c.byref(ob))
        assert ra==rb and ra in (0,1)
        assert bytes(a.state)==bytes(b.state) and bytes(ga)==bytes(gb) and bytes(oa)==bytes(ob)
    assert oa.active_mask==0 and aw[0x3aac]==bw[0x3aac]==0x41


def index_api():
    f=anim_api().magitek_anim_start_index
    f.argtypes=[c.POINTER(Anim),c.c_char_p,c.c_size_t,c.c_uint,c.c_uint,c.c_uint,c.c_uint];f.restype=c.c_int
    return f


def test_index_synthetic():
    b=bytearray(0x7fb2);b[32:36]=b"\x10\x00\x01\xff"
    ptr=bytearray(1320);struct.pack_into('<H',ptr,130,32);struct.pack_into('<H',ptr,132,0x7fb2)
    p=make_pack((13,b),(18,ptr));f=index_api();a=Anim()
    assert f(c.byref(a),p,len(p),65,1,0,0)==0 and (a.pc,a.rate)==(34,2)
    before=bytes(a)
    for index in (66,660):assert f(c.byref(a),p,len(p),index,1,0,0)==-1 and bytes(a)==before
    missing=make_pack((13,b));assert f(c.byref(a),missing,len(missing),65,1,0,0)==-1 and bytes(a)==before


def test_real_all_indexed_starts(rom,pack):
    f=index_api();a,b=Anim(),Anim()
    for i in range(660):
        assert f(c.byref(a),rom,len(rom),i,1,0,0)==f(c.byref(b),pack,len(pack),i,1,0,0)==0
        assert bytes(a)==bytes(b)
        assert a.pc==struct.unpack_from('<H',rom,0x11ead8+i*2)[0]+2
    assert f(c.byref(a),pack,len(pack),65,1,0,0)==0 and a.pc==0x6b42
