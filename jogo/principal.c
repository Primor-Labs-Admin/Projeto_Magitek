/* The Magitek Project: Final Fantasy VI com menu inicial, mods e a interface Esper Glass.
 * Roda o jogo em C (native/) com a ROM do proprio jogador (Final Fantasy III, SNES USA 1.0). Nada do jogo vem neste programa. */
#include <SDL.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arvore.h"
#include "chamado.h"
#include "batalha.h"
#include "conversa.h"
#include "loja.h"
#include "dados.h"
#include "filtro.h"
#include "gravador.h"
#include "inicio.h"
#include "menu.h"
#include "mods.h"
#include "motor_c.h"
#include "nucleo.h"
#include "pausa.h"
#include "ritmo.h"
#include "sistema.h"
#include "sons.h"
#include "linha.h"
#include "luta3d.h"
#include "sala3d.h"
#include "tela.h"
#ifdef _WIN32
#include "windows/escolhe.h"
#endif

#define ROM_TAM 3145728
#define ROM_CRC 0xA27F1C7Au

static char dir_dados[900], arq_save[1000], dir_grav[1000], dir_mods[1000], arq_mods[1000], arq_ajustes[1000], dir_sons[1000];
static Console *jogo, *cenario;
static uint8_t *rom_limpa, *rom_dados; /* a do jogador e a copia com os mods */
static uint8_t save_visto[8192];
static char recado[160];
static int recado_t;
static bool gravar = true, gravando; /* a escolha, e o que vale para a partida aberta */
static bool idioma_visto; /* a traducao ja foi ligada sozinha uma vez */
static bool cheia = true, pintura = true, musica = true, start_pausa = true, larga = true, orquestra = true;

static void prepara_sons(void) { /* a do jogador e a que vem ao lado do programa ou, sem ela, a do projeto */
  char *aqui = SDL_GetBasePath(), a[1000], junto[1010];
  struct stat e;
  snprintf(a, sizeof a, "%ssons", aqui ? aqui : "./");
  snprintf(junto, sizeof junto, "%s.mgk", a); /* a pasta solta ou o pacote */
  if (stat(a, &e) && stat(junto, &e)) snprintf(a, sizeof a, "%s../sons", aqui ? aqui : "./");
  SDL_free(aqui);
  sons_prepara(dir_sons, a);
  char* fim = strrchr(a, 's'); /* a pasta vizinha de "sons" */
  if (fim) { snprintf(fim - 3, sizeof a - (size_t)(fim - 3 - a), "luta3d"); luta3d_prepara(a);
             snprintf(fim - 3, sizeof a - (size_t)(fim - 3 - a), "mapas3d"); sala3d_prepara(a); }
}

static void diz(const char* s) { snprintf(recado, sizeof recado, "%s", s); recado_t = 180; }
static bool ve_sons;
static void mostra_sons(void) { /* F6: que numero tem o som que toca; e le de novo a pasta, para experimentar um arquivo sem fechar o jogo */
  ve_sons = !ve_sons;
  if (ve_sons) { prepara_sons(); sons_situa(); }
  char s[120];
  int n = sons_quantos();
  if (ve_sons && n) { snprintf(s, sizeof s, n == 1 ? "1 som seu na pasta" : "%d sons seus na pasta", n); diz(s); } else diz(ve_sons ? sons_agora() : "Números dos sons escondidos");
}

/* F7: quem desenha e quanto custa. Serve para dizer onde esta um engasgo num computador que nao temos. */
static struct { bool mostra; double jogo, desenho, pior; int quadros, atrasos; Uint64 desde; char texto[2][200]; } custo;
static double milis(Uint64 t) { return (double)t * 1000 / (double)SDL_GetPerformanceFrequency(); }
static void soma_custo(Uint64 jogo_, Uint64 desenho, int n, int secou) {
  double a = milis(jogo_), b = milis(desenho);
  custo.jogo += a; custo.desenho += b;
  if (a + b > custo.pior) custo.pior = a + b;
  custo.quadros += n;
  if (n > 1) custo.atrasos++;
  static int imagens;
  imagens++;
  Uint64 agora = SDL_GetPerformanceCounter();
  double passou = milis(agora - custo.desde);
  if (passou < 1000) return;
  bool placa;
  snprintf(custo.texto[0], sizeof custo.texto[0], "%s", tela_placa(&placa));
  snprintf(custo.texto[1], sizeof custo.texto[1], "%.0f quadros por segundo · jogo %.1f ms · desenho %.1f ms · pior %.1f ms · imagens atrasadas %d · faltas de som %d",
    custo.quadros * 1000 / passou, custo.jogo / imagens, custo.desenho / imagens, custo.pior, custo.atrasos, secou);
  custo.jogo = custo.desenho = custo.pior = 0; custo.quadros = custo.atrasos = imagens = 0; custo.desde = agora;
}

static uint8_t* le_arquivo(const char* c, long* n) {
  FILE* f = fopen(c, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); *n = ftell(f); rewind(f);
  uint8_t* d = *n > 0 && *n < 16 << 20 ? malloc((size_t)*n) : NULL;
  if (d && fread(d, 1, (size_t)*n, f) != (size_t)*n) { free(d); d = NULL; }
  fclose(f);
  return d;
}

/* escreve ao lado e troca: uma queda no meio nao estraga o save anterior */
static bool grava_arquivo(const char* c, const uint8_t* d, int n) {
  char t[1100];
  snprintf(t, sizeof t, "%s.novo", c);
  FILE* f = fopen(t, "wb");
  if (!f) return false;
  bool ok = fwrite(d, 1, (size_t)n, f) == (size_t)n;
  ok = !fclose(f) && ok;
  return ok && !troca_arquivo(t, c);
}

/* ---- ROM ---- */

static uint8_t* tenta_rom(const char* c) {
  struct stat s;
  if (stat(c, &s) || !S_ISREG(s.st_mode) || (s.st_size != ROM_TAM && s.st_size != ROM_TAM + 512)) return NULL;
  long n;
  uint8_t* d = le_arquivo(c, &n);
  if (!d) return NULL;
  if (n == ROM_TAM + 512) memmove(d, d + 512, ROM_TAM);
  if (crc32_de(d, ROM_TAM) == ROM_CRC) return d;
  free(d);
  return NULL;
}

static uint8_t* procura_rom(const char* pasta, int fundo, char* achou, size_t tam) {
  DIR* p = opendir(pasta);
  if (!p) return NULL;
  uint8_t* d = NULL;
  struct dirent* e;
  while (!d && (e = readdir(p))) {
    if (e->d_name[0] == '.' || !strcmp(e->d_name, "AppData")) continue; /* AppData: a pasta de programas do Windows */
    char c[1024];
    if (snprintf(c, sizeof c, "%s/%s", pasta, e->d_name) >= (int)sizeof c) continue;
    const char* x = strrchr(e->d_name, '.');
    if (x && (!SDL_strcasecmp(x, ".sfc") || !SDL_strcasecmp(x, ".smc"))) {
      d = tenta_rom(c);
      if (d) snprintf(achou, tam, "%s", c);
    } else if (fundo > 0) {
      struct stat s;
      if (!lstat(c, &s) && S_ISDIR(s.st_mode)) d = procura_rom(c, fundo - 1, achou, tam);
    }
  }
  closedir(p);
  return d;
}

static void lembra_rom(const char* c) {
  char lembrete[1000];
  snprintf(lembrete, sizeof lembrete, "%s/rom.txt", dir_dados);
  FILE* f = fopen(lembrete, "w");
  if (f) { fprintf(f, "%s\n", c); fclose(f); }
}

static uint8_t* acha_rom(void) {
  char lembrete[1000], c[1024] = "";
  snprintf(lembrete, sizeof lembrete, "%s/rom.txt", dir_dados);
  uint8_t* d = NULL;
  FILE* f = fopen(lembrete, "r");
  if (f) { if (fgets(c, sizeof c, f)) { c[strcspn(c, "\n")] = 0; d = tenta_rom(c); } fclose(f); }
  if (d) return d;
  char* aqui = SDL_GetBasePath();
  if (aqui) { d = procura_rom(aqui, 1, c, sizeof c); SDL_free(aqui); }
  const char* casa = getenv(PASTA_PESSOAL);
  if (!d && casa) d = procura_rom(casa, 4, c, sizeof c);
  if (d) lembra_rom(c);
  return d;
}

