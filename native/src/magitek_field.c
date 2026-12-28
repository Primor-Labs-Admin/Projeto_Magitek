/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#include "magitek.h"

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static void wr16(uint8_t *p, uint16_t n) { p[0] = (uint8_t)n; p[1] = (uint8_t)(n >> 8); }
static uint32_t rd24(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16); }
static void wr24(uint8_t *p, uint32_t n) { p[0] = (uint8_t)n; p[1] = (uint8_t)(n >> 8); p[2] = (uint8_t)(n >> 16); }

/* Object records are 0x29 bytes. First 48 records are actors/NPCs;
 * camera (0x07b0) and special/sentinel (0x07d9) excluded intentionally. */
int magitek_party_object_offset(const MagitekState *st) {
    if (!st) return -1;
    uint16_t p = rd16(&st->wram[WRAM_PARTY_PTR]);
    return p < 48u * 0x29u && p % 0x29u == 0 ? (int)p : -1;
}
int magitek_refresh_party_tile(MagitekState *st) {
    int p = magitek_party_object_offset(st);
    if (p < 0) return -1;
    /* FieldMain computes each tile from the 16-bit pixel position, not scroll or facing. */
    st->wram[WRAM_PLAYER_X] = (uint8_t)(rd16(&st->wram[WRAM_OBJ_X + 1u + p]) >> 4);
    st->wram[WRAM_PLAYER_Y] = (uint8_t)(rd16(&st->wram[WRAM_OBJ_Y + 1u + p]) >> 4);
    return 0;
}
int magitek_move_party_fixed(MagitekState *st, int16_t vx, int16_t vy) {
    int p = magitek_party_object_offset(st);
    if (p < 0) return -1;
    /* Isolated 24-bit position addition from MoveObjs; no collision or event simulation. */
    uint8_t *x = &st->wram[WRAM_OBJ_X + p], *y = &st->wram[WRAM_OBJ_Y + p];
    wr24(x, (rd24(x) + (uint32_t)(int32_t)vx) & 0xffffffu);
    wr24(y, (rd24(y) + (uint32_t)(int32_t)vy) & 0xffffffu);
    return 0;
}
/* CalcObjMoveDir, normal speed table. Values are 1/256 pixel per frame.
 * All 16 directions preserved; caller must separately validate collision. */
int magitek_object_velocity(uint8_t speed, uint8_t direction, int16_t *vx, int16_t *vy) {
    static const uint8_t mult[10]={1,2,4,8,16,32,16,8,4,2};
    static const int8_t hx[16]={0,64,0,-64,64,64,-64,-64,32,64,64,32,-32,-64,-64,-32};
    static const int8_t hy[16]={-64,0,64,0,-64,64,64,-64,-64,-32,32,64,64,32,-32,-64};
    if(speed>=10 || !direction || direction>16 || !vx || !vy) return -1;
    *vx=(int16_t)(hx[direction-1]*mult[speed]); *vy=(int16_t)(hy[direction-1]*mult[speed]);
    return 0;
}
/* Pure decision subset of CheckPlayerMove (field/player.asm @4e35..@4ec4).
 * Properties are supplied by caller; no map loading, door checks or object-map mutation. */
