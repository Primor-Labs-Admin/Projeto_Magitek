/* Batalha na tela larga. Entra em imagem.c, depois de largo.c, e usa as mesmas contas de video.
 *
 * O jogo guarda o lugar de cada um e desenha quase tudo em sprites. A cada quadro, antes de desenhar, descobre-se de quem
 * e cada sprite; a equipe anda para um lado, os inimigos para o outro, e o que esta solto (magias, golpes, numeros) anda
 * com quem estiver perto. No meio do caminho o valor muda aos poucos, entao uma flecha atravessa a distancia nova.
 * Nada disso e escrito no jogo: ele continua lutando na arena de 256 colunas. */

int nucleo_afasta, nucleo_margem;
int nucleo_desvio[128];
int nucleo_lugar[10];

typedef struct { bool tem; int e, d, c, b, lado; } Ente; /* figura: colunas e a d, linhas c a b; lado: -1, 0 ou 1 */
static Ente ente[10];

enum { FILEIRAS = (ARENA_Y + ARENA_A + 7) / 8 + 1 }; /* fileiras de blocos de 8 linhas que a arena alcanca, desde a linha 0 */
typedef struct { int borda, ponta, desvio; uint32_t bloco; } Raio; /* borda: -1 ou 1, 0 se nao ha; ponta: coluna onde nasce; bloco: o da ponta */
typedef struct { int desvio, de; bool cheia, vazia; Raio raio[FILEIRAS]; uint32_t cheios[FILEIRAS]; } Efeito; /* camadas 0 e 2, das magias grandes; de: primeira das 256 colunas que valem */
static Efeito efeito[3];

static int com_sinal(int v) { return (int16_t)v; }
static int meio_de(const Ente* q) { return (q->e + q->d) / 2; }

/* Quanto anda um ponto da arena: o mesmo que a figura em cima dele; entre duas, a media, pesando mais a de perto. */
static int anda(int x, int y) {
  float soma = 0, peso = 0;
  for (int i = 0; i < 10; i++) {
    if (!ente[i].tem) continue;
    int folga = 2, dx = 0, dy = 0;
    if (x < ente[i].e - folga) dx = ente[i].e - folga - x; else if (x > ente[i].d + folga) dx = x - ente[i].d - folga;
    if (y < ente[i].c - 24) dy = ente[i].c - 24 - y; else if (y > ente[i].b + 8) dy = y - ente[i].b - 8;
    float w = 1 / (0.2f + (dx * dx + dy * dy) / 9.0f);
    soma += w * nucleo_lugar[i]; peso += w;
  }
  return peso > 0 ? (int)floorf(soma / peso + 0.5f) : 0;
}

static void acha_equipe(const uint8_t* w) {
  for (int i = 0; i < 4; i++) {
    int k = 32 * i, casa = com_sinal(par(w + 0x61b7 + k)), x = casa + com_sinal(par(w + 0x61c5 + k)) + com_sinal(par(w + 0x61d4 + k));
    int y = com_sinal(par(w + 0x61b9 + k)) + com_sinal(par(w + 0x61c7 + k)) + com_sinal(par(w + 0x61d2 + k));
    ente[i] = (Ente){ (w[0x201d] & w[0x61ac]) >> i & 1 && w[0x2eae + k] != 0xff, x, x + 16, y - 8, y + 24, casa < 96 ? -1 : casa > 152 ? 1 : 0 };
  }
}

static void acha_inimigos(const uint8_t* w, const uint8_t* rom) {
  for (int i = 0; i < 6; i++) {
    Ente q = { (w[0x201e] & w[0x61ab]) >> i & 1 && w[0x88b9 + i] && w[0x88b9 + i] <= 16, 9999, -9999, 9999, -9999, 0 };
    /* a lista de pecas de 32 x 32, conforme o lado para onde ele olha */
    int olha = ((w[0x80f3 + 2 * i] ^ w[0x617e + 2 * i]) & 3) << 2, p = par(rom + 0x20000 + par(rom + 0x2c466 + olha) + 2 * i);
    int x = com_sinal(par(w + 0x80c3 + 2 * i)), y = com_sinal(par(w + 0x80cf + 2 * i));
    for (int n = q.tem ? w[0x88b9 + i] : 0; n-- > 0; p = (p + 4) & 0xffff) {
      int px = x + (int8_t)w[p], py = y + (int8_t)w[(p + 1) & 0xffff];
      if (px < q.e) q.e = px;
      if (px + 32 > q.d) q.d = px + 32;
      if (py < q.c) q.c = py;
      if (py + 32 > q.b) q.b = py + 32;
    }
    ente[4 + i] = q;
  }
}

