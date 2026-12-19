# Phase 4A.1 · HQ title

[Native preview](hq.png) · [Exact 4× preview](hq-4x.png)

Both previews decode the RGB555 textures in TITLE.BIN. The new 1844 × 853 RGB
master has no alpha. Cropping the near-black border leaves 1676 × 811 pixels.
Gamma-adjusted Lanczos reduction, mild local sharpening and rounded RGB555
conversion preserve metallic edges and flame highlights at 304 × 147.
The 104 × 14 prompt keeps its original center and blink timing.

The two temporary textures use 89,376 + 2,912 = 92,288 bytes, saving 5,088
bytes. The same allocation is released before gameplay. The PCM payloads
are byte-identical to Phase 4A. The theme starts once before the input loop.
Start still stops playback and triggers the existing explosion and fade.

Only asset and source checks were performed. Build and hardware verification
are pending. Use the Phase 4A.1 source SHA with the manual workflow and
profile listed below. **All disc, video, emulator and test results below are
historical Phase 4A references.**

---

# Phase 4A · Mullet Force title

[Saturn BIN/CUE ZIP](saturn-playtest.zip) · [Native 320 × 240 capture](title.png) · [20-second boot video with sound](boot.mp4)

![Mullet Force title captured in Yabause](title.png)

Extract both files together and open `mullet-force.cue` (MODE1/2048).
Press P1 Start once for solo Buck. P2 Start joins during play. Pause with
P1 Start, then choose Section Select and press Up from Opening Street to
reach Secret Casino. The existing developer controls remain enabled.

## Reproduce the playtest

The approved parent is `cccb565fdf660f1715de4b2aaf492d62583a5c07`.
The playable source is `74ccc8dacdff181b99464b15131cef02653c29f1`.
The final packaging commit refreshes this report and the disc ZIP.

For a manual **Manual Saturn playtest build**, select the workflow from
`feature/phase4a-title-screen`, choose profile `eugene-combat-phase-b` and set
`source_ref` to `74ccc8dacdff181b99464b15131cef02653c29f1`.
The workflow defaults point to a different build. No dispatch is needed to play the ZIP.

The local build used the pinned Jo SDK at `556d081146211b6a1cfa6591d70f9487d406758b`.

```sh
MF_EUGENE_COMBAT=1 MF_ROXIE_COMBAT=1 MF_ARCADE_ENEMY_BANK=1 MF_DEV_MODE=1 bash tools/build-source-complete.sh
make check
make test
python3 tools/test-arcade-enemy-bank.py --hybrid
python3 tools/test-eugene-combat.py --hybrid
```

BIN SHA-256 `3b8ca4c245a4c4bfbb0973f3a3cfc394f87c839ee96173edc85b9df4e7555bd6`

## Artwork and audio

The 1920 × 1080 RGB PNG has no alpha channel. The black border was cropped
to the 1536 × 711 content bounds, scaled to 304 × 141 with Lanczos and
encoded as opaque Saturn RGB555. A separate 208 × 28 italic bitmap prompt
is visible for 40 of every 60 NTSC ticks. The logo stays fixed.

The source WAV has 308,700 stereo frames at 44,100 Hz, signed 16-bit,
7.000 seconds, peak −0.58 dBFS and RMS −18.02 dBFS. Per the owner's
clarification, the opening is intact, including about 106 ms before the
attack. The last excursion above 100 counts in either channel was frame
231,384 (zero-based). Rounding up to a 16-frame boundary retained 231,392
frames, or 5.246984 seconds. A 20 ms taper ends at zero. The channels
were averaged without gain or resampling and stored as big-endian PCM16
mono, peak −1.28 dBFS. The private masters are excluded. The converter is
`tools/pack-title.py` and takes the original PNG and WAV in that order.

SGL starts the PCM on the first title draw. It requeues the theme after
playback finishes, with a short driver gap. Blink state never triggers audio.
Start leaves the input loop, stops the theme and fades over 16 ticks.
After the stop settles, the player clears the SGL PCM ring and plays
the original 15,840-byte signed PCM8 explosion from FX.TON voice 2 at
22,050 Hz once. The converter checks its SHA-256. Gameplay reloads the
existing driver, bank map, effects and stage music without changing those files.

## Memory

| Resource | Use and lifetime |
|---|---|
| VDP1 title | 85,728 bytes for the logo and 11,648 for the prompt, 97,376 total. Both definitions are freed before gameplay uploads. No title CRAM bank. |
| Low WRAM | TITLE.BIN occupies 576,000 bytes at 0x00260000 before gameplay. The same region is reused by the 441,176-byte boot sprite cache, then the street panorama. The normal 25,294-byte low WRAM gap is unchanged. |
| High WRAM | Linked end 0x060bef90, leaving 4,208 bytes below 0x060c0000. The gallery UI is excluded from this profile. Its shared pose loader remains. Temporary CD staging and the 97,376-byte graphics upload buffer are freed before play. |
| Sound | Theme PCM occupies 462,784 bytes of the low WRAM package. SGL streams through its 16 KiB SCSP ring. No new permanent sound allocation. |
| Secret Casino | 436,480 bytes and 182 sprite definitions, leaving 20,728 bytes below the 457,208-byte texture limit. No changes to Hank, Vic or their palettes. |

ZBOOT.BIN batches existing sprite files. ZSTREET.BIN contains the same
657,408 exterior tile bytes decoded at build time. The disc validator
reconstructs both and compares them byte for byte. The other rooms retain
their existing asset paths. Static clearance does not measure peak stack,
heap usage or physical drive timing.

## Validation and hardware handoff

The native disc ran under Yabause libretro HLE at revision
`80f30ebb54f5799b5eab577cef4fffb94c9f5ece` with scripted inputs.
The video uses the emulator's stereo output and a 3× nearest-neighbor
enlargement at 60 fps, with no timing cuts. The PNG is native resolution.

The logo appeared at frame 133 and sample output began at frame 132.
The first musical attack arrived at frame 138. The prompt blinked, the
theme replayed and the gallery never appeared. P1 Start at frame 470
triggered one explosion. The street backdrop appeared at frame 634.
The normal panorama setup briefly blanks the display again before Buck
and the HUD appear at frame 1002, about 8.9 seconds after Start. Stage
music became audible at frame 1004. The supplied video retains this wait.

Separate input sequences covered holding Start through loading, movement,
punching, P2 join, pausing, Restart Section, Section Select, Secret Casino
and restarting that room. No persistent missing sprites, palette damage or
audio corruption were observed. The hybrid tests exercised 48 casino bank
cycles and 512 encounter seeds.

Physical Saturn verification is pending. Please check disc timing, the
title attack and repeat, the explosion handoff, both controllers and
repeated room changes before approving promotion.

The final native build passed make check, make test (including historical audio regressions) and both hybrid test commands above. The CD mock covers both exterior representations, short reads, retries and cleanup. The BIN and CUE were verified byte for byte after ZIP extraction.
