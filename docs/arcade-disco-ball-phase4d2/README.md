# MEGA ARCADE · Disco ball, sparkles and reflections

Starting commit `b6c6e971f02f5826d8e0660e5c30b08fe8531afb`. The protected Phase 4C.2 reference is `4d36afffe8772e2dc78af9504d4412a29f26d2c7`.

## Review

| Candidate | Native detail | 4× nearest-neighbor detail | Stationary full room | Scrolling approach |
| --- | --- | --- | --- | --- |
| A · Rotation highlights | [GIF](A-native-detail.gif) | [GIF](A-closeup-4x.gif) | [GIF](A-stationary.gif) | [GIF](A-scroll.gif) |
| B · Highlights and starbursts | [GIF](B-native-detail.gif) | [GIF](B-closeup-4x.gif) | [GIF](B-stationary.gif) | [GIF](B-scroll.gif) |
| **C · Highlights, starbursts and reflections** | [GIF](C-native-detail.gif) | [GIF](C-closeup-4x.gif) | [GIF](C-stationary.gif) | [GIF](C-scroll.gif) |

[Compare A, B and C](comparison.png). All variants include the approved Phase 4D.1 room choreography. The stationary viewport is 320 × 240 and runs for the full four-second room cycle. The native detail crop is 76 × 59 and its enlargement is 304 × 236. The approach uses the original camera sweep at a slowed review pace. The Linux host renderer approximates VDP1 raster edges and quantizes GIF colors.

**Recommend C for hardware review.** The shipped renderer uses C. Its three small reflections add movement distinct from the broad Gouraud wash, while B provides the clearest fallback if measured Saturn headroom needs those draws. The A and B exports isolate real production command layers, so the comparisons share the same animation phase and room lighting.

## Rendering

The original ball, its suspension, texture bytes and transparent silhouette remain in place. Four staggered, facet-sized silver, cyan, magenta and blue highlights track across the globe as it appears to turn. Glints narrow near the limb and re-enter out of view. The suspension never participates in the facet motion. A whole-sprite rotation would move the fixture, and a texture rewrite would require synchronization with VDP1 reading the same texels. The small replacement polygons preserve the original asset and keep animation write-free.

Three staggered starbursts reuse a single **8 × 8 RGB555** sprite. Its transparent edge pixels give a clean four-point shape, with brilliant white centers and cyan, pink and lavender on the arms. Each burst grows quickly and shrinks over the rest of its envelope. Larger bursts can extend beyond the globe. Polygon arms could avoid the tiny texture upload but would need separate draws for the horizontal and vertical rays and bright core. Scaling the single texture gives each complete star one command and requires no alternate frames.

Three world-anchored diamond spots follow offset phases of the same turn. The wall spot stays left of the stage artwork, the ceiling spot stays above the suspension, and the floor spot sorts below actors. The spots use one untextured RGB555 polygon each, with bounded size, color and brightness. The room and stage submit first, then reflections at depth 705, facets at 704, and starbursts at 703, before actors. The room clock controls the turn and the sparkle schedule, including pause, hit-stop and checkpoint reset. Reflections follow the hybrid surface toggle; the ball remains animated in the surfaces-off comparison mode.

## Resource audit

| Resource | Phase 4D.1 | Phase 4D.2 C |
| --- | ---: | ---: |
| Arcade VDP1 texture bytes resident | 449,152 B | **449,280 B** |
| Unreserved VDP1 texture bytes after existing reservations | 2,200 B | **2,072 B** |
| Sprite definitions used | 224 / 255 | **225 / 255** |
| Gouraud tables and CRAM | 160 tables, 8 owned banks | **160 tables, 8 owned banks** |
| NBG1 lookahead headroom | 314 slots | **314 slots** |
| Indoor low-WRAM arena slack | 291,012 B | **291,012 B** |
| Linked high-WRAM end | `0x060BF4B4` | **`0x060BF8E4`** |
| Linked high-WRAM headroom below SGL | 2,892 B | **1,820 B** |

The linked addition is **1,072 B**. The sparkle uses an already aligned 128 B block at VDP1 offsets `0x7DA80–0x7DB00` exclusive, with no extra alignment padding. Jo reads `DJSHINE.BIN` at stage-bank install, briefly using a 129-byte file buffer including its NUL, uploads the 128 texel bytes once and frees the buffer after DMA completion. The larger room and stage buffers are already released. No per-frame DMA, dynamic texture writes, additional palette entries, permanent effect state or Gouraud tables are required. Bank rollback covers sparkle upload failure and invalidates all effect draws.

| Candidate | Effect texture bytes / definitions required | Peak extra draws | Measured total environment peak, default / high |
| --- | ---: | ---: | ---: |
| Phase 4D.1 baseline | 0 / 0 | 0 | 28 / 46 |
| A · Facet highlights | 0 / 0 | 4 | **32 / 50** |
| B · + starbursts | 128 / 1 | 7 | **35 / 53** |
| C · + reflections | 128 / 1 | 10 | **38 / 56** |

The sweep counts every valid dance-floor camera pixel against all 240 lighting ticks in both detail modes. A and B are isolated layers from the same linked program, so the reported linked work RAM is for C. B would retain the same texture allocation. C leaves **572 unreserved VDP1 bytes above the 1,500-byte floor** for this lighting phase.

## Validation and manual playtest

The link-only native build, link-only `make check`, Noah staged-payload validator, Mega Arcade assets, Eugene/Hybrid and intersection host suites passed. Host checks cover both detail modes, world-position stability on camera movement, pause and checkpoint clock behavior, 240-tick wrap, stage-upload rollback and effect order. All shipped payloads compare byte-for-byte with Phase 4D.1. The staged executable changed and the sparkle payload was added. The packer and host preview scripts regenerate the sparkle and the review GIFs from committed inputs.

On Saturn, verify VDP1 raster coverage for small polygons, RGB555 star transparency, sprite edges during rapid pans, and the real command/fill/VBlank cost with co-op actors and effects. The host command counts and software previews do not establish hardware completion timing.

For a manual build, open **Manual Saturn playtest build** and choose branch `feature/mega-arcade-disco-ball-phase4d2`, profile `eugene-combat-phase-b` and the pushed commit SHA as `source_ref`.
