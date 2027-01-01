#include <math.h>
#include "sons.h"
#include <SDL.h>
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "externo/dr_mp3.h"
#include "externo/dr_wav.h"
#define STB_VORBIS_HEADER_ONLY
#include "externo/stb_vorbis.c"
#include "sistema.h"
#include "som_c.h"

#define MAIOR (300l << 20) /* bytes de um arquivo */
#define BAIXA 0.42f    /* o resto, enquanto alguem fala */
#define VOZ 2.0f       /* a voz sobe, com o topo arredondado para nao estourar */
#define VOZ_TETO 1.2f
static bool fala_e_filme; /* a faixa da fala toca o som de um filme */
#define FORCA 0.4f /* gravacoes prontas costumam ter mais que o dobro da forca do som do jogo */
enum { MUSICA, EFEITO, FIXO, TIPOS };
static const char* const comeco[TIPOS] = { "musica-", "efeito-", "sistema-" };

/* ---- ler um arquivo aos poucos ---- */
typedef struct {
  uint8_t* d;                /* o arquivo inteiro; NULL: nada aberto */
  drmp3* mp3; drwav* wav; stb_vorbis* ogg;
  int canais, taxa;
} Leitor;

static void fecha(Leitor* l) {
  if (l->mp3) { drmp3_uninit(l->mp3); free(l->mp3); }
  if (l->wav) { drwav_uninit(l->wav); free(l->wav); }
  if (l->ogg) stb_vorbis_close(l->ogg);
  free(l->d);
  memset(l, 0, sizeof *l);
}

static bool abre(Leitor* l, const char* caminho) {
  FILE* f = fopen(caminho, "rb");
  long n = -1;
  memset(l, 0, sizeof *l);
  if (!f) return false;
  if (!fseek(f, 0, SEEK_END)) n = ftell(f);
  if (n > 0 && n <= MAIOR && !fseek(f, 0, SEEK_SET) && (l->d = malloc((size_t)n)) && fread(l->d, 1, (size_t)n, f) != (size_t)n) fecha(l);
  fclose(f);
  if (!l->d) return false;
  /* pelo conteudo, nao pela extensao: arquivo com a extensao trocada e comum */
  if (n > 4 && !memcmp(l->d, "OggS", 4)) {
    int erro;
    if ((l->ogg = stb_vorbis_open_memory(l->d, (int)n, &erro, NULL))) { stb_vorbis_info i = stb_vorbis_get_info(l->ogg); l->canais = i.channels; l->taxa = (int)i.sample_rate; }
  } else if ((l->wav = malloc(sizeof *l->wav)) && drwav_init_memory(l->wav, l->d, (size_t)n, NULL)) { l->canais = l->wav->channels; l->taxa = (int)l->wav->sampleRate; }
  else {
    free(l->wav); l->wav = NULL;
    if ((l->mp3 = malloc(sizeof *l->mp3)) && drmp3_init_memory(l->mp3, l->d, (size_t)n, NULL)) { l->canais = (int)l->mp3->channels; l->taxa = (int)l->mp3->sampleRate; }
    else { free(l->mp3); l->mp3 = NULL; }
  }
  if (l->canais < 1 || l->canais > 8 || l->taxa < 4000 || l->taxa > 400000) { fecha(l); return false; }
  return true;
}

static int le(Leitor* l, float* s, int quadros) { /* devolve quantos quadros vieram; 0 no fim */
  if (l->ogg) return stb_vorbis_get_samples_float_interleaved(l->ogg, l->canais, s, quadros * l->canais);
  if (l->wav) return (int)drwav_read_pcm_frames_f32(l->wav, (drwav_uint64)quadros, s);
  return l->mp3 ? (int)drmp3_read_pcm_frames_f32(l->mp3, (drmp3_uint64)quadros, s) : 0;
}

static bool rebobina(Leitor* l) {
  if (l->ogg) return stb_vorbis_seek_start(l->ogg);
  if (l->wav) return drwav_seek_to_pcm_frame(l->wav, 0);
  return l->mp3 && drmp3_seek_to_pcm_frame(l->mp3, 0);
}