int magitek_can_enter_tile(uint8_t current, uint8_t passability, uint8_t dest,
                           uint8_t z, uint8_t occupied, uint8_t direction) {
    static const uint8_t masks[4]={8,1,4,2};
    if (!direction || direction>4) return -1;
    if (!(passability & masks[direction-1]) || (dest & 7u)==7u) return 0;
    if (current & 4u) {
        if (dest & ((z & 1u)?2u:1u)) return 0;
    } else if ((dest & 3u)!=3u) {
        if ((current & 3u)==3u) { if (dest & 4u) return 0; }
        else if (((current & 3u)^3u)&dest) return 0;
    }
    if (occupied) {
        if (!(dest & 4u) || (current & 7u)==1u) return 0;
        if ((current & 7u)!=2u && z!=2u) return 0;
    }
    return 1;
}
/* CheckPlayerMove @4e25..@4e35, normal cardinal speed selection. */
uint8_t magitek_player_cardinal_speed(uint8_t event_flags, uint8_t relic_flags) {
    return (!(event_flags & 2u) && (relic_flags & 0x20u)) ? 3u : 2u;
}
/* Only the background update gate from UpdatePlayerMovement @48a1..@48bc. */
int magitek_bg_movement_ready(uint8_t bg1, uint8_t bg2, uint8_t bg3) {
    return (bg1==0 || bg1==5) && (bg2==0 || bg2==5) && (bg3==0 || bg3==5);
}
void magitek_inc_steps(MagitekState *st) {
    if(!st) return;
    uint32_t n=rd24(&st->wram[0x1866u]);
    if(n!=9999999u) wr24(&st->wram[0x1866u],(n+1)&0xffffffu);
}
void magitek_field_init(MagitekState *st, uint16_t map_id, uint8_t x, uint8_t y) {
    if (!st || map_id > 0x3ffu) return;
    if (!st->initialized) magitek_reset(st);
    wr16(&st->wram[WRAM_MAP_ID_LO], map_id);
    wr16(&st->wram[WRAM_ACTIVE_MAP], map_id);
    wr16(&st->wram[WRAM_PARTY_PTR], 0);
    wr24(&st->wram[WRAM_OBJ_X], (uint32_t)x << 12);
    wr24(&st->wram[WRAM_OBJ_Y], (uint32_t)y << 12);
    st->wram[WRAM_START_X] = x; st->wram[WRAM_START_Y] = y;
    st->wram[WRAM_MAP_LOAD_EN] = 0;
    st->wram[0x0875u]=2;
    wr24(&st->wram[0xe5u],0xca0000u);
    magitek_refresh_party_tile(st);
    st->mode = MG_MODE_FIELD;
}
typedef struct {
    const uint8_t *tiles, *properties, *occupancy;
    size_t count;
    unsigned width, height;
    uint8_t z;
    uint8_t timed;
} MapMoveContext;

