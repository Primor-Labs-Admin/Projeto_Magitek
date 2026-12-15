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
