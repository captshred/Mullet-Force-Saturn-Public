# Brion • Ground run approved

[Isolated run](Run.gif) · [Rooftop tracking mockup](Rooftop.gif) · [Frames](Frames.png) · [Native strip](Strip.png)

The approved 102 px standing palette and revised heavy walk are the starting point. The RUN drawings supply the forward lean, head, folded pack and arm drive. They show one leading leg, so the opposite stride uses articulated legs and a bent arm from the WALK drawings. No ignition or wing deployment.

Twelve poses at four simulation ticks each give a 0.8-second cycle at 60 Hz. Each step has four support poses and two airborne poses. The review speed is 12 pixels per pose, three times the walk speed. The rooftop GIF follows two cycles before resetting. It is a host mockup with a reduced GIF palette.

Run node tools/brion-run.cjs from the root with ImageMagick 7. Pass the private brionfullsprite.png to regenerate the indexed textures. The script checks the palette, edge clearance, support frames and overlapping ground contact in world coordinates.

BN00 through BN11 use 96 × 106 cells with a bottom-center origin of (48,106). The 12 uncropped masters would consume 122,112 VDP1 bytes. They cannot reside with all full walk frames under the current budget. Cropping, shared components or staging will be needed before integration. No runtime changes.
