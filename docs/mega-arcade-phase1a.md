# Mega Arcade Interior Phase 1A

The feature starts at the owner-approved `the-one` commit
`d8327d81e0cd640b86288690c76e58bfe4b5eab5`. The manual Saturn playtest
workflow uses the `dev-toolkit-phase1a` profile when dispatched from
`feature/mega-arcade-interior-phase1a`.

## Entry and gameplay

After Bruce falls, the existing victory hold, automatic walk and 30-tick
fade-out run as before. At black, the existing VDP1 fence retires the enemy
suffix and restores Buck's palette. The loader uses that blackout to switch
the VDP2 panorama and SCSP sequence, prime the entrance view, and wait for the
music start to be accepted. Fade-in begins on the music start callback.
Normal movement and combat input resume when the fade completes.

The solo spawn is (92, 216). Co-op spawns are (80, 216) and (104, 216) in
walking order. Coordinates are world pixels measured at the fighters' feet.
Health, score, fuel and player activation cross the normal entrance with the
same player records. The approved game tracks no separate lives counter or
persistent weapon inventory. Bat and torch controls remain available.

The lane spans X 26–694 with a front edge at Y 229. The rear edge uses the
following foot clearances. Horizontal movement into a blocked area stops at
the edge, so players can move forward around the obstacle.

| World X | Rear Y |
| --- | ---: |
| 26–30 | 219 |
| 31–52 | 207 |
| 53–187 | 201 |
| 188–299 | 180 |
| 300–384 | 187 |
| 385–477 | 151 |
| 478–585 | 182 |
| 586–694 | 202 |

The existing solo and co-op camera controller runs at up to two pixels per
simulation tick. Horizontal limits are 0–400, the camera has no vertical
scroll, and the existing 240-pixel co-op tether applies. The arcade has no
exterior camera checkpoints, encounter updates, Bruce arena constraints,
street spawns or car updates.

The developer menu includes an interior checkpoint and restart. It uses the
same black-screen loader. Selecting an exterior checkpoint restores the
exterior panorama and score bank before the checkpoint enters play. Free
camera uses the current area's camera range. The Level 2 shortcut uses the
existing teardown path.

## Artwork and memory

The approved 2,172 × 724 master PNG stays outside the public runtime tree.
The conversion is 720 × 240 at its original 3:1 aspect ratio, with a 320 × 240
viewport. The tile map is padded to 96 × 30 cells for 128-pixel chunk layout.
The displayed panorama uses 90 × 30 cells. It has 2,700 unique 8 × 8 tiles and
255 RGB555 colors, with index zero reserved. The source fingerprint and all
runtime payload hashes are in `assets/mega-arcade/manifest.json`. Use
`python3 tools/pack-mega-arcade.py /path/to/master.png` to reproduce conversion.

| Resource | Phase 1A use |
| --- | --- |
| VDP2 VRAM | Shares the 106,496-byte A0 tile cache and 16,384-byte B0 map. The exterior skyline allocation stays reserved and its NBG2 plane is disabled in the arcade. |
| CRAM | Reuses the exterior's 255 usable entries in palette 1. The HUD keeps its existing palette and map. |
| VDP1 texture memory | Normal entry drops from 456,640 to 294,400 resident bytes by releasing the 162,240-byte Bruce suffix. That leaves 164,088 of 458,488 texture bytes and 103 of 255 definitions free. The arcade adds zero texture bytes. |
| Low work RAM | 173,056 bytes of tile data after in-place expansion, down from the exterior's 657,408. Both panoramas use the same arena at the top of low work RAM. |
| High work RAM | Reuses the exterior's 62,478-byte map/offset/reference heap allocation. The interior uses 12,524 bytes of it. Temporary CD staging is 65,540 bytes with a 510-byte saved exterior palette and a 516-byte aligned palette-read buffer. |
| SCSP | Reserved high-water stays 517,300 of 524,288 bytes, with 6,988 bytes unreserved. The 11,316-byte arcade SEQ replaces the beginning of the existing 59,516-byte stage SEQ reservation. Music instruments, PCM and SFX retain their existing regions. |
| Disc | Background payload is 158,532 bytes across 79 sectors. The sequence adds 11,316 bytes across six sectors. All five files are staged in `COMBAT`. |

