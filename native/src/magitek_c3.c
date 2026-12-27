/* Primeiro grupo de rotinas do banco C3: a base dos menus. Texto e molduras no
 * mapa de blocos, numeros, cursor, tarefas (os objetos animados da tela),
 * paletas, copia para o video e os arquivos de save. */
#include <string.h>
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void add16(uint8_t *p, unsigned v){ wr16(p, rd16(p) + v); }
#define C3(a) (0x30000u + (a))

/* Le um byte pelo endereco de 24 bits que o jogo usa nos ponteiros longos. */
static uint8_t peek(const uint8_t *w, const uint8_t *rom, uint8_t bank, unsigned at){
    at += (unsigned)bank << 16;
    if((at >> 17) == 0x3f) return w[at & 0x1ffffu];
    if(at >= 0xc00000u && at < 0xf00000u) return rom[at - 0xc00000u];
    return (at & 0xffffu) < 0x2000u ? w[at & 0xffffu] : 0;
}
static unsigned peek16(const uint8_t *w, const uint8_t *rom, uint8_t bank, unsigned at){
    return peek(w, rom, bank, at) | ((unsigned)peek(w, rom, bank, at + 1) << 8);
}

/* ---- botao solto e saida automatica ---- */
/* Fecha o menu quando o tempo de um evento com relogio acaba. */
void mg_c3_timer_exit(uint8_t *w){
    if(w[0xb4] || !(w[0x1188] & 0x20) || rd16(w + 0x1189)) return;
    w[0x27] = 0xff;
    w[0x26] = 0;
    w[0x205] = w[0xb4] = 5;
}

/* ---- texto e molduras ---- */
/* Texto apontado por $E7-$E9: posicao na tela, letras e zero no fim. */
void mg_c3_text_pointed(uint8_t *w, const uint8_t *rom){
    uint8_t bank = w[0xe9], c;
    unsigned from = rd16(w + 0xe7), to = peek16(w, rom, bank, from), i;
    wr16(w + 0xeb, to);
    from = (from + 2) & 0xffffu;
    wr16(w + 0xe7, from);
    w[0xed] = 0x7e;
    for(i = 0; (c = peek(w, rom, bank, from + (i & 0xffffu))) != 0; i++){
        w[to + ((2 * i) & 0xffffu)] = c;
        w[to + ((2 * i + 1) & 0xffffu)] = w[0x29];
    }
}
void mg_c3_text(uint8_t *w, const uint8_t *rom, uint16_t at){
    wr16(w + 0xe7, at);
    w[0xe9] = 0xc3;
    mg_c3_text_pointed(w, rom);
}
/* Varios textos: lista de `bytes` / 2 enderecos. */
void mg_c3_text_list(uint8_t *w, const uint8_t *rom, uint16_t list, uint16_t bytes){
    unsigned i;
    wr16(w + 0xf1, list);
    wr16(w + 0xef, bytes);
    w[0xf3] = 0xc3;
    for(i = 0; i < bytes; i += 2) mg_c3_text(w, rom, (uint16_t)rd16(rom + C3(list) + i));
}
/* Blocos da moldura para a paleta e o desenho de janela pedidos. */
void mg_c3_window_tiles(uint8_t *w, const uint8_t *rom, uint16_t base){
    unsigned x;
    wr16(w + 0xe7, base);
    for(x = 0; x < 0x38; x += 2) wr16(w + 0x9f19 + x, rd16(rom + C3(0x44e) + x) + base);
}
/* Uma linha da moldura: borda, miolo repetido e borda. */
static void window_row(uint8_t *w, unsigned at, unsigned left, unsigned right, unsigned mask, unsigned group){
    unsigned x, width = rd16(w + 0xef);
    wr16(w + 0xf5, mask);
    wr16(w + 0xe3, left);
    wr16(w + 0xe5, right);
    wr16(w + 0xe0, group);
    wr16(w + at, left);
    for(x = 0; x != width; x++){ at += 2; wr16(w + at, rd16(w + 0x9f19 + group + 2 * (x & mask))); }
    wr16(w + at + 2, right);
}
void mg_c3_window_rows(uint8_t *w){
    unsigned at = rd16(w + 0xeb), rows = rd16(w + 0xf1), x, y;
    window_row(w, at, rd16(w + 0x9f49), rd16(w + 0x9f4b), 1, 0x20);
    for(x = 0, y = 0x40; x != rows; x++, y += 0x40){
        const uint8_t *side = w + (x & 1 ? 0x9f45 : 0x9f41);
        window_row(w, at + y, rd16(side), rd16(side + 2), 3, 8 * (x & 3));
    }
    wr16(w + 0xf3, y);
    window_row(w, at + y, rd16(w + 0x9f4d), rd16(w + 0x9f4f), 1, 0x24);
}
/* Janela descrita em quatro bytes no banco $E9: posicao, largura e altura. */
void mg_c3_window_pointed(uint8_t *w, const uint8_t *rom, uint16_t at){
    uint8_t p[4];
    unsigned i;
    for(i = 0; i < 4; i++) p[i] = peek(w, rom, w[0xe9], at + i);
    wr16(w + 0xe7, at);
    memcpy(w + 0xeb, p, 2);
    memcpy(w + 0xe0, p + 2, 2);
    w[0xe2] = p[2];
    w[0xed] = 0x7e;
    wr16(w + 0xef, p[2]);
    wr16(w + 0xf1, p[3]);
    mg_c3_window_rows(w);
}
void mg_c3_window(uint8_t *w, const uint8_t *rom, uint16_t at){ w[0xe9] = 0xc3; mg_c3_window_pointed(w, rom, at); }
/* Casas `first` a `last` - 1 do numero pronto em $F7. */
void mg_c3_put_digits(uint8_t *w, uint16_t at, uint8_t first, uint8_t last){
    unsigned i;
    wr16(w + 0xe0, last);
    wr16(w + 0xeb, at);
    w[0xed] = 0x7e;
    for(i = first; i < last; i++, at = (uint16_t)(at + 2)){ w[at] = w[0xf7 + i]; w[at + 1] = w[0x29]; }
}
/* Troca por branco os zeros a esquerda. */
static void trim_zeros(uint8_t *w, unsigned most){
    unsigned i;
    for(i = 0; i < most && w[0xf7 + i] == 0xb4; i++) w[0xf7 + i] = 0xff;
}
/* Numero de um byte em tres algarismos, com zeros. */
void mg_c3_digits3(uint8_t *w, const uint8_t *rom, uint8_t v){
    unsigned i;
    w[0xe0] = v;
    for(i = 0; i < 3; i++){
        uint8_t unit = rom[C3(0x52b) + i];
        w[0xe3] = unit;
        w[0xe1] = (uint8_t)(w[0xe0] / unit);
        w[0xe0] = (uint8_t)(w[0xe0] % unit);
        w[0xf3] = (uint8_t)(w[0xe0] - unit + w[0xed]);
        w[0xf7 + i] = (uint8_t)(0xb4 + w[0xe1]);
    }
    w[0xe4] = 0;
}
void mg_c3_number3(uint8_t *w, const uint8_t *rom, uint8_t v){ mg_c3_digits3(w, rom, v); trim_zeros(w, 2); }
/* Numero de 16 bits em $F3, cinco algarismos. */
void mg_c3_number5(uint8_t *w, const uint8_t *rom){
    unsigned i, v = rd16(w + 0xf3);
    for(i = 0; i < 5; i++){
        unsigned unit = rd16(rom + C3(0x578) + 2 * i);
        wr16(w + 0xed, unit);
        wr16(w + 0xeb, v / unit);
        v %= unit;
        w[0xf7 + i] = (uint8_t)(0xb4 + w[0xeb]);
    }
    wr16(w + 0xf3, v);
    w[0xe0] = 0;
    trim_zeros(w, 4);
}
/* Numero de 24 bits em $F1, oito algarismos. */
void mg_c3_number8(uint8_t *w, const uint8_t *rom){
    uint32_t v = rd16(w + 0xf1) | ((uint32_t)w[0xf3] << 16);
    unsigned i;
    for(i = 0; i < 8; i++){
        uint32_t unit = rd16(rom + C3(0x5de) + 2 * i) | ((uint32_t)rd16(rom + C3(0x5ee) + 2 * i) << 16);
        wr16(w + 0xeb, v / unit);
        v %= unit;
        w[0xf7 + i] = (uint8_t)(0xb4 + w[0xeb]);
    }
    wr16(w + 0xf1, v & 0xffffu);
    wr16(w + 0xf3, v >> 16);
    w[0xe0] = 0;
    trim_zeros(w, 7);
}

