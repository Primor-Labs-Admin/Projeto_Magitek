/* Compara o programa de som em C (magitek_spc.c) com o da ROM, rodado pelo interprete do LakeSnes, sem chip nem jogo:
 * os dois recebem a mesma memoria, os mesmos pedidos e o mesmo relogio, e a cada volta do laco principal a memoria e as
 * escritas nos registradores tem de ser iguais.
 *   confere_som ROM toca VOLTAS     musicas da ROM, uma por uma, com efeitos e pedidos sorteados por cima
 *   confere_som ROM sorteia VEZES   musicas inventadas: todos os comandos, com argumentos ao acaso
 * Montar: cc -O2 -Inative/include -Ioracle/lakesnes tools/descomp/confere_som.c native/src/magitek_spc.c
 *   oracle/lakesnes/spc.c oracle/lakesnes/statehandler.c -o confere_som
 * Com -DMG_SPC_MEASURE escreve em stderr, a cada volta, os ciclos do original e as contagens de SPEND. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "magitek_spc.h"
#include "spc.h"
#define LOG 200000
#ifdef MG_SPC_MEASURE
extern unsigned mg_spc_counts[]; extern const unsigned mg_spc_kinds;
#endif
typedef struct { uint8_t m[65536], ports[4], late[4], chip[128], at, ticks, control; const uint8_t *feed; unsigned left, due, n; uint32_t log[LOG]; } Side;
static Side O, N; static Spc *spc; static MgSpc c; static uint8_t *rom; static unsigned long steps;
static uint8_t seen[0x2000]; static unsigned events[16];
static uint32_t seed = 1;
static unsigned rnd(unsigned n){ seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed % n; }
/* A CPU, durante um envio: poe quatro portas de cada vez, e as seguintes pouco depois de o som responder. */
static void feed(Side *s){ if(s->left){ memcpy(s->ports, s->feed, 4); s->feed += 4; s->left--; } }
static uint8_t get(Side *s, uint16_t a){
    uint8_t v;
    if(a == 0xf2) return s->at;
    if(a == 0xf3) return s->chip[s->at & 127];
    if(a == 0xf4 && s->due && !--s->due) feed(s);
    if(a >= 0xf4 && a <= 0xf7) return s->ports[a - 0xf4];
    if(a == 0xfd){                                                         /* `late`: o pedido chega no meio do passo */
        v = s->ticks; s->ticks = 0;
        if(v && s->late[0]){ memcpy(s->ports, s->late, 4); s->late[0] = 0; }
        return v;
    }
    if(a == 0xfe) return 1;
    return a >= 0xf0 && a < 0x100 ? 0 : s->m[a];
}
static void set(Side *s, uint16_t a, uint8_t v){
    if(a >= 0xf0 && a < 0x100){
        if(a == 0xf2) s->at = v;
        else if(s->n < LOG) s->log[s->n++] = (uint32_t)(a == 0xf3 ? s->at : 0) << 16 | (a & 0xffu) << 8 | v;
        if(a == 0xf3 && s->at < 128) s->chip[s->at] = v;
        if(a == 0xf1){ if(v & 16) s->ports[0] = s->ports[1] = 0; if(v & 32) s->ports[2] = s->ports[3] = 0; }
        if(a == 0xf4 && s->left && v) s->due = 6;
    }
    s->m[a] = v;
}
static unsigned long cycles;
static uint8_t o_get(void *u, uint16_t a){ (void)u; cycles++; return get(&O, a); }
static void o_set(void *u, uint16_t a, uint8_t v){ (void)u; cycles++; set(&O, a, v); }
static void o_idle(void *u, bool w){ (void)u; (void)w; cycles++; }
static uint8_t n_get(void *u, uint16_t a){ (void)u; return get(&N, a); }
static void n_set(void *u, uint16_t a, uint8_t v){ (void)u; set(&N, a, v); }
static void n_tell(void *u, MgSpcEvent e, unsigned a, unsigned b){ (void)u; (void)a; (void)b; events[e]++; }
/* Uma volta do original, do laco principal ate ele; 0 se nao terminou. */
static int turn(void){
    unsigned long i;
    for(i = 0; i < 3000000; i++){
        if(!spc->step){ if(i && spc->pc == 0x0272 && spc->sp == 0xff) return 1; if(spc->pc < 0x2000) seen[spc->pc] = 1; }
        spc_runOpcode(spc);
        if(spc->pc >= 0x1990 && !spc->step) return 0;
    }
    return 0;
}
static int differs(const char *what){
    unsigned i, bad = 0;
    for(i = 0; i < O.n || i < N.n; i++) if(i >= O.n || i >= N.n || O.log[i] != N.log[i]){
        printf("%s: escrita %u: original %06X C %06X (%u e %u)\n", what, i, i < O.n ? O.log[i] : 0xffffff, i < N.n ? N.log[i] : 0xffffff, O.n, N.n); bad = 1; break; }
    for(i = 0; i < 65536; i++) if(O.m[i] != N.m[i] && !(i >= 0x1c0 && i < 0x200) && !(i >= 0xf0 && i < 0x100)){
        if(bad++ < 12) printf("%s: %04X original %02X C %02X\n", what, i, O.m[i], N.m[i]); }
    if(memcmp(O.ports, N.ports, 4)){ printf("%s: portas\n", what); bad = 1; }
    return bad != 0;
}
static void place(void){ spc->pc = 0x272; spc->sp = 0xff; spc->step = spc->bstep = 0; spc->p = false; spc->resetWanted = false; spc->stopped = false; }
static int both(const char *what, const uint8_t *data, unsigned left){
    unsigned i;
    cycles = 0; O.n = N.n = 0; O.feed = N.feed = data; O.left = N.left = left; O.due = N.due = 0;
    do if(!turn()) return -1; while(O.ports[0] || O.ticks);
    for(i = 0; i < 1000000; i++){ mg_spc_run(&c); if(mg_spc_idle(&c) && !N.ports[0] && !N.ticks) break; }
    steps++;
#ifdef MG_SPC_MEASURE
    if(!left){                                                             /* ciclos do original, e quantas vezes cada coisa aconteceu */
        fprintf(stderr, "%lu", cycles); for(i = 0; i < mg_spc_kinds; i++) fprintf(stderr, " %u", mg_spc_counts[i]);
        fputc('\n', stderr);
    }
    memset(mg_spc_counts, 0, mg_spc_kinds * sizeof *mg_spc_counts);
#endif
    return differs(what);
}
static unsigned r16(unsigned a){ return rom[a] | (unsigned)rom[a + 1] << 8; }
static void ask(unsigned a, unsigned b, unsigned d, unsigned e){ uint8_t p[4] = { (uint8_t)a, (uint8_t)b, (uint8_t)d, (uint8_t)e }; memcpy(O.ports, p, 4); memcpy(N.ports, p, 4); }
static void tick(unsigned v){ O.ticks = N.ticks = (uint8_t)v; }
static int start(void){                                                    /* o programa e as tabelas, e o comeco */
    unsigned x; unsigned long i;
    memset(&O, 0, sizeof O);
    for(x = 0; x < 12; x += 2){ unsigned at = 0x50000 + r16(0x50010 + x); memcpy(O.m + r16(0x5001c + x), rom + at + 2, r16(at)); }
    N = O; spc_reset(spc, true); place(); spc->pc = 0x200;
    for(i = 0; i < 1000000 && !(spc->pc == 0x272 && !spc->step); i++) spc_runOpcode(spc);
    mg_spc_boot(&c); for(i = 0; i < 1000 && !mg_spc_idle(&c); i++) mg_spc_run(&c);
    return differs("inicio");
}
static uint8_t list[4 * 40000];
static unsigned blocks;
static void item(unsigned a, unsigned b, unsigned d, unsigned e){ uint8_t *p = list + 4 * blocks++; p[0] = (uint8_t)a; p[1] = (uint8_t)b; p[2] = (uint8_t)d; p[3] = (uint8_t)e; }
/* Envia `size` bytes para `at`, de `kind` em `kind`, como o jogo. */
static void send(unsigned at, const uint8_t *from, unsigned size, unsigned kind){
    unsigned i, n = 1;
    item(0xf0, kind, at, at >> 8);
    for(i = 0; i < size; i += kind, n = n % 0x6f + 1)
        item(n, from[i], kind == 1 ? 0 : from[i + (kind == 3)], from[i + kind - 1]);
}
static int song_go(const char *what, unsigned how, unsigned id, unsigned volume){
    item(0xf0, 0xf0, 0, 0); 
    ask(how, id, volume, 0); tick(0);
    return both(what, list, blocks);
}
static int random_request(void){
    static const uint8_t kinds[] = { 0x18, 0x18, 0x18, 0x18, 0x20, 0x20, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x89, 0xf1, 0xf2, 0xf0, 0xf3, 0xf4, 0xf5, 0xf6, 0xfc, 0xfd, 0xff };
    unsigned k = kinds[rnd(sizeof kinds)], a = rnd(256), b = rnd(4) ? rnd(256) : 0; char t[64];
    if(k == 0x20) k += rnd(16);
    if(rnd(3) == 0) a = 0;
    if(k == 0xf4) a &= rnd(256) & rnd(256);
    if(k == 0xf5) a = rnd(3) == 0;
    if(k == 0xf6) a = rnd(4) == 0;
    if(k == 0xff){ a = 1 + rnd(2); b = rnd(4) == 0; }
    if(k >= 0x80 && k < 0x86) a &= 63;
    sprintf(t, "pedido %02X %02X %02X", k, a, b);
    if(rnd(2)){ uint8_t p[4] = { (uint8_t)k, (uint8_t)a, (uint8_t)b, 0 }; memcpy(O.late, p, 4); memcpy(N.late, p, 4); tick(1); }
    else{ ask(k, a, b, 0); if(rnd(2)) tick(1); }
    return both(t, list, 0);
}
static int play(unsigned turns, unsigned often, const char *name){
    unsigned i, k; int r; char t[80];
    for(i = 0; i < turns; i++){
        sprintf(t, "%s volta %u", name, i);
        if(often && !rnd(often)){ r = random_request(); if(r){ printf("  em %s\n", t); return r; } }
        for(k = 9; k < 128; k += 16) O.chip[k] = N.chip[k] = (uint8_t)rnd(256);
        tick(1); r = both(t, list, 0); if(r){ printf("  em %s\n", t); return r; }
    }
    return 0;
}
int main(int n, char **v){
    static uint8_t samples[0x40], data[0x1000]; unsigned id, count, i, k, stuck = 0, many = n > 3 ? (unsigned)atoi(v[3]) : 2000; FILE *f = n > 2 ? fopen(v[1], "rb") : NULL; int r;
    rom = malloc(0x300000);
    if(!f || fread(rom, 1, 0x300000, f) != 0x300000){ puts("uso: confere_som ROM toca|sorteia N"); return 2; }
    fclose(f); if(n > 4) seed = (uint32_t)atoi(v[4]) * 2654435761u | 1;
    spc = spc_init(NULL, o_get, o_set, o_idle); c.m = N.m; c.in = n_get; c.out = n_set; c.tell = n_tell;
    if(start()) return 1;
    if(v[2][0] == 't'){
        count = rom[0x53c5e];
        for(id = 0; id < count; id++){
            unsigned at = 0x53e96 + 3 * id, from = (rom[at] | rom[at + 1] << 8 | (unsigned)rom[at + 2] << 16) - 0xc00000u, size = r16(from); char t[40];
            blocks = 0; for(i = 0; i < 0x40; i++) samples[i] = (uint8_t)rnd(256);
            send(0x1b80, samples, 0x40, 2);
            for(i = 0; i < 0x40; i++) samples[i] = (uint8_t)rnd(256);
            send(0x1a20, samples, 0x20, 2); send(0x1c00, rom + from + 2, (size + 1) & ~1u, 2);
            sprintf(t, "musica %u", id);
            k = rnd(4); if((r = song_go(t, k == 0 ? 0x14 : k == 1 ? 0x11 : k == 2 ? 0x15 : 0x10, id, 255)) || (r = play(many, 60, t))){ printf("%s: %s\n", t, r < 0 ? "o original nao voltou" : "DIFERENTE"); return 1; }
            blocks = 0; send(0x2c00, rom + 0x5205e, 0x400, 1 + rnd(2));    /* os efeitos, em outro lugar e de volta */
            item(0xf0, 7, 0x00, 0x2c); item(1, 0, 0x00, 0xd0); item(2, 0, 0x00, 0x02); item(3, 0, 0x00, 0xd0); item(4, 0, 0x00, 0x2c); item(5, 0, 0x00, 0x02);
            item(0xf0, 0xf0, 0, 0); ask(0xfe, 0, 0, 0); tick(rnd(2)); if(both("envio", list, blocks)) return 1;
            if(rnd(2) && O.m[0x52]){                                       /* luta: guarda a musica, toca outra e volta */
                blocks = 0; if(song_go("luta", 0x14, 0xaa, 200) || play(200, rnd(2) * 200, "luta")) return 1;
                blocks = 0; if(song_go("volta", 0x10, id, 200) || play(300, 60, "volta")) return 1;
            }
        }
    }else for(id = 0; id < many; id++){
        char t[40]; unsigned size = 0x400;
        for(i = 0; i < 0x26; i += 2){ k = i == 0 ? 0 : i == 2 ? 0x26 + size : 0x26 + rnd(size - 40); if(i > 2 && !rnd(8)) k = 0x26 + size; data[i] = (uint8_t)k; data[i + 1] = (uint8_t)(k >> 8); }
        for(i = 0x26; i < 0x26 + size; i++){
            k = rnd(100);
            data[i] = (uint8_t)(k < 45 ? rnd(0xa8) : k < 52 ? 0xa8 + rnd(28) : k < 75 ? 0xc4 + rnd(60) : k < 90 ? rnd(256) : rnd(16));
            if(data[i] >= 0xeb && data[i] < 0xf0 && rnd(5)) data[i] = 0xe2;
            if(id % 3 == 0 && k >= 52 && k < 90){ static const uint8_t loops[] = { 0xe2, 0xe3, 0xe3, 0xf5 }; data[i] = loops[rnd(4)]; }   /* repeticoes dentro de repeticoes */
            if(id % 3 == 0 && i < size && !rnd(60)){                        /* mais fundo que os quatro lugares */
                unsigned deep = 3 + rnd(4), j;
                for(j = 0; j < deep; j++){ data[i++] = 0xe2; data[i++] = (uint8_t)(1 + rnd(2)); }
                data[i++] = 8; if(rnd(2)){ data[i++] = 0xf5; data[i++] = (uint8_t)(1 + rnd(3)); data[i++] = 0x26; data[i++] = 1; }
                for(j = 1; j < deep; j++) data[i++] = 0xe3;
                data[i] = 0xe3;
            }
            if((data[i] == 0xc9 || data[i] == 0xcb) && i < size){ data[++i] = (uint8_t)rnd(3); data[++i] = (uint8_t)rnd(9); data[++i] = (uint8_t)rnd(256); }
            else if(data[i] == 0xe2 && i < size) data[++i] = (uint8_t)rnd(3);
            if(data[i] == 0xf6 || data[i] == 0xf5 || data[i] == 0xfc){ unsigned to = 0x26 + rnd(size); if(i + 4 < 0x26 + size){ if(data[i] == 0xf5) data[++i] = (uint8_t)rnd(4); data[++i] = (uint8_t)to; data[++i] = (uint8_t)(to >> 8); } }
        }
        for(i = 0; i < 0x40; i++) samples[i] = (uint8_t)rnd(256);
        sprintf(t, "sorteio %u", id);
        if(start()) return 1;
        blocks = 0; send(0x1a80, samples, 0x40, 1 + rnd(2)); send(0x1a00, samples + 3, 0x30, 3); send(0x1c00, data, 0x26 + size, 2);
        if((r = song_go(t, rnd(2) ? 0x10 : 0x11, id & 255, rnd(256))) == 0) r = play(400, 40, t);
        if(r > 0){ printf("%s: DIFERENTE\n", t); return 1; }
        stuck += r < 0;
    }
    printf("iguais: %lu voltas; %u sorteios em que o original nao voltou\navisos:", steps, stuck);
    for(i = 0; i < 11; i++) printf(" %u", events[i]);
    puts("");
    if(getenv("PASSOU") && (f = fopen(getenv("PASSOU"), "wb"))){ fwrite(seen, 1, sizeof seen, f); fclose(f); }
    return 0;
}
