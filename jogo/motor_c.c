#include "motor_c.h"

#include <stdlib.h>
#include <string.h>
#include "codigo_da_rom.h"
#include "magitek_c5.h"
#include "magitek_game.h"
#include "magitek_hw.h"
#include "magitek_mods.h"
#include "nucleo.h"
#include "som_c.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <ucontext.h>
#endif

#define PILHA (4 << 20)
#define SAVE 8192
#define DESCANSO 30          /* quadros entre duas copias do descanso, enquanto o jogo anda no mapa */
#define LONGE (30 * 60 * 60) /* quadros: mais do que isto sem descanso, o ponto demoraria demais para abrir */
#define TROCA_SAVE 0xffffffffu /* no diario, em vez de botoes: seguem os 8 KB de um save que o programa trocou */

typedef struct { uint8_t* d; size_t n, cabe; } Pacote;

typedef struct Motor {
  Snes* snes;
  const uint8_t* rom;
  uint32_t rom_crc;
  bool no_fim;      /* parado no fim de um quadro, na espera do proprio jogo */
  unsigned lugar;   /* de onde a corrotina comeca: MG_HW_REST_NONE = ligar o console */
  bool novo;        /* ainda nao andou */
  MgHwState hw;
#ifdef _WIN32
  LPVOID fibra;
#else
  ucontext_t fibra;
#endif
  void* pilha;
  /* o ultimo descanso (vazio: ligar o console com `save`) e o que se apertou desde ele */
  uint8_t* base; int base_n;
  uint8_t save[SAVE];
  Pacote diario;    /* pares de 32 bits: botoes, quadros */
  unsigned quadros;
  /* um ponto que esta sendo refeito */
  uint8_t* refaz; size_t refaz_n, refaz_i;
  uint32_t refaz_resta, refaz_ram, refaz_video;
  bool refazendo;
} Motor;
static Motor motores[MOTOR_C_COPIAS];
static Motor* m; /* o que esta andando agora */

static Motor* de(const Snes* s) {
  for (int i = 0; i < MOTOR_C_COPIAS; i++) if (motores[i].snes == s) return &motores[i];
  return NULL;
}

/* ---- o jogo em C nao devolve o controle: ele corre numa pilha propria, que para no fim de cada quadro ---- */
/* A ROM inventada dos testes do pacote (tools/jogo/rom_de_teste.py) nao tem jogo: um fundo azul, o save marcado e uma
 * conta de quadros, para conferir as pilhas, os arquivos e os pontos onde a ROM de verdade nao esta. */
static void corre_teste(uint8_t* w) {
  const uint8_t modulo[4] = { 0x5c, 0, 0, 0xc0 };
  memcpy(w + 0x1500, modulo, 4);
  m->snes->cart->ram[0] = 0x5a;
  mg_hw_out(0x2100, 0x80); mg_hw_out(0x2121, 0); mg_hw_out(0x2122, 0); mg_hw_out(0x2122, 0x28); mg_hw_out(0x2100, 0x0f);
  for (;;) { mg_hw_wait(); if (!++w[0x1f00]) w[0x1f01]++; w[0x1f02] ^= (uint8_t)mg_hw_pad(0); w[0x1f03] ^= (uint8_t)(mg_hw_pad(0) >> 8); }
}
static void corre(void) {
  if (!memcmp(m->rom + 0xffc0, "MAGITEK TESTE", 13)) corre_teste(m->snes->ram);
  if (m->lugar == MG_HW_REST_NONE) mg_game(m->snes->ram, m->rom);
  else mg_game_resume(m->snes->ram, m->rom, m->lugar);
}
#ifdef _WIN32
static LPVOID programa;
static VOID CALLBACK entrada(LPVOID u) { (void)u; corre(); }
static bool cria_pilha(Motor* q) {
  if (!programa) programa = ConvertThreadToFiber(NULL);
  if (q->fibra) DeleteFiber(q->fibra);
  q->fibra = programa ? CreateFiber(PILHA, entrada, NULL) : NULL;
  return q->fibra != NULL;
}
static void larga_pilha(Motor* q) { if (q->fibra) DeleteFiber(q->fibra); q->fibra = NULL; }
static void entra(void) { SwitchToFiber(m->fibra); }
static void devolve(void) { SwitchToFiber(programa); }
#else
static ucontext_t programa;
static bool cria_pilha(Motor* q) {
  if (!q->pilha) q->pilha = malloc(PILHA);
  if (!q->pilha || getcontext(&q->fibra)) return false;
  q->fibra.uc_stack.ss_sp = q->pilha; q->fibra.uc_stack.ss_size = PILHA; q->fibra.uc_link = NULL;
  makecontext(&q->fibra, corre, 0);
  return true;
}
static void larga_pilha(Motor* q) { free(q->pilha); q->pilha = NULL; }
static void entra(void) { swapcontext(&programa, &m->fibra); }
static void devolve(void) { swapcontext(&m->fibra, &programa); }
#endif

