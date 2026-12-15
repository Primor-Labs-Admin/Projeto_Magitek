from __future__ import annotations

import json
import time
from pathlib import Path
from typing import Any, Dict, List




COMPARE_DIMENSIONS = [
    "position",
    "movement",
    "character_states",
    "damage",
    "hp_mp",
    "inventory",
    "experience",
    "events",
    "maps",
    "animations",
    "images",
    "audio",
    "battle_results",
]


def compare_snapshots(fixture_id: str, ref: Dict[str, Any], native: Dict[str, Any], *, required_dimensions=None) -> Dict[str, Any]:
    """Fail closed: unavailable observations never count as matches.

    A scenario may explicitly declare a smaller scope. The default requires
    every dimension; partial success is never full equivalence.
    """
    required = tuple(COMPARE_DIMENSIONS if required_dimensions is None else required_dimensions)
    if not required or len(set(required)) != len(required) or any(k not in COMPARE_DIMENSIONS for k in required):
        raise ValueError("Invalid comparison scope")
    diffs: List[Dict[str, Any]] = []
    missing = []
    compared = []
    for key in required:
        absent = [side for side, snapshot in (("reference", ref), ("native", native))
                  if key not in snapshot or snapshot[key] is None]
        if absent:
            missing.append({"dimension": key, "missing_from": absent})
            continue
        compared.append(key)
        if ref[key] != native[key]:
            diffs.append({"dimension": key, "reference": ref[key], "native": native[key]})
    status = "divergent" if diffs else "incomplete" if missing else "match"
    return {
        "fixture_id": fixture_id,
        "identical": status == "match",
        "status": status,
        "scope": "full" if set(required) == set(COMPARE_DIMENSIONS) else "partial",
        "required_dimensions": list(required),
        "compared_dimensions": compared,
        "missing_dimensions": missing,
        "coverage": len(compared) / len(required),
        "divergences": diffs,
        "timestamp": time.time(),
    }


