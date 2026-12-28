/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include <string.h>
#include "magitek.h"
#include "magitek_assets.h"
#include "magitek_battle_init.h"
#include "magitek_c2.h"
#include "magitek_encounter.h"

/* One bounded section view: raw ROM remains caller-verified, MGAS is
 * structurally/hash validated by asset_get. No synthetic ROM or fallback. */
static const uint8_t *battle_data(const uint8_t *data,size_t size,unsigned type,size_t offset,size_t length){
    if(!data)return NULL;
    if(size==0x300000u && !(data[0]=='M'&&data[1]=='G'&&data[2]=='A'&&data[3]=='S'))
        return offset<=size && length<=size-offset ? data+offset : NULL;
    size_t n=0;const uint8_t *p=magitek_asset_get(data,size,type,0,&n);
    return p&&n==length?p:NULL;
}

/* Legacy simplified damage prototype; NOT FF6 ATB or damage fidelity */
uint16_t magitek_calc_damage(uint16_t atk, uint16_t def, uint8_t rng_val) {
    int32_t base = (int32_t)atk * 2 - (int32_t)def;
    if (base < 1) base = 1;
    uint32_t variance = 224u + (uint32_t)(rng_val & 0x1Fu); /* ~87.5%..100% */
    uint32_t dmg = ((uint32_t)base * variance) / 256u;
    return dmg < 1u ? 1u : (dmg > 9999u ? 9999u : (uint16_t)dmg);
}

/* CalcDmgMod/MultDmg and Mult24: high 16 bits of the 24-bit product, then INC. */
uint16_t magitek_damage_fraction(uint16_t damage, uint8_t factor) {
    return (uint16_t)((((uint32_t)damage * factor) >> 8) + 1u);
}
uint16_t magitek_damage_variance(uint16_t damage, uint8_t rand_byte) {
    return magitek_damage_fraction(damage, (uint8_t)(rand_byte | 0xe0u));
}
/* Ordinary defense branch (no Golem/Interceptor): defense 255 takes the INC->zero path. */
uint16_t magitek_damage_defense(uint16_t damage, uint8_t defense) {
    return magitek_damage_fraction(damage, (uint8_t)(255u-defense));
}
/* CalcMaxDmg accumulation, with 0xffff as no previous damage. */
uint16_t magitek_damage_cap(uint16_t previous, uint16_t delta) {
    uint32_t sum=(previous==0xffffu?0u:previous)+(uint32_t)delta;
    return (uint16_t)(sum>9999u?9999u:sum);
}

/* GD80: bounded USA 1.0 table access. Formation load copies 16 bytes,
 * including the first byte of the next record, as C2:3155 does. */
int magitek_battle_formation(const uint8_t *rom,size_t size,unsigned id,uint8_t *out,size_t cap) {
    if(!out||id>=576||cap<16)return -1;
    const uint8_t *p=battle_data(rom,size,1,0xf6200u,576u*15u+1u);if(!p)return -1;
    for(unsigned i=0;i<16;i++)out[i]=p[id*15u+i];
    return 0;
}
int magitek_battle_monster(const uint8_t *rom,size_t size,unsigned id,uint8_t *out,size_t cap) {
    if(!out||id>=384||cap<32)return -1;
    const uint8_t *p=battle_data(rom,size,2,0xf0000u,384u*32u);if(!p)return -1;
    for(unsigned i=0;i<32;i++)out[i]=p[id*32u+i];
    return 0;
}
/* C2:3155 and C2:3133, ordinary fixed formation only. No conditional
 * battle remapping or randomized group selection. Does not enter battle. */
int magitek_battle_load_tables(MagitekState *s,const uint8_t *rom,size_t size,unsigned id) {
    uint8_t f[16]; if(!s||magitek_battle_formation(rom,size,id,f,sizeof f))return -1;
    const uint8_t *p=battle_data(rom,size,3,0xf5900u,576u*4u);if(!p)return -1;
    for(unsigned i=0;i<16;i++)s->wram[0x3f44+i]=f[i];
    for(unsigned i=0;i<4;i++)s->wram[0x2f48+i]=p[id*4u+i];
    s->wram[0x2f48]^=0xf0;return 0;
}
/* C2:09D2: actual byte arithmetic. For enemies the first product's high
 * byte is used by the next multiply (division by 256, not 255). */
uint16_t magitek_atb_constant(uint8_t speed,uint8_t status,uint8_t enemy,uint8_t factor) {
    unsigned rate=(status&4)?32u:((status&8)?84u:64u);
    unsigned v=(uint8_t)(speed+20u);
    if(enemy)v=(v*factor)>>8;
    return (uint16_t)((v*(rate+rate/2u))>>4);
}
/* C2:11BB arithmetic only. Queue/runaway/status counters are NOT handled.
 * Return 1 on overflow; preserve original low byte when clearing high byte. */
int magitek_atb_add(uint16_t gauge,uint16_t increment,uint16_t *out) {
    if(!out)return -1;
    uint32_t sum=(uint32_t)gauge+increment;
    *out=(uint16_t)(sum>65535u?(sum&255u):sum);return sum>65535u;
}
/* Decode six formation slots. 0x1ff is empty; bit 0 means slot present.
 * A non-present, nonempty slot may become active later. */
int magitek_battle_slot(const uint8_t *f,size_t size,unsigned slot,uint16_t *id,uint8_t *present) {
    if(!f||size<15||slot>=6||!id||!present)return -1;
    *id=(uint16_t)(f[2+slot]|(((f[14]>>slot)&1u)<<8));
    *present=(uint8_t)((f[1]>>slot)&1u);return 0;
}

static void battle_wr16(uint8_t *w,unsigned p,uint16_t v){w[p]=(uint8_t)v;w[p+1]=(uint8_t)(v>>8);}
static uint16_t battle_rd16(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
/* Direct ordinary monster properties from C2:2C9D-2D41, no Doom Gaze,
 * status immunity, special setup, AI, RNG, or activation. Call only at init. */
int magitek_battle_load_monster_stats(MagitekState *s,const uint8_t *rom,size_t size,unsigned slot,unsigned id){
 uint8_t p[32];if(!s||slot>=6||magitek_battle_monster(rom,size,id,p,sizeof p))return -1;
 unsigned x=2*(slot+4);uint8_t *w=s->wram;
 battle_wr16(w,0x1ff9+x,(uint16_t)id);battle_wr16(w,0x33a8+x,(uint16_t)id);
 battle_wr16(w,0x3bb8+x,battle_rd16(p+5));battle_wr16(w,0x3d84+x,battle_rd16(p+12));battle_wr16(w,0x3d98+x,battle_rd16(p+14));
 battle_wr16(w,0x3bf4+x,battle_rd16(p+8));battle_wr16(w,0x3c1c+x,battle_rd16(p+8));
 battle_wr16(w,0x3c08+x,battle_rd16(p+10));battle_wr16(w,0x3c30+x,battle_rd16(p+10));
 w[0x3b68+x]=p[1];w[0x3ca8+x]=p[26];w[0x3b7c+x]=p[2];w[0x3b18+x]=p[16];w[0x3b19+x]=p[0];
 unsigned mag=p[7]+(p[7]>>1);w[0x3b41+x]=(uint8_t)(mag>255?255:mag);return 0;
}

/* GD81/82: projection of C2:111B-118B onto the clock and gauges.
 * One call per video frame after the reference clock starts. No status
 * counters, action execution, graphics or queue side effects. Refuse
 * pending actions and advance-wait/overflow boundaries atomically. */
int magitek_battle_clock_frame(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE)return MG_CLOCK_INVALID;
 uint8_t *w=s->wram, now=(uint8_t)(w[0x0e]+1u), prev=w[0x3a6c];
 unsigned q=w[0x3a6a];
 if(q>24u||(q&7u))return MG_CLOCK_INVALID;
 if(!(w[0x2bae + q]&0x80))return MG_CLOCK_ACTION;
 if(w[0x2f41]&w[0x3a8f]){w[0x0e]=w[0x3a6c]=now;s->frame_count++;return MG_CLOCK_PAUSED;}
 if(now==prev||now==(uint8_t)(prev+1u)){w[0x0e]=now;s->frame_count++;return MG_CLOCK_IDLE;}
 uint16_t next[10];
 for(unsigned i=0;i<10;i++){
  unsigned x=2*i;uint8_t f=w[0x3aa0+x];next[i]=battle_rd16(w+0x3218+x);
  if(!(f&1)||x==w[0x33f8]||((f>>1)&0x3a))continue;
  if(x==w[0x3ee2]||(f&8))return MG_CLOCK_SPECIAL;
  if(!(next[i]>>8))continue;
  if(magitek_atb_add(next[i],battle_rd16(w+0x3ac8+x),&next[i]))return MG_CLOCK_READY;
 }
 for(unsigned i=0;i<10;i++)battle_wr16(w,0x3218+2*i,next[i]);
 battle_wr16(w,0x3a3e,(uint16_t)(battle_rd16(w+0x3a3e)+1u));
 w[0x0e]=w[0x3a6c]=now;s->frame_count++;return MG_CLOCK_TICK;
}
/* C2:4D1F,4D6D: non-mutating decode of the pending player action.
 * No command correction, action creation or queue consumption. */
int magitek_battle_peek_action(const MagitekState *s,MagitekPendingAction *out){
 if(!s||!out||s->mode!=MG_MODE_BATTLE)return -1;
 const uint8_t *w=s->wram;unsigned q=w[0x3a6a];
 if(q>24u||(q&7u))return -1;
 const uint8_t *p=w+0x2bae + q;
 if(p[0]&0x80)return 0;
 if(p[0]>=4)return -1;
 out->actor=p[0];out->command=p[1];out->attack=p[2];out->targets=battle_rd16(p+3);return 1;
}

/* GD115: opt-in ordinary player menu-ready projection. Preserve the GD100
 * API. All unsupported transitions are refused before modifying the state.
 * C2:11BB-120E; no graphics calls, status counters or enemy actions. */
