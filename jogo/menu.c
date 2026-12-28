#include "menu.h"
#include "motor_c.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arvore.h"
#include "dados.h"
#include "sons.h"
#include "tela.h"

bool menu_moderno = true;

/* memoria do menu original (USA 1.0) */
#define ESTADO ram[0x26]
#define ROLAGEM ram[0x4a]
#define CURSOR ram[0x4b]
#define ESCOLHIDO ram[0x28]
#define LISTA (ram + 0x9d89)
#define VAGA(i) ram[0x69 + (i)]

enum { E_MENU = 0x05, E_PESSOA = 0x06, E_ITENS = 0x08, E_TECNICAS = 0x0a, E_STATUS = 0x0c, E_AJUSTES = 0x0e, E_ORDEM = 0x0f,
       E_ORDEM2 = 0x10, E_ITEM_OPCAO = 0x17, E_ITEM_PEGO = 0x19, E_MAGIAS = 0x1a, E_ESPERS = 0x1e, E_EQUIP = 0x36,
       E_ALVO = 0x3b, E_ALVO_TODOS = 0x3d, E_ESPER = 0x4d, E_RECUSA = 0x34, E_EQUIP_VAGA = 0x55, E_EQUIP_LISTA = 0x57, E_RELIQ = 0x59,
       E_RELIQ_VAGA = 0x5a, E_RELIQ_LISTA = 0x5b, E_RELIQ_TIRA = 0x5c, E_ITEM_ALVO = 0x70, E_ESPADA = 0x3e, E_BLITZ = 0x33,
       E_LORE = 0x1b, E_DANCA = 0x1c, E_RAGE = 0x1d, E_RAROS = 0x18, E_FICHA_ITEM = 0x64, E_COPIA = 0x6a, E_COMANDOS = 0x48,
       E_COMANDO = 0x62, E_COMANDO2 = 0x63, E_CONTROLES = 0x4c, E_ARQUIVOS = 0x13, E_SALVAR = 0x14, E_SALVAR_SIM = 0x16, E_MUDOU = 0x6c };

enum { O_ITENS, O_MAGIA, O_ESPERS, O_TECNICAS, O_EQUIPAR, O_RELIQUIAS, O_CONJUNTO, O_FORMACAO, O_STATUS, O_AJUSTES, O_SALVAR, N_OPCOES };
static const struct { const char *nome, *icone; int original; } opcao[N_OPCOES] = {
  { "Itens", "M8 8 L7 4 L17 4 L16 8 M8 8 L4 14 L5 20 L19 20 L20 14 L16 8 L8 8 M9 14 L15 14", 0 },
  { "Magia", "M12 2 L14 10 L22 12 L14 14 L12 22 L10 14 L2 12 L10 10 L12 2 M19 3 L19 7 M17 5 L21 5", 1 },
  { "Espers", "M12 2 L18 9 L12 22 L6 9 L12 2 M6 9 L18 9 M12 2 L10 9 L12 22 L14 9 L12 2", 1 },
  { "Técnicas", "M4 20 L16 8 M14 6 L18 10 M16 8 L21 3 M4 14 L4 20 L10 20 M5 4 L9 8 M3 8 L7 10 M9 2 L11 6", 1 },
  { "Equipar", "M12 2 L20 5 L20 12 L17 18 L12 22 L7 18 L4 12 L4 5 L12 2 M12 6 L12 18 M8 10 L16 10", 2 },
  { "Relíquias", "C12 15 6 M9 9 L7 4 L12 2 L17 4 L15 9 M7 4 L17 4", 3 },
  { "Transferir", "M4 8 L19 8 M15 4 L19 8 L15 12 M20 16 L5 16 M9 12 L5 16 L9 20", -1 },
  { "Formação", "C8 7 3 C16 7 3 M3 20 L4 14 L8 12 L12 14 L12 20 M12 14 L16 12 L20 14 L21 20", -1 },
  { "Status", "M4 20 L4 12 L8 12 L8 20 M10 20 L10 4 L14 4 L14 20 M16 20 L16 9 L20 9 L20 20 M2 20 L22 20", 4 },
  { "Ajustes", "C12 12 4 C12 12 8 M12 1 L12 4 M12 20 L12 23 M1 12 L4 12 M20 12 L23 12 M4 4 L6 6 M18 18 L20 20 M20 4 L18 6 M4 20 L6 18", 5 },
  { "Salvar", "M4 3 L17 3 L21 7 L21 21 L4 21 L4 3 M8 3 L8 9 L15 9 L15 3 M7 21 L7 14 L18 14 L18 21", 6 } };

enum { P_NADA, P_ITENS, P_MAGIAS, P_ESPERS, P_ESPER, P_EQUIP, P_RELIQ, P_CONJUNTO, P_GOLPES, P_STATUS, P_AJUSTES, P_SALVAR, P_FICHA, P_ORIGINAL };
enum { FECHADO, ABRINDO, ABERTO, FECHANDO };

static Console *jogo, *cenario;
static Quadro img_cenario;
static bool tem_cenario, cenario_vivo, cenario_mudou;
static int brilho;             /* do ultimo quadro do jogo, 0 a 15 */
static int fase, relogio;
static float abre;              /* 0 a 1: menu entrando */
static int sel;                 /* opcao da barra lateral */
static int painel_atual;
static float gaveta;            /* 0 a 1: gaveta entrando */
static uint32_t antes;          /* botoes do quadro anterior */
static int segura;
static bool segue;              /* o cursor original ainda nao alcancou a barra lateral */
static int segue_t;
static int quadros_estranhos;   /* ha quanto tempo a tela original esta num estado que nao redesenhamos */
static bool tecnica_direta;     /* a pessoa so tem uma tecnica: a lista delas nao aparece */
static bool dos_raros;          /* ao sair dos itens raros, volta para os itens */
static char aviso[80];
static int aviso_t;
static int equipe[4] = { -1, -1, -1, -1 };

/* O que se viu por ultimo em cada tela original. A gaveta desenha daqui, porque ela continua aberta enquanto o menu
 * original ja esta em outra tela (escolhendo em quem usar, por exemplo). */
static struct {
  int item, item_topo, magia, magia_topo, esper, esper_topo, detalhe, detalhe_cursor, vaga, peca, peca_topo;
  int itens_cinza, magias_cinza, pecas_cinza; /* um bit por linha visivel */
  bool escolhendo_peca;
  uint8_t magias[54], espers[28];
} visto;
static uint8_t copia[0x2000]; /* fichas da equipe antes de a tela de salvar trocar pela previa do save antigo */

/* ---- quem aperta os botoes do menu original ---- */

enum { PA_CURSOR, PA_ATE, PA_TOQUE, PA_ESPERA };
typedef struct { int tipo; uint32_t botao; int alvo; } Passo;
static Passo fila[16];
static int fila_n, fila_t, fila_origem;

static void passo(int tipo, uint32_t botao, int alvo) {
  if (fila_n < 16) fila[fila_n++] = (Passo){ tipo, botao, alvo };
}
static void passo_feito(void) {
  memmove(fila, fila + 1, (size_t)--fila_n * sizeof fila[0]);
  fila_t = 0;
}
static void avisa(const char* s) { snprintf(aviso, sizeof aviso, "%s", s); aviso_t = 150; }

static uint32_t fila_quadro(void) {
  Passo* p = &fila[0];
  int t = fila_t++;
  if (t == 0) { fila_origem = ESTADO; if (p->tipo != PA_ESPERA) return 0; }
  bool falhou = false;
  uint32_t b = 0;
  switch (p->tipo) {
    case PA_CURSOR: /* botao: o que avanca; o oposto volta */
      if (CURSOR == p->alvo) { passo_feito(); break; }
      if (t % 6 < 3) b = CURSOR < p->alvo ? p->botao : p->botao == B_BAIXO ? B_CIMA : B_ESQ;
      falhou = t > 120;
      break;
    case PA_ATE:
      if (ESTADO == p->alvo) { passo_feito(); break; }
      if (ESTADO == fila_origem && t % 16 < 3) b = p->botao;
      falhou = ESTADO == fila_origem ? t > 56 : t > 240;
      break;
    case PA_TOQUE:
      if (t < 4) b = p->botao;
      else if (t > p->alvo) passo_feito();
      break;
    case PA_ESPERA:
      if (t > p->alvo) passo_feito();
      break;
  }
  if (falhou) {
    fila_n = fila_t = 0;
    avisa(sel == O_SALVAR ? "Só dá para salvar no mapa-múndi e nos pontos de save" : "Não disponível agora");
  }
  return b;
}

/* ---- sons ----
 * O menu original faz um som a cada botao, e a interface as vezes aperta varios por um gesto so do jogador: fechar uma
 * tela que ela dispensa, repetir um botao, levar o cursor. Os sons dele ficam presos, e sai um por gesto. */
static bool gesto_soou;
static int sozinho; /* quadros desde que a interface apertou por conta dela, contados para tras */

static void som(int qual) { sons_fixo(qual); gesto_soou = true; }
static void solta_som(void) {
  int q = sons_colhe();
  if (sozinho) sozinho--;
  if (q >= 0 && !(gesto_soou && sozinho)) som(q);
}

/* ---- transferir reliquias e esper de uma pessoa para outra ----
 *
 * O pedido vira uma lista de tarefas. A cada quadro, conforme a tela em que o menu original esta, sai o botao que
 * aproxima da tarefa atual; ela termina quando a ficha da pessoa mostra o resultado. */

enum { C_NADA, C_DE, C_PARA, C_ANDANDO };
enum { T_TIRA_RELIQ, T_TIRA_ESPER, T_POE_RELIQ, T_POE_ESPER };
typedef struct { int tipo, vaga, qual, valor; } Tarefa; /* vaga: lugar na equipe; qual: 0 ou 1, a reliquia */
static struct {
  int modo, de, para, cursor;
  Tarefa t[12];
  int n, i, tempo, parado, estado, falhas;
} conj;

static int de_esper(const Tarefa* t) { return t->tipo == T_TIRA_ESPER || t->tipo == T_POE_ESPER; }

