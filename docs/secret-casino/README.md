# Purple Spade · Secret Casino Phase 1C

**[Hank · approved standing artwork](tourist/hank/README.md)** — Candidate B is the definitive 58 × 88 sprite. The linked record includes the HQ master and animation palette.

[Native panorama](native.png) · [3× seam inspection](seam.png) · [Right-to-left scroll](scroll.gif) · [Yabause gameplay captures](views.png)

The native image decodes the packed Saturn asset. The GIF uses 141 consecutive camera crops at eight-pixel intervals. The gameplay sheet shows actual 320×240 emulator frames, read across each row. The second row crosses the curtain and approaches the cans. The third shows both of the existing juice drops. The last reaches the bar.

## One room

Camera X starts at 1120 with Buck and Chuck at X 1400 and 1364, facing left. The camera can return from the bar at X 0 without a checkpoint, gate, stage clear or audio transition. Ground depth remains 186–229. The curtain at the junction is scenery.

Run `python3 tools/pack-casino.py casino2.png casinob.png` with the two supplied originals and Pillow and NumPy. The left panel occupies X 0–719 and the original right panel X 720–1439. Both fit without cropping. Local row blends span at most 21 pixels on each side, using adjacent ceiling, light, wallpaper, trim and carpet material. One RGB555 palette is fitted to the complete room with index zero reserved. All 255 opaque colors are used.

The existing arcade ring maps 180 logical columns onto 128 physical columns. The 43-column window keeps 1,290 cells in view and guard space, with 1,320 across adjacent windows before prefetch. The same map and cache remain active across X 720. No separate Dance Floor overlay or VDP1 scenery is needed.

## Encounters and supplies

| Area | Camera thresholds |
| --- | --- |
| Entrance and slots | 1120 and 1060 |
| Sofa and blackjack | 990 and 820 |
| Roulette and craps | 640 and 455 |
| Bar | 220 and 82 |

Crossing each threshold queues one Trevor permanently. The first stands at X 1172. Others enter from outside the viewport as an actor slot becomes free. A dying enemy holds its slot through the final animation frame. The casino permits three simultaneous enemies in either mode. Two byte counters track arrivals due and issued, so backtracking cannot skip pending enemies or issue another copy. Restart clears both counters.

The existing street can and pickup path places the pair at X 446 and 486 near the plant. The second is stocked when Chuck joins. Disconnect hides an unopened second can. Revealed drops stay available and consumed ones stay consumed. A pickup restores up to 50 health and uses the existing GLUG request. Both players share one intact DR0 sprite and one MJUICE sprite. Neither was in the Phase 1B casino bank.

## Allocation comparison

Baseline b707550482c1cc9b5b3d779566b0c68821e47374, same developer profile. All sizes in bytes unless indicated.

| Resource | Phase 1B | Phase 1C |
| --- | ---: | ---: |
| VDP1 used / free below Gouraud tables | 298,944 / 158,264 | 303,552 / 153,656 |
| Sprite definitions used / available | 155 / 100 | 157 / 98 |
| Trevor texture set | 33,024 | 33,024 |
| Can and pickup textures | 0 | 3,072 + 1,536 |
| High WRAM static end | 0x060bd420 | 0x060bd6e0 |
| High WRAM gap to 0x060c0000 | 11,232 | 10,528 |
| Low WRAM gap above run cache | 25,294 | 25,294 |
| World overlay used / unused inside 657,408 | 173,312 / 484,096 | 346,112 / 311,296 |
| Source patterns | 2,700 | 5,400 |
| VDP2 character cache / map | 106,496 / 16,384 | 106,496 / 16,384 |
| CRAM banks free | 0 | 0 |
| SCSP capacity / added allocation | 524,288 / 0 | 524,288 / 0 |

The executable consumes an additional 704 bytes of high WRAM overall. The 172,800 extra tile bytes use the preallocated world overlay. The reference and slot tables retain their original capacity. The temporary CD buffer remains 65,540 bytes. Static link clearance does not measure runtime heap use.

## Validation

- The SH-2 build, staged payload and full disc checks passed, including the executable, source digest, GFS lookups and file contents. All 345,600 panorama pixels and 141 GIF frames matched the decoded data. The host cache test checked every visible VRAM word at all 1,121 camera positions both ways after two resets.
- Host tests covered 1P and 2P stair entry, health and score carry, movement parity, normal melee combat, traversal with three live enemies, all eight terminal defeats through the damage path, backtracking, late join, pickup healing, one GLUG request per pickup, restart and 40 bank swaps.
- Controller-only Yabause HLE runs of code revision 247f927ff4314a3323f01792011edc612072150b used Section Select, joined Chuck, walked from the door past the curtain to the bar, broke both cans and tested Restart Section. A read-only SCSP key-on trace showed the same opening pattern at Level 1 frame 1165, casino frame 1421 and restart frame 2740. All 435 music sample addresses through frame 2729 matched the Phase 1B reference in order. The pickup keyed the GLUG sample at address 506036 on frame 2320. No music source or sound data changed. The [Phase 1B opening comparison](openings.flac) remains available.
- The natural stairwell route and all eight defeats were tested in host simulation. Physical Saturn CD latency, the full encounter on hardware, the long music loop and sustained three-enemy co-op frame pacing remain hardware checks.

## Manual build

Use **Manual Saturn playtest build** from **the-one**, profile **eugene-combat-phase-b**, with **source_ref** set to the Phase 1C commit SHA.
