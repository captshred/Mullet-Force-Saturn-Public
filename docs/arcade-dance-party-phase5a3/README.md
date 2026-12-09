# DANCE PARTY! playtest

The round waits for any living player to reach world **X1846**, the integer midpoint of the relocated deck at X1740–1953. The **DANCE FLOOR** developer destination still starts Buck at X1480 and Chuck at X1504. The approach stays playable. At the trigger, the **DANCE PARTY!** title flashes for 120 simulation ticks. Players and combat freeze while the DJ lighting and animation continue. The title uses the existing untextured VDP1 primitive with four RGB555 colors. No additional atlas or palette is loaded.

The 60-second timer and first toss start after the intro. At zero, the three-slot pool is cleared and **TIME UP!** appears. Final individual scores stay on the HUD under the players' life and fuel displays. Misses have no score penalty. Round results have no target threshold. The camera and route to the stairwell remain open.

## Toss and hit tuning

Coordinates and velocities use 1/16-pixel steps. The y axis increases downward.

| Parameter | Value |
| --- | --- |
| Spawn interval | 40–75 simulation ticks, deterministic. A full pool delays a toss without advancing the random sequence. |
| Spawn X | 113–120 pixels on either side of X1846, with at most two consecutive launches from one side |
| Spawn Y | 188–195 px, projected against the playable Y216 lane |
| Initial horizontal velocity | 42–57 subpixels/tick inward |
| Initial vertical velocity | −88 to −103 subpixels/tick |
| Gravity | +3 subpixels/tick² |
| Ground melee return | ±68 horizontal, −80 vertical subpixels/tick |
| Jump-kick return | ±104 horizontal, −108 vertical subpixels/tick |
| Draw size and target | 24×24 sprite, 28×28 effective hitbox with a 28-pixel depth lane |

A hit adds 100 points to the attacker and redirects the ball. A per-ball, per-player bit prevents another award during that player's uninterrupted active attack window. It clears when that player's attack becomes inactive. Either player can hit the ball again. On a same-tick tie, Buck wins and both contacts are consumed for their respective attack windows. Balls stay interactive until they land, leave the room's padded X bounds, or the round ends.

Use **Restart Section** from the Developer Menu to replay the same opening and toss sequence. **Level Skip** remains the route to Wingsuit Assault.

## Validation and resources

The targeted host fixtures cover the center gate, either-player trigger, freeze and lighting clock, timed start, both toss sides, spawn bounds and full-pool deferral, collision tolerance, Buck–Chuck–Buck exchanges, held attacks, deterministic ties, separate scores, pause, round expiry and restart. The existing arcade, Hybrid and Eugene tests cover the surrounding game flow.

The four 24×24 ball poses still share one 1,184-byte VDP1 allocation and one RGB555 lookup table. VDP1 remains at 450,464 B used with **888 B unreserved**, and 226/255 sprite definitions are in use. Arcade SCSP contiguous headroom is **10,664 B**. No additional textures, animation poses, palettes, audio samples or stage assets are included.

## Review

[Approach and introduction](intro.png) · [Two-player HUD](coop.png) · [Round ending](time-up.png) · [Gameplay GIF](dance-party.gif) · [Validation results](validation.md)
