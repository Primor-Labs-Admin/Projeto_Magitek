/* Batalha na tela (banco C1), terceira parte: os aliados (desenho, cores,
 * poses e avisos de estado), a caixa dos inimigos e as cores do menu. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
/* Soma de 16 bits que guarda o vai-um para a proxima, como no original. */
static unsigned carry_add(unsigned a, unsigned b, unsigned *carry){
    unsigned v = a + b + *carry;
    *carry = v >> 16;
    return v & 0xffff;
}
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))
#define HIGH 0x10000u                                                      /* banco 7F */
#define ALLY(rom, who) ((rom)[C2(0xcf5b) + ((who) & 3)])                   /* 32 bytes por aliado */

/* ---- contas com cores (5 bits por canal) ---- */
/* $2C vira a mesma quantia nos tres canais: $2C, $2E e $30. */
void mg_c1_tint_prepare(uint8_t *w){
    unsigned v = rd16(w + 0x2c), green = (v << 5) & 0x3e0;
    wr16(w + 0x2e, green);
    wr16(w + 0x30, (green << 5) & 0x7c00);
    wr16(w + 0x2c, v & 0x1f);
}
static unsigned tint(uint8_t *w, unsigned color, unsigned darker){
    static const uint16_t channel[3] = {0x001f, 0x03e0, 0x7c00}, others[3] = {0x7fe0, 0x7c1f, 0x03ff}, over[3] = {0x7fe0, 0x7c1f, 0x83ff};
    unsigned i, v;
    for(i = 0; i < 3; i++){
        v = color & channel[i];
        v = (darker ? v - rd16(w + 0x2c + 2 * i) : v + rd16(w + 0x2c + 2 * i)) & 0xffff;
        wr16(w + 0x34, v);
        if(!(v & over[i])) color = (color & others[i]) | v;
        else color = darker ? color & others[i] : color | channel[i];
    }
    wr16(w + 0x32, color);
    return color;
}
unsigned mg_c1_tint_lighter(uint8_t *w, unsigned color){ return tint(w, color, 0); }
unsigned mg_c1_tint_darker(uint8_t *w, unsigned color){ return tint(w, color, 1); }

/* ---- cores dos aliados ---- */
/* Uma cor que pulsa: `which` diz qual; $2C o momento. */
static void color_pulse(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t which){
    w[0x36] = (uint8_t)(rom[C2(0xe3aa) + (w[0x2c] & 3)] + w[0x2c]);
    wr16(w + 0x2c, w[0x36] & 0x40 ? 0x1f - ((w[0x36] & 0x3c) >> 1) : (w[0x36] & 0x3c) >> 1);
    mg_c1_tint_prepare(w);
    wr16(w + 0x7f82 + y, mg_c1_tint_darker(w, rd16(rom + C2(0xe3ba) + (2 * which & 0xff))));
}
void mg_c1_color_state(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t which){
    w[0x2c] = w[0x0e];
    color_pulse(w, rom, y, which);
}
void mg_c1_color_change(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t which){
    w[0x2c] = (uint8_t)(4 * w[0x61cd + y] + 0x40);
    color_pulse(w, rom, y, which);
}
void mg_c1_color_pair(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t which){
    memcpy(w + 0x7f8c + y, rom + C2(0xe3ae) + (4 * which & 0xff), 4);
}
/* Um aliado por quadro: cores de sempre, mais as do estado mais grave. */
void mg_c1_ally_colors(uint8_t *w, const uint8_t *rom){
    static const uint8_t state[6][2] = {{0x80, 0}, {0x40, 1}, {0x20, 2}, {0x10, 7}, {0x08, 3}, {0x04, 4}};
    unsigned y = ((w[0x98] + 1) & 3) << 5, i;
    memmove(w + 0x7f80 + y, w + 0x81ad + y, 0x18);
    if(w[0x61cd + y]){
        w[0x61cd + y] = (uint8_t)(w[0x61cd + y] - 2);
        if(!w[0x61cd + y]) w[0x7b6a] = 0;
        mg_c1_color_change(w, rom, y, 5);
        return;
    }
    memmove(w + 0x36, w + 0x2ec1 + y, 4);
    if(w[0x36] & 0x40){ memcpy(w + 0x7f82 + y, rom + C2(0xcfec), 0x16); return; }
    if(w[0x39] & 2) memcpy(w + 0x7f82 + y, rom + C2(0xd004), 0x16);
    if(w[0x36] & 4){ mg_c1_color_pair(w, rom, y, 0); return; }
    if(w[0x36] & 2){ mg_c1_color_pair(w, rom, y, 1); return; }
    if(w[0x37] & 0x10){ mg_c1_color_pair(w, rom, y, 2); return; }
    for(i = 0; i < 6; i++) if(w[0x38] & state[i][0]){ mg_c1_color_state(w, rom, y, state[i][1]); return; }
}
void mg_c1_cursor_colors(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 4; i++) memcpy(w + 0x7f98 + 32 * i, rom + C2(0xc689) + 8 * i, 8);
}

