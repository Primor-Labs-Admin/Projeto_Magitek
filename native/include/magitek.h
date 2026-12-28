/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#ifndef MAGITEK_H
#define MAGITEK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAGITEK_WRAM_SIZE (128u * 1024u)
#define MAGITEK_SRAM_SIZE (8u * 1024u)

/* Joypad bitmasks matching SNES / Libretro standard */
#define BTN_B      (1u << 0)
#define BTN_Y      (1u << 1)
#define BTN_SELECT (1u << 2)
#define BTN_START  (1u << 3)
#define BTN_UP     (1u << 4)
#define BTN_DOWN   (1u << 5)
#define BTN_LEFT   (1u << 6)
#define BTN_RIGHT  (1u << 7)
#define BTN_A      (1u << 8)
#define BTN_X      (1u << 9)
#define BTN_L      (1u << 10)
#define BTN_R      (1u << 11)

/* Exact FF3 USA 1.0 WRAM offsets ($7E0000-$7FFFFF) */
#define WRAM_CONST_ZERO   0x0000u
#define WRAM_CONST_FFFF   0x0002u
#define WRAM_FIELD_FADE   0x004Au
#define WRAM_MAP_LOAD_EN  0x0084u
#define WRAM_RNG_CURSOR   0x1F6Du  /* field RNG index, not $E0 (color math) */
#define WRAM_GIL_LO       0x1860u
#define WRAM_ITEM_IDS     0x1869u
#define WRAM_ITEM_QTYS    0x1969u
#define WRAM_MAP_ID_LO    0x1F64u
#define WRAM_MAP_ID_HI    0x1F65u
#define WRAM_SCROLL_X     0x1F66u
#define WRAM_SCROLL_Y     0x1F67u
#define WRAM_SAVED_FACING 0x1F68u
#define WRAM_ACTIVE_MAP   0x0082u
#define WRAM_PLAYER_X     0x00AFu
#define WRAM_PLAYER_Y     0x00B0u
#define WRAM_PARTY_PTR    0x0803u
#define WRAM_OBJ_X        0x0869u /* fixed-point: 1/256 pixel */
#define WRAM_OBJ_Y        0x086Cu
#define WRAM_OBJ_FACING   0x087Fu
#define WRAM_START_X      0x1FC0u
#define WRAM_START_Y      0x1FC1u

typedef enum {
    MG_MODE_BOOT = 0,
    MG_MODE_TITLE = 1,
    MG_MODE_FIELD = 2,
    MG_MODE_MENU = 3,
    MG_MODE_BATTLE = 4
} MagitekMode;

typedef struct {
    uint8_t wram[MAGITEK_WRAM_SIZE];
    uint8_t sram[MAGITEK_SRAM_SIZE];
    uint32_t frame_count;
    uint16_t joypad;
    uint16_t prev_joypad;
    MagitekMode mode;
    uint8_t initialized;
} MagitekState;

/* ABI guard: do not load an incompatible ctypes structure. */
uint32_t magitek_abi_version(void);
size_t magitek_state_size(void);
void magitek_reset(MagitekState *st);
int magitek_set_context(MagitekState *st, int mode, uint32_t frame_count, uint16_t joypad);
uint16_t magitek_get_saved_map_word(const MagitekState *st);
int magitek_party_object_offset(const MagitekState *st);
int magitek_refresh_party_tile(MagitekState *st);
int magitek_move_party_fixed(MagitekState *st, int16_t vx, int16_t vy);
int magitek_object_velocity(uint8_t speed, uint8_t direction, int16_t *vx, int16_t *vy);
int magitek_step_map(MagitekState *st, uint16_t joypad, uint16_t map_id,
                     const uint8_t *tiles, size_t tile_count, unsigned width, unsigned height,
                     const uint8_t *properties, size_t property_count,
                     const uint8_t *occupancy, size_t occupancy_count, uint8_t z);
int magitek_step_map_timed(MagitekState *st, uint16_t joypad, uint16_t map_id,
                     const uint8_t *tiles, size_t tile_count, unsigned width, unsigned height,
                     const uint8_t *properties, size_t property_count,
                     const uint8_t *occupancy, size_t occupancy_count, uint8_t z);
int magitek_probe_map_move(const uint8_t *tiles, size_t tile_count, unsigned width, unsigned height,
                           const uint8_t *properties, size_t property_count, unsigned x, unsigned y,
                           uint8_t z, uint8_t occupied, uint8_t direction);
