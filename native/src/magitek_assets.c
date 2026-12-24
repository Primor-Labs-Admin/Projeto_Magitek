/* Design adapted from Rainbow Shell motor/src/assets.c (MIT, see shared/).
 * New FF6-specific format, no CTAS/CT table IDs or game data reused. */
#include "magitek_assets.h"
#include "magitek_shared.h"
#include <stdlib.h>
#include <string.h>
#define HEADER 44u
#define ENTRY 16u
#define DIGEST 32u
#define MAX_BYTES (64u*1024u*1024u)
#define MAX_COUNT 65536u
static const uint8_t rom_identity[32]={0x0f,0x51,0xb4,0xfc,0xa4,0x1b,0x7f,0xd5,0x09,0xe4,0xb8,0xf9,0xd5,0x43,0x15,0x1f,0x68,0xef,0xa5,0xe9,0x7b,0x08,0x49,0x3e,0x4b,0x2a,0x0c,0x06,0xf5,0xd8,0xd5,0xe2};
static uint32_t rd32(const uint8_t *d){return (uint32_t)d[0]|(uint32_t)d[1]<<8|(uint32_t)d[2]<<16|(uint32_t)d[3]<<24;}
typedef struct {uint64_t key; uint32_t start,end;} Entry;
static int cmp_key(const void *a,const void *b){uint64_t x=((const Entry*)a)->key,y=((const Entry*)b)->key;return x<y?-1:x>y;}
static int cmp_pos(const void *a,const void *b){uint32_t x=((const Entry*)a)->start,y=((const Entry*)b)->start;return x<y?-1:x>y;}
int magitek_assets_validate(const uint8_t *data,size_t size){
    if(!data||size<HEADER+ENTRY+DIGEST||size>MAX_BYTES||memcmp(data,"MGAS",4)||rd32(data+4)!=1||memcmp(data+12,rom_identity,32))return 0;
    uint32_t count=rd32(data+8);size_t payload_end=size-DIGEST;
    if(!count||count>MAX_COUNT||count>(payload_end-HEADER)/ENTRY)return 0;
    size_t payload_start=HEADER+(size_t)count*ENTRY;
    uint8_t hash[32];if(magitek_sha256(data,payload_end,hash)||memcmp(hash,data+payload_end,DIGEST))return 0;
    Entry *entries=malloc((size_t)count*sizeof *entries);if(!entries)return 0;
    int valid=1;
    for(uint32_t i=0;i<count;i++){
        const uint8_t *e=data+HEADER+(size_t)i*ENTRY;
        uint32_t type=rd32(e),off=rd32(e+8),n=rd32(e+12);
        if(!type||!n||off<payload_start||off>payload_end||n>payload_end-off){valid=0;break;}
        entries[i]=(Entry){((uint64_t)type<<32)|rd32(e+4),off,off+n};
    }
    if(valid){qsort(entries,count,sizeof *entries,cmp_key);for(uint32_t i=1;i<count;i++)if(entries[i-1].key==entries[i].key){valid=0;break;}}
    if(valid){qsort(entries,count,sizeof *entries,cmp_pos);size_t end=payload_start;for(uint32_t i=0;i<count;i++){
        /* Require contiguous data, not untracked bytes or overlap. */
        if(entries[i].start!=end){valid=0;break;}end=entries[i].end;
    }if(end!=payload_end)valid=0;}
    free(entries);return valid;
}
const uint8_t *magitek_asset_get(const uint8_t *data,size_t size,uint32_t type,uint32_t id,size_t *len){
    if(!len)return NULL;
    *len=0;
    if(!magitek_assets_validate(data,size))return NULL;
    uint32_t count=rd32(data+8);
    for(uint32_t i=0;i<count;i++){const uint8_t *e=data+HEADER+(size_t)i*ENTRY;if(rd32(e)==type&&rd32(e+4)==id){*len=rd32(e+12);return data+rd32(e+8);}}
    return NULL;
}
int magitek_asset_get_many(const uint8_t *data,size_t size,MagitekAssetSection *sections,size_t count){
    if(!sections||!count||count>32||!magitek_assets_validate(data,size))return 0;
    const uint8_t *staged[32];uint32_t entries=rd32(data+8);
    for(size_t j=0;j<count;j++){
        staged[j]=NULL;
        for(uint32_t i=0;i<entries;i++){
            const uint8_t *e=data+HEADER+(size_t)i*ENTRY;
            if(rd32(e)==sections[j].type&&rd32(e+4)==sections[j].id){
                if(rd32(e+12)!=sections[j].length)return 0;
                staged[j]=data+rd32(e+8);break;
            }
        }
        if(!staged[j])return 0;
    }
    for(size_t j=0;j<count;j++)sections[j].data=staged[j];
    return 1;
}
int magitek_asset_record(const uint8_t *data,size_t size,uint32_t type,unsigned index,uint8_t *out,size_t capacity){
    /* 1 formation records include the original next-byte lookahead;
       the canonical table is 576*15+1 bytes, not 576*16. */
    static const struct {size_t stride,count,copy,extra;} rows[]={
        {0,0,0,0},{15,576,16,1},{32,384,32,0},{4,576,4,0},
        {14,256,14,0},{30,256,30,0},{9,128,9,0},{33,415,33,0},{22,64,22,0},{1,256,1,0},
        {2,384,2,0},{1,0x3950,1,0},{1,32,1,0},
        {1,0x7fb2,1,0},{14,406,14,0},{2,33,2,0},
        {1,0xcf4a-0x9842,1,0},{1,0xead8-0x0141,1,0},{2,(0xf000-0xead8)/2,2,0},
        {5,384,5,0},{16,768,16,0},{8,128,8,0},{32,48,32,0},{1,0x2c370,1,0},
        {16,240,16,0},{2,0x6000/2,2,0},{2,0x2000/2,2,0},
        {24,0x1c998/24,24,0},{16,0x59a0/16,16,0},{6,650,6,0},{2,2949,2,0},
        {3,63,3,0},{2,63,2,0},{2,63,2,0},{2,63,2,0},{1,0x85c7a-0x54a35,1,0},
        {2,98,2,0},{1,98,1,0},{1,98,1,0},{1,512,1,0},{4,384,4,0},{11,27,11,0},{2,32,2,0},{1,16,1,0}};
    if(!out||type==0||type>=sizeof rows/sizeof rows[0]||index>=rows[type].count||capacity<rows[type].copy)return 0;
    size_t n=0;const uint8_t *p=magitek_asset_get(data,size,type,0,&n);
    if(!p||n!=rows[type].stride*rows[type].count+rows[type].extra)return 0;
    memmove(out,p+index*rows[type].stride,rows[type].copy);return 1;
}