/* ---- cursor ---- */
/* Grade do cursor em 5 bytes: voltas, casa inicial (coluna, linha) e tamanho. */
void mg_c3_cursor_grid_from(uint8_t *w, const uint8_t *rom, uint16_t at){
    uint8_t bank = w[0xed];
    wr16(w + 0xeb, at);
    w[0x59] = peek(w, rom, bank, at);
    wr16(w + 0x51, 0);
    wr16(w + 0x4d, peek16(w, rom, bank, at + 1u));
    wr16(w + 0x53, peek16(w, rom, bank, at + 3u));
    wr16(w + 0x4f, 0);
}
void mg_c3_cursor_grid(uint8_t *w, const uint8_t *rom, uint16_t at){ w[0xed] = 0xc3; mg_c3_cursor_grid_from(w, rom, at); }
/* Pula as primeiras casas vazias do grupo. */
void mg_c3_cursor_skip_empty(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4 && !w[0x85 + 2 * i]; i++) w[0x4e]++;
}
void mg_c3_cursor_source(uint8_t *w, uint16_t at){ wr16(w + 0xe7, at); w[0xe9] = 0xc3; }
void mg_c3_cursor_index_down(uint8_t *w){ w[0x4b] = (uint8_t)(w[0x54] * w[0x4d] + w[0x4e]); }
void mg_c3_cursor_index_across(uint8_t *w){ w[0x4b] = (uint8_t)(w[0x53] * w[0x4e] + w[0x4d]); }
void mg_c3_cursor_index_scroll(uint8_t *w){ w[0x4b] = (uint8_t)(w[0x53] * w[0x50] + w[0x4f]); }
/* Ponto da tela ($55 e $57) da casa atual. */
void mg_c3_cursor_point(uint8_t *w, const uint8_t *rom){
    uint8_t last = (uint8_t)(w[0x53] - 1), i;
    unsigned from = rd16(w + 0xe7);
    if(last >= w[0x4d]){ w[0xe0] = w[0x53]; w[0xe2] = w[0x4d]; }
    else w[0xe0] = w[0xe2] = (uint8_t)(last - w[0x51]);
    last = (uint8_t)(w[0x54] - 1);
    w[0xe1] = last >= w[0x4e] ? w[0x4e] : (uint8_t)(last - w[0x52]);
    i = (uint8_t)((w[0xe0] * w[0xe1] + w[0xe2]) << 1);
    wr16(w + 0x55, peek(w, rom, w[0xe9], from + i));
    wr16(w + 0x57, peek(w, rom, w[0xe9], from + i + 1));
}
void mg_c3_cursor_place_pointed(uint8_t *w, const uint8_t *rom){ mg_c3_cursor_index_across(w); mg_c3_cursor_point(w, rom); }
void mg_c3_cursor_place(uint8_t *w, const uint8_t *rom, uint16_t at){ mg_c3_cursor_source(w, at); mg_c3_cursor_place_pointed(w, rom); }
void mg_c3_cursor_place_down(uint8_t *w, const uint8_t *rom, uint16_t at){
    mg_c3_cursor_source(w, at);
    mg_c3_cursor_index_down(w);
    mg_c3_cursor_point(w, rom);
}
void mg_c3_cursor_place_scroll(uint8_t *w, const uint8_t *rom, uint16_t at){
    mg_c3_cursor_source(w, at);
    mg_c3_cursor_index_scroll(w);
    mg_c3_cursor_point(w, rom);
}
/* Um passo numa direcao; quem barra a volta e o bit `stop` de $59. */
static void step_back(uint8_t *w, uint8_t *at, uint8_t size, uint8_t stop){
    if(*at) --*at;
    else if(w[0x59] & stop) return;
    else *at = (uint8_t)(size - 1);
    mg_c3_sound_cursor(w);
}
static void step_ahead(uint8_t *w, uint8_t *at, uint8_t size, uint8_t stop){
    if((uint8_t)(size - 1) != *at) ++*at;
    else if(w[0x59] & stop) return;
    else *at = 0;
    mg_c3_sound_cursor(w);
}
void mg_c3_cursor_buttons(uint8_t *w){
    uint8_t pad = w[0x0b];
    if(pad & 8) step_back(w, w + 0x4e, w[0x54], 0x01);
    else if(pad & 4) step_ahead(w, w + 0x4e, w[0x54], 0x01);
    else if(pad & 2) step_back(w, w + 0x4d, w[0x53], 0x80);
    else if(pad & 1) step_ahead(w, w + 0x4d, w[0x53], 0x80);
}
void mg_c3_cursor_move(uint8_t *w, const uint8_t *rom, uint16_t at){ mg_c3_cursor_buttons(w); mg_c3_cursor_place(w, rom, at); }
/* Memoria do cursor dentro das telas de lista (Config: Memory). */
static void scroll_top(uint8_t *w, uint8_t top){ w[0x4a] = top; w[0x4e] = (uint8_t)(w[0x50] - top); }
void mg_c3_item_cursor_recall(uint8_t *w){
    memcpy(w + 0x4f, w + 0x22f, 2);
    w[0x4d] = w[0x4f];
    scroll_top(w, w[0x231]);
}
void mg_c3_skill_cursor_first(uint8_t *w){ memcpy(w + 0x4d, w + 0x236 + (uint8_t)(w[0x28] << 1), 2); }
void mg_c3_skill_cursor_recall(uint8_t *w){
    memcpy(w + 0x4f, w + 0x23e + (uint8_t)(w[0x28] << 1), 2);
    w[0x4d] = w[0x4f];
    scroll_top(w, w[0x246 + w[0x28]]);
}
static void swap16(uint8_t *w, unsigned a, unsigned b){
    unsigned v = rd16(w + a);
    wr16(w + 0xe7, v);
    wr16(w + a, rd16(w + b));
    wr16(w + b, v);
}
static void swap8(uint8_t *w, unsigned a, unsigned b){ w[0xe0] = w[a]; w[a] = w[b]; w[b] = w[0xe0]; }
/* Dois personagens trocaram de lugar: a memoria do cursor vai junto. */
void mg_c3_cursor_memory_swap(uint8_t *w){
    unsigned a = (uint8_t)(w[0x4b] << 1), b = (uint8_t)(w[0x28] << 1);
    swap16(w, 0x236 + a, 0x236 + b);
    swap16(w, 0x23e + a, 0x23e + b);
    swap8(w, 0x246u + w[0x4b], 0x246u + w[0x28]);
}

