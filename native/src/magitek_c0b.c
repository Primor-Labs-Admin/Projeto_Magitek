/* O motor das cenas (C0:9A5A): le o roteiro apontado por $E5-$E7 e executa os
 * comandos que movem personagens, abrem conversas, trocam de mapa, mudam cores
 * e guardam o andamento da historia. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define OBJECT 41u
#define NOBODY 0x7d9u
#define CAMERA 0x7b0u
#define PEOPLE 0x290u
#define SHEETS 0x250u                                                      /* 16 fichas de 37 bytes */

static struct { MgC0Module call; void *user; } outside;
/* Modulos que ainda nao existem em C (mapa-mundi, finais...): `entry` e o endereco original. */
void mg_c0_set_module_hook(MgC0Module call, void *user){ outside.call = call; outside.user = user; }
void mg_c0_module(uint8_t *w, uint32_t entry){
    mg_hw_out((uint16_t)entry, (uint8_t)(entry >> 16));
    if(outside.call) outside.call(outside.user, w, entry);
}

/* ---- o ponteiro do roteiro ---- */
static uint32_t script(const uint8_t *w){ return rd16(w + 0xe5) | (uint32_t)w[0xe7] << 16; }
static void script_set(uint8_t *w, uint32_t at){ w[0xe5] = (uint8_t)at; w[0xe6] = (uint8_t)(at >> 8); w[0xe7] = (uint8_t)(at >> 16); }
static void put24(uint8_t *p, uint32_t v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); }
static uint32_t get24(const uint8_t *p){ return rd16(p) | (uint32_t)p[2] << 16; }
/* Os destinos do roteiro contam a partir do banco CA. */
static uint32_t target(const uint8_t *p){ return rd16(p) | (uint32_t)(uint8_t)(p[2] + 0xca) << 16; }
static unsigned next(uint8_t *w, unsigned bytes){ script_set(w, script(w) + bytes); return 1; }      /* segue neste quadro */
static unsigned pause(uint8_t *w, unsigned bytes){ script_set(w, script(w) + bytes); return 0; }     /* continua no proximo */
/* Pilha de chamadas: volta em $0594, comeco em $05F4, repeticoes em $05C4; topo em $E8. */
static unsigned call(uint8_t *w, uint32_t back, uint32_t to, uint8_t times){
    unsigned x = rd16(w + 0xe8);
    put24(w + 0x594 + x, back);
    script_set(w, to);
    put24(w + 0x5f4 + x, to);
    x = (x + 3) & 0xffff;
    wr16(w + 0xe8, x);
    w[0x5c4 + x] = times;
    return 1;
}
static void pop(uint8_t *w){ wr16(w + 0xe8, rd16(w + 0xe8) - 3); }
static unsigned again(uint8_t *w){ script_set(w, get24(w + 0x5f1 + rd16(w + 0xe8))); return 1; }

