/* Janelas do campo (banco C0): texto das conversas letra por letra, escolhas,
 * abrir e fechar a janela, cores e fundos animados e o descompactador.
 *
 * O texto e desenhado em 7E:9000 (letra), 7E:9100 (faixa de duas colunas) e
 * 7E:9083 (as duas casas que vao para o video no proximo quadro). */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void zeros(uint8_t *w, unsigned n){ while(n--) mg_hw_wram_put(w, 0); }
#define WIDTHS 0x48fc0u                                                    /* largura de cada letra */
#define GLYPHS 0x48e00u                                                    /* letras: 11 linhas de 16 pontos */
#define PAIRS 0xdfa0u                                                      /* codigos 80 a FF: duas letras em uma */
#define TEXT 0x9183u                                                       /* palavra em espera (nomes, numeros, pares) */

/* ---- descompactador (C0:046C) ----
 * De [$F3] para 7E ou 7F:[$F6]; o dicionario fica em 7F:F800. */
void mg_c0_unpack(uint8_t *w, const uint8_t *rom){
    uint32_t from = w[0xf3] | (uint32_t)rd16(w + 0xf4) << 8;
    uint8_t *ring = w + 0x10000;
    unsigned end = mg_c0_peek(w, rom, from) | (unsigned)mg_c0_peek(w, rom, from + 1) << 8, y = 2, x = 0xffde;
    wr16(w + 0xfc, end);
    mg_hw_wram_seek((uint32_t)(w[0xf8] & 1) << 16 | rd16(w + 0xf6));
    w[0xfe] = 1;
    memset(ring + 0xf800, 0, 0x800);
    do {
        if(!--w[0xfe]){
            w[0xfe] = 8;
            w[0xff] = mg_c0_peek(w, rom, from + y++);
        }
        unsigned literal = w[0xff] & 1;
        w[0xff] >>= 1;
        if(literal){
            uint8_t v = mg_c0_peek(w, rom, from + y);
            mg_hw_wram_put(w, v);
            ring[x] = v;
            if(++x == 0x10000) x = 0xf800;
        }else{
            unsigned low = mg_c0_peek(w, rom, from + y++), high = mg_c0_peek(w, rom, from + y), at = (high | 0xf8) << 8 | low;
            wr16(w + 0xf9, y);
            w[0xfb] = (uint8_t)((high >> 3) + 3);
            do {
                uint8_t v = ring[at];
                mg_hw_wram_put(w, v);
                ring[x] = v;
                if(++x == 0x10000) x = 0xf800;
                if(++at == 0x10000) at = 0xf800;
            } while(--w[0xfb]);
        }
        y = (y + 1) & 0xffff;
    } while(y != end);
}

/* ---- envio ao video ---- */
/* Prepara o canal 0 do DMA: modo, porta $2118, origem e tamanho. */
static void dma_from(unsigned from, uint8_t bank, unsigned size){
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4304, bank);
    mg_hw_out(0x4307, bank);
    mg_hw_out16(0x4305, size);
    mg_hw_out(0x420b, 1);
}
static void dma_mode(uint8_t mode){ mg_hw_out(0x4300, mode); mg_hw_out(0x4301, 0x18); }
/* Apaga a area do texto no video. */
void mg_c0_text_vram_clear(void){
    mg_hw_out(0x420b, 0);
    mg_hw_out16(0x2116, 0x3800);
    mg_hw_out(0x2115, 0x80);
    dma_mode(9);
    dma_from(0, 0, 0x1000);
}
/* A cada quadro, enquanto a janela fecha, apaga uma das oito partes do texto. */
void mg_c0_text_vram_wipe(const uint8_t *w, const uint8_t *rom){
    if(!w[0xcc] || w[0xcc] == 9) return;
    mg_hw_out16(0x2116, rd16(rom + 0x85f3 + 2 * (w[0xcc] - 1)));
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x2115, 0x80);
    dma_mode(9);
    dma_from(0, 0, 0x1c0);
}
static void text_send(const uint8_t *w){
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, rd16(w + 0xc3) + 0x3800);
    dma_mode(0x41);
    dma_from(0x9083, 0x7e, 0x40);
}
void mg_c0_text_send(uint8_t *w){                                          /* so se ha letra nova */
    if(!w[0xc5]) return;
    w[0xc5] = 0;
    text_send(w);
}
/* Cursor das escolhas: apaga no lugar antigo e desenha no novo. */
void mg_c0_cursor_send(uint8_t *w){
    if(!w[0x582]) return;
    w[0x582] = 0;
    mg_hw_out(0x2115, 0x80);
    mg_hw_out(0x420b, 0);
    mg_hw_out16(0x2116, rd16(w + 0xc3) + 0x3800);
    dma_mode(0x41);
    dma_from(0x90a3, 0x7e, 0x20);
    mg_hw_out(0x420b, 0);
    mg_hw_out16(0x2116, rd16(w + 0x580) + 0x3800);
    dma_from(0x9083, 0x7e, 0x20);
}