static void escolhe_lados(int formacao) {
  int equipe = 0;
  for (int i = 0; i < 4; i++) if (ente[i].tem) equipe += ente[i].lado;
  for (int i = 4; i < 10; i++) if (ente[i].tem)
    ente[i].lado = formacao == 3 ? 0 : equipe < 0 ? 1 : equipe > 0 ? -1 : meio_de(&ente[i]) < TELA_L / 2 ? -1 : 1;
  for (int i = 0; i < 10; i++) nucleo_lugar[i] = ente[i].tem ? ente[i].lado * nucleo_afasta : 0;
}

/* Quem corre ate o outro lado chega ao lugar novo do outro lado. */
static void acompanha_corrida(const uint8_t* w) {
  for (int i = 0; i < 4; i++) {
    if (!ente[i].tem) continue;
    int casa = com_sinal(par(w + 0x61b7 + 32 * i)), andou = ente[i].e - casa, perto = 9999, alvo = 0;
    if (abs(andou) <= 24) continue;
    for (int j = 4; j < 10; j++) {
      if (!ente[j].tem || (meio_de(&ente[j]) > casa) != (andou > 0)) continue;
      int d = andou > 0 ? ente[j].e - casa - 16 : casa - ente[j].d;
      if (d < perto) { perto = d; alvo = nucleo_lugar[j]; }
    }
    if (perto == 9999) continue;
    float t = perto <= 32 ? 1 : (float)(abs(andou) - 24) / (perto - 24);
    if (t > 1) t = 1;
    nucleo_lugar[i] = (int)floorf(nucleo_lugar[i] + (alvo - nucleo_lugar[i]) * t + 0.5f);
  }
}

typedef struct { int e, d, c, b; } Caixa;

static void peca_de(const uint8_t* w, int i, Caixa* c) {
  int alto = w[0x500 + i / 4] >> (i & 3) * 2, lado = alto & 2 ? 32 : 16, x = w[0x300 + 4 * i] | (alto & 1) << 8, y = w[0x301 + 4 * i];
  if (x >= 384) x -= 512;
  *c = (Caixa){ x, x + lado, y, y + lado };
}

static void junta(Caixa* a, Caixa b) { if (b.e < a->e) a->e = b.e; if (b.d > a->d) a->d = b.d; if (b.c < a->c) a->c = b.c; if (b.b > a->b) a->b = b.b; }
static bool encosta(Caixa a, Caixa b) { return a.e <= b.d && b.e <= a.d && a.c <= b.b && b.c <= a.b; }
static int anda_caixa(Caixa c) { return anda((c.e + c.d) / 2, (c.c + c.b) / 2); }

