# Level 1 progression P1

The complete Noah Saturn profile enables `MF_LEVEL1_PROGRESSION` in
`make/saturn.mk`. Historical gameplay profiles retain their existing rules.
The existing developer toolkit workflow selects the complete Noah profile.

## Encounter tuning

Edit the ordered `mf_encounters` table in
`src/level1_progression_config.h`. All coordinates are integer world pixels.
The camera limit is the maximum **left edge** while the encounter is locked;
the player limit is the maximum **fighter center**. The cap is derived as
the fighter gate minus 294 pixels. Both sides use the existing 26-pixel
padding on a 320-pixel viewport. While locked, the same visible bounds
constrain walking, knockback, recovery, and enemy placement.

| Encounter | Activation X | Camera limit | Player limit | Restart X | 1P KOs | 2P KOs | Spawn delay (ticks) | Pair chance |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Opening street | 26 | 985 | 1279 | 100 | 6 | 10 | 90–150 | 25% |
| Intersection | 1280 | 1625 | 1919 | 1570 | 7 | 12 | 66–120 | 40% |
| Downhill street | 1920 | 2265 | 2559 | 1950 | 7 | 12 | 45–90 | 50% |
| Garage approach | 2560 | 2616 | 2910 | 2640 | 6 | 10 | 30–66 | 65% |

Each row defines its name, activation, fighter limit, restart,
solo and co-op quotas, spawn delay and jitter, staggered-pair chance, enemy mask, and event
dependency bits. Both Corporate Punk and Ricky are enabled in the initial
rows. The existing class schedule still selects among allowed types. A
paired spawn uses the shared 18–36 tick delay. Placement retries use the
existing 15-tick delay. Counts use player-credited KOs. Vehicle KOs free
slots for replacements. The spawner reserves enough room in the quota for
living enemies and stops when the quota is met. GO appears once dying
enemies retire and any required event finishes. It disappears when a living
fighter enters the next row or Bruce takes over.

Keep the rows in increasing activation order. The opening row starts at
`MF_WORLD_LEFT`. A locked fighter limit must precede the next activation
and be reachable inside the capped viewport. The configuration test checks
camera ordering, fighting space, restart bounds and event placement. The
developer-section tests also exercise the preset positions. When changing
boundaries, update the expected rows and quotas in
`tests/level1_progression_test.c` and run `make test`.

The vehicle trigger stays at X2240. The row covering it must use
`MF_ENCOUNTER_WAIT_VEHICLE` and restart at or before the trigger. Reaching
the downhill quota before the ambush leaves the gate locked until the car
passes are complete. The garage gate opens after six solo or ten co-op credited KOs and
retirement of all street enemies. After GO, the Bruce bank handoff waits for
a lead fighter at X3002, the shared camera at X2860 or farther right, and
all living fighters inside X2866–3174. The existing bank drain and audio
handoff then run before the entrance. Bruce launches from X3244 and lands
at X3040 over 48 ticks, with the unchanged 78-pixel apex. The camera holds
the reveal through the jump, then uses X2840 as its arena floor. At the
final camera cap of X2880, the front boundary projects to screen X294
with the standard 26-pixel sprite padding.

## Checkpoints and developer controls

The first living fighter to reach the next activation after a clear advances
the encounter. The existing camera tether continues to control visibility
for both players, and the existing floor milestones still govern
backtracking. A second player joining raises an uncleared encounter to its co-op quota
without changing its KO count. The HUD uses the new quota immediately.
Knockdown and disconnect leave that encounter's quota in place. Once GO
appears, its completed quota is frozen. The next encounter, Restart, and
Section Select choose their quota from the active player configuration.
After a disconnect, excess living enemies retire without KO credit on the
next advancing gameplay tick. Already dying enemies finish normally.

Section Select retains its existing landmarks. Opening and ION select the
opening encounter. Intersection selects the intersection. Downhill and
Vehicle select the downhill encounter. Garage selects the garage approach.
Bruce selects fighter X3002 and camera X2860 with the garage marked
complete. The apron remains a defeated-Bruce fixture.

Restart during an ordinary encounter uses the row's restart X and resets
that local fight, including the downhill ambush when replaying the downhill
checkpoint. Boss and apron Restart still use the developer section fixtures.
The pause-only Level 2 skip is unchanged. There is no persistent save state.

GO uses the existing text layer. The approved indexed parking crop replaces
the corresponding pixels in the production panorama. The existing tile
packer regenerates IXPACK, IXOFF and IXMAP. The disc validator pins the
updated payloads and retains the original filename, directory and boot
checks. The packed background gains one sector. VDP1, VDP2 and SCSP
allocations are unchanged.


## Walkable depth

The rear boundary is configured by the ordered control points in
`mf_world_rear_y()` in `src/world_config.h`. X is a world pixel and Y is
the simulation lane depth. The game interpolates in fixed point between
points and extends the end values outside the table.

| World X | Rear lane Y |
| ---: | ---: |
| 2400 and earlier | 168 |
| 2480 | 174 |
| 2560 and later | 183 |

The foreground lane stays at Y229. The parking lot and Bruce arena have
46 pixels of walkable depth, down from 61 (24.6%). With the road's 128-pixel
drop at the lot, the rear limit projects to panorama Y311.
The [annotated panorama](level1-variable-walkable-depth.png) shows the
change. The boundary constrains ground contacts; sprite tops, altitude and
the entrance arc use their existing rules.

## Bruce victory

Tune the sequence in `src/bruce_victory_config.h`. After Bruce's existing
defeat animation, the game requests a one-shot music handoff and holds
the scene for 180 simulation ticks. The music transport stops the boss
song on control 0 and continues to service the existing defeat SFX. The
victory song is disabled until an owner-supplied cue is available. The
hold state is the point to use a cue completion signal in the future.

Surviving heroes walk at 390/256 pixels per tick toward X3098 and the
normal rear lane at Y183. A hero reaching that lane continues horizontally.
Co-op destinations are 20 pixels apart, in the heroes' starting left-to-right
order. The 30-tick fade starts at lead X3060 once all surviving heroes reach
the rear lane and are within 24 pixels of their X marks. The sequence ends on the arcade interior card with
the Level 1 game state retained. Pause and the developer toolkit remain
available, and Restart replays the Bruce checkpoint.
