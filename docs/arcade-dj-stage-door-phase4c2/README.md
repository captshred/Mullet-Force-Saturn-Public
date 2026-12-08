# MEGA ARCADE · Final stairwell artwork

Phase 4C.2 starts at `4bb567a76e730d7d622f7c341a0a956612bd8837`. The approved Phase 4C production view is `ed8945821cfa7202d5c506116f892204379aaea2`. THE ONE remains `e21c7428cf60a8885b52c26a3e99dfda7f000711`.

## Review

- [Clean native viewport](clean.png) · [4× nearest-neighbor clean viewport](clean-4x.png)
- [Colored lighting](colored.png) · [Colored lighting at 4×](colored-4x.png)
- [Before and after, with the original Phase 4C view and Buck scale](comparison.png)
- [Buck directly in front of the entrance](buck.png) · [Buck at 4×](buck-4x.png)
- [Scrolling approach](approach.gif) · [Exact resource data](resources.json)

The doorway comes from the approved `new_door.png` supplied in the owner archive. The converter traces its outer silhouette, including the beveled corners and lower stair threshold, and samples it at native resolution. It retains the dark purple frame, magenta inner trim, amber interior light and right-ascending stairs. It restores the original indexed wall exposed by the Phase 4C.1 frame removal, then applies the isolated new doorway. The native outer bounds are X265–316 and Y101–163 inclusive at camera X1840. The larger width compensates visually for the shorter frame, which now sits below the intact horizontal neon and meets the existing rear wall/floor junction at Y164. Buck is composited from the committed 88-pixel idle pose in the existing foot band, in front of the doorway.

## Resource audit

| Resource | Phase 4C.1 | Phase 4C.2 |
| --- | ---: | ---: |
| Total wall patterns | 284 | **294** |
| Additional wall patterns over the original 28 | 256 | **266** |
| Wall payload in low WRAM | 20,156 B | **20,796 B** |
| Indoor low-WRAM arena slack | 291,652 B | **291,012 B** |
| Far-right pinned patterns | 274 | **284** |
| Peak adjacent windows / lookahead union | 1,320 / 1,350 | **1,320 / 1,350** |
| Remaining cache slots at lookahead peak | 314 | **314** |
| VDP1 unreserved bytes / used definitions | 2,200 / 224 | **2,200 / 224** |
| Linked high-WRAM headroom | 2,892 B | **2,892 B** |

Deduplication uses the existing ARPAL indexes and shares a near-identical jamb cell. The extra ten tile IDs take 20 B each in the existing source-slot and reference arrays. The VDP2 map ring, tile cache and CRAM allocations are unchanged. `DJSTAGE.BIN` and ARHYBRID remain byte-identical, with no additional VDP1 texture, palette, sprite or Gouraud allocation.

## Verification

All 95 clean rendered approach frames were compared against both Phase 4C and Phase 4C.1 outside the union of the doorway footprints. The upper neon band also matched original Phase 4C pixel for pixel in neutral and colored lighting. The indexed asset validator independently compares production wall pixels against Phase 4C outside the tighter X265–316, Y101–163 rectangle, including the area restored above the new door.

The link-only native build, link-only `make check`, door and staged asset validators, NBG1 streaming and Eugene/Hybrid host suites passed. Staged production payloads matched Phase 4C.1 byte for byte apart from the new wall payload and the linked executable. Previews use the existing host rasterizer, so the new doorway remains subject to owner review in Yabause.

To regenerate, extract the owner PNG and save the prior wall with `git show 4bb567a76e730d7d622f7c341a0a956612bd8837:assets/arcade-dance-floor/DJWALL.BIN > /tmp/phase4c1-door.bin`. Run `python3 docs/arcade-dj-stage-door-phase4c2/install-door.py /path/to/new_door.png --phase-4c1-wall /tmp/phase4c1-door.bin`.

For manual playtesting, use **Manual Saturn playtest build** on branch `feature/mega-arcade-dj-stage-door-phase4c2`, with profile `eugene-combat-phase-b` and the pushed commit SHA as `source_ref`.
