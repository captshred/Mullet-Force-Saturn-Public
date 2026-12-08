# MEGA ARCADE final DJ stage placement

Production moves the Phase 4D.3 composition exactly 150 world pixels left, 10 pixels right of Phase 4E Candidate A. The deck and lip now span X1740–1953. The far-right camera limit remains X1840 and the dance-floor world bounds remain X1440–2160. The platform is scenery and ends above the Y172–229 playable feet band.

The indexed wall patch translates the sign, speaker stacks, booth, and fixtures as a group and restores the exposed wall from the original DANCEWAL patterns. Every wall pixel at X2104 and beyond, including the stairwell, is identical to Phase 4D.3. The old platform could cover part of the doorway threshold in projection. Moving the platform reveals those pixels in the far-right view. All stage-specific VDP1 anchors share the 150-pixel translation, including the equalizer, disco facets, starbursts, and the three moving reflections. The original perspective, textures, lip ramp and 240-tick global lighting program remain in use.

## Review

- [Native 320 × 240](native.png) and [4× nearest-neighbor](native-4x.png)
- [Full dance-floor approach and departure](scroll.gif)
- [Far-right viewport](far-right.png)
- [Combined Phase 4D lighting and animation](lighting.gif)
- [Before and after at matching camera positions](comparison.png)
- [Yabause captures from the native BIN/CUE](yabause.png)

The preview script uses the production renderer's traced VDP1 commands and indexed wall assets. It compares the projected stage against Phase 4D.3 at camera X+150 and compares the room at the same camera position. The host trace covers all cameras from X1120 to X1840 and samples stage animation every fourth tick of the room cycle. The Yabause captures use controller input and the existing Developer Menu to load MEGA ARCADE, join Chuck, pan in both directions, resume to advance the room clock, and revisit the same two camera positions.

## Resource audit

| Resource | Phase 4D.3 | Final |
| --- | ---: | ---: |
| Permanent VDP1 texture bytes used / unreserved | 449,280 / 2,072 | 449,280 / 2,072 |
| Sprite definitions | 225/255 | 225/255 |
| Environment commands, default / high / off | 40 / 58 / 13 | 40 / 58 / 13 |
| Gouraud tables | 160 | 160 |
| CRAM banks in use | 8 | 8 |
| Wall tiles / mapped payload | 294 / 20,796 B | 294 / 20,796 B |
| NBG1 cache slots / peak lookahead | 1,664 / 1,350 | 1,664 / 1,350 |
| Real stream fixture peak pins / far-right pins | 1,320 / 284 | 1,320 / 205 |
| Peak sequential uploads | 8 tiles / 512 B | 8 tiles / 512 B |
| Linked high-WRAM headroom | 1,276 B | 1,276 B |
| Indoor low-WRAM slack | 291,012 B | 291,012 B |

## Build and validation

Use **Manual Saturn playtest build** on `feature/mega-arcade-dj-stage-relocation-final`, profile `eugene-combat-phase-b`, and set `source_ref` to the full SHA of the desired reviewed commit. Download the matching artifact, extract the BIN and CUE together, and open the CUE.

The full native build exercised the same profile and packaged a MODE1/2048 BIN/CUE. ISO9660 lists the transplanted wall in `COMBAT/DJWALL.BIN` and resolves `0.BIN` at LBA 40. The shipped boot validator resolves the executable through the directory and checks the recorded extent and bytes. The staged asset and disc validators compare the migrated wall and approved stage textures. Physical Saturn testing remains pending.

Regenerate the indexed wall and previews from the pinned source history after a native build.

```sh
python3 tools/relocate-dj-wall.py --output assets/arcade-dance-floor/DJWALL.BIN
python3 tools/validate-dj-stage.py
python3 docs/arcade-dj-stage-relocation-final/render.py
```
