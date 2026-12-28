/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include "magitek.h"
/* Decode original short/long entrance records; resolve only, never fake a map load. */
int magitek_resolve_entrance(const uint8_t *records,size_t size,int is_long,uint8_t x,uint8_t y,MagitekEntrance *out){
 size_t stride=is_long?7:6; if(!out||(!records&&size)||size%stride||(is_long!=0&&is_long!=1))return -1;
 for(size_t i=0;i<size;i+=stride){const uint8_t *r=records+i;unsigned k=is_long?3:2;int match=x==r[0]&&y==r[1];if(is_long){unsigned len=r[2]&127;match=(r[2]&128)?x==r[0]&&y>=r[1]&&(unsigned)y<=r[1]+len:y==r[1]&&x>=r[0]&&(unsigned)x<=r[0]+len;}if(match){uint16_t raw=(uint16_t)(r[k]|((uint16_t)r[k+1]<<8));out->target=raw&511;out->raw_target=raw;out->x=r[k+2];out->y=r[k+3];return 1;}}
 return 0;
}
/* Live object-map occupancy snapshot, original WRAM masking. */
int magitek_capture_occupancy(const MagitekState *s,uint8_t *out,size_t count,unsigned width,unsigned height){
 if(!s||!out||!width||!height||width>128||height>128||count!=(size_t)width*height)return -1;
 unsigned mx=s->wram[0x86],my=s->wram[0x87];for(unsigned y=0;y<height;y++)if((y&my)>=64)return -1;
 for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++)out[y*width+x]=(uint8_t)!(s->wram[0x2000+((y&my)<<8)+(x&mx)]&128);
 return 0;
}
/* Initial NPC switch visibility only; movement/activation still separate. */
int magitek_npc_switch(const MagitekState *s,unsigned id){if(!s||id>=256)return -1;return !!(s->wram[0x1ee0+id/8]&(1u<<(id%8)));}

/* Original event/entrance table bounds and request fields. Only normal submaps
 * are supported; world map, previous/parent map and actual loading are not. */
