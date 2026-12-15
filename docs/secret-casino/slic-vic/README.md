# Slic Vic · SLIC_VIC · Phase 3A

[HQ master](SLIC_VIC-source.png) · [Indexed standing texture](SV00.TGA)

| Preview | Native | 4× nearest neighbor |
| --- | --- | --- |
| Standing | [33 × 94](SLIC_VIC.png) | [132 × 376](SLIC_VIC-4x.png) |
| Lineup | [384 × 126](lineup.png) | [1536 × 504](lineup-4x.png) |
| Casino | [320 × 240](casino.png) | [1280 × 960](casino-4x.png) |

The 1024 × 1536 master keeps the approved rendering and pose. Cleanup removes residual alpha outside a two-pixel fringe around the solid silhouette. Crop at alpha ≥ 128 to (240, 9, 758, 1472), exclusive end. Resize once using premultiplied-alpha Lanczos, rounding the proportional width. Unpremultiply and threshold alpha at 128. Fit 253 RGB clusters with k-means++ (seed 14, 16 iterations), truncate to RGB555 and expand by bit replication. Assign nearest RGB without dithering. The bottom-up TGA uses 228 opaque indices, transparent zero and reserved 254–255. Keep its palette as the standing reference.

Trevor uses CP00–03 from the lighting bank at pose-zero offsets in corporate_refined_data.h. His visible bounds are 64 × 92, from (16, 0) to (80, 92) exclusive. Buck and Chuck use the three native gallery pieces per actor at manifest offsets, giving 79 × 88 and 82 × 88. Hank uses HANKB.TGA trimmed to 58 × 88. All soles end one row above the ground coordinate, 110 in the lineup and 209 in the casino. The background is the entrance crop of native.png at x=1120. Hank and Vic face left in that preview.

## Future integration only

SV00.TGA uses 40 × 94 indexed pixels with 3 transparent columns left and 4 right. Draw at ground minus 94. One definition and 3,760 raw bytes round to 3,776 bytes in VDP1. Adding this pose to the current bank would use 385,248 bytes and 177 definitions, leaving 71,960 bytes and 78 definitions. Trevor's 33,024 bytes remain resident in this calculation.

No CRAM bank was freed by the roster change. Hank uses 3. Bank 4 is locked across swaps and shared with HQ torch art. Investigate temporarily using the enemy burn palette in bank 5 during the Hank-only casino phase, where Hank bypasses that draw path. Budget 512 bytes within that bank. Before integration verify every effect and player path, fence the swap, restore on exit and rollback, and test restart and co-op. If bank 5 is needed concurrently, evaluate mapping to the existing locked palette with a fresh visual review. No runtime changes are included.
