/* Telas do menu que so mostram e escolhem: tecnicas, status, ajustes, salvar, itens raros e a ficha de um equipamento.
 * Entra por menu.c. Como nas outras, tudo vem da memoria do jogo e quem muda as coisas e o menu original. */

/* o que a tela original tinha na ultima vez em que estava acesa */
static struct {
  int estado, cur, topo;
  uint8_t lista[256];
} golpes;
static struct { int cur, copia_cur, copia_n; bool copiando; uint8_t copia[64]; char comando[4][16]; bool sem_arma[4]; int numero[9]; long exp, falta; } sts;
static struct { int linha, dono, casa, primeiro, estado; } aj;
static struct { int cur, pergunta, conta; bool vale[3]; uint8_t ficha[3][0x2000]; } arq;
static int item_visto;

static const uint8_t tec_comando[5] = { 0x07, 0x0a, 0x0c, 0x10, 0x13 }; /* na ordem da tela original, depois de Espers e Magic */
static int estado_da_tecnica(int k) { return (const uint8_t[]){ E_ESPADA, E_BLITZ, E_LORE, E_RAGE, E_DANCA }[k]; }

/* que tecnicas a pessoa tem; um bit para cada */
static int tecnicas_de(int vaga) {
  Pessoa p;
  int r = 0;
  if (vaga < 0 || vaga > 3 || !pessoa(equipe[vaga], &p)) return 0;
  for (int k = 0; k < 5; k++) for (int i = 0; i < 4; i++) if (p.d[0x16 + i] == tec_comando[k]) r |= 1 << k;
  return r;
}

static long numero_da_tela(int onde, int n) {
  char s[12];
  int k = 0;
  const char* t = tela_texto(onde, 0, 0, n);
  while (*t && k < 11) { if (*t >= '0' && *t <= '9') s[k++] = *t; t++; }
  s[k] = 0;
  return strtol(s, NULL, 10);
}

/* o arquivo mudou enquanto a tela de salvar esta aberta: gravou */
static void salvou(void) {
  if (painel_atual != P_SALVAR) return;
  for (int f = 0; f < 3; f++) if (memcmp(arq.ficha[f] + 0x1600, jogo->save + 0xa00 * f, 0xa00)) {
    memcpy(arq.ficha[f] + 0x1600, jogo->save + 0xa00 * f, 0xa00);
    arq.vale[f] = true; arq.pergunta = -1;
    snprintf(aviso, sizeof aviso, "Jogo salvo no arquivo %d", f + 1);
    aviso_t = 150;
  }
}

static void observa_telas(int e) {
  switch (e) {
    case E_TECNICAS: case E_ESPADA: case E_BLITZ: case E_LORE: case E_RAGE: case E_DANCA: case E_RAROS:
      golpes.estado = e; golpes.cur = CURSOR; golpes.topo = ROLAGEM;
      memcpy(golpes.lista, LISTA, sizeof golpes.lista);
      break;
    case E_STATUS: case E_COPIA: {
      static const uint16_t onde[9] = { 0x7ee1, 0x7f61, 0x7fe1, 0x8861, 0x7e7d, 0x7efd, 0x7f7d, 0x7ffd, 0x887d };
      for (int i = 0; i < 9; i++) sts.numero[i] = (int)numero_da_tela(onde[i], 3);
      sts.exp = numero_da_tela(0x7cd7, 8); sts.falta = numero_da_tela(0x7dd7, 8);
      for (int i = 0; i < 4; i++) {
        snprintf(sts.comando[i], sizeof sts.comando[i], "%s", tela_texto(0x7bf1 + 0x80 * i, 0, 0, 7));
        sts.sem_arma[i] = tela_paleta(0x7bf1 + 0x80 * i, 0, 0) != tela_paleta(0x7ee1, 2, 0);
      }
      sts.copiando = e == E_COPIA;
      if (sts.copiando) { sts.copia_cur = CURSOR; sts.copia_n = LISTA[0] > 64 ? 64 : LISTA[0]; memcpy(sts.copia, LISTA + 1, 64); }
      else sts.cur = CURSOR;
      break;
    }
    case E_AJUSTES: aj.estado = e; aj.linha = (ROLAGEM ? 9 : 0) + CURSOR; break;
    case E_COMANDOS: aj.estado = e; aj.dono = CURSOR; break;
    case E_COMANDO: aj.estado = e; aj.dono = ram[0x64]; aj.casa = CURSOR; aj.primeiro = -1; break;
    case E_COMANDO2: aj.estado = e; aj.dono = ram[0x64]; aj.casa = CURSOR; aj.primeiro = ESCOLHIDO; break;
    case E_CONTROLES: aj.estado = e; aj.dono = CURSOR; break;
    case E_SALVAR:
      arq.cur = CURSOR; arq.pergunta = -1;
      for (int f = 0; f < 3; f++) {
        arq.vale[f] = ram[0x91 + 2 * f] | ram[0x92 + 2 * f];
        memcpy(arq.ficha[f] + 0x1600, jogo->save + 0xa00 * f, 0xa00);
      }
      break;
    case E_SALVAR_SIM: arq.pergunta = CURSOR; break;
    case E_FICHA_ITEM: item_visto = ram[0x1869 + CURSOR]; break;
  }
}

