#include "batalha.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "dados.h"
#include "fala.h"
#include "luta3d.h"
#include "menu.h"
#include "sons.h"
#include "tela.h"

/* Memoria da batalha. Quem luta: 0 a 3 equipe, 4 a 9 monstros; as fichas de 16 bits andam de 2 em 2. */
#define VEZ ram[0x62ca]          /* de quem e o menu aberto */
#define MENU ram[0x7bc2]         /* que janela esta recebendo os botoes */
#define ALVO_EQUIPE ram[0x7b7d]
#define ALVO_MONSTROS ram[0x7b7e]
#define QUEM_AGE ram[0x2c6f]
enum { M_COMANDOS = 0x05, M_CACA_NIQUEIS = 0x08, M_FILEIRA = 0x24, M_DEFENDER = 0x27, M_ESPADA = 0x37, M_ALVO = 0x38, M_GOLPES = 0x3d };

static bool ativa;
static Console* jogo;
static unsigned quadro;
static char comando[4][4][40];   /* nomes como o jogo os escreveu; as janelas de fileira e defesa cobrem parte deles */
static int menu_de = -1;         /* quem abriu o menu de comandos; antes disso as janelas podem ter sobras na memoria de video */
static void guarda_comandos(void);

/* Ao fechar, o jogo desfaz o caminho: do alvo volta a lista, da lista aos comandos, um quadro em cada, e so entao some.
 * Dentro da janela dele quase nao se ve; num painel solto, ele piscava. A janela que volta espera ficar parada para aparecer. */
static bool voltando;
static void acompanha_menu(void) {
  static int m, vez, parado;
  int novo = MENU;
  if (VEZ != vez) voltando = false;
  else if (novo != m && (m == M_ALVO || (novo == M_COMANDOS && menu_de >= 0))) voltando = true;
  parado = novo == m && VEZ == vez ? parado + 1 : 1;
  m = novo; vez = VEZ;
  bool passagem = novo <= 0x01 || novo == 0x04 || novo == 0x0f || novo == 0x10; /* abrir e fechar: ninguem escolhe nada */
  if (voltando && parado >= 3 && !passagem) voltando = false;
}

static int par(int a) { return ram[a] | ram[a + 1] << 8; }
static const char* nome_de(int quem);
static bool membro(int i) { return ram[0x2eae + 32 * i] != 0xff && par(0x3c1c + 2 * i) > 0; }

/* O jogo mostra cada vez por uma fila de acoes de 4 bytes (76 aponta a da hora; ff termina), e a acao 6 e o golpe em si:
 * comando, golpe. 78 aponta a ficha de quem age. Aqui so se le: a voz de quem ataca, ou o som do inimigo, entra por cima. */
bool batalha_conta_golpes;
static bool esperando;
/* as vozes sao do modo Magitek: no classico, so os sons do jogo */
int batalha_vozes = 1;
/* As vezes: o nome sai na primeira vez que cada um usa o golpe na luta; depois, mais ou menos metade das vezes, e nunca em duas seguidas */
static uint8_t falou_antes[4][256]; /* 0: ainda nao usou; 1: falou na ultima; 2: calou na ultima */
static bool hora_de_falar(int quem, int golpe) {
  static uint32_t sorte = 2463534242u;
  uint8_t* f = &falou_antes[quem & 3][golpe & 255];
  sorte ^= sorte << 13; sorte ^= sorte >> 17; sorte ^= sorte << 5; sorte += (uint32_t)quadro;
  if (!sorte) sorte = 1;
  bool sim = batalha_vozes == 2 || (batalha_vozes == 1 && (!*f || (*f == 2 && sorte >> 16 & 3)));
  *f = sim ? 1 : 2;
  return sim;
}
static bool fala_do_golpe(int comando_, int golpe, int quem, bool toca) {
  if (!modo_magitek || quem > 3 || (comando_ != 0x02 && comando_ != 0x1d) || strcmp(nome_golpe(0x83), "Raio de Fogo")) return false;
  if (!toca) return true;
  if (!hora_de_falar(quem, golpe)) { if (batalha_conta_golpes) printf("voz: quem %d golpe %02x calado\n", quem, golpe); return true; }
  if (batalha_conta_golpes) printf("voz: quem %d golpe %02x fala\n", quem, golpe);
  return sons_fala(ram[0x3ed8 + 2 * quem], golpe);
}
static void ouve_golpes(void) {
  static int antes = -1;
  static bool falou;
  int onde = ram[0x1500] == 0x5c && ram[0x1503] == 0xc1 ? par(0x76) : 0;
  if (onde < 0x2d6e || onde > 0x2fff || ram[onde] == 0xff) { antes = -1; falou = false; return; }
  if (onde < antes) falou = false; /* a fila recomecou: outra vez */
  if (ram[onde] != 6) {
    if (onde == 0x2d6e && antes != onde) falou = false;
    antes = onde;
    /* acao 1: o nome do golpe na tela, por pouco mais de um segundo, antes do golpe. A voz sai com ele e acaba quando o golpe carrega */
    if (ram[onde] == 1 && ram[onde + 4] == 6 && !falou && fala_do_golpe(ram[onde + 5], ram[onde + 6], ram[(par(0x78) + 1) & 0xffff], false)) {
      if (luta3d_ocupada()) { esperando = true; antes = -1; return; }
      falou = fala_do_golpe(ram[onde + 5], ram[onde + 6], ram[(par(0x78) + 1) & 0xffff], true);
    }
    return;
  }
  if (antes == (onde | 0x10000)) return;
  antes = onde | 0x10000;
  int ficha = par(0x78);
  if (luta3d_ocupada()) { esperando = true; antes = -1; return; } /* o golpe anterior ainda esta na tela: o jogo espera */
  int quem = ram[(ficha + 1) & 0xffff], comando_ = ram[onde + 1], golpe = ram[onde + 2];
  luta3d_golpe(quem, comando_, golpe, ram[(ficha + 2) & 0xffff] | ram[(ficha + 4) & 0xffff], ram[(ficha + 3) & 0xffff] | ram[(ficha + 5) & 0xffff]);
  bool tocou = false;
  if (quem < 4) {
    /* as falas sao em portugues; so magias (02) e a lista da armadura (1d) dizem o nome */
    if (!falou && fala_do_golpe(comando_, golpe, quem, false)) fala_do_golpe(comando_, golpe, quem, true), falou = true;
    tocou = falou;
  } else if (quem < 10 && modo_magitek) tocou = sons_fala(SOM_INIMIGO + par(0x2001 + 2 * (quem - 4)), golpe);
  if (batalha_conta_golpes) printf("golpe: quem %d (%s) comando %02x golpe %02x %s%s\n", quem, quem < 10 ? nome_de(quem) : "?", comando_, golpe, nome_golpe(golpe), tocou ? " [som]" : "");
}

