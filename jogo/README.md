# The Magitek Project

Final Fantasy VI com menu inicial, mods e a interface **Esper Glass**. Programa para Windows e Linux que roda o jogo inteiro reescrito em C, com os dados da sua ROM (Final Fantasy III, SNES, USA 1.0), e troca o menu de campo, as janelas da batalha, as conversas e as lojas por uma interface translúcida sobre o cenário vivo. Nem a ROM nem os saves fazem parte do repositório ou do pacote.

## Rodar

Pronto para baixar, para Windows e Linux: [página de versões](https://github.com/Primor-Labs-Admin/Projeto_Magitek/releases/latest). A partir do código, no Linux:

    ./jogar.sh

A ROM é procurada (pelo CRC32 `A27F1C7A`) na pasta do programa e na pasta pessoal, até quatro pastas de profundidade. Também dá para informar o caminho: `./jogar.sh caminho/da/rom.sfc`.

Para compilar: `make -C jogo`, que gera `jogo/build/magitek`. Precisa de compilador C, `pkg-config`, SDL2 e zlib.

O programa do Windows é montado no Linux, com o mingw-w64: `make -C jogo windows SDL_WIN=PASTA`, onde a pasta é a `x86_64-w64-mingw32` do pacote `SDL2-devel-*-mingw` da SDL. Sai um só arquivo, `jogo/build/win/Magitek.exe`, que precisa do Windows 10 (1903) ou mais novo. O que muda entre os sistemas está em `sistema.h` e `windows/`.

`tools/empacota.sh` monta os pacotes. O fluxo `.github/workflows/versao.yml` faz e testa os dois a cada mudança (o do Windows, num Windows de verdade) e, numa etiqueta `vX.Y.Z`, publica com o texto de `docs/versoes/X.Y.Z.md`. `tools/jogo/testa_pacote.py` é esse teste: usa uma ROM inventada (`rom_de_teste.py`), sem nada do jogo.

O programa abre no menu inicial. Opções: `--direto` abre o jogo sem passar por ele, `--mod id=opcao,id=opcao` escolhe mods só desta vez, `--save X.srm` traz um save de outro lugar (o anterior é guardado ao lado), `--estado X.state` começa de um ponto guardado ou de um estado do LakeSnes, `--janela`, `--sem-gravar`, `--menu-original`, `--dados PASTA`, `--tamanho LxA`.

## Teclas

| Tecla | Função |
|---|---|
| Setas | andar e escolher |
| X | A, confirmar |
| Z | B, voltar |
| S | X, abrir e fechar o menu |
| A | Y |
| Q, W | L, R |
| Enter, Shift | Start (pausa e pontos guardados), Select |
| Tab | acelerar |
| F1 (ou botão central do controle) | menu inicial, com a partida parada |
| F2, F3 | trocar o filtro de imagem, trocar as cores |
| F4 | ligar e desligar a tela larga |
| F5, F9 | guardar no ponto 1, voltar a ele, sem passar pela pausa |
| F6 | mostrar o número da música e do efeito que tocam, e ler de novo a pasta `sons` |
| F7 | mostrar que placa de vídeo desenha, o tempo de cada quadro e as faltas de som |
| F10 | alternar entre a interface moderna e a original |
| F11 ou Esc | tela cheia (no menu inicial, Esc volta) |
| Ctrl+R, Ctrl+Q | reiniciar, sair |

Controles são reconhecidos pela posição dos botões, como no Super Nintendo.

## Onde ficam os dados

Em `~/.local/share/PrimorLabs/Magitek/` ou, no Windows, `%APPDATA%\PrimorLabs\Magitek\`: `ff6.srm` (o save do jogo), `ponto.state`, `ponto-2.state` e `ponto-3.state` (os pontos guardados; cada um tem a `.ficha`, com foto, lugar e data, e o `.anterior`, que ele substituiu), `mods/` (pacotes instalados), `mods.txt` e `ajustes.txt` (escolhas), `abertura.state` (cena do menu inicial) e `gravacoes/` (uma gravação por partida, no formato da Bancada, só com os botões apertados). Nada é enviado para a internet.

## Menu inicial e mods

Atrás do menu fica uma pintura com neve caindo, com uma valsa em laço. Em *Ajustes* dá para trocar a pintura pela cena do jogo e desligar a música. Com a cena do jogo, roda a abertura do jogo, os Magitek andando na neve, com a música, tudo da ROM do jogador. Na primeira vez o programa leva cerca de meio minuto para chegar escondido até essa cena, e já dá para jogar enquanto isso; depois ela fica guardada em `abertura.state`.

*Mods* liga e desliga cada um; a escolha vale quando o jogo abre ou recomeça. Vêm seis com o programa, em `mods/`: correr sempre, encontros aleatórios, experiência e Gil, esquiva consertada, cor do vidro e evolução dos espers (protótipo, descrito em [docs/ESPERS.md](../docs/ESPERS.md)). Para instalar outro, arraste o pacote `.magimod` para a janela ou coloque-o na pasta de mods. Como fazer um: [docs/MODS.md](../docs/MODS.md).

Uma tradução é um mod com o id `idioma`: aparece em *Ajustes*, "Idioma do jogo", e vale nas janelas originais e na Esper Glass, com os acentos. A tradução em si não vem neste repositório; como montar uma: [docs/TRADUCAO.md](../docs/TRADUCAO.md).

O arquivo da ROM nunca é alterado: as trocas são feitas na cópia em memória. Sem mods, o jogo é idêntico ao original. Uma gravação feita com mods anota quais eram, porque só se repete com os mesmos.

## Sons seus

Na pasta de dados há uma pasta `sons`. Um arquivo `.mp3`, `.ogg` ou `.wav` posto ali toca no lugar de um som do jogo: `musica-24 Batalha.mp3`, `efeito-1B.wav`, `sistema-01.wav`. O número é o que o F6 mostra durante o jogo. `80%` no nome muda o volume, `uma vez` impede a repetição, e `musica-24 entrada.mp3` toca antes da parte que se repete. As instruções e uma lista de músicas ficam no `LEIA-ME.txt` da pasta (`sons_texto.h`).

`sons.c` recebe os avisos do programa de som em C, cala só as vozes trocadas e soma o arquivo ao resto. O jogo continua contando o tempo pela música original, então as cenas não mudam. A música do mapa volta de onde parou depois da luta, como no original.

Quem se ouve é uma cópia do programa de som e do chip, que anda num núcleo só dela (`linha.c`). O jogo continua com o som dele, calado, porque os pontos guardados dependem de ele ser exato, e passa à cópia cada pedido com a hora em que foi feito (`espelho.c`). Se o jogo parar por um instante, a cópia segue tocando por até meio segundo; os pedidos atrasados entram assim que chegam, na mesma ordem. `make build/confere_espelho` compara as duas, amostra por amostra, e depois faz o jogo parar a toda hora.

## Tela larga

O jogo mostra mais mapa dos lados, sem esticar nem cortar: em 16:9 são 320 colunas em vez de 240, e em 21:9, 420. Vem ligada; F4 ou *Ajustes* desliga. A largura segue a da janela.

- Campo: os lados saem do mapa inteiro, que o jogo mantém na memória, e as pessoas que estão ali aparecem e andam. Perto da borda do mapa a imagem para, e é o grupo que anda até a beira. Um mapa mais estreito que a janela aparece inteiro, com as sobras desfocadas. Em interiores, uma sala vizinha pode aparecer, porque o jogo guarda várias no mesmo mapa.
- Mapa-múndi e voo: o terreno, o céu e a névoa continuam, também com o horizonte inclinado. O mapinha fica onde estava.
- Batalha: a arena fica do tamanho do campo e ganha 32 colunas de cada lado em 16:9 (87 em 21:9). A equipe vai para um lado e os inimigos para o outro, até 64 colunas além do lugar original; quando os inimigos cercam a equipe, são eles que se abrem; quando a equipe cerca os inimigos, é ela. Golpes, magias, números, mãos e menus acompanham quem estiver perto, e as magias que tomam a tela crescem até as bordas novas. Os raios (Magitek e AuraBolt) saem de quem dispara e continuam até a borda nova. O cenário original só tem a largura da tela, então o fundo dos lados continua espelhado.
- Telas próprias do jogo (título, abertura, menus originais) ficam no tamanho original.

`largo.c` refaz cada linha a partir dos mesmos registradores do vídeo; no campo, o meio é sempre a imagem original. Na batalha, `luta_larga.c` redesenha a arena toda: descobre de quem é cada sprite e muda só o lugar em que ele aparece. As pessoas de fora vêm da rotina original já descompilada (`native/src/magitek_c0e.c`), rodada em uma cópia da memória com a câmera deslocada. Nada é escrito no jogo, e as gravações se repetem com a tela larga ligada ou não.

## O jogo em C

O código do jogo e o programa de som são os reescritos em C (`native/`). O vídeo, o chip de áudio e o resto da máquina também são código deste projeto (`video.c`, `chip_som.c`, `console.c`): não há emulador no programa. A ROM continua necessária: textos, mapas, imagens e músicas são lidos dela.

- Dá para guardar ponto em qualquer lugar. Numa luta, menu ou cena, o ponto leva os botões apertados desde o último lugar parado, e abrir refaz esse trecho em um ou dois segundos.
- Um ponto feito numa luta ou num menu pelas versões até a 0.10.0 não abre. Os feitos no mapa e os saves do jogo abrem.
- Mods de outras pessoas que trocam código do Super Nintendo são recusados. Os do programa e os que trocam dados funcionam ([docs/MODS.md](../docs/MODS.md)).
- As cargas são mais rápidas que as do original, então uma gravação de partida se repete neste programa (`tools/bancada_replay.py`), mas não num console ou emulador.

## Filtros de imagem

Em *Ajustes*, ou com F2 e F3 durante o jogo. A escolha fica guardada; de fábrica, a imagem sai como antes.

- Filtro: nítido (de fábrica), suave, contornos lisos, linhas de TV, TV de tubo.
- Cores: originais (de fábrica), vivas, quentes, suaves, sépia.

Valem para a imagem do jogo no campo e na batalha, inclusive com a interface original. Os textos, molduras e retratos da Esper Glass não mudam. Tudo é desenho: o jogo, os saves e as gravações não percebem.

Só entram filtros leves. As cores e os contornos são calculados na imagem pequena, antes da ampliação (na batalha, a maior delas, cerca de 0,4 ms e 0,8 ms por quadro em um núcleo do servidor de testes; um quadro tem 16,6 ms). As linhas são duas texturas prontas esticadas sobre a tela, e o brilho da TV reaproveita o desfoque dos painéis. Filtros que recalculam cada ponto da tela cheia, como xBRZ em 4K e tubo curvo, ficaram de fora.

## Como o menu do jogo funciona

O menu original continua rodando, escondido, e aplica todas as regras. O programa lê a memória do jogo para desenhar a tela nova e só aperta os botões que uma pessoa apertaria. Nada é escrito na memória, por isso as gravações se repetem em qualquer núcleo igual. O cenário atrás do menu é uma segunda cópia do jogo, sem botões apertados.

- Redesenhados: barra lateral, dock da equipe, formação, itens, magia, espers, equipamento e relíquias.
- Espers: Y filtra pelo bônus de nível (PV, PM, vigor, velocidade, resistência, magia). O anel mostra quanto a pessoa já aprendeu de cada esper.
- Transferir: passa as relíquias e a esper de uma pessoa para outra da equipe (A), ou troca os dois conjuntos (Y). O programa percorre as telas originais mais depressa que o normal e confere a ficha a cada passo. O que a outra pessoa não pode usar fica onde estava. Quem está fora da equipe não entra, porque o menu original não o alcança.
- Técnicas: a pessoa que só tem uma (Cyan, Sabin, Strago, Gau, Mog) vai direto a ela. Os golpes de Sabin mostram os botões; as danças, os quatro passos; as fúrias, os dois ataques.
- Status, com o equipamento junto; com Gogo, A troca o comando.
- Ajustes: as duas páginas do menu original numa só, mais a ordem dos comandos e quem usa cada controle.
- Salvar: os três arquivos com equipe, nível, Gil e tempo.
- Itens raros, com Select em Itens; e a ficha de um equipamento, com A duas vezes sobre ele.
- A tela original só aparece se o jogo parar mais de dois segundos numa que a interface não conhece (a de um mod, por exemplo).
- Um gesto, um som: o menu original escondido às vezes recebe vários botões por um só do jogador, e os sons dele são presos e soltos um a um.
- Sem mudança: título.

## Como a batalha funciona

Na batalha os botões vão direto para o jogo; só o desenho muda. `imagem.c` refaz, a cada quadro, a imagem da arena sem as janelas. `batalha_leitura.c` lê o texto das janelas escondidas, e `batalha.c` desenha por cima: cartões com PV, PM e ATB, comandos e listas ao lado de quem escolhe, nome do alvo junto da mão, nome do golpe perto de quem ataca, estados sobre cada um. A contagem do condenado e os números de dano são os do próprio jogo. Os rolos do caça-níqueis são um recorte da tela original. A conversa no meio da luta toma o lugar dos cartões, como no jogo. Texto com letras que a leitura não reconhece aparece como recorte também.

F10 volta às janelas originais na hora.

## Pausa e pontos guardados

Como no The Rainbow Shell, o Start para o jogo e abre: continuar, guardar ponto, carregar ponto, guardar e sair, menu inicial. São três pontos, cada um com o estado completo da partida, e valem em qualquer lugar: campo, conversa, loja, batalha. Trocar um ponto já usado e voltar a um ponto pedem confirmação.

- Os saves do próprio jogo são separados. Voltar a um ponto antigo não apaga um save mais novo.
- Se o arquivo do ponto não abrir, o programa usa o anterior, que fica guardado ao lado.
- No mapa-múndi, a função original do Start (mostrar o mapa pequeno) está na pausa. Nas telas de dar nome e escolher grupo, o Start continua sendo do jogo. Com uma gaveta do menu aberta, o Start não pausa.
- Em *Ajustes*, "Botão Start: Original" desliga a pausa. No menu inicial, *Pontos guardados* abre os mesmos três.

A foto e a ficha são de `pausa.c`; guardar e carregar, de `principal.c`.

## Conversas e lojas

`conversa.c` acompanha o texto na memória, no mesmo passo do jogo, e o escreve em vidro: fala, escolhas com a mão, seta quando espera o A, nome de quem fala em dourado e nome do lugar ao entrar. `fala.c` distribui o texto pela caixa: junta as quebras feitas para a janela estreita do original, usa a maior letra que cabe e centraliza, contando com a página inteira para nada se mexer enquanto as letras aparecem. Atrás do vidro aparece a cena sem a janela original: `imagem.c` redesenha aquelas linhas com os registros da última linha livre. Se o texto não bater com o que o jogo está escrevendo, volta a janela original.

`loja.c` desenha a loja por cima da última cena do campo: vitrine, bolsa, quantidade e total, o que já se tem e, para equipamento, quem pode usar e se é melhor, pior ou igual ao que veste. Essa comparação é a do próprio jogo. Os botões vão direto para a loja original, escondida.

| Arquivo | Conteúdo |
|---|---|
| `principal.c` | janela, som, controles, saves |
| `inicio.c` | menu inicial e a abertura ao vivo |
| `mods.c` | motor de mods: pacotes, conferência, relações, trocas na ROM em memória |
| `menu.c` | fases do menu, fila de botões, gavetas |
| `menu_telas.c` | as telas de técnicas, status, ajustes, salvar, itens raros e ficha de equipamento (entra por `menu.c`) |
| `batalha.c`, `batalha_leitura.c` | interface da batalha, leitura das janelas escondidas |
| `conversa.c` | janela de texto e nome do lugar |
| `fala.c` | tamanho e lugar das palavras na caixa, no mapa e na luta |
| `loja.c` | lojas |
| `pausa.c` | pausa pelo Start e fichas dos pontos guardados |
| `musica.c` | música do menu inicial |
| `tela.c` | texto, painéis de vidro, ícones, desfoque, molduras e peças de arte |
| `largo.c`, `campo_fora.c` | tela larga: cenário e pessoas dos lados |
| `luta_larga.c` | tela larga na batalha: equipe, inimigos e magias nos lugares novos |
| `filtro.c` | cores e contornos da imagem do jogo |
| `png.c` | leitor de PNG para a arte embutida |
| `dados.c` | leitura de nomes, fichas e retratos da ROM e da memória |
| `motor_c.c` | roda o jogo em C quadro a quadro; pontos guardados |
| `som_c.c` | liga o programa de som em C ao chip de áudio |
| `sons.c` | músicas e efeitos do jogador, no lugar dos do jogo |
| `espelho.c`, `linha.c` | a cópia do som que anda em outro núcleo do processador, e a que se ouve |
| `video.c` | registradores do vídeo e o desenho das linhas |
| `chip_som.c` | o chip que faz as ondas do som |
| `console.c` | memórias, cópias em bloco, relógio da tela, arquivo de estado |
| `nucleo.c`, `imagem.c` | uma cópia do jogo andando, e o que a interface tira da imagem dela |
| `sistema.h`, `windows/` | diferenças do Windows, ícone, manifesto e escolha da ROM |
| `gravador.c` | gravação da partida |

Não há emulador no projeto. O que a ROM fazia no console foi gravado em resumos (`tests/gabaritos/`), e os testes comparam o jogo em C com eles; veja [STATE.md](../STATE.md).

## Arte e música

`arte/retratos.png` tem os 19 rostos pintados (os 14 personagens, Leo, Banon, soldado, imp e fantasma), numa folha de 5 x 4 na ordem dos retratos do jogo. Aparecem no menu, na batalha, na loja e em Transferir. Quem ficar com a casa transparente usa o retrato da ROM. Originais: `retratos/NN-nome.png`, de 01 a 19, na pasta dos originais.

As figuras de `arte/` entram no executável. São geradas por `tools/prepara_arte.py` a partir das imagens originais (fora do repositório): a pintura do fundo, o cristal, a moldura, a placa do título, os ícones, as molduras finas (texto, loja, comandos, cartão, medidor) e as peças soltas (mão, seta, moeda, espada, escudo, poção). Uso: `python3 tools/prepara_arte.py PASTA_DOS_ORIGINAIS jogo/arte`. A moldura é cortada em peças: cantos, coroa, pé e canos ficam sempre do mesmo tamanho, e só os trechos retos do latão esticam. O vidro do meio continua sendo o do programa, então a cor dos mods vale e o texto fica legível. Os textos são escritos pelo programa.

`arte/musica.wav` sai de `tools/prepara_musica.py`, que acha o ponto de volta (32 compassos) e comprime em IMA ADPCM.

## Teste por roteiro

`--roteiro ARQUIVO` roda sem janela. Uma ordem por linha: `4 X` (segura X por 4 quadros), `60` (espera), `foto X.bmp`, `wram X`, `mede`, `anda N BOTAO` (como `N BOTAO`, desenhando cada quadro; mostra os tempos e quantos sons do menu saíram), `filtro N` e `cores N`, `larga 0` ou `larga 1`, `confere` (refaz o meio da tela pela tela larga por 60 quadros e conta os pontos diferentes da imagem original), `texto` (mostra o que foi lido das janelas da batalha ou da conversa), `poe ENDERECO BYTES` (escreve na memória, em hexadecimal; só para testes), `abertura` (espera a cena do menu inicial), `inicio` (abre o menu inicial, como F1). O roteiro vai direto ao jogo; com `--inicio`, começa no menu inicial.

Em `tools/jogo/`: `compara_interfaces.sh` confirma que a batalha, a conversa ou a loja termina igual nas duas interfaces. `confere_larga.sh ESTADO...` confere a tela larga: o meio igual ao da imagem original e a memória igual com ela ligada e desligada. `testa_transferencia.py` sorteia conjuntos e confere a opção Transferir.
