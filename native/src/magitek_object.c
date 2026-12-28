/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include "magitek.h"

/* Scoped field object-script implementation based on field/event.asm and
 * field/obj.asm. No sprite DMA, scroll-rate calculation, random NPC AI,
 * animation timing or collision activation. Unsupported commands stop. */
static uint16_t r16(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t r24(const uint8_t *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);}
static void w16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void w24(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);}
static int actor(unsigned o){return o<48u*0x29u&&o%0x29u==0;}
static int valid(uint32_t pc,unsigned n){return pc>=0xca0000u&&pc<0xcce600u&&n<=0xcce600u-pc;}
static int script_offset(MagitekState *s,unsigned id){
 if(id<48)return (int)(id*0x29u);
 if(id>=0x31&&id<=0x34){unsigned o=r16(s->wram+0x803+2*(id-0x31));if(actor(o)&&(s->wram[0x867+o]&7)==s->wram[0x1a6d])return (int)o;}
 return -1;
}
int magitek_begin_object_script(MagitekState *s,const uint8_t *rom,size_t size){
 if(!s||!rom||size!=3145728u)return MG_EVENT_INVALID;
 uint8_t *w=s->wram;uint32_t pc=r24(w+0xe5);if(!valid(pc,2))return MG_EVENT_INVALID;
 const uint8_t *p=rom+pc-0xc00000u;unsigned len=p[1]&127u;int o=script_offset(s,p[0]);
 if(o<0||!len||!valid(pc,len+2)||p[len+1]!=0xff)return MG_EVENT_UNSUPPORTED;
 w[0x87c+o]=(uint8_t)((w[0x87c+o]&0xf0)|1);w[0x886+o]=0;w24(w+0x883+o,pc+2);
 if(p[1]&128){w[0xe2]=(uint8_t)(o/0x29);w[0xe1]=0x80;}
 w24(w+0xe5,pc+2+len);return (p[1]&128)?MG_EVENT_WAIT_STARTED:MG_EVENT_CONTINUE;
}
int magitek_create_object(MagitekState *s,unsigned id){
 if(!s)return -1;
 int o=script_offset(s,id);if(o<0)return -1;uint8_t *w=s->wram;
 if(w[0x867+o]&0x40)return 0;
 unsigned q;for(q=0;q<0x2e;q+=2)if(r16(w+0x10f7+q)==0x7b0)break;
 if(q==0x2e)return -1;
 w[0x867+o]=(uint8_t)((w[0x867+o]&0x3f)|0x40);w16(w+0x10f7+q,(uint16_t)o);w[0x88f+o]=(uint8_t)q;
 unsigned i=(unsigned)o/0x29u;if(i<16)w[0x1850+i]|=0x40;return 0;
}
/* Rebuild the original order (party, camera, other characters, NPCs) for
 * canonical field object tables. Reject invalid/dummy pointers rather than
 * silently synthesizing missing actors. */