/* ---- a pasta ---- */
typedef struct { char* arquivo; char* entrada; float volume; bool uma_vez, repete; } Troca;
static Troca trocas[TIPOS][256];
static char pasta[1000];
static int quantos;
static bool orquestra = true, do_programa; /* do_programa: anotando a pasta do programa */
static char* orq[256][2];    /* musicas do programa: a que se repete e a entrada */
static float orq_volume[256];
static bool orq_uma_vez[256];
static struct { int quem, golpe; float volume; char* arquivo; } falas[256]; /* golpe -1: qualquer um */
static int n_falas;

static float volume_do_nome(const char* h) { /* "80%" em algum lugar do nome */
  const char* p = strchr(h, '%');
  int v = 100;
  if (p) { const char* i = p; while (i > h && isdigit((unsigned char)i[-1])) i--; if (i < p) v = atoi(i); }
  return (float)SDL_clamp(v, 0, 400) / 100;
}

static void anota_fala(const char* m, const char* nome) { /* a pasta do jogador e lida antes: a dele vem primeiro na lista */
  unsigned q, g;
  int fim = 0, quem;
  if (sscanf(m, "fala-%2x-%2x%n", &q, &g, &fim) == 2 && fim) quem = (int)q;
  else if (sscanf(m, "inimigo-%3x%n", &q, &fim) == 1 && fim) {
    int mais = 0;
    quem = SOM_INIMIGO + (int)q;
    if (sscanf(m + fim, "-%2x%n", &g, &mais) != 1 || !mais) g = 0xffff;
  } else return;
  if (n_falas == 256 || !(falas[n_falas].arquivo = malloc(strlen(pasta) + strlen(nome) + 2))) return;
  sprintf(falas[n_falas].arquivo, "%s/%s", pasta, nome);
  falas[n_falas].quem = quem; falas[n_falas].golpe = g == 0xffff ? -1 : (int)g; falas[n_falas++].volume = volume_do_nome(m);
}

/* musica-24 Batalha 80% uma vez.mp3 */
static void anota(const char* nome) {
  char m[256];
  const char* ponto = strrchr(nome, '.');
  size_t n = strlen(nome);
  if (n >= sizeof m || !ponto || (strcasecmp(ponto, ".mp3") && strcasecmp(ponto, ".ogg") && strcasecmp(ponto, ".wav"))) return;
  for (size_t i = 0; i <= n; i++) m[i] = (char)tolower((unsigned char)nome[i]);
  m[ponto - nome] = 0;
  char* u = strstr(m, "m\u00fasica-"); /* com acento tambem vale */
  if (u == m) { memmove(m + 2, m + 3, strlen(m + 2)); m[1] = 'u'; }
  anota_fala(m, nome);
  for (int t = 0; t < (do_programa ? MUSICA + 1 : TIPOS); t++) {
    size_t c = strlen(comeco[t]);
    const char* h = m + c;
    if (strncmp(m, comeco[t], c) || !isxdigit((unsigned char)h[0]) || !isxdigit((unsigned char)h[1]) || isalnum((unsigned char)h[2])) continue;
    long som = strtol((char[]){ h[0], h[1], 0 }, NULL, 16);
    Troca* q = &trocas[t][som];
    bool entrada = t == MUSICA && strstr(h, "entrada");
    char** onde = do_programa ? &orq[som][entrada] : entrada ? &q->entrada : &q->arquivo;
    if (*onde || !(*onde = malloc(strlen(pasta) + n + 2))) return; /* dois para o mesmo som: vale o primeiro */
    sprintf(*onde, "%s/%s", pasta, nome);
    if (entrada) return;
    if (do_programa) { orq_volume[som] = volume_do_nome(h); orq_uma_vez[som] = strstr(h, "uma vez") != NULL; return; }
    quantos++;
    q->uma_vez = strstr(h, "uma vez") != NULL;
    q->repete = strstr(h, "repete") != NULL;
    q->volume = volume_do_nome(h);
    return;
  }
}

static const char instrucoes[] =
#include "sons_texto.h"
;

