#include "magitek_audio.h"
#include "apu.h"
#include <stdlib.h>
#include <string.h>

struct MagitekAudio { Apu *apu; uint16_t read_offset; int ready; };
MagitekAudio *magitek_audio_create(void) {
    MagitekAudio *a=calloc(1,sizeof *a);
    if(!a)return NULL;
    a->apu=apu_init();
    if(!a->apu){free(a);return NULL;}
    return a;
}
void magitek_audio_free(MagitekAudio *a){if(a){apu_free(a->apu);free(a);}}
int magitek_audio_reset(MagitekAudio *a,const uint8_t *aram,size_t bytes,unsigned pc){
    if(!a||!aram||bytes!=MG_AUDIO_ARAM_BYTES||pc>65535)return 0;
    apu_reset(a->apu);memcpy(a->apu->ram,aram,bytes);
    a->apu->spc->pc=(uint16_t)pc;a->apu->spc->resetWanted=false;
    a->apu->spc->sp=0xef;a->read_offset=0;a->ready=1;return 1;
}
int magitek_audio_write_dsp(MagitekAudio *a,unsigned reg,unsigned value){
    if(!a||!a->ready||reg>=128||value>255)return 0;
    dsp_write(a->apu->dsp,(uint8_t)reg,(uint8_t)value);return 1;
}
int magitek_audio_read_dsp(MagitekAudio *a,unsigned reg,uint8_t *out){
    if(!a||!a->ready||!out||reg>=128)return 0;
    *out=dsp_read(a->apu->dsp,(uint8_t)reg);return 1;
}
int magitek_audio_write_port(MagitekAudio *a,unsigned port,unsigned value){
    if(!a||!a->ready||port>=4||value>255)return 0;
    a->apu->inPorts[port]=(uint8_t)value;return 1;
}
int magitek_audio_read_port(MagitekAudio *a,unsigned port,uint8_t *out){
    if(!a||!a->ready||!out||port>=4)return 0;
    *out=a->apu->outPorts[port];return 1;
}
int magitek_audio_render(MagitekAudio *a,int16_t *out,size_t frames,size_t cap){
    if(!a||!a->ready||!out||!frames||frames>MG_AUDIO_MAX_FRAMES||cap<frames*2)return 0;
    Dsp *d=a->apu->dsp;
    for(size_t i=0;i<frames;i++){
        /* Each SPC instruction advances its bus/timers. Drain one sample at a
         * time so the 1024-sample vendor ring cannot overwrite unread data. */
        while(a->read_offset==d->sampleOffset)spc_runOpcode(a->apu->spc);
        unsigned off=(a->read_offset++ & 0x3ffu)*2u;
        out[i*2]=d->sampleBuffer[off];out[i*2+1]=d->sampleBuffer[off+1];
    }
    return 1;
}
int magitek_audio_audition_brr(MagitekAudio *a,const uint8_t *brr,size_t bytes,size_t loop,unsigned pitch,unsigned adsr){
    /* Leave room for directory and STOP program, disable echo writes. */
    const unsigned base=0x1000,dir=0x300;
    if(!a||!brr||!bytes||bytes%9||bytes>65536u-base||loop>bytes||loop%9||!pitch||pitch>0x3fff||adsr>65535)return 0;
    /* Prevent endless traversal of arbitrary caller ARAM on malformed input.
     * An ending block must be last, and looping requires an in-range target. */
    for(size_t i=0;i<bytes;i+=9){unsigned end=brr[i]&1;
        if((end!=0)!=(i+9==bytes))return 0;
    }
    if((brr[bytes-9]&2)&&loop==bytes)return 0;
    uint8_t *ram=calloc(1,MG_AUDIO_ARAM_BYTES);if(!ram)return 0;
    ram[0x200]=0xff; /* SPC STOP, clocks continue via idle callback. */
    memcpy(ram+base,brr,bytes);
    unsigned lp=loop==bytes?base:base+(unsigned)loop;
    ram[dir]=(uint8_t)base;ram[dir+1]=(uint8_t)(base>>8);
    ram[dir+2]=(uint8_t)lp;ram[dir+3]=(uint8_t)(lp>>8);
    int ok=magitek_audio_reset(a,ram,MG_AUDIO_ARAM_BYTES,0x200);free(ram);if(!ok)return 0;
    Dsp *d=a->apu->dsp;
    dsp_write(d,0x6c,0x20);dsp_write(d,0x5d,dir>>8);
    dsp_write(d,0x0c,0x7f);dsp_write(d,0x1c,0x7f);
    dsp_write(d,0,0x7f);dsp_write(d,1,0x7f);
    dsp_write(d,2,(uint8_t)pitch);dsp_write(d,3,(uint8_t)(pitch>>8));
    dsp_write(d,4,0);dsp_write(d,5,(uint8_t)adsr);dsp_write(d,6,(uint8_t)(adsr>>8));
    dsp_write(d,7,0x7f);dsp_write(d,0x4c,1);return 1;
}
