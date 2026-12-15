# Hank · Secret Casino playtest

[Download BIN/CUE](saturn-playtest.zip) · [Watch the Yabause capture](encounter.mp4)

The disc uses source commit `2425e97ee9c06ac2e08d6b8e1271ad5d0a0ff048`.
Extract the archive, keep both files together and open the CUE. At the gallery press
Start, then Start again on the title screen. Pause and choose **Section Select →
Secret Casino**. P2 Start joins as Chuck. The demo is a silent 15-second edit
of controller-driven runs at 320 × 240, sampled every other emulator frame.

| Entrance | Snap | Projectile |
| --- | --- | --- |
| ![Entrance](solo.png) | ![Flash](flash.png) | ![Flight](flight.png) |
| ![Hit on Buck](contact.png) | ![Two players](coop.png) | ![Facing left](reverse.png) |
| ![Hank hurt](hurt.png) | ![Hat in flight](hat.png) | ![Defeated](down.png) |

## Encounter

Hank starts at world (1240, 223) alongside the first Trevor. The eight Trevor
triggers keep their own count and queue until a slot opens. A dying actor holds
its slot. Only a fresh casino entry or restart creates Hank. The shared cap is
three enemies. Hank has six HP and uses the usual score, knockback and hit paths.

Hank approaches or backs away to keep range, tracks depth and locks facing at
the start of the telegraph. At 60 ticks/s he raises for 9 ticks, aims for 24,
snaps for 6 and recovers for 15. The cooldown is 90 ticks. The shot travels
4 px/tick, expires after 80 ticks or on exit and deals 9 HP once. Its collision
area spans 11 px either side, 4 depth units either side and height 58–72.
A jump of at least 16 px clears it. The existing short ball contact sample
provides the snap cue. No dedicated shutter recording was available.

## Memory

| Casino allocation | Bytes | Definitions |
| --- | ---: | ---: |
| Shared player, HUD and effects prefix | 265,920 | 141 |
| Trevor, can and juice | 37,632 | 16 |
| Hank standing and walking | 22,528 | 4 |
| Camera, flash and photograph | 24,512 | 6 |
| Hurt, collapse and hat | 30,880 | 9 |
| Total VDP1 texture space used | 381,472 | 176 |
| Remaining below the 457,208-byte Gouraud boundary | 75,736 | 79 |

The bank test checks the final allocator address and definition count. The disc
check compares all 19 TGAs to their approved sources. CRAM slot 3 carries Hank
only in the casino. The existing fenced area loader restores the exterior
palette or installs the arcade palette during swaps. No CRAM banks remain free.
Hank requires no new VDP2 map, sound allocation or dynamic in-fight CD reads.

The pinned native link moved from 0x060be050 to 0x060be940, adding 2,288 bytes.
Static clearance to 0x060c0000 is 5,824 bytes. The low WRAM gap above the run
cache remains 25,294 bytes. Casino scenery uses 346,112 of 657,408 bytes in the
existing overlay. Its unused 311,296 bytes are area-specific. These figures
do not measure peak runtime heap or stack use.

## Validation and hardware checks

- Yabause libretro HLE, revision 8926b0c6c. Section Select, 1P and 2P,
  movement, both aim directions, flash, travel, player contact, punches,
  flame defeat, hat and traversal from slots to bar. No persistent missing
  sprites or palette corruption observed. A hat can pass the screen edge.
- Host tests cover natural stair entry, eight Trevor KOs plus Hank, backtracking,
  both players, shot cancellation by collision, jump evasion, independent
  projectile lifetime, restart, pickups, the active cap and 40 area swaps.
  The full nine-KO count was checked in simulation.
- The flash and photo add up to two simultaneous draws over Hank's body.
  Check physical CD entry time, sustained frame pacing with three enemies
  and two players, and shutter audibility on a real Saturn. No physical
  hardware timing or frame-rate comparison was made.

For a manual rebuild use **Manual Saturn playtest build** on `the-one`,
profile `eugene-combat-phase-b`, with **source_ref** set to the source commit above.
