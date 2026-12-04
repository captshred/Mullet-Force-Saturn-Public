# Mega Arcade background expansion Phase 2A

This branch starts at `61070daa966fa80470ed91a09b3ec835a27c9c62`.
The original uploads are in the art folder along with the [stitched master](../art/mega-arcade-phase2a/stitched-master.png), [seam detail](../art/mega-arcade-phase2a/seam-detail.png), [Saturn color preview](../art/mega-arcade-phase2a/saturn-panorama.png), and [320 px scrolling preview](../art/mega-arcade-phase2a/320px-scroll.gif).

The original 720 × 240 runtime pixels and palette are retained exactly.
An 80 px recessed bay carries the ceiling, wall lighting and floor through
to the new artwork. The restroom doors remain on the rear wall. The
existing gameplay lane profile is preserved across the original room and
extended with rear limits for cabinets, tables and the corridor.

The 4560 × 720 master converts to 1520 × 240. The playable world spans
X 26–1494, with camera X 0–1200. Existing entry coordinates, encounters,
sprite banks, HUD, and audio configuration are inherited. The artwork and
visual reviews are outside the staged runtime disc.

| Background resource | Expansion |
| --- | ---: |
| Unique indexed 8 × 8 tiles | 5,594 |
| Active palette colors | 255 |
| Tilemap | 192 × 30 entries / 11,520 bytes |
| Maximum adjacent-window cache demand | 1,320 of 1,664 tiles |
| Decompression footprint in existing low work RAM | 358,400 bytes |
| Map, offsets, and reference metadata in existing heap | 25,520 bytes |
| Background disc payload | 313,272 bytes |

The VDP2 cache remains 106,496 bytes. The existing 11,316-byte music
sequence is separate from the background payload and is byte-identical.
The converter requires the two original images and the baseline
`assets/mega-arcade` files with the baseline `src/mega_arcade_data.h`
placed alongside them as `header.h`. It writes a candidate runtime pack
and independent visual previews.

The first native link exceeded the high-work-RAM limit. Compiling the
panorama renderer for size in the mixed arcade profile brought the linked end
to `0x060bff84`, 124 bytes below the existing `0x060c0000` guard. No cache,
heap, or memory guard was enlarged. Check upload timing and frame pacing on
Saturn during both seam crossings and the rightmost camera stop.

Native compile, link, staging, staging-mode `make check`, tile and palette
verification, arcade traversal, both combat fixtures, and the 48-swap
mixed bank lifecycle fixture passed. Native tests cover camera progression
and collision constraints. Review the visual transitions and furniture
alignment on Saturn, where the actual scanout and cache timing can be checked.
