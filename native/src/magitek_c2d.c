/* Quarto grupo de rotinas do banco C2: a inteligencia dos inimigos, isto e, o
 * interpretador dos roteiros em CF:8700 e a escolha de alvos deles. */
#include <string.h>
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static unsigned mask_of(const uint8_t *w, uint8_t x){ return rd16(w + 0x3018 + x); }
#define SCRIPTS 0x0f8700u
static const uint8_t *script(const uint8_t *rom, unsigned at){ return rom + SCRIPTS + (at & 0xffffu); }
static unsigned command_size(const uint8_t *rom, uint8_t op){ return rom[0x21dafu + (op >= 0xf0 ? op - 0xf0u : 0x0fu)]; }

/* ---- alvos dos roteiros ----
 * code: 00-2F personagem, 30-35 inimigo da formacao, 36 em diante um grupo.
 * `raw` aceita tambem quem nao pode ser alvo. Devolve 1 se sobrou alguem em $B8. */
static unsigned pick_one(uint8_t *w, const uint8_t *rom){
    wr16(w + 0xb8, mg_c2_rand_target(w, rom, (uint16_t)rd16(w + 0xb8)));
    return rd16(w + 0xb8) != 0;
}
unsigned mg_c2_ai_targets(uint8_t *w, const uint8_t *rom, uint8_t code, uint8_t y, unsigned raw){
    int i;
    w[0xb8] = w[0xb9] = 0;
    for(i = 6; i >= 0; i -= 2) if(!(w[0x3ed8 + i] & 0x80)) w[0xb8] |= w[0x3018 + i];
    for(i = 0x0a; i >= 0; i -= 2) if(!(w[0x2002 + i] & 0x80)) w[0xb9] |= w[0x3021 + i];
    if(!raw){ mg_c2_targets_present(w); mg_c2_targets_allowed(w); }
    if(code < 0x30){
        for(i = 6; i >= 0 && w[0x3ed8 + i] != code; i -= 2) {}
        wr16(w + 0xb8, i >= 0 ? w[0x3018 + i] : 0);
        return rd16(w + 0xb8) != 0;
    }
    if(code < 0x36){
        i = (code - 0x30) * 2;
        wr16(w + 0xb8, w[0x2002 + i] & 0x80 ? 0u : (unsigned)w[0x3021 + i] << 8);
        return rd16(w + 0xb8) != 0;
    }
    switch(code){
    case 0x36: wr16(w + 0xb8, mask_of(w, y)); break;                       /* ele mesmo */
    case 0x37: mg_c2_targets_remove_self(w, y); w[0xb8] = 0; break;        /* os outros inimigos */
    case 0x38: w[0xb8] = 0; break;                                         /* todos os inimigos */
    case 0x39: mg_c2_targets_remove_self(w, y); w[0xb8] = 0; return pick_one(w, rom);
    case 0x3a: w[0xb8] = 0; return pick_one(w, rom);
    case 0x3b: mg_c2_targets_dead(w); w[0xb9] = 0; break;
    case 0x3c: mg_c2_targets_dead(w); w[0xb9] = 0; return pick_one(w, rom);
    case 0x3d: mg_c2_targets_dead(w); w[0xb8] = 0; break;
    case 0x3e: mg_c2_targets_dead(w); w[0xb8] = 0; return pick_one(w, rom);
    case 0x3f: mg_c2_targets_reflect(w); w[0xb9] = 0; break;
    case 0x40: mg_c2_targets_reflect(w); w[0xb9] = 0; return pick_one(w, rom);
    case 0x41: mg_c2_targets_reflect(w); w[0xb8] = 0; break;
    case 0x42: mg_c2_targets_reflect(w); w[0xb8] = 0; return pick_one(w, rom);
    case 0x43: w[0xb9] = 0; break;                                         /* todo o grupo */
    case 0x44: w[0xb9] = 0; return pick_one(w, rom);
    case 0x45:                                                             /* quem o atacou por ultimo */
        wr16(w + 0xb8, 0);
        if(w[0x32e0 + y] < 0x0a) wr16(w + 0xb8, mask_of(w, (uint8_t)(w[0x32e0 + y] * 2)));
        break;
    case 0x46: break;                                                      /* todos */
    case 0x47: wr16(w + 0xb8, 0); break;
    case 0x48: case 0x49: case 0x4a: case 0x4b:                            /* lugar no grupo */
        i = (code - 0x48) * 2;
        wr16(w + 0xb8, w[0x3aa0 + i] & 1 ? w[0x3018 + i] : 0);
        break;
    case 0x4c: mg_c2_targets_remove_self(w, y); if(!mg_c2_rand_bit0(w, rom)) return pick_one(w, rom); break;
    case 0x4d:                                                             /* o alvo guardado em $32F5 */
        i = w[0x32f5 + y];
        if(i & 0x80){ wr16(w + 0xb8, 0); break; }
        w[0x32f5 + y] = 0xff;
        wr16(w + 0xb8, mask_of(w, (uint8_t)i));
        mg_c2_targets_present(w);
        break;
    }
    return rd16(w + 0xb8) != 0;
}

