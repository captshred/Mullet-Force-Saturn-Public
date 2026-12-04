# Audio Optimization Phase B2

B2 starts from owner-tested B1 commit `080307f7ecd8efcc472111f09bbdffdf560c6b44`.
It recovers 104 bytes from `FX.TON` by sharing the end of two silent tails with
the leading zeros of the following waveforms. The runtime still sees every
original PCM byte at the same offset from each sample's start. The repacker
keeps all starts four-byte aligned, retains existing padding/guards and
preserves at least four bytes after each affected PCM range.

| Program | Exact zero frames | B1 occupied bytes | B2 occupied bytes | Recovered | Playback bounds and lifecycle evidence |
| --- | ---: | ---: | ---: | ---: | --- |
| FX5 jab/bat | 5,396 | 17,844 | 17,816 | 28 | Same PCM and slot controls, static comparison |
| FX0 nonlethal impact | 2,621 | 8,044 | 8,044 | 0 | Unchanged; following sample has no aligned space beyond the guard |
| FX1 jump PCM8 | 776 | 5,732 | 5,656 | 76 | Same PCM and slot controls, static comparison |
| STAGE4 snare | 526 | 9,928 | 9,928 | 0 | Unchanged; insufficient leading zeros after preserving the six-byte guard |
| STAGE10 high tom | 520 | 6,260 | 6,260 | 0 | Unchanged; following sample starts with signal |

Occupied bytes count each packed allocation once, from the sample start to
the next sample start, including padding. Shared bytes are charged to the
following allocation. Playback lengths, loop mode, LSA, LEA, envelopes, pitch,
volume, key maps and program IDs remain identical. The original source
assets are retained. Production regeneration applies sharing after the B1
PCM8 conversion, using the original samples as inputs. The private music
source importer and Stage TON are unchanged in B2.

## Why the remaining tails stay

The [Yabause SCSP mixer](https://github.com/Yabause/yabause/blob/7e38821dbac265490f115e163c523a939acda759/yabause/src/scsp2.c#L674)
retires a non-looping slot when its address counter exceeds LEA. Shortening
LEA can advance retirement even when the game-side SFX lease or sequencer
gate stays fixed. In the same model, enabling a zero-valued loop changes
that LEA transition from retirement into a wrap and leaves retirement to
the envelope. That can extend slot occupancy past B1. Neither method
establishes equivalent arbitration with B1. The shipped sharing keeps
both the sample data and that hardware-side end condition identical.

The binary checks establish identical playback inputs, including release
and loop settings. Host tests exercise command scheduling and bank
ownership using mocks. Physical slot arbitration under co-op, Poowah, Bruce
overlap, dense drums and repeated jump, punch or bat triggers remains
pending emulator or hardware playtesting on B2.

## SCSP allocation

| Allocation | B1 | B2 |
| --- | ---: | ---: |
| FX TON bytes | 128,344 | 128,240 |
| Stage SEQ start | 277,576 | 277,472 |
| Stage SEQ reservation | 59,516 | 59,516 |
| Stage TON start | 337,092 | 336,988 |
| Traffic/Bruce TON overlay start | 478,880 | 478,776 |
| Bruce SEQ start | 505,884 | 505,780 |
| Reserved high-water | 506,052 | 505,948 |
| Globally unreserved | 18,236 | 18,340 |

Arcade uses the existing Stage SEQ reservation. All sequences, including
their notes, loops, and entry points, are byte-identical to B1. Level 2 is
unchanged.
