#include "magitek_shared.h"
#include "shared/ct_scanlines.h"
#include "shared/ct_25d_nearest.h"
#include "shared/ct_te_fast_forward.h"
#include <limits.h>
int magitek_display_mask(uint8_t *dst,size_t dst_len,const uint8_t *src,size_t src_len,size_t w,size_t h,int mode){
    if(!dst||!src||!w||!h||mode<0||mode>3||w>SIZE_MAX/3||h>SIZE_MAX/(w*3))return -1;
    size_t n=w*h*3;
    if(dst_len<n||src_len<n)return -1;
    uintptr_t a=(uintptr_t)dst,b=(uintptr_t)src;
    if(a!=b && (a>b?a-b:b-a)<n)return -1;
    CtDisplayMask(dst,src,w,h,mode);return 0;
}
int magitek_nearest_row(const uint8_t *kind,size_t count,int *nearest,size_t capacity){
    if(!kind||!nearest||!count||count>INT_MAX||capacity<count)return -1;
    Ct25dNearestRow(kind,(int)count,nearest);return 0;
}
int magitek_fast_forward(int *active,int request,int eligible){
    if(!active||(*active!=0&&*active!=1))return -1;
    CtTeFastForward state={*active};int r=CtTeFastUpdate(&state,request,eligible);*active=state.active;return r;
}
double magitek_frame_ms(int active){CtTeFastForward s={!!active};return CtTeFastFrameMs(&s);}

#include "shared/ct_te_sha256.h"
int magitek_sha256(const uint8_t *data,size_t len,uint8_t out[32]){
    if(!data||!out||len>SIZE_MAX-64)return -1;
    CtTeSha256(data,len,out);return 0;
}
int magitek_rom_verify(const uint8_t *data,size_t len,size_t *offset){
    static const char expected[]="0f51b4fca41b7fd509e4b8f9d543151f68efa5e97b08493e4b2a0c06f5d8d5e2";
    if(!data||!offset||(len!=3145728u&&len!=3146240u))return -1;
    size_t start=len-3145728u;char hash[65];
    CtTeSha256Hex(data+start,3145728u,hash);
    if(strcmp(hash,expected))return 0;
    *offset=start;return 1;
}

/* Shared TRS compositor uses caller-supplied non-overlapping buffers. */
static int overlaps(const void *a,size_t an,const void *b,size_t bn){
    if(!a||!b||!an||!bn)return 0;
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x<=y ? y-x<an : x-y<bn;
}
int magitek_hd_present_rgb24(const uint8_t *base,size_t base_bytes,unsigned w,unsigned h,unsigned factor,
    const CtHdCell *map,size_t map_count,const CtHdAtlas *atlas,
    const uint8_t *under,size_t under_bytes,const uint8_t *under_ok,size_t under_count,
    uint8_t *out,size_t out_bytes){
    size_t bn,on;
    if(!base||!out||(factor!=2&&factor!=4)||w>8192u/factor||h>8192u/factor||
       !CtHdSize(w,h,3,&bn)||!CtHdSize(w*factor,h*factor,3,&on)||base_bytes<bn||out_bytes<on||
       map_count>SIZE_MAX/sizeof *map)return 0;
    if(overlaps(out,on,base,bn)||overlaps(out,on,map,map_count*sizeof *map)||
       overlaps(out,on,under,under_bytes)||overlaps(out,on,under_ok,under_count)||
       overlaps(out,on,atlas,sizeof *atlas)||(atlas&&overlaps(out,on,atlas->rgba,atlas->bytes)))return 0;
    return CtHdPresent(base,base_bytes,w,h,factor,map,map_count,atlas,under,under_bytes,under_ok,under_count,out,out_bytes);
}

/* BRR prediction adapted from TRS motor/src/sound/mixer.c brrDecode, itself
 * derived from LakeSnes S-DSP (MIT; notices in shared/). Use explicit floor
 * division and 16-bit wrapping instead of signed left/right shifts. */
static int32_t floor_pow2(int32_t n,unsigned k){
    int32_t d=(int32_t)(1u<<k);return n>=0?n/d:-((-n+d-1)/d);
}
int magitek_brr_decode_block(const uint8_t *block,size_t bytes,int16_t history[2],int16_t *out,size_t samples){
    if(!block||bytes!=9||!history||!out||samples<16||((history[0]|history[1])&1)||
       overlaps(history,2*sizeof *history,out,16*sizeof *out))return 0;
    int32_t older=history[0]/2,old=history[1]/2;int16_t decoded[16];
    unsigned shift=block[0]>>4,filter=(block[0]>>2)&3u;
    for(unsigned i=0;i<16;i++){
        unsigned nibble=(block[1+i/2]>>(i%2?0:4))&15u;
        int32_t x=nibble>=8?(int32_t)nibble-16:(int32_t)nibble;
        x=shift<=12?floor_pow2(x*(int32_t)(1u<<shift),1):(x<0?-4096:0);
        switch(filter){
        case 1:x+=old+floor_pow2(-old,4);break;
        case 2:x+=2*old+floor_pow2(-3*old,5)-older+floor_pow2(older,4);break;
        case 3:x+=2*old+floor_pow2(-13*old,6)-older+floor_pow2(3*older,4);break;
        default:break;
        }
        if(x < -32768)x=-32768;
        if(x > 32767)x=32767;
        uint32_t bits=(uint32_t)(x*2)&65535u;
        decoded[i]=(int16_t)(bits>=32768u?(int32_t)bits-65536:(int32_t)bits);
        older=old;old=decoded[i]/2;
    }
    memmove(out,decoded,sizeof decoded);history[0]=decoded[14];history[1]=decoded[15];return 1;
}
