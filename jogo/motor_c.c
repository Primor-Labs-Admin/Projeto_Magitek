#include "motor_c.h"

#ifndef MOTOR_C
const bool motor_c_existe = false;
void motor_c_liga(Snes* s, const uint8_t* rom) { (void)s; (void)rom; }
void motor_c_desliga(void) {}
bool motor_c_dono(const Snes* s) { (void)s; return false; }
void motor_c_quadro(void) {}
void motor_c_espera(void) {}
void motor_c_confere(Snes* s) { (void)s; }
bool motor_c_prepara_estado(void) { return true; }
long motor_c_troca_codigo(const uint8_t* limpa, const uint8_t* nova) { (void)limpa; (void)nova; return -1; }
#else
#include <stdlib.h>
#include <string.h>
#include "codigo_da_rom.h"
#include "magitek_c5.h"
#include "magitek_game.h"
#include "magitek_hw.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <ucontext.h>
#endif

const bool motor_c_existe = true;
#define PILHA (4 << 20)

static Snes* snes;          /* a copia do jogo que e do C, ou que vai ser */
static const uint8_t* dados;
static bool ativo, no_fim;  /* no_fim: parado no fim de um quadro, na espera do proprio jogo */
static unsigned lugar;      /* de onde a corrotina comeca: MG_HW_REST_NONE = ligar o console */

/* ---- o jogo em C nao devolve o controle: ele corre numa pilha propria, que para no fim de cada quadro ---- */
static void corre(void) {
  if (lugar == MG_HW_REST_NONE) mg_game(snes->ram, dados);
  else mg_game_resume(snes->ram, dados, lugar);
}
#ifdef _WIN32
static LPVOID programa, fibra;
static VOID CALLBACK entrada(LPVOID u) { (void)u; corre(); }
static void cria_pilha(void) {
  if (!programa) programa = ConvertThreadToFiber(NULL);
  if (fibra) DeleteFiber(fibra);
  fibra = CreateFiber(PILHA, entrada, NULL);
  if (!programa || !fibra) abort();
}
static void entra(void) { SwitchToFiber(fibra); }
static void devolve(void) { SwitchToFiber(programa); }
#else
static ucontext_t programa, fibra;
static void cria_pilha(void) {
  static void* pilha;
  if (!pilha) pilha = malloc(PILHA);
  if (!pilha || getcontext(&fibra)) abort();
  fibra.uc_stack.ss_sp = pilha; fibra.uc_stack.ss_size = PILHA; fibra.uc_link = NULL;
  makecontext(&fibra, corre, 0);
}
static void entra(void) { swapcontext(&programa, &fibra); }
static void devolve(void) { swapcontext(&fibra, &programa); }
#endif

/* ---- o que o jogo em C pede do video e do som ---- */
static void passa(void) {
  bool antes = snes->inVblank;
  snes_cpuIdle(snes, false);
  if (snes->inVblank && !antes) devolve();
}
static void ate_apagar(void* u) {
  (void)u;
  while (snes->inVblank) passa();
  no_fim = true;
  while (!snes->inVblank) passa();
  no_fim = false;
}
static void ate_linha(void* u) {
  (void)u;
  if (!(mg_hw_interrupts() & 0x30) || (!snes->inVblank && snes->vPos > snes->vTimer)) return;
  while (snes->vPos == snes->vTimer) passa();
  while (snes->vPos != snes->vTimer) passa();
}
static void ate_imagem(void* u) { (void)u; while (snes->inVblank || snes->vPos < 30) passa(); }
/* uma volta do laco de espera do original leva uns 70 ciclos */
static uint8_t porta(void* u, unsigned qual) { (void)u; for (int i = 0; i < 12; i++) passa(); return snes_read(snes, 0x2140 + qual); }
static void escreve(void* u, uint16_t reg, uint8_t v) {
  (void)u;
  if (reg == MG_HW_SOUND_START) { mg_c5_start(snes->ram, dados); return; }
  if (reg == MG_HW_SOUND) { mg_c5_command(snes->ram, dados); return; }
  if (reg < 0x2100 || reg >= 0x4380) return; /* a marca de uma chamada de modulo */
  snes_write(snes, reg, v);
  if (reg == 0x420b) while (snes->dma->dmaState) passa();
}

