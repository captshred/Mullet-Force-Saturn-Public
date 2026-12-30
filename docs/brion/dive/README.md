# Brion • High-speed dive approved

[Isolated](Dive.gif) · [Rooftop mockup](Rooftop.gif) · [Numbered poses](Frames.png) · [Native strip](Strip.png) · [Measurements](Measurements.txt)

The opening three poses reuse BH00–02 and the existing separate jets. Four DIVE ATTACK drawings from the private brionfullsprite.png supply nine pitched flight poses. They retain the artist's angled exhaust within each texture. No wing or limb deformation. The 208 × 144 masters use the standing palette. The 58-tick preview includes anticipation and an 18-tick attack burst. The rooftop trajectory ends at (234,174) with the last opaque row at 209, immediately above ground 210. The loop resets before impact.

Run node tools/brion-dive.cjs with ImageMagick 7 and DejaVu Sans. Pass the private sheet to repack. Otherwise it reads the indexed TGAs. Measurements list pose, aligned width, height, aligned bytes, independent raw DEFLATE bytes, and inclusive X and Y bounds. The tool checks palette, lossless decode, slot size and viewport clearance.

Nine new crops total 126,304 bytes aligned to 32. Peak new pose 17,088 fits the proposed 20,480-byte slot. At three ticks per pose, plan for up to 341,760 bytes/s of changes with prefetch. Reuse hover without duplicate storage. 60,799 compressed bytes replace the 60,000 estimate, projecting 408,139 of 484,096 bytes and 75,957 remaining. This still forecasts 24 impact and landing poses. Real decoder speed, multiplayer contention and console performance remain unverified. No runtime changes.
