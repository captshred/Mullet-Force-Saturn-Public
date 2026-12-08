# MEGA ARCADE DJ Stage · Phase 4B

Phase 4A source `2a5dbdfd8d3eb6cbeaf48dced6c271a676aa2bff`

THE ONE source `e21c7428cf60a8885b52c26a3e99dfda7f000711`

## Review

| Candidate | Neutral | Colored | Approach | Decoder views |
| --- | --- | --- | --- | --- |
| **A · Maximum quality** | [320 × 240](A/neutral.png) · [4×](A/neutral-4x.png) | [320 × 240](A/colored.png) · [4×](A/colored-4x.png) | [GIF](A/approach.gif) | [Layers](A/layers.png) · [Textures](A/textures.png) · [Bytes and offsets](A/resources.json) |
| **B · Mixed (recommended)** | [320 × 240](B/neutral.png) · [4×](B/neutral-4x.png) | [320 × 240](B/colored.png) · [4×](B/colored-4x.png) | [GIF](B/approach.gif) | [Layers](B/layers.png) · [Textures](B/textures.png) · [Bytes and offsets](B/resources.json) |
| **C · Compact** | [320 × 240](C/neutral.png) · [4×](C/neutral-4x.png) | [320 × 240](C/colored.png) · [4×](C/colored-4x.png) | [GIF](C/approach.gif) | [Layers](C/layers.png) · [Textures](C/textures.png) · [Bytes and offsets](C/resources.json) |

[Side-by-side comparison](comparison.png) · [Extracted component sheet](extracted-components.png) · [Individual extracts](extracted/) · [Converter](convert-stage.py)

The master remains in the owner’s upload, `djbooth.zip`. Its `djbooth.png` is 1448 × 1086 with SHA-256 `a8f7fefad204756a3d17c2af0534dd8e44e0f85f4ec36926a42d8795acf0ee66`. The candidates and reduced extraction files live in this review directory outside production staging.

The source is a flattened image. The converter traces hard silhouettes for the cabinets, trusses, fixture housings, booth, sign, ball and doorway, isolates the bright sign strokes, and extracts the equipment and stage surfaces from perspective quadrilaterals in the master. At native size the artwork is compressed to fit the actual rear wall. The extraction retains the bilateral speaker stacks and cones, the two decks and mixer, the equalizer, yellow neon accent, colored rigs, chrome trim, stage lip and stairwell. Clean cuts and thresholded edges lose some of the original soft glow and minute chrome details. Candidate C also repeats the same stack artwork on both sides.

## Projection and render order

The base compositor uses the Phase 4A host trace from the real renderer, the original indexed room, and the original ARHYBRID texels and light tables. Only the supplied stage components are extracted. The source image’s floor and ceiling are excluded. The converter reopens the written candidate tile, texel and palette payloads to produce the previews. The neutral pass zeroes the baseline Gouraud deltas, and the colored pass keeps the baseline tables and same far-right tick (136). Candidate stage art is static in both passes. The host scanline approximation cannot establish Saturn pixel-edge, blending or draw-time behavior.

NBG1 stationary art sits in the Y80–167 tile band, preserving the original pixels wherever the component masks leave them exposed. The projected deck uses the baseline’s row 0 and row 2 scale ratio with the NBG1 rear-plane registration as its world-X anchor. This keeps the painted speaker and booth fronts seated as the camera scrolls. The deck spans rear-plane X1890–2103; after projection and elevation its front lip ends before the Y172 feet line. The recessed stairwell is shifted right to clear the deck visually. Booth equipment and the suspended ball draw above the floor and ceiling under the existing camera, with the room’s original wall junctions and bounds preserved. The pan uses the Phase 4A camera sweep in 8-pixel steps, covering the X1440 portal through camera X1840. Actor sorting remains a Phase 4C hardware check.

## Costs and remaining capacity