/* Alvo citado pela condicao: guarda em $FC e devolve o ator em *who. */
static unsigned named_target(uint8_t *w, const uint8_t *rom, uint8_t y, uint8_t *who){
    uint8_t code = w[0x3a2e];
    unsigned found = mg_c2_ai_targets(w, rom, code, y, 1);
    *who = y;
    if(found){
        wr16(w + 0xfc, rd16(w + 0xb8));
        *who = mg_c2_mask_to_actor(w, (uint16_t)rd16(w + 0xb8));
    }
    if(code == 0x36) w[0xfc] = 0;                 /* o original zera so este byte, duas vezes */
    return found;
}

/* ---- condicoes do comando FC (tabela C2:1D55) ---- */
static unsigned attacker_was(uint8_t *w, uint8_t who){ wr16(w + 0xfc, mask_of(w, who)); return 1; }
static unsigned was_hit_by(uint8_t *w, unsigned slot){                     /* ataque a ou b */
    uint8_t who = w[0x3290 + slot], what = w[0x3d48 + slot];
    if(who & 0x80) return 0;
    return what == w[0x3a2e] || what == w[0x3a2f] ? attacker_was(w, who) : 0;
}
static unsigned with_status(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t who, n;
    unsigned table, bit, found;
    int i;
    if(!named_target(w, rom, y, &who)) return 0;
    if(w[0x3a2f] >= 0x10) wr16(w + 0xfc, rd16(w + 0xfc) & rd16(w + 0x3a74));
    table = w[0x3a2f] & 0x10 ? 0x3ef8 : 0x3ee4;
    n = w[0x3a2f] &= 0xef;
    wr16(w + 0xfa, table);
    n %= 17;                                      /* o original gira 17 bits (A e carry) */
    bit = n < 16 ? 1u << n : 0;
    wr16(w + 0xee, bit);
    for(i = 0x12; i >= 0; i -= 2)
        if(!(rd16(w + table + i) & bit)) wr16(w + 0xfc, rd16(w + 0xfc) & ~mask_of(w, (uint8_t)i));
    found = rd16(w + 0xfc);
    if(!found) return 0;
    wr16(w + 0xfc, mg_c2_rand_target(w, rom, (uint16_t)found));
    return 1;
}
static unsigned level_at_least(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t who;
    return named_target(w, rom, y, &who) && w[0x3b18 + who] >= w[0x3a2f];
}
static unsigned variable_at_least(uint8_t *w, uint8_t y){
    mg_c2_ai_var_get(w, w[0x3a2e], y);
    return w[0xee] >= w[0x3a2f];
}
static unsigned variable_bit(uint8_t *w, uint8_t y){
    mg_c2_ai_var_get(w, w[0x3a2e], y);
    return (w[0xee] & mg_c2_bit_from_index(w[0x3a2f])) != 0;
}
static unsigned all_bits(const uint8_t *w, uint8_t v){ return (v & w[0x3a2e]) == w[0x3a2e]; }

