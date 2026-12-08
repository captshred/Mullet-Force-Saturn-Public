# Audio Corrections Phase 1C

Parent `77aefa39d4e0d54c5374559f11f8374ad0aaf48f`.

## GLUG and residency

The supplied `Glug.wav` is unsigned stereo PCM8 at 44,100 Hz with
42,899 frames (0.97277 s). The runtime tone uses signed mono PCM8 at
Bruce's verified native ratio of `44100 / 2^2.5` Hz (about 7,795.85 Hz).
Anti-aliasing polyphase resampling produces 7,584 frames (0.97282 s)
without trim, fade, added gain, dynamics processing, clip, or pitch
change. Output peak is 125 of 127. Tone TL 0, velocity 127 and the shared
dry-effects control volume 105 remain as in Phase 1B. Both pickup
channels retain the existing gain, timing and event routing.

`CHUG.TON` is the existing runtime filename for the GLUG payload.
Bank 4 begins at `0x07B85C` and ends at `0x07D658` exclusive
(7,676 B). The shared bank 2 at `0x074E38` continues to hold one of
vehicle, Bruce or arcade vocals, using Phase 1B's loading and release
guards. Effects and driver regions remain as in the Phase 1B map.
The sequence area is still `0x043BE0–0x05245C` exclusive. It holds
either the unchanged 59,516-byte street file, the 2,148-byte victory
payload, or the 51,376-byte arcade sequence. Stage instruments remain
at `0x05245C–0x074E38` exclusive.

| Section | Simultaneous payload and system reservations |
| --- | ---: |
| Street | 505,160 B |
| Bruce fight | 513,624 B |
| Victory jingle | 456,256 B |
| Arcade | 493,996 B |

Highest allocated address `0x07D658` exclusive. Tail headroom is
10,664 B, 1,896 B more than Phase 1B. Linked high WRAM ends at
`0x060BF334`, 3,276 B below SGL. The linked headroom is unchanged.
The preloaded CPU-side jingle payload grows by 116 B.

## Victory guitar balance

| Setting | 1A | 1B | 1C |
| --- | ---: | ---: | ---: |
| Guitar CC7 | 127 | 78 | 127 |
| Rhythm CC7 | 127 | 120 | 127 |
| Sequence master | 108 | 100 | 108 |
| Guitar tone TL | 0 | 0 | 5 on jingle-only descriptor |

The Phase 1B score still contains both guitar parts with their original
notes, velocities and instrument selection. It applies both channel and
control attenuation; the pinned driver audit identifies separate control
gain and channel application. Host inspection cannot isolate how much of
the reported near-inaudibility came from the effective gain curve or
the hardware mix. Both controls are restored to their Phase 1A values.

A 100-byte jingle-only tone descriptor is mapped as bank 5 at
`0x0443E0` inside the victory sequence reservation. It copies the
approved program 0 tables and envelope, resolves to the same resident
guitar waveform at `0x052688`, and adds five SCSP TL steps. This is
nominally −1.875 dB, or 80.58% amplitude, versus the requested −1.94 dB.
It does not depend on assuming linear CC7 or velocity. Only the two
guitar parts select bank 5 (with GTR2 using two native channels). The
actual PCM and original tone are read-only. The alias is installed only
after the boss sequence stops, and later scores never select bank 5.
The note allocator audit confirms separate channel contexts and
free-slot-first behavior but does not synthesize the jingle.

The cue retains 156 BPM (384,615 µs per quarter note), 3.07692 s
duration, and bass range 24–37 after the original 36–49 part's octave
transposition. The existing 30-VBlank silence and 185-VBlank completion
floor remain in place.

## Drop Zone and Dance Floor

The arcade intro starts at original measure 114, adjusted measure 113.
At the native 480 PPQN clock the entrance is original tick 216,480,
or tick 214,560 with the original 1,920-tick first measure removed.
The first pass plays 63,360 ticks (48.292728 s). The native loop marker
then begins original measure 2 (adjusted measure 1), and each repeat
runs 277,920 ticks (211.829466 s). The last marker is at combined tick
341,280. The sequence uses the existing two-tempo-entry intro/loop
layout used by Bruce's entrance so repeat passes do not reload audio.
The existing street stream already preserves the measure 2 setup
and omits original measure 1. Both the original arcade-tail events
and the complete subsequent street-stream events compare exactly.
Pause and checkpoint dispatch are unchanged.

The 128 × 48 RGB555 floor texels are byte-identical to Phase 3A.
Its Gouraud tables use neutral color so the floor retains that palette
over the full light cycle. The later ceiling texels and light tables,
wall payload, projected geometry and camera are unchanged.
VDP1 usage remains 444,384 B and 220 definitions, with peak added command
counts of 24 default and 42 high detail.

The staged payload checks, host audio and arcade suites, native ELF link,
and byte/event comparisons passed. Confirm driver playback of the
descriptor alias, GLUG clarity, the actual audible guitar balance,
and the Drop Zone end-to-loop seam on Saturn hardware.

## Approved 152 BPM follow-up

The victory cue now runs at 152 BPM (394,737 µs per quarter note, 3.158 s
and a 190-VBlank completion floor). Both guitar parts are lowered 12
semitones. The five original cymbal onsets are retained, with gates long
enough to play their entire one-shot samples. Four dedicated sequence
lanes let cymbals ring over the other drums. The victory-only descriptor
aliases the existing guitar, crash and china PCM. Crash and china use
TL 2, the closest nominal hardware step to 90% of the full-gain cymbals
in the preceding preview. The guitar remains TL 5. The shared music
bank and Drop Zone are unchanged.

GLUG is peak-scaled to signed PCM8 magnitude 127 without clipping.
This is about +0.11 dB from Phase 1C, since the earlier PCM was already
near full scale. Sample count, playback rate, bank size and pickup
routing stay the same. The jingle upload fits in the existing SCSP
sequence region and the CPU preload grows by 140 bytes.
