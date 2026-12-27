# Diário do jogo
2026-12-23 — Assumido da nuvem em Albrook (mapa 328, posição 37,49). Ópera concluída. Grupo: Locke nv 15 (Kirin), Edgar 15 (Stray), Sabin 16 (Ramuh), Celes 15 (Siren).
Celes está SEM NENHUM equipamento: equipe antes de sair. 11816 gil, 38 Potion, 19 Fenix Down, 5 Tent.
Último ponto em disco: `albrook`. Próximo: equipar Celes, ir a Vector e à fábrica Magitek.
2026-12-23 — Celes equipada (Optimum), Imp de Edgar e Sabin curado com Green Cherry, relíquias: Sabin Black Belt+Atlas Armlet, Locke Barrier Ring+Hyper Wrist, Celes RunningShoes+Ribbon.
Vector (mapa 242) fica no gatilho (120,187) do mapa-múndi, logo a noroeste de Albrook.
Para passar o guarda da fábrica: falar com o homem dos caixotes (NPC 16, em 45,39), responder Yes; depois ir a (43,37) e dar UM passo para BAIXO até (43,38).
A cena só dispara virado para baixo (bit 1B2 = direção do líder; $1EB6 bits 0-3 = cima/dir/baixo/esq). Ferramenta nova: `falas.py` lê as falas da ROM.
Dentro da Magitek Factory (mapa 262, 28,8). Último ponto em disco: `fabrica`. Próximo: atravessar a fábrica (Number 024, espers, Cid, carrinho).
Ferramentas novas (rotinas_pc.py): `varre(nome,(mapas))` (rode depois de S.ck e restaure no fim) grava RUN/nome.ar (grafo de passos);
`caminho_curto(RUN+'/nome', alvo(m,x,y))`, `bau_v(L,x,y)` (vai pelo grafo e abre o baú), `vai_v(L,alvo)`, `aperta('X D A:40')`, `tela()`.
Fábrica: varredura em ff6/run/v262.ar. Caminho 262->263: UUUUULLLLLLLLDDDDDLLLLLLDDRRDRDDDDDDRRDDDRRRDDDDDDDD (a partir de 28,8).
2026-12-23 11:32 — Fábrica, entrada (262, 28,8), grupo curado, Siren na Celes. Último ponto: `fabrica1`. Próximo: baús do 262 pelo grafo v262 e seguir ao 263.
Rotinas novas de menu: `magia(quem,'Cure',[alvos],0.8)`, `usa('Potion',quem)`, `esper(quem,n)`, `abre_menu(op)`, `cur(i,cols)`, `fecha()` ($4B = índice do cursor). Sabin usa AuraBolt/Fire Dance (act_pc).
2026-12-23 11:33 — AVISO (sessão das 10:48, retomada após reinício): duas sessões mandaram comandos ao mesmo daemon por volta das 11:31. O menu aberto em q 2030040 foi um X meu. Parei de jogar; quem segue é o turno das 11:30.
Antes de jogar, confira se já há outro turno: `ps -eo pid,etime,args | grep "opencode run"` e se E.frames avança sozinho.
Registro: em Vector, no teste da cena dos caixotes, escrevi 2 vezes em $1EB6 (contra a regra de não escrever na memória). As duas tentativas foram descartadas com S.restore('v2'), ponto tirado antes da escrita; a cena depois saiu só com botões. Falta conferir a gravação com bancada_replay.py antes da próxima entrega.
Fábrica: para sair da plataforma da Flame Sabre (já pega), ir a (4,22), virar para a DIREITA e apertar A várias vezes: o gancho leva a (9,22). Daí o grafo v262 alcança os outros baús. Ponto `fabrica3`.
Ponto `fabrica4` (262, 25,45): Flame Sabre, X-Potion, ThunderBlade pegos. Use `$AP/apt SEGUNDOS arquivo.py` em vez de `ap`: interrompe comando preso sem perder o jogo (nunca lance outro `ap` com um rodando).
Ponto `fabrica5` (263, 6,21): ThunderBlade em Locke, Flame Sabre em Edgar, Remedy pego. Itens em batalha agora guiados pelo cursor em memória ($8947+slot rolagem, $894F+slot linha); antes travava em laço.
11:45 — Ponto `fabrica5` (263, 6,21). Itens em batalha corrigidos (índice = $8947+slot + $894F+slot). Remedy pego. Faltam DragoonBoots, Gold Shld (262), Blizzard, Zephyr Cape.
Todos os baús alcançáveis de 262/263 pegos (Gold Shld, Blizzard, DragoonBoots, Zephyr Cape). Ponto `fabrica6` (263, 5,30). Próximo: achar a passagem pelos gatilhos (36-38,44) do 263 para a sala de Ifrit/Shiva.
Para passar da área alta do 263: ir a (40,31), descer (esteira) e seguir para baixo até (40,42). Ponto `fabrica9`. Dali: baús Tent (42,46), Gold Armor (32,57), Gold Helmet (14,55); gatilhos (36-38,44) descem à sala de Ifrit/Shiva (mapa 264).
11:52 — Ponto `ifrit0` (264, 4,8), encostado no Ifrit (NPC em 3,8): virar à esquerda e A começa a luta. Perdi 1 vez. Aprendi: a sala dos espers é alcançada pelo grafo v263b; Gold Armor/Gold Helmet sem caminho. Ifrit fraco a gelo, Shiva fraca a fogo (Blizzard cura a Shiva).
11:56 — Ifrit e Shiva vencidos (Ice no Ifrit, `luta(pl_ifrit)`), sala 264. rotinas_pc.py reescrito: uma só função de luta, `luta(plano,maxf,log)` com plano(c,s)->('magia','Ice') etc.; nunca embrulhar act/bfight.
Ponto a seguir: `espers1`. Sem Potion no estoque: comprar assim que der. Bio Blaster x2, 11 Fenix Down.
12:03 — Shiva na Celes, Ifrit no Edgar, DragoonBoots no Locke (`reliquia(quem,slot,nome)`). Save point em 270 (25,10): descanso com Tent e save feito, ponto `fab_save`. Caminho: 264 porta (9,5) -> 269 -> (42,12) -> 271 (Number 024 no caminho).
Number 024 vencido (273, NPC em 25,51). Próximo: porta (25,50) -> 274 (tubos dos espers, Cid, carrinho). Poupar PM: usar Tent só em save point.
12:10 — Number 024 vencido (273, 25,51). Break Blade pega. Próximo: porta (25,50) -> 274 (tubos dos espers, Cid, elevador, carrinho). `contra_chefe` escolhe o golpe pelo elemento.
Cena dos tubos feita (274, painel em 10,9): Celes saiu, espers novos 5,6,7,19,20,23. Grupo: Edgar, Sabin, Locke. Ponto `fab_tubos2`. Próximo: gatilho (20,13), elevador do Cid, carrinho, Number 128 no fim.
Edgar Bismark, Sabin Maduin, Locke Unicorn. Mapa 272 (8,55): save point em (3,55), Cid e carrinho ao norte. Ponto `fab_cid`. Sem Potion: só Cure do Locke e Fenix Down no carrinho.
Cena dos tubos (274) feita: virar para cima em (10,9) e A. Celes saiu do grupo; 12 espers (0,1,2,3,5,6,7,8,17,19,20,23). Ponto `fab_tubos`. Próximo: espers novos em Edgar/Sabin/Locke, elevador com Cid (gatilho 20,13), carrinho e Number 128.
Number 128 e carrinho vencidos. Vector (mapa 240): save point em (58,7), Tent usada, ponto `pos128b`. Grupo Edgar 17, Sabin 18, Locke 17, 28174 gil, sem Potion. Próximo: gatilhos (52,39-41) = fuga com Setzer, depois os guindastes (Cranes).
12:15 — Guindastes (Cranes) vencidos com `luta(plcr)`. Setzer no grupo. Em Vector, `segue_ate((52,40),240)` anda e luta parando só em chefe (não use andar/scene: escondem derrota). Cena da aeronave em seguida (Zozo, Terra).
Flashback do Maduin (mundo dos espers, mapa 219, 34,10). Ponto `pos_cranes`. Depois: volta a Zozo, Terra entra no grupo.
23/12 12:36 — Flashback do Maduin concluído (casa em 219, portão em 218). Na aeronave, mapa 6 (16,6), ponto `maduin14`. Próximo: comprar Potion/equipamento, Narshe (falar com Arvis/Banon), depois Sealed Gate.
Rotinas novas: `cena()` passa cena e avisa luta/derrota; `onde()` mostra o estado; `fala(n)` fala com o NPC n.
12:36 — Flashback do Maduin concluído. Aeronave (mapa 6, 16,6), grupo Locke, Setzer, Edgar, Sabin; Terra de volta. Ponto `maduin14`. Próximo: comprar Potion/equipamento, trazer a Terra ao grupo, ir a Narshe falar com Banon e depois à base imperial/portão selado.
Rotinas: `cena()` passa cena e para em luta; `onde()` mostra o estado; `fala(n)` conversa com o NPC n.
12:56 — Aeronave: falar com o leme em (15,7) do mapa 6 virado à ESQUERDA e A decola. `voa(x,y)` voa até a casa do mapa-múndi, B pousa, `av()` mostra posição e ângulo. Pousado em (84,36), ao lado de Narshe (entrada 84,33). `apd.py` corrigido: a interrupção do `apt` não perde mais quadros do log. Conferência da gravação até a aeronave rodando em `ff6/conferencia/`.
13:0x — Nota de quem cuida do serviço: até aqui dois executores rodavam a MESMA sessão ao mesmo tempo (por isso resultados se perdiam e apareciam comandos repetidos). Corrigido: agora só há um. Ponto `troca_de_turno` = estado atual (mapa 30, 108,19), Narshe.
13:15 — Caverna do portão selado (entrada 382 pelo mapa-múndi 169,194, ao leste da base 377). Grupo Terra 0, Edgar, Locke, Sabin. Ponto `selado5`→`selado6`. Ponte de lava (385) atravessada com `vai_c(f,nome,nota)`: busca em largura com estados completos (só botões), serve para qualquer sala com piso que muda. Leme: (14,6), virar à esquerda, A (`decola()`); `pousa(x,y)`, `mundo(x,y)`, `embarca()`. Lojas: `fala(n)`, `compra([(nome,q)])`, `vende`, `fecha()`.
13:20 — Portão selado aberto (cena com Kefka e espers feita). Atma Weapon + Genji Glove no Locke. Ponto `portao1` (384, 10,28). Agora voltar à aeronave pela caverna. Contra Ing/Zombone: Ifrit na Terra e espers no 1º turno (`padrao` já faz). `segue()` passa cena+lutas; `chave_(x,y)` puxa alavanca.
13:30 — Banquete em Vector feito (24 soldados, 88 pontos; o Charm Bangle pede 90). Grupo agora Terra + Locke (0,1); os outros devolveram o equipamento. Ponto `banquete9` (251). Próximo: sair do palácio (recompensas), pegar os baús da base imperial (377->378), ir a Albrook e falar com General Leo no porto. Mapa 5 também é usado como tela de legenda, não só derrota.
13:50 — Thamasa: incêndio e FlameEater vencidos (esper no 1º turno + ataque). Grupo Terra 0, Locke 1, Strago 7. Ponto `thamasa4`. Rotina `vp([(saida),(x,y,'b')])` anda por saídas e baús. Próximo: montanha dos espers, entrada (229,130) do mapa-múndi -> mapa 375, a oeste de Thamasa; chefe Ultros.
14:12 — Thamasa concluída (espers, Ultros, Kefka e Leo). Aeronave de volta em (249,126). Ponto `pos_leo`. Grupo Relm, Locke, Terra, Strago (nv 20-25); todos menos Shadow e Celes disponíveis. Próximo: Continente Flutuante (3 lutadores), comprar antes. `explorador()` explora salas sozinho; S.G['evita'] = casas a não pisar; S.G['plano']=pl_chefe em chefe.
14:15 — IAF, Ultros/Chupon e Air Force vencidos; no Continente Flutuante (mapa 394). Grupo Terra, Sabin, Locke. Leme: pisar em (14,6) e LEFT + A. Ponto `flut0`.
14:16 — Baú (48,15) do mapa 394 = Gigantos (8 mil de dano, derrubou o grupo): NÃO abrir. Voltei a flut2. `flutua()` pisa nos gatilhos do Continente Flutuante.
14:19 — Achado o ponto de salvamento perto do Atma Weapon: mapa 358 (8,10), entrada pelo gatilho (90,43) do 394. Ponto `flut6`.
14:24 — Atma Weapon vencido com `pl_atma` (espers no 1º turno, Shadow arremessa espadas, Sabin AuraBolt, Terra Ice 2). Ponto `atma2`. Próximo: estátuas (mapa 393); na fuga, esperar Shadow até restarem 5 s.
14:26 — Shadow salvo (esperou até o fim do relógio); MUNDO DA RUÍNA: Celes na ilha solitária, mapa 397 (casa). Ponto `ruina0`. Próximo: peixes para o Cid (só os rápidos), depois a jangada.
14:28 — Cid morreu (o piloto gasta ~45 de vida por ida à praia; não insistir). Seguindo de `ruina1`: penhasco (cena), carta, jangada.
14:30 — No continente do Mundo da Ruína, mapa-múndi 1 em (146,212), ao lado de Albrook (140,209). Ponto `ruina3`. Cidades (mapa-múndi 1): Tzen (130,179), Mobliz (237,135), Nikeah (146,76), Kohlingen? (38,45), Narshe (115,33), Zozo (?), Thamasa (251,230), Maranda (69,184), Jidoor (34,156).
14:41 — Tzen: casa do Sabin tem 6 min de relógio; HermitCrab petrifica ao morrer -> Celes com Ribbon + Sprint Shoes. `S.G['pos_luta']` cura depois de cada luta.
14:44 — Sabin recuperado em Tzen (`S.G['foge']=900` foge das lutas com L+R). Ponto `sabin_r`. Próximo: Mobliz (Terra), Nikeah (Edgar), Figaro, Kohlingen (Setzer), tumba da Darill, aeronave.
14:51 — Edgar recuperado (tentáculos vencidos no Castelo de Figaro, mapa 64). Ponto `edgar_r`. Tartaruga: em (47,29) do mapa 90, virado para cima, apertar A sem parar. Próximo: baús, castelo até Kohlingen (NPC 21 do mapa 61), Setzer.
14:56 — Setzer recuperado (Kohlingen, mapa 189->191). Ponto `setzer_r`. Próximo: Tumba de Daryl (25,52) do mapa-múndi 1; chefe Dullahan fraco a fogo.
15:21 — Dullahan vencido (Celes Cure 2/Runic, AuraBolt; plano `pd`). `treina(n,a,b)` faz lutas para subir nível. Ponto `dull2`. Próximo: escada atrás do túmulo -> Falcon.
15:24 — FALCON recuperada! Aeronave voando no Mundo da Ruína. Ponto `falcon0`. Próximo: seguir o pássaro (Maranda/Zozo: Cyan no monte Zozo), Terra em Mobliz, Gau no Veldt, Shadow, Relm (Jidoor), Mog (Narshe), Locke (caverna da Fênix), Strago (torre).
15:39 — Cyan recuperado no Monte Zozo (fica na aeronave). Aegis Shld, Ice Shld, Gold Hairpin, Thunder/Red Cap, Chain Saw pegos. As flags de NPC têm 10 bits (0x300 + campo inteiro): `quem` corrigida.
15:48 — Thunder Shld pego, fora de Zozo (ponto `falcon1`). Indo a Mobliz (Terra). Escada diagonal do Mt. Zozo (9,48)/(9,49): passar na mão.
15:57 — TERRA recuperada em Mobliz (Phunbaba 2x; passagem atrás da estante no mapa 165: (8,14)->(8,16)->(7,17)). Ponto `terra0`. Próximo: Gau no Veldt (160,126) com 3 no grupo; Shadow na caverna do Veldt.
15:59 — GAU recuperado no Veldt (221,102). Ponto `gau0`. Na aeronave em voo, X abre o convés (mapa 11); timão em (15,8) olhando à esquerda = decolar (`decola()`). Próximo: trocar grupo (mapa 12), Mog em Narshe.
16:15 — MOG recuperado em Narshe (casa do Arvis (49,12) -> (67,26) -> ponte -> mina 38 -> 37 -> 44).
16:24 — RELM recuperada em Jidoor (Chadarnook vencido; Magicite Starlet). 437 mil gil -> Partisan/Crystal/Dark Gear/tendas. Moogle Charm (só Mog). Ponto `relm0`. Próximo: Strago na torre dos fanáticos com a Relm.
16:28 — PAUSA pedida por causa do limite diário do plano. Ponto `pausa_limite` (vem logo depois de `relm0`), gravação `ate-relm` (não conferida). Próximo: Strago na torre dos fanáticos com a Relm; faltam Strago, Shadow, Locke e outros, depois a torre do Kefka.

