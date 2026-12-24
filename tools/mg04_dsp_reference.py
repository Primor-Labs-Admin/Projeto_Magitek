#!/usr/bin/env python3
"""Synthetic PCM reference using unmodified TRS DEV07.1 DSP; no IPL or game assets."""
import argparse, hashlib, os, shutil, subprocess, tempfile
from pathlib import Path
BLOBS={'dsp.c':'529a71448fa35a0f740fcdffc71a7efdeb5862dc','dsp.h':'8b7e06d0289c11030e3ec96d740daf46de050f5c','apu.h':'fdb7f7693967f80fff5ac9515af2b27681f40bfe','spc.h':'0bc50098fc86a3bd39b6ffa2f98ff9c2b9cef321','statehandler.c':'2629ef962874ddbff16af29d99f85044a7f60d82','statehandler.h':'037bb9926737cc5f8da36040f375734740d11b94'}
EXPECTED='44b43315ff9a308328667603070a78c10b3995119fd1f9f3f57cea88ed591cbd'
MAIN='#include "apu.h"\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\nint main(void){\n    Apu *a=calloc(1,sizeof *a); if(!a)return 1;\n    Dsp *d=dsp_init(a);if(!d)return 2;dsp_reset(d);\n    const unsigned char b[]={0xa3,0x12,0x34,0x56,0x77,0x98,0xab,0xcd,0xef};\n    memcpy(a->ram+0x1000,b,sizeof b);a->ram[0x301]=0x10;a->ram[0x303]=0x10;\n    dsp_write(d,0x6c,0x20);dsp_write(d,0x5d,3);dsp_write(d,0x0c,127);dsp_write(d,0x1c,127);\n    dsp_write(d,0,127);dsp_write(d,1,127);dsp_write(d,2,0);dsp_write(d,3,16);dsp_write(d,4,0);\n    dsp_write(d,5,0);dsp_write(d,6,0);dsp_write(d,7,127);dsp_write(d,0x4c,1);\n    for(unsigned i=0;i<4096;i++){dsp_cycle(d);int16_t x=d->sampleOutL,y=d->sampleOutR;unsigned char pcm[]={x&255,(unsigned short)x>>8,y&255,(unsigned short)y>>8};if(fwrite(pcm,1,4,stdout)!=4)return 3;}\n    dsp_free(d);free(a);return 0;\n}\n'
def run(source):
    with tempfile.TemporaryDirectory(prefix='magitek-dsp-ref-') as t:
        p=Path(t)
        for name,sha in BLOBS.items():
            b=(source/name).read_bytes()
            if hashlib.sha1(f'blob {len(b)}\0'.encode()+b).hexdigest()!=sha:raise ValueError('Wrong reference blob: '+name)
            shutil.copyfile(source/name,p/name)
        (p/'snes.h').write_text('#ifndef MG_REFERENCE_SNES_H\n#define MG_REFERENCE_SNES_H\n#include <stdbool.h>\ntypedef struct Snes { bool palTiming; } Snes;\n#endif\n')
        (p/'main.c').write_text(MAIN)
        subprocess.run(['cc','-std=c99','-O2','main.c','dsp.c','statehandler.c','-o','ref'],cwd=p,check=True)
        env={k:v for k,v in os.environ.items() if k not in ('CT_DSP_RAWPCM','CT_DSP_KONTRACE','CT_DSP_VOICEMASK')}
        pcm=subprocess.check_output([str(p/'ref')],cwd=p,env=env)
        sha=hashlib.sha256(pcm).hexdigest()
        if len(pcm)!=16384 or sha!=EXPECTED:raise RuntimeError((len(pcm),sha))
        return sha
if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__);a.add_argument('source',type=Path);args=a.parse_args()
    print('4096 synthetic stereo frames, 16384 bytes; unmodified reference SHA256:',run(args.source))