void batalha_depois(Console* s) {
  jogo = s;
  quadro++;
  bool em_batalha = menu_moderno && ram[0x1500] == 0x5c && ram[0x1503] == 0xc1;
  if (!em_batalha) memset(falou_antes, 0, sizeof falou_antes);
  luta3d_depois(em_batalha);
  ouve_golpes();
  ativa = nucleo_quer_arena && em_batalha && nucleo_linha[190].menu && !nucleo_linha[100].menu && !nucleo_linha[100].apagada;
  nucleo_quer_arena = em_batalha;
  nucleo_sem_mao = em_batalha && MENU == M_ALVO && VEZ < 4;
  if (!ativa || VEZ != menu_de) menu_de = -1;
  acompanha_menu();
  if (ativa) { bat_le(&s->video); guarda_comandos(); }
}

/* quando um golpe novo chega antes de o filme do anterior acabar, o jogo para ate ele acabar */
bool batalha_espera(void) {
  if (!esperando) return false;
  luta3d_passa();
  if (luta3d_ocupada()) return true;
  esperando = false;
  ouve_golpes();
  return true;
}

bool batalha_ativa(void) { return ativa && menu_moderno; }

/* ---- onde estao as coisas na arena ---- */

typedef struct { int x, y; bool esquerda; } Ponto; /* esquerda: a mao do jogo esta virada, com o alvo a esquerda dela */

/* na luta em 3D os lugares sao os da cena, nas medidas da arena */
static int do_x(float x) { return (int)lroundf((x - tela_l / 2) / arena_escala() + TELA_L / 2); }
static int do_y(float y) { return (int)lroundf(y / arena_escala() + ARENA_Y); }
static int chao_x(int i) {
  if (!luta3d_ativa()) return ram[0x61b7 + 32 * i];
  float x, y;
  luta3d_lugar(i, &x, &y);
  return do_x(x) - 8 - nucleo_lugar[i];
}
static int chao_y(int i) {
  if (!luta3d_ativa()) return ram[0x61b9 + 32 * i];
  float x, y;
  luta3d_lugar(i, &x, &y);
  return do_y(y) + 8;
}

static int maos(Ponto* p, int max, bool na_arena) {
  if (na_arena && luta3d_ativa()) {
    int k = 0;
    for (int i = 0; i < 10 && k < max; i++) if (i < 4 ? ALVO_EQUIPE >> i & 1 : ALVO_MONSTROS >> (i - 4) & 1) {
      float x, y;
      luta3d_lugar(i, &x, &y);
      p[k].esquerda = i >= 4; p[k].x = do_x(x) + (i >= 4 ? 14 : -28); p[k++].y = do_y(y) + 6;
    }
    return k;
  }
  const Video* v = &jogo->video;
  int n = 0;
  for (int i = 0; i < 128 && n < max; i++) {
    int a = v->lista[2 * i], b = v->lista[2 * i + 1], h = v->lista_alta[i / 4] >> (i % 4 * 2);
    int x = (a & 255) - (h & 1 ? 256 : 0), y = a >> 8;
    if ((b & 0x1ff) != MAO || y >= TELA_A || (y < ARENA_Y + ARENA_A - 4) != na_arena) continue;
    p[n].x = x + nucleo_desvio[i]; p[n].esquerda = b >> 14 & 1; p[n++].y = y;
  }
  return n;
}

static Ponto lugar(int quem) { /* alto da cabeca */
  Ponto p;
  if (luta3d_ativa()) { float x, y; luta3d_lugar(quem, &x, &y); p.x = do_x(x); p.y = do_y(y); p.esquerda = false; return p; }
  if (quem < 4) { p.x = chao_x(quem) + 8 + nucleo_lugar[quem]; p.y = chao_y(quem) - 8; }
  else { p.x = ram[0x80c3 + 2 * (quem - 4)] + 24 + nucleo_lugar[quem]; p.y = ram[0x80cf + 2 * (quem - 4)]; }
  return p;
}

static const char* nome_de(int quem) {
  static char s[40];
  if (quem >= 4) return nome_monstro(par(0x2001 + 2 * (quem - 4)));
  int n = 0;
  for (int k = 0; k < 6; k++) { const char* l = letra_do_jogo(ram[0x2eaf + 32 * quem + k]); n += snprintf(s + n, sizeof s - (size_t)n, "%s", l); }
  while (n && s[n - 1] == ' ') s[--n] = 0;
  return s;
}

static bool monstro_vivo(int m) { return ram[0x3aa8 + 2 * m] & 1 && par(0x2001 + 2 * m) < 384 && par(0x3bfc + 2 * m) > 0 && !(ram[0x3eec + 2 * m] & 0x80); }

