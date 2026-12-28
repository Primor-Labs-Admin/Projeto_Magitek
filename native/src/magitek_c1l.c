/* Batalha na tela (banco C1), decima segunda parte: como cada animacao comeca.
 * Antes de as pecas andarem, o golpe arruma a tela por um dos 127 numeros de
 * C2:E8D8: qual camada ondula, que recorte usar, quantas copias de cada peca e,
 * nas invocacoes, o desenho grande que vai para o fundo ou para os objetos. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_c3.h"
#include "magitek_hw.h"
#include "magitek_c1_piece.h"

#define HIGH 0x10000u
#define CANVAS 0xae3f

/* ---- desenhos grandes ---- */
static void art_shape(uint8_t *w, const uint8_t *rom, unsigned which){
    wr16(w + 0x10, which);
    mg_c1_canvas_clear(w);
    mg_c1_foe_prepare_alone(w, rom);
    mg_c1_foe_shape_alone(w, rom);
}
static void send_block(uint8_t *w, const uint8_t *rom, unsigned bank, unsigned from, unsigned to, unsigned size){ wr16(w + 0x10, size); mg_c1_video_copy(w, rom, bank, from, to); }
static void art_send(uint8_t *w, const uint8_t *rom, unsigned which, unsigned to, unsigned size){
    art_shape(w, rom, which);
    mg_c1_foe_unpack(w, rom);
    send_block(w, rom, 0x7e, CANVAS, to, size);
}
void mg_c1_art_back(uint8_t *w, const uint8_t *rom, unsigned which){ art_send(w, rom, which, 0, 0x1800); }
void mg_c1_art_sprites(uint8_t *w, const uint8_t *rom, unsigned which){ art_send(w, rom, which, 0x2400, 0x1400); }
void mg_c1_art_whole(uint8_t *w, const uint8_t *rom, unsigned which){ art_send(w, rom, which, 0, 0x2000); }
/* O mesmo em dez pedacos, um por quadro. O jogo tem a rotina, mas nunca a chama. */
void mg_c1_art_paced(uint8_t *w, const uint8_t *rom, unsigned which){
    unsigned i;
    art_shape(w, rom, which);
    mg_c1_foe_unpack(w, rom);
    for(i = 0; i < 10; i++){ const uint8_t *step = rom + C2(0xd471) + 4 * i; send_block(w, rom, 0x7e, rd16(step), rd16(step + 2), 0x180); }
}
void mg_c1_summon_load(uint8_t *w, const uint8_t *rom){ art_send(w, rom, 0x18f, 0x2000, 0x800); }
/* $14 desenhos de 4 cores por ponto viram um byte por ponto, em 7F:C401, para a camada que gira. */
void mg_c1_art_dots(uint8_t *w, uint8_t bank, unsigned at){
    unsigned x = 0, i, dot, v, from = (bank & 1u) << 16;
    w[0x12] = bank;
    do{
        for(i = 0; i < 8; i++, at += 2) for(dot = 0x80; dot; dot >>= 1, x += 2){
            const uint8_t *p = w + from + at;
            v = (p[0x11] & dot ? 8u : 0) | (p[0x10] & dot ? 4u : 0) | (p[1] & dot ? 2u : 0) | (p[0] & dot ? 1u : 0);
            w[HIGH + 0xc401 + x] = (uint8_t)(v ? v | 0x30 : 0);
        }
        at += 0x10;
    }while(--w[0x14]);
    wr16(w + 0x10, at);
    w[0x18] = 0;
    memset(w + 0x1a, 0, 4);
}
static void art_dots_send(uint8_t *w, const uint8_t *rom){
    w[0x14] = 0x3f;
    mg_c1_art_dots(w, 0x7e, CANVAS);
    send_block(w, rom, 0x7f, 0xc400, 0, 0x2000);
}
void mg_c1_art_turning(uint8_t *w, const uint8_t *rom, unsigned which){
    art_shape(w, rom, which);
    mg_c1_foe_unpack_map(w, rom, 0xc500);
    art_dots_send(w, rom);
}
void mg_c1_art_turning_wide(uint8_t *w, const uint8_t *rom, unsigned which){  /* a metade direita vai para baixo */
    unsigned x, row;
    art_shape(w, rom, which);
    mg_c1_foe_unpack_map(w, rom, 0xca00);
    for(x = 0; x < 0x10; x += 2) for(row = 0; row < 0x400; row += 0x100){
        w[HIGH + 0xce00 + row + x] = w[HIGH + 0xca10 + row + x];
        w[HIGH + 0xca10 + row + x] = 0x3f;
    }
    art_dots_send(w, rom);
}
static void art_colors(uint8_t *w, const uint8_t *rom, unsigned to){
    const uint8_t *from = rom + 0x127820 + rd16(w + 0x6169);
    memcpy(w + 0x7e00 + to, from, 0x20);
    memcpy(w + 0x7c00 + to, from, 0x20);
}
void mg_c1_art_colors_back(uint8_t *w, const uint8_t *rom){ art_colors(w, rom, 0x60); }
void mg_c1_art_colors_sprites(uint8_t *w, const uint8_t *rom){ art_colors(w, rom, 0x160); }

