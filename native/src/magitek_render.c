/* Original C99 port of documented USA 1.0 asset layouts. Sources: KB S269,
 * S3617:388-709, S3991:2367-2465/2473-2504/2558-2738, S4358.
 * BRR decoder reused from magitek_shared.c (TRS/LakeSnes MIT notices).
 * No extracted graphics, palette, frame, or audio bytes embedded. */
#include "magitek_render.h"
#include "magitek_audio.h"
#include "magitek_assets.h"
#include "magitek_shared.h"
#include <stdlib.h>
#include <string.h>

static unsigned rd16(const uint8_t *p){return (unsigned)p[0]|(unsigned)p[1]<<8;}
static int sections(const uint8_t *data,size_t size,MagitekAssetSection *s,const size_t *offset,size_t count){
    if(!data)return 0;
    if(size==0x300000u && memcmp(data,"MGAS",4)){
        for(size_t i=0;i<count;i++)if(offset[i]>size||s[i].length>size-offset[i])return 0;
        for(size_t i=0;i<count;i++)s[i].data=data+offset[i];
        return 1;
    }
    return magitek_asset_get_many(data,size,s,count);
}
static uint8_t pixel(const uint8_t *tile,unsigned bpp,unsigned x,unsigned y){
    unsigned v=0,bit=7-x;
    for(unsigned p=0;p<bpp;p++){
        unsigned offset=p<2?2*y+p:bpp==3?16+y:16+2*y+(p-2);
        v|=((tile[offset]>>bit)&1u)<<p;
    }
    return (uint8_t)v;
}
int magitek_decode_tile(const uint8_t *tile,size_t len,unsigned bpp,unsigned flags,uint8_t *out,size_t cap){
    if(!tile||!out||bpp<2||bpp>4||len!=8*bpp||flags>3||cap<64)return 0;
    uint8_t stage[64];
    for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++)
        stage[8*y+x]=pixel(tile,bpp,(flags&1)?7-x:x,(flags&2)?7-y:y);
    memmove(out,stage,sizeof stage);return 1;
}
static uint8_t expand5(unsigned x){return (uint8_t)((x<<3)|(x>>2));}
static void color(uint8_t *dst,const uint8_t *pal,unsigned idx){
    if(!idx)return; /* SNES transparent palette index 0 */
    unsigned c=rd16(pal+2*idx);
    dst[0]=expand5(c&31);dst[1]=expand5((c>>5)&31);dst[2]=expand5((c>>10)&31);dst[3]=255;
}
int magitek_render_monster(const uint8_t *data,size_t size,unsigned monster,unsigned flip,uint8_t *out,size_t cap){
    if(!out||cap<MG_MONSTER_RGBA_BYTES||monster>=384||flip>1)return 0;
    MagitekAssetSection s[]={{19,0,384*5,NULL},{20,0,0x3000,NULL},{21,0,128*8,NULL},
        {22,0,48*32,NULL},{23,0,0x2c370,NULL}};
    const size_t offsets[]={0x127000,0x127820,0x12a824,0x12ac24,0x297000};
    if(!sections(data,size,s,offsets,5))return 0;
    const uint8_t *prop=s[0].data,*pals=s[1].data,*small=s[2].data,*large=s[3].data,*gfx=s[4].data;
    const uint8_t *p=prop+monster*5;unsigned word=rd16(p),palette=((unsigned)p[2]<<8)|p[3];
    unsigned bpp=word&0x8000?3:4,side=palette&0x8000?16:8,stencil=p[4];
    unsigned off=(word&0x7fff)*8,poff=(palette&0x3ff)*16;
    if(poff+(2u<<bpp)>0x3000||stencil>=(side==16?48u:128u))return 0;
    const uint8_t *st=side==16?large+stencil*32:small+stencil*8;
    uint8_t stage[MG_MONSTER_RGBA_BYTES]={0};
    for(unsigned ty=0;ty<side;ty++)for(unsigned tx=0;tx<side;tx++){
        if(!(st[ty*(side/8)+tx/8]&(0x80u>>(tx&7))))continue;
        if(off+8*bpp>0x2c370)return 0;
        for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++){
            unsigned px=tx*8+x,py=ty*8+y;
            if(flip)px=side*8-1-px;
            color(stage+(py*128+px)*4,pals+poff,pixel(gfx+off,bpp,x,y));
        }
        off+=8*bpp;
    }
    memmove(out,stage,sizeof stage);return 1;
}
/* Map loader expands raw 2/3bpp tiles to 4bpp VRAM; direct sampling combines
 * map-local flip with frame 16x16 flip, preserving logical 16-tile row stride. */
