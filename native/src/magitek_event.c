/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include "magitek.h"
static uint32_t r24(const uint8_t *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);}
static uint16_t r16(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static void w16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void w24(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);}
static int valid(uint32_t pc,unsigned n){return pc>=0xca0000u && pc<0xcce600u && n<=0xcce600u-pc;}
/* Based on the USA field event.asm disassembly. Instruction-only API; scratch
 * registers and hardware effects not modeled. Fail closed on unimplemented ops. */
static int object_offset(MagitekState *s,unsigned id){
 if(id<48)return (int)(id*0x29u);
 if(id==0x31){int o=magitek_party_object_offset(s);if(o>=0&&(s->wram[0x867+o]&7)==s->wram[0x1a6d])return o;}
 return -1;
}
int magitek_event_step(MagitekState *s,const uint8_t *rom,size_t size){
 if(!s||!rom||size!=3145728u)return MG_EVENT_INVALID;
 uint8_t *w=s->wram; uint32_t pc=r24(w+0xe5); if(pc==0xca0000u)return MG_EVENT_IDLE;
 if(!valid(pc,1))return MG_EVENT_INVALID;
 const uint8_t *p=rom+pc-0xc00000u;unsigned op=p[0],sp=w[0xe8];if(w[0xe9])return MG_EVENT_INVALID;
 /* GD65: documented field event operations, bounded to supported data. */
 if(op<0x35)return magitek_begin_object_script(s,rom,size);
 if(op==0x3d){if(!valid(pc,2))return MG_EVENT_INVALID;if(magitek_create_object(s,p[1]))return MG_EVENT_UNSUPPORTED;w24(w+0xe5,pc+2);return MG_EVENT_CONTINUE;}
 if(op==0x45){w[0x798]=1;w24(w+0xe5,pc+1);return MG_EVENT_CONTINUE;}
 if(op==0x35){if(!valid(pc,2))return MG_EVENT_INVALID;unsigned id=p[1];if(id==0x31){int o=magitek_party_object_offset(s);if(o<0)return MG_EVENT_INVALID;id=(unsigned)o/0x29u;}if(id>=48)return MG_EVENT_UNSUPPORTED;w[0xe2]=(uint8_t)id;w[0xe1]=0x80;w24(w+0xe5,pc+2);return MG_EVENT_WAIT_STARTED;}
 if(op==0x36||op==0x78||op==0x7c||op==0x7d||op==0x41||op==0x42){
  if(!valid(pc,2))return MG_EVENT_INVALID;
  int o=object_offset(s,p[1]);if(o<0)return MG_EVENT_UNSUPPORTED;unsigned id=(unsigned)o/0x29u;
  if(op==0x36)w[0x87c+o]&=(uint8_t)~0x10u;
  else if(op==0x78)w[0x87c+o]|=0x10;
  else if(op==0x7c)w[0x87c+o]|=0x40;
  else if(op==0x7d)w[0x87c+o]&=(uint8_t)~0x40u;
  else if(op==0x41){if((w[0x867+o]&0xc0)==0x40){w[0x867+o]|=0x80;w[0x880+o]=(uint8_t)((w[0x880+o]&0xcf)|0x20);w[0x881+o]=(uint8_t)((w[0x881+o]&0xcf)|0x20);if(id<16)w[0x1850+id]|=0x80;}}
  else {unsigned pos=r16(w+0x87a+o);if(pos>=0x4000)return MG_EVENT_UNSUPPORTED;w[0x867+o]&=0x7f;w[0x87d+o]=0;w[0x2000+pos]=0xff;w[0x87c+o]&=0xf0;if(id<16)w[0x1850+id]&=0x7f;}
  w24(w+0xe5,pc+2);return MG_EVENT_CONTINUE;
 }
 if(op==0x43||op==0x44){if(!valid(pc,3))return MG_EVENT_INVALID;int o=object_offset(s,p[1]);if(o<0)return MG_EVENT_UNSUPPORTED;if(op==0x43){if(p[2]>7)return MG_EVENT_UNSUPPORTED;uint8_t c=(uint8_t)(p[2]<<1);w[0x880+o]=(uint8_t)((w[0x880+o]&0xf1)|c);w[0x881+o]=(uint8_t)((w[0x881+o]&0xf1)|c);}else w[0x868+o]=(uint8_t)((w[0x868+o]&0x1f)|(p[2]&0xe0));w24(w+0xe5,pc+3);return MG_EVENT_CONTINUE;}
 if(op==0x4c||op==0x4d){if(!valid(pc,3)||w[0x56])return MG_EVENT_INVALID;
  unsigned idx=(uint8_t)(w[0x1fa2]+1);w[0x1fa2]=(uint8_t)idx;if(!idx)w[0x1fa3]+=0x17;
  unsigned rng=(uint8_t)(rom[0xfd00+idx]+w[0x1fa3]);unsigned group=0xf5000u+4u*p[1]+(rng>=0xc0?2u:0u);
  w16(w+0x11e0,r16(rom+group));w[0x78a]=p[2]&0xc0;w[0x11e2]=(p[2]&0x3f)==0x3f?w[0x522]&0x7f:p[2]&0x3f;w[0x11e3]=0;w[0x11e4]=(w[0x1ed7]&0x10)>>1;
  w16(w+0x1f66,r16(w+(op==0x4d?0x541:0x557)));w16(w+0x1fc0,r16(w+(op==0x4d?0xaf:0x557)));w[0x11fa]=(uint8_t)(op==0x4d?0xe0:0xc0);w[0x56]=1;w24(w+0xe5,pc+3);return MG_EVENT_BATTLE_PENDING;
 }
 if(op==0x49||op==0x4a){if(op==0x49?w[0xba]!=0:w[0xd3]!=1)return MG_EVENT_WAIT;w24(w+0xe5,pc+1);return MG_EVENT_CONTINUE;}
 if(op==0x38||op==0x39){w[0x559]=(uint8_t)(op==0x38);w24(w+0xe5,pc+1);return MG_EVENT_CONTINUE;}
 if(op==0x3a||op==0x3b){int o=magitek_party_object_offset(s);if(o<0)return MG_EVENT_INVALID;w[0x87c+o]=(uint8_t)(op==0x3a?2:1);if(op==0x3a)w[0x87d+o]=2;w24(w+0xe5,pc+1);return MG_EVENT_CONTINUE;}
 if(op==0x80||op==0x81){if(!valid(pc,2))return MG_EVENT_INVALID;int rc=op==0x80?magitek_inventory_add(s,p[1],1):magitek_inventory_take(s,p[1]);if(rc<0)return MG_EVENT_INVALID;w24(w+0xe5,pc+2);return MG_EVENT_CONTINUE;}
 if(op==0x84||op==0x85){if(!valid(pc,3))return MG_EVENT_INVALID;uint16_t v=(uint16_t)(p[1]|((uint16_t)p[2]<<8));if(op==0x84)magitek_give_gil(s,v);else magitek_take_gil(s,v);w24(w+0xe5,pc+3);return MG_EVENT_CONTINUE;}
 if(op==0x6a||op==0x6b){if(!valid(pc,6))return MG_EVENT_INVALID;int rc=magitek_request_event_map(s,r16(p+1),p[3],p[4],p[5],op==0x6a);if(rc<0)return MG_EVENT_UNSUPPORTED;w24(w+0xe5,pc+6);return MG_EVENT_YIELD;}
 if(op==0xb4||op==0xb5){if(!valid(pc,2))return MG_EVENT_INVALID;w16(w+0xe3,(uint16_t)(p[1]*(op==0xb5?15u:1u)));w24(w+0xe5,pc+2);return MG_EVENT_WAIT_STARTED;}
 if(op>=0x91&&op<=0x95){static const uint8_t delays[]={15,30,45,60,120};w[0xe3]=delays[op-0x91];w[0xe4]=0;w24(w+0xe5,pc+1);return MG_EVENT_WAIT_STARTED;}
 if(op>=0xc0&&op<=0xcf){unsigned count=(op&7)+1,n=4+2*count;int all=!!(op&8),take=all;if(!valid(pc,n))return MG_EVENT_INVALID;for(unsigned j=0;j<count;j++){unsigned t=p[1+2*j]|((unsigned)p[2+2*j]<<8),bit=t&0x7fff;if(bit>=0x700)return MG_EVENT_UNSUPPORTED;int match=!!(w[0x1e80+bit/8]&(1u<<(bit%8)))==!!(t&0x8000);take=all?(take&&match):(take||match);}uint32_t dst=take?0xca0000u+r24(p+1+2*count):pc+n;if(!valid(dst,1))return MG_EVENT_INVALID;w24(w+0xe5,dst);return MG_EVENT_CONTINUE;}
 if(op>=0xd0&&op<=0xdd){if(!valid(pc,2))return MG_EVENT_INVALID;unsigned bit=((op-0xd0)/2)*256+p[1];uint8_t mask=(uint8_t)(1u<<(bit%8));uint8_t *at=w+0x1e80+bit/8;*at=op&1?(uint8_t)(*at&~mask):(uint8_t)(*at|mask);w24(w+0xe5,pc+2);return MG_EVENT_CONTINUE;}
 if(op==0xfb||op==0xfd){w24(w+0xe5,pc+1);return MG_EVENT_YIELD;}
 if(op==0xb0){if(!valid(pc,2)||!valid(pc+2,1)||sp%3||sp>=45)return MG_EVENT_INVALID;w24(w+0x5f4+sp,pc+2);w[0xe8]=(uint8_t)(sp+3);w[0x5c4+sp+3]=p[1];w24(w+0xe5,pc+2);return MG_EVENT_CONTINUE;}
 if(op==0xb1||op==0xbc){if(!sp||sp%3||sp>45||!valid(pc,op==0xbc?3:1))return MG_EVENT_INVALID;uint8_t count=w[0x5c4+sp];int done;if(op==0xb1){count=(uint8_t)(count-1);done=count==0;}else{unsigned bit=r16(p+1);if(bit>=0x700)return MG_EVENT_UNSUPPORTED;done=!!(w[0x1e80+bit/8]&(1u<<(bit%8)));}uint32_t dst=done?pc+(op==0xbc?3:1):r24(w+0x5f1+sp);if(!valid(dst,1))return MG_EVENT_INVALID;if(op==0xb1)w[0x5c4+sp]=count;if(done)w[0xe8]=(uint8_t)(sp-3);w24(w+0xe5,dst);return MG_EVENT_CONTINUE;}
 if(op==0xb2||op==0xb3){unsigned n=op==0xb2?4:5;if(!valid(pc,n)||!valid(pc+n,1)||sp%3||sp>=45)return MG_EVENT_INVALID;uint32_t dst=0xca0000u+r24(p+n-3);if(!valid(dst,1))return MG_EVENT_INVALID;w24(w+0x594+sp,pc+n);w24(w+0x5f4+sp,dst);w[0xe8]=(uint8_t)(sp+3);w[0x5c4+sp+3]=op==0xb2?1:p[1];w24(w+0xe5,dst);return MG_EVENT_CONTINUE;}
 if(op==0xfe){if(!sp||sp%3||sp>45)return MG_EVENT_INVALID;uint8_t count=(uint8_t)(w[0x5c4+sp]-1);uint32_t dst=r24(w+(count?0x5f1:0x591)+sp);if(!valid(dst,1))return MG_EVENT_INVALID;int o=magitek_party_object_offset(s);if(!count&&sp==3&&o<0)return MG_EVENT_INVALID;w[0x5c4+sp]=count;if(!count){w[0xe8]=(uint8_t)(sp-3);if(sp==3)w[0x87c+o]=w[0x87d+o];}w24(w+0xe5,dst);return MG_EVENT_CONTINUE;}
 return MG_EVENT_UNSUPPORTED;
}
/* Budget bounds runaway scripts; continuation is explicit. */
int magitek_event_run(MagitekState *s,const uint8_t *rom,size_t size,unsigned budget,unsigned *executed){
 if(!executed)return MG_EVENT_INVALID;
 *executed=0;if(!budget||budget>65536)return MG_EVENT_INVALID;
 while(*executed<budget){int rc=magitek_event_step(s,rom,size);if(rc==MG_EVENT_CONTINUE||rc==MG_EVENT_YIELD||rc==MG_EVENT_WAIT_STARTED||rc==MG_EVENT_BATTLE_PENDING)++*executed;if(rc!=MG_EVENT_CONTINUE)return rc;}return MG_EVENT_BUDGET;
}

