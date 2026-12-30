# Brion • Hover approved

[Hover](Hover.gif) · [Rooftop mockup](Rooftop.gif) · [Launch into hover](Transition.gif) · [Poses](Frames.png) · [Transparent strip](Strip.png) · [Costs](Measurements.txt)

BH00 is byte-identical to approved BL11. The locked wings and torso stay rigid while the legs trail the thrust cycle. Twelve distinct indexed poses hold for six ticks each at 60 Hz. The root moves from 86 to 74 pixels above ground and back in 1.2 seconds. Jets and position update every two ticks. The combined preview restarts at ignition. Rooftop and Hover loop continuously.

Each 208 × 120 master uses the (104,110) launch anchor and BR102 palette. Jet textures JF02 and JF03 and the shadow are separate. Run node tools/brion-hover.cjs from the repository root with Node and ImageMagick 7 with DejaVu Sans. Checks cover the launch match, upper layer, palette, distinct poses, lossless lower reconstruction and loop height.

Measurements list pose, aligned lower width, height, aligned bytes and raw DEFLATE bytes. Twelve lower panels total 39,104 bytes. The shared upper plus largest lower requires 10,304 + 3,552 = 13,856 VDP1 bytes in a 20,480-byte slot. Reuse the launch upper, first pose and exhaust. Eleven additional compressed panels total 19,876 bytes. Replacing the 60,000 hover allowance in the 447,464 launch projection gives 407,340 of 484,096 low-RAM bytes, leaving 76,756. This includes estimates for 36 more flight poses for dive, impact and landing. The single-load plan still requires target decoder and multiplayer timing validation. No runtime changes.
