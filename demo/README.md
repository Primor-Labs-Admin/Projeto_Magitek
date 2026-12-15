# Magitek First Playable R01 — laboratório de campo interativo

**Não é uma versão jogável da campanha nem um combate jogável.** É a primeira aplicação SDL2 de campo com motor C99 ABI4 da INT-06I, sem execução da ROM por CPU emulada, sem Godot e sem estados capturados como entrada.

## Linux x86-64

Dependências: Python 3, Pillow, biblioteca SDL2 2.x (`libSDL2-2.0.so.0`), janela X11/Wayland. Para recompilar: GCC e make. O ZIP Linux inclui `native/build/libmagitek.so` e o CLI ELF `native/build/magitek_native` compilados em Debian glibc 2.41. O launcher gráfico é `demo/launch.sh`; não é um ELF gráfico independente. Em outra distribuição ou arquitetura, use `MAGITEK_REBUILD=1`.

```sh
# CachyOS/Arch, caso faltem dependências:
sudo pacman -S --needed sdl2 python python-pillow gcc make
# Ubuntu/Debian:
sudo apt install libsdl2-2.0-0 python3 python3-pil build-essential
# A partir da raiz extraída:
chmod +x demo/launch.sh
./demo/launch.sh '/caminho/Final Fantasy III (USA).zip'
# Se necessário:
MAGITEK_REBUILD=1 ./demo/launch.sh '/caminho/Final Fantasy III (USA).zip'
```

Forneça sua cópia USA 1.0 `.sfc`, `.smc` ou ZIP com exatamente uma ROM suportada. O importador verifica tamanho e SHA-256 (aceita cabeçalho de 512 bytes, removido localmente). Nenhuma ROM, imagem, estado, pacote MGAS ou núcleo Snes9x está incluído. O vídeo e capturas são evidências privadas, não conteúdo do ZIP.

- Setas: movimentação de Terra pelo mapa 0x27. Posição fixa inicial 30,37. Colisão BG1 e terreno via `magitek_step_map`; sem NPCs dinâmicos, portas, eventos, seguidor de grupo, oclusão PPU ou animação fiel de passos. Câmera simplificada e zoom nearest-neighbor.
- B: abre/fecha **inspetor de formação 0**, com leitura real da formação, HP e sprite do monstro via motor nativo. Não aciona batalha, não modifica o estado e não simula vitória. O mapa é congelado durante a inspeção.
- Esc: sai. Não grava saves.

## Verificação

`PYTHONPATH=.:tools python -m pytest -q tests/test_first_playable.py` (sem ROM: 3 testes + 1 skip). Com `MAGITEK_TEST_ROM` local, 4 testes. `xvfb-run -a ./demo/launch.sh "$ROM" --smoke /diretorio/privado --record-frames /diretorio/privado/frames` executa a janela SDL2, testa deslocamento/bloqueio e captura pixels do renderizador. O vídeo de 6 s usa 180 readbacks a 30 fps, sequência automatizada, sem áudio; não é captura de controle humano nem temporização homologada.

## Próxima etapa

Integrar entrada real de batalha pelo controlador, criar estado inicial da equipe a partir dos recursos locais, executar inicialização e ATB sem copiar capturas, ataques e derrota, completar retorno e recompensas. Manter bloqueios explícitos nos caminhos não suportados. Snes9x é apenas oráculo de teste separado.
