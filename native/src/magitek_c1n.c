/* Batalha na tela (banco C1), decima quarta parte: as acoes da luta. O roteiro de cada
 * vez (em $76, quatro bytes por acao) e as partes dela (em $78, dezesseis bytes: quem
 * age, em quem, quem foi atingido) viram ataques com arma, magias e comandos. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"
#include "magitek_c1_piece.h"

#define FOE 0x80

static uint8_t *act(uint8_t *w, unsigned n){ return w + ((rd16(w + 0x76) + n) & 0xffff); }
static uint8_t *part(uint8_t *w, unsigned n){ return w + ((rd16(w + 0x78) + n) & 0xffff); }
static uint8_t *ally(uint8_t *w, unsigned field, unsigned who){ return w + field + (32 * who & 0xff); }
static unsigned row_of(const uint8_t *rom, unsigned who){ return rd16(rom + C2(0xce8b) + 2 * who); }
static uint8_t with_side(uint8_t who){ return who < 4 ? who : (uint8_t)(who | FOE); }

/* ---- quem age e quem recebe ---- */
void mg_c1_blow_ready(uint8_t *w){
    w[0x7b0e] = w[0x7b0f] = 1;
    w[0x60aa] = w[0x60ac] = w[0x60ad] = 0;
    w[0x99] = 0;
}
static void ally_flip(uint8_t *w, unsigned who){ *ally(w, 0x61be, who) ^= 0x40; }
static void foe_blink(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t color){
    w[0x10] = color;
    w[0x80db + y] = (w[0x80db + y] & 0xf1) | color;
    mg_c1_frames(w, rom, 4);
}
/* Quem age se vira para o alvo; o inimigo pisca duas vezes na primeira acao dele. */
void mg_c1_actor_face(uint8_t *w, const uint8_t *rom){
    unsigned who, y, x, turn;
    int aims;
    mg_c1_blow_ready(w);
    mg_c1_target_find(w);
    mg_c1_actor_find(w);
    aims = w[0x613d] | w[0x613e];
    if(!(w[0x10] & FOE)){
        y = w[0x10] & 3;
        if(aims && !w[0x62a4]){
            w[0x62a0 + y] = 1;
            *ally(w, 0x61d1, y) = 1;
            if(w[0x12] & FOE){
                y = w[0x10];
                x = foe_of(w[0x12] & 0x7f);
                wr16(w + 0x24, rd16(w + 0x8033 + (2 * y & 0xff)) & 0x1ff);
                wr16(w + 0x22, rd16(w + 0x800f + x) & 0x1ff);
                turn = w[0x7b10 + y] ? rd16(w + 0x24) >= rd16(w + 0x22) : rd16(w + 0x22) >= rd16(w + 0x24);
                if(turn){ w[0x7b10 + y] = !w[0x7b10 + y]; ally_flip(w, y); }
            }
        }
        if(!w[0x61ae + y]) w[0x61b2 + y] = w[0x7b10 + y];
        return;
    }
    x = foe_of(w[0x10] & 0x7f);
    if(aims && !(w[0x12] & FOE)){
        memcpy(w + 0x24, w + 0x8033 + 2 * (w[0x12] & 3), 2);
        memcpy(w + 0x22, w + 0x800f + x, 2);
        turn = w[0x80f3 + x] & 1 ? rd16(w + 0x24) >= rd16(w + 0x22) : rd16(w + 0x22) >= rd16(w + 0x24);
        if(turn) w[0x80f3 + x] ^= 1;
    }
    x >>= 1;
    if(w[0x618b + x]) return;
    w[0x618b + x]++;
    memset(w + 0x7f60, 0, 0x20);
    wr16(w + 0x7f62, 0xffff);
    who = foe_of(*part(w, 1) & 0x7f);
    w[0x7af0] = w[0x80db + who];
    foe_blink(w, rom, who, 6);
    foe_blink(w, rom, who, w[0x7af0]);
    foe_blink(w, rom, who, 6);
    foe_blink(w, rom, who, w[0x7af0]);
}
static void actor_stand(uint8_t *w){ if(*part(w, 1) < 4) *ally(w, 0x61bb, *part(w, 1)) = 0; }
void mg_c1_actor_begin(uint8_t *w, const uint8_t *rom){
    mg_c1_foes_colors_keep(w);
    mg_c1_targets_take(w);
    actor_stand(w);
    mg_c1_actor_face(w, rom);
}
static void spell_begin(uint8_t *w, const uint8_t *rom){
    w[0x62b0] = 0;
    mg_c1_foes_colors_keep(w);
    mg_c1_targets_take(w);
    mg_c1_actor_face(w, rom);
    mg_c1_blow_ready(w);
}
/* O aliado que agiu so volta ao lugar no fim da vez. */
void mg_c1_actor_out(uint8_t *w){
    mg_c1_actor_find(w);
    if(!(w[0x10] & FOE) && !w[0x62a4]) w[0x61ae + (w[0x10] & 3)]++;
}
/* Os aliados que sairam andam de volta. */
void mg_c1_allies_return(uint8_t *w, const uint8_t *rom){
    unsigned i;
    memset(w + 0x618b, 0, 6);
    for(i = 0; i < 4; i++) if(w[0x61ae + i] && w[0x7b10 + i] == w[0x61b2 + i]) ally_flip(w, i);
    w[0x7af1] = rom[C1(0x99c1) + w[0x64ba]];
    do{
        mg_c1_frame(w, rom);
        for(i = 0; i < 4; i++){
            if(!w[0x61ae + i]) continue;
            if(w[0x64ba]) w[0x64cc + i] = 1;
            wr16(w + 0x10, w[0x64ba] ? (w[0x61b2 + i] ? 0xffff : 1) : (w[0x61b2 + i] ? 0xfffd : 3));
            *ally(w, 0x61c1, i) = 0;
            *ally(w, 0x61c0, i) = 4;
            add16(ally(w, 0x61d4, i), rd16(w + 0x10));
        }
    }while(--w[0x7af1]);
    for(i = 0; i < 4; i++){
        if(w[0x61ae + i]){
            w[0x64cc + i] = 0;
            if(w[0x7b10 + i] == w[0x61b2 + i]) ally_flip(w, i);
            w[0x61ae + i] = 0;
            *ally(w, 0x61c0, i) = 0;
            w[0x61b2 + i] = 0xff;
        }
        *ally(w, 0x61d1, i) = 0;
        w[0x62a0 + i] = 0;
    }
}