static int battle_ready_frame(MagitekState *s,int prepare){
 if(!s||s->mode!=MG_MODE_BATTLE)return MG_CLOCK_INVALID;
 uint8_t *w=s->wram,now=(uint8_t)(w[0x0e]+1u),prev=w[0x3a6c];
 unsigned q=w[0x3a6a];
 if(q>24u||(q&7u))return MG_CLOCK_INVALID;
 if(!(w[0x2bae + q]&0x80))return MG_CLOCK_ACTION;
 if(w[0x3a64]!=w[0x3a65]||w[0x3a66]!=w[0x3a67]||w[0x3a68]!=w[0x3a69])return MG_CLOCK_ACTION;
 if(w[0x2f41]&w[0x3a8f]){w[0x0e]=w[0x3a6c]=now;s->frame_count++;return MG_CLOCK_PAUSED;}
 if(now==prev||now==(uint8_t)(prev+1u)){w[0x0e]=now;s->frame_count++;return MG_CLOCK_IDLE;}
 uint16_t next[10];unsigned ready=0;int monster=-1;
 for(int i=9;i>=0;i--){
  unsigned x=2u*(unsigned)i;uint8_t f=w[0x3aa0+x];next[i]=battle_rd16(w+0x3218+x);
  if(!(f&1)||x==w[0x33f8]||((f>>1)&0x3a))continue;
  if(x==w[0x3ee2]||(f&8))return MG_CLOCK_SPECIAL;
  if(!(next[i]>>8))continue;
  if(magitek_atb_add(next[i],battle_rd16(w+0x3ac8+x),&next[i])){
   /* Only ordinary controllable player, no escape side effect. */
   if(i>=4){
    if(!prepare||monster>=0||f!=1||!(w[0x32cc+x]&0x80)||w[0x3406]<0x80||w[0x3407]<0x80||w[0x340a]!=255)return MG_CLOCK_READY;
    int free_slot=0;for(unsigned j=0;j<128;j++)if(w[0x3184+j]&0x80){free_slot=1;break;}
    if(!free_slot)return MG_CLOCK_READY;
    monster=i;
   }else{
    if(!(f&2)||w[0x2f45]||!(w[0x3205+x]&0x80)||(w[0xb1]&0x80))return MG_CLOCK_READY;
    ready|=1u<<i;
   }
  }
 }
 for(unsigned i=0;i<10;i++){
  unsigned x=2*i;battle_wr16(w,0x3218+x,next[i]);
  if(ready&(1u<<i)){w[0x3ab5+x]=0;w[0x322c+x]=255;w[0x3aa0+x]|=0x8c;}
 }
 if(monster>=0){
  unsigned x=2u*(unsigned)monster;uint8_t actor;
  w[0x3ab5+x]=0;w[0x322c+x]=255;w[0x3aa0+x]|=8;
  /* C2:4E66; consume the newly enqueued ordinary preparation in C2:0092/2188. */
  magitek_battle_ring_push(s,0,x);magitek_battle_ring_pop(s,0,&actor);
  w[0x3aa1+x]=(uint8_t)((w[0x3aa1+x]&0x7c)|1);w[0x322c+x]=0;
  w[0x3e4c+x]&=0xfa;w[0xb8]=w[0xb9]=0;w[0x3a7a]=0x1f;
  magitek_battle_action_append(s,(unsigned)monster,0x1f,w[0x3a7b],0,0);
 }
 battle_wr16(w,0x3a3e,(uint16_t)(battle_rd16(w+0x3a3e)+1u));
 w[0x0e]=w[0x3a6c]=now;s->frame_count++;return monster>=0?MG_CLOCK_MONSTER_PREPARED:ready?MG_CLOCK_MENU_READY:MG_CLOCK_TICK;
}
int magitek_battle_clock_menu_frame(MagitekState *s){return battle_ready_frame(s,0);}
int magitek_battle_clock_prepare_frame(MagitekState *s){return battle_ready_frame(s,1);}

/* C2:4E66/4E77/4E84 ring storage. Guard a full ring rather than overwrite
 * unread entries. Actor is the original even WRAM offset (0..18). */
int magitek_battle_ring_push(MagitekState *s,unsigned kind,unsigned actor){
 if(!s||s->mode!=MG_MODE_BATTLE||kind>2||actor>18||(actor&1))return -1;
 uint8_t *w=s->wram;unsigned p=0x3a64+2*kind;uint8_t tail=w[p+1],next=(uint8_t)(tail+1);
 if(next==w[p])return -2;
 if(kind==0)mg_c2_queue_prepare(w,(uint8_t)actor);
 else if(kind==1)mg_c2_queue_execute(w,(uint8_t)actor);
 else mg_c2_queue_retaliate(w,(uint8_t)actor);
 return 0;
}
/* C2:0092/00AB and counterattack equivalent: skip invalidated entries.
 * Reject malformed actor offsets without changing the read pointer. */
int magitek_battle_ring_pop(MagitekState *s,unsigned kind,uint8_t *actor){
 if(!s||!actor||s->mode!=MG_MODE_BATTLE||kind>2)return -1;
 uint8_t *w=s->wram;unsigned p=0x3a64+2*kind;uint8_t head=w[p],tail=w[p+1];
 while(head!=tail){uint8_t v=w[0x3720+256*kind+head];head++;
  if(v&0x80)continue;
  if(v>18||(v&1))return -1;
  w[p]=head;*actor=v;return 1;
 }
 w[p]=head;return 0;
}
/* C2:4E54/4ECB/4EDF: normal action linked list in original RAM tables.
 * This primitive only stores already-resolved command, target and MP cost;
 * it does NOT resolve commands, charge MP, execute or trigger graphics. */
int magitek_battle_action_append(MagitekState *s,unsigned actor,uint8_t cmd,uint8_t attack,uint16_t targets,uint16_t mp){
 if(!s||s->mode!=MG_MODE_BATTLE||actor>=10||mp>255)return -1;
 uint8_t *w=s->wram;unsigned p=0x32cc+2*actor;int free_slot=-1,last=-1;
 for(int i=127;i>=0;i--)if(w[0x3184+i]&0x80){free_slot=i;break;}
 if(free_slot<0)return -2;
 unsigned v=w[p];
 if(!(v&0x80)){
  uint8_t seen[128]={0};
  for(;;){if(v>=128||seen[v]||w[0x3184+v]&0x80)return -1;seen[v]=1;
   unsigned next=w[0x3184+v];if(next==v){last=(int)v;break;}v=next;}
 }
 if(last<0)w[p]=(uint8_t)free_slot;else w[0x3184+last]=(uint8_t)free_slot;
 w[0x3184+free_slot]=(uint8_t)free_slot;
 unsigned y=2u*(unsigned)free_slot;w[0x3420+y]=cmd;w[0x3421+y]=attack;
 battle_wr16(w,0x3520+y,targets);w[0x3620+y]=(uint8_t)mp;return free_slot;
}
int magitek_battle_action_read(MagitekState *s,unsigned actor,MagitekPendingAction *out,uint16_t *mp,int consume){
 if(!s||!out||!mp||s->mode!=MG_MODE_BATTLE||actor>=10)return -1;
 uint8_t *w=s->wram;unsigned p=0x32cc+2*actor,v=w[p];if(v&0x80)return 0;
 unsigned next=w[0x3184+v];if(next&0x80)return -1;
 uint8_t seen[128]={0};unsigned k=v;
 for(;;){if(k>=128||seen[k]||w[0x3184+k]&0x80)return -1;seen[k]=1;unsigned link=w[0x3184+k];if(link==k)break;k=link;}
 unsigned y=2*v;out->actor=(uint8_t)actor;out->command=w[0x3420+y];out->attack=w[0x3421+y];out->targets=battle_rd16(w+0x3520+y);*mp=w[0x3620+y];
 if(consume){w[p]=(uint8_t)(next==v?255:next);w[0x3184+v]=255;}
 return 1;
}

/* C2:4B5A/4B65 battle RNG, distinct from field cursor. Caller must
 * provide verified USA 1.0 ROM; return bounded product high byte. */
int magitek_battle_random(MagitekState *s,const uint8_t *rom,size_t size,unsigned bound){
 if(!s||s->mode!=MG_MODE_BATTLE||bound<1||bound>256)return -1;
 const uint8_t *p=battle_data(rom,size,9,0xfd00u,256);if(!p)return -1;
 uint8_t i=(uint8_t)(s->wram[0xbe]+1u);s->wram[0xbe]=i;return ((unsigned)p[i]*bound)>>8;
}
/* CF:8400 pointer table; CF:8700 script base, 0x3950-byte USA block.
 * Inspect first opcode only, never execute a conditional or script loop. */
int magitek_battle_ai_start(const uint8_t *rom,size_t size,unsigned monster,uint16_t *offset){
 if(monster>=384||!offset)return -1;
 const uint8_t *b=battle_data(rom,size,10,0xf8400u,384u*2u);if(!b)return -1;
 uint16_t p=battle_rd16(b+2*monster);if(p>=0x3950)return -1;*offset=p;return 0;
}
/* Single attack opcode or F0 random attack triplet. FE choice is no
 * action. Unknown opcode stops atomically; only RNG advances on F0. */
int magitek_battle_ai_attack(MagitekState *s,const uint8_t *rom,size_t size,uint16_t *offset,uint8_t *attack){
 if(!s||s->mode!=MG_MODE_BATTLE||!offset||!attack||*offset>=0x3950)return -1;
 const uint8_t *b=battle_data(rom,size,11,0xf8700u,0x3950u);if(!b)return -1;
 unsigned p=*offset;uint8_t op=b[p];
 if(op<0xf0){*attack=op;*offset=(uint16_t)(p+1);return 1;}
 if(op!=0xf0)return 0;
 if(p+4>0x3950)return -1;
 for(unsigned j=1;j<=3;j++)if(b[p+j]>=0xf0&&b[p+j]!=0xfe)return -1;
 int j=magitek_battle_random(s,rom,size,3);if(j<0)return -1;*attack=b[p+1+(unsigned)j];*offset=(uint16_t)(p+4);return *attack==0xfe?2:1;
}

/* C2 RandBit: uniform selection among set bits, one original RNG call.
 * Mask must have been validated by the caller; no retarget/status checks. */
int magitek_battle_rand_target(MagitekState *s,const uint8_t *rom,size_t size,uint16_t mask,uint16_t *target){
 if(!s||s->mode!=MG_MODE_BATTLE||!target||!battle_data(rom,size,9,0xfd00u,256))return -1;
 if(!mask){*target=0;return 0;}
 unsigned count=0;for(unsigned i=0;i<16;i++)if(mask&(1u<<i))count++;
 int selected=magitek_battle_random(s,rom,size,count);if(selected<0)return -1;
 for(unsigned i=0;i<16;i++)if(mask&(1u<<i)){if(!selected--){*target=(uint16_t)(1u<<i);return 1;}}
 return -1;
}
/* C2:2BA6-2C1F ordinary monster physical base damage. 'scaled' means
 * the extra 1.75x power branch is taken, not the normal fight branch.
 * Intermediate product is truncated to 16 bits before the second
 * Mult24, matching the original. No status or other modifiers. */
uint16_t magitek_monster_physical_base(uint8_t level,uint8_t power,uint8_t strength,int scaled){
 uint32_t p=4u*power;
 if(scaled)p+=((p+(p>>1))>>1);
 uint16_t product=(uint16_t)((p+strength)*level);
 return (uint16_t)((product*level)>>8);
}
/* Isolated nonlethal HP reduction after a confirmed hit, C2:133D.
 * Reject lethal hits because SetStatus1/death side effects are not implemented. */
