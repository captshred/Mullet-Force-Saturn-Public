# Phase 4D.2 disc build repair

Starting revision `ffcccd0d03398ec6670e8399f334cfc0ca57111b`. A full native Eugene/Hybrid build produced the BIN/CUE and reproduced the sector-39 assertion in `make check`.

## ISO layout

Both comparison images were generated with the same Jo SDK boot image, native executable and ISO authoring options. The controlled comparison removed only `COMBAT/DJSHINE.BIN` from a copy of the staged tree.

| Measurement | Without DJSHINE | With DJSHINE |
| --- | ---: | ---: |
| Root extent | LBA 23, 12,288 bytes | LBA 23, 12,288 bytes |
| Root records | 234 | 234 |
| Root indexes for `0.BIN` / `COMBAT` | 2 / 85 | 2 / 85 |
| `COMBAT` extent | LBA 32, 4,096 bytes | LBA 32, 6,144 bytes |
| `COMBAT` records | 92 | 93 |
| `0.BIN` | **LBA 39** | **LBA 40** |

Adding the 46-byte `DJSHINE.BIN;1` record causes the final `YOUWIN.SEQ;1` record to spill into a third directory sector. ISO9660 directory records cannot straddle sectors. The additional directory sector moves the following directory and file extents by one sector. The executables extracted from both images were byte-identical. Both images reached the native Neon District loading screen in Yabause HLE at libretro revision `8926b0c6c347f8c5c755911ddb0ac695420ffbf8`. Captures at frames 350 and 480 matched pixel for pixel.

The Saturn first-program path uses the ISO primary descriptor's root extent, skips the dot and dot-dot records, then reads the LBA and length in the first program record. The original Jo boot image still supplies the linked load address `0x06004000`. The GFS startup diagnostic resolves `0.BIN` and `ST0.TGA` by name. Sector 39 was an incidental location in the previous layout. [Yabause first-program loader](https://github.com/Yabause/yabause/blob/7e38821dbac265490f115e163c523a939acda759/yabause/src/yabause.c#L1169-L1225) · [Jo/GFS startup lookup](../../src/street.c#L118-L132)

## Validation

The validator now requires a contiguous first-sector root boot record for `0.BIN;1`, a regular single extent within the volume, and no overlap with ISO metadata, directories or other files. Full `make check` also requires byte-for-byte equality between the ISO boot program and the native link. The root geometry, known file indexes, directory fingerprint, GFS record limits and asset inventory checks still run.

The regression under `make test` accepts relocated first-program records and rejects malformed or overlapping records and mismatched executable bytes. No disc generator settings or runtime files changed. The production disc includes the exact existing `DJSHINE.BIN`, Candidate C stage assets and Phase 4D.1 lighting tables.

For a manual rebuild use **Manual Saturn playtest build**, branch `feature/mega-arcade-disco-ball-phase4d2`, profile `eugene-combat-phase-b` and the pushed repair SHA as `source_ref`.
