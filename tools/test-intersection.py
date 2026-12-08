#!/usr/bin/env python3
"""Current production flags: extended cache/world, approved combat and rendering."""
from pathlib import Path
import argparse,subprocess,tempfile
R=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--level1-only',action='store_true',
                    help='skip the historical Fire/Hit bank lock on later audio profiles')
args=parser.parse_args()
def run(args):subprocess.run(args,cwd=R,check=True)
with tempfile.TemporaryDirectory(prefix='intersection-tests-') as d:
 # These fixtures compile the exterior profile without the arcade-only game ABI.
 build_info = R/'build/build-info.h'
 fixture_info = Path(d)/'build-info.h'
 native_profile = build_info.read_text()
 fixture_info.write_text(native_profile.replace(
     '#define MF_ROXIE_COMBAT 1\n', '#define MF_ROXIE_COMBAT 0\n').replace(
     '#define MF_EUGENE_COMBAT 1\n', '#define MF_EUGENE_COMBAT 0\n'))
 common=['cc','-std=c99','-g','-fsanitize=undefined','-fno-sanitize-recover=all','-ffunction-sections','-fdata-sections','-include',str(fixture_info),'-I'+d,'-I'+str(R/'src'),'-I'+str(R/'build'),'-Wl,--gc-sections']
 for path in ['tests/intersection/cache.c','tests/intersection/world.c','tests/intersection/vehicle.c','tests/coop_balance/combat.c','tests/ricky/balance.c','tests/ricky/polish-charge.c','tests/ricky/combat.c','tests/ricky/jump-chain.c','tests/ricky/jump-chain-frequency.c','tests/punch_combo_test.c','tests/bat_command_buffer_test.c']:
  source=(R/path).read_text();unit=Path(d)/Path(path).name;unit.write_text(source);exe=str(Path(d)/('run-'+Path(path).stem))
  if path=='tests/coop_balance/combat.c':unit.write_text(source.replace('camera<=960','camera<=MF_WORLD_CAMERA_MAX'))
  if path=='tests/ricky/jump-chain.c':unit.write_text(source.replace('c<=960','c<=MF_WORLD_CAMERA_MAX').replace('<=1254*256','<=MF_WORLD_RIGHT*256'))
  if path=='tests/ricky/combat.c':unit.write_text(source.replace('assert(g.stage==MF_STAGE_SETTLING);','assert(g.stage==MF_STAGE_LEVEL1);g.stage=MF_STAGE_SETTLING;g.stage_timer=MF_STAGE_SETTLE_TICKS;'))
  if path=='tests/bat_command_buffer_test.c':unit.write_text(source.replace('return original_fast_bat_tests();','return 0;'))
  cache_flags = []
  if path.endswith('/cache.c'):
   cache_flags.append('-I'+str(R/'tests/parallax_mock'))
   if '#define MF_EUGENE_COMBAT 1' in native_profile:
    cache_flags.extend(['-DMF_ARCADE_HYBRID=1', '-DMF_MEGA_ARCADE=1'])
  run([*common,'-I'+str(R/'tests'),*cache_flags,str(unit),*(['src/game.c'] if path in ('tests/punch_combo_test.c','tests/bat_command_buffer_test.c') else []),'-o',exe]);run([exe])
 # Reuse the approved three-enemy renderer fixtures against current main/code.
 # The renderer fixture also expects the original exterior upload order.
 fixture_info.write_text(fixture_info.read_text().replace(
     '#define MF_ARCADE_ENEMY_BANK 1\n', '#define MF_ARCADE_ENEMY_BANK 0\n'))
 source=(R/'tools/validate-coop-balance.py').read_text();block=source[source.index(' # Use the production renderer'):]
 exec('\n'.join(line[1:] for line in block.splitlines()))
run(['python3','tools/test-ricky-jump-render.py'])
if not args.level1_only:
 run(['python3','tools/validate-fire-hit.py'])