int magitek_battle_apply_nonlethal(MagitekState *s,unsigned target,uint16_t damage){
 if(!s||s->mode!=MG_MODE_BATTLE||target>=10||damage>9999)return -1;
 unsigned p=0x3bf4+2*target;uint16_t hp=battle_rd16(s->wram+p);
 if(!hp||damage>=hp)return -2;
 battle_wr16(s->wram,p,(uint16_t)(hp-damage));return 0;
}

/* C2:5A83-5C53, ordinary status-free clock counters only. Called on a
 * staged copy, so a timer expiry or active status effect can refuse atomically. */
static int ordinary_counters(MagitekState *s){
 uint8_t *w=s->wram;
 unsigned slot=w[0x3a91]&15u;
 w[0x3a91]++;
 if(slot>=10){
  if(slot==10&&w[0x2f43]<0x80)return 0; /* roulette */
  if(slot==15&&w[0x2f45])return 0; /* escape */
  if(slot==11){
   battle_wr16(w,0x3a44,(uint16_t)(battle_rd16(w+0x3a44)+1u));
   for(unsigned x=0;x<20;x+=2)if((w[0x3aa0+x]&1)&&!(w[0x3ee4+x]&0xc0))
    battle_wr16(w,0x3dc0+x,(uint16_t)(battle_rd16(w+0x3dc0+x)+1u));
  }
  return 1;
 }
 unsigned x=2*slot;
 if(!(w[0x3aa0+x]&1))return 1;
 unsigned sum=w[0x3adc+x]+w[0x3add+x];
 w[0x3adc+x]=(uint8_t)sum;
 if(sum<=255)return 1;
 if(w[0x3af1+x]||w[0x3f0c+x]||w[0x3f0d+x]||w[0x3cf9+x]||w[0x3b05+x]>=2||
    (w[0x3aa0+x]&0x10)||(w[0x3aa1+x]&0x10)||(w[0x3ee4+x]&~8u)||w[0x3ee5+x]||
    w[0x3ef8+x]||w[0x3ef9+x]||(w[0x3e4d+x]&0x40)||w[0x3358+x]<0x80||w[0x2f45])return 0;
 /* No poison, regen, seize, phantasm or timed status active. */
 if(w[0x3e4c+x]&0x10)w[0x3e4c+x]&=0xef;
 else if(w[0x3e4c+x]&8)w[0x3e4c+x]&=0xf7;
 w[0x3af0+x]++;
 unsigned dot=w[0x3af0+x]&7u;
 if(dot==2)w[0x3e4c+x]|=0x10;
 else if(dot==0||dot==4)w[0x3e4c+x]|=8;
 return 1;
}

/* GD130: bounded projection of an ordinary enemy Fight action through
 * C2:1193, 00F9, 02DC, 1B22, 03E4, 161B, 3292, 220D, 0C9E, 133D.
 * All work is transactional; unsupported conditions leave the state intact.
 * Supports ordinary first-turn single/F0 attacks plus a bounded GD170
 * false-level-conditional path. No scripted specials, status damage,
 * counters, cover, or graphics aftermath. The extended entry point opts
 * into bounded miss/critical/KO handling; the original ABI remains strict.
 * The resulting state is a partial mid-action projection, NOT a full frame. */
static int monster_hit_frame(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out,int extended){
 if(!s||!out||s->mode!=MG_MODE_BATTLE||!battle_data(rom,size,9,0xfd00u,256)||!battle_data(rom,size,10,0xf8400u,768)||!battle_data(rom,size,11,0xf8700u,0x3950u))return -1;
 MagitekState stage=*s;
 uint8_t *w=stage.wram;
 MagitekPhysicalHit result={0};
 /* Standard battle, no pause, quick/immediate/counter action or unusual targeting. */
 if(w[0x201f]||w[0x3a97]||w[0x2f45]||w[0x3a40]||w[0x3a46]&2u||
    w[0x3400]!=255||w[0x3404]!=255||w[0x3406]!=255||w[0x3407]!=255||w[0x340a]!=255||
    w[0x2f41]&w[0x3a8f]||battle_rd16(w+0x3a36)||battle_rd16(w+0x3f2c))return 0;
 unsigned q=w[0x3a6a];
 if(q>24||(q&7)||!(w[0x2bae + q]&0x80))return 0;
 /* GD170: C2:00AB prioritizes the already populated execution ring.
  * Preparation and retaliation still take priority; never bypass them. */
 if(w[0x3a64]!=w[0x3a65]||w[0x3a68]!=w[0x3a69])return 0;
 int queued_mode=w[0x3a66]!=w[0x3a67];
 int attacker=-1;
 if(queued_mode){
  uint8_t actor;
  if(magitek_battle_ring_pop(&stage,1,&actor)!=1||actor<8)return 0;
  attacker=actor/2;
  if(w[0x3aa0+actor]!=0x29||w[0x3aa1+actor]!=1)return 0;
 }else for(unsigned i=0;i<10;i++){
  unsigned x=i*2;
  if(w[0x32cc+x]&0x80)continue;
  if(i<4||attacker>=0||w[0x3aa0+x]!=9||w[0x3aa1+x]!=1)return 0;
  attacker=(int)i;
 }
 if(attacker<0)return 0;
 unsigned x=2u*(unsigned)attacker;
 if(w[0x322c+x]!=(queued_mode?255u:0u)||w[0x3ee4+x]||w[0x3ee5+x]||w[0x3ef8+x]||w[0x3ef9+x]||
    w[0x3c44+x]||w[0x3c45+x]||w[0x3c58+x]||w[0x3c59+x]||w[0x3b90+x]||w[0x3cbc+x]||
    w[0x3b69+x]||w[0x3395+x]<0x80||w[0x32b9+x]<0x80||w[0x3359+x]<0x80||
    !(w[0x3205+x]&4)||w[0x3240+x]!=255||battle_rd16(w+0x3d0c+x))return 0;
 MagitekPendingAction act;uint16_t mp;
 if(magitek_battle_action_read(&stage,(unsigned)attacker,&act,&mp,0)!=1||act.command!=0x1f||act.targets||mp)return 0;
 unsigned pending=w[0x32cc+x];
 if(w[0x3184+pending]!=pending)return 0;
 /* One normal time tick; the prepared enemy is excluded from gauge addition.
  * Use existing clock primitive to project the other gauges, then apply the
  * original advance-wait action. A second ready actor is not supported here. */
 if(queued_mode){
  /* Graphics WAIT_FRAME can be an idle or ATB tick before ExecAction. */
  int rc=magitek_battle_animation_clock_frame(&stage,2,-1);
  if(rc!=MG_CLOCK_IDLE&&rc!=MG_CLOCK_TICK)return 0;
  /* A newly queued preparation/retaliation must run first. */
  if(w[0x3a64]!=w[0x3a65]||w[0x3a68]!=w[0x3a69])return 0;
  w[0xb0]&=(uint8_t)~0x20u;
 }else{
  if(!ordinary_counters(&stage))return 0;
  w[0x3aa0+x]&=0xfe;
  if(battle_ready_frame(&stage,0)!=MG_CLOCK_TICK)return 0;
  w[0x3aa0+x]=9;
  unsigned wait=(unsigned)battle_rd16(w+0x3ab4+x)+(battle_rd16(w+0x3ac8+x)>>1);
  if(wait>65535u)return 0;
  battle_wr16(w,0x3ab4+x,(uint16_t)wait);
  w[0x322c+x]=255;w[0x3aa0+x]|=0x20;
  uint8_t queued;
  if(magitek_battle_ring_push(&stage,1,x)||magitek_battle_ring_pop(&stage,1,&queued)!=1||queued!=x)return 0;
 }
 /* Consume placeholder and interpret the first AI turn from ROM. */
 if(magitek_battle_action_read(&stage,(unsigned)attacker,&act,&mp,1)!=1)return 0;
 uint16_t script;
 unsigned monster=battle_rd16(w+0x33a8+x);
 if(magitek_battle_ai_start(rom,size,monster,&script)||script!=battle_rd16(w+0x3254+x))return 0;
 uint8_t attack,initial_rng=w[0xbe];
 /* C2:5937/5917/5A4D ordinary enemy retarget to present, valid party. */
 uint16_t mask=(uint16_t)(0xfu&w[0x3403]&w[0x3408]&w[0x3a78]);
 for(unsigned i=0;i<4;i++){
  unsigned y=2*i;
  if(!(w[0x3aa0+y]&1)||(w[0x3ee4+y]&0xc2)||(w[0x3ef9+y]&0x20))mask&=(uint16_t)~(1u<<i);
 }
 /* GD170: FC 0F 44 nn (level of random present character >= nn).
  * Evaluate the condition's own RandBit. A false condition skips the
  * block by command lengths, not by scanning operand bytes for FE.
  * True and nested blocks remain unsupported. */
 const uint8_t *ai=battle_data(rom,size,11,0xf8700u,0x3950u);if(!ai)return -1;
 if(script<0x3950u&&ai[script]==0xfc){
  if(script+4u>0x3950u||ai[script+1]!=0x0f||ai[script+2]!=0x44)return 0;
  uint16_t condition_target;
  if(magitek_battle_rand_target(&stage,rom,size,mask,&condition_target)!=1)return 0;
  unsigned i=0;while(i<4&&condition_target!=(1u<<i))i++;
  if(i>=4||w[0x3b18+2*i]>=ai[script+3])return 0;
  static const uint8_t sizes[16]={4,2,4,3,4,4,4,2,3,4,4,3,4,1,1,1};
  unsigned p=script+4u;
  while(p<0x3950u&&ai[p]!=0xfe){
   if(ai[p]==0xfc||ai[p]==0xff)return 0;
   p+=ai[p]<0xf0?1u:sizes[ai[p]-0xf0];
  }
  if(p+1u>=0x3950u)return 0;
  script=(uint16_t)(p+1u);
 }
 if(magitek_battle_ai_attack(&stage,rom,size,&script,&attack)!=1||attack!=0xee||script>=0x3950||ai[script]!=0xff)return 0;
 uint16_t target;
 if(magitek_battle_rand_target(&stage,rom,size,mask,&target)!=1)return 0;
 unsigned slot=0;while(slot<4&&target!=(1u<<slot))slot++;
 if(slot>=4)return 0;
 unsigned y=slot*2;
 /* No status modifiers, defense stance, cover, weapons/special effects or retaliation.
  * Status1 Magitek bit 0x08 is ordinary for this path. */
 if((w[0x3ee4+y]&~8u)||w[0x3ee5+y]||w[0x3ef8+y]||w[0x3ef9+y]||
    (w[0x3aa1+y]&0x22)||w[0x3c58+y]||w[0x3c59+y]||w[0x3e4c+y]&1u||
    w[0x336c+y]<0x80||w[0x32b9+y]<0x80||w[0x3269+y]<0x80||w[0x32e0+y]&0x80)return 0;
 /* AI CreateNormalAction and InitPlayerAction; queue storage is reused. */
 w[0x322c+x]=254; /* C2:03E4 saturates 0xff+0x10 to 0xfe. */
 if(magitek_battle_action_append(&stage,(unsigned)attacker,0,attack,target,0)<0)return 0;
 if(magitek_battle_action_read(&stage,(unsigned)attacker,&act,&mp,1)!=1||act.command||act.attack!=attack||act.targets!=target||mp)return 0;
 w[0x3aa0+x]=(uint8_t)((w[0x3aa0+x]&0xd7)|0x40);w[0x3204+x]|=4;w[0x3205+x]|=0x80;
 /* ChooseTarget is called again for the single valid target, including its RNG draw. */
 uint16_t actual;
 if(magitek_battle_rand_target(&stage,rom,size,target,&actual)!=1||actual!=target)return 0;
 /* C2:220D/233F: the ordinary physical path clears carry through LSR
  * on Retort and therefore uses inverted MAGIC evasion, the USA 1.0 bug.
  * The hit roll is a bounded RandA(100); the normal critical draw is Rand. */
 if(w[0x3b7c+x]==255||!w[0x3b68+x])return 0;
 unsigned rate=((unsigned)w[0x3b7c+x]*w[0x3b55+y])>>8;
 int hit=magitek_battle_random(&stage,rom,size,100);
 if(hit<0)return 0;
 int missed=(unsigned)hit>=rate;
 /* C2:22D1 sets B2.1 on an ordinary miss, so C2:33F2 skips
  * both the critical roll and per-target damage calculation. A non-Magitek
  * character can invoke the separate block-animation selection at 22B5;
  * do not claim that path without implementing its RNG/graphics behavior. */
 if(missed&&(!extended||!(w[0x3ee4+y]&8)))return 0;
 int crit=255,variance=255;
 uint16_t base=magitek_monster_physical_base(w[0x3b18+x],w[0x3b68+x],w[0x3b2c+x],0);
 uint16_t damage=0,hp=battle_rd16(w+0x3bf4+y);
 if(!hp)return 0;
 if(!missed){
  crit=magitek_battle_random(&stage,rom,size,256);
  if(crit<0||(!extended&&crit<8))return 0;
  /* C2:340C increments BC twice, then ApplyDmgMult at 370B
   * adds floor(base/2) twice (not simply base*2 for odd base).
   * The multiplier is applied before the random variance and defense. */
  unsigned modified=base;
  if(crit<8){modified+=2u*(base>>1);if(modified>65535u)modified=65535u;}
  variance=magitek_battle_random(&stage,rom,size,256);
  if(variance<0)return 0;
  damage=magitek_damage_defense(magitek_damage_variance((uint16_t)modified,(uint8_t)variance),w[0x3bb8+y]);
  if(damage>9999){if(!extended)return 0;damage=9999;}
  if(damage<hp){
   /* Near-fatal status transitions have additional update-status effects.
    * Keep the opt-in projection bounded until that transition is integrated. */
   if(extended&&hp-damage<=(battle_rd16(w+0x3c1c+y)>>3))return 0;
   if(magitek_battle_apply_nonlethal(&stage,slot,damage))return 0;
  }
  else {
   /* C2:1390, 450D, 4600/460B, 46A9. Restrict KO projection to
    * a present ordinary character with no queued actions, pending statuses,
    * status immunities or unusual status/character flags. The cleanup of
    * dead combatants is a later stage, not implemented by this function. */
   if(!extended||w[0x3aa0+y]!=0x8f||w[0x3aa1+y]||w[0x3204+y]||
      w[0x32cc+y]!=255||w[0x32cd+y]!=255||!(w[0x32df+y]&0x80)||
      battle_rd16(w+0x3018+y)!=target||battle_rd16(w+0x331c+y)!=65535u||
      battle_rd16(w+0x3dd4+y)||battle_rd16(w+0x3de8+y)||
      battle_rd16(w+0x3dfc+y)||battle_rd16(w+0x3e10+y)||
      battle_rd16(w+0x3e4c+y)||battle_rd16(w+0x3e74+y)||
      w[0x3ed8+y]==0x0e||w[0x3a89])return 0;
   battle_wr16(w,0x3bf4+y,0);
   w[0x3e60+y]=(uint8_t)(w[0x3ee4+y]|0x80u);
   w[0x3e61+y]=2; /* graphics shadow includes near-fatal before wound clears it */
   w[0x3ee4+y]|=0x80;w[0x3aa0+y]&=0x7f;w[0x3204+y]|=0x40;
   battle_wr16(w,0x3a56,(uint16_t)(battle_rd16(w+0x3a56)|target));
  }
 }
 /* Persistent command/target records and first damage application, not graphics. */
 w[0x3a7a]=w[0x3a7c]=0;w[0x3a7b]=w[0x3a7d]=attack;
 battle_wr16(w,0x3a30,target);battle_wr16(w,0x3a4e,target);w[0x3ec9]=1;
 w[0x3a82]=w[0x3a83]=255;w[0x3a4c]=0;
 if(extended){
  battle_wr16(w,0x3a5a,missed?target:0);
  if(missed)w[0x3a89]=0;
 }
 if(!missed){
  w[0x327c+y]=w[0x3290+y]=w[0x32a5+y]=(uint8_t)x;
  w[0x3d48+y]=w[0x3d5d+y]=0;w[0x32e0+y]=(uint8_t)(0x80|((unsigned)attacker));
 }
 result.targets=target;result.base_damage=base;result.damage=damage;result.hp_before=hp;result.hp_after=battle_rd16(w+0x3bf4+y);
 result.actor=(uint8_t)attacker;result.attack=attack;result.hit_rate=(uint8_t)rate;result.hit_roll=(uint8_t)hit;result.critical_roll=(uint8_t)crit;result.variance_roll=(uint8_t)variance;result.rng_calls=(uint8_t)(w[0xbe]-initial_rng);
 *s=stage;*out=result;return 1;
}