/* ---- jogo ---- */

static void confere_mods(void) { /* a cor na hora, e quem nao entraria no jogo ja aparece na lista */
  free(mods_aplica(rom_limpa, ROM_TAM));
  tela_vidro(mods_vidro());
}

static void le_mods(void) {
  /* a pasta ao lado do programa ou, sem ela, a do projeto (o programa fica em build/); e a do jogador */
  char *aqui = SDL_GetBasePath(), a[1000], b[1000];
  snprintf(a, sizeof a, "%smods", aqui ? aqui : "./");
  snprintf(b, sizeof b, "%s../mods", aqui ? aqui : "./");
  SDL_free(aqui);
  struct stat e;
  const char* pastas[2] = { !stat(a, &e) ? a : b, dir_mods };
  mods_le(pastas, 2, rom_limpa, ROM_TAM);
  confere_mods();
}

static void guarda_mods(void) {
  char s[16384];
  mods_escolhas(s, sizeof s, '\n');
  if (!grava_arquivo(arq_mods, (uint8_t*)s, (int)strlen(s))) inicio_avisa("Não consegui guardar a escolha dos mods no disco.");
}

static void guarda_ajustes(void) {
  char s[240];
  snprintf(s, sizeof s, "moderna=%d\ncheia=%d\ngravar=%d\npintura=%d\nmusica=%d\nfiltro=%d\ncores=%d\nstart=%d\nlarga=%d\nidioma_visto=%d\norquestra=%d\nmagitek=%d\nvozes=%d\n", menu_moderno, cheia, gravar, pintura, musica, filtro_atual, cores_atual, start_pausa, larga, idioma_visto, orquestra, modo_magitek, batalha_vozes);
  grava_arquivo(arq_ajustes, (uint8_t*)s, (int)strlen(s));
}

static void le_ajustes(void) {
  FILE* f = fopen(arq_ajustes, "r");
  char l[80];
  int v;
  while (f && fgets(l, sizeof l, f)) {
    if (sscanf(l, "moderna=%d", &v) == 1) menu_moderno = v;
    else if (sscanf(l, "cheia=%d", &v) == 1) cheia = v;
    else if (sscanf(l, "gravar=%d", &v) == 1) gravar = v;
    else if (sscanf(l, "pintura=%d", &v) == 1) pintura = v;
    else if (sscanf(l, "musica=%d", &v) == 1) musica = v;
    else if (sscanf(l, "start=%d", &v) == 1) start_pausa = v;
    else if (sscanf(l, "larga=%d", &v) == 1) larga = v;
    else if (sscanf(l, "idioma_visto=%d", &v) == 1) idioma_visto = v;
    else if (sscanf(l, "orquestra=%d", &v) == 1) orquestra = v;
    else if (sscanf(l, "magitek=%d", &v) == 1) modo_magitek = v;
    else if (sscanf(l, "vozes=%d", &v) == 1 && v >= 0 && v < 3) batalha_vozes = v;
    else if (sscanf(l, "filtro=%d", &v) == 1 && v >= 0 && v < N_FILTROS) filtro_atual = v;
    else if (sscanf(l, "cores=%d", &v) == 1 && v >= 0 && v < N_CORES) cores_atual = v;
  }
  if (f) fclose(f);
}

/* A traducao entra ligada na primeira vez que o programa a encontra; dali em diante vale o que a pessoa escolheu. */
static void estreia_idioma(void) {
  int i = mods_acha(MODS_IDIOMA);
  char s[300];
  if (i < 0 || idioma_visto) return;
  idioma_visto = true;
  if (!mods[i].escolha) mods_muda(i, 1, s, sizeof s);
  confere_mods();
  guarda_mods();
  guarda_ajustes();
}

static void muda_idioma(int d) {
  int i = mods_acha(MODS_IDIOMA);
  char s[300] = "";
  if (i < 0) { inicio_avisa("Nenhuma tradução instalada. Arraste o pacote .magimod para esta janela."); return; }
  if (!mods_muda(i, (mods[i].escolha + mods[i].opcoes + d) % mods[i].opcoes, s, sizeof s) || *s) inicio_avisa(s);
  confere_mods();
  guarda_mods();
}

static bool liga(void) {
  char quais[4096];
  uint8_t* nova = mods_aplica(rom_limpa, ROM_TAM);
  if (!nova) return false;
  inicio_fecha();
  prologo_esquece();
  sons_liga(NULL);
  linha_liga(NULL);
  nucleo_solta(cenario);
  nucleo_solta(jogo);
  cenario = jogo = NULL;
  free(rom_dados);
  rom = rom_dados = nova;
  tela_esquece_retratos();
  mods_letras(letra_nova);
  tela_vidro(mods_vidro());
  mods_escolhas(quais, sizeof quais, ',');
  gravador_mods(quais);
  cenario = nucleo_cria(rom_dados, ROM_TAM);
  jogo = nucleo_cria(rom_dados, ROM_TAM);
  if (!jogo || !cenario || !motor_c_liga(cenario, rom_dados) || !motor_c_liga(jogo, rom_dados)) return false;
  long n;
  uint8_t* s = le_arquivo(arq_save, &n);
  if (s && n != 8192) { free(s); s = NULL; }
  if (s) memcpy(jogo->save, s, 8192);
  memcpy(save_visto, jogo->save, 8192);
  ram = jogo->ram;
  menu_inicia(jogo, cenario);
  sons_liga(jogo);
  linha_liga(jogo);
  conversa_esquece();
  loja_esquece();
  gravando = gravar;
  if (gravando) gravador_trecho(dir_grav, s ? "srm" : NULL, s, 8192);
  free(s);
  return true;
}

static void confere_save(void) {
  uint8_t s[8192];
  memcpy(s, jogo->save, 8192);
  if (!memcmp(s, save_visto, 8192)) return;
  if (grava_arquivo(arq_save, s, 8192)) memcpy(save_visto, s, 8192);
  else diz("Não consegui gravar o save no disco");
}

static SDL_Window* janela;
/* Um ponto guardado no meio de uma luta refaz o caminho desde o mapa; se for longo, a pessoa ve quanto falta. */
static void mostra_volta(float quanto) {
  if (!janela || SDL_GetWindowFlags(janela) & SDL_WINDOW_HIDDEN) return;
  SDL_PumpEvents();
  tela_comeca();
  caixa(0, 0, tela_l, 720, 0xff0a0c22u);
  escreve(TITULO, 26, tela_l / 2, 320, CENTRO, CREME, "Voltando ao ponto guardado");
  caixa(tela_l / 2 - 160, 372, 320, 3, 0x40ffffffu);
  caixa(tela_l / 2 - 160, 372, 320 * quanto, 3, LATAO);
  SDL_RenderPresent(SDL_GetRenderer(janela));
}

static MotorC_Abre abriu; /* como foi o ultimo carrega_estado */
static const char* porque(void) {
  return abriu == MOTOR_C_ANTIGO ? "Este ponto é de uma versão antiga, no meio de uma luta ou menu: só a versão 0.10.0 abre" : "Este ponto não abriu";
}

static bool carrega_estado(const char* c) {
  long n;
  uint8_t* d = le_arquivo(c, &n);
  uint8_t s[8192];
  confere_save();
  memcpy(s, jogo->save, 8192);
  unsigned faltam = 0, total;
  abriu = d ? motor_c_abre(jogo, d, (int)n, &faltam) : MOTOR_C_NAO;
  total = faltam;
  while (faltam) {
    abriu = motor_c_refaz(jogo, 120, &faltam);
    if (faltam) mostra_volta(1 - (float)faltam / (float)total);
  }
  bool ok = abriu >= MOTOR_C_ABRIU;
  if (ok) {
    /* os saves do proprio jogo ficam como estao: voltar a um ponto antigo nao pode apagar um save mais novo */
    int m;
    motor_c_troca_save(jogo, s);
    free(d);
    d = nucleo_salva_estado(jogo, &m);
    n = m;
    pausa_fecha();
    menu_esquece();
    conversa_esquece();
    loja_esquece();
    prologo_esquece();
    if (gravando && d) gravador_trecho(dir_grav, "state", d, (int)n);
  }
  sons_situa();
  free(d);
  return ok;
}