static bool cumprida(const Tarefa* t) {
  Pessoa p;
  if (!pessoa(equipe[t->vaga], &p)) return true;
  int tem = de_esper(t) ? p.esper : p.d[0x23 + t->qual];
  return t->tipo == T_TIRA_RELIQ || t->tipo == T_TIRA_ESPER ? (de_esper(t) ? tem >= 27 : tem == 0xff) : tem == t->valor;
}

static void tarefa(int tipo, int vaga, int qual, int valor) { conj.t[conj.n++] = (Tarefa){ tipo, vaga, qual, valor }; }

static bool passa_esper(const Pessoa* a, const Pessoa* b) { return a->esper < 27 && b->ator < 12; }

/* troca = tambem leva o conjunto do segundo para o primeiro; sem ela, o que o segundo usava vai para a bolsa */
static bool pede_conjunto(bool troca) {
  Pessoa a, b;
  conj.n = conj.i = conj.falhas = 0;
  if (!pessoa(equipe[conj.de], &a) || !pessoa(equipe[conj.para], &b)) return false;
  bool vai[2], volta[2], ea = passa_esper(&a, &b), eb = troca && passa_esper(&b, &a);
  int ra[2], rb[2], esper_a = a.esper, esper_b = b.esper;
  for (int k = 0; k < 2; k++) {
    ra[k] = a.d[0x23 + k]; rb[k] = b.d[0x23 + k];
    vai[k] = pode_usar(b.ator, ra[k]); volta[k] = troca && pode_usar(a.ator, rb[k]);
  }
  for (int k = 0; k < 2; k++) if (vai[k]) tarefa(T_TIRA_RELIQ, conj.de, k, 0);
  for (int k = 0; k < 2; k++) if (volta[k]) tarefa(T_TIRA_RELIQ, conj.para, k, 0);
  if (ea) tarefa(T_TIRA_ESPER, conj.de, 0, 0);
  if (eb) tarefa(T_TIRA_ESPER, conj.para, 0, 0);
  if (ea) tarefa(T_POE_ESPER, conj.para, 0, esper_a);
  if (eb) tarefa(T_POE_ESPER, conj.de, 0, esper_b);
  for (int k = 0; k < 2; k++) if (vai[k]) tarefa(T_POE_RELIQ, conj.para, k, ra[k]);
  for (int k = 0; k < 2; k++) if (volta[k]) tarefa(T_POE_RELIQ, conj.de, k, rb[k]);
  return conj.n > 0;
}

/* leva o cursor original ate alvo; colunas = largura da grade. 0 quando ja chegou */
static uint32_t rumo(int alvo, int colunas) {
  int c = CURSOR;
  if (c / colunas != alvo / colunas) return c < alvo ? B_BAIXO : B_CIMA;
  return c < alvo ? B_DIR : c > alvo ? B_ESQ : 0;
}
static uint32_t vai_e_aperta(int alvo, int colunas) {
  uint32_t b = rumo(alvo, colunas);
  return b ? b : B_A;
}

static uint32_t botao_da_tarefa(const Tarefa* t) {
  int e = ESTADO;
  bool esper = de_esper(t), certo = ESCOLHIDO == t->vaga;
  switch (e) {
    case E_MENU: return vai_e_aperta(opcao[esper ? O_ESPERS : O_RELIQUIAS].original, 1);
    case E_PESSOA: return vai_e_aperta(t->vaga, 1);
    case E_RELIQ:
      if (esper || !certo) return B_B;
      return vai_e_aperta(t->tipo == T_TIRA_RELIQ ? 1 : 0, 2);
    case E_RELIQ_TIRA: return t->tipo == T_TIRA_RELIQ && certo ? vai_e_aperta(t->qual, 1) : B_B;
    case E_RELIQ_VAGA: return t->tipo == T_POE_RELIQ && certo ? vai_e_aperta(t->qual, 1) : B_B;
    case E_RELIQ_LISTA:
      if (t->tipo == T_POE_RELIQ && certo)
        for (int i = 0; i < LISTA[0]; i++) if (ram[0x1869 + LISTA[1 + i]] == t->valor) return vai_e_aperta(i, 1);
      return B_B;
    case E_TECNICAS: return esper && certo ? vai_e_aperta(0, 1) : B_B;
    case E_ESPERS:
      if (esper && certo)
        for (int i = 0; i < 28; i++) if (t->tipo == T_TIRA_ESPER ? LISTA[i] == 0xff : LISTA[i] == t->valor) return vai_e_aperta(i, 2);
      return B_B;
    case E_ESPER: return t->tipo == T_POE_ESPER && certo && ram[0x99] == t->valor ? vai_e_aperta(0, 1) : B_B;
    case E_EQUIP: case E_EQUIP_VAGA: case E_EQUIP_LISTA: case E_MAGIAS: return B_B;
  }
  return 0; /* tela de passagem: esperar */
}

static uint32_t conjunto_quadro(void) {
  if (ESTADO != conj.estado) { conj.estado = ESTADO; conj.parado = 0; }
  conj.parado++;
  conj.tempo++;
  while (conj.i < conj.n && (cumprida(&conj.t[conj.i]) || conj.tempo > 1500)) {
    if (!cumprida(&conj.t[conj.i])) conj.falhas++;
    conj.i++; conj.tempo = 0;
  }
  if (brilho < 15) return 0;
  uint32_t b;
  if (conj.i < conj.n) b = botao_da_tarefa(&conj.t[conj.i]);
  else if (ESTADO == E_MENU) {
    conj.modo = C_NADA;
    avisa(conj.falhas ? "Parte do conjunto não pôde ser trocada" : "Conjunto transferido");
    return 0;
  } else {
    Tarefa volta = { -1, -1, 0, 0 };
    b = ESTADO == E_PESSOA ? B_B : botao_da_tarefa(&volta);
  }
  /* direcoes em toques curtos; confirmar e voltar esperam a tela responder */
  int t = conj.parado;
  if (b & (B_A | B_B)) return t >= 6 && t % 16 < 3 ? b : 0;
  return t % 6 < 3 ? b : 0;
}

static int outra_vaga(int v, int d) { /* proxima pessoa presente; ao escolher o destino, pula a origem */
  Pessoa p;
  for (int i = 0; i < 4; i++) {
    v = (v + d + 4) % 4;
    if (pessoa(equipe[v], &p) && !(conj.modo == C_PARA && v == conj.de)) return v;
  }
  return -1;
}

static void conjunto_escolha(uint32_t novo) {
  int d = novo & (B_DIR | B_BAIXO) ? 1 : novo & (B_ESQ | B_CIMA) ? -1 : 0, v;
  if (d && (v = outra_vaga(conj.cursor, d)) >= 0) { conj.cursor = v; som(SOM_CURSOR); }
  if (novo & B_B) {
    som(SOM_CURSOR);
    if (conj.modo == C_PARA) { conj.modo = C_DE; conj.cursor = conj.de; } else conj.modo = C_NADA;
  } else if (conj.modo == C_DE && novo & B_A) {
    Pessoa p;
    if (!pessoa(equipe[conj.cursor], &p)) return;
    if (p.d[0x23] == 0xff && p.d[0x24] == 0xff && p.esper >= 27) { avisa("Sem relíquias nem esper para levar"); som(SOM_ERRO); return; }
    som(SOM_CURSOR);
    conj.de = conj.cursor; conj.modo = C_PARA;
    if ((v = outra_vaga(conj.de, 1)) >= 0) conj.cursor = v; else { conj.modo = C_DE; avisa("Não há outra pessoa na equipe"); }
  } else if (conj.modo == C_PARA && novo & (B_A | B_Y)) {
    conj.para = conj.cursor;
    if (pede_conjunto(novo & B_Y)) { conj.modo = C_ANDANDO; conj.tempo = conj.parado = 0; conj.estado = -1; }
    else { avisa("Esta pessoa não pode usar nada deste conjunto"); som(SOM_ERRO); }
  }
}

int menu_pressa(void) { return fase == ABERTO && conj.modo == C_ANDANDO ? 8 : 1; }

/* ---- espers: so as que dao um certo bonus ---- */

#define FILTROS 7
static const char* const filtro_nome[FILTROS] = { "Todas", "PV", "PM", "Vigor", "Velocidade", "Resistência", "Magia" };
static struct { int tipo, alvo, n, lista[28]; bool confirma; } filtro;

static bool filtro_tem(int tipo) {
  for (int k = 0; k < 28; k++) if (LISTA[k] < 27 && esper_da(LISTA[k], tipo)) return true;
  return false;
}
static void filtro_monta(void) { /* posicoes da lista original que aparecem; alvo e uma delas */
  filtro.n = 0;
  bool dentro = false;
  for (int k = 0; k < 28; k++) if (LISTA[k] < 27 && esper_da(LISTA[k], filtro.tipo)) {
    filtro.lista[filtro.n++] = k;
    if (k == filtro.alvo) dentro = true;
  }
  if (!dentro && filtro.n) filtro.alvo = filtro.lista[0];
}

static uint32_t filtro_quadro(uint32_t b, uint32_t novo) {
  static int t;
  int d = b & B_DIR ? 1 : b & B_ESQ ? -1 : b & B_BAIXO ? 2 : b & B_CIMA ? -2 : 0, i = 0;
  segura = d ? segura + 1 : 0;
  while (i < filtro.n - 1 && filtro.lista[i] != filtro.alvo) i++;
  if (d && (segura == 1 || (segura > 18 && segura % 6 == 0)) && i + d >= 0 && i + d < filtro.n) { filtro.alvo = filtro.lista[i + d]; filtro.confirma = false; gesto_soou = false; }
  if (novo & B_B) { filtro.confirma = false; passo(PA_ATE, B_B, E_TECNICAS); return 0; }
  if (novo & B_A) filtro.confirma = true;
  uint32_t r = rumo(filtro.alvo, 2);
  if (r) return t++ % 6 < 3 ? r : 0;
  t = 0;
  if (filtro.confirma) { filtro.confirma = false; passo(PA_ATE, B_A, E_ESPER); }
  return 0;
}

/* ---- abrir e fechar ---- */

/* em menu_telas.c */
static int tecnicas_de(int vaga);
static int estado_da_tecnica(int k);
static void observa_telas(int e);
static void salvou(void);

