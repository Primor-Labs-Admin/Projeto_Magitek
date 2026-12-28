#include "console.h"

#include <stdlib.h>
#include <string.h>

/* ---- memoria ---- */
static uint8_t le(const Console* c, uint8_t banco, uint16_t onde) {
  if ((banco & 0xfe) == 0x7e) return c->ram[(banco & 1) << 16 | onde];
  banco &= 0x7f;
  if (banco < 0x40 && onde < 0x8000) return onde < 0x2000 ? c->ram[onde] : onde >= 0x6000 ? c->save[onde & 0x1fff] : 0;
  banco &= 0x3f;
  return c->rom[(banco < 0x30 ? banco : banco - 0x10) << 16 | onde];
}

static void anda_som(Console* c) {
  uint64_t ate = (uint64_t)((double)c->ciclos * ((32040 * 32) / (1364 * 262 * 60.0)));
  while (c->som.ciclo < ate) chip_anda(&c->som, c->programa_som ? c->programa_som(c->quem_som) : 32);
}

/* registradores de $2100 a $21FF, que as copias tambem alcancam */
static void escreve_b(Console* c, uint8_t reg, uint8_t v) {
  if (reg < 0x40) video_escreve(&c->video, reg, v, c->linha, c->apagando);
  else if (reg < 0x80) {
    anda_som(c);
    c->som.entra[reg & 3] = v;
    if (c->ouve_porta) c->ouve_porta(c->quem_porta, reg & 3, v);
  }
  else if (reg == 0x80) { c->ram[c->ram_em] = v; c->ram_em = (c->ram_em + 1) & 0x1ffff; }
  else if (reg == 0x81) c->ram_em = (c->ram_em & 0x1ff00) | v;
  else if (reg == 0x82) c->ram_em = (c->ram_em & 0x100ff) | (uint32_t)v << 8;
  else if (reg == 0x83) c->ram_em = (c->ram_em & 0xffff) | (uint32_t)(v & 1) << 16;
}

uint8_t console_porta(Console* c, unsigned qual) { anda_som(c); return c->som.sai[qual & 3]; }

/* ---- o tempo ---- */
static void comeca_apagar(Console* c) {
  anda_som(c);
  chip_quadro(&c->som);
  video_apaga(&c->video);
  c->apagando = true;
  if (!(c->avisos & 1)) return;
  c->lendo = 4224 - 2;
  c->controle = 0;
  for (int i = 0; i < 16; i++) c->controle |= (uint16_t)((c->botoes >> i & 1) << (15 - i));
}

static void fim_da_linha(Console* c) {
  c->proximo = 16;
  c->x = 0;
  if (++c->linha == 262) {
    c->linha = 0; c->quadros++;
    c->apagando = false;
    c->video.mosaico_linha = 1;
    c->quadro_par = !c->quadro_par;
  } else if (c->linha == PRIMEIRA_APAGADA) comeca_apagar(c);
  if ((c->avisos & 0x30) == 0x20 && c->linha == c->para_linha) c->parou = true;
}

static void corre(Console* c, unsigned n) {
  if (c->x < 536 && c->x + n >= 536) n += 40; /* a maquina para para refrescar a memoria */
  while (n) {
    unsigned d = c->proximo - c->x;
    if (d > n) d = n;
    c->ciclos += d; c->x += (uint16_t)d; n -= d;
    c->lendo = c->lendo > d ? (uint16_t)(c->lendo - d) : 0;
    if (c->x != c->proximo) return;
    if (c->x == 16) { c->proximo = 512; if (!c->linha) c->pede_tabelas = true; }
    else if (c->x == 512) { c->proximo = 1104; if (!c->apagando && c->linha && c->desenha) c->desenha(c, c->linha); }
    else if (c->x == 1104) { c->proximo = c->linha == 240 && !c->quadro_par ? 1360 : 1364; if (!c->apagando) c->pede_linha = true; }
    else fim_da_linha(c);
  }
}

/* ---- copias ---- */
static const uint8_t salto[8][4] = { { 0, 0, 0, 0 }, { 0, 1, 0, 1 }, { 0, 0, 0, 0 }, { 0, 0, 1, 1 }, { 0, 1, 2, 3 }, { 0, 1, 0, 1 }, { 0, 0, 0, 0 }, { 0, 0, 1, 1 } };
static const uint8_t bytes[8] = { 1, 2, 2, 4, 4, 4, 2, 4 };

