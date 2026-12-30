# Brion • Heavy punch review

[Isolated punch](Punch.gif) · [Rooftop mockup](Rooftop.gif) · [Frames](Frames.png) · [Native strip](Strip.png)

The front shoulder drives a two-joint punch with fixed segment lengths. The rear fist guards the cheek, following the torso and tucking inward during extension. The 1.29 s loop includes 0.48 s of guard. The rooftop is a host mockup with GIF color reduction.

Run node tools/brion-punch.cjs with ImageMagick 7 from the repository root to check the approved palette, edge clearance and ground contact and regenerate previews. Pass the private brionfullsprite.png to repack.

BP00–11 are 120 × 106 indexed masters anchored at (48,106). Each occupies 12,720 pixel bytes or 12,736 with 32-byte alignment. Stage or crop frames before integration to avoid reserving 152,832 VDP1 bytes for one attack. No runtime allocation or gameplay changes.