static int em_ordem(const void* a, const void* b) { return strcmp(*(char* const*)a, *(char* const*)b); }

/* ---- o que toca ---- */
typedef struct {
  int som;                   /* -1: livre */
  bool repete, acabou, parado, na_entrada;
  float volume;
  Leitor agora, depois;      /* depois: o laco, enquanto a entrada toca */
  SDL_AudioStream* s;
  int taxa;
  unsigned uso;
} Toque;
/* a musica que toca, as que esperam a luta acabar, o efeito e o som fixo */
#define ESPERAM 4
enum { F_EFEITO = ESPERAM, F_FIXO, F_FALA, F_GOLPE, FAIXAS }; /* as duas ultimas somam-se ao jogo, sem calar nada */
static Toque faixa[FAIXAS];
static int na_vez = -1;      /* qual faixa e a musica de agora */
static unsigned relogio;
static Console* de_quem;
static float vol_musica = 1, vol_efeito = 1, lado = 0.5f;
static bool pausa;
static bool segura_fixos;    /* os sons fixos do jogo ficam com quem os colhe */
static int fixo_pedido = -1;
static int ouviu[TIPOS] = { -1, -1, -1 };
static SDL_mutex* trava;     /* as faixas e os sons fixos sao dos dois nucleos */
static bool acabou_faixa;    /* a mistura chegou ao fim de um arquivo: o som do jogo pode voltar */
void (*sons_calou)(int quais);
static void tranca(void) { SDL_LockMutex(trava); }
static void destranca(void) { SDL_UnlockMutex(trava); }

static void solta(Toque* f) {
  fecha(&f->agora); fecha(&f->depois);
  if (f->s) SDL_FreeAudioStream(f->s);
  memset(f, 0, sizeof *f);
  f->som = -1;
}

/* a musica do jogador vale mais que a do programa */
static bool da_orquestra(int som) { return orquestra && !trocas[MUSICA][som].arquivo && orq[som][0]; }

static bool toca(Toque* f, int tipo, int som) {
  Troca pronta = { 0 };
  const Troca* q = &trocas[tipo][som];
  if (tipo == MUSICA && da_orquestra(som)) { pronta.arquivo = orq[som][0]; pronta.entrada = orq[som][1]; pronta.volume = orq_volume[som]; pronta.uma_vez = orq_uma_vez[som]; q = &pronta; }
  solta(f);
  if (!q->arquivo) return false;
  if (!abre(&f->agora, q->arquivo)) { fprintf(stderr, "som não reconhecido: %s\n", q->arquivo); return false; }
  if (q->entrada) {
    f->depois = f->agora;
    f->na_entrada = abre(&f->agora, q->entrada);
    if (!f->na_entrada) { f->agora = f->depois; memset(&f->depois, 0, sizeof f->depois); }
  }
  f->som = som;
  f->repete = tipo == MUSICA ? !q->uma_vez : q->repete;
  f->volume = q->volume * FORCA;
  f->uso = ++relogio;
  return true;
}

static void solta_vozes(MgSpc* p, bool m, bool e, bool x) { mg_spc_mute(p, m, e, x); if (sons_calou) sons_calou(m | e << 1 | x << 2); }
static void cala(void) {
  MgSpc* p = de_quem ? som_c(de_quem) : NULL;
  if (!p) return;
  bool m = na_vez >= 0, e = faixa[F_EFEITO].som >= 0, x = faixa[F_FIXO].som >= 0 || segura_fixos;
  if (p->mute_song != m || p->mute_effects != e || p->mute_system != x) solta_vozes(p, m, e, x);
}

static void para_musica(void) { if (na_vez >= 0) faixa[na_vez].parado = true; na_vez = -1; }