/* ---- estado de cada aliado ---- */
/* O aviso que fica sobre a cabeca: um so, o mais importante. */
void mg_c1_ally_notice(uint8_t *w, unsigned x){
    unsigned v;
    w[0x10] = v = w[0x2ebe + x];
    w[0x61cf + x] = v & 0x80 ? 6 : v & 0x20 ? 2 : (v & 0x10) || (w[0x2ec0 + x] & 1) ? 4 : w[0x2ebd + x] & 4 ? 1 : w[0x2ebd + x] & 1 ? 3 : v & 8 ? 5 : 0;
}
void mg_c1_ally_pose(uint8_t *w, unsigned x){
    unsigned pose;
    memmove(w + 0x10, w + 0x2ebd + x, 4);
    if(w[0x10] & 0x80) pose = 1;
    else if(w[0x11] & 0x80) pose = 0x0a;
    else if(w[0x11] & 0x20) pose = 0x25;
    else if(w[0x13] & 0x10) pose = 9;
    else if((w[0x10] & 4) || (w[0x11] & 2)) pose = 0x0a;
    else pose = w[0x61bb + x] ? w[0x61bb + x] : 6;
    w[0x61bf + x] = (uint8_t)pose;
}
static unsigned ally_art(const uint8_t *w, const uint8_t *rom){ return rd16(rom + C2(0xe422) + 2 * (w[0x7b78] & 3)); }
void mg_c1_ally_art_keep(uint8_t *w, const uint8_t *rom){ memmove(w + HIGH + 0x8000, w + HIGH + ally_art(w, rom), 0x2000); }
/* O desenho vira uma mancha de uma cor so (invisivel). */
void mg_c1_ally_art_shadow(uint8_t *w, const uint8_t *rom){
    uint8_t *p = w + HIGH + ally_art(w, rom);
    unsigned tile, line;
    for(tile = 0; tile < 256; tile++, p += 32) for(line = 0; line < 16; line += 2){
        p[line] &= (uint8_t)~(p[line + 1] | p[line + 16] | p[line + 17]);
        p[line + 1] = p[line + 16] = p[line + 17] = 0;
    }
    w[0x16] = 0;
}
/* Monta os 256 desenhos de um personagem em 7F:`to` e as cores dele. O aliado e o de $10. */
void mg_c1_ally_art_load(uint8_t *w, const uint8_t *rom, uint8_t look, unsigned to){
    const uint8_t *tiles = rom + C2(0xc745);
    uint8_t *p = w + HIGH, who = w[0x10], v;
    unsigned i, n, at, x = 32 * who & 0xff, table = 3 * look & 0xff;
    uint32_t art;
    if(look == 0xff) return;
    memcpy(w + 0x10, rom + C2(0xce43) + table, 3);
    art = rd16(w + 0x10) | (uint32_t)(w[0x12] - 0xc0) << 16;
    wr16(w + 0x1c, to);
    for(i = 0, at = to; i < 256; i++, at += 32){
        n = rd16(tiles + 2 * i);
        if(n == 0xffff) memset(p + at, 0, 32);
        else memcpy(p + at, rom + art + n, 32);
    }
    wr16(w + 0x14, 0xc945);
    w[0x16] = 0xc2;
    wr16(w + 0x18, 0);
    wr16(w + 0x1a, 0);
    w[0x12] = 0;
    for(i = 0; i < 0x40; i++) for(n = 0; n < 2; n++){                       /* espelha duas casas do ultimo grupo */
        at = to + (n ? 0x10c0 : 0x03c0) + i;
        for(v = 0, table = 0; table < 8; table++) v = (uint8_t)(v << 1 | (p[at] >> table & 1));
        p[at] = v;
    }
    if(w[0x2eae + x] == 0x0e && w[0x2ec6 + x] == 1 && (w[0x1ea0] & 8)) n = 0;
    else n = rom[C2(0xce2b) + look];
    memcpy(w + 0x81ad + x, rom + 0x2d6300 + 32 * n, 0x18);
    w[0x10] = 0;
    w[0x61c4 + x]++;
}
/* O mesmo para o aliado da vez, com o numero dele em $10. */
void mg_c1_ally_art_change(uint8_t *w, const uint8_t *rom, uint8_t look, uint8_t who){
    w[0x10] = who;
    mg_c1_ally_art_load(w, rom, look, ally_art(w, rom));
}
/* Um aliado por vez: ve se virou imp, sapo, invisivel ou se voltou ao normal. */
void mg_c1_ally_check(uint8_t *w, const uint8_t *rom){
    unsigned y = w[0x7b78] & 3, x = 32 * y, look;
    if(!w[0x61cd + x]){
        w[0x61ce + x] = 1;
        if(!(w[0x2f4b] & 1) && (w[0x2ec0 + x] & 8)) look = 0x12;
        else if(!(w[0x2f4b] & 1) && (w[0x2ebd + x] & 0x20)) look = 0x0f;
        else look = w[0x2eae + x];
        if(w[0x7b6c + y] != look){
            w[0x7b6c + y] = (uint8_t)look;
            mg_c1_ally_art_change(w, rom, (uint8_t)look, (uint8_t)y);
            w[0x7b70 + y] = 0;
        }
        look = !(w[0x2f4b] & 1) && (w[0x2ebd + x] & 0x10);                 /* invisivel */
        if((w[0x7b70 + y] != 0) != look && !w[0x7b6a]){
            w[0x7b6a]++;
            mg_c1_ally_art_keep(w, rom);
            if(look) mg_c1_ally_art_shadow(w, rom);
            else mg_c1_ally_art_change(w, rom, w[0x7b6c + y], (uint8_t)y);
            w[0x7b70 + y] = (uint8_t)look;
            w[0x61cd + x] = 0x1e;
        }
        w[0x61ce + x] = 0;
        mg_c1_ally_pose(w, x);
        mg_c1_ally_notice(w, x);
        memmove(w + 0x2ec1 + x, w + 0x2ebd + x, 4);
    }
    w[0x7b78]++;
}

