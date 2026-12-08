# MEGA ARCADE DJ Stage · Phase 4A

Baseline `e21c7428cf60a8885b52c26a3e99dfda7f000711`

Branch `feature/mega-arcade-dj-stage-phase4a`

## Visual references

| Reference | Dimensions | Coverage |
| --- | ---: | --- |
| [Dance floor panorama](dance-floor-panorama.png) | 720 × 240 | Neutral-light scrolling composite, world X1440–2159. X2160 is the exclusive room boundary. |
| [Far-right viewport](far-right-neutral.png) | 320 × 240 | Camera X1840, neutral Gouraud deltas. |
| [Artwork reference](far-right-neutral-4x.png) | 1280 × 960 | Exact 4× nearest-neighbor enlargement of the neutral viewport. |
| [Colored viewport](far-right-colored.png) | 320 × 240 | Same camera, baseline light tick 136, ceiling phases 45 and 5 on alternating repeats. |
| [Approach](approach-scroll.gif) | 320 × 240 | 95 frames, camera X1088–1840 in 8-pixel steps, baseline lighting advanced four game ticks per step. |
| [Geometry](geometry-reference.png) | 1008 × 905 | Actual default-strip command edges, rear junctions, horizon, world X and feet limits. |
| [Stage composition](stage-composition.png) | 1008 × 985 | Projected deck and labeled placement placeholders over the neutral viewport. |

The commands come from the baseline C renderer through its existing host fixture. NBG1 uses the shipped arcade maps, tile banks and ARPAL palette. VDP1 uses the shipped ARHYBRID RGB555 texture rows, clip coordinates, quad vertices and Gouraud tables. The software reference uses the repository’s existing scanline rasterizer, which approximates Saturn sampling and Gouraud rounding. All views omit actors, props, HUD and effects. Neutral views zero the Gouraud deltas while preserving the color authored into the textures and tiles. In the colored views the ceiling changes and the baseline floor stays neutral over the entire cycle.

The panorama samples one column per world X using the nearest recorded centered camera, clamping to X1840 for the right-hand portion. This retains 1× output and provides the full wall span across a projection that follows the camera. The final wall column uses the decoded world X2159 tile column because NBG1’s +1 raster registration places it just beyond the right edge. Its floor and ceiling use the last visible raster column. Use the native viewport for perspective and alignment. GIF frame palettes are quantized on export.

Run `python3 docs/arcade-dj-stage-phase4a/render-references.py` with NumPy, Pillow, a C compiler and DejaVu Sans to regenerate. [Renderer](../../src/arcade_hybrid.c) · [NBG1 runtime](../../src/parallax.c) · [Host trace fixture](../../tests/arcade_bank/lifecycle.c)

## Placement and playable space

The rear cross-section meets the ceiling at Y79 and floor at Y164, with horizon Y122 and far-right projection center at screen X160. The two drawn surfaces share a world origin of X1440 and a 304-world-pixel repeat. NBG1 samples the wall at `screen_x = world_x - camera + 1`. VDP1 projects `world_x - (camera + 159)` about X160 with the baseline integer scale at each depth row. The game’s feet band is Y172–229 inclusive, with the far playable X limit at 2134. [Projection](../../src/arcade_hybrid.c) · [Feet bounds](../../src/mega_arcade.h) · [Camera and movement](../../src/game.c)

| Element | Placement illustrated |
| --- | --- |
| Raised platform and chrome | Project X1896–2112 from floor row 0 (Y164) to row 2 (Y172). The placeholder rises 9 pixels at this view. Keep the front face at the rear feet line, with clearance into Y171 if an opaque lip overlaps feet. |
| Oversized speaker stacks | Two 30 × 45 wall-plane silhouettes starting near X1912 and X2064. Each can keep a narrow projected cabinet return and sit on the deck. |
| Booth and equipment | An 88-pixel-wide booth starting near wall X1960, facing the floor. The top band holds two turntables around a mixer. |
| DANCE PARTY sign | Rear-plane X1952–2055, approximately Y93–114. Leave space for the ball to read separately against the ceiling. |
| Mirrored disco ball | Near X1999, suspended above the booth, with center at Y77 in the far-right viewport. |
| Decorative lighting | Paired fixtures near the upper wall junction and a chrome highlight on the platform lip. Cones mark candidate accent regions. |
| Future stairwell | Rear-wall aperture X2120–2151, near the right camera edge. Keep its visual footprint behind Y172 and the approach unobstructed through X2134. |

