/* Executa UMA rotina original da ROM no nucleo 65816 do LakeSnes, sobre uma
 * WRAM dada, e para quando ela retorna. Serve de gabarito para a versao em C.
 * Sem PPU, som, DMA ou interrupcoes (menos a de video na espera de quadro do menu): tocar outro registrador e erro, menos nos
 * menus (Regs.tela): la as escritas entram num registro, na ordem, e a versao em
 * C grava o dela pelo gancho hw_anota. A chamada de som (C5:0004) tambem entra.
 * C2:6411 chama o modulo grafico (banco C1): aqui so se anota o pedido. */
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "cpu.h"
typedef struct { uint16_t a, x, y; uint8_t c, m8, x8, db; uint32_t steps; uint32_t bad; uint8_t ngfx, gfx[127]; uint16_t pc; uint8_t clock, tela; uint32_t wm; uint8_t *sram; struct Registro *reg; uint16_t pad[2]; const uint16_t *roteiro; uint32_t nrot; uint8_t porta[4]; } Regs;   /* roteiro: controle de cada quadro, em ciclo no fim */
#define ESCRITAS 0x400000
typedef struct Registro { uint32_t n, h; uint32_t v[ESCRITAS]; uint8_t eco[4], mudo; } Registro;   /* n e h contam e resumem todas; v guarda as primeiras */
/* As portas do som ($2140 a $2143) devolvem o ultimo valor posto nelas, como faz o programa de som a cada envio;
 * enquanto so se escreveu FF F0, respondem AA BB (pronto para receber). `mudo`: nao responde ao fim de um envio. */
uint8_t hw_eco(void *user, unsigned qual){
    const Registro *r = user;
    if(qual < 2 && r->eco[0] == 0xff && r->eco[1] == 0xf0 && r->n < 64) return qual ? 0xbb : 0xaa;
    return r->mudo && !qual && r->eco[0] == 0xf0 && r->eco[1] == 0xf0 ? 0 : r->eco[qual & 3];
}
void hw_anota(void *user, uint16_t reg, uint8_t v){ Registro *r = user; if(reg >= 0x2140 && reg < 0x2144) r->eco[reg & 3] = v; if(r->n < ESCRITAS) r->v[r->n] = (uint32_t)reg << 8 | v; r->n++; r->h = (r->h ^ ((uint32_t)reg << 8 | v)) * 16777619u; }
typedef struct { const uint8_t *rom; uint8_t *w; uint8_t *cover; uint8_t ma; uint16_t dividend, quot, prod; uint32_t wm, bad, pc; uint8_t *sram; Registro *reg; uint16_t m7a; uint8_t m7ant; int32_t m7; uint16_t pad[2]; uint8_t porta[4], eco, batalha, linha, vira, ligadas; } Bus;