int magitek_sort_active_objects(MagitekState *s){
 if(!s)return -1;
 uint8_t *w=s->wram;unsigned slots[4],list[49],count=0;uint64_t selected=0;
 for(unsigned i=0;i<48;i++)if(r16(w+0x799+2*i)!=i*0x29u)return -1;
 for(unsigned i=0;i<4;i++){slots[i]=r16(w+0x7fb+2*i);if(slots[i]!=0x7d9&&(!actor(slots[i])||slots[i]/0x29u>=16))return -1;for(unsigned j=0;j<i;j++)if(slots[i]!=0x7d9&&slots[i]==slots[j])return -1;}
 unsigned party=w[0x1a6d];if(party>7)return -1;uint16_t map=r16(w+0x82);
 for(unsigned i=0;i<4;i++){
  unsigned o=slots[i];if(o==0x7d9)continue;
  if(!(w[0x867+o]&0x40)){for(unsigned j=i;j<4;j++){slots[j]=0x7d9;w16(w+0x7fb+2*j,0x7d9);}break;}
  if((w[0x867+o]&7)==party){list[count++]=o;selected|=UINT64_C(1)<<(o/0x29u);w16(w+0x88d+o,map);}
 }
 for(unsigned i=0;i<16;i++){
  unsigned o=i*0x29u;int in_slot=0;for(unsigned j=0;j<4;j++)if(slots[j]==o)in_slot=1;
  if(!in_slot&&(w[0x867+o]&0x40)&&(w[0x867+o]&7)==party){list[count++]=o;selected|=UINT64_C(1)<<i;w16(w+0x88d+o,map);}
 }
 list[count++]=0x7b0;
 for(unsigned i=0;i<16;i++){
  unsigned o=i*0x29u,p=w[0x867+o]&7;if(!(w[0x867+o]&0x40)||(selected&(UINT64_C(1)<<i)))continue;
  if(p&&(p==party||r16(w+0x88d+o)!=map))continue;
  list[count++]=o;
 }
 for(unsigned i=16;i<48;i++){unsigned o=i*0x29u;if(w[0x867+o]&0x40)list[count++]=o;}
 for(unsigned i=0;i<count;i++)w16(w+0x803+2*i,(uint16_t)list[i]);
 w[0xdd]=(uint8_t)(count*2);w[0x798]=0;return 0;
}
static int regular(const uint8_t *w,unsigned o){return !(w[0x87c+o]&0x80)&&(w[0x868+o]&0xe0)!=0x80&&!(w[0x88c+o]&0xc0);}
static int occupancy_at(const uint8_t *w,unsigned x,unsigned y){unsigned pos=((y&w[0x87])<<8)|(x&w[0x86]);return pos<0x4000?(int)pos:-1;}
static void stop(uint8_t *w,unsigned o){w16(w+0x871+o,0);w16(w+0x873+o,0);}
static int start_motion(uint8_t *w,unsigned o){
 unsigned dir=w[0x87e + o];int16_t vx,vy;if(magitek_object_velocity(w[0x875+o],(uint8_t)dir,&vx,&vy))return -1;
 if(dir<=4){unsigned x=r24(w+0x869+o)>>12,y=r24(w+0x86c+o)>>12;int nx=(int)x,ny=(int)y;
  if(dir==1)--ny;else if(dir==2)++nx;else if(dir==3)++ny;else --nx;
  if(nx<0||ny<0||nx>255||ny>255)return -1;
  int pos=occupancy_at(w,(unsigned)nx,(unsigned)ny);if(pos<0)return -1;
  if(!(w[0x87c+o]&0x90)&&!(w[0x2000+pos]&128)){stop(w,o);return 0;}
  if(regular(w,o))w[0x2000+pos]=(uint8_t)(2*(o/0x29u));
 }
 w16(w+0x871+o,(uint16_t)vx);w16(w+0x873+o,(uint16_t)vy);--w[0x886+o];return 0;
}
static int update_one(uint8_t *w,unsigned o,const uint8_t *rom,unsigned budget){
 if((r24(w+0x869+o)|r24(w+0x86c+o))&0xfffu)return 0;
 if(regular(w,o)){
  unsigned old=r16(w+0x87a+o);int pos=occupancy_at(w,r24(w+0x869+o)>>12,r24(w+0x86c+o)>>12);if(old>=0x4000||pos<0)return -1;
  uint8_t id=(uint8_t)(2*(o/0x29u));if(w[0x2000+old]==id)w[0x2000+old]=0xff;
  if(w[0x867+o]&0x80){w16(w+0x87a+o,(uint16_t)pos);w[0x888+o]=w[0x7600+w[0x10000+pos]]&3;w[0x2000+pos]=id;}
 }
 if(w[0x882+o]){--w[0x882+o];return 0;}
 if(w[0x886+o]&&w[0x87e + o])return start_motion(w,o);
 while(budget--){
  uint32_t pc=r24(w+0x883+o);if(!valid(pc,1))return -1;const uint8_t *p=rom+pc-0xc00000u;unsigned op=p[0],len=1;
  if(op<0x80)w[0x877+o]=(uint8_t)op;
  else if(op<0xa0){unsigned v=op-0x80;w[0x87f+o]=(uint8_t)(v&3);w[0x87e + o]=(uint8_t)((v&3)+1);w[0x886+o]=(uint8_t)((v>>2)+1);w24(w+0x883+o,pc+1);return start_motion(w,o);}
  else if(op<=0xab){static const uint8_t dirs[]={1,1,3,3,0,1,1,2,2,3,3,0};unsigned v=op-0xa0;w[0x87e + o]=(uint8_t)(v+5);w[0x87f+o]=dirs[v];w[0x886+o]=1;w24(w+0x883+o,pc+1);return start_motion(w,o);}
  else if(op>=0xc0&&op<=0xc5)w[0x875+o]=(uint8_t)(op-0xc0);
  else if(op==0xc6||op==0xc7){if(op==0xc6)w[0x868+o]|=1;else w[0x868+o]&=0xfe;}
  else if(op>=0xcc&&op<=0xcf){static const uint8_t poses[]={4,0x47,1,7};w[0x87f+o]=(uint8_t)(op-0xcc);w[0x877+o]=poses[op-0xcc];}
  else if(op==0xdc||op==0xdd)w[0x887+o]=(uint8_t)(op==0xdc?0x0f:0x5f);
  else if(op==0xe0){if(!valid(pc,2))return -1;stop(w,o);w[0x882+o]=p[1];w24(w+0x883+o,pc+2);return 0;}
  else if(op==0xff){w24(w+0x883+o,0);w[0x87c+o]&=0xf0;stop(w,o);return 0;}
  else return -1;
  w24(w+0x883+o,pc+len);
 }
 return -1;
}
int magitek_object_scripts_frame(MagitekState *s,const uint8_t *rom,size_t size,unsigned budget){
 if(!s||!rom||size!=3145728u||!budget||budget>1024)return -1;
 uint8_t *w=s->wram;unsigned count=w[0xdd];if(count>98||count%2)return -1;unsigned limit=count<48?count:48;uint64_t seen=0;
 for(unsigned i=0;i<limit;i+=2){unsigned o=r16(w+0x803+i);if(o==0x7b0){if((w[0x87c+o]&15)==1)return -1;continue;}if(!actor(o)||(seen&(UINT64_C(1)<<(o/0x29u))))return -1;seen|=UINT64_C(1)<<(o/0x29u);}
 unsigned start=(w[0x47]&3u)*12;
 for(unsigned i=start;i<start+12&&i<limit;i+=2){unsigned o=r16(w+0x803+i);if(actor(o)&&(w[0x87c+o]&15)==1&&update_one(w,o,rom,budget))return -1;}
 /* Fixed-point MoveObjs subset for scripted actors; no random actors, camera,
  * jump/pose animation or renderer. Stop velocity at tile boundaries. */
 for(unsigned i=0;i<limit;i+=2){unsigned o=r16(w+0x803+i);if(!actor(o)||(w[0x87c+o]&15)!=1)continue;
  uint32_t x=(r24(w+0x869+o)+(uint32_t)(int32_t)(int16_t)r16(w+0x871+o))&0xffffffu;
  uint32_t y=(r24(w+0x86c+o)+(uint32_t)(int32_t)(int16_t)r16(w+0x873+o))&0xffffffu;
  w24(w+0x869+o,x);w24(w+0x86c+o,y);if(!((x|y)&0xfff))stop(w,o);
 }
 for(unsigned i=0;i<limit;i+=2){unsigned o=r16(w+0x803+i);if(!actor(o))continue;unsigned j=w[0x887+o];if(j&0x3f){w[0x887+o]=(uint8_t)(j-1);w[0x86f+o]=rom[0x59ad+j];}else w[0x86f+o]=0;}
 return 0;
}
