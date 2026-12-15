# Slic Vic · Kick and Beer Smash review

[Kick](kick.gif) · [Hit](hit.gif) · [Miss](miss.gif) · [Kick against Buck](kick-casino.gif) · [Hit against Buck](hit-casino.gif) · [Miss against Buck](miss-casino.gif)

The four original kick poses hold for 100, 150, 100 and 150 ms. K3 shows full extension. The three smash poses hold for 250, 100 and 100 ms. S3H and S3M are alternatives on the same beat. A 500 ms Candidate C idle separates repetitions and restores the mug. There is no additional follow-through. Buck is a static native reference assembled from the three gallery pieces. His distance changes for the miss. These previews do not simulate collisions.

The windup and higher swing are HQ redraws guided by the supplied poses. The windup stacks the fingers vertically around one upright mug. The new swing raises the hand to face height. The impact comes from the original final pose, with the intact mug adapted from the original swing for the miss. The trail, flash and shards are isolated from the sheet. The foam and beer spray are a separate generated effect. Only the successful impact uses beer, glass and flash. The trail accompanies either swing.

Original sheet scale is 98/300. The larger redraws use equivalent source units adjusted for their resolution, preserving the change from upright to lunging proportions. Textures use premultiplied Lanczos, alpha cutoff 128 and the unmodified Candidate C palette. Casino GIFs use a separate display palette to accommodate the scene. Bare character finals appear in [bare.png](bare.png), composited finals in [finals.png](finals.png).

| Texture | Visible | Padded | Aligned bytes |
| --- | --- | --- | ---: |
| VBeer.TGA | 39 × 28 | 40 × 28 | 1,120 |
| VFlash.TGA | 21 × 25 | 24 × 25 | 608 |
| VGlass.TGA | 43 × 52 | 48 × 52 | 2,496 |
| VK1.TGA | 71 × 96 | 72 × 96 | 6,912 |
| VK2.TGA | 53 × 98 | 56 × 98 | 5,504 |
| VK3.TGA | 103 × 97 | 104 × 97 | 10,112 |
| VK4.TGA | 60 × 98 | 64 × 98 | 6,272 |
| VS1.TGA | 88 × 108 | 88 × 108 | 9,504 |
| VS2.TGA | 100 × 89 | 104 × 89 | 9,280 |
| VS3H.TGA | 101 × 89 | 104 × 89 | 9,280 |
| VS3M.TGA | 106 × 89 | 112 × 89 | 9,984 |
| VTrail.TGA | 23 × 32 | 24 × 32 | 768 |

The 12 textures add 71,840 bytes. With standing (3,936) and the approved revised walk (17,920), Vic needs 93,696 bytes. Hank and Vic together use 171,616 bytes. These are 32-byte aligned VDP1 estimates excluding runtime metadata.

Casino residency would rise from 381,472 to 475,168 bytes, exceeding the 457,208-byte boundary by 17,960. A future casino-only loader could omit the retired 33,024-byte Trevor set, leaving 15,064 bytes for further work. This requires revising fixed texture offsets and validating bank swaps. Preserve shared palette 4 for torch art and 3 for Hank. Bank 5 remains a possible casino-only replacement for burn colors subject to effect and restoration tests. No runtime changes were made.