int magitek_can_enter_tile(uint8_t current, uint8_t passability, uint8_t dest, uint8_t z, uint8_t occupied, uint8_t direction);
uint8_t magitek_player_cardinal_speed(uint8_t event_flags, uint8_t relic_flags);
int magitek_bg_movement_ready(uint8_t bg1, uint8_t bg2, uint8_t bg3);
void magitek_inc_steps(MagitekState *st);
int magitek_field_rand(MagitekState *st, const uint8_t *table, size_t size);
int magitek_get_character(const MagitekState *st, unsigned slot, uint8_t *out, size_t size);
int magitek_give_gil(MagitekState *st, uint16_t amount);
int magitek_take_gil(MagitekState *st, uint16_t amount);
int magitek_load_wram(MagitekState *st, const uint8_t *buf, size_t len);
int magitek_load_sram(MagitekState *st, const uint8_t *buf, size_t len);
void magitek_step(MagitekState *st, uint16_t joypad, uint32_t frames);

enum { MG_EVENT_INVALID=-2, MG_EVENT_UNSUPPORTED=-1, MG_EVENT_IDLE=0, MG_EVENT_CONTINUE=1, MG_EVENT_YIELD=2, MG_EVENT_BUDGET=3, MG_EVENT_WAIT=4, MG_EVENT_WAIT_STARTED=5, MG_EVENT_BATTLE_PENDING=6 };
int magitek_event_step(MagitekState *s,const uint8_t *rom,size_t size);
int magitek_event_run(MagitekState *s,const uint8_t *rom,size_t size,unsigned budget,unsigned *executed);
int magitek_begin_object_script(MagitekState *s,const uint8_t *rom,size_t size);
int magitek_create_object(MagitekState *s,unsigned id);
int magitek_sort_active_objects(MagitekState *s);
int magitek_object_scripts_frame(MagitekState *s,const uint8_t *rom,size_t size,unsigned budget);
int magitek_dialog_end_frame(MagitekState *s,uint16_t joypad);
int magitek_event_frame(MagitekState *s,const uint8_t *rom,size_t size,unsigned budget,unsigned *executed);
int magitek_step_event_frame(MagitekState *s,uint16_t joypad,const uint8_t *rom,size_t size,unsigned budget,unsigned *executed);
typedef struct { uint16_t target,raw_target; uint8_t x,y; } MagitekEntrance;
int magitek_resolve_entrance(const uint8_t *records,size_t size,int is_long,uint8_t x,uint8_t y,MagitekEntrance *out);
int magitek_capture_occupancy(const MagitekState *s,uint8_t *out,size_t count,unsigned width,unsigned height);
int magitek_npc_switch(const MagitekState *s,unsigned id);
/* GD65: ordinary submap request only; pending load, not map initialization. */
int magitek_request_event_map(MagitekState *s,uint16_t raw,uint8_t x,uint8_t y,uint8_t startup,int fade);
int magitek_request_entrance(MagitekState *s,const MagitekEntrance *e,int is_long);
/* Trigger dispatch from a validated table of 5-byte records. */
int magitek_event_trigger_at(MagitekState *s,const uint8_t *records,size_t size);
/* Actual USA 1.0 ROM pointer table: kind 0 event, 1 short entrance, 2 long entrance. */
int magitek_map_records(const uint8_t *rom,size_t size,unsigned map_id,unsigned kind,const uint8_t **records,size_t *length);
enum { MG_FIELD_INVALID=-1, MG_FIELD_OK=0, MG_FIELD_EVENT=1, MG_FIELD_MAP_PENDING=2, MG_FIELD_CONTROL_WAIT=3, MG_FIELD_UNSUPPORTED=4, MG_FIELD_BATTLE_PENDING=5 };
/* Partial opt-in scheduler with live occupancy. No actual map load or object scripts. */
int magitek_step_map_runtime(MagitekState *s,uint16_t joypad,uint16_t map_id,const uint8_t *rom,size_t rom_size,
 const uint8_t *tiles,size_t tile_count,unsigned width,unsigned height,const uint8_t *properties,size_t property_count,
 unsigned budget,int *event_status,unsigned *executed);
/* Field subsystem (T09) */
void magitek_field_init(MagitekState *st, uint16_t map_id, uint8_t x, uint8_t y);
void magitek_field_step(MagitekState *st);
uint16_t magitek_get_map_id(const MagitekState *st);
uint8_t magitek_get_player_x(const MagitekState *st);
uint8_t magitek_get_player_y(const MagitekState *st);
uint32_t magitek_get_gil(const MagitekState *st);
uint8_t magitek_get_rng(const MagitekState *st);

/* Menu / Inventory subsystem (T12) */
int magitek_inventory_count(const MagitekState *st, uint8_t item_id);
int magitek_inventory_add(MagitekState *st, uint8_t item_id, uint8_t qty);
int magitek_inventory_take(MagitekState *st, uint8_t item_id);