/* a cena que o jogador ve, sem janelas onde da para tirar */
static const uint32_t* cena_agora(void) {
  static uint32_t foto[TELA_L * TELA_A];
  const Quadro* f = loja_fundo();
  if (!f) f = menu_cenario();
  if (f) { largo_centro(f, foto); return foto; }
  nucleo_imagem(jogo, foto);
  conversa_cena(foto);
  return foto;
}

static bool salva_estado(int ponto) {
  int n;
  const char* c = pausa_arquivo(ponto);
  char velho[1100];
  snprintf(velho, sizeof velho, "%s.anterior", c);
  uint8_t* d = nucleo_salva_estado(jogo, &n);
  if (!d) { diz("Faz tempo demais que o jogo não passa pelo mapa: guarde quando voltar a ele"); return false; }
  bool havia = d && !troca_arquivo(c, velho), ok = d && grava_arquivo(c, d, n);
  if (ok) pausa_ficha(ponto, crc32_de(d, (size_t)n), cena_agora(), ram[0x1500] == 0x5c && ram[0x1503] == 0xc1);
  else if (havia) troca_arquivo(velho, c);
  free(d);
  if (ok) snprintf(recado, sizeof recado, "Guardado no ponto %d", ponto + 1), recado_t = 180;
  else diz("Não consegui guardar o ponto");
  return ok;
}

static void carrega_ponto(int ponto) {
  char velho[1100];
  snprintf(velho, sizeof velho, "%s.anterior", pausa_arquivo(ponto));
  if (carrega_estado(pausa_arquivo(ponto))) {
    const uint32_t* foto = pausa_foto(ponto);
    if (foto) { loja_retoma(foto); menu_retoma(foto); }
    if (abriu == MOTOR_C_ANTES) snprintf(recado, sizeof recado, "Os mods ou o programa mudaram: o ponto %d voltou só até o mapa", ponto + 1);
    else snprintf(recado, sizeof recado, "De volta ao ponto %d", ponto + 1);
  } else if (carrega_estado(velho)) snprintf(recado, sizeof recado, "O ponto %d não abriu; este é o que havia antes dele", ponto + 1);
  else snprintf(recado, sizeof recado, "%s", porque());
  recado_t = 180;
}

/* ---- menu inicial ---- */

static bool no_inicio, sair, solta_antes; /* solta_antes: o botao que fechou um menu nao chega ao que vem depois */
static int start_original; /* quadros de Start a passar ao jogo */

static Situacao situacao(void) {
  int i = mods_acha(MODS_IDIOMA);
  return (Situacao){ .partida = jogo != NULL, .ponto = pausa_tem(-1), .cheia = cheia, .moderna = menu_moderno, .gravar = gravar, .pintura = pintura, .musica = musica, .start = start_pausa, .larga = larga, .orquestra = orquestra, .magitek = modo_magitek, .vozes = batalha_vozes,
    .idioma = i < 0 ? "Inglês (original)" : mods[i].opcao[mods[i].escolha].nome, .traduzido = i >= 0 && mods[i].escolha };
}

static void vai_ao_inicio(void) {
  if (jogo) confere_save();
  pausa_fecha();
  no_inicio = true;
  inicio_abre();
}