static void acha_sprites(const uint8_t* w, const uint8_t* rom) {
  bool feito[128] = { false };
  Caixa c[128];
  for (int i = 0; i < 128; i++) {
    peca_de(w, i, &c[i]);
    nucleo_desvio[i] = 0;
    int bloco = par(w + 0x302 + 4 * i) & 0x1ff;
    if (i >= 115 || c[i].c >= 0xe0) { feito[i] = true; continue; } /* escondidos e os do painel de baixo */
    if (i < 8) { nucleo_desvio[i] = anda(c[i].e + 8, c[i].c + 8); feito[i] = true; continue; } /* maos e a seta da vez */
    if (bloco < 16 && c[i].d - c[i].e == 16 && ente[bloco >> 2].tem) { nucleo_desvio[i] = nucleo_lugar[bloco >> 2]; feito[i] = true; continue; }
    if (bloco >= 0x100 && c[i].d - c[i].e == 32) for (int j = 4; j < 10; j++)
      if (ente[j].tem && c[i].e >= ente[j].e && c[i].d <= ente[j].d) { nucleo_desvio[i] = nucleo_lugar[j]; feito[i] = true; break; }
  }
  /* magias e armas: cada objeto do jogo anda inteiro */
  for (int o = 0; o < 0x550; o += 16) {
    const uint8_t* q = w + 0x64de + o;
    if (!q[0]) continue;
    int x = par(q + 1), y = par(q + 3), p = par(rom + (q[8] & 0x40 ? 0x2c424 : 0x2c3e4) + 2 * q[5]), n = 0, quais[64];
    Caixa toda = { 9999, -9999, 9999, -9999 };
    for (int k = 0, i = 8; k < 64 && w[p] != 0xff; k++, p = (p + 4) & 0xffff) {
      int px = (w[p] + x) & 255, py = (w[p + 1] + y) & 255, bloco = (w[p + 2] + q[6]) & 255;
      for (int v = 0; v < 107; v++, i = i == 114 ? 8 : i + 1)
        if (!feito[i] && w[0x300 + 4 * i] == px && w[0x301 + 4 * i] == py && w[0x302 + 4 * i] == bloco) {
          junta(&toda, c[i]); feito[i] = true; quais[n++] = i;
          break;
        }
    }
    int d = n ? anda_caixa(toda) : 0;
    while (n) nucleo_desvio[quais[--n]] = d;
  }
  /* o resto (sombras, numeros, avisos sobre a cabeca): os vizinhos que se tocam andam juntos */
  for (int i = 8; i < 115; i++) {
    if (feito[i]) continue;
    int f = i + 1;
    Caixa toda = c[i];
    while (f < 115 && !feito[f] && encosta(c[f], c[f - 1])) junta(&toda, c[f++]);
    int d = anda_caixa(toda);
    for (; i < f; i++) nucleo_desvio[i] = d;
    i--;
  }
}

static void luta_prepara(const Console* s) {
  const uint8_t* w = s->ram;
  memset(ente, 0, sizeof ente);
  memset(nucleo_lugar, 0, sizeof nucleo_lugar);
  memset(nucleo_desvio, 0, sizeof nucleo_desvio);
  if (w[0x1500] != 0x5c || w[0x1503] != 0xc1 || !nucleo_afasta || largo_confere) return;
  acha_equipe(w);
  acha_inimigos(w, s->rom);
  escolhe_lados(w[0x201f]);
  acompanha_corrida(w);
  acha_sprites(w, s->rom);
}

/* Distancia (ao quadrado) de um ponto ate a figura mais proxima. */
static int longe(int x, int y) {
  int menor = 1 << 30;
  for (int i = 0; i < 10; i++) if (ente[i].tem) {
    int dx = x - meio_de(&ente[i]), dy = y - (ente[i].c + ente[i].b) / 2;
    if (dx * dx + dy * dy < menor) menor = dx * dx + dy * dy;
  }
  return menor;
}

/* A camada da a volta a cada 256 colunas: um desenho pequeno na borda aparece metade de cada lado. Aqui ele volta a ser um
 * so, do lado em que ja estava ou, se e novo, do lado que tem alguem mais perto. `tem` diz que blocos de 8 colunas estao em
 * uso, a partir da coluna `resto`; devolve quantas colunas o desenho ocupa. */
static int fecha_volta(uint32_t tem, int resto, int linha, bool era, int antes, int* inicio) {
  int maior = 0, fim = 0;
  for (int a = 0; a < 32; a++) {
    int n = 0;
    while (n < 32 && !(tem >> ((a + n) & 31) & 1)) n++;
    if (n > maior) { maior = n; fim = a + n; }
  }
  int largo = 256 - 8 * maior, e = ((fim & 31) * 8 + resto) & 255;
  if (e + largo > 256) {
    int meio = e + largo / 2;
    if (era ? abs(meio - 256 - antes) < abs(meio - antes) : longe(meio - 256, linha) <= longe(meio, linha)) e -= 256;
  }
  *inicio = e;
  return largo;
}

/* Quanto anda um raio que nasce ali: o mesmo que a figura cuja frente esta mais perto da ponta. */
static int desvio_de_quem_dispara(int borda, int ponta, int y) {
  enum { PERTO = 40 };
  int quem = -1, menor = PERTO + 1;
  for (int i = 0; i < 10; i++) {
    if (!ente[i].tem || y < ente[i].c - 16 || y > ente[i].b + 16) continue;
    int d = abs((borda < 0 ? ente[i].e : ente[i].d) - ponta);
    if (d < menor) { menor = d; quem = i; }
  }
  return quem < 0 ? anda(ponta, y) : nucleo_lugar[quem];
}