static float prende(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

/* ---- estados ---- */

typedef struct { int fonte, bit; Cor cor; const char* desenho; } Estado;
static const Estado estado[] = { /* fonte: 0 e 1 em $3EE4, 2 e 3 em $3EF8 */
  { 0, 0x40, 0xffb9b9c4u, "M 5 18 L 4 10 L 10 5 L 18 7 L 20 15 L 15 20 L 5 18 M 10 5 L 12 13 L 20 15" }, /* pedra */
  { 0, 0x02, 0xff9fd08au, "C 12 10 7 M 9 16 L 9 21 M 15 16 L 15 21 M 9 9 L 9 11 M 15 9 L 15 11" }, /* zumbi */
  { 0, 0x04, 0xffc48be8u, "M 12 3 L 7 12 M 12 3 L 17 12 C 12 15 6" },                               /* veneno */
  { 1, 0x40, 0xffe0705cu, "M 12 3 L 7 12 M 12 3 L 17 12 C 12 15 6 M 9 15 L 15 15" },                /* perde PV */
  { 0, 0x01, 0xffb9b4d0u, "M 3 12 L 8 7 L 16 7 L 21 12 L 16 17 L 8 17 L 3 12 M 5 20 L 19 4" },      /* cego */
  { 1, 0x08, 0xffb9b4d0u, "M 4 5 L 20 5 L 20 15 L 11 15 L 7 20 L 7 15 L 4 15 L 4 5 M 8 8 L 16 12" }, /* mudo */
  { 1, 0x10, 0xffff8a6au, "M 14 3 L 7 13 L 12 13 L 10 21 L 17 11 L 12 11 L 14 3" },                 /* furia */
  { 1, 0x20, 0xffffc46au, "C 12 12 8 C 12 12 3" },                                                   /* confuso */
  { 1, 0x80, 0xff9fc4ffu, "M 5 6 L 13 6 L 5 15 L 13 15 M 15 12 L 20 12 L 15 19 L 20 19" },          /* sono */
  { 0, 0x20, 0xff8fdc7cu, "C 12 14 6 M 7 10 L 3 4 M 17 10 L 21 4" },                                 /* sapo */
  { 0, 0x10, 0xffd6e4ffu, "M 4 6 L 7 6 M 10 6 L 13 6 M 16 6 L 20 6 M 4 18 L 7 18 M 10 18 L 13 18 M 16 18 L 20 18 M 4 10 L 4 14 M 20 10 L 20 14" }, /* invisivel */
  { 1, 0x04, 0xffd6e4ffu, "C 9 12 6 C 15 12 6" },                                                    /* imagem */
  { 2, 0x10, 0xffe0705cu, "M 6 6 L 18 6 L 18 18 L 6 18 L 6 6" },                                     /* parado */
  { 2, 0x04, 0xffb9b4d0u, "M 12 5 L 5 12 L 12 19 M 19 5 L 12 12 L 19 19" },                          /* lento */
  { 2, 0x08, 0xffffd98au, "M 12 5 L 19 12 L 12 19 M 5 5 L 12 12 L 5 19" },                           /* rapido */
  { 2, 0x02, 0xff7fcf9au, "M 12 4 L 12 20 M 4 12 L 20 12" },                                         /* regenera */
  { 2, 0x40, 0xffffe0a0u, "M 12 3 L 20 6 L 19 14 L 12 21 L 5 14 L 4 6 L 12 3" },                     /* protegido */
  { 2, 0x20, 0xff8fb4ffu, "M 12 3 L 20 6 L 19 14 L 12 21 L 5 14 L 4 6 L 12 3 M 12 8 L 12 16 M 8 12 L 16 12" }, /* casco */
  { 2, 0x80, 0xffa8f0f0u, "M 12 3 L 20 12 L 12 21 L 4 12 L 12 3 M 12 8 L 16 12 L 12 16" },           /* reflexo */
  { 3, 0x80, 0xffd6e4ffu, "M 4 13 L 12 6 L 20 13 M 4 20 L 12 13 L 20 20" },                          /* flutua */
  { 3, 0x04, 0xffffe0a0u, "M 12 20 L 4 11 L 6 5 L 12 8 L 18 5 L 20 11 L 12 20" },                    /* volta a vida */
};

static void desenha_estados(int quem, bool com_seta) {
  int f[4] = { ram[0x3ee4 + 2 * quem], ram[0x3ee5 + 2 * quem], ram[0x3ef8 + 2 * quem], ram[0x3ef9 + 2 * quem] };
  if (f[0] & 0x80 || f[3] & 0x20) return; /* fora de combate ou escondido */
  const Estado* tem[6];
  int n = 0;
  for (size_t i = 0; i < SDL_arraysize(estado) && n < 6; i++) if (f[estado[i].fonte] & estado[i].bit) {
    /* flutuar e o normal de muitos monstros */
    if (quem >= 4 && estado[i].fonte == 3 && estado[i].bit == 0x80) continue;
    tem[n++] = &estado[i];
  }
  if (!n) return;
  Ponto p = lugar(quem);
  const float t = 24, passo = 27;
  float l = n * passo - (passo - t), x = prende(arena_x(p.x) - l / 2, 8, tela_l - l - 8);
  /* a contagem do condenado o proprio jogo desenha sobre a cabeca: os outros sinais sobem */
  if (f[1] & 1) p.y -= 14;
  float y = arena_y(p.y) - t - 6 - (com_seta ? 8 * arena_escala() : 0);
  if (y < 6) y = 6;
  for (int i = 0; i < n; i++) {
    float cx = x + i * passo;
    caixa(cx, y, t, t, 0xa0101330u);
    caixa(cx, y + t - 1.5f, t, 1.5f, tem[i]->cor);
    icone(tem[i]->desenho, cx + 3, y + 2.5f, 18, tem[i]->cor);
  }
}

/* ---- cartoes ---- */

static int retrato_de(int i) {
  Pessoa p;
  int ator = ram[0x3ed8 + 2 * i];
  if (ram[0x3ee4 + 2 * i] & 0x20) return 15;
  for (int k = 0; k < 16; k++) if (ram[0x1850 + k] & 7 && pessoa(k, &p) && p.ator == ator) return p.estado & 0x20 && p.d[1] < 19 ? p.d[1] : p.retrato;
  return ator < 14 ? ator : 14;
}

#define VAO 18 /* entre cartoes */
static float mostrado_pv[4], mostrado_atb[4];

static void desenha_cartoes(void) {
  float l = prende(tela_l * 0.19f, 182, 252), a = 68, y = 720 - a - 14;
  int n = 0;
  for (int i = 0; i < 4; i++) if (membro(i)) n++;
  float x = tela_l - 16 - n * (l + VAO) + VAO;
  for (int i = 0; i < 4; i++) {
    if (!membro(i)) continue;
    int pv = par(0x3bf4 + 2 * i), mpv = par(0x3c1c + 2 * i), pm = par(0x3c08 + 2 * i), mpm = par(0x3c30 + 2 * i), atb = ram[0x2022 + i];
    bool caido = ram[0x3ee4 + 2 * i] & 0x80 || !pv, vez = VEZ == i && MENU, cheio = atb >= 250 && !caido;
    float q = (float)pv / mpv;
    /* as barras deslizam ate o valor novo */
    mostrado_pv[i] += (q - mostrado_pv[i]) * 0.2f;
    mostrado_atb[i] = atb / 255.0f < mostrado_atb[i] ? atb / 255.0f : mostrado_atb[i] + (atb / 255.0f - mostrado_atb[i]) * 0.4f;
    float s = vez ? 6 : 0, pulsa = 0.5f + 0.5f * sinf(quadro * 0.12f), op = caido ? 0.55f : 1;
    float r = l < 200 ? 0 : 48;
    latao(r > 0 ? L_CARTAO : L_COMANDO, x, y - s, l, a, r > 0 ? x + r + 14 : -1, 0.95f);
    if (vez) {
      degrade(x + 4, y - s + 4, l - 8, a - 8, alfa(0x70c9a25eu, 0.6f + 0.4f * pulsa), 0x00c9a25eu, false);
      peca(P_SETA, x + l / 2 - 13, y - s - 34 - 4 * pulsa, 26, 1);
    }
    if (r > 0) {
      int n = retrato_de(i);
      if (retrato_pintado(n)) rosto_desenha(n, x + 5, y - s + 5, r + 5, a - 10, op); /* enche a janela do cartao */
      else retrato_desenha(n, x + 7, y - s + 10, r, op);
    }
    float bx = x + (r > 0 ? r + 24 : 14), bl = l - (bx - x) - 14, by = y - s + 8;
    char t[24];
    escreve(TITULO, 16, bx, by, ESQUERDA, alfa(vez ? 0xffffe2aeu : CREME, op), nome_de(i));
    Cor c = q < 0.125f ? COR_RUIM : q < 0.35f ? COR_BAIXO : COR_PV;
    snprintf(t, sizeof t, "%d", pv);
    escreve(FORTE, 23, bx + bl, by - 4, DIREITA, alfa(caido ? COR_RUIM : q < 0.35f ? c : 0xffffffffu, op), t);
    barra(bx, by + 21, bl, 5, prende(mostrado_pv[i], 0, 1), alfa(c, op));
    if (mpm) {
      snprintf(t, sizeof t, "PM %d", pm);
      escreve(CORPO, 14, bx + bl, by + 27, DIREITA, alfa(COR_PM, op), t);
      barra(bx, by + 34, bl - 58, 3, (float)pm / mpm, alfa(COR_PM, op));
    }
    /* ATB: fio de latao no pe do cartao, que pulsa quando a vez chega */
    float ay = by + 47;
    caixa(bx, ay, bl, 4, alfa(0xc0060818u, op));
    if (!caido) caixa(bx, ay, bl * mostrado_atb[i], 4, cheio ? alfa(0xffffdf9au, 0.55f + 0.45f * pulsa) : 0xffa8824au);
    if (cheio) caixa(bx, ay - 2, bl, 8, alfa(0x50ffdf9au, pulsa));
    x += l + 8;
  }
}

static void desenha_monstros(void) {
  struct { int id, n; } g[6];
  int n = 0;
  for (int m = 0; m < 6; m++) {
    if (!monstro_vivo(m) || ram[0x3f01 + 2 * m] & 0x20) continue;
    int id = par(0x2001 + 2 * m), k = 0;
    while (k < n && g[k].id != id) k++;
    if (k == n) { g[n].id = id; g[n++].n = 0; }
    g[k].n++;
  }
  /* nomes no canto esquerdo, de baixo para cima; em telas estreitas os cartoes precisam do espaco */
  int vivos = 0;
  for (int i = 0; i < 4; i++) vivos += membro(i);
  if (tela_l < 1100 && vivos == 4) return;
  for (int k = 0; k < n && k < 3; k++) {
    char t[64];
    snprintf(t, sizeof t, g[k].n > 1 ? "%s  ×%d" : "%s", nome_monstro(g[k].id), g[k].n);
    escreve(CORPO, 19, 22, 720 - 32 - (n > 3 ? 3 : n) * 22 + k * 22 + 14, ESQUERDA, 0xe0f3ead6u, t);
  }
}

/* ---- comandos e listas ---- */

typedef struct { int linha, col, fim; char s[40]; bool cinza; } Trecho;

/* quebra as linhas em trechos separados por dois ou mais vazios, entre duas colunas */
static int trechos(int de, int ate, Trecho* t, int max) {
  int n = 0;
  for (int i = 0; i < bat_linhas; i++) {
    const LinhaTexto* l = &bat_linha[i];
    if (l->camada != 2) continue;
    for (int k = de; k < ate && n < max;) {
      if (l->letra[k] == 0xff) { k++; continue; }
      Trecho* r = &t[n];
      size_t c = 0;
      r->linha = i; r->col = k; r->cinza = false;
      int vazio = 0;
      for (; k < ate && vazio < 2; k++) {
        if (l->letra[k] == 0xff) { vazio++; continue; }
        const char* s = letra_do_jogo(l->letra[k]);
        if (vazio && c && c < 38) r->s[c++] = ' ';
        vazio = 0;
        if (*s && c + strlen(s) < 39) { memcpy(r->s + c, s, strlen(s)); c += strlen(s); r->cinza = l->cor[k] == 1; }
        r->fim = k + 1;
      }
      r->s[c] = 0;
      const char* inteiro = nome_inteiro(r->s);
      if (inteiro != r->s) snprintf(r->s, sizeof r->s, "%s", inteiro); /* o mesmo texto por cima dele se apaga */
      if (c) n++;
    }
  }
  return n;
}

static bool tem_equipe(void) { /* a janela da equipe esta aparecendo? as barras de ATB ocupam as colunas 25 a 30 */
  for (int i = 0; i < bat_linhas; i++) if (bat_linha[i].letra[25] == 0xf9 && bat_linha[i].letra[30] == 0xfa) return true;
  return false;
}

/* canto do painel que fica ao lado de quem escolhe, sem cobrir a equipe */
static void ancora(float l, float a, float* x, float* y) {
  int q = VEZ & 3, menor = 255, maior = 0;
  for (int i = 0; i < 4; i++) if (membro(i)) {
    int c = chao_x(i);
    if (abs(c - chao_x(q)) > 48) continue; /* ataque pelos dois lados: conta so quem esta perto */
    if (c < menor) menor = c;
    if (c > maior) maior = c;
  }
  bool direita = chao_x(q) < 128;
  *x = direita ? arena_x(maior + 16 + nucleo_lugar[q]) + 26 : arena_x(menor + nucleo_lugar[q]) - 26 - l;
  *y = arena_y(chao_y(q) + 4) - a / 2;
  *x = prende(*x, 12, tela_l - l - 12);
  *y = prende(*y, 56, 720 - 130 - a);
}

static void ponta(float x, float y, float l, float a) { /* liga o painel ao personagem */
  int q = VEZ & 3;
  bool direita = chao_x(q) < 128;
  float cy = prende(arena_y(chao_y(q) + 4), y + 14, y + a - 14), px = direita ? x - 9 : x + l + 9, b = direita ? x : x + l;
  float x0 = arena_x(chao_x(q) + nucleo_lugar[q] + (direita ? 18 : -2));
  caixa(px < x0 ? px : x0, cy - 0.75f, fabsf(px - x0), 1.5f, alfa(LATAO, 0.55f));
  icone("M 12 6 L 18 12 L 12 18 L 6 12 L 12 6", b - 12, cy - 12, 24, 0xffecc987u);
}

static void destaque(float x, float y, float l, float a) {
  degrade(x, y, l, a, alfa(0xb0c9a25eu, 0.75f + 0.25f * sinf(quadro * 0.12f)), 0x18c9a25eu, true);
  caixa(x, y, 3, a, 0xffffe2aeu);
}

static float entra; /* abertura do painel, 0 a 1 */
static int entra_tipo;

static float abre_painel(int tipo) {
  if (entra_tipo != tipo) { entra_tipo = tipo; entra = 0.25f; }
  entra += (1 - entra) * 0.3f;
  return entra;
}

static void guarda_comandos(void) {
  if (MENU != M_COMANDOS || VEZ > 3) return;
  Trecho t[8];
  int n = trechos(2, 13, t, 8);
  for (int i = 0; i < 4 && n; i++) {
    comando[VEZ][i][0] = 0;
    for (int k = 0; k < n; k++) if (abs(bat_linha[t[k].linha].y - (163 + 12 * i)) < 4) snprintf(comando[VEZ][i], 40, "%s", t[k].s);
    if (comando[VEZ][i][0]) menu_de = VEZ;
  }
}

static void desenha_comandos(void) {
  int vez = VEZ & 3, tem = 0;
  for (int i = 0; i < 4; i++) tem += ram[0x202e + 12 * vez + 3 * i] != 0xff && comando[vez][i][0];
  if (!tem) return; /* lutas de cena abrem o menu vazio */
  bool lado = MENU == M_FILEIRA || MENU == M_DEFENDER;
  const float h = 33, l = 178;
  float a = 4 * h + 18, x, y, op = abre_painel(1);
  ancora(l, a, &x, &y);
  latao(L_COMANDO, x, y, l, a, -1, op);
  ponta(x, y, l, a);
  Ponto m[4];
  int nm = lado ? 0 : maos(m, 4, false);
  for (int i = 0; i < 4; i++) {
    if (ram[0x202e + 12 * vez + 3 * i] == 0xff) continue;
    float ly = y + 9 + i * h;
    bool cinza = ram[0x202f + 12 * vez + 3 * i] & 0x80;
    for (int k = 0; k < nm; k++) if (abs(m[k].y + 3 - (163 + 12 * i)) < 6) { destaque(x + 6, ly, l - 12, h - 1); mao(x + 14, ly + h / 2, 34, op); }
    escreve(TITULO, 19, x + 24, ly + 4, ESQUERDA, alfa(cinza ? APAGADO : CREME, op * (lado ? 0.45f : 1)), comando[vez][i]);
  }
  if (lado) {
    const char* s = MENU == M_FILEIRA ? "Trocar de fileira" : "Defender";
    float w = texto_largura(TITULO, 18, s) + 44, px = MENU == M_FILEIRA ? x - w + 24 : x + l - 24;
    px = prende(px, 8, tela_l - w - 8);
    latao(L_COMANDO, px, y + a / 2 - 22, w, 44, -1, 1);
    destaque(px + 5, y + a / 2 - 17, w - 10, 34);
    escreve(TITULO, 18, px + w / 2, y + a / 2 - 12, CENTRO, CREME, s);
  } else {
    /* os atalhos que o jogo original nao conta */
    float py = y + a + 13;
    caixa(x, py, l, 21, alfa(0xa0101330u, op));
    icone("M 15 5 L 8 12 L 15 19", x + 3, py + 3, 15, alfa(LATAO, op));
    escreve(CORPO, 14, x + 21, py + 1, ESQUERDA, alfa(CREME, 0.85f * op), "Fileira");
    escreve(CORPO, 14, x + l - 21, py + 1, DIREITA, alfa(CREME, 0.85f * op), "Defender");
    icone("M 9 5 L 16 12 L 9 19", x + l - 18, py + 3, 15, alfa(LATAO, op));
  }
}

static int custo_de(const char* s) { /* na lista: o esper, 54 magias, 24 lores */
  int lista = 0x208e + 0x13c * (VEZ & 3);
  for (int i = 0; i < 0x4f; i++) {
    int id = ram[lista + 4 * i];
    const char* m = i == 0 || id == 0xff ? "" : i > 54 ? nome_lore(id) : id < 54 ? nome_magia(id) : "";
    if (*m && !strcmp(m, s)) return ram[lista + 4 * i + 3];
  }
  return -1;
}

static bool tem_item(void) { /* os 256 lugares do inventario na luta, de 5 bytes; FF: vazio */
  for (int i = 0; i < 256; i++) if (ram[0x2686 + 5 * i] != 0xff) return true;
  return false;
}

static void desenha_lista(void) {
  static Trecho t[32];
  int n = trechos(1, 31, t, 32);
  if (!n) { /* a lista guarda o lugar de cada magia, e ha paginas inteiras sem nenhuma */
    bool sem_itens = MENU == 0x0a && !tem_item();
    if (MENU != 0x0e && MENU != 0x1b && !sem_itens) return;
    const char* s = sem_itens ? "Nenhum item. Aperte B para voltar." : "Nenhuma magia nesta parte da lista. Desça para procurar.";
    float l = texto_largura(CORPO, 19, s) + 48, x, y, op = abre_painel(2);
    ancora(l, 48, &x, &y);
    latao(L_COMANDO, x, y, l, 48, -1, op);
    ponta(x, y, l, 48);
    escreve(CORPO, 19, x + l / 2, y + 12, CENTRO, alfa(SUAVE, op), s);
    return;
  }
  /* a mao aponta para o trecho logo a direita dela */
  Ponto m[4];
  int nm = maos(m, 4, false), escolhido = -1, perto = 999, col0 = 99, col1 = 0;
  bool itens = false;
  for (int i = 0; i < n; i++) {
    if (t[i].col < col0) col0 = t[i].col;
    if (t[i].fim > col1) col1 = t[i].fim;
    if (t[i].s[0] == ':') itens = true;
    if (!nm) continue;
    int d = abs(bat_linha[t[i].linha].y - m[0].y - 5) * 4 + abs(t[i].col * 8 - (m[0].x + 14));
    if (t[i].s[0] != ':' && d < perto && d < 80) { perto = d; escolhido = i; }
  }
  bool magia = MENU == 0x0e || MENU == 0x1b || (escolhido >= 0 && custo_de(t[escolhido].s) >= 0);
  const float h = 34, passo = 11.6f;
  float l = (col1 - col0) * passo + 60, a = 4 * h + 20 + (magia ? 30 : 0), x, y;
  if (l < 300) l = 300;
  if (itens) l = 430;
  float op = abre_painel(2);
  ancora(l, a, &x, &y);
  latao(L_COMANDO, x, y, l, a, -1, op);
  ponta(x, y, l, a);
  int topo = bat_linha[t[0].linha].y;
  for (int i = 0; i < n; i++) {
    float lx = x + 26 + (t[i].col - col0) * passo, ly = y + 10 + (bat_linha[t[i].linha].y - topo) / 12.0f * h;
    Cor c = alfa(t[i].cinza ? APAGADO : CREME, op);
    if (i == escolhido) {
      float w = itens ? l - 16 : 14 * passo + 16;
      if (lx - 12 + w > x + l - 8) w = x + l - 8 - lx + 12;
      destaque(itens ? x + 8 : lx - 12, ly, w, h - 2);
      mao(itens ? x + 16 : lx - 4, ly + h / 2 - 1, 34, op);
    }
    if (t[i].s[0] == ':') { /* quantidade e tipo */
      const char* q = t[i].s + 1;
      while (*q == ' ') q++;
      escreve(FORTE, 20, x + 250, ly + 4, DIREITA, c, q);
    } else if (itens && t[i].col > col0 + 10) {
      escreve(CORPO, 15, x + l - 22, ly + 8, DIREITA, alfa(SUAVE, op * (t[i].cinza ? 0.6f : 0.9f)), t[i].s);
    } else escreve(CORPO, 21, lx, ly + 3, ESQUERDA, c, t[i].s);
  }
  if (magia) {
    char s[48];
    int q = VEZ & 3, custo = escolhido >= 0 ? custo_de(t[escolhido].s) : -1;
    caixa(x + 18, y + a - 34, l - 36, 1, alfa(LATAO, 0.4f * op));
    snprintf(s, sizeof s, "PM %d/%d", par(0x3c08 + 2 * q), par(0x3c30 + 2 * q));
    escreve(CORPO, 17, x + 24, y + a - 28, ESQUERDA, alfa(COR_PM, op), s);
    if (custo >= 0) { snprintf(s, sizeof s, "gasta %d", custo); escreve(CORPO, 17, x + l - 24, y + a - 28, DIREITA, alfa(CREME, op), s); }
  }
}

/* esgrima: oito golpes que carregam com o tempo */
static void desenha_espada(void) {
  int nivel = 0;
  for (int i = 0; i < bat_linhas; i++) for (int k = 2; k < 13; k++) {
    int d = bat_linha[i].letra[k] - 0xb4;
    if (d >= 1 && d <= 8 && bat_linha[i].cor[k] == 2) nivel = d;
  }
  float l = 330, a = 92, x, y, op = abre_painel(3), gx, gl = 224;
  static float carga;
  ancora(l, a, &x, &y);
  latao(L_COMANDO, x, y, l, a, -1, op);
  carga += (nivel / 8.0f - carga) * 0.25f;
  gx = x + (l - gl) / 2;
  latao(L_MEDIDOR, gx, y + 58, gl, 20, -1, op);
  degrade(gx, y + 61, gl * carga, 14, 0xffe8dcffu, 0xff6a5ce0u, false);
  ponta(x, y, l, a);
  for (int i = 1; i <= 8; i++) {
    float cx = gx + (i - 0.5f) * gl / 8;
    bool sabe = false;
    for (int j = 0; j < bat_linhas; j++) for (int k = 2; k < 13; k++) if (bat_linha[j].letra[k] == 0xb4 + i && bat_linha[j].cor[k] != 1) sabe = true;
    char t[4];
    snprintf(t, sizeof t, "%d", i);
    if (i == nivel) destaque(cx - 13, y + 12, 27, 32);
    escreve(FORTE, 25, cx, y + 13, CENTRO, alfa(!sabe ? APAGADO : i <= nivel ? 0xffffdf9au : CREME, op), t);
    if (i < 8) caixa(gx + i * gl / 8 - 0.5f, y + 61, 1, 14, 0x80060818u);
  }
}

static void desenha_janelas(const uint32_t* original) {
  if (menu_de < 0 || !membro(menu_de) || voltando) { entra_tipo = 0; return; }
  bool equipe = tem_equipe();
  switch (MENU) {
    case M_COMANDOS: case M_FILEIRA: case M_DEFENDER: desenha_comandos(); return;
    case M_ALVO: entra_tipo = 0; return;
    case M_ESPADA: desenha_espada(); return;
    case M_GOLPES: {
      const char* s = "Faça o golpe e confirme com A";
      float l = texto_largura(CORPO, 20, s) + 48, x, y;
      ancora(l, 46, &x, &y);
      latao(L_COMANDO, x, y, l, 46, -1, abre_painel(4));
      ponta(x, y, l, 46);
      escreve(CORPO, 20, x + l / 2, y + 10, CENTRO, CREME, s);
      return;
    }
    case M_CACA_NIQUEIS: {
      float x, y, l = 3.6f * 120 + 24, a = 3.6f * 54 + 24;
      ancora(l, a, &x, &y);
      latao(L_COMANDO, x, y, l, a, -1, 1);
      ponta(x, y, l, a);
      recorte_original(original, (SDL_Rect){ 68, 160, 120, 54 }, x + 12, y + 12, l - 24, a - 24, 1);
      return;
    }
  }
  if (!equipe) desenha_lista(); else entra_tipo = 0;
}

/* ---- alvo e avisos ---- */

static void etiqueta(float cx, float y, const char* s, Cor c) {
  float l = texto_largura(CORPO, 19, s) + 30;
  float x = prende(cx - l / 2, 8, tela_l - l - 8);
  caixa(x, y, l, 29, 0xc8101330u);
  caixa(x, y + 28, l, 1.5f, LATAO);
  escreve(CORPO, 19, x + l / 2, y + 3, CENTRO, c, s);
}

static void desenha_alvo(void) {
  if (MENU != M_ALVO || VEZ > 3) return;
  Ponto d[16];
  const float lado = 15 * arena_escala();
  for (int i = maos(d, 16, true); i-- > 0;)
    if (d[i].esquerda) mao_esquerda(arena_x(d[i].x + 1), arena_y(d[i].y + 7), lado, 1);
    else mao(arena_x(d[i].x + 15), arena_y(d[i].y + 7), lado, 1);
  int e = ALVO_EQUIPE & 15, m = ALVO_MONSTROS & 63, n = 0, quem = 0;
  for (int i = 0; i < 4; i++) if (e >> i & 1) { n++; quem = i; }
  for (int i = 0; i < 6; i++) if (m >> i & 1) { n++; quem = 4 + i; }
  if (!n) return;
  if (n == 1) {
    Ponto p[4];
    int k = maos(p, 4, true);
    if (k) etiqueta(arena_x(p[0].x + 8), arena_y(p[0].y) - 34 < 8 ? arena_y(p[0].y + 16) + 6 : arena_y(p[0].y) - 34, nome_de(quem), CREME);
  } else etiqueta(tela_l / 2, 60, e && m ? "Todos" : e ? "Toda a equipe" : "Todos os inimigos", CREME);
}

static void desenha_aviso(const uint32_t* original) {
  static float op;
  if (!bat_avisos) { op = 0.3f; return; }
  op += (1 - op) * 0.35f;
  if (bat_aviso_cru) { /* desenho que nao e texto conhecido: mostra o original, menor */
    Aviso v = nucleo_aviso(&jogo->video);
    float l = v.l * 8 * 2.6f, a = v.a * 8 * 2.6f;
    recorte_original(original, (SDL_Rect){ v.x * 8, v.y * 8, v.l * 8, v.a * 8 }, (tela_l - l) / 2, 12, l, a, 0.95f);
    return;
  }
  float l = 0;
  if (bat_aviso_curto && bat_avisos == 1) {
    /* nome do golpe junto de quem ataca */
    const char* nome = nome_inteiro(bat_aviso[0]);
    l = texto_largura(TITULO, 21, nome) + 48;
    int q = QUEM_AGE;
    float x = (tela_l - l) / 2, y = 14;
    if (q < 10 && (q >= 4 || membro(q))) {
      Ponto p = lugar(q);
      x = prende(arena_x(p.x) - l / 2, 10, tela_l - l - 10);
      y = prende(arena_y(p.y) - 74, 10, 560);
    }
    latao(L_COMANDO, x, y, l, 40, -1, op);
    escreve(TITULO, 21, x + l / 2, y + 7, CENTRO, alfa(CREME, op), nome);
    return;
  }
  for (int i = 0; i < bat_avisos; i++) { float w = texto_largura(CORPO, 23, bat_aviso[i]); if (w > l) l = w; }
  l += 64;
  float x = (tela_l - l) / 2, a = 30 * bat_avisos + 20;
  latao(L_COMANDO, x, 18, l, a, -1, op);
  for (int i = 0; i < bat_avisos; i++) escreve(CORPO, 23, x + 32, 18 + 9 + 30 * i, ESQUERDA, alfa(CREME, op), bat_aviso[i]);
}

/* A conversa toma o lugar dos cartoes, como no jogo; o nome de quem fala vem sozinho na primeira linha. */
static void poe_letra(Fala* f, int l, const char* t) {
  if (f->n[l] < 80) { Sinal* s = &f->s[l][f->n[l]++]; snprintf(s->t, sizeof s->t, "%s", t); s->cru = -1; }
}

/* uma linha lida da tela, letra a letra */
static void poe_lida(Fala* f, int l, const char* t) {
  while (*t) {
    char c[5] = { *t++ };
    for (int k = 1; k < 4 && (*t & 0xc0) == 0x80; k++) c[k] = *t++;
    poe_letra(f, l, c);
  }
}

/* quantas letras de "tem" cabem no comeco de "toda", sem contar espacos; -1 se diferem */
static int comeca(const Fala* toda, int l, const Fala* tem, int k) {
  int i = 0;
  for (int j = 0; j < tem->n[k]; j++) {
    if (*tem->s[k][j].t == ' ') continue;
    while (i < toda->n[l] && *toda->s[l][i].t == ' ') i++;
    if (i == toda->n[l] || strcmp(toda->s[l][i++].t, tem->s[k][j].t)) return -1;
  }
  return i;
}

/* A fala inteira, do texto que a luta esta mostrando ($48: a proxima letra), para a caixa nao se mexer enquanto as letras aparecem.
 * false se o que esta na tela nao e um pedaco dela. */
static bool fala_da_rom(const Fala* tem, int linhas, Fala* f, int visto[4]) {
  enum { MAX = 16 };
  static Fala t[MAX / 4];
  uint32_t agora = ram[0x48] | (uint32_t)ram[0x49] << 8, p = 0;
  int l = 0;
  if (ram[0x4a] != 0xd0) return false;
  for (int i = 0; i < 256; i++) { uint32_t q = rom[0x10d000 + 2 * i] | (uint32_t)rom[0x10d001 + 2 * i] << 8; if (q <= agora && q > p) p = q; }
  if (p < 0xd200) return false;
  memset(t, 0, sizeof t);
  for (int c; p < 0xffff && (c = rom[0x100000 + p]); p++) {
    if (c == 1) { if (++l == MAX) break; }
    else if (c == 2) {
      const uint8_t* q = ram + 0x1602 + 37 * (rom[0x100000 + ++p] & 15);
      for (int i = 0; i < 6 && q[i] != 0xff; i++) poe_letra(&t[l / 4], l % 4, letra_do_jogo(q[i]));
    } else if (c >= 0x20) poe_letra(&t[l / 4], l % 4, letra_do_jogo(c));
  }
  int total = l < MAX ? l + 1 : MAX;
  for (int de = 0; de + linhas <= total; de++) {
    int k = 0;
    memset(visto, 0, 4 * sizeof *visto);
    for (; k < linhas; k++) {
      const Fala* x = &t[(de + k) / 4];
      if ((visto[k] = comeca(x, (de + k) % 4, tem, k)) < 0) break;
    }
    if (k < linhas) continue;
    memset(f, 0, sizeof *f);
    for (k = 0; k < 4 && de + k < total; k++) { const Fala* x = &t[(de + k) / 4]; f->n[k] = x->n[(de + k) % 4]; memcpy(f->s[k], x->s[(de + k) % 4], sizeof f->s[k]); }
    return true;
  }
  return false;
}

static void desenha_fala(const uint32_t* original) {
  if (bat_falas < 0) { recorte_original(original, (SDL_Rect){ 0, ARENA_Y + ARENA_A, TELA_L, TELA_A - ARENA_Y - ARENA_A }, (tela_l - 900) / 2, 540, 900, 176, 0.95f); return; }
  static Fala tem, f;
  int visto[4];
  const float l = tela_l < 900 ? tela_l - 40 : 860, a = 190, x = (tela_l - l) / 2, y = 720 - 14 - a;
  latao(L_TEXTO, x, y, l, a, -1, 1);
  memset(&tem, 0, sizeof tem);
  for (int i = 0; i < bat_falas; i++) poe_lida(&tem, i, bat_fala[i]);
  if (!fala_da_rom(&tem, bat_falas, &f, visto)) { f = tem; memcpy(visto, tem.n, sizeof visto); }
  /* aqui o texto nunca quebra sozinho: a linha seguinte so e outra frase se a de antes terminou */
  for (int i = 1; i < 4; i++) {
    int n = f.n[i - 1];
    while (n && *f.s[i - 1][n - 1].t == ' ') n--;
    f.dura[i] = !n || strstr(".!?:…”", f.s[i - 1][n - 1].t);
  }
  fala_desenha(&f, visto, x + 66, y + 18, l - 132, a - 36, 38, 1, -1);
}

/* na cena em 3D quem escolhe leva a seta, e quem caiu leva o aviso */
static void marca_equipe(void) {
  for (int i = 0; i < 4; i++) if (membro(i)) {
    float x, y;
    luta3d_lugar(i, &x, &y);
    if (ram[0x3ee4 + 2 * i] & 0x80 || !par(0x3bf4 + 2 * i)) etiqueta(x, y + 60, "Fora de combate", COR_RUIM);
    else if (VEZ == i && MENU) peca(P_SETA, x - 15, y - 30 - 4 * sinf(quadro * 0.12f), 30, 1);
  }
}

void batalha_desenha(const uint32_t* original) {
  if (luta3d_ativa()) marca_equipe();
  for (int m = 0; m < 6; m++) if (monstro_vivo(m)) desenha_estados(4 + m, false);
  for (int i = 0; i < 4; i++) if (membro(i)) desenha_estados(i, VEZ == i && MENU);
  desenha_monstros();
  if (bat_falas) desenha_fala(original);
  else { desenha_cartoes(); desenha_janelas(original); desenha_alvo(); }
  desenha_aviso(original);
  if (luta3d_ativa()) luta3d_numeros();
}