/* Battle ATB / Damage subsystem (T13) */
/* INT-05: decision from already-updated living masks; not termination. */
enum { MG_END_INVALID=-1, MG_END_UNSUPPORTED=-2, MG_END_CONTINUE=0,
 MG_END_VICTORY=1, MG_END_DEFEAT=2, MG_END_WARP=3, MG_END_TIMER=4,
 MG_END_ENGULFED=5, MG_END_GAU_LEAP=6, MG_END_BANON=7,
 MG_END_IMMEDIATE=8, MG_END_GAU_RAGE=9, MG_END_FINAL_STAGE=10,
 MG_END_GAU_CHECK=11, MG_END_SHADOW_CHECK=12, MG_END_COLOSSEUM=13 };
int magitek_battle_check_end(const MagitekState *s);
typedef struct {
 uint32_t total_exp,exp_per_survivor,gil_award,gil_before,gil_after;
 uint32_t exp_before[4],exp_award[4],exp_after[4];
 uint8_t survivors,cat_hood,applied;
} MagitekWinRewards;
/* Return 1 applied, 0 already applied or not ordinary victory, -1 invalid.
 * Zero receipt once per battle. Only XP and gil are committed. */
int magitek_battle_win_rewards(MagitekState *s,MagitekWinRewards *receipt);

/* Legacy prototype, NOT original combat algorithm. */
uint16_t magitek_calc_damage(uint16_t atk, uint16_t def, uint8_t rng_val);
/* Isolated original CalcDmgMod helpers: 16-bit arithmetic, no ATB or target logic. */
uint16_t magitek_damage_fraction(uint16_t damage, uint8_t factor);
uint16_t magitek_damage_variance(uint16_t damage, uint8_t rand_byte);
uint16_t magitek_damage_defense(uint16_t damage, uint8_t defense);
uint16_t magitek_damage_cap(uint16_t previous, uint16_t delta);

/* GD80/MGAS-INT-01: scoped battle tables and ATB arithmetic. Battle data
 * APIs formation, monster, load_tables, load_monster_stats, random, ai_start,
 * ai_attack, rand_target, player_prepare, player_hit_frame, monster_hit_frame
 * and ordinary_frame (including _ex) accept caller-verified USA 1.0 ROM or
 * immutable validated MGAS with required typed sections. Animation APIs accept MGAS type 13 (bounded script interval); field
 * APIs still require their original data sources. No complete scheduler. */
int magitek_battle_formation(const uint8_t *,size_t,unsigned,uint8_t *,size_t);
int magitek_battle_monster(const uint8_t *,size_t,unsigned,uint8_t *,size_t);
int magitek_battle_load_tables(MagitekState *,const uint8_t *,size_t,unsigned);
uint16_t magitek_atb_constant(uint8_t,uint8_t,uint8_t,uint8_t);
int magitek_atb_add(uint16_t,uint16_t,uint16_t *);
int magitek_battle_slot(const uint8_t *,size_t,unsigned,uint16_t *,uint8_t *);
int magitek_battle_load_monster_stats(MagitekState *,const uint8_t *,size_t,unsigned,unsigned);

/* GD100: scoped battle-clock projection, stops at unsupported boundaries. */
enum { MG_CLOCK_INVALID=-1, MG_CLOCK_IDLE=0, MG_CLOCK_TICK=1, MG_CLOCK_PAUSED=2, MG_CLOCK_READY=3, MG_CLOCK_ACTION=4, MG_CLOCK_SPECIAL=5 };
int magitek_battle_clock_frame(MagitekState *);
typedef struct { uint8_t actor,command,attack; uint16_t targets; } MagitekPendingAction;
int magitek_battle_peek_action(const MagitekState *,MagitekPendingAction *);
/* GD210 scoped player command pipeline: explicit single enemy, Fight or
 * offensive Magitek beam. submit: 1 accepted, 0 refused, negative invalid/full.
 * get_player_actions: count or negative; prepare/wait: 0/1 or negative.
 * These APIs do not execute a hit or graphics. */
int magitek_battle_player_submit(MagitekState *,unsigned,uint8_t,uint8_t,uint16_t);
int magitek_battle_get_player_actions(MagitekState *);
int magitek_battle_player_prepare(MagitekState *,const uint8_t *,size_t);
int magitek_battle_player_wait_tick(MagitekState *,unsigned);