static uint8_t rd(void *m, uint32_t a){
    Bus *b = m; uint32_t k = (a >> 16) & 255, o = a & 0xffff;
    if(k == 0x7e || k == 0x7f) return b->w[((k & 1) << 16) | o];
    if(k >= 0xc0 && k < 0xf0) return b->rom[((k - 0xc0) << 16) | o];
    if((k & 0x7f) < 0x40){
        if(o < 0x2000) return b->w[o];
        if(o >= 0x8000 && (k & 0x3f) < 0x30) return b->rom[((k & 0x3f) << 16) | o];
        if(b->sram && k >= 0x30 && k < 0x40 && o >= 0x6000 && o < 0x8000) return b->sram[o & 0x1fff];
        if(b->reg && o >= 0x2134 && o <= 0x2136) return (uint8_t)((uint32_t)b->m7 >> (8 * (o - 0x2134)));
        if(b->reg && o == 0x2180){ uint8_t v = b->w[b->wm]; b->wm = (b->wm + 1) & 0x1ffff; return v; }
        if(b->reg && o >= 0x2140 && o < 0x2144) return b->eco ? hw_eco(b->reg, o & 3) : b->porta[o & 3];          /* respostas do som */
        if(b->reg && (o == 0x4210 || o == 0x4211)) return 0x80;
        if(b->reg && b->batalha && o == 0x213d) return b->pc >= 0xc1db50 && b->pc < 0xc1db62 ? 0xff : 0xa0;           /* a batalha espera a linha A0, onde ja pode mexer na tela, ou a que o roteiro de uma peca pede */
        if(b->reg && b->pc >= 0xee0000 && (o == 0x213a || o == 0x2139)) return 0;
        if(b->reg && b->pc >= 0xee0000 && o == 0x213d) return b->linha;             /* o mapa-mundi pergunta em qual das linhas marcadas esta */
        if(b->reg && b->pc >= 0xee0000 && o == 0x4212) return (b->vira ^= 1) ? 0xc0 : 0;   /* e espera tanto o apagar como o fim dele */
        if(b->reg && (o == 0x2137 || o == 0x213c || o == 0x213d || o == 0x213f)) return 0;     /* linha da tela em desenho: sempre a primeira */
        if(b->reg && o >= 0x4218 && o <= 0x421b) return (uint8_t)(b->pad[(o - 0x4218) >> 1] >> (8 * (o & 1)));
        if(b->reg && o == 0x4212) return 0x40;                             /* sempre no apagar da linha */
        if(o == 0x4214) return (uint8_t)b->quot;
        if(o == 0x4215) return b->quot >> 8;
        if(o == 0x4216) return (uint8_t)b->prod;
        if(o == 0x4217) return b->prod >> 8;
    }
    if(!b->bad) b->bad = a | 0x01000000u;
    return 0;
}
static void wr(void *m, uint32_t a, uint8_t v){
    Bus *b = m; uint32_t k = (a >> 16) & 255, o = a & 0xffff;
    if(k == 0x7e || k == 0x7f){ b->w[((k & 1) << 16) | o] = v; return; }
    if((k & 0x7f) < 0x40){
        if(o < 0x2000){ b->w[o] = v; return; }
        if(b->sram && k >= 0x30 && k < 0x40 && o >= 0x6000 && o < 0x8000){ b->sram[o & 0x1fff] = v; return; }
        switch(o){
            case 0x217f: if(b->reg) return; break;                        /* sem uso: o par de 217F leva so a parte alta a 2180 */
            case 0x2180: b->w[b->wm] = v; b->wm = (b->wm + 1) & 0x1ffff; return;
            case 0x2181: b->wm = (b->wm & 0x1ff00) | v; return;
            case 0x2182: b->wm = (b->wm & 0x100ff) | (uint32_t)v << 8; return;
            case 0x2183: b->wm = (b->wm & 0xffff) | (uint32_t)(v & 1) << 16; return;
            case 0x4202: b->ma = v; return;
            case 0x4203: b->prod = (uint16_t)(b->ma * v); return;
            case 0x4204: b->dividend = (uint16_t)((b->dividend & 0xff00) | v); return;
            case 0x4205: b->dividend = (uint16_t)((b->dividend & 0xff) | v << 8); return;
            case 0x4206:
                b->quot = v ? b->dividend / v : 0xffff;
                b->prod = v ? b->dividend % v : b->dividend;
                return;
        }
        if(b->reg && ((o >= 0x2100 && o < 0x2144) || o == 0x4200 || o == 0x4201 || (o >= 0x4207 && o <= 0x420d) || (o >= 0x4300 && o < 0x4380))){
            if(o == 0x4200) b->ligadas = v;
            if((o == 0x211b || o == 0x211c) && b->pc < 0xe50000 && !(b->pc >= 0xc3d263 && b->pc < 0xc3d2a0) && !(b->pc >= 0xc10c23 && b->pc < 0xc10c50) && !(b->pc >= 0x7e6acf && b->pc < 0x7e6b18)){   /* o multiplicador do video usado para contas */
                if(o == 0x211b) b->m7a = (uint16_t)(v << 8 | b->m7ant);
                else b->m7 = (int16_t)b->m7a * (int8_t)v;
                b->m7ant = v;
            } else hw_anota(b->reg, (uint16_t)o, v);
            return;
        }
    }
    if(!b->bad) b->bad = a | 0x02000000u;
}
static void idle(void *m, bool w){ (void)m; (void)w; }

static bool de_fora(uint32_t pc, bool do_mapa){
    static const uint32_t lista[] = {0xc26800, 0xc26803, 0xc26806, 0xc26809, 0xc30012, 0xee0012, 0xee0015, 0xe5f400, 0xc20000, 0xee0000, 0xc30000, 0xc30018};
    unsigned i, n = sizeof lista / sizeof *lista - (do_mapa ? 0 : 2);       /* o menu e testado inteiro; so o mapa-mundi o ve de fora */
    for(i = 0; i < n; i++) if(lista[i] == pc) return true;
    return false;
}

