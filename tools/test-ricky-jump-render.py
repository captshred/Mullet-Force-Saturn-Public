#!/usr/bin/env python3
from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[1]
build_info=(R/'build/build-info.h').read_text()
car=int('#define MF_VEHICLE_AMBUSH 1' in build_info)
noah='#define MF_NOAH_RUN 1' in build_info
with tempfile.TemporaryDirectory(prefix='jump-render-') as d:
 w=Path(d);unit=w/'render.c';unit.write_text('#include <assert.h>\n#include <stdio.h>\n#include <string.h>\n'+(R/'src/main.c').read_text().split('static void update(void)')[0]+'\n'+(R/'tests/ricky/jump-render.inc').read_text());exe=w/'render'
 # This mock exercises the historical exterior texture layout.
 fixture_info=w/'build-info.h'
 fixture_info.write_text(build_info.replace(
     '#define MF_ARCADE_ENEMY_BANK 1\n', '#define MF_ARCADE_ENEMY_BANK 0\n').replace(
     '#define MF_ROXIE_COMBAT 1\n', '#define MF_ROXIE_COMBAT 0\n').replace(
     '#define MF_EUGENE_COMBAT 1\n', '#define MF_EUGENE_COMBAT 0\n'))
 if noah:
  for name in ("RK23.TGA", "RK24.TGA"):
   assert (R/"build/cd/RICKY"/name).is_file(), name
 for full_art in ((0, 1) if noah else (1,)):
  subprocess.run(['cc',f'-DMF_RICKY_FULL_ART={full_art}','-std=c99','-fsanitize=undefined','-fno-sanitize-recover=all','-ffunction-sections','-fdata-sections','-include',str(fixture_info),'-I'+d,'-I'+str(R/'src'),'-I'+str(R/'build'),'-I'+str(R/'tests/enemy_banks'),str(unit),str(R/'tests/ricky/polish-trace.c'),*[str(R/'src'/n) for n in ('animation_preview.c','corporate_animation.c','enemy_sprite_bank.c','gallery.c','player_animation.c','game.c','ricky_animation.c')],'-Wl,--gc-sections','-o',str(exe)],check=True)
  lines=subprocess.check_output([str(exe)],cwd=R,text=True).splitlines();key=None;count=0
  for line in lines:
   f=line.split('|')
   if f[0]=='JUMP':key=tuple(map(int,f[1:]))
   elif f[0]=='DRAW' and key and int(f[2]) in (168+car,169+car):
    slot,facing,state,flash=key;pose=17 if state==4 else 16
    assert int(f[2])==152+car+pose
    assert int(f[4])==150-(28 if facing>0 else 36) if pose==17 else int(f[4])==150-(22 if facing>0 else 26)
    assert int(f[5])==200-(12 if state==4 else 0)-(100 if pose==17 else 61)
    assert int(f[-1])==(3 if flash else 2) and int(f[7])==(facing<0)
    count+=1
  assert count==24,count
  for line in lines:
   if line.startswith("PASS"):
    print(line)