static void musica(int som, bool volta) {
  int k = -1;
  para_musica();
  if (!trocas[MUSICA][som].arquivo && !da_orquestra(som)) return;
  for (int i = 0; i < ESPERAM; i++) if (faixa[i].som == som) k = i;
  if (k >= 0 && volta) faixa[k].uso = ++relogio;
  else {
    if (k < 0) k = 0; /* livre, ou a que espera ha mais tempo (uso 0 numa livre) */
    for (int i = 0; faixa[k].som != som && i < ESPERAM; i++) if (faixa[i].uso < faixa[k].uso) k = i;
    if (!toca(&faixa[k], MUSICA, som)) return;
  }
  faixa[k].parado = false;
  na_vez = k;
}

void sons_orquestra(bool sim) {
  if (sim == orquestra) return;
  if (!trava) { orquestra = sim; return; } /* antes de abrir a pasta */
  tranca();
  orquestra = sim;
  if (ouviu[MUSICA] >= 0 && orq[ouviu[MUSICA]][0] && !trocas[MUSICA][ouviu[MUSICA]].arquivo) {
    para_musica();
    for (int i = 0; i < ESPERAM; i++) if (faixa[i].som >= 0 && orq[faixa[i].som][0]) solta(&faixa[i]);
    musica(ouviu[MUSICA], false);
  }
  cala();
  destranca();
}
bool sons_tem_orquestra(void) { for (int i = 0; i < 256; i++) if (orq[i][0]) return true; return false; }

bool sons_fala(int quem, int golpe) {
  int k = -1;
  for (int i = 0; i < n_falas; i++) if (falas[i].quem == quem && (falas[i].golpe == golpe || (falas[i].golpe < 0 && k < 0))) { k = i; if (falas[i].golpe == golpe) break; }
  if (k < 0) return false;
  tranca();
  Toque* f = &faixa[quem >= SOM_INIMIGO ? F_GOLPE : F_FALA];
  solta(f);
  bool ok = abre(&f->agora, falas[k].arquivo);
  if (ok) { if (f == &faixa[F_FALA]) fala_e_filme = false; f->som = k; f->volume = falas[k].volume * FORCA; } else fprintf(stderr, "som não reconhecido: %s\n", falas[k].arquivo);
  destranca();
  return ok;
}

int sons_falando(void) { return faixa[F_FALA].som >= 0 && !fala_e_filme ? faixa[F_FALA].som : -1; } /* qual fala toca agora */

void sons_filme(const char* arquivo) {
  if (!trava) return;
  tranca();
  solta(&faixa[F_FALA]);
  if (arquivo && abre(&faixa[F_FALA].agora, arquivo)) { faixa[F_FALA].som = 0; faixa[F_FALA].volume = 1; fala_e_filme = true; }
  destranca();
}

static void ouve(void* u, MgSpcEvent o_que, unsigned a, unsigned b) {
  (void)u;
  tranca();
  switch (o_que) {
  case MG_SPC_SONG_START: case MG_SPC_SONG_RESUME:
    ouviu[MUSICA] = (int)(a & 255); vol_musica = (float)b / 255; pausa = false;
    musica((int)(a & 255), o_que == MG_SPC_SONG_RESUME); break;
  case MG_SPC_SONG_END: if (na_vez >= 0) faixa[na_vez].repete = false; break; /* a do jogador vai ate o fim dela */
  case MG_SPC_SONG_STOP: para_musica(); break;
  case MG_SPC_SONG_VOLUME: vol_musica = (float)a / 255; break;
  case MG_SPC_EFFECT_START:
    ouviu[EFEITO] = (int)(a & 255); ouviu[FIXO] = -1; lado = (float)b / 255;
    toca(&faixa[F_EFEITO], EFEITO, (int)(a & 255)); break; /* um efeito novo toma o lugar do anterior */
  case MG_SPC_EFFECT_SYSTEM:
    if (segura_fixos) { fixo_pedido = (int)(a & 15); break; }
    sons_fixos++; ouviu[FIXO] = (int)(a & 255); toca(&faixa[F_FIXO], FIXO, (int)(a & 255)); break;
  case MG_SPC_EFFECT_END: faixa[F_EFEITO].repete = faixa[F_FIXO].repete = false; break;
  case MG_SPC_EFFECT_VOLUME: vol_efeito = (float)a / 255; break;
  case MG_SPC_EFFECT_SIDE: lado = (float)a / 255; break;
  case MG_SPC_PAUSE: pausa = a != 0; break;
  }
  cala();
  destranca();
}