## 24/12/2026 — retomada no Ubuntu (pasta fora de ~/magitek)
04:59 — Ligar o jogo: `$AP/liga.sh [PONTO]` (não há mais serviço). `ambiente.sh` acha a pasta sozinho; núcleo recompilado em `ff6/nucleo2` (o `ff6/nucleo` antigo ficou intacto).
Os arquivos `pausa_limite.zip` e `ff6-gravacao-20261223-ate-relm.zip` NÃO existem no disco: o último ponto real é `relm0` (16:24). Retomei dele.
Achado: a conferência da gravação até a aeronave (`conferencia/aeronave.json`) terminou em `save_do_pacote_igual: false`, sem registro aqui. Causa provada: carregar um estado no LakeSnes não refaz a tabela de FastROM ($420D); todo daemon religado de um ponto jogava em SlowROM. Corrigido em `nucleo_rapido.sh`. As gravações antigas a partir de Albrook não refazem no núcleo comum.
Agora: `pacote(caminho, ponto_base)` grava só o trecho novo a partir de um ponto, com FastROM certo. `S.salva`, `estado` e `pacote` não sobrescrevem mais.
04:55 — STRAGO recuperado (torre dos fanáticos, mapa 362, Relm no grupo). Ponto `strago0`.
05:00 — SHADOW recuperado (caverna do Veldt (207,89) -> SrBehemoth -> Thamasa -> Coliseu (50,17), aposta Striker, lutou Edgar). Ponto `shadow0`. Próximo: Locke na caverna da Fênix (2 grupos).
05:10 — LOCKE recuperado (caverna da Fênix, 2 grupos: Celes/Edgar/Terra/Shadow e Sabin/Relm/Mog/Setzer; a cena de Kohlingen passa sozinha). Pontos `locke0` e `locke2` (mapa-múndi (6,228), ao lado da aeronave, jogo salvo pelo menu). Estado `ff6-estado-locke.zip`, gravação `ff6-gravacao-20261224-ate-locke.zip` (base `relm0`, 411.854 quadros), em conferência. O baú Ribbon (13,20) do mapa 313 e o da (20,40) do 315 ficaram para trás.
Faltam (opcionais): Umaro (Narshe) e Gogo (ilha Triângulo). Depois: torre do Kefka com 3 grupos.
05:16 — Tentativa do Umaro (Mog/Edgar/Terra/Celes, pontos `narshe_r`, `umaro0`, `umaro1`): em Narshe, `vai_mapa(35)` acha o caminho até o penhasco. O Tritoch (30000 PV, só fraco a fogo) não caiu: chegou a 8107 PV, o PM acabou e ataque comum tira ~5. Não insistir com esse grupo: levar Sabin (Fire Dance) no lugar do Edgar e PM cheio. Umaro é opcional. O ponto bom para seguir é `locke2`.
05:41 — Gravação `ff6-gravacao-20261224-ate-locke.zip` CONFERIDA com o conferidor oficial e o núcleo original: `save_do_pacote_igual: true` (411.854 quadros, 30 min; `ff6/conferencia/ate-locke-20261224.json`). Vale de `relm0` a `locke2`; o caminho antes de `relm0` não está coberto.
Cadeia antiga no núcleo SlowROM: do início até `albrook` refaz; `fabrica4`->`fabrica5` NÃO refaz; de `fabrica5` até pouco antes de `selado3` refaz; os trechos que chegam a `selado3`, `selado4`, `selado5` e `selado6` (quadros 2.722.451 a 2.732.904) NÃO refazem, causa não investigada; daí a `relm0` não foi testado (parei a conferência).
Jogo desligado. Próximo: `liga.sh locke2`, equipar Locke, Cyan, Strago e Gau (estão sem nada), subir PM/níveis e ir à torre do Kefka (137,196) com 3 grupos.

