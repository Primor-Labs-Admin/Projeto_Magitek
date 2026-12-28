/* "The End" (E5:F400 a FE16): estrelas que vem na direcao da tela, em quatro
 * grupos que se revezam a cada quadro, as cores que correm por dentro das
 * letras e as duas legendas que acendem no compasso da musica. As variaveis
 * ficam na pagina $0500. */
#include "magitek_e5.h"
#include "magitek_hw.h"
#define V(o) w[0x500 + (o)]
#define COLORS_LETTERS 0x09ff80u
#define COLORS_WORDS 0x09ff60u
#define NOISE 0x00fd00u                                                    /* os numeros sorteados do jogo */

static unsigned rd16(const uint8_t *p){ return p[0] | (unsigned)p[1] << 8; }
static void out(uint16_t reg, uint8_t v){ mg_hw_out(reg, v); }

/* Uma estrela nova perto do centro: lugar, passo nos dois eixos e passo de aproximacao. */
static void star_new(uint8_t *w, const uint8_t *rom, unsigned y){
    uint8_t v, step, both;
    v = rom[NOISE + rd16(w + 0x500)]; V(0)++;
    V(2) = v; w[0xcfc + y] = v & 7; w[0x17fc + y] = (uint8_t)((v & 0x3f) + 0x60); both = v & 7;
    v = rom[NOISE + rd16(w + 0x502)]; V(2) = v;
    step = v & 7 ? v & 7 : 1; w[0xcfd + y] = step; both |= step;
    V(0x24) = w[0xcfc + y]; V(0x25) = both;
    w[0x17fd + y] = (uint8_t)((v & 0x1f) + 0x60);
    v = rom[NOISE + rd16(w + 0x502)] & 0x3f; w[0xafe + y] = v;
    step = v & 15 ? v & 15 : 1; w[0xcfe + y] = step;
    if(both >= 4 && step < 7){ w[0xcfe + y] = (uint8_t)(step << 1); w[0xafe + y] >>= 1; }
    w[0x17fe + y] = 0x1f; w[0x17ff + y] = 0x38; w[0xcff + y] = 0;
}
/* As que sairam da tela renascem. */
static void stars_refill(uint8_t *w, const uint8_t *rom){
    unsigned y;
    for(y = 0x200; y; y -= 4) if(w[0xcfc + y] & 0x80) star_new(w, rom, y);
}
/* Mais perto, mais depressa: a cada fase o passo cresce pela metade. */
static void star_faster(uint8_t *w, unsigned s, uint8_t phase){
    unsigned i;
    if(w[0xcff + s] == phase) return;
    w[0xcff + s] = phase;
    for(i = 0; i < 2; i++){ uint8_t v = w[0xcfc + i + s]; w[0xcfc + i + s] = (uint8_t)(v + (v >> 1) + (v & 1)); }
}
/* Afasta um eixo do centro; falso quando saiu da tela. */
static int star_axis(uint8_t *at, uint8_t step, uint8_t middle, unsigned end){
    unsigned v = *at;
    if(v < middle){ if(v < step) return 0; v -= step; }
    else { v += step; if(v >= end) return 0; }
    *at = (uint8_t)v; return 1;
}
static void stars_move(uint8_t *w, unsigned group){
    unsigned y;
    for(y = 0x80; y; y -= 4){
        unsigned s = group * 0x80 + y, near;
        if(!star_axis(w + 0x17fc + s, w[0xcfc + s], 0x80, 0x100) || !star_axis(w + 0x17fd + s, w[0xcfd + s], 0x70, 0xe0)){ w[0xcfc + s] = 0xff; continue; }
        near = w[0xafe + s] + w[0xcfe + s]; if(near > 0xff) near = 0xff;
        w[0xafe + s] = (uint8_t)near;
        if(near < 0x40) continue;
        if(near >= 0xf0) star_faster(w, s, 2); else if(near >= 0xc0) star_faster(w, s, 1);
        w[0x17fe + s] = near < 0xc0 ? 0x0f : near < 0xf0 ? 0x0e : 0x0d;
    }
}
/* A tabela que troca a cor das letras linha a linha, a partir da volta `turn`. */
static void rainbow(uint8_t *w, const uint8_t *rom, uint8_t turn){
    unsigned i;
    w[0x1c00] = 0x50; w[0x1c01] = w[0x1c02] = 0; w[0x1c03] = 0xc0;
    V(4) = (uint8_t)(turn << 1); V(5) = 0;
    for(i = 0; i < 0x40; i++) w[0x1c04 + i] = rom[0x25fe1eu + V(4) + i];
    w[0x1c44] = 0;
}
static void dma(uint8_t mode, uint8_t to, unsigned from, uint8_t bank, unsigned size, int whole){
    out(0x4300, mode); out(0x4301, to); mg_hw_out16(0x4302, from); out(0x4304, bank); out(0x4305, (uint8_t)size); out(0x4306, (uint8_t)(size >> 8));
    if(whole) out(0x4307, 0);
    out(0x420b, 1);
}
static void hdma(uint16_t channel, uint8_t mode, uint8_t to, unsigned table){
    out(channel, mode); out(channel + 1, to); mg_hw_out16((uint16_t)(channel + 2), table); out(channel + 4, 0); out(channel + 7, 0);
}
void mg_e5_interrupt(uint8_t *w, const uint8_t *rom){
    out(0x420c, 0); out(0x2102, 0); out(0x2103, 0);
    dma(0, 4, 0x1800, 0, 0x220, 1);
    out(0x2121, 0xc0); dma(0, 0x22, 0x980, 0, 0x20, 1);
    out(0x2121, 0x30); dma(0, 0x22, 0x9a0, 0, 0x20, 1);
    V(4) = (uint8_t)((V(0x3e) & 3) << 1); V(5) = 0;
    stars_move(w, V(0x3e) & 3); V(0x3e)++;
    V(0x38)++;
    if(!--V(0x3c)){
        V(0x3c) = 6; rainbow(w, rom, V(0x3a));
        V(0x3a) = V(0x3a) + 1 < 12 ? V(0x3a) + 1 : 0;
    }
    hdma(0x4370, 1, 0x26, 0x1b00); hdma(0x4360, 1, 0x28, 0x1b00); hdma(0x4350, 2, 0x10, 0x1c00);
    out(0x420c, 0xe0);
}
static void wait_frame(uint8_t *w, const uint8_t *rom){ while(!V(0x38)){ mg_hw_wait(); mg_e5_interrupt(w, rom); } }
void mg_e5_frame(uint8_t *w, const uint8_t *rom){ wait_frame(w, rom); V(0x38) = 0; stars_refill(w, rom); }

