# MEGA ARCADE DJ animation, Phase 4D.3

Starting commit `eb3d73498e7e955d4ec8fd0486afc945f9a5977a`.

| Candidate | 320 × 240 stationary | Native booth detail | 4× booth detail | 320 × 240 approach |
| --- | --- | --- | --- | --- |
| A · Equalizer | [GIF](A-stationary.gif) | [GIF](A-native-detail.gif) | [GIF](A-closeup-4x.gif) | [GIF](A-scroll.gif) |
| B · Equalizer and stage lip (installed) | [GIF](B-stationary.gif) | [GIF](B-native-detail.gif) | [GIF](B-closeup-4x.gif) | [GIF](B-scroll.gif) |
| C · All effects within the resource budget | [Same as B](B-stationary.gif) | [Same as B](B-native-detail.gif) | [Same as B](B-closeup-4x.gif) | [Same as B](B-scroll.gif) |

[Still comparison](comparison.png). The previews replay the host trace of production draw commands over decoded game assets. All candidates include the approved lighting, disco-ball effects and reflections. Run `python3 docs/arcade-dj-animation-phase4d3/render-animation.py` from the repository root.

The production equalizer uses up to three flat RGB555 VDP1 quads to dim the ends of three bands in the NBG1 cabinet art. The bands have different offsets, quick rises, slower stepped falls, and a short shared peak at the start of the room clock. The revealed pixels retain the cabinet's existing colors. Keeping alternative tiles would consume cache or require updates to active VDP2 memory, and changing shared palette colors would affect other pixels. The quads use world anchors and the existing stage camera projection and are ordered with the stage graphics behind the actors.

The existing stage-lip command samples the existing floor Gouraud ramp, forward and then backward on the 240-tick room clock. This adds a subtle color sweep over the original lip and costs zero extra commands. The overhead fixtures are static. Independent intensity edits would require additional draws or in-place wall updates, with further CPU or video-memory traffic for a cosmetic effect.

The effects use the existing room clock and inherit its pause, hit-stop and reset behavior. The SDK exposes a sequence playback-position query. Beat and phrase synchronization would additionally require mapping that position to the arcade track and verifying driver timing across pause, loop, and restart. There is no new audio driver polling or audio state.

## Resource audit

| Resource | Phase 4D.2 repair | Phase 4D.3 |
| --- | ---: | ---: |
| VDP1 texture bytes used | 449,280 | 449,280 |
| VDP1 texture bytes unreserved | 2,072 | 2,072 |
| Sprite definitions | 225 / 255 | 225 / 255 |
| Environment command peak, default / high | 38 / 56 | 40 / 58 |
| Gouraud tables | 160 | 160 |
| NBG1 slots beyond peak lookahead | 314 | 314 |
| CRAM banks owned | 8 / 8 | 8 / 8 |
| Linked high-WRAM end | `0x060BF8E4` | `0x060BFB04` |
| Linked high-WRAM headroom | 1,820 B | 1,276 B |
| Indoor low-WRAM slack | 291,012 B | 291,012 B |

The equalizer can add three commands to an individual frame. The combined environment peak rises by two in the host sweep, before actors and gameplay effects. The linked image uses 544 more bytes of high WRAM. There are no extra persistent buffers, tiles, texture uploads, CRAM writes or Gouraud uploads.

## Native validation

Use the `eugene-combat-phase-b` profile. The full ISO/BIN/CUE build, `make check`, staged-payload validator and variable-extent boot regression passed. The root ISO9660 record locates `0.BIN` at LBA 40. Every other staged file matched the repaired Phase 4D.2 disc tree byte for byte, including `DJSHINE.BIN`. GIFs and host traces cover command ordering and resource budgets. Playable testing is the next owner review step for on-device pacing and visual balance.
