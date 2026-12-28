/* As telas guardadas compactadas em C2:686C (rodam em 7E:5000): o titulo, os
 * creditos da abertura sobre a neve, a ilha que sobe e o mundo que se parte.
 * Cada tela e uma sequencia de cenas ($19) contadas pelo relogio $15, mais ate
 * 128 tarefas em $3200 que desenham bonecos, clareiam cores e movem a camera.
 * As tabelas citadas por numero estao no proprio programa aberto, em `w`. */
#include <string.h>
#include "magitek_7e.h"
#include "magitek_c1.h"
#include "magitek_c3.h"
#include "magitek_ee.h"
#include "magitek_hw.h"

#define SCENE w[0x19]
#define COUNT w[0x18]
#define SELF rd16(w + 0x1d)                                                /* a tarefa da vez */
#define TASK(x) (w + 0x3200 + (x))
#define X(x) (w + 0x3300 + (x))
#define Y(x) (w + 0x3400 + (x))
#define FRAMES(x) (w + 0x3500 + (x))
#define WAIT(x) (w + 0x3600 + (x))
#define DX(x) (w + 0x3700 + (x))
#define DY(x) (w + 0x3800 + (x))
#define PACE(x) (w + 0x3900 + (x))
#define STATE(x) w[0x3a00 + (x)]
#define FRAME(x) w[0x3b00 + (x)]
#define TIME(x) w[0x3b01 + (x)]
#define NOISE 0x00fd00u
#define WAVE 0x02fe6du
typedef void (*Scene)(uint8_t *w, const uint8_t *rom);

static unsigned rd16(const uint8_t *p){ return p[0] | (unsigned)p[1] << 8; }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void add16(uint8_t *p, unsigned v){ wr16(p, rd16(p) + v); }
static void out(uint16_t reg, uint8_t v){ mg_hw_out(reg, v); }
static void out_list(const uint8_t (*l)[2], unsigned n){ while(n--){ out((uint16_t)(0x2100 + (*l)[0]), (*l)[1]); l++; } }

/* ---- memoria ---- */
static uint8_t peek(const uint8_t *w, const uint8_t *rom, unsigned at){ return at >> 17 == 0x3f ? w[at & 0x1ffff] : rom[(at - 0xc00000u) % 0x300000u]; }
static void from_set(uint8_t *w, unsigned at){ wr16(w + 0xe7, at); w[0xe9] = (uint8_t)(at >> 16); }
/* Envia ao video `size` bytes, somando `plus` a cada palavra. */
static void video_send(uint8_t *w, const uint8_t *rom, unsigned from, unsigned size, unsigned plus, unsigned to){
    unsigned y;
    from_set(w, from); wr16(w + 0xeb, size); wr16(w + 0xed, plus);
    mg_hw_out16(0x2116, to);
    for(y = 0; y < size; y += 2) mg_hw_out16(0x2118, peek(w, rom, from + y) + ((unsigned)peek(w, rom, from + y + 1) << 8) + plus);
}
static void video_fill(unsigned to, unsigned count, unsigned v){ mg_hw_out16(0x2116, to); while(count--) mg_hw_out16(0x2118, v); }
static void copy(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to, unsigned size){
    unsigned y;
    from_set(w, from); wr16(w + 0xeb, to); w[0xed] = 0x7f; wr16(w + 0xef, size);
    for(y = 0; y < size; y++) w[0x10000 + to + y] = peek(w, rom, from + y);
}
static void unpack(uint8_t *w, const uint8_t *rom, unsigned from){
    wr16(w + 0xf3, from); w[0xf5] = (uint8_t)(from >> 16); wr16(w + 0xf6, 0); w[0xf8] = 0x7f;
    mg_c2_unpack(w, rom);
}
static unsigned picture_at(const uint8_t *rom, unsigned entry, unsigned base){ return rd16(rom + entry) + ((unsigned)rom[entry + 2] << 16) + base; }

/* ---- som, video e quadro ---- */
static void song(uint8_t *w, uint8_t number, uint8_t volume){ w[0x1302] = volume; w[0x1300] = 0x10; w[0x1301] = number; mg_hw_out(MG_HW_SOUND, 0x10); }
static void silence(uint8_t *w){ w[0x1300] = 0xf0; mg_hw_out(MG_HW_SOUND, 0xf0); }
static void program_open(uint8_t *w){
    w[0] = w[1] = 0;
    w[0x1500] = w[0x1504] = 0x5c; w[0x1503] = w[0x1507] = 0x7e; wr16(w + 0x1501, 0x7233); wr16(w + 0x1505, 0x7264);
}
static void program_close(void){ out(0x2100, 0x8f); out(0x4200, 0); out(0x420b, 0); out(0x420c, 0); }
static void video_reset(uint8_t *w){
    static const uint8_t zero[] = {0x02, 0x03, 0x04, 0x04, 0x06}, scroll[] = {0x16, 0x17, 0x18, 0x19, 0x1a, 0x21, 0x22, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x27, 0x29, 0x2a, 0x2b, 0x2e, 0x2f, 0x33},
        system[] = {0x00, 0x07, 0x07, 0x08, 0x09, 0x09, 0x0a, 0x0b, 0x0c}, start[][2] = {{0x05, 1}, {0x07, 3}, {0x08, 0x11}, {0x09, 0x19}, {0x0a, 0x19}, {0x0b, 0x23}, {0x0c, 0x22}, {0x15, 0x80}},
        layers[][2] = {{0x2c, 0x1f}, {0x2d, 4}, {0x30, 2}, {0x31, 0x42}, {0x32, 0xe0}};
    unsigned i;
    mg_hw_wram_seek(0);
    for(i = 0; i < sizeof zero; i++) out(0x2100 + zero[i], 0);
    out(0x420c, 0); out(0x420b, 0);
    for(i = 0x210d; i <= 0x2114; i++) mg_hw_out_twice((uint16_t)i, 0);
    for(i = 0; i < sizeof scroll; i++) out(0x2100 + scroll[i], 0);
    for(i = 0; i < sizeof system; i++) out(0x4200 + system[i], 0);
    out(0x2101, 0x63); mg_hw_out16(0x2102, rd16(w));
    out_list(start, sizeof start / 2); out(0x4201, 0xff); out_list(layers, sizeof layers / 2);
}
static void variables_reset(uint8_t *w){
    unsigned x;
    memset(w + 0x25, 0, 12); memset(w + 4, 0, 6); wr16(w + 0x15, 0);
    w[0x33] = COUNT = SCENE = w[0x1a] = w[0x17] = w[0x31] = w[0x32] = w[0x36] = 0;
    wr16(w + 0x12, 0); wr16(w + 0x0e, 0); w[0x14] = 0x7e; wr16(w + 0x10, 0xffff);
    memset(w + 0x3d00, 0, 0xa80);
    for(x = 0; x < 0x380; x += 4) wr16(w + 0x3d02 + x, 0x11f);
    for(x = 0; x < 0x104; x += 4) wr16(w + 0x3dfc + x, 0x100);
}
static void tasks_reset(uint8_t *w){
    unsigned x;
    wr16(w + 0x1d, 0); wr16(w + 0x1f, 0);
    for(x = 0; x < 0x200; x += 4){ wr16(w + 0x300 + x, 0xe001); wr16(w + 0x302 + x, 1); }
    memset(w + 0x500, 0, 0x20);
    memset(w + 0x3200, 0, 0x300); memset(w + 0x3700, 0, 0x400); memset(w + 0x3c00, 0, 0x100);
}
static void screen_open(uint8_t *w){ variables_reset(w); video_fill(0, 0x8000, 0); tasks_reset(w); }