void sons_situa(void) {
  MgSpc* p = de_quem ? som_c(de_quem) : NULL;
  if (!p) return;
  tranca();
  som_c_ouve(de_quem, ouve, NULL); /* abrir o ponto pode ter religado o programa de som */
  MgSpcNow n = mg_spc_now(p);
  vol_musica = (float)n.song_level / 255; vol_efeito = (float)n.effect_level / 255; lado = (float)n.side / 255; pausa = n.paused;
  solta(&faixa[F_EFEITO]); solta(&faixa[F_FIXO]);
  ouviu[MUSICA] = n.song; ouviu[EFEITO] = ouviu[FIXO] = -1;
  if (n.song < 0) para_musica(); else if (na_vez < 0 || faixa[na_vez].som != n.song) musica(n.song, true);
  /* um ponto feito com o som do jogo calado tem as vozes dele em zero */
  int soa = 0;
  for (int i = 0; i < 128; i += 16) soa |= de_quem->som.reg[i] | de_quem->som.reg[i + 1];
  if (quantos || (n.song >= 0 && !soa)) solta_vozes(p, na_vez >= 0, 0, 0);
  destranca();
}

/* ---- sons fixos pedidos pela interface ---- */
#define FIXO_TAXA 32040    /* a do chip */
#define FIXO_TAM (FIXO_TAXA / 2)
static int16_t* fixo[16];  /* cada um guardado na primeira vez; NULL: ainda nao */
static int fixo_qual = -1;
static double fixo_em;

/* Toca o som numa copia do chip, com o resto calado: pedir ao jogo mudaria a partida, e os pontos guardados a refazem. */
static bool grava_fixo(int qual) {
  const MgSpc* p = de_quem ? som_c(de_quem) : NULL;
  SomCopia* s = p && mg_spc_idle(p) ? malloc(sizeof *s) : NULL;
  int16_t* d = s && som_c_copia(de_quem, s) ? calloc(FIXO_TAM, 4) : NULL;
  if (!d) { free(s); return false; }
  ChipSom* c = &s->chip;
  mg_spc_mute(&s->p, 1, 1, 0);
  for (int i = 0; i < 8; i++) { c->voz[i].fase = SOLTANDO; c->voz[i].volume = 0; c->voz[i].liga = false; }
  bool pediu = false;
  for (int n = -FIXO_TAXA / 50; n < FIXO_TAM; n++) { /* 20 ms antes, para o que tocava calar */
    if (n >= 0 && !pediu && !c->entra[0]) { c->entra[1] = c->entra[2] = c->entra[3] = 0; c->entra[0] = (uint8_t)(0x20 + qual); pediu = true; }
    uint16_t era = c->fila_em;
    while (c->fila_em == era) {
      c->eco_geral[0] = c->eco_geral[1] = 0; /* o eco ainda traz a musica */
      som_copia_anda(s);
    }
    if (n >= 0) memcpy(d + 2 * n, c->fila[era % CHIP_GUARDADAS], 4);
  }
  free(s);
  fixo[qual] = d;
  return true;
}

void sons_segura(bool sim) {
  if (sim == segura_fixos) return;
  tranca();
  segura_fixos = sim; fixo_pedido = -1;
  cala();
  destranca();
}
int sons_colhe(void) { int q = fixo_pedido; fixo_pedido = -1; return q; }

int sons_fixos;
void sons_fixo(int qual) {
  sons_fixos++;
  bool pronto = fixo[qual] || trocas[FIXO][qual].arquivo || grava_fixo(qual); /* gravar demora: fora da trava */
  tranca();
  if (toca(&faixa[F_FIXO], FIXO, qual)) cala();
  else if (pronto && fixo[qual]) { fixo_qual = qual; fixo_em = 0; }
  destranca();
}

