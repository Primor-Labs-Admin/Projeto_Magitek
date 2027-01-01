#include "inicio.h"
#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "chamado.h"
#include "filtro.h"
#include "mods.h"
#include "motor_c.h"
#include "musica.h"
#include "nucleo.h"
#include "sistema.h"
#include "tela.h"

#define MARCHA 6900       /* quadros da cena da neve, ate pouco antes de ela acabar */
#define DESISTE 12000

static const uint8_t* rom_limpa;
static size_t rom_n;
static char arq_abertura[1000];

/* ---- a abertura ao vivo ---- */

static Console* cena;
static uint8_t* ponto_cena;
static int ponto_n;
static int cena_q;                 /* quadros: na preparacao, desde que ligou; depois, desde o ponto */
static unsigned cena_falta;        /* quadros para o ponto voltar */
static enum { PREPARA, VOLTA, NEVE, SEM_CENA } cena_fase;
static uint32_t img_cena[TELA_L * TELA_A];
static float cena_op;

static bool na_neve(void) { return cena->video.modo == 7 && nucleo_brilho == 15; }

static void grava_ponto(void) {
  char t[1010];
  snprintf(t, sizeof t, "%s.novo", arq_abertura);
  FILE* f = fopen(t, "wb");
  if (!f) return;
  bool ok = fwrite(ponto_cena, 1, (size_t)ponto_n, f) == (size_t)ponto_n;
  if (fclose(f) || !ok || troca_arquivo(t, arq_abertura)) remove(t);
}

static void le_ponto(void) {
  FILE* f = fopen(arq_abertura, "rb");
  if (!f) return;
  ponto_cena = malloc(2 << 20);
  ponto_n = ponto_cena ? (int)fread(ponto_cena, 1, 2 << 20, f) : 0;
  fclose(f);
  if (ponto_n < 1) { free(ponto_cena); ponto_cena = NULL; }
}

static bool cria_cena(void) {
  if ((cena = nucleo_cria(rom_limpa, rom_n)) && motor_c_liga(cena, rom_limpa)) return true;
  nucleo_solta(cena);
  cena = NULL;
  cena_fase = SEM_CENA;
  return false;
}

/* de volta ao comeco da neve; os quadros que faltam andam em inicio_adianta */
static bool volta_ponto(void) {
  if (motor_c_abre(cena, ponto_cena, ponto_n, &cena_falta) != MOTOR_C_ABRIU) return false;
  cena_fase = cena_falta ? VOLTA : NEVE;
  cena_q = 0; cena_op = 0;
  return true;
}

static void abre_cena(void) {
  if (cena || !cria_cena()) return;
  cena_q = 0; cena_op = 0;
  if (!ponto_cena) le_ponto();
  cena_fase = PREPARA;
  if (ponto_cena) {
    if (!volta_ponto()) { /* ponto de outra versao: refaz */
      free(ponto_cena); ponto_cena = NULL;
      nucleo_solta(cena);
      cria_cena();
    }
  }
}

bool inicio_adianta(unsigned ms) {
  if (!cena || (cena_fase != PREPARA && cena_fase != VOLTA)) return false;
  Uint32 t = SDL_GetTicks();
  while (cena_fase == VOLTA) {
    MotorC_Abre r = motor_c_refaz(cena, 4, &cena_falta);
    if (!cena_falta) {
      if (r == MOTOR_C_ABRIU) { cena_fase = NEVE; return false; }
      free(ponto_cena); ponto_cena = NULL; /* de outra versao do programa: refaz */
      nucleo_solta(cena);
      cena_q = 0;
      return cria_cena() ? (cena_fase = PREPARA, true) : false;
    }
    if (SDL_GetTicks() - t >= ms) return true;
  }
  do {
    nucleo_sem_imagem = true;
    /* A comeca um jogo novo e passa as falas; na neve, soltar tudo, porque um botao pula a cena */
    nucleo_quadro(cena, cena_q > 200 && cena_q % 16 < 6 && cena->video.modo != 7 ? B_A : 0);
    nucleo_sem_imagem = false;
    if (++cena_q > 800 && na_neve()) {
      ponto_cena = nucleo_salva_estado(cena, &ponto_n);
      if (!ponto_cena) { cena_fase = SEM_CENA; return false; }
      grava_ponto();
      cena_fase = NEVE; cena_q = 0;
      return false;
    }
    if (cena_q > DESISTE) { cena_fase = SEM_CENA; return false; }
  } while (SDL_GetTicks() - t < ms);
  return true;
}