/* ---- tarefas ---- */
/* Comeca a animacao da tarefa do comeco; devolve a mesma casa. */
void mg_c3_anim_start(uint8_t *w, const uint8_t *rom, uint8_t x){
    w[0x36c9 + x] = 0;
    memcpy(w + 0xeb, w + 0x32c9 + x, 2);
    w[0xed] = w[0x35ca + x];
    w[0x36ca + x] = peek(w, rom, w[0xed], rd16(w + 0xeb) + 2);
}
/* Quadro atual da animacao: 3 bytes (desenho e duracao); FE para, FF recomeca. */
void mg_c3_anim_step(uint8_t *w, const uint8_t *rom){
    uint8_t x = w[0x2d], *frame = w + 0x36c9 + x, *wait = w + 0x36ca + x;
    unsigned list = rd16(w + 0x32c9 + x);
    wr16(w + 0xeb, list);
    w[0xed] = w[0x35ca + x];
    while(*wait != 0xfe){
        if(*wait == 0xff) *frame = 0;
        else if(*wait){ --*wait; return; }
        else *frame = (uint8_t)(*frame + 3);
        *wait = peek(w, rom, w[0xed], list + (uint8_t)(*frame + 2));
    }
}
/* Pecas do desenho atual para a lista de sprites. */
void mg_c3_anim_draw(uint8_t *w, const uint8_t *rom){
    uint8_t x = w[0x2d], bank = w[0x35ca + x], flags = w[0x364a + x], v;
    unsigned at = peek16(w, rom, w[0xed], rd16(w + 0xeb) + w[0x36c9 + x]), y = 0;
    wr16(w + 0xe7, at);
    w[0xe9] = bank;
    if(!w[0x31]) return;
    w[0xe6] = peek(w, rom, bank, at);
    if(!w[0xe6]) return;
    do {
        unsigned oam;
        w[0xe0] = peek(w, rom, bank, at + ++y);
        if(w[0xe0] & 0x80) w[0x34] = (uint8_t)(w[0x34] + rom[C3(0x1334) + w[0x33]]);
        w[rd16(w + 0x10)] = w[0x34];
        w[0xe0] &= 0x7f;
        if(flags & 1){ w[0xe1] = 0; add16(w + 0xe0, 0x10000u - rd16(w + 0x35)); }
        w[0xe0] = (uint8_t)(w[0xe0] + w[0x33ca + x]);
        w[0xe1] = (uint8_t)(peek(w, rom, bank, at + ++y) + w[0x344a + x]);
        w[0xe2] = peek(w, rom, bank, at + ++y);
        v = peek(w, rom, bank, at + ++y);
        if(flags & 2) v |= 0x40;
        if(w[0x3749 + x]) v = (uint8_t)((v & 0xf1) | w[0x3749 + x]);
        w[0xe3] = v;
        if(--w[0x33] & 0x80){ w[0x33] = 3; w[0x34] = 0; add16(w + 0x10, 1); }
        oam = rd16(w + 0x0e);
        memcpy(w + oam, w + 0xe0, 4);
        wr16(w + 0x0e, oam + 4);
        if(!--w[0x31]) return;
    } while(--w[0xe6]);
}
void mg_c3_anim(uint8_t *w, const uint8_t *rom){ mg_c3_anim_step(w, rom); mg_c3_anim_draw(w, rom); }
/* Todos os sprites fora da tela. */
void mg_c3_sprites_clear(uint8_t *w){
    unsigned x;
    for(x = 0; x < 0x200; x += 4){ wr16(w + 0x300 + x, 0xe001); wr16(w + 0x302 + x, 1); }
    memset(w + 0x500, 0, 0x20);
}
void mg_c3_sprites_hide_rest(uint8_t *w){
    unsigned n = rd16(w + 0x31), x = 0x1fc;
    for(; n; n--, x -= 4) wr16(w + 0x300 + x, 0xe001);
}
void mg_c3_tasks_reset(uint8_t *w){
    static const uint16_t field[8] = {0x3249, 0x3649, 0x35c9, 0x3749, 0x33c9, 0x3449, 0x34c9, 0x3549};
    unsigned i;
    memset(w + 0x2d, 0, 4);
    mg_c3_sprites_clear(w);
    for(i = 0; i < 8; i++) memset(w + field[i], 0, 0x80);
}
/* Cria uma tarefa na primeira casa livre a partir de prioridade * 16. O jogo
 * para de vez quando nao ha casa; aqui a ultima e reaproveitada. */