/* ---- desenho de uma letra ---- */
void mg_c0_text_clear(uint8_t *w){ mg_hw_wram_seek(0x9103); zeros(w, 0x80); }
/* Letra $CD em 7E:9003, com a sombra em 9045, ja deslocada conforme a posicao $BF. */
void mg_c0_glyph(uint8_t *w, const uint8_t *rom){
    unsigned code = rd16(w + 0xcd), from = (code * 22) & 0xffff, shift = w[0xbf] & 7, i;
    mg_hw_wram_seek(0x9023);
    zeros(w, 24);
    mg_hw_wram_seek(0x9063);
    zeros(w, 24);
    wr16(w + 0x1e, code * 2);
    wr16(w + 0x20, code * 4);
    if(shift != 4) wr16(w + 0x1e, shift < 4 ? 4 - shift : shift - 4);
    for(i = 0; i < 11; i++){
        unsigned line = rd16(rom + GLYPHS + from + 2 * i);
        if(shift < 4) line = (line << (4 - shift)) & 0xffff;
        if(shift > 4){                                                    /* o que passa da direita vai para a casa seguinte */
            unsigned rest = (line << (20 - shift)) & 0xffff;
            line >>= shift - 4;
            wr16(w + 0x9023 + 2 * i, rest);
            wr16(w + 0x9065 + 2 * i, (line & 1) << 15 | rest >> 1);
        }
        wr16(w + 0x9003 + 2 * i, line);
        wr16(w + 0x9045 + 2 * i, line >> 1);
    }
}
/* Junta a letra a faixa; $BF bit 3 diz em qual metade da casa ela comeca. */
void mg_c0_glyph_merge(uint8_t *w){
    static const uint8_t to[2][6] = {{0x04, 0x03, 0x24, 0x44, 0x43, 0x64}, {0x03, 0x24, 0x23, 0x43, 0x64, 0x63}};
    static const uint8_t from[2][6] = {{0x04, 0x03, 0x24, 0x44, 0x43, 0x64}, {0x04, 0x03, 0x24, 0x44, 0x43, 0x64}};
    unsigned half = w[0xbf] >> 3 & 1, x, i;
    for(x = 0; x < 0x20; x += 2) for(i = 0; i < 6; i++) w[0x9100 + to[half][i] + x] |= w[0x9000 + from[half][i] + x];
}
/* Passa a faixa para o formato do video. */
void mg_c0_text_pack(uint8_t *w){
    unsigned i;
    memset(w + 0x9083, 0, 8);
    memset(w + 0x90a3, 0, 8);
    for(i = 0; i < 24; i += 2){
        w[0x908b + i] = w[0x9104 + i];
        w[0x908c + i] = w[0x9144 + i];
        w[0x90ab + i] = w[0x9103 + i];
        w[0x90ac + i] = w[0x9143 + i];
    }
}
void mg_c0_text_shift(uint8_t *w){                                         /* a segunda coluna vira a primeira */
    memmove(w + 0x9103, w + 0x9123, 0x20);
    memmove(w + 0x9143, w + 0x9163, 0x20);
    memset(w + 0x9123, 0, 0x20);
    memset(w + 0x9163, 0, 0x20);
}
static void glyph_draw(uint8_t *w, const uint8_t *rom){
    mg_c0_glyph(w, rom);
    mg_c0_glyph_merge(w);
    mg_c0_text_pack(w);
}
/* Fim da pagina: espera o botao e recomeca do alto da janela. */
void mg_c0_text_page(uint8_t *w, const uint8_t *rom){
    wr16(w + 0xcd, 0xff);
    glyph_draw(w, rom);
    w[0xbf] = 4;
    memmove(w + 0xc3, w + 0xc1, 2);
    w[0xc5]++;
    wr16(w + 0xc1, 0);
    mg_c0_text_clear(w);
    w[0xcc] = 9;
    w[0xd3] = 2;
}
void mg_c0_text_line(uint8_t *w, const uint8_t *rom){                      /* linha seguinte; depois da quarta, espera */
    unsigned at = rd16(w + 0xc1);
    wr16(w + 0xcd, 0xff);
    glyph_draw(w, rom);
    w[0xbf] = 4;
    wr16(w + 0xc3, at);
    at = ((at & 0x600) + 0x200) & 0x7ff;
    wr16(w + 0xc1, at);
    w[0xc5]++;
    mg_c0_text_clear(w);
    if(at) return;
    w[0xcc] = 9;
    w[0xd3] = 2;
}
void mg_c0_text_char(uint8_t *w, const uint8_t *rom){
    uint8_t wide = rom[WIDTHS + rd16(w + 0xcd)];
    if((uint8_t)(wide + w[0xbf]) >= w[0xc8]){ mg_c0_text_line(w, rom); return; }
    glyph_draw(w, rom);
    memmove(w + 0xc3, w + 0xc1, 2);
    w[0xc5]++;
    if(((w[0xbf] & 15) + wide) & 0xf0){
        mg_c0_text_shift(w);
        wr16(w + 0xc1, rd16(w + 0xc1) + 0x20);
    }
    w[0xbf] = (uint8_t)(w[0xbf] + wide);
}
/* Tabela de larguras em 7E:9E00: as 128 letras e depois os 128 pares. */
void mg_c0_text_widths(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_hw_wram_seek(0x9e00);
    for(i = 0; i < 0x80; i++) mg_hw_wram_put(w, rom[WIDTHS + i]);
    wr16(w + 0x2a, PAIRS);
    w[0x2c] = 0xc0;
    for(i = 0; i < 0x80; i++){
        w[0x1a] = rom[WIDTHS + rom[PAIRS + 2 * i]];
        mg_hw_wram_put(w, (uint8_t)(w[0x1a] + rom[WIDTHS + rom[PAIRS + 2 * i + 1]]));
    }
}

