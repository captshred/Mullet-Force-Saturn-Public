#!/usr/bin/env python3
"""Exercise Phase C against the staged development profile."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='mf-roxie-combat-') as tmp:
    executable = Path(tmp) / 'combat'
    subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    '-include', 'build/build-info.h', '-Isrc',
                    '-DMF_LEVEL1_PROGRESSION=1', '-DMF_MEGA_ARCADE=1',
                    '-DMF_RAT_BIRDS=1', '-DMF_BRUCE_RUNTIME=1', '-DMF_DEV_MODE=1',
                    'tests/arcade_bank/combat.c', 'src/bruce.c', 'src/arcade_hud.c', '-o', str(executable)],
                   cwd=root, check=True)
    subprocess.run([str(executable)], cwd=root, check=True)