static void muda_tela(void) {
  cheia = !cheia;
  SDL_SetWindowFullscreen(janela, cheia ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
  SDL_ShowCursor(cheia ? SDL_DISABLE : SDL_ENABLE);
}

static void muda_filtro(int passo) { filtro_atual = (filtro_atual + passo + N_FILTROS) % N_FILTROS; guarda_ajustes(); }
static void muda_cores(int passo) { cores_atual = (cores_atual + passo + N_CORES) % N_CORES; guarda_ajustes(); }

static void faz(Acao a) {
  char s[1200];
  switch (a) {
    case I_NADA: return;
    case I_VOLTAR: no_inicio = false; solta_antes = true; return;
    case I_PONTO: pausa_abre(true, jogo != NULL); return;
    case I_JOGAR:
      if (jogo) confere_save();
      if (!liga()) { fprintf(stderr, "o programa não aceitou a ROM\n"); sair = true; return; }
      no_inicio = false; solta_antes = true;
      diz(menu_moderno ? "S (ou botão de cima do controle) abre o menu. F1 volta ao menu inicial" : "F1 volta ao menu inicial");
      for (int i = 0; i < mods_n; i++) if (mods[i].erro[0]) { snprintf(s, sizeof s, "%s ficou de fora: %s", mods[i].nome, mods[i].erro); diz(s); break; }
      return;
    case I_CHAMADO: chamado_abre(); return;
    case I_SAIR: sair = true; return;
    case I_TELA_CHEIA: muda_tela(); guarda_ajustes(); return;
    case I_INTERFACE: menu_moderno = !menu_moderno; guarda_ajustes(); return;
    case I_GRAVAR: gravar = !gravar; guarda_ajustes(); return;
    case I_START: start_pausa = !start_pausa; guarda_ajustes(); return;
    case I_LARGA: larga = !larga; guarda_ajustes(); return;
    case I_FUNDO: pintura = !pintura; guarda_ajustes(); return;
    case I_MUSICA: musica = !musica; guarda_ajustes(); return;
    case I_ORQUESTRA: orquestra = !orquestra; sons_orquestra(orquestra); guarda_ajustes(); return;
    case I_MAGITEK: modo_magitek = !modo_magitek; guarda_ajustes(); return;
    case I_VOZES: batalha_vozes = (batalha_vozes + 1) % 3; guarda_ajustes(); return;
    case I_VOZES_ANTES: batalha_vozes = (batalha_vozes + 2) % 3; guarda_ajustes(); return;
    case I_FILTRO: muda_filtro(1); return;
    case I_FILTRO_ANTES: muda_filtro(-1); return;
    case I_CORES: muda_cores(1); return;
    case I_CORES_ANTES: muda_cores(-1); return;
    case I_IDIOMA: muda_idioma(1); return;
    case I_IDIOMA_ANTES: muda_idioma(-1); return;
    case I_RELER: le_mods(); estreia_idioma(); return;
    case I_MODS: confere_mods(); guarda_mods(); return;
    case I_PASTA:
      cria_pasta(dir_mods);
#ifdef _WIN32
      snprintf(s, sizeof s, "%s", dir_mods);
#else
      snprintf(s, sizeof s, "file://%s", dir_mods);
#endif
      if (SDL_OpenURL(s)) { snprintf(s, sizeof s, "Coloque os pacotes em %s", dir_mods); inicio_avisa(s); }
      return;
  }
}

/* ---- pausa ---- */

static void atende_pausa(PedidoPausa p, int ponto) {
  if (p == PA_NADA) return;
  solta_antes = true;
  switch (p) {
    case PA_GUARDAR: if (salva_estado(ponto)) pausa_fecha(); return;
    case PA_GUARDAR_E_SAIR: if (salva_estado(ponto)) sair = true; return;
    case PA_CARREGAR:
      if (no_inicio) { faz(I_JOGAR); if (sair) return; }
      carrega_ponto(ponto);
      pausa_fecha();
      return;
    case PA_CHAMADO: chamado_abre(); return; /* a partida continua parada atras */
    case PA_INICIO: vai_ao_inicio(); return;
    case PA_MAPA: start_original = 4; break;
    default: break;
  }
  pausa_fecha();
}

static void solta_arquivo(const char* c) {
  const char* x = strrchr(c, '.');
  char s[400];
  if (x && !SDL_strcasecmp(x, ".state")) {
    if (no_inicio) inicio_avisa("Abra o jogo antes de carregar um estado.");
    else diz(carrega_estado(c) ? "Estado carregado" : porque());
    return;
  }
  if (mods_instala(c, dir_mods, rom_limpa, ROM_TAM, s, sizeof s)) { le_mods(); estreia_idioma(); }
  if (no_inicio) inicio_avisa(s); else diz(s);
}

/* ---- controles ---- */

static SDL_GameController* controle;

static uint32_t le_botoes(bool teclado) {
  static const struct { SDL_Scancode t; uint32_t b; } tecla[] = {
    { SDL_SCANCODE_UP, B_CIMA }, { SDL_SCANCODE_DOWN, B_BAIXO }, { SDL_SCANCODE_LEFT, B_ESQ }, { SDL_SCANCODE_RIGHT, B_DIR },
    { SDL_SCANCODE_X, B_A }, { SDL_SCANCODE_Z, B_B }, { SDL_SCANCODE_S, B_X }, { SDL_SCANCODE_A, B_Y },
    { SDL_SCANCODE_Q, B_L }, { SDL_SCANCODE_W, B_R }, { SDL_SCANCODE_RETURN, B_START },
    { SDL_SCANCODE_LSHIFT, B_SELECT }, { SDL_SCANCODE_RSHIFT, B_SELECT } };
  static const struct { SDL_GameControllerButton g; uint32_t b; } botao[] = { /* pela posicao, como no SNES */
    { SDL_CONTROLLER_BUTTON_DPAD_UP, B_CIMA }, { SDL_CONTROLLER_BUTTON_DPAD_DOWN, B_BAIXO },
    { SDL_CONTROLLER_BUTTON_DPAD_LEFT, B_ESQ }, { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, B_DIR },
    { SDL_CONTROLLER_BUTTON_B, B_A }, { SDL_CONTROLLER_BUTTON_A, B_B }, { SDL_CONTROLLER_BUTTON_Y, B_X }, { SDL_CONTROLLER_BUTTON_X, B_Y },
    { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, B_L }, { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, B_R },
    { SDL_CONTROLLER_BUTTON_START, B_START }, { SDL_CONTROLLER_BUTTON_BACK, B_SELECT } };
  const uint8_t* k = SDL_GetKeyboardState(NULL);
  uint32_t b = 0;
  if (teclado && !(k[SDL_SCANCODE_LALT] || k[SDL_SCANCODE_RALT] || k[SDL_SCANCODE_LCTRL]))
    for (size_t i = 0; i < SDL_arraysize(tecla); i++) if (k[tecla[i].t]) b |= tecla[i].b;
  if (controle) {
    for (size_t i = 0; i < SDL_arraysize(botao); i++) if (SDL_GameControllerGetButton(controle, botao[i].g)) b |= botao[i].b;
    int x = SDL_GameControllerGetAxis(controle, SDL_CONTROLLER_AXIS_LEFTX), y = SDL_GameControllerGetAxis(controle, SDL_CONTROLLER_AXIS_LEFTY);
    if (x < -14000) b |= B_ESQ;
    if (x > 14000) b |= B_DIR;
    if (y < -14000) b |= B_CIMA;
    if (y > 14000) b |= B_BAIXO;
  }
  /* o controle do SNES nao deixa apertar lados opostos */
  if ((b & (B_CIMA | B_BAIXO)) == (B_CIMA | B_BAIXO)) b &= ~(uint32_t)(B_CIMA | B_BAIXO);
  if ((b & (B_ESQ | B_DIR)) == (B_ESQ | B_DIR)) b &= ~(uint32_t)(B_ESQ | B_DIR);
  return b;
}

/* ---- quadro ---- */

static uint32_t imagem[TELA_L * TELA_A];
static Quadro quadro;

static void pede_lados(void) { /* quantas colunas a mais cabem na janela de agora */
  int l = (int)ceilf((tela_l * LARGO_MEIO / 960 - LARGO_MEIO) / 2);
  largo_quer = !larga || l < 0 ? 0 : l > LARGO_LADO ? LARGO_LADO : l;
  int f = (int)((tela_l / arena_escala() - TELA_L) / 2);
  nucleo_afasta = !largo_quer || f < 0 ? 0 : f > 64 ? 64 : f;
  nucleo_margem = !nucleo_afasta ? 0 : f > BEIRA ? BEIRA : f;
}

static void um_quadro(uint32_t jogador) {
  if (solta_antes) { if (jogador) jogador = 0; else solta_antes = false; }
  if (chamado_aberto()) {
    chamado_quadro(jogador);
    if (!chamado_aberto()) solta_antes = true;
    return;
  }
  if (pausa_aberta()) {
    int ponto = 0;
    PedidoPausa p = pausa_quadro(jogador, &ponto);
    atende_pausa(p, ponto);
    return;
  }
  if (no_inicio) {
    Situacao s = situacao();
    faz(inicio_quadro(jogador, &s));
    return;
  }
  static bool start_antes;
  bool start = jogador & B_START, aperta = start && !start_antes;
  start_antes = start;
  if (start_pausa && pausa_pode()) {
    if (aperta) { pausa_abre(false, true); return; }
    jogador &= ~(uint32_t)B_START;
  }
  if (batalha_espera()) { linha_espera(1); return; }
  linha_espera(0);
  uint32_t b = menu_botoes(jogador);
  if (start_original) { start_original--; b |= B_START; }
  if (gravando) gravador_quadro(b);
  conversa_antes();
  pede_lados();
  int brilho = nucleo_quadro(jogo, b);
  conversa_depois();
  menu_depois(brilho);
  loja_depois(brilho);
  batalha_depois(jogo);
  prologo_depois(jogo, brilho);
  if (arvore_subiu(recado, sizeof recado)) recado_t = 300;
  static int conta;
  if (++conta % 30 == 0) confere_save();
}

static void desenha_recado(void) {
  if (ve_sons && (recado_t < 30 || !strncmp(recado, "Música", 7) || !strncmp(recado, "Sem mús", 7))) diz(sons_agora());
  if (recado_t > 0) {
    recado_t--;
    float l = texto_largura(CORPO, 19, recado) + 36, op = recado_t < 20 ? recado_t / 20.0f : 1;
    caixa(tela_l / 2 - l / 2, 24, l, 34, alfa(0xd0101230u, op));
    caixa(tela_l / 2 - l / 2, 57, l, 1, alfa(LATAO, op));
    escreve(CORPO, 19, tela_l / 2, 30, CENTRO, alfa(CREME, op), recado);
  }
}

static void desenha_jogo(void) {
  if (no_inicio) {
    Situacao s = situacao();
    if (jogo) { nucleo_imagem(jogo, imagem); largo_pega(jogo, &quadro, imagem); }
    tela_comeca();
    inicio_desenha(jogo ? &quadro : NULL, &s);
    return;
  }
  nucleo_imagem(jogo, imagem);
  const Quadro *loja = loja_fundo(), *fundo = loja ? loja : menu_cenario();
  if (!fundo) {
    conversa_cena(imagem);
    largo_pega(jogo, &quadro, imagem);
    loja_lembra(&quadro);
  }
  tela_comeca();
  if (batalha_ativa()) {
    if (luta3d_ativa()) luta3d_desenha(); else { arena_atualiza(); arena_desenha(); }
    batalha_desenha(imagem);
    return;
  }
  if (fundo) {
    float d = loja ? loja_abertura() : menu_abertura();
    if ((!loja && menu_cenario_mudou()) || !mundo_repete(d)) mundo_guarda(fundo, d);
  } else {
    mundo_atualiza(&quadro);
    /* nas telas proprias do jogo (menu original) a mao do cursor usa a borda dos lados */
    const int lingua = mods_acha(MODS_IDIOMA);
    if (prologo_desenha(lingua >= 0 && mods[lingua].escolha)) {}
    else if (!menu_moderno || menu_abertura() > 0 || !sala3d_desenha(jogo)) mundo_desenha(menu_abertura(), ram[0x1500] == 0x5c && ram[0x1503] == 0xc3);
  }
  if (!fundo) conversa_desenha();
  if (loja) loja_desenha(); else menu_desenha(imagem);
}

static void desenha(void) {
  desenha_jogo();
  pausa_desenha();
  if (!no_inicio) desenha_recado();
  chamado_desenha();
  if (!custo.mostra) return;
  caixa(8, 8, 26 + SDL_max(texto_largura(CORPO, 16, custo.texto[0]), texto_largura(CORPO, 16, custo.texto[1])), 48, 0xd0101230u);
  for (int i = 0; i < 2; i++) escreve(CORPO, 16, 20, 12 + 20 * i, ESQUERDA, CREME, custo.texto[i]);
}

static bool foto(SDL_Renderer* r, const char* c) {
  int l, a;
  SDL_GetRendererOutputSize(r, &l, &a);
  SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, l, a, 32, SDL_PIXELFORMAT_ARGB8888);
  bool ok = s && !SDL_RenderReadPixels(r, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch) && !SDL_SaveBMP(s, c);
  SDL_FreeSurface(s);
  return ok;
}

