/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include <string.h>
#include "magitek_battle_init.h"
#include "magitek_c2.h"
static unsigned rd(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static void wr(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static unsigned mask(unsigned i){return 1u<<(i<4?i:i+4);}
/* S3432:434-506. Targetable overrides intentionally bypass status/presence,
 * but never the untargetable override. The 3408 filter affects living,
 * not the targetable mask. Monsters flagged at 3a3a are not counted alive. */
int magitek_battle_update_dead(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE)return -1;
 uint8_t *w=s->wram;
 for(unsigned i=0;i<10;i++)if(rd(w+0x3018+2*i)!=mask(i))return -1;
 mg_c2_living_update(w);return 1;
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

/* INT-06E: ordinary party selection + scoped properties from the save
 * mirror. Source S3961:478-641; S3414:7-129, S3454:33-95,193-288.
 * Equipment, relic flags and immunities come from the verified C2 routines;
 * saved statuses are left pending at $3DD4 and are not applied here.
 * Command lists are not synthesized. */
int magitek_battle_init_party_props(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;unsigned party=w[0x1a6d],used=0;uint64_t actors=0;
 if(!party||party>3||w[0x3ee0]!=255||w[0x2f49]&128)return -2;
 for(unsigned i=0;i<4;i++)if(w[0x3ed8+2*i]!=255||rd(w+0x3010+2*i)!=65535u)return -2;
 for(unsigned j=0;j<16;j++){
  unsigned f=w[0x1850+j];if((f&7)!=party)continue;
  unsigned i=(f>>3)&3,x=2*i;uint8_t *c=w+0x1600+37*j;unsigned id=c[0];
  if((used&(1u<<i))||id>=34||!c[8]||c[8]>99)return -2;
  /* Normal permanent and temporary actors; refuse duplicate actor IDs. */
  if(actors&(UINT64_C(1)<<id))return -2;
  actors|=UINT64_C(1)<<id;
  used|=1u<<i;
  for(int k=5;k>=0;k--){
   const uint8_t *item=rom+0x185000+30*c[31+k];
   if((item[26]&15)>10||(item[26]>>4)>10)return -2;
   if((item[0]&7)==1&&k>1&&c[31+k]!=255)return -2;
  }
  w[0x3ed8+x]=(uint8_t)id;w[0x3ed9+x]=(uint8_t)j;wr(w+0x3010+x,37*j);
  w[0x3aa0+x]=1;w[0x3aa1+x]=(uint8_t)(f&32);w[0x3a8d]|=(uint8_t)(1u<<i);
  if(id<16)w[0x3000+id]=(uint8_t)x;
  /* C2:0E77, 286D and 27A8, verified against the original routines. */
  w[0xb8]=w[0xb9]=0;
  mg_c2_equip_update(w,rom,(uint8_t)j);
  mg_c2_equip_to_battle(w,(uint8_t)x);
  mg_c2_character_load(w,(uint8_t)x);
 }
 if(!used)return -2;
 *s=st;return 1;
}
/* InitAI: find actual opcode boundaries, not arbitrary FF operand bytes.
 * S3961:140-166, S3972:23-39,754. Both pointers are staged. */
int magitek_battle_ai_pointers(const uint8_t *rom,size_t n,unsigned id,uint16_t *normal,uint16_t *retal){
 if(!rom||n!=0x300000u||id>=384||!normal||!retal||normal==retal)return -1;
 uint16_t first;if(magitek_battle_ai_start(rom,n,id,&first))return -1;
 static const uint8_t widths[16]={4,2,4,3,4,4,4,2,3,4,4,3,4,1,1,1};
 unsigned i=first;const uint8_t *a=rom+0xf8700;
 while(i<0x3950){unsigned op=a[i];if(op==255){i++;if(i>=0x3950)return -2;*normal=first;*retal=a[i]==255?65535:(uint16_t)i;return 1;}
  i+=op<0xf0?1:widths[op-0xf0];}
 return -2;
}
int magitek_battle_init_monster_ai(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;
 for(unsigned i=0;i<6;i++){
  unsigned id=rd(w+0x2001+2*i),x=8+2*i;uint16_t a,b;
  if(id==65535)continue;
  if(magitek_battle_ai_pointers(rom,n,id,&a,&b)!=1)return -2;
  wr(w+0x3254+x,a);wr(w+0x3268+x,b);
 }
 *s=st;return 1;
}
/* S3833:193-264. Ordinary normal encounter only, after battle-type and
 * speed setup, not an autonomous InitBattle implementation. InitGauge
 * iterates all ten positions, including absent actors and prefilled slots. */
int magitek_battle_init_gauges_normal(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;
 if(w[0x201f]||w[0x3ee1]!=255||w[0xb0]||w[0x3a40])return -2;
 mg_c2_gauges_init(w,rom);
 *s=st;return 1;
}
/* S3833:65-96 and S3825:1440-1472. Rate arithmetic only: the caller
 * supplies final current statuses and battle speed settings. No gauge
 * advancement, clocks, action queue or status processing. */
int magitek_battle_init_atb_rates(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 uint8_t *w=s->wram;unsigned factor=255u-24u*(w[0x1d4d]&7u);
 w[0x3a90]=(uint8_t)factor;
 for(unsigned i=0;i<10;i++){
  unsigned x=2*i;if(!(w[0x3aa0+x]&1))continue;
  mg_c2_speed_rates(w,(uint8_t)x);
 }
 return 1;
}

/* C2:532C-5408, S4318: ordinary command-ID/target list and MP gate.
 * Derive spell availability from the save mirror (not from an oracle).
 * Gogo, permanent Morph and unsupported actor/esper encodings are refused.
 * Disabled flags are the initial command ID, not the later UpdateCmdList
 * rotated flags. Does not execute magic or populate the sorted spell list. */
int magitek_battle_init_commands(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;
 static const uint8_t from[]={5,15,13,2,0},to[]={6,24,14,23,22};
 for(unsigned i=0;i<4;i++){
  unsigned x=2*i,off=rd(w+0x3010+x),id=w[0x3ed8+x];
  if(id==255){if(off!=65535)return -2;continue;}
  if(id>=34||id==12||off>=37*16||off%37||w[0x1600+off]!=id)return -2;
  const uint8_t *p=w+0x1600+off;unsigned relic=0,known=0,hasmp=0;
  for(unsigned k=0;k<6;k++)relic|=rom[0x185000+30*p[31+k]+10];
  if(id<12)for(unsigned k=0;k<54;k++)known+=w[0x1a6e + 54*id+k]==255;
  if(p[30]!=255&&p[30]>=27)return -2;
  for(unsigned k=0;k<4;k++){
   unsigned cmd=p[22+k];if(cmd!=255&&cmd>29)return -2;
   if((p[20]&8)||(w[0x3ebb]&1)){
    if(cmd!=1&&cmd!=18){if(id==11&&cmd==16)cmd=0;
     cmd=cmd==0?29:cmd==2?2:255;
     if(w[0x3ebb]&1)cmd=cmd==29?2:cmd==2?255:cmd;
    }
   }
   for(int j=4;j>=0;j--)if(cmd==from[j]&&(relic&(4u<<(4-j))))cmd=to[j];
   switch(cmd){
   case 3:if(!(w[0x3ebc]&4))cmd=255;else if(w[0x3ebb]&4)return -2;break;
   case 17:if(!(w[0x11e4]&2))cmd=255;break;
   case 19:if(!w[0x1d4c])cmd=255;break;
   case 2:case 23:if(!known&&p[30]==255)cmd=255;else hasmp=1;break;
   case 12:hasmp=1;break;
   default:break;
   }
   unsigned a=0x202e + 12*i+3*k;w[a]=w[a+1]=(uint8_t)cmd;w[a+2]=cmd==255?0:rom[0xffe01+2*cmd];
  }
  if(!hasmp){wr(w+0x3c08+x,0);wr(w+0x3c30+x,0);}
 }
 *s=st;return 1;
}

/* C2:54DC-5549, S4318. Project the ordinary 256-slot inventory and tool
 * ownership. This is the inventory portion of InitInventory, not the two
 * four-slot equipped-hand lists. Caller supplies actor equippability masks
 * and the original item buffer targeting byte (empty entries retain it).
 * Scan backwards as the original does, including empty slots. */
static void item_record(uint8_t *w,const uint8_t *rom,unsigned id,unsigned qty,uint8_t *out){
 unsigned target=w[0x2e74],flags=0x80,equip=255;
 static const uint8_t types[]={0xa0,8,0x80,4,0x80,0x80,0,0};
 if(id!=255){
  const uint8_t *p=rom+0x185000+30*id;unsigned type=p[0]&7,m=types[type];
  target=p[14];flags=(0x80&~(p[0]<<2))|((p[0]<<1)&0x20)|((m<<1)&255);
  if(!(m&128)){equip=0;for(int j=3;j>=0;j--)equip=(equip<<1)|!(rd(p+1)&rd(w+0x3a20+2*j));}
 }
 uint8_t record[5]={(uint8_t)id,(uint8_t)flags,(uint8_t)target,(uint8_t)qty,(uint8_t)equip};
 memcpy(out,record,5);memcpy(w+0x2e72,record,5);
}
int magitek_battle_init_inventory(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;unsigned tools=0;
 for(int i=255;i>=0;i--){
  unsigned id=w[0x1869+i];item_record(w,rom,id,w[0x1969+i],w+0x2686+5*(unsigned)i);
  if(id>=0xa3&&id<0xab)tools|=1u<<(id-0xa3);
 }
 w[0x3a9b]|=(uint8_t)tools;*s=st;return 1;
}
/* C2:546E-54C8: equipped records for occupied slots, in original reverse
 * traversal. Empty slots' original reads are not modeled. Require a real
 * item after each skipped slot before using the sticky target byte. */
int magitek_battle_init_equipped_inventory(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;int known=0;
 for(int hand=1;hand>=0;hand--)for(int i=3;i>=0;i--){
  unsigned x=2u*(unsigned)i,off=rd(w+0x3010+x),id=w[0x3ed8+x];
  if(id==255){if(off!=65535)return -2;known=0;continue;}
  if(id>=34||off>=37*16||off%37||w[0x1600+off]!=id)return -2;
  unsigned item=w[0x161f+off+(unsigned)hand];
  if(item==255&&!known)return -2;
  item_record(w,rom,item,1,w+0x2b86+20*(unsigned)hand+5*(unsigned)i);known=1;
 }
 if(!known)return -2;
 *s=st;return 1;
}
/* S3961:609-621 and S3414:225-233. The temporary actor branch retains
 * the last name word; bit 15 is subsequently replaced by relic bit 5.
 * Project only the mask, not the other equipment/status fields. */
int magitek_battle_init_equip_masks(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;
 for(unsigned i=0;i<4;i++){
  unsigned x=2*i,off=rd(w+0x3010+x),id=w[0x3ed8+x];
  if(id==255){if(off!=65535)return -2;wr(w+0x3a20+x,0);continue;}
  if(id>=34||off>=37*16||off%37||w[0x1600+off]!=id)return -2;
  const uint8_t *p=w+0x1600+off;unsigned relic=0;
  for(unsigned j=0;j<6;j++)relic|=rom[0x185000+30*p[31+j]+12];
  unsigned m=id<14?1u<<id:rd(p+6);
  wr(w+0x3a20+x,(m&0x7fffu)|((relic&32u)<<10));
 }
 *s=st;return 1;
}
/* S4318:588-672. Master list of learned ordinary magic, sorted in
 * three-column groups. The six order permutations are the original
 * black/effect/white group orders. Lores, esper and per-actor flags
 * are deliberately left to subsequent routines. */
int magitek_battle_init_master_magic(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 static const uint8_t order[6][3]={{2,0,1},{2,1,0},{0,1,2},{0,2,1},{1,2,0},{1,0,2}};
 static const unsigned start[]={0,24,45,54};
 unsigned o=s->wram[0x1d54]&7u;if(o>=6)return -2;
 MagitekState st=*s;uint8_t *w=st.wram,known[54]={0};
 for(unsigned i=0;i<4;i++){
  unsigned id=w[0x3ed8+2*i];if(id==255)continue;if(id>=34)return -2;
  if(id<12)for(unsigned j=0;j<54;j++)if(w[0x1a6e + 54*id+j]==255)known[j]=1;
 }
 memset(w+0x3034,255,54);memset(w+0x3084,255,54);unsigned pos=0;
 for(unsigned g=0;g<3;g++){
  unsigned k=order[o][g];for(unsigned j=start[k];j<start[k+1];j+=3){
   if(!known[j]&&!known[j+1]&&!known[j+2])continue;
   for(unsigned l=0;l<3;l++,pos++)if(known[j+l]){w[0x3034+pos]=(uint8_t)(j+l);w[0x3084+j+l]=(uint8_t)(pos+1);}
  }
 }
 *s=st;return 1;
}

/* C2:55F0-5749: ordinary learned magic entries; leave esper/lore
 * lists and runtime enabled flags untouched. Initial flags are not used as
 * proof of UpdateEnabledMagic. No magic execution or Gogo synthesis. */
int magitek_battle_init_actor_magic(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;
 if(magitek_battle_init_master_magic(&st)!=1)return -2;
 for(unsigned i=0;i<4;i++){
  unsigned x=2*i,id=w[0x3ed8+x],off=rd(w+0x3010+x),base=0x208e + 316*i;
  if(id==255)continue;
  if(id==12||off>=37*16||off%37||w[0x1600+off]!=id||rd(w+0x302c+x)!=base)return -2;
  unsigned relic=0;for(unsigned k=0;k<6;k++)relic|=rom[0x185000+30*w[0x161f+off+k]+11];
  unsigned count=0;
  for(unsigned j=0;j<54;j++){
   unsigned spell=w[0x3034+j],a=base+4*(j+1),learned=0,cost=0,target=255;
   if(spell<54){const uint8_t *p=rom+0x46ac0+14*spell;target=p[0];
    if(id<12&&w[0x1a6e + 54*id+spell]==255){learned=1;cost=p[5];if(relic&32)cost=((cost+1)&255u)>>1;if(relic&64)cost=1;count++;}}
   w[a]=(uint8_t)(learned?spell:255);w[a+2]=(uint8_t)target;w[a+3]=(uint8_t)cost;
  }
  /* Count is not stored: ValidateSpellList also handles lores/espers. */
  (void)count;
 }
 *s=st;return 1;
}

/* C2:527D-532B ordinary runtime command flags. Apply the original
 * rotate (do not replace the byte with a boolean). No action execution. */
int magitek_battle_update_commands(MagitekState *s,const uint8_t *rom,size_t n,unsigned actor){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized||actor>=4)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;unsigned x=2*actor;
 if(!(w[0x3aa0+x]&1)||rd(w+0x3018+x)!=(1u<<actor))return -2;
 unsigned flags=w[0x3ba4+x]|w[0x3ba5+x],imp=w[0x3ee4+x]&0x20;
 for(unsigned k=0;k<4;k++){
  unsigned a=0x202e + 12*actor+3*k,cmd=w[a],disable=0;
  if(cmd&128)disable=1;
  else if(cmd>29)return -2;
  else if(imp&&!(rom[0xffe00+2*cmd]&4))disable=1;
  else switch(cmd){
   case 0:case 6:if(w[0x3c58+x]&1)w[a+2]=0x4e;break;
   case 3:disable=w[0x1cf6]<=15;break;
   case 7:disable=!(flags&2);break;
   case 11:disable=!(flags&128);break;
   case 2:case 12:case 23:disable=!!(w[0x3ee5+x]&8);break;
   default:break;
  }
  w[a+1]=(uint8_t)((w[a+1]>>1)|(disable?128:0));
 }
 w[0x3a58]|=(uint8_t)(1u<<actor);*s=st;return 1;
}

/* C2:1429-144A, after AfterAction1 / CheckRetal. Preserve dead monsters
 * that have a pending counterattack unless hide/piranha says otherwise. */
int magitek_battle_check_dead_monsters(MagitekState *s){
 if(!s||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 uint8_t *w=s->wram;
 for(unsigned i=4;i<10;i++)if(rd(w+0x3018+2*i)!=mask(i))return -1;
 for(unsigned i=4;i<10;i++){
  unsigned x=2*i,m=mask(i)>>8;
  if((w[0x3a3a]&m)&&((w[0x3ef9+x]&0x20)||(w[0x3e4c+x]&0x80)||w[0x32cd+x]==255))w[0x2f2f]&=(uint8_t)~m;
 }
 return 1;
}

/* Ordinary single-target Fight only. No queue removal, special statuses,
 * linked actors, or executable counterattack. Reject rather than invent.
 * S3825:966-1024,1224-1408; S4035:134-224; S3733:33-64. */
static int player_aftermath_scope(const MagitekState *s,unsigned *actor,unsigned *target){
 if(!s||!s->initialized||s->mode!=MG_MODE_BATTLE)return -1;
 const uint8_t *w=s->wram;unsigned a=10,t=10,m=rd(w+0x3a30);
 if(w[0x3a7c]||w[0x3a7d]!=255||rd(w+0x3a4e)!=m||!m||(m&(m-1))||(m&255)||rd(w+0x2f4c)||rd(w+0x2f4e)||rd(w+0x3f2c)||w[0x3a97]||w[0x3404]!=255||w[0x3a89]||w[0x3a64]!=w[0x3a65]||w[0x3a66]!=w[0x3a67]||w[0x3a68]!=w[0x3a69])return -2;
 for(unsigned i=0;i<10;i++){
  unsigned x=2*i;if(rd(w+0x3018+x)!=mask(i))return -2;
  if(mask(i)==m)t=i;
  if(w[0x3aa0+x]&64){if(a!=10||i>=4)return -2;a=i;}
 }
 if(a>=4||t<4||t>=10)return -2;
 for(unsigned i=0;i<10;i++){
  unsigned x=2*i;if(!(w[0x3aa0+x]&1)){if(i==a||i==t)return -2;continue;}
  if(w[0x3aa0+x]!=(i==a?0x43:i<4?3:1)||w[0x3aa1+x]!=(i==a?1:0)||(w[0x32cc+x]!=255&&!(i==t&&w[0x3ee4+x]==128))||w[0x32cd+x]!=255||w[0x32b9+x]<128||w[0x3359+x]<128||w[0x336d+x]<128||w[0x3395+x]<128||w[0x3ee5+x]||w[0x3ef8+x]||w[0x3ef9+x])return -2;
  if(i<4&&(w[0x3ed8+x]==13||w[0x3255+x]<128))return -2;
  unsigned ko=i==t&&w[0x3ee4+x]==128;
  if((!ko&&w[0x3ee4+x])||w[0x3204+x]!=(i==a?4:ko?64:0)||((w[0x32e0+x]&128)!=0)!=(i==t))return -2;
 }
 unsigned y=2*t,x=2*a,ko=w[0x3ee4+y]==128;
 if(w[0x32e0+y]!=(128|a)||rd(w+0x3a56)!=(ko?m:0)||(!rd(w+0x3bf4+y))!=ko||rd(w+0x3268+y)!=65535||w[0x3219+x]||w[0x3e4c+y]||w[0x3e4d+y])return -2;
 *actor=a;*target=t;return 1;
}
int magitek_battle_player_aftermath_begin(MagitekState *s){
 unsigned a,t;int rc=player_aftermath_scope(s,&a,&t);if(rc!=1)return rc;
 MagitekState st=*s;uint8_t *w=st.wram;unsigned m=mask(t);
 if(w[0x3a3a]&(m>>8))return -2;
 if(w[0x3ee4+2*t]&128){wr(w+0x3bf4+2*t,0);w[0x3a3a]|=(uint8_t)(m>>8);}
 if(magitek_battle_check_retal_monsters(&st)!=1||magitek_battle_check_dead_monsters(&st)!=1)return -2;
 *s=st;return 1;
}
int magitek_battle_player_aftermath_finish(MagitekState *s,const uint8_t *rom,size_t n){
 unsigned a,t;int rc=player_aftermath_scope(s,&a,&t);if(rc!=1)return rc;
 if(!rom||n!=0x300000u)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;unsigned x=2*a,y=2*t,m=mask(t),ko=w[0x3ee4+y]==128;
 if(ko&&(!(w[0x3a3a]&(m>>8))||(w[0x2f2f]&(m>>8))))return -2;
 if(magitek_battle_update_dead(&st)!=1||magitek_battle_update_commands(&st,rom,n,a)!=1)return -2;
 for(unsigned i=0;i<10;i++)if(w[0x3aa0+2*i]&1)w[0x32e0+2*i]&=127;
 if(ko){if(w[0x32cc+y]!=255&&magitek_battle_remove_monster_actions(&st,t)!=1)return -2;w[0x3aa0+y]=0x51;w[0x3aa1+y]=128;w[0x3219+y]=1;w[0x3204+y]=0;}
 w[0x3204+x]=0;w[0x3aa0+x]&=0xbf;w[0x3219+x]=1;w[0x322c+x]=255;w[0x3ab5+x]=0;w[0xb0]=(uint8_t)((w[0xb0]|0x20)&0x7f);
 *s=st;return 1;
}

/* C2:5763-57C1 (party.asm:893-952). Operate on existing entries,
 * including Esper and Lore slots, without fabricating learned spells.
 * Original ROR shifts the prior flags byte; it is not a boolean store. */
int magitek_battle_update_enabled_magic(MagitekState *s,unsigned actor){
 if(!s||!s->initialized||s->mode!=MG_MODE_BATTLE||actor>=10)return -1;
 if(actor>=4)return 1; /* original monster no-op */
 uint8_t *w=s->wram;unsigned x=2*actor,base=0x208e + 316*actor;
 if(rd(w+0x302c+x)!=base||rd(w+0x3018+x)!=mask(actor))return -2;
 mg_c2_magic_enable(w,(uint8_t)x);
 return 1;
}

/* Full hand traversal, including the original absolute indexed read with
 * $ffff for an absent actor (carry into the second WRAM bank).
 * Unlike the earlier occupied-only API, no skipped records or seed guesses.
 * C2:546E-5549. This is still a data projection, not equipment execution. */
static int init_all_hands(MagitekState *s,const uint8_t *rom){
 uint8_t *w=s->wram;
 for(int hand=1;hand>=0;hand--)for(int i=3;i>=0;i--){
  unsigned off=rd(w+0x3010+2*i),id=w[0x3ed8+2*i];
  if(id==255){if(off!=65535)return -2;}
  else if(id>=34||off>=37*16||off%37||w[0x1600+off]!=id)return -2;
  unsigned item=w[0x161fu+off+(unsigned)hand];
  item_record(w,rom,item,1,w+0x2b86+20*(unsigned)hand+5*(unsigned)i);
 }
 return 1;
}
/* Transactional ordinary list initialization after party props. No Esper,
 * Lore or Gogo synthesis; callers still own battle types, statuses,
 * gauges, event and graphics initialization. */
int magitek_battle_init_ordinary_lists(MagitekState *s,const uint8_t *rom,size_t n){
 if(!s||!rom||n!=0x300000u||s->mode!=MG_MODE_BATTLE||!s->initialized)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;
 if(magitek_battle_init_equip_masks(&st,rom,n)!=1||init_all_hands(&st,rom)!=1||
    magitek_battle_init_inventory(&st,rom,n)!=1||magitek_battle_init_actor_magic(&st,rom,n)!=1)return -2;
 for(int i=3;i>=0;i--)if(w[0x3ed8+2*i]!=255&&magitek_battle_update_enabled_magic(&st,(unsigned)i)!=1)return -2;
 *s=st;return 1;
}

/* Shared pool ownership validation, excluding immediate actions. */
static int action_pool_valid(const uint8_t *w){
 if(w[0x340a]<128)return 0;
 uint8_t seen[128]={0};
 for(unsigned p=0;p<20;p++){
  unsigned node=w[0x32cc+p];
  while(node<128){
   if(seen[node]||w[0x3184+node]>=128)return 0;
   seen[node]=1;unsigned next=w[0x3184+node];if(next==node)break;node=next;
  }
 }
 return 1;
}
/* C2:4C5B-4CC2 / 4EB2-4F08: monster AI reaction creation only.
 * Enqueues RANDOM, does not execute AI. Player reaction paths unsupported. */
int magitek_battle_check_retal_monsters(MagitekState *s){
 if(!s||!s->initialized||s->mode!=MG_MODE_BATTLE)return -1;
 MagitekState st=*s;uint8_t *w=st.wram;
 if(!w[0x341a])return 1;
 for(unsigned i=0;i<10;i++)if(rd(w+0x3018+2*i)!=mask(i))return -2;
 for(int i=9;i>=0;i--){
  unsigned x=2*(unsigned)i,m=mask((unsigned)i),target=0,prev=w[0x32e0+x];
  if(!(w[0x3aa0+x]&1))continue;
  if(prev&128){
   unsigned a=prev&127;if(a>=10)return -2;
   if(a!=(unsigned)i){target=mask(a);wr(w+0x33fe,rd(w+0x33fe)&~m);}
  }
  wr(w+0xb8,target);
  if(!(rd(w+0x3a56)&m)&&((w[0xb1]&1)||!target))continue;
  unsigned ptr=rd(w+0x3268+x);
  if(ptr<32768&&w[0x32cd+x]>=128){
   if(i<4||ptr>=0x3950||w[0x32cd+x]!=255)return -2;
   if(!action_pool_valid(w))return -2;
   int node=-1;for(int j=127;j>=0;j--)if(w[0x3184+j]&128){node=j;break;}
   if(node<0||magitek_battle_ring_push(&st,2,x))return -2;
   unsigned y=2*(unsigned)node;w[0x3184+node]=(uint8_t)node;w[0x32cd+x]=(uint8_t)node;
   w[0x3a7a]=0x1f;w[0x3420+y]=0x1f;w[0x3421+y]=w[0x3a7b];
   wr(w+0x3520+y,target);w[0x3620+y]=0;w[0xb1]&=0xbf;
  }else if(i<4&&(w[0x11a2]&1))return -2;
 }
 *s=st;return 1;
}
/* C2:0301-031B and 0A0F-0A38. Normal actions only; no counterattack
 * removal. Validate disjoint ownership of every reachable list before
 * freeing nodes. Original player path additionally requests a pose
 * action; deliberately reject players until that renderer is implemented.
 * A wrapped advance-wait queue is outside this instruction-boundary scope. */
int magitek_battle_remove_monster_actions(MagitekState *s,unsigned actor){
 if(!s||!s->initialized||s->mode!=MG_MODE_BATTLE||actor>=10)return -1;
 if(actor<4)return -2;
 MagitekState st=*s;uint8_t *w=st.wram;unsigned x=2*actor;
 if(!(w[0x3aa0+x]&1)||(w[0x3aa0+x]&64)||w[0x3a64]>w[0x3a65]||w[0x340a]<128)return -2;
 if(!action_pool_valid(w))return -2;
 /* The ROM is only read on the party path, refused above. */
 mg_c2_action_remove_all(w,NULL,(uint8_t)x);
 *s=st;return 1;
}
