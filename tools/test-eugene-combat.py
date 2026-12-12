#!/usr/bin/env python3
"""Exercise Eugene Phase B against the staged development profile."""
from pathlib import Path
import argparse
import re
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--hybrid', action='store_true')
args = parser.parse_args()

root = Path(__file__).resolve().parents[1]
if args.hybrid:
    link_map = (root / 'build/game.map').read_text()
    end = re.search(r'^\s*0x([0-9a-f]+)\s+__bend\s*=', link_map, re.MULTILINE)
    assert end and int(end[1], 16) < 0x060c0000, 'Mixed arcade exceeds SGL work-RAM boundary'
    print(f'PASS linked hybrid work-RAM end 0x{int(end[1], 16):08x}')
with tempfile.TemporaryDirectory(prefix='mf-eugene-combat-') as tmp:
    executable = Path(tmp) / 'combat'
    flags = Path(tmp) / 'build-info.h'
    flags.write_text((root / "build/build-info.h").read_text())
    hybrid = ['-DMF_ARCADE_HYBRID=1', '-DMF_ARCADE_DEATH_VOCALS=1'] if args.hybrid else []
    subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    '-include', str(flags), '-Isrc',
                    '-DMF_LEVEL1_PROGRESSION=1', '-DMF_MEGA_ARCADE=1',
                    '-DMF_RAT_BIRDS=1', '-DMF_BRUCE_RUNTIME=1', '-DMF_DEV_MODE=1', *hybrid,
                    'tests/arcade_bank/eugene.c', 'src/bruce.c', 'src/arcade_hud.c', '-o', str(executable)],
                   cwd=root, check=True)
    subprocess.run([str(executable)], cwd=root, check=True)
    if args.hybrid:
        subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Werror',
                        '-fsanitize=undefined', '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                        '-Itests/sound_mock', '-Isrc', 'tests/arcade_bank/death_vocals.c',
                        '-o', str(executable)], cwd=root, check=True)
        subprocess.run([str(executable)], cwd=root, check=True)

        subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Werror',
                        '-fsanitize=undefined', '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                        '-DMF_LEVEL1_STAGE_CLEAR=1', '-DMF_RICKY_ENEMY=1', '-DMF_LEVEL1_WORLD_FLOW=1',
                        '-DMF_ARCADE_DEATH_VOCALS=1', '-DMF_ARCADE_HYBRID=1', '-Itests/sound_mock', '-Isrc',
                        'tests/bruce_sfx_test.c', '-o', str(executable)], cwd=root, check=True)
        subprocess.run([str(executable)], cwd=root, check=True)
        gameplay = ['cc', '-std=c99', '-Wall', '-Wextra', '-Werror',
                    '-DMF_LEVEL1_PROGRESSION=1', '-DMF_DEV_MODE=1', '-DMF_LEVEL2_WINGSUIT=1',
                    '-DMF_DEV_STAGE_SKIP=1', '-DMF_DASH_ENABLED=1', '-DMF_LEVEL1_STAGE_CLEAR=1',
                    '-DMF_BRUCE_RUNTIME=1', '-DMF_VEHICLE_AMBUSH=1', '-DMF_RICKY_ENEMY=1',
                    '-DMF_BRUCE_VICTORY_CHUG=1', '-Isrc']
        for fixture, extra in [('level1_progression_test.c', ['-DMF_MEGA_ARCADE=1']),
                               ('mullet_juice_test.c', [])]:
            subprocess.run([*gameplay, *extra, 'tests/'+fixture, 'src/bruce.c',
                            '-o', str(executable)], cwd=root, check=True)
            subprocess.run([str(executable)], cwd=root, check=True)
