#include "chip_som.h"

#include <math.h>
#include <string.h>

/* Os volumes e o ruido mudam quando a conta geral passa por certos pontos: a cada quantas amostras, e com que atraso. */
static const uint16_t cada[32] = { 0, 2048, 1536, 1280, 1024, 768, 640, 512, 384, 320, 256, 192, 160, 128, 96, 80, 64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1 };
static bool hora(const ChipSom* c, unsigned ritmo) {
  static const uint16_t atraso[3] = { 536, 0, 1040 };
  return ritmo && !((c->conta + atraso[ritmo % 3]) % cada[ritmo]);
}

static int prende16(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }
static int corta16(int v) { return (int16_t)v; }

/* A curva que liga uma amostra a outra: quatro pesos, conforme o lugar entre elas. */
static int16_t curva[512];
static void faz_curva(void) {
  const double pi = 3.14159265358979323846;
  double t[512];
  for (int n = 0; n < 512; n++) {
    double k = n + 0.5;
    t[511 - n] = sin(pi * k * 1.28 / 1024) * ((cos(pi * k * 2 / 1023) - 1) * 0.5 + (cos(pi * k * 4 / 1023) - 1) * 0.08 + 1) / k;
  }
  for (int n = 0; n < 128; n++) {
    const int q[4] = { n, n + 256, 511 - n, 255 - n };
    double soma = t[q[0]] + t[q[1]] + t[q[2]] + t[q[3]];
    for (int i = 0; i < 4; i++) curva[q[i]] = (int16_t)(t[q[i]] * 2048 / soma + 0.5);
  }
}

void chip_liga(ChipSom* c) {
  if (!curva[511]) faz_curva();
  memset(c, 0, sizeof *c);
  c->reg[0x7c] = 0xff;
  c->rom_inicial = c->par = c->mudo = c->parado = true;
  c->ruido = 0x4000;
}

/* ---- uma voz ---- */

/* abre mais quatro amostras do bloco; cada uma e a diferenca para o que as duas anteriores faziam esperar */
static void abre(const ChipSom* c, Voz* v) {
  int escala = v->cabeca >> 4, preve = v->cabeca >> 2 & 3;
  int a = v->pronta[(v->onde + 11) % 12] >> 1, b = v->pronta[(v->onde + 10) % 12] >> 1;
  for (int i = 0; i < 4; i++) {
    uint8_t dupla = c->ram[(uint16_t)(v->bloco + v->no_bloco + i / 2)];
    int s = i & 1 ? dupla & 15 : dupla >> 4;
    if (s > 7) s -= 16;
    s = escala <= 12 ? s * (1 << escala) >> 1 : s < 0 ? -4096 : 0;
    if (preve == 1) s += a + (-a >> 4);
    else if (preve == 2) s += 2 * a + (-3 * a >> 5) - b + (b >> 4);
    else if (preve == 3) s += 2 * a + (-13 * a >> 6) - b + (3 * b >> 4);
    v->pronta[v->onde + i] = (int16_t)(prende16(s) * 2);
    b = a;
    a = v->pronta[v->onde + i] >> 1;
  }
  v->onde = (uint8_t)((v->onde + 4) % 12);
}

static int entre(const Voz* v) {
  int p = (v->posicao >> 12) + v->onde, f = v->posicao >> 4 & 255;
  int s = (curva[255 - f] * v->pronta[p % 12] >> 11) + (curva[511 - f] * v->pronta[(p + 1) % 12] >> 11) + (curva[256 + f] * v->pronta[(p + 2) % 12] >> 11);
  return prende16(corta16(s) + (curva[f] * v->pronta[(p + 3) % 12] >> 11)) & ~1;
}

static void volume(const ChipSom* c, Voz* v) {
  int n = v->volume, ritmo = 31, cai = ((n - 1) >> 8) + 1;
  if (v->fase == SOLTANDO) n -= 8;
  else if (!v->por_ganho) {
    ritmo = v->ritmo[v->fase];
    if (v->fase == SUBINDO) n += ritmo == 31 ? 1024 : 32; else n -= cai;
  } else if (v->direto) n = v->fixo;
  else {
    ritmo = v->ritmo[3];
    switch (v->modo) { case 0: n -= 32; break; case 1: n -= cai; break; case 2: n += 32; break; default: n += v->bruto < 0x600 ? 32 : 8; }
  }
  if (v->fase == CAINDO && n >> 8 == (v->por_ganho ? v->patamar_ganho : v->patamar)) v->fase = SEGURANDO;
  v->bruto = (uint16_t)n;
  if (n < 0 || n > 0x7ff) {
    n = n < 0 ? 0 : 0x7ff;
    if (v->fase == SUBINDO) v->fase = CAINDO;
  }
  if (hora(c, (unsigned)ritmo)) v->volume = (uint16_t)n;
}

