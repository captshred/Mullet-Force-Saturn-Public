# Stairwell Phase 1E.1

Base branch `feature/stairwell-vertical-combat-phase1e` at `e0229154889a74d67f83a283d01371a98f9f9823`.

## Ratbirds

Hostile Ratbirds steer in world X and depth within the stairwell's connected corridors. They integrate absolute elevation separately, bank through the open ends of the switchbacks, and vary their height as they patrol. The flight hull clears the rendered tread elevations and 34-pixel slabs, with margins at the guardrails. Contact checks use both the airborne hurtbox and a sampled path through the slab volumes. The sprite uses the same projection as collision, with the stairwell's depth keys and a shadow on the underlying walking surface.

| Tuning | Value |
| --- | --- |
| Health and dive damage | 2 HP and 6 player damage |
| Spawn height | 48 px above the local floor |
| Roaming height targets | 46 or 66 px locally, 54 px during transit |
| Roaming speed caps | 2.5 px/tick X, 1.25 px/tick depth, 2.5 px/tick vertical |
| Attack interval | 30–79 simulation ticks before the next eligible windup |
| Windup | 14 ticks, up to 84 px X and 30 px depth from the target on the same segment |
| Committed dive | Up to 26 ticks, with caps of 4.5 px/tick X, 2.25 px/tick depth and 4.75 px/tick vertical |
| Dive aim | Target X/depth at launch, 18 px above their floor plus up to 26 px for an airborne player |
| Retreat | 22 ticks toward a 72 px local altitude, then a new randomized interval |

Targeting uses distance, route separation and a penalty for a player another enemy has already claimed. A blocked, missed or landed dive returns to flight. A melee interruption uses shared stun and knockback before retreat. Torch contact cancels commitment and sends the bird back up. Jab, jump kick, bat and flame use the airborne hurtbox. A terminal hit uses the existing heavy impact on its normal combat port. Ratbirds skip the human vocal request. Ricky retains it.

## Arrivals and completion

Ricky first appears at the upper landing of flight one once a living player reaches X367 on the flight or enters the landing. Each subsequent row admits one enemy after 62–90 simulation ticks, once a slot is free and a living player has reached the listed segment. Progress gates use the highest segment reached. Later arrivals enter near the leading living player, including if the team doubles back. A dying actor keeps its slot until its defeat animation retires. At most three enemies coexist.

| Arrival | Enemy | Earliest segment reached |
| --- | --- | --- |
| 1 | Ricky | Upper approach to flight one |
| 2 | Ratbird | Flight one |
| 3 | Ratbird | First switchback landing |
| 4 | Ricky | First switchback landing |
| 5 | Ratbird | Flight two |
| 6 | Ratbird | Flight two |
| 7 | Ricky | Second switchback landing |
| 8 | Ratbird | Flight three |
| 9 | Ratbird | Flight three |
| 10 | Ricky | Upper connector |
| 11 | Ratbird | Upper connector, co-op |
| 12 | Ratbird | Upper connector, co-op |
| 13 | Ricky | Gallery, co-op |
| 14 | Ratbird | Gallery, co-op |

Solo ends at ten defeats. A second player joining before completion extends the count to fourteen and retains admitted enemies and completed KOs. A disconnect keeps the extended quota. Once the applicable quota is met, the existing door approach displays **STAIRWELL CLEAR**. A checkpoint restart resets the arrival clock, counters and completion state.

## Resource accounting and validation

- VDP1 remains at 412,544 B and 182 texture definitions, with 44,664 B before the Gouraud area. The host scenery sweep peaks at 242 commands. The enemy layer still allows up to three actor draws and three shadows, plus the existing impact draw path.
- Flight records use 24 B total across the existing three enemy slots. Shared arrival and random state adds six bytes, for a 32 B increase after structure padding. These records require no heap allocations.
- The native link ends at `0x060bc1f0`, leaving 15,888 B below the SGL boundary. The combined profile uses Newlib's integer and string formatter for the existing on-screen text. The approved fixed heap, compiler and engine pin are retained.
- SCSP delta is zero samples, banks and sequence ports. A Ratbird defeat requests one heavy impact on the existing per-player combat port, without a vocal-channel request. Drop Zone continues on the existing music port.
- Native link-only and asset staging checks passed. Host checks exercised bidirectional flight, varying elevation, slab clearance, camera independence, co-op targeting, randomized dives, misses, hits and retreat, weapon contact, audio dispatch, first landing spawn, exact quotas, late join, the door, and restart. Existing player moves, arcade score transport and street Ratbirds passed regression checks.
- Flight stays within the connected stairwell lanes. The clearance hull is smaller than the wingspan of the sprite, and contact obstruction uses sampled slab tests. Hardware playtesting remains open for crowded occlusion, flight and encounter pacing, frame cost, and SCSP voice overlap.