/* ---- quem o comando nomeia: 0 a $30 = objeto; $31 a $34 = lugar na fila do jogador ---- */
/* Deslocamento do objeto; troca $EB pelo numero dele. */
uint16_t mg_c0_event_object(uint8_t *w){
    unsigned y;
    if(w[0xeb] < 0x31) return (uint16_t)(w[0xeb] * OBJECT);
    y = rd16(w + 0x803 + (uint8_t)((w[0xeb] - 0x31) * 2));
    if(y == CAMERA || (w[0x867 + y] & 7) != w[0x1a6d]){ w[0xeb] = 0x31; return NOBODY; }
    w[0xeb] = (uint8_t)(y / OBJECT);
    return (uint16_t)y;
}
/* Deslocamento da ficha do personagem. */
uint16_t mg_c0_event_sheet(uint8_t *w){
    uint8_t who = w[0xeb];
    if(who >= 0x31){
        unsigned y = rd16(w + 0x803 + (uint8_t)((who - 0x31) * 2));
        who = y == CAMERA || (w[0x867 + y] & 7) != w[0x1a6d] ? 0x11 : (uint8_t)(y / OBJECT);
    }
    return (uint16_t)(who * 37u);
}
/* Prepara a batalha de cena: formacao, cenario e musica. */
void mg_c0_event_battle(uint8_t *w, const uint8_t *rom){
    unsigned x = w[0xeb] * 4u;
    if(mg_c0_rand_formation(w, rom) >= 0xc0) x += 2;
    memcpy(w + 0x11e0, rom + 0xf5000 + x, 2);
    w[0x78a] = w[0xec] & 0xc0;
    w[0x11e2] = (w[0xec] & 0x3f) == 0x3f ? w[0x522] & 0x7f : w[0xec] & 0x3f;
    w[0x11e3] = 0;
    w[0x11e4] = (w[0x1ed7] & 0x10) >> 1;
    w[0x56] = 1;
}
/* Endereco do texto numero $D0 (banco CD, ou CE dos que passam do limite da lista). */
void mg_c0_dialog_find(uint8_t *w, const uint8_t *rom){
    unsigned n = rd16(w + 0xd0);
    memcpy(w + 0xc9, rom + 0xce602 + ((n * 2) & 0xffff), 2);
    w[0xcb] = n >= rd16(rom + 0xce600) ? 0xce : 0xcd;
    w[0x568] = 1;
}
static void dialog(uint8_t *w, const uint8_t *rom){
    wr16(w + 0xd0, rd16(w + 0xeb) & 0x1fff);
    w[0xbc] = w[0xec] & 0x80 ? 0x12 : 1;
    w[0x564] = w[0xec] >> 6 & 1;
    mg_c0_dialog_find(w, rom);
    w[0xba] = 1;
}
/* Roteiro de movimento de um objeto: comeca logo depois do comando, e a cena pula por cima. */
static unsigned object_script(uint8_t *w, unsigned y){
    w[0x87c + y] = (uint8_t)((w[0x87c + y] & 0xf0) | 1);
    w[0x886 + y] = 0;
    put24(w + 0x883 + y, script(w) + 2);
    if(w[0xeb] & 0x80){                                                    /* a cena espera ele terminar */
        w[0xe2] = w[0xea] >= 0x31 ? (uint8_t)(rd16(w + 0x803 + (uint8_t)((w[0xea] - 0x31) * 2)) / OBJECT) : w[0xea];
        w[0xe1] = 0x80;
    }
    return next(w, (uint8_t)((w[0xeb] & 0x7f) + 2));
}
static unsigned object_script_line(uint8_t *w){
    unsigned y = rd16(w + 0x803 + (uint8_t)((w[0xea] - 0x31) * 2));
    if(y == CAMERA || (w[0x867 + y] & 7) != w[0x1a6d]){ w[0xea] = 0x31; y = NOBODY; }
    else w[0xea] = (uint8_t)(y / OBJECT);
    return object_script(w, y);
}
/* Passa pelos 16 personagens; as marcas em $1EB4 dizem quais servem. */
static void who_marks(uint8_t *w, uint8_t mask, uint8_t equal){            /* mask 0x40: presentes; 7: do grupo (equal 0 = de algum) */
    unsigned i;
    w[0x1eb4] = w[0x1eb5] = 0;
    for(i = 0; i < 16; i++){
        uint8_t v = w[0x867 + OBJECT * i] & mask;
        if(equal ? v == equal - 1 : v != 0) w[0x1eb4 + (i >> 3)] |= (uint8_t)(1u << (i & 7));
    }
}
static unsigned speed(uint8_t v, unsigned negate){
    if(!(v & 0x80)) return v * 16u;
    return negate ? 0u - (uint8_t)-v * 16u : ~((uint8_t)~v * 16u);
}
static unsigned layer_speed(uint8_t *w, unsigned to, unsigned negate){
    wr16(w + to, speed(w[0xeb], negate));
    wr16(w + to + 2, speed(w[0xec], negate));
    return next(w, 3);
}
static unsigned tint_command(uint8_t *w, const uint8_t *rom, uint8_t objects, unsigned bytes){
    mg_c0_tint(w, mg_c0_tint_color(w, rom, w[0xeb]), objects);
    return pause(w, bytes);
}
static unsigned flag_command(uint8_t *w, unsigned set, unsigned on){
    uint8_t bit = (uint8_t)(1u << (w[0xeb] & 7)), *p = w + set + (w[0xeb] >> 3);
    *p = on ? *p | bit : *p & (uint8_t)~bit;
    return next(w, 2);
}
/* Troca de mapa; `$E5` ja aponta para este comando. */
static unsigned map_change(uint8_t *w, const uint8_t *rom){
    unsigned map;
    w[0x84] = 1;
    w[0x11fa] = w[0xef];
    if(w[0xec] & 2){ wr16(w + 0x1f69, rd16(w + 0xeb) & 0x1ff); memcpy(w + 0x1f6b, w + 0xed, 2); }
    memcpy(w + 0x1f64, w + 0xeb, 2);
    map = rd16(w + 0xeb) & 0x1ff;
    if(map >= 0x1fe){                                                      /* de volta ao mapa anterior */
        if(map == 0x1ff) mg_c0_return_step(w, rom);
        else w[0x1f68] = w[0x1fd2];
        wr16(w + 0x1f64, (rd16(w + 0xeb) & 0xfe00) | rd16(w + 0x1f69));
        map = rd16(w + 0x1f64) & 0x1ff;
        memmove(w + (map < 3 ? 0x1f60 : 0x1fc0), w + 0x1f6b, 2);
    } else memcpy(w + (map < 3 ? 0x1f60 : 0x1fc0), w + 0xed, 2);
    if(map < 3) put24(w + 0x11fd, script(w) + 6);
    else { w[0x743] = w[0xec] >> 4 & 3; w[0x745] = w[0xec] & 8; }
    return pause(w, 6);
}
/* Troca um pedaco do mapa; os blocos vem no proprio roteiro. */
static unsigned map_patch(uint8_t *w, const uint8_t *rom, unsigned hidden){
    unsigned layer = w[0xec] >> 6;
    uint8_t *redraw = w + 0x55a + (layer < 2 ? layer : 2);
    uint32_t from = script(w) + 3;
    if(hidden) *redraw = 4;
    if(*redraw != 4) *redraw = 5;
    w[0x8f] = w[0xeb];
    w[0x90] = w[0xec] & 0x3f;
    put24(w + 0x8c, from);
    script_set(w, from + w[0xed] * (unsigned)w[0xee] + 2);
    wr16(w + 0x2a, layer == 0 ? 0 : layer == 1 ? 0x4000 : 0x8000);
    mg_c0_map_patch(w, rom);
    return 0;
}
/* Pontos de vida ou de magia: +2^n, -2^n ou cheio ($7F). */
static unsigned points_change(uint8_t *w, const uint8_t *rom, unsigned magic){
    unsigned y = mg_c0_event_sheet(w), at = (magic ? 0x160du : 0x1609u) + y, max, x, v;
    if(y >= SHEETS) return next(w, 3);
    max = magic ? mg_c0_mp_max(w, (uint16_t)y) : mg_c0_hp_max(w, (uint16_t)y);
    x = (w[0xec] & 0x7fu) * 2;
    if(magic && w[0x1610 + y] >= 0xc0) x |= max & 0xff00;                  /* o original deixa sobra na parte alta de A */
    if((w[0xec] & 0x7f) == 0x7f) memmove(w + at, w + 0x1e, 2);
    else if(!(w[0xec] & 0x80)){
        v = (rd16(w + at) + rd16(rom + (magic ? 0xaf95 : 0xaed8) + x)) & 0xffff;
        wr16(w + at, v < rd16(w + 0x1e) ? v : rd16(w + 0x1e));
    } else if(magic || rd16(w + at)){
        v = (rd16(w + at) - rd16(rom + (magic ? 0xaf95 : 0xaed8) + x)) & 0xffff;
        if(v & 0x8000) v = magic ? 0 : 1;
        if(!v && !magic) v = 1;
        wr16(w + at, v);
    }
    return next(w, 3);
}
static unsigned status_change(uint8_t *w, unsigned kind){
    unsigned y = mg_c0_event_sheet(w), v = rd16(w + 0x1614 + y), a = rd16(w + 0xec);
    if(y < SHEETS) wr16(w + 0x1614 + y, kind == 0 ? v & a : kind == 1 ? v | a : v ^ a);
    return next(w, 4);
}
/* Tira todo o equipamento de $EB e devolve ao inventario. */
static void undress(uint8_t *w){
    unsigned x = w[0xeb] * 37u, i, n;
    w[0x161e + x] = 0xff;
    for(i = 0; i < 6; i++){
        uint8_t item = w[0x161f + x + i];
        if(item == 0xff) continue;
        w[0x1a] = item;
        w[0x161f + x + i] = 0xff;
        for(n = 0; n < 256 && w[0x1869 + n] != item; n++){}
        if(n < 256){ if(w[0x1969 + n] != 99) w[0x1969 + n]++; continue; }
        for(n = 0; n < 256 && w[0x1869 + n] != 0xff; n++){}
        if(n < 256){ w[0x1869 + n] = item; w[0x1969 + n] = 1; }
    }
}
/* Entra um personagem novo: numeros da tabela, nivel medio do grupo. */
static unsigned character_new(uint8_t *w, const uint8_t *rom){
    unsigned y = mg_c0_event_sheet(w), o;
    const uint8_t *base = rom + 0x2d7ca0 + w[0xec] * 0x16u;
    uint8_t *s = w + 0x1600 + y, level;
    memcpy(s + 0x16, base + 2, 8);
    s[0x1e] = 0xff;
    memcpy(s + 0x1f, base + 15, 6);
    s[0x0b] = base[0];
    s[0x0f] = base[1];
    s[0x0c] = s[0x10] = 0;
    s[0] = w[0xec];
    s[8] = mg_c0_level_mean(w);
    level = (uint8_t)(s[8] + rom[0xa228 + ((base[21] & 12) >> 2)]);
    if(!level || level & 0x80) level = 1;
    s[8] = level < 99 ? level : 99;
    mg_c0_hp_from_level(w, rom, (uint16_t)y);
    memcpy(s + 9, s + 0x0b, 2);
    mg_c0_mp_from_level(w, rom, (uint16_t)y);
    memcpy(s + 0x0d, s + 0x0f, 2);
    mg_c0_exp_from_level(w, rom, (uint16_t)y);
    o = mg_c0_event_object(w);
    w[0x87c + o] = (uint8_t)((w[0x87c + o] & 0xf0) | 1);
    w[0x868 + o] |= 1;
    w[0x867 + o] = 0;
    mg_c0_skills_natural(w, rom, (uint16_t)y);
    return next(w, 3);
}
static unsigned level_mean_set(uint8_t *w, const uint8_t *rom){
    uint8_t mean = mg_c0_level_mean(w);
    unsigned y = mg_c0_event_sheet(w);
    uint8_t *s = w + 0x1600 + y;
    wr16(w + 0x20, (uint8_t)(s[8] - 1));
    if(mean >= s[8]){
        s[8] = mean;
        wr16(w + 0x22, (uint8_t)(mean - 1));
        mg_c0_hp_grow(w, rom, (uint16_t)y);
        mg_c0_mp_grow(w, rom, (uint16_t)y);
        memcpy(s + 9, s + 0x0b, 2);
        memcpy(s + 0x0d, s + 0x0f, 2);
        mg_c0_skills_natural(w, rom, (uint16_t)y);
    }
    mg_c0_exp_from_level(w, rom, (uint16_t)y);
    return next(w, 2);
}
/* Junta $EB ao grupo $EC. */
static unsigned party_join(uint8_t *w, const uint8_t *rom){
    unsigned y;
    uint8_t who;
    mg_c0_party_order_restore(w);
    who = mg_c0_party_slot(w, w[0xec]) | w[0xec];
    y = mg_c0_event_object(w);
    who |= w[0x867 + y] & 0xe0;
    w[0x1a] = w[0x867 + y] = who;
    w[0x87d + y] = 0;
    mg_c0_party_line_cut(w, (uint16_t)y);
    w[0x1850 + w[0xeb]] = w[0x1a];
    mg_c0_party_equip(w, rom);
    return next(w, 3);
}
/* Quem anda na frente, um a um. */
static unsigned line_set(uint8_t *w){
    unsigned i;
    for(i = 1; i < 4; i++) wr16(w + 0x7fb + 2 * i, NOBODY);
    for(i = 0; i < 4; i++){
        if(i){ if(w[0xeb + i] & 0x80) break; w[0xeb] = w[0xeb + i]; }
        wr16(w + 0x7fb + 2 * i, mg_c0_event_object(w));
    }
    w[0x798] = 1;
    return next(w, 5);
}
static unsigned object_create(uint8_t *w){
    unsigned y = mg_c0_event_object(w);
    if(!(w[0x867 + y] & 0x40)){
        w[0x867 + y] = (w[0x867 + y] & 0x3f) | 0x40;
        mg_c0_sprite_take(w, (uint16_t)y);
        if(w[0xeb] < 16) w[0x1850 + w[0xeb]] |= 0x40;
    }
    return next(w, 2);
}
static unsigned object_delete(uint8_t *w){
    unsigned y = mg_c0_event_object(w);
    if(w[0x867 + y] & 0x40){
        w[0x867 + y] &= 0x3f;
        w[0x87d + y] = 0;
        mg_c0_sprite_free(w, (uint16_t)y);
        mg_c0_party_line_cut(w, (uint16_t)y);
        w[0x2000 + rd16(w + 0x87a + y)] = 0xff;
        if(w[0xeb] < 16) w[0x1850 + w[0xeb]] &= 0x3f;
    }
    return next(w, 2);
}
static unsigned object_show(uint8_t *w){
    unsigned y = mg_c0_event_object(w), k;
    if((w[0x867 + y] & 0xc0) == 0x40){
        w[0x867 + y] |= 0x80;
        for(k = 0x880; k < 0x882; k++) w[k + y] = (uint8_t)((w[k + y] & 0xcf) | 0x20);
        if(w[0xeb] < 16) w[0x1850 + w[0xeb]] |= 0x80;
    }
    return next(w, 2);
}
static unsigned object_hide(uint8_t *w){
    unsigned y = mg_c0_event_object(w);
    w[0x867 + y] &= 0x7f;
    w[0x87d + y] = 0;
    w[0x2000 + rd16(w + 0x87a + y)] = 0xff;
    w[0x87c + y] &= 0xf0;
    if(w[0xeb] < 16) w[0x1850 + w[0xeb]] &= 0x7f;
    return next(w, 2);
}
/* O grupo inteiro vai para a casa ($EB, $EC) e a camera junto. */
static unsigned party_place(uint8_t *w){
    unsigned y;
    wr16(w + 0x26, w[0xeb] * 16u);
    wr16(w + 0x28, w[0xec] * 16u);
    w[0x1b] = 0;
    for(y = 0; y < PEOPLE; y += OBJECT){
        if((w[0x867 + y] & 0x40) && (w[0x867 + y] & 7) == w[0x1a6d]){
            uint8_t *cell = w + 0x2000 + rd16(w + 0x87a + y);
            if(*cell == w[0x1b]) *cell = 0xff;
            memcpy(w + 0x86a + y, w + 0x26, 2);
            memcpy(w + 0x86d + y, w + 0x28, 2);
            w[0x869 + y] = w[0x86c + y] = 0;
            w[0x87a + y] = w[0xeb];
            w[0x87b + y] = w[0xec];
        }
        w[0x1b] = (uint8_t)(w[0x1b] + 2);
    }
    w[0x58] = 1;
    w[0x1fc0] = w[0x1f66] = w[0xeb];
    w[0x1fc1] = w[0x1f67] = w[0xec];
    w[0x84] = 1;
    return pause(w, 3);
}
/* Media das tres cores: a paleta de $EC a $ED fica de uma cor so. */
static unsigned palette_mono(uint8_t *w, const uint8_t *rom){
    unsigned x = w[0xec] * 2u, n = (uint8_t)(w[0xed] + 1 - w[0xec]), mask = rd16(rom + 0xaabb + ((w[0xeb] * 2u) & 0xff));
    wr16(w + 0x20, mask);
    do {
        unsigned c = rd16(w + 0x7200 + x), light = ((c & 31) + (c >> 5 & 31) + (c >> 10 & 31)) / 3;
        wr16(w + 0x1e, light | light << 10);
        wr16(w + 0x7400 + x, (light | light << 5 | light << 10) & mask);
        x += 2;
    } while((n = (n - 1) & 0xffff) != 0);
    return next(w, 4);
}
static unsigned money_take(uint8_t *w){
    uint32_t v = get24(w + 0x1860) - rd16(w + 0xeb);
    put24(w + 0x2a, v);
    w[0x1eb7] &= 0xbf;
    if(w[0x2c] >= 0xa0) w[0x1eb7] |= 0x40;                                 /* nao tem o bastante */
    else put24(w + 0x1860, v);
    return next(w, 3);
}
static unsigned money_give(uint8_t *w){
    put24(w + 0x1860, get24(w + 0x1860) + rd16(w + 0xeb));
    if(w[0x1862] >= 0x98 && rd16(w + 0x1860) >= 0x967f) put24(w + 0x1860, 9999999);
    return next(w, 3);
}
static unsigned item_take(uint8_t *w){
    unsigned x;
    for(x = 0; x < 256; x++) if(w[0x1869 + x] == w[0xeb]){ if(!--w[0x1969 + x]) w[0x1869 + x] = 0xff; break; }
    return next(w, 2);
}
/* Desvios por marcas da historia: `all` = todas, senao qualquer uma. Bit 15 = quer a marca acesa. */
static unsigned branch(uint8_t *w, const uint8_t *rom, unsigned count, unsigned all){
    uint32_t at = script(w);
    unsigned y, end = count * 2 + 1, jump = all;
    wr16(w + 0x20, end);
    for(y = 1; y != end; y += 2){
        unsigned v = mg_c0_peek(w, rom, at + y) | (unsigned)mg_c0_peek(w, rom, at + y + 1) << 8, ok;
        wr16(w + 0x1e, y);
        ok = (mg_c0_flag(w, v & 0x7fff) != 0) == (v >> 15);
        if(ok != all){ jump = ok; break; }
    }
    if(y == end) wr16(w + 0x1e, end);
    if(!jump) return next(w, end + 3);
    w[0x2a] = mg_c0_peek(w, rom, at + end);
    w[0x2b] = mg_c0_peek(w, rom, at + end + 1);
    script_set(w, rd16(w + 0x2a) | (uint32_t)(uint8_t)(mg_c0_peek(w, rom, at + end + 2) + 0xca) << 16);
    return 1;
}
/* Cada linha: marca (4 bits) e destino; chama o primeiro que servir. */
static unsigned switch_call(uint8_t *w, const uint8_t *rom){
    uint32_t at = script(w);
    unsigned y = 2, end = (uint8_t)(w[0xeb] * 3 + 2);
    wr16(w + 0x1e, end);
    do {
        w[0x2a] = mg_c0_peek(w, rom, at + y++);
        w[0x2b] = mg_c0_peek(w, rom, at + y++);
        w[0x2c] = mg_c0_peek(w, rom, at + y++);
        if(mg_c0_flag(w, (uint16_t)(0x1a0 + (w[0x2c] >> 4)))){
            uint8_t to[3];
            to[0] = w[0x2a]; to[1] = w[0x2b]; to[2] = w[0x2c] & 3;
            return call(w, at + end, target(to), 1);
        }
    } while(y != end);
    return next(w, end);
}
static unsigned variable(uint8_t *w, unsigned kind){
    unsigned at = 0x1fc2 + (uint8_t)(w[0xeb] * 2), v = rd16(w + at), a = rd16(w + 0xec);
    if(kind == 0) wr16(w + at, a);
    if(kind == 1) wr16(w + at, v + a > 0xffff ? 0xffff : v + a);
    if(kind == 2) wr16(w + at, v < a ? 0 : v - a);
    if(kind == 3) wr16(w + 0x1eb4, v < a ? 4 : v == a ? 1 : 2);
    return next(w, 4);
}
/* A menor posicao do grupo atual: quem vai na frente. */
static unsigned who_leads(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0x1a] = 0x20;
    for(i = 0; i < 16; i++){
        uint8_t who = w[0x1850 + i];
        if((who & 7) == w[0x1a6d] && (who & 0x18) < w[0x1a]){ w[0x1a] = who & 0x18; wr16(w + 0x1e, i); }
    }
    memcpy(w + 0x1eb4, rom + 0xb4f3 + ((rd16(w + 0x1e) * 2) & 0xffff), 2);
    return next(w, 1);
}
/* Outro programa toma a tela e depois o mapa volta. */
static void leave_field(uint8_t *w, uint32_t entry){
    mg_c0_page_keep(w);
    mg_c0_screen_off();
    mg_c0_module(w, entry);
    mg_c0_page_restore(w);
    mg_c0_screen_off();
    mg_c0_vectors(w);
}
static unsigned title_result(uint8_t *w){
    w[0x1a] = w[0x200] & 0x80;
    w[0x1edf] = (uint8_t)((w[0x1edf] & 0x7f) | w[0x1a]);
    mg_c0_screen_on();
    return next(w, 1);
}
static unsigned menu_command(uint8_t *w, const uint8_t *rom, uint8_t kind, uint8_t how, unsigned bytes){
    w[0x200] = kind;
    mg_c0_menu(w, rom);
    w[0x84] = 1;
    if(how) w[0x11fa] = how;
    return pause(w, bytes);
}
static unsigned party_choose(uint8_t *w, const uint8_t *rom){
    memmove(w + 0x7fb, w + 0x803, 2);
    wr16(w + 0x7fd, NOBODY);
    wr16(w + 0x7ff, NOBODY);
    wr16(w + 0x801, NOBODY);
    w[0x201] = w[0xeb];
    memcpy(w + 0x202, w + 0xec, 2);
    w[0x200] = 4;
    mg_c0_menu(w, rom);
    mg_c0_object_order(w);
    mg_c0_party_leader(w);
    w[0x84] = 1;
    w[0x11fa] = 0xc0;
    return pause(w, 4);
}
static unsigned game_load(uint8_t *w, const uint8_t *rom){
    uint8_t seed;
    w[0x200] = 2;
    mg_c0_menu(w, rom);
    seed = mg_hw_sram()[0x1ff1] = (uint8_t)(mg_hw_sram()[0x1ff1] + 13);
    w[0x1f6d] = seed;
    memset(w + 0x1fa1, seed, 5);
    w[0x1a] = w[0x205] & 0x80;
    w[0x1edf] = (uint8_t)((w[0x1edf] & 0x7f) | w[0x1a]);
    w[0x58] = 0;
    mg_c0_party_equip(w, rom);
    mg_c0_screen_on();
    return next(w, 1);
}
static void song(uint8_t *w, uint8_t what, uint8_t volume){
    w[0x1f80] = what & 0x7f;
    mg_c0_sound(w, what & 0x80 ? 0x14 : 0x10, what & 0x7f, volume);
}
static unsigned step_back(uint8_t *w){                                     /* fim de uma volta ou de uma chamada */
    unsigned x = rd16(w + 0xe8), lead;
    if(--w[0x5c4 + x]) return again(w);
    pop(w);
    x = rd16(w + 0xe8);
    script_set(w, get24(w + 0x594 + x));
    if(!x){ lead = rd16(w + 0x803); w[0x87c + lead] = w[0x87d + lead]; }   /* acabou a cena: o jogador volta a andar */
    return 1;
}

