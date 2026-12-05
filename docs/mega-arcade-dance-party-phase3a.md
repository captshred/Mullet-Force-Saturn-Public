# Mega Arcade Dance Party Phase 3A

The feature starts from `7cd878a7e86cda0ce9ba48c9a5fe43c8f1a0ccef`.
The Phase 2A master and its 5,400 indexed tiles remain pixel-identical.
The new room reuses the existing RGB555 palette and Drop Zone sequence.

The 4,320 × 720 Phase 2A master joins the uploaded 2,172 × 724 artwork
at master X 4,320 (runtime X 1,440). The converter keeps the source box
`[396, 2172) × [0, 720)`, dropping the duplicated restroom overlap and
the bottom four rows of floor. It adjusts ceiling, trim and floor
registration within the first 144 source pixels past the join. The
disco ball, stage, right-side ceiling diagonal and stairwell retain the
source geometry.

The mixed arcade keeps its original encounter bounds through the final
KO. The expanded floor then opens for solo and co-op exploration. The
camera runs from X 0 to 1,712 and player feet from X 26 to 1,936. The
existing front limit of Y 229 still applies. At X 1,664 and beyond, a
rear limit of Y 184 clears the stage and palm stands. The player limit
ends eight pixels before the visible stairwell opening.

| Resource | Phase 3A |
| --- | ---: |
| Master panorama | 6,096 × 720 |
| Saturn panorama | 2,032 × 240 |
| Unique opaque tiles | 7,620 |
| Active RGB555 colors | 255 |
| Peak adjacent-window VDP2 demand | 1,320 of 1,664 slots |
| Expanded tiles in existing low WRAM reservation | 487,936 bytes |
| Map, offsets and references in existing high WRAM heap | 34,424 bytes |
| Background CD payload | 419,308 bytes |
| Background CD payload rounded per file to sectors | 423,936 bytes |
| Existing music sequence | 11,316 bytes |
| High WRAM available below SGL boundary | 8,140 bytes |

The background uses the existing 106,496-byte VDP2 tile cache and
65,540-byte load-time CD staging allocation. Phase 3A adds no palette
bank, sprite definitions or permanent RAM allocations. The link ends at
`0x060be034`, below the SGL boundary at `0x060c0000`.

Use the approved PNG with Pillow and NumPy to regenerate the staged
runtime assets and the five review exports.

```sh
python3 tools/extend-mega-arcade.py '/path/to/Image 3 (arcade cont.).png' /path/to/review
```

The seam comparison shows the adjusted join above the raw alignment.
The 320 px scrolling review advances in 8 px steps to the final camera
position. These exports depict the reconstructed VDP2 background at
native scale and do not contain gameplay sprites.

Use the existing source-complete mixed profile in link-only mode for
structural validation.

```sh
MF_LINK_ONLY=1 MF_EUGENE_COMBAT=1 MF_ROXIE_COMBAT=1 MF_ARCADE_ENEMY_BANK=1 \
  MF_DEV_MODE=1 bash tools/build-source-complete.sh
MF_LINK_ONLY=1 make check
make test-mega-arcade test-arcade-hud
python3 tools/test-arcade-enemy-bank.py --eugene
python3 tools/test-eugene-combat.py
python3 tools/test-roxie-combat.py
```

Check actual CD load, scrolling and tile upload pacing, seam scanout,
stage clearance and co-op framing in Yabause and on Saturn.