/* ---- a pose da vez vai para a area de envio ---- */
static void pose_part(uint8_t *w, unsigned to, unsigned from){ memmove(w + HIGH + to, w + HIGH + from, 0x40); }
/* Um pedaco da pose, com as primeiras linhas do desenho novo e o resto do antigo, que fica $3C adiante. */
unsigned mg_c1_pose_part_mixed(uint8_t *w, unsigned to, unsigned from){
    unsigned old = w[0x3a] & 7, i, plane, at;
    for(i = 0; i < 8; i++){
        at = from + 2 * i + (i < 8 - old ? 0 : rd16(w + 0x3c));
        for(plane = 0; plane < 0x40; plane += 0x10) memmove(w + HIGH + ((to + 2 * i + plane) & 0xffff), w + HIGH + ((at + plane) & 0xffff), 2);
    }
    wr16(w + 0x3a, 0);
    wr16(w + 0x3e, 0);
    return (from + rd16(w + 0x3c) + 0x40) & 0xffff;
}
/* `mixed`: qual dos quatro pedacos esta na troca (0 a 3); 4 = nenhum. */
static void pose_copy(uint8_t *w, const uint8_t *rom, unsigned mixed){
    static const uint16_t part[4] = {0, 0x200, 0x40, 0x240};
    unsigned x = 2 * w[0x3c], i, from, to;
    w[0x36] = 0;
    to = rd16(rom + C2(0xe41a) + x);
    from = (rd16(rom + C2(0xe422) + x) + rd16(w + 0x36)) & 0xffff;
    wr16(w + 0x38, to);
    if(mixed < 4) memcpy(w + 0x3c, rom + C2(0xe412) + x, 2);
    for(i = 0; i < 4; i++){
        if(i == mixed){ from = mg_c1_pose_part_mixed(w, to + part[i], from); continue; }
        if(i == 3 && mixed == 4 && w[0x64ba]) break;                       /* de armadura Magitek as pernas nao aparecem */
        pose_part(w, to + part[i], from);
        from = (from + 0x40) & 0xffff;
    }
}
void mg_c1_pose_whole(uint8_t *w, const uint8_t *rom){ pose_copy(w, rom, 4); }
void mg_c1_pose_mixed(uint8_t *w, const uint8_t *rom, unsigned step){ pose_copy(w, rom, 3 - (step & 3)); }
void mg_c1_pose_load(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x = 2 * (who & 3), from, to;
    w[0x3c] = who;
    if(!w[0x3a]) mg_c1_pose_whole(w, rom);
    else mg_c1_pose_mixed(w, rom, w[0x3a] >> 3 & 3);
    if(!w[0x202a + (who & 3)]) return;                                     /* outro desenho no lugar da primeira faixa */
    from = rd16(w + 0xe9d2 + x);
    to = rd16(rom + C2(0xe41a) + x);
    for(x = 0; x < 0x40; x++) w[HIGH + ((to + x) & 0xffff)] = w[HIGH + ((from + x) & 0xffff)];
    wr16(w + 0x3a, 0);
}
void mg_c1_poses_update(uint8_t *w, const uint8_t *rom){
    unsigned x;
    w[0x2c] = 0;
    for(x = 0; x < 0x80; x += 32, w[0x2c]++){
        if(w[0x61ce + x] || (((w[0x61c2 + x] - 1) & 7) && w[0x61c3 + x] == w[0x61c4 + x])) continue;
        w[0x61c4 + x] = w[0x61c3 + x];
        w[0x37] = (uint8_t)(w[0x61c3 + x] - (w[0x61c3 + x] >= 0x30 ? 0x30 : 0));
        w[0x3a] = w[0x61cd + x];
        w[0x3b] = 0;
        mg_c1_pose_load(w, rom, w[0x2c]);
    }
}