/* ---- leitura do texto ---- */
static uint32_t text_at(const uint8_t *w){ return w[0xc9] | (uint32_t)rd16(w + 0xca) << 8; }
static void text_skip(uint8_t *w, unsigned n){
    uint32_t at = text_at(w) + n;
    w[0xc9] = (uint8_t)at;
    wr16(w + 0xca, at >> 8);
}
static void text_wide(uint8_t *w, const uint8_t *rom, uint8_t letter){ w[0xc0] = (uint8_t)(w[0xc0] + rom[WIDTHS + letter]); }
/* Soma a largura de um nome guardado com letras a partir de 60; FF encerra. */
static void name_wide(uint8_t *w, const uint8_t *rom, const uint8_t *name, uint8_t letters){
    for(w[0x1a] = letters; w[0x1a] && *name != 0xff; w[0x1a]--) text_wide(w, rom, (uint8_t)(*name++ - 0x60));
}
/* $C0 = largura da palavra que comeca em [$C9], para saber se cabe na linha. */
void mg_c0_text_word(uint8_t *w, const uint8_t *rom){
    uint32_t at = text_at(w);
    uint8_t whole = w[0xcf];                                               /* 80: nao ha letra em espera */
    w[0xc0] = 0;
    for(;; at++){
        uint8_t c = mg_c0_peek(w, rom, at);
        if(c & 0x80){
            const uint8_t *pair = rom + PAIRS + 2 * (c & 0x7f);
            if(whole == 0x80){
                if(pair[0] == 0x7f) return;
                text_wide(w, rom, pair[0]);
            }
            whole = 0x80;
            if(pair[1] == 0x7f) return;
            text_wide(w, rom, pair[1]);
        }else if(c >= 0x20){
            if(c == 0x7f) return;
            text_wide(w, rom, c);
        }else{
            if(!(whole & 0x80)) return;
            if(c >= 2 && c < 0x10) name_wide(w, rom, w + 0x1602 + 37 * (c - 2), 6);
            if(c == 0x1a) name_wide(w, rom, rom + 0x12b301 + 13 * w[0x583], 12);
            return;
        }
    }
}
/* Uma letra da palavra em espera; `more` = ainda ha outra depois. */
static void text_waiting(uint8_t *w, const uint8_t *rom){
    unsigned x = w[0xcf];
    wr16(w + 0xcd, w[TEXT + x]);
    if(w[TEXT + 1 + x]){
        mg_c0_text_char(w, rom);
        w[0xcf]++;
        return;
    }
    w[0xcf] = 0x80;
    mg_c0_text_char(w, rom);
    text_skip(w, 1);
}
static void text_wait_start(uint8_t *w, const uint8_t *rom, unsigned letters){
    w[TEXT + letters] = 0;
    w[0xcf] = 0;
    text_waiting(w, rom);
}
static unsigned name_take(uint8_t *w, const uint8_t *name, unsigned letters){
    unsigned i;
    for(i = 0; i < letters; i++) if((w[TEXT + i] = (uint8_t)(name[i] - 0x60)) == 0x9f) break;
    return i;
}
/* Escreve a proxima letra da conversa ou atende o proximo comando do texto. */
void mg_c0_text_step(uint8_t *w, const uint8_t *rom){
    unsigned i, n = 0;
    uint8_t c, arg;
    mg_c0_text_word(w, rom);
    if(w[0xbf] + w[0xc0] > 0xff || w[0xbf] + w[0xc0] >= w[0xc8]){ mg_c0_text_line(w, rom); return; }
    if(!(w[0xcf] & 0x80)){ text_waiting(w, rom); return; }
    c = w[0xbd] = mg_c0_peek(w, rom, text_at(w));
    arg = w[0xbe] = mg_c0_peek(w, rom, text_at(w) + 1);
    if(c & 0x80){
        wr16(w + 0x2a, PAIRS);
        w[0x2c] = 0xc0;
        memcpy(w + TEXT, rom + PAIRS + 2 * (c & 0x7f), 2);
        text_wait_start(w, rom, 2);
        return;
    }
    if(c >= 0x20){
        wr16(w + 0xcd, c);
        mg_c0_text_char(w, rom);
        text_skip(w, 1);
        return;
    }
    if(c >= 2 && c < 0x10){                                                /* nome de um personagem */
        text_wait_start(w, rom, name_take(w, w + 0x1602 + 37 * (c - 2), 6));
        return;
    }
    switch(c){
    case 0:                                                                /* fim da conversa */
        mg_c0_text_page(w, rom);
        w[0x568] = 0x80;
        return;
    case 1: mg_c0_text_line(w, rom); text_skip(w, 1); return;
    case 0x10: wr16(w + 0x569, 60); text_skip(w, 1); return;               /* pausa de um segundo */
    case 0x11: wr16(w + 0x569, 15u * arg); text_skip(w, 2); return;
    case 0x12: wr16(w + 0x56b, 0x8001); text_skip(w, 1); return;           /* fecha sem esperar o botao */
    case 0x13: mg_c0_text_page(w, rom); text_skip(w, 1); return;
    case 0x14:                                                             /* espacos */
        wr16(w + 0x1e, arg);
        memset(w + TEXT, 0x7f, arg);
        w[TEXT + arg] = 0;
        w[0xcf] = 0;
        text_skip(w, 1);
        return;
    case 0x15:                                                             /* inicio de uma opcao de escolha */
        memmove(w + 0x570 + 2 * w[0x56f], w + 0xc1, 2);
        w[0xbd] = 0xff;
        w[0x56f]++;
        wr16(w + 0xcd, 0xff);
        mg_c0_text_char(w, rom);
        text_skip(w, 1);
        return;
    case 0x16: wr16(w + 0x56b, 15u * arg | 0x8000); w[0xd3] = 1; text_skip(w, 2); return;
    case 0x19:                                                             /* numero, sem os zeros da frente */
        w[0x1a] = 0;
        for(i = 0; i < 7; i++){
            if(!w[0x1a] && !w[0x755 + i]) continue;
            w[0x1a] = 1;
            w[TEXT + n++] = (uint8_t)(w[0x755 + i] + 0x54);
        }
        text_wait_start(w, rom, n);
        return;
    case 0x1a: text_wait_start(w, rom, name_take(w, rom + 0x12b301 + 13 * w[0x583], 12)); return;   /* item */
    case 0x1b: text_wait_start(w, rom, name_take(w, rom + 0x26f568 + 4 * w[0x584], 4)); return;     /* magia */
    default:                                                               /* 1C a 1F: letras alem das 256 */
        w[0xce] = (uint8_t)(c - 0x1b);
        w[0xcd] = arg;
        mg_c0_text_char(w, rom);
        text_skip(w, 2);
    }
}