static void mistura_fixo(int16_t* a, int n, int taxa) {
  for (int i = 0; i < n && fixo_qual >= 0; i++, fixo_em += (double)FIXO_TAXA / taxa) {
    int k = (int)fixo_em;
    if (k >= FIXO_TAM - 1) { fixo_qual = -1; break; }
    for (int l = 0; l < 2; l++) {
      const int16_t* s = &fixo[fixo_qual][2 * k + l];
      a[2 * i + l] = (int16_t)SDL_clamp(a[2 * i + l] + s[0] + (s[2] - s[0]) * (fixo_em - k), -32768, 32767);
    }
  }
}

void sons_liga(Console* jogo) {
  tranca();
  for (int i = 0; i < 16; i++) { free(fixo[i]); fixo[i] = NULL; }
  fixo_qual = -1;
  if (de_quem && de_quem != jogo) som_c_ouve(de_quem, NULL, NULL);
  de_quem = jogo;
  for (int i = 0; i < FAIXAS; i++) solta(&faixa[i]);
  na_vez = -1; pausa = false; vol_musica = vol_efeito = 1; lado = 0.5f;
  for (int t = 0; t < TIPOS; t++) ouviu[t] = -1;
  if (jogo) som_c_ouve(jogo, ouve, NULL);
  acabou_faixa = false;
  destranca();
}

/* Enche o conversor ate ter n quadros na taxa da saida. */
static int puxa(Toque* f, float* s, int n, int taxa) {
  float d[1024 * 8], e[1024 * 2];
  int quer = n * 2 * (int)sizeof(float), vazias = 0;
  if (f->s && f->taxa != taxa) { SDL_FreeAudioStream(f->s); f->s = NULL; }
  for (;;) {
    if (!f->s) {
      f->taxa = taxa;
      if (!(f->s = SDL_NewAudioStream(AUDIO_F32SYS, 2, f->agora.taxa, AUDIO_F32SYS, 2, taxa))) { f->acabou = true; return 0; }
    }
    if (f->acabou || SDL_AudioStreamAvailable(f->s) >= quer) break;
    int c = f->agora.canais, k = le(&f->agora, d, 1024);
    if (k > 0) {
      vazias = 0;
      for (int i = 0; i < k; i++) { e[2 * i] = d[c * i]; e[2 * i + 1] = d[c * i + (c > 1)]; }
      SDL_AudioStreamPut(f->s, e, k * 2 * (int)sizeof(float));
      continue;
    }
    if (f->na_entrada) {
      bool outra = f->agora.taxa != f->depois.taxa;
      fecha(&f->agora); f->agora = f->depois; memset(&f->depois, 0, sizeof f->depois); f->na_entrada = false;
      if (outra) { SDL_FreeAudioStream(f->s); f->s = NULL; }
    } else if (!f->repete || ++vazias > 1 || !rebobina(&f->agora)) { f->acabou = true; SDL_AudioStreamFlush(f->s); }
  }
  int veio = SDL_AudioStreamGet(f->s, s, quer);
  return veio > 0 ? veio / (2 * (int)sizeof(float)) : 0;
}