static void dma(uint8_t mode, uint8_t to, unsigned from, uint8_t bank, unsigned size){
    out(0x4300, mode); out(0x4301, to); mg_hw_out16(0x4302, from); out(0x4304, bank); mg_hw_out16(0x4305, size); out(0x420b, 1);
}
/* A interrupcao de video: rolagem, bonecos, cores e um pedaco de desenho. */
static void video_frame(uint8_t *w){
    unsigned i;
    out(0x420c, 0); out(0x420b, 0);
    for(i = 0; i < 6; i++) mg_hw_out_twice((uint16_t)(0x210d + i), rd16(w + 0x25 + 2 * i));
    mg_hw_out16(0x2102, rd16(w)); out(0x4304, w[0]); out(0x4300, 2); out(0x4301, 4); mg_hw_out16(0x4302, 0x300); mg_hw_out16(0x4305, 0x220); out(0x420b, 1);
    out(0x2121, w[0]); dma(2, 0x22, 0x3000, 0x7e, 0x200);
    if(rd16(w + 0x10) != 0xffff){ mg_hw_out16(0x2116, rd16(w + 0x10)); dma(1, 0x18, rd16(w + 0x12), w[0x14], rd16(w + 0x0e)); }
}
static void interrupt(uint8_t *w){
    if(!w[0x17]) return;
    video_frame(w); if(rd16(w + 0x15)) add16(w + 0x15, 0xffff);
    COUNT++; w[0x17] = 0;
}
static void wait_frame(uint8_t *w){
    out(0x4200, 0x81); w[0x17] = 0x81;
    do { mg_hw_wait(); interrupt(w); } while(w[0x17]);
    out(0x2100, w[0x32]); out(0x420c, w[0x31]);
    wr16(w + 6, ~rd16(w + 8) & rd16(w + 4)); wr16(w + 8, rd16(w + 4)); wr16(w + 4, mg_hw_pad(0));
}

/* ---- tarefas ---- */
static uint8_t noise(uint8_t *w, const uint8_t *rom){ w[0x34]++; return rom[NOISE + (uint8_t)(COUNT + w[0x34])]; }
/* Sem lugar livre o original para o jogo de proposito; aqui a ultima e trocada. */
static unsigned task_add(uint8_t *w, unsigned group, unsigned program){
    unsigned x = group << 5;
    while(rd16(TASK(x)) && x < 0xfe) x += 2;
    wr16(TASK(x), program); w[0x3c01 + x] = w[0x1d]; w[0x1f]++;
    return x;
}
static void colors_set(uint8_t *w, unsigned to, unsigned from){
    unsigned y;
    wr16(w + 0xe7, to); wr16(w + 0xeb, from);
    for(y = 0; y < 0x20; y++) w[to + y] = w[from + y];
}
/* As cores de `to` caminham ate as de `from`, um passo a cada `pace` quadros. */
static void colors_fade(uint8_t *w, unsigned to, unsigned from, uint8_t pace){
    unsigned x;
    wr16(w + 0xe7, to); wr16(w + 0xeb, from); x = task_add(w, 0, 0x735a);
    w[0x3901 + x] = pace; wr16(X(x), to); wr16(Y(x), from);
}
/* Animacao: tres bytes por quadro, a peca e o tempo; FE para, FF recomeca. */
static void frames_start(uint8_t *w, unsigned x){ FRAME(x) = 0; wr16(w + 0xeb, rd16(FRAMES(x))); TIME(x) = w[rd16(FRAMES(x)) + 2]; }
static void frames_step(uint8_t *w){
    unsigned x = SELF, list = rd16(FRAMES(x));
    wr16(w + 0xeb, list);
    while(TIME(x) != 0xfe){
        if(TIME(x) == 0xff) FRAME(x) = 0; else if(!TIME(x)) FRAME(x) = (uint8_t)(FRAME(x) + 3); else { TIME(x)--; return; }
        TIME(x) = w[list + (uint8_t)(FRAME(x) + 2)];
    }
}
static unsigned frame_piece(const uint8_t *w, unsigned x){ return rd16(w + rd16(w + 0xeb) + FRAME(x)); }
static void sprite_draw(uint8_t *w){
    unsigned x = SELF, at = frame_piece(w, x);
    wr16(w + 0xe7, at);
    if(!w[0x21]) return;
    w[0xe6] = w[at++];
    if(!w[0xe6]) return;
    for(;; at += 4){
        uint8_t v = w[at], look = w[at + 3];
        if(v & 0x80) w[0x24] = (uint8_t)(w[0x24] + w[0x768b + w[0x23]]);   /* peca grande */
        w[rd16(w + 0x0c)] = w[0x24];
        w[0xe0] = v & 0x7f;
        if(w[0x3a01 + x] & 1){ w[0xe1] = 0; wr16(w + 0xe0, w[0xe0] - rd16(w + 0x25)); }
        w[0xe0] = (uint8_t)(w[0xe0] + X(x)[1]);
        w[0xe1] = (uint8_t)(w[at + 1] + Y(x)[1]); w[0xe2] = w[at + 2];
        if(w[0x3a01 + x] & 2) look |= 0x40;
        w[0xe3] = (uint8_t)(look + w[0x3c00 + x]);
        if(--w[0x23] & 0x80){ w[0x23] = 3; w[0x24] = 0; add16(w + 0x0c, 1); }
        memcpy(w + rd16(w + 0x0a), w + 0xe0, 4); add16(w + 0x0a, 4);
        if(!--w[0x21] || !--w[0xe6]) return;
    }
}
static void sprite_step(uint8_t *w){ frames_step(w); sprite_draw(w); }
static void sprite_move(uint8_t *w, unsigned x){ add16(X(x), rd16(DX(x))); add16(Y(x), rd16(DY(x))); }

