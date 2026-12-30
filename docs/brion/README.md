# Brion • Phase 4B7A standing review

[Comparison](Compare.png) · [Moon arena mockups](Arena.png) · [Palette and transparency](Inspection.png)

Parent `e3b9c9e13898f6963e721268a8a8fe20671ba5f1` is the approved Midnight Rooftop. All images are host proofs. No runtime files change.

## Scale decision

The candidates are the rounded midpoints of the original heights (101, 110, 119) and the reduced heights (86, 94, 101). The single brionhq.png supplies every pixel of the standing character. The sheet only informs future mechanical continuity. No wings or effects were substituted. Both heroes measure 88 pixels from hair to soles, decoded from GB0–2 and GC0–2 using the game's three-piece offsets. The retracted pack lies within the body height.

| Body | Buck ratio | Visible width | Opaque pixels | Padded TGA | Foot origin | Aligned VDP1 bytes | Proofs |
|---|---:|---:|---:|---|---|---:|---|
| 94 | 107% | 57 | 3,112 | 64 × 94 | (32,94) | 6,016 | [Native](Native94.png) · [6×](Detail94.png) · [Roof](Roof94.png) |
| 102 | 116% | 62 | 3,679 | 64 × 102 | (32,102) | 6,528 | [Native](Native102.png) · [6×](Detail102.png) · [Roof](Roof102.png) |
| 110 | 125% | 67 | 4,290 | 72 × 110 | (36,110) | 7,936 | [Native](Native110.png) · [6×](Detail110.png) · [Roof](Roof110.png) |

Recommend 102 px. It has 25% more solid pixels than Buck (2,936) and 17% more than Chuck (3,141). Their splayed boots span 79 and 82 pixels. Preserving the approved stance leaves Brion narrower across the full silhouette. At 110 px his chest and equipment are easier to read.

Anchor at bottom center, one pixel below the lowest sole. Reflect about the same origin. The mockups use the approved Roof.png at camera 371 and feet y 210 with Brion at world x 595. SHADOW.TGA is composited separately. The isolated images have binary alpha.

## Conversion and verification

From repository root, run `node tools/pack-brion.cjs /path/to/brionhq.png` with Node 18+, ImageMagick 7 and DejaVu Sans. Omit the argument to regenerate proofs from committed TGAs without the private master. The converter verifies the source digest, removes the black field, fills enclosed ink gaps, scales each candidate directly from the source and selects a common RGB555 palette. The 8-bit uncompressed bottom-up TGA layout matches the casino enemies. Jo Engine increments indices before testing transparent key 1. Source index 0 clears, 1–254 draw, 255 is unused to prevent byte wrap. Widths are multiples of eight. No baked shadow, smoke or thrust.

## Proposed resident budget

The hybrid bank fixture (`python3 tools/test-arcade-enemy-bank.py --hybrid`) passed 48 casino swaps and checkpoint restoration. Only the last area's enemy bank remains resident. Earlier banks cannot be counted again.

| VDP1 texture accounting | Bytes | Definitions |
|---|---:|---:|
| Shared prefix retained | 265,920 | 141 |
| Hank and Vic | 165,952 | 39 |
| Casino can and juice | 4,608 | 2 |
| Existing casino total | 436,480 | 182 |
| Engine limit | 458,488 | 255 |
| Available after retiring casino suffix | 192,568 | 114 |
| Shared prefix plus one 102 px standing pose | 272,448 | 142 |
| Remaining after that pose | 186,040 | 113 |

During a future approved blackout, use the existing bank service with the shared prefix, three suffix-free synchronization barriers, VDP1 completion fence and prefix/palette checks. Restore burn colors and free from definition 141. The retire flag alone does not free textures. Preserve heroes, portraits, weapons, shadows, effects and HUD. Reuse the released Hank palette slot 3 after validating ownership. Leave Vic slot 5 available for burn colors. Restore the casino bank from disc on restart, and use the existing prefix restoration path for other checkpoints. No change to VDP2 or audio is needed.

**Work RAM is the constraint.** The approved map ends at 0x060BFE10, 496 bytes below 0x060C0000. The engine frees decoded TGA buffers after upload. Budget zero permanent high-RAM recovery from texture eviction. The fixed sprite picture and definition arrays remain allocated. The host profile measures 1,580 bytes for mf_game including 192 bytes for enemy slots and 42 bytes of photo and Hank/Vic state. These are possible future overlays subject to lifetime checks, not free heap. For BR102 allow at least 7,314 file bytes plus 6,528 decoded bytes transiently, before allocator and filesystem overhead. Measure actual loader heap and stack peaks on target before integration. The roof uses 173,312 bytes of the 482,432-byte casino staging range. The 309,120-byte difference is a possible low-RAM staging area only after checking overlap with live caches and checkpoint reloads.

At 102 px, 29 standing-size textures fit arithmetically before effects. A planning envelope of 24 such poses leaves 35,896 bytes. An illustrative pair of rigid 48 × 32 indexed wing pieces costs 3,072 bytes per angle, versus 9,792 extra bytes per frame widening a 64 × 102 pose to 160 × 102. Keep the folded pack baked where the silhouette overlaps the body. Reuse deployed assemblies only where perspective and occlusion match. Four 16 × 32 flame and four 32 × 32 smoke cells would take 6,144 bytes combined. These are estimates. No animation allocation is finalized.

Standing approval comes first. Each later group needs its own visual review before integration, including the nonlethal escape. No encounter, flight or transition logic is part of this pass.
