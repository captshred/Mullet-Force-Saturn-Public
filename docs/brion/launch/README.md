# Brion • Jetpack ignition and launch approved

[Launch](Launch.gif) · [Rooftop mockup](Rooftop.gif) · [Poses](Frames.png) · [Native strip](Strip.png) · [Costs](Measurements.txt)

BD11 is the exact first pose with ten transparent rows added below. The locked assembly stays rigid as the legs compress, extend and tuck. Both boots stay at ground level through the push. Twelve unique indexed poses use 208 × 120 cells with root (104,110). The GIFs include position updates between airborne poses, separate paired flames, floor smoke and a ground shadow. The preview resets after ascent. Hover and escape are future groups. The timing is 59 ticks at 60 Hz.

Run node tools/brion-launch.cjs from the project root with ImageMagick 7 and DejaVu Sans. Measurements list pose, aligned lower width, height, aligned bytes and independent compressed bytes. The tool verifies the deployment handoff, contact line, palette, unique poses and lossless reassembly.

The common upper costs 10,304 aligned VDP1 bytes. The twelve lower panels total 47,040 with a 4,512 peak. Together they need at most 14,816 in one 20,480-byte slot. The four 16 × 32 jets and four 32 × 32 smoke textures use the existing 6,144-byte reservation. Both engines reuse the same textures. The proposed VDP1 ceiling remains 453,632 bytes and 173 definitions.

The host raw DEFLATE test includes 5,799 bytes for an independent copy of the locked upper and 23,258 for the legs. Replacing the 60,000 forecast with 29,057 projects 447,464 of 484,096 low-RAM bytes, leaving 36,632. This assumes the [single-load plan](../deploy/README.md), including 48 remaining flight poses at 5,000 bytes each. Only the separate panels need decoding, never the full master. Reuse launch for escape where appropriate. Performance and decoder fit are unverified on hardware. No runtime changes.