static uint16_t rd16m(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t rd24m(const uint8_t *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);}
static void wr16m(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void wr24m(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);}
static void push_party_map(uint8_t *w){
 for(unsigned i=0;i<16;i++){unsigned o=i*0x29;wr16m(w+0x1f81+2*i,rd16m(w+0x88d+o));w[0x1fd3+2*i]=(uint8_t)(rd16m(w+0x86a+o)>>4);w[0x1fd4+2*i]=(uint8_t)(rd16m(w+0x86d+o)>>4);}
}
static void common_map_request(uint8_t *w,uint16_t raw,uint8_t x,uint8_t y,uint8_t startup,int fade){
 push_party_map(w);wr16m(w+0x1f64,raw);w[0x1fc0]=x;w[0x1fc1]=y;w[0x743]=(uint8_t)((raw>>12)&3);w[0x745]=(uint8_t)((raw>>8)&8);w[0x11fa]=startup;w[0x84]=1;
 if(fade){w[0x4a]=0x90;w[0x4c]=0xf0;}else w[0x4a]=0;
}
int magitek_request_event_map(MagitekState *s,uint16_t raw,uint8_t x,uint8_t y,uint8_t startup,int fade){
 unsigned id=raw&511;if(!s||!s->initialized||s->mode!=MG_MODE_FIELD||id<3||id>=415||(fade!=0&&fade!=1)||s->wram[0x84])return -1;
 uint8_t *w=s->wram;
 if(raw&0x200){wr16m(w+0x1f69,(uint16_t)id);w[0x1f6b]=x;w[0x1f6c]=y;}
 common_map_request(w,raw,x,y,startup,fade);if(fade)w[0xe1]|=0x40;return 1;
}
int magitek_request_entrance(MagitekState *s,const MagitekEntrance *e,int is_long){
 if(!s||!e||!s->initialized||s->mode!=MG_MODE_FIELD||(is_long!=0&&is_long!=1)||e->target!=(e->raw_target&511)||e->target<3||e->target>=415)return -1;
 uint8_t *w=s->wram;int o=magitek_party_object_offset(s);if(o<0)return -1;
 if(w[0x84]||w[0x59]||w[0x85]||w[0x56]||rd24m(w+0xe5)!=0xca0000u||(w[0x86a+o]&15)||(w[0x86d+o]&15)||((w[0xb8]&4)&&w[0xb2]!=1))return 0;
 if(e->raw_target&0x200){wr16m(w+0x1f69,(uint16_t)(rd16m(w+0x82)&511));w[0x1f6b]=w[0xaf];w[0x1f6c]=w[0xb0];w[0x1fd2]=w[0x87e + o];}
 w[0x78e]=1;if(!is_long)w[0x78f]=0;
 w[0x744]=(uint8_t)((e->raw_target&0x400)?2:1);
 common_map_request(w,e->raw_target,e->x,e->y,0x80,1);return 1;
}
int magitek_map_records(const uint8_t *rom,size_t size,unsigned map_id,unsigned kind,const uint8_t **records,size_t *length){
 static const unsigned base[]={0x40000,0x1fbb00,0x2df480};
 static const unsigned low[]={0x40342,0x1fbf02,0x2df882};
 static const unsigned high[]={0x41a10,0x1fda00,0x2dfe00};
 static const unsigned stride[]={5,6,7};
 if(!rom||size!=3145728u||map_id>=415||kind>=3||!records||!length)return -1;
 unsigned a=base[kind]+rd16m(rom+base[kind]+2*map_id),b=base[kind]+rd16m(rom+base[kind]+2*map_id+2);
 if(a<low[kind]||b<a||b>high[kind]||(b-a)%stride[kind])return -1;
 *records=rom+a;*length=b-a;return 0;
}
int magitek_event_trigger_at(MagitekState *s,const uint8_t *records,size_t size){
 if(!s||!s->initialized||s->mode!=MG_MODE_FIELD||(!records&&size)||size%5)return -1;
 int o=magitek_party_object_offset(s);if(o<0)return -1;uint8_t *w=s->wram;
 if(w[0x84]||w[0x59]||rd24m(w+0xe5)!=0xca0000u||w[0xe8]||w[0xe9]||((rd24m(w+0x869+o)|rd24m(w+0x86c+o))&0xfff)||(w[0x87c+o]&15)!=2)return 0;
 for(size_t i=0;i<size;i+=5){const uint8_t *p=records+i;if(p[0]!=w[0xaf]||p[1]!=w[0xb0])continue;uint32_t pc=0xca0000u+rd24m(p+2);if(pc<0xca0001u||pc>=0xcce600u)return -1;
  wr24m(w+0xe5,pc);wr24m(w+0x5f4,pc);wr24m(w+0x594,0xca0000u);w[0x5c7]=1;wr16m(w+0xe8,3);wr16m(w+0x871+o,0);wr16m(w+0x873+o,0);w[0x87e + o]=0;w[0x78e]=1;w[0x87d+o]=w[0x87c+o];w[0x87c+o]=4;return 1;
 }
 return 0;
}
static void tick(MagitekState *s,uint16_t joypad){s->prev_joypad=s->joypad;s->joypad=joypad;s->frame_count++;}
int magitek_step_map_runtime(MagitekState *s,uint16_t joypad,uint16_t map_id,const uint8_t *rom,size_t rom_size,
 const uint8_t *tiles,size_t tile_count,unsigned width,unsigned height,const uint8_t *properties,size_t property_count,
 unsigned budget,int *event_status,unsigned *executed){
 if(!s||!s->initialized||s->mode!=MG_MODE_FIELD||joypad>4095||!rom||rom_size!=3145728u||map_id>=415||map_id!=magitek_get_map_id(s)||!tiles||!properties||!width||!height||width>128||height>128||tile_count!=(size_t)width*height||property_count!=512||!budget||budget>65536||!event_status||!executed)return MG_FIELD_INVALID;
 *event_status=MG_EVENT_IDLE;*executed=0;
 if(s->wram[0x56])return MG_FIELD_BATTLE_PENDING;
 if(s->wram[0x84])return MG_FIELD_MAP_PENDING;
 int o=magitek_party_object_offset(s);if(o<0)return MG_FIELD_INVALID;uint8_t *w=s->wram;
 if((rd24m(w+0x869+o)>>12)>=width||(rd24m(w+0x86c+o)>>12)>=height||w[0xb2]>3)return MG_FIELD_INVALID;
 const uint8_t *r[3];size_t n[3];for(unsigned i=0;i<3;i++)if(magitek_map_records(rom,rom_size,map_id,i,&r[i],&n[i]))return MG_FIELD_INVALID;
 uint8_t occ[128*128];if(magitek_capture_occupancy(s,occ,tile_count,width,height))return MG_FIELD_INVALID;
 magitek_refresh_party_tile(s);
 if(rd24m(w+0xe5)==0xca0000u&&magitek_event_trigger_at(s,r[0],n[0])<0)return MG_FIELD_INVALID;
 if(rd24m(w+0xe5)!=0xca0000u){tick(s,joypad);*event_status=magitek_event_frame(s,rom,rom_size,budget,executed);if(*event_status>=0&&*event_status!=MG_EVENT_BUDGET&&*event_status!=MG_EVENT_BATTLE_PENDING&&!w[0x84]){magitek_dialog_end_frame(s,joypad);if(magitek_object_scripts_frame(s,rom,rom_size,64))*event_status=MG_EVENT_UNSUPPORTED;}return w[0x56]?MG_FIELD_BATTLE_PENDING:(w[0x84]?MG_FIELD_MAP_PENDING:MG_FIELD_EVENT);}
 if(!w[0x84]&&!w[0x59]&&!w[0x85]&&!w[0x56]&&!(w[0x86a+o]&15)&&!(w[0x86d+o]&15)&&(!(w[0xb8]&4)||w[0xb2]==1)){
  MagitekEntrance e;int k=magitek_resolve_entrance(r[2],n[2],1,w[0xaf],w[0xb0],&e),is_long=1;
  if(k==0){k=magitek_resolve_entrance(r[1],n[1],0,w[0xaf],w[0xb0],&e);is_long=0;}
  if(k<0)return MG_FIELD_INVALID;
  if(k){int result=magitek_request_entrance(s,&e,is_long);if(result<0)return MG_FIELD_UNSUPPORTED;if(result){tick(s,joypad);return MG_FIELD_MAP_PENDING;}}
 }
 if((w[0x87c+o]&15)!=2||w[0xba]){tick(s,joypad);magitek_dialog_end_frame(s,joypad);return MG_FIELD_CONTROL_WAIT;}
 return magitek_step_map_timed(s,joypad,map_id,tiles,tile_count,width,height,properties,property_count,occ,tile_count,w[0xb2])==0?MG_FIELD_OK:MG_FIELD_INVALID;
}