static int modulo(void) { return ram[0x1500] == 0x5c ? ram[0x1503] : 0; } /* banco da rotina de video em uso */
static bool no_menu(void) { return modulo() == 0xc3 && ram[0x200] == 0; }

void menu_inicia(Console* j, Console* c) { jogo = j; cenario = c; menu_esquece(); }

void menu_esquece(void) {
  fase = FECHADO; relogio = 0; abre = gaveta = 0; fila_n = fila_t = 0; painel_atual = P_NADA; tem_cenario = false;
  conj.modo = C_NADA; filtro.tipo = 0; filtro.confirma = false;
  aviso_t = quadros_estranhos = 0; tecnica_direta = dos_raros = false; antes = ~0u;
  for (int i = 0; i < 4; i++) equipe[i] = -1;
  ficha = ram;
  sons_segura(false);
}

bool menu_parado(void) { return fase == FECHADO || (fase == ABERTO && ESTADO == E_MENU && painel_atual == P_NADA && !fila_n && !conj.modo); }

void menu_retoma(const uint32_t* fundo) {
  if (!menu_moderno || !no_menu() || ESTADO != E_MENU) return;
  largo_estreito(&img_cenario, fundo);
  cenario_mudou = true;
  tem_cenario = true; cenario_vivo = false;
  fase = ABRINDO; relogio = 0; sel = 0; segue = false;
}

static void fotografa(const Console* s) {
  cenario_mudou = true;
  static uint32_t meio[TELA_L * TELA_A];
  nucleo_imagem(s, meio);
  largo_pega(s, &img_cenario, meio);
}

/* Guarda o instante anterior ao menu numa segunda copia do jogo, que segue sozinha e serve so de paisagem. */
static void copia_cenario(void) {
  int n;
  uint8_t* d = motor_c_descansa(jogo) ? motor_c_guarda(jogo, &n) : NULL;
  cenario_vivo = d && motor_c_abre(cenario, d, n, NULL) == MOTOR_C_ABRIU;
  tem_cenario = cenario_vivo || !d; /* sem o estado (o jogo no meio de algo), a paisagem e uma foto */
  free(d);
  if (tem_cenario) fotografa(jogo);
}

/* Borrada atras do vidro, a paisagem fica igual com 30 imagens por segundo: um quadro sim, outro nao, ela so anda. */
static void roda_cenario(void) {
  static bool vez;
  if (!cenario_vivo || !tela_na_placa()) return; /* sem placa, refazer o fundo levaria quatro quadros: fica a foto */
  vez = !vez;
  nucleo_sem_imagem = vez;
  nucleo_quer_camada = false; /* as camadas que interessam sao as do jogo */
  int luz = nucleo_quadro(cenario, 0);
  nucleo_sem_imagem = false;
  int m = cenario->ram[0x1500] == 0x5c ? cenario->ram[0x1503] : 0;
  /* se a cena mudar sozinha (cronometro, evento), a paisagem congela no ultimo quadro bom */
  if ((m != 0xc0 && m != 0xee) || luz < 15) { cenario_vivo = false; return; }
  if (!vez) fotografa(cenario);
}

const Quadro* menu_cenario(void) { return tem_cenario && fase != FECHADO && (fase != ABRINDO || brilho < 15 || modulo() == 0xc3) ? &img_cenario : NULL; }
bool menu_cenario_mudou(void) { bool m = cenario_mudou; cenario_mudou = false; return m; }
float menu_abertura(void) { return abre * abre * (3 - 2 * abre); }

/* ---- comandos do jogador ---- */

static int objetivo_estado(void) {
  switch (sel) {
    case O_MAGIA: return E_MAGIAS;
    case O_ESPERS: return E_ESPERS;
    case O_EQUIPAR: return E_EQUIP_VAGA;
    case O_RELIQUIAS: return E_RELIQ_VAGA;
  }
  return -1;
}

static void da_tela_ate_lista(void) {
  if (sel == O_MAGIA) { passo(PA_CURSOR, B_BAIXO, 1); passo(PA_ATE, B_A, E_MAGIAS); }
  if (sel == O_ESPERS) { passo(PA_CURSOR, B_BAIXO, 0); passo(PA_ATE, B_A, E_ESPERS); }
  if (sel == O_EQUIPAR) { passo(PA_CURSOR, B_DIR, 0); passo(PA_ATE, B_A, E_EQUIP_VAGA); }
  if (sel == O_RELIQUIAS) { passo(PA_CURSOR, B_DIR, 0); passo(PA_ATE, B_A, E_RELIQ_VAGA); }
}

static int tela_da_pessoa(void) {
  return sel == O_EQUIPAR ? E_EQUIP : sel == O_RELIQUIAS ? E_RELIQ : sel == O_STATUS ? E_STATUS : E_TECNICAS;
}

static uint32_t troca_eixo(uint32_t b) { /* a equipe fica deitada na tela nova e em pe na original */
  uint32_t r = b & ~(uint32_t)(B_CIMA | B_BAIXO | B_ESQ | B_DIR);
  if (b & (B_CIMA | B_ESQ)) r |= B_CIMA;
  else if (b & (B_BAIXO | B_DIR)) r |= B_BAIXO;
  return r;
}

/* Tela do esper com arvore: o cursor original anda por equipar e pelos niveis 2, 3 e 4, e Y, que o mod atende, troca a casa. */
static uint32_t arvore_botoes(uint32_t b, uint32_t novo) {
  int esper = ram[0x99], nivel = CURSOR + 1;
  uint32_t r = b & ~(uint32_t)(B_ESQ | B_DIR | B_Y | B_L | B_R);
  if (CURSOR >= 3) r &= ~(uint32_t)B_BAIXO;
  if (CURSOR == 0) r &= ~(uint32_t)B_CIMA;
  if (CURSOR == 0 || CURSOR > 3 || brilho < 15) return r;
  int d = novo & B_DIR ? 1 : novo & B_ESQ ? 0 : novo & (B_Y | B_A) ? !arvore_escolha(esper, nivel) : -1;
  if (d < 0) return r;
  if (arvore_nivel(esper) < nivel) { snprintf(aviso, sizeof aviso, "Esta casa abre no nível %d", nivel); aviso_t = 150; }
  else if (d != arvore_escolha(esper, nivel)) passo(PA_TOQUE, B_Y, 8);
  return 0;
}

static uint32_t menu_aberto(uint32_t b, uint32_t novo) {
  int e = ESTADO;
  if (fila_n) return fila_quadro();
  if (conj.modo == C_ANDANDO) return conjunto_quadro();
  if (conj.modo) { if (novo & B_X) conj.modo = C_NADA; else { conjunto_escolha(novo); return 0; } }
  if (e != E_MENU) segue = false;
  if (e == E_MENU) {
    if (brilho < 15) return 0;
    int d = b & B_BAIXO ? 1 : b & B_CIMA ? -1 : 0;
    segura = d ? segura + 1 : 0;
    if (d && (segura == 1 || (segura > 18 && segura % 6 == 0))) {
      sel = (sel + d + N_OPCOES) % N_OPCOES;
      som(SOM_CURSOR);
      segue = opcao[sel].original >= 0;
      return 0;
    }
    if (novo & (B_B | B_X)) { passo(PA_ATE, B_B, -1); return 0; }
    if (novo & (B_A | B_DIR)) {
      if (sel == O_CONJUNTO) {
        som(SOM_CURSOR);
        conj.modo = C_DE; conj.cursor = 3;
        conj.cursor = outra_vaga(3, 1);
        if (conj.cursor < 0) conj.modo = C_NADA;
        return 0;
      }
      if (sel == O_FORMACAO) { passo(PA_ATE, B_ESQ, E_ORDEM); return 0; }
      if (novo & B_DIR) return 0;
      passo(PA_CURSOR, B_BAIXO, opcao[sel].original);
      if (sel == O_ITENS) passo(PA_ATE, B_A, E_ITENS);
      else if (sel == O_AJUSTES) passo(PA_ATE, B_A, E_AJUSTES);
      else if (sel == O_SALVAR) passo(PA_ATE, B_A, 0x13);
      else passo(PA_ATE, B_A, E_PESSOA);
    }
    /* o cursor original vem atras; sem fila, para nao atrasar o jogador */
    if (fila_n || !segue) return 0;
    int falta = opcao[sel].original - CURSOR;
    if (!falta) { segue = false; segue_t = 0; return 0; }
    if (abs(falta) > 3) falta = -falta; /* a lista original da a volta */
    return segue_t++ % 6 < 3 ? (falta > 0 ? B_BAIXO : B_CIMA) : 0;
  }
  if (e == E_PESSOA) {
    if (novo & B_A && sel == O_TECNICAS) {
      int tem = tecnicas_de(CURSOR), k = 0;
      if (!tem) { avisa("Esta pessoa não tem técnicas próprias"); som(SOM_ERRO); return 0; }
      while (!(tem >> k & 1)) k++;
      tecnica_direta = tem == 1 << k;
      passo(PA_ATE, B_A, E_TECNICAS);
      if (tecnica_direta) { passo(PA_CURSOR, B_BAIXO, 2 + k); passo(PA_ATE, B_A, estado_da_tecnica(k)); }
      return 0;
    }
    if (novo & B_A) { passo(PA_ATE, B_A, tela_da_pessoa()); da_tela_ate_lista(); return 0; }
    return troca_eixo(b & ~(uint32_t)B_A); /* o A passa so pela fila: segurado depois de uma recusa, abriria a tela */
  }
  if (e == E_ORDEM || e == E_ORDEM2 || e == E_SALVAR_SIM) return troca_eixo(b);
  if (e == E_ITEM_ALVO || e == E_ALVO || e == E_ALVO_TODOS) {
    /* deitado: lados escolhem a pessoa, para cima marca todos */
    uint32_t r = b & ~(uint32_t)(B_CIMA | B_BAIXO | B_ESQ | B_DIR);
    if (b & B_CIMA) r |= B_ESQ; else if (b & B_BAIXO) r |= B_DIR;
    else if (e != E_ALVO_TODOS) { if (b & B_ESQ) r |= B_CIMA; else if (b & B_DIR) r |= B_BAIXO; }
    return r;
  }
  if (e == E_ITEM_OPCAO && dos_raros) {
    if (brilho == 15) { dos_raros = false; passo(PA_CURSOR, B_DIR, 0); passo(PA_ATE, B_A, E_ITENS); }
    return 0;
  }
  if (e == E_FICHA_ITEM) return b & B_B; /* a nossa ficha ja mostra as duas metades */
  /* a reliquia mudou o que a pessoa pode vestir: o jogo ajusta e abre o equipamento; a interface faz o mesmo */
  if (e == E_MUDOU) { avisa("A relíquia mudou o equipamento: confira"); passo(PA_TOQUE, B_A, 12); return 0; }
  if (e == E_EQUIP && sel == O_RELIQUIAS) {
    if (brilho == 15) { sel = O_EQUIPAR; da_tela_ate_lista(); }
    return 0;
  }
  /* telas intermediarias que a interface nova dispensa: so aparecem na volta */
  if ((e == E_EQUIP && sel == O_EQUIPAR) || (e == E_RELIQ && sel == O_RELIQUIAS) || e == E_ITEM_OPCAO ||
      (e == E_TECNICAS && (sel == O_MAGIA || sel == O_ESPERS || tecnica_direta))) {
    if (brilho == 15) passo(PA_ATE, B_B, E_MENU);
    return 0;
  }
  if (e == E_ITENS && (novo & B_Y)) { /* organizar */
    passo(PA_ATE, B_B, E_ITEM_OPCAO); passo(PA_CURSOR, B_DIR, 1); passo(PA_ATE, B_A, E_ITENS);
    avisa("Itens organizados");
    return 0;
  }
  if (e == E_ITENS && (novo & B_SELECT)) {
    passo(PA_ATE, B_B, E_ITEM_OPCAO); passo(PA_CURSOR, B_DIR, 2); passo(PA_ATE, B_A, E_RAROS);
    dos_raros = true;
    return 0;
  }
  if (e == E_EQUIP_VAGA && (novo & (B_Y | B_SELECT))) { /* melhor conjunto / tirar tudo (longe do X, que abre e fecha o menu) */
    passo(PA_ATE, B_B, E_EQUIP); passo(PA_CURSOR, B_DIR, novo & B_Y ? 1 : 3); passo(PA_TOQUE, B_A, 24);
    passo(PA_CURSOR, B_DIR, 0); passo(PA_ATE, B_A, E_EQUIP_VAGA);
    avisa(novo & B_Y ? "Melhor conjunto equipado" : "Equipamento retirado");
    return 0;
  }
  if ((novo & (B_L | B_R)) && (e == E_EQUIP_VAGA || e == E_RELIQ_VAGA || e == E_ESPERS)) { /* outra pessoa, sem sair */
    passo(PA_ATE, B_B, tela_da_pessoa()); passo(PA_TOQUE, novo & (B_L | B_R), 40);
    da_tela_ate_lista();
    return 0;
  }
  if (e == E_ESPER && arvore_tem(ram[0x99])) return arvore_botoes(b, novo);
  if (e == E_ESPERS && brilho == 15) {
    if (novo & B_Y) {
      do filtro.tipo = (filtro.tipo + 1) % FILTROS; while (!filtro_tem(filtro.tipo) && filtro.tipo);
      filtro.alvo = CURSOR; filtro.confirma = false;
      return 0;
    }
    if (filtro.tipo) { filtro_monta(); if (filtro.n) return filtro_quadro(b, novo); }
  }
  return b;
}

