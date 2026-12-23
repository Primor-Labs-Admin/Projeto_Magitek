#!/usr/bin/env python3
"""Confronta o oraculo secundario (LakeSnes) com as observacoes que o Snes9x fixado registrou na rota R04.

Refaz do zero (boot frio) a rota de fixtures/r04_route.json no core indicado e, em cada captura, compara
com o manifesto privado do banco R04 (observado no Snes9x 1.63):
  * observation  : leitura semantica da WRAM (mapa, tile, gil, HP/MP/XP, inventario, RNG, flags...)
  * wram sha256  : igualdade exata da WRAM de 128 KiB no mesmo quadro
Nao compara hashes de save state (formatos diferentes entre emuladores) nem o PNG.
Nao grava ROM, estados nem imagens; o relatorio traz so ids, quadros e booleanos.

Uso: python3 tools/oracle_crosscheck.py --rom ROM --bank DIR_com_fixtures/r04 --core oracle/lakesnes_libretro.so --out relatorio.json
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from magitek.libretro_host import LibretroHost  # noqa: E402
from magitek.r04_observe import observe  # noqa: E402


def sha(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def run_steps(h: LibretroHost, seq) -> None:
    for s in seq:
        if not 0 < s["frames"] <= 10000:
            raise ValueError("segmento de rota invalido")
        h.step(tuple(s["buttons"]), s["frames"])
        h.audio_samples.clear()


def diff_keys(a, b):
    if not isinstance(a, dict) or not isinstance(b, dict):
        return [] if a == b else ["<valor>"]
    return sorted(k for k in set(a) | set(b) if a.get(k) != b.get(k))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", type=Path, required=True)
    ap.add_argument("--bank", type=Path, required=True, help="pasta fixtures/r04 (com manifest.json)")
    ap.add_argument("--route", type=Path, default=ROOT / "fixtures/r04_route.json")
    ap.add_argument("--core", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    a = ap.parse_args()

    plan = json.loads(a.route.read_text())
    manifest = json.loads((a.bank / "manifest.json").read_text())
    rom = a.rom.read_bytes()
    if len(rom) != 3145728 or sha(rom) != plan["rom_sha256"]:
        raise SystemExit("ROM nao e a USA 1.0 esperada")
    ref = {f["id"]: f for f in manifest["fixtures"]}
    rows, states = [], {}

    h = LibretroHost(a.core)
    try:
        h.load_rom(rom, str(a.rom))
        run_steps(h, plan["anchor"]["cold_steps"])
        states["legacy:fx50_narshe_north_advance"] = (h.save_state(), h.frame_count)
        anchor_frame_ok = h.frame_count == plan["anchor"]["frame"]
        system = h.system_info()
    finally:
        h.close()

    for branch in plan["branches"]:
        pstate, pframe = states[branch["parent"]]
        h = LibretroHost(a.core)
        try:
            h.load_rom(rom, str(a.rom))
            h.load_state(pstate)
            h.frame_count = pframe
            caps = {c["after_step"]: c for c in branch["captures"]}
            for i, s in enumerate(branch["steps"], 1):
                h.step(tuple(s["buttons"]), s["frames"])
                h.audio_samples.clear()
                if i not in caps:
                    continue
                c = caps[i]
                fid, phase = c["id"], c["phase"]
                w = h.read_wram()
                obs = observe(w, phase)
                r = ref[fid]
                bad = diff_keys(obs, r["observation"])
                rows.append({
                    "id": fid, "phase": phase, "frame": h.frame_count, "frame_ref": r["frame"],
                    "observation_igual": not bad, "campos_diferentes": bad,
                    "wram_igual": sha(w) == r["hashes"]["wram"],
                })
                states[fid] = (h.save_state(), h.frame_count)
        finally:
            h.close()

    obs_ok = sum(r["observation_igual"] for r in rows)
    wram_ok = sum(r["wram_igual"] for r in rows)
    report = {
        "oraculo": system, "referencia": manifest["emulator"], "rom_sha256": plan["rom_sha256"],
        "ancora_no_quadro_esperado": anchor_frame_ok, "fixtures": len(rows),
        "esperadas": len(ref), "observation_iguais": obs_ok, "wram_iguais": wram_ok, "linhas": rows,
    }
    a.out.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"ancora no quadro {plan['anchor']['frame']}: {anchor_frame_ok}")
    print(f"fixtures comparadas: {len(rows)}/{len(ref)} | observation iguais: {obs_ok} | WRAM iguais: {wram_ok}")
    for r in rows:
        if not r["observation_igual"]:
            print("  DIFERE", r["id"], r["campos_diferentes"])
    return 0 if len(rows) == len(ref) else 1


if __name__ == "__main__":
    raise SystemExit(main())
