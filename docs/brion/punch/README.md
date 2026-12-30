# Brion • Heavy punch review

[Isolated punch](Punch.gif) · [Rooftop mockup](Rooftop.gif) · [Frames](Frames.png) · [Native strip](Strip.png)

The two PUNCH drawings supply the guard and cross. Brion shifts his weight on planted boots, holds the windup and drives the near fist forward with the pack folded. The 1.31 s preview includes 0.55 s at guard. The rooftop is a host mockup with GIF color reduction.

Run node tools/brion-punch.cjs with ImageMagick 7 from the repository root to check the approved palette, edge clearance and ground contact and regenerate previews. Pass the private brionfullsprite.png to repack.

BP00–07 are 120 × 106 indexed masters anchored at (48,106). Each occupies 12,720 pixel bytes or 12,736 with 32-byte alignment. Stage or crop frames before integration to avoid reserving 101,888 VDP1 bytes for one attack. No runtime allocation or gameplay changes.
