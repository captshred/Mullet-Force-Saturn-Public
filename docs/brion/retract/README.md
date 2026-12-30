# Brion • Mechanical wing retraction provisionally approved

Deferred polish requested by the owner. Check the apparent size difference between the folded deployment stance and standing B. Both original sprites remain unchanged.

[Retraction](Retract.gif) · [Rooftop](Rooftop.gif) · [Recovery through idle](Sequence.gif) · [Frames](Frames.png) · [Native strip](Strip.png) · [Timing](Timing.json)

The twelve approved deployment textures run from BD11 to BD00 with a new 60-tick cadence. The panels lift clear, swing inward and slow as the rails dock. BR11 matches BD11 exactly after padding. The rooftop mockup keeps camera 400, root 205 and ground 210. The final switch to existing idle narrows the stance in one step. No new transition artwork.

No additional textures or sprite definitions. Reuse the deployment body and overlays, peaking at 9,792 and 10,624 bytes respectively. The largest unsplit crop is 20,416 bytes. The projected preload remains 353,969 of 484,096 bytes with timing metadata inside the existing directory allowance. No runtime changes or hardware validation.

Run node tools/brion-retract.cjs from the root with ImageMagick 7 and DejaVu Sans. The native strip is in playback order. Individual indexed masters and PNGs remain in the deploy directory.
