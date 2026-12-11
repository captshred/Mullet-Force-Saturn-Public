# Stairwell Phase 1D

[Material sheet](materials.png) · [Three views from the host command stream](interior.png)

The approved Phase 1C route, camera, dimensions, collision surfaces, native character scale and actor sort keys carry forward. The entrance capture and industrial concept informed the palette and materials. Concrete panels have dark plum grain and magenta conduit, the treads have amber nosings, and dark fascia separate overlapping flights. Sparse metal posts and magenta rails follow the near edges without changing collision. Amber sconces and a burgundy door frame the upper gallery.

Nearest-texel RGB555 materials use the existing VDP1 distorted-sprite path. Source U increases with world X on all three flights. Treads and risers share a width and depth span. The wall uses screen-aligned 64×64 repeat tiles and a slower horizontal scroll. Keeping the wall in VDP1 avoids changing VDP2 cache and palette ownership at the arcade transition. RGB555 bakes the highlight and shadow values into the materials. The Dance Floor's Gouraud reservation and tables stay in place for checkpoint reloads. The stairwell adds zero tables.

| Material | Dimensions | RGB555 bytes |
| --- | ---: | ---: |
| Plum concrete | 64×64 | 8,192 |
| Amber-edge tread | 16×32 | 1,024 |
| Recessed riser | 16×32 | 1,024 |
| Dark fascia | 16×16 | 512 |
| Landing metal | 32×16 | 1,024 |
| Burgundy doorway | 32×64 | 4,096 |
| Amber sconce | 32×16 | 1,024 |
| **Total** | **7 definitions** | **16,896** |

## Resource accounting

| Budget | Phase 1D stairwell |
| --- | --- |
| VDP1 textures | 282,816 B / 148 definitions, including the 265,920 B / 141 definition shared prefix. Arcade reload remains 450,464 B / 226 definitions. |
| Texture headroom | 174,392 B up to the resident Gouraud start. With a future compact Trevor/Ricky suffix totaling 139,136 B, 35,256 B would remain before other reserves. A full exterior prefix plus both banks and the material pack would leave 6,776 B to the same boundary. Both are planning figures. |
| VDP1 commands | 213 peak scenery commands across every integer camera position, up from 165 in Phase 1C. Actor, shadow and HUD draw paths are retained. |
| Gouraud | 160 resident tables / 1,280 B for the Dance Floor, with zero added. |
| VDP2 and CRAM | No new allocations. The 106,496 B NBG1 cache and existing eight palette banks stay owned by the current arcade/exterior loaders. |
| Work RAM | Linked end `0x060bee44`, leaving 4,540 B below the SGL boundary. One 16,896 B temporary loader buffer is freed after the upload fence. |
| SCSP | No new allocations. The Phase 1E map retains its 1,276 B contiguous tail. The stairwell remains silent. |

At black, the existing audio drain completes and the VDP1 owner waits three distinct VBlanks plus completion before retiring the arcade suffix. It then installs the material pack while keeping the player, HUD and shared effect handles valid. Dev Toolkit entry and restart select the same stairwell bank. Selecting an arcade or exterior checkpoint uses its existing resource path and reloads that bank. The arcade background stream, CRAM owners and SCSP map are retained. The door is visual only.

## Validation

The native Eugene/Hybrid profile links in link-only mode. Host regressions exercise transition state, checkpoint selection, co-op route traversal, texture dimensions and U orientation, fore-edge and underpass occlusion, and fenced swaps from the exterior and arcade and back. Staged build checks pin the material payload and the existing arcade assets. The material sheet and interior views use nearest-neighbor sampling. The views approximate Saturn rasterization with affine triangles. Physical Saturn texel interpolation, near-edge clipping, frame cost and fade timing remain unmeasured.