/* ---- preparos em comum ---- */
/* Quem o golpe atinge agora, em $12 e 6140. Com 62D1 ligado a parte da acao diz o lugar na fila, nao o alvo marcado. */
void mg_c1_target_now(uint8_t *w){
    unsigned y, part = rd16(w + 0x78), who;
    if(!w[0x62d1]){ mg_c1_target_find(w); return; }
    if(w[0x62d0]){ w[0x6140] = mg_c1_part_owner(w); return; }                 /* aqui $12 fica como estava */
    for(y = 0; y < 10 && w[(part + y) & 0xffff] & 0x80; y++);
    if(y == 10) y = 0;
    who = w[(part + y) & 0xffff];
    w[0x12] = (uint8_t)(who < 4 ? who : who | 0x80);
    w[0x6140] = (uint8_t)y;
}
void mg_c1_cut_open(uint8_t *w){                                             /* recorte sem nada escondido */
    unsigned i;
    for(i = 0; i < 151; i++){ wr16(w + 0x9a21 + 4 * i, 0xff); wr16(w + 0x961f + 2 * i, 0xff); }
    w[0x6197]++;
}
void mg_c1_cut_shut_top(uint8_t *w, unsigned size){ unsigned x; wr16(w + 0x10, size); for(x = 0; x < size; x += 4) wr16(w + 0x9a21 + x, 0xf708); w[0x6197]++; }
void mg_c1_map_other_clear(uint8_t *w, const uint8_t *rom, unsigned to){
    unsigned i;
    for(i = 0; i < 0x800; i += 2) wr16(w + CANVAS + i, 0x2ee);
    send_block(w, rom, 0x7e, CANVAS, to, 0x800);
}
void mg_c1_foe_map_other_empty(uint8_t *w, const uint8_t *rom){ mg_c1_foe_map_blank(w); mg_c1_foe_map_send_other(w, rom); }
void mg_c1_figures_below_line(uint8_t *w, unsigned line){                    /* quem esta acima da linha passa para tras */
    unsigned i;
    wr16(w + 0x10, line);
    for(i = 0; i < 4; i++) if(rd16(w + 0x8043 + 2 * i) < line) w[0x61bd + 32 * i] = 0x20;
    for(i = 0; i < 6; i++) if(rd16(w + 0x8027 + 2 * i) < line) w[0x80dc + 2 * i] = 0x21;
}
void mg_c1_figures_below_target(uint8_t *w){ mg_c1_target_now(w); mg_c1_figures_below(w, w[0x12]); }
static void speeds(uint8_t *w, unsigned back, unsigned front){ w[0x7b0e] = (uint8_t)back; w[0x7b0f] = (uint8_t)front; }
/* De cada grupo de oito pecas usado contra um alvo que 6080 nao dispensa, a primeira ganha `count` copias, uma depois da outra. */
void mg_c1_pieces_spread(uint8_t *w, uint8_t count, uint8_t delay){
    unsigned x, at, i, carry = w[0x6080] >> 3 & 1, bit;
    w[0x22] = count;
    w[0x26] = w[0x28] = delay;
    wr16(w + 0x12, w[0x613e] << 4 | (w[0x613d] & 0xf));
    wr16(w + 0x6080, rd16(w + 0x6080) >> 4);
    for(x = 0; x < 0x500; x += 0x80){
        if(!(w[0x6080] & 1) && w[0x12] & 1){
            w[0x14] = count;
            w[0x1a] = 1;
            at = x;
            do{
                wr16(w + 0x1e, at);
                for(i = 0; i < 0x10; i++, at++){
                    w[0x6a3e + at] = w[0x6a2e + at];
                    w[0x6f8e + at] = w[0x6f7e + at];
                    w[0x74de + at] = w[0x74ce + at];
                }
                w[0x10] = 0;
                w[FRAME + at] = w[0x1a]++;
                carry = (w[0x6a35 + at - 0x10] + delay) >> 8;
                w[0x6a35 + at] = (uint8_t)(w[0x6a35 + at - 0x10] + delay);
            }while(--w[0x14]);
        }
        bit = w[0x12] & 1;
        wr16(w + 0x12, rd16(w + 0x12) >> 1 | carry << 15);
        wr16(w + 0x6080, rd16(w + 0x6080) >> 1 | bit << 15);
        carry = 0;
    }
    wr16(w + 0x24, 0x500);
}
static void spread(uint8_t *w, unsigned delay, unsigned count){ mg_c1_pieces_spread(w, (uint8_t)count, (uint8_t)delay); speeds(w, count + 1, count + 1); }
/* Quantos alvos ha decide quantas copias cabem. */
void mg_c1_pieces_spread_fit(uint8_t *w, const uint8_t *rom, uint8_t delay){
    unsigned n = 0, bits;
    w[0x26] = delay;
    for(bits = rd16(w + 0x613d); bits; bits >>= 1) n += bits & 1;
    if(n > 6) n = 6;
    w[0x961b] = 6;
    if(rom[C2(0xf64d) + n]) mg_c1_pieces_spread(w, rom[C2(0xf64d) + n], delay);
    n = rom[C2(0xf654) + n];
    speeds(w, n, n);
}
/* As pecas partem do alvo. */
void mg_c1_pieces_from_target(uint8_t *w){
    unsigned x;
    for(x = 0; x < 0x200; x += 0x80){ w[FROM + x] = w[TO + x]; memmove(w + START_X + x, w + END_X + x, 4); }
    speeds(w, 2, 2);
}
void mg_c1_pieces_last_copy(uint8_t *w){                                     /* a peca 52 vira tres */
    unsigned i;
    w[0x6f56] = 0;
    for(i = 0; i < 0x10; i++){
        w[0x6f5e + i] = w[0x6f6e + i] = w[0x6f4e + i];
        w[0x74ae + i] = w[0x74be + i] = w[0x749e + i];
        w[0x79fe + i] = w[0x7a0e + i] = w[0x79ee + i];
    }
    w[0x6f66]++;
    w[0x6f76] = 2;
}
/* A camada que gira: mapa vazio, sem giro. */
void mg_c1_turning_clear(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x2000; i += 2) wr16(w + HIGH + 0xc400 + i, 0x3f);
    w[0x898d] &= 0xfe;
    memset(w + 0xe9c4, 0, 12);
    w[0xe9c5] = w[0xe9cb] = 1;
}
static void unpack_canvas(uint8_t *w, const uint8_t *rom, unsigned from){
    wr16(w + 0xf3, from);
    w[0xf5] = 0xd8;
    wr16(w + 0xf6, CANVAS);
    w[0xf8] = 0x7e;
    mg_c2_unpack(w, rom);
}
void mg_c1_turning_ship(uint8_t *w, const uint8_t *rom, unsigned tiles, unsigned map){
    unsigned row, i;
    unpack_canvas(w, rom, 0xd000);
    w[0xe9f0] = 0xff;
    w[0x898d] &= 0x12;
    w[0x14] = 0x3f;
    mg_c1_art_dots(w, 0x7e, tiles);
    unpack_canvas(w, rom, 0xdaf2);
    for(row = 0; row < 0x20; row++) for(i = 0; i < 0x20; i++) w[HIGH + 0xc400 + 0x100 * row + 2 * i] = w[CANVAS + map + 0x20 * row + i];
    w[0x12] = 0;
    send_block(w, rom, 0x7f, 0xc400, 0, 0x2000);
    w[0xe9ee]++;
    speeds(w, 2, 2);
}
static void ripple(uint8_t *w, unsigned move, unsigned kind){ wr16(w + 0x10, move); mg_c1_lines_shift_all(w, (uint8_t)kind); }
enum { BACK = 1, FRONT = 2, KEEP = 0xff };                                    /* em que camada o recorte vale */
static void cut(uint8_t *w, unsigned where, unsigned kind){
    mg_c1_cut_open(w);
    if(where & BACK) mg_hw_out(0x2123, 0x3c);
    if(where & FRONT) mg_hw_out(0x2124, 0xcc);
    if(kind != KEEP) w[0x961b] = (uint8_t)kind;
}