/* ---- ataque com arma ---- */
/* Os lugares de todos, guardados antes que o ataque os mude. */
void mg_c1_spots_keep(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) memcpy(w + 0x813b + 4 * i, w + 0x61b7 + 32 * i, 4);
    for(i = 0; i < 6; i++){ memcpy(w + 0x814b + 4 * i, w + 0x80c3 + 2 * i, 2); memcpy(w + 0x814d + 4 * i, w + 0x80cf + 2 * i, 2); }
    memcpy(w + 0x816b, w + 0x800f, 0x3c);
}
void mg_c1_spots_back(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) memcpy(w + 0x61b7 + 32 * i, w + 0x813b + 4 * i, 4);
    for(i = 0; i < 6; i++){ memcpy(w + 0x80c3 + 2 * i, w + 0x814b + 4 * i, 2); memcpy(w + 0x80cf + 2 * i, w + 0x814d + 4 * i, 2); }
    memcpy(w + 0x800f, w + 0x816b, 0x3c);
    mg_c1_order_sort(w);
}
/* Quem se poe na frente do golpe (mascaras em 6 e 7 da parte) vai para junto de quem e protegido (8). */
void mg_c1_guards_place(uint8_t *w, const uint8_t *rom){
    static const uint16_t ALLY[5] = {0x61b7, 0x61b9, 0x8033, 0x803b, 0x8043}, ENEMY[5] = {0x80c3, 0x80cf, 0x800f, 0x801b, 0x8027};
    unsigned who = *part(w, 8), y, base, group, i, k, at;
    if(who < 4){
        memcpy(w + 0x14, w + 0x61b7 + 32 * who, 4);
        for(k = 0; k < 3; k++) memcpy(w + 0x24 + 2 * k, w + 0x8033 + 8 * k + 2 * who, 2);
        base = w[0x7b10 + who] ? 12 : 0;
    }else{
        y = foe_of(who & 0x7f);
        memcpy(w + 0x14, w + 0x800f + y, 2);
        memcpy(w + 0x16, w + 0x8027 + y, 2);
        for(k = 0; k < 3; k++) memcpy(w + 0x24 + 2 * k, w + 0x800f + 12 * k + y, 2);
        base = (w[0x80f3 + y] ^ w[0x617e + y]) & 1 ? 0 : 12;
    }
    for(group = 0; group < 2; group++){
        wr16(w + 0x22, base);
        w[0x18] = *part(w, 6 + group);
        for(i = 0; i < (group ? 6u : 4u); i++){
            if(w[0x18] & 1){
                memcpy(w + 0x10, rom + C1(0xbea1) + rd16(w + 0x22), 4);
                add16(w + 0x22, 4);
                for(k = 0; k < 5; k++){
                    at = (group ? ENEMY : ALLY)[k] + (group || k > 1 ? 2 * i : 32 * i);
                    wr16(w + at, rd16(w + (k < 2 ? 0x14 + 2 * k : 0x20 + 2 * k)) + rd16(w + (k == 0 || k == 2 ? 0x10 : 0x12)));
                }
            }
            w[0x18] >>= 1;
        }
        w[0x1a] = (uint8_t)i;
    }
}
/* Os desenhos da arma `which`: a mao de 7AF4 e o efeito no alvo. */
void mg_c1_weapon_load(uint8_t *w, const uint8_t *rom, uint8_t which){
    unsigned n, i;
    w[0x626a] = which;
    memcpy(w + 0x626b, rom + 0x2c0000 + (w[0x618a] ? 0xe6e8 : 0xe400) + 8 * which, 8);
    mg_c1_sheet_find(w, rom, w[0x626b + ((w[0x7af4] >> 7 ^ w[0x7b10 + (w[0x10] & 3)]) & 1)]);
    memcpy(w + 0x7b2d, w + 0x7aee, 2);
    mg_c1_sheet_tiles_weapon(w, rom, rd16(w + 0x7aea));
    mg_c1_blow_sprites(w, rom);
    n = w[0x626e];
    if(w[0x618a] && n >= 0x60) n += 0x200;
    mg_c1_sheet_find(w, rom, n);
    memcpy(w + 0x7b2f, w + 0x7aee, 2);
    memcpy(w + 0x7b31, w + 0x7aee, 2);
    mg_c1_sheet_tiles_back(w, rom, rd16(w + 0x7aea));
    mg_c1_mirror_actor(w);
    mg_c1_blow_maps_back(w, rom, 0x2c);
    mg_c1_blow_middle_back(w);
    mg_c1_blow_colors(w, rom, w[0x626d]);
    w[0x6167] = w[0x626f];
    for(i = 1; i < 7; i++) mg_c1_common_sprites(w, rom, (uint8_t)i);
    mg_c1_allies_marked(w);
}
/* As tres copias da peca `x` que formam um rastro, cada uma dois quadros atras da outra. */
static void piece_trace(uint8_t *w, unsigned x){
    static const uint16_t FIELD[4] = {0x64de, 0x6a2e, 0x6f7e, 0x74ce};
    unsigned k;
    for(k = 0; k < 4; k++){
        memcpy(w + FIELD[k] + x + 0x10, w + FIELD[k] + x, 0x10);
        memcpy(w + FIELD[k] + x + 0x20, w + FIELD[k] + x, 0x10);
    }
    w[0x6a45 + x] = (uint8_t)(w[0x6a35 + x] + 2);
    w[0x6a55 + x] = (uint8_t)(w[0x6a35 + x] + 4);
    w[0x7b0e] = w[0x7b0f] = 5;
}
/* O que a arma faz com o fundo e com o efeito, por 6270. */
void mg_c1_weapon_kind(uint8_t *w, const uint8_t *rom){
    unsigned kind = w[0x6270] & 0x7f, x;
    switch(kind){
    case 1:
        x = rd16(w + 0x7af6);
        if(!((w[FROM + x] | w[TO + x]) & FOE) && (w[0x201f] != 3 || (w[FROM + x] < 2) == (w[TO + x] < 2))) w[FLIP + x] ^= 0x40;
        piece_trace(w, x);
        return;
    case 3:
        mg_c1_actor_find(w);
        piece_trace(w, row_of(rom, w[0x10] & 0x7f));
        /* fallthrough */
    case 4: wr16(w + 0x10, 0x202); mg_c1_lines_shift_all(w, 0x10); break;
    case 0: wr16(w + 0x10, 0x102); mg_c1_lines_shift_all(w, 0x12); break;
    }
    if(kind != 3) w[0x7b0e] = w[0x7b0f] = 2;
}
/* Quem esta na frente do alvo na ordem de desenho passa para tras da camada do efeito. */
void mg_c1_target_below(uint8_t *w){
    unsigned x, who;
    mg_c1_target_now(w);
    for(x = 0; x < 0x28 && w[0x7a21 + x] != (w[0x12] & 0x7f); x += 4);
    for(; x < 0x28; x += 4){
        who = w[0x7a21 + x];
        if(who < 4) *ally(w, 0x61bd, who) = 0x20;
        else w[0x80dc + 2 * ((who - 4) & 7)] = 0x21;
    }
}
/* O comeco comum das duas pecas de um ataque com arma. */
static void swing_piece(uint8_t *w, const uint8_t *rom, unsigned x, unsigned art, unsigned script, uint8_t range){
    unsigned at = rd16(rom + 0x11ead8 + 2 * script);
    memcpy(w + 0x6a2f + x, w + art, 2);
    w[PRIORITY + x] = 6;
    wr16(w + 0x22, at);
    wr16(w + 0x6a31 + x, at + 2);
    w[0x24] = w[0x6a33 + x] = 0xd0;
    w[WAIT + x] = (uint8_t)((rom[0x100000 | at] >> 4) + 1);
    w[HIDDEN + x] = 0;
    w[0x6a35 + x] = 1;
    w[FRAME + x] = 0;
    w[0x6a37 + x] = range;
    w[ART + x] = 0;
    w[ANGLE + x] = 0;
    w[ART_WAIT + x] = 1;
    w[FROM + x] = w[0x10];
    w[TO + x] = w[0x12];
    mg_c1_point_start(w, rom, x);
    memcpy(w + START_X + x, w + 0x14, 4);
    memset(w + MOVE_X + x, 0, 4);
}
void mg_c1_swing(uint8_t *w, const uint8_t *rom){
    unsigned x, first, who, y, v, script, layer;
    uint8_t flip, range = 0x60;
    w[0x618a] = w[0xecbb] = *part(w, 0) & 1;
    mg_c1_foes_colors_keep(w);
    mg_c1_targets_take(w);
    mg_c1_actor_face(w, rom);
    w[0x6196] = *part(w, 0) & 0x20;
    wr16(w + 0x10, 0x400);
    mg_c1_video_copy(w, rom, 0x7f, 0xb400, 0x2400);
    if(!w[0x618a]) mg_c1_actor_out(w);
    w[0x7af4] = *act(w, 2) & 0x80;
    w[0x7af5] = *act(w, 3);
    mg_c1_actor_find(w);
    mg_c1_weapon_load(w, rom, w[0x7af5]);
    w[0xe9e7] = w[0x6271];
    mg_c1_spots_keep(w);
    mg_c1_guards_place(w, rom);
    mg_c1_actor_find(w);
    mg_c1_target_find(w);
    /* a arma, na mao de quem ataca */
    who = w[0x10];
    first = row_of(rom, who & 0x7f);
    script = who & FOE ? 0x62u : w[0x626b + ((w[0x7af4] >> 7 ^ w[0x7b10 + (who & 3)]) & 1)];
    if(who & FOE){ y = foe_of(who & 0xf); flip = w[0x80f3 + y] ^ w[0x617e + y] ^ 1; }
    else flip = w[0x7b10 + who];
    flip = (uint8_t)(flip << 6 & 0x40);
    w[FLIP + first] = flip;
    w[SIDE + first] = w[0x7af4] >> 7;
    swing_piece(w, rom, first, 0x7b2d, script, 0x60);
    memcpy(w + AT_X + first, w + 0x14, 4);
    mg_c1_point_end(w, rom, first);
    memcpy(w + END_X + first, w + 0x14, 4);
    w[ACTIVE + first] = 1;
    if(!(who & FOE)) w[LAYER + first] = 0x30;
    /* o efeito, em quem recebe */
    v = w[0x12] & FOE ? 0 : *part(w, 10 + w[0x12]);
    if(v){                                                                 /* o aliado aparou: escudo, faca... */
        v--;
        w[0xe9e7] = rom[C1(0xb759) + v];
        mg_c1_blow_colors_own(w, rom, rom[C1(0xb752) + v]);
        if(who & FOE) w[ACTIVE + first] = 0;
        w[0x626e] = rom[C1(0xb74b) + v];
        w[0x618a] = 0;
        range = 0x40;
        if((w[0x6270] & 0x7f) == 1) w[0x6270] &= 0x80;
    }
    if(range == 0x40 || w[0x6270] & 0x80){ x = row_of(rom, w[0x12] & 0x7f) + 0x10; layer = 0x30; }
    else{ x = 0x500; layer = 0x31; }
    w[LAYER + x] = (uint8_t)layer;
    wr16(w + 0x7af6, x);
    if(w[0x12] & FOE){ y = foe_of(w[0x12] & 0x7f); w[WIDE + x] = w[0x812f + y]; w[TALL + x] = w[0x8130 + y]; }
    else{ w[WIDE + x] = 2; w[TALL + x] = 3; }
    script = w[0x626e];
    if(w[0x618a] && script >= 0x60) script += 0x200;
    w[FLIP + x] = flip;
    w[SIDE + x] = 0;
    swing_piece(w, rom, x, 0x7b2f, script, range);
    mg_c1_point_end(w, rom, x);
    memcpy(w + END_X + x, w + 0x14, 4);
    memcpy(w + AT_X + x, w + 0x14, 4);
    v = 0;
    if(!(w[0x12] & FOE)) v = w[0x62a5 + (w[0x12] & 3)] = *part(w, 10 + (w[0x12] & 3));
    if(!v) v = *part(w, 4) | *part(w, 5);
    if(!v) w[0xe9e7] = 0x0d;                                                /* errou */
    w[ACTIVE + x] = v != 0;
    if(w[0x6196]){
        w[0x10] = 0;
        w[0x613f] = 0;
        w[0x22] = 1;
        w[0x26] = 0xd0;
        memcpy(w + 0x24, rom + 0x11ee28, 2);
        w[0x1c] = 1;
        mg_c1_piece_alone(w, rom, 0x510);
        w[LAYER + 0x510] |= 2;
        wr16(w + 0x7af6, x);
    }
    mg_c1_order_sort(w);
    w[0x7b67] = 0;
    mg_c1_frame(w, rom);
    mg_c1_blow_colors_ground(w, rom, w[0x6167]);
    mg_c1_foe_map_empty(w, rom);
    w[0x896f] |= 0x10;
    mg_c1_weapon_kind(w, rom);
    mg_c1_figures_front(w);
    mg_c1_target_find(w);
    mg_c1_target_below(w);
    mg_c1_blow_play(w, rom);
    if(!*part(w, 4) && *part(w, 6)) mg_c1_frames(w, rom, 0x20);
    mg_c1_spots_back(w);
    mg_c1_foe_map_empty(w, rom);
    mg_c1_figures_front(w);
    w[0x896f] &= 0xaf;
    wr16(w + 0x64b4, 0);
    wr16(w + 0x64b6, 0);
    w[0x7b0e] = w[0x7b0f] = 1;
    if(w[0x618a]) mg_c1_actor_out(w);
    actor_stand(w);
    w[0x6196] = 0;
    w[0x618a] = 0;
}