/* Executa um comando; os seis bytes dele estao em $EA-$EF. Devolve 1 quando a
 * cena segue neste mesmo quadro. */
unsigned mg_c0_event_command(uint8_t *w, const uint8_t *rom){
    static const uint8_t waits[5] = {15, 30, 45, 60, 120};
    uint8_t op = w[0xea];
    unsigned y, x, i;
    if(op < 0x31) return object_script(w, op * OBJECT);
    if(op < 0x35) return object_script_line(w);
    if(op >= 0xc0 && op < 0xc8) return branch(w, rom, op - 0xbfu, 0);
    if(op >= 0xc8 && op < 0xd0) return branch(w, rom, op - 0xc7u, 1);
    if(op >= 0xd0 && op < 0xde){
        static const uint8_t sets[7] = {0x80, 0xa0, 0xc0, 0xe0, 0x00, 0x20, 0x40};
        i = (op - 0xd0u) >> 1;
        return flag_command(w, (i < 4 ? 0x1e00u : 0x1f00u) + sets[i], !(op & 1));
    }
    switch(op){
    /* objetos */
    case 0x35:                                                             /* espera o objeto terminar */
        w[0xe2] = w[0xeb] < 0x31 ? w[0xeb] : (uint8_t)(rd16(w + 0x803 + (uint8_t)((w[0xeb] - 0x31) * 2)) / OBJECT);
        w[0xe1] = 0x80;
        return next(w, 2);
    case 0x36: y = mg_c0_event_object(w); w[0x87c + y] &= 0xef; return next(w, 2);
    case 0x78: y = mg_c0_event_object(w); w[0x87c + y] |= 0x10; return next(w, 2);
    case 0x7c: y = mg_c0_event_object(w); w[0x87c + y] |= 0x40; return next(w, 2);
    case 0x7d: y = mg_c0_event_object(w); w[0x87c + y] &= 0xbf; return next(w, 2);
    case 0x37:                                                             /* aparencia */
        y = mg_c0_event_object(w);
        w[0x879 + y] = w[0xec];
        y = mg_c0_event_sheet(w);
        if(y < SHEETS) w[0x1601 + y] = w[0xec];
        return next(w, 3);
    case 0x43:                                                             /* paleta */
        y = mg_c0_event_object(w);
        w[0x1a] = (uint8_t)(w[0xec] * 2);
        w[0x880 + y] = (uint8_t)((w[0x880 + y] & 0xf1) | w[0x1a]);
        w[0x881 + y] = (uint8_t)((w[0x881 + y] & 0xf1) | w[0x1a]);
        return next(w, 3);
    case 0x44:                                                             /* veiculo */
        y = mg_c0_event_object(w);
        w[0x1a] = w[0xec] & 0xe0;
        w[0x868 + y] = (uint8_t)((w[0x868 + y] & 0x1f) | w[0x1a]);
        return next(w, 3);
    case 0x7a: y = mg_c0_event_object(w); memcpy(w + 0x889 + y, w + 0xec, 3); return next(w, 5);
    case 0x3d: return object_create(w);
    case 0x3e: return object_delete(w);
    case 0x41: return object_show(w);
    case 0x42: return object_hide(w);
    case 0x45: w[0x798] = 1; return next(w, 1);
    /* camera e controle do jogador */
    case 0x38: w[0x559] = 1; return next(w, 1);
    case 0x39: w[0x559] = 0; return next(w, 1);
    case 0x3a: y = rd16(w + 0x803); w[0x87c + y] = w[0x87d + y] = 2; return next(w, 1);
    case 0x3b: w[0x87c + rd16(w + 0x803)] = 1; return next(w, 1);
    /* grupo */
    case 0x3c: return line_set(w);
    case 0x3f: return party_join(w, rom);
    case 0x40: return character_new(w, rom);
    case 0x46: w[0x1a6d] = w[0xeb]; for(i = 0; i < 4; i++) wr16(w + 0x7fb + 2 * i, NOBODY); return next(w, 2);
    case 0x47: mg_c0_party_leader(w); mg_c0_party_order_keep(w); return next(w, 1);
    case 0x77: return level_mean_set(w, rom);
    case 0x79:                                                             /* grupo inteiro em outro mapa */
        for(y = 0; y < PEOPLE; y += OBJECT) if((w[0x867 + y] & 0x40) && (w[0x867 + y] & 7) == w[0xeb]) memcpy(w + 0x88d + y, w + 0xec, 2);
        return next(w, 4);
    case 0x7b: if(w[0x55d] != w[0x1a6d]){ w[0x1a6d] = (uint8_t)(w[0x55d] - 1); mg_c0_party_next(w); } return next(w, 1);
    case 0x82: w[0x55d] = 1; return next(w, 1);
    case 0x7e: return party_place(w);
    case 0x7f: y = mg_c0_event_sheet(w); memcpy(w + 0x1602 + y, rom + 0x478c0 + w[0xec] * 6u, 6); return next(w, 3);
    case 0x8d: undress(w); mg_c0_party_equip(w, rom); return next(w, 2);
    /* conversas */
    case 0x48: dialog(w, rom); return next(w, 3);
    case 0x49: return w[0xba] ? 0 : next(w, 1);
    case 0x4a: return w[0xd3] == 1 ? next(w, 1) : 0;
    case 0x4b: dialog(w, rom); put24(w + 0xeb, 1); return call(w, script(w) + 3, 0xca0001, 1);
    /* batalhas */
    case 0x4c: mg_c0_event_battle(w, rom); memmove(w + 0x1f66, w + 0x557, 2); memmove(w + 0x1fc0, w + 0x557, 2); w[0x11fa] = 0xc0; return pause(w, 3);
    case 0x4d: mg_c0_event_battle(w, rom); memmove(w + 0x1f66, w + 0x541, 2); memmove(w + 0x1fc0, w + 0xaf, 2); w[0x11fa] = 0xe0; return pause(w, 3);
    case 0x8e:
        w[0xeb] = w[0x789];
        w[0xec] = 0x3f;
        mg_c0_event_battle(w, rom);
        memmove(w + 0x1f66, w + 0x541, 2);
        memmove(w + 0x1fc0, w + 0xaf, 2);
        w[0x11fa] = 0xc0;
        return pause(w, 1);
    case 0x4e: w[0x56]++; w[0x78a] = 0; return pause(w, 1);
    case 0x4f: w[0x11f1] = 1; return pause(w, 1);
    case 0xaf:                                                             /* coliseu */
        x = w[0x201] ? 0x23e : 0x23f;
        w[0x1ed7] = (uint8_t)((w[0x1ed7] & 0xf7) | (w[0x201] ? 8 : 0));
        wr16(w + 0x11e0, x);
        wr16(w + 0x11e2, 0x1c);
        w[0x11fa] = w[0x78a] = 0xc0;
        w[0x11e4] = (w[0x1ed7] & 0x10) >> 1;
        w[0x56] = 1;
        return pause(w, 1);
    /* cores */
    case 0x50: w[0xdf] = 8; w[0xe0] = 0xf0; return tint_command(w, rom, 0, 2);
    case 0x51: w[0xdf] = (uint8_t)(w[0xec] * 2); w[0xe0] = (uint8_t)((w[0xed] + 1) * 2); return tint_command(w, rom, 0, 4);
    case 0x52: w[0xdf] = w[0xe0] = 0; return tint_command(w, rom, 1, 2);
    case 0x53: w[0xdf] = (uint8_t)(w[0xec] * 2); w[0xe0] = (uint8_t)((w[0xed] + 1) * 2); return tint_command(w, rom, 1, 4);
    case 0x54: w[0x4d] = w[0x4b] = 0; w[0x4e] = w[0x4f]; w[0x52] = w[0x53]; return next(w, 1);
    case 0x55:                                                             /* clarao */
        if(!w[0x4d]){ w[0x4f] = w[0x4e]; w[0x53] = w[0x52]; w[0x52] = 0; }
        w[0x4e] = 7;
        w[0x54] = w[0xeb] & 0xe0;
        w[0x4d] = 0xf8;
        w[0x4b] = 8;
        return next(w, 2);
    case 0x56: if(!w[0x4d]) mg_c0_flash_add(w, rom, w[0xeb]); else w[0x4b] &= 0x7f; return next(w, 2);
    case 0x57: if(!w[0x4d]) mg_c0_flash_sub(w, rom, w[0xeb]); else w[0x4b] &= 0x7f; return next(w, 2);
    case 0x58: w[0x74a] = w[0xeb]; return next(w, 2);
    case 0x59: w[0x4a] = w[0xeb]; w[0x4c] = 0x10; return next(w, 2);
    case 0x5a: w[0x4a] = w[0xeb] | 0x80; w[0x4c] = 0xf0; return next(w, 2);
    case 0x5b: w[0x4a] = 0; return next(w, 1);
    case 0x5c: w[0xe1] |= 0x40; return next(w, 1);
    case 0x96: w[0x4a] = w[0x4c] = 0x10; return next(w, 1);
    case 0x97: mg_c0_fade_out(w); return next(w, 1);
    case 0x60:                                                             /* paleta da ROM */
        for(i = 0; i < 0x20; i++) w[0x7200 + w[0xeb] * 32u + i] = w[0x7400 + w[0xeb] * 32u + i] = rom[0x268000 + w[0xec] * 32u + i];
        wr16(w + 0x1e, 0);
        return next(w, 3);
    case 0x61: return palette_mono(w, rom);
    case 0x62: w[0x11f0] = w[0xeb]; wr16(w + 0x796, 0x1e00); return next(w, 2);
    case 0x63: w[0x77b] = (w[0xeb] & 0x1f) | 0x80; return next(w, 2);
    /* camadas do mapa */
    case 0x5d: return layer_speed(w, 0x547, 0);
    case 0x5e: return layer_speed(w, 0x54b, 0);
    case 0x5f: return layer_speed(w, 0x54f, 0);
    case 0x70: return layer_speed(w, 0x547, 1);
    case 0x71: return layer_speed(w, 0x54b, 1);
    case 0x72: return layer_speed(w, 0x54f, 1);
    case 0x64: x = w[0xeb] * 13u; w[0x1069 + x] = (uint8_t)((w[0xec] & 3) * 2); w[0x106a + x] = 0; return next(w, 3);
    case 0x65:
        x = (w[0xec] & 0x7fu) * 16;
        if(w[0xec] & 0x80) x = 0u - x;
        wr16(w + 0x1e, x);
        wr16(w + 0x106b + w[0xeb] * 13u, x);
        return next(w, 3);
    case 0x6a: mg_c0_party_places_keep(w); mg_c0_fade_out(w); w[0xe1] |= 0x40; return map_change(w, rom);
    case 0x6b: mg_c0_party_places_keep(w); w[0x4a] = 0; return map_change(w, rom);
    case 0x6c: memcpy(w + 0x1f69, w + 0xeb, 4); w[0x1fd2] = w[0xef]; return next(w, 6);
    case 0x73: return map_patch(w, rom, 1);
    case 0x74: return map_patch(w, rom, 0);
    case 0x75: for(i = 0x55a; i < 0x55d; i++) if(w[i] == 5) w[i] = 4; return pause(w, 1);
    /* itens, dinheiro, magias, fichas */
    case 0x80: w[0x1a] = w[0xeb]; mg_c0_item_add(w); return next(w, 2);
    case 0x81: return item_take(w);
    case 0x84: return money_give(w);
    case 0x85: return money_take(w);
    case 0x86: w[0xeb] = (uint8_t)(w[0xeb] - 0x36); w[0x1a69 + (w[0xeb] >> 3)] |= (uint8_t)(1u << (w[0xeb] & 7)); return next(w, 2);
    case 0x87:
        w[0xeb] = (uint8_t)(w[0xeb] - 0x36);
        w[0x1a69 + (w[0xeb] >> 3)] &= (uint8_t)~(1u << (w[0xeb] & 7));
        for(i = 0; i < SHEETS; i += 37) if(w[0x161e + i] == w[0xeb]) w[0x161e + i] = 0xff;
        return next(w, 2);
    case 0x88: return status_change(w, 0);
    case 0x89: return status_change(w, 1);
    case 0x8a: return status_change(w, 2);
    case 0x8b: return points_change(w, rom, 0);
    case 0x8c: return points_change(w, rom, 1);
    case 0x8f: w[0x1cf7] = 0xff; return next(w, 1);
    case 0x90: w[0x1d28] |= 0x80; return next(w, 1);
    /* menus */
    case 0x98: wr16(w + 0x201, 0x1600u + mg_c0_event_sheet(w)); return menu_command(w, rom, 1, 0xe0, 2);
    case 0x99: return party_choose(w, rom);
    case 0x9b: w[0x201] = w[0xeb]; w[0x202] = w[0x879 + rd16(w + 0x803)]; return menu_command(w, rom, 3, 0, 2);
    case 0x9c: w[0x201] = w[0xeb]; mg_c0_menu_gear(w, rom); mg_c0_party_equip(w, rom); return next(w, 2);
    case 0x9d: return menu_command(w, rom, 8, 0xe0, 1);
    case 0x9a:
        w[0x200] = 7;
        mg_c0_menu(w, rom);
        w[0x1a] = w[0x205] == 0xff ? 0 : 0x40;
        w[0x1ebd] = (uint8_t)((w[0x1ebd] & 0xbf) | w[0x1a]);
        w[0x11fa] = 0xc0;
        w[0x84] = 1;
        return pause(w, 1);
    case 0xab: return game_load(w, rom);
    case 0xac: mg_c0_party_load(w); return next(w, 1);
    /* relogios */
    case 0xa0:
        w[0x1a] = w[0xef] & 12;
        y = (w[0x1a] >> 1) + w[0x1a];
        memcpy(w + 0x1189 + y, w + 0xeb, 4);
        w[0x1188 + y] = w[0xef];
        w[0x118d + y] = w[0xef] & 3;
        return next(w, 6);
    case 0xa1: w[0x1a] = (uint8_t)(w[0xeb] * 2); memset(w + 0x1188 + (uint8_t)(w[0xeb] * 6), 0, 6); return next(w, 2);
    case 0xa2: mg_c0_timers_clear(w); return next(w, 1);
    /* esperas, repeticoes e desvios */
    case 0xb4: wr16(w + 0xe3, w[0xeb]); return next(w, 2);
    case 0xb5: wr16(w + 0xe3, w[0xeb] * 15u); return next(w, 2);
    case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: wr16(w + 0xe3, waits[op - 0x91]); return next(w, 1);
    case 0xb0:
        x = rd16(w + 0xe8);
        next(w, 2);
        put24(w + 0x5f4 + x, script(w));
        wr16(w + 0xe8, x + 3);
        w[0x5c7 + x] = w[0xeb];
        return 1;
    case 0xb1: if(--w[0x5c4 + rd16(w + 0xe8)]) return again(w); pop(w); return next(w, 1);
    case 0xbc: if(!mg_c0_flag(w, (uint16_t)rd16(w + 0xeb))) return again(w); pop(w); return next(w, 3);
    case 0xb2: return call(w, script(w) + 4, target(w + 0xeb), 1);
    case 0xb3: return call(w, script(w) + 5, target(w + 0xec), w[0xeb]);
    case 0xfe: return step_back(w);
    case 0xb6:                                                             /* resposta da conversa */
        y = w[0x56e] * 3u + 1;
        {
            uint8_t to[3];
            for(i = 0; i < 3; i++) to[i] = mg_c0_peek(w, rom, script(w) + (uint8_t)y + i);
            memcpy(w + 0x1e, to, 2);
            script_set(w, target(to));
        }
        w[0x56e] = 0;
        return 1;
    case 0xb7: if(mg_c0_bit(w, 0x1dc9, w[0xeb])) return next(w, 5); script_set(w, target(w + 0xec)); return 1;
    case 0xbd: if(mg_c0_rand(w, rom) < 0x80) return next(w, 4); script_set(w, target(w + 0xeb)); return 1;
    case 0xbe: return switch_call(w, rom);
    /* marcas e contas */
    case 0xb8: return flag_command(w, 0x1dc9, 1);
    case 0xb9: return flag_command(w, 0x1dc9, 0);
    case 0xde: who_marks(w, 7, (uint8_t)(w[0x1a6d] + 1)); return next(w, 1);
    case 0xe3: who_marks(w, 7, 0); return next(w, 1);
    case 0xdf: who_marks(w, 0x40, 0); return next(w, 1);
    case 0xe0: memcpy(w + 0x1eb4, w + 0x1edc, 2); return next(w, 1);
    case 0xe1: memcpy(w + 0x1eb4, w + 0x1ede, 2); return next(w, 1);
    case 0xe2: return who_leads(w, rom);
    case 0xe4: w[0x1eb5] = 0; w[0x1eb4] = w[0x1a6d] < 8 ? (uint8_t)(1u << w[0x1a6d]) : 0; return next(w, 1);
    case 0xe7: w[0x795] = w[0xeb]; return next(w, 2);
    case 0xe8: case 0xe9: case 0xea: case 0xeb: return variable(w, op - 0xe8u);
    /* musica e sons */
    case 0xf0: song(w, w[0xeb], 0xff); return next(w, 2);
    case 0xef: song(w, w[0xeb], w[0xec]); return next(w, 3);
    case 0xf1: song(w, w[0xeb], 0x20); mg_c0_sound(w, 0x81, w[0xec], 0xff); return next(w, 3);
    case 0xf2: mg_c0_sound(w, 0x81, w[0xeb], 0); return next(w, 2);
    case 0xf3: w[0x1f80] = w[0x1309]; mg_c0_sound(w, 0x10, w[0x1309], 0); mg_c0_sound(w, 0x81, w[0xeb], 0xff); return next(w, 2);
    case 0xf4: mg_c0_sound_effect(w, w[0xeb]); return next(w, 2);
    case 0xf5: mg_c0_sound(w, 0x18, w[0xeb], 0x80); mg_c0_sound(w, 0x83, w[0xec], w[0xed]); return next(w, 4);
    case 0xf6: mg_c0_sound(w, w[0xeb], w[0xec], w[0xed]); return next(w, 4);
    case 0xf7: w[0x1300] = 0x89; mg_hw_out(MG_HW_SOUND, 0x89); return next(w, 1);
    case 0xf8: return mg_hw_sound_port(2) ? 0 : next(w, 1);
    case 0xf9: return mg_hw_sound_port(1) == w[0xeb] ? next(w, 2) : 0;
    case 0xfa: return mg_hw_sound_port(3) ? 0 : next(w, 1);
    case 0xfb: case 0xfd: return pause(w, 1);
    /* efeitos e outros programas */
    case 0xa6: w[0x781] = 0; mg_c0_lines_reset(w); return next(w, 1);
    case 0xa7: w[0x781] = 1; wr16(w + 0x77f, w[0xeb] * OBJECT); return next(w, 2);
    case 0xa8: leave_field(w, 0xc26806); return next(w, 1);
    case 0xad: leave_field(w, 0xc26809); return next(w, 1);
    case 0xa9: leave_field(w, 0xc26803); return title_result(w);
    case 0xaa: leave_field(w, 0xc26800); return title_result(w);
    case 0xae: leave_field(w, 0xee0012); mg_c0_screen_on(); return next(w, 1);
    case 0xbf: leave_field(w, 0xee0015); mg_c0_screen_on(); return next(w, 1);
    case 0xba: w[0x201] = w[0xeb]; leave_field(w, 0xc30012); mg_c0_screen_on(); return next(w, 2);
    case 0xbb: mg_c0_screen_off(); mg_c0_module(w, 0xe5f400); return 0;          /* final do jogo: nao volta */
    }
    return 0;                                                              /* comandos sem uso */
}
/* Ensina a magia $EC ao personagem $EB: sobrou no original sem numero de comando. */
unsigned mg_c0_event_magic(uint8_t *w){ w[0x1a6e + w[0xeb] * 0x36u + w[0xec]] = 0xff; return next(w, 3); }
void mg_c0_timers_clear(uint8_t *w){ unsigned i; for(i = 0; i < 4; i++) w[0x765 + 4 * i] = 0; }