static FILE *filma_v, *filma_s;
static int filma_q;
static void filma(SDL_Renderer* r) {
  static uint8_t* px;
  int l, a;
  int16_t s[800 * 2] = { 0 };
  static uint64_t ciclo;
  if (jogo && jogo->som.ciclo != ciclo) { ciclo = jogo->som.ciclo; chip_entrega(&jogo->som, s, 800); }
  static int fala = -1; /* o segundo de cada voz, para montar o video */
  if (sons_falando() != fala) { printf("fala: %.2f %s\n", filma_q / 60.0, sons_falando() < 0 ? "fim" : "comeca"); fala = sons_falando(); }
  sons_mistura(s, 800, TAXA);
  sons_quadro();
  fwrite(s, sizeof s, 1, filma_s);
  if (filma_q++ % 2) return;
  desenha();
  SDL_GetRendererOutputSize(r, &l, &a);
  if (!px) px = malloc((size_t)l * (size_t)a * 4);
  if (px && !SDL_RenderReadPixels(r, NULL, SDL_PIXELFORMAT_ARGB8888, px, l * 4)) fwrite(px, (size_t)l * 4, (size_t)a, filma_v);
}

static bool volta; /* Esc no menu inicial */
static void evento(const SDL_Event* e) {
  if (chamado_aberto() && (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP || e->type == SDL_TEXTINPUT || e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_MOUSEWHEEL || e->type == SDL_DROPFILE
      || (e->type == SDL_CONTROLLERBUTTONDOWN && e->cbutton.button == SDL_CONTROLLER_BUTTON_GUIDE))) {
    int jl, ja, l, a;
    SDL_GetWindowSize(janela, &jl, &ja);
    SDL_GetRendererOutputSize(tela_quem_desenha(), &l, &a);
    float u = (float)l / (float)SDL_max(jl, 1) / tela_por_unidade();
    if (e->type == SDL_DROPFILE) SDL_free(e->drop.file);
    else chamado_evento(e, e->button.x * u, e->button.y * u);
    if (!chamado_aberto()) solta_antes = true;
    return;
  }
  if (e->type == SDL_QUIT) sair = true;
  else if (e->type == SDL_CONTROLLERDEVICEADDED && !controle) controle = SDL_GameControllerOpen(e->cdevice.which);
  else if (e->type == SDL_CONTROLLERDEVICEREMOVED && controle && e->cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controle))) {
    SDL_GameControllerClose(controle); controle = NULL;
  } else if (e->type == SDL_DROPFILE) {
    solta_arquivo(e->drop.file);
    SDL_free(e->drop.file);
  } else if (e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
    if (no_inicio) { le_mods(); estreia_idioma(); } /* voltou da pasta de mods */
  } else if (e->type == SDL_CONTROLLERBUTTONDOWN && e->cbutton.button == SDL_CONTROLLER_BUTTON_GUIDE) {
    if (!no_inicio) vai_ao_inicio(); else if (jogo) faz(I_VOLTAR);
  } else if (e->type == SDL_KEYDOWN && !e->key.repeat) {
    SDL_Keycode k = e->key.keysym.sym;
    bool ctrl = e->key.keysym.mod & KMOD_CTRL, alt_ = e->key.keysym.mod & KMOD_ALT;
    if (k == SDLK_ESCAPE && (no_inicio || pausa_aberta())) volta = true;
    else if (k == SDLK_F11 || (k == SDLK_RETURN && alt_) || (k == SDLK_ESCAPE && cheia)) muda_tela();
    else if (k == SDLK_q && ctrl) sair = true;
    else if (k == SDLK_F1) { if (!no_inicio) vai_ao_inicio(); else if (jogo) faz(I_VOLTAR); }
    else if (k == SDLK_F7) custo.mostra = !custo.mostra;
    else if (no_inicio) return;
    else if (k == SDLK_r && ctrl) { confere_save(); if (!liga()) sair = true; }
    else if (k == SDLK_F2) { muda_filtro(1); snprintf(recado, sizeof recado, "Filtro de imagem: %s", filtro_nome[filtro_atual]); recado_t = 120; }
    else if (k == SDLK_F3) { muda_cores(1); snprintf(recado, sizeof recado, "Cores: %s", cores_nome[cores_atual]); recado_t = 120; }
    else if (k == SDLK_F4) { larga = !larga; guarda_ajustes(); diz(larga ? "Tela larga" : "Tela original, 4:3"); }
    else if (k == SDLK_F5) salva_estado(0);
    else if (k == SDLK_F9) { if (pausa_tem(0)) carrega_ponto(0); else diz("O ponto 1 está vazio (F5 guarda nele)"); }
    else if (k == SDLK_F6) mostra_sons();
    else if (k == SDLK_F10) { menu_moderno = !menu_moderno; diz(menu_moderno ? "Interface moderna" : "Interface original (menu aberto muda ao reabrir)"); }
  }
}