/* n = condicao, y = inimigo; $3A2E e $3A2F sao os parametros. */
unsigned mg_c2_ai_condition(uint8_t *w, const uint8_t *rom, uint8_t n, uint8_t y){
    uint8_t who, a = w[0x3a2e], b = w[0x3a2f];
    switch(n){
    case 0x01: return was_hit_by(w, y);                                    /* comando */
    case 0x02: return was_hit_by(w, y + 1u);                               /* magia */
    case 0x03: return was_hit_by(w, y + 0x14u);                            /* item */
    case 0x04:                                                             /* elemento */
        who = w[0x3290 + y + 0x15];
        return !(who & 0x80) && (w[0x3d48 + y + 0x15] & a) ? attacker_was(w, who) : 0;
    case 0x05: who = w[0x327c + y]; return who & 0x80 ? 0 : attacker_was(w, who);
    case 0x06: return named_target(w, rom, y, &who) && b * 128u >= rd16(w + 0x3bf4 + who);
    case 0x07: return named_target(w, rom, y, &who) && b >= rd16(w + 0x3c08 + who);
    case 0x08: return with_status(w, rom, y);
    case 0x09: return !with_status(w, rom, y);
    case 0x0b: return rd16(w + 0x3dc0 + y) >> 1 >= rd16(w + 0x3a2e);       /* relogio dele */
    case 0x0c: return !variable_at_least(w, y);
    case 0x0d: return variable_at_least(w, y);
    case 0x0e: return !level_at_least(w, rom, y);
    case 0x0f: return level_at_least(w, rom, y);
    case 0x10: return w[0x3eca] <= 1;
    case 0x11: mg_c2_ai_default_target(w, y); return all_bits(w, w[0x3a75]);
    case 0x12: w[0xf8] = 0; mg_c2_ai_default_target(w, y); return all_bits(w, w[0x3a73] ^ w[0x3a75]);
    case 0x13: return a ? b >= w[0x3a77] : w[0x3a76] >= b;                 /* quantos restam */
    case 0x14: return variable_bit(w, y);
    case 0x15: return !variable_bit(w, y);
    case 0x16: return rd16(w + 0x3a44) >> 1 >= rd16(w + 0x3a2e);           /* relogio da luta */
    case 0x17: return named_target(w, rom, y, &who);
    case 0x18: return !(w[0x1edf] & 8);
    case 0x19: return (w[0x3019 + y] & a) != 0;
    case 0x1a: return named_target(w, rom, y, &who) && (w[0x3be0 + who] & b);
    case 0x1b: return rd16(w + 0x3a2e) == rd16(w + 0x11e0);
    case 0x1c: w[0xf8] = 0; return 1;
    }
    return 0;
}

/* ---- interpretador ---- */
/* Avanca ate o proximo FE ou FF; devolve esse byte e o endereco seguinte. */
uint8_t mg_c2_ai_skip(const uint8_t *rom, uint16_t at, uint16_t *next){
    uint8_t op;
    while((op = *script(rom, at)) < 0xfe) at = (uint16_t)(at + command_size(rom, op));
    *next = (uint16_t)(at + 1);
    return op;
}
/* Um dos tres parametros, por acaso; 0 em *ok quando sair FE (nada). */
static uint8_t one_of_three(uint8_t *w, const uint8_t *rom, int *ok){
    uint8_t a = w[0x3a2d + mg_c2_rand_below(w, rom, 3)];
    *ok = a != 0xfe;
    return a;
}
static void queue_attack(uint8_t *w, const uint8_t *rom, uint8_t x, uint16_t action){
    wr16(w + 0xb8, w[0x3ee5 + x] & 0x20 ? 0 : rd16(w + 0xfc));             /* confuso: alvo ao acaso */
    action = mg_c2_roulette_fix(action);
    mg_c2_command_delay(w, rom, x, (uint8_t)action, (uint8_t)(action >> 8));
    mg_c2_action_default(w, rom, x);
}
static void queue_internal(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t code){
    w[0x3a7b] = w[0x3a2d];
    w[0x3a7a] = code;
    wr16(w + 0xb8, rd16(w + 0x3a2e));
    mg_c2_action_default(w, rom, x);
}