/* Dialogue end-phase only: confirmed page, text already finished. No text/DMA,
 * choices or new pages are synthesized. Field text.asm and window.asm. */
int magitek_dialog_end_frame(MagitekState *s,uint16_t joypad){
 if(!s||joypad>4095)return -1;
 uint8_t *w=s->wram;
 if(!w[0xba])return 0;
 if(w[0xbb]>5)return -1;
 if(w[0xba]&0x80){if(w[0xbb])--w[0xbb];else w[0xba]=0;return 1;}
 if(w[0xba]!=1||!(w[0x568]&0x80)||r16(w+0x569)||r16(w+0x56b)||w[0x56f]>=2||w[0xd3]>2)return 0;
 if(w[0xd3]==2){if(!(joypad&BTN_A))--w[0xd3];}
 else if(w[0xd3]==1){if(joypad&BTN_A){--w[0xd3];w[0x56f]=0;w[0x56c]=0;}}
 else if(w[0xcc])--w[0xcc];
 else {w[0xba]=w[0x568];w[0x568]=0;}
 if(w[0xba]&0x80){if(w[0xbb])--w[0xbb];else w[0xba]=0;}
 else if(w[0xbb]<5)++w[0xbb];
 return 1;
}
/* One scoped ExecEvent frame. Preserve wait semantics, stop at unsupported op.
 * Object movement, scrolling, timers and graphics are not simulated here. */