/* GD115: scoped, opt-in menu-ready projection and queue primitives. */
enum { MG_CLOCK_MENU_READY=6, MG_CLOCK_MONSTER_PREPARED=7 };
int magitek_battle_clock_menu_frame(MagitekState *);
int magitek_battle_clock_prepare_frame(MagitekState *);
int magitek_battle_ring_push(MagitekState *,unsigned,unsigned);
int magitek_battle_ring_pop(MagitekState *,unsigned,uint8_t *);
int magitek_battle_action_append(MagitekState *,unsigned,uint8_t,uint8_t,uint16_t,uint16_t);
int magitek_battle_action_read(MagitekState *,unsigned,MagitekPendingAction *,uint16_t *,int);
int magitek_battle_random(MagitekState *,const uint8_t *,size_t,unsigned);
int magitek_battle_ai_start(const uint8_t *,size_t,unsigned,uint16_t *);
int magitek_battle_ai_attack(MagitekState *,const uint8_t *,size_t,uint16_t *,uint8_t *);

int magitek_battle_rand_target(MagitekState *,const uint8_t *,size_t,uint16_t,uint16_t *);
uint16_t magitek_monster_physical_base(uint8_t,uint8_t,uint8_t,int);
int magitek_battle_apply_nonlethal(MagitekState *,unsigned,uint16_t);

/* GD130: ordinary enemy hit projection, through first HP application.
 * Does not execute graphics, aftermath, lethal hits, miss or critical paths.
 * Return 1 on supported hit, 0 for unsupported state (unchanged), -1 for invalid inputs.
 * Input state must be at a prepared monster action's next ATB tick.
 * A successful call ends mid-action, NOT at a safe general next-frame boundary. */
typedef struct {
    uint16_t targets, base_damage, damage, hp_before, hp_after;
    uint8_t actor, attack, hit_rate, hit_roll, critical_roll, variance_roll, rng_calls;
} MagitekPhysicalHit;
uint16_t magitek_player_physical_base(uint8_t,uint8_t,uint8_t);
int magitek_battle_player_hit_frame(MagitekState *,const uint8_t *,size_t,MagitekPhysicalHit *);
int magitek_battle_player_hit_frame_ex(MagitekState *,const uint8_t *,size_t,MagitekPhysicalHit *);
int magitek_battle_monster_hit_frame(MagitekState *,const uint8_t *,size_t,MagitekPhysicalHit *);
/* GD190 opt-in projection: ordinary Magitek-target miss, critical and bounded
 * lethal HP/status update. Not full death cleanup or animation. Unconsumed
 * rolls = 255; damage=0 is miss, hp_after=0 indicates a lethal hit. */
int magitek_battle_monster_hit_frame_ex(MagitekState *,const uint8_t *,size_t,MagitekPhysicalHit *);
/* Stable, ordinary, no-input battle loop. Hit ends mid-action; no intro or graphics. */
enum { MG_CLOCK_PHYSICAL_HIT=8 };
int magitek_battle_ordinary_frame(MagitekState *,const uint8_t *,size_t,MagitekPhysicalHit *);
/* GD190: opt-in extended hit outcomes and bounded state-based preparation/
 * execution dispatch. Call only when graphics no longer owns the loop.
 * Simultaneously nonempty preparation/execution rings and player commands
 * are explicit unsupported boundaries; KO cleanup is not implemented. */
int magitek_battle_ordinary_frame_ex(MagitekState *,const uint8_t *,size_t,MagitekPhysicalHit *);
/* Explicit animation-complete hook, not a timer or complete frame. */
int magitek_battle_finish_ordinary_hit(MagitekState *,unsigned actor);
int magitek_battle_animation_clock_frame(MagitekState *,unsigned interval,int finish_actor);
int magitek_battle_animation_clock_frame_ex(MagitekState *,unsigned interval,int finish_actor);

/* Batalha completa, com as rotinas do banco C2 conferidas contra o original.
 * Uma chamada = uma volta do laco principal (C2:0019): relogio, imediatas,
 * revides, preparo e execucao, de personagens e inimigos. Precisa da ROM
 * inteira. O frontend, opcional, recebe os pedidos graficos de C2:6411 (com a
 * WRAM que o modulo C1 leria) e diz quantos quadros cada volta esperou.
 * MG_FRAME_END: *end traz o MG_END_*. Experiencia, magias, itens, dinheiro e a
 * ficha dos personagens ja estao gravados na WRAM; nao chame em seguida
 * magitek_battle_win_rewards. Falta so a volta ao mapa.
 * Nao e reentrante (o gancho grafico e unico no processo). */