Phase 4A figures were checked against the source and native link. The baseline has 444,384 resident VDP1 texel bytes, 220/255 definitions and 160 immutable Gouraud tables. After the current tables and remaining prop and Eugene allocations, 6,968 VDP1 bytes are unreserved. The 1,664-slot NBG1 cache peaks at 1,350 in the three-window lookahead union. The link ends at `0x060BF334`, with 3,276 B to SGL. Every CRAM bank has a baseline owner. [Starting resource audit](../arcade-dj-stage-phase4a/README.md#baseline-resource-audit)

| Resource | A · Maximum quality | B · Mixed | C · Compact |
| --- | ---: | ---: | ---: |
| Added VDP1 payload, including alignment and local LUTs | 11,264 B | 4,768 B | 1,024 B |
| Of that VDP1 payload, local LUTs | 0 B | 0 B | 128 B |
| Unreserved VDP1 bytes remaining | **−4,296 B** | **2,200 B** | **5,944 B** |
| Additional VDP1 definitions / remaining definitions | 4 / 31 | 4 / 31 | 4 / 31 |
| Additional peak stage commands | 4 | 4 | 4 |
| Added Gouraud tables | 0 | 0 | 0 |
| Additional distinct NBG1 cells | 239 | 239 | 213 |
| Changed NBG1 map names / additional ring bytes | 239 / 0 B | 239 / 0 B | 233 / 0 B |
| Far-right pinned IDs / worst adjacent-window union | 257 / 1,320 | 257 / 1,320 | 231 / 1,320 |
| Three-window union peak / remaining existing cache slots | 1,350 / 314 | 1,350 / 314 | 1,350 / 314 |
| Additional low WRAM wall payload | 15,296 B | 15,296 B | 13,632 B |
| Remaining indoor slack in shared low WRAM pack arena | 292,740 B | 292,740 B | 294,404 B |
| Additional CRAM requirement / free banks after | 512 B / unavailable | 0 B / 0 | 0 B / 0 |
| Added linked high-WRAM allocation in this phase | 0 B | 0 B | 0 B |

These estimates charge the actual candidate assets. Sprite starts and allocation lengths align to 32 bytes, including RGB555 padding and Compact’s four 16-color RGB555 LUTs. Packed sprite widths satisfy VDP1’s 8-pixel granularity. A/B use RGB555 direct color with transparent zero for the ball mask. C uses 4bpp high-nibble-first pixels with index 0 transparent, VDP1-local LUT colors and end codes disabled. C reuses exactly indexed 8×8 cells where the repeated stack aligns to the tile grid. Wall maps store 990 big-endian tile IDs (90 × 11), followed by indexed 8bpp tiles, retaining the baseline 28 patterns as a prefix. A reserves a separate 512 B palette for its new tiles and preserves the background color values around the masked artwork inside each touched cell. A is a color and detail reference and would need both a palette ownership change and more VDP1 space to become deployable.

All options fit the existing NBG1 ring and leave the baseline high-water cache demand intact because the stage and the higher-pressure entry windows are distant. Physically unused A0/B0 VRAM remains 90,112 B under the baseline map. No new cache allocation is needed. If installed, B would use another 478 B of the reserved high-WRAM world reference array and 478 B of the low-WRAM source-slot array, both inside existing capacities. A has the same index count. C would use another 426 B in each. All three wall payloads fit the current 65,540 B temporary CD buffer. A future loader adds linked code and may require temporary sprite staging, so its size and worst-case heap block still need measurement. The arithmetic peak for hybrid plus these four stage draws is 28 default or 46 high detail before actors, effects and SGL system entries. Hardware fill and whole-frame commands remain unmeasured.

## Recommendation and animation

**Use B for Phase 4C review.** It retains independent left and right cabinet faces and full RGB555 color on the ball, deck, lip and equipment without claiming CRAM. Both B budgets pass (239/256 unique tiles and 4,768/5,120 sprite bytes). A’s wall improves the RGB555 mean absolute channel error on painted pixels from 1.00 to 0.52 levels, but its VRAM and palette requirements exceed available resources. C saves 3,744 VDP1 bytes and 26 wall tiles relative to B, with coarser ball and equipment shading and the repeated cabinet face. Keep C available if later effects need the extra memory.

The lip, equipment and ball have independent texture addresses. The reduced source extracts also isolate the equalizer, fixture groups and a cabinet accent reference. For animation, use a short isolated ball sequence or a highlight sprite, and animate the lip in place with a small emissive patch or RGB Gouraud where the hardware mode supports it. An EQ strip could use a bounded group of replaceable NBG1 cells against the same ARPAL, or a small sprite around the existing booth. Prefer isolated sprite highlights over changing global ARPAL registers for fixtures and speakers because the base wall shares that palette. If testing RGB Gouraud on the new pieces, reuse existing ceiling phases where suitable or charge an independent 80-entry table at 640 B. The baseline’s floor tables and effects remain intact.

## Verification

Regenerate with `python3 docs/arcade-dj-stage-phase4b/convert-stage.py /path/to/djbooth.png` using Pillow, NumPy, DejaVu Sans and the baseline host C toolchain. The converter checks the budgeted candidates, base wall pixels outside the masks, and absence of stage pixels in the feet band. JSON files record binary hashes, offsets and sizes for review.

The manual Eugene/Hybrid source-complete profile linked locally with `MF_LINK_ONLY=1`. The full link-only `make check` ran its asset and source fingerprint checks. Host arcade tests covered the active bank, swaps, projection, clipping and scroll reversal. The test runs also covered Eugene/Hybrid behavior and the linked WRAM boundary. All staged production assets matched the baseline byte for byte, and the linked executable matched after normalizing its embedded revision string. The scope correction exempts only the two named DJ-stage review directories from the relevant historical path comparisons. The asset digest, source allowlist for production paths and staged file checks still run.

The three candidates are ready for owner comparison. Phase 4C starts after approval and should validate cache switching, VDP1 clip/priority, color lookup, rear-lane clearance, and co-op draw and fill budgets on Saturn.