/* ---- o que o jogo em C pede do video e do som ---- */
static void passa(void) {
  Snes* s = m->snes;
  bool antes = s->inVblank;
  snes_cpuIdle(s, false);
  if (s->inVblank && !antes) devolve();
}
static void ate_apagar(void* u) {
  (void)u;
  while (m->snes->inVblank) passa();
  m->no_fim = true;
  while (!m->snes->inVblank) passa();
  m->no_fim = false;
}
static void ate_linha(void* u) {
  const Snes* s = m->snes;
  (void)u;
  if (!(mg_hw_interrupts() & 0x30) || (!s->inVblank && s->vPos > s->vTimer)) return;
  while (s->vPos == s->vTimer) passa();
  while (s->vPos != s->vTimer) passa();
}
static void ate_imagem(void* u) { (void)u; while (m->snes->inVblank || m->snes->vPos < 30) passa(); }
/* uma volta do laco de espera do original leva uns 70 ciclos */
static uint8_t porta(void* u, unsigned qual) { (void)u; for (int i = 0; i < 12; i++) passa(); return snes_read(m->snes, 0x2140 + qual); }
static void escreve(void* u, uint16_t reg, uint8_t v) {
  (void)u;
  if (reg == MG_HW_SOUND_START) { mg_c5_start(m->snes->ram, m->rom); return; }
  if (reg == MG_HW_SOUND) { mg_c5_command(m->snes->ram, m->rom); return; }
  if (reg < 0x2100 || reg >= 0x4380) return; /* a marca de uma chamada de modulo */
  snes_write(m->snes, reg, v);
  if (reg == 0x420b) while (m->snes->dma->dmaState) passa();
}

static bool comeca(Motor* q, unsigned onde) {
  Snes* s = q->snes;
  m = q;
  q->lugar = onde;
  mg_hw_rest(MG_HW_REST_NONE);
  mg_hw_set_hook(escreve, NULL); mg_hw_set_wait(ate_apagar, NULL); mg_hw_set_wait_line(ate_linha, NULL);
  mg_hw_set_wait_picture(ate_imagem, NULL); mg_hw_set_sound_reader(porta, NULL); mg_hw_set_sram(s->cart->ram);
  mg_hw_wram_seek(onde == MG_HW_REST_NONE ? 0 : s->ramAdr);
  mg_hw_set_interrupts(onde == MG_HW_REST_NONE ? 0 : (uint8_t)(s->nmiEnabled << 7 | s->vIrqEnabled << 5 | s->hIrqEnabled << 4 | s->autoJoyRead));
  mg_hw_keep(&q->hw);
  q->no_fim = false;
  som_c_liga(s, onde == MG_HW_REST_NONE);
  return cria_pilha(q);
}

static void anda(Motor* q) {
  m = q;
  mg_hw_put(&q->hw);
  mg_game_link(q->rom);
  mg_hw_set_pads(q->snes->portAutoRead[0], 0); /* o console le o controle sozinho no comeco do apagar: o que valia no fim do quadro anterior */
  entra();
  mg_hw_keep(&q->hw);
}

/* ---- descanso ---- */
/* O original, no fim de um quadro, esta sempre num destes tres lacos, com a pilha nesta altura. */
static const struct { uint32_t laco; uint8_t fim; uint16_t pilha; } espera[] = {
  [MG_HW_REST_FIELD] = { 0xc00566, 2, 0x15fd }, [MG_HW_REST_FOOT] = { 0xee049a, 2, 0x15f1 }, [MG_HW_REST_SHIP] = { 0xee0238, 3, 0x15f1 } };


static unsigned descanso_do_processador(const Snes* s) {
  const Cpu* c = s->cpu;
  uint32_t pc = (uint32_t)c->k << 16 | c->pc;
  for (unsigned i = MG_HW_REST_FIELD; i <= MG_HW_REST_SHIP; i++)
    if ((pc == espera[i].laco || pc == espera[i].laco + espera[i].fim) && c->sp == espera[i].pilha && c->nmiWanted) return i;
  return MG_HW_REST_NONE;
}

