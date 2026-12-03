#!/usr/bin/env python3
"""Run the selected profile's actual boot loaders with host allocation mocks.
Requires build/build-info.h and staged build/cd assets from the native wrapper.
No Saturn execution, DMA or performance measurement is implied.
"""
from pathlib import Path
import argparse, csv, subprocess, tempfile, sys
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--without-combo',action='store_true',help='compare identical profile with the two cross textures disabled')
parser.add_argument('--legacy-fx',action='store_true',help='retain BU01 upload to compare the original allocation')
parser.add_argument('--phase5',action='store_true',help='disable Ricky for the Phase 5 comparison')
parser.add_argument('--phase4',action='store_true',help='restore original interleaved enemy registration order')
parser.add_argument('--phase3',action='store_true',help='restore the original 256x40 HUD panel')
parser.add_argument('--phase2',action='store_true',help='restore both duplicate registrations for Phase 2 comparison')
parser.add_argument('--phase1',action='store_true',help='restore the 83 Phase 2 registrations')
parser.add_argument('--legacy-bat',action='store_true',help='retain the 18 historical registrations for a counterfactual comparison')
args=parser.parse_args()
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='mf-sprite-audit-') as temp:
    work=Path(temp)
    info=(root/'build/build-info.h').read_text()
    phase_b = '#define MF_ARCADE_ENEMY_BANK 1' in info
    if phase_b:
        if any(vars(args).values()):
            parser.error('Historical comparisons require their corresponding non-Phase-B build')
        # These feature flags come from make/saturn.mk in the native build.
        info += '\n#define MF_LEVEL1_PROGRESSION 1\n#define MF_RAT_BIRDS 1\n'
        info += '#define MF_BRUCE_RUNTIME 1\n#define MF_BRUCE_SATURN 1\n#define MF_MEGA_ARCADE 1\n'
        info += 'extern volatile unsigned short bank_mock_fbcr;\n#define JO_VDP1_FBCR bank_mock_fbcr\n'
    dual='#define MF_ARCADE_FX 1' in info and not args.legacy_fx
    if args.legacy_bat or args.legacy_fx:
        info=info.replace('#define MF_LEGACY_SPRITE_CLEANUP 1','#define MF_LEGACY_SPRITE_CLEANUP 0')
    if args.phase1 or args.legacy_bat or args.legacy_fx:
        info=info.replace('#define MF_LEGACY_SPRITE_PHASE2 1','#define MF_LEGACY_SPRITE_PHASE2 0')
    if args.phase2 or args.phase1 or args.legacy_bat or args.legacy_fx:
        info=info.replace('#define MF_DUPLICATE_TEXTURE_CLEANUP 1','#define MF_DUPLICATE_TEXTURE_CLEANUP 0')
    if args.phase3 or args.phase2 or args.phase1 or args.legacy_bat or args.legacy_fx:
        info=info.replace('#define MF_HUD_PANEL_MEMORY 1','#define MF_HUD_PANEL_MEMORY 0')
    if args.phase4 or args.phase3 or args.phase2 or args.phase1 or args.legacy_bat or args.legacy_fx:
        info=info.replace('#define MF_ENEMY_SPRITE_BANKS 1','#define MF_ENEMY_SPRITE_BANKS 0')
    if args.phase5 or args.phase4 or args.phase3 or args.phase2 or args.phase1 or args.legacy_bat or args.legacy_fx:
        info=info.replace('#define MF_RICKY_ENEMY 1','#define MF_RICKY_ENEMY 0')
    vehicle=int('#define MF_VEHICLE_AMBUSH 1' in info)
    ricky='#define MF_RICKY_ENEMY 1' in info
    banked='#define MF_ENEMY_SPRITE_BANKS 1' in info
    hud_panel='#define MF_HUD_PANEL_MEMORY 1' in info
    duplicate='#define MF_DUPLICATE_TEXTURE_CLEANUP 1' in info
    phase2='#define MF_LEGACY_SPRITE_PHASE2 1' in info
    cleanup='#define MF_LEGACY_SPRITE_CLEANUP 1' in info
    removed=(18 if cleanup else 0)+(83 if phase2 else 0)+(2 if duplicate else 0);saved=(65952 if cleanup else 0)+(107968 if phase2 else 0)+(2016 if duplicate else 0)+(19840 if hud_panel else 0)
    if args.legacy_fx:info=info.replace('#define MF_ARCADE_FX 1','#define MF_ARCADE_FX 0')
    if args.without_combo and dual:raise SystemExit('Disable dual FX with --legacy-fx before disabling the required combo profile')
    if args.without_combo:
        assert '#define MF_PUNCH_COMBO 1' in info
        info=info.replace('#define MF_PUNCH_COMBO 1','#define MF_PUNCH_COMBO 0')
    (work/'build-info.h').write_text(info)
    source=(root/'src/main.c').read_text().split('static int depth_key')[0]
    source='#include <assert.h>\n#include <stdio.h>\nvoid audit_finish(void);\n'+source
    if phase_b:
        source += '''
void startup_totals(void)
{
    fprintf(stderr,"startup definitions=%d accounted bytes=%u\\n",
            jo_get_last_sprite_id()+1,mf_animation_texture_bytes());
}
'''
    source+='\nint main(void){load_assets();if(asset_error){fprintf(stderr,"Asset E%d %s %d\\n",asset_error,asset_item,asset_index);return 1;}audit_finish();return 0;}\n'
    if phase_b:
        source = source.replace('load_assets();if', 'load_assets();startup_totals();if')
    (work/'loader.c').write_text(source)
    subprocess.run(['cc','-std=c99','-ffunction-sections','-fdata-sections',
        '-include',str(work/'build-info.h'),'-I'+str(work),'-I'+str(root/'tests/enemy_banks'),
        '-I'+str(root/'src'),'-I'+str(root/'build'),str(work/'loader.c'),
        *[str(root/p) for p in ['tests/enemy_banks/audit.c','src/animation_preview.c',
                                 'src/corporate_animation.c','src/ricky_animation.c','src/gallery.c','src/enemy_sprite_bank.c']],
        *([str(root/'src/roxie.c'),str(root/'src/game.c')] if phase_b else []),
        '-Wl,--gc-sections','-o',str(work/'audit')],check=True,cwd=root)
    result=subprocess.run([str(work/'audit')],check=False,cwd=root,capture_output=True,text=True)
    if result.returncode: raise SystemExit(result.stderr)
    rows=list(csv.DictReader(result.stdout.splitlines()))
    if phase_b:
        expected = [
            (rows[:135], 135, 217280),
            (rows[135:141], 6, 48640),
            (rows[141:144], 3, 9216),
            (rows[144:145], 1, 15360),
            (rows[145:146], 1, 1536),
            (rows[146:152], 6, 2368),
            (rows[152:166], 14, 33024),
            (rows[166:], 23, 106112),
        ]
        for group, definitions, size in expected:
            assert len(group) == definitions, group
            assert sum(int(row['allocated_bytes']) for row in group) == size, group
        assert [row['path'] for row in rows[135:146]] == (
            ['COMBAT/HEAVY.BIN'] * 6 + ['DR0.TGA', 'DR1.TGA', 'DR2.TGA',
                                      'MF88.TGA', 'COMBAT/MJUICE.BIN'])
        assert [row['format'] for row in rows[146:152]] == ['indexed4'] * 5 + ['indexed8']
        assert [row['path'] for row in rows[152:166]] == [
            f'{prefix}{i:02}.TGA' for prefix, count in [('CP', 10), ('CQ', 4)] for i in range(count)]
        assert [row['path'] for row in rows[166:]] == [f'RICKY/RK{i:02}.TGA' for i in range(23)]
        assert int(rows[-1]['vdp1_offset']) + int(rows[-1]['allocated_bytes']) - 0x10000 == 433536
        assert 'startup definitions=189 accounted bytes=433536' in result.stderr
        sys.stdout.write(result.stdout)
        sys.stderr.write(result.stderr)
        raise SystemExit(0)
    assert len(rows)==vehicle+(253 if args.without_combo else 255)-removed+(25 if ricky else 0)
    assert sum(int(r['allocated_bytes']) for r in rows)==15360*vehicle+(446304 if args.without_combo else 452800 if dual else 453344)-saved+(114048 if ricky else 0)
    assert sum(r['path']=='EXPLODE.TGA' for r in rows)==int(dual)
    assert sum(r['path']=='BU01.TGA' for r in rows)==int(not dual)
    assert sum(int(r['allocated_bytes'])==0 for r in rows)==14
    retired={'LEGS.TGA','AL0.TGA','AL1.TGA','AL2.TGA'}|{f'{a}{i:02}.TGA' for a in ('BT','CT') for i in range(7)}
    assert not (retired & {r['path'] for r in rows}) if cleanup else retired <= {r['path'] for r in rows}
    if phase2:
        import json
        manifest=json.loads((root/'assets/legacy-sprite-phase2.json').read_text())
        assert not (set(manifest['removed']) & {r['path'] for r in rows})
        assert {'RBV00.TGA',*[f'COMBAT/CA{i:02}.TGA' for i in (*range(8),*range(28,36)) if not (duplicate and i in (2,30))]} <= {r['path'] for r in rows}
    if duplicate:
        assert not ({'COMBAT/CA02.TGA','COMBAT/CA30.TGA'} & {r['path'] for r in rows})
        assert {'GB2.TGA','GC2.TGA'} <= {r['path'] for r in rows}
    panel=next(r for r in rows if r['path']=='generated:panel')
    assert (int(panel['width']),int(panel['height']),int(panel['allocated_bytes']))==((8,40,640) if hud_panel else (256,40,20480))
    prefix=138+vehicle
    if vehicle:
        car=next(r for r in rows if r['path']=='MF88.TGA')
        assert (int(car['width']),int(car['height']),int(car['allocated_bytes']))==(192,80,15360)
    if banked:
        assert sum(int(r['allocated_bytes']) for r in rows[:prefix])==224000+15360*vehicle
        assert {r['path'] for r in rows[prefix:prefix+14]}=={f'{p}{i:02}.TGA' for p,n in [('CP',10),('CQ',4)] for i in range(n)}
        assert sum(int(r['allocated_bytes']) for r in rows[prefix:prefix+14])==33024
        assert all(r['path']!='alias' for r in rows[prefix:prefix+14])
    if ricky:
        assert len(rows)==177+vehicle and sum(int(r['allocated_bytes']) for r in rows)==371072+15360*vehicle
        assert [r['path'] for r in rows[prefix+14:]]==[f'RICKY/RK{i:02}.TGA' for i in range(25)]
        assert 458488-371072-15360*vehicle>=49152
    def usage(row):
        if row['path']=='MF88.TGA':return 'persistent MF-88; indexed street palette; shared by both passes'
        if banked and int(row['id'])>=prefix:return 'replaceable Corporate Punk suffix; palette4 persistent/shared'
        name=row['path']
        if name=='alias':return 'stable row/tail view: HQ torch or jump; shares existing payload'
        if name.startswith('COMBAT/'):return 'shared attack sequence bank: jab/cross lower/horizontal contact plus legacy bat poses'
        for family,label in [('HQTORCH/','HQ blowtorch'),('HQJUMP/','jump and aerial kick'),('HQHURT/','hurt reactions'),('HQDEATH/','death lower pieces'),('COMBO/','jab-jab-cross upper')]:
            if name.startswith(family):return label
        if name.startswith(('BT','CT','AL')) or name=='LEGS.TGA':return 'legacy bat/aerial fallback; selected fast profile does not deploy planted bat'
        if name.startswith(('BU','CH','NL')):return 'legacy player fallback pieces; shared lower/body consumers'
        if name.startswith(('CP','HQ')):return 'Corporate Punk shared enemy bank'
        if name.startswith(('DR','SHADOW','HIT','EXPLODE','generated:')):return 'world object/effect or HUD'
        if name.startswith(('FL','EM','CHARGE')):return 'shared torch effect'
        return 'resident movement/gallery/review part; shared animation resource tables'
    for row in rows:row['usage']=usage(row)
    writer=csv.DictWriter(sys.stdout,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
    sys.stderr.write(result.stderr)