/* GD80 bounded LZSS, 2 KiB ring, original field resource format.
 * Output is caller-owned scratch; discard it on failure. */
int magitek_decode_lzss(const uint8_t *src,size_t size,uint8_t *dst,size_t cap,size_t *written){
 if(!src||size<2||!dst||!written)return -1;
 *written=0;size_t end=rd16m(src),p=2,n=0;unsigned pos=2014;uint8_t ring[2048]={0};
 if(end<2||end>size)return -1;
 while(p<end){unsigned flag=src[p++];for(unsigned bit=0;bit<8&&p<end;bit++){
  if(flag&(1u<<bit)){if(n>=cap)return -1;uint8_t v=src[p++];dst[n++]=v;ring[pos]=v;pos=(pos+1)&2047;}
  else{if(end-p<2)return -1;unsigned t=rd16m(src+p);p+=2;unsigned len=(t>>11)+3;
   if(len>cap-n)return -1;
   for(unsigned j=0;j<len;j++){uint8_t v=ring[(t+j)&2047];dst[n++]=v;ring[pos]=v;pos=(pos+1)&2047;}
  }
 }}*written=n;return 0;
}
/* Load original layout data, not map activation or WRAM initialization. */
int magitek_map_layout(const uint8_t *rom,size_t size,unsigned id,unsigned layer,uint8_t *out,size_t cap,unsigned *width,unsigned *height){
 if(!rom||size!=0x300000u||id>=415||layer>=3||!out||!width||!height)return -1;
 const uint8_t *p=rom+0x2d8f00u+id*33u;unsigned idx=(rd16m(p+13+layer)>>(layer*2))&1023;
 unsigned packed=p[layer==2?24:23],shift=layer==1?0:4;
 unsigned w=16u<<((packed>>(shift+2))&3),h=16u<<((packed>>shift)&3);
 if(!idx||idx>=350||cap<(size_t)w*h)return -1;
 unsigned addr=0x19d1b0u+rd24m(rom+0x19cd90u+idx*3u);if(addr>=0x1e0000u)return -1;
 uint8_t tmp[16384];size_t n;if(magitek_decode_lzss(rom+addr,0x1e0000u-addr,tmp,sizeof tmp,&n)||n<(size_t)w*h)return -1;
 for(size_t i=0;i<(size_t)w*h;i++)out[i]=tmp[i];
 *width=w;*height=h;return 0;
}
int magitek_map_terrain(const uint8_t *rom,size_t size,unsigned id,uint8_t *out,size_t cap){
 if(!rom||size!=0x300000u||id>=415||!out||cap<512)return -1;
 unsigned idx=rom[0x2d8f00u+id*33u+4];if(idx>=42)return -1;
 unsigned addr=0x19a800u+rd16m(rom+0x19cd10u+idx*2u);if(addr>=0x19cd10u)return -1;
 size_t n;return magitek_decode_lzss(rom+addr,0x19cd10u-addr,out,512,&n)||n!=512?-1:0;
}
