# Brion • Heavy walk approved

[Walk loop](Walk.gif) · [Rooftop tracking mockup](Rooftop.gif) · [Pose sheet](Frames.png) · [Native strip](Strip.png)

This follows the approved 102 px standing B and idle. The owner's four WALK drawings in brionfullsprite.png show the same leading leg. The conversion uses the four torso and arm poses, with articulated thigh, cuff and boot pieces from the sheet for the missing stride and passing poses. The retracted backpack follows the torso. The walk uses the sheet's side view of the hardware. The standing and idle pixels are unchanged.

BW00 through BW11 use the BR102 palette. Each 88 × 106 cell anchors at (44,106). Each pose holds six ticks at 60 Hz. The 1.2-second cycle advances 72 world pixels with two foot plants. The rooftop mockup tracks three cycles before resetting the shot. The shadow is separate. GIF color is reduced for preview. No gameplay or console integration.

Run node tools/brion-walk.cjs from the repository root with ImageMagick 7. Supply the original private sheet path as an argument to regenerate the TGAs. Checks cover palette equality, edge clearance and ground contact across each six-frame step.

Full frames would cost 12 × 9,344 = 112,128 aligned VDP1 bytes. These are review masters. Before integration, split repeated upper bodies from legs and measure cropped parts against the complete animation budget.