static void toca(ChipSom* c, int i) {
  Voz* v = &c->voz[i];
  int passo = v->passo;
  if (i && v->modula) passo += (c->voz[i - 1].saida >> 5) * passo >> 10;
  v->cabeca = c->ram[v->bloco];
  /* a ficha do instrumento: onde comeca, e para onde volta quando chega ao fim */
  uint16_t ficha = (uint16_t)(c->instrumentos + 4 * v->instrumento + (v->espera ? 0 : 2));
  uint16_t vai = (uint16_t)(c->ram[ficha] | c->ram[(uint16_t)(ficha + 1)] << 8);
  if (v->espera) {
    if (v->espera == 5) { v->bloco = vai; v->no_bloco = 1; v->onde = 0; v->cabeca = 0; }
    v->volume = 0;
    v->espera--;
    v->posicao = v->espera > 0 && v->espera < 4 ? 0x4000 : 0;
    passo = 0;
  }
  int s = ((v->ruido ? corta16(c->ruido * 2) : entre(v)) * v->volume >> 11) & ~1;
  if (c->parado || (v->cabeca & 3) == 1) { v->fase = SOLTANDO; v->volume = 0; }
  if (c->par) {
    if (v->desliga) v->fase = SOLTANDO;
    if (v->liga) { v->espera = 5; v->fase = SUBINDO; v->liga = false; c->reg[0x7c] &= (uint8_t)~(1 << i); }
  }
  if (!v->espera) volume(c, v);
  if (v->posicao >= 0x4000) {
    abre(c, v);
    if (v->no_bloco < 7) v->no_bloco += 2;
    else {
      v->no_bloco = 1;
      if (v->cabeca & 1) { v->bloco = vai; c->reg[0x7c] |= (uint8_t)(1 << i); } else v->bloco += 9;
    }
  }
  passo += v->posicao & 0x3fff;
  v->posicao = (uint16_t)((passo & 0xffff) > 0x7fff ? 0x7fff : passo);
  c->reg[i << 4 | 8] = (uint8_t)(v->volume >> 4);
  c->reg[i << 4 | 9] = (uint8_t)(s >> 8);
  v->saida = (int16_t)s;
  for (int k = 0; k < 2; k++) {
    int meu = s * v->lado[k] >> 7;
    c->mistura[k] = (int16_t)prende16(c->mistura[k] + meu);
    if (v->eco) c->para_eco[k] = (int16_t)prende16(c->para_eco[k] + meu);
  }
}

/* ---- o conjunto ---- */
static void ecoa(ChipSom* c) {
  uint16_t onde = (uint16_t)(c->eco_onde + c->eco_em);
  c->filtro_em = (c->filtro_em + 1) & 7;
  for (int k = 0; k < 2; k++) {
    uint8_t *a = &c->ram[(uint16_t)(onde + 2 * k)], *b = &c->ram[(uint16_t)(onde + 2 * k + 1)];
    int soma = 0;
    c->filtro_antes[k][c->filtro_em] = (int16_t)((int16_t)(*a | *b << 8) >> 1);
    for (int i = 0; i < 8; i++) {
      if (i == 7) soma = corta16(soma);
      soma += c->filtro_antes[k][(c->filtro_em + i + 1) & 7] * c->filtro[i] >> 6;
    }
    soma = prende16(soma) & ~1;
    c->mistura[k] = (int16_t)prende16((c->mistura[k] * c->geral[k] >> 7) + (soma * c->eco_geral[k] >> 7));
    int novo = prende16(c->para_eco[k] + corta16(soma * c->eco_volta >> 7)) & ~1;
    if (c->eco_escreve) { *a = (uint8_t)novo; *b = (uint8_t)(novo >> 8); }
  }
  if (!c->eco_em) c->eco_tamanho = c->eco_pedido;
  c->eco_em += 4;
  if (c->eco_em >= c->eco_tamanho) c->eco_em = 0;
}

static void amostra(ChipSom* c) {
  c->mistura[0] = c->mistura[1] = c->para_eco[0] = c->para_eco[1] = 0;
  for (int i = 0; i < 8; i++) toca(c, i);
  ecoa(c);
  c->conta = c->conta ? c->conta - 1 : 30719;
  if (hora(c, c->ritmo_ruido)) c->ruido = (int16_t)((c->ruido >> 1 & 0x3fff) | ((c->ruido ^ c->ruido >> 1) & 1) << 14);
  c->par = !c->par;
  if (c->mudo) c->mistura[0] = c->mistura[1] = 0;
  memcpy(c->fila[c->fila_em++ % CHIP_GUARDADAS], c->mistura, sizeof c->mistura);
  c->novas++;
}

void chip_anda(ChipSom* c, unsigned n) {
  while (n) {
    if (!(c->ciclo & 31)) amostra(c);
    unsigned m = 32 - (unsigned)(c->ciclo & 31);
    if (m > n) m = n;
    for (int i = 0; i < 3; i++) { /* os relogios batem a cada 128 ciclos, e o terceiro a cada 16 */
      Relogio* r = &c->relogio[i];
      unsigned vai = m;
      while (vai) {
        if (!r->falta) {
          r->falta = i == 2 ? 16 : 128;
          if (r->ligado && ++r->conta == r->alvo) { r->conta = 0; r->batidas = (r->batidas + 1) & 15; }
        }
        unsigned d = vai < r->falta ? vai : r->falta;
        r->falta -= (uint8_t)d; vai -= d;
      }
    }
    c->ciclo += m; n -= m;
  }
}