int magitek_battle_monster_hit_frame(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out){
 return monster_hit_frame(s,rom,size,out,0);
}
/* Opt-in GD190: an ordinary miss (Magitek target), critical or bounded
 * lethal hit. Damage=0 means miss; rolls not consumed are 255. A successful
 * lethal projection still requires a separate KO/queue cleanup phase. */
int magitek_battle_monster_hit_frame_ex(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out){
 return monster_hit_frame(s,rom,size,out,1);
}

/* Stable no-input battle loop (after the intro/menu graphic setup). The
 * caller must stop at MG_CLOCK_PHYSICAL_HIT, a mid-action state. Do not use
 * this API to guess durations of graphical or asynchronous actions. */
static int ordinary_frame(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out,int extended){
 if(!s||!out||s->mode!=MG_MODE_BATTLE||!battle_data(rom,size,9,0xfd00u,256)||!battle_data(rom,size,10,0xf8400u,768)||!battle_data(rom,size,11,0xf8700u,0x3950u))return MG_CLOCK_INVALID;
 const uint8_t *w=s->wram;
 if(w[0x3400]!=255||w[0x3402]!=255||w[0x3404]!=255||w[0x3406]!=255||w[0x3407]!=255||w[0x340a]!=255||
    w[0x3a58]||w[0x2f45]||w[0x3a97]||w[0x201f]||w[0x3a40]||w[0x2f41]&w[0x3a8f])return MG_CLOCK_SPECIAL;
 for(unsigned x=0;x<20;x+=2){
  if(!(w[0x3aa0+x]&1))continue;
  if((w[0x3aa0+x]&0x50)||(w[0x3aa1+x]&0xd0)||(w[0x3ee4+x]&~8u)||w[0x3ee5+x]||w[0x3ef8+x]||w[0x3ef9+x])return MG_CLOCK_SPECIAL;
 }
 /* GD190: the free-loop dispatcher selects pending preparation itself,
  * following C2:0092 priority, rather than requiring a frame-number cue.
  * Renderer ownership is still a caller responsibility. Simultaneously
  * nonempty preparation/execution rings remain outside this helper. */
 if(extended&&w[0x3a64]!=w[0x3a65]){
  unsigned q=w[0x3a6a];
  if(q>24u||(q&7u))return MG_CLOCK_INVALID;
  if(!(w[0x2bae + q]&0x80)||w[0x3a66]!=w[0x3a67]||w[0x3a68]!=w[0x3a69])return MG_CLOCK_ACTION;
  return magitek_battle_resume_preparation(s);
 }
 MagitekState stage=*s;
 int rc=battle_ready_frame(&stage,1);
 if(rc==MG_CLOCK_SPECIAL||rc==MG_CLOCK_ACTION){
  return monster_hit_frame(s,rom,size,out,extended)==1?MG_CLOCK_PHYSICAL_HIT:rc;
 }
 if(rc!=MG_CLOCK_IDLE&&rc!=MG_CLOCK_TICK&&rc!=MG_CLOCK_MENU_READY&&rc!=MG_CLOCK_MONSTER_PREPARED)return rc;
 if(rc!=MG_CLOCK_IDLE){
  if(!ordinary_counters(&stage))return MG_CLOCK_SPECIAL;
 }
 /* The free loop has resumed after the renderer releases it. C2:006F
  * clears the ordinary monster-name update flag before dispatch. No
  * renderer work is emulated here; caller must own the release boundary. */
 if(extended)stage.wram[0xb0]&=0xdf;
 stage.wram[0xbe]++; /* BattleLoop C2:0019, exactly once per free loop. */
 *s=stage;return rc;
}

int magitek_battle_ordinary_frame(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out){
 return ordinary_frame(s,rom,size,out,0);
}
int magitek_battle_ordinary_frame_ex(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out){
 return ordinary_frame(s,rom,size,out,1);
}

/* GD130: ordinary post-animation action cleanup, C2:083F, 08C6 and
 * 01A6-01C6. The caller supplies the real animation-complete signal.
 * No clock or RNG advances here; no graphics or new action processing.
 * Refuse active status effects, pending counters and unusual aftermath. */