uint32_t menu_botoes(uint32_t b) {
  nucleo_sem_imagem = fase == ABERTO && painel_atual != P_ORIGINAL && quadros_estranhos == 0; /* a tela original nem aparece */
  uint32_t novo = b & ~antes;
  antes = b;
  if (novo) gesto_soou = false;
  sons_segura(fase == ABERTO);
  if (fase == FECHADO) {
    int m = modulo();
    if (menu_moderno && (novo & B_X) && (m == 0xc0 || m == 0xee) && brilho == 15) {
      copia_cenario();
      fase = ABRINDO; relogio = 0; sel = 0; segue = false;
    }
    return b;
  }
  if (fase == ABRINDO) return relogio < 8 ? b : 0;
  if (fase == FECHANDO) return 0;
  b = menu_aberto(b, novo);
  if (fila_n || segue || conj.modo == C_ANDANDO || filtro.tipo) sozinho = 12;
  return b;
}

static int painel_do_estado(int e) {
  switch (e) {
    case E_ITENS: case E_ITEM_OPCAO: case E_ITEM_PEGO: case E_ITEM_ALVO: return P_ITENS;
    case E_MAGIAS: case E_ALVO: case E_ALVO_TODOS: return P_MAGIAS;
    case E_ESPERS: return P_ESPERS;
    case E_ESPER: case E_RECUSA: return P_ESPER;   /* o aviso "ja esta com alguem" ja aparece no nosso painel */
    case E_EQUIP_VAGA: case E_EQUIP_LISTA: return P_EQUIP;
    case E_RELIQ_VAGA: case E_RELIQ_LISTA: return P_RELIQ;
    case E_TECNICAS: return sel == O_TECNICAS && !tecnica_direta ? P_GOLPES : -1;
    case E_ESPADA: case E_BLITZ: case E_LORE: case E_RAGE: case E_DANCA: case E_RAROS: return P_GOLPES;
    case E_STATUS: case E_COPIA: return P_STATUS;
    case E_AJUSTES: case E_COMANDOS: case E_COMANDO: case E_COMANDO2: case E_CONTROLES: return P_AJUSTES;
    case E_SALVAR: case E_SALVAR_SIM: return P_SALVAR;
    case E_FICHA_ITEM: return P_FICHA;
    case E_MENU: case E_PESSOA: case E_ORDEM: case E_ORDEM2: return P_NADA;
  }
  return -1;
}

static void observa(void) {
  int e = ESTADO;
  salvou();
  if (brilho < 15) return;
  if (e != E_TECNICAS || (sel == O_TECNICAS && !tecnica_direta)) observa_telas(e);
  switch (e) {
    case E_ITENS: case E_ITEM_PEGO:
      visto.item = CURSOR; visto.item_topo = ROLAGEM; visto.itens_cinza = 0;
      for (int i = 0; i < 10 && visto.item_topo + i < 256; i++)
        visto.itens_cinza |= nome_apagado(nome_item(ram[0x1869 + visto.item_topo + i]), 12) << i;
      break;
    case E_MAGIAS:
      visto.magia = CURSOR; visto.magia_topo = ROLAGEM; visto.magias_cinza = 0;
      memcpy(visto.magias, LISTA, sizeof visto.magias);
      for (int i = 0; i < 16 && visto.magia_topo * 2 + i < 54; i++)
        visto.magias_cinza |= nome_apagado(nome_magia(visto.magias[visto.magia_topo * 2 + i]), 6) << i;
      break;
    case E_ESPERS:
      visto.esper = CURSOR; visto.esper_topo = ROLAGEM;
      memcpy(visto.espers, LISTA, sizeof visto.espers);
      break;
    case E_ESPER: visto.detalhe = ram[0x99]; visto.detalhe_cursor = CURSOR; break;
    case E_EQUIP_VAGA: case E_RELIQ_VAGA: visto.vaga = CURSOR; visto.escolhendo_peca = false; break;
    case E_EQUIP_LISTA: case E_RELIQ_LISTA:
      visto.peca = CURSOR; visto.peca_topo = ROLAGEM; visto.escolhendo_peca = true; visto.pecas_cinza = 0;
      for (int i = 0; i < 9 && visto.peca_topo + i < LISTA[0]; i++)
        visto.pecas_cinza |= nome_apagado(nome_item(ram[0x1869 + LISTA[1 + visto.peca_topo + i]]), 12) << i;
      break;
    case E_MENU: memcpy(copia, ram, sizeof copia); break;
  }
  ficha = sel == O_SALVAR && e != E_MENU ? copia : ram;
}

void menu_depois(int brilho_do_quadro) {
  nucleo_sem_imagem = false;
  brilho = brilho_do_quadro;
  if (fase == ABERTO) solta_som();
  if (aviso_t) aviso_t--;
  if (fase == FECHADO) return;
  relogio++;
  if (relogio % menu_pressa() == 0) roda_cenario(); /* na pressa, a paisagem segue no passo da tela */
  bool claro = brilho == 15;
  if (fase == ABRINDO) {
    if (no_menu()) {
      abre += 1 / 14.0f;
      if (abre > 1) abre = 1;
      if (ESTADO == E_MENU && claro) { abre = 1; fase = ABERTO; antes = ~0u; }
    } else if (relogio > 70 || (relogio > 32 && claro)) menu_esquece(); /* o X serviu para outra coisa */
  } else if (fase == ABERTO) {
    if (!no_menu()) { fase = FECHANDO; relogio = 0; fila_n = fila_t = 0; conj.modo = C_NADA; }
    else {
      observa();
      int e = ESTADO, p = painel_do_estado(e), quer = objetivo_estado();
      if (e == E_MENU || e == E_PESSOA || e == E_ORDEM || e == E_ORDEM2 || e == E_ITEM_ALVO || e == E_ALVO)
        for (int i = 0; i < 4; i++) equipe[i] = VAGA(i) < 16 ? VAGA(i) : -1;
      /* enquanto a original troca de tela, a nova fica como estava; a original so aparece se parar numa que nao conhecemos */
      quadros_estranhos = p < 0 && claro && !(fila_n && quer >= 0) ? quadros_estranhos + 1 : 0;
      if (conj.modo) { p = P_CONJUNTO; quadros_estranhos = 0; }
      if (p < 0) p = quadros_estranhos > 120 ? P_ORIGINAL : painel_atual;
      if (p != painel_atual) { if (p != P_NADA) { gaveta = painel_atual == P_NADA ? 0 : 0.7f; painel_atual = p; } }
      float alvo = p == P_NADA ? 0 : 1;
      gaveta += (alvo - gaveta) * 0.28f;
      if (p == P_NADA && gaveta < 0.02f) { gaveta = 0; painel_atual = P_NADA; }
    }
  } else {
    abre -= 1 / 12.0f;
    gaveta *= 0.7f;
    if (abre < 0) abre = 0;
    if ((modulo() != 0xc3 && claro) || relogio > 200) menu_esquece();
  }
  nucleo_quer_camada = fase == ABERTO && painel_atual == P_ORIGINAL;
}