/* As copias andam de 8 em 8 ciclos: acerta o passo antes e volta ao do motor depois. */
static uint64_t acerta(Console* c) { uint64_t era = c->ciclos; corre(c, 8 - (unsigned)(c->ciclos & 7)); return era; }
static void desacerta(Console* c, uint64_t era) { corre(c, 6 - (unsigned)((c->ciclos - era) % 6)); }

static uint8_t da_tabela(Console* c, Canal* k) { corre(c, 8); return le(c, k->banco, k->tabela++); }

/* no alto da tela: cada canal volta ao comeco da tabela dele */
static void tabelas(Console* c, bool so) {
  bool ha = false;
  c->pede_tabelas = false;
  for (int i = 0; i < 8; i++) { ha |= c->canal[i].por_linha; c->canal[i].manda = c->canal[i].acabou = false; }
  if (!ha) return;
  uint64_t era = so ? acerta(c) : 0;
  corre(c, 8);
  for (int i = 0; i < 8; i++) {
    Canal* k = &c->canal[i];
    if (!k->por_linha) continue;
    k->copia = false;
    k->tabela = k->de;
    k->conta = da_tabela(c, k);
    k->acabou = !k->conta;
    if (k->ponteiros) { k->tamanho = da_tabela(c, k); k->tamanho |= (uint16_t)(da_tabela(c, k) << 8); }
    k->manda = true;
  }
  if (so) desacerta(c, era);
}

/* no fim de cada linha: um pouco de cada canal, para a linha seguinte sair diferente */
static void copia_linha(Console* c, bool so) {
  bool ha = false;
  int ultimo = 0;
  c->pede_linha = false;
  for (int i = 0; i < 8; i++) if (c->canal[i].por_linha) { ha = true; if (!c->canal[i].acabou) ultimo = i; }
  if (!ha) return;
  uint64_t era = so ? acerta(c) : 0;
  corre(c, 8);
  for (int i = 0; i < 8; i++) {
    Canal* k = &c->canal[i];
    if (!k->por_linha) continue;
    k->copia = false;
    if (k->acabou || !k->manda) continue;
    for (int j = 0; j < bytes[k->modo]; j++) {
      corre(c, 8);
      uint8_t v = k->ponteiros ? le(c, k->banco_dados, k->tamanho++) : le(c, k->banco, k->tabela++);
      escreve_b(c, (uint8_t)(k->destino + salto[k->modo][j]), v);
    }
  }
  for (int i = 0; i < 8; i++) {
    Canal* k = &c->canal[i];
    if (!k->por_linha || k->acabou) continue;
    k->manda = --k->conta & 0x80;
    corre(c, 8);
    if (k->conta & 0x7f) continue;
    k->conta = le(c, k->banco, k->tabela++);
    if (k->ponteiros) {
      k->tamanho = !k->conta && i == ultimo ? 0 : da_tabela(c, k);
      k->tamanho |= (uint16_t)(da_tabela(c, k) << 8);
    }
    k->acabou = !k->conta;
    k->manda = true;
  }
  if (so) desacerta(c, era);
}

static void espera_copia(Console* c) {
  if (c->pede_tabelas) tabelas(c, false);
  if (c->pede_linha) copia_linha(c, false);
  corre(c, 8);
}

static void copia(Console* c) {
  uint64_t era = acerta(c);
  espera_copia(c);
  for (int i = 0; i < 8; i++) {
    Canal* k = &c->canal[i];
    if (!k->copia) continue;
    espera_copia(c);
    for (int j = 0; k->copia; j++) {
      espera_copia(c);
      uint8_t reg = (uint8_t)(k->destino + salto[k->modo][j & 3]);
      if (!k->ao_contrario) escreve_b(c, reg, le(c, k->banco, k->de));
      else if ((k->banco & 0xfe) == 0x7e) c->ram[(k->banco & 1) << 16 | k->de] = video_le(&c->video, reg); /* a agua do mapa-mundi, as cores do voo */
      if (!k->fixo) k->de += k->volta ? -1 : 1;
      if (!--k->tamanho) k->copia = false;
    }
  }
  desacerta(c, era);
}

