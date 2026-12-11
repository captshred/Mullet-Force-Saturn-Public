# Stairwell Phase 1C

[Route plan and host projection](geometry.png)

From the entry, go **Right → Down → Left → Up → Right → Up → Left**. The first and third flights share rear depth −64. The second uses front depth +64. The last two directions cross a flat upper gallery to the upper-left doorway at elevation 360. The diagram offsets the two rear flight traces for readability. The doorway is a marker.

| Dimension | Phase 1B | Phase 1C |
| --- | ---: | ---: |
| Horizontal run per flight | 154 | 308 |
| Rise per flight | 60 | 120 |
| Walkable depth | 24 | 60 |
| Treads per flight | 8 | 16 |
| Total rise | 180 | 360 |
| Horizontal/vertical camera travel | 0 / 144 | 274 / 415 |

The Buck and Chuck reference sprites are both 88 pixels tall and retain native scale. The 240-unit rise between the stacked rear treads leaves 206 units under the 34-unit fascia at matching X. Characters can walk across the full width of a flight and change depth on the landings. Both axes of the camera ease by at most three pixels per simulation tick. Projected separation limits are 212 horizontal pixels and 80 vertical pixels for two living players.

The host renderer uses the production VDP1 quad stream. Tread and fascia submissions are split along the flight and landings are split into 16-unit depth bands. The fixed rear lane sorts Flight 3 ahead of Flight 1 by elevation, and Flight 2 sorts by nearer depth. Host tests check feet on treads, Buck's lower-body occlusion and underpass, players across lanes, and a camera view with all three flights. At matching X the two rear walking surfaces are vertically separated, so the three tread surfaces need not cover the same pixel. Broad bands still approximate per-pixel depth at diagonal seams. Native raster timing, clipping at the viewport edges, and hardware frame cost remain unmeasured.

## Resource audit

| Resource | Phase 1B | Phase 1C |
| --- | --- | --- |
| Resident arcade VDP1 textures | 450,464 B / 226 definitions | 450,464 B / 226 definitions |
| VDP1 texture margin | 888 B below reserved ceiling | 888 B below reserved ceiling |
| Peak stairwell scenery commands | 102 | 165 across every integer camera position |
| VDP1 Gouraud | 160 tables / 1,280 B resident | Same, with no new room tables |
| VDP2 and CRAM | 106,496 B NBG1 cell cache within the existing 434,176 B VRAM reservation. Eight palette banks in the production audit. | Same reservation and banks |
| Linked high work RAM | `0x060bf5f4`, 2,572 B below SGL | `0x060be644`, 6,588 B below SGL |
| SCSP | High water 523,012 B of 512 KiB, 1,276 B contiguous tail | Same map and tail. Phase 1E payloads and Phase 1A stop/drain retained. |

Command counts cover the scenery submission. The two native-scale actors, their shadows, and HUD still use the existing draw paths. The candidate adds 10 bytes of stairwell fields before aggregate padding and requests no dynamic stairwell storage. The combined arcade profile compiles the Bruce, enemy-bank, corporate and Ricky animation, and wingsuit audio units for size, in addition to Phase 1B's size settings. The host suites check gameplay and asset behavior. They do not measure SH-2 cycle costs.

## Future combat and bank ownership

Use the existing enemy slots for Trevor and Ricky. Trevor's shared Corporate Punk bank is 33,024 B / 14 definitions. Ricky uses 106,112 B / 23 definitions in the selected Noah profile. The existing exterior prefix plus both actor sets totals 433,536 B / 189 definitions. Loading another instance of either actor costs zero additional texture bytes. The two core `mf_enemy` records total 128 B and already exist, as do per-slot AI, class, burn and Ricky jump fields. A proposed stair transform needs 6 B per instance, or 12 B plus any alignment and future targeting state. The existing base and flash palette ownership must be restored when switching from the arcade suffix.

Use world-space X, depth and elevation for hitboxes. Compare vertical attack intervals against target intervals before accepting a hit, and allow cross-surface strikes only at connected seams. Apply knockback through the surface clamps. For a future jump, keep the player's jump arc separate from the floor elevation and resolve landing against reachable surfaces below the feet. Pursuit can follow the eight-surface adjacency path and use width within a surface to flank. Two simultaneous enemies would reuse the same art, but add actor draw commands, collision checks and pursuit work.

At black, the existing bank swap can replace the **184,544 B / 85 definition arcade suffix**. It contains 143,136 B of Roxie and Eugene, 30,656 B of hybrid Dance Floor textures/effects and 10,752 B of arcade props. The hero and shared-effects prefix is 265,920 B / 141 definitions. Restore any victory lease, fence VDP1 drawing/DMA, and use the bank owner to invalidate and reload. The exterior bank path already restores Ricky's palette. Keep the NBG0 HUD and release the arcade NBG1 stream only through its owner after scan-out stops. The 294-cell Dance Floor wall uses 20,796 B of packed patterns and names. The 106,496 B cache is a shared reservation, so releasing the wall does not itself make every cache byte available.

For SCSP, the scene-specific score occupies the normal sequence region and Death Vox leases the car/Bruce tone region. The current stop acknowledgement and direct MIDI note-release path can gate future remapping of the arcade score, Death Vox, ball contact and finale resources. The shared stage/FX banks and victory tone data still serve other scenes. Checkpoint entry must reestablish every repurposed descriptor and payload before restarting music. Phase 1C leaves these owners and allocations resident for checkpoint reloads.

## Validation

Link-only native Eugene/Hybrid profile and staged build checks. Host tests cover the Phase 1A gate, fades, score/health preservation, checkpoint restart, Phase 1E transport and unchanged arcade assets. No Phase 1C disc or capture is needed for these checks.
