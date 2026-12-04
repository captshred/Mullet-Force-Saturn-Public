# Mega Arcade background expansion Phase 2A

This branch starts at `61070daa966fa80470ed91a09b3ec835a27c9c62`.
The original uploads are in the art folder along with the [stitched master](../art/mega-arcade-phase2a/stitched-master.png), [seam detail](../art/mega-arcade-phase2a/seam-detail.png), [Saturn color preview](../art/mega-arcade-phase2a/saturn-panorama.png), and [320 px scrolling preview](../art/mega-arcade-phase2a/320px-scroll.gif).

The original 720 × 240 runtime pixels and palette are retained exactly.
The seam correction removes the 80 px bay from
`427e97cda45bcd86d1e46d4781d9a98bb1edfb1c`. The original purple pillar
marks the join. The complete second section and its lane thresholds slide
80 px left. Every retained source and runtime pixel is preserved.
The 4320 × 720 master converts to 1440 × 240. The playable world spans
X 26–1414, with camera X 0–1120. Existing entry coordinates, encounters,
sprite banks, HUD, and audio configuration are inherited. The artwork and
visual reviews are outside the staged runtime disc.

| Background resource | Expansion |
| --- | ---: |
| Unique indexed 8 × 8 tiles | 5,400 |
| Active palette colors | 255 |
| Tilemap | 192 × 30 entries / 11,520 bytes |
| Maximum adjacent-window cache demand | 1,320 of 1,664 tiles |
| Decompression footprint in existing low work RAM | 345,600 bytes |
| Map, offsets, and reference metadata in existing heap | 25,032 bytes |
| Background disc payload | 305,556 bytes |

The VDP2 cache remains 106,496 bytes. The existing 11,316-byte music
sequence is separate from the background payload and is byte-identical.
The converter takes the previous master and the previous runtime asset
directory with the previous data header saved as `header.h`. It removes
the bay from both representations and repacks the retained indexed tiles.
The palette, cache capacity, and permanent RAM reservations are unchanged.

Native compile, link, staging, staging-mode `make check`, tile and palette
verification, arcade traversal, both combat fixtures, and the 48-swap
mixed bank lifecycle fixture passed. Native tests cover camera progression
and collision constraints. Review the visual transitions and furniture
alignment on Saturn, where the actual scanout and cache timing can be checked.

## Phase 2B combat sandbox

The second-area pool starts when all living players reach X 752 and hands
back to the first area's current wave when a living player backtracks
past X 720. Crossing retires the previous pool and clears its projectiles.
Re-entering the first area starts its interrupted wave from the beginning.
A completed first area stays cleared.
Second-area replacements are spaced by at least 44 simulation ticks.
A rolling 20-spawn sequence yields 13 Roxies and seven Eugenes. Up to three
existing actor slots are used. When the right side has no valid offscreen
space, the scheduler looks to the left inside the second area. Spawn
candidates must clear living players, cans and occupied enemy slots.

Three existing breakable trash cans occupy the rear edges at X 179, 938
and 1154. They use the original damage, knockback, score, and respawn
behavior and leave the traversal plane open. Their existing three damage
textures are loaded with the arcade bank and take 9,216 bytes from the
16,384-byte prop reserve. The mixed arcade totals 418,272 VDP1 bytes and
217 definitions, with 7,168 prop-reserve bytes still available. VDP2
allocation and palette ownership stay the same. The mixed profile
compiles the simulation for size. Check Saturn frame pacing and can
placement during playtesting.

## Phase 2C combat pacing

The main arcade gate sits at world X 694, with a camera maximum of X 400
until the first encounter clears. That keeps the right edge of the viewport
at the art seam. A living player crossing X 720 then starts the extended
arcade encounter. Backtracking preserves that encounter's progress and
suspends new spawns until a living player returns to the second section.
The camera retains the normal arcade bounds after the first gate opens.

Each encounter requires eight solo KOs or fourteen co-op KOs. The live
enemy cap uses the existing two-enemy solo or three-enemy co-op rule and the
outdoor farthest-enemy retirement policy on a controller departure. A P2
join latches the active encounter's co-op quota without resetting its KOs;
the next encounter samples the active ports again. The arcade developer
checkpoint restarts the entry encounter, using the current co-op status.

There are at least 100 simulation ticks between successful entrances. A KO
also starts a 100-tick wait before replenishment. The available quota includes already-defeated foes
and live reservations. Corpses still occupy their slots through cleanup.
The first zone favors Eugene and the second favors Roxie. Each eight-spawn
solo run has five of its favored enemy; each fourteen-spawn co-op run has
nine. On the final KO the main gate releases, or, in the second zone, the
scheduler stops. The normal score and cumulative KO counters still apply.

## Restroom Mullet Juice

The rear cans have moved to world bases (1303, 175) and (1337, 175),
between the restroom doors. The left can always drops Mullet Juice.
The right can drops one only if both player slots are active when it
breaks. Either hero may collect either pickup under the existing 50 HP
healing and collection rules. Both cans stay broken until a new arcade
entry or checkpoint reset.

The arcade bank loads the existing 1,536-byte Mullet Juice sprite once.
The mixed bank now uses 419,808 VDP1 bytes and 218 definitions.
The cans and juice consume 10,752 bytes of the 16 KiB prop reserve, leaving
5,632 reserved bytes and 33,048 bytes outside the reserve.

### Restroom prop visibility

The mixed arcade bank installed all four prop definitions, but the drum and
juice submissions were inside the exterior-only render block. Arcade props
now use the same drum and juice draw helpers once the arcade bank is ready.
The helpers use camera-relative X and the arcade floor lane for Y and depth.
The host lifecycle fixture verifies the three damage definitions, break
effect and juice submissions, and suppresses arcade prop draws during drains.
The mixed bank still uses 419,808 VDP1 bytes and 218 definitions. Emulator
and Saturn scanout remain to be checked.