void chip_registrador(ChipSom* c, uint8_t qual, uint8_t v) {
  int i = qual >> 4;
  Voz* z = &c->voz[i & 7];
  if (qual == 0x7c) v = 0; /* escrever apaga os avisos de fim */
  c->reg[qual] = v;
  switch (qual & 15) {
    case 0: case 1: z->lado[qual & 1] = (int8_t)v; return;
    case 2: z->passo = (uint16_t)((z->passo & 0x3f00) | v); return;
    case 3: z->passo = (uint16_t)((z->passo & 0xff) | (v & 0x3f) << 8); return;
    case 4: z->instrumento = v; return;
    case 5: z->ritmo[0] = (uint8_t)((v & 15) * 2 + 1); z->ritmo[1] = (uint8_t)((v >> 4 & 7) * 2 + 16); z->por_ganho = !(v & 0x80); return;
    case 6: z->ritmo[2] = v & 31; z->patamar = v >> 5; return;
    case 7: z->direto = !(v & 0x80); z->modo = v >> 5 & 3; z->ritmo[3] = v & 31; z->fixo = (uint16_t)((v & 127) * 16); z->patamar_ganho = v >> 5; return;
    case 15: c->filtro[i] = (int8_t)v; return;
  }
  switch (qual) {
    case 0x0c: case 0x1c: c->geral[i] = (int8_t)v; break;
    case 0x2c: case 0x3c: c->eco_geral[i - 2] = (int8_t)v; break;
    case 0x4c: for (int k = 0; k < 8; k++) c->voz[k].liga = v >> k & 1; break;
    case 0x5c: for (int k = 0; k < 8; k++) c->voz[k].desliga = v >> k & 1; break;
    case 0x6c: c->parado = v & 0x80; c->mudo = v & 0x40; c->eco_escreve = !(v & 0x20); c->ritmo_ruido = v & 31; break;
    case 0x0d: c->eco_volta = (int8_t)v; break;
    case 0x2d: for (int k = 0; k < 8; k++) c->voz[k].modula = v >> k & 1; break;
    case 0x3d: for (int k = 0; k < 8; k++) c->voz[k].ruido = v >> k & 1; break;
    case 0x4d: for (int k = 0; k < 8; k++) c->voz[k].eco = v >> k & 1; break;
    case 0x5d: c->instrumentos = (uint16_t)(v << 8); break;
    case 0x6d: c->eco_onde = (uint16_t)(v << 8); break;
    case 0x7d: c->eco_pedido = (uint16_t)((v & 15) << 11); break;
  }
}

uint8_t chip_le(ChipSom* c, uint16_t onde) {
  if (onde == 0xf2) return c->qual;
  if (onde == 0xf3) return c->reg[c->qual & 127];
  if (onde >= 0xf4 && onde <= 0xf9) return c->entra[onde - 0xf4];
  if (onde >= 0xfd && onde <= 0xff) { uint8_t n = c->relogio[onde - 0xfd].batidas; c->relogio[onde - 0xfd].batidas = 0; return n; }
  return onde >= 0xf0 && onde <= 0xfc ? 0 : c->ram[onde];
}

void chip_escreve(ChipSom* c, uint16_t onde, uint8_t v) {
  c->ram[onde] = v;
  if (onde < 0xf0 || onde > 0xff) return;
  if (onde == 0xf1) {
    for (int i = 0; i < 3; i++) {
      Relogio* r = &c->relogio[i];
      bool liga = v >> i & 1;
      if (liga && !r->ligado) r->conta = r->batidas = 0;
      r->ligado = liga;
    }
    if (v & 0x10) c->entra[0] = c->entra[1] = 0;
    if (v & 0x20) c->entra[2] = c->entra[3] = 0;
    c->rom_inicial = v & 0x80;
  }
  else if (onde == 0xf2) c->qual = v;
  else if (onde == 0xf3) { if (c->qual < 128) chip_registrador(c, c->qual, v); }
  else if (onde >= 0xf4 && onde <= 0xf7) c->sai[onde - 0xf4] = v;
  else if (onde == 0xf8 || onde == 0xf9) c->entra[onde - 0xf4] = v;
  else if (onde >= 0xfa && onde <= 0xfc) c->relogio[onde - 0xfa].alvo = v;
}

void chip_quadro(ChipSom* c) { c->fila_quadro = c->fila_em; }

void chip_entrega(ChipSom* c, int16_t* d, int n) {
  double passo = (double)c->novas / n, em = (double)c->fila_quadro - c->novas;
  c->novas = 0;
  for (int i = 0; i < n; i++, em += passo) memcpy(d + 2 * i, c->fila[(unsigned)(int)em % CHIP_GUARDADAS], 4);
}
