# MEGA ARCADE DJ stage relocation, Phase 4E

Review branch from `5a48e91a5acca6672610247c94e2a7ae8d648155`. Production code and assets retain the Phase 4D.3 placement. The candidate render and native relinks use disposable copies of the hybrid source, with the candidate NBG1 wall packed and exercised in the host cache fixture.

## Placement

**Recommend B.** A 192-pixel shift puts the deck center at X1804.5, just right of the room midpoint at X1800. From the centered booth view, the camera has another 192 pixels to travel before it reaches its cap. The stairwell has a clear approach at the right. A gives the stage more rightward bias and leaves more of it visible at the camera cap. C gives the largest separation and puts the deck center at X1756.5, left of the room midpoint.

| Candidate | Deck bounds | Camera at booth | Panorama | Native view | Far right | 4× detail | Approach and departure | Lighting cycle |
| --- | --- | ---: | --- | --- | --- | --- | --- | --- |
| A · 160 px left | X1730–1943 | 1680 | [PNG](A-panorama.png) | [PNG](A-native.png) | [PNG](A-far-right.png) | [PNG](A-detail-4x.png) | [GIF](A-scroll.gif) | [GIF](A-lighting.gif) |
| B · 192 px left | X1698–1911 | 1648 | [PNG](B-panorama.png) | [PNG](B-native.png) | [PNG](B-far-right.png) | [PNG](B-detail-4x.png) | [GIF](B-scroll.gif) | [GIF](B-lighting.gif) |
| C · 240 px left | X1650–1863 | 1600 | [PNG](C-panorama.png) | [PNG](C-native.png) | [PNG](C-far-right.png) | [PNG](C-detail-4x.png) | [GIF](C-scroll.gif) | [GIF](C-lighting.gif) |

[Side-by-side comparison](comparison.png) · [Overhead world-coordinate diagram](world-coordinate-diagram.png) · [Raw measurements](resources.json)

The panoramas stitch native columns at fixed light tick 74 across X1440 through X2159, with X2160 as the right boundary. The native views and GIFs show the actual viewport perspective. The 4× details use nearest-neighbor scaling.

## Coordinates and assets

- The room has 720 world pixels of rear wall from X1440 to the X2160 boundary. A 320-pixel viewport caps the camera's left edge at X1840. The arcade approach can enter the room before camera X1440. The checkpoint entry camera at X1240 and the rest of the camera logic are unchanged.
- NBG1 maps the 90 × 11 rear-wall cells at X1440, screen Y80–167. Compare the installed indexed wall with `DANCEWAL.BIN` to separate the scenic stage pixels from the original wall. Restore the old stage pixels from that wall, then translate the indexed sign, stacks, rigs and booth as a group. Repack by deduplicating 8 × 8 tile bytes with the same ARPAL. The stairwell crop at native X265–316 and Y101–163 maps to world X2105–2156 at camera X1840. The verifier also locks the full wall from X2104 to the right boundary, including the stairwell, pixel for pixel.
- The VDP1 deck and lip use X1890/2103 endpoints and depth rows 0 and 2. The equipment uses X1967/2043 at its top and X1955/2058 at its base. The ball and suspension use X1985/2024 and rear depth row 0. All endpoints translate before the existing depth-row projection. Screen Y and UV bounds stay the same. The deck and lip end immediately above Y172, leaving the Y172–229 feet band available. The existing floor reflection remains a visual effect over that band.
- Facets and starbursts follow the ball center from the translated ball endpoints. The wall, ceiling and floor reflection anchors at X1845, X1925 and X2005 translate by the same amount. The equalizer begins at X1993 with 11-pixel band spacing and its camera cull moves from X1680 by the same amount. The lip retains its existing Gouraud ramp. Phase 4D.1 room lighting keeps its original 240-tick cycle, world page anchors and projection.

## Resource comparison

| Placement | NBG1 tiles / wall payload | Adjacent pin peak / far right | Lookahead peak / free slots | Tile uploads per scroll update | VDP1 commands default / high / off | Linked high-WRAM headroom |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline | 294 / 20,796 B | 1,320 / 284 | 1,350 / 314 | 8 | 40 / 58 / 13 | 1,276 B |
| A | 294 / 20,796 B | 1,320 / 197 | 1,350 / 314 | 8 | 40 / 58 / 13 | 1,276 B |
| B | 294 / 20,796 B | 1,320 / 165 | 1,350 / 314 | 8 | 39 / 57 / 13 | 1,276 B |
| C | 294 / 20,796 B | 1,320 / 117 | 1,350 / 314 | 8 | 40 / 58 / 13 | 1,276 B |

All placements preserve the existing 1,664-cell NBG1 cache (106,496 bytes), 449,280 VDP1 texture bytes used, 2,072 unreserved VDP1 texture bytes, 225 of 255 sprite definitions, 160 Gouraud tables, eight owned CRAM banks and 291,012 bytes of indoor low-WRAM slack. The 20,796-byte wall payload is a 1,980-byte name map and 18,816 bytes of patterns. Sequential updates peak at 512 bytes in the stream fixture. Command totals are environment-only and exclude actors and gameplay effects.

## Validation and reproduction

The Eugene combat Phase B profile passed a native link-only build and link-only `make check`. The MEGA ARCADE and HUD host suites, Hybrid bank and Eugene combat regressions, intersection/cache fixtures, and approved DJ stage asset validator passed. These cover solo and co-op, pause and checkpoint behavior, cache restoration and the approved boot-time payloads. The candidate fixture checks forward and reverse scrolling, viewport jumps, visible and prior-scanout cache guards, and command counts in default, high and off modes. It compares room commands against the starting commit and stage commands against the equivalent original projection, including every fourth tick of the full effect cycle. The preview branch does not exercise candidates in an emulator or on Saturn hardware.

To regenerate, run the following with the pinned Jo Engine SDK, the link-only build prerequisites, Pillow and NumPy installed.

```sh
MF_LINK_ONLY=1 MF_EUGENE_COMBAT=1 MF_ROXIE_COMBAT=1 MF_ARCADE_ENEMY_BANK=1 MF_DEV_MODE=1 \
  bash tools/build-source-complete.sh > /tmp/mf-phase4e-link.log 2>&1
python3 docs/arcade-dj-stage-relocation-phase4e/render.py --native-log /tmp/mf-phase4e-link.log
```

The renderer relinks each scratch hybrid object against the baseline profile's native objects and reads the `__bend` symbol. No candidate wall binary, ELF or disc image is published. The only change outside the review folder is the historical validator's review-path allowlist.
