# Dance Metal Phase 1B

THE ONE was verified at `7df48f615afaa08ecd558727940f467f08970163`. The feature branch inherits the approved listening commit `f856f7db3958369d9870d17c49f3babb83b2a446`.

## Integration and mix

The same simulation step that changes `BEACH_WAIT` to `BEACH_INTRO` requests the music handoff before drawing the HUD. The existing freeze, intro countdown, and active round timing are untouched. The transport queues a stop for the arcade score followed by a start of Dance Metal on control 0. If the driver rejects the start, the next update retries it without issuing a second stop. Control 0 pauses and continues during the round, with no request at `BEACH_PLAY`.

All 1,604 notes, gate durations, pitches, velocities, tempo fields and loop positions match the approved sequence. Only lane 3, which is Track 4, changes its tone bank selector. A descriptor in bank 7 points two dry layers at the original open guitar at `0x52688`. The main layer retains its level and a phase-aligned layer adds the closest SCSP attenuation step, 44 steps at 0.375 dB. The nominal result is 1.14962× amplitude (+1.211 dB). A lead-only capture measured 1.153× RMS. Both layers use the original gate, velocity curve, pan, pitch and envelope.

At TIME UP, Dance Metal is stopped and the results cue waits for the driver to report control 0 stopped on a later VBlank. The original You Win score and gain still play on control 3. When that cue ends, the ordinary arcade score starts from its entry point. Checkpoint reset drains the driver controls before clearing the round transport, so the next mini-game entry starts at measure 1.

## Memory and voice audit

Addresses are half-open ranges in SCSP RAM. Boot, SFX and music allocations outside the two new payloads retain their approved addresses.

| Region | Range | Bytes |
|---|---|---:|
| Driver, transfer and DSP | `0x00000–0x1C580` | 116,096 |
| Dance Metal SEQ, bank 4 | `0x1C580–0x1EDC4` | 10,308 |
| Lead descriptor, bank 7 | `0x1EDC4–0x1EE48` | 132 |
| Remaining PCM/work reserve | `0x1EE48–0x24580` | 22,328 |
| FX SEQ and TON | `0x24580–0x43BE0` | 128,608 |
| Street/arcade SEQ window and victory descriptors | `0x43BE0–0x5245C` | 59,516 |
| Stage TON | `0x5245C–0x74E38` | 141,788 |
| Vehicle/arcade vocal lease and Bruce SEQ | `0x74E38–0x7B85C` | 27,172 |
| Chug TON | `0x7B85C–0x7D658` | 7,676 |
| Ball contact TON | `0x7D658–0x7F214` | 7,100 |
| Finale payload | `0x7F214–0x7FB04` | 2,288 |
| Unallocated tail | `0x7FB04–0x80000` | 1,276 |

The two map records add 16 bytes. The new score and descriptor occupy 10,440 bytes of the previously reserved region and allocate zero PCM. The native link ends at `0x060BFE84`, 380 bytes below the approved high-WRAM limit. The isolated driver fixtures observed nine keyed music slots and a maximum of 15 keyed slots while exercising repeated ball-contact bursts, jump and both combat SFX. The lead adds slots, so the structural peaks are now nine held and 16 with a 50 ms release allowance. The sampled stress mix reached 28,663 of 32,767 PCM16, and the listening mix reached 17,316. Neither capture clipped. A hardware test with unscripted gameplay is still needed to verify voice allocation under all combinations of existing SFX.

## Validation

The native BIN/CUE, `make check`, `make test`, native disc payload and directory checks, and the arcade enemy-bank, Roxie and Eugene hybrid regressions passed. The host tests verify the frozen intro timing, control handoff, transport retries, pause/resume, ball FX and TIME UP sequencing. The isolated native audio fixtures use the production sound map, score banks and Sega driver. They captured the revised intro and loop, pause/resume, SFX and ball contact, You Win, and the reset/re-entry path. The full-game build and the definitive baseline both stalled in SGL synchronization during boot in the available Yabause HLE setup. The FLAC comes from the isolated production-audio fixture. Full-scene audiovisual synchronization, hardware playback, and a live video capture remain unverified.

The acknowledged Yabause loop interval remains 40.483 seconds. The nominal sequence tempo and all driver timing are unchanged.

## Manual playtest

Open the repository's **Manual Saturn playtest build** workflow. Run it from the `the-one` workflow branch, select profile `eugene-combat-phase-b`, and enter this integration commit as `source_ref`. Extract the matching BIN and CUE together. In the paused Developer Menu, choose **Section Select**, then **Dance Floor**, and walk right to the DJ deck. Check the music on the DANCE PARTY title and freeze, pause and resume during the round, play through TIME UP, then use **Restart Section** and confirm the intro returns on re-entry. Use **Level Skip** to check the checkpoint exit handoff.