/* ---- quem aparece sozinho ---- */
static void ally_priority(uint8_t *w, unsigned who, unsigned bits){ w[0x61bd + (who << 5 & 0xff)] = (uint8_t)bits; }
void mg_c1_target_front(uint8_t *w){
    unsigned who;
    mg_c1_target_now(w);
    who = w[0x12];
    if(who & 0x80) w[0x80dc + foe_of(who & 0xf)] = 0x31; else ally_priority(w, who & 3, 0x30);
}
void mg_c1_actor_front(uint8_t *w){ mg_c1_actor_find(w); if(!(w[0x10] & 0x80)) ally_priority(w, w[0x10], 0x30); }
static unsigned foe_mask(const uint8_t *rom, unsigned who){ return mg_c1_bit(rom, ((who & 0x7f) - 4) & 0xff); }
static void step_aside(uint8_t *w, const uint8_t *rom){ w[0x7b67] = 0; mg_c1_figures_front(w); mg_c1_frame(w, rom); }
/* O inimigo `who` passa para a outra camada e some da sua. */
void mg_c1_foe_alone(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned mask = foe_mask(rom, who);
    mg_c1_foes_draw_only(w, rom, (uint8_t)mask);
    mg_c1_actor_front(w);
    mg_c1_foe_map_send(w, rom);
    mg_c1_frame(w, rom);
    w[0x60ab] = (uint8_t)~mask;
    w[0x627d] &= 0x7f;
    speeds(w, 2, 2);
}
static void foe_alone_behind(uint8_t *w, const uint8_t *rom, int target){
    mg_c1_figures_front(w);
    w[0x7b67] = 0;
    mg_c1_frame(w, rom);
    mg_c1_figures_below_target(w);
    w[0x896f] &= 0xef;
    if(target) mg_c1_target_now(w); else mg_c1_actor_find(w);
    mg_c1_foe_alone(w, rom, w[target ? 0x12 : 0x10]);
}
static void ally_colors_back(uint8_t *w, unsigned who){ memcpy(w + 0x7e60, w + 0x7f80 + 32 * (who & 3), 0x20); }
static void ally_alone(uint8_t *w, const uint8_t *rom, unsigned who){
    uint8_t keep = w[0x898d];
    w[0x898d] &= 0xfe;
    w[0x896f] = (uint8_t)((w[0x896f] & 0xe7) | 0x50);
    mg_c1_foe_map_empty(w, rom);
    w[0x898d] = keep;
    ally_colors_back(w, who);
}
static void alone_end(uint8_t *w){ w[0x627d] &= 0x7f; ripple(w, 0x102, 4); }
void mg_c1_target_alone(uint8_t *w, const uint8_t *rom){                     /* so o alvo ondula */
    unsigned who, mask;
    uint8_t keep;
    step_aside(w, rom);
    mg_c1_foe_map_other_empty(w, rom);
    mg_c1_target_now(w);
    who = w[0x12];
    if(who & 0x80){
        mask = foe_mask(rom, who);
        w[0x14] = (uint8_t)mask;
        keep = w[0x898d];
        w[0x898d] &= 0xfe;
        mg_c1_foes_draw_only(w, rom, (uint8_t)mask);
        mg_c1_foe_map_send(w, rom);
        mg_c1_figures_below_target(w);
        mg_c1_frame(w, rom);
        w[0x896f] &= 0xe7;
        w[0x898d] = keep;
        w[0x60ab] = (uint8_t)~mask;
        mg_c1_frame(w, rom);
    }else ally_alone(w, rom, who);
    alone_end(w);
}
void mg_c1_actor_alone(uint8_t *w, const uint8_t *rom){
    step_aside(w, rom);
    mg_c1_foe_map_other_empty(w, rom);
    mg_c1_actor_find(w);
    ally_alone(w, rom, w[0x10]);
    alone_end(w);
}
void mg_c1_target_alone_once(uint8_t *w, const uint8_t *rom){                /* so se ele ja nao estiver assim */
    unsigned who;
    wr16(w + 0x22, ~rd16(w + 0x6080));
    if(!(rd16(w + 0x607e) & rd16(w + 0x22))) return;
    step_aside(w, rom);
    mg_c1_figures_below_target(w);
    mg_c1_foe_map_other_empty(w, rom);
    mg_c1_target_now(w);
    who = w[0x12];
    if(who & 0x80){
        mg_c1_foes_draw_only(w, rom, (uint8_t)foe_mask(rom, who));
        mg_c1_foe_map_send(w, rom);
        mg_c1_frame(w, rom);
    }else{ ally_colors_back(w, who); w[0x896f] |= 0x10; }
    w[0x627d] &= 0x7f;
    mg_c1_target_front(w);
    mg_c1_frame(w, rom);
    w[0x896f] = (uint8_t)((w[0x896f] & 0xf7) | 0x40);
    ripple(w, 0x102, 0x12);
}

