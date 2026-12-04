# Audio Optimization Phase B1

B1 starts at `41b1b058a59f0922e4d84361e14367b5141331d7`.
It removes the unused 5,512-byte closed hi-hat waveform and its four-byte
guard from `STAGE.TON`. Program 5 remains an unreachable alias of the
complete program 6 layer, including its sample bounds. All other programs
retain their playback parameters and PCM. Programs 6 onward point to
their relocated samples.

F1 jump uses signed 8-bit PCM at the original 44,100 Hz and 5,732 frames
(129.98 ms at reference pitch). Packing rounds to nearest at unity gain,
preserving the layer timing, pitch metadata and score. The original PCM16
is retained in the baseline commit's `assets/cd/FX.TON`. Peak quantization
error is 125 PCM16 units and RMS level changes by +0.027 dB.

| Allocation | Before | After |
| --- | ---: | ---: |
| FX TON bytes | 134,076 | 128,344 |
| Stage TON bytes | 147,304 | 141,788 |
| Full music SEQ reservation | 59,516 | 59,516 |
| Stage SEQ base | 283,308 | 277,576 |
| Stage TON base | 342,824 | 337,092 |
| Traffic/Bruce TON base | 490,128 | 478,880 |
| Bruce SEQ base | 517,132 | 505,884 |
| Reserved high-water | 517,300 | 506,052 |
| Globally unreserved | 6,988 | 18,236 |

The arcade SEQ slot is an unchanged full-size music reservation. Its
48,200 bytes of current slack remain available for a future composition,
and are outside audio reclamation scope. No SEQ or Level 2 payload changes.

The production regeneration and private-source importer both apply the
same TON repacker. The closed-hat authoring WAV is retained. The standalone
read-only regression is `python3 tools/validate-closed-hat.py`. It checks
the full native songs, retained programs and PCM, Level 2 preservation,
the MAP and reserved high-water. The Noah payload inventory lock has
been regenerated for the exact three altered disc payloads. The total
reclamation is 11,248 bytes, with no alignment loss. Hardware playback
remains pending.

## Phase B2 trim investigation

All candidates contain exact signed-PCM zero frames at their end.
The aligned savings below assume proportional shortening of the PCM
span while retaining each bank's required alignment and guards.

| Program | Zero frames | Aligned potential bytes | Duration removed at reference pitch |
| --- | ---: | ---: | ---: |
| FX 5 jab/bat initiation | 5,396 | 5,396 | 122.36 ms |
| FX 0 nonlethal impact | 2,621 | 2,620 | 118.82 ms |
| FX 1 jump | 776 | 776 | 17.60 ms |
| Stage 4 snare | 526 | 524 | 23.76 ms |
| Stage 10 high tom | 520 | 520 | 47.17 ms |

The total potential is 9,836 bytes, with no B2 savings applied.
FX 5 and FX 0 use independent combat-port logical timers and accepted
stop/restart logic in `combat_update`. Their 28- and 25-tick leases can
remain unchanged independently of PCM size. Jump uses the existing
eight-tick re-trigger counter, which can likewise remain unchanged.
None of these three is the protected Poowah waveform. Stress arbitration
with Poowah and Bruce is still required. The snare and tom rely on their
existing music note gates, envelopes, and the driver's physical allocation.
Those gates must stay exact.

A shortened one-shot LEA can reach its physical end earlier than the
existing gate or software lease. Lease preservation alone therefore
cannot establish matching physical retirement or voice stealing. Compare
each candidate independently with sample onset, key-off, physical slot and
stealing traces, saturated co-op SFX and dense music. If the simple trim
changes the physical lifetime, evaluate a short, all-zero sustain loop
after the unchanged audible attack, governed by the original gate and
release. That needs a guard and its own byte accounting. Accept it only
if the trace preserves the original lifetime and mixer output. Otherwise
retain the original PCM span. No additional safe-to-ship B2 savings are
certified by this static audit.