/* ---- os aliados como bonecos ---- */
/* O nono bit da posicao e o tamanho da peca: tres tabelas de mascaras. */
static void high_bits(uint8_t *w, unsigned y, unsigned masks){ w[0x500 + w[0xa17f + y]] |= w[masks + y]; }
#define SMALL_FAR 0xa77f
#define BIG_NEAR 0xa37f
#define BIG_FAR 0xa57f
static unsigned across(uint8_t *w, unsigned y, uint8_t offset){
    unsigned v = offset + w[0x36];
    w[0x300 + y] = (uint8_t)v;
    return ((v >> 8) + w[0x37] + (offset >> 7)) & 1;
}
/* A altura para no fim da area da luta (97). */
static void clamp_down(uint8_t *w, unsigned y, unsigned v, unsigned far){
    w[0x301 + y] = (uint8_t)((far ? v >= 0xe0 : v < 0x97) ? v : 0x97);
}
static void down(uint8_t *w, unsigned y, uint8_t offset){
    unsigned v = offset + w[0x38];
    w[0x3e] = (uint8_t)v;
    clamp_down(w, y, v & 0xff, ((v >> 8) + w[0x39] + (offset >> 7)) & 1);
}
static void ally_at(uint8_t *w, unsigned x){ wr16(w + 0x36, rd16(w + 0x61b7 + x) + rd16(w + 0x61c5 + x) + rd16(w + 0x61d4 + x)); }
/* A sombra embaixo do aliado. */
void mg_c1_ally_shadow(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x = ALLY(rom, who), y = 4 * w[0x71], c = 0, v;
    w[0x42] = 0;
    w[0x43] = w[0x61bd + x];
    ally_at(w, x);
    v = carry_add(rd16(w + 0x61b9 + x), 0x10, &c);
    wr16(w + 0x38, carry_add(v, rd16(w + 0x61c7 + x), &c));
    wr16(w + 0x42, rd16(w + 0x42) | 0x0c2c);
    w[0x300 + y] = w[0x36];
    if(w[0x37] & 1) high_bits(w, y, SMALL_FAR);
    clamp_down(w, y, w[0x38], w[0x39] & 1);
    memmove(w + 0x302 + y, w + 0x42, 2);
    w[0x71]++;
}
static unsigned armor_step(const uint8_t *w, unsigned who, unsigned step){ return (4 * w[0x64cc + who] + step) & 0xff; }
/* O desenho da armadura Magitek que anda, um aliado por quadro. */
void mg_c1_armor_send(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned at, slot = w[0x0e] & 3, i;
    static const uint16_t part[4] = {0, 0x200, 0x80, 0x280};
    w[0x36] = who & 3;
    if(slot != w[0x36]) return;
    w[0x36] = w[0x0e] >> (w[0xe9ef] ? 3 : 2) & 3;
    at = rd16(rom + C2(0xcf5f) + (rom[C2(0xcf73) + armor_step(w, slot, w[0x36])] << 2 & 0xff));
    for(i = 0; i < 4; i++) wr16(w + 0x64bc + 2 * i, at + part[i]);
    memcpy(w + 0x64c4, rom + C2(0xcf37) + 8 * slot, 8);
    w[0x64bb]++;
}
/* O corpo sobe um ponto em alguns passos da armadura. */
void mg_c1_armor_sway(uint8_t *w, const uint8_t *rom){
    unsigned slot = w[0x0e] & 3;
    if(slot != w[0x32]) return;
    w[0x36] = w[0x0e] >> (w[0xe9ef] ? 3 : 2) & 3;
    w[0x64d0 + slot] = rom[C2(0xcf73) + armor_step(w, slot, w[0x36])] ? 1 : 0;
}
void mg_c1_armor_draw(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x = ALLY(rom, who), y, piece, sway;
    w[0x32] = who & 3;
    mg_c1_armor_sway(w, rom);
    w[0x3c] = sway = w[0x64d0 + (who & 3)];
    w[0x3a] = w[0x61c3 + x] >= 0x30 ? 0x40 : 0;
    w[0x43] = (((w[0x61be + x] & 0xc0) ^ w[0x3a]) | w[0x61bd + x]) & 0xf1;
    w[0x43] |= w[0x64d4];
    w[0x42] = 0;
    y = 4 * (w[0x71] - 2u) & 0xffff;
    w[0x301 + y] = (uint8_t)(w[0x301 + y] + sway);
    w[0x305 + y] = (uint8_t)(w[0x305 + y] + sway);
    y = 4 * w[0x71];
    ally_at(w, x);
    wr16(w + 0x38, rd16(w + 0x61b9 + x) + rd16(w + 0x61c7 + x) + rd16(w + 0x61d2 + x));
    piece = 4 * w[0x32];
    high_bits(w, y, across(w, y, rom[C2(0xcf83) + piece]) ? BIG_FAR : BIG_NEAR);
    wr16(w + 0x3c, piece);
    down(w, y, rom[C2(0xcf84) + piece]);
    wr16(w + 0x302 + y, rd16(rom + C2(0xcf85) + piece) | rd16(w + 0x42));
    w[0x71]++;
    mg_c1_armor_send(w, rom, who);
}
/* Quem flutua sobe e desce; na armadura fica 12 pontos acima. */
void mg_c1_ally_lift(uint8_t *w, const uint8_t *rom, unsigned x){
    wr16(w + 0x38, 0);
    if(w[0x64ba]) wr16(w + 0x38, 0xfff4);
    else if((w[0x2ec4 + x] & 0x80) && !w[0x61d1 + x] && !w[0x61c1 + x]) wr16(w + 0x38, 0xff00 | rom[C2(0xe3a2) + (w[0x61c2 + x] >> 3 & 7)]);
}
void mg_c1_ally_notice_draw(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x, y, c = 0, v, piece;
    w[0x42] = 0;
    x = ALLY(rom, who);
    if(!w[0x61cf + x]) return;
    w[0x3a] = w[0x61c3 + x] >= 0x30 ? 0x40 : 0;
    w[0x3c] = w[0x61c3 + x] == 0x14 || w[0x61c3 + x] == 0x44 ? 0x1c : 0;
    w[0x43] = ((w[0x61be + x] & 0xc0) ^ w[0x3a]) | w[0x61bd + x];
    w[0x32] = w[0x43] & 0x40 ? w[0x61cf + x] : 0;
    mg_c1_ally_lift(w, rom, x);
    y = 4 * w[0x71];
    ally_at(w, x);
    v = carry_add(rd16(w + 0x61b9 + x), rd16(w + 0x61c7 + x), &c);
    v = carry_add(v, rd16(w + 0x61d2 + x), &c);
    wr16(w + 0x38, carry_add(v, rd16(w + 0x38), &c));
    wr16(w + 0x36, rd16(w + 0x36) + rd16(rom + C2(0xe3ca) + 2 * w[0x32]));
    piece = (((w[0x61cf + x] - 1) << 2) + w[0x3c]) & 0xff;
    if(across(w, y, rom[C2(0xe3da) + piece])){ wr16(w + 0x3c, piece); high_bits(w, y, SMALL_FAR); }
    down(w, y, rom[C2(0xe3db) + piece]);
    wr16(w + 0x302 + y, rd16(rom + C2(0xe3dc) + piece) | rd16(w + 0x42));
    w[0x71]++;
}
/* Quem esta parado e mandou defender ou espera fica na pose de guarda. */
static unsigned ally_celebrates(const uint8_t *w, unsigned x, unsigned who){
    return !w[0x629a] && (w[0xecb8] == 0x21 || w[0x2f45]) && !w[0x62a5 + who] && !w[0x62a0 + who] && !(w[0x2f47] & w[0x36]) && !(w[0x2ec1 + x] & 0xc2) &&
           !(w[0x2ec2 + x] & 0x80) && !(w[0x2ec3 + x] & 0x10) && !(w[0x2ec4 + x] & 8);
}
void mg_c1_ally_draw(uint8_t *w, const uint8_t *rom, uint8_t number){
    unsigned who = number & 3, x = ALLY(rom, number), y, c = 0, v, i, frame, piece;
    w[0x36] = (uint8_t)mg_c1_bit(rom, who);
    w[0x40] = rom[C2(0xcf57) + who];
    if(w[0x7b69]) w[0x61c2 + x]--;
    wr16(w + 0x44, 0);
    w[0x42] = w[0x61bc + x] | w[0x61bd + x];
    v = ally_celebrates(w, x, who);
    if(!v && w[0x61c1 + x]) frame = w[0x61c1 + x];
    else{
        unsigned fast = v || w[0x61d0 + x];
        w[0x36] = v ? 0x0c : (uint8_t)((w[0x61c0 + x] ? w[0x61c0 + x] : w[0x61bf + x]) << 2);
        w[0x38] = w[0x61c2 + x] >> (fast ? 2 : 3);
        if(w[0x64ba] && w[0xe9ef]) w[0x38] >>= 1;
        w[0x36] = rom[C2(0xc6a9) + (uint8_t)((w[0x38] & 3) + w[0x36])];
        frame = w[0x36];
        if((frame & 0x1f) == 7) wr16(w + 0x44, 0xffff);
    }
    w[0x61c3 + x] = w[0x36] = (uint8_t)frame;
    w[0x38] = 0;
    if(frame >= 0x30){ w[0x36] = (uint8_t)(frame - 0x30); w[0x38] = 0x40; }
    w[0x42] |= (w[0x61be + x] & 0xc0) ^ w[0x38];
    w[0x3a] = (uint8_t)((w[0x42] & 0xc0) >> 2 | (w[0x36] ? 0 : 8));
    w[0xe9da] = w[0x3a];
    wr16(w + 0x36, !w[0x7b69] ? 0 : w[0x42] & 0x40 ? 0xfff8 : 8);
    mg_c1_ally_lift(w, rom, x);
    w[0x61c2 + x]++;
    y = 4 * w[0x71];
    wr16(w + 0x36, rd16(w + 0x36) + rd16(w + 0x61b7 + x) + rd16(w + 0x61d4 + x) + rd16(w + 0x61c5 + x));
    v = carry_add(rd16(w + 0x61b9 + x), rd16(w + 0x61c7 + x), &c);
    v = carry_add(v, rd16(w + 0x61d2 + x), &c);
    v = carry_add(v, rd16(w + 0x38), &c);
    wr16(w + 0x38, carry_add(v, rd16(w + 0x44), &c));
    for(i = 0, piece = w[0x3a]; i < 2; i++, piece += 4, y += 4){           /* cabeca e pernas */
        const uint8_t *p = rom + C2(0xcea3) + piece;
        if(across(w, y, p[0])){ wr16(w + 0x3c, piece); high_bits(w, y, SMALL_FAR); }
        down(w, y, p[1]);
        w[0x302 + y] = (uint8_t)(p[2] + w[0x40]);
        w[0x303 + y] = p[3] | w[0x42];
        w[0x71]++;
    }
    w[0x41] = 0;
}

