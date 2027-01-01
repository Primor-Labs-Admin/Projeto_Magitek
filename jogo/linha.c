#include "linha.h"
#include <string.h>
#include "espelho.h"
#include "ritmo.h"
#include "sons.h"

/* do jogo */
static Caderno caderno;
static SDL_AudioDeviceID placa;
static SDL_Thread* nucleo;

/* dos dois, sempre com a trava */
static SDL_mutex* trava;
static Recados malote;       /* pedidos a caminho */
static uint64_t hora;
static SomCopia nova;
static bool tem_nova, some, tocando, quer_copia, acaba;
static SDL_atomic_t faltas, espera;

/* do som */
static Espelho espelho;
static Recados chegou;
static RitmoSom ritmo;

static void calou(int quais) { caderno_cala(&caderno, quais); }

static void recolhe(bool* toca) {
  SDL_LockMutex(trava);
  if (some) { espelho.vale = false; some = false; }
  Recados r = malote; malote = chegou; chegou = r; /* troca os dois, para copiar fora da trava */
  malote.n = 0;
  uint64_t h = hora;
  if (tem_nova) { espelho_troca(&espelho, &nova); tem_nova = false; }
  *toca = tocando;
  SDL_UnlockMutex(trava);
  if (espelho.vale) espelho_recebe(&espelho, &chegou, h);
  chegou.n = 0;
}

static void anda(int quadros) {
  static int16_t a[1024 * 2];
  static const int16_t silencio[SOM_MAIOR * 2];
  bool toca;
  recolhe(&toca);
  for (int i = 0; i < quadros; i++) {
    int calado, fila = (int)(SDL_GetQueuedAudioSize(placa) / 4);
    if (!toca) { ritmo.parou = 1; return; }
    RitmoSom antes = ritmo;
    int quer = ritmo_som(&ritmo, fila, quadros - 1 - i, &calado);
    int modo = SDL_AtomicGet(&espera);
    if (modo == 2) memset(a, 0, sizeof a);
    else if (!espelho_som(&espelho, a, quer)) {
      if (!modo) { ritmo = antes; ritmo.parou = 1; continue; }
      memset(a, 0, sizeof a);
    }
    sons_mistura(a, quer, TAXA);
    if (calado) SDL_QueueAudio(placa, silencio, (Uint32)calado * 4);
    SDL_QueueAudio(placa, a, (Uint32)quer * 4);
  }
  SDL_AtomicSet(&faltas, ritmo.secou);
  if (espelho.pede) { SDL_LockMutex(trava); quer_copia = true; SDL_UnlockMutex(trava); }
}

static int SDLCALL vive(void* u) {
  (void)u;
  SDL_SetThreadPriority(SDL_THREAD_PRIORITY_HIGH); /* sem permissao fica como esta, e nao faz falta */
  double freq = (double)SDL_GetPerformanceFrequency(), devido = 0;
  Uint64 antes = SDL_GetPerformanceCounter();
  for (;;) {
    SDL_LockMutex(trava);
    bool fim = acaba;
    SDL_UnlockMutex(trava);
    if (fim) return 0;
    Uint64 agora = SDL_GetPerformanceCounter();
    int n = ritmo_quadros(&devido, (double)(agora - antes) / freq);
    antes = agora;
    if (n) anda(n);
    SDL_Delay(2);
  }
}

bool linha_abre(SDL_AudioDeviceID p) {
  placa = p; acaba = false;
  sons_calou = calou;
  if (!trava) trava = SDL_CreateMutex();
  nucleo = trava ? SDL_CreateThread(vive, "som", NULL) : NULL;
  return nucleo != NULL;
}

void linha_fecha(void) {
  if (nucleo) {
    SDL_LockMutex(trava); acaba = true; SDL_UnlockMutex(trava);
    SDL_WaitThread(nucleo, NULL);
    nucleo = NULL;
  }
  placa = 0; sons_calou = NULL;
}

void linha_liga(Console* jogo) {
  caderno_liga(&caderno, jogo);
  SDL_LockMutex(trava);
  some = true; tem_nova = false; tocando = false; malote.n = 0;
  SDL_UnlockMutex(trava);
}

void linha_quadro(bool toca, int quadros) {
  if (!placa) return;
  caderno_quadro(&caderno);
  SDL_LockMutex(trava);
  tocando = toca && caderno.jogo;
  if (quer_copia) { caderno.refaz = true; quer_copia = false; }
  if (caderno.jogo) {
    if (caderno.refaz) {
      if (som_c_copia(caderno.jogo, &nova)) { tem_nova = true; caderno.refaz = false; malote.n = 0; hora = nova.chip.ciclo; }
    } else if (recados_junta(&malote, &caderno.novos)) hora = caderno.hora;
    else caderno.refaz = true;
  }
  SDL_UnlockMutex(trava);
  caderno.novos.n = 0;
  if (!nucleo) anda(quadros);
}

void linha_espera(int modo) { SDL_AtomicSet(&espera, modo); }
int linha_faltas(void) { return SDL_AtomicGet(&faltas); }