static void field_step(MagitekState *st, const MapMoveContext *map) {
    if (!st) return;
    uint16_t edge = (uint16_t)(st->joypad & (uint16_t)(~st->prev_joypad));
    /* Prototype state transitions only. Does not implement original menu/event engine. */
    if (st->mode == MG_MODE_MENU) { if (edge & BTN_B) st->mode = MG_MODE_FIELD; return; }
    if ((st->wram[0x1eb9] & 0x80u) || st->wram[WRAM_MAP_LOAD_EN] || st->wram[0x59] || st->wram[0x55e] || rd24(&st->wram[0xe5u]) != 0xca0000u) return;
    if (st->mode == MG_MODE_FIELD && (edge & BTN_X)) {
        int o=magitek_party_object_offset(st);
        if (o>=0 && !(st->wram[0x1eb8u]&0x04u) && !st->wram[0x56u] && !st->wram[0x4au] && !st->wram[0x087eu+o] && !(rd24(&st->wram[WRAM_OBJ_X+o])&0xfffu) && !(rd24(&st->wram[WRAM_OBJ_Y+o])&0xfffu)) st->mode=MG_MODE_MENU;
        return;
    }
    int p = magitek_party_object_offset(st);
    if (p < 0) return;
    uint32_t x=rd24(&st->wram[WRAM_OBJ_X+p]), y=rd24(&st->wram[WRAM_OBJ_Y+p]);
    int16_t vx=0, vy=0;
    if(map && map->timed) magitek_refresh_party_tile(st);
    /* MoveObjs retains velocity between tile boundaries, even if input changes.
       This is the party-only subset; collision and event decisions remain scaffolds. */
    if ((x | y) & 0xfffu) {
        vx=(int16_t)rd16(&st->wram[0x0871u+p]);
        vy=(int16_t)rd16(&st->wram[0x0873u+p]);
    } else {
        uint8_t dir=0;
        if (st->joypad & BTN_RIGHT) dir=2;
        else if (st->joypad & BTN_LEFT) dir=4;
        else if (st->joypad & BTN_UP) dir=1;
        else if (st->joypad & BTN_DOWN) dir=3;
        if (dir && map && map->timed && !magitek_bg_movement_ready(st->wram[0x55a],st->wram[0x55b],st->wram[0x55c])) dir=0;
        if (dir && map) {
            unsigned tx=x>>12,ty=y>>12;
            int nx=(int)tx,ny=(int)ty;
            if(dir==1)--ny;else if(dir==2)++nx;else if(dir==3)++ny;else --nx;
            uint8_t occupied=0;
            if(map->occupancy && nx>=0 && ny>=0 && nx<(int)map->width && ny<(int)map->height)
                occupied=map->occupancy[(unsigned)ny*map->width+(unsigned)nx]!=0;
            if(magitek_probe_map_move(map->tiles,map->count,map->width,map->height,map->properties,512,
                                      tx,ty,map->timed?st->wram[0xb2]:map->z,occupied,dir)!=1) {
                st->wram[WRAM_OBJ_FACING+p]=(uint8_t)(dir-1u);
                dir=0;
            } else {
                if(map->timed) {
                    uint8_t prop=map->properties[map->tiles[ty*map->width+tx]] & 7u;
                    if(prop<3u) st->wram[0xb2]=prop;
                }
                st->wram[0x0875u+p]=magitek_player_cardinal_speed(st->wram[0x1eb8u],st->wram[0x11dfu]);
            }
        }
        st->wram[0x087eu+p]=dir;
        if (dir && magitek_object_velocity(st->wram[0x0875u+p],dir,&vx,&vy)==0) {
            st->wram[WRAM_OBJ_FACING+p]=(uint8_t)(dir-1u);
        }
        if ((vx<0 && x<(uint32_t)(-(int32_t)vx)) || (vx>0 && x>0xffffffu-(uint32_t)vx)) vx=0;
        if ((vy<0 && y<(uint32_t)(-(int32_t)vy)) || (vy>0 && y>0xffffffu-(uint32_t)vy)) vy=0;
        if (vx || vy) magitek_inc_steps(st);
        st->wram[0x0886u+p]=(uint8_t)((vx || vy)!=0);
    }
    wr16(&st->wram[0x0871u+p],(uint16_t)vx);
    wr16(&st->wram[0x0873u+p],(uint16_t)vy);
    magitek_move_party_fixed(st,vx,vy);
    if (!(map && map->timed) && !((rd24(&st->wram[WRAM_OBJ_X+p]) | rd24(&st->wram[WRAM_OBJ_Y+p])) & 0xfffu)) {
        wr16(&st->wram[0x0871u+p],0);
        wr16(&st->wram[0x0873u+p],0);
        st->wram[0x087eu+p]=0; /* prototype idle state for menu guard */
    }
    if (!(map && map->timed)) magitek_refresh_party_tile(st);
}
void magitek_field_step(MagitekState *st) { field_step(st,0); }

/* Opt-in one-frame field step with validated real-map collision context.
 * Legacy magitek_step retains its existing behavior/ABI. No entrance execution,
 * object-map mutation, wrapping, dynamic Z updates, or event interpreter. */