void console_passa(Console* c) {
  if (c->copia != 2) {
    if (c->pede_tabelas) tabelas(c, true);
    if (c->pede_linha) copia_linha(c, true);
    if (c->copia) c->copia = 2;
  } else { copia(c); c->copia = 0; }
  corre(c, 6);
}

/* ---- registradores ---- */
static void baixo(uint16_t* r, uint8_t v) { *r = (uint16_t)((*r & 0xff00) | v); }
static void alto(uint16_t* r, uint8_t v) { *r = (uint16_t)((*r & 0xff) | v << 8); }

static void escreve_canal(Canal* k, unsigned reg, uint8_t v) {
  switch (reg) {
    case 0: k->modo = v & 7; k->fixo = v & 8; k->volta = v & 0x10; k->bit_solto = v & 0x20; k->ponteiros = v & 0x40; k->ao_contrario = v & 0x80; break;
    case 1: k->destino = v; break;
    case 2: baixo(&k->de, v); break;
    case 3: alto(&k->de, v); break;
    case 4: k->banco = v; break;
    case 5: baixo(&k->tamanho, v); break;
    case 6: alto(&k->tamanho, v); break;
    case 7: k->banco_dados = v; break;
    case 8: baixo(&k->tabela, v); break;
    case 9: alto(&k->tabela, v); break;
    case 10: k->conta = v; break;
    case 11: case 15: k->sobra = v; break;
  }
}

void console_escreve(Console* c, uint16_t reg, uint8_t v) {
  if (reg >= 0x2100 && reg < 0x2200) { escreve_b(c, (uint8_t)reg, v); return; }
  if (reg >= 0x4300 && reg < 0x4380) { escreve_canal(&c->canal[reg >> 4 & 7], reg & 15, v); return; }
  switch (reg) {
    case 0x4200: c->avisos = v; if (!(v & 1)) c->lendo = 0; if (!(v & 0x30)) c->parou = false; break;
    case 0x4207: c->para_x = (uint16_t)((c->para_x & 0x400) | v << 2); break;
    case 0x4208: c->para_x = (uint16_t)((c->para_x & 0x3fc) | (v & 1) << 10); break;
    case 0x4209: baixo(&c->para_linha, v); break;
    case 0x420a: alto(&c->para_linha, v & 1); break;
    case 0x420b: for (int i = 0; i < 8; i++) c->canal[i].copia = v >> i & 1; c->copia = v != 0; break;
    case 0x420c: for (int i = 0; i < 8; i++) c->canal[i].por_linha = v >> i & 1; break;
    case 0x420d: c->rapido = v & 1; break;
  }
}

/* ---- ligar ---- */
Console* console_cria(const uint8_t* rom, size_t n) {
  if (n != ROM_BYTES) return NULL;
  Console* c = calloc(1, sizeof *c);
  if (!c || !(c->rom = malloc(n))) { free(c); return NULL; }
  memcpy(c->rom, rom, n);
  console_liga(c);
  return c;
}

void console_solta(Console* c) { if (c) free(c->rom); free(c); }

void console_liga(Console* c) {
  video_liga(&c->video);
  chip_liga(&c->som);
  memset(c->ram, 0, sizeof c->ram);
  memset(c->imagem, 0, sizeof c->imagem);
  for (int i = 0; i < 8; i++) c->canal[i] = (Canal){ 0xff, 0xff, 0xff, 0xff, 7, 0xff, 0xffff, 0xffff, 0xffff, true, true, true, true, true, false, false, false, false };
  c->ram_em = 0; c->copia = 0; c->pede_tabelas = c->pede_linha = false;
  c->x = c->linha = 0; c->proximo = 16; c->ciclos = 0; c->quadros = 0;
  c->apagando = c->quadro_par = c->parou = c->rapido = false;
  c->avisos = 0; c->para_x = 0x1ff * 4; c->para_linha = 0x1ff;
  c->controle = c->lendo = 0;
  c->original = (Lugar_Original){ 0 };
}

/* ---- o arquivo de estado ---- */
typedef struct { uint8_t* d; const uint8_t* de; size_t i; } Arquivo; /* so um dos dois; nenhum: so conta */

