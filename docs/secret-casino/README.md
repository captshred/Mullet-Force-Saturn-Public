# Purple Spade · Secret Casino Phase 1B

[720×240 native preview](native.png) · [Right, center and left views](views.png) · [Lossless opening comparison](openings.flac)

The native image decodes CASINO.BIN. The three 320×240 host compositions use the game sprites at camera X 400, 200 and 0. They show both players and Trevor at entry, then solo exploration. They omit the HUD.

## Artwork and playtest

The entire supplied 2172×724 image fits the 3:1 frame. Lanczos resampling preserves both ends, with no crop, redraw or extension. Hardware rounding initially collapsed 59 palette entries. The packer assigns those slots to the largest population-weighted RGB555 errors and rematches pixels against the decoded palette. All 255 opaque indices are used. Zero remains reserved. The mean absolute channel error against the resized artwork is 3.40 on a 0–255 scale.

Clear the stairwell and press Up at the unlocked door, or use Pause → Section Select → SECRET CASINO. Restart Section returns to the right-hand entrance and restarts the song. The movement, player carry-over, carpet bounds, left passage, Trevor bank and camera code remain unchanged.

## Music

At black the loader drains all eight ports, waits three VBlanks and checks for stopped status before replacing Sneaky. The casino reads the existing root STAGE.SEQ and uses Level 1's start_music(0) on port 0, bank 1, volume 108 and priority 8. Song zero retains its original 4,902 notes, 480 PPQN, 365,854 µs per quarter and loop markers at ticks 0 and 277,920. No sequence, instrument data or sample file changed. The arcade keeps its own entrance.

The 59,516-byte score fills 0x43be0 through 0x5245b, overwriting the inactive Sneaky patch and the 176-byte victory patch. The loader restores the latter when returning to the arcade or stairs. The 141,788-byte STAGE.TON and separate interior vocal lease stay resident. A same-room restart reuses the loaded score. A rejected start retries without reloading or sending another accepted stop.

### Emulator comparison

The FLAC plays ten seconds of Level 1, a half-second gap, then ten seconds of the casino at the same listening gain. The first 551,250 stereo frames of mixed PCM matched exactly before gain adjustment, including the fixture's startup delay. This used the pinned Yabause 8926b0c6 SCSP and Sega driver 2.10 fixture with the street and casino sound RAM layouts. It tests isolated audio, not a live game recording.

Both layouts gave the same 4,902 key-ons and then STOP in isolation. A casino-only fallback arms after PLAY and requests song zero once if STOP follows. It never reloads samples. In the isolated command simulation STOP at frame 12,534 was followed by the opening notes at 12,536. A host test also confirmed 14,000 continuous PLAY updates with no extra start. Check the seam and fade timing on hardware. Level 1 playback remains unchanged.

## Memory comparison

Baseline fb1dc31755c5bdba188262f5f98c6c615295b581. Byte counts compare the same developer profile.

| Resource | Phase 1A | Phase 1B |
| --- | ---: | ---: |
| VDP1 textures used / available | 298,944 / 158,264 B | 298,944 / 158,264 B |
| Sprite definitions used / available | 155 / 100 | 155 / 100 |
| Trevor bank | 33,024 B, 14 definitions | 33,024 B, 14 definitions |
| VDP2 A0 cache / B0 names | 106,496 / 16,384 B | 106,496 / 16,384 B |
| CRAM banks assigned / free | 8 / 0 | 8 / 0 |
| High WRAM static end | 0x060bd350 | 0x060bd420 |
| High WRAM gap to 0x060c0000 | 11,440 B | 11,232 B |
| Low WRAM gap above run cache | 25,294 B | 25,294 B |
| World overlay file | 173,312 B | 173,312 B |
| SCSP physical / additional allocation | 524,288 / 0 B | 524,288 / 0 B |
| Active score and embedded patch in existing sequence region | 8,844 B | 59,516 B |

The link consumes 208 more bytes of high WRAM. No new persistent buffers or sound RAM regions are allocated. Temporary score reads use the existing allocator. A transition from Sneaky reads 59,516 B after the background staging buffer is released. Direct street selection may also hold the 15,516 B vocal file until both reads validate. Static clearance is separate from heap availability.

## Validation

The cache harness verified visible VRAM words at all 401 camera positions in both directions after two resets. Host cases cover solo and co-op transitions, movement parity, combat, camera traversal, checkpoint warps, 40 bank swaps, eight music restart cycles, direct selection, rejected commands and overlay restoration. The SH-2 link and staged payload checks verify the executable, source digest and packed assets. No full disc or hardware playtest was performed.

For a playable disc, use Manual Saturn playtest build from the-one with profile eugene-combat-phase-b and the Phase 1B SHA as source_ref.
