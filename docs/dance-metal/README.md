# Dance Metal — Saturn audio listening test

Approved source tree `7df48f615afaa08ecd558727940f467f08970163`.

## Arrangement

The UltraBox project specifies 280 BPM in 8/4. The native score uses 96 ticks per quarter. Measures 1–2 play once, and measures 3–26 repeat. The loop markers are at ticks 1,536 and 19,968. The score clock puts the loop entry at 3.429 seconds, the first pass at 44.571 seconds, and a full repeat at 41.143 seconds.

| UltraBox track | Existing Saturn program | Note count |
|---|---|---:|
| 1 | Open guitar, 0 | 430 |
| 2 | Palm-muted guitar, 1 | 108 |
| 3 | Bass, 2 | 344 |
| 4 | Open guitar, 0 | 208 |
| 5 | Kick, snare, open hat, crash and two toms | 514 |

| Kit slot (bottom = 1) | MIDI key | Saturn program | Sample root | Hits |
|---:|---:|---|---:|---:|
| 12 | 54 | Crash, 7 | 49 | 19 |
| 9 | 46 | Open hi-hat, 6 | 46 | 174 |
| 5 | 40 | Snare, 4 | 38 | 118 |
| 4 | 48 | Tom 2, 11 | 47 | 6 |
| 3 | 45 | Tom 3, 12 | 43 | 6 |
| 2 | 41 | Kick, 3 | 36 | 191 |

## Source comparison

The ZIP contained an MP3 reference instead of a WAV. Its container duration was 44.617 seconds. The MIDI and JSON agree on the note counts, all attack and gate times, and all drum positions. The MIDI shifts 15 melodic keys and compensates with pitch bends. The converter checks effective starting pitches against the JSON and maps the exported ±24-semitone bend range to the existing TON's ±12-semitone range. Seven-bit SEQ bends introduce up to 9.375 cents of rounding error.

The production bank retains its original PCM, tuning, envelopes, velocity curves, and attenuation. The score retains every exported note velocity (90), uses the approved channel level/expression (127/127), and plays at the production sequence level (108). Source CC7, pan and 36 lead CC11 changes are replaced by production mix settings, including the lead pan of 80. UltraBox synthesis and its instrument effects remain audible only in the source reference.

## Sound RAM and voices

The score occupies 10,308 bytes. The standalone disc pads it to the approved 59,516-byte sequence region so the production transport and sound map can load it without relocation. The 141,788-byte `STAGE.TON` bank is shared across all nine used programs, including the two open-guitar tracks. Incremental PCM and mapped SCSP RAM are both zero in the harness. The fixed level-one map used by the harness ends at `0x74e38`, with 45,512 bytes to the 512 KiB limit before optional scene-specific allocations. The score also fits the 51,376-byte arcade sequence payload it was compared against.

The score peaks at 7 held notes, or 12 voices with the project's conservative 50 ms release allowance, including the loop transition. These are structural counts for the music. The standalone disc leaves gameplay and its scene-specific effects idle.

## Manual listening

Extract the listening ZIP and keep `dance-metal.bin` and `dance-metal.cue` together. Open the CUE in a Saturn emulator, or load the pair with Saturn-compatible hardware. The title screen starts the track automatically. Listen through the intro and the first return to measure 3. The drum fills on measures 10, 18 and 26 contain Tom 2 followed by Tom 3.

To rebuild the disc on Linux, set up the repo with `bash tools/setup.sh`, install `genisoimage`, and run `bash tools/dance-metal/build-listening-disc.sh`. The matching pair is written under `build/dance-metal/`. Retain the private source files locally if regenerating the SEQ with `python3 tools/dance-metal/convert.py <midi> <json> assets/dance-metal`.

## Listening capture and verification

The FLAC is a lossless 44.1 kHz stereo capture of the test disc running in Yabause libretro (HLE BIOS). The disc used the production SH-2 transport, Sega SDDRV 2.10 and emulated SCSP output. The capture contains the intro, the complete first pass and a complete repeat. The only edit was trimming boot silence and the final capture length.

The native tempo field retains the MIDI export's nearest integer, 214,286 µs per quarter (279.99963 BPM). Yabause's output repeated after 40.483 seconds, equivalent to about 284.56 BPM for the 192-beat loop. The target repeat is 41.143 seconds. Tempo trials showed discrete playback steps, so the delivered SEQ retains the source tempo rather than an emulator-specific correction. Exact 280 BPM on hardware remains unverified. Matching audio sections across the repeat and distinct audio during the opening corroborate the decoded loop markers.

The decoder checked every emitted pitch, gate, velocity, program and loop point against the source mapping. The disc payload readback matched the staged score and the approved TON byte for byte. The repository runtime lock and focused audio/HUD/arcade tests passed. The full gameplay suites require the separately built gameplay disc and its generated assets.