static void anda_cena(void) {
  if (!cena || cena_fase != NEVE) return;
  if (cena_q >= MARCHA) { if (!volta_ponto()) cena_fase = SEM_CENA; if (cena_fase != NEVE) return; }
  nucleo_sem_creditos = true; /* o titulo do programa fica no lugar deles */
  nucleo_quadro(cena, 0);
  nucleo_sem_creditos = false;
  cena_q++;
  nucleo_imagem(cena, img_cena);
  float a = cena_q / 60.0f, b = (MARCHA - cena_q) / 60.0f;
  cena_op = a < b ? a : b;
}

bool inicio_som(int16_t* a, int n, int taxa, const Situacao* s) {
  if (s->musica && musica_som(a, n, taxa)) return true;
  if (s->partida || s->pintura || !cena || cena_fase != NEVE) return false;
  chip_entrega(&cena->som, a, n);
  for (int i = 0; i < 2 * n && cena_op < 1; i++) a[i] = (int16_t)(a[i] * cena_op);
  return true;
}

/* ---- menu ---- */

enum { T_CASA, T_MODS, T_AJUSTES, T_SOBRE };
enum { C_VOLTAR, C_JOGAR, C_PONTO, C_MODS, C_AJUSTES, C_CHAMADO, C_SOBRE, C_SAIR, N_CASA };
static const int icone_da_casa[N_CASA] = { 0, 1, 2, 3, 4, -1, -1, 5 }; /* em arte/icones.png; -1: desenhado aqui */
static const struct { const char *nome, *desc; } casa[N_CASA] = {
  { "Voltar ao jogo", "A partida está parada, exatamente onde você deixou." },
  { "Jogar", "Abre o Final Fantasy VI da sua ROM, com os mods ligados." },
  { "Pontos guardados", "Volta a um dos três pontos guardados pelo Start ou com F5." },
  { "Mods", "Escolha o que muda no jogo. A sua ROM nunca é alterada." },
  { "Ajustes", "Idioma, interface, tela e gravações." },
  { "Enviar chamado", CHAMADO_AJUDA },
  { "Sobre", "A versão, os créditos e o canal para falar com o projeto." },
  { "Sair", "Fecha o programa." } };
enum { A_IDIOMA, A_INTERFACE, A_START, A_LARGA, A_FILTRO, A_CORES, A_ORQUESTRA, A_MAGITEK, A_VOZES, A_FUNDO, A_MUSICA, A_CHEIA, A_GRAVAR, N_AJUSTES };
static const struct { const char *nome, *desc, *sim, *nao; } ajuste[N_AJUSTES] = {
  { "Idioma do jogo", "O idioma das conversas, dos menus, dos itens e das batalhas. A tradução é um pacote de mods à parte. Vale na próxima vez que o jogo abrir.", NULL, NULL },
  { "Interface do jogo", "Esper Glass redesenha o menu, a batalha, as conversas e as lojas em vidro sobre o cenário. Original mostra as janelas de 1994. F10 troca durante o jogo.", "Esper Glass", "Original" },
  { "Botão Start", "Pausa e pontos para o jogo e deixa guardar ou carregar em qualquer lugar. Original devolve ao Start a função de 1994. F5 e F9 valem sempre.", "Pausa e pontos", "Original" },
  { "Tela larga", "No campo e no mapa-múndi, mostra o pedaço do mapa que fica dos lados, sem esticar a imagem. F4 troca durante o jogo.", "Sim", "Não" },
  { "Filtro de imagem", "Vale para a imagem do jogo; os textos e as molduras continuam limpos. F2 troca durante o jogo, para comparar.", NULL, NULL },
  { "Cores da imagem", "O tom da imagem do jogo, com qualquer filtro. F3 troca durante o jogo.", NULL, NULL },
  { "Música com orquestra", "Narshe, batalhas e chefes tocam numa versão para orquestra, com as mesmas notas. Desligada, volta a música original. Vale na hora.", "Ligada", "Desligada" },
  { "Modo Magitek", "A abertura e a luta contra o Whelk refeitas em 3D, com os golpes animados. Desligado, voltam as cenas de 1994.", "Ligado", "Desligado" },
  { "Vozes na batalha", "Terra, Vicks e Wedge dizem o nome do golpe no modo Magitek. Às vezes: na primeira vez de cada luta e, depois, em cerca de metade dos golpes. Vale na hora.", NULL, NULL },
  { "Fundo do menu inicial", "A pintura da neve ou a cena de abertura do jogo, ao vivo da sua ROM.", "Pintura", "Cena do jogo" },
  { "Música do menu inicial", "Sem ela, a cena do jogo toca o som original da abertura.", "Sim", "Não" },
  { "Tela cheia", "F11 troca a qualquer momento.", "Sim", "Não" },
  { "Gravar partidas", "Guarda no computador os botões apertados, para repetir a partida depois. Nada é enviado. Vale na próxima vez que o jogo abrir.", "Sim", "Não" } };

