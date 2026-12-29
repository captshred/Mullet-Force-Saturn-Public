# Midnight Rooftop • Phase 4B6

Base `the-one` at `b4d109ebdf14843884216b7146e784613293c373`. The Secret Casino remains the checkpoint. Clear its 14 opponents, enter the curtain, clear six Vics and board the elevator with all living players.

![Decoded 720 × 240 rooftop panorama](Roof.png)

Roof.png is decoded from the Saturn background, without sprites or HUD. The private source is roof.png from roof.zip, SHA-256 `f990c54fa6d3f68181c25b34e7f370764497221b13d4cc5ffb401361bf9c1212`. Run `python3 tools/pack-rooftop.py /path/to/roof.png` to regenerate. A single full-frame 2172 × 724 to 720 × 240 conversion maintains the 3:1 ratio. The shared casino quantizer chooses one RGB555 palette for the complete frame.

## Arrival and exploration

The final black frame holds while COMBAT/ROOF.BIN loads. The existing room loader seeds NBG1 at camera zero and installs the palette before display resumes. A 54-tick fade-in precedes input. Buck starts at (140,198) solo. Co-op feet start at (118,198) and (162,214). The camera travels from 0 to 400 and back. Feet stay between x 26 and 694 and at or above y 229. Rear limits follow the elevator building at y 186, the central parapet at 168 and equipment at 182, with short ramps between them.

The rooftop shares the casino's resident actor bank and checkpoint. Both spawn schedulers, the casino door trigger and the lift trigger are disabled. There is no completion timer. The existing casino/penthouse playback of Level 1 song zero continues without a new cue or bank swap. The bell remains a one-shot on the penthouse side.

## Saturn budget and checks

- ROOF.BIN uses 173,312 bytes in the existing 482,432-byte casino staging area. It holds a 512-byte palette with index zero reserved and 2,700 row-major 8 × 8 cells.
- NBG1 reuses 1,664 slots (106,496 bytes), the two-page map and 255 opaque CRAM entries. The host round trip measured 1,320 pinned cells and at most ten tile uploads per one-pixel step.
- VDP1 retains the casino bank (436,480 bytes, 182 definitions). The roof adds no sprite textures, sound banks or audio files.
- The hybrid combat fixture covers solo and co-op ascent, fade, state carry, free traversal, attacks, jumps, pause and idle time. The intersection cache fixture compares every visible tile word against ROOF.BIN at every camera offset both ways, then reloads the casino. The disc check decodes the packed frame against Roof.png.

Use the Manual Saturn playtest build workflow from `feature/phase4b6-midnight-rooftop`, select `eugene-combat-phase-b` and enter the full reviewed SHA in source_ref. Visual timing, audio and controller feel need emulator or console review.