static unsigned descanso(const Motor* q) { return q->no_fim && som_c_parado(q->snes) ? q->hw.resting : MG_HW_REST_NONE; }

/* Deixa os registradores do processador como o original os teria aqui: o arquivo e um estado comum. */
static void prepara(Motor* q, unsigned onde) {
  Snes* s = q->snes;
  uint8_t* p = s->ram + 0x1500;
  Cpu* c = s->cpu;
  som_c_prepara_estado(s);
  c->k = (uint8_t)(espera[onde].laco >> 16); c->pc = (uint16_t)espera[onde].laco; c->sp = espera[onde].pilha;
  c->a = c->x = c->y = c->dp = 0; c->db = 0;
  c->c = c->z = c->v = c->n = c->i = c->d = c->xf = c->e = false; c->mf = true;
  c->waiting = c->stopped = c->irqWanted = c->intWanted = c->intDelay = c->resetWanted = false; c->nmiWanted = true;
  s->ramAdr = q->hw.at;
  if (onde == MG_HW_REST_FIELD) { p[0xfe] = 0xac; p[0xff] = 0; return; }
  /* o mapa-mundi foi chamado por C0:0397, que antes guardou P, B, D, Y, X e A */
  unsigned guia = s->ram[0x1fa6] | s->ram[0x1fa7] << 8;
  const uint8_t pilha[14] = { 0xfa, 0x03, 0xc0, 0x20, 0, 0, 0, (uint8_t)(guia / 41), 0, (uint8_t)guia, (uint8_t)(guia >> 8), s->ram[0x11fc], 0xa0, 0 };
  memcpy(p + 0xf2, pilha, sizeof pilha);
}

/* ---- o diario ---- */
static bool junta(Pacote* p, const void* d, size_t n) {
  if (p->n + n > p->cabe) {
    size_t cabe = (p->n + n) * 2;
    uint8_t* novo = realloc(p->d, cabe);
    if (!novo) return false;
    p->d = novo; p->cabe = cabe;
  }
  memcpy(p->d + p->n, d, n);
  p->n += n;
  return true;
}
static uint32_t l32(const uint8_t* d) { return d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24; }
static bool j32(Pacote* p, uint32_t v) { const uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) }; return junta(p, b, 4); }

static void anota(Motor* q, uint32_t botoes) {
  Pacote* p = &q->diario;
  q->quadros++;
  if (q->quadros > LONGE) return;
  if (p->n >= 8 && l32(p->d + p->n - 8) == botoes && l32(p->d + p->n - 4) < 0x7fffffff) {
    uint32_t v = l32(p->d + p->n - 4) + 1;
    p->n -= 4;
    j32(p, v);
  } else if (!j32(p, botoes) || !j32(p, 1)) q->quadros = LONGE + 1;
}

static void lembra_descanso(Motor* q) {
  unsigned onde = descanso(q);
  if (onde == MG_HW_REST_NONE) return;
  prepara(q, onde);
  int n = snes_saveState(q->snes, NULL);
  uint8_t* d = q->base && q->base_n == n ? q->base : malloc((size_t)n);
  if (!d) return;
  snes_saveState(q->snes, d);
  if (d != q->base) free(q->base);
  q->base = d; q->base_n = n;
  q->diario.n = 0; q->quadros = 0;
}

static void esquece(Motor* q) {
  free(q->base); free(q->refaz);
  q->base = q->refaz = NULL; q->base_n = 0;
  q->diario.n = 0; q->quadros = 0;
  q->refazendo = false;
}

/* ---- de fora ---- */
static bool liga_console(Motor* q) { /* o save fica */
  uint8_t save[SAVE];
  memcpy(save, q->snes->cart->ram, SAVE);
  snes_reset(q->snes, true);
  memcpy(q->snes->cart->ram, save, SAVE);
  q->novo = true;
  return comeca(q, MG_HW_REST_NONE);
}

bool motor_c_liga(Snes* s, const uint8_t* rom) {
  Motor* q = de(s);
  if (!q && !(q = de(NULL))) return false;
  esquece(q);
  q->snes = s; q->rom = rom; q->rom_crc = crc32_de(rom, 3 << 20);
  return liga_console(q);
}

void motor_c_desliga(Snes* s) {
  Motor* q = s ? de(s) : NULL;
  if (!q) return;
  som_c_desliga(s);
  esquece(q);
  free(q->diario.d);
  larga_pilha(q);
  memset(q, 0, sizeof *q);
}

bool motor_c_dono(const Snes* s) { return s && de(s) != NULL; }

