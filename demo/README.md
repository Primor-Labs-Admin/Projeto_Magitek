# Magitek First Playable R02 — laboratório experimental

A aplicação nativa Linux já permite andar em Narshe e executar um combate ordinário delimitado com Terra, Biggs e Wedge. Não é a campanha original. Sem Godot, emulador, savestates ou resultados simulados. Requer ROM USA 1.0 local verificada. O motor C99 ABI4 é usado via Python/ctypes e SDL2; fundo provisório, sprites originais e animações básicas. Apenas formação 000, um inimigo, Fight. Outros caminhos podem parar explicitamente. Sem áudio ou persistência em disco nesta demo.

```sh
# CachyOS / Arch
sudo pacman -S --needed sdl2 python python-pillow gcc make
# Debian/Ubuntu
# sudo apt install libsdl2-2.0-0 python3 python3-pil build-essential
chmod +x demo/launch.sh
./demo/launch.sh '/caminho/Final Fantasy III (USA).zip'
# Recompilar para a distribuição local se necessário
MAGITEK_REBUILD=1 ./demo/launch.sh '/caminho/Final Fantasy III (USA).zip'
```

Setas: andar; B: iniciar encontro de laboratório; 1–3 ou setas: selecionar personagem pronto; Enter: Fight; Enter novamente: confirmar alvo único; Backspace: cancelar alvo; Enter na vitória: retornar; Esc: sair. O relógio espera no menu. A ROM pode ser .sfc/.smc ou ZIP suportado. O pacote não contém ROM, imagens, savestates ou Snes9x. Bibliotecas compiladas para Linux x86-64; em caso de incompatibilidade use rebuild. R01 permanece disponível via `python3 demo/first_playable.py`.

Teste automatizado privado: `xvfb-run -a ./demo/launch.sh "$ROM" --smoke /diretorio/privado --record-frames /diretorio/privado/frames`. Relatório e limites em `docs/FIRST-PLAYABLE-R02.md`.