## Baseline resource audit

Byte ranges use exclusive ends. Figures describe the selected baseline with the source-complete Eugene/Hybrid profile. Static allocation, fixture measurements and runtime-dependent peaks are called out separately.

### VDP1

| Resource | Exact baseline allocation or measured load | Available capacity |
| --- | --- | --- |
| Texture arena | 458,488 B at offsets `0x10000–0x7FEF8`. Arcade texels use **444,384 B**, ending at `0x7C7E0`. This includes two 128 × 48 RGB555 textures (24,576 B). | 14,104 B above resident texels. After 1,280 B of tables, 5,632 B of remaining prop reserve and 224 B of remaining Eugene reserve, **6,968 B** are unreserved. |
| Props and Eugene | Props use 10,752 of their 16,384 B (9,216 cans, 1,536 pickup). Eugene uses 71,456 of his 71,680 B. | These residual reservations remain assigned to their original owners. Preserve them in stage budgeting. |
| Sprite definitions | **220 / 255**, including four prop definitions and two hybrid definitions. Jo’s limit counts definitions, irrespective of how often they draw. | **35 slots** below the baseline limit. There is no separate stage or prop-definition quota in the current source. |
| Command budget | First 65,536 B allow 2,048 physical 32-byte slots. The linked SGL `MaxPolygons` is **1,761** (`0x06E1`). Hybrid peak is **24** default or **42** high detail, including two clip commands. | Arithmetic SGL remainder after hybrid alone is **1,737 / 1,719**, before other submissions and system entries. The simultaneous whole-frame combat peak and raster time were not measured here, so that remainder is a ceiling. |
| Gouraud | **160 × 8 B** immutable hybrid tables at `0x7F9F8–0x7FEF8`. The Jo-excluded 264-byte tail holds the SDK’s 256-byte Gouraud area from `0x7FF00` and an 8-byte gap. | No spare slots in the purpose-built hybrid block. The unreserved byte budget can fund at most **871** additional aligned tables if used entirely for tables. Any new textures share that same space. |

The earlier lighting study quotes 7,192 B after the prop reserve and the current tables. Charging the 224 B Eugene reserve still enforced by `roxie.c` yields 6,968 B. The 1,761 SGL limit was read as a big-endian 16-bit value at the `MaxPolygons` symbol in the linked image. Saturn fill rate and VBlank timing should govern the practical command budget. [Bank assertions](../../src/roxie.c) · [Lighting allocation](../../src/arcade_hybrid.h) · [Host evidence](../../tests/arcade_bank/lifecycle.c)

### VDP2 and CRAM

| Resource | Exact baseline allocation or measured load | Available capacity |
| --- | --- | --- |
| A0, NBG1 patterns | **106,496 B / 131,072 B**, all 1,664 8×8 8bpp cache slots populated at install. The arcade source has 5,429 IDs (5,400 original + 28 wall + 1 backfill). The 43-column guard window pins up to 1,290. Adjacent windows pin up to **1,320** live IDs, with 18 at X1840. | **344 cache slots** over worst adjacent pinned usage. A conservative three-window union including lookahead reaches 1,350, leaving **314**. **24,576 B** beyond the existing cache are physically unused (384 more 8bpp slots with an explicit cache reconfiguration). The existing 10,265-entry source arena has **4,836** IDs beyond the arcade source. |
| B0, maps and skyline | **65,536 B / 131,072 B** occupied by the 16,384 B NBG1 name ring, 32,768 B skyline patterns and 16,384 B skyline map. Skyline stays reserved while disabled indoors. | **65,536 B** physically unused. Existing wall-map edits use the same ring and require zero new resident name-table bytes. |
| A1 and B1 | **262,144 B** treated as SDK-owned address space. A1 contains SDK rotation/back-color allocations. B1 has the SDK text layout, an 8,192 B HUD pattern reservation at `0x25E64000` (125 × 64 B populated) and the stock 8,192 B NBG0 page at `0x25E76000`. | **0 B assigned to stage** under current ownership. Address-space ownership here includes holes and inactive SDK allocations. |
| VDP2 total | **434,176 / 524,288 B** allocated or held by the ownership map above. | **90,112 B** physically unused in A0/B0. |
| CRAM | **2,048 × 16-bit entries (4,096 B)** in RGB555 mode. All eight palette banks are owned. Bank 0 is SDK font/HUD (33 HUD colors at entries 32–64), 1 is ARPAL, 2/3 are the shared player/enemy banks used by the arcade bank, 4/5/6 are enemy, burn and fire, 7 is gallery. | **0 free full banks, 0 entries assigned to stage**. ARPAL provides 255 opaque indexes and zero as the transparency index. Reuse existing colors. Extra colors need explicitly proved index ownership or a VDP1-local CLUT. |