/* ---- tecnicas ---- */

static void seta_fina(float cx, float cy, float t, int dx, int dy, Cor c) {
  char s[80];
  float n = dx && dy ? 0.7071f : 1, x = dx * n, y = dy * n;
  float px = 12 + 8 * x, py = 12 + 8 * y, a = 6.5f;
  snprintf(s, sizeof s, "M%.1f %.1f L%.1f %.1f M%.1f %.1f L%.1f %.1f L%.1f %.1f", 12 - 8 * x, 12 - 8 * y, px, py,
    px - a * (x - y * 0.8f), py - a * (y + x * 0.8f), px, py, px - a * (x + y * 0.8f), py - a * (y - x * 0.8f));
  icone(s, cx - t / 2, cy - t / 2, t, c);
}

/* a sequencia de botoes de um golpe de Sabin, como o jogador a aperta */
static void sequencia(int golpe, float x, float cy, float op) {
  static const signed char lado[15][2] = { [7] = { -1, 1 }, [8] = { 0, 1 }, [9] = { 1, 1 }, [10] = { 1, 0 }, [11] = { 1, -1 }, [12] = { 0, -1 }, [13] = { -1, -1 }, [14] = { -1, 0 } };
  const uint8_t* b = botoes_blitz(golpe);
  for (int i = 0; i < 10 && b[i] > 1; i++) {
    if (b[i] >= 7 && b[i] < 15) { seta_fina(x + 9, cy, 18, lado[b[i]][0], lado[b[i]][1], alfa(0xffecc987u, op)); x += 20; }
    else if (b[i] > 2) {
      anel(x + 10, cy, 9, 1, alfa(LATAO, 0.8f * op));
      escreve(FORTE, 14, x + 10, cy - 9, CENTRO, alfa(CREME, op), (const char*[]){ "X", "Y", "L", "R" }[b[i] - 3]);
      x += 23;
    }
  }
}

static void desenha_lista_de_tecnicas(void) {
  Area v = abre_gaveta("Técnicas", nome_do_escolhido());
  int tem = tecnicas_de(ESCOLHIDO);
  float y = v.y + 66;
  for (int i = 0; i < 7; i++, y += 42) {
    if (i == golpes.cur) realce(v.x + 14, y, v.l - 34, 38, v.op, ESTADO == E_TECNICAS);
    bool pode = i < 2 || tem >> (i - 2) & 1;
    icone(opcao[i == 0 ? O_ESPERS : i == 1 ? O_MAGIA : O_TECNICAS].icone, v.x + 30, y + 8, 22, alfa(LATAO, v.op * (pode ? 1 : 0.4f)));
    escreve(CORPO, 22, v.x + 64, y + 6, ESQUERDA, alfa(pode ? CREME : APAGADO, v.op), i == 0 ? "Espers" : nome_comando(i == 1 ? 2 : tec_comando[i - 2]));
  }
}

