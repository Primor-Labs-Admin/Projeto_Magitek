"""Optional private reference replay; no private payload in Git."""
import os
from pathlib import Path
import pytest
from gd210_reference import run


def test_gd210_snes_reference():
    names=('MAGITEK_TEST_ROM','MAGITEK_TEST_CORE','MAGITEK_GD210_ANCHOR')
    if not all(os.getenv(x) for x in names):pytest.skip('Private ROM, core and GD210 anchor required')
    result=run(*(Path(os.environ[x]) for x in names))
    assert result['command']['scope_mismatches']==result['fight']['scope_mismatches']==0
    assert result['repetitions']==2