static int tela, sel, sel_mod, topo, sel_ajuste, segura, confirma;
static uint32_t antes;
static float entra, gaveta;
static bool mudou;                 /* mods trocados com a partida aberta */
static char aviso[420];
static int aviso_t;

void inicio_avisa(const char* s) { snprintf(aviso, sizeof aviso, "%s", s); aviso_t = 360; }

void inicio_prepara(const uint8_t* rom, size_t n, const char* pasta) {
  rom_limpa = rom; rom_n = n;
  snprintf(arq_abertura, sizeof arq_abertura, "%s/abertura.state", pasta);
}

void inicio_abre(void) { tela = T_CASA; entra = gaveta = 0; antes = ~0u; confirma = 0; sel = -1; aviso_t = 0; mudou = false; musica_recomeca(); }

void inicio_fecha(void) { nucleo_solta(cena); cena = NULL; }

static bool existe(int i, const Situacao* s) { return i == C_VOLTAR ? s->partida : i == C_PONTO ? s->ponto : true; }

static void anda(int* v, int d, int n) { if (n > 0) *v = (*v + d + n) % n; }

static Acao na_casa(uint32_t novo, int d, const Situacao* s) {
  if (d) { do anda(&sel, d, N_CASA); while (!existe(sel, s)); confirma = 0; }
  if ((novo & B_B) && s->partida) return I_VOLTAR;
  if (!(novo & (B_A | B_START))) return I_NADA;
  if (s->partida && (sel == C_JOGAR || sel == C_SAIR) && !confirma) { confirma = 1; return I_NADA; }
  confirma = 0;
  switch (sel) {
    case C_VOLTAR: return I_VOLTAR;
    case C_JOGAR: return I_JOGAR;
    case C_PONTO: return I_PONTO;
    case C_MODS: tela = T_MODS; gaveta = 0; return I_RELER;
    case C_AJUSTES: tela = T_AJUSTES; gaveta = 0; break;
    case C_CHAMADO: return I_CHAMADO;
    case C_SOBRE: tela = T_SOBRE; gaveta = 0; break;
    case C_SAIR: return I_SAIR;
  }
  return I_NADA;
}

static Acao nos_mods(uint32_t novo, int d, int lado, const Situacao* s) {
  int total = mods_n + mods_recusados;
  if (sel_mod >= total) sel_mod = total ? total - 1 : 0;
  if (d) anda(&sel_mod, d, total);
  if (novo & B_B) { tela = T_CASA; return I_NADA; }
  if (novo & B_Y) return I_PASTA;
  if (novo & (B_A | B_START)) lado = 1;
  if (lado && sel_mod < mods_n) {
    char diz[400];
    Mod* m = &mods[sel_mod];
    bool ok = mods_muda(sel_mod, (m->escolha + lado + m->opcoes) % m->opcoes, diz, sizeof diz);
    if (*diz) inicio_avisa(diz);
    else if (ok && s->partida) inicio_avisa("Vale quando o jogo recomeçar.");
    if (ok) { mudou = true; return I_MODS; }
  }
  return I_NADA;
}