typedef struct {
 void (*graphics)(void *user,uint8_t *wram,uint8_t command);
 void *user;
 unsigned frames; /* 0 vale 1 */
} MagitekBattleFront;
enum { MG_FRAME_INVALID=-1, MG_FRAME_IDLE=0, MG_FRAME_ACTED=1, MG_FRAME_END=2 };
/* Prepara a luta da formacao em $11E0 a partir da WRAM do campo. */
int magitek_battle_begin(MagitekState *,const uint8_t *rom,size_t,const MagitekBattleFront *);
int magitek_battle_frame(MagitekState *,const uint8_t *rom,size_t,const MagitekBattleFront *,int *end);
/* Qualquer comando de menu. 1 aceito, 0 menu fechado ou ordem repetida, -1 invalido, -2 cheio. */
int magitek_battle_player_order(MagitekState *,unsigned actor,uint8_t command,uint8_t attack,uint16_t targets);
int magitek_battle_resume_preparation(MagitekState *);
int magitek_battle_animation_release(MagitekState *);

/* GD170: bounded sprite-script interpreter, independent of battle clock.
 * Context flags describe the actor, not measured timing. No drawing or WRAM writes.
 * step: 0 waiting, 1 displayed frame, 2 end, -1 invalid, -2 unsupported.
 * Failed steps leave the thread unchanged. MGAS offsets are relative to D0
 * and restricted to the script interval [0,0x7fb2). */
typedef struct {
    uint16_t pc, loop_pc, return_pc;
    uint16_t loop_left;
    uint8_t rate, counter, active, loop_active, call_active;
    uint8_t frame, pose_left, pose_right, action, armor_action;
    uint8_t monster, needs_step, magitek;
    int32_t thread_x, thread_y, actor_x, actor_y;
} MagitekAnimThread;
int magitek_anim_start(MagitekAnimThread *,const uint8_t *,size_t,uint16_t,unsigned,unsigned,unsigned);
/* Start by original D1:EAD8 pointer table index (0..659), not effect ID. */
int magitek_anim_start_index(MagitekAnimThread *,const uint8_t *,size_t,unsigned,unsigned,unsigned,unsigned);
int magitek_anim_step(MagitekAnimThread *,const uint8_t *,size_t);
/* GD190: simultaneous sprite threads and one ordinary graphics clock frame.
 * Initialize individual slots with magitek_anim_start. Zero unused slots.
 * On success returns MG_CLOCK_IDLE or MG_CLOCK_TICK. Masks report thread
 * state only, NOT completion of the overall attack. Any failure is atomic.
 * No trace interval, no external completion signal and no RNG advance. */
enum { MG_ANIM_GROUP_SLOTS=8 };
typedef struct { MagitekAnimThread threads[MG_ANIM_GROUP_SLOTS]; } MagitekAnimGroup;
typedef struct { uint8_t active_mask,displayed_mask,ended_mask; } MagitekAnimFrame;
int magitek_battle_anim_group_frame(MagitekState *,MagitekAnimGroup *,const uint8_t *,size_t,MagitekAnimFrame *);
/* INT-03: bounded sprite-only scheduler, up to 85 tracks. This is not the
 * original heterogeneous BG/esper scheduler. ABI4 state and old group API
 * unchanged. Each visible frame, blank, end and centered SFX is reported in
 * deterministic slot/opcode order. No automatic graphics release. */
enum { MG_SPRITE_TRACKS_MAX=85, MG_SPRITE_EVENTS_MAX=512 };
enum { MG_SPRITE_FRAME=1, MG_SPRITE_BLANK=2, MG_SPRITE_END=3, MG_SPRITE_SFX=4 };
typedef struct {
    MagitekAnimThread thread;
    uint8_t palette, priority, back_sprite, visible;
} MagitekSpriteTrack;
typedef struct { uint8_t kind,slot,value,pan; } MagitekSpriteEvent;
/* Caller's disjoint track/output arrays. On error all outputs and the
 * battle state remain unchanged. default_sfx resolves opcode 80/8c arg 0.
 * Events are notifications, not an SPC700 command transport. */
int magitek_battle_sprite_frame(MagitekState *,MagitekSpriteTrack *,size_t,
    const uint8_t *,size_t,uint8_t,MagitekSpriteEvent *,size_t,size_t *);


/* GD80: native map resource decoding, not full map initialization. */
int magitek_decode_lzss(const uint8_t *,size_t,uint8_t *,size_t,size_t *);
int magitek_map_layout(const uint8_t *,size_t,unsigned,unsigned,uint8_t *,size_t,unsigned *,unsigned *);
int magitek_map_terrain(const uint8_t *,size_t,unsigned,uint8_t *,size_t);

#ifdef __cplusplus
}
#endif

#endif
