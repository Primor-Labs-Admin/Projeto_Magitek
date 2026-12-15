# R04 — A01 a A20

Os 20 marcos abaixo são microentregas da mesma rodada, não 20 releases ou commits independentes.

- **A01** — Rebuild recovered C99 baseline — done (`reports/build.txt`)
- **A02** — Audit visual labels of the 50 legacy fixtures — done (`reports/legacy_semantic_review.json`)
- **A03** — Reconstruct legacy anchor from cold boot — done (`fixtures/r04_route.json`)
- **A04** — Capture Magitek march and actual Narshe arrival — done (`fixtures/r04/manifest.json`)
- **A05** — Complete first guard battle and capture reward — done (`fixtures/r04/manifest.json`)
- **A06** — Exercise inventory, magic and Cure branch — done (`fixtures/r04/manifest.json`)
- **A07** — Complete Lobo and third guard encounters — done (`fixtures/r04/manifest.json`)
- **A08** — Complete pincer encounter — done (`fixtures/r04/manifest.json`)
- **A09** — Reach map 0x0027 and capture bridge — done (`fixtures/r04/manifest.json`)
- **A10** — Build branched replay plan and validate 46 private states — done (`reports/r04_replay.json`)
- **A11** — Correct active map, saved map, tile and facing addresses — done (`native/src/magitek_field.c`)
- **A12** — Port fixed-point object movement and velocity table helpers — done (`native/src/magitek_field.c`)
- **A13** — Correct partial reset data and field RNG cursor — done (`native/src/magitek_core.c`)
- **A14** — Implement inventory add/take and sentinel protection — done (`native/src/magitek_menu.c`)
- **A15** — Port step and gil helpers and character record reads — done (`native/src/magitek_menu.c; native/src/magitek_core.c`)
- **A16** — Port isolated battle variance/defense/accumulation helpers — done (`native/src/magitek_battle.c`)
- **A17** — Guard C ABI, exact memory import and reference restore — done (`magitek/native_host.py; magitek/libretro_host.py`)
- **A18** — Add phase-aware observation and fail-closed comparison — done (`magitek/r04_observe.py; magitek/r04_compare.py`)
- **A19** — Execute unit and reference-data tests — done (`reports/test_results.txt`)
- **A20** — Run actual scoped differential probes and record limitations — done_audit_not_parity (`reports/r04_native_diff.json`)