Acao inicio_quadro(uint32_t b, const Situacao* s) {
  uint32_t novo = b & ~antes;
  antes = b;
  if (sel < 0) sel = s->partida ? C_VOLTAR : C_JOGAR;
  if (!s->partida && !s->pintura) { abre_cena(); anda_cena(); }
  if (aviso_t) aviso_t--;
  entra += (1 - entra) * 0.12f;
  gaveta += ((tela != T_CASA) - gaveta) * 0.2f;
  uint32_t dir = b & (B_CIMA | B_BAIXO | B_ESQ | B_DIR);
  segura = dir ? segura + 1 : 0;
  bool pulsa = (novo & dir) || (segura > 22 && segura % 6 == 0);
  int d = pulsa ? (b & B_BAIXO ? 1 : b & B_CIMA ? -1 : 0) : 0, lado = pulsa && !d ? (b & B_DIR ? 1 : b & B_ESQ ? -1 : 0) : 0;
  if (tela == T_CASA) return na_casa(novo, d, s);
  if (tela == T_MODS) return nos_mods(novo, d, lado, s);
  if (tela == T_SOBRE) {
    if (novo & B_B) tela = T_CASA;
    return novo & (B_A | B_START) ? I_CHAMADO : I_NADA;
  }
  if (d) anda(&sel_ajuste, d, N_AJUSTES);
  if (novo & B_B) tela = T_CASA;
  else if (lado || (novo & (B_A | B_START))) {
    static const Acao muda[N_AJUSTES] = { I_IDIOMA, I_INTERFACE, I_START, I_LARGA, I_FILTRO, I_CORES, I_ORQUESTRA, I_MAGITEK, I_VOZES, I_FUNDO, I_MUSICA, I_TELA_CHEIA, I_GRAVAR };
    if (sel_ajuste == A_MUSICA && !s->musica) musica_recomeca();
    if (lado < 0 && sel_ajuste == A_IDIOMA) return I_IDIOMA_ANTES;
    if (lado < 0 && sel_ajuste == A_FILTRO) return I_FILTRO_ANTES;
    if (lado < 0 && sel_ajuste == A_CORES) return I_CORES_ANTES;
    if (lado < 0 && sel_ajuste == A_VOZES) return I_VOZES_ANTES;
    return muda[sel_ajuste];
  }
  return I_NADA;
}

/* ---- desenho ---- */

static void realce(float x, float y, float l, float a, float op) {
  float p = 0.75f + 0.25f * sinf(SDL_GetTicks() / 260.0f);
  degrade(x, y, l, a, alfa(0xa0c9a25eu, op * p), alfa(0x18c9a25eu, op), true);
  caixa(x, y, 3, a, alfa(CREME, op));
}

static float lateral_l(void) { float l = tela_l * 0.24f; return l < 270 ? 270 : l > 320 ? 320 : l; }

static void lateral(const Situacao* s) {
  float op = entra, l = lateral_l(), x = (op - 1) * l, y = 336;
  char t[40];
  int n = 0;
  for (int i = 0; i < N_CASA; i++) n += existe(i, s);
  float passo = n > 7 ? 46 : n > 6 ? 52 : 54;
  if (n > 7) y = 330;
  painel(x - 12, -12, l + 12, 744, op);
  cristal(x + l / 2, 18, op);
  for (int i = 0; i < N_CASA; i++) {
    if (!existe(i, s)) continue;
    bool aqui = i == sel;
    float forca = tela == T_CASA ? 1 : 0.55f;
    if (aqui) realce(x + 12, y, l - 26, passo < 50 ? 43 : 46, op * forca);
    if (icone_da_casa[i] >= 0) icone_menu(icone_da_casa[i], x + 24, y + 6, op * (aqui ? 1 : 0.8f));
    else icone(i == C_CHAMADO ? "M3 5 L21 5 L21 17 L11 17 L6 21 L6 17 L3 17 L3 5 M8 9.5 L16 9.5 M8 13 L13 13" : "M12 2.5 L18.7 5.3 L21.5 12 L18.7 18.7 L12 21.5 L5.3 18.7 L2.5 12 L5.3 5.3 L12 2.5 M12 11 L12 17 M12 7 L12 7.6",
      x + 28, y + 10, 26, alfa(LATAO, op * (aqui ? 1 : 0.8f)));
    escreve(TITULO, 22, x + 72, y + 10, ESQUERDA, alfa(aqui ? CREME : SUAVE, op), i == C_JOGAR && s->partida ? "Recomeçar" : casa[i].nome);
    if (i == C_MODS && mods_ligados()) {
      snprintf(t, sizeof t, "%d", mods_ligados());
      escreve(FORTE, 18, x + l - 28, y + 13, DIREITA, alfa(LATAO, op), t);
    }
    y += passo;
  }
}

