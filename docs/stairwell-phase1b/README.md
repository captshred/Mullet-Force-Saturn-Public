# Stairwell Phase 1B

[Geometry and route diagram](geometry.png) shows the production quad geometry and projected sprite roots using a host raster approximation. The route starts on the right. Take **Left → Down → Right → Down → Left** to reach the upper-left doorway. Reverse the inputs to descend. The doorway is a marker for a later phase.

## Geometry and movement

Three flights rise 60 units each. Two landings bridge the 36-unit gaps between the rear, middle and foreground lanes. Each flight has eight flat treads with short sloped risers. The same route samples drive the mesh and the characters' feet, including the elevation changes on the risers. Movement stays on each flight's centerline and follows the landing depth axis at turns. Buck and Chuck use their existing full-size walk and idle sprites.

A fixed oblique projection shears X by depth and raises the feet by world elevation. The VDP1 sort key follows depth independently of screen Y. Decks and fascia draw behind actors on their own flight and over actors on deeper flights. The camera moves at most two pixels per simulation tick. When both players are active and living, a separation limit of 80 projected pixels prevents either player from increasing a gap that would take the pair outside the camera framing.

The prototype uses depth bands and opaque quads. The bands can cut across large portions of a sprite when flights overlap. Intersecting meshes and fine railing slats would require more granular sorting or masks. Turning follows the landings with no strafing across the width of a flight. The room supports walking in both directions and has no combat or door interaction.

## Validation and resources

The host fixtures walked all seven route edges in both directions, checked camera bounds and co-op separation, and verified that the same projected roots land on the submitted tread polygons. The VDP1 fixture counted 102 scenery commands and verified partial foreground occlusion. The suite also exercises the Phase 1A solo and Chuck-led entrance, locked fades, persistent state, and Stairwell and Dance Floor checkpoint/restart paths.

| Resource | Phase 1B |
| --- | --- |
| VDP1 | 102 untextured scenery commands, plus resident actors and HUD. The pinned SDK defines a 1,800-command buffer. No new textures, sprite definitions, Gouraud tables, or palettes. The existing arcade footprint remains 450,464 texture bytes and 226 definitions, with the same 888-byte reserved-ceiling margin. |
| VDP2 and CRAM | No new tile, map or palette storage. The resident arcade NBG1 cache is 106,496 bytes and is covered by the opaque VDP1 wall in the stairwell. |
| SCSP | The Phase 1A drain and silent room are retained. Phase 1E sequence and sound RAM assets are unchanged, including the 1,276-byte contiguous SCSP tail. |
| Work RAM | The linked image ends at `0x060bf5f4`, 2,572 bytes below the `0x060c0000` SGL boundary. The stairwell adds two 16-bit route stations and requires no new heap allocation. The combined profile compiles the player animation and Level 2 rendering units for size. |

The existing VDP1 bank and VDP2 stream owners could release scene storage at black after draw and DMA fences and restoration of any victory texture lease. That would recover scene memory, while the program below the fixed SGL boundary uses a separate linked budget. Phase 1B keeps the arcade owners resident so checkpoints can continue using the existing reload path. The command trace checks capacity and ordering. Raster timing, frame cost, and physical Saturn occlusion remain unmeasured.
