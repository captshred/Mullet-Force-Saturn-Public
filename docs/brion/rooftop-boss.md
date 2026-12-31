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

### Low pass and spinning counter

The Rooftop Boss warp enters at the arena boundary and uses the normal fade and approach. Each pass waits 18 hidden ticks, then crosses at 10.2 pixels per tick. The 40-pixel flight pivot and 53-pixel contact ceiling still allow a normal jump. BV11 retains its upper wing outlet. Only the temporary flyby decode masks the baked lower exhaust. JF00–03 pulse every three ticks.

A bat deals three damage before flight contact. A surviving Brion holds pose 20 through hitstop, then rolls 22.5 degrees per tick around its center at 19.2 pixels per tick. After 19 hidden ticks the normal run cycle returns at four pixels per tick. The four-corner VDP1 transform has no persistent angle or extra textures.

### Rooftop sound

The production disc appends the relocated Level 2 WDEATH.TON program 3 and original 12,832 PCM16 samples with guard to BRPIN.BIN. The transient read grows to 138,676 bytes, still below the 430,704-byte stream that replaces it. SCSP bank 2 uses 25,872 of its 27,004 bytes after all previous ports drain. Leaving the roof restores the destination bank. No additional CD requests or combat loads. Direct MIDI on port 7 channel 10 follows visible thrust. The lethal hit stops music port 0 independently so the escape can still use propulsion.