/* ---- golpes prontos ---- */
static int parts_any(uint8_t *w){ unsigned y; for(y = 2; y < 12; y++) if(*part(w, y)) return 1; return 0; }
static void blow_at(uint8_t *w, const uint8_t *rom, unsigned base, uint8_t which){
    wr16(w + 0x1e, base);
    mg_c1_blow_load(w, rom, which);
    mg_c1_blow(w, rom);
}
/* Um golpe pela ficha em `sheet`. */
void mg_c1_blow_sheet(uint8_t *w, const uint8_t *rom, unsigned sheet){
    mg_c1_actor_face(w, rom);
    mg_c1_blow_ready(w);
    blow_at(w, rom, sheet, 0);
    mg_c1_blow_ready(w);
}
static void blow_listed(uint8_t *w, const uint8_t *rom, uint8_t which, const uint8_t hit[2]){
    mg_c1_foes_colors_keep(w);
    mg_c1_targets_take(w);
    actor_stand(w);
    mg_c1_blow_sheet(w, rom, rd16(rom + C2(0xb4be) + (2 * which & 0xff)));
    mg_c1_foes_colors_back(w);
    actor_stand(w);
    *part(w, 4) = hit[0];
    *part(w, 5) = hit[1];
    w[0x62c0] = 0;
}
void mg_c1_blow_list(uint8_t *w, const uint8_t *rom, uint8_t which){
    uint8_t hit[2];
    hit[0] = *part(w, 4);
    hit[1] = *part(w, 5);
    blow_listed(w, rom, which, hit);
}
/* O mesmo, com todos os alvos atingidos: e so o gesto, antes do golpe de verdade. */
void mg_c1_gesture(uint8_t *w, const uint8_t *rom, uint8_t which){
    uint8_t hit[2];
    w[0x62c0]++;
    hit[0] = *part(w, 4);
    hit[1] = *part(w, 5);
    *part(w, 4) = *part(w, 2);
    *part(w, 5) = *part(w, 3);
    blow_listed(w, rom, which, hit);
}
static void gesture_out(uint8_t *w, const uint8_t *rom, unsigned which){ mg_c1_gesture(w, rom, (uint8_t)which); mg_c1_actor_out(w); }
static void listed_out(uint8_t *w, const uint8_t *rom, unsigned which){ mg_c1_blow_list(w, rom, (uint8_t)which); mg_c1_actor_out(w); }
void mg_c1_maps_clear_send(uint8_t *w, const uint8_t *rom){
    mg_c1_map_back_clear(w);
    wr16(w + 0x10, 0x800);
    mg_c1_video_copy(w, rom, 0x7f, 0xc400, 0x0c00);
    mg_c1_map_front_clear(w);
    wr16(w + 0x10, 0x800);
    mg_c1_video_copy(w, rom, 0x7f, 0xe400, 0x5400);
}
/* O brilho de quem conjura, pelo tipo: magia de ataque, de apoio ou esper. */
void mg_c1_cast_glow(uint8_t *w, const uint8_t *rom){
    unsigned spell = *act(w, 2), kind = spell < 0x18 ? 0 : spell < 0x36 ? 1 : 2;
    if(spell >= 0x51) w[0x62c0] = 0;
    else{
        w[0x62c0]++;
        blow_at(w, rom, rd16(rom + C1(0x918e) + 2 * kind), 0);
        mg_c1_actor_out(w);
        w[0x62c0] = 0;
        mg_c1_blow_ready(w);
    }
    actor_stand(w);
}
/* Uma magia ou golpe pelo numero em 2. */
void mg_c1_spell(uint8_t *w, const uint8_t *rom){
    unsigned i;
    if(*act(w, 2) == 0xf9){                                                 /* tres investidas seguidas */
        *act(w, 2) = 0;
        *act(w, 3) = 0x4e;
        for(i = 0; i < 3; i++) mg_c1_swing(w, rom);
        return;
    }
    spell_begin(w, rom);
    actor_stand(w);
    if(*part(w, 1) < 4 && !(*part(w, 0) & 0x10)) mg_c1_cast_glow(w, rom);
    if(parts_any(w)) blow_at(w, rom, 0, *act(w, 2));
    mg_c1_maps_clear_send(w, rom);
}
/* Sem ninguem atingido por um aliado, so o gesto de quem errou; devolve se a acao continua. */
unsigned mg_c1_act_lands(uint8_t *w, const uint8_t *rom){
    if(parts_any(w)) return 1;
    mg_c1_actor_begin(w, rom);
    if(*part(w, 0) & FOE) return 1;
    mg_c1_blow_sheet(w, rom, 0xf6c);
    mg_c1_actor_out(w);
    mg_c1_foes_colors_back(w);
    return 0;
}