int magitek_battle_finish_ordinary_hit(MagitekState *s,unsigned actor){
 if(!s||s->mode!=MG_MODE_BATTLE||actor<4||actor>=10)return -1;
 uint8_t *w=s->wram;unsigned x=2*actor;
 if(w[0x3aa0+x]!=0x41||w[0x3204+x]!=4||w[0x32cc+x]!=255||w[0x322c+x]!=254||
    w[0x3400]!=255||w[0x3404]!=255||w[0x3406]!=255||w[0x3407]!=255||w[0x340a]!=255||
    w[0x3a68]!=w[0x3a69]||w[0x3a46]&0x10||w[0x3a7c]!=0||w[0x3a7d]!=0xee)return 0;
 for(unsigned y=0;y<20;y+=2){
  if(!(w[0x3aa0+y]&1))continue;
  if((w[0x3aa0+y]&0x10)||((w[0x3aa0+y]&0x40)&&y!=x)||(w[0x3aa1+y]&0xd0)||
     (w[0x3ee4+y]&~8u)||w[0x3ee5+y]||w[0x3ef8+y]||w[0x3ef9+y]||
     (y!=x&&w[0x3204+y])||w[0x32cd+y]!=255||w[0x32b9+y]<0x80||w[0x3359+y]<0x80)return 0;
 }
 /* AfterAction2 clears retaliation MSBs and handles the ordinary psyche bit. */
 for(unsigned y=0;y<20;y+=2)if(w[0x3aa0+y]&1)w[0x32e0+y]&=0x7f;
 w[0x3204+x]=0;w[0x3aa0+x]&=0xbf;
 /* EndAction: restart only a stopped gauge, retaining its fractional low byte. */
 if(!w[0x3219+x])w[0x3219+x]=1;
 w[0x322c+x]=255;w[0x3ab5+x]=0;w[0xb0]=(uint8_t)((w[0xb0]|0x20)&0x7f);
 return 1;
}

/* GD150: clock while the battle renderer owns execution. The caller supplies
 * the minimum elapsed interval (2 ordinary; longer during graphics handoff)
 * and explicit renderer completion. No action dispatch or RNG in this path.
 * Transactional, rejects special status/command paths. */
int magitek_battle_animation_clock_frame(MagitekState *s,unsigned interval,int finish_actor){
 if(interval>8)return MG_CLOCK_INVALID;
 return magitek_battle_animation_clock_frame_ex(s,interval,finish_actor);
}
/* GD170: retain old ABI contract, permit longer renderer stalls explicitly.
 * The real elapsed 8-bit counter remains authoritative. */
int magitek_battle_animation_clock_frame_ex(MagitekState *s,unsigned interval,int finish_actor){
 if(!s||s->mode!=MG_MODE_BATTLE||interval<2||interval>255||finish_actor < -1||finish_actor>=10)return MG_CLOCK_INVALID;
 MagitekState stage=*s;uint8_t *w=stage.wram;
 uint8_t now=(uint8_t)(w[0xe]+1u);
 if(w[0x2f45]||w[0x3a97]||w[0x201f]||w[0x3a40]||(w[0x2f41]&w[0x3a8f]))return MG_CLOCK_SPECIAL;
 w[0xe]=now;stage.frame_count++;
 int rc=MG_CLOCK_IDLE;
 if((uint8_t)(now-w[0x3a6c])>=interval){
  if(!ordinary_counters(&stage))return MG_CLOCK_SPECIAL;
  for(int i=9;i>=0;i--){
   unsigned x=2u*(unsigned)i;uint8_t f=w[0x3aa0+x];
   if(!(f&1)||x==w[0x33f8]||((f>>1)&0x3a))continue;
   if(x==w[0x3ee2])return MG_CLOCK_SPECIAL;
   if(f&8){
    unsigned wait=battle_rd16(w+0x3ab4+x)+(battle_rd16(w+0x3ac8+x)>>1);
    unsigned duration=w[0x322c+x];
    if(duration==255){
     if(!(w[0x32cc+x]&0x80)||wait>=0xff00u)return MG_CLOCK_SPECIAL;
    }else{
     /* C2:1193-11B4: prepared ordinary monster action may reach its
      * advance-wait threshold while another animation owns the loop. */
     MagitekPendingAction pending;uint16_t mp;
     if(i<4){if(magitek_battle_player_wait_tick(&stage,(unsigned)i)<0)return MG_CLOCK_SPECIAL;continue;}
     if(f!=9||w[0x3aa1+x]!=1||magitek_battle_action_read(&stage,(unsigned)i,&pending,&mp,0)!=1||pending.command!=0x1f||pending.targets||mp)return MG_CLOCK_SPECIAL;
     if(wait>65535u||(wait>>8)>=duration){
      if(magitek_battle_ring_push(&stage,1,x))return MG_CLOCK_SPECIAL;
      w[0x322c+x]=255;w[0x3aa0+x]|=0x20;
     }
    }
    battle_wr16(w,0x3ab4+x,(uint16_t)wait);continue;
   }
   uint16_t gauge=battle_rd16(w+0x3218+x);if(!(gauge>>8))continue;
   if(magitek_atb_add(gauge,battle_rd16(w+0x3ac8+x),&gauge)){
    if(i<4||f!=1||!(w[0x32cc+x]&0x80)||magitek_battle_ring_push(&stage,0,x))return MG_CLOCK_READY;
    w[0x3ab5+x]=0;w[0x322c+x]=255;w[0x3aa0+x]|=8;
   }
   battle_wr16(w,0x3218+x,gauge);
  }
  battle_wr16(w,0x3a3e,(uint16_t)(battle_rd16(w+0x3a3e)+1u));w[0x3a6c]=now;rc=MG_CLOCK_TICK;
 }
 if(finish_actor>=0&&magitek_battle_finish_ordinary_hit(&stage,(unsigned)finish_actor)!=1)return MG_CLOCK_SPECIAL;
 *s=stage;return rc;
}

/* Consume an ordinary monster preparation after graphics release. Clock
 * still runs, then free battle loop advances RNG once. */
int magitek_battle_resume_preparation(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE)return MG_CLOCK_INVALID;
 MagitekState stage=*s;uint8_t *w=stage.wram;uint8_t x;
 if(w[0x3a66]!=w[0x3a67]||w[0x3a68]!=w[0x3a69]||magitek_battle_ring_pop(&stage,0,&x)!=1||x<8||w[0x3aa0+x]!=9||!(w[0x32cc+x]&0x80))return MG_CLOCK_SPECIAL;
 int rc=magitek_battle_animation_clock_frame(&stage,2,-1);
 if(rc!=MG_CLOCK_IDLE&&rc!=MG_CLOCK_TICK)return rc;
 w[0x3aa1+x]=(uint8_t)((w[0x3aa1+x]&0x7c)|1);w[0x322c+x]=0;
 w[0x3e4c+x]&=0xfa;w[0xb8]=w[0xb9]=0;w[0x3a7a]=0x1f;w[0xb0]&=0xdf;
 if(magitek_battle_action_append(&stage,x/2,0x1f,w[0x3a7b],0,0)<0)return MG_CLOCK_SPECIAL;
 w[0xbe]++;*s=stage;return MG_CLOCK_MONSTER_PREPARED;
}

/* Renderer releases the action loop: one clock frame and one free-loop RNG
 * increment. Caller must supply a genuine completion signal. */
int magitek_battle_animation_release(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE)return MG_CLOCK_INVALID;
 MagitekState stage=*s;
 for(unsigned x=0;x<20;x+=2)if(stage.wram[0x3aa0+x]&0x40)return MG_CLOCK_SPECIAL;
 int rc=magitek_battle_animation_clock_frame(&stage,2,-1);
 if(rc!=MG_CLOCK_IDLE&&rc!=MG_CLOCK_TICK)return rc;
 stage.wram[0xbe]++;*s=stage;return rc;
}

/* GD170: D0 sprite animation control subset (C1:C653 frame loop and
 * animation command handlers). This is a single thread, not a PPU or
 * battle-renderer handoff. Movement is represented as relative coordinates. */
/* Legacy caller-verified ROM keeps its full D0 bank for diagnostic callers.
 * MGAS exposes only the script interval, never treats properties as opcodes. */
static const uint8_t *anim_view(const uint8_t *data,size_t size,size_t *n){
 if(!data)return NULL;
 if(size==0x300000u && !(data[0]=='M'&&data[1]=='G'&&data[2]=='A'&&data[3]=='S')){
  *n=0x10000u;return data+0x100000u;
 }
 const uint8_t *p=battle_data(data,size,13,0x100000u,0x7fb2u);
 if(p)*n=0x7fb2u;
 return p;
}
static int anim_start_view(MagitekAnimThread *t,const uint8_t *b,size_t n,uint16_t pc,unsigned monster,unsigned needs_step,unsigned magitek){
 if(!t||!b||(size_t)pc+2u>=n||monster>1||needs_step>1||magitek>1)return -1;
 MagitekAnimThread a={0};a.pc=(uint16_t)(pc+2);a.rate=(uint8_t)((b[pc]>>4)+1u);a.counter=1;a.active=1;
 a.monster=(uint8_t)monster;a.needs_step=(uint8_t)needs_step;a.magitek=(uint8_t)magitek;*t=a;return 0;
}
int magitek_anim_start(MagitekAnimThread *t,const uint8_t *rom,size_t size,uint16_t pc,unsigned monster,unsigned needs_step,unsigned magitek){
 size_t n=0;const uint8_t *b=anim_view(rom,size,&n);
 return anim_start_view(t,b,n,pc,monster,needs_step,magitek);
}
/* D1:EAD8 contains 660 little-endian D0 offsets; index lookup is
 * separate from effect ID selection (S3816, lines 1665–1696). */