static void channel_step(uint8_t *w, unsigned at, unsigned mask, unsigned shift){
    unsigned one = 1u << shift, now = rd16(w + 0xe7) & mask, goal = rd16(w + 0xe9) & mask;
    if(goal < now) now -= one; else if(goal > now && (goal - now) >> shift >= rd16(w + 0xf1)) now += one;
    wr16(w + at, now);
}
static unsigned fade_task(uint8_t *w, unsigned x){
    unsigned y;
    if(!STATE(x)){ wr16(WAIT(x), 0x1f); STATE(x)++; return 1; }
    if(!*PACE(x)){
        *PACE(x) = PACE(x)[1];
        wr16(w + 0xe0, rd16(X(x))); wr16(w + 0xe3, rd16(Y(x))); wr16(w + 0xf1, rd16(WAIT(x)));
        for(y = 0; y < 0x20; y += 2){
            memcpy(w + 0xe7, w + rd16(w + 0xe0) + y, 2); memcpy(w + 0xe9, w + rd16(w + 0xe3) + y, 2);
            channel_step(w, 0xeb, 0x1f, 0); channel_step(w, 0xed, 0x3e0, 5); channel_step(w, 0xef, 0x7c00, 10);
            wr16(w + 0xe7, rd16(w + 0xeb) | rd16(w + 0xed) | rd16(w + 0xef)); memcpy(w + rd16(w + 0xe0) + y, w + 0xe7, 2);
        }
        if(!*WAIT(x) || !--*WAIT(x)) return 0;
    }
    --*PACE(x); return 1;
}
/* Um boneco que anda em linha reta ate $33 mandar parar. */
static unsigned drift_task(uint8_t *w, unsigned x){
    if(!STATE(x)){ STATE(x)++; frames_start(w, x); }
    if(w[0x33] & 0x40) return 0;
    sprite_move(w, x); sprite_step(w); return 1;
}
/* Ondas: a largura de cada linha segue a tabela de senos do jogo. */
static unsigned wave_task(uint8_t *w, const uint8_t *rom, unsigned x, int first){
    unsigned y;
    if(!STATE(x)){ STATE(x)++; if(first) DX(x)[1] = 0; else *PACE(x) = 0; }
    if(w[0x33] & 0x80) return 0;
    DY(x)[1] = first ? 0 : 0x10;
    for(y = 0; y < 0xc0; y += 4){
        int v = rom[WAVE + (uint8_t)(DX(x)[1] + DY(x)[1])]; unsigned r;
        if(v & 0x80) v -= 0x100;
        r = ((uint32_t)(v * (first ? 8 : 10)) >> 8) & 0xffff;
        if(first) wr16(w + 0x4180 + y, r); else { wr16(w + 0x4500 + y, r); wr16(w + 0x4502 + y, r); }
        DY(x)[1] = (uint8_t)(DY(x)[1] + 4);
    }
    ++DX(x)[1]; return 1;
}
/* O desenho do titulo se abre linha a linha. */
static void lines_open(uint8_t *w, unsigned count){
    unsigned y, step = count ? 0x4000 / count : 0xffff;
    w[0xf2] = w[0xe2] = 0; wr16(w + 0xe9, 0); wr16(w + 0xe7, step);
    for(y = 0xfc; y; y -= 4){
        wr16(w + 0x3dfa + y, count < w[0xe2] ? 0x100u : 0u - (uint8_t)(w[0xea] - w[0xe2]));
        add16(w + 0xe9, step); w[0xe2]++;
    }
}
static unsigned lines_task(uint8_t *w, unsigned x){
    if(!STATE(x)){ STATE(x)++; *PACE(x) = 1; }
    if(!(COUNT & 1)) return 1;
    if(*PACE(x) == 0x40) return 0;
    lines_open(w, *PACE(x)); ++*PACE(x); return 1;
}
/* O fundo do titulo sobe, e as linhas novas do desenho chegam aos poucos. */
static unsigned climb_task(uint8_t *w, unsigned x){
    unsigned at;
    if(!STATE(x)){ wr16(w + 0x10, 0xffff); wr16(w + 0x0e, 0x40); w[0x14] = 0x7f; wr16(w + 0x27, 1); STATE(x)++; }
    if(COUNT & 3) return 1;
    at = rd16(w + 0x27);
    if(at == 0x11f){ wr16(w + 0x10, 0xffff); return 0; }
    if(at < 0x100 && !(at & 7)){ unsigned row = (at - 8) & 0xfff8; wr16(w + 0x12, (row << 3) + 0x23c0); wr16(w + 0x10, row << 2); }
    add16(w + 0x27, 1); return 1;
}
static unsigned dim_task(uint8_t *w, unsigned x){
    if(!STATE(x)){ STATE(x)++; X(x)[1] = 15; }
    if(!rd16(w + 0x15)){ w[0x32] = 0x80; return 0; }
    w[0x32] = X(x)[1]--; return 1;
}
/* Relampagos: o ceu pisca em horas sorteadas, com um raio. */
static unsigned storm_task(uint8_t *w, const uint8_t *rom, unsigned x){
    if(STATE(x) == 1){
        if(*WAIT(x)){
            if(*WAIT(x) == 1){ task_add(w, 2, 0x56f9); w[0x36]++; }
            --*WAIT(x); return 1;
        }
        if(TIME(x) == 0xfe) STATE(x)++;
        { unsigned to = rd16(DX(x) + 1); frames_step(w); colors_set(w, to, frame_piece(w, x)); }
        return 1;
    }
    if(!STATE(x)){ STATE(x)++; *WAIT(x) = 0x80; } else { *WAIT(x) = noise(w, rom); STATE(x) = 1; }
    wr16(FRAMES(x), 0x563e); frames_start(w, x); return 1;
}
static unsigned bolt_task(uint8_t *w, const uint8_t *rom, unsigned x){
    if(!STATE(x)){
        unsigned kind, carry;
        STATE(x)++; kind = noise(w, rom) & 3;
        if(!kind) return 0;
        wr16(FRAMES(x), rd16(w + 0x5746 + 2 * kind));
        X(x)[1] = noise(w, rom);
        carry = noise(w, rom) & 0x7f; Y(x)[1] = (uint8_t)(carry + 0x10 + (COUNT + w[0x34] > 0xff));
        frames_start(w, x);
    }
    if(TIME(x) == 0xfe) return 0;
    sprite_step(w); return 1;
}
/* A armadura do meio, da esquerda ou da direita aproxima-se em seu tempo. */
static unsigned approach_task(uint8_t *w, unsigned x){
    unsigned who = 0x3c + PACE(x)[1];
    if(!STATE(x)){ STATE(x)++; Y(x)[1] = w[who]; *Y(x) = 0; }
    if(STATE(x) == 1){ if(*WAIT(x)) --*WAIT(x); else { STATE(x)++; *WAIT(x) = *PACE(x); } return 1; }
    if(!*WAIT(x)) return 0;
    add16(Y(x), rd16(DY(x))); w[who] = Y(x)[1]; --*WAIT(x); return 1;
}
static unsigned walk_task(uint8_t *w){
    if(!(COUNT & 3)){ add16(w + 0x41, 0xffff); add16(w + 0x27, 0xffff); }
    if(!(COUNT & 0x3f)) add16(w + 0x2b, 1);
    return 1;
}
/* As pecas de uma armadura, presas ao lugar dela e ao balanco do passo. */
static void armor_add(uint8_t *w, uint8_t who){
    unsigned y, x;
    w[0xf4] = who; w[0xf3] = (uint8_t)(who << 3);
    for(y = 0x5b45; y < 0x5b45 + 0x18; y += 4){
        x = task_add(w, 2, 0x5f7e);
        *PACE(x) = who; PACE(x)[1] = w[0xf3]; memcpy(FRAMES(x), w + y, 2); *DX(x) = 0; DX(x)[1] = w[y + 2]; DY(x)[1] = w[y + 3];
    }
}
static unsigned armor_task(uint8_t *w, unsigned x){
    unsigned v;
    if(!STATE(x)){ STATE(x)++; frames_start(w, x); TIME(x) = (uint8_t)(TIME(x) + PACE(x)[1]); }
    v = w[0x37] + DX(x)[1]; X(x)[1] = (uint8_t)(v + w[0x39 + *PACE(x)] + (v >> 8));
    v = w[0x38] + DY(x)[1]; Y(x)[1] = (uint8_t)(v + w[0x3c + *PACE(x)] + (v >> 8));
    sprite_step(w); return 1;
}
static unsigned sway_task(uint8_t *w, unsigned x){
    unsigned list;
    if(!STATE(x)){ STATE(x)++; wr16(FRAMES(x), 0x6027); TIME(x) = 8; FRAME(x) = 0; }
    list = rd16(FRAMES(x)); wr16(w + 0xeb, list);
    while(!TIME(x) || TIME(x) == 0xff){ FRAME(x) = TIME(x) ? 0 : (uint8_t)(FRAME(x) + 2); TIME(x) = w[list + FRAME(x) + 1]; }
    TIME(x)--; w[0x38] = w[list + FRAME(x)]; return 1;
}
/* As luzes piscam: um quadro com uma lista de cores, um com a outra. */
static unsigned blink_task(uint8_t *w){ colors_set(w, 0x30e0, COUNT & 1 ? 0x6498 : 0x7c43); return 1; }
static void credit_write(uint8_t *w){
    unsigned at = rd16(w + 0xe7), to = rd16(w + at), x = 0, i; uint8_t look, c, lines;
    at += 2; look = w[0x43] = w[at++]; lines = w[at++]; wr16(w + 0xe7, rd16(w + 0xe7) + 2);
    for(i = 0; i < 4; i++) w[0x5c02 + 3 * i] = (uint8_t)~w[0x5f07 + (uint8_t)(4 * lines) + i];
    for(; (c = w[at]) != 0; at++){
        if(c >= 0xfe){ unsigned down = c == 0xfe ? 0x80 : 0x40; wr16(w + 0xe0, down); to += down; x = 0; }
        else { w[to + x++] = c; w[to + x++] = look; }
    }
    wr16(w + 0xeb, to);
}
static unsigned credits_task(uint8_t *w, unsigned x){
    if(!STATE(x)){ STATE(x)++; wr16(FRAMES(x), 0x5d47); frames_start(w, x); }
    if(TIME(x) == 1) colors_fade(w, 0x3000, 0x6400, 1);
    if(TIME(x) == 0x20) colors_fade(w, 0x3000, 0x7465, 1);
    if(TIME(x) == 0xfe) return 0;
    frames_step(w); wr16(w + 0xe7, frame_piece(w, x)); credit_write(w); return 1;
}
static unsigned snow_task(uint8_t *w, const uint8_t *rom){
    if(w[0x1f] < 0x77){
        unsigned x, r;
        w[0x33] &= 0xbf; x = task_add(w, 0, 0x76db);
        memcpy(FRAMES(x), w + 0x5f6e + 2 * (COUNT & 7), 2);
        r = noise(w, rom); X(x)[1] = (uint8_t)r; DY(x)[1] = (uint8_t)((r & 15) + 1);
        r = noise(w, rom); Y(x)[1] = *DY(x) = (uint8_t)r; DX(x)[1] = *DX(x) = (uint8_t)((r & 3) + 1);
    }
    return 1;
}
/* A luz da ilha: vermelho, verde e azul sobem ate o seu limite. */
static unsigned glow_task(uint8_t *w, unsigned x){
    if(!STATE(x)){ STATE(x)++; out(0x2130, 0x80); out(0x2131, 0x57); out(0x212c, 0x17); out(0x212d, 0x17); X(x)[1] = 0x88; X(x)[2] = 0x20; Y(x)[1] = 0x42; *WAIT(x) = 0x20; }
    if(!*WAIT(x)){
        if(X(x)[1] < 0x97) out(0x2132, X(x)[1]++);
        if(X(x)[2] < 0x8f) out(0x2132, X(x)[2]++);
        if(Y(x)[1] < 0x91) out(0x2132, Y(x)[1]++);
        *WAIT(x) = 0x20;
    }
    --*WAIT(x); return 1;
}
static unsigned rise_task(uint8_t *w){
    unsigned by = SCENE == 4 ? 2 : SCENE == 3 || !(COUNT & 1);
    add16(w + 0x44, by); add16(w + 0x4a, by);
    if(!(COUNT & 7)) add16(w + 0x27, 1);
    return 1;
}
/* As rachas: uma peca nova a cada 16 quadros, ate a decima. */
static unsigned crack_task(uint8_t *w, unsigned x){
    if(!STATE(x)) STATE(x)++;
    if(!*WAIT(x)){
        unsigned at = rd16(PACE(x)), n = task_add(w, 0, 0x76db);
        wr16(FRAMES(n), 0x7119); X(n)[1] = w[0x6ee9 + at]; Y(n)[1] = w[0x6eea + at]; at += 2;
        if(at == 0x14){ colors_set(w, 0x3180, 0x719d); return 0; }
        wr16(PACE(x), at); *WAIT(x) = 0x10;
    }
    --*WAIT(x); return 1;
}
static unsigned land_task(uint8_t *w, unsigned x){
    if(!STATE(x)){ STATE(x)++; frames_start(w, x); wr16(PACE(x), 0x294); }
    if(rd16(PACE(x))){
        if(!rd16(WAIT(x))) sprite_move(w, x);
        add16(PACE(x), 0xffff); if(rd16(WAIT(x))) add16(WAIT(x), 0xffff);
    }
    sprite_step(w); return 1;
}
static unsigned burst_task(uint8_t *w, unsigned x){
    if(!STATE(x)){ STATE(x)++; frames_start(w, x); }
    if(TIME(x) == 0xfe) return 0;
    sprite_step(w); return 1;
}
static unsigned task(uint8_t *w, const uint8_t *rom, unsigned x){
    switch(rd16(w + 0x1b)){
    case 0x53c5: return wave_task(w, rom, x, 1);
    case 0x5431: return wave_task(w, rom, x, 0);
    case 0x54af: return lines_task(w, x);
    case 0x5539: return climb_task(w, x);
    case 0x55a0: return dim_task(w, x);
    case 0x55c8: return storm_task(w, rom, x);
    case 0x56f9: return bolt_task(w, rom, x);
    case 0x5a92: return approach_task(w, x);
    case 0x5aed: return walk_task(w);
    case 0x5cc6: return blink_task(w);
    case 0x5ce2: return credits_task(w, x);
    case 0x5f27: return snow_task(w, rom);
    case 0x5f7e: return armor_task(w, x);
    case 0x5fc0: return sway_task(w, x);
    case 0x6b18: return glow_task(w, x);
    case 0x6b8c: return rise_task(w);
    case 0x6e8a: return crack_task(w, x);
    case 0x6efd: return land_task(w, x);
    case 0x705a: return burst_task(w, x);
    case 0x735a: return fade_task(w, x);
    case 0x76db: return drift_task(w, x);
    }
    return 0;
}
static void tasks_run(uint8_t *w, const uint8_t *rom){
    unsigned x, y;
    wr16(w + 0x0a, 0x300); wr16(w + 0x0c, 0x500); w[0x23] = 3; w[0x24] = 0; wr16(w + 0x21, 0x80);
    for(x = 0; x < 0x100; x += 2){
        if(!rd16(TASK(x))) continue;
        wr16(w + 0x1d, x); memcpy(w + 0x1b, TASK(x), 2);
        if(task(w, rom, x)) continue;
        wr16(TASK(x), 0); wr16(w + 0x3a00 + x, 0); wr16(w + 0x3c00 + x, 0); wr16(PACE(x), 0); add16(w + 0x1f, 0xffff);
    }
    for(y = rd16(w + 0x21), x = 0x1fc; y; y--, x -= 4) wr16(w + 0x300 + x, 0xe001);   /* esconde o resto */
}
/* `late`: a conta de um quadro nao cabe num quadro do console, e a tela so muda a cada dois. */
static void frame(uint8_t *w, const uint8_t *rom, int late){ tasks_run(w, rom); if(late) mg_hw_wait_late(); wait_frame(w); }
static void screen_run(uint8_t *w, const uint8_t *rom, const Scene *scenes, int skip, int late){
    while(!(SCENE & 0x80)){
        scenes[SCENE](w, rom);
        if(skip && w[6] & 0x80){ w[0x200] = 0xff; break; }                 /* botao A: pula a tela */
        frame(w, rom, late);
    }
    wr16(w + 0x15, 15); task_add(w, 0, 0x55a0);
    while(rd16(w + 0x15)) frame(w, rom, late);
}
/* Passou o tempo da cena? Entao comeca a proxima, com tantos quadros. */
static int time_over(const uint8_t *w){ return !rd16(w + 0x15); }
static int next_scene(uint8_t *w, unsigned frames){ if(!time_over(w)) return 0; SCENE++; wr16(w + 0x15, frames); return 1; }
static void colors_black(uint8_t *w, const uint16_t *list, unsigned n){ while(n--) colors_set(w, *list++, 0x7465); }
static void finish(uint8_t *w, const uint8_t *rom){ (void)rom; SCENE = 0xff; w[0x200] = 0; }