/* ---- comandos da luta (tabela C1:B775) ---- */
static void gesture_spell(uint8_t *w, const uint8_t *rom, unsigned which){
    mg_c1_actor_begin(w, rom);
    if(!(*part(w, 0) & 0x90)) gesture_out(w, rom, which);
    if(parts_any(w)) mg_c1_spell(w, rom);
}
void mg_c1_command_revert(uint8_t *w, const uint8_t *rom){ mg_c1_actor_begin(w, rom); gesture_out(w, rom, 1); }
void mg_c1_command_item(uint8_t *w, const uint8_t *rom){                    /* item usado, pela tabela de efeitos D1:0000 */
    unsigned n, sheet;
    mg_c1_actor_begin(w, rom);
    if(!(*part(w, 0) & FOE)){ mg_c1_blow_sheet(w, rom, 0xf6c); mg_c1_actor_out(w); }
    if(parts_any(w)){
        n = *act(w, 2);
        n = n < 0xe0 ? 0xe0 : n - 0xe0;
        sheet = rd16(rom + 0x110000 + 2 * n);
        if(sheet != 0xffff){ mg_c1_blow_ready(w); blow_at(w, rom, sheet, 0); }
    }
    mg_c1_foes_colors_back(w);
}
void mg_c1_command_morph(uint8_t *w, const uint8_t *rom){ mg_c1_actor_begin(w, rom); gesture_out(w, rom, 0); }
void mg_c1_command_steal(uint8_t *w, const uint8_t *rom){
    mg_c1_actor_begin(w, rom);
    if(!(*part(w, 0) & FOE) && mg_c1_act_lands(w, rom)){ mg_c1_gesture(w, rom, 2); mg_c1_actor_begin(w, rom); return; }
    mg_c1_actor_begin(w, rom);
    mg_c1_blow_sheet(w, rom, 0x1626);
}
void mg_c1_command_mug(uint8_t *w, const uint8_t *rom){                       /* golpe entre dois gestos */
    unsigned who;
    mg_c1_actor_begin(w, rom);
    if(*part(w, 0) & FOE || !mg_c1_act_lands(w, rom)) return;
    mg_c1_actor_find(w);
    who = w[0x10] & 3;
    if(!w[0x62a4]) w[0x61ae + who]++;
    mg_c1_gesture(w, rom, 0x0e);
    mg_c1_swing(w, rom);
    mg_c1_gesture(w, rom, 0x0f);
    if(!w[0x62a4]) w[0x61ae + who] = 0;
    mg_c1_actor_begin(w, rom);
}
void mg_c1_command_sword(uint8_t *w, const uint8_t *rom){
    mg_c1_actor_begin(w, rom);
    if(!w[0x60ae]){ actor_stand(w); gesture_out(w, rom, 3); if(!parts_any(w)) return; }
    else{ if(!parts_any(w)) return; mg_c1_targets_take(w); }
    mg_c1_actor_face(w, rom);
    wr16(w + 0x1e, 0x4a6);
    if(*act(w, 2) & 0x80) return;
    blow_at(w, rom, 0x4a6, *act(w, 2));
    mg_c1_foes_colors_back(w);
}
void mg_c1_command_throw(uint8_t *w, const uint8_t *rom){                       /* arremesso: arma ou objeto */
    unsigned n;
    mg_c1_actor_begin(w, rom);
    n = (*act(w, 2) + 1) & 0xff;
    if(rom[0x110040 + n] & 0x80){ *act(w, 2) = 0; *act(w, 3) = (uint8_t)n; mg_c1_swing(w, rom); }
    else gesture_out(w, rom, (rom[0x110040 + n] & 0xf) + 0x14u);
}
void mg_c1_command_tool(uint8_t *w, const uint8_t *rom){
    mg_c1_actor_begin(w, rom);
    if(!mg_c1_act_lands(w, rom)) return;
    mg_c1_actor_begin(w, rom);
    blow_at(w, rom, 0x11f0, *act(w, 2));
    mg_c1_foes_colors_back(w);
    mg_c1_actor_out(w);
}
void mg_c1_command_blitz(uint8_t *w, const uint8_t *rom){
    mg_c1_actor_begin(w, rom);
    mg_c1_gesture(w, rom, 4);
    if(parts_any(w)){ blow_at(w, rom, 0x516, *act(w, 2)); mg_c1_foes_colors_back(w); }
    mg_c1_actor_out(w);
    actor_stand(w);
}
void mg_c1_command_runic(uint8_t *w, const uint8_t *rom){ mg_c1_actor_begin(w, rom); if(!(*part(w, 0) & FOE)) gesture_out(w, rom, 5); }
void mg_c1_command_lore(uint8_t *w, const uint8_t *rom){ gesture_spell(w, rom, 0x28); }
void mg_c1_command_sketch(uint8_t *w, const uint8_t *rom){ w[0xecbb]++; mg_c1_actor_begin(w, rom); listed_out(w, rom, 0x25); }
void mg_c1_command_control(uint8_t *w, const uint8_t *rom){ if(mg_c1_act_lands(w, rom)) listed_out(w, rom, 0x39); }
void mg_c1_command_slot(uint8_t *w, const uint8_t *rom){
    mg_c1_actor_begin(w, rom);
    mg_c1_blow_sheet(w, rom, 0xf6c);
    if(*part(w, 0) & FOE) return;
    mg_c1_spell(w, rom);
    mg_c1_maps_clear_send(w, rom);
    mg_c1_actor_out(w);
    mg_c1_foes_colors_back(w);
}
void mg_c1_command_rage(uint8_t *w, const uint8_t *rom){ w[0xecbb]++; gesture_spell(w, rom, 6); }
void mg_c1_command_leap(uint8_t *w, const uint8_t *rom){ mg_c1_actor_begin(w, rom); if(mg_c1_act_lands(w, rom)) listed_out(w, rom, 0x26); }
static void command_none(uint8_t *w, const uint8_t *rom){ (void)w; (void)rom; }
void mg_c1_command_dance(uint8_t *w, const uint8_t *rom){                       /* a danca pode trocar o cenario */
    mg_c1_actor_begin(w, rom);
    if(!rom[C2(0xe462) + w[0xecb8]] && *act(w, 3) != 0xff) mg_c1_ground_fade_to(w, rom, *act(w, 3));
    mg_c1_command_rage(w, rom);
}
void mg_c1_command_row(uint8_t *w, const uint8_t *rom){                      /* trocar de fileira */
    unsigned who, n, step;
    mg_c1_actor_find(w);
    who = w[0x10];
    if(!(who & FOE)){
        n = (4 * w[0x201f] + who) & 0xff;
        *ally(w, 0x2ec5, who) ^= 1;
        step = rom[C2(*ally(w, 0x2ec5, who) & 1 ? 0xa86f : 0xa87f) + n];
        wr16(w + 0x10, step & 0x80 ? step | 0xff00 : step);
        *ally(w, 0x61c0, who) = 4;
        for(n = 0; n < 6; n++){
            step = rd16(w + 0x10);
            mg_c1_frame(w, rom);
            wr16(w + 0x10, step);
            add16(ally(w, 0x61c9, who), step);
        }
        *ally(w, 0x61c0, who) = 0;
    }
    mg_c1_frame(w, rom);
}
void mg_c1_command_jump(uint8_t *w, const uint8_t *rom){
    unsigned hand, item;
    w[0xec10] = *part(w, 0) & 2;
    mg_c1_actor_face(w, rom);
    if(*part(w, 0) & FOE){ gesture_out(w, rom, *part(w, 4) | *part(w, 5) ? 9 : 0xb); return; }
    if(!(*part(w, 2) | *part(w, 3))){ gesture_out(w, rom, 0xa); return; }
    hand = rom[C1(0x4b67) + *part(w, 1)];
    item = w[0x2b87 + hand] & 0x10 ? w[0x2b86 + hand] + 1u : w[0x2b9b + hand] & 0x10 ? w[0x2b9a + hand] + 1u : 0xffu;
    gesture_out(w, rom, ((rom[0x110040 + (item & 0xff)] & 0x7f) >> 4) + 0x2bu);
}
void mg_c1_command_coins(uint8_t *w, const uint8_t *rom){ if(mg_c1_act_lands(w, rom)) gesture_out(w, rom, 0x24); }
void mg_c1_command_health(uint8_t *w, const uint8_t *rom){
    if(!mg_c1_act_lands(w, rom)) return;
    mg_c1_actor_begin(w, rom);
    mg_c1_blow_sheet(w, rom, 0xf6c);
    gesture_out(w, rom, 0x27);
}
void mg_c1_command_shock(uint8_t *w, const uint8_t *rom){ if(mg_c1_act_lands(w, rom)) gesture_out(w, rom, 7); }
void mg_c1_command_possess(uint8_t *w, const uint8_t *rom){ if(mg_c1_act_lands(w, rom)) listed_out(w, rom, 0x34); }
void mg_c1_command_magitek(uint8_t *w, const uint8_t *rom){
    if(*act(w, 2) >= 0x86){ mg_c1_gesture(w, rom, 0x2a); mg_c1_spell(w, rom); mg_c1_actor_out(w); }
    else if(*part(w, 4) | *part(w, 5)) mg_c1_spell(w, rom);
    else mg_c1_gesture(w, rom, 0x2a);
}
void mg_c1_command_pose_38(uint8_t *w, const uint8_t *rom){ mg_c1_actor_begin(w, rom); gesture_out(w, rom, 0x38); }
void mg_c1_command_quake(uint8_t *w, const uint8_t *rom){                       /* a tela treme em ondas, de um ponto sorteado */
    w[0x62b6] = w[0x62b9] = w[0x62bb] = w[0x62bc] = 0;
    w[0x62b8] = w[0x62ba] = (uint8_t)((mg_c1_random(w, rom) & 0x7f) + 0x80);
    w[0x62b5]++;
}
void mg_c1_command_gesture_29(uint8_t *w, const uint8_t *rom){ w[0x62a4]++; mg_c1_gesture(w, rom, 0x29); }
void mg_c1_command_gesture_35(uint8_t *w, const uint8_t *rom){ mg_c1_actor_begin(w, rom); if(mg_c1_act_lands(w, rom)) gesture_out(w, rom, 0x35); }
void mg_c1_command_umaro(uint8_t *w, const uint8_t *rom){                       /* quem age e o personagem 0D, se ninguem foi escolhido */
    unsigned i;
    mg_c1_actor_begin(w, rom);
    if(!parts_any(w)){
        for(i = 0; i < 4 && w[0x2ec6 + 32 * i] != 0x0d; i++);
        if(i == 4) return;
        *part(w, 1) = (uint8_t)i;
    }
    if(mg_c1_act_lands(w, rom)) mg_c1_gesture(w, rom, 0x36);
}
void mg_c1_command_gesture_37(uint8_t *w, const uint8_t *rom){ mg_c1_actor_begin(w, rom); if(!(*part(w, 0) & 0x40)) gesture_out(w, rom, 0x37); }
void mg_c1_command_reels(uint8_t *w, const uint8_t *rom){                    /* os tres simbolos sorteados vao nos meios bytes de 2 e 3 */
    mg_c1_actor_begin(w, rom);
    w[0xebfb] = *act(w, 2) & 0xf;
    *act(w, 2) &= 0xf0;
    w[0xebfc] = *act(w, 3) >> 4;
    w[0xebfd] = *act(w, 3) & 0xf;
    *act(w, 3) = 0x51;
    mg_c1_gesture(w, rom, w[0xebfb] == 0xf ? 0x0d : 0x0c);
}
static void (*const COMMAND[0x27])(uint8_t *, const uint8_t *) = {
    mg_c1_swing, mg_c1_command_item, mg_c1_spell, mg_c1_command_morph, mg_c1_command_revert, mg_c1_command_steal, mg_c1_command_mug, mg_c1_command_sword, mg_c1_command_throw, mg_c1_command_tool, mg_c1_command_blitz, mg_c1_command_runic, mg_c1_command_lore,
    mg_c1_command_sketch, mg_c1_command_control, mg_c1_command_slot, mg_c1_command_rage, mg_c1_command_leap, command_none, mg_c1_command_dance, mg_c1_command_row, command_none, mg_c1_command_jump, mg_c1_spell, mg_c1_command_coins, mg_c1_spell,
    mg_c1_command_health, mg_c1_command_shock, mg_c1_command_possess, mg_c1_command_magitek, command_none, command_none, mg_c1_command_pose_38, mg_c1_command_quake, mg_c1_command_gesture_29, mg_c1_command_gesture_35, mg_c1_command_umaro, mg_c1_command_gesture_37, mg_c1_command_reels
};
static void part_next(uint8_t *w){ add16(w + 0x78, 0x10); }
/* A vez de quem age: o comando em 1 da acao. */
void mg_c1_act_command(uint8_t *w, const uint8_t *rom){
    unsigned what;
    mg_c1_objects_clear(w);
    w[0xecbb] = 0;
    what = *act(w, 1);
    if(what < 0x27) COMMAND[what](w, rom);
    part_next(w);
}