uint8_t mg_c3_task_add(uint8_t *w, uint8_t priority, uint16_t handler){
    unsigned x = (uint8_t)(priority << 4);
    while(x < 0x7e && rd16(w + 0x3249 + x)) x += 2;
    wr16(w + 0x3249 + x, handler);
    w[0x374a + x] = w[0x2d];
    w[0x2f]++;
    return (uint8_t)x;
}
/* Uma volta por todas as tarefas; as que terminam liberam a casa. */
void mg_c3_tasks_run(uint8_t *w, const uint8_t *rom){
    unsigned x;
    wr16(w + 0x0e, 0x300);
    wr16(w + 0x10, 0x500);
    w[0x33] = 3;
    w[0x34] = 0;
    wr16(w + 0x31, 0x80);
    for(x = 0; x < 0x80; x += 2){
        unsigned handler = rd16(w + 0x3249 + x);
        if(!handler) continue;
        wr16(w + 0x2d, x);
        wr16(w + 0x2b, handler);
        if(mg_c3_task(w, rom, (uint16_t)handler, (uint8_t)(w[0x3649 + x] << 1))) continue;
        wr16(w + 0x3249 + x, 0);
        wr16(w + 0x3649 + x, 0);
        wr16(w + 0x35c9 + x, 0);
        wr16(w + 0x3749 + x, 0);
        add16(w + 0x2f, 0xffff);
    }
    mg_c3_sprites_hide_rest(w);
}
static void task_place(uint8_t *w, uint8_t x, unsigned px, unsigned py){ wr16(w + 0x33ca + x, px); wr16(w + 0x344a + x, py); }
/* Primeira vez de uma tarefa: animacao do banco C3 e proximo passo. */
static void task_open(uint8_t *w, const uint8_t *rom, uint8_t x, unsigned anim){
    wr16(w + 0x32c9 + x, anim);
    w[0x35ca + x] = 0xc3;
    mg_c3_anim_start(w, rom, x);
    w[0x3649 + x]++;
}
/* O dedo que aponta a casa escolhida. */
uint8_t mg_c3_finger_add(uint8_t *w){ return mg_c3_task_add(w, 1, 0x07b8); }
static unsigned finger(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ task_open(w, rom, x, 0x088d); w[0x364a + x] = 1; }
    if(!(w[0x46] & 6)) return 0;
    if(w[0x45] & 4){
        memcpy(w + 0x33ca + x, w + 0x55, 2);
        memcpy(w + 0x344a + x, w + 0x57, 2);
        mg_c3_anim(w, rom);
    }
    return 1;
}
/* Dedo preso numa linha da lista, que some quando ela rola para fora. */
static unsigned finger_held(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d], v;
    if(step == 6){                                                         /* preso numa coluna */
        if(!(w[0x46] & 1)) return 0;
        add16(w + 0x33ca + x, 0x10000u - rd16(w + 0x97));
        if(rd16(w + 0x33ca + x) < 0x100) mg_c3_anim(w, rom);
        return 1;
    }
    if(step != 2){ w[0x46] |= 1; task_open(w, rom, x, 0x0896); w[0x364a + x] = 1; }
    if(!(w[0x46] & 1)) return 0;
    add16(w + 0x344a + x, 0x10000u - rd16(w + 0x41));
    if(w[0x46] & 0xc0){
        w[0xe1] = w[0x28];
        w[0xe0] = (uint8_t)(w[0x28] + 1);
        v = (uint8_t)(w[0x4a] + 9);
        if(v < w[0xe1] || w[0x4a] >= w[0xe0]) return 1;
    }
    mg_c3_anim(w, rom);
    return 1;
}
/* Dedos piscando nos quatro lugares do grupo (golpe em todos). */
void mg_c3_fingers_party(uint8_t *w){
    unsigned i;
    for(i = 0; i < 8; i += 2) if(w[0x85 + i]) task_place(w, mg_c3_task_add(w, 1, 0x08d1), w[0x85 + i], w[0x86 + i]);
}
static unsigned finger_party(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ w[0x46] |= 8; task_open(w, rom, x, 0x0896); w[0x364a + x] = 1; }
    if(!(w[0x46] & 8)) return 0;
    mg_c3_anim(w, rom);
    return 1;
}
/* Setas da barra de rolagem: qual direcao ainda tem linhas. */
void mg_c3_scroll_arrows(uint8_t *w){
    w[0x46] |= 0xc0;
    if(!w[0x4a]) w[0x46] &= 0xbf;
    if(w[0x4a] == w[0x5c]) w[0x46] &= 0x7f;
}
uint8_t mg_c3_scroll_add(uint8_t *w){ uint8_t x = mg_c3_task_add(w, 3, 0x0947); wr16(w + 0x33ca + x, 0xe8); return x; }
uint8_t mg_c3_scroll_add_left(uint8_t *w){ uint8_t x = mg_c3_task_add(w, 3, 0x0947); wr16(w + 0x33ca + x, 0x78); return x; }
static unsigned scroll_bar(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    int moved;
    if(!step){ task_open(w, rom, x, 0x09e3); w[0x46] |= 0xc0; }
    if(!(w[0x46] & 0xc0)) return 0;
    mg_c3_scroll_arrows(w);
    moved = (int16_t)rd16(w + 0x354a + x) * (int8_t)w[0x4a];
    wr16(w + 0x344a + x, rd16(w + 0x34ca + x) + (((unsigned)moved >> 8) & 0xffu) + (w[0x4a] & 0x80 ? 0x70u : 0u));
    wr16(w + 0x32c9 + x, rd16(rom + C3(0x9db) + ((w[0x46] & 0xc0) >> 5)));
    mg_c3_anim(w, rom);
    return 1;
}
/* Retrato do personagem na casa `slot`, recuado se ele luta atras. */
void mg_c3_portrait_column(uint8_t *w, uint8_t slot, uint8_t x){ wr16(w + 0x33ca + x, (w[0x45] & 2) || (w[0x75 + slot] & 0x20) ? 0x1a : 0x0e); }
void mg_c3_portrait_picture(uint8_t *w, const uint8_t *rom, uint8_t slot, uint8_t x){
    wr16(w + 0x32c9 + x, rd16(rom + C3(0xae9) + ((w[0x75 + slot] & 0x18) >> 2)));
    w[0x35ca + x] = 0xc3;
}
void mg_c3_portrait_add(uint8_t *w, const uint8_t *rom, uint8_t slot){
    uint8_t x = mg_c3_task_add(w, 3, 0x0b12);
    w[0x60 + slot] = x;
    mg_c3_portrait_column(w, slot, x);
    mg_c3_portrait_picture(w, rom, slot, x);
    wr16(w + 0x344a + x, 0x15u + 0x30u * slot);
    mg_c3_anim_start(w, rom, x);
}
/* Passos 0 e 1 parado; 2 e 3 comecam a andar para tras ou para a frente; 4 anda. */
static unsigned portrait(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ w[0x3649 + x]++; w[0x364a + x] = 1; }
    if(step < 4){
        if(w[0x35c9 + x] & 0x80) return 0;
        mg_c3_anim(w, rom);
        return 1;
    }
    if(step < 8){ wr16(w + 0x34ca + x, step == 4 ? 1 : 0xffff); wr16(w + 0x3349 + x, 12); }
    w[0x3649 + x] = 4;
    if(rd16(w + 0x3349 + x)){
        add16(w + 0x33ca + x, rd16(w + 0x34ca + x));
        add16(w + 0x3349 + x, 0xffff);
    } else w[0x3649 + x] = 1;
    mg_c3_anim(w, rom);
    return 1;
}