/* ---- o titulo ---- */
static void clouds_add(uint8_t *w){
    unsigned i, x;
    for(i = 0; i < 2; i++){ x = task_add(w, 0, 0x76db); wr16(FRAMES(x), 0x7a5c + 3 * i); X(x)[1] = i ? 0x90 : 0x40; Y(x)[1] = 0xa0; }
}
static void logo_0(uint8_t *w, const uint8_t *rom){
    static const uint16_t black[] = {0x3000, 0x3020, 0x3120};
    (void)rom; clouds_add(w); colors_black(w, black, 3);
    colors_fade(w, 0x3120, 0x7b43, 1); colors_fade(w, 0x3000, 0x7445, 1); colors_fade(w, 0x3020, 0x5135, 1);
    wr16(w + 0x25, 0x100); wr16(w + 0x15, 0x12c); SCENE++; w[0x32] = 15;
}
static void logo_1(uint8_t *w, const uint8_t *rom){ (void)rom; if(time_over(w)) SCENE = 0xff; }
static void title_0(uint8_t *w, const uint8_t *rom){
    static const uint16_t black[] = {0x30c0, 0x3040, 0x3060, 0x30e0, 0x30a0}, sky[] = {0x3040, 0x3060, 0x30c0}, colors[][2] = {{0x30c0, 0x7c03}, {0x3040, 0x7c23}, {0x3060, 0x7c23}, {0x30e0, 0x7c43}, {0x30a0, 0x7be3}};
    unsigned i; (void)rom;
    colors_set(w, 0x3120, 0x7b63); colors_set(w, 0x3140, 0x7b43); colors_set(w, 0x3000, 0x7465); colors_set(w, 0x3020, 0x7bc3); colors_black(w, black, 5);
    for(i = 0; i < 5; i++) colors_fade(w, colors[i][0], colors[i][1], 4);
    task_add(w, 1, 0x5539); wr16(w + 0x15, 60); SCENE++; w[0x32] = 15;
    for(i = 0; i < 3; i++) wr16(w + 0x3701 + task_add(w, 1, 0x55c8), sky[i]);
}
static void title_1(uint8_t *w, const uint8_t *rom){ (void)rom; if(next_scene(w, 0x443)){ w[0x1305] = 0xff; song(w, 2, 0xff); } }
static void title_2(uint8_t *w, const uint8_t *rom){                       /* liga as tres tabelas de rolagem por linha */
    static const uint8_t regs[3] = {0x0d, 0x0f, 0x11};
    static const uint16_t tables[3] = {0x78e4, 0x78eb, 0x78f2};
    unsigned i; (void)rom;
    if(!time_over(w)) return;
    for(i = 0; i < 3; i++) out((uint16_t)(0x4320 + 16 * i), 0x43);
    for(i = 0; i < 3; i++) out((uint16_t)(0x4324 + 16 * i), 0x7e);
    for(i = 0; i < 3; i++) out((uint16_t)(0x4327 + 16 * i), 0x7e);
    for(i = 0; i < 3; i++){ out((uint16_t)(0x4321 + 16 * i), regs[i]); mg_hw_out16((uint16_t)(0x4322 + 16 * i), tables[i]); }
    w[0x31] |= 0x1c; wr16(w + 0x15, 30); SCENE++;
}
static void title_3(uint8_t *w, const uint8_t *rom){
    (void)rom; if(!time_over(w)) return;
    task_add(w, 0, 0x53c5); task_add(w, 0, 0x5431); task_add(w, 0, 0x54af);
    colors_fade(w, 0x3000, 0x7b83, 2); colors_fade(w, 0x3020, 0x7ba3, 1);
    next_scene(w, 0x14a);
}
static void title_4(uint8_t *w, const uint8_t *rom){ (void)rom; next_scene(w, 0xf0); }
static void title_5(uint8_t *w, const uint8_t *rom){ (void)rom; if(next_scene(w, 0x3c0)){ clouds_add(w); colors_fade(w, 0x3120, 0x7b43, 4); } }
static void title_6(uint8_t *w, const uint8_t *rom){
    (void)rom; if(!next_scene(w, 0x100)) return;
    colors_fade(w, 0x3100, 0x7b63, 2); colors_fade(w, 0x3120, 0x7b63, 4); colors_fade(w, 0x3000, 0x7b63, 8); colors_fade(w, 0x3020, 0x7b63, 8);
}
static void title_7(uint8_t *w, const uint8_t *rom){ (void)rom; if(time_over(w)){ w[0x33] |= 0x40; next_scene(w, 1); task_add(w, 0, 0x5cc6); } }
static void title_8(uint8_t *w, const uint8_t *rom){ (void)rom; if(next_scene(w, 0x3a0)){ w[0x31] = 0; w[0x33] = 0x80; } }
static void title_9(uint8_t *w, const uint8_t *rom){ (void)rom; if(!next_scene(w, 0x1e0) && !(COUNT & 3)) add16(w + 0x27, 1); }
static void title_10(uint8_t *w, const uint8_t *rom){ (void)rom; if(time_over(w)) SCENE++; }
static void title_load(uint8_t *w, const uint8_t *rom){
    unpack(w, rom, 0xd8f000);
    video_send(w, rom, 0x7f7930, 0x200, 0x1400, 0x1900); video_send(w, rom, 0x7f7b30, 0x6b0, 0, 0x2000); video_send(w, rom, 0x7f81e0, 0x200, 0x80, 0x1100);
    video_send(w, rom, 0x7f1bc0, 0x1800, 0, 0); video_send(w, rom, 0x7f33c0, 0x4200, 0, 0x4000);
    video_send(w, rom, picture_at(rom, 0x1fdae1, 0xdfdb00), 0x2000, 0, 0x3000); video_send(w, rom, 0x7f83e0, 0x800, 0, 0x2800);
    video_fill(0x400, 0x400, 0x777); video_fill(0xc00, 0x400, 0x777);
    video_send(w, rom, 0x7f8be0, 0x200, 0x777, 0x500); video_send(w, rom, 0x7f8de0, 0x1110, 0, 0x6770); video_send(w, rom, 0x7f9ef0, 0xfb8, 0, 0x7000);
}
void mg_7e_title(uint8_t *w, const uint8_t *rom){
    static const Scene logo[] = {logo_0, logo_1}, title[] = {title_0, title_1, title_2, title_3, title_4, title_5, title_6, title_7, title_8, title_9, title_10, finish};
    program_open(w); video_reset(w); song(w, 2, 0); screen_open(w); title_load(w, rom);
    screen_run(w, rom, logo, 0, 0); SCENE = 0; wr16(w + 0x25, 0); wr16(w + 0x27, 0); tasks_reset(w); program_close();
    screen_run(w, rom, title, 1, 0); silence(w); program_close();
}