/* ---- varios golpes numa acao so ---- */
/* Quem e atingido por cada um dos dez ($6142) e todos os alvos numa mascara (613D). */
static void crowd_targets(uint8_t *w, const uint8_t *rom){
    unsigned y, v;
    wr16(w + 0x613d, 0);
    for(y = 0; y < 10; y++){
        v = *part(w, y);
        if(!(v & FOE)){
            wr16(w + 0x613d, rd16(w + 0x613d) | rd16(rom + C1(0xa75d) + 2 * y));
            v = v < 4 ? v | FOE : v - 4;
        }
        w[0x6142 + y] = (uint8_t)v;
    }
}
static unsigned narrow(unsigned allies, unsigned foes){ return (allies & 0xf) | foes << 4; }
/* O primeiro que tem alvo: ele em 6140, o alvo em $12. */
void mg_c1_crowd_first(uint8_t *w){
    unsigned y;
    if(w[0x62d0]){ w[0x6140] = mg_c1_part_owner(w); return; }
    for(y = 0; y < 10 && *part(w, y) & FOE; y++);
    if(y == 10) y = 0, w[0x12] = 0;
    else w[0x12] = with_side(*part(w, y));
    w[0x6140] = (uint8_t)y;
}
/* Uma peca para cada um dos dez que tem alvo. `single` = sempre o mesmo dono. */
static void crowd_pieces(uint8_t *w, const uint8_t *rom, int single){
    unsigned n, v, x, kept, carry, art, script;
    w[0x1c] = w[0x6084] = 1;
    if(!(rd16(w + 0x6080) | rd16(w + 0x6082)) && w[0x6274] & 0x80) return;
    do{
        n = w[0x890b];
        if(!single) w[0x6140] = with_side((uint8_t)n);
        v = *part(w, n);
        w[0x613f] = with_side((uint8_t)v);
        x = row_of(rom, n & 0xf);
        if(single) carry = w[0x62c0] ? 0 : v < 4 ? *part(w, 10 + v) : 0xff;
        else carry = n < 4 ? *part(w, 10 + n) : 0xff;                         /* 3 = o alvo aparou */
        art = 0xffffff;
        script = 0;
        if(carry == 3){ art = 0x101; script = 0x48; }
        else if(w[0x12] & 1){ art = rd16(w + 0x7b35); script = rd16(w + 0x6273); }
        carry = carry >= 3;
        if(art != 0xffffff){
            wr16(w + 0x22, art);
            wr16(w + 0x24, script);
            kept = rd16(w + 0x12);
            w[0x607e] = 1;
            mg_c1_pieces_target(w, rom, x);
            wr16(w + 0x12, kept);
            carry = 0;
        }
        wr16(w + 0x12, rd16(w + 0x12) >> 1 | carry << 15);
    }while(++w[0x890b] != 10);
}
static void crowd_finish(uint8_t *w, const uint8_t *rom, unsigned hit){
    unsigned i, y;
    for(i = 0; i < 2; i++){
        if(w[0x6276 + 2 * i] & 0x80) continue;
        mg_c1_crowd_first(w);
        w[0x613f] = w[0x12];
        w[0x1c] = 1;
        memcpy(w + 0x22, w + 0x7b31 + 2 * i, 2);
        memcpy(w + 0x24, w + 0x6275 + 2 * i, 2);
        mg_c1_pieces_target(w, rom, 0x500 + 0x10 * i);
        w[LAYER + 0x500 + 0x10 * i] |= i + 1;
    }
    if(rd16(w + 0x627e) != 0xffff){
        w[0x1c] = 1;
        memcpy(w + 0x22, w + 0x7b37, 2);
        memcpy(w + 0x24, w + 0x627e, 2);
        for(y = 0; y < 10 && *part(w, y) & FOE; y++);
        if(y == 10) w[0x10] = *part(w, 9);
        else{
            w[0x613f] = with_side(*part(w, y));
            if(w[0x62d0]) mg_c1_actor_find(w);
            else w[0x10] = with_side((uint8_t)y);
        }
        mg_c1_piece_actor(w, rom, row_of(rom, w[0x10] & 0xf));
    }
    wr16(w + 0x6080, 0);
    wr16(w + 0x607e, hit);
    w[0xe9ee] = 0;
    mg_c1_blow_screen(w, rom);
    wr16(w + 0x607e, hit);
    wr16(w + 0x6080, 0);
    mg_c1_pieces_trim(w);
    mg_c1_colors_save(w);
    mg_c1_blow_play(w, rom);
    mg_c1_foes_colors_back(w);
    mg_c1_blow_finish(w, rom);
    w[0x62d1] = w[0x62d0] = 0;
    part_next(w);
}
/* Cada um acerta o seu alvo ao mesmo tempo. */
void mg_c1_act_crowd(uint8_t *w, const uint8_t *rom){
    unsigned hit;
    mg_c1_foes_colors_keep(w);
    w[0x62d1]++;
    crowd_targets(w, rom);
    mg_c1_blow_ready(w);
    wr16(w + 0x1e, 0);
    mg_c1_blow_load(w, rom, *act(w, 2));
    wr16(w + 0x12, narrow(w[0x613d], w[0x613e]));
    w[0x62af] = *part(w, 15);
    hit = narrow(*part(w, 14), *part(w, 15));
    wr16(w + 0x607e, hit);
    w[0x890b] = 0;
    crowd_pieces(w, rom, 0);
    crowd_finish(w, rom, hit);
}
/* Um so acerta varios alvos, um por peca. */
void mg_c1_act_volley(uint8_t *w, const uint8_t *rom){
    unsigned hit;
    mg_c1_foes_colors_keep(w);
    w[0x62d0]++;
    w[0x62d1]++;
    crowd_targets(w, rom);
    mg_c1_crowd_first(w);
    mg_c1_blow_ready(w);
    wr16(w + 0x1e, 0);
    mg_c1_blow_load(w, rom, *act(w, 2));
    hit = narrow(w[0x613d], w[0x613e]);
    wr16(w + 0x12, hit);
    mg_c1_crowd_first(w);
    w[0x890b] = 0;
    crowd_pieces(w, rom, 1);
    mg_c1_actor_find(w);
    if(!(w[0x10] & FOE)) *ally(w, 0x61bb, w[0x10]) = 0;
    crowd_finish(w, rom, hit);
}

