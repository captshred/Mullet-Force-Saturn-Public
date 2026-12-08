# MEGA ARCADE DJ Stage · Phase 4C

Production installation of approved Candidate B on `feature/mega-arcade-dj-stage-phase4c`.

- Phase 4B parent `b0e0ebd9a39c97ed25f2aa9e9188aaee36d2e5af`
- Protected THE ONE `e21c7428cf60a8885b52c26a3e99dfda7f000711`

## Installed-stage review

- [Native colored](installed-colored.png) · [Colored 4×](installed-colored-4x.png)
- [Native neutral](installed-neutral.png) · [Neutral 4×](installed-neutral-4x.png)
- [Approach GIF](installed-approach.gif) · [Candidate B and installed output side by side](candidate-comparison.png)

Both 320 × 240 stills match the approved Phase 4B stills pixel for pixel. The preview uses the shipped files from the locally staged payload, real C renderer command traces and the project's host scanline rasterizer. The comparison establishes the approved placement and sampled asset colors in software. Saturn edge sampling, color output, command timing and display capture remain hardware checks.

`DJWALL.BIN` and `DJSTAGE.BIN` are byte-for-byte copies of Candidate B. The validator checks the files against the approved hashes, the 267-pattern wall layout, and each texture's dimensions, padding and color words. The wall replaces the indoor wall-bank payload in the existing NBG1 streamer, preserves the baseline tile prefix and uses the existing ARPAL palette. Texture loading joins the existing arcade sprite-bank lifecycle. The hybrid file and lighting tables upload and release their work buffer before the separate stage file is read. The stage buffer is released after DMA finishes, and the bank rollback frees partial uploads and invalidates the stage base ID.

The four stage quads sit above the room surfaces and below actors using SGL sort inputs 709–706, after the room's restore command at 710. They use system clipping, RGB555 replacement mode, and transparent zero for the ball silhouette. The platform ends at Y171 inclusive. The floor material, ceiling, lighting and hard-coded room projection still use their baseline commands. The room's developer comparison modes cycle 8 strips, 16 strips and off. The stage remains visible through the cycle. The stairwell is scenery.

## Resource audit

| Resource | Installed production |
| --- | --- |
| VDP1 textures | **449,152 B** resident, including **4,768 B** stage data. The stage begins at offset `0x7C7E0` and ends at `0x7DA80` exclusive. The gap before the lighting tables is 8,056 B, including the reserved 5,632 B props and 224 B Eugene capacity. **2,200 B** remain unreserved. |
| Sprite definitions | **224 / 255**, four new. IDs 220–223 register deck (88 × 5, 896 B), lip (88 × 8, 1,408 B), equipment (72 × 8, 1,152 B) and ball (24 × 27, 1,312 B). Each base and allocation is 32-byte aligned. |
| VDP1 commands | Host sweep peak **28 default / 46 high** including two room clip commands and four stage commands. Off mode can draw four stage commands. Figures cover the environment, before actor and effect submissions. |
| Gouraud and CRAM | Original 160 tables (1,280 B) at `0x7F9F8–0x7FEF8` and unchanged ARHYBRID payload. Zero additional tables and zero new CRAM entries. |
| NBG1 | **239** new indexed cells in the existing **1,664-slot** cache. The sweep pins **1,320** source IDs at peak and **257** at the far-right limit. The three-window union bound is **1,350**, leaving **314** slots. The sequential sweep peaked at **8 uploaded tiles (512 B)** per camera update. Name table and pattern-bank reservations stay fixed. |
| High WRAM | Link end **`0x060BF4B4`**, up **384 B** from the Phase 4B profile, leaving **2,892 B** to the SGL boundary. The 62,478-byte world heap reservation holds 25,568 B of arcade map/offset/reference data, up 478 B. The wall uses the existing 65,540 B CD staging block. The stage uses a transient 4,769 B Jo allocation including its NUL, outside the larger hybrid read's lifetime. |
| Low WRAM | The live wall data uses **19,068 B** at `0x0025F800–0x0026427C` exclusive, up **15,296 B**. **292,740 B** remain between the indoor wall and expanded arcade source. The slot array uses another **478 B** inside its existing reservation. |

The full staged inventory differs from Phase 4B by the executable and the substitution of `DJWALL.BIN` and `DJSTAGE.BIN` for `DANCEWAL.BIN`. Other staged files, including player/enemy data, audio, ARPAL and ARHYBRID, compare byte for byte.

## Local validation

- The Eugene/Hybrid profile linked with `MF_LINK_ONLY=1`. Link-only `make check`, Candidate B payload validation and the Noah production staging validator passed.
- Host bank tests exercised 48 swaps, all three detail settings, address stability between settings, partial stage upload rollback, texture alignment, command limits, and the existing room's portal clipping and UV reversal.
- Host NBG1 tests checked the current and previous windows, verified streamed palette words through all 1,841 camera positions forward and backward, and checked rapid jumps across the portal, middle, stage approach and far-right limit.
- The Eugene/Hybrid host suite verified solo and co-op traversal, gates, normal and checkpoint entry, pause and reset, stress setup, gameplay and audio behavior.
- The installed-stage trace compared stage quad geometry with Candidate B at each sampled camera. Both native stills and the 4× scaling were audited against the corresponding approved output.

## Manual Saturn playtest

In GitHub Actions, open **Manual Saturn playtest build** and use **Run workflow**.

| Input | Value |
| --- | --- |
| Branch dropdown | `feature/mega-arcade-dj-stage-phase4c` |
| `profile` | `eugene-combat-phase-b` |
| `source_ref` | `feature/mega-arcade-dj-stage-phase4c` or the full pushed commit SHA to pin the review |

Download the playable artifact after the manual run completes. Keep the generated BIN/CUE together and open the CUE. Use the normal arcade route or pause and choose **Section Select → Mega Arcade**. After clearing the arcade, pan from the X1440 transition through the stage approach to the X1840 camera limit and back. **Free Camera** supports Left/Right, with A for faster movement. Check both 8- and 16-strip modes with C. Use Right+C in the developer pause menu after clearing with both heroes to activate the existing co-op stress fixture. Repeat with pause, section restart and a reload from an earlier checkpoint.

On Saturn, check cabinet and equipment overlap when walking or jumping near the deck, ball transparency against the ceiling, RGB555 lip edges, NBG1 seams during fast reversals and VDP1 completion during co-op effects. The host command counts cannot establish fill-rate or VBlank headroom.

Stop for owner playtesting and approval before Phase 4D.
