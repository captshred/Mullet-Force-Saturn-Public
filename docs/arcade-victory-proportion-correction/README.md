# Victory sprite proportion review

This review branch starts from `9a711bb519bc1c50fdd7e5f5b44db17d633e7cf6` and carries the Phase 5A.6 results implementation forward. The revised poses are candidates for owner artwork approval.

The conversion uses each hero's gameplay idle composite as the reference. Crown-to-sole height establishes the scale. The belt position, leg length, boot size and visible body mass are cross-checks. The source artwork is scaled at its original aspect ratio. The raised arm extends beyond the idle bounds, and the sole row stays on the original world anchor. The overlays mark each idle crown, victory crown, raised fist and ground plane. The original private master stays external.

- Buck [native comparison](buck-comparison.png) · [4×](buck-comparison-4x.png) · [indexed sprite](buck-victory.png)
- Chuck [native comparison](chuck-comparison.png) · [4×](chuck-comparison-4x.png) · [indexed sprite](chuck-victory.png)
- [Yabause co-op tie](yabause-coop-tie.png)

Both idle crowns are 87 pixels above the sole row. Buck's corrected crown guide is 88 pixels above the sole row, with his fist reaching 97 pixels. Chuck's corrected crown guide is 89 pixels above the sole row, with his fist reaching 99 pixels. Both poses use the existing gallery/player-animation RGB555 palette with index zero transparent. Their widths include the 8-pixel VDP1 alignment. The earliest fist row is at screen Y73 or below in the Dance Floor's legal feet band, clear of the gameplay HUD. The converter also checks fist clearance at the horizontal player tether.

| Lease plane | Size | VDP1 offset range, end exclusive |
| --- | ---: | --- |
| Buck | 72×98, 7,056 B | `0x50EC0–0x52A50` |
| Chuck | 72×100, 7,200 B | `0x52A50–0x54670` |
| Total | 14,256 B | First 14,256 B of the existing 71,680 B Roxie allocation |

The fenced results lease grows by 2,992 B. It consumes 14,268 B of temporary heap including the allocator header, terminator and padding. Permanent VDP1 allocation remains 450,464 B, with 888 B unreserved and 29 sprite definitions free. The native link leaves 1,484 B of high WRAM. There are no new CRAM banks.

Native ISO/BIN/CUE, `make check`, staged and ISO payloads, boot layout, and Hybrid/Eugene regressions passed. The Yabause fixture seeded the timer and scores, then verified the rendered winners and the full leased VRAM range. It confirmed exact restoration at normal results exit and after Restart Section. Physical Saturn testing remains pending.

Regenerate from the approved master with `python3 docs/arcade-victory-proportion-correction/convert.py /path/to/master.png`.