static const char* frase_da_casa(const Situacao* s) {
  if (confirma) return sel == C_SAIR ? "O que não foi salvo se perde. Aperte de novo para sair." : "O que não foi salvo nesta partida se perde. Aperte de novo para confirmar.";
  if (sel == C_JOGAR && s->partida) return mudou ? "Abre o jogo do começo, com os mods que você acabou de escolher." : "Abre o jogo do começo, com os mods ligados.";
  return casa[sel].desc;
}

static void faixa(const char* s, float op, Cor c) { /* uma ou duas linhas no pe da tela */
  float x = lateral_l() + 28, larg = tela_l - x - 28, l = texto_largura(CORPO, 19, s) + 34;
  bool duas = l > larg;
  if (duas) l = larg;
  float a = duas ? 58 : 34, y = 720 - 22 - a;
  caixa(x, y, l, a, alfa(0xd0101230u, op));
  caixa(x, y, 2, a, alfa(LATAO, op));
  if (duas) escreve_quebrado(CORPO, 19, x + 18, y + 6, l - 34, alfa(c, op), s);
  else escreve(CORPO, 19, x + 18, y + 6, ESQUERDA, alfa(c, op), s);
}

typedef struct { float x, y, l, a, op; } Area;

/* a area devolvida e a do vidro, por dentro do latao; o titulo fica no arco da moldura */
static Area abre_gaveta(const char* titulo, const char* direita) {
  float x = lateral_l() + 22 + (1 - gaveta) * 60, l = tela_l - lateral_l() - 44, op = gaveta * entra;
  painel_nobre(x, 60, l, 546, op);
  Area v = { x + 41, 102, l - 82, 465, op };
  escreve(TITULO, 27, v.x + v.l / 2, v.y - 16, CENTRO, alfa(CREME, op), titulo);
  escreve(CORPO, 18, v.x + v.l - 34, v.y + 26, DIREITA, alfa(0xffe3c68eu, op), direita);
  degrade(v.x + 34, v.y + 54, v.l - 68, 1, alfa(LATAO, op), alfa(LATAO, 0.1f * op), true);
  return v;
}

static void valor(float x, float y, const char* s, bool aqui, bool ligado, float op) { /* alinhado a direita */
  float l = escreve(FORTE, 20, x - 18, y, DIREITA, alfa(ligado ? 0xffecc987u : APAGADO, op), s);
  if (!aqui) return;
  icone("M15 6 L8 12 L15 18", x - 18 - l - 20, y + 4, 16, alfa(LATAO, op));
  icone("M9 6 L16 12 L9 18", x - 15, y + 4, 16, alfa(LATAO, op));
}

static void cortado(int f, float corpo, float x, float y, float larg, Cor c, const char* s) {
  char t[230];
  snprintf(t, sizeof t - 4, "%s", s);
  size_t n = strlen(t);
  if (texto_largura(f, corpo, t) > larg) {
    do { do n--; while (n && ((unsigned char)t[n] & 0xc0) == 0x80); strcpy(t + n, "…"); } while (n && texto_largura(f, corpo, t) > larg);
  }
  escreve(f, corpo, x, y, ESQUERDA, c, t);
}

