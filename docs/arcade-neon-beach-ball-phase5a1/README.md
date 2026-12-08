# Neon Beach Ball and Dance Floor Developer Warp

Phase 5A.1 starts at `c956fbc4d6a73189b2be53e956892a79efd0fe1a`. The ball assets in this folder are for review. The playable game gains the **DANCE FLOOR** developer destination.

## Preview the ball

[Native size comparison](comparison.png) · [4× nearest-neighbor comparison](comparison-4x.png) · [Rotation GIF](rotation.gif) · [Buck scale](buck-scale.png) · [Three instances](three-balls.png)

Transparent sheets with all eight individually converted poses are available at [16×16](poses-16.png), [24×24](poses-24.png), and [32×32](poses-32.png). The converter isolates each pose at the original resolution, removes the black backing, centers the silhouette in a square, and box-filters in premultiplied color before applying binary coverage and a shared RGB555 lookup table. The panel arrangements and highlights come from the owner's sheet. The developer build allocates zero texture bytes or sprite definitions for the ball.

**Recommend 24×24 and four poses**, sampled as 1, 3, 5 and 7 in sheet order. The 16×16 version loses some highlight and panel separation. The 32×32 version is clearer, but four poses need 2,080 bytes even with a shared table. Four 24×24 poses preserve more motion than one or two while leaving room for additional gameplay textures.

## VDP1 audit

The starting profile uses 449,280 VDP1 texture bytes and 225 of 255 sprite definitions. It leaves 2,072 unreserved texture bytes after existing reservations, 1,276 linked high-WRAM bytes, and 314 spare NBG1 slots beyond peak lookahead. The warp uses the same graphics allocations, and the ball stays outside the CD payload.

| Draw size | Bytes per 4bpp pose | One pose | Two poses | Four poses | Eight poses |
| --- | ---: | ---: | ---: | ---: | ---: |
| 16×16 | 128 | 160 | 288 | 544 | 1,056 |
| 24×24 | 288 | 320 | 608 | **1,184** | 2,336 |
| 32×32 | 512 | 544 | 1,056 | 2,080 | 4,128 |

Totals include one shared 32-byte, 16-entry VDP1 RGB555 lookup table. Index zero is transparent. Each pose starts on a 32-byte boundary and would consume one sprite definition if registered separately. The recommended set would leave **888 unreserved texture bytes and 26 free definitions**. Multiple balls can reuse the selected poses and lookup table.

VDP1 can rotate a single textured quad by changing its vertices. This rotates the silhouette and painted lighting together and cannot reveal another panel configuration. Horizontal or vertical flips likewise mirror the same artwork. Four poses provide actual panel changes and can use the existing simulation tick. A simple distorted-sprite command costs one draw command per visible ball, including one command each for three simultaneous instances. The lookup occupies VDP1 texture RAM and requires no CRAM changes. Reusing ARPAL in 8bpp gives a lower measured quantization error at 24×24, but four poses would need 2,304 B. RGB555 direct color needs 4,608 B for the same set. [Full cost and quantization measurements](resources.json)

The preview BIN starts with 16 big-endian RGB555 words, followed by row-major 4bpp poses with the left pixel in the high nibble. For a future VDP1 upload, use color lookup mode with transparency enabled and texture end codes disabled, and encode the texture and lookup addresses in the VDP1 command's eight-byte units. For 24×24, the size word is `0x0318`. There is no added loader or animation infrastructure in this phase.

## Proposed gameplay dimensions

Use an edge-coordinate pivot of (12,12) and a 24×24 draw rectangle. Start collision tuning with an 18×18 box centered on the pivot. Use four simulation ticks per pose during flight, with phase affecting the chosen texture only. Suggested drop centers are world X1760–1930 and screen Y56–72, against the existing stage's world footprint. Suggested cleanup bounds are world X1416–2184 and screen Y252, with lifetime tuning reserved for the gameplay phase. Spawn, collision, launch, scoring, and rewards remain future work.

## Developer Warp

Pause, choose **SECTION SELECT**, then **DANCE FLOOR**. Buck enters at X1480 and Chuck, if active, at X1504. Both face right at Y216. The existing dark transition acquires the arcade graphics and tone banks and starts the arcade score. The warp then selects the normal cleared-arcade state. **RESTART SECTION** returns to the same drop-in point. The Toolkit's existing skip command is labeled **LEVEL SKIP** and continues to Level 2. The original camera range and stairwell behavior are preserved.

[Yabause warp and checkpoint captures](yabause-warp.png). Native smoke testing covered solo entry from the street, co-op entry from the earlier arcade, forward and reverse walking, the animated DJ scene, the far-right stairwell, restart, and Level Skip. The host regressions also verify the warp destination state and the original right boundary.

Regenerate the preview assets with `python3 docs/arcade-neon-beach-ball-phase5a1/convert.py /path/to/balls.png` using Pillow and NumPy. The owner sheet's SHA-256 is `beaab8598f88cc758dea9c48fbec4e1f0cefcce65bb7abd8377833b078704bda`.