static uint32_t passa(Arquivo* a, uint32_t v, int n) {
  uint32_t r = v;
  if (a->de) { r = 0; for (int k = 0; k < n; k++) r |= (uint32_t)a->de[a->i + (size_t)k] << 8 * k; }
  else if (a->d) for (int k = 0; k < n; k++) a->d[a->i + (size_t)k] = (uint8_t)(v >> 8 * k);
  a->i += (size_t)n;
  return r;
}
#define B(v) ((v) = passa(a, (v), 1) != 0)             /* sim ou nao */
#define N8(v) ((v) = (uint8_t)passa(a, (uint8_t)(v), 1))
#define I8(v) ((v) = (int8_t)passa(a, (uint8_t)(v), 1))
#define N16(v) ((v) = (uint16_t)passa(a, (uint16_t)(v), 2))
#define I16(v) ((v) = (int16_t)passa(a, (uint16_t)(v), 2))
#define N32(v) ((v) = passa(a, (v), 4))
#define BIT(v, b) ((v) = (uint8_t)(passa(a, ((v) & (b)) != 0, 1) ? (v) | (b) : (v) & ~(b)))
static void fixo(Arquivo* a, uint32_t v, int n) { (void)passa(a, v, n); } /* lugares do formato que aqui nao servem para nada */
static void n64(Arquivo* a, uint64_t* v) { uint32_t b = passa(a, (uint32_t)*v, 4), c = passa(a, (uint32_t)(*v >> 32), 4); *v = b | (uint64_t)c << 32; }
static void octetos(Arquivo* a, uint8_t* v, size_t n) { if (a->de) memcpy(v, a->de + a->i, n); else if (a->d) memcpy(a->d + a->i, v, n); a->i += n; }
static void pares(Arquivo* a, uint16_t* v, int n) { for (int i = 0; i < n; i++) N16(v[i]); }

static void f_maquina(Arquivo* a, Console* c) {
  bool nmi = c->apagando, na_linha = c->avisos & 0x20 && c->linha == c->para_linha;
  fixo(a, 0, 1); BIT(c->avisos, 0x10); BIT(c->avisos, 0x20); BIT(c->avisos, 0x80); B(nmi); B(na_linha);
  B(c->parou); B(c->apagando); BIT(c->avisos, 1); fixo(a, 1, 1); B(c->rapido);
  fixo(a, 0xff, 1); fixo(a, 0, 1);
  N16(c->x); N16(c->linha); N16(c->para_x); N16(c->para_linha);
  N16(c->controle); fixo(a, 0, 2); fixo(a, 0, 2); fixo(a, 0, 2);
  N16(c->lendo); fixo(a, 0xfe01, 2); fixo(a, 0xffff, 2); fixo(a, 0x101, 2);
  fixo(a, 0, 4); N32(c->ram_em); N32(c->quadros); N32(c->proximo);
  uint64_t acerto = c->ciclos;
  n64(a, &c->ciclos); n64(a, &acerto);
  octetos(a, c->ram, sizeof c->ram);
}

static void f_processador(Arquivo* a, Console* c) {
  for (int i = 0; i < 16; i++) { if (i == 12) B(c->original.espera_quadro); else fixo(a, i == 7, 1); }
  N8(c->original.banco); fixo(a, 0, 1);
  fixo(a, 0, 2); fixo(a, 0, 2); fixo(a, 0, 2); N16(c->original.pilha); N16(c->original.pc); fixo(a, 0, 2);
}

static void f_copias(Arquivo* a, Console* c) {
  B(c->pede_tabelas); B(c->pede_linha); N8(c->copia);
  for (Canal* k = c->canal; k < c->canal + 8; k++) {
    B(k->copia); B(k->por_linha); B(k->fixo); B(k->volta); B(k->ponteiros); B(k->ao_contrario); B(k->bit_solto); B(k->manda); B(k->acabou);
    N8(k->destino); N8(k->banco); N8(k->banco_dados); N8(k->conta); N8(k->sobra); N8(k->modo);
    N16(k->de); N16(k->tamanho); N16(k->tabela);
  }
}

