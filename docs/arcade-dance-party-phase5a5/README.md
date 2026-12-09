# Dance Party Phase 5A.5

Starting commit `77b75c4cdf4e540a3aaac0e115ee39406ad470b4`. The playable build trims the existing contact sound and locks the camera and player movement after the Dance Floor transition. The victory sprites are ready for review.

## Victory artwork and memory

[Buck](buck-victory.png) · [Chuck](chuck-victory.png) · [Native comparison](native-comparison.png) · [4× comparison](comparison-4x.png)

Both previews are 64 × 88, with bottom row 87 aligned to the native idle foot line. The converter removes the edge-connected black backdrop before alpha-aware resizing, thresholds the resampled alpha to a hard pixel edge, and maps each opaque pixel to the nearest RGB555 entry of the existing gallery character palette. Index zero is transparent. Buck uses 169 opaque palette entries, with 3,481 transparent pixels. Chuck uses 205 opaque palette entries, with 3,349 transparent pixels. No new CRAM banks are allocated. The private master stays external. To regenerate the reviews, run `python3 docs/arcade-dance-party-phase5a5/convert-victory.py /path/to/approved.png`.

| Victory texture option | Buck | Chuck | Co-op total |
| --- | ---: | ---: | ---: |
| 8bpp indexed, 32-byte alignment | 5,632 B | 5,632 B | 11,264 B |
| 4bpp plus separate 32-byte lookup, capacity estimate | 2,848 B | 2,848 B | 5,696 B |

The permanent unreserved texture budget is 888 B. Even a single 4bpp pose would exceed it and would require reducing the art to 15 opaque palette entries. Existing movement, attack, hurt and recovery poses occupy the shared player prefix and still serve the current live results scene. The arcade suffix holds the boss textures, props and the active hybrid renderer's textures and effects together. Today's allocator retires the suffix as a unit behind a VDP1 fence at section boundaries. Checkpoint and warp paths may reuse the resident arcade suffix, so an in-place overwrite of a boss slot without an explicit ownership and restore path could corrupt a return to arcade combat.

A future results overlay could lease a dedicated reclaimable region of boss texture VRAM after fencing prior draw commands. It would need a verified reload before the same-bank combat checkpoint path can reuse those textures. A results draw would start for each active, living player at the timer-zero edge, independent of score, keep each final score visible, and release the pose when the results presentation ends. The Phase 5A.5 playtest build uses the existing TIME UP presentation while the converted sprites await a safe runtime allocation.

## Contact sound

[PCM8 waveform](contact-waveform.png) · [Contact and matched Yabause control](contact-yabause.png) · [Sample audit](audio.json)

The old 11,025 Hz mono PCM8 sample contains a quiet lead-in near 3,000 samples. The first 2,978 samples peak at 5/127 and have RMS 1.65 PCM counts. The edit starts at zero crossing 2,978, removing 270.11 ms. All 7,005 remaining samples are byte-identical, including the audible attack and decay. The sample remains 11,025 Hz signed mono PCM8 with extrema −120/+127, runs for 0.6354 s, and occupies 7,100 B including the 88-byte descriptor, four zero guard bytes and alignment padding. Regenerate the tone, header and audit with `python3 docs/arcade-dance-party-phase5a5/trim-contact.py`.

A valid scored collision increments the contact event on its simulation tick. The main loop submits it to the ball-audio dispatcher before the same callback's music update. A free SCSP voice can submit bank, program and note-on during that update. Rejected commands retry. A saturated burst can retire only the oldest ball voice and retains the three-VBlank release guard. Channels 5–7 of the dry FX port remain reserved for ball contact, with arcade music, enemy vocals and chug on their original paths.

Controller-only Yabause contact and no-contact replays matched the new waveform at frame 3121.0 (normalized correlation 0.869). The old waveform also starts at frame 3121.0 in the equivalent Phase 5A.4 replay. The revised attack is audible in the same VBlank as the matched playback start, within one frame of the first visible 100-point score at frame 3122. Audio is dispatched from the scored contact in the same simulation update. The measured reduction comes from the sample lead-in, and the original dispatch cadence remains in use.

## Camera and restart

[Yabause left stop and resumed rightward scroll](camera-lock-yabause.png)

Image 2 ends at world X1439. NBG1 samples `camera - 1` at native screen X0 and the VDP1 room starts at screen `1440 - camera + 1`. At camera X1441 the full viewport starts at world X1440. On natural entry, the existing camera must reach that position with all living players at X1467 or farther, consistent with the existing 26-pixel feet tether. The camera floor then stays at X1441. Normal movement uses the live camera tether, and recovery respects the committed feet floor. The free camera also respects the floor. The earlier arcade stress encounter cannot be invoked from the locked room because its debug spawn would place players and the camera back in Image 2.

The DANCE FLOOR warp commits the boundary immediately and retains Buck at X1480 and Chuck at X1504. Natural arrival selects DANCE FLOOR as the restart section once committed. Earlier arcade play retains its prior checkpoint and camera. The far-right camera limit remains X1840.

## Hardware resources

| Resource | Phase 5A.4 | Phase 5A.5 |
| --- | ---: | ---: |
| Hybrid arcade VDP1 textures used | 450,464 B | 450,464 B |
| Unreserved VDP1 texture headroom | 888 B | 888 B |
| Jo texture definitions used / total | 226 / 255 | 226 / 255 |
| Linked high WRAM below the `0x060C0000` limit | 3,052 B free | 2,956 B free |
| SCSP allocation high-water mark | 523,700 B | 520,724 B |
| Contiguous free SCSP tail | 588 B | 3,564 B |

The native linker places `__bend` at `0x060BF474`, using 96 additional bytes of linked high WRAM. The sound crop recovers 2,976 B of contiguous SCSP memory.

## Validation

- The native SH-2 build produced a matching ISO/BIN/CUE. The root directory still locates `0.BIN` at LBA 40. The boot verifier byte-compares it against the native link and checks record order, extent bounds, GFS lookup and staged asset bytes.
- `make check`, `make test`, staged-payload validation, boot-layout fixtures, and the Eugene, Roxie and Hybrid suites. The Hybrid suite exercised 48 bank swaps and confirmed the unchanged texture and definition totals.
- The camera fixture walked Buck through the natural seam and back to the committed floor, kept Image 2 available with a living trailing co-op player, committed after both moved forward, stopped reverse movement at the boundary, and checked recovery and natural-entry restart section selection. Existing warp tests exercised direct solo and co-op spawn, restart, reverse movement and the unchanged far-right limit.
- Yabause v0.9.15 (HLE BIOS) booted the native disc and exercised direct warp, a held-left stop, resumed rightward scrolling, the intro and a scored contact. Natural and co-op transition coverage is through host fixtures. Physical Saturn testing remains pending.

Use **Manual Saturn playtest build**, branch `feature/arcade-dance-party-phase5a5`, profile `eugene-combat-phase-b`. Put the full Phase 5A.5 feature commit SHA in `source_ref`.
