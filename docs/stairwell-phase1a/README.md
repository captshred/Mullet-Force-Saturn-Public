# Stairwell Phase 1A

[Saturn BIN/CUE playtest](saturn-playtest.zip) · [Rear-boundary before](rear-before.png) · [Rear-boundary after](rear-after.png) · [Entrance bounds](entrance.png)

[Yabause solo transition with audio](solo-transition.mp4) · [Yabause Chuck-led co-op transition with audio](coop-transition.mp4)

The room's old feet boundary was Y172, directly under the two stage faces at Y159–165 and Y166–171. The new feet boundary is Y185. The 13-pixel difference is approximately two visible step faces. The committed Buck and Chuck idle reference assets are both 88 pixels high. The movement clamp uses their ground contact independently of sprite height, pose and airborne displacement. The foreground remains Y229. A 32-pixel ramp starts at the X1440 Dance Floor seam so players walking at the old rear boundary can follow the new limit into the room.

The entrance art occupies X2105–2156, Y101–163. The reachable trigger spans X2105–2134 and Y185–194 at floor level. Either living player can enter after the final results tick releases. The existing Phase 1E transport keeps that tick held until You Win stops and the driver accepts the Drop Zone restart. Walking along the front edge never enters the trigger.

The full-screen Saturn color offset fades over 24 VBlanks on each side. The room changes at black after the reused audio reset has submitted stops, waited the existing three-VBlank guard, and observed stopped sequence ports. The temporary room uses two flat VDP1 quads and existing character sprites and HUD. The live transition carries the current gameplay state forward, including health, fuel and score, and clears transient combat poses. The Stairwell checkpoint restarts the room. Explicit Toolkit selection can revisit the existing Arcade and Dance Floor checkpoints.

## Resource report

| Resource | Phase 1A accounting |
| --- | --- |
| VDP1 | Two textureless room commands. The bank fixture reports 450,464 resident texture bytes and 226 definitions in the arcade profile. The existing 1,280-byte Gouraud reservation leaves 888 bytes before the texture ceiling. |
| VDP2 and CRAM | No new allocations. The resident arcade NBG1 cache holds 1,664 cells (106,496 bytes). The previous production trace peaks at 1,350 lookahead cells, leaving 314 cache slots. The existing tile/map ownership and palettes are retained. |
| Work RAM | The candidate links to `__bend=0x060bfae4`, 1,308 bytes below the `0x060c0000` SGL boundary. The installed arcade resource audit reported 291,012 bytes of low-WRAM slack. Phase 1A retains the arcade cache and requests no room heap allocation. |
| SCSP | No new sound RAM allocation. The approved Phase 1E map retains its contiguous 1,276-byte tail. Phase 1A drains the existing transport and keeps the temporary room silent. |

Phase 1B can use the black frame as an ownership boundary. Stop submissions from the arcade renderer, wait for prior VDP1 scan-out and DMA to finish, and restore any open Roxie victory texture lease. Then use the existing enemy-bank retirement path and invalidate bank-dependent IDs before writing to the freed space. Release the VDP2 stream through its owner after the layer stops sampling its pages, then assign room maps, cache and palette ownership. Only replace SCSP bank ranges after sequence stop acknowledgement and direct MIDI note release. Re-measure the VDP1 span, VDP2 cycle patterns, actual heap high-water mark, and release-phase SCSP voices before budgeting textured stairs. Phase 1A leaves these allocations resident for checkpoint re-entry.

## Validation

- The pinned SH-2 toolchain built the complete Eugene/Hybrid and Dev Toolkit profile. `make check`, `make test`, the hybrid gameplay and bank suites, and the Phase 1E score validator passed. The asset tree is byte-identical to THE ONE. `music.o` uses size optimization for the complete arcade profile so the linked image stays inside the SGL memory boundary.
- The host fixtures checked the ramp and rear clamp in jump, attack and knockback states. They exercised the disabled trigger during TIME UP, the foreground miss, Buck-led and Chuck-led transitions, movement and combat input lock, persistent health/score and co-op participation, room bounds, and restart. The existing Arcade and Dance Floor checkpoint regressions passed.
- Controller-driven Yabause libretro 0.9.15 HLE captures ran both matching discs for the rear-boundary comparison. The candidate videos show the end of the round, Drop Zone resumption, free movement, the doorway transition, and movement after both fade directions. A separate capture selected Stairwell directly from the street Developer Menu and used Restart Section after moving away from the spawn.
- In the co-op emulator capture, the resumed PCM matched the initial Drop Zone passage with 0.987 normalized waveform correlation over 40 frames. Stereo output was zero from capture frame 6689 through 7119 in co-op and from 6894 through 7119 in solo. The videos include those emulator audio tracks. Driver stop acknowledgement and zero output were verified. Physical Saturn video timing and SCSP slot release remain unverified.

## Native source and manual build

- Feature branch `feature/stairwell-entry-transition-phase1a`
- Definitive THE ONE base `1059ddcdce59474b931e3437e16fb252821cbc8c`
- Playtest source `2c5c9b70e5770c54a87308d76755a61a0fc852b9`
- Manual workflow branch `the-one`, profile `eugene-combat-phase-b`, and `source_ref` set to the playtest source SHA above.

Extract the ZIP and open `mullet-force.cue` with the matching BIN beside it. To reach the event quickly, use **Pause → Section Select → Dance Floor**, then walk right to the stage. The **Stairwell** checkpoint is available in the same menu.
