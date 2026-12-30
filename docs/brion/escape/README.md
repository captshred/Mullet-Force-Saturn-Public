# Brion • Rooftop escape approved

[Launch through escape](Sequence.gif) · [Isolated](Escape.gif) · [Rooftop](Rooftop.gif) · [Twelve checkpoints](Frames.png) · [Native escape artwork](Strip.png) · [Measurements](Measurements.txt)

The sequence reuses the approved launch and four hover poses. The first hover texture matches BL11. Four new indexed distance poses use the original escape drawings and their angled exhaust. The flight path scales each rigid silhouette uniformly as Brion accelerates past the moon. The rooftop holds empty before looping. The isolated proof keeps the receding sprite centered. No pursuit or Level 2 logic.

Run node tools/brion-escape.cjs from the root with ImageMagick 7 and DejaVu Sans. Supply the private brionfullsprite.png path to repack the four textures. The tool checks palette equality, the launch handoff, compressed round trips and slot fit. Measurements list width rounded to eight, height, bytes rounded to 32 and independent raw DEFLATE bytes.

Four new crops cost 35,456 bytes total and peak at 16,992 in a 20,480-byte slot. The previous budget assumed complete escape reuse. Adding 16,556 compressed bytes gives 370,525 of 484,096 projected single-load bytes, leaving 113,571. The smoke, vertical jets and shadow already exist. Slot count stays unchanged. No runtime or hardware validation.