/* ---- a janela a cada quadro ---- */
void mg_c0_dialog_reset(uint8_t *w){
    w[0x568] = w[0xc5] = w[0xcc] = w[0xd3] = w[0xc9] = w[0xca] = 0;
    w[0xcb] = 0xcd;
    w[0x56d] = w[0x56e] = w[0x56f] = w[0x582] = w[0xd0] = w[0xd1] = 0;
    w[0xcf] = 0x80;
    wr16(w + 0xc1, 0);
    wr16(w + 0xc3, 0);
    memset(w + 0x569, 0, 4);
    wr16(w + 0xc6, 0x700);
    w[0xbf] = 4;
    w[0xc0] = 0;
    w[0xc8] = 0xe0;
    mg_hw_wram_seek(0x9003);
    zeros(w, 0x80);
    mg_c0_text_clear(w);
    mg_c0_text_vram_clear();
}
/* Desenha a seta das escolhas nas duas casas que vao para o video. */
void mg_c0_cursor_draw(uint8_t *w, const uint8_t *rom){
    const uint8_t *arrow = rom + 0x8832;
    unsigned i;
    mg_hw_wram_seek(0x9083);
    zeros(w, 8);
    for(i = 0; i < 12; i++){ mg_hw_wram_put(w, arrow[i]); mg_hw_wram_put(w, arrow[i] >> 1); }
    zeros(w, 32);
}
static void choice(uint8_t *w, const uint8_t *rom){
    memmove(w + 0xc3, w + 0x570 + (uint8_t)(2 * w[0x56e]), 2);
    if(!(w[7] & 15)) w[0x56d] = 0;
    else{
        if(w[0x56d]) return;                                               /* um passo por toque no direcional */
        if(w[7] & 10){                                                     /* esquerda ou cima */
            if(!(uint8_t)((w[0x56e] - 1) & 0x80)){ w[0x56e]--; w[0x56d] = 1; }
        }else if((uint8_t)(w[0x56e] + 1) != w[0x56f]){ w[0x56e]++; w[0x56d] = 1; }
    }
    mg_c0_cursor_draw(w, rom);
    memmove(w + 0x580, w + 0x570 + (uint8_t)(2 * w[0x56e]), 2);
    w[0x582]++;
}
void mg_c0_dialog_frame(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x7204, 0);
    wr16(w + 0x7404, 0);
    memcpy(w + 0x7202, w + 0x1d55, 2);                                     /* cor das letras, escolhida nas configuracoes */
    memcpy(w + 0x7402, w + 0x1d55, 2);
    memcpy(w + 0x7206, w + 0x1d55, 2);
    memcpy(w + 0x7406, w + 0x1d55, 2);
    if(w[0x567] && !--w[0x567]) mg_c0_title_close(w);
    if(!w[0x568]) return;
    if(rd16(w + 0x569)){ wr16(w + 0x569, rd16(w + 0x569) - 1); return; }
    if(rd16(w + 0x56b)){
        if(!(rd16(w + 0x56b) & 0x7fff)) w[0x56c] = w[0xd3] = w[0x56f] = 0;
        else wr16(w + 0x56b, rd16(w + 0x56b) - 1);
    }
    if(!w[0xd3]){
        if(w[0xcc]){ w[0xcc]--; return; }
        if(w[0x568] & 0x80){ w[0xba] = w[0x568]; w[0x568] = 0; return; }
        mg_c0_text_step(w, rom);
        return;
    }
    if(w[0x56f] >= 2) choice(w, rom);
    if(w[0xd3] != 1){ if(!(w[6] & 0x80)) w[0xd3]--; return; }              /* primeiro solta A, depois aperta */
    if(!(w[6] & 0x80)) return;
    w[0xd3] = 0;
    w[0x56f] = w[0x56c] = 0;
}