/* ---- os inimigos como bonecos ---- */
/* Pecas de 16 x 16 do inimigo $88D2, quando ele se mexe fora da camada. */
void mg_c1_foe_sprites(uint8_t *w, const uint8_t *rom){
    unsigned who = w[0x88d2], x = 2 * who, look = ((w[0x80f3 + x] ^ w[0x617e + x]) & 3) << 2, at, y;
    wr16(w + 0x2e, x);
    w[0x2c] = w[0x88b9 + who];
    w[0x3c] = 0;
    w[0x3d] = (w[0x80db + x] | w[0x80dc + x]) & w[0x80e8 + x];
    wr16(w + 0x3c, rd16(w + 0x3c) ^ rd16(rom + C2(0xc464) + look));
    memcpy(w + 0x36, rom + C2(0xc466) + look, 2);
    at = rd16(rom + C2(rd16(w + 0x36)) + x);
    memmove(w + 0x38, w + 0x80c3 + x, 2);
    memmove(w + 0x3a, w + 0x80cf + x, 2);
    y = 4 * w[0x60];
    do{
        unsigned v = w[at] + w[0x38];
        w[0x300 + y] = (uint8_t)v;
        wr16(w + 0x44, at);
        high_bits(w, y, ((v >> 8) + w[0x39] + (w[at] >> 7)) & 1 ? BIG_FAR : BIG_NEAR);
        v = w[at + 1] + w[0x3a];
        w[0x3e] = (uint8_t)v;
        clamp_down(w, y, v & 0xff, ((v >> 8) + w[0x3b] + (w[at + 1] >> 7)) & 1);
        wr16(w + 0x302 + y, rd16(w + at + 2) | rd16(w + 0x3c));
        at = (at + 4) & 0xffff;
        y += 4;
        w[0x60]++;
    }while(--w[0x2c]);
}
/* As pecas de cada inimigo, conforme a formacao, e as versoes espelhadas. */
void mg_c1_foe_pieces_build(uint8_t *w, const uint8_t *rom){
    unsigned who, x, y, i, side, size;
    uint32_t from;
    memset(w + 0x8259, 0, 4 * 0x198);
    w[0x22] = w[0x2000];
    w[0x24] = 0x0c;
    mg_c1_multiply(w);
    from = C2(rd16(rom + C2(0xc4a4) + w[0x26]));
    w[0x12] = 0xc2;
    for(who = 0; who < 6; who++){
        memcpy(w + 0x18, rom + from, 2);
        for(from += 2, y = 0; !(rom[from] & 0x80); from++, y += 4){
            const uint8_t *place = rom + C2(0xb9e7) + (rom[from] << 2 & 0xff);
            w[0x8259 + 0x44 * who + y] = (uint8_t)(place[0] - w[0x18]);
            w[0x825a + 0x44 * who + y] = (uint8_t)(place[1] - w[0x19]);
            memcpy(w + 0x825b + 0x44 * who + y, place + 2, 2);
        }
        w[0x8259 + 0x44 * who + y] = rom[from++];
    }
    wr16(w + 0x10, from & 0xffff);
    w[0x16] = 0;
    for(i = 1; i < 4; i++) memcpy(w + 0x8259 + 0x198 * i, w + 0x8259, 0x198);
    for(side = 0; side < 2; side++) for(x = 0; x < 0x198; x += 4){         /* 0: vira para o lado; 1: de cabeca para baixo; a quarta copia recebe os dois */
        size = (w[0x812f + side + 2 * (x / 0x44)] << 3) & 0xff;
        w[0x10] = (uint8_t)size;
        i = w[0x8259 + side + x];
        if(i == 0xff) continue;
        w[0x83f1 + 0x199 * side + x] = w[0x8721 + side + x] = (uint8_t)(size - i - 0x20);
    }
    wr16(w + 0x14, 0x8306);
    for(who = 0; who < 6; who++){
        memcpy(w + 0x10, rom + C2(0xc474) + 2 * who, 2);
        w[0x12] = 0x11;
        w[0x88b9 + who] = 0;
        for(; w[0x12]; w[0x12]--){
            if(w[rd16(w + 0x10)] == 0xff) break;
            w[0x88b9 + who]++;
            wr16(w + 0x10, rd16(w + 0x10) + 4);
        }
    }
}