/* No mapa-mundi: quantos quadros a espera em curso ainda pede (0 = nao e uma espera). */
static unsigned espera(const Bus *b, const Cpu *c){
    const uint8_t *p = b->rom + 0x2e0000 + c->pc, *q;
    unsigned at, pede = 1;
    if(c->k != 0xee) return 0;
    if(p[0] == 0xa5){ at = p[1]; q = p + 2; } else if(p[0] == 0xad){ at = p[1] | p[2] << 8; q = p + 3; } else return 0;
    if(at != 0x24 && at != 0xfa) return 0;
    if(q[0] == 0xc9 && c->mf){ pede = q[1]; q += 2; if(q[0] != 0x90) return 0; } else if(q[0] != 0xf0) return 0;
    if(q + 2 + (int8_t)q[1] != p) return 0;
    return b->w[at] < pede ? pede : 0;
}
static void interrompe(Cpu *c, uint8_t *w, uint32_t at){
    w[c->sp--] = c->k; w[c->sp--] = c->pc >> 8; w[c->sp--] = (uint8_t)c->pc;
    w[c->sp--] = (uint8_t)(c->n << 7 | c->v << 6 | c->mf << 5 | c->xf << 4 | c->d << 3 | c->i << 2 | c->z << 1 | c->c);
    c->i = true; c->k = at >> 16; c->pc = (uint16_t)at;
}
static uint32_t vetor(const uint8_t *w, unsigned at){ return w[at] | w[at + 1] << 8 | (uint32_t)w[at + 2] << 16; }

