# Victory theme guitar playback repair

Starting SHA `1dabb19f62af0001ebd7167dae661450f3547bd9`. Both victory triggers use the original approved **You Win** score.

## Before and after

These lossless, unnormalized 44.1 kHz stereo clips are from native Saturn discs running in Yabause 0.9.15. Each clip covers the complete 190-VBlank cue window.

| Trigger | Phase 5A.7 | Repaired |
| --- | --- | --- |
| Bruce defeat | [Before](bruce-before.flac) | [After](bruce-after.flac) |
| Dance Party TIME UP | [Before](dance-party-before.flac) | [After](dance-party-after.flac) |

[Guitar event trace](guitar-events.tsv) · [SCSP capture audit](scsp-audit.json) · [Audit script](audit-captures.py)

## Root cause

Phase 5A.7 moved bank 5's three victory tone descriptors from SCSP `0x44420` to `0x7FA54`, while their sample start offsets still assumed the old base. The driver adds the selected tone bank base to each sample offset. As a result, guitar slot SA reached `0x8DCBC`, which Yabause's 512 KiB sound RAM mapped to `0x0DCBC`. The capture found all 10,937 words of the sampled range at that address were zero. The intended guitar PCM was already resident at `0x52688`. The two cymbal aliases were also displaced. The ordinary bass and drums selected bank 1 and retained their valid sample addresses.

The wrong guitar SA was present in both Phase 5A.7 victory runs. A separate native Phase 5A.6 Bruce replay used the correct sample address in all 335 keyed guitar slot-frames. This establishes the regression in the tested emulator builds. Physical testing of the earlier build was outside this run.

## Correction

- `src/music.c` maps bank 5 to `0x50490`, immediately after `ARCADE.SEQ` and below `STAGE.TON`. In `mf_music_set_arcade`, `upload_win_tone` installs the descriptors after Arcade SEQ is staged and before its music starts. In `win_service`, it installs them after Bruce's music stops and before his victory cue. The arcade finale's saved control-0 sequence remains resident throughout.
- `tools/pack-bruce-victory-chug.py` generates the three offsets from that shared base. Seven bytes change in `YOUWIN.SEQ`, all in the three sample addresses. The first 2,112 bytes, including the full sequence and padding, are byte-identical.
- The disc validator pins the approved musical byte stream and verifies each alias resolves to the correct resident sample. The Bruce transport mock checks the DMA source, destination, length and stopped-music precondition.

The corrected physical addresses are guitar `0x52688`, crash `0x63618` and ride `0x6BFF0`. The guitar sample is the original open guitar, with 10,937 signed 16-bit frames and loop start 4,344. The notes remain MIDI 50–69 after the approved octave transposition. GTR1 issues 18 notes and GTR2 issues 19 across its two channels. Gates range from 117 to 1,200 sequencer ticks. The original 152 BPM, velocities, bends, loop flags, envelopes, pan and approved attenuation are preserved.

## Emulator verification

The fixture used the Developer Toolkit to reach Bruce and Dance Floor. It ran the street and Bruce music handoff, then set Bruce to one HP and set up a player hit. The real combat code defeated Bruce and ran the victory cue and arcade handoff. The Dance Party fixture let the scene play and then seeded scores and the last timer tick. It exercised solo, mixed co-op outcomes, a tie, and a subsequent round after Restart Section. These are accelerated fixtures, with ordinary Saturn audio dispatch and rendering.

For each trigger, the before-and-after guitar traces have identical keyed slots on every sampled frame. Over the entire cue, **331 Dance Party** and **335 Bruce** keyed guitar slot-frames match byte for byte for all captured registers after the sample address, including pitch, loop, envelope and level. Both tracks are present from the opening notes. The before trace shows the same pitch and gates, so octave conversion, note-off duration, envelopes and voice stealing did not account for the silence. A raw SCSP RAM dump verifies that the corrected guitar bytes match the resident `STAGE.TON` PCM.

The five cymbal notes retain their onsets at source ticks 4, 480, 965, 1,200 and 2,280. The corrected SCSP trace contains all five key-ons, with normal VBlank sampling variation between triggers. PCM is audible through the original decays in the captures, and capture peaks remain below full scale. After Dance Party the arcade track aligns with the uninterrupted baseline shifted by 197 VBlanks. Three PCM windows give correlations of 0.9655, 0.9673 and 0.9706, matching the Phase 5A.7 resume measurement.

The CSV-style event trace and JSON audit can be regenerated using `audit-captures.py` with the Yabause fixture output root. The script expects 32 SCSP slots × 12 little-endian words per VBlank and the emulator RAM snapshot in native word order.

## Resources and checks

The descriptor window reuses space already owned by the larger street sequence. It does not grow SCSP allocation. No PCM assets change.

| Headroom | Phase 5A.7 | Phase 5A.8 |
| --- | ---: | ---: |
| VDP1 texture | 888 B | 888 B |
| Sprite definitions | 29 | 29 |
| Linked high WRAM | 956 B | 892 B |
| SCSP contiguous tail | 1,276 B | 1,276 B |

Native ISO/BIN/CUE, `make check`, `make test`, staged payloads, ISO boot placement, Hybrid/Eugene/Roxie, Bruce audio, and arcade sound regressions passed. Linked end is `0x060BFC84`. The arcade and Bruce captures verify the driver behavior in Yabause. Owner listening on physical Saturn remains pending.