/* Roteiro de teste, uma ordem por linha: "N BOTAO BOTAO" segura por N quadros; "foto ARQUIVO.bmp"; "wram ARQUIVO"; "guarda ARQUIVO.state"; "estado ARQUIVO.state"; "motor" diz quem roda o jogo; "mede"; "anda N BOTAO", que mede quadro a quadro; "filtro N"; "cores N"; "larga 0 ou 1"; "orquestra 0 ou 1"; "golpes" escreve cada golpe da luta dali em diante; "cenario 1" tira todos da luta; "confere" a tela larga; "som ARQUIVO"; "abertura" espera a cena do menu inicial; "inicio" abre o menu inicial, como F1. */
#define ROTEIRO_ANDA(b) do { um_quadro(b); if (filma_v && filma_s) filma(r); } while (0)
static int roda_roteiro(SDL_Renderer* r, const char* c) {
  static const char* nome[12] = { "B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R" };
  FILE* f = fopen(c, "r");
  setvbuf(stdout, NULL, _IOLBF, 0);
  if (!f) { fprintf(stderr, "roteiro: %s nao abre\n", c); return 1; }
  char linha[1100];
  int erros = 0;
  if (!no_inicio) desenha(); /* para o primeiro quadro ja conhecer a largura da janela */
  while (fgets(linha, sizeof linha, f)) {
    linha[strcspn(linha, "\n")] = 0;
    if (!linha[0] || linha[0] == '#') continue;
    if (!strncmp(linha, "foto ", 5)) { for (int i = 0; i < 24; i++) desenha(); /* assenta as animacoes */ if (!foto(r, linha + 5)) { fprintf(stderr, "foto: %s\n", SDL_GetError()); erros++; } continue; }
    if (!strcmp(linha, "abertura")) { um_quadro(0); while (inicio_adianta(1000)) {} continue; }
    if (!strcmp(linha, "inicio")) { if (!no_inicio) vai_ao_inicio(); continue; }
    if (sscanf(linha, "filtro %d", &filtro_atual) == 1) { filtro_atual = SDL_clamp(filtro_atual, 0, N_FILTROS - 1); continue; }
    if (sscanf(linha, "cores %d", &cores_atual) == 1) { cores_atual = SDL_clamp(cores_atual, 0, N_CORES - 1); continue; }
    int liga_larga;
    if (sscanf(linha, "larga %d", &liga_larga) == 1) { larga = liga_larga; continue; }
    if (!strcmp(linha, "confere")) { /* 60 quadros com o meio refeito pela tela larga e comparado com o de video.c */
      largo_confere = true; largo_pontos = largo_erros = 0;
      for (int i = 0; i < 60; i++) um_quadro(0);
      largo_confere = false;
      printf("tela larga: %ld pontos conferidos, %ld diferentes\n", largo_pontos, largo_erros);
      continue;
    }
    if (!strcmp(linha, "mede")) {
      Uint64 t = SDL_GetPerformanceCounter();
      for (int i = 0; i < 120; i++) um_quadro(0);
      Uint64 m = SDL_GetPerformanceCounter();
      for (int i = 0; i < 30; i++) desenha();
      Uint64 z = SDL_GetPerformanceCounter();
      double q = (double)SDL_GetPerformanceFrequency() / 1000;
      printf("emulacao %.2f ms por quadro, desenho %.2f ms\n", (double)(m - t) / q / 120, (double)(z - m) / q / 30);
      continue;
    }
    if (!strncmp(linha, "anda ", 5)) { /* "anda N BOTAO": como na janela, desenha cada quadro; diz o pior e quantos sons fixos sairam */
      uint32_t b = 0;
      char* p = strtok(linha + 5, " ");
      int n = p ? atoi(p) : 0, sons = sons_fixos;
      while ((p = strtok(NULL, " "))) for (int i = 0; i < 12; i++) if (!strcmp(p, nome[i])) b |= 1u << i;
      double q = (double)SDL_GetPerformanceFrequency() / 1000, soma[2] = { 0 }, pior[2] = { 0 };
      for (int i = 0; i < n; i++) {
        Uint64 t[3];
        t[0] = SDL_GetPerformanceCounter(); um_quadro(b);
        t[1] = SDL_GetPerformanceCounter(); desenha(); SDL_RenderFlush(r);
        t[2] = SDL_GetPerformanceCounter();
        for (int k = 0; k < 2; k++) { double v = (double)(t[k + 1] - t[k]) / q; soma[k] += v; if (v > pior[k]) pior[k] = v; }
      }
      printf("%3d quadros, estado %02x: jogo %.2f (pior %.2f) ms, desenho %.2f (pior %.2f) ms, %d sons\n", n, ram[0x26], soma[0] / n, pior[0], soma[1] / n, pior[1], sons_fixos - sons);
      continue;
    }
    if (!strncmp(linha, "som ", 4)) { /* 150 s do som do menu inicial, em amostras cruas */
      FILE* o = fopen(linha + 4, "wb");
      int16_t a[800 * 2];
      Situacao s = situacao();
      for (int i = 0; o && i < 150 * 60; i++) { bool toca = inicio_som(a, 800, TAXA, &s); if (!toca) memset(a, 0, sizeof a); fwrite(a, sizeof a, 1, o); }
      if (o) fclose(o); else erros++;
      continue;
    }
    if (!strcmp(linha, "texto")) { if (batalha_ativa()) bat_mostra(); else conversa_mostra(); continue; }
    if (!strncmp(linha, "poe ", 4)) { /* so nos testes: escreve na memoria do jogo, "poe ENDERECO BYTES" em hexadecimal */
      char* q = linha + 4;
      unsigned long e = strtoul(q, &q, 16);
      while (*q) { char* f0 = q; unsigned long v = strtoul(q, &q, 16); if (q == f0) break; jogo->ram[e++ & 0x1ffff] = (uint8_t)v; }
      continue;
    }
    if (sscanf(linha, "cenario %d", &liga_larga) == 1) { nucleo_so_cenario = liga_larga; continue; }
    if (!strncmp(linha, "arena ", 6)) { /* a luta em tamanho original, sem janelas, em bgra cru de COMP_L x TELA_A */
      FILE* o = fopen(linha + 6, "wb");
      if (o) { fwrite(nucleo_arena, sizeof nucleo_arena, 1, o); fclose(o); } else erros++;
      continue;
    }
    if (!strncmp(linha, "tecla ", 6) || !strncmp(linha, "digita ", 7) || !strncmp(linha, "clica ", 6)) { /* "tecla Ctrl+V", "digita TEXTO", "clica X Y" em pixels: pelo mesmo caminho dos eventos da janela */
      SDL_Event e;
      memset(&e, 0, sizeof e); /* "{ 0 }" nao limpa a uniao inteira */
      bool ctrl = !strncmp(linha, "tecla Ctrl+", 11), shift = !strncmp(linha, "tecla Shift+", 12);
      if (linha[0] == 't') { e.type = SDL_KEYDOWN; e.key.keysym.sym = SDL_GetKeyFromName(linha + (ctrl ? 11 : shift ? 12 : 6)); e.key.keysym.mod = ctrl ? KMOD_LCTRL : shift ? KMOD_LSHIFT : 0; if (!e.key.keysym.sym) erros++; evento(&e); }
      else if (linha[0] == 'c') { e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_LEFT; if (sscanf(linha + 6, "%d %d", &e.button.x, &e.button.y) != 2) erros++; evento(&e); }
      else for (const char* p = linha + 7; *p; ) { /* de letra em letra, como o teclado manda */
        e.type = SDL_TEXTINPUT;
        size_t k = 1;
        while (((unsigned char)p[k] & 0xc0) == 0x80) k++;
        memset(e.text.text, 0, sizeof e.text.text); memcpy(e.text.text, p, k); p += k;
        evento(&e);
      }
      continue;
    }
    if (!strncmp(linha, "espera ", 7)) { Uint32 t = SDL_GetTicks(); while (SDL_GetTicks() - t < (Uint32)atoi(linha + 7)) { um_quadro(0); SDL_Delay(10); } continue; } /* milesimos, no relogio de verdade */
    if (!strcmp(linha, "golpes")) { batalha_conta_golpes = true; continue; }
    if (sscanf(linha, "orquestra %d", &liga_larga) == 1) { sons_orquestra(liga_larga); continue; }
    if (sscanf(linha, "magitek %d", &liga_larga) == 1) { modo_magitek = liga_larga; continue; }
    if (sscanf(linha, "vozes %d", &liga_larga) == 1) { batalha_vozes = SDL_clamp(liga_larga, 0, 2); continue; }
    if (!strncmp(linha, "filma", 5)) { /* "filma VIDEO SOM": dai em diante, 30 quadros por segundo em bgra cru e o som em s16 estereo; "filma": para */
      if (filma_v) fclose(filma_v);
      if (filma_s) fclose(filma_s);
      filma_v = filma_s = NULL;
      char v[500], s[500];
      if (sscanf(linha, "filma %499s %499s", v, s) == 2) { filma_v = fopen(v, "wb"); filma_s = fopen(s, "wb"); filma_q = 0; if (!filma_v || !filma_s) erros++; }
      continue;
    }
    if (!strncmp(linha, "golpe ", 6)) { /* "golpe TL TC WL WC VL VC": espera o menu de alguem abrir e escolhe, devagar, o golpe da linha e coluna de quem e a vez; espera a cabeca sair da concha, e cura se a vida de quem joga estiver baixa */
      int g[8] = { 0 }, n = sscanf(linha + 6, "%d %d %d %d %d %d %d %d", g, g + 1, g + 2, g + 3, g + 4, g + 5, g + 6, g + 7); /* o setimo, se houver: quantas vezes para baixo na hora de escolher o alvo; negativo: para cima. O oitavo: para a esquerda; negativo: direita */
      if (n < 6) { erros++; continue; }
      static const uint8_t passo[4] = { 0x05, 0x2a, 0x38, 0 };
      int vez = 0;
      for (int p = 0; p < 3; p++) {
        int q = 0, firme = 0;
        while (q++ < (p ? 200 : 1500) && firme < (p == 2 ? 26 : 44)) { ROTEIRO_ANDA(!p && ram[0x7bc2] != 5 && q % 70 > 65 ? 1u << 8 : 0); firme = ram[0x7bc2] == passo[p] ? firme + 1 : 0; }
        if (firme < 26) { printf("golpe: menu %d nao abriu, esta em %02x\n", p, ram[0x7bc2]); break; }
        if (!p) vez = ram[0x62ca] & 3;
        if (!p) for (int i = 0; i < 1800 && ram[0x7bc2] == 5 && ram[0x2f2f] != 0xff && ram[0x2f2f] & 1 && !(ram[0x2f2f] & 2); i++) ROTEIRO_ANDA(0); /* com a lista aberta o jogo pode parar o tempo */
        if (p == 1) {
          int li = g[(vez % 3) * 2], co = g[(vez % 3) * 2 + 1];
          /* vida baixa: cura */
          for (int i = 0; i < 3; i++) { int v = ram[0x3bf4 + 2 * i] | ram[0x3bf5 + 2 * i] << 8; if (i == vez && v < 34) { li = 2; co = 0; } }
          printf("golpe: vez %d linha %d coluna %d cabeca %02x\n", vez, li, co, ram[0x2f2f]);
          while (li-- > 0) { for (int i = 0; i < 4; i++) ROTEIRO_ANDA(1u << 5); for (int i = 0; i < 14; i++) ROTEIRO_ANDA(0); }
          while (co-- > 0) { for (int i = 0; i < 4; i++) ROTEIRO_ANDA(1u << 7); for (int i = 0; i < 14; i++) ROTEIRO_ANDA(0); }
          for (int i = 0; i < 12; i++) ROTEIRO_ANDA(0);
        }
        if (p == 2) for (int v = abs(g[6]); v > 0; v--) { for (int i = 0; i < 4; i++) ROTEIRO_ANDA(1u << (g[6] > 0 ? 5 : 4)); for (int i = 0; i < 14; i++) ROTEIRO_ANDA(0); }
        if (p == 2) for (int v = abs(g[7]); v > 0; v--) { for (int i = 0; i < 4; i++) ROTEIRO_ANDA(1u << (g[7] > 0 ? 6 : 7)); for (int i = 0; i < 14; i++) ROTEIRO_ANDA(0); }
        for (int i = 0; i < 5; i++) ROTEIRO_ANDA(1u << 8);
      }
      continue;
    }
    if (!strcmp(linha, "toca")) { puts(sons_agora()); continue; }
    if (!strncmp(linha, "ouve ", 5)) { /* o que se ouviria daqui em diante, por N quadros: "ouve N ARQUIVO", em amostras cruas */
      char* q;
      long quadros = strtol(linha + 5, &q, 10);
      FILE* o = *q == ' ' ? fopen(q + 1, "wb") : NULL;
      int16_t a[800 * 2];
      for (long i = 0; o && i < quadros; i++) { um_quadro(0); chip_entrega(&jogo->som, a, 800); sons_mistura(a, 800, TAXA); sons_quadro(); fwrite(a, sizeof a, 1, o); }
      if (o) fclose(o); else erros++;
      continue;
    }
    if (!strcmp(linha, "motor")) { printf("motor: %s\n", motor_c_dono(jogo) ? "C" : "nenhum"); continue; }
    if (!strncmp(linha, "estado ", 7)) { if (!carrega_estado(linha + 7)) erros++; continue; }
    if (!strncmp(linha, "guarda ", 7)) { int t; uint8_t* d = nucleo_salva_estado(jogo, &t); if (!d || !grava_arquivo(linha + 7, d, t)) erros++; free(d); continue; }
    if (!strncmp(linha, "wram ", 5)) { if (!grava_arquivo(linha + 5, ram, 0x20000)) erros++; continue; }
    uint32_t b = 0;
    char* p = strtok(linha, " ");
    int n = atoi(p);
    while ((p = strtok(NULL, " "))) for (int i = 0; i < 12; i++) if (!strcmp(p, nome[i])) b |= 1u << i;
    while (n-- > 0) { um_quadro(b); if (filma_v && filma_s) filma(r); }
  }
  fclose(f);
  if (jogo) printf("roteiro terminou: modulo=%02x estado=%02x\n", ram[0x1503], ram[0x26]);
  return erros;
}