/* ---- desenhos de fundo girado (modo 7) ---- */
/* Passa `count` desenhos de 4 planos em 7F:`from` para um byte por ponto; com `tinted`, a tabela 7E:64B8 da a cor de cada um. */
static void tiles_flat(uint8_t *w, unsigned from, unsigned count, int tinted){
    unsigned x = 0, row, i; const uint8_t *p = w + 0x10000 + from;
    for(w[0xe9] = 0x7f; count; count--, p += 16){
        for(row = 0; row < 8; row++, p += 2){
            for(i = 0; i < 8; i++, x += 2){
                unsigned b = 7 - i, v = (unsigned)(p[17] >> b & 1) << 3 | (p[16] >> b & 1) << 2 | (p[1] >> b & 1) << 1 | (p[0] >> b & 1);
                if(v && tinted){ w[0xe0] = (uint8_t)v; v |= w[0x64b8 + rd16(w + 0xe4)] << 4 & 0x30; }
                w[0x1b801 + x] = (uint8_t)v;
            }
        }
        if(tinted) add16(w + 0xe4, 1);
    }
    w[0xe6] = w[0xed] = 0; wr16(w + 0xef, 0); wr16(w + 0xf1, 0); wr16(w + 0xe7, (unsigned)(p - (w + 0x10000)));
}
static unsigned map_square(uint8_t *w, unsigned at, unsigned to, unsigned rows){
    unsigned row, i;
    for(row = 0; row < rows; row++, to += 0x100) for(i = 0; i < 0x20; i++) w[0x1b800 + to + 2 * i] = w[0x10000 + at++];
    wr16(w + 0xe7, to); w[0xe0] = w[0xe1] = 0; return at;
}
static void ground_send(uint8_t *w, const uint8_t *rom, unsigned from, unsigned tint, unsigned to){
    unsigned i;
    wr16(w + 0xe4, tint); tiles_flat(w, from, 0x80, 1);
    for(i = 0; i < 0x20; i += 4) map_square(w, 0xbc0 + rd16(w + 0x62fb + i), rd16(w + 0x62fd + i), 0x20);
    video_send(w, rom, 0x7fb800, 0x4000, 0, to);
}
static void center_send(const uint8_t *w){ mg_hw_out_twice(0x211f, rd16(w + 0x3f)); mg_hw_out_twice(0x2120, rd16(w + 0x41)); }