/* ---- molduras ----
 * A janela e desenhada linha por linha: cada trio em 7E:7Bxx a 7E:7Exx diz ao
 * HDMA quantas linhas usar e de onde ler; 7E:7Exx a 7E:80xx guarda o anterior. */
static const uint16_t live[7] = {0x7bf7, 0x7cad, 0x7d63, 0x7e19, 0x7b9c, 0x7d08, 0x7dbe};
static const uint16_t kept[7] = {0x7ece, 0x7f82, 0x8036, 0x80ea, 0x7e74, 0x7fdc, 0x8090};
void mg_c0_title_open(uint8_t *w){
    static const uint16_t frame[7][4] = {
        {0x8533, 0x8533, 0x8533, 0x8553}, {0x8573, 0x8583, 0x8593, 0x85a3}, {0x8ca3, 0x8ca3, 0x8ca3, 0x8ca3}, {0x8bd3, 0x8be3, 0x8bf3, 0x8c03},
        {0x81b3, 0x81b3, 0x81b3, 0x81b3}, {0x8a43, 0x8a53, 0x8a63, 0x8a73}, {0x8183, 0x8183, 0x8183, 0x8183}};
    unsigned i, j;
    for(i = 0; i < 7; i++) for(j = 0; j < 4; j++){
        memcpy(w + kept[i] + 3 + 3 * j, w + live[i] + 3 + 3 * j, 2);
        wr16(w + live[i] + 3 + 3 * j, frame[i][j]);
    }
}
void mg_c0_title_close(uint8_t *w){
    unsigned i, j;
    if(!w[0x745]) return;
    for(i = 0; i < 7; i++) for(j = 0; j < 4; j++) memcpy(w + live[i] + 3 + 3 * j, w + kept[i] + 3 + 3 * j, 2);
    w[0x745] = w[0x567] = w[0x568] = 0;
    w[0xcc] = 9;
}
/* Nome do lugar ao entrar em um mapa, escrito de uma vez e centralizado. */
void mg_c0_title(uint8_t *w, const uint8_t *rom){
    uint8_t c;
    unsigned y, x = (uint8_t)(w[0x520] * 2);
    w[0x567] = 0;
    if(w[0x1eb9] & 0x40 || !w[0x745]){ w[0x745] = 0; return; }
    w[0x567] = 100;
    w[0xcb] = 0xce;
    wr16(w + 0xc9, rd16(rom + 0x268400 + x) + 0xf100);
    w[0xc0] = 0;
    for(y = 0; (c = mg_c0_peek(w, rom, text_at(w) + y)); y++) text_wide(w, rom, c);
    w[0xbf] = (uint8_t)(0xe0 - w[0xc0]) >> 1;
    wr16(w + 0xc1, (w[0xbf] >> 4) * 0x20u);
    do { mg_c0_text_step(w, rom); text_send(w); } while(!(w[0x568] & 0x80));
    w[0xd3] = w[0xcc] = 0;
    mg_c0_title_open(w);
}
/* Guarda as nove linhas do lugar da janela antes de abri-la. */
void mg_c0_window_keep(uint8_t *w){
    unsigned x = (uint8_t)(w[0xbc] * 3), i, j;
    for(j = 0; j < 8; j++) for(i = 0; i < 6; i++) memcpy(w + kept[i] + x + 3 * j, w + live[i] + x + 3 * j, 2);
}
/* Um passo de abrir ($BA = 1) ou fechar (bit 7) a janela; $0564: sem moldura. */
void mg_c0_window_step(uint8_t *w, const uint8_t *rom){
    static const uint16_t full[7] = {0x32d4, 0x332e, 0x3388, 0x33e2, 0x343c, 0x34f0, 0x354a};
    unsigned x = (uint8_t)(w[0xbc] * 3), y, i, bare = w[0x564] != 0, closing = w[0xba] & 0x80;
    if(!w[0xba] || (!closing && w[0xbb] == 5)) return;
    if(closing){
        if(!w[0xbb]){ w[0xba] = 0; return; }
        w[0xbb]--;
    }
    w[0x1a] = (uint8_t)(w[0xbb] * 2);
    y = (uint8_t)(w[0xbb] * 18);
    for(wr16(w + 0x1e, 9); w[0x1e]; w[0x1e]--, y += 2, x += 3){
        unsigned uses = rd16(rom + 0x327a + y);
        for(i = bare; uses && i < 7; i++){
            if(bare && i == 5) continue;
            if(closing) memcpy(w + live[i] + x, w + kept[i] + x, 2);
            else memcpy(w + kept[i] + x, w + live[i] + x, 2);
        }
        if(closing) continue;
        if(!bare){
            if(rd16(rom + full[0] + y)) for(i = 0; i < 7; i++) memcpy(w + live[i] + x, rom + full[i] + y, 2);
        }else if(rd16(rom + 0x332e + y)){
            memcpy(w + live[1] + x, rom + 0x332e + y, 2);
            memcpy(w + live[2] + x, rom + 0x3388 + y, 2);
            memcpy(w + live[4] + x, rom + 0x3496 + y, 2);
            if(w[0x1ed8] & 1) wr16(w + live[6] + x, 0x81a3);
            else{
                wr16(w + live[3] + x, 0x8c73);
                memcpy(w + live[6] + x, rom + 0x35a4 + y, 2);
            }
        }
    }
    if(!closing) w[0xbb]++;
}