static void desenha_mods(void) {
  char t[1300];
  int total = mods_n + mods_recusados, lig = mods_ligados();
  snprintf(t, sizeof t, lig == 1 ? "1 ligado de %d" : "%d ligados de %d", lig == 1 ? mods_n : lig, mods_n);
  Area v = abre_gaveta("Mods", t);
  if (!total) {
    escreve_quebrado(CORPO, 21, v.x + 28, v.y + 84, v.l - 56, alfa(SUAVE, v.op), "Nenhum mod instalado. Aperte Y (tecla A) para abrir a pasta de mods, ou arraste um pacote .magimod para esta janela.");
    return;
  }
  float h = 44, y = v.y + 72, meio = v.l * 0.56f;
  int cabem = (int)((v.a - 72 - 16) / h);
  if (sel_mod < topo) topo = sel_mod;
  if (sel_mod >= topo + cabem) topo = sel_mod - cabem + 1;
  if (topo > total - cabem) topo = total > cabem ? total - cabem : 0;
  for (int i = topo; i < total && i < topo + cabem; i++, y += h) {
    bool aqui = i == sel_mod;
    if (aqui) realce(v.x + 16, y, meio - 24, h - 4, v.op);
    if (i >= mods_n) {
      cortado(CORPO, 20, v.x + 32, y + 8, meio - 170, alfa(APAGADO, v.op), mods_recusado[i - mods_n]);
      escreve(FORTE, 18, v.x + meio - 24, y + 10, DIREITA, alfa(COR_RUIM, v.op), "Recusado");
      continue;
    }
    const Mod* m = &mods[i];
    const char* o = m->opcao[m->escolha].nome;
    cortado(CORPO, 21, v.x + 32, y + 7, meio - 32 - 70 - texto_largura(FORTE, 20, o), alfa(aqui || m->escolha ? CREME : SUAVE, v.op), m->nome);
    valor(v.x + meio - 10, y + 8, o, aqui, m->escolha > 0, v.op);
  }
  if (total > cabem) {
    float a = cabem * h - 4;
    caixa(v.x + meio - 2, v.y + 72, 2, a, alfa(COBRE, 0.4f * v.op));
    caixa(v.x + meio - 2.5f, v.y + 72 + a * topo / total, 3, a * cabem / total, alfa(LATAO, v.op));
  }
  float dx = v.x + meio + 22, dl = v.l - meio - 50;
  degrade(v.x + meio + 6, v.y + 72, 1, v.a - 100, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), false);
  y = v.y + 78;
  if (sel_mod >= mods_n) {
    escreve(TITULO, 21, dx, y, ESQUERDA, alfa(CREME, v.op), "Pacote recusado");
    escreve_quebrado(CORPO, 19, dx, y + 36, dl, alfa(SUAVE, v.op), mods_recusado[sel_mod - mods_n]);
    return;
  }
  const Mod* m = &mods[sel_mod];
  escreve_quebrado(TITULO, 21, dx, y, dl, alfa(CREME, v.op), m->nome);
  y += 24.2f * ceilf(texto_largura(TITULO, 21, m->nome) / dl) + 14;
  escreve_quebrado(CORPO, 19, dx, y, dl, alfa(SUAVE, v.op), m->desc);
  char rel[900];
  mods_relacoes(sel_mod, rel, sizeof rel);
  float base = v.y + v.a - 40;
  cortado(CORPO, 16, dx, base, dl, alfa(APAGADO, v.op), m->origem);
  if (m->erro[0] || *rel) {
    if (m->erro[0]) snprintf(t, sizeof t, "Não entrou no jogo: %s.", m->erro);
    else snprintf(t, sizeof t, "%s", rel);
    escreve_quebrado(CORPO, 18, dx, base - 72, dl, alfa(m->erro[0] ? COR_RUIM : 0xffe3c68eu, v.op), t);
  }
}

static void desenha_ajustes(const Situacao* s) {
  Area v = abre_gaveta("Ajustes", "The Magitek Project");
  const bool liga[N_AJUSTES] = { s->traduzido, s->moderna, s->start, s->larga, filtro_atual > 0, cores_atual > 0, s->orquestra, s->magitek, s->vozes > 0, s->pintura, s->musica, s->cheia, s->gravar };
  static const char* const voz_nome[] = { "Desligadas", "Às vezes", "Todas" };
  float y = v.y + 72;
  for (int i = 0; i < N_AJUSTES; i++, y += 25.5f) {
    bool aqui = i == sel_ajuste;
    if (aqui) realce(v.x + 16, y, v.l - 32, 33, v.op);
    escreve(CORPO, 22, v.x + 34, y + 2, ESQUERDA, alfa(aqui ? CREME : SUAVE, v.op), ajuste[i].nome);
    const char* qual = i == A_IDIOMA ? s->idioma : i == A_FILTRO ? filtro_nome[filtro_atual] : i == A_CORES ? cores_nome[cores_atual] : i == A_VOZES ? voz_nome[s->vozes] : liga[i] ? ajuste[i].sim : ajuste[i].nao;
    valor(v.x + v.l - 34, y + 3, qual, aqui, liga[i], v.op);
  }
  escreve_quebrado(CORPO, 20, v.x + 34, y + 8, v.l - 68, alfa(SUAVE, v.op), ajuste[sel_ajuste].desc);
}