static void ajuda_uso(void) {
  puts("magitek [ROM.sfc] [--save X.srm] [--estado X.state] [--janela] [--sem-gravar] [--menu-original] [--direto] [--mod id=opcao,...]\n"
       "--direto abre o jogo sem passar pelo menu inicial.\n"
       "Sem a ROM, procura Final Fantasy III (USA 1.0) na sua pasta pessoal.");
}

int main(int argc, char** argv) {
  const char *dado_rom = NULL, *dado_save = NULL, *dado_estado = NULL, *roteiro = NULL, *pasta = NULL, *quais_mods = NULL;
  bool direto = false, na_janela = false, sem_gravar = false, original = false, pelo_inicio = false, na_placa = false;
  int larg = 1280, alt = 720;
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    if (!strcmp(a, "--save") && i + 1 < argc) dado_save = argv[++i];
    else if (!strcmp(a, "--estado") && i + 1 < argc) dado_estado = argv[++i];
    else if (!strcmp(a, "--roteiro") && i + 1 < argc) roteiro = argv[++i];
    else if (!strcmp(a, "--dados") && i + 1 < argc) pasta = argv[++i];
    else if (!strcmp(a, "--tamanho") && i + 1 < argc) { if (sscanf(argv[++i], "%dx%d", &larg, &alt) != 2) { ajuda_uso(); return 2; } }
    else if (!strcmp(a, "--mod") && i + 1 < argc) quais_mods = argv[++i];
    else if (!strcmp(a, "--janela")) na_janela = true;
    else if (!strcmp(a, "--sem-gravar")) sem_gravar = true;
    else if (!strcmp(a, "--menu-original")) original = true;
    else if (!strcmp(a, "--direto")) direto = true;
    else if (!strcmp(a, "--motor-c")) continue; /* era uma opcao; hoje e o unico */
    else if (!strcmp(a, "--placa")) na_placa = true; /* roteiro com a placa de video, em vez de desenhar no processador */
    else if (!strcmp(a, "--inicio")) pelo_inicio = true; /* para o roteiro, que sem isto vai direto ao jogo */
    else if (a[0] == '-') { ajuda_uso(); return 2; }
    else dado_rom = a;
  }
  SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0");
  if (SDL_Init(SDL_INIT_VIDEO | (roteiro ? 0 : SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER))) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }

  if (pasta) snprintf(dir_dados, sizeof dir_dados, "%s", pasta);
  else {
    char* p = SDL_GetPrefPath("PrimorLabs", "Magitek"); /* ~/.local/share/PrimorLabs/Magitek/ */
    snprintf(dir_dados, sizeof dir_dados, "%s", p ? p : ".");
    SDL_free(p);
  }
  size_t t = strlen(dir_dados);
  if (t > 1 && strchr(BARRAS, dir_dados[t - 1])) dir_dados[t - 1] = 0;
  cria_pasta(dir_dados);
  snprintf(arq_save, sizeof arq_save, "%s/ff6.srm", dir_dados);
  pausa_prepara(dir_dados);
  snprintf(dir_sons, sizeof dir_sons, "%s/sons", dir_dados);
  prepara_sons();
  snprintf(dir_grav, sizeof dir_grav, "%s/gravacoes", dir_dados);
  snprintf(dir_mods, sizeof dir_mods, "%s/mods", dir_dados);
  snprintf(arq_mods, sizeof arq_mods, "%s/mods.txt", dir_dados);
  snprintf(arq_ajustes, sizeof arq_ajustes, "%s/ajustes.txt", dir_dados);
  le_ajustes();
  sons_orquestra(orquestra);
  if (na_janela || roteiro) cheia = false;
  if (sem_gravar) gravar = false;
  if (original) menu_moderno = false;

  rom_limpa = dado_rom ? tenta_rom(dado_rom) : acha_rom();
  if (!rom_limpa) {
    const char* m = "Não achei a ROM do Final Fantasy III (Super Nintendo, USA 1.0, .sfc).\n\n"
      "O jogo não vem neste programa: use a cópia do seu cartucho. Deixe o arquivo na pasta deste programa, ou arraste-o para cima do programa.";
    fprintf(stderr, "%s\n", m);
    if (roteiro) return 1;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "The Magitek Project", m, NULL);