static int step_map_impl(MagitekState *st, uint16_t joypad, uint16_t map_id,
                     const uint8_t *tiles, size_t tile_count, unsigned width, unsigned height,
                     const uint8_t *properties, size_t property_count,
                     const uint8_t *occupancy, size_t occupancy_count, uint8_t z, uint8_t timed) {
    if(!st || !st->initialized || (st->mode!=MG_MODE_FIELD && st->mode!=MG_MODE_MENU) ||
       joypad>4095 || map_id!=magitek_get_map_id(st) || !tiles || !properties ||
       !width || !height || width>128 || height>128 || tile_count!=(size_t)width*height ||
       property_count!=512 || z>3 || (occupancy ? occupancy_count!=tile_count : occupancy_count!=0)) return -1;
    int p=magitek_party_object_offset(st);
    if(p<0 || (rd24(&st->wram[WRAM_OBJ_X+p])>>12)>=width ||
               (rd24(&st->wram[WRAM_OBJ_Y+p])>>12)>=height) return -1;
    uint32_t fx=rd24(&st->wram[WRAM_OBJ_X+p]),fy=rd24(&st->wram[WRAM_OBJ_Y+p]);
    if((fx|fy)&0xfffu){
        int32_t nx=(int32_t)fx+(int16_t)rd16(&st->wram[0x0871u+p]);
        int32_t ny=(int32_t)fy+(int16_t)rd16(&st->wram[0x0873u+p]);
        if(nx<0 || ny<0 || nx>=(int32_t)(width<<12) || ny>=(int32_t)(height<<12))return -1;
    }
    MapMoveContext ctx={tiles,properties,occupancy,tile_count,width,height,z,timed};
    if(timed && st->wram[0xb2]>3) return -1;
    st->prev_joypad=st->joypad; st->joypad=joypad; st->frame_count++;
    field_step(st,&ctx);
    return 0;
}
int magitek_step_map(MagitekState *st, uint16_t joypad, uint16_t map_id,
 const uint8_t *tiles, size_t tile_count, unsigned width, unsigned height,
 const uint8_t *properties, size_t property_count, const uint8_t *occupancy,
 size_t occupancy_count, uint8_t z) {
 return step_map_impl(st,joypad,map_id,tiles,tile_count,width,height,properties,property_count,occupancy,occupancy_count,z,0);
}
/* Experimental frame ordering, live Z from WRAM; static occupancy still caller-owned. */
int magitek_step_map_timed(MagitekState *st, uint16_t joypad, uint16_t map_id,
 const uint8_t *tiles, size_t tile_count, unsigned width, unsigned height,
 const uint8_t *properties, size_t property_count, const uint8_t *occupancy,
 size_t occupancy_count, uint8_t z) {
 return step_map_impl(st,joypad,map_id,tiles,tile_count,width,height,properties,property_count,occupancy,occupancy_count,z,1);
}
uint16_t magitek_get_map_id(const MagitekState *st) {
    return st ? (uint16_t)(rd16(&st->wram[WRAM_ACTIVE_MAP]) & 0x03ffu) : 0;
}
uint16_t magitek_get_saved_map_word(const MagitekState *st) { return st ? rd16(&st->wram[WRAM_MAP_ID_LO]) : 0; }
uint8_t magitek_get_player_x(const MagitekState *st) { return st ? st->wram[WRAM_PLAYER_X] : 0; }
uint8_t magitek_get_player_y(const MagitekState *st) { return st ? st->wram[WRAM_PLAYER_Y] : 0; }
uint32_t magitek_get_gil(const MagitekState *st) { return st ? rd24(&st->wram[WRAM_GIL_LO]) : 0; }
uint8_t magitek_get_rng(const MagitekState *st) { return st ? st->wram[WRAM_RNG_CURSOR] : 0; }

/* Offline map collision probe using actual decompressed BG1 and terrain tables.
 * Does not mutate WRAM or implement scrolling wrap, dynamic NPCs or event gates. */
int magitek_probe_map_move(const uint8_t *tiles, size_t tile_count,
                           unsigned width, unsigned height,
                           const uint8_t *properties, size_t property_count,
                           unsigned x, unsigned y, uint8_t z, uint8_t occupied,
                           uint8_t direction) {
    if (!tiles || !properties || !width || !height || width>128 || height>128 ||
        tile_count!=(size_t)width*height || property_count!=512 || x>=width || y>=height || direction<1 || direction>4) return -1;
    int nx=(int)x,ny=(int)y;
    switch(direction){case 1:--ny;break;case 2:++nx;break;case 3:++ny;break;case 4:--nx;break;}
    if(nx<0||ny<0||nx>=(int)width||ny>=(int)height)return 0;
    uint8_t cur=tiles[y*width+x], dst=tiles[(unsigned)ny*width+(unsigned)nx];
    return magitek_can_enter_tile(properties[cur],properties[256u+cur],properties[dst],z,occupied,direction);
}
