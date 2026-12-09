# Neon Beach Ball playtest

The round starts as a living hero enters the cleared dance floor, including through **Pause → Section Select → DANCE FLOOR**. **Restart Section** resets the round and repeats its deterministic spawn sequence. The score is shared. Hit balls with the existing melee attacks, including punches, kicks and jump kicks, for 100 points each. Dropped balls count as misses without a score penalty. The round ends after 30 simulation seconds and shows success at 1,000 points. Normal floor traversal and the stairwell remain available.

The first warning starts on entry. Later spawns use randomized 90–150 tick intervals with a 45-tick ceiling warning. Drops cover world X1718–1973 around the stage. The first pass uses a fixed depth lane at Y216, a three-pixels-per-four-ticks fall and faster launches for airborne kicks. A ball can score once, including when both players' hitboxes overlap it. The 30-second timer pauses with the existing game simulation.

Timing, difficulty and launch feel are open for owner playtesting.

## Native resources

| Resource | Phase 5A.2 |
| --- | ---: |
| Allocated VDP1 textures in hybrid arcade | 450,464 B |
| Unreserved VDP1 texture headroom | 888 B |
| Jo texture definitions | 226 / 255 |
| Linked high-WRAM headroom below `0x060C0000` | 4,812 B |
| Arcade SCSP contiguous tail | 10,664 B |

The four approved 24×24 poses use one 1,184-byte allocation and one shared 32-byte RGB555 lookup table in VDP1. Each instance supplies only a draw command and pose offset. The lookup consumes no CRAM, and the three-slot simulation consumes no additional per-instance texture memory. The Eugene profile compiles the main module for size to retain all existing features within high WRAM. The Arcade SCSP reservation ends at 513,624 B of 524,288 B, including the existing Bruce and victory-chug regions. The game adds no sound assets or reservations.

The hardware build retains the existing **Manual Saturn playtest build** workflow and `eugene-combat-phase-b` profile.