## 24/12/2026 06:04 — NOVO OBJETIVO: mapear a ROM do Final Fantasy VI
Decisões repassadas pelo coordenador: (1) o que importa é mapear a ROM; o jogador automático vira meio, não fim; (2) correção do FastROM no núcleo `oracle/lakesnes`: sim; (3) gravação contínua desde o início: não é necessária, bastam trechos conferidos com ponto de partida; torre do Kefka, Umaro e Gogo: decidir pela cobertura do mapa.
Correção do FastROM aplicada (`oracle/PATCHES.md` #2). Bancada em teste nativo: antes 10 OK e 1 falha, depois 11 OK. Os testes oficiais em wasm/página não rodam aqui (faltam ziglang e playwright).
Ferramentas em `repo/tools/rommap`: núcleo com registro (cópia em `ff6/nucleo_reg`), `registra.py` (jogo real), `injeta.py` (injeção de estado em cópia, origem I), `importa_desmontagem.py` (dedução, origem D), `junta.py` (mapa único). Prova: 12.000 quadros iguais com o núcleo original, com registro desligado e ligado (13 comparações do estado inteiro).
A desmontagem everything8215/ff6 já montada no disco difere da ROM em só 8 bytes: serve de dedução para quase tudo; antes desta tarefa a prova por execução era zero.

## 24/12/2026 — turno das 10:32 (jogo retomado de `locke2`, pedido para continuar jogando)
Treino no deserto de Maranda (mapa-múndi 1, pousar em (60,189), andar entre (62,190) e (65,190)): Hoover e Cactrot dão 10.000 gil e 5-10 pontos de magia. `treina_w(n,a,b)`; `sessao(ids,roupas)` troca o grupo e volta. Ponto `treinoB1`: Celes 52, Strago 48, Terra 45, Sabin 46, 900 mil gil. Falta treinar os outros. Depois: torre do Kefka com 3 grupos de 4.
Recarregar rotinas_pc.py sozinho dá recursão infinita: recarregar sempre os três arquivos, ou `ff6/run/nova.sh NOME` para uma função só. Despir os de fora: NPC 30 da sala da aeronave (`despe()`).
Ponto `treinoG1`: todos treinados menos o Gau (Celes 57, Sabin 54, Strago 48, Mog 47, Terra 45, Relm 44, Locke 44, Edgar 43, Shadow 41, Setzer 38, Cyan 36), ~2 milhões de gil. Celes, Locke e Relm têm Life 3/Life 2/Fire 3/Cure 3. Cactrot só morre com golpe certeiro (Sabin, Edgar ou Cyan no grupo; sem eles o grupo perde). A Exp. Egg ajuda. Próximo: comprar Fenix em Jidoor, Narshe com Locke/Celes/Sabin/Terra: esper Ragnarok (Ultima) na loja de armas, Tritoch no penhasco, Umaro.
11:51 — Ragnarok (pedra, ensina Ultima) pego na loja de armas de Narshe; Tritoch e Ice Dragon vencidos (Force Shld); 1,8 mi de gil. `treina_w` agora troca espers sozinha (`roda_esper`). Ponto `treinoH2`: Celes 60, Sabin 58, Relm 53, Terra 50, todos com Ultima e magias de nível 3. Próximo: mesmo treino com Strago/Mog/Edgar/Locke e Shadow/Setzer/Cyan/Sabin; depois torre do Kefka.
12:28 — Treino terminado, ponto `treinoL1`: todos com Ultima e magias fortes; níveis 47 a 65, Gau 41. Próximo: compras (Maranda/Jidoor), 3 grupos de 4 na torre do Kefka (137,196): Celes/Cyan/Edgar/Gau, Sabin/Relm/Setzer/Shadow, Strago/Mog/Terra/Locke.
12:31 — Dentro da torre do Kefka (mapa 334) com 3 grupos (Y troca, `gr(n)`): 1 Celes/Cyan/Edgar/Gau, 2 Sabin/Relm/Setzer/Shadow, 3 Strago/Mog/Terra/Locke. Ponto `torre_k0`. `planta()` desenha a sala. Compras feitas: 95 Tent, 99 Fenix, 99 Potion, 84 Tincture, 4,4 mi de gil.
12:40 — Torre: grupo 1 parado em 334 (27,53), esperando outro grupo pisar em (34,50..53); grupo 2 em cima do interruptor (4,12) da sala 337; grupo 3 venceu o Inferno (410) e segue por 293 -> 354 -> interruptor (12,12) da 337. Ponto de salvamento em 410 (37,17) (entrar com passo longo). Pontos `torre_k0`..`torre_k17`. Rotinas: `entra(x,y)`, `alc()`, `ver()`, `ponto_save()`, planos `pl_torre` e `pl_chefao`. Derrota comum é desfeita sozinha pelo `bfight`.
12:44 — Guardian vencido (291) com o grupo 3. Os três painéis da sala 355 abriram as portas; saídas dos grupos 1 e 2: 355 (31,8) e (47,8), cada um com um chefe antes do ponto de salvamento (355 (64,12) e 354 (12,32)). Receita de chefe: `pl_chefao` (Ultima com todos).
12:46 — Doom (grupo 1) e Goddess (grupo 2) vencidas; ponto `torre_k38`. Sala final = mapa 411, três painéis (103,43), (109,40), (115,42), um por grupo; saídas: 355 (64,6), 287, 354 (12,29). Falta o Poltrgeist com o grupo 3: 291 (12,4) -> 287.
12:48 — As três estátuas vencidas; os três grupos na sala final 411, descansados. Ponto `torre_k46` (falta pisar nos painéis (103,43), (109,40), (115,42)). Kefka: usar `pl_chefao` (Ultima tira ~10.000 de cada parte).
12:49 — KEFKA DERROTADO. Ordem: Celes, Terra, Strago, Relm, Sabin, Mog... O Strago caiu no 1º bloco (entrou o Sabin) e a Terra no fim do 3º (entrou o Mog). Ponto `kefka_vencido`; `kefka0` a `kefka5` antes de cada bloco.
12:51 — FIM DO JOGO: tela "THE END" vista. Ponto `fim` (13.276.614 quadros). Estado `ff6-estado-fim-the-end.zip`. Gravações: `ff6-gravacao-20261224-locke-ate-fim.zip` (base `locke2`, 4.720.966 quadros) e `ff6-gravacao-20261224-kefka-ate-fim.zip` (base `kefka0`, 138.349 quadros).
Conferência com `ff6/conferencia/refaz.py BASE FIM` (núcleo rápido `nucleo2`, compara a memória inteira): `kefka0`->`fim` igual. `locke2`->`fim` rodando em segundo plano, resultado em `ff6/conferencia/locke2-fim.json`. O conferidor oficial (núcleo original) NÃO foi rodado nestas duas gravações.
Pontos ruins (gravados depois de derrota ou com o grupo errado, não usar): `deserto2`, `deserto3`, `treinoC1`, `treinoD1`, `narshe_v1`.
Ficou de fora: Umaro, Gogo, Terrato, o Atma da torre (331, em cima do ponto de salvamento) e os dois NPCs de 335 e 354 (82,33), que devem ser dragões. A torre foi vencida com Ultima em quase todos; níveis 41 a 65.

## 24/12/2026 13:23 — NOVO OBJETIVO: Gogo, Umaro e inimigos novos (pedido de Alysson)
Nota de quem cuida do serviço: `TAREFA.md` reescrita (a antiga está em `ff6/TAREFA-historia-20261224.md`). O jogo volta para `pre_torre0`: mapa 12, grupo Terra/Locke/Strago/Mog, 4,4 mi de gil. `ff6/FIM` renomeado para `ff6/FIM-historia-20261224`.
Lista nova em `ff6/inimigos/faltam.tsv`, feita por `repo/tools/autoplay/inimigos.py`. Próximo: Gogo na ilha Triângulo (mapa-múndi 1, setor x 224-255, y 32-63).
~13:27 — Zone Eater engoliu o grupo (Celes, Mog, Sabin, Terra) na 1ª luta: `pousa(235,45)`, `ate_luta`, `luta(pl_engole)` (todos defendem). Caverna = mapa 276 (10,12). Ponto `opc_gogo0`. Próximo: atravessar 276-280 até o Gogo.
~13:38 — Caverna do Gogo: pontes do mapa 276 atravessadas (Sprint Shoes + Moogle Charm no Mog evitam a queda; rotinas `salta_b`, `tenta`, `guarda`). Genji Armor, Magical Brsh, Red Jacket, FakeMustache pegos. Ponto `opc_gogo3` = sala 279, com ponto de salvamento em (24,4). Próximo: sala 280 -> 277/278 -> Gogo. Karkass vencido; faltam Covert, Ogor, Wart Puck, Tap Dancer, Woolly. `ff6/inimigos/lutas.txt` anota cada luta ganha.
~13:41 — PONTO RUIM: `opc_gogo4` (gravado quando o teto da sala 280 já estava esmagando o grupo). Não usar. Sala 280: teto cai a cada 520 quadros, ~260 livres; rotina `teto(...)`.
13:44 — GOGO no grupo (nv 55; fica na aeronave até ser escolhido). Mapa 278 (8,6), ponto `opc_gogo8`, estado `ff6-estado-opc-gogo.zip`, gravação `ff6-gravacao-20261224-opcionais-ate-gogo.zip` (base `pre_torre0`, 252.282 quadros). Também pego: Thunder Shld. Próximo: vencer Covert, Ogor, Wart Puck, Tap Dancer e Woolly na caverna; depois Umaro com o Mog.
13:45 — Todos os inimigos da caverna do Gogo vencidos (Karkass, Covert, Ogor, Wart Puck, Tap Dancer, Woolly). Warp Stone tira o grupo da caverna (volta ao lado da aeronave). Pontos `opc_gogo9` (dentro) e `opc_voo1` (aeronave em voo). Rotina `cacada([nomes],a,b)` procura inimigos certos; `grupos.py` mostra que grupo sai em cada sala/setor. Próximo: Narshe, penhasco (mapa 35), Umaro com o Mog.
PONTO RUIM: `opc_umaro0` (saiu de Narshe por engano, aeronave à deriva). Usar `opc_voo1`.
13:53 — Dentro da caverna do Umaro (mapa 281, 14,55), ponto `opc_umaro3`. Caminho em Narshe: 32 (22,44)->36->32 (15,57)->(38,1)->33->36->33->34->35; `vai_mapa(35,novo=True,evita=(32,))` a partir do 33. Buraco do penhasco: 35 (9,12), responder Yes. Próximo: Pug, Poppers, Kiwok, Ceritops (281), Anemone, Tomb Thumb (282), depois Umaro.
13:56 — DEFEITO ACHADO: `busca`, `busca2` e `busca3` misturavam no log pedaços de ramos diferentes (volta_estado só cortava o fim do log). O jogo ficava certo, a gravação não se refazia. É a causa provável de selado3-6 não refazerem. Corrigido (`com_ramos`); use `salva(nome)` em vez de `S.salva`: ela recusa log torto.
Pontos com log torto (jogo bom, gravação não refaz): `opc_gogo1` a `opc_gogo9`, `opc_voo1`, `opc_umaro0` a `opc_umaro4`; também o pacote `ff6-gravacao-20261224-opcionais-ate-gogo.zip`. Refazendo desde `opc_gogo0` (conferido igual) com pontos `opc_b_*`.
13:59 — GOGO refeito com log íntegro: pontos `opc_b_gogo1..3`, gravação boa `ff6-gravacao-20261224-opcionais-ate-gogo-v2.zip`, estado `opc-gogo-v2`. Conferido (refaz_pontos.py, opc_gogo0 -> opc_b_gogo3): memória e save iguais. A gravação antiga foi renomeada NAO-REFAZ-. Caverna do Gogo limpa outra vez (6 inimigos). Roteiros em ff6/roteiros/. lutas.txt recomeçou do zero (a antiga é de linha descartada).
14:02 — Caverna do Umaro: Pug, Poppers, Kiwok, Ceritops, Anemone, Tomb Thumb vencidos. Ponto `opc_b_umaro3` (282). Próximo: baús e Umaro (Mog está no grupo).

14:05 — Nota de quem cuida do serviço: `confere_memoria.py` (núcleo original, um quadro a quadro desde o console ligado): Narshe, Kefka de Narshe, espers em Zozo e Albrook (quadro 1.992.232) com 0 bytes de WRAM diferentes. Já em `vector` (2.006.862) a memória difere em 88 mil bytes, e segue diferente até `fabrica7`. A gravação contínua do início só vale até Albrook. Conferência parada aí.
14:03 — UMARO no grupo (nv 53) e Magicita Terrato: entalhe em 281 (40,12) (virar para cima + A) -> 283, NPC 16 (Yes) começa a luta, depois falar com o NPC 17 com o Mog no grupo. Ponto `opc_b_umaro7`, estado `opc-umaro`, gravação `ff6-gravacao-20261224-opcionais-ate-umaro.zip` (base `pre_torre0`), em conferência (ff6/conferencia/opc_b-umaro.log). Objetivos 1 e 2 cumpridos. Próximo: inimigos novos.
Dica: `E.draw()` antes de `view()`, senão a imagem é a anterior.
14:06 — Gravação até o Umaro CONFERIDA (memória e save iguais em 6 pontos, de opc_b_gogo3 a opc_b_umaro7). Agora: caçada no mapa-múndi com `fila(F1)` (rotinas_pc.py); `onde_mundo(nome)` diz setor e terreno.
14:09 — Mapa-múndi da Ruína: TumbleWeed, Gilomantis, Peepers, EarthGuard, Buffalax, Black Drgn, Harpy, Prussian, GloomShell, Maliga, Latimeria, Sand Horse vencidos. Ponto `opc_b_mundo13203572` (aeronave no ar). Próximo: Zone Eater (vencer), floresta dos dinossauros (setor 6,1, terreno 1), depois Doma/sonho do Cyan.
14:11 — Zone Eater, Tyranosaur e Brachosaur vencidos: não falta nenhum do mapa-múndi da Ruína. Próximo: castelo de Doma (171,75; o 178,45 é a casa do pai do Gau) com Cyan, Sabin, Celes, Terra; dormir para o sonho do Cyan.
14:13 — No sonho do Cyan (mapa 317). Entrada: Doma da Ruína (171,75)=mapa 285; cama em 123 (4,12). Grupo Celes, Terra, Sabin, Cyan. Ponto `opc_b_sonho1` (Sabin sozinho, save point em (23,53)). Reunir os três, depois Stooges, trem (319/320), Doma do sonho (126) e Wrexsoul.
14:17 — Sonho: Dream Stooges vencidos; no trem (mapa 143). Vagão 322 tem ponto de salvamento (28,5). Ponto `opc_b_sonho7`. Próximo: vagões 144/321, depois cavernas 319/320 e Wrexsoul.
14:22 — Trem do sonho atravessado: vagão 321, caixas 1f3,1f4,1f5 acesas = (10,7),(8,9),(9,9) virado para cima + A, depois a alavanca (9,5). Ponto `opc_b_trem6` (143, 58,8); saída em (38,8) leva às cavernas 320/319 (PlutoArmor, Sky Cap, Io).
14:25 — Cavernas do sonho (320/319) de armadura Magitek: plano `pl_tek` (Bolt 3/Bolt Beam; sem ele a luta não anda). PlutoArmor, Sky Cap, Io vencidos. Na locomotiva (146): alavancas 1 e 3 ligadas, 2 desligada, sair por (8,13). Ponto `opc_b_mina4`.
14:31 — Wrexsoul vencido (o alvo da possessão está em $33F9; Doom no hospedeiro, depois Ultima). Cyan de volta, SwdTech completo. Ponto `opc_b_cyan` (mapa 123, castelo de Doma).
14:34 — Magicita Alexandr pega (trono de Doma, 123 (25,6)). Saída de Doma: 123 (10,50) -> 285 (28,33) -> descer até (33,63); `vai_mapa` nunca sai para o mundo, usar `sai_mundo()`. Próximo: Castelo de Figaro -> castelo antigo (401-407).
14:35 — Drop vencido (Figaro, mapa 64). Castelo antigo: falar com o NPC 21 (mapa 61, viagem a Kohlingen/Figaro), na pergunta do estrato escolher a 2ª (Stop and explore), depois 61 (35,35) -> 401. Ponto `opc_b_antigo0`.
14:37 — Castelo antigo: Enuo, Goblin, Figaliz e Master Pug (arca 401 (58,43), que dá Graedus) vencidos. Ponto `opc_b_antigo2` (402, save point (22,51)). Próximo: 407/406 (Boxed Set, Lethal Wpn, KatanaSoul, Blue Drgn).
14:39 — Castelo antigo: Boxed Set, Lethal Wpn, KatanaSoul (arca 406 (10,17), por 407 (9,10); dá Offering) vencidos; Odin virou magicita. Ponto `opc_b_antigo12`. Próximo: Blue Drgn em 408 (52,60), por 406 (42,20) -> 408 (36,52).
14:41 — Blue Drgn vencido (408): em 406 (34,14), 5 passos abaixo do trono, apertar A abre a passagem 408 (36,52). Castelo antigo limpo. Ponto `opc_b_antigo15`. Próximo: voltar a Figaro, sair, e ir atrás de Doom Gaze, dragões e torre dos fanáticos.
Onde ficam as lutas de evento que faltam (saiu de `onde_evento.py`, rodado pelo `ap`): Storm Drgn mapa 179 (47,6); Dirt Drgn ópera 232 gatilho (117,27); Red Dragon 315 (20,46) e Gigantos nas armadilhas do 315 ((36,39)); Hidon 405 (23,5); White Drgn 368 (5,9); MagiMaster 364 (8,8); Skull Drgn 354 (82,33); Gold Drgn 335 (82,33); Atma da torre 331 (76,51).
14:43 — Dirt Drgn vencido na Ópera: 237 (72,30) -> 231 (28,24) -> 232, falar com o STAGE MASTER, alavanca (118,27). Ponto `opc_b_opera6`. Próximo: Storm Drgn, mapa 179 (47,6), por Zozo (43,130).
14:48 — Storm Drgn vencido (179; pisar em (48,11), depois falar com ele). Caminho em Zozo: 221 (44,48) -> 225 (21,15) -> 221 (49,36), subir -> 179 -> (18,5) -> 176 (8,11). Ponto `opc_b_zozo10`. Próximo: Thamasa com Strago e Relm (Hidon).
14:54 — Ebot's Rock: Opinicus, Displayer, Hipocampus, Eland, Slatter, Warlock, Cluck vencidos. Gungho em Thamasa (344 (16,7)) libera o Hidon. `ebot()` junta coral; o baú (405 (23,17)) quer mais de 21 de uma vez. Ponto `opc_b_ebot3`.
14:54 — Hidon e Hidonite vencidos (Strago aprende Grand Train se ele usou). Ponto `opc_b_ebot6` (casa em Thamasa, 349). Próximo: torre dos fanáticos (160,126), mapas 359-370: só magia.
PONTO RUIM: `opc_b_fan3` (derrota na torre dos fanáticos).
15:05 — Torre dos fanáticos: Magic Urn e L.10 a L.40 vencidos; na torre "Magic" é o 1º comando (sel corrigido); `andar_torre()` sobe a escada diagonal. Lutas demais: voltar com Mog (Moogle Charm) e Wall Rings. Usar `reabre(ponto)` em vez de S.abre (apara lutas.txt).
15:16 — Torre dos fanáticos: todos os L.xx Magic, Magic Urn e White Drgn (368) vencidos com Terra/Strago/Celes de Wall Ring e Mog (Moogle Charm tira encontros). Genji Shld, Stunner, Force Armor, Safety Bit pegos. Ponto `opc_b_fan19`. Próximo: Gem Box e MagiMaster (364/366).
15:18 — MagiMaster vencido (`pl_mm`: Mog com Life 3), Gem Box pega. Ponto `opc_b_fan21`. Próximo: descer, Red Dragon e Gigantos na caverna da Fênix, Doom Gaze no ar, Coliseu, torre do Kefka.
Arcas com monstro (chests com b[3]&0x10): abertas as de 401/406/353; FECHADAS e alcançáveis: Pugs = 282 (13,34) (caverna do Umaro), Presenter+Whelk Head = 300 (120,9) (tumba da Darill, mundo (25,52)). Sem volta: Telstar 117 (17,18) (acampamento imperial), Specter 153 (22,24) (trem fantasma), Gigantos 394 (48,15) (Continente Flutuante).
15:20 — Presenter e Whelk Head vencidos (tumba). Ponto `opc_b_tumba2`. Próximo: Pugs em 282 (13,34).
15:22 — Pugs vencidos (282 (13,34): entrar por 281 (9,52) evitando os buracos (10,54),(11,53),(15,60)). Ponto `opc_b_nar9`. Próximo: caverna da Fênix (mundo ~(117,156)), Red Dragon em 315 (20,46), 2 grupos.
16:06 — RED DRAGON vencido (caverna da Fênix, 315 (20,46)). Ponto `opc_b_fen31`. Rotinas novas: `ga`, `g2`, `dois`, `gr`. Ordem: G2 em (35,55), G1 em (35,52); G2 em (36,40); G1 em 313 (41,27); G2 45,52 -> 49,12 -> 46,23 -> 313 (46,16) (solta o G1) -> 46,10 -> 29,18; G1 43,12 -> botão 315 (23,19); G2 313 (25,17),(6,19),(8,25),(23,20),(23,7) -> 315 (19,22) -> dragão.
16:08 — saída da caverna da Fênix: G2 315 (16,52) -> 313 salto (8,50) para a direita -> (14,47) leva à aeronave (Warp é proibido). Ponto `opc_b_nave1b`. Próximo: Doom Gaze.
16:10 — DOOM GAZE vencido numa luta só (voando do norte, 7000 quadros). Bahamut. Ponto `opc_b_gaze1`.
16:11 — Orog vencido (298, tumba da Darill). Ponto `opc_b_voo4` (no ar). Próximo: Nightshade (209 (111,18)), Narshe 48/49.
16:12 — Nightshade INALCANÇÁVEL: o gatilho 209 (111,18) só luta com a marca 0x253 apagada; ela acende para sempre ao vencer o Chadarnook (evento 0x14dc3).
16:12 — Veldt conferido (marcas em $1DDD): nenhuma formação dos que faltam está liberada lá. `ff6/inimigos/inalcancaveis.txt` escrito (30). Só resta a Torre do Kefka: Skull/Gold Drgn, Atma, Doom Drgn, Land Worm, Vectagoyle, Junk, Innoc, Madam, Outsider, Prometheus, Siegfried. Gravação `opcionais-ate-doom-gaze` sendo feita.
16:20 — Torre do Kefka com grupos G1 Celes(Gem Box+Gold Hairpin)/Terra/Cyan/Edgar, G2 Sabin/Strago/Locke/Shadow, G3 Mog/Relm/Setzer/Gau, todos com Earrings (Albrook, loja 51, porta (44,12)). Vencidos: Outsider, Madam (304), Junk (292), Atma (331, (76,51)). Ponto `opc_b_ku12`. G1 parado em 292; falta G2 pisar em 292 (87,12).
16:22 — Innoc e Prometheus vencidos (352). Ponto `opc_b_ku23`. Botão 292 (87,12): vir de cima (87,11). 409: (5,12) subindo leva à saída (0,7).
16:24 — Doom Drgn (295, G1) e Land Worm (293, G3) vencidos. Ponto `opc_b_ku34`. Caminho do G3: 334 esteira (55,24) desce -> (52,47) -> 339 (30,12) -> 410, pisar (8,14) vindo de cima -> (29,28) -> 293 (29,58) -> 334 (37,51) -> 293 (52,2) -> 354. Próximo: Skull Drgn 354 (82,33).

## 16:29 — OBJETIVO DOS OPCIONAIS CUMPRIDO
- Gogo e Umaro no grupo. Lista de inimigos zerada (`falta.sh` diz `restam 0`): os alcançáveis foram vencidos; 31 anotados como inalcançáveis, com motivo, em `ff6/inimigos/inalcancaveis.txt`.
- Nesta última parte: Pugs, Red Dragon, Doom Gaze (Bahamut), Orog, Outsider, Madam, Junk, Atma, Innoc, Prometheus, Doom Drgn, Land Worm, Skull Drgn, Vectagoyle e Gold Drgn. Os 8 dragões caíram (Magicita Crusader).
- Caminho do G2 na torre: 338 (5,60) -> 331 Atma (76,51) e ponto de salvamento -> (81,60) -> 329 (109,8) -> 409, subir (5,12) -> (0,7) -> 334 (17,50) -> 292, botão (87,12) vindo de cima -> (90,7) -> 334 (23,47) -> 294 -> 335 Gold Drgn (82,33).
- Conferência dos inalcançáveis: portas a partir do mundo da Ruína, eventos que carregam mapas, marcas do Veldt ($1DDD) e tabela do Coliseu.
- Ponto `opc_b_fim` (335 (82,34)), estado `ff6-estado-opc-inimigos-completo.zip`, gravação `ff6-gravacao-20261224-opcionais-ate-torre-kefka.zip` (base `pre_torre0`). Conferência em `ff6/conferencia/opc_b-torre-kefka.log`.
- Ramos descartados, não usar: `opc_b_kt*`, `opc_b_ku0`, `opc_b_ku17`, `opc_b_fen19` a `fen21`, `opc_b_fen24`, `fen25`.
- Código enviado ao branch `claude/autoplay-pc` (commit 19efe5b).
16:33 — Conferência da gravação final: igual em `opc_b_ku3`, `ku13`, `ku25`, `ku36` e `opc_b_fim` (memória inteira e save). `ff6/FIM` criado.

## 27/12/2026 05:51 — NOVO OBJETIVO: todos os itens, equipamentos e espers (pedido de Alysson)
Nota de quem cuida do serviço: `TAREFA.md` reescrita (a anterior está em `ff6/TAREFA-opcionais-20261224.md`); `ff6/FIM` renomeado para `ff6/FIM-opcionais-20261224`.
Hoje, a partir de `opc_b_fim`: Warp para a aeronave, grupo Gogo/Terra/Umaro/Celes, pouso em (60,189) e jogo salvo no espaço 2 (o espaço 1 ficou igual). Ponto `opc_b_gravado`, gravação `ff6-gravacao-20261224-opcionais-ate-save-gogo-umaro.zip`.
Unidades `ff6-orig-*` são conferências minhas no núcleo original; deixe-as rodar.

06:02 — Nota de quem cuida do serviço: `TAREFA.md` ganhou uma segunda parte (voltar a pontos antigos para o que ficou para trás). Leia antes de criar `ff6/FIM`. Pontos novos `nuvem_*` criados.

06:03 — Nota de quem cuida do serviço: `TAREFA.md` tem agora quatro partes, em ordem: itens; voltas ao passado; trecho Albrook-Relm; variações do jogo. `ff6/FIM` só depois das quatro.
06:08 — Lojas da Ruína compradas (Maranda, Tzen, Albrook, Thamasa, Kohlingen, Nikeah, S. Figaro, Castelo de Figaro (53,58), Jidoor); espers Sraphim (Tzen, 10 gil), ZoneSeek e Golem (leilão), Palidor (praia, mapa 398). Tudo o que tínhamos já foi vestido e os 26 espers já foram equipados. Ponto `itens_vestidos1` (aeronave, mapa 11, Locke/Shadow/Sabin/Setzer).
Rotinas novas (fim de rotinas_pc.py): `cidade(x,y)` (sai de onde estiver e voa), `lojinha(porta,npc,lista)`, `leiloes()`, `levas('itens_vX')` (veste o que falta com o grupo atual, salva ponto por leva; registro em `ff6/itens/vestidos.json`), `a_vestir()`.
`python3 repo/tools/autoplay/fontes.py ROM ff6/conferencia/libbench.so ff6/run/pontos/PONTO.zip ff6/itens/itens.tsv` diz de onde ainda sai cada item que falta (Veldt, setores, salas, Coliseu, baús).
Próximo: Raiden (castelo antigo, 408 NPC 17 em (52,41)), baús de Narshe 30 e porão de S. Figaro 87, roubos com o Locke (Veldt e caverna do Gogo), Coliseu, torre do Kefka (baús e estátuas).
06:25 — Narshe com o Locke: casa trancada (falar com o NPC invisível na porta (52,38), entrar em (52,37)): ThiefKnife, Hyper Wrist, Sneak Ring. Cursed Shld: morador de cama, mapa 30 NPC 41, falar de (86,45) para a direita. O Locke usa Cursed Shld + Ribbon + Sneak Ring em todas as lutas; o contador de lutas é $1DD5 (`maldicao()`), vira Paladin Shld em 256.
Roubos: `ladrao([itens],a,b)` anda e rouba (tentativas falhas são desfeitas; $B5=5 marca o instante do roubo), `queda(item,monstro)` repete a luta até o item cair. Já saíram Dirk, Flail, Hardened, MithrilBlade, Ashura, Murasame (caverna do Gogo, 1ª sala 276), Rising Sun e Air Lancet (monte Zozo), RegalCutlass e Iron Armor (porão de S. Figaro, 74 (48,37) -> 86 (48,32) -> 87).
Raiden obtido (408 NPC 17; o Odin já tinha sido equipado, ponto `itens_vA5`). 27 espers. Rotina `forma([ids])` troca o grupo na aeronave e veste para lutar.
06:45 — Veldt (221,102): `veldt([itens],(221,102),(222,102),seg=480)` percorre as formações em sequência (uma volta tem ~54 lutas; a formação depende do número de lutas, não da espera). Iron Helmet (HeavyArmor) e Mithril Claw (Exocite) roubados; falta Head Band (Iron Fist, formações 96/100). Maldição 160/256. Ponto `itens_veldt16648191`. Rodar com `$AP/apt 585` quando o PC estiver carregado.
07:20 — Coliseu completo (`aposta(item,lutador)`; Terra com Genji Glove, Atma Weapon e Drainer): Ogre Nix, Assassin, TortoiseShld, Cat Hood, Coronet, Thornlet, Charm Bangle, Nutkin Suit, Titanium, Merit Award, Mirage Vest, Air Anchor, Economizer, Rename Card, Marvel Shoes, todos vestidos antes de apostar. Paladin Shld conquistado (ponto `itens_paladin17116931`, lutas com Peepers em (72,240)). Pacote `ff6-gravacao-20261227-itens-ate-coliseu.zip`. Cursed Ring e Paladin saem do mesmo Cursed Shld, que é único.
Falta: vestir Hardened (Shadow), Murasame e Ashura (Cyan), Mithril Claw (Sabin); torre do Kefka: Rainbow Brsh (334 (37,45)), Fixed Dice (304 (33,35)), Excalibur/Aura Lance/Sky Render (estátuas); Ragnarok (roubo na última luta).
Torre do Kefka refeita com os 3 grupos (G1 Celes/Cyan/Terra/Edgar, G2 Sabin/Locke/Strago/Shadow, G3 Mog/Setzer/Relm/Gau): Fixed Dice, Rainbow Brsh, Sky Render (Doom), Excalibur (Goddess) obtidos e vestidos. Alavanca 334 (33,53): de (34,53), virar à esquerda e segurar A por 8 quadros. `chefe_queda(item,direção)` repete o chefe até o item cair. Ponto `itens_torre39`.

## 07:40 — PRIMEIRA PARTE CUMPRIDA (itens, equipamentos e espers em opc_b_gravado)
- 238 de 255 itens obtidos, 198 de 215 equipáveis vestidos, 27 de 27 espers. Os 17 que faltam estão em `ff6/itens/inalcancaveis.txt`. Contagem: `python3 repo/tools/autoplay/conta_itens.py`.
- Aura Lance (Poltrgeist, Mog), Excalibur (Goddess, Locke), Sky Render (Doom, Cyan). Ragnarok: roubo comum da "Girl" no 3º bloco da luta final; entra no saco da batalha e a Celes a equipou contra o Kefka (`troca_mao(casa,posição)`), dando o último golpe com ela. Depois de `troca_mao` aperte B para fechar o menu.
- Jogo salvo no espaço 3 (ponto `itens_salvo3`, 354 (12,31)); espaços 1 e 2 iguais ao que eram.
- Gravação única `ff6-gravacao-20261227-itens-completa-ate-the-end.zip` (base `opc_b_gravado`). Conferência: `ff6/conferencia/itens-3.log`.
- O ponto do THE END chama-se `fim_itens` (fora do prefixo de propósito: nos créditos a memória do inventário vira outra coisa).
- Pontos de ramos descartados em `ff6/run/pontos/descartados/`.
Próximo: SEGUNDA PARTE (voltar no tempo), pontos `volta_*`, tabela `ff6/itens/voltas.tsv`. Plano: Cursed Ring a partir de `itens_col5`; espada Ragnarok e Illumina de `ragnarok0`; lojas do Mundo do Equilíbrio, Leather Hat, LeatherArmor, Hair Band e Kung Fu Suit de `narshe0` (30.926 gil, aeronave); Coin Toss de `selado3`/`pos_portao`; depois os 31 inimigos.
07:55 — Voltas feitas (tabela `ff6/itens/voltas.tsv`): Cursed Ring; espada Ragnarok e Illumina; Leather Hat, LeatherArmor, Kung Fu Suit. Em andamento, linha `volta_lojas_*` (base `nave4`): comprados e vestidos Epee, Morning Star, Hawk Eye, Magus Hat, White Dress, Hair Band, Mithril Helm, Kung Fu Suit, Kotetsu, Forged. Kodachi e Blossom estão no saco e são só do Shadow, que entra no Continente Flutuante: de `volta_lojas_v4` (Blackjack), leme com opção 0, 6 lutas da força aérea, ir a (22,6) no convés (Ultros/Chupon, Air Force), mapa 394, NPC 27.
`nave4` abre com a pergunta do leme já na tela: `segue(6000,[1])` decola. Trocar grupo na Blackjack: X no ar, 6 (20,6) -> 7 (40,18) -> NPC 26, `grupo(ids,ordem de $1EDE)`.

## 08:03 — SEGUNDA PARTE, ITENS: CUMPRIDA
- Os 17 itens inalcançáveis na partida principal foram obtidos e vestidos em 5 voltas (`ff6/itens/voltas.tsv`, listas `ff6/itens/volta-*.tsv`). Somando partida e voltas: 255/255 itens, 215/215 equipáveis, 27/27 espers.
- Conferidas com `ff6/conferencia/voltas.sh` (memória e save iguais): log `voltas-itens.log`. A gravação completa até o THE END também (`itens-3.log`, 7 pontos).
- Blackjack: no convés, ir a (22,6) depois das 6 lutas da força aérea; Shadow é o NPC 27 de 394. Coin Toss: em `pos_portao` o NPC 24 do mapa 7 troca o grupo.
Próximo: os 31 inimigos de `ff6/inimigos/inalcancaveis.txt`, pontos `volta_ini_*`. Começar por Wirey Drgn e Gigantos (394, de `volta_lojas_shadow2`), depois os do mapa-múndi do Equilíbrio (Rhodox, FossilFang, ChickenLip, Over Grunk, Intangir, Grenade) com a Blackjack de `volta_lojas_v4`.

## 09:15 — SEGUNDA PARTE, INIMIGOS: 27 de 31 vencidos em voltas, 4 impossíveis
- Tabela `ff6/inimigos/voltas.tsv` (inimigo, base, ponto, gravação); os 4 sem jeito em `ff6/inimigos/impossiveis.txt` (Guardian, Colossus, CzarDragon, Soldier 377). Mega Armor já tinha caído na partida principal (banquete, 23/12).
- Intangir: Terra com Stop (esper Golem, leilão de Jidoor, 20 mil) — parado não revida (`pl_intstop`). Gigantos: Phantom no Locke (invisível = imune a golpe físico). Specter: uma Fenix Down (`item_monstro`).
- Linha do Sabin de `nuvem_sabin_acamp`: Doma, acampamento, floresta 132-135, estação 140, trem 145/142/149/141/147 (comida cura)/151/153. Alavanca do vagão: em (28,5) do 149, virado para cima, A.
- Hornet: mapa 72, de `nuvem_espaco_1219`. Trilobiter: mapa 69, com a Blackjack no Equilíbrio tardio (0,(75,102)). Nightshade: 209 (111,18) virado para cima + A, de `owz1`.
- ERRO MEU: `reabre` cortava `lutas.txt` nas lutas à frente do ponto, e ao voltar para o começo a lista bruta da partida principal foi perdida. Corrigido (o que sai vai para `lutas-cortadas.txt`) e refeita a partir das gravações com `ff6/conferencia/refaz_lutas.py` em `ff6/inimigos/lutas-partida-principal.txt`.
- Rotina `usa` corrigida: posição no menu vem de $1850 (o grupo pode ter buracos). Não usar `M` como nome de rascunho no daemon: é a tabela de botões.

## 27/12 09:55 — novo turno (o anterior acabou no limite de 4 h, no meio da quarta parte, sem anotar)
- Quarta parte já começada pelo turno anterior: 203 variações em `ff6/variacoes/feitas.tsv` (magias, espers, Blitz, SwdTech, ferramentas, danças, itens em luta, arremessos, rages), conferência em `ff6/variacoes/conferidas.tsv` (`confere.py` pula o que já está lá). Rotinas `var`, `var_esper`, `ac_swd`, `ac_pos`, `ac_slot` no fim de rotinas_pc.py; bases `var_g1`..`var_g4` (em luta), `var_g*_nave`, `var_c1`. `ff6/variacoes/lista.tsv` ainda NÃO foi escrita.
- Terceira parte: `albrook_relm0.py` rodando em segundo plano; até `navio1` só falham `fabrica4`->`fabrica5` e `selado2`->`3`->`4`->`5`->`6` nos dois núcleos. Regravar com `hist_*`.
10:06 — Terceira parte: buracos regravados no núcleo atual, conferidos com 0 bytes de diferença: `selado2`->`hist_selado6` (Coin Toss e X-Potion; gravação `...-hist-selado2-selado6.zip`, log `conferencia/hist-selado.log`) e `fabrica4`->`hist_fabrica5` (Remedy, armas trocadas; `...-hist-fabrica4-fabrica5.zip`, `hist-fabrica.log`). Os pares depois de `edgar_r` ainda estão sendo testados; no fim rode `le_albrook_relm0.py` e regrave os NENHUM novos.
Rotina nova: `segue_grafo(RUN+'/v262',alvo)` anda por uma varredura .ar lutando no caminho. Busca de piso móvel: `vai_c` com seg=90 a 200 (60 é pouco com o PC carregado).

## 10:40 — TERCEIRA PARTE CUMPRIDA
- 221 pares de pontos de `albrook` a `relm0` testados (`conferencia/albrook-relm0-limpo.tsv`): 216 repetem no núcleo antigo `ff6/nucleo` (jogar essas gravações nele), 5 não repetiam em nenhum e foram regravados no núcleo atual (`hist_*`, ver acima).
- Quarta parte em andamento. `repo/tools/autoplay/lista_variacoes.py` escreve `ff6/variacoes/lista.tsv` (roda de novo a qualquer hora; `lista_variacoes.py Loja` mostra o que falta de um tipo). Conferir: `N=3 python3 ff6/variacoes/confere.py`.
- Dois jogos auxiliares: `ff6/run2` e `ff6/run3` (mesmos pontos, `AP_RUN` próprio). Ligar: `AP_RUN=$MAGITEK/ff6/run2 python3 $AP/apd.py --ponto var_c1 &`, depois os três arquivos de rotinas. Sempre recarregar os TRÊS, nunca só rotinas_pc.py.
- Slots: o sorteio é a tabela C0FD00[$72], $72 anda a cada uso; trinca fecha se sorteio&máscara==0 (7: 1F, dragão: 3, barra e nave: 1). `ac_slots((a,b,c))`. Falta só o Joker Doom (777), que pede 16 usos na mesma luta.
- Bases novas: `var_c1`..`var_c4` (mapa-múndi, grupos 1 a 4), `var_ap3` (deserto, 54 magias, Morph cheio), `var_g7` (luta com Hoover), `var_magia_w_wind` (três com vida < 1/8, para os ataques desesperados), `var_rua_CIDADE` (Ruína).

## 11:25 — Quarta parte: 391 de cerca de 977 variações feitas
- Prontos: magias, espers (falta Odin), Blitz, SwdTech, ferramentas, arremessos, Umaro (3), quase todos os itens em luta. Lojas 53/87, menus 11/14, Coliseu ganho e perdido, derrota (game over), tela de nome, X Magic, Row, Defend, Fuga.
- Ataques desesperados gravados: Edgar, Relm, Strago, Setzer. Exige `$3A3F`>=3 e vida < 1/8 (bit 2 de `$3EE5`), 1 chance em 16, uma vez por luta. `desesperado(ponto,personagem,tentativas)`. Gau e Umaro não têm.
- Escolhas: `escolhas_linha.py itens_salvo3 5` refaz a partida e congela cada pergunta em `esc_FALA_QUADRO` (tabela `ff6/variacoes/escolhas.tsv`); `todas_escolhas(seg)` grava cada resposta que falta.
- Veldt (jogo principal): laço `salta_veldt` a partir de `var_veldt<quadro>`, log em `ff6/variacoes/veldt.log`; 40 rages às 11:21. Não mandar outro comando ao principal enquanto roda. Derrota no Veldt volta ao último save e perde os rages: a rotina agora desfaz.
- Falta: rages, lores (19), Odin, danças Earth Blues e Water Rondo, 9 desesperados, lojas do Equilíbrio, histórias (Cid, Shadow, banquete, ordem dos cenários), Slots 777, Coin Toss, Health/Shock/Possess/MagiTek, leilão.
11:56 — Cid: o A no Cid sorteia os peixes de novo (flags 0x369 rápido +32, 0x36A +16; vida em $1FD0, morre em 0, salvo em 256, perde 1 por segundo). Falar de (99,38) virado para a direita; de (100,39) não responde. Com Sprint Shoes na Celes e insistindo até sair 17 e 18 juntos, ganha cerca de 10 a cada rodada. Script em /tmp/opencode/k9.py, pontos `var_cid_r*`; quando salvar, `var_cid_bom`.
Lores que faltam: o Dark Force (formação 425, torre do Kefka mapa 304, e também no Veldt) usa 15 dos 19. Fora dele: Aqua Rake/140-150 em outros, 141 Master Pug/Blue Drgn, 145 Mover, 154 Doom, 157 Junk, 161 Hidon. O Strago precisa estar no grupo e vencer a luta.
Quarto jogo auxiliar: `ff6/run4`.
12:26 — Cid salvo (`var_cid_bom`, vida 265 em 20 rodadas) e Cid morto gravados; Shadow salvo e perdido; banquete baixo (48), médio (63) e máximo (partes 1 e 2; falta voltar à mesa em (80,20) do mapa 251, com 78 pontos).
Lores: 19 de 24 gravados. O Strago aprendeu 14 no Dark Force (`var_lores_c`; luta-base `var_gl`, índice do menu = número do lore). Faltam 2 Aqua Rake? ver lista: CleanSweep (Blue Drgn/Master Pug), Pearl Wind? conferir com `lista_variacoes.py Lore`.
Telas: título, carregar, salvar, barraca, leilão (3), Warp Stone. Megalixir, Magicite, Super Ball e Smoke Bomb não têm uso no menu (tabela de itens) e saíram da lista. Veldt: 143 rages às 12:19. `var_liga` = console recém-ligado.

## 13:00 — 683 de 980 variações feitas, e as 683 conferidas (memória e save iguais)
- Banquete nas três faixas (48, 63 e 86 pontos), Cid salvo com a jangada, Cid morto, Shadow salvo e perdido, leilão, título e carga.
- Rages: 191 aprendidas (`var_veldt21073276`), luta-base `var_gr2` (a anterior é `var_gr1`), gravadas por `ff6/variacoes/rages2.py` nos jogos 3, 5 e 6. Prova: comando 16 ou 44 com o rage certo em $33A8.
- Perguntas e lojas que faltam: `ff6/variacoes/alvos.py` usa `mapas.tsv` (em que mapa está cada ponto salvo; `indice.py` atualiza) e vai até o NPC. O que não deu está em `alvosb.log`: faltam pontos em Mobliz do Equilíbrio, casa do Returner, trem, Narshe com lojas abertas, túmulo da Daryl (9b3 a 9c3).
- Desesperados: rodando no jogo 4 (`desesp.log`), com tempo diferente a cada rodada (`SEM_D`).

## 13:20 — cerca de 745 de 979 variações feitas (683 já conferidas, o resto conferindo em `confere.log`)
- Novas: 191 rages (`rages2.py`), Odin (27/27 espers), GP Rain, Shock (Leo), Health (Banon), MagiTek (jogo novo a partir de `var_liga`), Fight, Leap, Cyan Back Blade, Earth Blues, os 4 sonhos do Shadow (estalagem do Coliseu, `var_col3`), ópera com letra errada e com o tempo esgotado.
- `repo/tools/autoplay/congela_menu.py INI FIM COMANDO SAIDA NUCLEO` refaz uma gravação e congela quando um comando de luta, um mapa (`mNNN`) ou uma fala (`fNNN`) aparece. `traca_mapas.py` escreve as trocas de mapa e congela pontos `tr_QUADRO`.
- Uma gravação de Earth Blues saiu errada (era Dusk Requiem) e foi para `descartados`; a certa usa `var_gmog2`.
- Em andamento: `var_cen0` (escolha de cenário, fala 0x170), Veldt (204 rages; já repete muito), desesperados no jogo 4, perguntas e lojas (`alvos_2/3/6.py`).
- Faltam: Water Rondo (só debaixo d'água: mapas 113, 156, 190), Runic absorvendo (o Runic entra, falta magia absorvida com PM abaixo do máximo), Possess (fantasma do trem), 777, lores CleanSweep, Big Guard, ForceField, Pep Up, GrandTrain, os três cenários, Vargas com outro grupo e os finais.

## 13:40 — 834 de 976 variações feitas (808 conferidas sem falha; 26 conferindo em `confere.log`)
- Inscrições do túmulo da Daryl: todas (letras lidas em `var_letras`, lápide em `var_lapide2`). Cartas de Mobliz: as cinco (`mob2.py`: ferido na casa 165, correio na 163; a carta seguinte só chega depois de abrir uma loja ou dormir).
- Desesperado novo: Sabin Tiger Break. Rages: 209 conhecidas no Veldt; bases de luta `var_gr1`, `var_gr2`, `var_gr3`.
- Ruas do Mundo do Equilíbrio com pontos `var_rua_eq_*` (Mobliz, Kohlingen, Figaro, Narshe, Returners, mercador `m35`, `m93`, `m61`, cocheiras). `varre_lib.py` tem `varre(base,seg)`: entra em todas as salas e grava lojas e perguntas pendentes; usar sempre `com_ramos(varre)(base,seg)`, senão dá LOG TORTO.
- Runic: arma da Celes trocada para Enhancer (`var_gru2`); o comando entra mas a magia não foi absorvida e o PM não subiu. Próxima ideia: magia inimiga ou alvo que o Runic aceite.
- Lojas que faltam: 0 a 4 (Narshe e Figaro no começo do jogo), 27, 37, 38, 39 (Shadow em 115), 64, 68 a 71, 82, 85, 86. As 68 a 70 só têm Dirk e talvez não existam em jogo (conferir na ROM).
- Faltam ainda: lores CleanSweep, Big Guard, ForceField, Pep Up, GrandTrain; Water Rondo; 777; Possess; desesperados de Terra, Locke, Shadow, Celes, Mog, Gogo; seleção de grupo; três cenários (procura em `cen1.log`, sai `var_cen0`); Vargas com outro grupo; os três finais. Rename Card, Sleeping Bag e Tent em luta e Revivify, Eyedrop, Echo Screen no menu.

## 13:46 — 846 de 976 variações feitas (840 conferidas sem falha; as 6 rages mais novas ainda por conferir)
- Os três cenários gravados a partir de `var_cenarios` (tela de escolha, mapa 9, quadro 175268): Locke abre no mapa 75, Sabin no mundo, Terra no mapa 113.
- Lojas novas: 9, 10, 11, 17, 18, 19, 37, 38, 47, 64, 83. Rages com base `var_gr4` (`rages4.py`); 211 ou mais conhecidas.
- Lojas 0 a 3 pedem a flag 6b apagada (Narshe antes do Arvis) e 4 e 82 pedem a flag 48 apagada (primeira visita a Figaro): `congela_menu.py - albrook m055 var_fig0 nucleo2` procura esse ponto (`fig0.log`). As 68 a 71 são a Narshe das Ruínas (só Dirk nas 68 a 70), sem vendedor visto até agora.
- Vendedor do trem (loja 85, escolha 2d0): em `volta_ini_trem4` o NPC 29 só diz a fala 2cb; tentar em outro momento do trem.
- Para retomar o Veldt: abrir o `var_veldt*` mais novo e rodar `veldt_laco.py`.

## 13:48 — 849 de 976 variações feitas, 846 conferidas sem falha
- Trem fantasma: vendedor gravado (loja 85 e pergunta 2d0; chegar ao lado do NPC 29, que anda: `tm2.py`). Em `volta_ini_trem4` os fantasmas 16, 17, 19 e 20 não entram no grupo (falas 2ae e 2cb). O que entra é o NPC 22 em (6,8) do mapa 145, com a flag dele ligada em outro vagão; responder "Sure" dá o comando Possess (`ps.py` faz a procura; falta rodar em `volta_ini_trem5`).

## 13:50 — fim do turno: 849 de 976 feitas, as 849 conferidas sem falha
- Possess: o fantasma que entra no grupo é o NPC 22 em (4 a 6, 8) do mapa 145, entrando por (58,8) a partir de `volta_ini_trem3`. As duas tentativas (`ps6.py`) caíram em luta de encontro antes de chegar nele e gastaram o tempo; dar mais tempo (300 s) ou variar a espera até não haver encontro. Depois: responder "Sure" (grava a escolha 2cc), abrir luta e usar o comando 28 (0x1C).
- `fig0.log`: se `ff6/run/pontos/var_fig0.zip` existir, é a primeira entrada em Figaro (lojas 4 e 82).
- Próximo turno: Possess e 2cc; lojas 0 a 4 e 82; Runic; desesperados de Terra, Locke, Shadow, Celes, Mog, Gogo; lores que faltam; Water Rondo; 777; Vargas com outro grupo; os três finais.

## 27/12 14:50 — cerca de 872 de 976
- Prontos hoje: Possess e pergunta 2cc (`var_fant`, `var_fant_luta`), seleção de grupo, Eyedrop no menu, Runic absorvendo (Slow de um aliado; com Fire a armadura Minerva cura em vez de dar PM), os 12 ataques desesperados, lores CleanSweep, Pep Up e GrandTrain, Water Rondo.
- Ataque desesperado: decide no PRIMEIRO sorteio do comando Fight: tabela C0FD00[$BE+1]&15==0. `ff6/variacoes/dv11.py` (`des6`) espera o contador parar e varia a espera. Demi e W Wind não miram aliado; Bio e Poison envenenam e matam; Marvel Shoes regenera e estraga a base.
- Buscas que voltam a fotos: `S.abre(base)` e só depois `com_ramos(f)(...)`, senão LOG TORTO.
- `ap` só mostra a saída no fim do script.
- Mog no Mundo do Equilíbrio: Narshe (52,37) -> casa 30; ponte (49,37); 21 (31,22); minas; 23 (9,20), ficar PARADO até o Mog reagir, falar com o NPC 28. Pontos `var_wolf0`..`7`, `var_mogeq0`..`4`, `var_mogret0`, `1` (Returners), `var_gwr` (rio).
- Hidon: base `var_hidon0`; usa GrandTrain quando fica sozinho. Big Guard: Mover, formação 429 do Veldt com o grupo do Strago (`lv2.py`).
- Pontos `tr_QUADRO` a cada 6000 quadros de 125320 a 1349008 (mapas em `traca_1..4.log`): começo do jogo, para lojas e perguntas antigas. Jogos auxiliares 7 e 8 criados.
- Rename Card, Sleeping Bag e Tent não têm o bit de uso em luta (20h) na tabela de itens: impossíveis em luta.

16:35 — Quarta parte, tarde:
- Todas as 301 perguntas gravadas. Lojas 0-4, 39 e 82 gravadas; 068-071 e 086 impossíveis (em `impossiveis.tsv`, com o motivo).
- Lore Big Guard: não precisa do Mover. O rage EarthGuard do Gau usa o golpe e o Strago aprende (`bigguard.py`, ponto `var_bg1`). ForceField: só a estátua Doom usa; exige o Strago no grupo que a enfrenta (travessia `var_ts*`).
- Rages: os que a partida perdeu vêm de outras linhas do tempo, cada uma com seu Veldt: `var_rlp*` (Mundo do Equilíbrio, minas de Narshe com a formação 380 e outras), `var_rlb*`, `var_rlc*`, `var_ns2` (Nightshade). `rage_linha.py` faz a luta-base e grava uma lista de rages.
- Veldt: a cada passagem o jogo sorteia uma formação do bloco de 8; uma formação pode ter só 1/8 de chance. `salta3.py` refaz a espera até sair a certa.
- Final com os 14: gravado (base `itens_kefka_vencido`). Depois do Kefka basta apertar A por ~140 mil quadros.
- Torre com 3 grupos à vontade: de `itens_salvo3`, Warp Stone volta à aeronave (estátuas continuam mortas, chaves zeram), ponto `var_to1` = tela de formar grupos. `torre3.py` refaz a travessia por trechos (`torre('var_tm')`, `torre('var_ts')`).
  - `var_tm*`: Celes, Edgar e Setzer, um por grupo (final com o mínimo). `var_ts*`: 12 sem a Terra, estátuas vivas (final sem Terra e ForceField).

## 27/12 17:47 — cerca de 960 de 976, mais 13 impossíveis
- Gravados desde as 16:35: Big Guard, ForceField (`Lore 15`: a estátua Doom usa no Strago; o golpe custa 24 PM, descansar antes), Revivify no menu, Final com os 14, Final sem a Terra (até o THE END) e os rages Scullion, Didalos, Veteran, Coelecite, FossilFang, Dark Side, Over Grunk, Intangir, Grenade, Spectre, Rinn, Insecare, 1st Class, Wild Rat, Rhodox, ChickenLip, Steroidite, Muus, Nightshade, Abolisher, Gigantos, Wirey Drgn e Gobbler.
- Vargas com grupo diferente: impossível (o grupo é sempre Terra, Locke e Edgar), em `impossiveis.tsv`.
- Final com 3: a primeira gravação saiu FALSA (parou na tela "Determine order", porque "End" é sempre a linha 13). Foi tirada da `feitas.tsv` e guardada com o nome `invalida-final_grupo_minimo_3.zip`. `final.py` agora exige a luta aberta e a formação 514 vencida. Com o plano de quatro (`pl_chefao`) os três perdem; `kefka3.py` tem o plano para três.
- Torre: `torre3.py` faz os trechos a até r; `final.py` faz a ordem, a luta e o THE END.
- Over-Mind: só vem depois de 172 lutas no Veldt a partir de `var_om21` (`vover.py`, auxiliar 7).
- Telstar: linha `var_te*` a partir de `volta_ini_telstar` (acampamento, Doma, Floresta Fantasma, trem, Baren, Mobliz, Gau). `seguro.py` repete um trecho com esperas diferentes até o grupo sobreviver.
- O Gau some depois do Leap: `volta_gau` antes de `rage_linha`.

## 27/12 18:35 — linha do Telstar passou do trem fantasma (`var_te33`), jogo principal
- Final com 3 conferido (THE END). As 961 variações feitas estão conferidas. Faltam só os rages Telstar e Over-Mind.
- As DUAS saem da mesma linha `var_te*`: a formação 61 (Telstar) e a 78 (Over-Mind + StillGoing) já estão marcadas no Veldt dela. O `vover.py` (auxiliar 7) foi parado por isso.
- `/tmp/opencode` foi negado neste turno: scripts novos ficam em `ff6/variacoes/`. Rotinas desta linha: `variacoes/kit_te.py` (rota, repete, olha, toca_l, Morreu); passo atual em `variacoes/st.py`.
- Trem: `rota_trem.py INI FIM` mostra o caminho de uma gravação antiga. Alavancas da cabine (146): 1ª e 3ª acesas; chaminé = ficar em (31,7) do 141, virado para cima, A. Chegar nela andando direto para a esquerda: `andar` fica oscilando em (37,9) e junta lutas.
- Comida do vagão 147 (16,6) cura tudo; Sleeping Bag no save point do 153 (8,9).

## 27/12 18:26 — Telstar gravado e conferido: 962 de 976 (13 impossíveis); falta só o Over-Mind
- Linha `var_te*`: Ghost Train (`var_te33`), Baren Falls e Rizopas (`var_te39`), Gau (`var_te44`: Dried Meat nele com `item_monstro`, que mira à esquerda), Leap no Telstar (`var_telstar`), luta-base `var_grt`.
- Over-Mind: `te_over.py` roda no auxiliar 7 a partir de `var_telstar` (75 lutas até a formação 78), salva `var_over_15`, `_30`... e `var_over` quando o Gau aprender; log em `ff6/variacoes/te_over.log`. Depois: `te_rage.py` trocando para `'var_over','var_gro'` e `[15]`, e `confere.py`.
- `veldt_calc.py` acerta a formação de cada luta do Veldt antes de ela acontecer.

## 27/12 19:16 — QUARTA PARTE CUMPRIDA; AS QUATRO PARTES TERMINADAS
- Over-Mind aprendido em `var_overd` e gravado (`var_rage_over_mind`). A 1ª busca travou porque acabaram as curas; resolveu dormir em Mobliz (100 gil) entre as lutas (`mobliz_repoe.py`).
- Linha contínua Telstar -> Over-Mind: `ff6-gravacao-20261227-volta-telstar-overmind.zip` (base `volta_ini_telstar`, 766.337 quadros), conferida em 7 pontos (`conferencia/volta-telstar-overmind.log`).
- Fecho conferido no disco por `ff6/conferencia/fecho.py`.

### Resumo final
1. Itens: 255 de 255 obtidos e 215 de 215 equipáveis vestidos, somando a partida e 5 voltas no tempo (17 só saíram nas voltas: `itens/voltas.tsv`). Espers: 27 de 27. Jogo salvo no espaço 3 (`itens_salvo3`); a gravação vai até o THE END.
2. Voltas: 27 dos 31 inimigos que faltavam; 4 não aparecem ou não podem ser vencidos (`inimigos/impossiveis.txt`).
3. Albrook a Relm: 221 trechos; 216 se repetem no núcleo ANTIGO `ff6/nucleo` e 5 foram regravados no atual (`hist_*`). É um conjunto de trechos, não uma gravação única: os 5 regravados chegam ao mesmo marco, mas não emendam quadro a quadro no trecho seguinte.
4. Variações: 963 de 976 gravadas e conferidas (memória e save iguais); 13 impossíveis, com o motivo em `variacoes/impossiveis.tsv`.