/* ---- paletas ---- */
void mg_c3_palette_copy(uint8_t *w, const uint8_t *rom, uint8_t bank, uint16_t from, uint16_t to){
    unsigned y;
    w[0xed] = bank;
    wr16(w + 0xe7, to);
    wr16(w + 0xeb, from);
    w[0xe9] = 0x7e;
    for(y = 0; y < 0x20; y += 2) wr16(w + to + y, peek16(w, rom, bank, from + y));
}
/* Tarefa que leva a paleta em 7E:`to` ate a de `bank`:`from`, com `wait` quadros entre passos. */
uint8_t mg_c3_palette_fade_add(uint8_t *w, uint8_t wait, uint16_t from, uint16_t to){
    uint8_t x;
    wr16(w + 0xe7, to);
    wr16(w + 0xeb, from);
    w[0xe9] = 0x7e;
    x = mg_c3_task_add(w, 0, 0x0fdd);
    w[0x37ca + x] = wait;
    w[0x36c9 + x] = 0x7e;
    w[0x36ca + x] = w[0xed];
    wr16(w + 0x33c9 + x, to);
    wr16(w + 0x3449 + x, from);
    return x;
}
/* Aproxima $E7 de $E9 um tom por vez em cada componente de cor. */
void mg_c3_color_step(uint8_t *w){
    static const uint8_t shift[3] = {0, 5, 10}, scratch[3] = {0xeb, 0xed, 0xef};
    unsigned now = rd16(w + 0xe7), goal = rd16(w + 0xe9), limit = rd16(w + 0xf1), out = 0;
    int i;
    for(i = 0; i < 3; i++){
        int have = (now >> shift[i]) & 31, far = (int)((goal >> shift[i]) & 31) - have;
        if(far < 0) have--;
        else if(far && (unsigned)far >= limit) have++;
        wr16(w + scratch[i], (unsigned)have << shift[i]);
        out |= (unsigned)have << shift[i];
    }
    wr16(w + 0xe7, out);
}
void mg_c3_palette_step(uint8_t *w, const uint8_t *rom){
    unsigned y, at = rd16(w + 0xe0), goal = rd16(w + 0xe3);
    for(y = 0; y < 0x20; y += 2){
        wr16(w + 0xe7, peek16(w, rom, w[0xe2], at + y));
        wr16(w + 0xe9, peek16(w, rom, w[0xe5], goal + y));
        mg_c3_color_step(w);
        wr16(w + at + y, rd16(w + 0xe7));
    }
}
static unsigned palette_fade(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ w[0x3349 + x] = 0x1f; w[0x334a + x] = 0; w[0x3649 + x]++; return 1; }
    if(!w[0x35c9 + x]){
        w[0x35c9 + x] = w[0x37ca + x];
        w[0xe2] = w[0x36c9 + x];
        w[0xe5] = w[0x36ca + x];
        memcpy(w + 0xe0, w + 0x33c9 + x, 2);
        memcpy(w + 0xe3, w + 0x3449 + x, 2);
        memcpy(w + 0xf1, w + 0x3349 + x, 2);
        mg_c3_palette_step(w, rom);
        if(!w[0x3349 + x] || !--w[0x3349 + x]) return 0;
    }
    w[0x35c9 + x]--;
    return 1;
}