/* Um raio (os do Magitek) sai de alguem e passa da borda da tela: um bloco de fileiras cheias, sem falha, de uma borda ate a
 * mesma coluna. O miolo pode ser oco, so com a ponta. Se algo mais encosta nele, e pedaco de um desenho maior. O raio anda
 * com quem dispara, que esta na ponta de dentro, e continua ate a borda nova. */
static void acha_raios(Efeito* f, const uint32_t* cheios, int dx, int dy) {
  enum { MAIS_ALTO = 11 };
  for (int y = 0, fim; y < FILEIRAS; y = fim) {
    const uint32_t m = cheios[y];
    const int borda = !(m & (m + 1)) ? -1 : !(~m & (~m + 1)) ? 1 : 0;
    int n = 0;
    for (uint32_t b = m; b; b &= b - 1) n++;
    fim = y + 1;
    if (!borda || n < 7 || n > 29 || (y > 0 && cheios[y - 1] & m)) continue;
    const uint32_t ponta = 1u << (borda < 0 ? n - 1 : 32 - n);
    while (fim < FILEIRAS && cheios[fim] & ponta && !(cheios[fim] & ~m)) fim++;
    if (cheios[fim - 1] != m || fim - y < 2 || fim - y > MAIS_ALTO || (fim < FILEIRAS && cheios[fim] & m)) continue;
    const int coluna = (borda < 0 ? n : 32 - n) * 8 + dx, desvio = desvio_de_quem_dispara(borda, coluna, (y + fim) * 4 + dy);
    for (int k = y; k < fim; k++) f->raio[k] = (Raio){ borda, coluna, desvio, ponta };
  }
}

/* O miolo e o contorno de um raio sao camadas diferentes, com a mesma ponta. Sobras de uma janela de aviso junto do contorno
 * podem disfarca-lo; achado um dos dois, as fileiras do outro em volta dele que chegam a mesma ponta andam junto. */
static void junta_raios(Efeito* a, const Efeito* b) {
  enum { EM_VOLTA = 4 };
  int de = FILEIRAS, ate = -1;
  for (int y = 0; y < FILEIRAS; y++) if (b->raio[y].borda) { if (y < de) de = y; ate = y; }
  if (ate < 0) return;
  const Raio r = b->raio[de];
  int y = de;
  while (y <= ate && !(a->cheios[y] & r.bloco)) y++;
  if (y > ate) return;
  while (y > 0 && y > de - EM_VOLTA && a->cheios[y - 1] & r.bloco) y--;
  for (; y < FILEIRAS && y <= ate + EM_VOLTA && a->cheios[y] & r.bloco; y++) a->raio[y] = r;
}

/* A linha de um raio: o que o mapa nao tem alem da borda velha repete o pedaco ao lado. */
static void estica_raio(Faixa* t, int borda, int ponta, int desvio) {
  enum { TRECHO = 32 };
  const int velha = BEIRA + desvio + (borda < 0 ? 0 : TELA_L), dentro = BEIRA + desvio + ponta;
  for (int k = 0; k < COMP_L; k++) if (borda < 0 ? k >= dentro : k < dentro) t->cor[k] = 0;
  if (borda < 0) for (int k = velha - 1; k >= 0; k--) { t->cor[k] = t->cor[k + TRECHO]; t->prio[k] = t->prio[k + TRECHO]; }
  else for (int k = velha; k < COMP_L; k++) { t->cor[k] = t->cor[k - TRECHO]; t->prio[k] = t->prio[k - TRECHO]; }
}