/* 0 = retornou; 1 = passou do limite; 2 = acesso fora do previsto. */
int rotina_run(const uint8_t *rom, uint8_t *w, uint32_t pc, Regs *r, uint8_t *cover, uint32_t limit){
    Bus b; Cpu *c; uint32_t n, volta = 0, topo = 0, quadro = 0; uint16_t x = 0, y = 0, desenho, parada = 0; bool mapa = pc >> 16 == 0xee; unsigned linhas = 0;
    memset(&b, 0, sizeof b); b.rom = rom; b.w = w;
    if(r->tela){ b.sram = r->sram; b.reg = r->reg; b.wm = r->wm; b.reg->n = b.reg->h = 0; memcpy(b.pad, r->pad, sizeof b.pad); memcpy(b.porta, r->porta, 4); }
    b.eco = pc >> 16 == 0xc5;
    c = cpu_init(&b, rd, wr, idle);
    cpu_reset(c, true);
    b.bad = 0;
    cpu_runOpcode(c);              /* consome o reset */
    b.bad = 0;
    c->e = false; c->i = true; c->d = false; c->c = r->c; c->z = !(r->m8 ? r->a & 0xff : r->a); c->mf = r->m8; c->xf = r->x8;
    c->a = r->a; c->x = r->x; c->y = r->y; c->dp = 0; c->db = r->db; c->k = pc >> 16 == 0xf0 ? 0x7e : pc >> 16; c->pc = (uint16_t)pc;     /* F0 = o programa aberto em 7E */
    desenho = (pc >> 16 == 0xc1 || (pc >= 0xc2a88f && pc < 0xc2de00) || (pc >= 0xc2e63d && pc < 0xc2faaf) || pc == 0xc26411 || pc == 0xc26828) ? 0x1400 : 0;      /* o desenho da batalha usa a pagina $0100; a pilha dele fica em $15xx */
    b.batalha = desenho != 0;
    c->sp = 0x01ef + desenho;
    w[desenho + 0x1f0] = 0xfe; w[desenho + 0x1f1] = 0xff; w[desenho + 0x1f2] = pc >> 16;   /* RTS e RTL voltam a banco:FFFF */
    if(pc == 0xc00182 || pc == 0xc00262 || pc == 0xc0ff10 || pc == 0xc0ff14){ w[0x1f0] = 0x24; w[0x1f1] = w[0x1f2] = 0xff; w[0x1f3] = 0xc0; }   /* interrupcoes: voltam por RTI */
    if(pc == 0xc10ba7){ w[0x15f0] = 0x24; w[0x15f1] = w[0x15f2] = 0xff; w[0x15f3] = 0xc1; }
    if(mapa && (pc == 0xeea509 || pc == 0xeea728 || pc == 0xeea94d || pc == 0xeeab4d || (pc >= 0xeea6b7 && pc < 0xeea728) || pc == 0xeea93a || pc == 0xeeaa35)){ w[0x1f0] = 0x24; w[0x1f1] = w[0x1f2] = 0xff; w[0x1f3] = 0xee; }
    r->ngfx = 0;
    for(n = 0; n < limit; n++){
        if(c->pc == 0xffff && (c->sp == desenho + 0x1f1 || c->sp == desenho + 0x1f2 || c->sp == desenho + 0x1f3 || c->sp == desenho + 0x1f5)) break;
        if(r->clock && c->k == 0xc2 && c->pc == 0x6411 && (uint8_t)c->a == 1){   /* espera a tela: passa um quadro e roda C2:111B */
            uint8_t lo = w[c->sp + 1], hi = w[c->sp + 2];
            w[0x0e]++;
            w[c->sp + 2] = 0xc2; w[c->sp + 1] = hi; w[c->sp] = lo; c->sp--;
            if(r->ngfx < sizeof r->gfx) r->gfx[r->ngfx++] = 1;
            x = c->x; y = c->y; volta = (hi << 8 | lo) + 1; topo = c->sp + 3;
            c->pc = 0x111b;
        }
        if(volta && c->pc == volta && c->sp == topo){ c->x = x; c->y = y; volta = 0; }   /* C2:6411 guarda X e Y */
        if(c->k == 0xc2 && c->pc == 0x6411 && (n || !r->tela)){
            if(r->ngfx < sizeof r->gfx) r->gfx[r->ngfx++] = (uint8_t)c->a;
            c->pc = (uint16_t)((w[c->sp + 1] | w[c->sp + 2] << 8) + 1);
            c->sp += 2;
            if(c->pc == 0xffff && c->sp == 0x1f1) break;
        }
        if(r->tela && !b.eco && c->k == 0xc5 && c->pc == 0){
            hw_anota(b.reg, 0xc500, 0);
            c->k = w[c->sp + 3]; c->pc = (uint16_t)((w[c->sp + 1] | w[c->sp + 2] << 8) + 1); c->sp += 3;
        }
        if(r->tela && !b.eco && c->k == 0xc5 && c->pc == 4){
            hw_anota(b.reg, 0xc504, w[0x1300]);
            c->k = w[c->sp + 3]; c->pc = (uint16_t)((w[c->sp + 1] | w[c->sp + 2] << 8) + 1); c->sp += 3;
        }
        if(r->tela && n && de_fora((uint32_t)c->k << 16 | c->pc, mapa)){                /* programa que nao existe em C: so se anota a chamada */
            bool longo = c->k != 0xe5;
            hw_anota(b.reg, c->pc, c->k);
            if(longo) c->k = w[c->sp + 3]; else c->k = pc >> 16;
            c->pc = (uint16_t)((w[c->sp + 1] | w[c->sp + 2] << 8) + 1); c->sp += longo ? 3 : 2;
            if(!longo) continue;
        }
        if(r->tela && c->k == 0xc3 && c->pc == 0x1370 && w[0x24]){          /* a espera do quadro: aqui entra a interrupcao de video */
            w[c->sp--] = c->k; w[c->sp--] = c->pc >> 8; w[c->sp--] = (uint8_t)c->pc; w[c->sp--] = (uint8_t)(c->n << 7 | c->v << 6 | c->mf << 5 | c->xf << 4 | c->d << 3 | c->i << 2 | c->z << 1 | c->c);
            c->i = true; c->pc = 0x1387;
            if(r->nrot){ b.pad[0] = r->roteiro[quadro < r->nrot ? quadro : r->nrot - 4 + quadro % 4]; b.pad[1] = 0; quadro++; }
        }
        if(r->tela && c->k == 0xc0 && c->pc == 0x0566 && !w[0x55]){         /* o mesmo no campo: a da linha 215 e a de video, uma dentro da outra */
            uint8_t p = (uint8_t)(c->n << 7 | c->v << 6 | c->mf << 5 | c->xf << 4 | c->d << 3 | c->i << 2 | c->z << 1 | c->c);
            w[c->sp--] = 0xc0; w[c->sp--] = 0x05; w[c->sp--] = 0x66; w[c->sp--] = p;
            w[c->sp--] = 0xc0; w[c->sp--] = 0x01; w[c->sp--] = 0x82; w[c->sp--] = p;
            c->i = true; c->pc = 0x0262;
        }
        if(r->tela && c->k == 0xc1 && c->pc == 0x1a26 && w[0x47]){          /* e na batalha */
            w[c->sp--] = c->k; w[c->sp--] = c->pc >> 8; w[c->sp--] = (uint8_t)c->pc; w[c->sp--] = (uint8_t)(c->n << 7 | c->v << 6 | c->mf << 5 | c->xf << 4 | c->d << 3 | c->i << 2 | c->z << 1 | c->c);
            c->i = true; c->pc = 0x0ba7;
            if(r->nrot){ b.pad[0] = r->roteiro[quadro < r->nrot ? quadro : r->nrot - 4 + quadro % 4]; b.pad[1] = 0; quadro++; }
        }
        if(r->tela && c->k == 0x7e && c->pc == 0x7206 && w[0x17]){          /* e nas telas do programa aberto em 7E:5000 */
            interrompe(c, w, vetor(w, 0x1501));
            if(r->nrot){ b.pad[0] = r->roteiro[quadro < r->nrot ? quadro : r->nrot - 4 + quadro % 4]; b.pad[1] = 0; quadro++; }
        }
        if(mapa && r->tela){                                                 /* mapa-mundi: a cada quadro, as das linhas marcadas e depois a de video */
            if(!parada && espera(&b, c)){ parada = c->pc; linhas = !(b.ligadas & 0x30) ? 0 : vetor(w, 0x1505) == 0xeea6cf || vetor(w, 0x1505) == 0xeeaa35 ? 2 : 1; }
            if(parada && c->k == 0xee && c->pc == parada){
                if(linhas){ b.linha = linhas == 2 ? 0 : 0xa0; linhas--; interrompe(c, w, vetor(w, 0x1505)); }
                else {
                    parada = 0;
                    interrompe(c, w, vetor(w, 0x1501));
                    if(r->nrot){ b.pad[0] = r->roteiro[quadro < r->nrot ? quadro : r->nrot - 4 + quadro % 4]; b.pad[1] = 0; quadro++; }
                }
            }
        }
        if(c->k == 0xe5 && c->pc == 0xf983) break;                          /* daqui em diante a tela se repete para sempre */
        if(c->k == 0xe5 && rom[0x250000 + c->pc] == 0xa5 && rom[0x250001 + c->pc] == 0x38 && !w[0x538]){      /* a tela do fim: o roteiro traz as portas 1 e 3 do som */
            interrompe(c, w, vetor(w, 0x1501));
            if(r->nrot){ uint16_t v = r->roteiro[quadro < r->nrot ? quadro : r->nrot - 4 + quadro % 4]; b.porta[1] = (uint8_t)v; b.porta[3] = v >> 8; quadro++; }
        }
        b.pc = (uint32_t)c->k << 16 | c->pc;
        if(mapa && n && c->k == 0xee && (c->pc == 0x0122 || c->pc == 0x0395 || c->pc == 0x04fd || c->pc == 0x10a4)) break;   /* comeco de um laco do mapa-mundi */
        if(mapa && n && c->k == 0xee && (pc == 0xee0122 || pc == 0xee0395 || pc == 0xee04fd || pc == 0xee91d2) && (c->pc == 0x83f6 || c->pc == 0x8422 || c->pc == 0x8c48)) break;   /* e de uma nova chegada */
        if(n && c->k == 0xc2 && (c->pc == 0x0019 || c->pc == 0x0081 || (c->pc == 0x0016 && (uint16_t)pc > 0x16))) break;   /* recomeco do laco, teste de fim da luta e nova formacao */
        if(r->tela && n && c->k == 0xc0 && (c->pc == 0x007f || c->pc == 0x0085 || (c->pc == 0x0179 && pc == 0xc0c62b) || c->pc == 0xff00)) break;   /* recomeco do laco do campo e religar o console */
        if(cover && c->k >= 0xc0 && c->k < 0xf0) cover[((c->k - 0xc0u) << 16) | c->pc] = (uint8_t)(1 | c->mf << 1 | c->xf << 2);   /* e a largura de A e X */
        if(cover && c->k == 0x7e) cover[0x300000 | c->pc] = (uint8_t)(1 | c->mf << 1 | c->xf << 2);
        cpu_runOpcode(c);
        if(b.bad) break;
    }
    r->a = c->a; r->x = c->x; r->y = c->y; r->c = c->c; r->steps = n; r->pc = c->sp == 0x1f5 ? 0x00ca : c->pc;   /* $00CA = a batalha acabou: C2:00C5 desempilha P antes do RTL, e quem testa o fim poe FE FF C2 em $01F3 */
    r->bad = b.bad; r->wm = b.wm;
    cpu_free(c);
    return b.bad ? 2 : n >= limit ? 1 : 0;
}
