# Mega Arcade Dance Floor Phase 3A

This experiment starts directly from THE ONE at `5145786a46dcfac2a0613f95c9660de8d0a8e36d`.
The approved 1440 × 240 panorama and its pixels at X0–1439 are retained.
The Dance Floor covers X1440–2159. The original final encounter releases
the gate. The existing HUD text plane displays **DANCE FLOOR >** until
either living player first crosses the entrance. Checkpoint reload clears
the visit state. Backtracking preserves the cleared gate and dismissed prompt.

The floor carries over Phase 2B's glossy orthographic material and 304-world-pixel
repeat. The ceiling retains the orthographic grid with pink, cyan, purple and
amber lights. The shared camera center drives both planes with one horizon
at Y122; the rear edges register at Y79 and Y164. One VDP1 user clip protects
the approved panorama, and the full window is restored before actor drawing.
The eight- and sixteen-strip settings can each submit several horizontal
repeats per strip.

The rear wall reuses indexed paneling and neon trim from the archived Image 3
candidate at `a8e332280542870b7ca1bb97851c80afe407c6d0`. The prototype repeats
and mirrors a clean panel from that asset and uses its narrow left divider.
The independent wall art band is 720 × 85 pixels (Y79–163); tiled runtime
storage covers Y80–167 and the floor covers its bottom overlap. A future
replacement should target the same rear-plane junctions and use the existing
ARPAL palette. The [planning image](plan.png) marks candidate disco ball, DJ
stage, and minigame positions. It contains planning annotations only.

At the existing interior installation, the two RGB555 textures go in the
arcade-only VDP1 suffix. The rear-wall asset is read through the existing high
WRAM CD staging buffer into low WRAM alongside the expanded arcade pack.
The normal NBG1 guard-column cache uploads wall tiles. There is no CD read,
texture allocation or mode switch at the threshold.

| Resource | THE ONE | Phase 3A |
| --- | ---: | ---: |
| Arcade VDP1 texture bytes | 423,904 / 458,488 | 444,384 / 458,488 |
| Sprite definitions | 220 / 255 | 220 / 255 |
| Free VDP1 bytes beyond remaining prop reserve | 28,952 | 8,472 |
| Peak added VDP1 commands, default / high | 10 / 18 | 24 / 42 |
| SCSP reserved bytes / free | 521,464 / 2,824 | 521,464 / 2,824 |
| Peak adjacent-window NBG1 tiles | 1,320 / 1,664 | 1,320 / 1,664 |

The new wall uses 37,180 bytes in the existing arcade low WRAM arena. It adds
550 distinct source tiles, plus one solid backing tile, and no CRAM colors.
Compared with Phase 2B's 25 / 42 commands, the exclusive room eliminates the
furniture masks and aperture splits. Projection costs nothing while the room
is out of view.

[Transition views](transition.png) · [Forward and reverse scroll](scroll.gif) ·
[Floor material](floor.png) · [Ceiling material](ceiling.png) · [Wall](wall.png)

These previews use the host fixture's actual VDP1 command geometry and an
approximate software rasterizer. Saturn raster edges, frame timing and
combined combat load require owner playtesting. In the arcade developer
pause or free camera, C cycles 8, 16 and off. After clearing the arcade with
two players, use Right+C in the developer pause menu for the existing combat
stress fixture. Test both directions across X1440, the first view of the wall,
jumping and staggered co-op entry, the checkpoint and HUD prompt, and full
combat in both strip modes. Look for one-pixel seams, cache shimmer on
reversals, VDP1 fill-rate pressure, and weapon/effect ordering.

A future disco ball could use a small VDP1 sprite above the rear-wall junction.
Keep static stage and speaker art in NBG1 where its silhouettes fit the rear
plane. A few precomputed emissive variants or small light accents would avoid
runtime RGB555 shading or a new palette. For a separate timed combo phase,
consider starting around X1680 and using X2134 as the far playable limit.
Keep the entry trigger and scoring rules separate from the room renderer and
define explicitly whether solo or co-op timing starts on one or both entrants.

The Eugene playtest profile linked at `0x060bec94`, leaving 4,972 bytes
below `0x060c0000` (384 bytes of linked growth over the baseline).
Host tests covered both encounter quotas, gate release, solo and staggered
co-op crossing, checkpoint reset, command coverage for every camera pixel,
and arcade sprite-bank rollback. The staged payload and protected audio
checks passed. Two older checks reproduced baseline failures: the legacy
live-parallax fixture expects different scroll registers, and the intersection
suite finishes by checking an outdated `WFIRE.MAP` digest. The intersection
cache and gameplay subtests passed.