static void desenha_golpes(void) {
  int e = golpes.estado, cur = golpes.cur, topo = golpes.topo;
  const uint8_t* lista = golpes.lista;
  if (e == E_TECNICAS) { desenha_lista_de_tecnicas(); return; }
  char t[64];
  bool oito = e == E_ESPADA || e == E_BLITZ || e == E_DANCA, raros = e == E_RAROS;
  int colunas = e == E_LORE ? 1 : 2, visiveis = oito ? 4 : raros ? 10 : 8, total = oito ? 8 : e == E_LORE ? 24 : raros ? 20 : 256;
  Area v = abre_gaveta(raros ? "Itens raros" : nome_comando(e == E_ESPADA ? 0x07 : e == E_BLITZ ? 0x0a : e == E_LORE ? 0x0c : e == E_RAGE ? 0x10 : 0x13), raros ? NULL : nome_do_escolhido());
  float y = v.y + 62, h = raros ? 37 : e == E_BLITZ ? 78 : oito ? 56 : 45, m = (v.l - 40) / colunas;
  int quantos = 0;
  for (int k = 0; k < total; k++) quantos += lista[k] != 0xff;
  if (oito) topo = 0;
  for (int i = 0; i < visiveis * colunas; i++) {
    int k = topo * colunas + i;
    if (k >= total) break;
    float x = v.x + 16 + i % colunas * m, ly = y + i / colunas * h;
    if (k == cur) realce(x, ly, m - 6, h - 4, v.op, ESTADO == e);
    int id = lista[k];
    if (id == 0xff) { if (oito) caixa(x + 16, ly + h / 2 - 2, 26, 1, alfa(APAGADO, 0.5f * v.op)); continue; }
    const char* nome = e == E_ESPADA ? nome_espada(id) : e == E_BLITZ ? nome_golpe(0x5d + id) : e == E_LORE ? nome_lore(id) : e == E_DANCA ? nome_danca(id) : raros ? nome_raro(id) : nome_monstro(id);
    escreve(CORPO, 21, x + (k == cur ? 30 : 14), ly + (h - 4) / 2 - (e == E_BLITZ ? 28 : 13), ESQUERDA, alfa(CREME, v.op), nome);
    if (e == E_LORE) { snprintf(t, sizeof t, "%d", custo_golpe(0x8b + id)); escreve(FORTE, 19, x + m - 24, ly + 9, DIREITA, alfa(COR_PM, v.op), t); }
    if (e == E_BLITZ) sequencia(id, x + 14, ly + h / 2 + 15, v.op);
  }
  if (e == E_LORE) rolagem(v, y, 8 * h - 4, topo, 8, 24);
  if (e == E_RAGE) { int ultimo = 0; for (int k = 0; k < 256; k++) if (lista[k] != 0xff) ultimo = k + 1; rolagem(v, y, 8 * h - 4, topo, 8, SDL_max((ultimo + 1) / 2, topo + 8)); }
  if (!quantos) escreve(CORPO, 19, v.x + 30, y + 8, ESQUERDA, alfa(APAGADO, v.op), raros ? "Nenhum item raro ainda" : "Nada aprendido ainda");
  int id = cur < total ? lista[cur] : 0xff;
  const char* d = "";
  if (id != 0xff) {
    if (e == E_ESPADA) d = desc_espada(id);
    if (e == E_BLITZ) d = desc_blitz(id);
    if (e == E_LORE) d = desc_lore(id);
    if (raros) d = desc_raro(id);
    if (e == E_RAGE) { snprintf(t, sizeof t, "Na luta: %s ou %s", nome_golpe(golpe_da_raiva(id, 0)), nome_golpe(golpe_da_raiva(id, 1))); d = t; }
  }
  if (e == E_DANCA && id != 0xff) { /* o que cada passo pode chamar */
    float dy = y + 4 * h + 14;
    escreve(TITULO, 17, v.x + 24, dy, ESQUERDA, alfa(LATAO, v.op), "Passos");
    for (int k = 0; k < 4; k++) escreve(CORPO, 20, v.x + 30 + k % 2 * m, dy + 30 + k / 2 * 30, ESQUERDA, alfa(CREME, v.op), nome_golpe(golpe_da_danca(id, k)));
    return;
  }
  descricao(v, y + visiveis * h + 6, d);
}

/* ---- status ---- */

static void ponto_de(float x, float y, float l, const char* nome, int v, int mx, Cor c, float op) {
  char t[24];
  escreve(CORPO, 17, x, y + 2, ESQUERDA, alfa(SUAVE, op), nome);
  snprintf(t, sizeof t, "/%d", mx);
  float w = escreve(CORPO, 17, x + l, y + 2, DIREITA, alfa(SUAVE, op), t);
  snprintf(t, sizeof t, "%d", v);
  escreve(FORTE, 22, x + l - w - 2, y - 2, DIREITA, alfa(CREME, op), t);
  barra(x, y + 25, l, 4, mx ? (float)v / mx : 0, alfa(c, op));
}

static void linha_de_numero(float x, float y, float l, const char* nome, long v, bool por_cento, float op) {
  char t[16];
  snprintf(t, sizeof t, por_cento ? "%ld%%" : "%ld", v);
  escreve(CORPO, 17, x, y, ESQUERDA, alfa(SUAVE, op), nome);
  escreve(FORTE, 19, x + l, y - 1, DIREITA, alfa(CREME, op), t);
}

