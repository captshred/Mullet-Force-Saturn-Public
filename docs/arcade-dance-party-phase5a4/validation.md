# Phase 5A.4 validation

| Check | Result |
| --- | --- |
| Full native Saturn ISO/BIN/CUE and `make check` | Passed. `0.BIN` resolves through ISO9660 at LBA 40. |
| Staged payload, boot image and variable-extent regression | Passed. The only new staged file is `COMBAT/BALLHIT.TON`. |
| Hybrid VDP1 lifecycle and Eugene regressions | Passed, including fully offscreen render culling and the existing three-sprite allocation. |
| Offscreen trajectory matrix | Each of five camera positions from X1536 to X1840 ran 256 deterministic tosses. All originated outside the viewport, entered, and passed through the practical attack band while the camera moved. An intentionally stranded ball exercised the 100-tick failsafe. |
| Ball audio scheduling | Passed isolated channel selection, overlapping starts, replacement of only the oldest contact voice, pause and restart drain. Collision regressions verified held attacks, separate hits from each hero and one event on a same-tick tie. |
| PCM8 and SCSP | The disc validator checks the exact TON digest, mono PCM8 descriptor, 11,025 Hz octave mapping, extrema, sample bounds, silent guard/alignment and non-overlapping address. |
| Yabause gameplay capture | Controller input reached DANCE PARTY and recorded left and right entries. A scripted punch scored 100 points. Its PCM capture matched the supplied effect at normalized correlation 0.969 after subtracting the matched no-contact run. The hit-window mixed peak was 11,696 of 32,767 with zero clipped samples. |

The native link map places `__bend` at `0x060BF414`. Physical Saturn testing remains pending.