int magitek_event_frame(MagitekState *s,const uint8_t *rom,size_t size,unsigned budget,unsigned *executed){
 if(!s||!rom||size!=3145728u||!executed||!budget||budget>65536)return MG_EVENT_INVALID;
 *executed=0;uint8_t *w=s->wram;
 ++w[0x47];
 if(w[0x798]&&!w[0x84]&&(w[0x58]||!(w[0x47]&3))&&magitek_sort_active_objects(s))return MG_EVENT_UNSUPPORTED;
 while(*executed<budget){
  unsigned pause=r16(w+0xe3);
  if(pause){w16(w+0xe3,(uint16_t)(pause-1));return MG_EVENT_WAIT;}
  if(w[0x798]||!magitek_bg_movement_ready(w[0x55a],w[0x55b],w[0x55c]))return MG_EVENT_WAIT;
  int o=magitek_party_object_offset(s);
  if(o>=0&&w[0x87f+o]<4){w[0x1eb6]=(uint8_t)((w[0x1eb6]&0xe0)|(1u<<w[0x87f+o])|((s->joypad&BTN_A)?0x10:0));}
  if(w[0xe1]&0x80){unsigned id=w[0xe2];if(id>=48)return MG_EVENT_UNSUPPORTED;if(w[0x87c+id*0x29u]&15)return MG_EVENT_WAIT;w[0xe1]&=0x7f;}
  else if(w[0xe1]&0x40){if(!w[0x4a])w[0xe1]&=0xbf;return MG_EVENT_WAIT;}
  else if(w[0xe1])return MG_EVENT_WAIT;
  int rc=magitek_event_step(s,rom,size);
  if(rc==MG_EVENT_CONTINUE||rc==MG_EVENT_YIELD||rc==MG_EVENT_WAIT_STARTED||rc==MG_EVENT_BATTLE_PENDING)++*executed;
  if(rc==MG_EVENT_WAIT_STARTED){/* ContinueEvent immediately observes the new wait. */
   unsigned n=r16(w+0xe3);if(n){w16(w+0xe3,(uint16_t)(n-1));return MG_EVENT_WAIT;}continue;
  }
  if(rc!=MG_EVENT_CONTINUE)return rc;
 }
 return MG_EVENT_BUDGET;
}
/* Explicit opt-in core frame. Active events suppress legacy movement.
 * End-of-dialogue counters only; rendering and new dialogue text are pending. */
int magitek_step_event_frame(MagitekState *s,uint16_t joypad,const uint8_t *rom,size_t size,unsigned budget,unsigned *executed){
 if(!s||!s->initialized||s->mode!=MG_MODE_FIELD||joypad>4095||!rom||size!=3145728u||!executed||!budget||budget>65536)return MG_EVENT_INVALID;
 if(s->wram[0x56]){*executed=0;return MG_EVENT_BATTLE_PENDING;}
 if(r24(s->wram+0xe5)==0xca0000u){*executed=0;magitek_step(s,joypad,1);return MG_EVENT_IDLE;}
 s->prev_joypad=s->joypad;s->joypad=joypad;s->frame_count++;
 int rc=magitek_event_frame(s,rom,size,budget,executed);
 if(rc>=0&&rc!=MG_EVENT_BUDGET&&rc!=MG_EVENT_BATTLE_PENDING&&!s->wram[0x84]){magitek_dialog_end_frame(s,joypad);if(magitek_object_scripts_frame(s,rom,size,64))return MG_EVENT_UNSUPPORTED;}
 return rc;
}
