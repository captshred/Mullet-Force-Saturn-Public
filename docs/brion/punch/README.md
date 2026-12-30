# Brion heavy punch • Six-pose approved

[Frames](Frames.png) · [Transparent strip](Strip.png) · [Punch](Punch.gif) · [Idle transition](IdlePunch.gif) · [320 × 240 rooftop mockup](Rooftop.gif)

The private 2172 × 724 brionpunch.png supplies every pose. All windows use the same 479 × 445 to 112 × 104 conversion. Ready measures 102 pixels. Each master uses the BR102 palette and anchor (48,104) with transparent index zero. The shadow is separate. The stance widens relative to idle, and the feet spread during impact as drawn. Recovery stands three pixels shorter than ready. Replacing either pose with idle would lose the artist's low front hand and stance. Keep all six textures.

| Pose | 60 Hz ticks | Tight pixels | Width aligned to 8 | Bytes aligned to 32 |
|---|---:|---:|---:|---:|
| Ready | 6 | 69 × 102 | 72 × 102 | 7,360 |
| Windup | 14 | 75 × 98 | 80 × 98 | 7,840 |
| Rotation | 3 | 69 × 96 | 72 × 96 | 6,912 |
| Extension | 5 | 93 × 96 | 96 × 96 | 9,216 |
| Retraction | 4 | 77 × 96 | 80 × 96 | 7,680 |
| Recovery | 10 | 70 × 99 | 72 × 99 | 7,136 |

Six sprite definitions, 42 ticks (0.70 s). GIF delays round cumulative time to centiseconds. Cropped VDP1 payload at one byte per pixel is 46,144 bytes versus 106,496 cropped at a000f16, saving 60,352 bytes (56.7%). Full masters cost 69,888 versus 152,832 bytes, saving 82,944 (54.3%). Figures exclude the shared palette, shadow, file headers and CPU metadata. No runtime allocations or hardware tests.

Run node tools/brion-punch.cjs from the project root with ImageMagick 7 and DejaVu Sans. Supply the private sheet path to rebuild indexed masters. Without it the tool measures the TGAs and regenerates previews. Native PNGs preserve palette colors and binary transparency. GIFs use reduced display palettes.