#ifdef _WIN32
    char c[1024];
    while (!rom_limpa && escolhe_rom(c, sizeof c)) {
      rom_limpa = tenta_rom(c);
      if (rom_limpa) lembra_rom(c);
      else SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The Magitek Project", "Este arquivo não é a versão que o programa usa: Final Fantasy III, Super Nintendo, USA 1.0, com 3 MB (CRC32 A27F1C7A).", NULL);
    }
#endif
  }
  if (!rom_limpa) {
    return 1;
  }
  if (dado_save) {
    long n;
    uint8_t* s = le_arquivo(dado_save, &n);
    if (!s || n != 8192) { fprintf(stderr, "%s não é um save de Final Fantasy VI (.srm de 8192 bytes)\n", dado_save); return 1; }
    long v;
    uint8_t* velho = le_arquivo(arq_save, &v);
    if (velho && (v != n || memcmp(velho, s, 8192))) { /* nunca perder o save que ja estava la */
      char c[1100];
      snprintf(c, sizeof c, "%s.antes-%lld", arq_save, (long long)SDL_GetPerformanceCounter());
      if (!grava_arquivo(c, velho, (int)v)) { fprintf(stderr, "não consegui guardar o save anterior\n"); return 1; }
      printf("Save anterior guardado em %s\n", c);
    }
    free(velho);
    if (!grava_arquivo(arq_save, s, 8192)) { fprintf(stderr, "não consegui gravar em %s\n", arq_save); return 1; }
    free(s);
  }

  SDL_Window* j = janela = SDL_CreateWindow("The Magitek Project", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, larg, alt,
    SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (cheia ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) | (roteiro ? SDL_WINDOW_HIDDEN : 0));
  SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl"); /* os mapas refeitos (sala3d.c) pedem OpenGL, e no Windows a SDL escolheria Direct3D; sem OpenGL, ela usa outro */
  SDL_Renderer* r = j ? SDL_CreateRenderer(j, -1, SDL_RENDERER_TARGETTEXTURE | (roteiro && !na_placa ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC)) : NULL;
  if (j && !r && !roteiro) r = SDL_CreateRenderer(j, -1, SDL_RENDERER_TARGETTEXTURE | SDL_RENDERER_ACCELERATED);
  if (j && !r) r = SDL_CreateRenderer(j, -1, SDL_RENDERER_SOFTWARE);
  if (!r || !tela_inicia(r, na_placa)) {
    char m[300];
    snprintf(m, sizeof m, "Não consegui abrir o vídeo: %s", SDL_GetError());
    fprintf(stderr, "%s\n", m);
    if (!roteiro) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The Magitek Project", m, NULL);
    return 1;
  }
  mods_recusa = motor_c_troca_codigo;
  le_mods();
  long n_escolhas;
  uint8_t* escolhas = le_arquivo(arq_mods, &n_escolhas);
  if (escolhas) {
    char* s = calloc((size_t)n_escolhas + 1, 1);
    if (s) { memcpy(s, escolhas, (size_t)n_escolhas); mods_escolhe(s); free(s); }
    free(escolhas);
  }
  if (quais_mods) mods_escolhe(quais_mods);
  else if (!roteiro || pelo_inicio) estreia_idioma();
  confere_mods();
  for (int i = 0; i < mods_recusados; i++) fprintf(stderr, "mod recusado: %s\n", mods_recusado[i]);
  inicio_prepara(rom_limpa, ROM_TAM, dir_dados);
  if (pelo_inicio || !(roteiro || direto || dado_estado)) vai_ao_inicio();
  else {
    if (!liga()) { fprintf(stderr, "o programa não aceitou a ROM\n"); return 1; }
    for (int i = 0; i < mods_n; i++) if (mods[i].erro[0]) fprintf(stderr, "mod fora do jogo: %s: %s\n", mods[i].nome, mods[i].erro);
  }
  if (dado_estado && !carrega_estado(dado_estado)) { fprintf(stderr, "%s não é um estado válido\n", dado_estado); return 1; }

  int erro = 0;
  chamado_ensaio = roteiro != NULL;
  if (roteiro) erro = roda_roteiro(r, roteiro);
  else {
    SDL_AudioSpec quero = { .freq = TAXA, .format = AUDIO_S16SYS, .channels = 2, .samples = 512 };
    SDL_AudioDeviceID som = SDL_OpenAudioDevice(NULL, 0, &quero, NULL, 0);
    if (som) { SDL_PauseAudioDevice(som, 0); linha_abre(som); } else fprintf(stderr, "sem som: %s\n", SDL_GetError());
    SDL_ShowCursor(cheia ? SDL_DISABLE : SDL_ENABLE);
    for (int i = 0; i < SDL_NumJoysticks() && !controle; i++) if (SDL_IsGameController(i)) controle = SDL_GameControllerOpen(i);
    double freq = (double)SDL_GetPerformanceFrequency(), devido = 0;
    RitmoSom ritmo = { 0 };
    Uint64 ultimo = SDL_GetPerformanceCounter();
    bool placa;
    const char* quem = tela_placa(&placa);
    printf("Vídeo: %s\n", quem);
    if (!placa) { snprintf(recado, sizeof recado, "Sem placa de vídeo: o processador desenha tudo, e pode engasgar (F7 mostra)"); recado_t = 600; }
    while (!sair) {
      SDL_Event e;
      while (SDL_PollEvent(&e)) {
        evento(&e);
      }
      if (sair) break;
      Uint64 agora = SDL_GetPerformanceCounter();
      int n = ritmo_quadros(&devido, (double)(agora - ultimo) / freq);
      ultimo = agora;
      bool depressa = SDL_GetKeyboardState(NULL)[SDL_SCANCODE_TAB] && !no_inicio && !chamado_aberto();
      if (depressa) { n = 4; devido = 0; }
      if (!n) { SDL_Delay(1); continue; }
      uint32_t b = le_botoes(!chamado_aberto());
      if (volta) { b |= B_B; volta = false; }
      for (int i = 0; i < n && !sair; i++) {
        bool era = no_inicio;
        um_quadro(b);
        sons_quadro();
        if (era != no_inicio && som) { SDL_ClearQueuedAudio(som); ritmo.parou = 1; }
        if (!no_inicio) continue; /* o som da partida e da linha; o do menu inicial sai daqui */
        /* o tamanho de cada bloco compensa a diferenca entre os relogios do som e do video */
        int fila = som ? (int)(SDL_GetQueuedAudioSize(som) / 4) : 0;
        int16_t a[1024 * 2];
        static const int16_t silencio[SOM_MAIOR * 2];
        Situacao s = situacao();
        int calado, quer = ritmo_som(&ritmo, fila, n - 1 - i, &calado);
        if (!inicio_som(a, quer, TAXA, &s)) { ritmo.parou = 1; continue; }
        if (!som) continue;
        SDL_QueueAudio(som, silencio, (Uint32)calado * 4);
        SDL_QueueAudio(som, a, (Uint32)quer * 4);
      }
      for (int i = n; !no_inicio && i < menu_pressa() * n; i++) um_quadro(b); /* a transferencia de conjunto passa por varias telas */
      linha_quadro(jogo && !no_inicio && !pausa_aberta(), n);
      Uint64 meio = SDL_GetPerformanceCounter();
      desenha();
      soma_custo(meio - agora, SDL_GetPerformanceCounter() - meio, n, ritmo.secou + linha_faltas());
      SDL_RenderPresent(r);
      if (no_inicio && !pintura) inicio_adianta(10);
    }
    linha_fecha();
    if (som) SDL_CloseAudioDevice(som);
  }
  if (jogo) {
    confere_save();
    uint8_t s[8192];
    memcpy(s, jogo->save, 8192);
    gravador_fecha(s, 8192); /* nao faz nada se nenhuma partida foi gravada */
  }
  SDL_DestroyRenderer(r);
  SDL_DestroyWindow(j);
  SDL_Quit();
  return erro ? 1 : 0;
}
