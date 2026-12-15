# MGAS-INT-03


## MGAS-INT-03 — checkpoint experimental (15/12/2026)

Publicação da árvore de trabalho existente, sem alterações funcionais durante o empacotamento. Base remota: `cf0589de3cc4efe3ddec55c6750335ae5c5d306a` (`develop`); destino: `experimental/mgas-int-03`. O log `reports/MGAS-INT-03-pytest.txt` registra 613 testes aprovados em 109,40 s, preservado sem nova execução privada no empacotamento. O log direcionado `reports/MGAS-INT-03-targeted.txt` é parcial e não constitui uma contagem independente de testes. A CI remota sem ROM deve ser verificada no commit publicado.

Escopo: renderização planar 2/3/4 bpp, sprites e paletas de monstros, frames parciais de efeitos, scheduler de sprites/eventos (até 85 slots), 35 categorias MGAS e decodificação BRR. A prova `tools/mg03_render_reference.py` verifica 5.848 pixels opacos de quatro monstros contra Snes9x, tolerância de 2 por canal, sem comparação da composição integral. A prova é exercitada pelo teste privado `test_real_snes_monsters`. DSP/SPC integral, batalha contínua, vitória e retorno ao campo continuam pendentes; não é uma versão jogável nem um runtime integralmente ROM-free.

Preservar licenças, main e checkpoints anteriores. O manifesto novo `SHA256SUMS-MGAS-INT-03.txt` substitui o anterior apenas para verificação da árvore atual; os manifestos antigos são evidência histórica. Não distribuir ROM, MGAS derivado, fixtures, estados ou executáveis privados.
