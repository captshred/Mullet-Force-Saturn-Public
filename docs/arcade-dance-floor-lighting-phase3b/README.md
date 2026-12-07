# Dance Floor Phase 3B

Starts from Phase 3A at `43a4f79af8d2f1749f3b50323b214d9ef1bab52f`.

The Dance Floor retains its X1440 threshold, Phase 3A projection coordinates,
two comparison modes and existing arena installation. The wall keeps the
first eight pixels of Image 3 entrance detail. Its body uses a single
16-pixel panel period with straight, uninterrupted top and bottom neon trim.
The approved panorama through X1439 is byte-identical. The floor retains the
128 × 48 orthographic material and existing projected board proportions,
with warm brown grain, restrained gloss and dark joints.

[Transition and phase views](transition.png) · [Stationary lighting loop](lighting.gif) ·
[Scrolling preview](scroll.gif) · [Wood texture](wood.png) ·
[Ceiling texture](ceiling.png) · [Seamless wall](wall.png)

The previews use the captured SGL command geometry and a software
approximation of VDP1 rasterization and RGB555 Gouraud interpolation.

## Lighting

The RGB555 distorted sprites select VDP1 color calculation mode 4 and point
CMDGRDA at one of 80 immutable four-corner tables per surface. VDP1 adds
the interpolated channel delta relative to 16 and clamps each result to
0–31. The ceiling uses stronger gradients than the wood. Magenta, cyan,
blue, purple and amber pulse across alternating world-anchored repeats.
Neighbors share exact left/right table endpoints and strips in a repeat
share the same pair. The 240-game-tick cycle advances while standing
still, freezes on pause and hit-stop, and restarts when the arcade
checkpoint installs. The tables upload once with the arcade textures and
the renderer submits them only when the room is visible.

Gouraud avoids extra draws, transparent overlays, CRAM changes and
per-frame VRAM writes. It affects the entire material under a gradient,
so floor illumination is broad and stylized. Small additive-looking
overlays could add localized moving spots at the cost of extra fill and
commands. An indexed lighting overlay could animate with palette writes
but would need explicit CRAM ownership and compositing tests. A future
small disco-ball sprite could select from a short rotation loop; broader
light sweeps could use additional Gouraud profiles if the VRAM budget
allows. No disco-ball or stage asset is installed here.

## Memory and audio

| Resource | Phase 3A | Phase 3B |
| --- | ---: | ---: |
| Arcade VDP1 texels / ceiling | 444,384 / 458,488 B | 444,384 / 458,488 B |
| Sprite definitions | 220 / 255 | 220 / 255 |
| Gouraud tables | 0 B | 1,280 B |
| Free VDP1 beyond remaining prop reserve and tables | 8,472 B | 7,192 B |
| Peak added commands, default / high | 24 / 42 | 24 / 42 |
| Rear-wall low WRAM payload | 37,180 B | 3,772 B |
| Peak adjacent-window NBG1 tiles | 1,320 / 1,664 | 1,320 / 1,664 |
| Linked high WRAM headroom | 4,972 B | 4,908 B |
| SCSP reserved / free | 521,464 / 2,824 B | 521,464 / 2,824 B |

Tables occupy VDP1 offsets `0x7F9F8–0x7FEF7`, below the SDK's
fixed Gouraud region and beyond the full arcade texture and prop budget.
The Saturn ELF ends at `0x060BECD4`, 64 bytes above Phase 3A.
The light clock uses one game-state byte. There is no new persistent
table copy in work RAM.

Roxie and Eugene use the same 0.85 multiplier applied to their approved
signed PCM8 samples before rounding. Active RMS drops from 31.7135 to
26.9525 for Roxie (−1.413 dB), and from 28.0383 to 23.8364 for Eugene
(−1.410 dB). Peaks are 82 and 108. Sequence volume 105, velocity 110 and
TL 0 are unchanged. Only the two sample ranges changed. The lethal
impact, Bruce hurt, voice overlap, timing, bank sizes and SCSP map remain
as before.

## Hardware checks

At X1440, walk, run and backtrack while watching the divider and both neon
bands. Stay still for a complete color cycle, pause mid-cycle, then restart
from the arcade checkpoint. Toggle 8/16/off with C in the arcade developer
menu. Use Right+C after clearing with both players to stress the room
during projectile and combat effects. Check for RGB555 banding, light
lines along strip and page edges, overbright/dark patches, VDP1 fill-rate
drops and whether the lethal impact and overlapping vocals remain clear.
The source and host checks cannot verify physical raster timing or sound mix.