Tile counts were calculated from the committed physical tile IDs and the guard-window bounds in `world_window`, clamping world columns as in `world_render_pattern`. A0 capacity concerns resident cells, while the wall tile bank lives in low WRAM and streams into the cache. [VDP2 layout](../../src/parallax.c) · [HUD layout](../../src/arcade_hud.h) · [Palette owners](../../src/main.c) · [Gallery palette](../../src/gallery.c)

### Work RAM

| Resource | Exact baseline allocation | Available capacity |
| --- | --- | --- |
| High WRAM (1 MiB) | Link-only build ends at **`0x060BF334`**. Linked user region from `0x06004000` uses **766,772 B**, including the **393,216 B Jo heap**. Firmware/stack uses the bottom 16,384 B of the address space and the SGL/runtime region beginning at `0x060C0000` holds the top 262,144 B. | **3,276 B** linked growth before SGL. This is independent of free blocks inside the already linked heap. |
| High WRAM heap | World heap reservation **62,478 B** with **25,090 B** of arcade maps, offsets and reference arrays occupied. The loader reuses a temporary **65,540 B** stage buffer. | **37,388 B** slack inside the shared world heap reservation, owned by the exterior layout. Global live free-block and lowest contiguous-block sizes depend on the runtime load path and were not measured. |
| Low WRAM (1 MiB) | Noah cache **83,200 B** at `0x00240000–0x00254500`. World source-slot table **20,530 B** at `0x0025A7CE–0x0025F800`. Shared world pack arena **657,408 B** at `0x0025F800–0x00300000`. Indoors it holds **345,600 B** expanded tiles at `0x002ABA00–0x00300000` plus **3,772 B** wall at `0x0025F800–0x002606BC`. | **287,438 B** outside named project reservations, in two spans of 262,144 and 25,294 B. Another **308,036 B** is available between the indoor payloads, inside the exterior’s arena. Use the latter only with the current mutually exclusive load and teardown. |

The address counts establish static ownership. Live allocator fragmentation, stack high-water and hardware render timing remain separate measurements. The SDK link boundary and heap reserve are from the pinned Jo/SGL configuration. [World bounds](../../src/parallax.h) · [Noah cache](../../src/noah_run.h) · [World heap and staging](../../src/parallax.c)

## Phase 4B rendering options

Estimates are incremental planning envelopes in the far-right view. 8bpp tile counts assume worst-case unique new cells within each stated rectangle, before deduplication. Existing wall names use 2 B per cell and remain in place. Counts assume one stage suffix installed with the arcade, use of ARPAL for stage colors, and no additional persistent heap.