/* ---- cores animadas do mapa ---- */
void mg_c0_palette_anim_load(uint8_t *w, const uint8_t *rom){
    const uint8_t *from = rom + 0x9825 + 12 * (uint8_t)(w[0x53a] - 1);
    unsigned y;
    if(!w[0x53a]) return;
    for(y = 0; y < 16; y += 8, from += 6){
        w[0x10ea + y] = from[0];
        w[0x10e8 + y] = from[1];
        memcpy(w + 0x10eb + y, from + 2, 4);
        w[0x10e7 + y] = w[0x10e9 + y] = 0;
    }
}
static unsigned palette_wait(uint8_t *a){                                  /* 0 quando a volta inteira acaba */
    if(++a[0] != a[1]) return 1;
    a[0] = 0;
    if((a[3] & 15) != ++a[2]) return 1;
    a[2] = 0;
    return 0;
}
static void palette_turn(uint8_t *w, const uint8_t *a){                    /* roda as cores uma casa */
    unsigned x = a[4], first = rd16(w + 0x7400 + x);
    wr16(w + 0x20, (uint8_t)(a[4] + a[5]));
    wr16(w + 0x1e, first);
    do { memmove(w + 0x7400 + x, w + 0x7402 + x, 2); x += 2; } while(x != w[0x20]);
    wr16(w + 0x7400 + x, first);
}
static void palette_swap(uint8_t *w, const uint8_t *rom, const uint8_t *a){   /* troca pelo proximo conjunto da ROM */
    unsigned x = (32u * a[2] + rd16(a + 6)) & 0xffff, n = (uint8_t)(a[5] + 2) / 2;
    wr16(w + 0x2a, 0x7400 + a[4]);
    w[0x2c] = 0x7e;
    for(; n; n--, x += 2){
        memcpy(w + rd16(w + 0x2a), rom + 0x26f200 + x, 2);
        wr16(w + 0x2a, rd16(w + 0x2a) + 2);
    }
}
static void palette_glow(uint8_t *w, const uint8_t *rom, const uint8_t *a){   /* clareia e escurece */
    unsigned x = a[4], n = (uint8_t)(a[5] + 2) / 2, much = rom[0x8df2 + a[2]];
    for(; n; n--, x += 2){
        unsigned color = rd16(w + 0x7200 + x), green = ((color & 0x3e0) >> 2) * much >> 8 & 0xf8;
        w[0x1e] = (uint8_t)((color & 0x1f) * much >> 8 & 0x1f);
        w[0x1f] = (uint8_t)((color >> 8 & 0x7c) * much >> 8 & 0x7c);
        wr16(w + 0x7400 + x, green << 2 | rd16(w + 0x1e));
    }
}
void mg_c0_palette_anim(uint8_t *w, const uint8_t *rom){
    uint8_t *a;
    if(!w[0x53a]) return;
    for(a = w + 0x10e7; a < w + 0x10f7; a += 8){
        unsigned waiting;
        if(a[3] & 0xc0) continue;
        waiting = palette_wait(a);
        switch(a[3] >> 4){
        case 1: if(!waiting) palette_turn(w, a); break;
        case 2: palette_swap(w, rom, a); break;
        case 3: palette_glow(w, rom, a); break;
        }
    }
}