static void f_video(Arquivo* a, Console* c) {
  Video* v = &c->video;
  B(v->vram_no_alto); B(v->cor_segunda); B(v->lista_no_fim); B(v->lista_no_fim_pedida); B(v->lista_segunda); B(v->lista_gira);
  fixo(a, 0, 1); fixo(a, 0, 1); BIT(v->extra[0], 2);
  B(v->giro_grande); B(v->giro_enche); B(v->giro_h); B(v->giro_v); BIT(v->extra[0], 0x40);
  B(v->soma_tela); B(v->tira); B(v->meia);
  for (int i = 0; i < 6; i++) BIT(v->soma, 1 << i);
  B(v->apagado); B(v->terceira_na_frente); B(c->quadro_par); BIT(v->extra[0], 8); BIT(v->extra[0], 4); fixo(a, 0, 1); BIT(v->extra[0], 1); fixo(a, 0, 1);
  B(v->extra[1]); fixo(a, 0, 1); fixo(a, 0, 1); fixo(a, 0, 1);
  N8(v->vram_dobra); N8(v->cor_em); N8(v->cor_antes); N8(v->lista_em); N8(v->lista_pedida); N8(v->lista_antes);
  N8(v->tamanho); N8(v->rolagem_antes[0]); N8(v->rolagem_antes[1]); N8(v->mosaico); N8(v->mosaico_linha); N8(v->giro_antes);
  for (int i = 0; i < 4; i++) N8(v->janela[i]);
  N8(v->apaga); N8(v->nao_soma);
  for (int i = 0; i < 3; i++) N8(v->cor_fixa[i]);
  N8(v->brilho); N8(v->modo); fixo(a, 0, 1); fixo(a, 0, 1);
  N16(v->vram_em); N16(v->vram_passo); N16(v->vram_lida); N16(v->figuras[0]); N16(v->figuras[1]); fixo(a, 0, 2); fixo(a, 0, 2);
  for (int i = 0; i < 8; i++) I16(v->giro[i]);
  fixo(a, 0, 4); fixo(a, 0, 4);
  for (Fundo* f = v->fundo; f < v->fundo + 4; f++) { B(f->largo); B(f->alto); B(f->grande); B(f->mosaico); N16(f->h); N16(f->v); N16(f->mapa); N16(f->letras); }
  for (int i = 0; i < 5; i++) { BIT(v->tela, 1 << i); BIT(v->outra, 1 << i); BIT(v->corta_tela, 1 << i); BIT(v->corta_outra, 1 << i); }
  for (int i = 0; i < 6; i++) { BIT(v->corte[i], 2); BIT(v->corte[i], 1); BIT(v->corte[i], 8); BIT(v->corte[i], 4); N8(v->logica[i]); }
  pares(a, v->vram, 0x8000); pares(a, v->cores, 256); pares(a, v->lista, 256); octetos(a, v->lista_alta, 32);
  for (int i = 0; i < 128; i++) fixo(a, 0, 4);
}