int magitek_anim_start_index(MagitekAnimThread *t,const uint8_t *data,size_t size,unsigned index,unsigned monster,unsigned needs_step,unsigned magitek){
 if(index>=660u)return -1;
 const uint8_t *p=battle_data(data,size,18,0x11ead8u,660u*2u);if(!p)return -1;
 uint16_t pc=battle_rd16(p+2u*index);size_t n=0;
 const uint8_t *b=anim_view(data,size,&n);
 /* Indexed starts must always point into the real script interval. */
 if(n>0x7fb2u)n=0x7fb2u;
 return anim_start_view(t,b,n,pc,monster,needs_step,magitek);
}
typedef struct {
 MagitekSpriteTrack *track;MagitekSpriteEvent *events;size_t *used,cap;
 uint8_t slot,default_sfx;
} SpriteDispatch;
static int sprite_event(SpriteDispatch *d,uint8_t kind,uint8_t value,uint8_t pan){
 if(!d)return 1;
 if(*d->used>=d->cap)return 0;
 d->events[(*d->used)++]=(MagitekSpriteEvent){kind,d->slot,value,pan};return 1;
}
static int anim_step_dispatch(MagitekAnimThread *t,const uint8_t *b,size_t length,SpriteDispatch *d){
 if(!t||!b||t->active>1||t->monster>1||t->needs_step>1||t->magitek>1)return -1;
 if(!t->active)return 2;
 MagitekAnimThread a=*t;
 if(a.pc>=length)return -2;
 /* 8-bit DEC: rate zero represents 256 ticks, as in the original. */
 a.counter=(uint8_t)(a.counter-1u);if(a.counter){*t=a;return 0;}a.counter=a.rate;
 for(unsigned budget=0;budget<1024;budget++){
  unsigned p=a.pc;if(p>=length||p==65535u)return -2;unsigned op=b[p];
  unsigned next=p+1u, n=0;
  if(op<0x80u){
   if(d){if(!sprite_event(d,op==0x1f?MG_SPRITE_BLANK:MG_SPRITE_FRAME,(uint8_t)op,0))return -2;
    d->track->visible=(uint8_t)(op!=0x1f);}
   a.frame=(uint8_t)op;a.pc=(uint16_t)next;*t=a;return 1;
  }
  switch(op){
   case 0xff:
    if(a.call_active||a.loop_active||!sprite_event(d,MG_SPRITE_END,0,0))return -2;
    if(d)d->track->visible=0;
    a.active=0;*t=a;return 2;
   case 0x80:if(!d)return -2;n=2;break;
   case 0x90:case 0x99:case 0xf4:if(!d)return -2;n=1;break;
   case 0x81:n=2;break;case 0x83:case 0x84:case 0x86:case 0x89:case 0xc8:case 0xdb:n=1;break;
   case 0xbf:case 0xfa:n=2;break;case 0xf8:n=4;break;case 0xf9:n=3;break;
   case 0x8a:case 0xc0:break;default:return -2;
  }
  if(next+n>65535u||next+n>length)return -2;
  unsigned v=n?b[next]:0;unsigned dest=next+n;
  switch(op){
   /* C1:C9F7/CA09/CA17, F255, FC37, F30F. These handlers
    * require renderer context, so the legacy step API still refuses them. */
   case 0x80:
    if(v!=0x8c||!sprite_event(d,MG_SPRITE_SFX,b[next+1]?b[next+1]:d->default_sfx,0x80))return -2;
    break;
   case 0x90:if(v&~0x30u)return -2;d->track->priority=(uint8_t)v;break;
   case 0x99:if(v&~0x0eu)return -2;d->track->palette=(uint8_t)v;break;
   case 0xf4:d->track->back_sprite=(uint8_t)(v&1u);break;
   case 0x81:a.pose_left=b[next];a.pose_right=b[next+1];break;
   case 0x83:case 0x86:{
    /* Only the two forward/back encodings used by D0:7019/7040.
     * Other movement encodings have different semantics. */
    unsigned dir=v&0xe0u, distance=v&31u;
    if(dir!=0x60u&&dir!=0x80u)return -2;
    int32_t d=(int32_t)(distance+1u);if(dir==0x80u)d=-d;
    int32_t *x=op==0x83?&a.thread_x:&a.actor_x;
    if(*x>1000000||*x< -1000000)return -2;
    *x+=d;break;
   }
   case 0x84:a.rate=(uint8_t)v;break;
   case 0x89:if(a.loop_active)return -2;a.loop_active=1;a.loop_left=(uint16_t)v;a.loop_pc=(uint16_t)dest;break;
   case 0x8a:if(!a.loop_active)return -2;if(a.loop_left){a.loop_left--;dest=a.loop_pc;}else a.loop_active=0;break;
   case 0xbf:if(a.call_active)return -2;a.call_active=1;a.return_pc=(uint16_t)dest;dest=battle_rd16(b+next);break;
   case 0xc0:if(!a.call_active)return -2;a.call_active=0;dest=a.return_pc;break;
   case 0xc8:a.action=(uint8_t)v;break;
   case 0xdb:if(a.monster||a.needs_step)dest+=v;break;
   case 0xf8:dest=battle_rd16(b+next+(a.magitek?2u:0u));break;
   case 0xf9:if(b[next+1]||b[next+2])return -2;a.armor_action=(uint8_t)v;break;
   case 0xfa:dest=battle_rd16(b+next);break;
   default:return -2;
  }
  if(dest>65535u||dest>=length)return -2;
  a.pc=(uint16_t)dest;
 }
 return -2;
}

static int anim_step_view(MagitekAnimThread *t,const uint8_t *b,size_t length){
 return anim_step_dispatch(t,b,length,NULL);
}

int magitek_anim_step(MagitekAnimThread *t,const uint8_t *rom,size_t size){
 size_t n=0;const uint8_t *b=anim_view(rom,size,&n);
 return anim_step_view(t,b,n);
}

/* GD190: a scoped multi-thread sprite scheduler. One ordinary graphics
 * frame advances every active D0 thread and the battle clock once, without
 * a trace-derived interval, RNG draws, or inference of attack completion.
 * The D0 threads are only one subsystem: ending every thread is NOT a
 * genuine renderer release. The caller must dispatch other graphics work. */
int magitek_battle_anim_group_frame(MagitekState *s,MagitekAnimGroup *g,const uint8_t *rom,size_t size,MagitekAnimFrame *out){
 if(!s||!g||!out||s->mode!=MG_MODE_BATTLE)return MG_CLOCK_INVALID;
 size_t length=0;const uint8_t *b=anim_view(rom,size,&length);if(!b)return MG_CLOCK_INVALID;
 MagitekAnimGroup staged=*g;MagitekAnimFrame r={0};MagitekState battle=*s;
 unsigned before=0;
 for(unsigned i=0;i<MG_ANIM_GROUP_SLOTS;i++){
  MagitekAnimThread *t=&staged.threads[i];
  if(t->active>1)return MG_CLOCK_INVALID;
  if(!t->active)continue;
  unsigned bit=1u<<i;before|=bit;
  int rc=anim_step_view(t,b,length);
  if(rc<0)return rc==-1?MG_CLOCK_INVALID:MG_CLOCK_SPECIAL;
  if(rc==1)r.displayed_mask|=(uint8_t)bit;
  if(rc==2)r.ended_mask|=(uint8_t)bit;
  if(t->active)r.active_mask|=(uint8_t)bit;
 }
 if(!before)return MG_CLOCK_SPECIAL;
 int rc=magitek_battle_animation_clock_frame(&battle,2,-1);
 if(rc!=MG_CLOCK_IDLE&&rc!=MG_CLOCK_TICK)return rc;
 *s=battle;*g=staged;*out=r;return rc;
}

/* A separate sprite-only batch preserves ABI4 and the old eight-slot API.
 * All side effects are staged until the clock and every track have succeeded. */
int magitek_battle_sprite_frame(MagitekState *s,MagitekSpriteTrack *tracks,size_t count,
 const uint8_t *rom,size_t size,uint8_t default_sfx,MagitekSpriteEvent *out,size_t capacity,size_t *written){
 if(!s||!tracks||!written||(!out&&capacity)||!count||count>MG_SPRITE_TRACKS_MAX||
    capacity>MG_SPRITE_EVENTS_MAX||s->mode!=MG_MODE_BATTLE)return MG_CLOCK_INVALID;
 size_t length=0;const uint8_t *b=anim_view(rom,size,&length);if(!b)return MG_CLOCK_INVALID;
 MagitekSpriteTrack stage[MG_SPRITE_TRACKS_MAX];MagitekSpriteEvent events[MG_SPRITE_EVENTS_MAX];
 size_t used=0;unsigned active=0;MagitekState battle=*s;
 memcpy(stage,tracks,count*sizeof *tracks);
 for(size_t i=0;i<count;i++){
  MagitekSpriteTrack *t=&stage[i];
  if(t->thread.active>1||(t->palette&~0x0eu)||(t->priority&~0x30u)||t->back_sprite>1||t->visible>1)return MG_CLOCK_INVALID;
  if(!t->thread.active)continue;
  active++;
  SpriteDispatch d={t,events,&used,capacity,(uint8_t)i,default_sfx};
  int rc=anim_step_dispatch(&t->thread,b,length,&d);
  if(rc<0)return rc==-1?MG_CLOCK_INVALID:MG_CLOCK_SPECIAL;
 }
 if(!active)return MG_CLOCK_SPECIAL;
 int rc=magitek_battle_animation_clock_frame(&battle,2,-1);
 if(rc!=MG_CLOCK_IDLE&&rc!=MG_CLOCK_TICK)return rc;
 *s=battle;memcpy(tracks,stage,count*sizeof *tracks);
 if(used)memcpy(out,events,used*sizeof *out);
 *written=used;return rc;
}

/* GD210 — player input, USA 1.0. Sources KB v2.0 S3831:64-72,
 * S4419:11-16, 477-512, S4035:229-340, 465-654.
 * The API deliberately limits the frontend to single-target Fight and the
 * three offensive Magitek beams. Other commands need their own validation.
 * This is a command-buffer producer, not a graphical menu implementation. */
static int player_enemy_target(const uint8_t *w,uint16_t mask){
 if(!mask||(mask&(mask-1u))||(mask&~0x3f00u))return 0;
 unsigned i=0;while(!(mask&(0x100u<<i)))i++;
 unsigned x=8+2*i;
 return (w[0x3aa0+x]&1)&&battle_rd16(w+0x3bf4+x)&&
        !(w[0x3ee4+x]&0xc0)&&!(w[0x3ef9+x]&0x20)&&
        (battle_rd16(w+0x3a78)&mask)!=0;
}
static int player_input_kind(uint8_t cmd,uint8_t attack){
 return (cmd==0 && (attack==0xff||attack==0xee)) || (cmd==0x1d && attack<3);
}
int magitek_battle_player_submit(MagitekState *s,unsigned actor,uint8_t cmd,uint8_t attack,uint16_t targets){
 if(!s||s->mode!=MG_MODE_BATTLE||actor>=4)return -1;
 uint8_t *w=s->wram;unsigned x=actor*2;
 if(!player_input_kind(cmd,attack)||!player_enemy_target(w,targets))return 0;
 if(w[0x3aa0+x]!=0x8fu || !(w[0x32cc+x]&0x80)||
    (w[0x3ee4+x]&~8u)||w[0x3ee5+x]||w[0x3ef8+x]||w[0x3ef9+x]||
    !battle_rd16(w+0x3bf4+x))return 0;
 if((cmd==0x1d)!=((w[0x3ee4+x]&8)!=0))return 0;
 /* C1:6D56: producer uses low two bits of its monotonically wrapping cursor. */
 unsigned off=(w[0x7b80]&3u)*8u;
 for(unsigned p=0;p<32;p+=8)if(w[0x2bae + p]==actor)return 0;
 if(!(w[0x2bae + off]&0x80))return -2;
 uint8_t *p=w+0x2bae + off;
 p[1]=cmd;p[2]=attack;p[3]=(uint8_t)targets;p[4]=(uint8_t)(targets>>8);
 p[5]=255;p[6]=p[7]=0;p[0]=(uint8_t)actor;
 w[0x7b80]++;
 return 1;
}

