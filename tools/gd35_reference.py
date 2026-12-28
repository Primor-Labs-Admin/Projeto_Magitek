"""GD35: how the original lays out the field screen rows."""
import numpy as np
from studio_scene import word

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
