# Stairwell hardware optimization 1A

Baseline `d3fb3ee05ecc91948c4832c603b68768f7114e0d`. NTSC developer build with the hybrid arcade bank. Physical Saturn verification is pending. The hardware flashing cause remains open.

## Geometry and pacing

| Work | Baseline | Phase 1A |
|---|---:|---:|
| Projected surfaces constructed per room install | 0 | 408 |
| Projected surfaces constructed per steady frame | 408 | 0 |
| Camera visibility per frame | 408 individual bounds checks | 13 pairs of mask words |
| Candidates constructed over one 114,400-view sweep | 46,675,200 | 408 |
| Stair submissions per view, mean / peak | 129.45 / 229 | 129.45 / 229 |
| Projected area per view, mean / peak in square pixels | 46,253.5 / 63,844 | 46,253.5 / 63,844 |

The host recorder swept 275 horizontal positions × 416 vertical positions, X outermost. Both streams produced 14,809,558 commands. SHA-256 of the little-endian host counts followed per view by 32-byte sprite records and signed 32-bit integer keys was `e89b86372b9e097fef383832ec6305789d7f6ff4f22b7c30541e6b62460553e4` for each version. This covers materials, order and coordinates before SGL sorting. The regression suite retains totals, peak, depth and actor occlusion checks. The area estimate sums unclipped projected quadrilaterals including overlaps and transparent texels. It excludes actors and effects and cannot predict VDP1 drawing time.

The room builder resolves materials after bank installation, computes depth and projection once and marks each camera interval by its endpoints. Prefix XOR builds visibility masks. Intersecting them skips invisible groups before translation. Only visible templates get a local copy for camera translation and SGL submission. Merging adjacent textured bands could stretch repeats or move faces across actor sort keys. No face was proven redundant across all views and actor depths. Fill, DMA and sort volume therefore remain risks.

The pinned SGL configuration has MaxPolygons 1,761, SortListSize 21,204 bytes and SpriteBufSize 127,152 bytes. The 255 Jo definitions are texture IDs. The stair peak alone is well below the configured polygon limit. The linked slSetSprite path stages a 36-byte work entry and records sort data. A successful return does not certify the final combined list. Jo calls slSynch once per frame with JO_FRAMERATE 1. Phase 1A requests SGL dynamic frame handling during stair rendering after bank readiness and EDSR.CEF completion, and turns it off during handoff. Checking CEF before enabling avoids entering the library's wait path while drawing is outstanding. SGL retains ownership of switching and the existing bank fences remain in place. This mitigates incomplete presentation risk. Neither the host comparison nor Yabause isolates late hardware drawing from CPU delay or proves that flashing has stopped.

## Controls and simulation

Jo updates peripherals before the reset callback. That callback now saves both existing pad reads, including connection state, in a 16-entry history before the VBlank counter advances. Aligned volatile stamps bracket reads and writes. Gameplay replays one sample per tick, with at most six ticks per render. Previously the latest pad state represented the elapsed interval and elapsed ticks beyond six were discarded. Up to twelve ticks now survive a stall. Older excess or overwritten samples count toward DROP. A sub-field tap that the peripheral never samples cannot be recovered. Menu, reset and room transitions retain separate handling.

Ricky and rat-bird decisions still run with the original game step. Catch-up can repeat the AI work up to six times before drawing. No per-enemy hardware timing was available. Physics, hit stop, movement multipliers, quotas, collisions, camera logic, assets, sound and casino code are unchanged.

## Memory

| Resource | Baseline | Phase 1A |
|---|---:|---:|
| High WRAM static end | 0x060bd6e0 | 0x060be050 |
| Gap to 0x060c0000 | 10,528 B | 8,112 B |
| Low WRAM gap | 25,294 B | 25,294 B |
| World background heap | 62,478 B | 62,478 B |
| Stair VDP1 used / free below Gouraud region | 412,544 / 44,664 B | same |
| Stair definitions used / free | 182 / 73 | same |
| Casino VDP1 used / free | 303,552 / 153,656 B | same |
| Casino definitions used / free | 157 / 98 | same |
| VDP2 character cache / map | 106,496 / 16,384 B | same |
| CRAM banks free | 0 | 0 |
| SCSP capacity | 524,288 B | same |

High WRAM grew 2,416 bytes including code, SGL linkage, 192 bytes of input history and counters. Link clearance excludes dynamic stack and heap peaks. The 51,016-byte scene borrows inactive world-map storage after the static NBG1 wall loads. The casino and exterior reclaim the workspace on installation. No extra heap reservation, VDP1 command arena, sound allocation, palette or disc asset. The casino world overlay remains 346,112 of 657,408 bytes.

## Physical test

Use Manual Saturn playtest build on the-one with profile `eugene-combat-phase-b` and the feature commit as source_ref. Enter Stairwell via Section Select. Pause and press C on the main pause screen, then resume. Repeat to disable. The meter starts off and updates approximately once per second.

* FPS counts submitted game frames per 60 fields. SIM counts replayed game steps per 60 fields. The display cannot count unique physical presentations. MISS counts elapsed fields beyond one per render. MAX is the longest interval in fields, about 16.7 ms each. A steady 30 FPS can show MISS 30 and MAX 2 with SIM 60.
* DYN 1 indicates SGL dynamic mode was enabled. STAIR and PEAK count current and maximum accepted stair commands only. CULL is 408 minus accepted, including any rejections. REJ counts failed stair submissions. Full scene command usage is unavailable through this meter.
* BUSY counts VBlank samples with CEF clear. Correlate spikes with visible flashing. A sample alone cannot establish an incomplete displayed buffer. DROP counts lost simulation samples in the interval.

Record the busiest multiple-flight view during solo and cooperative fights, rapid alternating A/B taps on both pads, reversals, pause/resume and the casino exit. Compare with the meter off. Target SIM 60, FPS at least 30, no dropped ticks, missed presses or flashing. Note DYN and whether BUSY or REJ rises at the exact failure. Retest on the same console and display as the baseline.

## Validation record

Three paired host sweeps with optimized C, mock submission, command checks and projected-area accumulation gave median wall times of 1.271 s before and 0.201 s after. The benchmark omits real sorting, DMA, actors, presentation and hardware rasterization. These are host measurements only.

The native SH-2 build, make check, disc directory and asset checks, hybrid Eugene and arcade enemy-bank suites passed. Coverage includes 308,880 footprint steps, 192 routes split evenly across solo, co-op and join scenarios, stair attacks and AI, casino transitions, 40 casino bank cycles and Trevor restoration. The input regression covers a ten-field delay across unsigned wrap, two separated one-field taps, simultaneous buttons, held direction, disconnect, stale slots, reset suppression and an eighteen-field overload with six drops.

![Yabause captures from the controller-driven run](emulator.png)

Yabause libretro HLE, 3,100 frames using controller input. Reading across each row, frames 1500, 1620, 1880, 2240, 2490 and 3050 show solo entry, meter selection, co-op action and a Section Select warp to the casino. The visible combat windows show FPS 60, SIM 60, DYN 1 and zero BUSY, REJ and DROP. The normal casino exit is covered by host tests. Six of eight same-frame captures sampled every ten frames from 1490 to 1560 matched the baseline exactly. Differences at 1490 and 1530 were confined to a 2×2 region on Buck. This run does not reproduce the reported physical slowdown.
