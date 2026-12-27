/* Projeto Magitek: Final Fantasy VI com menu moderno.
 * Roda a ROM do proprio jogador (Final Fantasy III, SNES USA 1.0) no LakeSnes. Nada do jogo vem neste programa. */
#include <SDL.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "batalha.h"
#include "dados.h"
#include "gravador.h"
#include "menu.h"
#include "nucleo.h"
#include "tela.h"

#define ROM_TAM 3145728
#define ROM_CRC 0xA27F1C7Au
#define TAXA 48000
#define QUADROS_POR_SEGUNDO 60.0988

static char dir_dados[900], arq_save[1000], arq_estado[1000], dir_grav[1000];
static Snes *jogo, *cenario;
static uint8_t* rom_dados;
static uint8_t save_visto[8192];
static char recado[120];
static int recado_t;
static bool gravar = true;

static void diz(const char* s) { snprintf(recado, sizeof recado, "%s", s); recado_t = 180; }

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
  return ok && !rename(t, c);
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
    if (e->d_name[0] == '.') continue;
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

static uint8_t* acha_rom(void) {
  char lembrete[1000], c[1024] = "";
  snprintf(lembrete, sizeof lembrete, "%s/rom.txt", dir_dados);
  uint8_t* d = NULL;
  FILE* f = fopen(lembrete, "r");
  if (f) { if (fgets(c, sizeof c, f)) { c[strcspn(c, "\n")] = 0; d = tenta_rom(c); } fclose(f); }
  if (d) return d;
  char* aqui = SDL_GetBasePath();
  if (aqui) { d = procura_rom(aqui, 1, c, sizeof c); SDL_free(aqui); }
  const char* casa = getenv("HOME");
  if (!d && casa) d = procura_rom(casa, 4, c, sizeof c);
  if (d && (f = fopen(lembrete, "w"))) { fprintf(f, "%s\n", c); fclose(f); }
  return d;
}

/* ---- jogo ---- */

static bool liga(void) {
  /* o cenario primeiro: a tabela de tempos do LakeSnes e uma so, e quem tem de sair certo e o jogo */
  if (!cenario) cenario = nucleo_cria(rom_dados, ROM_TAM);
  if (jogo) snes_free(jogo);
  jogo = nucleo_cria(rom_dados, ROM_TAM);
  if (!jogo || !cenario) return false;
  long n;
  uint8_t* s = le_arquivo(arq_save, &n);
  if (s && (n != 8192 || !snes_loadBattery(jogo, s, 8192))) { free(s); s = NULL; }
  snes_saveBattery(jogo, save_visto);
  ram = jogo->ram;
  menu_inicia(jogo, cenario);
  if (gravar) gravador_trecho(dir_grav, s ? "srm" : NULL, s, 8192);
  free(s);
  return true;
}

static void confere_save(void) {
  uint8_t s[8192];
  if (snes_saveBattery(jogo, NULL) != 8192) return;
  snes_saveBattery(jogo, s);
  if (!memcmp(s, save_visto, 8192)) return;
  if (grava_arquivo(arq_save, s, 8192)) memcpy(save_visto, s, 8192);
  else diz("Não consegui gravar o save no disco");
}

static bool carrega_estado(const char* c) {
  long n;
  uint8_t* d = le_arquivo(c, &n);
  bool ok = d && nucleo_carrega_estado(jogo, d, (int)n);
  if (ok) {
    menu_esquece();
    if (gravar) gravador_trecho(dir_grav, "state", d, (int)n);
  }
  free(d);
  return ok;
}

static void salva_estado(void) {
  int n;
  uint8_t* d = nucleo_salva_estado(jogo, &n);
  diz(d && grava_arquivo(arq_estado, d, n) ? "Ponto guardado (F9 volta para ele)" : "Não consegui guardar o ponto");
  free(d);
}

/* ---- controles ---- */

static SDL_GameController* controle;