/* ---- lugar dos aliados ---- */
/* O recuo na tela conforme a altura, para o chao parecer inclinado. */
unsigned mg_c1_ally_slant(uint8_t *w){
    unsigned v = ((rd16(w + 0x36) & 0x1ff) - 0x100) & 0xffff, minus = v & 0x8000;
    wr16(w + 0x2c, (w[0x2c] + 0x68) & 0xff);
    wr16(w + 0x2e, minus ? v ^ 0xffff : v);
    mg_c1_multiply_8x16(w);
    v = rd16(w + 0x31);
    return ((minus ? v ^ 0xffff : v) + 0x78) & 0xffff;
}
void mg_c1_allies_slant(uint8_t *w){
    unsigned x;
    for(x = 0; x < 0x80; x += 32){
        if(rd16(w + 0x61c9 + x) == rd16(w + 0x61cb + x)) continue;
        memmove(w + 0x61cb + x, w + 0x61c9 + x, 2);
        memmove(w + 0x36, w + 0x61c9 + x, 2);
        w[0x2c] = w[0x61b9 + x];
        wr16(w + 0x61b7 + x, mg_c1_ally_slant(w));
    }
}

/* ---- fundo e letras do menu ---- */
/* O papel de parede escolhido: banco em $12, tamanho em $10; devolve o endereco. */
unsigned mg_c1_wallpaper_find(uint8_t *w, const uint8_t *rom){
    unsigned x;
    w[0x2f34] &= 7;
    x = 3 * w[0x2f34];
    w[0x12] = rom[C1(0x3fe2) + x];
    wr16(w + 0x10, 0x380);
    return rd16(rom + C1(0x3fe0) + x);
}
void mg_c1_text_colors(uint8_t *w, const uint8_t *rom){ memcpy(w + 0x7e28, rom + 0x2d62e8, 0x18); }
void mg_c1_text_colors_clear(uint8_t *w){ memset(w + 0x7e50, 0, 16); }
void mg_c1_menu_art_send(uint8_t *w, const uint8_t *rom){
    unsigned i, from = mg_c1_wallpaper_find(w, rom);
    memmove(w + 0x36, w + 0x10, 2);
    mg_c1_video_send(w, w[0x12], from, 0x4200);
    wr16(w + 0x36, 0x800);
    mg_c1_video_send(w, 0xd2, 0xf000, 0x4400);
    wr16(w + 0x36, 0x1000);
    mg_c1_video_send(w, 0xc4, 0x7fc0, 0x5800);
    memcpy(w + 0x36, rom + C1(0x3ff8) + 3 * w[0x2f34], 3);
    wr16(w + 0x2c, 8);
    mg_c1_tint_prepare(w);
    from = rd16(w + 0x36);                                                 /* as cores que o jogador escolheu ficam no save ($1D57) */
    for(i = 0; i < 14; i += 2) wr16(w + 0x7e42 + i, mg_c1_tint_lighter(w, rd16(w + from + i)));
    memcpy(w + 0x7e00, rom + 0x2d62c0, 32);
    memmove(w + 0x7e06, w + 0x1d55, 2);
    for(i = 0; i < 0x15; i++){
        wr16(w + 0x36, 0x10);
        mg_c1_video_send(w, 0xc4, 0x7fc0u + 16 * rom[C1(0x3fcb) + i], 0x4080 + 16 * i);
    }
    mg_c1_text_colors(w, rom);
}
/* As letras aparecem aos poucos: $7B83 e quanto falta. */
void mg_c1_text_colors_fade(uint8_t *w, const uint8_t *rom){
    unsigned i;
    memmove(w + 0x2c, w + 0x7b83, 2);
    mg_c1_tint_prepare(w);
    for(i = 0; i < 0x18; i += 2) wr16(w + 0x7e28 + i, mg_c1_tint_darker(w, rd16(rom + C1(0x4166) + i) ^ 0xffff));
    memmove(w + 0x2c, w + 0x7b83, 2);
    mg_c1_tint_prepare(w);
    for(i = 0; i < 0x10; i += 2) wr16(w + 0x7e50 + i, mg_c1_tint_darker(w, rd16(rom + C1(0x414e) + i) ^ 0xffff));
}
