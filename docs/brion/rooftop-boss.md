# Brion standing hurt • Phase 4B7B

[Three native poses](hurt/Strip.png) · [Heavy stagger](hurt/Hurt.gif) · [Rooftop mockup](hurt/Rooftop.gif)

BI00 supplies every pixel index. Impact tilts the shoulders, stagger compresses the stance, and recovery returns to idle. The boots stay fixed within the sprite. Heavy hits move the whole character back 10.5 pixels. Ordinary, heavy and defeat reactions last 11, 28 and 54 simulation ticks respectively. Defeat leads directly into deployment. The old fall remains in the art archive only.

| Allocation | Previous bytes | Current bytes |
|---|---:|---:|
| Resident BRION.BIN |460216|430704|
| Temporary BRPIN.BIN in same low RAM |123872|112804|
| Pinned VDP1 suffix |121824|110816|
| Total VDP1 including shared prefix, three rotating slots and marker |449216|438208|
| Named low RAM including roof, run cache and slots |737258|707746|

The three pinned hurt poses take 19,104 bytes. They replace 30,112 pinned bytes and five compressed fall poses. 123 entries include 23 pinned poses and effects. The cache has 53,392 bytes free. VDP1 has 20,280 bytes and 87 definitions free (168 of 255 used). Two 20,480-byte scratch pages still share the high RAM world heap. No combat asset reads. No frame reductions to retained attacks or locomotion.

At blackout, drain all eight ports through the section reset. Keep the casino audio lease with automatic song restart disabled. Entrance requests the boot-resident COMBAT/DANCELP.SEQ and DANCELD.TON via the existing Dance Metal transport. The rooftop leases Eugene's ink for the five name glyphs. BI00 pixel (8,17) gives RGB555 0xCA12. Standard HUD upload restores the original tiles and palette on bank retirement.

Reproduce with node tools/brion-hurt.cjs, python3 tools/pack-brion.py and python3 tools/test-brion.py. Use the eugene-combat-phase-b workflow. Verify sound timing, readability and DMA performance on Saturn.

## Double flyby

After the shared hover a single random bit selects smash (24 damage) or two passes (12 each). Each pass locks a living hero's lane before entry. Move in depth to evade. A bat in reach cancels deployment through retraction. Lethal damage takes priority.

Both directions use BV11 with pinned JF00–03 exhaust. The Brion bank, texture slots and definition counts are unchanged. The developer Elevator Lobby warp still requires clearing the room and boarding normally.

### Low pass and bat counter

Both passes travel 576 pixels in 48 moving ticks at 12 px/tick, following 18 hidden ticks. BV11 sits 40 pixels above the lane, with the lowest fist about 5 pixels clear. Contact tops out at 53 pixels. Normal jumps peak near 63 pixels and the player hurtbox starts 4 pixels above the feet. The upper wing is cosmetic. The two outlets use the hover JF00–03 cadence of three ticks per pose, superseding the previous two-tick pulse.

Player contact precedes pass damage. A nonlethal bat counter uses the normal three damage, impact freeze and spark. Pose 20 travels backward at 32 px/tick, holds outside the arena for 19 ticks, then the existing run cycle returns at 4 px/tick. No texture or staging allocation changes. The extra jet needs one additional draw command during a pass.
