import ctypes as c
from pathlib import Path
import pytest

@pytest.fixture(scope='module')
def api():
    lib=c.CDLL(str(Path(__file__).resolve().parents[1]/'native/build/libmagitek.so'))
    p=c.POINTER(c.c_uint8)
    lib.magitek_display_mask.argtypes=[p,c.c_size_t,p,c.c_size_t,c.c_size_t,c.c_size_t,c.c_int]
    lib.magitek_nearest_row.argtypes=[p,c.c_size_t,c.POINTER(c.c_int),c.c_size_t]
    lib.magitek_fast_forward.argtypes=[c.POINTER(c.c_int),c.c_int,c.c_int]
    lib.magitek_frame_ms.argtypes=[c.c_int];lib.magitek_frame_ms.restype=c.c_double
    return lib

@pytest.mark.parametrize('mode',range(4))
@pytest.mark.parametrize('inplace',[True,False])
def test_mask(api,mode,inplace):
    w,h=4,3; n=w*h*3; raw=bytes((i*17)%256 for i in range(n)); src=(c.c_uint8*n).from_buffer_copy(raw); dst=src if inplace else (c.c_uint8*n)()
    assert api.magitek_display_mask(dst,n,src,n,w,h,mode)==0
    expected=[]
    for y in range(h):
        for x in range(w):
            for channel in range(3):
                v=raw[(y*w+x)*3+channel]; gain=256
                if mode==1 and y%2: gain=192
                if mode==2: gain=(256 if x%3==channel else 220)*(192 if y%2 else 256)//256
                if mode==3: gain=(256 if x%3==channel else 232)*(240 if y%2 else 256)//256
                expected.append(v*gain//256)
    assert bytes(dst)==bytes(expected)
    if not inplace: assert bytes(src)==raw

@pytest.mark.parametrize('w,h,mode,n',[(0,2,1,12),(2,0,1,12),(2,2,4,12),(2,2,-1,12),(2,2,1,11),(2**63,2,1,12)])
def test_invalid_mask(api,w,h,mode,n):
    src=(c.c_uint8*12)(*range(12)); dst=(c.c_uint8*12)(*([99]*12)); assert api.magitek_display_mask(dst,n,src,12,w,h,mode)==-1; assert bytes(dst)==bytes([99]*12)

def test_overlap(api):
    buf=(c.c_uint8*13)(*range(13)); dst=c.cast(c.byref(buf,1),c.POINTER(c.c_uint8)); assert api.magitek_display_mask(dst,12,buf,12,2,2,1)==-1; assert list(buf)==list(range(13))

@pytest.mark.parametrize('row',[[0,0,0],[1],[0,1,0,0,0,1,0],[1,0,1],[2,1,2,0]])
def test_nearest(api,row):
    n=len(row); src=(c.c_uint8*n)(*row); out=(c.c_int*n)(); assert api.magitek_nearest_row(src,n,out,n)==0
    indices=[i for i,k in enumerate(row) if k==1]; assert list(out)==[min(indices,key=lambda j:(abs(j-i),j)) if indices else -1 for i in range(n)]

def test_pacing(api):
    state=c.c_int(0)
    for req,eligible,want in [(1,0,0),(0,1,0),(1,1,1),(0,1,1),(1,1,0),(1,1,1),(0,0,0)]:
        assert api.magitek_fast_forward(c.byref(state),req,eligible)==state.value==want
        assert api.magitek_frame_ms(state.value)==pytest.approx(1000/(120 if want else 60))