| Approach | VDP2 art and WRAM source estimate | VDP1 texels / definitions / additional visible commands | Fit |
| --- | --- | --- | --- |
| VDP2-heavy | 256 × 80 wall composite, up to 320 cells and 20,480 B of extra low WRAM tile data. Includes booth, speaker faces, stairs, fixtures and sign. | 1,024 B / 4 / about 5. Three 16 × 16 ball frames and a 16 × 16 accent. Deck uses untextured top and lip. | Fits 344-slot adjacent-window margin under a global additive bound. Its 320 cells exceed the more conservative 314-slot additive bound with lookahead. Exact spatial replay should clear this because the highest-pressure entrance windows are distant from the stage. |
| VDP1-heavy | Existing wall unchanged. | About 17,024 B / 12 / 16–20. A 128 × 64 indexed scenic panel, 80 × 32 booth, reusable 40 × 48 and 16 × 48 speaker faces, 64 × 16 deck strip, 32 × 16 fixture, four 16 × 16 ball frames and two 32 × 16 accents. Allow up to another 640 B for custom lighting. | Exceeds unreserved VDP1 capacity by at least 10,056 B. Requires a bank redesign and adds large-area VDP1 overdraw. |
| Mixed | 224 × 64 painted central band plus independent 32 × 64 exit zone. Up to **256** new 8bpp cells, **16,384 B** extra low WRAM tile data and **512 B** of rewritten wall map words within the existing map. | **5,120 B / 8 / about 12**. A 32 × 48 reusable cabinet face, 64 × 24 booth face, 32 × 16 equipment surface, 16 × 32 side panel, three 16 × 16 ball frames and one 16 × 16 accent. Deck uses untextured RGB quads or aliases approved RGB material rows. Up to 640 B optional lighting data. | Fits the conservatively available texture and cache budgets. Leaves **1,208 B** of unreserved VDP1 space with all 80 optional tables, or **1,848 B** when reusing the existing tables. |

The mixed layout is the preferred starting point. Bake the sign, rear chrome, fixture housings and stairs into NBG1. Bake cabinet faces and booth silhouettes there if they sit flush on the wall and their feet end at the rear junction. A painted bevel can imply some thickness, but NBG1 scrolls at the rear wall’s rate. True side returns, a protruding deck and booth controls that need changing perspective should use a small number of VDP1 quads. Give paired speaker stacks one reusable texture with flip support after checking the authored symmetry. Use one shared equipment sheet or repeated small tile patterns where possible. Use a small rotating ball and isolated emissive accents for animation.

Use ARPAL through the existing palette path only after a test confirms the required sprite attributes and transparency. CRAM-indexed sprites do not inherit the room’s RGB555 Gouraud behavior merely by selecting its table. Start with emissive static art, RGB platform faces and independent accents. For a shaded cabinet or equipment element, validate direct-RGB or a VDP1-local RGB LUT and sprite-type/priority behavior on Saturn. A 4bpp RGB LUT uses 32 B per 16-color table, lives in the same VDP1 budget and needs its own color and transparency review. Existing ceiling tables can be shared by RGB accent geometry when page phase and tint are appropriate. A group needing independent lighting can use an additional 80-entry profile (640 B). Keep floor tables untouched.

Anchor each object in world space. Derive VDP1 X from camera and projection depth for every corner. Preserve portal clipping and its restore at depth 710 before adding ordinary stage commands. Draw the deck after the floor surfaces and sort raised pieces behind playable feet using their floor contact Y and the existing larger-to-smaller sort order. Actor sprites use the `650 - 2*y` convention. Use explicit depth ordering for overlapping booth and cabinet faces, with ties checked on a pan in both directions. Test that floating sprites and beams do not overdraw actors incorrectly and that NBG1’s fixed priority lets VDP1 occlude wall art at the junction. [Hybrid draw order](../../src/arcade_hybrid.c) · [Actor sort](../../src/roxie.c)

## Verification and owner review

The host arcade suite passed the bank swap/rollback, projection, scroll reversal, clip and 8/16-strip command checks. The combined Eugene/hybrid suite and staged `MF_LINK_ONLY=1 make check` passed. The baseline linked locally with `MF_LINK_ONLY=1 MF_EUGENE_COMBAT=1 MF_ROXIE_COMBAT=1 MF_ARCADE_ENEMY_BANK=1 MF_DEV_MODE=1 bash tools/build-source-complete.sh`. This phase did not package a disc or run on Saturn hardware.

For owner review, choose the stage footprint and which silhouettes should protrude from the wall. After Phase 4B approval, validate the replacement tile bank across the NBG1 guard windows and test both detail modes on Saturn. Include camera reversals, co-op and effects load for list and fill timing, ball/fixture sorting, palette/CLUT behavior and clearance along the rear feet line.