/* ---- desenho ---- */

static float pisca(void) { return 0.5f + 0.5f * sinf(SDL_GetTicks() * 0.006f); }

static void realce(float x, float y, float l, float a, float op, bool ativo) {
  if (!ativo) { caixa(x, y, l, a, alfa(0x28c9a25eu, op)); return; }
  degrade(x, y, l, a, alfa(0xa0c9a25eu, op * (0.75f + 0.25f * pisca())), alfa(0x18c9a25eu, op), true);
  caixa(x, y, 3, a, alfa(CREME, op));
  if (x > 60) mao(x + 10, y + a / 2, 26, op); /* na barra lateral nao cabe */
}

void icone_do_item(int id, float x, float y, float lado, float op) {
  int c = classe_item(id);
  if (c == 5 || c == 0) icone(opcao[c ? O_RELIQUIAS : O_AJUSTES].icone, x + 2, y + 2, lado - 4, alfa(0xffecc987u, op));
  else peca(c == 1 ? P_ESPADA : c == 6 ? P_POCAO : P_ESCUDO, x, y, lado, op);
}

static void lateral(float op) {
  float l = tela_l * 0.18f, x = (op - 1) * l;
  if (l > 236) l = 236;
  painel(x - 12, -12, l + 12, 744, op);
  float y = 26;
  float passo_y = 44;
  for (int i = 0; i < N_OPCOES; i++, y += passo_y) {
    bool aqui = i == sel;
    if (aqui) realce(x + 10, y, l - 22, passo_y - 5, op, ESTADO == E_MENU && !conj.modo);
    Cor c = aqui ? CREME : SUAVE;
    if (i == O_SALVAR && !(ram[0x201] & 0x80)) c = aqui ? SUAVE : APAGADO;
    icone(opcao[i].icone, x + 22, y + 10, 22, alfa(aqui ? 0xffecc987u : LATAO, op * (c == APAGADO ? 0.45f : 1)));
    escreve(TITULO, 21, x + 56, y + 9, ESQUERDA, alfa(c, op), opcao[i].nome);
  }
  char t[40];
  y = 520;
  degrade(x + 24, y - 8, l - 50, 1, alfa(LATAO, op * 0.8f), alfa(LATAO, 0), true);
  const struct { const char* nome; } linha[3] = { { "Gil" }, { "Tempo" }, { "Passos" } };
  for (int i = 0; i < 3; i++, y += 27) {
    if (i == 0) snprintf(t, sizeof t, "%d", ficha[0x1860] | ficha[0x1861] << 8 | ficha[0x1862] << 16);
    if (i == 1) snprintf(t, sizeof t, "%d:%02d", ficha[0x1863], ficha[0x1864]);
    if (i == 2) snprintf(t, sizeof t, "%d", ficha[0x1866] | ficha[0x1867] << 8 | ficha[0x1868] << 16);
    if (!i) peca(P_MOEDA, x + 22, y, 23, op);
    escreve(CORPO, 18, x + (i ? 24 : 51), y, ESQUERDA, alfa(SUAVE, op), linha[i].nome);
    escreve(FORTE, 20, x + l - 24, y - 1, DIREITA, alfa(CREME, op), t);
  }
}

static const char* nome_estado(int s) {
  if (s & 0x80) return "Fora de combate";
  if (s & 0x40) return "Pedra";
  if (s & 0x20) return "Imp";
  if (s & 0x10) return "Invisível";
  if (s & 0x08) return "Magitek";
  if (s & 0x04) return "Veneno";
  if (s & 0x02) return "Zumbi";
  if (s & 0x01) return "Cego";
  return "";
}

/* que cartao esta marcado: -1 nenhum, 4 todos */
static int marcado(int* segundo) {
  int e = ESTADO;
  *segundo = -1;
  if (conj.modo) { if (conj.modo != C_DE) *segundo = conj.de; return conj.modo == C_ANDANDO ? conj.para : conj.cursor; }
  if (e == E_ORDEM2) { *segundo = ESCOLHIDO; return CURSOR; }
  if (e == E_PESSOA || e == E_ORDEM || e == E_ALVO || e == E_ITEM_ALVO) return CURSOR;
  if (e == E_ALVO_TODOS) return 4;
  return -1;
}

static void doca(float op) {
  float lat = SDL_min(tela_l * 0.18f, 236), x0 = lat + 22, larg = tela_l - x0 - 18, vao = 20, l = (larg - 3 * vao) / 4, a = 112;
  float y = 720 - a - 14 + (1 - op) * 130;
  int segundo, m = marcado(&segundo);
  char t[40];
  for (int i = 0; i < 4; i++) {
    Pessoa p;
    float x = x0 + i * (l + vao);
    if (!pessoa(equipe[i], &p)) { caixa(x, y + a - 2, l, 1, alfa(COBRE, 0.35f * op)); continue; }
    bool aqui = m == i || m == 4, dono = m < 0 && painel_atual != P_NADA && sel != O_ITENS && ESCOLHIDO == i && sel != O_AJUSTES && sel != O_SALVAR;
    float sobe = aqui ? 8 : 0;
    float ret_l = l < 200 ? 60 : 80;
    latao(L_CARTAO, x, y - sobe, l, a, x + ret_l + 24, op);
    if (aqui || dono || segundo == i) {
      degrade(x + 4, y - sobe + 4, l - 8, a - 8, alfa(aqui ? 0x70c9a25eu : 0x38c9a25eu, op * (aqui ? 0.6f + 0.4f * pisca() : 1)), alfa(0x00c9a25eu, op), false);
      caixa(x + 30, y - sobe + 5, l - 60, 2, alfa(segundo == i ? COR_PM : 0xffecc987u, op));
    }
    float px = x + 12 + (p.atras ? 6 : 0);
    float op_r = op * (p.estado & 0xc0 ? 0.45f : 1);
    if (retrato_pintado(p.retrato)) { px = x + 6; rosto_desenha(p.retrato, px, y - sobe + 6, ret_l + 13, a - 12, op_r); } /* enche a janela do cartao */
    else retrato_desenha(p.retrato, px, y - sobe + a / 2 - ret_l / 2, ret_l, op_r);
    float bx = x + ret_l + 35, bl = l - ret_l - 48, by = y - sobe + 10;
    escreve(TITULO, 18, bx, by, ESQUERDA, alfa(CREME, op), p.nome);
    snprintf(t, sizeof t, "Nv %d", p.nivel);
    if (l < 200) { /* em tela 4:3 o nivel vai no canto do retrato */
      bool pintado = retrato_pintado(p.retrato);
      float w = texto_largura(FORTE, 14, t) + 8, rx = px + ret_l + (pintado ? 13 : 0), ry = y - sobe + (pintado ? a - 6 : a / 2 + ret_l / 2);
      caixa(rx - w, ry - 18, w, 18, alfa(0xd0101330u, op));
      escreve(FORTE, 14, rx - 4, ry - 18, DIREITA, alfa(SUAVE, op), t);
    } else escreve(FORTE, 16, bx + bl, by + 2, DIREITA, alfa(SUAVE, op), t);
    for (int k = 0; k < 2; k++) {
      int v = k ? p.pm : p.pv, mx = k ? p.pmmax : p.pvmax;
      float q = mx ? (float)v / mx : 0, ly = by + 24 + k * 25;
      Cor c = k ? COR_PM : q < 0.125f ? COR_RUIM : q < 0.35f ? COR_BAIXO : COR_PV;
      escreve(CORPO, 14, bx, ly + 3, ESQUERDA, alfa(SUAVE, op), k ? "PM" : "PV");
      snprintf(t, sizeof t, "/%d", mx);
      float w = escreve(CORPO, 15, bx + bl, ly + 2, DIREITA, alfa(SUAVE, op), t);
      snprintf(t, sizeof t, "%d", v);
      escreve(FORTE, 19, bx + bl - w - 1, ly - 1, DIREITA, alfa(q < 0.35f && !k ? c : CREME, op), t);
      barra(bx, ly + 19, bl, 3, q, alfa(c, op));
    }
    const char* st = nome_estado(p.estado);
    if (*st) escreve(CORPO, 15, bx, by + 76, ESQUERDA, alfa(COR_RUIM, op), st);
    else if (p.esper < 27) {
      icone(opcao[O_ESPERS].icone, bx - 2, by + 77, 15, alfa(LATAO, op));
      escreve(CORPO, 15, bx + 17, by + 76, ESQUERDA, alfa(0xffe3c68eu, op), nome_esper(p.esper));
    }
    if (p.atras && (l >= 200 || *st || p.esper >= 27)) escreve(CORPO, 13, bx + bl, by + 77, DIREITA, alfa(APAGADO, op), "atrás");
  }
}

typedef struct { float x, y, l, a, op; } Area;

static Area abre_gaveta(const char* titulo, const char* direita) {
  float l = tela_l * 0.40f, g = gaveta;
  if (l < 420) l = 420;
  Area v = { tela_l - 22 - l + (1 - g) * (l * 0.35f), 22, l, 516, g * menu_abertura() };
  latao(L_COMANDO, v.x, v.y, v.l, v.a, -1, v.op);
  escreve(TITULO, 26, v.x + 24, v.y + 16, ESQUERDA, alfa(CREME, v.op), titulo);
  if (direita) escreve(CORPO, 18, v.x + v.l - 24, v.y + 22, DIREITA, alfa(0xffe3c68eu, v.op), direita);
  degrade(v.x + 24, v.y + 52, v.l - 48, 1, alfa(LATAO, v.op), alfa(LATAO, 0.1f * v.op), true);
  return v;
}

static void rolagem(Area v, float y, float a, int topo, int visiveis, int total) {
  if (total <= visiveis) return;
  float x = v.x + v.l - 14;
  caixa(x, y, 2, a, alfa(COBRE, 0.4f * v.op));
  caixa(x - 0.5f, y + a * topo / total, 3, a * visiveis / total, alfa(LATAO, v.op));
}

