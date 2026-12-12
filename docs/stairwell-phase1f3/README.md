# Stairwell Phase 1F.3

Baseline `84b0b626fee1706b91409db61689ffada0c49e7b` on the Phase 1F.2 integration branch.

## Percussion calibration

The Sega 2.10 fixture in the pinned Yabause SCSP core ran each score for 2,400 video frames at 44.1 kHz. Use `python3 tools/sneaky-preview/capture.py 2400 MODE` serially with modes `drums`, `dance`, and `drop`. The first reads the game's Sneaky port volume (126 before, 108 after). The others use 108. The binary stream is signed int32 [frame, instrument, channel, 735 samples]. KEY logs mark kick, snare and open hat by shared sample addresses 376060, 385004 and 394932. No normalization.

Each cell gives the 90th percentile of stereo RMS in dBFS for the key-on frame and for frames +2 through +4, respectively. The upper decile emphasizes accented hits. Overlapping tails can still contribute.

| Score | Kick | Snare | Hat | Three stems summed, 10 s from first kick |
|---|---|---|---|---|
| Drop Zone | −17.32 / −20.02 | −18.19 / −24.29 | −37.62 / −37.17 | −22.66 |
| Dance Metal | −17.19 / −20.50 | −18.19 / −25.21 | −38.94 / −38.43 | −21.65 |
| Sneaky 126 | −10.55 / −13.72 | −11.39 / −18.41 | −32.83 / −36.78 | −21.37 |
| Sneaky 108 | −17.33 / −20.50 | −18.19 / −25.21 | −39.64 / −43.59 | −28.15 |

The measured reduction is about 6.8 dB. Hat attack peaks (90th percentile) are −25.07 dBFS against −24.97 Dance and −24.20 Drop. The short 125 ms envelope intentionally loses more energy later. Dance Metal retains its Phase 1D accents and Phase 1E long gates. Sneaky's sparse rhythm and shorter tails explain why matching passage RMS would overshoot the shared drum attacks.

The 8,844-byte runtime score and tone alias reproduce unchanged. The 140 BPM, 16-bar loop repeats at fixture frames 31, 3283 and 6536. The lead trim, right slap, bass reflections and drum gates live in that same asset. Peak keyed slots were 11 of 32 alone and 13 with paired impacts. First-loop summed sample peaks were 12022 and 18426 against 32768. These are emulated driver measurements, pending listening on Saturn.

## Traversal and encounters

Ground locomotion uses the same 75% walk and 60% dash on all eight edges. Preset B gives 576/256 and 795/256 px per tick horizontally. Projection adds depth/8 to X and depth/2 minus elevation to Y. Thus horizontal travel keeps its full speed relative to the scenery, with tread rise on flights. Pure depth walking advances 1.5 depth units, averaging 0.75 vertical and 0.1875 horizontal screen pixels per tick before camera subtraction. Fractional camera tracking and 4/2 pan limits remain intact.

On the baseline, walking to X 367 on edge 1 and defeating arrivals at windup left two KOs, no actors and zero cooldown at tick 6000. In src/game.c, stair_progress required highwater 2 for arrival three. Waiting or retreating could never satisfy it. The staged opening could also hold indefinitely, and the first fixed entrance rejected a pan past 128 with no alternate. The exact owner camera position is unknown.

Route cues now defer an otherwise available slot for at most 119 ticks. The fixed opening still takes priority when concealed. Side probes use the legal flight lane before projecting the boundary. A committed slot stays owned until stage_defeat clears it on lethal damage. An unexpected absence or 600 continuous offscreen approach ticks queues the same class for concealed re-entry, retaining positive HP. Only successful new admissions advance the plan. No timeout awards credit. Restart clears ownership and timers.

The hybrid Eugene host test covers all horizontal pans, both players and both directions on every surface, frozen and retired actors, and 192 seeded routes. Each route waits downstairs, holds on flight one, backtracks after three defeats or rushes the gallery. Test damage requires a visible in-range Ricky windup or a Ratbird dive overlapping the player through a clear path. The harness moves players programmatically and accelerates damage. It checks exact door completion for 64 solo, 64 co-op and 64 late joins. All passed, with three live actors maximum and 119 ticks maximum ready deferral excluding cadence and occupied slots. Physical controller feel, visual smoothness and hardware audio still need owner playtesting.