void motor_c_quadro(Snes* s, uint32_t botoes) {
  Motor* q = de(s);
  if (q->novo) { memcpy(q->save, s->cart->ram, SAVE); q->novo = false; }
  if (!q->refazendo && (q->quadros >= DESCANSO || (!q->base && q->quadros))) lembra_descanso(q);
  anota(q, botoes);
  anda(q);
}

bool motor_c_descansa(const Snes* s) { const Motor* q = de(s); return q && descanso(q) != MG_HW_REST_NONE; }

void motor_c_troca_save(Snes* s, const uint8_t* save) {
  Motor* q = de(s);
  memcpy(s->cart->ram, save, SAVE);
  if (!q || q->novo) return;
  Pacote* p = &q->diario;
  /* o par final e um zero: o proximo quadro nao pode se somar aos bytes do save */
  if (!j32(p, TROCA_SAVE) || !j32(p, SAVE) || !junta(p, save, SAVE) || !j32(p, 0) || !j32(p, 0)) q->quadros = LONGE + 1;
}

static const char MARCA[] = "MAGITEK PONTO 1"; /* com o zero, 16 bytes */
#define CABECA (16 + 5 * 4)
static uint32_t crc_ram(const Snes* s) { return crc32_de(s->ram, 0x20000); }
static uint32_t crc_video(const Snes* s) { return crc32_de((const uint8_t*)s->ppu->vram, sizeof s->ppu->vram); }

uint8_t* motor_c_guarda(Snes* s, int* n) {
  Motor* q = de(s);
  unsigned onde = descanso(q);
  if (onde != MG_HW_REST_NONE && !q->refazendo) {
    prepara(q, onde);
    *n = snes_saveState(s, NULL);
    uint8_t* d = malloc((size_t)*n);
    if (d) snes_saveState(s, d);
    return d;
  }
  if (q->quadros > LONGE || q->refazendo) return NULL;
  Pacote p = { 0 };
  bool ok = junta(&p, MARCA, 16) && j32(&p, q->rom_crc) && j32(&p, (uint32_t)q->base_n) && j32(&p, (uint32_t)q->diario.n) && j32(&p, crc_ram(s)) && j32(&p, crc_video(s))
    && (q->base_n ? junta(&p, q->base, (size_t)q->base_n) : junta(&p, q->save, SAVE)) && junta(&p, q->diario.d, q->diario.n);
  if (!ok) { free(p.d); return NULL; }
  *n = (int)p.n;
  return p.d;
}

/* poe o nucleo no descanso: o estado `d`, ou o console recem-ligado com o save `d` */
static bool volta(Motor* q, const uint8_t* d, int n, bool ligar) {
  Snes* s = q->snes;
  if (ligar) {
    memcpy(s->cart->ram, d, SAVE);
    return liga_console(q);
  }
  if (!nucleo_carrega_estado(s, (uint8_t*)d, n)) return false;
  unsigned onde = descanso_do_processador(s);
  q->novo = false;
  return onde != MG_HW_REST_NONE && comeca(q, onde);
}

MotorC_Abre motor_c_abre(Snes* s, const uint8_t* d, int n, unsigned* faltam) {
  Motor* q = de(s);
  unsigned resta = 0;
  if (faltam) *faltam = 0;
  if (!q) return MOTOR_C_NAO;
  if (n < CABECA || memcmp(d, MARCA, 16)) {
    /* antes de mexer no que esta andando: o estado tem de abrir e de estar em descanso */
    int m0;
    bool antigo;
    uint8_t* antes = motor_c_guarda(s, &m0);
    if (volta(q, d, n, false)) { esquece(q); lembra_descanso(q); free(antes); return MOTOR_C_ABRIU; }
    antigo = nucleo_carrega_estado(s, (uint8_t*)d, n);
    if (antes) motor_c_abre(s, antes, m0, NULL);
    free(antes);
    return antigo ? MOTOR_C_ANTIGO : MOTOR_C_NAO;
  }
  uint32_t base_n = l32(d + 20), diario_n = l32(d + 24);
  size_t base_t = base_n ? base_n : SAVE;
  if (base_n > 8u << 20 || diario_n > 64u << 20 || CABECA + base_t + diario_n != (size_t)n) return MOTOR_C_NAO;
  if (!volta(q, d + CABECA, (int)base_t, !base_n)) return MOTOR_C_NAO;
  esquece(q);
  if (!base_n) memcpy(q->save, d + CABECA, SAVE);
  else { q->base = malloc(base_n); if (!q->base) return MOTOR_C_ANTES; memcpy(q->base, d + CABECA, base_n); q->base_n = (int)base_n; }
  if (l32(d + 16) != q->rom_crc) return MOTOR_C_ANTES; /* outros mods: os mesmos botoes levariam a outro lugar */
  q->refaz = malloc(diario_n + 1);
  if (!q->refaz) return MOTOR_C_ANTES;
  memcpy(q->refaz, d + CABECA + base_t, diario_n);
  q->refaz_n = diario_n; q->refaz_i = 0; q->refaz_resta = 0;
  q->refaz_ram = l32(d + 28); q->refaz_video = l32(d + 32);
  q->refazendo = true;
  for (size_t i = 0; i + 8 <= diario_n; ) {
    uint32_t b = l32(d + CABECA + base_t + i), v = l32(d + CABECA + base_t + i + 4);
    i += 8;
    if (b == TROCA_SAVE) i += SAVE; else resta += v;
  }
  if (faltam) { *faltam = resta; return resta ? MOTOR_C_ABRIU : motor_c_refaz(s, 0, faltam); }
  return motor_c_refaz(s, ~0u, &resta);
}

