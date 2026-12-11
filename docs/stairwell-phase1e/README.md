# Stairwell Phase 1E

Starting point `be325447071e90f758d8e80f6513b62190be9e63`, the approved Phase 1D.2 structural build.

Buck and Chuck use the shared player combat tick, including punches and combo timing, jumps, jump kicks, bat gestures, torch fuel, knockback, recovery, hitstop and the existing sound routes. A motion adapter applies X and depth displacement within the connected stair surfaces. Ground elevation remains separate from the jump arc. Attacks compare world X, depth and absolute height, including contacts across a connected landing seam. The camera and player animation paths remain shared with the approved stairwell.

Drop Zone resumes after You Win as before and stays on its existing SEQ port through the live fade, bank fence and stairwell combat. Graphics ownership changes independently of the sound driver. A direct Toolkit warp can load and start the arcade score separately.

## Enemies and progression

| Enemy | Tuning and behavior |
| --- | --- |
| Ricky | Existing 6 HP, 12-damage melee and original jab/chain states, timing, poses and damage reactions. Pursuit is 240 fixed-point units per tick along connected surfaces. |
| Hostile Ratbird | 2 HP, 6 lunge damage, 440 fixed-point units of movement per tick, 30-pixel approach range, 10-tick telegraph, four active ticks and 18-tick recovery. Uses the existing flap, dive, hit and splat artwork. |

Both enemies navigate the flight-to-landing route in either direction. Attacks require local ground-height proximity and view margins in addition to the attack-box overlap. The stairwell uses normal shared enemy slots, with a maximum of two in solo and three in co-op. Environmental street Ratbirds retain their original behavior and don't contribute to the quota.

| Wave | Solo | Co-op |
| --- | --- | --- |
| Lower flight | Ricky + Ratbird | Ricky + two Ratbirds |
| Middle flight | Two Ratbirds | Three Ratbirds |
| Upper flight | Ricky + Ratbird | Ricky + two Ratbirds |

The HUD shows progress toward 6 or 9 KOs. A join before the first wave selects the co-op quota. Once the first wave spawns, the quota is fixed so a late join or disconnect cannot strand progression. Terminal defeats count once. Waves stay cleared on backtracking. Taking the unlocked door approach displays **STAIRWELL CLEAR** within the current scene. Restart resets the lock, encounters and KO count.

## Budget

- The fenced handoff releases the arcade graphics suffix. The stairwell uses the existing exterior prefix of 294,400 B / 152 definitions, including the original 2,368 B / 6-definition Ratbird allocation. Ricky adds 106,112 B / 23 definitions. The unchanged stairwell materials add 12,032 B / 7 definitions.
- The resulting VDP1 allocation is **412,544 B / 182 definitions**. It leaves 44,664 B below the existing Gouraud start. The increase over Phase 1D.2 is 134,592 B and 34 definitions. Multiple actors share the loaded art. They reuse existing enemy records and add three 6-byte stair positions, plus completion counters and impact coordinates.
- The host scenery sweep still peaks at **242 VDP1 commands**. Three enemies add at most three sprite commands and three shadows, plus the shared impact path. The approved 160 Gouraud tables, VDP2 wall allocation and CRAM ownership remain in place.
- The native link ends at `0x060bf834`, leaving **1,996 B** below the SGL boundary. The combined profile uses size optimization for the street and animation-preview modules. No new SCSP banks, samples or sequence ports are allocated. Concurrent score and SFX voice behavior still needs hardware measurement.

## Validation and limits

Link-only native build, staged asset verification, and host checks for both players' attack paths, vertical separation and adjoining-surface contact, two-way pursuit, enemy attack damage, terminal KO counting, join, restart, the door gate and the resumed Drop Zone sequencer. Bank, Dance Party, arcade, and environmental Ratbird regressions use the existing fixtures.

Ricky uses his grounded jab and chain repertoire in this room. The street long-jump attack route is disabled on stairs. Enemy attack eligibility uses world-space and viewport guards. Hardware occlusion and mixed-draw frame cost remain open for owner playtesting.
