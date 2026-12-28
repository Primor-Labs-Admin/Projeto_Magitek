#include "magitek_audio.h"
#include "../../jogo/chip_som.h"
#include <stdlib.h>
#include <string.h>

/* The sound chip is the program's own (jogo/chip_som.c): one stereo sample every 32 cycles. */
struct MagitekAudio { ChipSom chip; int ready; };
MagitekAudio *magitek_audio_create(void) { return calloc(1,sizeof(MagitekAudio)); }
void magitek_audio_free(MagitekAudio *a){free(a);}
int magitek_audio_reset(MagitekAudio *a,const uint8_t *aram,size_t bytes){
    if(!a||!aram||bytes!=MG_AUDIO_ARAM_BYTES)return 0;
    chip_liga(&a->chip);memcpy(a->chip.ram,aram,bytes);
    a->ready=1;return 1;
}
int magitek_audio_write_dsp(MagitekAudio *a,unsigned reg,unsigned value){
    if(!a||!a->ready||reg>=128||value>255)return 0;
    chip_registrador(&a->chip,(uint8_t)reg,(uint8_t)value);return 1;
}
int magitek_audio_read_dsp(MagitekAudio *a,unsigned reg,uint8_t *out){
    if(!a||!a->ready||!out||reg>=128)return 0;
    *out=a->chip.reg[reg];return 1;
}
int magitek_audio_render(MagitekAudio *a,int16_t *out,size_t frames,size_t cap){
    if(!a||!a->ready||!out||!frames||frames>MG_AUDIO_MAX_FRAMES||cap<frames*2)return 0;
    for(size_t i=0;i<frames;i++){chip_anda(&a->chip,32);memcpy(out+i*2,a->chip.mistura,sizeof a->chip.mistura);}
    return 1;
}
int magitek_audio_audition_brr(MagitekAudio *a,const uint8_t *brr,size_t bytes,size_t loop,unsigned pitch,unsigned adsr){
    /* Leave room for the directory; echo writes stay disabled. */
    const unsigned base=0x1000,dir=0x300;
    if(!a||!brr||!bytes||bytes%9||bytes>65536u-base||loop>bytes||loop%9||!pitch||pitch>0x3fff||adsr>65535)return 0;
    /* Prevent endless traversal of arbitrary caller ARAM on malformed input.
     * An ending block must be last, and looping requires an in-range target. */
    for(size_t i=0;i<bytes;i+=9){unsigned end=brr[i]&1;
        if((end!=0)!=(i+9==bytes))return 0;
    }
    if((brr[bytes-9]&2)&&loop==bytes)return 0;
    uint8_t *ram=calloc(1,MG_AUDIO_ARAM_BYTES);if(!ram)return 0;
    memcpy(ram+base,brr,bytes);
    unsigned lp=loop==bytes?base:base+(unsigned)loop;
    ram[dir]=(uint8_t)base;ram[dir+1]=(uint8_t)(base>>8);
    ram[dir+2]=(uint8_t)lp;ram[dir+3]=(uint8_t)(lp>>8);
    int ok=magitek_audio_reset(a,ram,MG_AUDIO_ARAM_BYTES);free(ram);if(!ok)return 0;
    const uint8_t start[][2]={{0x6c,0x20},{0x5d,dir>>8},{0x0c,0x7f},{0x1c,0x7f},{0,0x7f},{1,0x7f},
        {2,(uint8_t)pitch},{3,(uint8_t)(pitch>>8)},{4,0},{5,(uint8_t)adsr},{6,(uint8_t)(adsr>>8)},{7,0x7f},{0x4c,1}};
    for(size_t i=0;i<sizeof start/sizeof *start;i++)chip_registrador(&a->chip,start[i][0],start[i][1]);
    return 1;
}