static void desenha_status(void) {
  static const char* const um[4] = { "Vigor", "Velocidade", "Resistência", "Poder mágico" };
  static const char* const dois[5] = { "Ataque", "Defesa", "Evasão", "Defesa mágica", "Evasão mágica" };
  static const char* const mal[8] = { "Cego", "Zumbi", "Veneno", "Magitek", "Invisível", "Imp", "Pedra", "Fora de combate" };
  Pessoa p;
  char t[120];
  Area v = abre_gaveta("Status", NULL);
  if (ESCOLHIDO > 3 || !pessoa(equipe[ESCOLHIDO], &p)) return;
  float x = v.x + 24, y = v.y + 66, l = v.l - 48, meio = v.x + v.l / 2, lado = 112;
  caixa(x - 1, y - 1, lado + 2, lado + 2, alfa(LATAO, 0.8f * v.op));
  caixa(x, y, lado, lado, alfa(0xff141833u, v.op));
  retrato_desenha(p.retrato, x, y, lado, v.op);
  float bx = x + lado + 20, bl = l - lado - 20;
  escreve(TITULO, 25, bx, y - 5, ESQUERDA, alfa(CREME, v.op), p.nome);
  snprintf(t, sizeof t, "Nível %d", p.nivel);
  escreve(CORPO, 19, bx + bl, y + 1, DIREITA, alfa(0xffe3c68eu, v.op), t);
  float q = p.pvmax ? (float)p.pv / p.pvmax : 0;
  ponto_de(bx, y + 29, bl, "PV", p.pv, p.pvmax, q < 0.125f ? COR_RUIM : q < 0.35f ? COR_BAIXO : COR_PV, v.op);
  ponto_de(bx, y + 62, bl, "PM", p.pm, p.pmmax, COR_PM, v.op);
  t[0] = 0;
  for (int b = 7; b >= 0; b--) if (p.estado >> b & 1) { size_t n = strlen(t); snprintf(t + n, sizeof t - n, "%s%s", n ? ", " : "", mal[b]); }
  if (p.d[0x15] & 0x80) { size_t n = strlen(t); snprintf(t + n, sizeof t - n, "%s%s", n ? ", " : "", "Flutuando"); }
  if (*t) escreve(CORPO, 17, bx, y + 95, ESQUERDA, alfa(COR_RUIM, v.op), t);
  else if (p.esper < 27) { icone(opcao[O_ESPERS].icone, bx - 2, y + 96, 17, alfa(LATAO, v.op)); escreve(CORPO, 17, bx + 19, y + 95, ESQUERDA, alfa(0xffe3c68eu, v.op), nome_esper(p.esper)); }
  y += lado + 14;
  linha_de_numero(x, y, meio - 14 - x, "Experiência", sts.exp, false, v.op);
  linha_de_numero(meio + 14, y, x + l - meio - 14, "Próximo nível", sts.falta, false, v.op);
  y += 29;
  degrade(x, y, l, 1, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), true);
  y += 8;
  for (int i = 0; i < 4; i++) linha_de_numero(x, y + 25 * i, meio - 14 - x, um[i], sts.numero[i], false, v.op);
  for (int i = 0; i < 5; i++) linha_de_numero(meio + 14, y + 25 * i, x + l - meio - 14, dois[i], sts.numero[4 + i], i == 2 || i == 4, v.op);
  y += 130;
  degrade(x, y, l, 1, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), true);
  y += 6;
  escreve(TITULO, 16, x, y, ESQUERDA, alfa(LATAO, v.op), "Comandos");
  bool gogo = p.ator == 12;
  for (int i = 0; i < 4; i++) {
    float ly = y + 26 + 26 * i;
    if (gogo && i == sts.cur) realce(x - 8, ly - 2, meio - 20 - x, 25, v.op, !sts.copiando);
    escreve(CORPO, 19, x + (gogo ? 24 : 0), ly - 1, ESQUERDA, alfa(!*sts.comando[i] || sts.sem_arma[i] ? APAGADO : CREME, v.op), *sts.comando[i] ? sts.comando[i] : "vazio");
  }
  if (sts.copiando) {
    int vis = 5, topo = SDL_clamp(sts.copia_cur - 2, 0, SDL_max(0, sts.copia_n - vis));
    escreve(TITULO, 16, meio + 14, y, ESQUERDA, alfa(LATAO, v.op), "Trocar por");
    for (int i = 0; i < vis && topo + i < sts.copia_n; i++) {
      int c = sts.copia[topo + i];
      float ly = y + 26 + 24 * i;
      if (topo + i == sts.copia_cur) realce(meio + 8, ly - 2, x + l - meio - 8, 23, v.op, true);
      escreve(CORPO, 18, meio + 40, ly - 1, ESQUERDA, alfa(c == 0xff ? APAGADO : CREME, v.op), c == 0xff ? "vazio" : nome_comando(c));
    }
    rolagem(v, y + 26, 24 * vis - 4, topo, vis, sts.copia_n);
    return;
  }
  for (int i = 0; i < 6; i++) {
    int id = p.d[0x1f + i];
    float ly = y + 2 + 21.5f * i;
    if (id == 0xff) { escreve(CORPO, 17, meio + 40, ly, ESQUERDA, alfa(APAGADO, v.op), "vazio"); continue; }
    icone_do_item(id, meio + 14, ly + 1, 19, v.op);
    escreve(CORPO, 18, meio + 40, ly - 1, ESQUERDA, alfa(CREME, v.op), nome_item(id));
  }
}