/* O quanto cada cor acende por quadro, em fracoes: `shift` diz em quantos quadros chega. */
static void fade_start(uint8_t *w, const uint8_t *rom, unsigned colors, unsigned level, unsigned step, unsigned shown, unsigned shift){
    unsigned i, j;
    for(i = 0; i < 16; i++){
        unsigned c = rd16(rom + colors + 2 * i), y = 6 * i;
        V(0x24) = (uint8_t)(c >> 2);
        w[step + y] = (uint8_t)((c & 0x1f) << shift);
        w[step + 2 + y] = (uint8_t)((c >> 5 & 0x1f) << shift);
        w[step + 4 + y] = (uint8_t)(c >> 10 << shift);
        for(j = 0; j < 6; j++) w[level + y + j] = 0;
        w[shown + 2 * i] = w[shown + 2 * i + 1] = 0;
    }
}
static uint8_t brighter(uint8_t *level, uint8_t step){
    unsigned v = level[0] + step; level[0] = (uint8_t)v; level[1] = (uint8_t)(level[1] + (v >> 8)); return level[1];
}
static void fade_step(uint8_t *w, unsigned level, unsigned step, unsigned shown){
    unsigned i;
    for(i = 0; i < 16; i++){
        unsigned y = 6 * i; uint8_t r = brighter(w + level + y, w[step + y]), b = brighter(w + level + 4 + y, w[step + 4 + y]), g = brighter(w + level + 2 + y, w[step + 2 + y]);
        V(0x28) = r; w[shown + 2 * i] = (uint8_t)(g << 5 | r); w[shown + 2 * i + 1] = (uint8_t)(b << 2 | (g >> 3 & 3));
    }
}
static void fade(uint8_t *w, const uint8_t *rom, uint8_t frames, unsigned level, unsigned step, unsigned shown){
    for(V(0x44) = frames; V(0x44); V(0x44)--){ wait_frame(w, rom); V(0x38) = 0; fade_step(w, level, step, shown); stars_refill(w, rom); }
}
static void tiles_row(unsigned at, uint8_t first, unsigned count, unsigned each, uint8_t look){
    unsigned i;
    mg_hw_out16(0x2116, at);
    for(i = 0; i < count; i++){ out(0x2118, (uint8_t)(first + each * i)); out(0x2119, look); }
}
static void sound(uint8_t *w, uint8_t a, uint8_t b, uint8_t c){ w[0x1300] = a; w[0x1301] = b; w[0x1302] = c; mg_hw_out(MG_HW_SOUND, a); }