static void descricao(Area v, float y, const char* s) {
  degrade(v.x + 24, y, v.l - 48, 1, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), true);
  escreve_quebrado(CORPO, 18, v.x + 24, y + 9, v.l - 48, alfa(SUAVE, v.op), s);
}

static void desenha_itens(void) {
  Area v = abre_gaveta("Itens", NULL);
  /* a lista rola 10 por vez; o cursor e absoluto */
  int e = ESTADO, cur = visto.item, topo = visto.item_topo;
  int pego = e == E_ITEM_PEGO || e == E_ITEM_ALVO ? ESCOLHIDO : -1, n = 10, ultimo = 0;
  for (int i = 0; i < 256; i++) if (ram[0x1869 + i] != 0xff) ultimo = i + 1;
  float y = v.y + 62, h = 37;
  char t[16];
  for (int i = 0; i < n && topo + i < 256; i++, y += h) {
    int k = topo + i, id = ram[0x1869 + k];
    if (k == pego) realce(v.x + 14, y, v.l - 34, h - 3, v.op, false);
    if (k == cur) realce(v.x + 14, y, v.l - 34, h - 3, v.op, e != E_ITEM_ALVO);
    if (id == 0xff) continue;
    const char* nome = nome_item(id);
    Cor c = visto.itens_cinza >> i & 1 ? APAGADO : CREME;
    icone_do_item(id, v.x + 28, y + 4, 27, v.op * (c == CREME ? 1 : 0.45f));
    escreve(CORPO, 21, v.x + 62, y + 5, ESQUERDA, alfa(c, v.op), nome);
    snprintf(t, sizeof t, "%d", ram[0x1969 + k]);
    escreve(FORTE, 21, v.x + v.l - 34, y + 5, DIREITA, alfa(c, v.op), t);
  }
  rolagem(v, v.y + 62, 10 * h - 4, topo, n, ultimo > topo + n ? ultimo : topo + n);
  descricao(v, v.y + 62 + 10 * h + 4, desc_item(ram[0x1869 + cur]));
}

static const char* nome_do_escolhido(void) {
  Pessoa p;
  static char n[8];
  if (ESCOLHIDO < 4 && pessoa(equipe[ESCOLHIDO], &p)) snprintf(n, sizeof n, "%s", p.nome);
  return n;
}
static int ator_do_escolhido(void) {
  Pessoa p;
  return ESCOLHIDO < 4 && pessoa(equipe[ESCOLHIDO], &p) ? p.ator : 99;
}

#include "menu_telas.c"

static void desenha_magias(void) {
  int topo = visto.magia_topo, cur = visto.magia;
  const uint8_t* lista = visto.magias;
  Area v = abre_gaveta("Magia", nome_do_escolhido());
  int ator = ator_do_escolhido();
  float y = v.y + 62, h = 41, m = (v.l - 40) / 2;
  char t[16];
  for (int i = 0; i < 16; i++) {
    int k = topo * 2 + i;
    float x = v.x + 16 + (i & 1) * m, ly = y + i / 2 * h;
    if (k >= 54) break;
    if (k == cur) realce(x, ly, m - 6, h - 4, v.op, ESTADO == E_MAGIAS);
    int id = lista[k], sabe = id < 54 ? aprendizado(ator, id) : 0;
    if (id >= 54) continue;
    const char* nome = nome_magia(id);
    bool cinza = visto.magias_cinza >> i & 1;
    escreve(CORPO, 21, x + 14, ly + 7, ESQUERDA, alfa(sabe < 100 && ator < 12 ? APAGADO : cinza ? SUAVE : CREME, v.op), nome);
    if (sabe < 100 && ator < 12) {
      snprintf(t, sizeof t, "%d%%", sabe);
      anel(x + m - 28, ly + h / 2 - 2, 9, sabe / 100.0f, alfa(LATAO, v.op));
      escreve(CORPO, 16, x + m - 44, ly + 10, DIREITA, alfa(SUAVE, v.op), t);
    } else {
      snprintf(t, sizeof t, "%d", custo_magia(id));
      escreve(FORTE, 18, x + m - 20, ly + 9, DIREITA, alfa(COR_PM, v.op * (cinza ? 0.6f : 1)), t);
    }
  }
  rolagem(v, y, 8 * h - 4, topo, 8, 27);
  if (lista[0] == 0xff && lista[1] == 0xff && !topo) escreve(CORPO, 19, v.x + 30, y + 7, ESQUERDA, alfa(APAGADO, v.op), "Nada aprendido ainda");
  descricao(v, y + 8 * h + 6, desc_magia(cur < 54 ? lista[cur] : 99));
}

/* uma linha por magia que a esper ensina, com o anel de quanto a pessoa ja aprendeu */
static void ensina(Area v, float y, int esper, int ator, int linha) {
  char t[24];
  int magia, vel;
  for (int k = 0; k < 5; k++, y += 33) {
    if (!esper_ensina(esper, k, &magia, &vel)) break;
    if (linha == k + 1) realce(v.x + 14, y - 5, v.l - 34, 31, v.op, true);
    int sabe = aprendizado(ator, magia);
    anel(v.x + 38, y + 10, 9, sabe / 100.0f, alfa(sabe >= 100 ? COR_PV : LATAO, v.op));
    escreve(CORPO, 20, v.x + 58, y - 1, ESQUERDA, alfa(CREME, v.op), nome_magia(magia));
    snprintf(t, sizeof t, "x%d", vel);
    escreve(CORPO, 17, v.x + v.l - 110, y + 1, DIREITA, alfa(SUAVE, v.op), t);
    if (sabe >= 100) snprintf(t, sizeof t, "Aprendida"); else snprintf(t, sizeof t, "%d%%", sabe);
    escreve(sabe >= 100 ? CORPO : FORTE, 18, v.x + v.l - 30, y, DIREITA, alfa(sabe >= 100 ? COR_PV : CREME, v.op), t);
  }
}

/* vale tambem para quem esta fora da equipe: o jogo recusa a troca do mesmo jeito */
static const char* com_quem(int esper) {
  Pessoa p;
  static char n[8];
  for (int i = 0; i < 16; i++) if (pessoa(i, &p) && p.esper == esper) { snprintf(n, sizeof n, "%s", p.nome); return n; }
  return "";
}

/* quanto a pessoa ja aprendeu do que a esper ensina, 0 a 1 */
static float aprendido(int esper, int ator) {
  int magia, vel, n = 0, soma = 0;
  for (int k = 0; k < 5 && esper_ensina(esper, k, &magia, &vel); k++, n++) soma += aprendizado(ator, magia);
  return n ? soma / (100.0f * n) : 0;
}

static void desenha_espers(void) {
  const uint8_t* lista = visto.espers;
  int cur = visto.esper, topo = visto.esper_topo, total = 28, ator = ator_do_escolhido();
  if (filtro.tipo) { cur = filtro.alvo; total = filtro.n; topo = 0; }
  Area v = abre_gaveta("Espers", nome_do_escolhido());
  float y = v.y + 60, h = 34, m = (v.l - 40) / 2, x = v.x + 22;
  for (int f = 0; f < FILTROS; f++) {
    float w = texto_largura(CORPO, 16, filtro_nome[f]);
    if (f == filtro.tipo) { caixa(x - 6, y, w + 12, 24, alfa(0x60c9a25eu, v.op)); caixa(x - 6, y + 23, w + 12, 2, alfa(LATAO, v.op)); }
    escreve(CORPO, 16, x, y + 2, ESQUERDA, alfa(f == filtro.tipo ? CREME : SUAVE, v.op * (!f || ESTADO != E_ESPERS || filtro_tem(f) ? 1 : 0.4f)), filtro_nome[f]);
    x += w + 17;
  }
  y += 34;
  for (int i = 0; i < 16; i++) {
    int k = topo * 2 + i;
    if (k >= total) break;
    if (filtro.tipo) k = filtro.lista[k];
    x = v.x + 16 + (i & 1) * m;
    float ly = y + i / 2 * h;
    if (k == cur) realce(x, ly, m - 6, h - 3, v.op, true);
    if (lista[k] >= 27) continue;
    const char* dono = com_quem(lista[k]);
    escreve(CORPO, 20, x + 14, ly + 4, ESQUERDA, alfa(*dono ? SUAVE : CREME, v.op), nome_esper(lista[k]));
    float q = aprendido(lista[k], ator);
    if (ator < 12) anel(x + m - 22, ly + h / 2 - 1, 7, q, alfa(q >= 1 ? COR_PV : LATAO, v.op));
    const char* mais = strchr(bonus_esper(lista[k]), '+');
    char nv[16];
    if (arvore_tem(lista[k]) && !*dono) {
      snprintf(nv, sizeof nv, arvore_nivel(lista[k]) == ARVORE_MESTRE ? "Mestre" : "Nv %d", arvore_nivel(lista[k]));
      escreve(CORPO, 15, x + m - 38, ly + 7, DIREITA, alfa(SUAVE, v.op), nv);
    } else if (filtro.tipo && mais) escreve(FORTE, 17, x + m - 38, ly + 6, DIREITA, alfa(0xffe3c68eu, v.op), mais);
    else escreve(CORPO, 15, x + m - 38, ly + 7, DIREITA, alfa(0xffe3c68eu, v.op), dono);
  }
  if (!filtro.tipo) rolagem(v, y, 8 * h - 4, topo, 8, 14);
  int id = cur < 28 ? lista[cur] : 99;
  if (id >= 27) return;
  y += 8 * h + 4;
  degrade(v.x + 24, y, v.l - 48, 1, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), true);
  /* o que ela ensina, em linha: um anel por magia */
  int magia, vel;
  x = v.x + 24;
  for (int k = 0; k < 5 && esper_ensina(id, k, &magia, &vel); k++) {
    int sabe = aprendizado(ator, magia);
    float cx = x + (k % 3) * ((v.l - 48) / 3), cy = y + 12 + k / 3 * 30;
    anel(cx + 9, cy + 10, 8, sabe / 100.0f, alfa(sabe >= 100 ? COR_PV : LATAO, v.op));
    escreve(CORPO, 18, cx + 25, cy, ESQUERDA, alfa(CREME, v.op), nome_magia(magia));
  }
  const char* b = bonus_esper(id);
  char t[60];
  snprintf(t, sizeof t, "Ao subir de nível: %s", b);
  if (arvore_tem(id)) {
    int n = arvore_nivel(id);
    if (n == ARVORE_MESTRE) snprintf(t, sizeof t, "Mestre");
    else snprintf(t, sizeof t, "Nível %d: %d de %d pontos", n, arvore_pontos(id), arvore_degrau(n + 1));
    b = t;
  }
  if (*b) escreve(CORPO, 18, v.x + 24, y + 74, ESQUERDA, alfa(0xffe3c68eu, v.op), t);
}