/* ---- ajustes ---- */

static void duas(float x, float y, float l, const char* a, const char* b, bool segunda, float op) {
  float m = l / 2;
  for (int k = 0; k < 2; k++) {
    bool vale = k == (int)segunda;
    if (vale) { caixa(x + k * m, y + 1, m - 4, 22, alfa(0x50c9a25eu, op)); caixa(x + k * m, y + 22, m - 4, 1.5f, alfa(LATAO, op)); }
    escreve(CORPO, 17, x + k * m + (m - 4) / 2, y + 1, CENTRO, alfa(vale ? CREME : APAGADO, op), k ? b : a);
  }
}

static void escala(float x, float y, float l, int n, int v, const char* const* nome, float op) {
  char t[4];
  float m = l / n;
  for (int k = 0; k < n; k++) {
    if (k == v) { caixa(x + k * m, y + 1, m - 4, 22, alfa(0x50c9a25eu, op)); caixa(x + k * m, y + 22, m - 4, 1.5f, alfa(LATAO, op)); }
    snprintf(t, sizeof t, "%d", k + 1);
    escreve(k == v ? FORTE : CORPO, 17, x + k * m + (m - 4) / 2, y + 1, CENTRO, alfa(k == v ? CREME : APAGADO, op), nome ? nome[k] : t);
  }
}

/* os comandos em cruz, como na luta: acima, a esquerda, a direita e abaixo */
static void desenha_comandos(void) {
  static const float px[4] = { 0.5f, 0, 1, 0.5f }, py[4] = { 0, 1, 1, 2 };
  Area v = abre_gaveta("Ordem dos comandos", NULL);
  float y = v.y + 60, h = 98;
  for (int i = 0; i < 4; i++, y += h) {
    Pessoa p;
    if (!pessoa(equipe[i], &p)) continue;
    bool aqui = aj.dono == i, dentro = aj.estado != E_COMANDOS;
    if (aqui) realce(v.x + 14, y, v.l - 34, h - 6, v.op, !dentro);
    retrato_desenha(p.retrato, v.x + 34, y + 10, 70, v.op);
    escreve(TITULO, 17, v.x + 114, y + 4, ESQUERDA, alfa(CREME, v.op), p.nome);
    float x0 = v.x + 200, larg = v.l - 230, m = larg / 2.2f;
    for (int k = 0; k < 4; k++) {
      int c = p.d[0x16 + k];
      float x = x0 + px[k] * (larg - m), ly = y + 6 + 28 * py[k];
      bool cursor = aqui && dentro && aj.casa == k, preso = aqui && aj.estado == E_COMANDO2 && aj.primeiro == k;
      caixa(x, ly, m, 25, alfa(cursor ? 0x90c9a25eu : preso ? 0x50c9a25eu : 0x40101330u, v.op * (cursor ? 0.7f + 0.3f * pisca() : 1)));
      if (cursor) mao(x + 6, ly + 13, 24, v.op);
      escreve(CORPO, 18, x + m / 2, ly + 1, CENTRO, alfa(c >= 30 ? APAGADO : CREME, v.op), c >= 30 ? "vazio" : nome_comando(c));
    }
  }
  if (aj.dono == 4) realce(v.x + 14, y + 4, v.l - 34, 34, v.op, true);
  escreve(CORPO, 20, v.x + 40, y + 8, ESQUERDA, alfa(CREME, v.op), "Voltar à ordem original");
}

