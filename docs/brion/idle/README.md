# Brion • Idle breathing approved

Standing B is approved. BR102.TGA remains unchanged. This approved idle uses the same 102 px figure with two clear rows above the crown at rest. The foot anchor is (32,104) on a 64 × 104 canvas. Boots, trousers and belt stay fixed. The retracted pack lifts with the shoulders, the vest expands one pixel and the hands follow the inhale.

[Breathing at 5×](Breathe.gif) · [Rooftop mockup at 2×](Rooftop.gif) · [Unique poses](Frames.png) · [Native transparent strip](Strip.png)

The six indexed TGA poses share B's palette. Timing.json orders eight exposures over 138 ticks at 60 Hz. GIFs are for review only. The rooftop GIF uses one reduced color table. Native PNGs and TGAs are the color references. Reproduce with `node tools/brion-idle.cjs` from repository root.

Six complete textures would use 39,936 VDP1 bytes. The bottom 52 rows are identical, so six 64 × 52 upper pieces and one shared 64 × 52 lower piece would use 23,296 bytes, saving 16,640 bytes for one additional draw per frame. This is a proposal only. No runtime integration or console testing.
