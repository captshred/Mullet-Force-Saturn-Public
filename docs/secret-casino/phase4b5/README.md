# Phase 4B5 • Penthouse elevator

Parent `2c966aa642d869b56b25045b927b5072788f1bb6` on `feature/phase4b4-casino-left-extension`.

![Native packed lobby](Lobby.png)
![Host mockup with Buck and Slic Vic](Mockup.png)

Lobby.png decodes the retail-format tiles. Mockup.png composites GB0–2, SVC and SHADOW on the host for scale. Neither is an emulator capture. The owner PNG from elevator lobby.zip stays private. Its SHA-256 is `4c1180eaae385885529e3279c7b916c54e3d050fd14e07b60dd434eebdbf80e7`. To repack, pass the extracted PNG path to `python3 tools/pack-penthouse.py`. The full frame is resampled to 320 × 240, then converted using the shared casino palette routine. The hidden cabin uses dimmed wood, trim and carpet sampled from the image.

## Playtest

Select Secret Casino in the development menu or play through the stairwell. Clear all 14 enemies, leave the arch area and walk back under the curtain with all living players. The existing 54-tick blackout leads to a 54-tick fade-in. The casino remains the restart checkpoint.

Six Slic Vics arrive from alternating edges at least 72 ticks apart, subject to the two/three-slot cap. After the final KO retires, listen for one bell and watch the center doors. Bring every living player to the rear center (x 128–192, feet y 186–198). Boarding takes 30 ticks, closing takes 24 and ascent fades to a black rooftop hold over 72. Start allows the pause menu there. No boss is included.

Double-tap and hold any cardinal direction within 12 ticks. Both axes use preset B's 17/10 before diagonal normalization and existing depth and stair modifiers. Facing remains horizontal. The running bat still requires a horizontal command.

## Resource budget

| Resource | Phase 4B5 |
|---|---|
| Low work RAM | PENT.BIN occupies 81,536 bytes at the top of the existing 482,432-byte casino area during blackout. |
| VDP2 | 1,200 visible and 66 cabin cells use 81,024 of 106,496 cache bytes. The 40 × 30 names use the existing plane with 64-word stride. |
| CRAM | 255 opaque RGB555 entries plus reserved index zero, replacing the casino palette. |
| VDP1 | Same 436,480 bytes and 182 definitions as the casino bank. No additional sprites. |
| SCSP | 6,492-byte LIFT.TON occupies the idle 7,100-byte ball sound slot. Leaving the casino score restores BALLHIT.TON. |

## Reproduction

Use Manual Saturn playtest build on the feature branch. Set profile to `eugene-combat-phase-b` and source_ref to the reviewed commit SHA. The workflow default points to an older build.

Host coverage includes the casino and elevator in tests/arcade_bank/eugene.c, CD and VDP2 in tests/intersection/cache.c and MIDI dispatch in tests/bruce_sfx_test.c. Run make check and make test after the native build, then run tools/test-eugene-combat.py and tools/test-arcade-enemy-bank.py with --hybrid. Timing, audible playback and visuals still require emulator or hardware review.
