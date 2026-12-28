# Traduzir o jogo

`tools/idioma.py` junta uma pasta de textos com a ROM de quem traduz e faz um mod de idioma ([MODS.md](MODS.md)). **O texto do jogo, em inglês ou traduzido, não vem neste repositório.**

```sh
python3 -I tools/idioma.py montar PASTA --rom SUA_ROM.sfc -o SAIDA      # SAIDA/idioma/mod.json
python3 -I tools/magimod.py empacotar SAIDA/idioma -o Idioma.magimod --nome "Idioma"
python3 -I tools/magimod.py conferir Idioma.magimod --rom SUA_ROM.sfc
```

## A pasta

`idioma.json`: `{"id": "idioma", "nome": "Idioma", "descricao": "...", "original": "Inglês (original)", "opcao": "pt_br", "nome_opcao": "Português do Brasil"}`.

Os textos ficam em arquivos `.txt`, com linhas `número texto` depois de uma linha `[seção]`. O que faltar continua em inglês, com um aviso.

| Seção | O que é | Limite |
|---|---|---|
| `falas` | as 3.084 conversas da história | 126.896 bytes, já com os pares |
| `lugares` | nome ao entrar num lugar | |
| `itens`, `tipos`, `magias`, `espers`, `ataques`, `ataques_esper`, `dancas`, `bushido`, `comandos`, `estados`, `raros`, `inimigos`, `especiais`, `personagens` | nomes | 6 a 13 letras, conforme a tabela |
| `desc_itens`, `desc_magias`, `desc_espers`, `desc_bonus`, `desc_saberes`, `desc_blitz`, `desc_bushido`, `desc_raros` | descrições | duas linhas de 220 pontos |
| `avisos`, `falas_batalha`, `cenas_batalha` | janela de cima, falas de inimigos e conversas no meio da luta | linhas de 236 pontos |
| `menus`, `soltos` | palavras das telas de menu; o número é o endereço, em hexadecimal | as que só aparecem em listas podem crescer |
| `creditos` | cargos do final, de A a Z; os nomes das pessoas ficam | 16 letras por parte |

Nos textos: `|` muda de linha; `{TERRA}` é o nome que o jogador deu; em `falas`, `{P}` vira a página, `{C}` é uma opção de escolha, `^` no começo centraliza a linha e `♪` é a nota da ópera; nas de batalha, `{05}` e `{07}` são pausas. Outro controle vai em hexadecimal, como `{10}` ou `{11:08}`. As esperas do fim de cada fala são postas sozinhas, iguais às do original.

## O que a ferramenta faz

- **Acentos.** Junta a letra que está na ROM com um acento desenhado na própria ferramenta, nas duas fontes do jogo. Os códigos usados são os que o jogo não usa; `;`, `#`, `~`, `*` e `@` dão lugar a letras. Em nomes, que usam a fonte pequena, há `ç ã ê á é í ó ú â ô õ É Á`.
- **Pares.** O jogo guarda duas letras num byte para 128 pares. A ferramenta escolhe os melhores para o texto novo.
- **Conferência.** Refaz a quebra de linha do jogo e recusa opção de escolha que muda de linha, descrição larga demais, nome comprido e texto que não cabe.
- **Trechos iguais aos da ROM** viram cópia da ROM do jogador, e o mod não leva nenhum.

São só dados, e por isso a tradução vale também com o motor em C.