static void desenha_controles(void) {
  Area v = abre_gaveta("Quem usa cada controle", NULL);
  float y = v.y + 70;
  for (int i = 0; i < 4; i++, y += 78) {
    Pessoa p;
    if (!pessoa(equipe[i], &p)) continue;
    if (aj.dono == i) realce(v.x + 14, y, v.l - 34, 70, v.op, true);
    retrato_desenha(p.retrato, v.x + 34, y + 6, 58, v.op);
    escreve(TITULO, 19, v.x + 106, y + 21, ESQUERDA, alfa(CREME, v.op), p.nome);
    duas(v.x + v.l * 0.48f, y + 23, v.l * 0.46f, "Controle 1", "Controle 2", ram[0x1d4f] >> i & 1, v.op);
  }
}

static void desenha_ajustes(void) {
  if (aj.estado == E_CONTROLES) { desenha_controles(); return; }
  if (aj.estado != E_AJUSTES) { desenha_comandos(); return; }
  static const char* const nome[15] = { "Batalha", "Velocidade da luta", "Velocidade do texto", "Menu de comandos", "Barra de tempo", "Som", "Cursor", "Trocar relíquias",
    "Controles", "Ordem das magias", "Fundo original", "Cor original", "Vermelho", "Verde", "Azul" };
  static const char* const ajuda_de[15] = {
    "Com pausa, o tempo para enquanto você escolhe magia ou item.", "1 é a mais rápida, 6 a mais lenta.", "1 é a mais rápida, 6 a mais lenta.",
    "Em cruz, cada direção é um comando, e A arruma a ordem.", "Mostra quanto falta para a vez de cada um.", "", "Se o cursor volta ao começo ou lembra a última escolha.",
    "O que vestir quando uma relíquia muda o que a pessoa pode usar.", "Com dois, A escolhe quem fica com cada um.", "", "As janelas do menu de 1994 (F10).", "As cores do menu de 1994 (F10). A volta às de fábrica.",
    "As cores do menu de 1994 (F10). A volta às de fábrica.", "As cores do menu de 1994 (F10). A volta às de fábrica.", "As cores do menu de 1994 (F10). A volta às de fábrica." };
  static const char* const cores[8] = { "Letra", "1", "2", "3", "4", "5", "6", "7" };
  Area v = abre_gaveta("Ajustes", "Lados mudam");
  int a = ram[0x1d4d], b = ram[0x1d4e], c = ram[0x1d54], cor = ram[0x9a] | ram[0x9b] << 8;
  float y = v.y + 58, h = 26.5f, x = v.x + v.l * 0.40f, l = v.l * 0.60f - 26;
  char t[60];
  for (int i = 0; i < 15; i++, y += h) {
    if (i == 9) { degrade(v.x + 24, y + 2, v.l - 48, 1, alfa(LATAO, 0.5f * v.op), alfa(LATAO, 0), true); y += 6; }
    if (i == aj.linha) realce(v.x + 14, y, v.l - 30, h - 1, v.op, true);
    escreve(CORPO, 17, v.x + 32, y + 1, ESQUERDA, alfa(i == aj.linha ? CREME : SUAVE, v.op), nome[i]);
    switch (i) {
      case 0: duas(x, y, l, "Ativa", "Com pausa", a & 8, v.op); break;
      case 1: escala(x, y, l, 6, a & 7, NULL, v.op); break;
      case 2: escala(x, y, l, 6, a >> 4 & 7, NULL, v.op); break;
      case 3: duas(x, y, l, "Lista", "Em cruz", a & 0x80, v.op); break;
      case 4: duas(x, y, l, "Sim", "Não", b & 0x80, v.op); break;
      case 5: duas(x, y, l, "Estéreo", "Mono", b & 0x20, v.op); break;
      case 6: duas(x, y, l, "Recomeça", "Lembra", b & 0x40, v.op); break;
      case 7: duas(x, y, l, "O melhor", "Nada", b & 0x10, v.op); break;
      case 8: duas(x, y, l, "Um", "Dois", c & 0x80, v.op); break;
      case 9: escala(x, y, l, 6, c & 7, NULL, v.op); break;
      case 10: escala(x, y, l, 8, b & 15, NULL, v.op); break;
      case 11: escala(x, y, l, 8, c >> 3 & 7, cores, v.op); break;
      default: {
        int q = cor >> (5 * (i - 12)) & 31;
        snprintf(t, sizeof t, "%d", q);
        barra(x, y + 11, l - 40, 5, q / 31.0f, alfa(i == 12 ? 0xffe07a6cu : i == 13 ? 0xff7fcf9au : 0xff7f9df0u, v.op));
        escreve(FORTE, 17, x + l - 6, y + 1, DIREITA, alfa(CREME, v.op), t);
      }
    }
  }
  const char* s = ajuda_de[aj.linha < 15 ? aj.linha : 0];
  if (aj.linha == 9) { /* quais grupos vem primeiro */
    static const char* const grupo[3] = { "Cura", "Ataque", "Efeito" };
    const uint8_t* o = rom + 0x0340d2 + 4 * (c & 7);
    snprintf(t, sizeof t, "Primeiro %s, depois %s, depois %s.", grupo[o[0] / 10 % 3], grupo[o[1] / 10 % 3], grupo[o[2] / 10 % 3]);
    s = t;
  }
  descricao(v, v.y + 466, s);
}