/* ---- os creditos da abertura, na neve ---- */
static void snowfield_hdma(uint8_t *w){
    static const uint16_t list[][2] = {{0x4320, 0}, {0x4321, 0x32}, {0x4322, 0x23}, {0x4323, 0x5c}, {0x4324, 0x7e}, {0x4327, 0x7e}, {0x4330, 0}, {0x4331, 5}, {0x4332, 0x40}, {0x4333, 0x5c}, {0x4334, 0x7e}, {0x4337, 0x7e},
        {0x4340, 1}, {0x4341, 0x30}, {0x4342, 0x0e}, {0x4343, 0x5c}, {0x4344, 0x7e}, {0x4347, 0x7e}, {0x4354, 0x7e}, {0x4357, 0x7e}, {0x4350, 2}, {0x4351, 0x11}, {0x4352, 1}, {0x4353, 0x5c},
        {0x4360, 0x43}, {0x4361, 0x1b}, {0x4362, 0x15}, {0x4363, 0x5c}, {0x4364, 0x7e}, {0x4367, 0x7e}, {0x4370, 0x43}, {0x4371, 0x1d}, {0x4372, 0x1c}, {0x4373, 0x5c}, {0x4374, 0x7e}, {0x4377, 0x7e}};
    unsigned i;
    out(0x212c, 0x17); out(0x212d, 2); out(0x2132, 0xe0);
    for(i = 0; i < sizeof list / sizeof *list; i++) out(list[i][0], (uint8_t)list[i][1]);
    w[0x31] |= 0xfc;
}
static void approach_add(uint8_t *w, uint8_t who, uint8_t wait, uint8_t frames, unsigned speed){
    unsigned x = task_add(w, 0, 0x5a92);
    PACE(x)[1] = who; *WAIT(x) = wait; *PACE(x) = frames; wr16(DY(x), speed);
}
static void snow_0(uint8_t *w, const uint8_t *rom){
    static const uint16_t black[] = {0x3100, 0x3120, 0x3160, 0x3180, 0x31a0, 0x3000, 0x3020, 0x3040, 0x3060, 0x30e0},
        colors[][3] = {{0x3120, 0x6490, 1}, {0x3160, 0x6490, 2}, {0x3180, 0x6490, 4}, {0x31a0, 0x6490, 6}, {0x3100, 0x6470, 3}, {0x3020, 0x6410, 2}, {0x3040, 0x6430, 2}, {0x3060, 0x6450, 2}, {0x30e0, 0x7c43, 4}};
    static const uint8_t places[6] = {0x68, 0x48, 0x78, 0xc0, 0x80, 0x90};
    unsigned i;
    wr16(w + 0x3f, 0x100); wr16(w + 0x41, 0x80); wr16(w + 0x25, 0x80); wr16(w + 0x27, 0); w[0x72] = w[0x73] = w[0x74] = 0;   /* a camera do chao girado */
    wr16(w + 0x87, 0xe0); wr16(w + 0x8b, 0x4000); wr16(w + 0x8d, 0); wr16(w + 0x8f, 0xffff); memset(w + 0x4400, 0, 0x280);
    wr16(w + 0x10, 0x7440); wr16(w + 0x12, 0x4400); w[0x14] = 0x7e; wr16(w + 0x0e, 0x280);
    snowfield_hdma(w);
    mg_ee_field_keep(w); mg_ee_view_straight(w, rom);
    for(i = 0; i < 0x1c0; i += 2){
        memcpy(w + 0x3d00 + 2 * i, w + 0x300 + i, 2); memcpy(w + 0x4080 + 2 * i, w + 0x680 + i, 2);
        memcpy(w + 0x3d02 + 2 * i, w + 0x4c0 + i, 2); memcpy(w + 0x4082 + 2 * i, w + 0x840 + i, 2);
    }
    tasks_reset(w); colors_black(w, black, 10);
    memcpy(w + 0x39, places, 6); wr16(w + 0x29, 0); wr16(w + 0x2b, 0x38); w[0x37] = w[0x38] = 0;
    task_add(w, 0, 0x5fc0); for(i = 0; i < 3; i++) armor_add(w, (uint8_t)i);
    for(i = 0; i < 9; i++) colors_fade(w, colors[i][0], colors[i][1], (uint8_t)colors[i][2]);
    task_add(w, 0, 0x5f27); task_add(w, 0, 0x5aed);
    approach_add(w, 0, 1, 0x5a, 0xffa0); approach_add(w, 1, 10, 0x28, 0xff60); approach_add(w, 2, 7, 0x2d, 0xff80);
    SCENE++; w[0x32] = 1; wait_frame(w); wr16(w + 0x15, 0xca); w[0x32] = 15;
}
static void snow_1(uint8_t *w, const uint8_t *rom){ (void)rom; if(next_scene(w, 0xce4)){ task_add(w, 0, 0x5ce2); task_add(w, 0, 0x5cc6); } center_send(w); }
static void snow_2(uint8_t *w, const uint8_t *rom){ (void)rom; if(time_over(w)) SCENE++; center_send(w); }
void mg_7e_credits(uint8_t *w, const uint8_t *rom){
    static const Scene scenes[] = {snow_0, snow_1, snow_2, finish};
    static const uint8_t video[][2] = {{0x05, 7}, {0x07, 0x78}, {0x08, 0x7c}, {0x09, 0x74}, {0x0a, 0x74}, {0x0b, 0x22}, {0x0c, 0x77}, {0x1a, 0}};
    program_open(w); video_reset(w); out(0x2101, 3); mg_hw_out16(0x2102, rd16(w)); out_list(video, 8);
    song(w, 4, 0xff); screen_open(w);
    unpack(w, rom, 0xd8f000); copy(w, rom, 0x7f0940, 0xb000, 0x400);
    video_send(w, rom, 0x7f0000, 0x940, 0, 0x6400); video_send(w, rom, 0x7f53c0, 0x2200, 0, 0x4000); video_send(w, rom, 0x7f23c0, 0x800, 0x2000, 0x7c00);
    video_fill(0x7c00, 0x220, 0x3e87); video_send(w, rom, 0x7f75c0, 0x370, 0, 0x7000);
    copy(w, rom, picture_at(rom, 0x1fda66, 0xdfdb00), 0x9800, 0x800); copy(w, rom, picture_at(rom, 0x1fda5d, 0xdfe300), 0xa000, 0x800); copy(w, rom, picture_at(rom, 0x1fda60, 0xdfdb00), 0xa800, 0x800);
    ground_send(w, rom, 0x9800, 0, 0); ground_send(w, rom, 0xa800, 0x80, 0x2000);
    screen_run(w, rom, scenes, 1, 1); mg_ee_field_restore(w); silence(w); program_close();
}

