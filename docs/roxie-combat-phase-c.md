# Roxie Combat Phase C

The optional `roxie-combat-phase-c` manual profile starts at approved Phase B
commit `593fc16f1dadfa95985943d66a18fba81e551505`. The source textures, 87 px
scale, palette, anchors and VDP1 allocation come from that commit.

The arcade starts with one Roxie and introduces two after her defeat animation.
Each wave starts on the offscreen right apron and skates in after the entrance
fade. The two-Roxie wave staggers the second entry by 14 simulation ticks.
Target selection and attacks begin after each actor is inside the visible
viewport and legal world bounds. They use the existing enemy slots and
share one texture bank. They select from
living players through the existing distance and lane-weighted targeting,
hold their heading through attacks, and get staggered initial and recovery
delays. The fixture leaves exterior quotas, gate logic and music ownership
alone. Developer checkpoint loads still use the Phase B area-bank transitions.

## Provisional combat tuning

- Health is 8 HP, rounding 125% of Trevor's 6 up to a whole hit point.
- Skate and charge speeds are 450 and 660 subpixels per tick, with an
  acceleration cap of 54. Expected ground movement uses the arcade lane and
  rear furniture boundary.
- Rolling kick deals 12 damage. The attack can land once in active ticks 7–15
  after its windup, followed by skating recovery. Flying kick deals 18 damage
  during ticks 5–16 of its parabolic arc and recovers on landing. The opening
  attack is normally gum. The eight-opportunity rotation gives gum four
  slots, rolling kick three and flying kick one. A rolling kick fills a
  cooldown gap while retaining gum as the next preferred move.
- Gum inflates over a 32-tick windup using existing bubble poses. A successful
  shot starts a 112-tick per-actor cooldown. Gum does 6 damage. It travels in its launch lane with a 55-tick lifetime. A
  contact leaves a 14-tick splat and slows movement by 40% for up to 90 live
  simulation ticks. An active slowdown keeps its original end time. Punch
  and jump inputs continue to use the shared controller.
- Punch, jump kick, bat and torch damage use the shared hit paths. Heavy
  hits show knockdown and get-up. KOs use the shared score and cumulative
  counter. Per-player enemy HUD labels use five spare VDP2 glyphs, the
  existing pink color and the standard orange-red health rail.
- `roxie_events` exposes skate, roll, flight, gum launch/impact, hurt and
  defeat events. A KO uses the existing lethal connect, which selects the
  cross and jump-kick impact on the player combat port. The separate human
  death voice event is suppressed for Roxie. This profile adds no samples
  or SCSP reservations.

## Resource and verification notes

- The approved bank still uses **71,680 bytes and 41 sprite definitions**.
  Arcade total is **337,600 bytes and 182 definitions** with this bank active.
  Street boot uses **433,536 bytes and 189 definitions**.
- Eugene's 71,680-byte reserve and the 16,384-byte prop reserve leave
  **32,824 bytes** of VDP1 headroom. No live-fight path allocates or loads
  textures.
- The projectile pool is two fixed entries (24 bytes in the host test).
  The scripted encounter adds at most eight Roxie-specific VDP1 draw
  submissions (three strips per actor and one strip per gum or splat).
  The unchanged three-slot capacity bounds a future third actor to 11 such
  submissions. The simulation uses bounded loops over the three enemy slots,
  two players and two projectiles. Those are code bounds with hardware
  frame time still to be measured.
- Five HUD glyphs populate 320 bytes of already reserved VDP2 pattern space.
  Existing CRAM palette size and VDP1 definitions are unaffected.
- Linked high work RAM use is documented in the handoff with the measured linker
  symbol. Hardware and in-game balance review still need to cover timing,
  live Arcade entry and returns, solo/co-op encounters, and displayed HUD
  and face/color behavior.

Use branch `feature/roxie-combat-phase-c`, profile `roxie-combat-phase-c`
and the exact handoff SHA as the manual workflow's `source_ref`.
