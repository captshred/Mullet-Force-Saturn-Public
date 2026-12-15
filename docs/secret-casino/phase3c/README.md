# Secret Casino · Hank & Vic

[Saturn BIN/CUE](saturn-playtest.zip) · [Gameplay, 29 seconds](encounter.mp4)

Extract the archive, keep the BIN beside the CUE and open the CUE. Press Start at the gallery and title. Pause and choose **Section Select → Secret Casino**. Move left toward the bar. Press Start on port 2 to join during play.

| Empty entrance | First Hank | Vic winds up |
|---|---|---|
| ![Slots](entrance.png) | ![Opening](opening.png) | ![Windup](mixed.png) |
| [Kick](kick.png) | [Beer Smash contact](shatter.png) | [Intact mug on miss](miss.png) |
| ![Kick](kick.png) | ![Splash](shatter.png) | ![Miss](miss.png) |
| [Two Vics](coop.png) | [Two Hanks](volley.png) | [Vic down](down.png) |
| ![Co-op](coop.png) | ![Two photos](volley.png) | ![Defeat](down.png) |

[Ten KOs at the bar](complete.png)

## Combat

Each entry rolls five Hanks and five Vics once. Hank walks in from the left first. No run of identical enemies exceeds two. Camera progress queues encounters. Dying enemies hold their slots. Solo permits two opponents and co-op permits three. Losing P2 blocks new arrivals until space opens.

Hank retains 10 HP, 65 ticks of cooldown and 20 ticks of aim. Vic has 6 HP and moves 25% faster on both axes. His 8 HP kick uses 6/9/6/9 ticks with contact only on extension. Beer Smash uses 15/6/6 ticks followed by 15 ticks in recovery. The mug deals 14 HP once at impact. The kick has twice the selection weight where both attacks qualify. A miss preserves the mug. A hit shows glass, splash and flash and uses the existing world destruction impact as a temporary glass sound. No dedicated glass sample was available. Vic returns with a fresh mug. Hurt lasts six ticks. Fatal hits go directly from hit to land to down.

## Saturn allocation

| Casino VDP1 residency | Bytes |
|---|---:|
| Shared assets | 265,920 |
| Pickups | 4,608 |
| Hank | 77,920 |
| Vic standing | 3,936 |
| Vic walking | 17,920 |
| Vic attacks and effects | 54,432 |
| Vic hit, land and down | 11,744 |
| **Total** | **436,480** |
| **Free below the 457,208-byte Gouraud limit** | **20,728** |

The allocator test counted 182 of 255 sprite definitions across 48 casino bank swaps. Each type shares one resident set. Vic uses 88,032 bytes including aligned hurt textures of 56×89, 80×51 and 88×30. Hank keeps CRAM bank 3. Vic borrows bank 5 in the casino. The burn palette is restored on exit. No additional SCSP sample or CRAM bank is required.

The linked high WRAM end is 0x060bf3e0, leaving 3,104 bytes below 0x060c0000, down 2,352 bytes from Phase 2D. Low WRAM has a 25,294-byte gap. The casino panorama occupies 346,112 of 657,408 reserved overlay bytes. The balance is area-specific. Combat uses fixed slot state with no per-attack heap allocation. Three simultaneous smash contacts would require at most three bodies, three shadows and nine effect sprites in addition to the players and scene. Each Hank can have one independent photo. This is a conservative draw bound. Peak stack, heap, VDP1 draw time and hardware frame pacing remain unmeasured.

## Validation

Yabause libretro HLE ran the native disc with scripted controller inputs and read-only state tracing. Solo and co-op both reached the bar, earned 2,500 points for ten KOs and returned to the entrance without another spawn. Separate runs covered Section Select, restart, three different orders, mid-fight join, two Vics, overlapping photographs, kicks, both smash outcomes and both deaths. No missing textures or progression stalls were observed. The silent 320×240 video samples every other emulator frame across three runs.

The full make test suite, including historical audio regressions, passed. The final hybrid profile and disc checks also passed. Host tests covered 512 seeds with 42 distinct orders, player departure, attack interruption, evasion, independent simultaneous contacts, bank cycling and palette restoration. Hardware review should focus on co-op frame pacing, audio overlap, repeated room changes and combat balance.

## Rebuild

Use **Manual Saturn playtest build** from branch `the-one` with profile `eugene-combat-phase-b` and source_ref `e507c948407194dc5a117c8cb42b66b984b50cd9`. This is the playable commit embedded in the disc.

ZIP SHA-256 `c94cdcd5bc774ad21278189685eb1b395f5f232bab5db8bba906b1615fd7d572`.