/* ---- a ilha que sobe ---- */
static void matrix_send(const uint8_t *w){ unsigned i; center_send(w); for(i = 0; i < 4; i++) mg_hw_out_twice((uint16_t)(0x211b + i), rd16(w + 0x44 + 2 * i)); }
static void island_0(uint8_t *w, const uint8_t *rom){
    (void)rom;
    wr16(w + 0x3f, 0x40); wr16(w + 0x41, 0x20); wr16(w + 0x25, 0xffa0); wr16(w + 0x27, 0xffc0); wr16(w + 0x46, 0); wr16(w + 0x48, 0); wr16(w + 0x44, 1); wr16(w + 0x4a, 1);
    colors_set(w, 0x3100, 0x7465); colors_set(w, 0x3000, 0x7465); colors_fade(w, 0x3100, 0x6cd2, 2); colors_fade(w, 0x3000, 0x6cd2, 2);
    task_add(w, 0, 0x6b8c); SCENE++; w[0x32] = 15; wr16(w + 0x15, 16);
}
static void island_1(uint8_t *w, const uint8_t *rom){ (void)rom; if(next_scene(w, 0x258)) task_add(w, 0, 0x6b18); matrix_send(w); }
static void island_2(uint8_t *w, const uint8_t *rom){ (void)rom; next_scene(w, 60); matrix_send(w); }
static void island_3(uint8_t *w, const uint8_t *rom){ (void)rom; next_scene(w, 1); matrix_send(w); }
static void island_4(uint8_t *w, const uint8_t *rom){ (void)rom; if(time_over(w)) SCENE++; matrix_send(w); }
void mg_7e_island(uint8_t *w, const uint8_t *rom){
    static const Scene scenes[] = {island_0, island_1, island_2, island_3, island_4, finish};
    unsigned x;
    program_open(w); video_reset(w); out(0x2101, 3); mg_hw_out16(0x2102, rd16(w)); out(0x2105, 7); out(0x211a, 0x80); screen_open(w);
    unpack(w, rom, 0xd94e96); copy(w, rom, 0x7f0000, 0x9800, 0x7c0); tiles_flat(w, 0x9800, 0x40, 0);
    for(x = 0; x < 0x2000; x += 2) w[0x1b800 + x] = 0;
    map_square(w, 0x7c0, 0, 10); video_send(w, rom, 0x7fb800, 0x2000, 0, 0);
    screen_run(w, rom, scenes, 0, 0); program_close();
}

