# Sneaky on stairwell entry

Based on preview commit fa1287b69ea2695b4e7cdb43ffb4a130f6756a42 and gameplay fa85dca814cdc0f164aa05a5d296c8dbb638eabd. The game reads COMBAT/SNEAKY.SEQ, never the listening MP3s.

At black, finish the wall transfer, drain the section audio, wait three VBlanks and confirm stopped controls and tone ownership. Replace the inactive score, then start port 0, bank 1, song 0 at volume 126 and priority 8. A rejected start retries without repeating DMA. Direct section select also acquires the arcade vocal bank. Restart reuses the installed score and starts at tick zero. Pause leaves music running like Drop Zone. Returning to arcade or street restores its original score.

## Sound

The 140 BPM score has 16 bars of 8/4 at 96 PPQN. Repeat markers are at 0 and 12,288 ticks. The 585 source attacks keep their gates, bends and Phase 1D velocities from the converted reference. The three drum programs use Phase 1E gates. Only the open hat has a shorter envelope, measured at about 125 ms. The last kick extends 62 ticks into the repeat.

The approved preview used offline effects. Here the lead uses the main open guitar layer alone to approximate the 15% trim. Its right-only copy follows by 24 ticks (107 ms nominal, TL30) including bends. The dry bass stays near unity (preview 1.30 × 0.75). Three quiet softened copies at 4, 13 and 33 ticks with longer releases approximate the hall. This is a shorter native reflection pattern, without the preview's 2.9-second DSP tail or filtered slapback. No global gain, DSP, other score, sample or shared descriptor was changed.

## Resources and checks

The 8,592-byte SEQ starts at 0x43BE0. Its five bank 8 aliases occupy 252 bytes at 0x45D70, ending before the You Win descriptors at 0x50490. The whole 8,844-byte transfer fits in the retired 51,376-byte arcade score region. No extra PCM or ports. The SCSP tail remains 1,276 bytes. Map length is 128 bytes including the terminator, with 256 bytes on the loader stack for the SDK copy.

Run `python3 tools/sneaky-preview/runtime.py` to verify the committed payload or add `--write` to regenerate it. The isolated fixture in ../sneaky-phase1f1 supports `capture.py 6680 runtime` and `capture.py 6680 stress`. These modes group the output by percussion, bass and lead. The stress case requests simultaneous heavy hits on ports 5 and 6 every 34 frames.

The Sega 2.10 driver in pinned Yabause reached loop starts at frames 31, 3283 and 6536. The first pass had 256 hats, 48 kicks, 21 snares, 188 guitar and 664 bass key-ons including effects. Music measured −17.5 LUFS and −1.8 dBTP. With 190 additional impacts the first pass peaked at −1.3 dBTP. Peak keyed slots sampled per frame were 11 and 13 of 32 respectively. Releases can occupy other slots. Full-game timing, subjective ambience and worst-case SFX overlap still need console playtesting.
