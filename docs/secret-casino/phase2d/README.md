# Hank Invasion · Secret Casino hardware playtest

[Download the Saturn BIN/CUE](saturn-playtest.zip) · [Watch 17 seconds of Yabause gameplay](encounter.mp4)

Extract the archive and open the CUE alongside the BIN. Press Start at the gallery and again at the title. P2 can join with Start. Pause and choose **Section Select → Secret Casino**.

| Entrance | Three flashes | Photographs |
| --- | --- | --- |
| ![Slots](entrance.png) | ![Volley](triple.png) | ![Incoming fire](photos.png) |
| ![Co-op](coop.png) | ![Two hats in flight](hats.png) | ![Nine KOs](end.png) |

[Restart at the slots](restart.png)

## Encounter rules

The eight camera thresholds remain 1120, 1060, 990, 820, 640, 455, 220 and 82. The additional Hank starts at (1240, 223). Each crossing queues once, including during a full wave. A dying Hank retains his slot through the collapse. Trevor stays available in the asset bank and has no casino encounters.

Each Hank has 10 HP. The eight replacements get 36 ticks of entry grace and the original Hank keeps 30. They seek different firing distances and can cross a cornered player to find space. They lock facing on raise and spend 9, 20, 6 and 15 ticks raising, aiming, snapping and recovering. Cooldown is 65 ticks. Each slot can sustain one independent 4 px/tick, 9 HP photograph for up to 80 ticks. A hit consumes the shot. Jump clearance remains 16 px.

## Verification

Yabause HLE ran the packaged disc with scripted controller inputs and read-only state monitoring. Solo and co-op each crossed all eight thresholds, recorded nine defeats for 2,250 points, reached camera 0 and returned to 1120 without respawns. Both runs used normal damage. The co-op run defeated two Hanks in one update while a third remained active. Separate runs confirmed both players were targeted, three simultaneous flashes and live shots, and Restart Section restoring the entrance pair. The silent video combines native 320 × 240 captures sampled every other emulator frame.

Host checks passed with make test, the sprite audit, standard and hybrid bank tests, Roxie and hybrid Eugene combat tests. These include simultaneous volleys, overlapping hits, both directions, jump evasion, independent KO timers, stair entry, pickups and 40 casino bank swaps. The native build passed make check. ZIP CRC and byte comparisons passed.

## Saturn budget

| Resource | Used | Remaining |
| --- | ---: | ---: |
| VDP1 texture bytes below Gouraud boundary | 381,472 | 75,736 |
| Sprite definitions | 176 | 79 |
| Casino overlay bytes | 346,112 | 311,296 |

One 77,920-byte Hank set uses 19 definitions and palette 3. No extra palette, texture, audio or heap allocation is required. High WRAM static end moved from 0x060be940 to 0x060beab0, consuming 368 more bytes and leaving 5,456 bytes to 0x060c0000. The low WRAM gap remains 25,294 bytes. Overlay space is area-specific.

Three snaps can add six effect draws beyond the bodies. No persistent rendering corruption was observed. Hanks can overlap in narrow lanes. Physical frame pacing under simultaneous fire, stack and heap peaks, and readability in crowded co-op remain hardware checks.

## Manual rebuild

Use **Manual Saturn playtest build** on branch `the-one` with profile `eugene-combat-phase-b` and source_ref `931ec28c1992721e9eecda119f6974f8698a467d`. This is the source commit embedded in the disc.