/* ---- o mundo que se parte ---- */
/* Sorteio com o resto da conta anterior (`carry`), como no original. */
static uint8_t noise_twice(uint8_t *w, const uint8_t *rom, unsigned *carry){
    unsigned v;
    w[0x34]++; w[0x35] = rom[NOISE + w[0x34]]; v = rom[NOISE + w[0x35]] + w[0x35] + *carry;
    *carry = v >> 8; return (uint8_t)v;
}
static void ruin_bursts(uint8_t *w, const uint8_t *rom){
    unsigned x, carry = 0, at;
    if(!(noise_twice(w, rom, &carry) & 7)){
        x = task_add(w, 0, 0x705a); wr16(FRAMES(x), 0x70da); carry = 0;
        at = noise_twice(w, rom, &carry) & 0x3f; X(x)[1] = (uint8_t)(at + 0x68 + carry); carry = 0;
        at = noise_twice(w, rom, &carry) & 0x3f; Y(x)[1] = (uint8_t)(at + 0x98 + carry); carry = 0;
    }
    if(!(noise_twice(w, rom, &carry) & 0x1f)){
        x = task_add(w, 0, 0x705a); wr16(FRAMES(x), 0x70f6); carry = 0;
        at = 0x6f7b + 2 * (noise_twice(w, rom, &carry) & 3); X(x)[1] = w[at]; Y(x)[1] = w[at + 1];
    }
}
static void land_add(uint8_t *w, unsigned frames, unsigned dx, unsigned dy, uint8_t left, uint8_t top){
    unsigned x = task_add(w, 2, 0x6efd);
    wr16(FRAMES(x), frames); wr16(DY(x), dy); wr16(DX(x), dx); wr16(WAIT(x), 0x168); X(x)[1] = left; Y(x)[1] = top;
}
static void ruin_colors(uint8_t *w, int dark, uint8_t pace){
    static const uint16_t colors[3][2] = {{0x3000, 0x717d}, {0x3180, 0x71bd}, {0x31a0, 0x71dd}};
    unsigned i;
    for(i = 0; i < 3; i++) colors_fade(w, colors[i][0], dark ? 0x7465 : colors[i][1], pace);
}
static void ruin_0(uint8_t *w, const uint8_t *rom){
    static const uint16_t black[] = {0x3000, 0x3180, 0x31a0};
    (void)rom; w[0x34] = 0; w[0x35] = 0x80; colors_black(w, black, 3); ruin_colors(w, 0, 4);
    land_add(w, 0x707a, 4, 0xfffc, 0x72, 0x80); land_add(w, 0x70a6, 0xfffe, 4, 0x50, 0xa0);
    SCENE++; w[0x32] = 15; wr16(w + 0x15, 0xb4);
}
static void ruin_1(uint8_t *w, const uint8_t *rom){ if(next_scene(w, 0x438)) task_add(w, 0, 0x6e8a); ruin_bursts(w, rom); }
static void ruin_2(uint8_t *w, const uint8_t *rom){ if(next_scene(w, 0xb4)) ruin_colors(w, 1, 8); ruin_bursts(w, rom); }
static void ruin_3(uint8_t *w, const uint8_t *rom){ if(time_over(w)) SCENE++; ruin_bursts(w, rom); }
void mg_7e_ruin(uint8_t *w, const uint8_t *rom){
    static const Scene scenes[] = {ruin_0, ruin_1, ruin_2, ruin_3, finish};
    static const uint8_t video[][2] = {{0x01, 3}, {0x30, 0x82}, {0x31, 0x50}, {0x2c, 0x17}, {0x2d, 1}, {0x32, 0xe0}};
    program_open(w); video_reset(w); out_list(video, 6); screen_open(w);
    unpack(w, rom, 0xece900); video_send(w, rom, 0x7f0000, 0xfe0, 0, 0x3000); video_send(w, rom, 0x7f0fe0, 0x700, 0, 0); video_send(w, rom, 0x7f16e0, 0xde0, 0, 0x6000);
    screen_run(w, rom, scenes, 0, 0); program_close();
}
void mg_c2_screen_title(uint8_t *w, const uint8_t *rom){ mg_c1_extra_load(w, rom); mg_7e_title(w, rom); }
void mg_c2_screen_credits(uint8_t *w, const uint8_t *rom){ mg_c1_extra_load(w, rom); mg_7e_credits(w, rom); }
void mg_c2_screen_island(uint8_t *w, const uint8_t *rom){ mg_c1_extra_load(w, rom); mg_7e_island(w, rom); }
void mg_c2_screen_ruin(uint8_t *w, const uint8_t *rom){ mg_c1_extra_load(w, rom); mg_7e_ruin(w, rom); }