/* ---- tarefas de brilho e de erro ---- */
void mg_c3_fade_out_add(uint8_t *w){ mg_c3_task_add(w, 0, 0x309f); }
void mg_c3_fade_in_add(uint8_t *w){ mg_c3_task_add(w, 0, 0x30ca); }
void mg_c3_mosaic_add(uint8_t *w){ mg_c3_task_add(w, 0, 0x3064); }
static unsigned fade_out(uint8_t *w, unsigned step){
    uint8_t *level = w + 0x33ca + w[0x2d];
    if(!step){ w[0x3649 + w[0x2d]]++; *level = 15; }
    if(!rd16(w + 0x20)){ w[0x44] = 1; return 0; }
    w[0x44] = *level;
    *level = (uint8_t)(*level - 2);
    return 1;
}
static unsigned fade_in(uint8_t *w, unsigned step){
    uint8_t *level = w + 0x344a + w[0x2d];
    if(!step){ w[0x3649 + w[0x2d]]++; *level = 1; }
    if(!rd16(w + 0x20)){ w[0x44] = 15; return 0; }
    w[0x44] = *level;
    *level = (uint8_t)(*level + 2);
    return 1;
}
static unsigned mosaic(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ w[0x3649 + x]++; w[0x33ca + x] = 0; w[0x3349 + x] = 8; }
    if(!w[0x3349 + x]) return 0;
    w[0xb5] = rom[C3(0x3097) + w[0x33ca + x]];
    w[0x33ca + x]++;
    w[0x3349 + x]--;
    return 1;
}