/* Ainda ha o que esperar antes do proximo comando? */
static unsigned waiting(uint8_t *w, const uint8_t *rom){
    unsigned i;
    if(rd16(w + 0xe3)){ wr16(w + 0xe3, rd16(w + 0xe3) - 1); return 1; }
    if(w[0x798]) return 1;
    for(i = 0x55a; i < 0x55d; i++) if(w[i] && w[i] != 5) return 1;
    mg_c0_facing_flags(w, rom);
    if(w[0xe1] & 0x80){                                                    /* objeto em movimento */
        if(w[0x87c + w[0xe2] * OBJECT] & 15) return 1;
        w[0xe1] &= 0x7f;
        return 0;
    }
    if(w[0xe1] & 0x40){ if(!w[0x4a]) w[0xe1] &= 0xbf; return 1; }          /* tela escurecendo */
    if(w[0xe1] & 0x20){                                                    /* camera andando */
        for(i = 0; i < 2; i++) if((uint8_t)(w[0x541 + i] - w[0x557 + i] + 1) > 2) return 1;
        w[0xe1] &= 0xdf;
        memset(w + 0x547, 0, 12);
    }
    return 0;
}
/* Anda a cena ate ela pedir tempo (C0:9A6D). */
void mg_c0_event_run(uint8_t *w, const uint8_t *rom){
    unsigned i;
    do {
        if(waiting(w, rom)) return;
        for(i = 6; i--;) w[0xea + i] = mg_c0_peek(w, rom, script(w) + i);
        if(w[0xea] >= 0x35) memcpy(w + 0x2a, rom + 0x98c4 + (w[0xea] - 0x35u) * 2, 2);
    } while(mg_c0_event_command(w, rom));
}
/* Uma vez por quadro (C0:9A5A). */
void mg_c0_event_frame(uint8_t *w, const uint8_t *rom){
    w[0x47]++;
    if(!w[0x84] && (w[0x58] || !(w[0x47] & 3))) mg_c0_object_order(w);
    mg_c0_event_run(w, rom);
}
/* Para o conferidor: comando `op` com os dados ja lidos, e o que vier depois. */
void mg_c0_event_test(uint8_t *w, const uint8_t *rom, uint8_t op){
    if(op == 0xee ? mg_c0_event_magic(w) : mg_c0_event_command(w, rom)) mg_c0_event_run(w, rom);
}