static void desenha_sobre(void) {
  static const char* const frase[] = {
    "Final Fantasy VI com gráficos, mods e uma interface nova, a partir da sua ROM. O jogo não vem neste programa, e a sua ROM nunca é alterada.",
    "Projeto independente, feito por fã, sem ligação com a Square Enix, dona de Final Fantasy VI.",
    "Músicas com orquestra tocadas com o banco MuseScore_General (MIT). As outras licenças estão na pasta \"licencas\"." };
  char t[90];
  snprintf(t, sizeof t, "Versão: %.60s", chamado_versao());
  Area v = abre_gaveta("Sobre", t);
  float y = v.y + 82, l = v.l - 68;
  escreve(TITULO, 25, v.x + 34, y, ESQUERDA, alfa(CREME, v.op), "The Magitek Project");
  y += 44;
  for (int i = 0; i < 3; i++) { escreve_quebrado(CORPO, 20, v.x + 34, y, l, alfa(SUAVE, v.op), frase[i]); y += 23 * ceilf(texto_largura(CORPO, 20, frase[i]) / l + 0.12f) + 14; }
  y += 6;
  realce(v.x + 16, y, v.l - 32, 44, v.op);
  escreve(TITULO, 21, v.x + 34, y + 9, ESQUERDA, alfa(CREME, v.op), "Enviar chamado");
  escreve_quebrado(CORPO, 19, v.x + 34, y + 54, l, alfa(SUAVE, v.op), CHAMADO_AJUDA);
}

static void titulo(void) {
  float x0 = lateral_l(), cx = (x0 + tela_l) / 2, op = entra * (1 - gaveta);
  if (op <= 0.01f) return;
  float larg = tela_l - x0 - 56;
  if (larg > 820) larg = 820;
  float alt = emblema(cx, 14, larg, op), corpo = 52 * larg / 900;
  /* o vidro da placa: centro a 54,5% da altura */
  escreve(TITULO, corpo, cx, 14 + alt * 0.545f - corpo * 0.53f, CENTRO, alfa(CREME, op), "The Magitek Project");
  escreve(CORPO, 20, cx, 14 + alt + 2, CENTRO, alfa(SUAVE, op), "Final Fantasy VI, a partir da sua ROM");
}

void inicio_desenha(const Quadro* partida, const Situacao* s) {
  static uint32_t noite[TELA_L * TELA_A];
  static Quadro sozinha;
  bool pintada = !partida && s->pintura, viva = !partida && !pintada && cena && (cena_fase == NEVE || cena_fase == VOLTA);
  if (!noite[0]) for (int y = 0; y < TELA_A; y++) for (int x = 0; x < TELA_L; x++) {
    int k = y * 34 / TELA_A;
    noite[y * TELA_L + x] = 0xff000000u | (uint32_t)(10 + k) << 16 | (uint32_t)(12 + k) << 8 | (uint32_t)(34 + k * 3 / 2);
  }
  /* a abertura fica centrada no espaco livre ao lado da barra */
  float livre = tela_l - lateral_l();
  if (!pintada || !pintura_desenha(gaveta)) {
    mundo_desloca(!viva ? 0 : livre > 960 ? lateral_l() / 2 : (tela_l - 960) / 2);
    if (!partida) largo_estreito(&sozinha, viva ? img_cena : noite);
    mundo_atualiza(partida ? partida : &sozinha);
    mundo_desenha(partida ? entra : 0.35f + 0.65f * gaveta, false);
    mundo_desloca(0);
  }
  if (viva && cena_op < 1) caixa(0, 0, tela_l, 720, alfa(0xff070919u, 1 - cena_op));
  if (!partida) titulo();
  if (tela == T_MODS || gaveta > 0.05f) { if (tela == T_AJUSTES || (tela == T_CASA && sel == C_AJUSTES)) desenha_ajustes(s); else if (tela == T_SOBRE || (tela == T_CASA && sel == C_SOBRE)) desenha_sobre(); else desenha_mods(); }
  lateral(s);
  if (!partida && !pintada && cena_fase == PREPARA && gaveta < 0.5f)
    escreve(CORPO, 16, tela_l - 28, 24, DIREITA, alfa(APAGADO, entra), "Preparando a abertura, só nesta primeira vez…");
  if (aviso_t) faixa(aviso, aviso_t < 20 ? aviso_t / 20.0f : 1, 0xffecc987u);
  else if (tela == T_CASA) faixa(frase_da_casa(s), entra, confirma ? 0xffecc987u : CREME);
  else if (tela == T_MODS) faixa("Lados: mudar      Y (tecla A): abrir a pasta de mods      B (tecla Esc): voltar", entra, CREME);
  else if (tela == T_SOBRE) faixa("A (tecla X): enviar chamado      B (tecla Esc): voltar", entra, CREME);
  else faixa("Lados: mudar      B (tecla Esc): voltar", entra, CREME);
}