/* ---- preparos de um golpe so ---- */
static void actor_over(uint8_t *w){ mg_c1_figures_front(w); mg_c1_actor_find(w); mg_c1_figures_below(w, w[0x10]); }
static uint8_t *actor_piece(uint8_t *w, const uint8_t *rom, unsigned field){ return w + field + 0x10 + rd16(rom + C2(0xce8b) + 2 * w[0x10]); }
static void three_round(uint8_t *w, const uint8_t *rom){                     /* tres pecas a um terco de volta */
    unsigned i;
    mg_c1_actor_find(w);
    for(i = 0; i < 3; i++){ *actor_piece(w, rom, 0x6a35 + 16 * i) = 1; *actor_piece(w, rom, ANGLE + 16 * i) = (uint8_t)(0x55 * i); }
    ripple(w, 0x302, 0x10);
    w[0x7b0f] = 4;
}
static void actor_shine(uint8_t *w){ ripple(w, 0x102, 0x12); actor_over(w); speeds(w, 2, 2); w[0x896f] &= 0xf7; }
static void six_apart(uint8_t *w, const uint8_t *rom){                       /* tres pares, um atras do outro */
    static const uint8_t WHEN[3] = {1, 9, 0x11};
    unsigned i;
    mg_c1_actor_find(w);
    for(i = 0; i < 6; i++) *actor_piece(w, rom, 0x6a35 + 16 * i) = WHEN[i / 2];
    for(i = 2; i < 6; i++) *actor_piece(w, rom, 0x6f8c + 16 * i) = (uint8_t)(i / 2);
    for(i = 1; i < 6; i += 2) *actor_piece(w, rom, ANGLE + 16 * i) = 0x80;
    for(i = 0; i < 6; i++) *actor_piece(w, rom, RADIUS + 16 * i) = i & 1 ? 0xff : 0;
    actor_shine(w);
    w[0x7b0f] = 7;
}
static void sketch_copy(uint8_t *w){                                         /* o mapa do desenho se repete embaixo */
    unsigned x, v;
    mg_c1_actor_find(w);
    w[0x12] = (uint8_t)(4 * w[0x10]);
    for(x = 0; x < 0x40; x += 2){
        uint8_t *p = w + HIGH + 0xc400 + x;
        if(p[0] == 0xee) continue;
        v = p[0] + w[0x12];
        p[0] = p[0x200] = (uint8_t)v;
        p[1] |= 2;
        p[0x201] |= 2;
    }
    memcpy(w + 0x7e60, w + 0x7f80 + (w[0x10] << 5 & 0xff), 0x20);
}
static void map_priority_off(uint8_t *w, unsigned size){ unsigned x; for(x = 0; x < size; x += 2) w[HIGH + 0xc401 + x] &= 0xdf; }
static void three_waits(uint8_t *w){ w[0x6f55] = 8; w[0x6f65] = 0x10; w[0x6f75] = 0x18; }
static void map_colors_other(uint8_t *w){
    unsigned row, x;
    for(row = 0; row < 0xa0; row += 0x20) for(x = 0; x < 0x10; x += 2){
        uint8_t *p = w + HIGH + 0xc411 + row + x;
        p[0] = (uint8_t)((p[0] & 0xe3) | 0x10);
        p[0x90] = (uint8_t)((p[0x90] & 0xe3) | 0x10);
    }
}
static void twelve_pieces(uint8_t *w){                                       /* seis pares iguais a peca 52, de 6 em 6 quadros */
    unsigned x, i;
    for(x = 0; x < 0x300; x += 0x80) for(i = 0; i < 0x20; i++){
        w[0x6a2e + x + i] = w[0x6f4e + (i & 0xf)];
        w[0x6f7e + x + i] = w[0x749e + (i & 0xf)];
        w[0x74ce + x + i] = w[0x79ee + (i & 0xf)];
    }
    w[0x10] = 0;
    for(x = 0; x < 0x300; x += 0x80){ w[0x6a35 + x] = w[0x10] += 6; w[0x6a45 + x] = w[0x10] += 6; w[FRAME + x]++; }
}
static void face_target(uint8_t *w){                                         /* cercado: olha para o lado de quem apanha */
    unsigned i, side;
    mg_c1_pieces_from_target(w);
    if(w[0x201f] == 2){
        side = !(w[0x201e] & w[0x61ab] & w[0x2eac]);
        for(i = 0; i < 4; i++){ w[FLIP + 0x80 * i] = (uint8_t)side; w[0x61be + 32 * i] = side ? 0x40 : 0; }
    }else if(w[0x201f] == 3){ w[FLIP + 0x100]++; w[FLIP + 0x180]++; }
}
static void person_steps_in(uint8_t *w){                                         /* o personagem 13 passa a ser quem faz */
    unsigned i, x;
    w[0x60ac]++;
    for(i = 0; i < 4 && w[0x2ec6 + 32 * i] != 0xd; i++);
    if(i == 4) return;
    wr16(w + 0x10, i);
    wr16(w + 0x14, rd16(w + 0x8033 + 2 * i) - 8);
    wr16(w + 0x16, rd16(w + 0x803b + 2 * i) - 8);
    for(x = 0; x < 0x500; x += 0x80){
        w[TO + x] = w[FROM + x];
        w[FROM + x] = (uint8_t)i;
        memmove(w + END_X + x, w + START_X + x, 4);
        memmove(w + START_X + x, w + 0x14, 4);
    }
    w[0xe9ee]++;
}
static void back(uint8_t *w, const uint8_t *rom, unsigned which){ mg_c1_art_back(w, rom, which); mg_c1_art_colors_back(w, rom); }
static void sprites(uint8_t *w, const uint8_t *rom, unsigned which){ mg_c1_art_sprites(w, rom, which); mg_c1_art_colors_sprites(w, rom); }
static void turning(uint8_t *w, const uint8_t *rom, unsigned which){         /* invocacao que gira no fundo e tambem existe em objetos */
    mg_c1_turning_clear(w);
    if(which == 0x18f) mg_c1_art_turning_wide(w, rom, which); else mg_c1_art_turning(w, rom, which);
    mg_c1_art_colors_back(w, rom);
    mg_c1_map_back_clear(w);
    sprites(w, rom, which);
}
static void screen(uint8_t *w, unsigned off, unsigned on){ w[0x896f] = (uint8_t)((w[0x896f] & ~off) | on); }

