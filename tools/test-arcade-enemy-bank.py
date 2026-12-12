#!/usr/bin/env python3
"""Host test of real bank control and Roxie registration against VDP1 mocks."""
from pathlib import Path
import argparse
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--eugene', action='store_true')
parser.add_argument('--hybrid', action='store_true', help='test the mixed arcade with the projected surfaces')
args = parser.parse_args()

ROOT = Path(__file__).resolve().parents[1]
FLAGS = '''
MF_ARCADE_ENEMY_BANK MF_MEGA_ARCADE MF_NOAH_RUN MF_BRUCE_RUNTIME MF_RAT_BIRDS
MF_VEHICLE_AMBUSH MF_ENEMY_SPRITE_BANKS MF_RICKY_ENEMY MF_HUD_PANEL_MEMORY
MF_LEVEL2_WINGSUIT MF_LEVEL1_STAGE_CLEAR MF_CORPORATE_PUNK MF_CORPORATE_REFINED
MF_CP_HQ_COMBAT MF_LEVEL1_PROGRESSION MF_BRUCE_SATURN MF_DUPLICATE_TEXTURE_CLEANUP
MF_LEGACY_SPRITE_PHASE2 MF_LEGACY_SPRITE_CLEANUP MF_FAST_RUNNING_BAT MF_PUNCH_COMBO
MF_RUN_BAT MF_RUNNING_BAT_VISUALS MF_COMBAT_ANIMATION MF_ATTACK_SEQUENCE MF_JAB_COHESION
MF_ARCADE_FX MF_PLAYABLE_ANIMATION MF_ANIMATION_PREVIEW MF_ORIGINAL_THREE_WALK
MF_HQ_TORCH MF_HQ_JUMP MF_PLAYER_HURT MF_PLAYER_DEATH MF_LIVE_CITY_PARALLAX MF_CITY_CLEANUP MF_DASH_ENABLED
'''.split()
if args.eugene or args.hybrid:
    FLAGS += ['MF_ROXIE_COMBAT', 'MF_EUGENE_COMBAT']
sources = ['tests/arcade_bank/lifecycle.c', 'src/enemy_sprite_bank.c', 'src/roxie.c']
if args.hybrid:
    FLAGS.append('MF_ARCADE_HYBRID')
    sources += ['src/arcade_hybrid.c', 'src/stairwell_materials.c', 'src/corporate_animation.c']
with tempfile.TemporaryDirectory(prefix='mf-arcade-bank-') as directory:
    work = Path(directory)
    header = work / 'build-info.h'
    header.write_text('#pragma once\n'
                      + ''.join(f'#define {flag} 1\n' for flag in FLAGS)
                      + 'extern volatile unsigned short bank_mock_fbcr;\n'
                      + '#define JO_VDP1_FBCR bank_mock_fbcr\n')
    exe = work / 'lifecycle'
    subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=undefined', '-fno-sanitize-recover=all',
                    '-include', str(header), '-I'+directory, '-Isrc', '-Itests/enemy_banks',
                    *sources,
                    '-o', str(exe)], cwd=ROOT, check=True)
    subprocess.run([str(exe)], cwd=ROOT, check=True)