static void f_som(Arquivo* a, Console* c) {
  ChipSom* s = &c->som;
  B(s->rom_inicial); N8(s->qual); octetos(a, s->entra, 6); octetos(a, s->sai, 4); n64(a, &s->ciclo);
  for (Relogio* r = s->relogio; r < s->relogio + 3; r++) { B(r->ligado); N8(r->falta); N8(r->conta); N8(r->alvo); N8(r->batidas); }
  octetos(a, s->ram, sizeof s->ram);
  for (int i = 0; i < 10; i++) fixo(a, 0, 1); /* o processador de som */
  N8(c->original.som_a); N8(c->original.som_x); fixo(a, 0, 1); N8(c->original.som_pilha); fixo(a, 0, 1); fixo(a, 0, 1); fixo(a, 0, 1);
  N16(c->original.som_pc); fixo(a, 0, 2); fixo(a, 0, 2); fixo(a, 0, 2); fixo(a, 0, 4); fixo(a, 0, 4);
  B(s->par); B(s->mudo); B(s->parado); B(s->eco_escreve); N8(s->ritmo_ruido); N8(s->filtro_em);
  I8(s->geral[0]); I8(s->geral[1]); I8(s->eco_geral[0]); I8(s->eco_geral[1]); I8(s->eco_volta);
  for (int i = 0; i < 8; i++) I8(s->filtro[i]);
  N16(s->conta); N16(s->instrumentos); N16(s->eco_onde); s->eco_pedido = (uint16_t)(passa(a, s->eco_pedido / 4u, 2) * 4); N16(s->eco_tamanho); N16(s->eco_em);
  I16(s->mistura[0]); I16(s->mistura[1]); I16(s->para_eco[0]); I16(s->para_eco[1]); I16(s->ruido);
  for (int k = 0; k < 2; k++) for (int i = 0; i < 8; i++) I16(s->filtro_antes[k][i]);
  for (Voz* v = s->voz; v < s->voz + 8; v++) {
    B(v->modula); B(v->ruido); B(v->por_ganho); B(v->direto); B(v->liga); B(v->desliga); B(v->eco);
    N8(v->onde); N8(v->instrumento); N8(v->no_bloco); N8(v->cabeca); N8(v->espera);
    for (int i = 0; i < 4; i++) N8(v->ritmo[i]);
    N8(v->fase); N8(v->patamar); N8(v->patamar_ganho); N8(v->modo); I8(v->lado[0]); I8(v->lado[1]);
    N16(v->passo); N16(v->posicao); N16(v->bloco); N16(v->fixo); N16(v->bruto); N16(v->volume);
    for (int i = 0; i < 12; i++) I16(v->pronta[i]);
    I16(v->saida);
  }
  octetos(a, s->reg, sizeof s->reg);
}

static void f_tudo(Arquivo* a, Console* c) {
  f_maquina(a, c); f_processador(a, c); f_copias(a, c); f_video(a, c); f_som(a, c);
  fixo(a, 1, 1); fixo(a, 0, 1); N16(c->botoes); fixo(a, 0xffff, 2); /* o controle, e o segundo, que ninguem usa */
  fixo(a, 1, 1); fixo(a, 0, 1); fixo(a, 0, 2); fixo(a, 0xffff, 2);
  octetos(a, c->save, SAVE_BYTES);
}

/* marca, versao, tamanho; e o cartucho: tipo, ROM (contada como 4 MB) e save */
static void f_cabeca(Arquivo* a, uint32_t v[6]) { for (int i = 0; i < 6; i++) v[i] = passa(a, v[i], i == 3 ? 1 : 4); }

size_t console_guarda(Console* c, uint8_t* d) {
  Arquivo conta = { NULL, NULL, 21 }, a = { d, NULL, 0 };
  f_tudo(&conta, c);
  uint32_t v[6] = { 0x4653534c, 2, (uint32_t)conta.i, 2, 4 << 20, SAVE_BYTES };
  if (d) { f_cabeca(&a, v); f_tudo(&a, c); }
  return conta.i;
}

bool console_abre(Console* c, const uint8_t* d, size_t n) {
  Arquivo a = { NULL, d, 0 };
  uint32_t v[6] = { 0 };
  if (n != console_guarda(c, NULL)) return false;
  f_cabeca(&a, v);
  if (v[0] != 0x4653534c || v[1] != 2 || v[2] != n || v[3] != 2 || v[4] != 4 << 20 || v[5] != SAVE_BYTES) return false;
  f_tudo(&a, c);
  /* numeros que escolhem um lugar numa tabela: um arquivo estragado nao pode sair dela */
  c->ram_em &= 0x1ffff; c->video.vram_dobra &= 3; c->video.tamanho &= 7; c->som.filtro_em &= 7; c->som.ritmo_ruido &= 31;
  if (!c->video.mosaico || c->video.mosaico > 16) c->video.mosaico = 1;
  for (int i = 0; i < 8; i++) {
    Voz* z = &c->som.voz[i];
    c->canal[i].modo &= 7;
    if (z->onde > 8) z->onde = 0;
    z->fase &= 3; z->no_bloco &= 7;
    for (int k = 0; k < 4; k++) z->ritmo[k] &= 31;
  }
  if (c->proximo != 16 && c->proximo != 512 && c->proximo != 1104 && c->proximo != 1360 && c->proximo != 1364) { c->proximo = 16; c->x = 0; }
  if (c->x >= c->proximo) c->x = 0;
  if (c->linha > 261) c->linha = 0;
  return true;
}
