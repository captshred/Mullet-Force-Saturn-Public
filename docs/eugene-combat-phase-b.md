# Eugene combat playtest

Build from the `feature/eugene-combat-phase-b` workflow ref, with
`profile=eugene-combat-phase-b` and `source_ref` set to the exact feature
commit. The branch starts at THE ONE `361c765a8817215c5cb3bb2f1dcc6d9c678f67e3`.
The two runtime banks were packed from approved private Phase A
`e5e99cafedc33a9fa2151ce28458ed45bbe11c61`. The packer checks every
indexed texel against the aligned rectangles and preserves the source anchors.
It imports 18 character poses and three effects at the approved 78 px scale.

## Encounter and tuning

The temporary encounter runs one Eugene, Eugene plus Roxie, then two Eugenes
plus Roxie. Each wave staggers its entrances from beyond the visible right
edge and waits for corpse cleanup before starting the next wave. Eugene
prefers to fire from an aligned lane, backs away from close players, and
uses lane changes to escape a corner. A committed attack holds his heading
and target. The four-frame walk, 1–2–3–2 idle, and authored attack
anticipations use the shared feet-space rules.

Starting values are 5 HP, 270 normal and 375 retreat subpixels per tick, 9
projectile damage, and 15 sneeze damage. The mix favors flings and depends
on distance and escape room. The two-projectile pool is shared, with at
most one live shot or splat per Eugene. Lane changes and sufficient jump
height avoid the projectile. The projectile deals a single hit and uses no
movement slowdown. Sneeze has a longer interruptible windup, a forward
hitbox, one hit, and recovery. Surviving heavy hits play the stronger
standing hurt pose. Terminal damage uses the full three-frame defeat and
existing scoring, then retires the corpse.

The HUD uses lime EUGENE letters and the existing orange-red health rail.
Temporary audio uses existing release and impact cues. Seven event hooks are
available for dedicated audio, including separate nose-picking, inhale, and
splat events. The existing lethal impact convention applies, with no human
death vocal or change to SCSP allocation.

## Resource measurements

| Allocation | VDP1 texture bytes | Definitions |
| --- | ---: | ---: |
| Street startup | 433,536 | 189 |
| Bruce checkpoint | 456,640 | 172 |
| Roxie suffix | 71,680 | 41 |
| Eugene suffix, including effects | 71,456 | 32 |
| Mixed arcade total | 409,056 | 214 |
| Available after arcade prop texture reserve | 33,048 | 41 before props |

The mixed bank uses 143,136 texture bytes across both suffixes and retains
the full 16,384-byte prop reserve. The 512-byte Eugene palette payload is
separate from the VDP1 allocation. CRAM slot 2 stores Roxie's base palette
and slot 3 stores Eugene's palette while the mixed bank is resident.
Roxie's warm hit-color flash becomes a brief blink in this profile.
The exterior palette restoration runs after the VDP1 drain. The hero
weapon palette and the resident prefix are checked across transitions.
The HUD adds four VDP2 patterns and one separate lime color entry.

The linked high-work-RAM end is `0x060bfd24`, 732 bytes below the existing
`0x060c0000` guard. The mock renderer submitted 13 enemy/effect sprites
with both projectile pools full and three attacking enemies. This count
covers the arcade enemies and their effects. Full-frame commands and frame
pacing still need hardware measurement.

## Local validation

Run the complete source profile with `MF_EUGENE_COMBAT=1`,
`MF_ROXIE_COMBAT=1`, `MF_ARCADE_ENEMY_BANK=1`, `MF_DEV_MODE=1`, and
`MF_LINK_ONLY=1` for native compile, link, and disc staging. Run
`MF_LINK_ONLY=1 make check` against the staged files and `make test` for
the historical regressions. The regular disc checks remain the default
for a packaged build.

The startup audit executes the real loaders against allocation mocks,
including the corrected startup assertion path.
`tools/test-arcade-enemy-bank.py --eugene` measures loaded allocations and
checks mixed rendering, checkpoint transitions, protected handles, and failure
rollback. `tools/test-eugene-combat.py` exercises the mixed waves, solo and
co-op targeting, projectile and sneeze behavior, player attack contact, HUD,
and one terminal KO. The Roxie combat fixture remains available separately.

Hardware review still needs to exercise CD entry and returns, the complete
VDP1 command budget, steady frame pacing, on-screen CRAM colors, audio
balance, and the full solo and co-op encounter with human inputs.