/* Passo `step` / 2 da tarefa cujo codigo original esta em C3:`handler`; 0 = terminou. */
unsigned mg_c3_task(uint8_t *w, const uint8_t *rom, uint16_t handler, uint8_t step){
    switch(handler){
    case 0x07b8: return finger(w, rom, step);
    case 0x07ff: return finger_held(w, rom, step);
    case 0x08d1: return finger_party(w, rom, step);
    case 0x0947: return scroll_bar(w, rom, step);
    case 0x0b12: return portrait(w, rom, step);
    case 0x0fdd: return palette_fade(w, rom, step);
    case 0x19c7: mg_c3_anim_start(w, rom, w[0x2d]); mg_c3_anim(w, rom); return 0;
    case 0x2f42: return mg_c3_task_member_finger(w, rom, step);
    case 0x2fc0: return mg_c3_task_party_finger(w, rom, step);
    case 0x3064: return mosaic(w, rom, step);
    case 0x309f: return fade_out(w, step);
    case 0x30ca: return fade_in(w, step);
    case 0x35d4: return mg_c3_task_wipe_down(w, rom, step);
    case 0x361f: return mg_c3_task_wipe_up(w, rom, step);
    case 0x3980: return mg_c3_task_config_arrow(w, rom, step);
    case 0x68a3: return mg_c3_task_letter_arrow(w, rom, step);
    case 0x7a19: return mg_c3_task_detail_arrow(w, rom, step);
    case 0x7a5f: return mg_c3_task_walker(w, rom, step);
    case 0x7b42: return mg_c3_task_icon(w, rom, step);
    case 0x8183: return mg_c3_task_list_slide(w, rom, step);
    case 0x9ddd: return mg_c3_task_slot_finger(w, rom, step);
    case 0xa80e: return mg_c3_task_describe(w, rom, step);
    case 0xb2a5: return mg_c3_task_fighter(w, rom);
    case 0xb2f3: return mg_c3_task_arena_sign(w, rom, step);
    case 0xc141: return mg_c3_task_shop_walker(w, rom, step);
    case 0xc253: return mg_c3_task_shop_arrow(w, rom, step);
    default: return 0;                                                     /* tela ainda nao descompilada */
    }
}

/* ---- video ---- */
/* Copia por DMA: do banco `bank` da memoria para a VRAM. */
static void dma_vram(unsigned vram, uint8_t bank, unsigned from, unsigned bytes){
    mg_hw_out16(0x2116, vram);
    mg_hw_out(0x4300, 1);
    mg_hw_out(0x4301, 0x18);
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4304, bank);
    mg_hw_out16(0x4305, bytes);
    mg_hw_out(0x420b, 1);
}
/* Um mapa de blocos inteiro, na hora (tela apagada). `from` tambem escolhe o destino. */
void mg_c3_screen_send(uint16_t vram, uint16_t from){
    mg_hw_out16(0x2116, vram);
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4300, 1);
    mg_hw_out(0x4301, 0x18);
    mg_hw_out(0x4304, 0x7e);
    mg_hw_out16(0x4305, 0x1000);
    mg_hw_out(0x420b, 1);
}
/* Agenda a copia feita a cada quadro (fila principal e secundaria). */
void mg_c3_queue_main(uint8_t *w, uint16_t vram, uint16_t from, uint16_t bytes){
    wr16(w + 0x14, vram);
    wr16(w + 0x16, from);
    w[0x18] = 0x7e;
    wr16(w + 0x12, bytes);
}
void mg_c3_queue_second(uint8_t *w, uint16_t vram, uint16_t from, uint16_t bytes){
    wr16(w + 0x1b, vram);
    wr16(w + 0x1d, from);
    w[0x1f] = 0x7e;
    wr16(w + 0x19, bytes);
}
void mg_c3_queue_second_none(uint8_t *w){ wr16(w + 0x1b, 0); }
void mg_c3_send_sprites(void){
    mg_hw_out16(0x2102, 0);
    mg_hw_out(0x4304, 0);
    mg_hw_out(0x4300, 2);
    mg_hw_out(0x4301, 4);
    mg_hw_out16(0x4302, 0x300);
    mg_hw_out16(0x4305, 0x220);
    mg_hw_out(0x420b, 1);
}
void mg_c3_send_main(const uint8_t *w){ dma_vram(rd16(w + 0x14), w[0x18], rd16(w + 0x16), rd16(w + 0x12)); }
void mg_c3_send_second(const uint8_t *w){ if(rd16(w + 0x1b)) dma_vram(rd16(w + 0x1b), w[0x1f], rd16(w + 0x1d), rd16(w + 0x19)); }
void mg_c3_send_palettes(const uint8_t *w){
    if(!(w[0x45] & 1)) return;
    mg_hw_out(0x2121, 0);
    mg_hw_out(0x4300, 2);
    mg_hw_out(0x4301, 0x22);
    mg_hw_out16(0x4302, 0x3049);
    mg_hw_out(0x4304, 0x7e);
    mg_hw_out16(0x4305, 0x200);
    mg_hw_out(0x420b, 1);
}
/* Rotacao e centro do modo 7. */
void mg_c3_send_mode7(const uint8_t *w){
    static const uint8_t from[6] = {0xbb, 0xbd, 0xbf, 0xc1, 0xb7, 0xb9};
    unsigned i;
    for(i = 0; i < 6; i++) mg_hw_out_twice((uint16_t)(0x211b + i), rd16(w + from[i]));
}
/* Tudo o que a interrupcao de video manda a cada quadro. */
void mg_c3_send_frame(const uint8_t *w){
    unsigned i;
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x420b, 0);
    for(i = 0; i < 6; i++) mg_hw_out_twice((uint16_t)(0x210d + i), rd16(w + 0x35 + 2 * i));
    mg_c3_send_mode7(w);
    mg_c3_send_sprites();
    mg_c3_send_palettes(w);
    mg_c3_send_main(w);
    mg_c3_send_second(w);
}
void mg_c3_screen_off(uint8_t *w){
    mg_hw_out(0x2100, 0x80);
    mg_c3_tasks_reset(w);
    mg_hw_out(0x4200, 0);
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x420c, 0);
}
/* Enderecos das interrupcoes que o jogo chama durante o menu. */
void mg_c3_vectors(uint8_t *w){
    w[0x1500] = w[0x1504] = 0x5c;
    wr16(w + 0x1501, 0x1387);
    wr16(w + 0x1505, 0x13c7);
    w[0x1503] = w[0x1507] = 0xc3;
}

