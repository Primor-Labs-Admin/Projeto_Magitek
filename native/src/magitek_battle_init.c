#include <string.h>
#include "magitek_battle_init.h"
static unsigned rd(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static void wr(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static unsigned mask(unsigned i){return 1u<<(i<4?i:i+4);}
static unsigned bits(unsigned n){unsigned k=0;while(n){k+=n&1;n>>=1;}return k;}
/* S3432:434-506. Targetable overrides intentionally bypass status/presence,
 * but never the untargetable override. The 3408 filter affects living,
 * not the targetable mask. Monsters flagged at 3a3a are not counted alive. */
int magitek_battle_update_dead(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE)return -1;
 uint8_t *w=s->wram;
 for(unsigned i=0;i<10;i++)if(rd(w+0x3018+2*i)!=mask(i))return -1;
 unsigned blocked=rd(w+0x2f4c),forced=rd(w+0x2f4e)&~blocked;
 unsigned target=forced,alive=0,hostile=0,filter=rd(w+0x3408);
 for(unsigned i=0;i<10;i++){
  unsigned m=mask(i),x=2*i;
  if(blocked&m)continue;
  if(!(forced&m)){
   if(!(w[0x3aa0+x]&1))continue;
   target|=m;
   if(i>=4&&((unsigned)w[0x3a3a]<<8)&m)continue;
   if(w[0x3ee4+x]&0xc2)continue;
  }
  alive|=m&filter;
 }
 hostile=alive&w[0x3a40];alive&=~hostile;
 wr(w+0x2f4e,forced);wr(w+0x3a78,target);wr(w+0x3a74,alive);
 w[0x3a42]=(uint8_t)hostile;w[0x3a76]=(uint8_t)bits(alive&255u);
 w[0x3a77]=(uint8_t)(bits(alive>>8)+bits(hostile));return 1;
}
/* S3833:5-63, 273-310; S3961:648-712. USA offsets verified against
 * actual machine code. InitRAM and InitBattle prefixes only; no guessed
 * ATB values or actor load. Reject conditional formations before writes. */
int magitek_battle_init_prefix(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 const uint8_t *w=s->wram;unsigned id=rd(w+0x11e0);
 if(id>=576||id==0x1cf||id==0x1d7||id==0x200||id==0x201||w[0x1dd2])return -2;
 for(unsigned i=0;i<10;i++)if(rd(rom+0x22602+2*i)!=mask(i))return -1;
 MagitekState stage=*s;uint8_t *p=stage.wram;
 memset(p+0x3ed4,255,16);memset(p+0x3ee4,0,0x60);p[0x3f24]=p[0x3f28]=0x12;
 memset(p+0x3a20,0,0x4b4);memset(p+0x2000,255,0x1420);
 wr(p+0x2f44,0);wr(p+0x2f4c,0);wr(p+0x2f4e,0);wr(p+0x2f53,0);
 wr(p+0xb0,0);wr(p+0xb2,0);memcpy(p+0x3018,rom+0x22602,28);
 memcpy(p+0x3eb4,p+0x1dc9,20);p[0xbe]=(uint8_t)(p[0x21e]*4u);
 if(magitek_battle_load_tables(&stage,rom,n,id))return -1;
 wr(p+0x3ed4,id);
 /* Only the fixed ordinary formation table is materialized here. The
  * partial native stats loader does not establish monster AI or status. */
 uint8_t f[16];if(magitek_battle_formation(rom,n,id,f,sizeof f))return -1;
 for(unsigned i=0;i<6;i++){
  uint16_t monster;uint8_t present;
  if(magitek_battle_slot(f,sizeof f,i,&monster,&present))return -1;
  if(monster==511){if(present)return -2;continue;}
  if(monster>=384||magitek_battle_load_monster_stats(&stage,rom,n,i,monster))return -2;
  wr(p+0x2001+2*i,monster);p[0x3aa0+8+2*i]=present;p[0x3a73]|=(uint8_t)(1u<<i);
 }
 *s=stage;return 1;
}