/* ---- salvar ---- */

static void desenha_salvar(void) {
  Area v = abre_gaveta("Salvar", NULL);
  const uint8_t* antes_ = ficha;
  float y = v.y + 64, h = 126;
  char t[60];
  for (int f = 0; f < 3; f++, y += h) {
    float x = v.x + 18, l = v.l - 38;
    caixa(x, y, l, h - 10, alfa(0x40101330u, v.op));
    if (f == arq.cur) realce(x, y, l, h - 10, v.op, arq.pergunta < 0);
    snprintf(t, sizeof t, "Arquivo %d", f + 1);
    escreve(TITULO, 18, x + 38, y + 7, ESQUERDA, alfa(LATAO, v.op), t);
    if (!arq.vale[f]) { escreve(CORPO, 20, x + 38, y + 50, ESQUERDA, alfa(APAGADO, v.op), "Vazio"); continue; }
    const uint8_t* d = ficha = arq.ficha[f];
    snprintf(t, sizeof t, "%d:%02d", d[0x1863], d[0x1864]);
    escreve(FORTE, 19, x + l - 14, y + 7, DIREITA, alfa(CREME, v.op), t);
    snprintf(t, sizeof t, "%d Gil", d[0x1860] | d[0x1861] << 8 | d[0x1862] << 16);
    escreve(CORPO, 17, x + l - 90, y + 8, DIREITA, alfa(SUAVE, v.op), t);
    float vao = (l - 48) / 4;
    for (int i = 0; i < 16; i++) {
      Pessoa p;
      int q = d[0x1850 + i];
      if (!(q & 0x40) || (q & 7) != d[0x1a6d] || !pessoa(i, &p)) continue;
      float px = x + 38 + (q >> 3 & 3) * vao;
      retrato_desenha(p.retrato, px, y + 36, 52, v.op);
      escreve(CORPO, 15, px, y + 90, ESQUERDA, alfa(CREME, v.op), p.nome);
      snprintf(t, sizeof t, "Nv %d", p.nivel);
      escreve(CORPO, 14, px + 57, y + 40, ESQUERDA, alfa(SUAVE, v.op), t);
    }
  }
  ficha = antes_;
  if (arq.pergunta < 0) { descricao(v, y + 2, "Escolha onde guardar a partida."); return; }
  degrade(v.x + 24, y + 2, v.l - 48, 1, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), true);
  escreve(CORPO, 19, v.x + 24, y + 9, ESQUERDA, alfa(CREME, v.op), "Gravar por cima deste arquivo?");
  for (int k = 0; k < 2; k++) {
    float x = v.x + 24 + k * 130;
    if (arq.pergunta == k) realce(x, y + 35, 118, 30, v.op, true);
    escreve(CORPO, 20, x + 62, y + 37, CENTRO, alfa(CREME, v.op), k ? "Não" : "Sim");
  }
}

/* ---- a ficha de um equipamento ---- */

static void elementos(float x, float* y, float l, const char* titulo, int bits, float op) {
  static const char* const nome[8] = { "Fogo", "Gelo", "Raio", "Veneno", "Vento", "Sagrado", "Terra", "Água" };
  char t[90] = "";
  if (!bits) return;
  for (int k = 0; k < 8; k++) if (bits >> k & 1) { size_t n = strlen(t); snprintf(t + n, sizeof t - n, "%s%s", n ? ", " : "", nome[k]); }
  escreve(CORPO, 17, x, *y, ESQUERDA, alfa(SUAVE, op), titulo);
  escreve(CORPO, 17, x + l, *y, DIREITA, alfa(0xffe3c68eu, op), bits == 0xff ? "Todos" : t);
  *y += 24;
}

