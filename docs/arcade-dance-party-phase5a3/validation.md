# Phase 5A.3 validation

Starting commit `dbd408f5c7c37a6170f734e4e0e3b575abe1d405`. The test build used the Eugene Combat Phase B profile with the Developer Toolkit enabled.

| Check | Result |
| --- | --- |
| Full native SH-2 build, ISO and MODE1/2048 BIN/CUE | Passed |
| `make check` and `make test` | Passed |
| Noah staged-payload and disc validation, variable boot extent regression | Passed. ISO9660 resolves `0.BIN` at LBA 40. |
| Hybrid renderer and bank lifecycle | Passed, including 450,464 B and 226 allocated definitions with three balls sharing one lookup. |
| Eugene and Roxie regressions | Passed, including arcade transitions, co-op and the Developer Toolkit floor warp. |
| Focused challenge tests | Passed for both trigger routes, exactly 120 frozen ticks, paused timer, both toss sides, full-pool deferral, generous contact, repeat exchanges, tie resolution, split score, 3,600 ticks, pool cleanup and restart. |
| Yabause controller-input smoke test | Passed for solo approach, visible intro, first tosses, `TIME UP!`, co-op HUD and Restart Section. |

A byte comparison with the Phase 5A.2 staged disc found only the executable changed. All assets, including `NEONBALL.BIN`, match the baseline payloads. The link map's `__bend` is `0x060BEFD4`, leaving **4,140 B** below `0x060C0000`. Arcade SCSP retains 10,664 B of contiguous tail space. The 888 unreserved VDP1 bytes and 29 free sprite definitions are unchanged.

The screenshots and GIF come from the native build under Yabause. The GIF is sampled at 10 captures per second and shows the approach, intro and opening tosses. Physical Saturn testing remains pending.
