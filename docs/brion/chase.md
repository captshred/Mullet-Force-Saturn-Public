# Phase 4C2 playtest

Use the combined Eugene combat developer profile. In Section Select choose
BRION CHASE CINEMATIC, or beat Brion from ROOFTOP BOSS. The existing direct
Level 2 shortcut bypasses the chase. Either pad can press A to finish typing,
A again to advance or Start to skip. The existing wingsuit stage initializes
its own score, lives and weapons with the active co-op flag.

Level 2 has a single start position. P1 Start freezes the stage and opens
the shared developer menu. Use Restart Section to reload Wingsuit Assault,
or Section Select for a Level 1 destination, the chase or Level 2. Free Camera
temporarily pans the view while simulation stays frozen. Refill Lives restores
three lives per active player. God Mode protects both players. Returning to
Level 1 reinstalls the stage banks using the original VDP2 reservations.

## Editing

Edit assets/chase/sequence.json. At 60 Hz the five durations are 300, 210,
150, 150 and 210 ticks. Camera keys are [tick, x, y] screen offsets. Each line
has a string, top Y and style. Pace counts ticks per character. Optional cue
and cue_tick select a resident sound sequence and its onset. No voice samples
are loaded. Target 2 uses the existing wingsuit loader, currently the only
destination. For another destination add a dispatcher case at the handoff.

Keep the untouched PNG masters and MP3 outside the public tree. The source is
105eb0b06f2aea7ac836684ccdb0d1f1054dfcce, downloads/Funk-Blast-Score-Recap.mp3.
Run python3 tools/pack-chase.py /path/to/extracted/images /path/to/track.mp3
with Pillow and ffmpeg, then python3 tools/test-chase.py. Commit the packed
asset with the JSON. The build uses the packed asset directly.

## Ownership

After the rooftop fade, retire enemy and parallax resources, stop stage audio
and hide scrolling planes. Load COMBAT/CHASE.BIN once into 0x00240000 up to
0x00300000 exclusive. The 774978 bytes include a 2048-byte big-endian directory,
2560 bytes of RGB555 palettes, 384000 bytes of images, 11520 bytes of glyphs
and 374850 bytes of 22050 Hz mono signed PCM. This leaves 11454 bytes in that
range. The existing file reader uses temporary heap space (~64 KiB).
PCM streams from memory via the existing SGL channel 0 mechanism.

Five direct RGB555 frames alone would require 768000 bytes. Five indexed
320x240 VDP1 plates with individual palettes and 30 glyphs fit 395520 of
457208 texture bytes and 35 of 255 definitions. This permits integer camera
offsets and timed layers without rebuilding the VDP2 map. Each shot has
251 image indices plus transparency and font reservations. The last two
shots center the top 184 rows without changing scale. The sequence driver
draws visible layers from the directory each tick. Timed sprite entries can
share texture IDs. Additional layer sizes would need packer and loader support.

At skip or completion stop PCM and drain the display before handing ownership
to Level 2. Its VDP1, sound driver and palette initialization overlap the
cinematic resources, so defer loading until blackout. Check the linked __bend
against 0x060c0000 on each build.