static void casa_da_arvore(Area v, float x, float y, float l, int esper, int casa, bool aberta, bool valendo, bool cursor) {
  float a = 33;
  if (valendo) degrade(x, y, l, a, alfa(0x70c9a25eu, v.op), alfa(0x20c9a25eu, v.op), false);
  else caixa(x, y, l, a, alfa(0x30101330u, v.op));
  Cor c = alfa(valendo ? 0xffecc987u : COBRE, v.op * (cursor ? 0.6f + 0.4f * pisca() : aberta ? 0.8f : 0.4f));
  float g = cursor ? 2 : 1;
  caixa(x, y, l, g, c); caixa(x, y + a - g, l, g, c); caixa(x, y, g, a, c); caixa(x + l - g, y, g, a, c);
  const char* s = arvore_casa(esper, casa);
  float corpo = 17;
  while (corpo > 12 && texto_largura(CORPO, corpo, s) > l - 14) corpo -= 0.5f;
  escreve(CORPO, corpo, x + l / 2, y + (a - corpo * 1.25f) / 2, CENTRO, alfa(valendo ? CREME : aberta ? SUAVE : APAGADO, v.op), s);
}

/* a arvore cresce para baixo: um nivel por linha, com duas casas nos niveis 2 a 4 */
static float desenha_arvore(Area v, float y, int esper, int cur) {
  int nivel = arvore_nivel(esper), pontos = arvore_pontos(esper);
  char t[60];
  bool mestre = nivel == ARVORE_MESTRE;
  int de = arvore_degrau(nivel), ate = mestre ? de : arvore_degrau(nivel + 1);
  if (mestre) snprintf(t, sizeof t, "Mestre"); else snprintf(t, sizeof t, "Nível %d", nivel);
  escreve(TITULO, 18, v.x + 24, y, ESQUERDA, alfa(LATAO, v.op), t);
  if (!mestre) { snprintf(t, sizeof t, "%d de %d pontos", pontos, ate); escreve(CORPO, 16, v.x + v.l - 26, y + 2, DIREITA, alfa(SUAVE, v.op), t); }
  barra(v.x + 24, y + 26, v.l - 50, 4, mestre ? 1 : (float)(pontos - de) / (ate - de), alfa(LATAO, v.op));
  y += 40;
  float x0 = v.x + 66, larg = v.l - 92, meio = x0 + larg / 2, col = (larg - 12) / 2, h = 42;
  for (int n = 1; n <= ARVORE_MESTRE; n++, y += h) {
    bool aberta = nivel >= n, aqui = ESTADO == E_ESPER && cur == n - 1 && n > 1 && n < ARVORE_MESTRE;
    if (n < ARVORE_MESTRE) caixa(meio - 1, y + 33, 2, h - 33, alfa(LATAO, v.op * (nivel > n ? 1 : 0.35f)));
    snprintf(t, sizeof t, "%d", n);
    if (n == ARVORE_MESTRE) escreve(CORPO, 14, v.x + 42, y + 8, CENTRO, alfa(aberta ? 0xffecc987u : APAGADO, v.op), "Mestre");
    else escreve(FORTE, 20, v.x + 42, y + 4, CENTRO, alfa(aberta ? 0xffecc987u : APAGADO, v.op), t);
    if (n == 1 || n == ARVORE_MESTRE) { casa_da_arvore(v, x0 + larg * 0.12f, y, larg * 0.76f, esper, n == 1 ? 0 : 7, aberta, aberta, false); continue; }
    int escolha = arvore_escolha(esper, n);
    for (int k = 0; k < 2; k++) casa_da_arvore(v, x0 + k * (col + 12), y, col, esper, 2 * n - 3 + k, aberta, aberta && escolha == k, aqui && (aberta ? escolha == k : true));
  }
  return y;
}

static void desenha_esper(void) {
  int id = visto.detalhe, cur = visto.detalhe_cursor;
  Area v = abre_gaveta(nome_esper(id), nome_do_escolhido());
  const char* dono = com_quem(id);
  char t[60];
  float y = v.y + 66;
  if (cur == 0) realce(v.x + 14, y - 4, v.l - 34, 34, v.op, true);
  if (!*dono) snprintf(t, sizeof t, "Equipar em %s", nome_do_escolhido());
  else if (!strcmp(dono, nome_do_escolhido())) snprintf(t, sizeof t, "Equipada em %s", dono);
  else snprintf(t, sizeof t, "Em uso por %s", dono);
  escreve(CORPO, 21, v.x + 30, y, ESQUERDA, alfa(*dono ? SUAVE : CREME, v.op), t);
  if (arvore_tem(id)) {
    y = desenha_arvore(v, y + 44, id, cur) + 2;
    int magia, vel, ator = ator_do_escolhido();
    for (int k = 0; k < 5 && esper_ensina(id, k, &magia, &vel); k++) {
      int sabe = aprendizado(ator, magia);
      float cx = v.x + 24 + (k % 3) * ((v.l - 48) / 3), cy = y + k / 3 * 29;
      anel(cx + 9, cy + 10, 8, sabe / 100.0f, alfa(sabe >= 100 ? COR_PV : LATAO, v.op));
      escreve(CORPO, 17, cx + 25, cy, ESQUERDA, alfa(CREME, v.op), nome_magia(magia));
    }
    escreve_quebrado(CORPO, 15, v.x + 24, v.y + v.a - 48, v.l - 48, alfa(APAGADO, v.op), "O nível é do esper e vale para quem o equipar. As magias, cada pessoa aprende as suas.");
    return;
  }
  y += 50;
  escreve(TITULO, 17, v.x + 24, y, ESQUERDA, alfa(LATAO, v.op), "Ensina");
  ensina(v, y + 34, id, ator_do_escolhido(), cur);
  const char* b = bonus_esper(id);
  if (*b) {
    escreve(TITULO, 17, v.x + 24, y + 214, ESQUERDA, alfa(LATAO, v.op), "Ao subir de nível");
    escreve(CORPO, 20, v.x + 24, y + 240, ESQUERDA, alfa(CREME, v.op), b);
  }
  descricao(v, v.y + 62 + 374, desc_esper(id));
}

static void desenha_equipamento(bool reliq) {
  static const char* vaga_nome[6] = { "Direita", "Esquerda", "Cabeça", "Corpo", "Relíquia 1", "Relíquia 2" };
  static const char* atributo[9] = { "Vigor", "Velocidade", "Resistência", "Poder mágico", "Ataque", "Defesa", "Evasão %", "Defesa mágica", "Evasão mágica %" };
  int vagas = reliq ? 2 : 4, cur_vaga = visto.vaga, cur_lista = visto.peca, topo = visto.peca_topo;
  bool na_lista = visto.escolhendo_peca;
  Pessoa p;
  Area v = abre_gaveta(reliq ? "Relíquias" : "Equipar", nome_do_escolhido());
  if (ESCOLHIDO > 3 || !pessoa(equipe[ESCOLHIDO], &p)) return;
  float y = v.y + 60, h = 34;
  const uint8_t* peca = p.d + (reliq ? 0x23 : 0x1f);
  for (int i = 0; i < vagas; i++, y += h) {
    if (i == cur_vaga) realce(v.x + 14, y, v.l - 34, h - 3, v.op, !na_lista);
    escreve(CORPO, 17, v.x + 30, y + 6, ESQUERDA, alfa(i == cur_vaga ? CREME : LATAO, v.op), vaga_nome[i + (reliq ? 4 : 0)]);
    const char* n = nome_item(peca[i]);
    escreve(CORPO, 21, v.x + 130, y + 4, ESQUERDA, alfa(*n ? CREME : APAGADO, v.op), *n ? n : "vazio");
  }
  y += 5;
  float base = v.y + 62 + 374;
  degrade(v.x + 24, y, v.l - 48, 1, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), true);
  y += 8;
  float meio = v.x + v.l * 0.5f;
  /* comparacao: os numeros sao os que o proprio menu original calculou */
  float ya = y, ha = (base - y - 4) / 9;
  if (ha > 27) ha = 27;
  for (int i = 0; i < 9; i++, ya += ha) {
    int l = 17 + 2 * i; /* linha do texto na tela original */
    const char *de = tela_texto(TELA_FIXA, 23, l, 3), *para = tela_texto(TELA_FIXA, 27, l, 3);
    int a = atoi(de), b = atoi(para);
    escreve(CORPO, 16, meio + 10, ya, ESQUERDA, alfa(SUAVE, v.op), atributo[i]);
    if (na_lista && *para) {
      Cor c = b > a ? COR_PV : b < a ? COR_RUIM : CREME;
      escreve(FORTE, 17, v.x + v.l - 26, ya - 1, DIREITA, alfa(c, v.op), para);
      if (a != b) escreve(CORPO, 15, v.x + v.l - 60, ya + 1, DIREITA, alfa(APAGADO, v.op), de);
    } else escreve(FORTE, 17, v.x + v.l - 26, ya - 1, DIREITA, alfa(CREME, v.op), de);
  }
  if (!na_lista) {
    descricao(v, base, desc_item(peca[cur_vaga < vagas ? cur_vaga : 0]));
    if (peca[cur_vaga < vagas ? cur_vaga : 0] == 0xff) escreve(CORPO, 17, v.x + 30, y + 4, ESQUERDA, alfa(APAGADO, v.op), "Nada nesta vaga");
    return;
  }
  int total = LISTA[0], vis = 9;
  float hl = (base - y - 2) / vis;
  for (int i = 0; i < vis && topo + i < total; i++) {
    int id = ram[0x1869 + LISTA[1 + topo + i]];
    float ly = y + i * hl;
    if (topo + i == cur_lista) realce(v.x + 14, ly, v.l * 0.5f - 22, hl - 2, v.op, true);
    escreve(CORPO, 18, v.x + 28, ly + hl / 2 - 11, ESQUERDA, alfa(visto.pecas_cinza >> i & 1 ? APAGADO : CREME, v.op), nome_item(id));
  }
  if (!total) escreve(CORPO, 17, v.x + 30, y + 4, ESQUERDA, alfa(APAGADO, v.op), "Nada para esta vaga");
  descricao(v, base, cur_lista < total ? desc_item(ram[0x1869 + LISTA[1 + cur_lista]]) : "");
}