int magitek_render_effect(const uint8_t *data,size_t size,unsigned graphics,unsigned frame,unsigned palette,
                         int x,int y,unsigned flip,uint8_t *out,size_t cap){
    if(!out||cap<MG_EFFECT_RGBA_BYTES||graphics>=650||palette>=240||flip>1||x< -1024||x>1024||y< -1024||y>1024)return 0;
    MagitekAssetSection s[]={{29,0,650*6,NULL},{30,0,2949*2,NULL},{17,0,0xead8-0x141,NULL},{24,0,0xf00,NULL}};
    const size_t offsets[]={0x14d000,0x14df3c,0x110141,0x126000};
    if(!sections(data,size,s,offsets,4))return 0;
    const uint8_t *prop=s[0].data,*ptr=s[1].data,*frames=s[2].data,*pals=s[3].data;
    const uint8_t *p=prop+graphics*6;
    unsigned count=p[0]&63,index=rd16(p+2);
    if(frame>=count||index+frame>=2948u)return 0;
    index+=frame;
    unsigned start=rd16(ptr+2*index),end=rd16(ptr+2*index+2);
    if(start<0x141||end<start||end>0xe989||(end-start)%2)return 0;
    unsigned bpp=p[0]&0x80?2:3,maplen=bpp==2?0x2000:0x6000,gfxlen=bpp==2?0x59a0:0x1c998;
    unsigned mapoff=((p[0]&0x40?256u:0u)+p[1])*64u;
    MagitekAssetSection tilesets[]={{bpp==2?26u:25u,0,maplen,NULL},{bpp==2?28u:27u,0,gfxlen,NULL}};
    const size_t tile_offsets[]={bpp==2?0x12c000u:0x120000u,bpp==2?0x187000u:0x130000u};
    if(mapoff>maplen||maplen-mapoff<256||!sections(data,size,tilesets,tile_offsets,2))return 0;
    const uint8_t *map=tilesets[0].data,*gfx=tilesets[1].data;
    uint8_t *stage=calloc(1,MG_EFFECT_RGBA_BYTES);if(!stage)return 0;
    int ok=1;
    for(unsigned pos=start;pos<end;pos+=2){
        const uint8_t *f=frames+pos-0x141;
        if(f[0]==255&&f[1]==255)break;
        unsigned meta=f[1]&63,flags=f[1]>>6;
        unsigned base=(meta&7)*2+(meta&0x38)*4;
        /* Sprite loader only transfers 128 8x8 tiles. BG frames beyond this
         * span are explicitly refused, rather than reading unrelated VRAM. */
        if(base+17>=128){ok=0;break;}
        unsigned tiles[4];
        for(unsigned i=0;i<4;i++){
            tiles[i]=rd16(map+mapoff+2*(base+(i&1)+(i>>1)*16));
            if(((tiles[i]&0x3fff)+1)*bpp*8>gfxlen){ok=0;break;}
        }
        if(!ok)break;
        int fx=(int)(f[0]&0xf0)-(int)p[4]*8,fy=(int)(f[0]&15)*16-(int)p[5]*8;
        if(flip){fx=-fx-16;flags^=1;}
        for(unsigned sy=0;sy<16;sy++)for(unsigned sx=0;sx<16;sx++){
            int dx=x+fx+(int)sx,dy=y+fy+(int)sy;
            if(dx<0||dx>=256||dy<0||dy>=224)continue;
            unsigned px=flags&1?15-sx:sx,py=flags&2?15-sy:sy;
            unsigned tile=tiles[(py>>3)*2+(px>>3)];
            unsigned tx=px&7,ty=py&7;
            if(tile&0x4000)tx=7-tx;
            if(tile&0x8000)ty=7-ty;
            unsigned v=pixel(gfx+(tile&0x3fff)*bpp*8,bpp,tx,ty);
            /* Original OAM prioritizes earlier entries of equal priority.
             * First nontransparent pixel wins within this isolated frame. */
            uint8_t *d=stage+((unsigned)dy*256+(unsigned)dx)*4;
            if(!d[3])color(d,pals+palette*16,v);
        }
    }
    if(ok)memmove(out,stage,MG_EFFECT_RGBA_BYTES);
    free(stage);return ok;
}
static const uint8_t *instrument(const uint8_t *data,size_t size,unsigned id,MagitekInstrument *info){
    if(id>=63)return NULL;
    MagitekAssetSection s[]={{31,0,63*3,NULL},{32,0,63*2,NULL},{33,0,63*2,NULL},
        {34,0,63*2,NULL},{35,0,0x85c7a-0x54a35,NULL}};
    const size_t offsets[]={0x53c5f,0x53d1c,0x53d9a,0x53e18,0x54a35};
    if(!sections(data,size,s,offsets,5))return NULL;
    const uint8_t *p=s[0].data,*l=s[1].data,*pitch=s[2].data,*adsr=s[3].data,*brr=s[4].data;
    p+=3*id;unsigned addr=(unsigned)p[0]|(unsigned)p[1]<<8|(unsigned)p[2]<<16;
    if(addr<0xc54a35u||addr>=0xc85c7au-1)return NULL;
    unsigned off=addr-0xc54a35u,bytes=rd16(brr+off),loop=rd16(l+id*2);
    if(!bytes||bytes%9||bytes>0x85c7a-0x54a35-off-2||loop>bytes||loop%9)return NULL;
    *info=(MagitekInstrument){bytes,loop,(uint16_t)rd16(pitch+id*2),(uint16_t)rd16(adsr+id*2)};
    return brr+off+2;
}
int magitek_instrument_info(const uint8_t *data,size_t size,unsigned id,MagitekInstrument *out){
    MagitekInstrument s;if(!out||!instrument(data,size,id,&s))return 0;*out=s;return 1;
}
int magitek_instrument_pcm(const uint8_t *data,size_t size,unsigned id,int16_t *out,size_t cap,size_t *written){
    if(!out||!written)return 0;
    MagitekInstrument s;const uint8_t *brr=instrument(data,size,id,&s);if(!brr)return 0;
    size_t n=(s.bytes/9)*16;if(cap<n)return 0;
    int16_t *stage=malloc(n*sizeof *stage);if(!stage)return 0;
    int16_t history[2]={0,0};int ok=1;
    for(size_t i=0;i<s.bytes/9;i++)if(!magitek_brr_decode_block(brr+9*i,9,history,stage+16*i,16)){ok=0;break;}
    if(ok){memmove(out,stage,n*sizeof *out);*written=n;}
    free(stage);return ok;
}

int magitek_audio_audition_instrument(MagitekAudio *a,const uint8_t *data,size_t size,unsigned id,unsigned pitch,unsigned adsr){
    MagitekInstrument info;const uint8_t *brr=instrument(data,size,id,&info);
    if(!brr)return 0;
    return magitek_audio_audition_brr(a,brr,info.bytes,info.loop,pitch,adsr);
}
