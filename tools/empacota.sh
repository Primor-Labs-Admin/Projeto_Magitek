#!/bin/sh
# empacota.sh linux|windows VERSAO PASTA_DO_CODIGO_DA_SDL [SAIDA]
# Monta o pacote para baixar a partir do programa ja compilado em jogo/build. Nunca inclui ROM, saves ou gravacoes.
set -eu
sistema=$1 versao=$2 sdl=$3 saida=${4:-dist}
raiz=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$saida"; saida=$(cd "$saida" && pwd)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
p="$t/The Magitek Project"
mkdir -p "$p/licencas"
cp -r "$raiz/jogo/mods" "$p/mods"
cp "$raiz/LICENSE" "$p/licencas/The Magitek Project (MIT).txt"
cp "$raiz/oracle/LICENSE-LakeSnes-MIT.txt" "$p/licencas/LakeSnes (MIT).txt"
cp "$raiz/native/include/shared/LICENSE.BelthasarProject.txt" "$p/licencas/The Rainbow Shell (MIT).txt"
cp "$raiz/jogo/fontes/OFL-Cinzel.txt" "$p/licencas/fonte Cinzel (OFL).txt"
cp "$raiz/jogo/fontes/OFL-Barlow.txt" "$p/licencas/fonte Barlow (OFL).txt"
cp "$sdl/LICENSE.txt" "$p/licencas/SDL2 (zlib).txt"
cp "$raiz/docs/pacote/zlib.txt" "$p/licencas/zlib.txt"
sed -n '/^This software is available under 2 licenses/,/^\*\//p' "$raiz/jogo/externo/stb_truetype.h" > "$p/licencas/stb_truetype (MIT ou dominio publico).txt"
[ -s "$p/licencas/stb_truetype (MIT ou dominio publico).txt" ]
sed -n '/^This software is available under 2 licenses/,/^\*\//p' "$raiz/jogo/externo/stb_vorbis.c" > "$p/licencas/stb_vorbis (MIT ou dominio publico).txt"
sed -n '/^This software is available as a choice/,/^\*\//p' "$raiz/jogo/externo/dr_mp3.h" > "$p/licencas/dr_libs, MP3 e WAV (MIT-0 ou dominio publico).txt"
[ -s "$p/licencas/stb_vorbis (MIT ou dominio publico).txt" ] && [ -s "$p/licencas/dr_libs, MP3 e WAV (MIT-0 ou dominio publico).txt" ]
if [ "$sistema" = windows ]; then
  nome=Windows
  cp "$raiz/jogo/build/win/Magitek.exe" "$p/"
  cp /usr/share/doc/mingw-w64-common/copyright "$p/licencas/mingw-w64.txt"
  abrir='1. Extraia o ZIP inteiro numa pasta.
2. Abra Magitek.exe. Se o Windows avisar que não conhece o programa, clique em
   "Mais informações" e em "Executar assim mesmo": o arquivo não tem assinatura paga.
3. Ele procura a ROM na pasta dele e na sua pasta pessoal. Se não achar,
   pergunta onde ela está.
Precisa do Windows 10 (versão 1903) ou mais novo, de 64 bits.'
  dados='%APPDATA%\PrimorLabs\Magitek (cole isso na barra de endereço do Explorador)'
else
  nome=Linux
  cp "$raiz/jogo/build/magitek" "$p/"
  strip "$p/magitek"
  abrir='1. Extraia o pacote numa pasta.
2. Abra o arquivo "magitek", com dois cliques ou, no terminal, ./magitek
3. Ele procura a ROM na pasta dele e na sua pasta pessoal. Também dá para dizer
   onde ela está: ./magitek caminho/da/rom.sfc
Precisa de um Linux de 64 bits de 2022 em diante (glibc 2.35 ou mais nova).'
  dados='~/.local/share/PrimorLabs/Magitek'
fi
V=$versao N=$nome A=$abrir D=$dados python3 - "$raiz/docs/pacote/LEIA-ME.txt" "$p/LEIA-ME.txt" <<'P'
import os, sys
s = open(sys.argv[1], encoding="utf-8").read()
for k, v in (("@VERSAO@", "V"), ("@SISTEMA@", "N"), ("@ABRIR@", "A"), ("@DADOS@", "D")):
    s = s.replace(k, os.environ[v])
open(sys.argv[2], "w", encoding="utf-8", newline="\r\n" if os.environ["N"] == "Windows" else "\n").write(s)
P
cd "$t"
if [ "$sistema" = windows ]; then
  f="$saida/The-Magitek-Project-$versao-Windows.zip"; rm -f "$f"
  python3 -m zipfile -c "$f" "The Magitek Project"
else
  f="$saida/The-Magitek-Project-$versao-Linux.tar.gz"
  tar --owner=0 --group=0 -czf "$f" "The Magitek Project"
fi
# ultima barreira: nada com o tamanho de uma ROM ou com extensao de dado do jogo
if find "$p" -iname '*.sfc' -o -iname '*.smc' -o -iname '*.srm' -o -iname '*.state' -o -size 3145728c -o -size 3146240c | grep .; then echo "arquivo proibido no pacote" >&2; rm -f "$f"; exit 1; fi
echo "$f"
