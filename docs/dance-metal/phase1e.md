# Dance Metal Phase 1E — Natural drum sustain

The starting revision is the owner-approved Phase 1D branch tip `1afd4051b1cd61af2ebb2d5b5646b96d127f9b78`, whose playable source is `c67d64a97c0a160e556e617fc617d8b07e5a24e6`. The Phase 1E playable source is `aa706d09f1686bc61d0defbf6975ff5fd5974f5b`.

[Download the native FLAC comparisons](../../downloads/music-phase1e/listening.zip) · [Download the Saturn BIN/CUE](../../downloads/music-phase1e/saturn-playtest.zip) · [Read the measured capture data](phase1e-measurements.json)

Each before/after FLAC plays the approved Phase 1D passage, one second of silence, then the same Phase 1E passage. The fill clips use seconds 11–24 and the loop comparison uses seconds 40–49. The full-mix Phase 1E take includes the first pass and the return to measure 3. The listening files are unnormalized lossless PCM from the native Sega sound driver running in Yabause.

## Cause and correction

The UltraBox export's drum durations survived conversion as 48-tick gates on all 514 drum attacks, about 107 ms nominal. In native Sega SEQ, the gate schedules release. There is no separate MIDI note-off packet in these hits. The bank already has finite, nonlooping waveforms; the short gates and fast release cut them before sample end.

The [Drop Zone importer](../../tools/import-level1-music.py#L112) derives native gates from the PCM frame count and sample rate. Drop Zone can retain two overlapping attacks for some drum parts and also applies score-specific caps. Dance Metal uses the same sample-duration basis with the requested one-hit-per-instrument cap. Each drum instrument has its own fixed sequence lane, so its next attack caps only that instrument's previous gate. Gates can run through the repeat marker. End-of-round transport still stops the Dance Metal sequence before the original You Win handoff.

The generator reads frame count and tuning from the approved resident TON. It uses the nominal sample duration with a 2% plus one-tick gate margin so the driver reaches the natural sample endpoint despite the measured faster playback clock. The samples stay in one-shot mode, so this margin never extends the waveforms. There is no fade, normalization, PCM trim or note added by the generator.

| Drum | Attacks | PCM duration | Phase 1D gate | Phase 1E gates in ticks |
|---|---:|---:|---:|---|
| Kick | 191 | 405.351 ms | 48 | 48, 96, 144, 187 |
| Snare | 118 | 449.977 ms | 48 | 48, 96, 144, 192, 207 |
| Open hi-hat | 174 | 549.977 ms | 48 | 96, 192, 253 |
| Crash | 19 | 800.000 ms | 48 | 96, 144, 367 |
| Tom 2 | 6 | 567.438 ms | 48 | 48, 261 |
| Tom 3 | 6 | 567.438 ms | 48 | 48, 261 |

The first Tom 2 or Tom 3 in each rapid pair retains 48 ticks because the second hit is 48 ticks later. The second hit can use its full 261-tick gate. The last Tom 2 and Tom 3 gates end 117 and 213 score ticks past the loop marker. The drum capture shows them still keyed through the marker and into measure 3, until VBlanks 2911 and 2924 respectively. The first returning kick and crash are keyed at VBlank 2898. The measured repeating interval remains 40.483 seconds in this emulator, with the approved nominal tempo untouched.

## Validation and budgets

| Matched native capture | Phase 1D | Phase 1E |
|---|---:|---:|
| Whole first pass loudness | −18.7 LUFS | −18.5 LUFS |
| Isolated drums loudness | −20.9 LUFS | −20.7 LUFS |
| Peak keyed music voices | 9 | 10 |
| Peak simultaneous keyed drums | 2 | 6 |
| Peak keyed voices under ball, jump and combat stress | 15 | 16 |
| Stress true peak | −0.1 dBTP | −2.1 dBTP |
| Stress PCM16 rail samples | 0 | 0 |

The instrumented emulator recorded all 514 first-pass drum key-ons. The final Tom 2 pair restarted SCSP slot 14 at frames 2871 and 2878, and the final Tom 3 pair restarted slot 15 at frames 2884 and 2890. Each drum sample address had at most one keyed slot at a time during the captured Dance Metal music. The stress fixture exercised ball contacts and other effects with 16 of 32 slots keyed at peak. The remaining slots include capacity for releases, so the keyed count is a snapshot and hardware headroom with unscripted effects still needs playtest. Absolute peak occurred below clipping in both the music and stress recordings. The first-pass loudness rose by **0.2 LU** without a change to any gain setting. The You Win cue matched the reference closely (first-attack-window correlation 0.989, same −19.5 LUFS). The re-entry intro matched the initial Phase 1E intro.

The staged score is still 10,308 bytes at `0x1C580`. No PCM allocation, descriptor or SCSP address changed. The approved 1,276-byte contiguous SCSP tail remains. Build and disc checks verify the staged Phase 1E score and unchanged Phase 1D You Win bytes. The converter independently verifies the complete decoded score, including all velocities, non-drum gates, onsets, pitches, control packets, tempo and loop markers. The full-game Yabause HLE smoke test reached the existing SGL synchronization stall. The captures use an isolated audio fixture with the production transport and sound maps. Physical Saturn playback remains to be confirmed.

To regenerate and verify the staged candidate, run `python3 tools/dance-metal/phase1e.py --write` followed by `python3 tools/dance-metal/phase1e.py`. This preserves the previous phase's artifacts as the regression reference.

## Manual playtest

Extract the BIN/CUE together. The Developer Menu offers **Section Select → Dance Floor**. To reproduce the downloadable disc, open the [Manual Saturn playtest build workflow](https://github.com/captshred/Mullet-Force-Saturn-Public/actions/workflows/build.yml), choose workflow branch `the-one`, profile `eugene-combat-phase-b`, and source ref `aa706d09f1686bc61d0defbf6975ff5fd5974f5b`.
