# Phase 1D — Drop Zone-referenced listening build

The playable source commit is `c67d64a97c0a160e556e617fc617d8b07e5a24e6`. It starts from the integrated Dance Metal commit `cf776a6196ce2a85d16b91179630ef1af82bc541`, descended from THE ONE `7df48f615afaa08ecd558727940f467f08970163`. The [Phase 1C audit](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/b877de5a81dc2266ff2e9978c319afaec8c63f25/docs/music-gain-audit-phase1c/README.md) supplies the reference measurements. The [Saturn disc](../../downloads/music-phase1d/saturn-playtest.zip) includes matching BIN/CUE and a build stamp. The [listening ZIP](../../downloads/music-phase1d/listening.zip) includes stereo FLAC comparisons of both mixes and their isolated guitar, bass and drum groups. Each comparison plays before, one second of silence, then after.

## Mix adjustments

The instrument targets come from Drop Zone's actual program-specific note histograms and observed SCSP levels. Lower TL means louder. Changes in dB below are nominal changes at the SCSP attenuation stage, using 0.375 dB per observed TL count. Whole-mix and stem levels are separate measurements.

| Song / instrument | Before → after velocity | Observed TL before → after | Representative level change |
|---|---|---|---:|
| Dance rhythm and mute | 90 → 76; six muted attacks at 57 | 37 → 51; soft mute 69 | −5.25 dB on normal attacks |
| Dance lead | 90 → 76 | 37 + 79 → 51 + 90, parallel | −5.25 dB on primary layer |
| Dance bass | 90 → 76; six attacks at 57 | 27 → 39; soft bass 57 | −4.50 dB on normal attacks |
| Dance kick | 90 → 103/119/127; six attacks at 60 | 39 → 29/35; soft kick 69 | +1.50 to +3.75 dB on normal attacks |
| Dance snare | 90 → 127 with 96 pickups | 41 → 31/41 | Up to +3.75 dB |
| Dance open hat | 90 → 127 | 51 → 41 | +3.75 dB |
| Dance crash | 90 → 127; six attacks at 65 | 55 → 45; soft crash 77 | +3.75 dB on normal attacks |
| Dance Tom 2 and Tom 3 | 90 → 125/126/127 by position and sample | 43 → 33 | +3.75 dB |
| You Win guitars | 93–115 → 65–80, ordered accent contour | 31/35/37/39 → 51/57/59/61/65 | −7.50 dB at the opening |
| You Win bass | 123 → 76 | 27 → 39 | −4.50 dB |
| You Win kick, snare and toms | Existing 123–127 drum accents kept | 29, 31 and 33 retained by instrument | 0 dB |
| You Win crash and china | 127 → 84 | 29 → 45 | −6.00 dB |

The six simultaneous kick/crash entrances use softer attacks for those drums, muted guitar and bass. The first full-reference candidate clipped at one of those entrances when the fixture stacked three ball hits with jump and combat effects. Applying the trim to the shared accent pattern keeps the rest of the drum pulse at the Drop Zone reference. The original Dance Metal export used velocity 90 throughout, so the varied drum values supply accents based on beat position and tom spacing. The You Win guitars retain their accented and softer attacks.

The lead still uses exactly two layers, one primary and one Phase 1B boost layer reading the same PCM. At velocity 76 the observed TL difference is 39 counts, corresponding to approximately +1.48 dB for the nominal in-phase sum over the primary layer alone. The small difference from the original +1.21 dB target follows the driver's velocity/TL quantization, with the approved descriptor retained. The prior pan-80 request still renders centered in these captures. That discrepancy is documented separately so the volume comparison uses the same stereo configuration.

## Native verification

| 44.1 kHz native driver capture | LUFS-I before → after | RMS dBFS before → after | True peak dBTP before → after |
|---|---:|---:|---:|
| Dance Metal, first traversal | −16.8 → −18.7 | −19.44 → −20.52 | −5.5 → −8.1 |
| You Win, TIME UP | −15.6 → −19.5 | −18.85 → −21.51 | −5.6 → −9.3 |
| Dance plus repeated ball, jump and combat effects | −15.7 → −16.7 | −18.64 → −19.28 | −0.9 → −0.1 |

The final stress capture peaked at 31,051 PCM16 with zero rail samples and 15 keyed slots. Dance Metal peaked at nine keyed slots, and You Win at seven. The Bruce and TIME UP fixtures both measured −19.5 LUFS and reproduced the same programmed instrument TL values. The captures use matched-duration windows and preserve their playback levels. The Dance FLAC comparison covers the first 20 seconds, Dance stem comparisons cover seconds 16–21, and You Win comparisons use the full 190-VBlank cue. The [measurement JSON](phase1d-measurements.json) gives sample and true peaks, RMS, integrated and short-term LUFS, clipping counts, per-instrument TL values and correlation checks.

The isolated Yabause fixtures used the production Sega driver, score banks and PCM. They verified the Dance Metal intro, the repeat from measure 3 at the previously observed 40.483-second interval, re-entry with the intro, and both You Win dispatch paths. The full game reached the same SGL boot synchronization stall previously reproduced on THE ONE in the available HLE configuration. Physical Saturn playback and unconstrained full-scene headroom remain playtest items.

`tools/dance-metal/phase1d.py --write` regenerates the two production candidates from the byte-pinned Phase 1B score, original You Win score and approved Drop Zone score. Its validation compares all decoded fields other than velocity. This covers Dance Metal's 1,604 notes and loop, and You Win's 152 BPM, octave-down guitars and all five crash/china onsets and tails. Victory sample descriptors, the lead TON, stock SCSP maps, the driver, SFX, gameplay, and the Drop Zone assets are byte-identical. Both rebalance payloads fit their original 10,308-byte and 2,288-byte allocations. The SCSP contiguous tail remains 1,276 bytes. The native build still links at `0x060BFE84`.

## Manual playtest

Extract the Saturn ZIP and keep the BIN and CUE together. Open the CUE on a Saturn-compatible loader. To build manually, open the [Manual Saturn playtest build workflow](https://github.com/captshred/Mullet-Force-Saturn-Public/actions/workflows/build.yml), choose workflow branch `the-one`, set `profile` to `eugene-combat-phase-b`, and set `source_ref` to `c67d64a97c0a160e556e617fc617d8b07e5a24e6`. The paused Developer Menu offers **Section Select → Dance Floor** and **Bruce**.
