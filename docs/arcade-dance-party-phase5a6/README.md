# Dance Party Phase 5A.6

Starting commit `9a711bb519bc1c50fdd7e5f5b44db17d633e7cf6`.

## Results

The existing 60-second timer ends the round before spawning, movement or ball collision processing can modify the final scores. The expiration tick snapshots the eligibility mask from the current active and living players. The score fields then remain fixed, including when a player joins after TIME UP. A mid-round Chuck join uses controller 2 START and begins at zero without resetting the clock or RNG.

A solo participant wins above 4,000. In co-op, a higher score wins and a tie celebrates both players. A loser kneels using their existing defeat artwork and immediately loses 25 HP out of a maximum 100. For two seconds of unpaused simulation, the poses and scores hold, with music and Dance Floor lights continuing. Movement and attacks resume when the hold expires. Ball scoring remains closed until a section reset. A lethal penalty shows zero HP during results and starts the normal death and recovery clock afterward. The result itself awards no combat KO and plays no death cue.

## Victory texture lease

The two existing 64×88 8bpp previews are staged as consecutive Buck and Chuck index planes in `COMBAT/VPOSE.BIN`. They use the existing gallery/player-animation CRAM palette. All six source gallery tiles carry the same 256 RGB555 entries as the approved previews. The lease checks that the arcade suffix owns the slot and that no Roxie actor or gum effect can read it.

VDP1 addresses below are offsets from `0x25C00000`, with exclusive ends.

| Region | Interval | During the results hold |
| --- | --- | --- |
| Shared player and effects prefix | `0x10000–0x50EC0` | Resident |
| Roxie | `0x50EC0–0x626C0` | First 11,264 B leased on a win |
| Buck victory index plane | `0x50EC0–0x524C0` | 5,632 B while leased |
| Chuck victory index plane | `0x524C0–0x53AC0` | 5,632 B while leased |
| Eugene | `0x626C0–0x73DE0` | Resident |
| Cans and pickup | `0x73DE0–0x767E0` | Resident |
| Hybrid planes, stage, sparkles and ball | `0x767E0–0x7DFA0` | Resident |
| Gouraud lighting | `0x7F9F8–0x7FEF8` | Resident |

On the first winning frame the loader reads the 11,264-byte payload. It stops automatic VDP1 draw starts and waits for EDSR completion before exchanging the leased words with the CD buffer. That same buffer now holds the original Roxie bytes. The renderer submits an explicit 256-color VDP1 command per winner using the bank owner's texture address. Jo sprite definitions and palettes keep their existing allocations.

Before normal play resumes, Restart Section processes, or the Wingsuit loader takes VDP1, the lease fences again, restores the original words and frees the buffer. Arcade bank replacement also checks restoration before beginning its normal retirement sequence. This covers same-bank restart as well as a complete bank swap. A failed load or acquisition fence leaves the original bank untouched and preserves the scores and defeat rendering. A busy restore fence delays resumption until the transfer is safe.

## Playtest captures

Yabause v0.9.15 with HLE BIOS. The controller drove the normal Dance Floor warp and Chuck join. The capture fixture set the last timer tick and the score fields in emulator RAM to exercise each outcome. The production executable performed the expiration, penalties, pose selection, texture lease and restoration.

- [Solo victory with 4,100](solo-victory.png) and [solo defeat with 4,000](solo-defeat.png)
- [Buck wins in co-op](coop-buck-wins.png) and [Chuck wins in co-op](coop-chuck-wins.png)
- [Tie with both victory sprites](coop-tie.png) and [the Dance Floor after restarting during a tie](restart.png)

The Yabause VRAM dumps matched the staged victory planes throughout the winning captures. The leased range matched its original bytes after a normal exit and after Restart Section interrupted a tie. Host tests also exercised a delayed fence, rejected an active Roxie gum reader, and verified that the byte range, adjacent bytes and sprite definitions stayed correct. Two kneels cannot occur within one valid result since a solo round has one participant and a co-op round always has at least one winner.

## Test matrix

| Case | Coverage |
| --- | --- |
| Solo 3,900 / 4,000 / 4,100 | Host tested lose / lose / win and HP. Yabause captured 4,000 and 4,100. |
| Co-op Buck wins / Chuck wins / tie | Host tested both HP values. Yabause captured both mixed-pose outcomes and the two-victory tie. |
| Chuck joins at 30 and 59 seconds | Host tested join, score reset and continued round clock. |
| Chuck joins after TIME UP, or a player is already dead | Host tested frozen participation, late join health and solo rules for the survivor. |
| Lethal penalty, repeated results frames and movement after release | Host tested the deferred death clock, normal recovery, single application and movement resumption. |
| Direct warp, Restart Section, later combat and Wingsuit handoff | Host tested warp and restart, continued arcade combat and existing Wingsuit transitions. Yabause verified direct warp and byte-exact results lease release during restart. |

The native SH-2 ISO/BIN/CUE, `make check`, `make test`, staged and ISO payload validation, variable-extent boot tests, and Hybrid, Eugene and Roxie regressions were exercised. The boot executable still resolves at LBA 40. Physical Saturn playtesting remains pending.

## Resources

| Resource | Phase 5A.5 | Phase 5A.6 |
| --- | ---: | ---: |
| Hybrid arcade VDP1 textures | 450,464 B | 450,464 B |
| Unreserved VDP1 texture headroom | 888 B | 888 B |
| Jo sprite definitions | 226 / 255 | 226 / 255 |
| Extra CRAM banks | 0 | 0 |
| Linked high WRAM headroom below `0x060C0000` | 2,956 B | 1,516 B |
| SCSP contiguous headroom | 3,564 B | 3,564 B |
| Temporary results heap allocation | 0 | 11,276 B including allocator header, terminator and alignment |

The lease adds at most two victory commands. It replaces the normal character draws for those slots. It stores no persistent texture backup.

Use **Manual Saturn playtest build** with branch `feature/arcade-dance-party-phase5a6`, profile `eugene-combat-phase-b` and the full Phase 5A.6 commit in `source_ref`.