/* o conjunto de uma pessoa; destino: quem vai receber, para apagar o que ela nao pode usar */
static float desenha_conjunto_de(Area v, float y, const Pessoa* p, const Pessoa* destino) {
  retrato_desenha(p->retrato, v.x + 24, y, 62, v.op);
  escreve(TITULO, 20, v.x + 102, y - 4, ESQUERDA, alfa(CREME, v.op), p->nome);
  float ly = y + 24;
  for (int k = 0; k < 3; k++, ly += 27) {
    int id = k < 2 ? p->d[0x23 + k] : p->esper;
    bool tem = k < 2 ? id != 0xff : id < 27, vai = !destino || (k < 2 ? pode_usar(destino->ator, id) : passa_esper(p, destino));
    escreve(CORPO, 16, v.x + 102, ly + 2, ESQUERDA, alfa(LATAO, v.op), k < 2 ? "Relíquia" : "Esper");
    escreve(CORPO, 20, v.x + 178, ly - 1, ESQUERDA, alfa(tem && vai ? CREME : APAGADO, v.op), !tem ? "nada" : k < 2 ? nome_item(id) : nome_esper(id));
    if (tem && !vai) escreve(CORPO, 15, v.x + v.l - 26, ly + 3, DIREITA, alfa(COR_BAIXO, v.op), "não pode usar");
  }
  return ly;
}

static void desenha_conjunto(void) {
  Area v = abre_gaveta("Transferir", "Relíquias e esper");
  if (!conj.modo) return;
  Pessoa a, b;
  int de = conj.modo == C_DE ? conj.cursor : conj.de, para = conj.modo == C_PARA ? conj.cursor : conj.para;
  if (de < 0 || !pessoa(equipe[de], &a)) return;
  bool dois = conj.modo != C_DE && pessoa(equipe[para], &b);
  float y = desenha_conjunto_de(v, v.y + 74, &a, dois ? &b : NULL) + 16;
  if (!dois) { descricao(v, y, "Leva as duas relíquias e a esper desta pessoa para outra da equipe."); return; }
  float meio = v.x + v.l / 2;
  degrade(v.x + 24, y + 10, v.l / 2 - 50, 1, alfa(LATAO, 0), alfa(LATAO, v.op), true);
  degrade(meio + 26, y + 10, v.l / 2 - 50, 1, alfa(LATAO, v.op), alfa(LATAO, 0), true);
  icone("M12 3 L12 20 M5 13 L12 20 L19 13", meio - 13, y - 3, 26, alfa(0xffecc987u, v.op * (conj.modo == C_ANDANDO ? 0.5f + 0.5f * pisca() : 1)));
  y = desenha_conjunto_de(v, y + 44, &b, NULL) + 16;
  if (conj.modo == C_ANDANDO) { barra(v.x + 24, y + 12, v.l - 48, 4, conj.n ? (float)conj.i / conj.n : 0, alfa(LATAO, v.op)); return; }
  descricao(v, y, "Ao transferir, o que for substituído vai para a bolsa. Ao trocar, os dois ficam com o conjunto um do outro.");
}

/* Rede de seguranca, para uma tela que a interface nao conheca (a de um mod, por exemplo): tiramos o fundo azul das janelas e o vidro aparece no lugar. */
static void desenha_original(const uint32_t* original) {
  static uint32_t px[TELA_L * TELA_A];
  float a = 516, l = a * 4 / 3, x = tela_l - 22 - l, op = gaveta * menu_abertura();
  if (l > tela_l * 0.6f) { l = tela_l * 0.6f; a = l * 3 / 4; x = tela_l - 22 - l; }
  for (int i = 0; i < TELA_L * TELA_A; i++) {
    uint32_t c = original[i];
    int camada = nucleo_camada[i / TELA_L][i % TELA_L], r = c >> 16 & 255, azul = c & 255;
    /* camada 1 = janelas: o miolo azul some, a borda cinza fica em latao */
    if (camada == 5) c = 0;
    else if (camada == 1) c = r > 48 && r * 10 > azul * 7 ? 0xb0c9a25eu : 0;
    px[i] = c;
  }
  latao(L_COMANDO, x, 22, l, a, -1, op);
  imagem_original(px, x + 6, 28, l - 12, a - 12, op);
}

/* ajuda dos botoes, uma linha acima da doca */
static void ajuda(float op) {
  const char* s = "";
  switch (ESTADO) {
    case E_PESSOA: s = "Escolha a pessoa"; break;
    case E_ORDEM: s = "Escolha quem vai mudar de lugar"; break;
    case E_ORDEM2: s = "Outra pessoa troca de lugar; a mesma muda entre frente e trás"; break;
    case E_ITEM_ALVO: s = "Em quem usar?"; break;
    case E_ALVO: s = "Em quem usar?   Para cima: todos"; break;
    case E_ALVO_TODOS: s = "Em todos   Para baixo: um só"; break;
    case E_ITENS: s = "A  Usar ou mover     Y  Organizar     Select  Raros     L R  Página"; break;
    case E_ITEM_PEGO: s = "A  no mesmo item: usar     A  em outro: trocar de lugar"; break;
    case E_MAGIAS: s = "A  Lançar     L R  Página"; break;
    case E_ESPERS: s = "A  Ver     Y  Filtrar por bônus     L R  Outra pessoa"; break;
    case E_ESPER: s = !arvore_tem(ram[0x99]) ? "A  no nome: equipar     B  Voltar" : CURSOR ? "Lados  Escolher a casa     B  Voltar" : "A  Equipar     Para baixo  Árvore     B  Voltar"; break;
    case E_EQUIP_VAGA: s = "A  Trocar     Y  Melhor conjunto     Select  Tirar tudo     L R  Outra pessoa"; break;
    case E_TECNICAS: s = sel == O_TECNICAS && !tecnica_direta ? "A  Ver     L R  Outra pessoa" : ""; break;
    case E_LORE: case E_RAGE: s = "L R  Página     B  Voltar"; break;
    case E_ESPADA: case E_BLITZ: case E_DANCA: case E_RAROS: case E_FICHA_ITEM: s = "B  Voltar"; break;
    case E_STATUS: s = ator_do_escolhido() == 12 ? "A  Trocar comando     L R  Outra pessoa" : "L R  Outra pessoa     B  Voltar"; break;
    case E_COPIA: s = "A  Usar este comando     B  Voltar"; break;
    case E_AJUSTES:
      s = aj.linha == 3 && ram[0x1d4d] & 0x80 ? "A  Arrumar os comandos     B  Voltar" : aj.linha == 8 && ram[0x1d54] & 0x80 ? "A  Quem usa cada controle     B  Voltar" :
        aj.linha > 10 ? "Lados  Mudar     A  Cores de fábrica     B  Voltar" : "Lados  Mudar     B  Voltar";
      break;
    case E_COMANDOS: s = "A  Escolher     B  Voltar"; break;
    case E_COMANDO: s = "Direções  Escolher o comando     A  Pegar     B  Voltar"; break;
    case E_COMANDO2: s = "Direções  Escolher o lugar     A  Trocar     B  Desistir"; break;
    case E_CONTROLES: s = "Lados  Mudar     B  Voltar"; break;
    case E_SALVAR: s = "A  Salvar aqui     B  Voltar"; break;
    case E_SALVAR_SIM: s = "A  Confirmar     B  Voltar"; break;
    case E_RELIQ_VAGA: s = "A  Trocar     L R  Outra pessoa"; break;
  }
  if (conj.modo == C_DE) s = "De quem sai o conjunto?";
  if (conj.modo == C_PARA) s = "A  Transferir     Y  Trocar os dois conjuntos     B  Voltar";
  if (conj.modo == C_ANDANDO) s = "Transferindo...";
  float lat = SDL_min(tela_l * 0.18f, 236);
  if (aviso_t) s = aviso;
  if (*s) {
    float l = texto_largura(CORPO, 17, s) + 28;
    float x = lat + 16, y = 720 - 112 - 14 - 42;
    caixa(x, y, l, 26, alfa(0xc0101230u, op));
    caixa(x, y, 2, 26, alfa(LATAO, op));
    escreve(CORPO, 17, x + 14, y + 3, ESQUERDA, alfa(aviso_t ? 0xffecc987u : CREME, op), s);
  }
}

void menu_desenha(const uint32_t* original) {
  if (fase == FECHADO || (fase == ABRINDO && abre <= 0)) return;
  float op = menu_abertura();
  switch (painel_atual) {
    case P_ITENS: desenha_itens(); break;
    case P_MAGIAS: desenha_magias(); break;
    case P_ESPERS: desenha_espers(); break;
    case P_ESPER: desenha_esper(); break;
    case P_EQUIP: desenha_equipamento(false); break;
    case P_RELIQ: desenha_equipamento(true); break;
    case P_CONJUNTO: desenha_conjunto(); break;
    case P_GOLPES: desenha_golpes(); break;
    case P_STATUS: desenha_status(); break;
    case P_AJUSTES: desenha_ajustes(); break;
    case P_SALVAR: desenha_salvar(); break;
    case P_FICHA: desenha_ficha_item(); break;
    case P_ORIGINAL: desenha_original(original); break;
  }
  lateral(op);
  doca(op);
  if (fase == ABERTO) ajuda(op);
}
