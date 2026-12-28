# Mods do The Magitek Project

O motor (`jogo/mods.c`) segue as regras do carregador do The Rainbow Shell, para a ROM Final Fantasy III (USA 1.0). Um mod **nunca** traz bytes do jogo: só bytes novos e o SHA-256 dos originais. O programa aplica as trocas na cópia da ROM em memória; o arquivo não muda.

## Instalar

Arraste o `.magimod` para a janela, ou coloque-o na pasta de mods (*Mods*, botão Y, abre a pasta: `~/.local/share/PrimorLabs/Magitek/mods/`; no Windows, `%APPDATA%\PrimorLabs\Magitek\mods\`). Uma pasta solta com `mod.json` também serve, o que ajuda enquanto se faz um mod. Pacote que não passa na conferência aparece como *Recusado*, com o motivo.

## Formato

Um ZIP com `pacote.json` e uma pasta por mod:

```
Exemplo.magimod
├── pacote.json    {"formato": "magimod/1", "nome": "Exemplo", "versao": "1", "mods": ["meu_mod"]}
└── meu_mod/
    └── mod.json
```

```json
{"id": "meu_mod", "name": "Meu mod", "description": "O que muda.",
 "requer": ["outro_mod"], "conflita": ["mod_incompativel"],
 "options": [
  {"id": "nao", "name": "Não", "patches": []},
  {"id": "sim", "name": "Sim", "patches": [{"addr": "C0:4E2D", "bytes": "EA EA", "orig_sha256": "..."}]}]}
```

- `id`: igual ao nome da pasta, só `a-z`, `0-9` e `_`, até 40 letras.
- `options`: duas ou mais. A primeira é a desligada e não muda nada.
- `patches`: cada troca tem `addr` (banco C0 a EF e endereço), `orig_sha256` (dos bytes que ela cobre) e `bytes`, ou `copiar` e `tamanho` para mover um trecho da ROM de quem joga. `passo` (padrão 1) anda de tantos em tantos bytes.
- `interface`: `{"vidro": "#rrggbb"}` muda a cor dos painéis da Esper Glass. `letras` e `letras_falas` dizem à Esper Glass que letra o mod desenhou em cada código, na fonte do menu e na das conversas: `{"letras": {"C9": "ã"}, "letras_falas": {"69": "ã"}}`.
- O mod com o id `idioma` é a escolha *Idioma do jogo*, em *Ajustes*, e entra ligado na primeira vez que o programa o encontra. Como fazer uma tradução: [TRADUCAO.md](TRADUCAO.md).
- `requer`: ligar este liga os listados; desligar um deles desliga este.
- `conflita`: ligar este desliga os listados, e vale nos dois sentidos.

**Só dados.** O programa roda o jogo reescrito em C, então trocar código do Super Nintendo não tem efeito, e um mod que faça isso é recusado (os trechos de código estão em `docs/descompilacao/rotinas.tsv`). Os quatro mods do programa que mudam regras têm a parte deles em C, em `native/src/magitek_mods.c`.

Um mod entra inteiro ou não entra. Se dois mexem no mesmo byte, o segundo fica de fora e a tela de mods diz por quê.

Limites: 64 MiB, 2.000 arquivos, só `.json`, `.txt` e `.md`, nenhum caminho com `..`. **Ainda não há** troca de imagens ou música por arquivo, como no Rainbow Shell; pacotes `.trsmod` são de Chrono Trigger e são recusados.

## Fazer e distribuir

```sh
python3 -I tools/magimod.py assinar meu_mod --rom SUA_ROM.sfc            # preenche orig_sha256
python3 -I tools/magimod.py empacotar meu_mod -o MeuMod.magimod --nome "Meu mod"
python3 -I tools/magimod.py conferir MeuMod.magimod --rom SUA_ROM.sfc    # distribua só se disser PACOTE OK
```

`conferir` também recusa pacote com 24 bytes seguidos iguais aos da ROM.

## Espaço livre já usado pelos mods do programa

| Endereço | Mod |
|---|---|
| C2:FAB0 a C2:FACF | experiência e Gil (chamado de C2:5DE2) |
| C2:FAE0 a C2:FAE7 | esquiva consertada (chamado de C2:233F) |
| C2:FAF0 em diante, C3:F091 em diante e a tabela em C3:F800 | evolução dos espers ([ESPERS.md](ESPERS.md)) |
| C2:A670 a C2:A7EF, C3:FC00 a C3:FFAF | idioma ([TRADUCAO.md](TRADUCAO.md)): cargos dos créditos e palavras de menu que não cabem onde estavam |

Os trechos livres vão de C2:FAA4 a C2:FC6C e de C3:F091 a C3:FFFF.