static void screen_setup(void){
    static const uint8_t first[][2] = {{0x01, 0}, {0x05, 1}, {0x06, 0}, {0x07, 0x40}, {0x08, 0x50}, {0x09, 0x60}, {0x0a, 0x60}, {0x0b, 0}, {0x0c, 0},
        {0x0d, 0xb6}, {0x0d, 0}, {0x0e, 0xa8}, {0x0e, 0}, {0x0f, 0xb2}, {0x0f, 0}, {0x10, 0xad}, {0x10, 0},
        {0x11, 0}, {0x11, 0}, {0x12, 0}, {0x12, 0}, {0x13, 0}, {0x13, 0}, {0x14, 0}, {0x14, 0}, {0x15, 0x80}, {0x1a, 0},
        {0x1b, 0}, {0x1b, 0}, {0x1c, 0}, {0x1c, 0}, {0x1d, 0}, {0x1d, 0}, {0x1e, 0}, {0x1e, 0}, {0x1f, 0}, {0x1f, 0}, {0x20, 0}, {0x20, 0},
        {0x23, 0x33}, {0x24, 0}, {0x25, 8}, {0x26, 0x4e}, {0x27, 0xb1}, {0x28, 0}, {0x29, 0}, {0x2a, 0}, {0x2b, 0}, {0x2c, 0x13}, {0x2d, 0}, {0x2e, 0x13}, {0x2f, 0},
        {0x30, 2}, {0x31, 0}, {0x32, 0xe0}, {0x33, 0}};
    unsigned i;
    for(i = 0; i < sizeof first / sizeof *first; i++) out((uint16_t)(0x2100 + first[i][0]), first[i][1]);
    out(0x4201, 0xff);
    for(i = 0x4202; i <= 0x420c; i++) if(i > 0x4206) out((uint16_t)i, 0);   /* as contas de $4202 a $4206 ficam em C */
}
void mg_e5_open(uint8_t *w, const uint8_t *rom){
    static const uint8_t vectors[8] = {0x5c, 0xdf, 0xfc, 0xe5, 0x5c, 0x15, 0xfe, 0xe5}, windows[10] = {0x57, 0x18, 0x10, 0x18, 0x4e, 0xb1, 1, 0x18, 0x10, 0};
    unsigned i;
    out(0x2100, 0x80); out(0x4200, 0);
    for(i = 0; i < 8; i++) w[0x1500 + i] = vectors[i];
    screen_setup();
    mg_hw_out16(0x2116, 0); dma(1, 0x18, 0x6300, 0xe9, 0xd00, 0);
    mg_hw_out16(0x4302, 0xfe00); out(0x4304, 0xc9); mg_hw_out16(0x4305, 0x100); out(0x420b, 1);
    out(0x2121, 0); dma(0, 0x22, 0xff00, 0xc9, 0x100, 0); dma(0, 0x22, 0xff00, 0xc9, 0x100, 0);
    fade_start(w, rom, COLORS_LETTERS, 0x800, 0x8c0, 0x980, 2);
    fade_start(w, rom, COLORS_WORDS, 0x860, 0x920, 0x9a0, 1);
    for(i = 0; i < 3; i++) tiles_row(0x4000 + 0x20 * i, 6, 13, 0, 0x24);
    for(i = 0; i < 3; i++) tiles_row(0x4060 + 0x20 * i, (uint8_t)(0x10 * i), 13, 1, 0x24);
    for(i = 0; i < 4; i++) tiles_row(0x5000 + 0x20 * i, (uint8_t)(0x30 + 0x10 * i), 14, 1, 0x2c);
    for(i = 0x200; i; i -= 4) star_new(w, rom, i);
    for(i = 0; i < 0x20; i++) w[0x1a00 + i] = 0;
    for(i = 0; i < 10; i++) w[0x1b00 + i] = windows[i];
    V(0x34) = 2; V(0x35) = 0; V(0x14) = 2; out(0x4200, 0x80);
    V(0x40) = 0xa8; V(0x3a) = V(0x3b) = 0; V(0x3c) = 1; V(0) = V(1) = V(0x38) = 0;
    wait_frame(w, rom); out(0x2100, 0x0f);
    do mg_e5_frame(w, rom); while(!mg_hw_sound_port(1));                   /* a musica chama as letras, que sobem */
    while(V(0x40) != 0xc1){
        wait_frame(w, rom); V(0x38) = 0;
        if(--V(0x34)) continue;
        V(0x34) = 2; out(0x210e, V(0x40)); out(0x210e, 0); V(0x40)++;
    }
    do mg_e5_frame(w, rom); while(mg_hw_sound_port(1) != 2);
    fade(w, rom, 0x80, 0x860, 0x920, 0x9a0);
    do mg_e5_frame(w, rom); while(mg_hw_sound_port(3));                    /* a musica acabou: volta outra, baixinho */
    sound(w, 0x10, 1, 0); w[0x1305] = 0xff;
    V(0x44) = 0x40;
    for(i = 0x4b0; i; i--){ V(0x34) = (uint8_t)i; V(0x35) = (uint8_t)(i >> 8); mg_e5_frame(w, rom); }
    V(0x34) = V(0x35) = 0;
    sound(w, 0x10, 1, 0xff);
    fade(w, rom, 0x40, 0x800, 0x8c0, 0x980);
}
void mg_e5_the_end(uint8_t *w, const uint8_t *rom){ mg_e5_open(w, rom); for(;;) mg_e5_frame(w, rom); }
