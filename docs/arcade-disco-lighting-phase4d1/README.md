# MEGA ARCADE · Advanced disco lighting

Starting commit `4d36afffe8772e2dc78af9504d4412a29f26d2c7` on `feature/mega-arcade-disco-lighting-phase4d1`.

## Review

| Motif | Production sources rendered in the host fixture |
| --- | --- |
| A · Rainbow Wave | [GIF](rainbow-wave.gif) · [Native](rainbow.png) · [4×](rainbow-4x.png) |
| B · Crossfire | [GIF](crossfire.gif) |
| C · Disco Chase | [GIF](disco-chase.gif) |
| D · Color Explosion | [GIF](color-explosion.gif) · [Native at the stage](stage.png) · [4×](stage-4x.png) |
| All four | [Combined GIF](choreography.gif) · [Stationary stage GIF](dj-stage.gif) · [Scrolling GIF](scroll.gif) |
| Baseline comparison | [Same camera and tick](comparison.png) |

The combined and stationary GIFs play the full 240-tick cycle in four seconds at 60 Hz. Individual excerpts run at a slower review cadence. The approach uses a slowed pan from camera X1088 to X1840. The production C renderer emits the room and stage commands for these references. A host scanline rasterizer decodes their texture, Gouraud table and clip inputs. GIF colors undergo palette quantization. The PNG comparison uses the same camera and tick as the definitive Phase 4C.2 view, and verifies the stage/rear-wall band pixel for pixel.

## Implementation

The baseline uses 80 immutable four-corner tables for each surface. Floor corrections are neutral throughout the cycle. Ceiling gradients alternate two opposite phases across 304-world-pixel repeats. The new choreography replaces only the table suffix of `ARHYBRID.BIN`. The leading 24,576 RGB555 texel bytes retain their exact baseline digest.

- **Rainbow Wave** advances a saturated multicolor ramp across world repeats in both planes.
- **Crossfire** advances the floor ramp and reverses the ceiling ramp. Cooler cyan, purple and blue contrast with magenta, with warmer accents passing through the shared transition colors.
- **Disco Chase** runs two laps of a higher-contrast ramp with stronger and weaker sections. Existing projected floor and ceiling strips carry those gradients into perspective.
- **Color Explosion** builds and releases an eight-step intensity envelope. Each world edge has its own hue trajectory so the release remains multicolored.

Each phrase occupies 60 game ticks. The first three motifs use 16 table entries each per surface and the last uses 32. All four share the same boundary pose. Every neighboring world edge shares the same RGB555 value at a given tick. Within each UV strip the top and bottom corners share the applicable world-edge values, so the directional gradients meet across strip joins in both detail modes. Additive deltas are bounded and the floor uses a gentler range than the ceiling. The immutable tables change only which address is selected for a draw. The original game-state byte, pause and hit-stop gates, and checkpoint reset control the clock. The lighting has no music timing dependency.

## Resource audit

| Resource | Phase 4C.2 | Phase 4D.1 |
| --- | ---: | ---: |
| Arcade VDP1 texture bytes used / unreserved | 449,152 / 2,200 B | **449,152 / 2,200 B** |
| Sprite definitions | 224 / 255 | **224 / 255** |
| Gouraud tables, same reserved VDP1 address range | 160 / 1,280 B | **160 / 1,280 B** |
| CRAM ownership | 8 banks owned | **8 banks owned** |
| Environmental commands, default / high | 28 / 46 | **28 / 46** |
| NBG1 lookahead union / headroom | 1,350 / 314 slots | **1,350 / 314 slots** |
| Linked high WRAM free below SGL | 2,892 B | **2,892 B** |
| Indoor low-WRAM arena slack | 291,012 B | **291,012 B** |

The tables still occupy VDP1 offsets `0x7F9F8–0x7FEF8` exclusive. The existing prop and enemy reservations remain intact. The unreserved VDP1 total stays 700 B above the Phase 4D floor of 1,500 B. No CRAM ownership, persistent work buffers, additional stage sprites or per-frame DMA were introduced.

The [host benchmark](bench-render.c) compares identical camera and tick sweeps, 720,000 draws per mode per run and five runs per revision. Median CPU time was **0.157 → 0.158 µs per frame** in default detail and **0.290 → 0.273 µs** in high detail. Both versions submitted exactly 14,215,513 commands in default and 25,083,709 in high detail across each sweep. The command sink replaces SGL and VDP1, so these small host differences do not establish a Saturn performance gain. On Saturn, measure SH-2 callback timing, SGL submission, VDP1 completion against VBlank, and co-op visibility with characters and effects across the two detail modes.

To reproduce the CPU comparison, extract the starting `src/arcade_hybrid.c` with `git show` to a temporary C file. Compile each revision's renderer with `bench-render.c` using `cc -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -DMF_ARCADE_ENEMY_BANK=1 -DMF_ARCADE_HYBRID=1 -DMF_NOAH_RUN=1 -Isrc -Itests/enemy_banks` and run the resulting executables. To regenerate previews, run `python3 docs/arcade-disco-lighting-phase4d1/render-lighting.py` from the checkout.

## Validation and manual playtest

The host fixture sweeps camera coordinates forward and in reverse, verifies world-repeat table addresses at common camera stops, and checks all 240 ticks in both detail modes for bounds, matching edges and command invariance. The shared boundary pose is checked at each phrase start. The largest tested consecutive RGB555 corner-channel change is six levels, with phrase boundaries at or below five. Host gameplay checks cover pause, hit-stop, restart, the unchanged checkpoint clock and solo/co-op behavior. The native link-only build, staged-payload inspection, link-only `make check` and asset validators verify the production payload. Only the Gouraud suffix and linked executable differ in the staged inventory.

For the manual **Manual Saturn playtest build**, select branch `feature/mega-arcade-disco-lighting-phase4d1`, profile `eugene-combat-phase-b`, and the pushed full commit as `source_ref`. At the dance floor, stand through a full cycle, pan both directions, toggle both detail settings, pause mid-phrase and reload the arcade checkpoint. Repeat with two players and active effects to check readability, RGB555 banding and hardware frame pacing.
