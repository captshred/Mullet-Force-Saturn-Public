# Stairwell Phase 1D.1

[Production artwork views](production-views.png)

The supplied illustrations now provide the wall, treads, risers, stringers, landings, rails, posts, and casino door. Atlas labels and dividers stay outside the crops. The tread texture carries the illustrated amber strip on its near edge. The rail rises 46 native pixels above its attachment point, with independently upright posts, a wider illustrated foot, and a textured top that follows the flight or landing. Foreground rails retain their actor occlusion order. The approved dimensions, movement, two-player camera, transition, checkpoints, and music are retained.

The original 1774×887 images are preserved locally under `art/stairwell-phase1d1` as `wall.png` and `atlas.png`. The public branch contains the converted runtime payloads and importer. Run `python3 tools/import-stairwell-art.py --source PATH` against those originals to reproduce and verify the committed payloads. Add `--write` to regenerate them.

The wall uses one full illustrated lower bay and upper courses assembled from cropped panel, vent and conduit sections. It scrolls in both axes on NBG1, with half-rate horizontal motion relative to the stairs. The 255-color indexed palette keeps the amber glows, magenta stripes, weathering, pipes, boxes, vents and graffiti visible. The limited tile page budget requires repeating selected panel sections in the upper courses and extending the right edge with a mirrored pipe strip. Small fasteners and fine grime soften at native resolution. Rail joints use shared straight profile sections and post bases, with open breaks at the walkable junctions.

| Resource | Phase 1D | Phase 1D.1 |
| --- | ---: | ---: |
| Stairwell VDP1 material allocation | 16,896 B / 7 definitions | 12,032 B / 7 definitions |
| Total stairwell VDP1 textures with shared prefix | 282,816 B / 148 definitions | 277,952 B / 148 definitions |
| Peak VDP1 scenery commands across integer camera positions | 213 | 182 |
| VDP2 wall cells | No stairwell-specific use | 1,617 cells / 103,488 B inside the existing 106,496 B A0 allocation |
| VDP2 names and CRAM | Existing B0 pages and palette bank 1 | Same two 8,192 B pages, arranged vertically. Same palette bank 1. |
| Gouraud | 160 Dance Floor tables / 1,280 B resident | Same, with no stairwell tables |
| Linked high work RAM | 4,540 B below SGL | 4,332 B below SGL (`0x060bef14`) |
| SCSP | 1,276 B contiguous tail | Same map and tail |

RGB555 materials are 16×32 tread (1,024 B), 16×24 riser (768 B), 32×24 stringer (1,536 B), 32×16 landing (1,024 B), 40×80 door (6,400 B), 32×8 handrail (512 B) and 8×48 masked post (768 B). The wall stages through one 113,516 B temporary buffer, freed after DMA. The existing stairwell VDP1 bank swap releases the arcade suffix. The new wall reuses A0, B0 and street palette ownership, and exiting the stairwell reloads the selected background into those same slots. Low work RAM, SCSP assets and shared player sprites stay under their established owners. The candidate leaves 179,256 B below the existing VDP1 Gouraud start, or a projected 40,120 B after the compact Trevor/Ricky texture set, before other future reserves.

The four views use the staged VDP2 cells and production VDP1 command stream with nearest sampling and original player sprites. Host checks cover quad orientation, 46-pixel upright posts, partial occlusion, traversal and checkpoint state, fenced texture reloads, asset identity and wall bounds across both camera axes. Physical Saturn scan-out, VDP1 sampling and frame cost remain unmeasured.