The interior peaks at 1,320 distinct pinned cells across adjacent cache
windows, inside the 1,664-slot cache. Panning reads the expanded RAM tiles
through the existing VDP2 streaming path. Extending the map within the shared
arena and source-index limits uses the same chunk layout, with width and camera
limits set from the converted art. The isolated ISO layout check verified
234 root records, 82 in `COMBAT`, a pinned GFS limit of 256 per directory, and
the executable's unchanged boot sector at LBA 39.

## Drop Zone

At 480 PPQN the original arrangement returns to 4/4 at original measure 81,
tick 153,120, after the 3/4 Bruce bar. Original measure 114 starts at tick
`153120 + (114 - 81) * 1920 = 216480`. Removing the first 1,920-tick bar places
**adjusted measure 113** at tick **214,560**, or tick zero in the arcade
sequence. Native SEQ clock, gate durations and post-entry events share one
timeline. The entrance restores the existing bank, program, volume,
expression, pan and pitch-bend state. As with Bruce's entrance, four notes
whose attacks precede the entrance are omitted, avoiding newly retriggered
attacks from earlier measures.

The proposed loop runs from adjusted tick 214,560 through the existing score
end at tick 277,920, corresponding to original ticks 216,480–279,840.
The native loop is 63,360 ticks, about 48.29 seconds at the existing tempo
of 365,854 µs per quarter. The playtest sequence repeats this excerpt with its
controller and program setup; its endpoint follows the approved score end.
The existing street and Bruce entry sequences remain byte-identical. The
interior start is accepted once per successful entry; pausing, camera motion
and joining players follow the existing audio update path.

Physical Saturn checks remain for blackout duration, GFS read and decode time
across disc drives and ODEs, palette and HUD integration, stress frame pacing,
and the sound of the entrance and loop seam. The largest transient load is the
background expansion plus initial VDP2 upload, both during blackout.

## High-work-RAM build correction

The pinned `dev-toolkit-phase1a` native links give the following section
sizes in bytes. The hardware build failed because the approved baseline
had only 1,212 bytes below the strict `0x060c0000` endpoint.

| Link section | Approved `the-one` | Phase 1A before fix | Phase 1A after fix |
| --- | ---: | ---: | ---: |
| `.text` and `.text.startup` | 185,088 | 191,168 | 191,168 |
| `.data` | 28,480 | 28,496 | 28,496 |
| `.rodata` and `.rodata.str1.4` | 26,912 | 28,336 | 28,336 |
| `.bss` | 456,836 | 457,396 | 436,852 |
| `__bend` | `0x060bfb44` | `0x060c1ae4` | `0x060bcaa4` |

The original 8,096-byte increase came from 6,080 bytes of linked code,
1,424 bytes of read-only data, 16 bytes of initialized data, 560 bytes of
BSS, and 16 bytes of alignment before BSS. The main new read-only
allocations are the 1,172-byte arcade Huffman tree and two 56-byte
panorama descriptors. New named writable allocations are the 510-byte
saved exterior palette, four 4-byte transition or music state fields,
and the 4-byte active panorama pointer. The per-game arcade byte fits
in existing structure padding. The Jo heap stays at 393,216 bytes.

The correction places the existing 20,530-byte CPU-only source-to-slot table
in low work RAM and keeps its initialization in the existing cache reset.
The linker recovers 20,544 bytes, including alignment padding,
leaving **13,660 bytes below** the unchanged validation boundary.

Low-work-RAM ranges below are half-open. The compile-time bounds keep
the Noah cache and the largest background expansion clear of the table.
The existing 65,540-byte CD staging buffer remains in the high-work-RAM
heap for DMA, and the source-to-slot table is only read and written by
the CPU.

| Allocation | Range |
| --- | --- |
| Noah run cache | `0x00240000–0x00254500` |
| Source-to-slot table | `0x0025a7ce–0x0025f800` |
| Exterior tile expansion | `0x0025f800–0x00300000` |
| Arcade tile expansion | `0x002d5c00–0x00300000` |

The two tile expansions alternate in the shared arena. The fixed high
work RAM heap ends at `0x060bb414`, below the boundary, and the SDK vertex
arena still starts at `0x060e5784`.