static void desenha_ficha_item(void) {
  static const char* const um[4] = { "Vigor", "Velocidade", "Resistência", "Poder mágico" };
  int id = item_visto;
  Area v = abre_gaveta(nome_item(id), NULL);
  if (id == 0xff) return;
  const uint8_t* d = dados_item(id);
  bool arma = (d[0] & 7) == 1, segredo = id == 0x1c || id == 0x16 || id == 0x51 || id == 0x52;
  float x = v.x + 24, y = v.y + 64, l = v.l - 48, meio = v.x + v.l / 2;
  icone_do_item(id, x, y, 34, v.op);
  escreve_quebrado(CORPO, 18, x + 46, y + 4, l - 46, alfa(SUAVE, v.op), *desc_item(id) ? desc_item(id) : "Equipamento");
  y += 58;
  char t[80];
  for (int i = 0; i < 4; i++) { /* os textos de bonus e esquiva estao prontos na ROM */
    int q = d[0x10 + (i >> 1)] >> (i & 1 ? 4 : 0) & 15;
    escreve(CORPO, 18, x, y + 26 * i, ESQUERDA, alfa(SUAVE, v.op), um[i]);
    escreve(FORTE, 19, meio - 16, y + 26 * i - 1, DIREITA, alfa(q ? (q > 8 ? COR_RUIM : COR_PV) : APAGADO, v.op), texto_da_rom(0xC38880 + 2 * (uint32_t)q, 2));
  }
  const char* dois[4] = { arma ? "Ataque" : "Defesa", arma ? "" : "Defesa mágica", "Evasão", "Evasão mágica" };
  float ly = y;
  for (int i = 0; i < 4; i++) {
    if (!*dois[i]) continue;
    if (i > 1) snprintf(t, sizeof t, "%s", texto_da_rom(0xC38854 + 4 * (uint32_t)(i == 2 ? d[0x1a] & 15 : d[0x1a] >> 4), 3));
    else if (arma && segredo) snprintf(t, sizeof t, "???");
    else snprintf(t, sizeof t, "%d", d[0x14 + i]);
    escreve(CORPO, 18, meio + 12, ly, ESQUERDA, alfa(SUAVE, v.op), dois[i]);
    escreve(FORTE, 19, x + l, ly - 1, DIREITA, alfa(CREME, v.op), t);
    ly += 26;
  }
  y += 112;
  degrade(x, y, l, 1, alfa(LATAO, 0.6f * v.op), alfa(LATAO, 0), true);
  y += 9;
  elementos(x, &y, l, arma ? "Elemento" : "Corta pela metade", d[0x0f], v.op);
  if (!arma) { elementos(x, &y, l, "Absorve", d[0x16], v.op); elementos(x, &y, l, "Anula", d[0x17], v.op); elementos(x, &y, l, "Fraqueza", d[0x18], v.op); }
  if (!arma && d[3]) {
    snprintf(t, sizeof t, "%s x%d", nome_magia(d[4]), d[3]);
    escreve(CORPO, 17, x, y, ESQUERDA, alfa(SUAVE, v.op), "Ensina");
    escreve(CORPO, 17, x + l, y, DIREITA, alfa(0xffe3c68eu, v.op), t);
    y += 24;
  }
  if (arma) {
    t[0] = 0;
    static const struct { int bit; const char* nome; } uso[3] = { { 0x80, "Runic" }, { 0x40, "duas mãos" }, { 0x02, "SwdTech" } };
    for (int k = 0; k < 3; k++) if (d[0x13] & uso[k].bit) { size_t n = strlen(t); snprintf(t + n, sizeof t - n, "%s%s", n ? ", " : "", uso[k].nome); }
    if (*t) { escreve(CORPO, 17, x, y, ESQUERDA, alfa(SUAVE, v.op), "Serve para"); escreve(CORPO, 17, x + l, y, DIREITA, alfa(0xffe3c68eu, v.op), t); y += 24; }
  }
  y += 8;
  escreve(TITULO, 17, x, y, ESQUERDA, alfa(LATAO, v.op), "Quem pode usar");
  y += 30;
  int n = 0;
  for (int i = 0; i < 16; i++) { /* so quem ja entrou na historia */
    Pessoa p;
    if (!((ram[0x1edc] | ram[0x1edd] << 8) >> i & 1) || !pessoa(i, &p) || !pode_usar(p.ator, id)) continue;
    float px = x + n % 5 * (l / 5), py = y + n / 5 * 60;
    if (n >= 10) break;
    retrato_desenha(p.retrato, px, py, 38, v.op);
    escreve(CORPO, 13, px, py + 39, ESQUERDA, alfa(CREME, v.op), p.nome);
    n++;
  }
  if (!n) escreve(CORPO, 18, x, y, ESQUERDA, alfa(APAGADO, v.op), "Ninguém da equipe");
}
