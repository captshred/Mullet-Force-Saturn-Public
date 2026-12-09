# Dance Party Phase 5A.7

Starting commit `cccd94587dc99ae074e0a96c98368e4322cafff9`.

## Victory color repair

Jo Engine's indexed TGA loader adds one to opaque source indices and reserves VDP1 index zero for transparency. Phase 5A.6 installed these palettes through the TGA loader, then copied the two PNG index planes into VDP1 verbatim. That sent every opaque texel to the preceding CRAM entry. The live capture confirms the mismatch. At the original command's bank and index, **0 of Buck's 170** and **0 of Chuck's 212** used entries match the intended RGB555 values. At index +1, every entry matches. The video command still selects the existing 256-color bank, and the texture lease holds and restores the expected bytes.

The phase packer adds one to opaque texels and leaves zero transparent. It checks that every referenced index can be represented and matches the existing shared runtime palette. It leaves both 72×98 and 72×100 silhouettes and all palette colors intact. The dimensions, texture offsets, foot anchors, 14,256-byte lease and restoration fences are unchanged.

The comparisons show **original runtime / approved sprite / corrected runtime** left to right. The upper-sprite pixel audit samples RGB555 colors within one screen pixel of the expected texels to allow for Yabause's four-point sampling. The live CRAM audit is exact.

- Buck [native comparison](buck-color-comparison.png) · [4×](buck-color-comparison-4x.png) · [full gameplay](buck-victory-yabause.png)
- Chuck [native comparison](chuck-color-comparison.png) · [4×](chuck-color-comparison-4x.png) · [full gameplay](chuck-victory-yabause.png)
- [Co-op tie gameplay](coop-tie-yabause.png) · [Color and PCM capture audit](capture-audit.json)

## Finale and music position

The timer-zero tick still establishes the final scores, 25 HP loser penalty and poses immediately. That same tick requests the existing Bruce `YOUWIN.SEQ`. The driver suspends Arcade SEQ on control 0 and keeps its playback state resident. Once the driver acknowledges the pause and the world-impact control is idle, the finale starts once on control 3 and sequence bank 3. In the captured runs, the start command was accepted one to seven VBlanks after TIME UP. The original Bruce path and the arcade finale use the same score bytes and existing stage PCM.

The results timer holds its last tick until the theme has played for at least the original 190 unpaused VBlanks, the driver reports it stopped, and the arcade continuation command is accepted. This covers the final cymbal decay. Pause applies to the finale and its duration guard, while the arcade track stays suspended. Restart Section drains both controls through the existing reset path. A later round after that restart played the theme and resumed the arcade track again. A co-op tie triggers one theme. The gameplay camera, scores, enemy vocals and contact FX retain their existing paths.

Yabause captured silence after arcade pause, the theme on repeated solo and co-op runs, and the continuation of the original track. Three post-resume audio windows align with the continuous baseline shifted by 197 VBlanks, with normalized PCM correlations of 0.9655–0.9706. The capture fixture sets the final scores and timer in emulator RAM. The native executable performs the results and audio handoff.

## Resources

| Resource | Phase 5A.7 |
| --- | ---: |
| Resident arcade VDP1 textures | 450,464 B |
| Unreserved VDP1 texture headroom | 888 B |
| Free sprite definitions | 29 |
| Results lease, temporary | 14,256 B VDP1 |
| Added CRAM banks | 0 |
| Linked high-WRAM headroom | 956 B |
| Added SCSP score and descriptor storage | 2,288 B |
| Added SCSP sample storage | 0 B |
| Free contiguous SCSP tail | 1,276 B |

The new sequence slot occupies SCSP `[520724, 523012)`. Tone bank 5 points to its descriptor subrange `[522836, 523012)`, which uses the existing stage samples. Native `__bend` is `0x060BFC44`.

## Validation

- Full native ISO/BIN/CUE, `make check`, staged and on-disc payload and boot validations.
- Eugene and Roxie regressions, Hybrid renderer and texture lease restoration, and the audio control test for pause acknowledgement, one start, full decay and continuation without mode restart.
- Yabause solo Buck, both mixed winner/loser combinations, and the two-winner tie. The full leased VRAM byte range matched the corrected texture during results and the original Roxie data after normal results and Restart Section.
- Physical Saturn playtesting remains pending.
