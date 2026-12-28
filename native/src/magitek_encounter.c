/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include <string.h>
#include "magitek_encounter.h"
#include "magitek_battle_init.h"

/* Reload real collision/layout resources on entry and native field return.
 * Do not claim a SNES PPU restore: BG compositing is a separate host task. */
static int load_map(const MagitekState *s,MagitekEncounter *e,const uint8_t *rom,size_t n){
 unsigned id=magitek_get_map_id(s),w,h;
 if(id<3||id>=415||magitek_map_layout(rom,n,id,0,e->tiles,sizeof e->tiles,&w,&h)||
    magitek_map_terrain(rom,n,id,e->terrain,sizeof e->terrain))return -1;
 if(magitek_get_player_x(s)>=w||magitek_get_player_y(s)>=h)return -1;
 e->map=(uint16_t)id;e->width=w;e->height=h;return 0;
}
/* C2:4840-488C: consume the real battle RNG in order. On a selected
 * script return an explicit handoff; caller discards this staged state.
 * A non-triggered check is resolved once before ordinary rewards. */
static int random_end(MagitekState *s,const uint8_t *rom,size_t n){
 uint8_t *w=s->wram;unsigned x=w[0x300b];
 if(!(x&128)&&(w[0x11e4]&1)){
  if(x>6||(x&1))return MG_END_INVALID;
  w[0x11e4]&=(uint8_t)~1u;int roll=magitek_battle_random(s,rom,n,256);
  if(roll<0)return MG_END_INVALID;
  if(roll<160&&((w[0x3ebd]&2)||w[0x3a76]>=2))return MG_ENC_GAU_APPEARS;
 }
 x=w[0x3003];
 if(!(x&128)){
  if(x>6||(x&1))return MG_END_INVALID;
  int roll=magitek_battle_random(s,rom,n,256);if(roll<0)return MG_END_INVALID;
  if(roll<16&&!w[0x201f]&&w[0x3a76]>=2&&!(w[0x3ee4+x]&0xc2)&&
     !(w[0x3ebd]&8)&&(w[0x1ede]&8))return MG_ENC_SHADOW_LEAVES;
 }
 return magitek_battle_check_end_resolved(s);
}
int magitek_encounter_frame(MagitekState *s,MagitekEncounter *e,const uint8_t *rom,size_t n,
 uint16_t joypad,unsigned signal,MagitekPhysicalHit *hit,int *detail){
 if(!s||!e||!rom||n!=0x300000u||!s->initialized||joypad>4095||signal>14||!hit||!detail||e->phase>6)return MG_ENC_INVALID;
 MagitekState stage=*s;MagitekEncounter next=*e;MagitekPhysicalHit h={0};int d=0,rc;
 if(next.phase==0){
  if(stage.mode!=MG_MODE_FIELD||signal)return MG_ENC_INVALID;
  if(stage.wram[0x84]){*detail=MG_FIELD_MAP_PENDING;return MG_ENC_MAP_PENDING;}
  if(!next.width||next.map!=magitek_get_map_id(&stage))if(load_map(&stage,&next,rom,n))return MG_ENC_UNSUPPORTED;
  unsigned done=0;int event=0;
  d=magitek_step_map_runtime(&stage,joypad,next.map,rom,n,next.tiles,(size_t)next.width*next.height,next.width,next.height,next.terrain,sizeof next.terrain,64,&event,&done);
  if(d==MG_FIELD_INVALID)return MG_ENC_INVALID;
  if(d==MG_FIELD_UNSUPPORTED||event<0||event==MG_EVENT_UNSUPPORTED)return MG_ENC_UNSUPPORTED;
  rc=d==MG_FIELD_MAP_PENDING?MG_ENC_MAP_PENDING:MG_ENC_FIELD;
  if(d==MG_FIELD_BATTLE_PENDING){
   memset(&next.suspended,0,sizeof next.suspended);memset(&next.xp,0,sizeof next.xp);memset(&next.victory,0,sizeof next.victory);
   if(magitek_battle_suspend_field(&stage,&next.suspended)!=1)return MG_ENC_UNSUPPORTED;
   next.phase=1;rc=MG_ENC_INIT;
  }
 }else if(next.phase==1||next.phase==4||next.phase==5){
  if(signal==MG_ENC_START){
   if(next.phase!=1)return MG_ENC_INVALID;
   d=magitek_battle_begin(&stage,rom,n,NULL);if(d==MG_FRAME_INVALID)return MG_ENC_INVALID;
   next.phase=2;*s=stage;*e=next;*hit=h;*detail=d;return MG_ENC_COMBAT;
  }
  if(signal==MG_ENC_INIT_ORDINARY){
   if(stage.mode!=MG_MODE_BATTLE||next.phase!=1)return MG_ENC_INVALID;
   d=magitek_battle_init_prefix(&stage,rom,n);if(d!=1)return d;
   d=magitek_battle_init_party_props(&stage,rom,n);if(d!=1)return d;
   d=magitek_battle_init_monster_ai(&stage,rom,n);if(d!=1)return d;
   d=magitek_battle_init_commands(&stage,rom,n);if(d!=1)return d;
   d=magitek_battle_init_ordinary_lists(&stage,rom,n);if(d!=1)return d;
   next.phase=5;*s=stage;*e=next;*hit=h;*detail=d;return MG_ENC_INIT;
  }
  if(stage.mode!=MG_MODE_BATTLE||signal==MG_ENC_END_READY||signal==MG_ENC_REFRESH_DEAD||signal==MG_ENC_FINISH_ORDINARY||signal>=MG_ENC_PLAYER_PREPARE)return MG_ENC_INVALID;
  if(signal==MG_ENC_INIT_PREFIX){
   if(next.phase!=1)return MG_ENC_INVALID;
   d=magitek_battle_init_prefix(&stage,rom,n);if(d<0)return d;
   next.phase=4;*s=stage;*e=next;*hit=h;*detail=d;return MG_ENC_INIT;
  }
  if(signal==MG_ENC_INIT_PROPERTIES){
   if(next.phase!=4)return MG_ENC_INVALID;
   d=magitek_battle_init_party_props(&stage,rom,n);if(d!=1)return d;
   d=magitek_battle_init_monster_ai(&stage,rom,n);if(d!=1)return d;
   d=magitek_battle_init_commands(&stage,rom,n);if(d!=1)return d;
   d=magitek_battle_init_ordinary_lists(&stage,rom,n);if(d!=1)return d;
   next.phase=5;*s=stage;*e=next;*hit=h;*detail=d;return MG_ENC_INIT;
  }
  if(!signal){*detail=0;return MG_ENC_INIT;}
  if((stage.wram[0x3ed4]|((unsigned)stage.wram[0x3ed5]<<8))!=next.suspended.formation)return MG_ENC_INVALID;
  next.phase=2;rc=MG_ENC_COMBAT;
 }else if(next.phase==6){
  if(signal!=MG_ENC_PLAYER_FINISH)return MG_ENC_INVALID;
  d=magitek_battle_player_aftermath_finish(&stage,rom,n);if(d!=1)return d;
  next.phase=2;d=magitek_battle_check_end(&stage);rc=d==MG_END_CONTINUE?MG_ENC_COMBAT:MG_ENC_GRAPHICS;
 }else if(next.phase==2){
  if(signal==MG_ENC_PLAYER_FINISH||signal==MG_ENC_INIT_ORDINARY)return MG_ENC_INVALID;
  if(signal==MG_ENC_RUN){
   int end=MG_END_CONTINUE;
   if(stage.mode!=MG_MODE_BATTLE)return MG_ENC_INVALID;
   stage.prev_joypad=stage.joypad;stage.joypad=joypad;
   d=magitek_battle_frame(&stage,rom,n,NULL,&end);
   if(d==MG_FRAME_INVALID)return MG_ENC_INVALID;
   rc=MG_ENC_COMBAT;
   if(d==MG_FRAME_END){d=end;rc=MG_ENC_FADE;next.phase=3;next.suspended.phase=2;}
   *s=stage;*e=next;*hit=h;*detail=d;return rc;
  }
  if(signal==MG_ENC_PLAYER_AFTER){
   d=magitek_battle_player_aftermath_begin(&stage);if(d!=1)return d;
   next.phase=6;*s=stage;*e=next;*hit=h;*detail=d;return MG_ENC_GRAPHICS;
  }
  if(stage.mode!=MG_MODE_BATTLE||signal==MG_ENC_INIT_READY||signal==MG_ENC_INIT_PREFIX||signal==MG_ENC_INIT_PROPERTIES)return MG_ENC_INVALID;
  if(signal==MG_ENC_PLAYER_PREPARE||signal==MG_ENC_PLAYER_HIT||signal==MG_ENC_PLAYER_HIT_EXTENDED){
   if(magitek_battle_check_end(&stage)!=MG_END_CONTINUE)return MG_ENC_UNSUPPORTED;
   for(unsigned i=0;i<20;i+=2)if(stage.wram[0x3aa0+i]&0x40)return MG_ENC_UNSUPPORTED;
   if(signal==MG_ENC_PLAYER_PREPARE){
    /* One pending player command; no competing work or speculative tick. */
    uint8_t *w=stage.wram;
    if(w[0x3a64]!=w[0x3a65]||w[0x3a66]!=w[0x3a67]||w[0x3a68]!=w[0x3a69])return MG_ENC_UNSUPPORTED;
    d=magitek_battle_get_player_actions(&stage);
    if(d!=1||magitek_battle_player_prepare(&stage,rom,n)!=1)return MG_ENC_UNSUPPORTED;
    rc=MG_ENC_GRAPHICS; /* preparation graphics still need a real frontend */
   }else{
    d=signal==MG_ENC_PLAYER_HIT_EXTENDED?magitek_battle_player_hit_frame_ex(&stage,rom,n,&h):magitek_battle_player_hit_frame(&stage,rom,n,&h);
    if(d!=1)return MG_ENC_UNSUPPORTED;
    rc=MG_ENC_GRAPHICS;
   }
   *s=stage;*e=next;*hit=h;*detail=d;return rc;
  }
  if(signal==MG_ENC_REFRESH_DEAD||signal==MG_ENC_FINISH_ORDINARY){
   int actor=-1;
   for(unsigned i=0;i<10;i++)if(stage.wram[0x3aa0+2*i]&0x40){
    if(actor>=0)return MG_ENC_UNSUPPORTED;
    actor=(int)i;
   }
   if(signal==MG_ENC_REFRESH_DEAD&&actor>=0)return MG_ENC_UNSUPPORTED;
   if(signal==MG_ENC_FINISH_ORDINARY){
    if(actor<4||magitek_battle_finish_ordinary_hit(&stage,(unsigned)actor)!=1)return MG_ENC_UNSUPPORTED;
   }
   if(magitek_battle_update_dead(&stage)<0)return MG_ENC_INVALID;
   d=magitek_battle_check_end(&stage);*s=stage;*detail=d;*hit=h;
   return d==MG_END_CONTINUE?MG_ENC_COMBAT:MG_ENC_GRAPHICS;
  }
  if(signal==MG_ENC_END_READY){
   for(unsigned i=0;i<8;i+=2)if(stage.wram[0x3aa0+i]&0x40)return MG_ENC_UNSUPPORTED;
   d=magitek_battle_check_end(&stage);
   if(d==MG_END_CONTINUE||d<0)return MG_ENC_UNSUPPORTED;
   if(d==MG_END_GAU_CHECK||d==MG_END_SHADOW_CHECK){
    d=random_end(&stage,rom,n);
    if(d<0)return MG_ENC_INVALID;
    if(d==MG_ENC_GAU_APPEARS||d==MG_ENC_SHADOW_LEAVES){*detail=d;return MG_ENC_SPECIAL;}
   }
   if(d==MG_END_VICTORY){
    MagitekVictoryTables tables;
    if(magitek_victory_tables(rom,n,&tables)!=1||magitek_battle_win_rewards_resolved(&stage,&next.xp)!=1||
       magitek_battle_finish_victory_resolved(&stage,&tables,&next.xp,&next.victory)!=1)return MG_ENC_UNSUPPORTED;
   }else if(magitek_battle_special_end(&stage,&next.suspended)!=1){*detail=d;return MG_ENC_SPECIAL;}
   next.phase=3;rc=MG_ENC_FADE;
  }else{
   /* Never free-run through an unresolved end or active renderer. */
   d=magitek_battle_check_end(&stage);
   if(d!=MG_END_CONTINUE){*detail=d;return MG_ENC_GRAPHICS;}
   for(unsigned i=0;i<20;i+=2)if(stage.wram[0x3aa0+i]&0x40){*detail=MG_CLOCK_ACTION;return MG_ENC_GRAPHICS;}
   stage.prev_joypad=stage.joypad;stage.joypad=joypad;
   d=magitek_battle_ordinary_frame_ex(&stage,rom,n,&h);
   if(d<0)return MG_ENC_INVALID;
   if(d==MG_CLOCK_SPECIAL||d==MG_CLOCK_READY||d==MG_CLOCK_ACTION||d==MG_CLOCK_PAUSED){*detail=d;return MG_ENC_GRAPHICS;}
   rc=d==MG_CLOCK_PHYSICAL_HIT?MG_ENC_GRAPHICS:MG_ENC_COMBAT;
  }
 }else{
  if(signal||stage.mode!=MG_MODE_BATTLE)return MG_ENC_INVALID;
  d=magitek_battle_terminate_resolved(&stage,&next.suspended,&next.victory);
  if(d<0)return MG_ENC_UNSUPPORTED;
  rc=MG_ENC_FADE;
  if(d==1){if(load_map(&stage,&next,rom,n))return MG_ENC_UNSUPPORTED;next.phase=0;rc=MG_ENC_RETURNED;}
 }
 *s=stage;*e=next;*hit=h;*detail=d;return rc;
}