void sons_mistura(int16_t* a, int n, int taxa) {
  static float antes = 1; /* o volume anda de um bloco ao outro sem degraus */
  float s[2048 * 2];
  tranca();
  mistura_fixo(a, n, taxa);
  /* enquanto alguem fala, o resto baixa, para a voz aparecer */
  static float baixa = 1;
  float baixa_antes = baixa, alvo = faixa[F_FALA].som >= 0 && !fala_e_filme ? BAIXA : 1;
  baixa += (alvo - baixa) * (alvo < baixa ? 0.35f : 0.06f);
  if (pausa || n <= 0 || n > 2048) { destranca(); return; }
  for (int j = 0; j < 2 * n; j++) a[j] = (int16_t)((float)a[j] * (baixa_antes + (baixa - baixa_antes) * (float)(j / 2) / (float)n));
  for (int i = 0; i < FAIXAS; i++) {
    Toque* f = &faixa[i];
    bool m = i < ESPERAM, voz = i == F_FALA && !fala_e_filme;
    if (f->som < 0 || (m && i != na_vez)) continue;
    int k = puxa(f, s, n, taxa);
    float v = f->volume * (m ? 1 : i >= F_FIXO ? 1 : vol_efeito), e = 1, d = 1;
    if (i == F_EFEITO) { e = SDL_min(1, 2 - 2 * lado); d = SDL_min(1, 2 * lado); }
    for (int j = 0; j < k; j++) {
      float g = m ? v * (antes + (vol_musica - antes) * (float)j / (float)n) : v;
      if (voz) { s[2 * j] = tanhf(s[2 * j] * g * VOZ) / VOZ_TETO; s[2 * j + 1] = tanhf(s[2 * j + 1] * g * VOZ) / VOZ_TETO; g = 1; }
      else g *= baixa_antes + (baixa - baixa_antes) * (float)j / (float)n;
      a[2 * j] = (int16_t)SDL_clamp((float)a[2 * j] + s[2 * j] * g * e * 32767, -32768, 32767);
      a[2 * j + 1] = (int16_t)SDL_clamp((float)a[2 * j + 1] + s[2 * j + 1] * g * d * 32767, -32768, 32767);
    }
    if (!m && f->acabou && !k) { solta(f); acabou_faixa = true; }
  }
  antes = vol_musica;
  destranca();
}

void sons_quadro(void) {
  tranca();
  if (acabou_faixa) { acabou_faixa = false; cala(); }
  destranca();
}

const char* sons_agora(void) {
  static char s[100];
  int n = snprintf(s, sizeof s, ouviu[MUSICA] < 0 ? "Sem música" : "Música %02X%s", (unsigned)ouviu[MUSICA] & 255, na_vez < 0 ? "" : da_orquestra(faixa[na_vez].som) ? " (orquestra)" : " (sua)");
  if (ouviu[EFEITO] >= 0) n += snprintf(s + n, sizeof s - (size_t)n, " · Efeito %02X%s", (unsigned)ouviu[EFEITO], trocas[EFEITO][ouviu[EFEITO]].arquivo ? " (seu)" : "");
  if (ouviu[FIXO] >= 0) snprintf(s + n, sizeof s - (size_t)n, " · Sistema %02X%s", (unsigned)ouviu[FIXO], trocas[FIXO][ouviu[FIXO]].arquivo ? " (seu)" : "");
  return s;
}
int sons_quantos(void) { return quantos; }

static void le_pasta(void) {
  char* nomes[1024];
  int n = 0;
  DIR* p = opendir(pasta);
  if (!p) return;
  for (struct dirent* e; n < 1024 && (e = readdir(p));) if (e->d_name[0] != '.' && (nomes[n] = strdup(e->d_name))) n++;
  closedir(p);
  qsort(nomes, (size_t)n, sizeof *nomes, em_ordem);
  for (int i = 0; i < n; i++) { anota(nomes[i]); free(nomes[i]); }
}

void sons_prepara(const char* onde, const char* programa) {
  char c[1100];
  if (!trava) trava = SDL_CreateMutex();
  tranca();
  for (int i = 0; i < FAIXAS; i++) solta(&faixa[i]);
  na_vez = -1;
  destranca();
  for (int t = 0; t < TIPOS; t++) for (int i = 0; i < 256; i++) { free(trocas[t][i].arquivo); free(trocas[t][i].entrada); memset(&trocas[t][i], 0, sizeof trocas[t][i]); }
  for (int i = 0; i < 256; i++) for (int k = 0; k < 2; k++) { free(orq[i][k]); orq[i][k] = NULL; }
  while (n_falas) free(falas[--n_falas].arquivo);
  quantos = 0;
  snprintf(pasta, sizeof pasta, "%s", onde);
  cria_pasta(pasta);
  snprintf(c, sizeof c, "%s/LEIA-ME.txt", pasta);
  FILE* f = fopen(c, "wb");
  if (f) { fwrite(instrucoes, 1, sizeof instrucoes - 1, f); fclose(f); }
  le_pasta();
  snprintf(pasta, sizeof pasta, "%s", programa);
  do_programa = true; le_pasta(); do_programa = false;
}