/* ---- acoes curtas ---- */
void mg_c1_act_skip_part(uint8_t *w){ part_next(w); }
void mg_c1_act_stand(uint8_t *w){ if(*act(w, 1) < 4) *ally(w, 0x61bb, *act(w, 1)) = 0; }
/* O aliado volta ao lugar e toma a pose pedida em 1 (16 = com o golpe de quem se defende). */
void mg_c1_act_pose(uint8_t *w, const uint8_t *rom){
    unsigned who, pose;
    spell_begin(w, rom);
    mg_c1_allies_return(w, rom);
    who = *part(w, 1);
    pose = *act(w, 1);
    if(pose == 0x16) blow_at(w, rom, who < 4 ? 0xf50 : 0x1022, 0);
    if(who < 4 && pose != 0xff) *ally(w, 0x61bb, who) = rom[C2(0xe49a) + pose];
}
/* Um numero ou letreiro que sobe da cabeca de quem esta em 1; ha quatro lugares, usados em rodizio. */
static void glyph(uint8_t *w, const uint8_t *rom, unsigned *to, unsigned n){
    memcpy(w + *to, w + 0x10000 + rd16(rom + C1(0xa735) + 2 * n), 32);
    wr16(w + 0x12, 0);
    *to += 32;
}
void mg_c1_act_number(uint8_t *w, const uint8_t *rom){
    unsigned i, to = 0x60b3, first;
    w[0x632e] &= 3;
    w[0x631a + w[0x632e]] = 0;
    w[0x6322 + w[0x632e]] = 0;
    mg_c1_frame(w, rom);
    for(i = 0; i < 4; i++) if(w[0x631a + i] && *act(w, 1) == w[0x631e + i]){ mg_c1_frames(w, rom, 8); break; }
    memset(w + 0x60b3, 0, 0x80);
    memcpy(w + 0x6317, rom + C1(0xa5cb) + (2 * w[0x632e] & 0xff), 2);
    w[0x6316]++;
    mg_c1_frame(w, rom);
    if(*act(w, 3) == 0xff) return;
    w[0x1e] = *act(w, 3);
    if(w[0x1e] & 0x40){ memcpy(w + 0x60d3, w + 0x1bc00, 0x40); w[0x14] = 8; }
    else{
        w[0x68] = 0;
        mg_c1_digits_4(w, rd16(act(w, 2)) & 0x3fff);
        for(first = 0; first < 3 && !w[0x69 + first]; first++);
        wr16(w + 0x14, 0x10 - 4 * first);
        for(i = first; i < 4; i++) glyph(w, rom, &to, w[0x69 + i]);
    }
    w[0x632e] &= 3;
    i = w[0x632e];
    w[0x631e + i] = *act(w, 1);
    w[0x6326 + i] = w[0x14];
    w[0x632a + i] = 0;
    w[0x6322 + i] = 0;
    w[0x631a + i] = (w[0x1e] & 0x80) | 1;
    memcpy(w + 0x6317, rom + C1(0xa5d3) + 2 * i, 2);
    w[0x6316]++;
    mg_c1_frame(w, rom);
    w[0x632e]++;
}
