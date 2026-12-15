# Slic Vic walk · Phase 3B.1

Source numbering runs left to right in vicwalk.png. Play **1 → 2 → 4 → 3**. Candidate C appears only in the standing comparison. All loops have four encoded frames. Slow, medium and fast hold each pose for 200, 150 and 100 ms respectively. The casino preview uses medium timing and one shared GIF palette for the composite.

Use the approved SVC.TGA palette unchanged. Keep the main connected silhouette of each pose, excluding faint red residue. Apply a single 98/647 scale using premultiplied Lanczos, threshold alpha at 128 and map to the nearest opaque palette entry. The preview canvas is 64 × 98 with the hip axis at x=32 and the ground at y=98. Source anchors in sheet order are (340, 668), (837, 665), (1333, 665) and (1831, 665).

| Pose | Visible | Indexed texture | Right-facing anchor from top left | Aligned bytes |
| --- | --- | --- | --- | ---: |
| 1 | 37 × 98 | SVW1.TGA 40 × 98 | (20, 98) | 3,936 |
| 2 | 42 × 98 | SVW2.TGA 48 × 98 | (27, 98) | 4,704 |
| 4 | 54 × 96 | SVW4.TGA 56 × 96 | (31, 96) | 5,376 |
| 3 | 47 × 97 | SVW3.TGA 48 × 97 | (28, 97) | 4,672 |

Four definitions use 18,688 bytes after 32-byte alignment. Including the standing texture gives 22,624 bytes. These estimates exclude runtime metadata.