/* Onde esta o desenho de uma camada de magia, olhando os blocos que nao sao vazios. */
static Efeito olha_camada(const Video* v, int i, Aviso q) {
  const Fundo* b = &v->fundo[i];
  int bits = video_bits(v, i);
  Caixa toda = { 9999, -9999, 9999, -9999 };
  Efeito f = { .vazia = true };
  uint32_t colunas = 0, *const cheios = f.cheios;
  if (!((v->tela | v->outra) >> i & 1) || (bits != 2 && bits != 4)) return f;
  for (int y = 0; y < FILEIRAS; y++) for (int x = 0; x <= 32; x++) {
    int lx = x * 8 + (b->h & ~7), ly = y * 8 + (b->v & ~7), cx = lx >> 3 & 31, cy = ly >> 3 & 31;
    if (q.l) { /* a janela de aviso: a moldura na camada 0 e, nas mesmas linhas, o texto na 2 */
      int fila = i ? (y * 8 - (b->v & 7) + 4 + v->fundo[0].v) >> 3 & 31 : cy;
      if (fila >= q.y && fila < q.y + q.a && (i || (cx >= q.x && cx < q.x + q.l))) continue;
    }
    int a = b->letras + (video_bloco(v, b, lx, ly) & 0x3ff) * 4 * bits;
    uint16_t tem = 0;
    for (int k = 0; k < 4 * bits; k++) tem |= v->vram[(a + k) & 0x7fff];
    if (tem && x < 32) cheios[y] |= 1u << x;
    else if (tem && !(cheios[y] >> 31)) cheios[y] |= 1u << 31; /* as poucas colunas do bloco cortado na borda */
  }
  acha_raios(&f, cheios, -(b->h & 7), -(b->v & 7));
  for (int y = 0; y < FILEIRAS; y++) for (int x = 0; x < 32; x++) if (!f.raio[y].borda && cheios[y] >> x & 1) {
    int px = x * 8 - (b->h & 7), py = y * 8 - (b->v & 7);
    junta(&toda, (Caixa){ px, px + 8, py, py + 8 }); colunas |= 1u << x;
  }
  if (toda.d < toda.e) return f;
  f.vazia = false;
  if (!b->largo && !b->grande) { /* os outros mapas so dao a volta em 512 */
    int largo = fecha_volta(colunas, -(b->h & 7), (toda.c + toda.b) / 2, !efeito[i].vazia && !efeito[i].cheia, efeito[i].de + 128, &toda.e);
    toda.d = toda.e + largo;
    f.de = toda.e + largo / 2 - 128;
  }
  f.cheia = toda.d - toda.e >= 200;
  f.desvio = f.cheia ? 0 : anda_caixa(toda);
  return f;
}

/* Os recortes de luz (a cupula de Ultima, o ceu de Meteor) sao dados linha a linha. O deslocamento sai do tamanho do recorte
 * inteiro, visto no quadro anterior: um pequeno anda com quem esta perto; um que toma a tela cresce ate as bordas novas. */
static Caixa recorte[2], recorte_novo[2];
static const Caixa sem_recorte = { 9999, -9999, 9999, -9999 };

static void move_recorte(int k, int linha, int* e, int* d) {
  if (*e > *d) return;
  junta(&recorte_novo[k], (Caixa){ *e, *d, linha, linha });
  if (*e <= 8 && *d >= 0xf7) { *e = -9999; *d = 9999; return; }
  if (!nucleo_afasta || largo_confere) return;
  Caixa c = recorte[k].d < recorte[k].e ? recorte_novo[k] : recorte[k];
  float meio = (c.e + c.d) / 2.0f, t = (c.d - c.e) / 240.0f, sobra = (TELA_L + 2 * nucleo_margem) / 240.0f - 1;
  if (t > 1) t = 1;
  float novo = meio + anda_caixa(c) * (1 - t) + (meio - TELA_L / 2) * sobra * t, escala = 1 + sobra * t;
  /* o lado que encosta na borda velha vai ate a nova */
  *e = *e <= 8 ? -9999 : (int)floorf(novo + (*e - meio) * escala + 0.5f);
  *d = *d >= 0xf7 ? 9999 : (int)floorf(novo + (*d - meio) * escala + 0.5f);
}

/* Dos lados, o que esta a vista no meio; num mapa de 512 colunas, o resto costuma estar vazio. */
static void espelha(Faixa* t) {
  for (int k = 0; k < BEIRA; k++) {
    t->cor[BEIRA - 1 - k] = t->cor[BEIRA + k]; t->prio[BEIRA - 1 - k] = t->prio[BEIRA + k];
    t->cor[BEIRA + TELA_L + k] = t->cor[BEIRA + TELA_L - 1 - k]; t->prio[BEIRA + TELA_L + k] = t->prio[BEIRA + TELA_L - 1 - k];
  }
}