/* $F0 = onde ler, $F2 = onde recomecar, $F4 = bloco ja usado, $F5 = bloco atual. */
void mg_c2_ai_run(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint16_t next;
    uint8_t op, a;
    int ok;
    wr16(w + 0xfc, rd16(w + 0xb8));
    wr16(w + 0xfe, rd16(w + 0xb8));
    w[0xf5] = 0;
    w[0xf6] = x;
    w[0xf8] = w[0x3a98];
    for(;;){
        mg_c2_ai_fetch(w, rom);
        if(w[0x3a2c] < 0xfc && w[0xf5] == w[0xf4]){                       /* continua de onde parou */
            w[0xf4] = 0xff;
            wr16(w + 0xf0, rd16(w + 0xf2));
            mg_c2_ai_fetch(w, rom);
        }
        op = w[0x3a2c];
        wr16(w + 0xf0, rd16(w + 0xf0) + command_size(rom, op));
        if(w[0xf8] && op < 0xfc) goto skip;
        if(op < 0xf0){ queue_attack(w, rom, x, mg_c2_attack_command(rom, op)); continue; }
        switch(op){
        case 0xf0: a = one_of_three(w, rom, &ok); if(ok) queue_attack(w, rom, x, mg_c2_attack_command(rom, a)); break;
        case 0xf1: mg_c2_ai_targets(w, rom, w[0x3a2d], x, 0); wr16(w + 0xfc, rd16(w + 0xb8)); break;
        case 0xf2: queue_internal(w, rom, x, 0x20); break;
        case 0xf3: queue_internal(w, rom, x, 0x21); break;
        case 0xf4: a = one_of_three(w, rom, &ok); if(ok) queue_attack(w, rom, x, a); break;
        case 0xf5: if(!w[0x3a2f]) w[0x3a2f] = w[0x3019 + x]; queue_internal(w, rom, x, 0x24); break;
        case 0xf6:                                                         /* usa ou arremessa um item */
            op = w[0x3a2d] ? 8 : 1;
            w[0x3a2d] = w[0x3a2e];
            a = one_of_three(w, rom, &ok);
            if(ok) queue_attack(w, rom, x, (uint16_t)(a << 8 | op));
            break;
        case 0xf7: w[0x3a7a] = 0x23; w[0x3a7b] = w[0x3a2d]; mg_c2_action_default(w, rom, x); break;
        case 0xf8: queue_internal(w, rom, x, 0x2e); break;
        case 0xf9: queue_internal(w, rom, x, 0x2f); break;
        case 0xfa: queue_internal(w, rom, x, 0x2b); break;
        case 0xfb: queue_internal(w, rom, x, 0x30); break;
        case 0xfc: if(mg_c2_ai_condition(w, rom, w[0x3a2d], x)) break; goto skip;
        case 0xfd: wr16(w + 0xf2, rd16(w + 0xf0)); return;                 /* espera o proximo turno */
        default: w[0xf5] = 0xff; return;
        }
        continue;
    skip:                                                                  /* proximo bloco */
        wr16(w + 0xfc, rd16(w + 0xfe));
        if(mg_c2_ai_skip(rom, (uint16_t)rd16(w + 0xf0), &next) == 0xff){ w[0xf5] = 0xff; return; }
        wr16(w + 0xf0, next);
        w[0xf5]++;
        w[0xf8] = w[0x3a98];
    }
}

/* Turno normal: roteiro principal do inimigo. */
void mg_c2_ai_turn(uint8_t *w, const uint8_t *rom, uint8_t x){
    wr16(w + 0x3a98, 0);
    wr16(w + 0xf0, rd16(w + 0x3254 + x));
    wr16(w + 0xf2, rd16(w + 0x3d0c + x));
    wr16(w + 0xf4, rd16(w + 0x3240 + x));
    mg_c2_ai_run(w, rom, x);
    wr16(w + 0x3d0c + x, rd16(w + 0xf2));
    w[0x3240 + x] = w[0xf5];
}

/* Inimigo controlado sem ordem: um dos quatro golpes do menu de controle. */
void mg_c2_control_attack(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned at = (rd16(w + 0x1ff9 + x) * 4u) & 0xffffu, i;
    uint8_t a;
    uint16_t c;
    memcpy(w + 0xf0, rom + 0xf3d00u + at, 4);
    w[0xee] = 0;
    i = mg_c2_rand(w, rom) & 3;
    while(w[0xf0 + i] == 0xff){
        if(i--) continue;
        if(!++w[0xee]) { i = 0; break; }                                   /* sem nenhum golpe */
        i = 3;
    }
    a = w[0xf0 + i];
    if(w[0x3ee5 + x] & 0x10) a = 0xee;
    c = mg_c2_attack_command(rom, a);
    mg_c2_command_delay(w, rom, x, (uint8_t)c, (uint8_t)(c >> 8));
    mg_c2_action_normal(w, rom, x);
}