static void comeca(unsigned onde) {
  lugar = onde;
  mg_hw_set_hook(escreve, NULL); mg_hw_set_wait(ate_apagar, NULL); mg_hw_set_wait_line(ate_linha, NULL);
  mg_hw_set_wait_picture(ate_imagem, NULL); mg_hw_set_sound_reader(porta, NULL); mg_hw_set_sram(snes->cart->ram);
  no_fim = false;
  cria_pilha();
  ativo = true;
}

void motor_c_liga(Snes* s, const uint8_t* rom) { snes = s; dados = rom; mg_hw_set_interrupts(0); mg_hw_wram_seek(0); comeca(MG_HW_REST_NONE); }
void motor_c_desliga(void) { ativo = false; snes = NULL; }
void motor_c_espera(void) { ativo = false; }
bool motor_c_dono(const Snes* s) { return ativo && s == snes; }

void motor_c_quadro(void) {
  mg_hw_set_pads(snes->portAutoRead[0], 0); /* o console le o controle sozinho no comeco do apagar: o que valia no fim do quadro anterior */
  entra();
}

/* ---- passagem entre o processador e o C ---- */
/* O original, no fim de um quadro, esta sempre num destes tres lacos, com a pilha nesta altura. */
static const struct { uint32_t laco; uint8_t fim; uint16_t pilha; } espera[] = {
  [MG_HW_REST_FIELD] = { 0xc00566, 2, 0x15fd }, [MG_HW_REST_FOOT] = { 0xee049a, 2, 0x15f1 }, [MG_HW_REST_SHIP] = { 0xee0238, 3, 0x15f1 } };

void motor_c_confere(Snes* s) {
  if (ativo || s != snes) return;
  const Cpu* c = s->cpu;
  uint32_t pc = (uint32_t)c->k << 16 | c->pc;
  for (unsigned i = MG_HW_REST_FIELD; i <= MG_HW_REST_SHIP; i++) {
    if ((pc != espera[i].laco && pc != espera[i].laco + espera[i].fim) || c->sp != espera[i].pilha || !c->nmiWanted) continue;
    mg_hw_wram_seek(s->ramAdr);
    mg_hw_set_interrupts((uint8_t)(s->nmiEnabled << 7 | s->vIrqEnabled << 5 | s->hIrqEnabled << 4 | s->autoJoyRead));
    comeca(i);
    return;
  }
}

bool motor_c_prepara_estado(void) {
  if (!ativo) return true;
  unsigned onde = no_fim ? mg_hw_resting() : MG_HW_REST_NONE;
  if (onde == MG_HW_REST_NONE) return false;
  uint8_t* p = snes->ram + 0x1500;
  Cpu* c = snes->cpu;
  c->k = (uint8_t)(espera[onde].laco >> 16); c->pc = (uint16_t)espera[onde].laco; c->sp = espera[onde].pilha;
  c->a = c->x = c->y = c->dp = 0; c->db = 0;
  c->c = c->z = c->v = c->n = c->i = c->d = c->xf = c->e = false; c->mf = true;
  c->waiting = c->stopped = c->irqWanted = c->intWanted = c->intDelay = c->resetWanted = false; c->nmiWanted = true;
  snes->ramAdr = mg_hw_wram_tell();
  if (onde == MG_HW_REST_FIELD) { p[0xfe] = 0xac; p[0xff] = 0; return true; }
  /* o mapa-mundi foi chamado por C0:0397, que antes guardou P, B, D, Y, X e A */
  unsigned guia = snes->ram[0x1fa6] | snes->ram[0x1fa7] << 8;
  const uint8_t pilha[14] = { 0xfa, 0x03, 0xc0, 0x20, 0, 0, 0, (uint8_t)(guia / 41), 0, (uint8_t)guia, (uint8_t)(guia >> 8), snes->ram[0x11fc], 0xa0, 0 };
  memcpy(p + 0xf2, pilha, sizeof pilha);
  return true;
}

long motor_c_troca_codigo(const uint8_t* limpa, const uint8_t* nova) {
  for (size_t i = 0; i < sizeof codigo_da_rom / sizeof *codigo_da_rom; i++)
    for (uint32_t a = codigo_da_rom[i].ini; a < codigo_da_rom[i].fim; a++) if (limpa[a] != nova[a]) return (long)a;
  return -1;
}
#endif