/* C2:4D1F GetPlayerActions, bounded ordinary Fight/Magitek projection.
 * Consume all pending records in FIFO order, no RNG or clock side effects.
 * Targets may have changed after submission: preserve the buffer mask;
 * actual execution/retarget is not implemented here. Unsupported command or
 * malformed actor/list leaves the complete state unchanged. */
int magitek_battle_get_player_actions(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE)return -1;
 MagitekState stage=*s;uint8_t *w=stage.wram;
 unsigned q=w[0x3a6a];if(q>24||(q&7))return -1;
 int count=0;
 while(count<4){
  uint8_t *p=w+0x2bae + q;unsigned actor=p[0];
  if(actor&0x80)break;
  if(actor>=4)return -1;
  unsigned x=2*actor;uint8_t cmd=p[1],attack=p[2];uint16_t mask=battle_rd16(p+3);
  if(!player_input_kind(cmd,attack)||(mask&~0x3f0fu))return -2;
  if(w[0x3aa0+x]!=0x8fu||!(w[0x32cc+x]&0x80))return -2;
  if(magitek_battle_ring_push(&stage,0,x))return -2;
  w[0x3aa0+x]&=0x7b; p[0]=255;
  q=(q+8u)&0x18u;w[0x3a6a]=(uint8_t)q;
  if(cmd==0x1d)attack=(uint8_t)(attack+0x83u); /* C2:4E13, FIRST_MAGITEK */
  if((w[0x3ee4+x]&2u)||(w[0x3ee5+x]&0x20u))mask=0; /* FixPlayerCmd */
  w[0x3a7a]=cmd;w[0x3a7b]=attack;battle_wr16(w,0xb8,mask);
  w[0xb1]&=0xbf; /* GetMPCost consumes bit 6, ordinary commands cost zero. */
  if(magitek_battle_action_append(&stage,actor,cmd,attack,mask,0)<0)return -2;
  count++;
 }
 *s=stage;return count;
}

/* C2:2188/031C/03E4. Consume one ordinary player preparation. The graphics
 * command/parameter buffer and renderer handoff remain a separate task.
 * Keep the original explicitly selected target; refuse retarget paths. */
int magitek_battle_player_prepare(MagitekState *s,const uint8_t *rom,size_t size){
 if(!s||s->mode!=MG_MODE_BATTLE)return -1;
 const uint8_t *wait=battle_data(rom,size,12,0x2067bu,32);if(!wait)return -1;
 MagitekState stage=*s;uint8_t *w=stage.wram;uint8_t x;
 int rc=magitek_battle_ring_pop(&stage,0,&x);
 if(rc<=0)return rc;
 if(x>=8||w[0x3aa0+x]!=0x0b||w[0x3255+x]<0x80||
    (w[0x3ee4+x]&~8u)||w[0x3ee5+x]||w[0x3ef8+x]||w[0x3ef9+x])return -2;
 MagitekPendingAction a;uint16_t mp;
 if(magitek_battle_action_read(&stage,x/2,&a,&mp,0)!=1||mp||!player_enemy_target(w,a.targets))return -2;
 if(!((a.command==0&&(a.attack==0xff||a.attack==0xee))||
      (a.command==0x1d&&a.attack>=0x83&&a.attack<=0x85)))return -2;
 unsigned list=w[0x32cc+x];if(w[0x3184+list]!=list)return -2;
 w[0x3aa1+x]=(uint8_t)((w[0x3aa1+x]&0x7cu)|1u);
 w[0x3e4c+x]&=0xfa;w[0x3a4a]&=(uint8_t)~(1u<<(x/2));
 unsigned delay=w[0x322c+x]==255?0:w[0x322c+x];
 delay+=wait[a.command];w[0x322c+x]=(uint8_t)(delay>254?254:delay);
 w[0x3a7a]=a.command;w[0x3a7b]=a.attack;battle_wr16(w,0xb8,a.targets);
 if(a.command==0x1d)w[0x3410]=a.attack; /* InitTarget magic property path */
 /* C2:63C3 advances the graphics parameter buffer pointer 3A32.
  * That buffer is outside this projection, so do not alter its pointer. */
 *s=stage;return 1;
}

/* C2:1193: project a single prepared player's advance-wait tick, not a
 * video frame or graphical release. Full clock scheduler remains separate. */
int magitek_battle_player_wait_tick(MagitekState *s,unsigned actor){
 if(!s||s->mode!=MG_MODE_BATTLE||actor>=4)return -1;
 MagitekState stage=*s;uint8_t *w=stage.wram;unsigned x=2*actor;
 if(w[0x3aa0+x]!=0x0b||!(w[0x3aa1+x]&1)||w[0x322c+x]==255||
    (w[0x32cc+x]&0x80)||w[0x3ee4+x]&~8u||w[0x3ee5+x]||w[0x3ef8+x]||w[0x3ef9+x])return -2;
 unsigned wait=battle_rd16(w+0x3ab4+x)+(battle_rd16(w+0x3ac8+x)>>1);
 int ready=wait>65535u||(wait>>8)>=w[0x322c+x];
 if(ready){if(magitek_battle_ring_push(&stage,1,x))return -2;w[0x322c+x]=255;w[0x3aa0+x]|=0x20;}
 battle_wr16(w,0x3ab4+x,(uint16_t)wait);*s=stage;return ready;
}

/* GD210: ordinary single-weapon player base, S3414:609-680. */
uint16_t magitek_player_physical_base(uint8_t level,uint8_t power,uint8_t vigor){
 uint16_t product=(uint16_t)(((unsigned)power+vigor)*level);
 uint16_t term=(uint16_t)(((uint32_t)product*level)>>8);
 return (uint16_t)(term+((uint16_t)(2u*power+term)>>1));
}
/* Opt-in single-target, single-weapon, nonlethal ordinary Fight. No
 * graphics, special weapons, misses, criticals, death or retargeting.
 * Sources S3414, S3567, S3825, S3571; transactional unsupported boundary. */
static int player_hit_frame(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out,int extended){
 if(!s||!out||s->mode!=MG_MODE_BATTLE||!battle_data(rom,size,9,0xfd00u,256))return -1;
 MagitekState stage=*s;uint8_t *w=stage.wram;MagitekPhysicalHit r={0};uint8_t x;
 if(w[0x3a64]!=w[0x3a65]||w[0x3a68]!=w[0x3a69]||w[0x3a66]==w[0x3a67])return 0;
 unsigned q=w[0x3a6a];if(q>24||(q&7)||!(w[0x2bae + q]&0x80))return 0;
 for(unsigned i=0;i<20;i+=2)if(w[0x3aa0+i]&0x40)return 0;
 int rc=magitek_battle_animation_clock_frame_ex(&stage,2,-1);
 if(rc!=MG_CLOCK_IDLE&&rc!=MG_CLOCK_TICK)return 0;
 if(magitek_battle_ring_pop(&stage,1,&x)!=1||x>=8||w[0x3aa0+x]!=0x2b||w[0x3aa1+x]!=1||w[0x322c+x]!=255)return 0;
 if(w[0x3ee4+x]||w[0x3ee5+x]||w[0x3ef8+x]||w[0x3ef9+x]||w[0x3b69+x]||w[0x3b90+x]||w[0x3ba4+x]&0x40||w[0x3cbc+x]&0xf0||w[0x3d34+x]||w[0x3c44+x]||w[0x3c58+x])return 0;
 MagitekPendingAction a;uint16_t mp;if(magitek_battle_action_read(&stage,x/2,&a,&mp,0)!=1||a.command||a.attack!=255||mp||!player_enemy_target(w,a.targets))return 0;
 unsigned list=w[0x32cc+x];if(w[0x3184+list]!=list)return 0;
 unsigned slot=4;while(!(a.targets&(1u<<(slot+4))))slot++;unsigned y=2*slot;
 if(w[0x3aa1+y]||w[0x3ee4+y]||w[0x3ee5+y]||w[0x3ef8+y]||w[0x3ef9+y]||w[0x3c58+y]||w[0x32e0+y]&0x80)return 0;
 unsigned initial=w[0xbe];uint16_t actual;
 if(magitek_battle_rand_target(&stage,rom,size,a.targets,&actual)!=1||actual!=a.targets)return 0;
 unsigned rate=((unsigned)w[0x3b7c+x]*w[0x3b55+y])>>8;
 int hit=magitek_battle_random(&stage,rom,size,100);if(hit<0||(unsigned)hit>=rate)return 0;
 int crit=magitek_battle_random(&stage,rom,size,256);if(crit<8)return 0;
 int variance=magitek_battle_random(&stage,rom,size,256);if(variance<0)return 0;
 uint16_t base=magitek_player_physical_base(w[0x3b18+x],w[0x3b68+x],w[0x3b2c+x]);
 uint16_t damage=magitek_damage_defense(magitek_damage_variance(base,(uint8_t)variance),w[0x3bb8+y]);uint16_t hp=battle_rd16(w+0x3bf4+y);
 if(damage>=hp){
  /* Narrow ordinary KO projection: no other status, action, retaliation,
   * immunity or jump. Real graphics and AfterAction remain separate. */
  if(!extended||!hp||damage>9999||w[0x3aa0+y]!=1||w[0x3204+y]||
     w[0x32cd+y]!=255||battle_rd16(w+0x3268+y)!=65535u||
     battle_rd16(w+0x3018+y)!=a.targets||battle_rd16(w+0x331c+y)!=65535u||
     battle_rd16(w+0x3dd4+y)||battle_rd16(w+0x3de8+y)||battle_rd16(w+0x3dfc+y)||
     battle_rd16(w+0x3e10+y)||battle_rd16(w+0x3e4c+y)||battle_rd16(w+0x3e74+y)||
     (battle_rd16(w+0x3f2c)&a.targets)||(battle_rd16(w+0x2f4e)&a.targets)||w[0x3a89])return 0;
  if(w[0x32cc+y]!=255){MagitekState check=stage;if(magitek_battle_remove_monster_actions(&check,slot)!=1)return 0;}
  battle_wr16(w,0x3bf4+y,0);w[0x3e60+y]=0x80;w[0x3e61+y]=2;
  w[0x3ee4+y]=0x80;w[0x3204+y]=0x40;
  battle_wr16(w,0x3a56,(uint16_t)(battle_rd16(w+0x3a56)|a.targets));
 }else if(hp-damage<=(battle_rd16(w+0x3c1c+y)>>3)||magitek_battle_apply_nonlethal(&stage,slot,damage))return 0;
 if(magitek_battle_action_read(&stage,x/2,&a,&mp,1)!=1)return 0;
 w[0x3aa0+x]=(uint8_t)((w[0x3aa0+x]&0xd7)|0x40);w[0x3204+x]|=4;w[0x3205+x]|=0x80;
 w[0x3a7c]=0;w[0x3a7d]=a.attack;battle_wr16(w,0x3a30,a.targets);battle_wr16(w,0x3a4e,a.targets);w[0x3ec9]=1;
 w[0x3a82]=w[0x3a83]=255;w[0x3a4c]=0;battle_wr16(w,0x3a5a,0);
 w[0x327c+y]=w[0x3290+y]=w[0x32a5+y]=x;w[0x32e0+y]=(uint8_t)(0x80|x/2);w[0x3d48+y]=w[0x3d5d+y]=0;
 r.actor=x/2;r.attack=a.attack;r.targets=a.targets;r.base_damage=base;r.damage=damage;r.hp_before=hp;r.hp_after=battle_rd16(w+0x3bf4+y);r.hit_rate=(uint8_t)rate;r.hit_roll=(uint8_t)hit;r.critical_roll=(uint8_t)crit;r.variance_roll=(uint8_t)variance;r.rng_calls=(uint8_t)(w[0xbe]-initial);
 *s=stage;*out=r;return 1;
}