/* O preparo de numero `which`. */
void mg_c1_start(uint8_t *w, const uint8_t *rom, unsigned which){
    switch(which &= 0x7f){
    case 0x00: ripple(w, 0x302, 0x10); break;
    case 0x01: case 0x07: w[0x60ac]++; w[0x7b0f] = 2; ripple(w, 0x302, 0x10); break;
    case 0x02: speeds(w, 6, 6); ripple(w, 0x302, 0x10); break;
    case 0x6d: back(w, rom, 0x194);                                         /* e segue como o 03 */
    /* fallthrough */
    case 0x03: ripple(w, 0x402, 0x13); cut(w, FRONT, 1); speeds(w, 2, 2); break;
    case 0x04: ripple(w, 0x402, 0x13); cut(w, BACK, 0); actor_over(w); ally_priority(w, w[0x10] & 3, 0x30); speeds(w, 2, 2); break;
    case 0x05: w[0x60aa]++; speeds(w, 6, 2); break;
    case 0x06: foe_alone_behind(w, rom, 1); break;
    case 0x08:
        mg_c1_target_alone(w, rom);
        ripple(w, 0x8402, 0x13);
        cut(w, FRONT, 0);
        mg_c1_foe_map_other_empty(w, rom);
        screen(w, 0, 0x48);
        memset(w + 0x4af5, 0, 4);
        w[0x60ad]++;
        break;
    case 0x09: w[0x60ac]++; speeds(w, 8, 8); ripple(w, 0x102, 0x12); break;
    case 0x0a: ripple(w, 0x402, 0x13); w[0x60ac]++; speeds(w, 2, 2); break;
    case 0x0b: case 0x10: speeds(w, 2, 2); break;
    case 0x0c: ripple(w, 0x402, 0x13); cut(w, FRONT, 0); w[0x60ac]++; w[0x60ad]++; speeds(w, 2, 2); break;
    case 0x0d: break;
    case 0x0e: case 0x5a:
        ripple(w, 0x102, 0x10);
        cut(w, BACK, 2);
        actor_over(w);
        speeds(w, 2, 2);
        if(which == 0x5a){ ripple(w, 0x102, 0x12); w[0x961b] = 8; }
        break;
    case 0x0f: actor_shine(w); break;
    case 0x11: six_apart(w, rom); break;
    case 0x12: three_round(w, rom); break;
    case 0x13: ripple(w, 0x102, 0x12); cut(w, BACK, 0); actor_over(w); speeds(w, 2, 2); break;
    case 0x14: spread(w, 6, 5); break;
    case 0x15: ripple(w, 0x402, 0x13); spread(w, 8, 5); break;
    case 0x16: ripple(w, 0x102, 0x12); cut(w, BACK, 3); speeds(w, 2, 2); break;
    case 0x17: ripple(w, 0x102, 0x12); spread(w, 0x28, 1); break;
    case 0x18: ripple(w, 0x102, 0x10); cut(w, BACK, 0); w[0x60ac]++; spread(w, 3, 5); break;
    case 0x19: ripple(w, 0x4102, 0x10); cut(w, BACK, 0); speeds(w, 2, 2); break;
    case 0x1a: spread(w, 8, 5); ripple(w, 0x402, 0x13); cut(w, FRONT, 0); break;
    case 0x1b: ripple(w, 0x102, 0x12); break;
    case 0x68: back(w, rom, 0x188);
    /* fallthrough */
    case 0x1c: spread(w, 0, 3); ripple(w, 0x102, 0x12); break;
    case 0x1d: mg_c1_target_alone(w, rom); break;
    case 0x1e: spread(w, 8, 5); ripple(w, 0x102, 0x12); cut(w, BACK, 4); w[0x60ac]++; break;
    case 0x1f: w[0x60ac]++; ripple(w, 0x202, 0x10); cut(w, BACK, 0); mg_c1_target_front(w); break;
    case 0x20: spread(w, 8, 5); ripple(w, 0x402, 0x11); cut(w, BACK | FRONT, 0); break;
    case 0x21: spread(w, 8, 5); ripple(w, 0x102, 0x10); cut(w, BACK, 5); w[0x60ac]++; break;
    case 0x22: w[0x60ac]++; spread(w, 0, 5); break;
    case 0x23: case 0x2d: ripple(w, 0x402, 0x13); break;
    case 0x24: spread(w, 6, 5); mg_c1_target_alone(w, rom); break;
    case 0x25: ripple(w, 0x302, 0x10); spread(w, 8, 2); break;
    case 0x26: screen(w, 8, 0); ripple(w, 0x102, 4); break;
    case 0x27: mg_c1_target_alone_once(w, rom); break;
    case 0x28: ripple(w, 0x402, 0x11); cut(w, BACK | FRONT, KEEP); mg_c1_pieces_spread_fit(w, rom, 8); break;
    case 0x29: ripple(w, 0x202, 0x10); cut(w, BACK, 6); mg_c1_target_front(w); w[0x60ac] = 0; break;
    case 0x2a: ripple(w, 0x402, 0x10); cut(w, FRONT, 2); break;
    case 0x2b: ripple(w, 0x4102, 0x12); speeds(w, 2, 2); break;
    case 0x2c: ripple(w, 0x102, 0x12); cut(w, FRONT, 0); break;
    case 0x2e: spread(w, 8, 5); ripple(w, 0x102, 0x12); w[0x60ac]++; break;
    case 0x2f:                                                              /* o proprio inimigo vira o desenho grande */
        mg_c1_map_other_clear(w, rom, 0x2800);
        w[0x898d] &= 0xfe;
        mg_c1_art_whole(w, rom, rd16(w + 0x2001 + (w[(rd16(w + 0x76) + 3) & 0xffff] << 1 & 0xff)));
        speeds(w, 2, 2);
        break;
    case 0x30: spread(w, 0, 7); cut(w, BACK, 0); ripple(w, 0x102, 0x10); break;
    case 0x31: spread(w, 0, 2); screen(w, 8, 0); ripple(w, 0x202, 4); w[0x60ac]++; break;
    case 0x32: ripple(w, 0x4102, 0x14); cut(w, BACK | FRONT, 7); screen(w, 8, 0); break;
    case 0x33: sprites(w, rom, 0x181); ripple(w, 0x102, 0x10); speeds(w, 2, 2); break;
    case 0x34: sprites(w, rom, 0x185); w[0x62b0]++; break;
    case 0x35: cut(w, BACK, 6); sprites(w, rom, 0x184); ripple(w, 0x402, 0x12); speeds(w, 2, 2); break;
    case 0x36: cut(w, FRONT, 0); sprites(w, rom, 0x187); ripple(w, 0x102, 0x12); speeds(w, 2, 2); break;
    case 0x37: back(w, rom, 0x192); ripple(w, 0x202, 0x10); speeds(w, 2, 2); break;
    case 0x38: sprites(w, rom, 0x180); ripple(w, 0x202, 0x10); speeds(w, 2, 2); break;
    case 0x39: sprites(w, rom, 0x182); ripple(w, 0x502, 0x12); speeds(w, 2, 2); break;
    case 0x3a: w[0x62ad] = w[0x62ae] = 0; mg_c1_pieces_spread_fit(w, rom, 8); back(w, rom, 0x183); ripple(w, 0x402, 0x11); break;
    case 0x3b:
        back(w, rom, 0x18e);
        ripple(w, 0x102, 4);
        mg_c1_figures_front(w);
        mg_c1_figures_below_line(w, 0x81);
        cut(w, BACK, KEEP);
        mg_c1_cut_shut_top(w, 0x200);
        mg_c1_pieces_last_copy(w);
        screen(w, 8, 0);
        speeds(w, 2, 2);
        break;
    case 0x3c: sprites(w, rom, 0x193); speeds(w, 2, 2); break;
    case 0x3d: sprites(w, rom, 0x191); ripple(w, 0x102, 0x10); cut(w, BACK, 4); speeds(w, 2, 2); break;
    case 0x3e: sprites(w, rom, 0x197); ripple(w, 0x102, 0x14); cut(w, BACK, 0); screen(w, 8, 0); speeds(w, 2, 2); break;
    case 0x3f: sprites(w, rom, 0x19a); ripple(w, 0x402, 0x12); speeds(w, 2, 2); break;
    case 0x40: back(w, rom, 0x195); spread(w, 0, 3); ripple(w, 0x102, 0x12); ripple(w, 0x402, 0x13); break;
    case 0x41: sprites(w, rom, 0x199); ripple(w, 0x102, 0x12); speeds(w, 2, 2); break;
    case 0x42: mg_c1_pieces_spread_fit(w, rom, 2); back(w, rom, 0x18d); cut(w, FRONT, 0); break;
    case 0x43: sprites(w, rom, 0x186); ripple(w, 0x102, 0x12); cut(w, FRONT, 0); speeds(w, 2, 2); break;
    case 0x44: back(w, rom, 0x189); mg_c1_pieces_from_target(w); break;
    case 0x45: turning(w, rom, 0x18b); w[0x62b0]++; break;
    case 0x46: back(w, rom, 0x198); speeds(w, 2, 2); break;
    case 0x47: spread(w, 3, 3); ripple(w, 0x202, 0x10); break;
    case 0x48: mg_c1_pieces_spread_fit(w, rom, 0x10); mg_c1_figures_front(w); mg_c1_figures_below_line(w, 0x60); break;
    case 0x49: ripple(w, 0x102, 2); map_priority_off(w, 0x20); mg_c1_figures_front(w); break;
    case 0x4a: ripple(w, 0x202, 0x10); spread(w, 1, 7); break;
    case 0x4b: ripple(w, 0x202, 0x10); spread(w, 1, 7); sketch_copy(w); ripple(w, 0x4102, 0x12); break;
    case 0x4c: ripple(w, 0x102, 0x12); cut(w, BACK, 3); spread(w, 6, 7); ripple(w, 0x102, 0x10); break;
    case 0x4d: spread(w, 0x10, 2); break;
    case 0x4e: w[0x99]++; w[0x60ad]++; ripple(w, 0x502, 0x12); spread(w, 8, 2); break;
    case 0x4f: ripple(w, 0x202, 0x10); break;
    case 0x50: ripple(w, 0x102, 2); map_priority_off(w, 0x40); mg_c1_figures_front(w); cut(w, BACK, 6); break;
    case 0x51: ripple(w, 0x502, 0x12); break;
    case 0x52: ripple(w, 0x102, 0x12); cut(w, BACK, 1); break;
    case 0x53: ripple(w, 0x4102, 0x12); w[0x60ac]++; spread(w, 2, 5); break;
    case 0x54: ripple(w, 0x4502, 0x12); cut(w, FRONT, 0); screen(w, 0x10, 0); break;
    case 0x55: mg_c1_target_alone(w, rom); cut(w, FRONT, 3); screen(w, 0, 8); spread(w, 2, 5); ripple(w, 0x402, 0x13); break;
    case 0x56: spread(w, 7, 2); ripple(w, 0x102, 0x12); break;
    case 0x57: spread(w, 0x10, 3); ripple(w, 0x202, 0x10); break;
    case 0x58: mg_c1_target_alone(w, rom); screen(w, 0, 8); ripple(w, 0x402, 0x13); break;
    case 0x59: face_target(w); break;
    case 0x5b: mg_c1_pieces_last_copy(w); speeds(w, 3, 3); cut(w, BACK, 0); ripple(w, 0x102, 0x12); break;
    case 0x5c: cut(w, BACK, KEEP); mg_c1_cut_shut_top(w, 0x120); mg_c1_pieces_last_copy(w); three_waits(w); ripple(w, 0x102, 0x12); break;
    case 0x5d: cut(w, FRONT, 0); ripple(w, 0x502, 0x12); break;
    case 0x5e: ripple(w, 0x102, 0x12); spread(w, 4, 1); break;
    case 0x5f: map_colors_other(w); mg_c1_pieces_last_copy(w); three_waits(w); ripple(w, 0x502, 0x12); break;
    case 0x60: cut(w, 0, 0); speeds(w, 2, 2); break;
    case 0x61: ripple(w, 0x402, 1); cut(w, BACK | FRONT, KEEP); speeds(w, 2, 2); break;
    case 0x62: foe_alone_behind(w, rom, 0); break;
    case 0x63: mg_c1_turning_clear(w); mg_c1_turning_ship(w, rom, 0xb63f, 0); twelve_pieces(w); break;
    case 0x64: mg_c1_turning_clear(w); mg_c1_turning_ship(w, rom, CANVAS, 0x400); break;
    case 0x65: cut(w, FRONT, 6); break;
    case 0x66: mg_c1_target_alone(w, rom); w[0x60ac]++; break;
    case 0x67: spread(w, 8, 3); ripple(w, 0x202, 0x10); ripple(w, 0x4102, 0x12); break;
    case 0x69: back(w, rom, 0x196); spread(w, 8, 5); break;
    case 0x6a: back(w, rom, 0x190); speeds(w, 2, 2); break;
    case 0x6b: turning(w, rom, 0x18c); w[0x62b0]++; break;
    case 0x6c: sprites(w, rom, 0x18a); ripple(w, 0x502, 0x12); speeds(w, 2, 2); break;
    case 0x6e:
        mg_c1_art_sprites(w, rom, 0x19b);
        memcpy(w + 0x7f60, rom + 0x2d6300, 0x20);
        memcpy(w + 0x7d60, rom + 0x2d6300, 0x20);
        ripple(w, 0x102, 2);
        speeds(w, 2, 2);
        break;
    case 0x6f: spread(w, 3, 3); ripple(w, 0x202, 0x10); mg_c1_target_alone(w, rom); break;
    case 0x70:
        w[0x60ac]++;
        spread(w, 0, 5);
        mg_c1_target_alone(w, rom);
        w[0x60ac] = 0;
        mg_c1_target_now(w);
        if(!(w[0x12] & 0x80) && w[0x2ec1 + 32 * (w[0x12] & 3)] & 0x80) w[0x6f2e] = w[0x6f3e] = 0;
        break;
    case 0x71: ripple(w, 0x202, 0x10); spread(w, 0x10, 5); break;
    case 0x72: w[0x60ac]++; spread(w, 0, 5); w[0x60ac] = 0; ripple(w, 0x4102, 0x14); cut(w, BACK | FRONT, 7); screen(w, 8, 0); break;
    case 0x73: mg_c1_target_alone_once(w, rom); w[0x60ac]++; spread(w, 0, 3); ripple(w, 0x202, 0x10); break;
    case 0x74: turning(w, rom, 0x18f); sprites(w, rom, 0x19c); mg_c1_pieces_last_copy(w); cut(w, FRONT, 0); speeds(w, 1, 1); break;
    case 0x75: mg_c1_turning_clear(w); mg_c1_turning_ship(w, rom, 0xbe3f, 0x800); spread(w, 3, 2); break;
    case 0x76: cut(w, BACK, 0); ripple(w, 0x102, 0x12); break;
    case 0x77: mg_c1_actor_alone(w, rom); break;
    case 0x78: spread(w, 3, 3); break;
    case 0x79: back(w, rom, rd16(rom + C2(0xea9d) + (w[0xe9e7] << 1 & 0xff))); break;
    case 0x7a: ripple(w, 0x402, 0x10); cut(w, FRONT, 2); spread(w, 4, 7); w[0x60ad]++; break;
    case 0x7b: w[0x898d] &= 0xfe;
    /* fallthrough */
    case 0x7c: mg_c1_target_alone(w, rom); screen(w, 0, 8); break;
    case 0x7d: spread(w, 5, 2); ripple(w, 0x202, 0x10); break;
    case 0x7e: person_steps_in(w); break;
    case 0x7f:                                                              /* golpe sem preparo: a tabela acaba no 7E e o original cai no meio do 59 */
        w[0x8e5f]++;
        w[0x6160] = (uint8_t)(w[0x6160] << 1);
        if(w[0x201f] == 3){ w[FLIP + 0x100]++; w[FLIP + 0x180]++; }
        break;
    }
}
