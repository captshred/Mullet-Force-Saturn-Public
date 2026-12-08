# MEGA ARCADE · Stairwell enlargement

Phase 4C.1 starts at `ed8945821cfa7202d5c506116f892204379aaea2`.

- Native comparison with Buck at the same position in each frame · [Before](before-buck.png) · [After](after-buck.png) · [Before 4×](before-buck-4x.png) · [After 4×](after-buck-4x.png)
- Native clean comparison · [Before](before-clean.png) · [After](after-clean.png) · [Before 4×](before-clean-4x.png) · [After 4×](after-clean-4x.png)
- [Comparison sheet](comparison.png) · [Scrolling approach GIF](approach.gif) · [Owner Yabause capture and doorway mockup](yabause-comparison.png)

The owner's Yabause reference shows Buck at approximately 88 native pixels tall alongside the 46-pixel-high doorway. The new outer frame spans **48 × 81 native pixels**, approximately **1.76×** the original height and **1.41×** the original width. At camera X1840 it occupies X265–312 and Y83–163. The top sits four pixels below the Y79 ceiling edge, and the base meets the floor at Y164. The entrance remains in the rear wall, with a visible gap to the right speaker and lighting rig.

Only the approved entrance pixels were sampled. The chamfered purple frame, amber header and stair treads were resampled separately from the rest of the wall into the new silhouette. Repeated jamb cells and a shared dark recess tile keep the payload within 256 added patterns. The Yabause sheet pairs the owner's actual capture with a mockup that applies the rendered doorway delta to that capture. The native Buck previews use the committed 88-pixel idle art over the host-rendered production scene.

## Resource delta

| Resource | Phase 4C | Phase 4C.1 |
| --- | ---: | ---: |
| New unique NBG1 tiles over the original dance wall | 239 | **256** (+17) |
| Total wall patterns | 267 | **284** |
| Wall payload bytes in low WRAM | 19,068 | **20,156** (+1,088) |
| Indoor low-WRAM arena slack | 292,740 B | **291,652 B** |
| Far-right pinned patterns | 257 | **274** |
| Worst adjacent-window / lookahead union | 1,320 / 1,350 | **1,320 / 1,350** |
| Existing cache slots remaining at lookahead peak | 314 | **314** |
| Unreserved VDP1 texture bytes / used definitions | 2,200 / 224 | **2,200 / 224** |
| Linked high-WRAM headroom | 2,892 B | **2,892 B** |

The larger pattern bank uses 34 more bytes in each of the existing source-slot and reference arrays. The name ring, cache size, ARPAL ownership, VDP1 textures, commands and Gouraud tables are unchanged. [Exact payload and cache measurements](resources.json)

## Validation

The indexed-pixel validator compares the installed wall to Phase 4C and rejects any delta outside the doorway footprint. The preview script independently compares all 95 host-rendered approach frames with the Phase 4C render and allows changes only inside that footprint as it scrolls. The before viewport also matches the published Phase 4C still exactly. The stage sprites and all other staged production data retain their Phase 4C bytes.

The native link-only build, link-only `make check`, staged Noah and Mega Arcade asset validators, VDP1 bank fixture, NBG1 streaming and Eugene/Hybrid host tests passed. The NBG1 fixture covers every camera pixel in both directions and rapid jumps. The review views use the host rasterizer, so the enlarged entrance still needs owner review in the emulator.

Regenerate with `python3 docs/arcade-dj-stage-phase4c1/enlarge-door.py`. Supply the unpacked owner screenshot with `--yabause` to regenerate its comparison. The approved Phase 4C files and the baseline refs remain preserved.