int magitek_battle_player_hit_frame(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out){return player_hit_frame(s,rom,size,out,0);}
int magitek_battle_player_hit_frame_ex(MagitekState *s,const uint8_t *rom,size_t size,MagitekPhysicalHit *out){return player_hit_frame(s,rom,size,out,1);}

/* INT-05: C2:47ED-488C decision projection; no graphics, RNG, events,
 * SRAM or mode transition. Caller must have completed UpdateDead first.
 * Raw special indices are pre-multiplied by two. */
static int battle_check_end(const MagitekState *s,int resolved){
 if(!s||s->mode!=MG_MODE_BATTLE)return MG_END_INVALID;
 const uint8_t *w=s->wram;
 if(w[0x3ee0]&&w[0x3a6e]){
  switch(w[0x3a6e]){
   case 2:return MG_END_WARP;
   case 4:return MG_END_GAU_LEAP;
   case 6:return MG_END_BANON;
   case 8:return MG_END_IMMEDIATE;
   case 10:return MG_END_GAU_RAGE;
   case 12:return MG_END_FINAL_STAGE;
   default:return MG_END_UNSUPPORTED;
  }
 }
 if(w[0x1dd1]&0x20)return MG_END_TIMER;
 if(w[0x3a95])return MG_END_CONTINUE;
 if(!w[0x3a74]){
  if(w[0x3a8a]&&w[0x3a8a]==w[0x3a8d])return MG_END_ENGULFED;
  if(w[0x3a39])return MG_END_WARP;
  return MG_END_DEFEAT;
 }
 if(w[0x3a77])return MG_END_CONTINUE;
 if(!w[0x3ee0]){
  unsigned id=battle_rd16(w+0x11e0);
  if(id==0x1d7||id==0x200||id==0x201)return MG_END_FINAL_STAGE;
 }
 /* Preserve conditional random branches as explicit handoffs. Shadow
  * consumes RNG even if departure is impossible; do not bypass that. */
 if(!resolved&&!(w[0x300b]&0x80)&&(w[0x11e4]&1))return MG_END_GAU_CHECK;
 if(!resolved&&!(w[0x3003]&0x80))return MG_END_SHADOW_CHECK;
 if(w[0x3a97])return MG_END_COLOSSEUM;
 return MG_END_VICTORY;
}

int magitek_battle_check_end(const MagitekState *s){return battle_check_end(s,0);}
int magitek_battle_check_end_resolved(const MagitekState *s){return battle_check_end(s,1);}

static uint32_t win_rd24(const uint8_t *p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);}
static void win_wr24(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);}
static uint32_t win_cap(uint32_t old,uint32_t add,uint32_t cap){return old>cap||add>cap-old?cap:old+add;}

/* C2:5D91-5E59, 5F9D-5FC5, 6235-6276: XP/gil projection only.
 * The receipt is a caller-owned, zero-initialized one-battle token. Do
 * not reset it before the next battle. No level-ups, item drops, magic,
 * morph, graphics, SRAM sync, or field transition are implied. */
static int battle_win_rewards(MagitekState *s,MagitekWinRewards *receipt,int resolved){
 if(!s||!receipt||s->mode!=MG_MODE_BATTLE)return -1;
 if(receipt->applied)return 0;
 if(battle_check_end(s,resolved)!=MG_END_VICTORY)return 0;
 const uint8_t *w=s->wram;MagitekWinRewards r={0};
 unsigned count=0,ptr[4]={0},mask=w[0x3a74];
 if(mask&0xf0)return -1;
 for(unsigned i=0;i<4;i++)if(mask&(1u<<i))count++;
 if(!count||count!=w[0x3a76])return -1;
 for(unsigned i=0;i<6;i++){
  unsigned x=8+2*i;
  if(!(w[0x3ee4+x]&0xc2))continue;
  if(!(w[0x11e4]&2))r.total_exp+=battle_rd16(w+0x3d84+x);
  r.gil_award+=battle_rd16(w+0x3d98+x);
 }
 r.exp_per_survivor=r.total_exp/count;
 r.survivors=(uint8_t)count;
 r.gil_before=win_rd24(w+0x1860);
 if(r.gil_before>9999999u)return -1;
 for(unsigned i=0;i<4;i++){
  unsigned x=2*i;
  if(battle_rd16(w+0x3018+x)!=(1u<<i))return -1;
  if(!(mask&(1u<<i)))continue;
  ptr[i]=battle_rd16(w+0x3010+x);
  if(ptr[i]>=16u*37u||ptr[i]%37u||w[0x3ed8+x]&0x80)return -1;
  for(unsigned j=0;j<i;j++)if((mask&(1u<<j))&&ptr[j]==ptr[i])return -1;
  r.exp_before[i]=win_rd24(w+0x1611+ptr[i]);
  if(r.exp_before[i]>15000000u)return -1;
  r.exp_award[i]=r.exp_per_survivor*((w[0x3c59+x]&8)?2u:1u);
  r.exp_after[i]=win_cap(r.exp_before[i],r.exp_award[i],15000000u);
  if(w[0x3c59+x]&16)r.cat_hood=1;
 }
 if(r.cat_hood)r.gil_award*=2u;
 r.gil_after=win_cap(r.gil_before,r.gil_award,9999999u);
 r.applied=1;
 /* All validation precedes writes. No mutation on unsupported states. */
 for(unsigned i=0;i<4;i++)if(mask&(1u<<i))win_wr24(s->wram+0x1611+ptr[i],r.exp_after[i]);
 win_wr24(s->wram+0x1860,r.gil_after);
 *receipt=r;return 1;
}

int magitek_battle_win_rewards(MagitekState *s,MagitekWinRewards *r){return battle_win_rewards(s,r,0);}
int magitek_battle_win_rewards_resolved(MagitekState *s,MagitekWinRewards *r){return battle_win_rewards(s,r,1);}

/* ---- batalha completa com as rotinas conferidas do banco C2 ----
 * Substitui as projecoes limitadas acima (GD100 a GD210): qualquer comando,
 * golpe, estado, revide ou roteiro de inimigo. Exige a ROM inteira. */
static int full_rom(const uint8_t *rom,size_t size){
 return rom&&size==0x300000u&&!(rom[0]=='M'&&rom[1]=='G'&&rom[2]=='A'&&rom[3]=='S');
}
/* Os quadros correm enquanto o jogo espera a tela (pedido grafico 1). */
typedef struct { const MagitekBattleFront *front;const uint8_t *rom; } LoopContext;
static void loop_graphics(void *user,uint8_t *w,uint8_t command){
 const LoopContext *c=user;
 unsigned frames=c->front&&c->front->frames?c->front->frames:1u;
 if(c->front&&c->front->graphics)c->front->graphics(c->front->user,w,command);
 if(command==1)while(frames--){w[0x0e]++;mg_c2_clock(w,c->rom);}
}
/* Do campo a batalha pronta: grupo, inimigos, menus e filas (C2:000C-0018). */
int magitek_battle_begin(MagitekState *s,const uint8_t *rom,size_t size,const MagitekBattleFront *front){
 if(!s||s->mode!=MG_MODE_BATTLE||!full_rom(rom,size)||battle_rd16(s->wram+0x11e0)%0x8000u>=576u)return MG_FRAME_INVALID;
 LoopContext c={front,rom};
 mg_c2_gfx_set_hook(loop_graphics,&c);
 mg_c2_battle_start(s->wram,rom);
 mg_c2_gfx_set_hook(NULL,NULL);
 return MG_FRAME_ACTED;
}
int magitek_battle_frame(MagitekState *s,const uint8_t *rom,size_t size,const MagitekBattleFront *front,int *end){
 if(!s||!end||s->mode!=MG_MODE_BATTLE||!full_rom(rom,size))return MG_FRAME_INVALID;
 LoopContext c={front,rom};int rc=MG_FRAME_ACTED,why;
 *end=MG_END_CONTINUE;
 mg_c2_gfx_set_hook(loop_graphics,&c);
 if(!mg_c2_loop_before_end(s->wram,rom)){
  why=magitek_battle_check_end_resolved(s);
  switch(mg_c2_battle_end(s->wram,rom)){
  case MG_C2_END_NO:if(!mg_c2_loop_after_end(s->wram,rom))rc=MG_FRAME_IDLE;break;
  case MG_C2_END_OVER:rc=MG_FRAME_END;*end=why;break;
  case MG_C2_END_NEXT:mg_c2_battle_setup(s->wram,rom);break;
  default:break;                                                 /* cena na fila; a luta continua */
  }
 }
 mg_c2_gfx_set_hook(NULL,NULL);
 s->frame_count++;
 return rc;
}
/* Entrega uma ordem do menu; o laco a recolhe no proximo quadro. */
int magitek_battle_player_order(MagitekState *s,unsigned actor,uint8_t cmd,uint8_t attack,uint16_t targets){
 if(!s||s->mode!=MG_MODE_BATTLE||actor>=4||cmd>=0x1e||(targets&~0x3f0fu))return -1;
 uint8_t *w=s->wram;unsigned x=actor*2,off=(w[0x7b80]&3u)*8u;
 if((w[0x3aa0+x]&0x85)!=0x85)return 0;                          /* o menu dele nao esta aberto */
 for(unsigned p=0;p<32;p+=8)if(w[0x2bae + p]==actor)return 0;
 if(!(w[0x2bae + off]&0x80))return -2;
 uint8_t *p=w+(0x2bae + off);
 p[1]=cmd;p[2]=attack;battle_wr16(p,3,targets);p[5]=255;p[6]=p[7]=0;p[0]=(uint8_t)actor;
 w[0x7b80]++;
 return 1;
}