/* O mesmo para uma magia que cobre a tela. A que ondula (Bio Blast) deixa ate 16 colunas vazias na borda velha, e o espelho
 * as dobraria em buracos: numa linha cheia no resto, ele comeca depois delas. */
static void espelha_magia(Faixa* t) {
  enum { FALHA = 16 };
  int e = BEIRA, d = BEIRA + TELA_L - 1;
  while (e < BEIRA + FALHA && !t->cor[e]) e++;
  while (d >= BEIRA + TELA_L - FALHA && !t->cor[d]) d--;
  bool cheia = true;
  for (int k = e; k <= d && cheia; k++) cheia = t->cor[k] != 0;
  if (!cheia || (e == BEIRA && d == BEIRA + TELA_L - 1)) { espelha(t); return; }
  for (int k = e - 1, de = e; k >= 0; k--, de++) { t->cor[k] = t->cor[de]; t->prio[k] = t->prio[de]; }
  for (int k = d + 1, de = d; k < COMP_L; k++, de--) { t->cor[k] = t->cor[de]; t->prio[k] = t->prio[de]; }
}

/* Uma linha da arena com COMP_L colunas. O cenario continua no espelho; uma magia que cobre a tela cobre tambem os lados. */
static void luta_linha(Video* v, int linha, Aviso a, uint32_t* s) {
  static Faixa f[5];
  if (v->apagado || (v->modo != 1 && v->modo != 2)) {
    video_linha(v, linha, s + BEIRA, NULL);
    for (int k = 0; k < BEIRA; k++) { s[BEIRA - 1 - k] = s[BEIRA + k]; s[BEIRA + TELA_L + k] = s[BEIRA + TELA_L - 1 - k]; }
    return;
  }
  if (linha == ARENA_Y + 1) {
    if (v->fundo[0].mapa != MAPA_AVISO) a.l = 0; /* o que sobrou de uma janela que nao esta na tela */
    for (int i = 0; i < 3; i += 2) efeito[i] = olha_camada(v, i, a);
    junta_raios(&efeito[2], &efeito[0]);
    junta_raios(&efeito[0], &efeito[2]);
    for (int k = 0; k < 2; k++) { recorte[k] = recorte_novo[k]; recorte_novo[k] = sem_recorte; }
  }
  const int usa = v->tela | v->outra;
  for (int i = 0; i < 3; i++) {
    const Fundo* b = &v->fundo[i];
    if (!(usa >> i & 1) || !video_bits(v, i)) continue;
    const int fila = (linha + (b->v & 7)) >> 3, raio = i == 1 || largo_confere ? 0 : efeito[i].raio[fila].borda;
    int d = i == 1 ? 0 : raio ? efeito[i].raio[fila].desvio : efeito[i].desvio;
    video_fundo(v, i, linha, -BEIRA - d, COMP_L, b->h, b->v, NULL, NULL, &f[i]);
    if (raio) estica_raio(&f[i], raio, efeito[i].raio[fila].ponta, d);
    else if (i == 1) espelha(&f[i]);
    else if (efeito[i].cheia && (b->grande || b->largo)) espelha_magia(&f[i]);
    else if (!efeito[i].cheia) for (int k = 0; k < COMP_L; k++) if (k < BEIRA + d + efeito[i].de || k >= BEIRA + d + efeito[i].de + TELA_L) f[i].cor[k] = 0;
  }
  memset(f[4].cor, 0, sizeof f[4].cor);
  if (usa >> C_FIGURAS & 1) for (int i = 127; i >= 0; i--) video_figura(v, v->lista, v->lista_alta, nucleo_desvio[i], i, linha - 1, -BEIRA, COMP_L, &f[4]);
  int j[4] = { v->janela[0], v->janela[1], v->janela[2], v->janela[3] };
  for (int k = 0; k < 2; k++) move_recorte(k, linha, &j[2 * k], &j[2 * k + 1]);
  video_mistura(v, f, -BEIRA, COMP_L, j, s, NULL);
  if (!largo_confere) return;
  uint32_t certo[TELA_L];
  video_linha(v, linha, certo, NULL);
  for (int x = 8; x < 248; x++) { largo_pontos++; largo_erros += ((s[BEIRA + x] ^ certo[x]) & 0xffffff) != 0; }
}
