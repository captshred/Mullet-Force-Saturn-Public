# Secret Casino · Phase 1A

[Native conversion](native.png) · [Right, center and left camera views](views.png)

The first image decodes the staged RGB555 palette and tiles. The second is a host composition at 320×240 per frame using the approved idle sprites, with both players and Trevor at entry. The other views illustrate solo exploration after combat. These omit the HUD and do not measure Saturn frame timing.

## Playtest

After clearing the stairwell, press Up at the open upper door. The fade holds at black during the bank exchange. Buck and Chuck start facing left at (680,194) and (644,216), camera X 400. Health, score, torch fuel and participation carry across. Attacks, knockback and stair movement reset. Sneaky continues through the door. Direct selection uses the same music startup as the stairwell. No sound data changed.

Pause → Section Select → SECRET CASINO also starts at the red door. Restart Section restores Trevor and the entry camera. Walk left to camera X 0, then reverse course. The curtain remains accessible with no exit trigger. Trevor uses the existing Corporate Punk combat path. There is one spawn, no quota and no increase to the three-enemy cap.

The ground plane runs from Y 186 below the stools to Y 229. The casino shares the arcade walking, diagonal input, dash, jump, attacks, recovery, pair tether and camera routines. Only the room bounds change. Stair stride and projection remain local to the stairs.

## Residency audit

The reference is the stairwell on the-one at 1ec79148479be3043c95eb502320136861d704e8. VDP1 figures use the conservative 457,208-byte texture budget below the reserved Gouraud tables. High WRAM compares the two executable links. All other rows compare active rooms.

| Resource | Stairwell | Secret Casino |
| --- | ---: | ---: |
| VDP1 textures used / free | 412,544 / 44,664 B | 298,944 / 158,264 B |
| Sprite definitions used / free | 182 / 73 | 155 / 100 |
| Area suffix | 146,624 B, 41 definitions | 33,024 B, 14 definitions |
| VDP2 A0 character allocation | 106,496 B, 1,664 slots | 106,496 B, 1,664 slots |
| VDP2 B0 map allocation | 16,384 B, 1×2 pages | 16,384 B, 2×1 pages |
| CRAM banks assigned / free | 8 / 0 | 8 / 0 |
| High WRAM static end / gap to 0x060c0000 | 0x060bcc70 / 13,200 B | 0x060bd350 / 11,440 B |
| Low WRAM gap above run cache | 25,294 B | 25,294 B |

The loader fences VDP1 before retiring the suffix. The shared 265,920 B and 141 definitions retain players, weapons, HUD and common effects. The stair bank releases Ricky (106,112 B), stair materials (12,032 B) and 28,480 B of other area textures including Rat-birds and vehicle assets. Trevor consumes 33,024 B, freeing **113,600 B and 27 definitions net**. The prior arcade bank (450,464 B total, 226 definitions) with Eugene, Roxie, projectiles and dance assets was already retired on stair entry. Bruce has separate residency. Neither counts as additional reclaimed space. Earlier banks reload on demand.

The stair wall uses 1,617 patterns and a 58×82 name grid. The casino keeps 2,700 source cells in row order, replacing the source name grid with arithmetic. The 43-column guard covers up to 1,290 cells (82,560 B), or 1,320 across adjacent windows before prefetch. Both rooms reuse panorama bank 1 with 255 color positions and index zero reserved. No additional bank is available among the 2,048 CRAM entries.

Low WRAM retains the 83,200 B run cache at 0x240000 and the world slot table at 0x25a7ce. The casino file occupies 173,312 B of the existing 657,408 B world arena. The remaining 484,096 B inside that overlay must remain available to other rooms. The CD reader releases its temporary 65,540 B buffer. Static linker clearance is separate from runtime heap availability.

## Decorative animation feasibility

Keep decorations on VDP2. For each changed 8×8 cell, store 64 B per additional frame and refresh the resident pattern during VBlank. Select the current phase on cache misses too. Five aligned 24×16 reel windows cost 1,920 B per additional frame, or 5,760 B for three alternates. A 32×32 dealer gesture costs 1,024 B per alternate. Stagger smaller patron and distant crowd patches and skip offscreen cells. Chandelier sparkles can swap individual cells. Traveling marquee lights can cycle dedicated palette entries after remapping shared colors to protect the carpet and faces. Measure VBlank bandwidth alongside scrolling before enabling these. Phase 1A uses no decorative VDP1 textures or extra animation buffers.

## Checks and limits

Host checks cover solo and co-op entry, carry-over, Trevor damage and defeat, traversal, restart and warps. A tick comparison covers arcade movement including a double tap, running jump and attacks. The bank harness performs 40 casino cycle swaps and checks prefix restoration. The cache harness checks every visible word at all 401 positions in both directions after two resets. The SH-2 link and staged file checks cover the executable, source digest and exact casino payload. Physical CD reads, fades, long-run heap behavior and display timing still need a console or emulator playtest.

For a playable disc, run **Manual Saturn playtest build** from **the-one** with profile **eugene-combat-phase-b** and source_ref set to the feature commit SHA.