MotorC_Abre motor_c_refaz(Snes* s, unsigned quadros, unsigned* faltam) {
  Motor* q = de(s);
  if (!q || !q->refazendo) { *faltam = 0; return MOTOR_C_NAO; }
  nucleo_sem_imagem = true;
  while (*faltam && quadros) {
    if (!q->refaz_resta) {
      if (q->refaz_i + 8 > q->refaz_n) break;
      uint32_t b = l32(q->refaz + q->refaz_i);
      q->refaz_i += 8;
      if (b == TROCA_SAVE) {
        if (q->refaz_i + SAVE > q->refaz_n) break;
        motor_c_troca_save(s, q->refaz + q->refaz_i);
        q->refaz_i += SAVE;
        continue;
      }
      q->refaz_resta = l32(q->refaz + q->refaz_i - 4);
      continue;
    }
    if (*faltam == 1) nucleo_sem_imagem = false; /* o ultimo aparece */
    nucleo_quadro(s, l32(q->refaz + q->refaz_i - 8));
    q->refaz_resta--; quadros--; --*faltam;
  }
  nucleo_sem_imagem = false;
  if (*faltam && !quadros) return MOTOR_C_ABRIU;
  while (q->refaz_i + 8 + SAVE <= q->refaz_n && l32(q->refaz + q->refaz_i) == TROCA_SAVE) { /* trocado depois do ultimo quadro */
    motor_c_troca_save(s, q->refaz + q->refaz_i + 8);
    q->refaz_i += 8 + SAVE;
  }
  *faltam = 0;
  q->refazendo = false;
  free(q->refaz); q->refaz = NULL;
  if (crc_ram(s) == q->refaz_ram && crc_video(s) == q->refaz_video) return MOTOR_C_ABRIU;
  /* outra versao do programa: volta ao descanso, que sempre vale */
  uint8_t* base = q->base; int n = q->base_n;
  uint8_t save[SAVE];
  memcpy(save, q->save, SAVE);
  q->base = NULL;
  bool ok = volta(q, n ? base : save, n, !n);
  esquece(q);
  q->base = base; q->base_n = n;
  return ok ? MOTOR_C_ANTES : MOTOR_C_NAO;
}

bool motor_c_assume(Snes* s, const uint8_t* rom) {
  unsigned onde = descanso_do_processador(s);
  Motor* q = de(s);
  if (onde == MG_HW_REST_NONE || (!q && !(q = de(NULL)))) return false;
  esquece(q);
  q->snes = s; q->rom = rom; q->rom_crc = crc32_de(rom, 3 << 20);
  q->novo = false;
  if (!comeca(q, onde)) return false;
  lembra_descanso(q);
  return true;
}

long motor_c_troca_codigo(const uint8_t* limpa, const uint8_t* nova) {
  for (size_t i = 0; i < sizeof codigo_da_rom / sizeof *codigo_da_rom; i++)
    for (uint32_t a = codigo_da_rom[i].ini; a < codigo_da_rom[i].fim; a++)
      if (limpa[a] != nova[a] && (a < 0x31a24 || a >= 0x31a8e) && !mg_mods_known(nova, a)) return (long)a; /* 31a24: letreiros da tela de salvar, no meio do codigo; o C os le da ROM */
  /* o programa de som vai da ROM para o processador de som; as tabelas dele, dali em diante, o C le da memoria */
  for (uint32_t a = 0x50710; a < 0x50710 + 0x178f - 0x200; a++) if (limpa[a] != nova[a]) return (long)a;
  return -1;
}
