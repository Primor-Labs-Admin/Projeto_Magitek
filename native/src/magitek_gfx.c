#include "magitek_gfx.h"
int magitek_gfx_hirom_to_file(uint32_t a,uint32_t *f){if(!f||a<0xC00000u||a>0xFFFFFFu)return 0;*f=a&0x3FFFFFu;return 1;}
int magitek_gfx_tile4(const uint8_t *rom,size_t size,uint32_t off,uint8_t out[64]){
  if(!rom||!out||(size_t)off+32>size)return 0;
  for(int r=0;r<8;r++){
    uint8_t p0=rom[off+2*r],p1=rom[off+2*r+1],p2=rom[off+16+2*r],p3=rom[off+17+2*r];
    for(int x=0;x<8;x++){int s=7-x;out[r*8+x]=(uint8_t)(((p0>>s)&1)|(((p1>>s)&1)<<1)|(((p2>>s)&1)<<2)|(((p3>>s)&1)<<3));}
  }
  return 1;
}
int magitek_gfx_tile2(const uint8_t *rom,size_t size,uint32_t off,uint8_t out[64]){
  if(!rom||!out||(size_t)off+16>size)return 0;
  for(int r=0;r<8;r++){
    uint8_t p0=rom[off+2*r],p1=rom[off+2*r+1];
    for(int x=0;x<8;x++){int s=7-x;out[r*8+x]=(uint8_t)(((p0>>s)&1)|(((p1>>s)&1)<<1));}
  }
  return 1;
}
uint32_t magitek_gfx_bgr555_to_rgba(uint16_t c){
  uint32_t r=(c&31u)*255u/31u,g=((c>>5)&31u)*255u/31u,b=((c>>10)&31u)*255u/31u;
  return r|(g<<8)|(b<<16)|0xFF000000u;
}
int magitek_gfx_sheet4(const uint8_t *rom,size_t size,uint32_t off,unsigned n,unsigned cols,const uint16_t pal[16],uint8_t *rgba,size_t cap){
  if(!rom||!pal||!rgba||!cols||!n)return 0;
  unsigned rows=(n+cols-1)/cols; size_t w=(size_t)cols*8,need=w*rows*8*4;
  if(cap<need)return 0;
  for(size_t i=0;i<need;i++)rgba[i]=0;
  for(unsigned t=0;t<n;t++){
    uint8_t px[64]; if(!magitek_gfx_tile4(rom,size,off+32u*t,px))return 0;
    unsigned tr=t/cols,tc=t%cols;
    for(int y=0;y<8;y++)for(int x=0;x<8;x++){
      uint8_t v=px[y*8+x]; if(!v)continue; uint32_t c=magitek_gfx_bgr555_to_rgba(pal[v]);
      uint8_t *d=&rgba[((tr*8+(unsigned)y)*w+tc*8+(unsigned)x)*4];
      d[0]=(uint8_t)c;d[1]=(uint8_t)(c>>8);d[2]=(uint8_t)(c>>16);d[3]=255;
    }
  }
  return 1;
}
