# Evolução dos espers (protótipo)

Mod `evolucao_espers`, desligado de fábrica. Liga em *Mods* no menu inicial.

## Regras

- Todo personagem ganha um pouco de vigor, velocidade, resistência e magia por nível, com ou sem esper. O bônus antigo, dado pelo esper ao subir de nível, deixa de existir.
- O esper equipado ganha, a cada luta, os mesmos pontos de magia que a luta dá. Com 10, 30, 60 e 100 pontos ele chega aos níveis 2, 3, 4 e Mestre.
- Os níveis 2, 3 e 4 pedem uma escolha entre duas casas. A escolha pode ser trocada no menu, sem custo.
- Os bônus valem só para quem está com o esper. O nível é do esper e segue com ele; as magias cada pessoa aprende as suas, como no original.
- Neste protótipo só Ramuh, Kirin, Siren e Stray têm árvore. Os outros continuam ensinando magias, sem bônus.

| Esper | Nível 1 | Nível 2 | Nível 3 | Nível 4 | Mestre |
|---|---|---|---|---|---|
| Ramuh | magia +6 | magia +2 ou vigor +4 | raio +25% ou metade do dano de raio | magia +2 ou PM +12% | raio cura |
| Kirin | magia +3 e resistência +6 | curas +25% ou PM +12% | PV +12% ou imune a veneno e zumbi | magia +4 ou resistência +6 | regeneração |
| Siren | velocidade +6 | magia +3 ou velocidade +3 | imune a silêncio e sono ou a confusão e fúria | magia +4 ou PM +25% | magias pela metade do PM |
| Stray | golpes +12% | vigor +6 ou velocidade +6 | golpes +12% ou PV +12% | vigor +6 ou protege aliados fracos | contra-ataque |

A tela da árvore é da interface nova (Espers, A no esper, para baixo). Na interface original (F10) a escolha funciona com Y nas linhas 2 a 4, mas a árvore não aparece.

## Save

O progresso fica em bytes que o jogo salva e não usa: 7E:1E1D a 7E:1E3F e 7E:1E70 a 7E:1E7E. Com o mod desligado eles são ignorados, e os atributos guardados no save nunca são alterados. O PV e o PM ganhos nas subidas de nível ficam.

## Como mudar

As árvores e os números estão em `tools/mods/evolucao_espers.py`, o código em `tools/mods/evolucao_espers.s`. O programa roda a versão em C (`native/src/magitek_mods.c`), que lê a tabela do mod; `tests/test_mods_em_c.py` compara as duas. Depois de mudar, com o `cc65` instalado:

```sh
python3 tools/mods/evolucao_espers.py --rom SUA_ROM.sfc
MAGITEK_TEST_ROM=SUA_ROM.sfc python3 -m pytest tests/test_evolucao_espers.py
```

O programa lê a tabela que o mod põe em C3:F800, então a tela acompanha os números. Um efeito de tipo novo precisa também de texto em `jogo/arvore.c`.