static uint32_t le_botoes(void) {
  static const struct { SDL_Scancode t; uint32_t b; } tecla[] = { /* as mesmas da Bancada */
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
  if (!(k[SDL_SCANCODE_LALT] || k[SDL_SCANCODE_RALT] || k[SDL_SCANCODE_LCTRL]))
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

static void um_quadro(uint32_t jogador) {
  uint32_t b = menu_botoes(jogador);
  if (gravar) gravador_quadro(b);
  menu_depois(nucleo_quadro(jogo, b));
  batalha_depois(jogo);
  static int conta;
  if (++conta % 30 == 0) confere_save();
}

static void desenha_recado(void) {
  if (recado_t > 0) {
    recado_t--;
    float l = texto_largura(CORPO, 19, recado) + 36, op = recado_t < 20 ? recado_t / 20.0f : 1;
    caixa(tela_l / 2 - l / 2, 24, l, 34, alfa(0xd0101230u, op));
    caixa(tela_l / 2 - l / 2, 57, l, 1, alfa(LATAO, op));
    escreve(CORPO, 19, tela_l / 2, 30, CENTRO, alfa(CREME, op), recado);
  }
}

static void desenha(void) {
  nucleo_imagem(jogo, imagem);
  const uint32_t* fundo = menu_cenario();
  tela_comeca();
  if (batalha_ativa()) {
    arena_atualiza();
    arena_desenha();
    batalha_desenha(imagem);
    desenha_recado();
    return;
  }
  mundo_atualiza(fundo ? fundo : imagem);
  /* nas telas proprias do jogo (loja, menu original) a mao do cursor usa a borda dos lados */
  mundo_desenha(menu_abertura(), !menu_cenario() && ram[0x1500] == 0x5c && ram[0x1503] == 0xc3);
  menu_desenha(imagem);
  desenha_recado();
}

static bool foto(SDL_Renderer* r, const char* c) {
  int l, a;
  SDL_GetRendererOutputSize(r, &l, &a);
  SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, l, a, 32, SDL_PIXELFORMAT_ARGB8888);
  bool ok = s && !SDL_RenderReadPixels(r, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch) && !SDL_SaveBMP(s, c);
  SDL_FreeSurface(s);
  return ok;
}

/* Roteiro de teste, uma ordem por linha: "N BOTAO BOTAO" segura por N quadros; "foto ARQUIVO.bmp"; "wram ARQUIVO"; "mede". */
static int roda_roteiro(SDL_Renderer* r, const char* c) {
  static const char* nome[12] = { "B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R" };
  FILE* f = fopen(c, "r");
  if (!f) { fprintf(stderr, "roteiro: %s nao abre\n", c); return 1; }
  char linha[1100];
  int erros = 0;
  while (fgets(linha, sizeof linha, f)) {
    linha[strcspn(linha, "\n")] = 0;
    if (!linha[0] || linha[0] == '#') continue;
    if (!strncmp(linha, "foto ", 5)) { for (int i = 0; i < 24; i++) desenha(); /* assenta as animacoes */ if (!foto(r, linha + 5)) { fprintf(stderr, "foto: %s\n", SDL_GetError()); erros++; } continue; }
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
    if (!strcmp(linha, "texto")) { bat_mostra(); continue; }
    if (!strncmp(linha, "poe ", 4)) { /* so nos testes: escreve na memoria do jogo, "poe ENDERECO BYTES" em hexadecimal */
      char* q = linha + 4;
      unsigned long e = strtoul(q, &q, 16);
      while (*q) { char* f0 = q; unsigned long v = strtoul(q, &q, 16); if (q == f0) break; jogo->ram[e++ & 0x1ffff] = (uint8_t)v; }
      continue;
    }
    if (!strncmp(linha, "wram ", 5)) { if (!grava_arquivo(linha + 5, ram, 0x20000)) erros++; continue; }
    uint32_t b = 0;
    char* p = strtok(linha, " ");
    int n = atoi(p);
    while ((p = strtok(NULL, " "))) for (int i = 0; i < 12; i++) if (!strcmp(p, nome[i])) b |= 1u << i;
    while (n-- > 0) um_quadro(b);
  }
  fclose(f);
  printf("roteiro terminou: modulo=%02x estado=%02x\n", ram[0x1503], ram[0x26]);
  return erros;
}

static void ajuda_uso(void) {
  puts("magitek [ROM.sfc] [--save X.srm] [--estado X.state] [--janela] [--sem-gravar] [--menu-original]\n"
       "Sem a ROM, procura Final Fantasy III (USA 1.0) na sua pasta pessoal.");
}

int main(int argc, char** argv) {
  const char *dado_rom = NULL, *dado_save = NULL, *dado_estado = NULL, *roteiro = NULL, *pasta = NULL;
  bool cheia = true;
  int larg = 1280, alt = 720;
  for (int i = 1; i < argc; i++) {
    const char* a = argv[i];
    if (!strcmp(a, "--save") && i + 1 < argc) dado_save = argv[++i];
    else if (!strcmp(a, "--estado") && i + 1 < argc) dado_estado = argv[++i];
    else if (!strcmp(a, "--roteiro") && i + 1 < argc) roteiro = argv[++i];
    else if (!strcmp(a, "--dados") && i + 1 < argc) pasta = argv[++i];
    else if (!strcmp(a, "--tamanho") && i + 1 < argc) { if (sscanf(argv[++i], "%dx%d", &larg, &alt) != 2) { ajuda_uso(); return 2; } }
    else if (!strcmp(a, "--janela")) cheia = false;
    else if (!strcmp(a, "--sem-gravar")) gravar = false;
    else if (!strcmp(a, "--menu-original")) menu_moderno = false;
    else if (a[0] == '-') { ajuda_uso(); return 2; }
    else dado_rom = a;
  }
  if (roteiro) cheia = false;
  SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0");
  if (SDL_Init(SDL_INIT_VIDEO | (roteiro ? 0 : SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER))) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }

  if (pasta) snprintf(dir_dados, sizeof dir_dados, "%s", pasta);
  else {
    char* p = SDL_GetPrefPath("PrimorLabs", "Magitek"); /* ~/.local/share/PrimorLabs/Magitek/ */
    snprintf(dir_dados, sizeof dir_dados, "%s", p ? p : ".");
    SDL_free(p);
  }
  size_t t = strlen(dir_dados);
  if (t > 1 && dir_dados[t - 1] == '/') dir_dados[t - 1] = 0;
  mkdir(dir_dados, 0755);
  snprintf(arq_save, sizeof arq_save, "%s/ff6.srm", dir_dados);
  snprintf(arq_estado, sizeof arq_estado, "%s/ponto.state", dir_dados);
  snprintf(dir_grav, sizeof dir_grav, "%s/gravacoes", dir_dados);

  rom_dados = dado_rom ? tenta_rom(dado_rom) : acha_rom();
  if (!rom_dados) {
    const char* m = "Não achei a ROM do Final Fantasy III (USA 1.0, .sfc).\n\nColoque-a na pasta deste programa ou informe o caminho:\n./magitek caminho/da/rom.sfc";
    fprintf(stderr, "%s\n", m);
    if (!roteiro) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Projeto Magitek", m, NULL);
    return 1;
  }
  rom = rom_dados;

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

  SDL_Window* j = SDL_CreateWindow("Final Fantasy VI · Projeto Magitek", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, larg, alt,
    SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (cheia ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) | (roteiro ? SDL_WINDOW_HIDDEN : 0));
  SDL_Renderer* r = j ? SDL_CreateRenderer(j, -1, SDL_RENDERER_TARGETTEXTURE | (roteiro ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_ACCELERATED)) : NULL;
  if (j && !r) r = SDL_CreateRenderer(j, -1, SDL_RENDERER_SOFTWARE);
  if (!r || !tela_inicia(r)) { fprintf(stderr, "vídeo: %s\n", SDL_GetError()); return 1; }
  if (!liga()) { fprintf(stderr, "o emulador não aceitou a ROM\n"); return 1; }
  if (dado_estado && !carrega_estado(dado_estado)) { fprintf(stderr, "%s não é um estado válido\n", dado_estado); return 1; }

  int erro = 0;
  if (roteiro) erro = roda_roteiro(r, roteiro);
  else {
    SDL_AudioSpec quero = { .freq = TAXA, .format = AUDIO_S16SYS, .channels = 2, .samples = 512 };
    SDL_AudioDeviceID som = SDL_OpenAudioDevice(NULL, 0, &quero, NULL, 0);
    if (som) SDL_PauseAudioDevice(som, 0); else fprintf(stderr, "sem som: %s\n", SDL_GetError());
    SDL_ShowCursor(cheia ? SDL_DISABLE : SDL_ENABLE);
    for (int i = 0; i < SDL_NumJoysticks() && !controle; i++) if (SDL_IsGameController(i)) controle = SDL_GameControllerOpen(i);
    diz("S (ou botão de cima do controle) abre o menu");
    double freq = (double)SDL_GetPerformanceFrequency(), devido = 0;
    Uint64 ultimo = SDL_GetPerformanceCounter();
    bool roda = true;
    while (roda) {
      SDL_Event e;
      while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) roda = false;
        else if (e.type == SDL_CONTROLLERDEVICEADDED && !controle) controle = SDL_GameControllerOpen(e.cdevice.which);
        else if (e.type == SDL_CONTROLLERDEVICEREMOVED && controle && e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controle))) {
          SDL_GameControllerClose(controle); controle = NULL;
        } else if (e.type == SDL_DROPFILE) {
          diz(carrega_estado(e.drop.file) ? "Estado carregado" : "Só aceito estados (.state) aqui; para um save, use --save");
          SDL_free(e.drop.file);
        } else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
          SDL_Keycode k = e.key.keysym.sym;
          bool ctrl = e.key.keysym.mod & KMOD_CTRL, alt_ = e.key.keysym.mod & KMOD_ALT;
          if (k == SDLK_F11 || (k == SDLK_RETURN && alt_) || (k == SDLK_ESCAPE && cheia)) {
            cheia = !cheia;
            SDL_SetWindowFullscreen(j, cheia ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
            SDL_ShowCursor(cheia ? SDL_DISABLE : SDL_ENABLE);
          } else if (k == SDLK_q && ctrl) roda = false;
          else if (k == SDLK_r && ctrl) { confere_save(); if (!liga()) roda = false; }
          else if (k == SDLK_F5) salva_estado();
          else if (k == SDLK_F9) diz(carrega_estado(arq_estado) ? "De volta ao ponto guardado" : "Nenhum ponto guardado ainda (F5 guarda)");
          else if (k == SDLK_F10) { menu_moderno = !menu_moderno; diz(menu_moderno ? "Interface moderna" : "Interface original (menu aberto muda ao reabrir)"); }
        }
      }
      if (!roda) break;
      Uint64 agora = SDL_GetPerformanceCounter();
      devido += (double)(agora - ultimo) / freq * QUADROS_POR_SEGUNDO;
      ultimo = agora;
      bool depressa = SDL_GetKeyboardState(NULL)[SDL_SCANCODE_TAB];
      if (devido > 4) devido = 4; /* a janela ficou parada: nao tentar recuperar */
      int n = depressa ? 4 : (int)devido;
      if (!n) { SDL_Delay(1); continue; }
      uint32_t b = le_botoes();
      for (int i = 0; i < n; i++) {
        um_quadro(b);
        /* o tamanho de cada bloco compensa a diferenca entre os relogios do som e do video */
        int fila = som ? (int)(SDL_GetQueuedAudioSize(som) / 4) : 0, quer = (int)(TAXA / QUADROS_POR_SEGUNDO) + (fila < 1800 ? 4 : fila > 3200 ? -4 : 0);
        int16_t a[1024 * 2];
        snes_setSamples(jogo, a, quer);
        if (som && fila < 6000) SDL_QueueAudio(som, a, (Uint32)quer * 4);
      }
      for (int i = n; i < menu_pressa() * n; i++) um_quadro(b); /* a transferencia de conjunto passa por varias telas */
      devido = depressa ? 0 : devido - n;
      desenha();
      SDL_RenderPresent(r);
    }
    if (som) SDL_CloseAudioDevice(som);
  }
  confere_save();
  if (gravar) { uint8_t s[8192]; snes_saveBattery(jogo, s); gravador_fecha(s, 8192); }
  SDL_DestroyRenderer(r);
  SDL_DestroyWindow(j);
  SDL_Quit();
  return erro ? 1 : 0;
}
