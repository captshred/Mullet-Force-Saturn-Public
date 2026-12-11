# Stairwell Phase 1D.2

[Lower stairs, starting floor and switchback junction](lower-and-switchback.png) · [Buck on the stairs and the upper casino platform](buck-and-casino.png)

Both comparisons use the same camera coordinates, actor locations and production artwork. They are host raster approximations from the before and after VDP1 command streams over the staged VDP2 wall.

## Structure and projection

The starting floor, three depth connectors and upper casino landing now extend 34 units below their existing walking surfaces to match the flight stringers. The exposed sides and ends use the production stringer texture. A dark lower plane adds separation where exposed. Decks and their vertical faces share the same upper vertices, and the slabs meet the flights at the approved route endpoints. The rail posts remain upright, 46 pixels high and attached to the existing edges. Open connections remain open for traversal.

Phase 1D.1 projected horizontal position as `44 + x + depth/4`. The revised projection uses `44 + x + depth/8`, reducing horizontal displacement across a 60-unit tread from about 15 pixels to about 8. Vertical projection remains `224 + depth/2 - elevation`, so the tread still projects to 30 pixels of visible depth. The old X shear tilted the depth edges, and the riser material also followed the short collision ramp. The revised flights draw upright riser panels beneath each high lip and retain the ramp cap for continuous foot contact.

The shared projection applies to the scenery, character roots, shadows and railings. The camera limits, tracking rules and depth sort keys are retained. Horizontal framing uses the revised projected positions. World geometry, traversal and collision elevations are identical.

## Resource and validation

| Resource | Phase 1D.1 | Phase 1D.2 |
| --- | ---: | ---: |
| Peak VDP1 scenery commands over all integer camera positions | 182 | 242 |
| VDP1 textures, including shared prefix | 277,952 B / 148 definitions | 277,952 B / 148 definitions |
| High-WRAM headroom below the SGL boundary | 4,332 B | 3,596 B |
| Gouraud tables | 160 resident Dance Floor tables / 1,280 B | Same |

The added faces use the resident materials and RGB555 shading. No additional VDP2 VRAM, CRAM, heap or SCSP allocation is needed. The native link ends at `0x060bf1f4`.

The link-only build, staged asset checks and focused host regressions cover tread support, landing lower planes and fascia, vertical riser lips, upright rails, foreground occlusion, co-op traversal, checkpoint reloads and Dance Metal Phase 1E. Through-view coverage is checked against submitted geometry. Physical Saturn rasterization and command cost remain unmeasured.