/* ---- som ---- */
void mg_c3_sound_select(uint8_t *w){ w[0xae] = 0x21; mg_hw_out(0x2140, 0x21); }
void mg_c3_sound_cursor(uint8_t *w){ if(w[0xae] != 0x21) mg_c3_sound_select(w); }
void mg_c3_sound_confirm(void){ mg_hw_out(0x2140, 0x20); }
void mg_c3_sound_menu(uint8_t kind){ mg_hw_out(0x2140, kind); }
void mg_c3_sound_play(uint8_t *w, uint8_t effect){
    w[0x1301] = effect;
    w[0x1300] = 0x18;
    w[0x1302] = 0x80;
    mg_hw_out(MG_HW_SOUND, 0x18);
}
/* Som estereo (0) ou mono (0xFF). */
void mg_c3_sound_mono(uint8_t *w, uint8_t mono){
    w[0x1301] = mono;
    w[0x1300] = 0xf3;
    mg_hw_out(MG_HW_SOUND, 0xf3);
}

/* ---- relogio de jogo ---- */
void mg_c3_clock_tick(uint8_t *w){
    uint8_t *t = w + 0x21b;                                                /* horas, minutos, segundos, quadros */
    if(t[3] == 60){
        t[3] = 0;
        if(t[2] != 59) t[2]++;
        else {
            t[2] = 0;
            if(t[1] != 59) t[1]++;
            else { t[1] = 0; if(t[0] != 99) t[0]++; }
        }
    }
    if(t[0] == 99 && t[1] == 59) t[2] = 0;
    t[3]++;
}
void mg_c3_clock_reset(uint8_t *w){ memset(w + 0x21b, 0, 4); }

/* ---- save ---- */
static unsigned file_offset(const uint8_t *rom, uint8_t file){ return rd16(rom + C3(0x155e) + (uint8_t)(file << 1)); }
void mg_c3_file_read(uint8_t *w, const uint8_t *rom, uint8_t file){ memcpy(w + 0x1600, mg_hw_sram() + file_offset(rom, file), 0xa00); }
void mg_c3_timers_save(uint8_t *w){ memcpy(w + 0x1fa8, w + 0x1188, 0x18); }
void mg_c3_timers_load(uint8_t *w){ memcpy(w + 0x1188, w + 0x1fa8, 0x18); }
void mg_c3_file_sum(uint8_t *w){
    unsigned i, sum = 0;
    for(i = 0; i < 0x9fe; i++) sum += w[0x1600 + i];
    wr16(w + 0xe7, sum);
}
/* Soma guardada no arquivo se ela confere; 0 = arquivo vazio ou estragado. */
uint16_t mg_c3_file_valid(const uint8_t *w){ unsigned sum = rd16(w + 0xe7); return (uint16_t)(sum == rd16(w + 0x1ffe) ? sum : 0); }
/* Carrega o arquivo de $021F; $0205 = FF quando nao ha o que carregar. */
void mg_c3_file_load(uint8_t *w, const uint8_t *rom){
    uint8_t failed = 0xff;
    if(w[0x21f]){
        mg_c3_file_read(w, rom, w[0x21f]);
        mg_c3_file_sum(w);
        if(mg_c3_file_valid(w)){ mg_c3_timers_load(w); failed = 0; }
    }
    w[0x205] = failed;
}
void mg_c3_file_mark(void){
    unsigned i;
    for(i = 0; i < 8; i += 2) wr16(mg_hw_sram() + 0x1ff8 + i, 0xe41b);
}
void mg_c3_file_save(uint8_t *w, const uint8_t *rom, uint8_t file){
    file &= 3;
    mg_hw_sram()[0x1ff0] = w[0x224] = file;
    memcpy(w + 0x1863, w + 0x21b, 3);
    mg_c3_timers_save(w);
    mg_c3_file_sum(w);
    memcpy(w + 0x1ffe, w + 0xe7, 2);
    memcpy(mg_hw_sram() + file_offset(rom, file), w + 0x1600, 0xa00);
    mg_c3_file_mark();
}
void mg_c3_sram_clear(void){ memset(mg_hw_sram(), 0, MG_HW_SRAM_SIZE); }
/* Primeira vez que o cartucho liga: sem a marca, apaga tudo. 1 = ja tinha saves. */
unsigned mg_c3_sram_check(void){
    unsigned i;
    for(i = 0; i < 8; i += 2) if(rd16(mg_hw_sram() + 0x1ff8 + i) == 0xe41b) return 1;
    mg_c3_sram_clear();
    return 0;
}
/* Guarda e devolve o jogo atual enquanto as previas dos saves passam por $1600. */
void mg_c3_game_keep(uint8_t *w){ memcpy(w + 0xac8d, w + 0x1600, 0xa00); mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | 0xb68du); }
void mg_c3_game_restore(uint8_t *w){ memcpy(w + 0x1600, w + 0xac8d, 0xa00); }
