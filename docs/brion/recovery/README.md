# Brion • Landing and recovery approved

[Full rooftop sequence](Sequence.gif) · [Recovery](Recovery.gif) · [Rooftop mockup](Rooftop.gif) · [Contact sheet](Frames.png) · [Native strip](Strip.png) · [Measurements](Measurements.txt)

Brion plants his boots under him after the dive, uses a short jet burst to rise, then drops into a crouch and straightens with the wings locked. The 12 poses take 62 ticks at 60 Hz. The first matches BK11. Four new push-off frames use impact and launch artwork. Seven launch poses supply the descent and landing with the original exhaust and dust cells. The final sprite matches BD11 after transparent padding. The full sequence holds the impact pose across the join.

Run node tools/brion-recovery.cjs from the root with ImageMagick 7 and DejaVu Sans. The checks cover the impact and deployment handoffs, reused textures, palette, lossless crop compression and slot limit. Measurements list pose, aligned width, height, VDP1 bytes, independent raw DEFLATE size and reuse.

The four new crops occupy 61,632 bytes combined, peaking at 17,088 in one 20,480-byte slot. Their 25,753 compressed bytes replace the 60,000 allowance in the impact projection, leaving 130,127 bytes of 484,096. The 353,969-byte single-load estimate assumes reverse deployment for retraction and launch reuse for escape. Future art, decoder performance and two-player timing still need validation. No runtime changes.