/* ---- desenhos animados do mapa ----
 * $053B: bits 0 a 4 escolhem o conjunto dos planos 1 e 2 (oito animacoes de
 * quatro quadros, em $1069) e os bits 5 a 7 o do plano 3 (em $10D1). */
void mg_c0_tile_anim_load(uint8_t *w, const uint8_t *rom){
    unsigned set = rd16(rom + 0x91d5 + 2 * (w[0x53b] & 31)), i, j;
    for(i = 0; i < 8; i++){
        uint8_t *a = w + 0x1069 + 13 * i;
        wr16(a, 0);
        memcpy(a + 2, rom + 0x91ff + set + 10 * i, 2);
        a[4] = 0xe6;
        memcpy(a + 5, rom + 0x9201 + set + 10 * i, 8);
    }
    mg_hw_wram_seek(0x9f00);
    for(i = 0; i < 16; i++){
        const uint8_t *from = rom + 0x260000 + rd16(rom + 0x9201 + set + 10 * i);
        for(j = 0; j < 0x80; j++) mg_hw_wram_put(w, from[j]);
    }
    w[0x1a] = w[0x1b] = 0;
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0x2800);
    dma_mode(0x41);
    dma_from(0x9f00, 0x7e, 0x800);
    mg_hw_out(0x420b, 0);
}
void mg_c0_tile_anim_load_top(uint8_t *w, const uint8_t *rom){
    unsigned which = w[0x53b] >> 5, set;
    if(!which--) return;
    set = rd16(rom + 0x979f + 2 * which);
    wr16(w + 0x10d1, 0);
    memcpy(w + 0x10d3, rom + 0x97ad + set, 20);
    w[0x1a] = (uint8_t)which;
    wr16(w + 0xf3, rd16(rom + 0x26cda0 + 3 * which) + 0xcdc0);
    w[0xf5] = 0xe6;
    wr16(w + 0xf6, 0xbf00);
    w[0xf8] = 0x7e;
    mg_c0_unpack(w, rom);
}
void mg_c0_tile_anim_start(uint8_t *w, const uint8_t *rom){ mg_c0_tile_anim_load(w, rom); mg_c0_tile_anim_load_top(w, rom); }
static void tile_dma(unsigned vram){
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, vram);
    dma_mode(0x41);
}
/* Quadros pares: planos 1 e 2. */
void mg_c0_tile_anim_send(uint8_t *w){
    uint8_t *a;
    if(!w[0x53b]){ mg_hw_out(0x2100, 0x80); return; }
    tile_dma(0x2800);
    mg_hw_out(0x2100, 0x80);
    for(a = w + 0x1069; a < w + 0x10d1; a += 13){
        wr16(a, rd16(a) + rd16(a + 2));
        mg_hw_out16(0x4302, rd16(a + 5 + (a[1] & 6)));
        mg_hw_out(0x4304, a[4]);
        mg_hw_out(0x4305, 0x80);
        mg_hw_out(0x420b, 1);
    }
}
/* Quadros impares: plano 3. */
void mg_c0_tile_anim_send_top(uint8_t *w){
    tile_dma(0x3000);
    mg_hw_out(0x2100, 0x80);
    if(!(w[0x53b] & 0xe0)) return;
    mg_hw_out16(0x4305, rd16(w + 0x10d5));
    wr16(w + 0x10d1, rd16(w + 0x10d1) + rd16(w + 0x10d3));
    mg_hw_out16(0x4302, rd16(w + 0x10d7 + (w[0x10d2] & 14)) + 0xbf00);
    mg_hw_out(0x4304, 0x7e);
    mg_hw_out(0x420b, 1);
}
