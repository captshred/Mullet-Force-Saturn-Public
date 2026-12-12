# Sneaky 1F.1 listening test

Base `feature/stairwell-sneaky-music-phase1f` at `22d8c4c9e94e6999f5a73e39db311795f51eb754`.
[A — original](../../downloads/sneaky-phase1f1/sneaky-original.mp3) · [B — short hats and offline bass room](../../downloads/sneaky-phase1f1/sneaky-room-reverb-short-hats-offline-simulation.mp3)

The previous commit contained sample-based audio. Both takes here use the same reconstructed 4,204-byte score, Sega 2.10 driver and isolated Yabause 68K/SCSP capture. No disc, game loader or physical console was involved. The fixture captures 32-bit slot sums by sample address before output clipping. The lead has two layers. MIDI pitch channel 0 is silent. The other three tracks contain 94 lead, 166 bass and 325 drum attacks. UltraBox keys 41/40/46 route to kick/snare/open hat. Velocity 90 maps through Phase 1D to 76 for guitar and bass, 103/127 for kick and 127 for snare and hat.

The score loops at 12,288 ticks, 96 PPQN, 428,571 µs/quarter (140 BPM, nominal 54.857 s). Native starts occurred at frames 31, 3283 and 6536 at 60 Hz. Both files cover two passes (108.417 s decoded). The emulator ran about 1.2% fast. Neither take was time-stretched. Each pass produced 188 guitar layer starts, 166 bass, 48 kick, 21 snare and 256 hats.

## Articulation and comparison

Drop Zone's ARCADE.SEQ has 27 short hat gates of 210 ticks at 480 PPQN and 365,854 µs/quarter (160.06 ms). The closed sample was reclaimed. Program 6 reads the open PCM. A retains the one-shot (549.98 ms maximum) capped by 32/64 tick retriggers (142.86/285.71 ms nominal). B uses a private 100-byte bank 8 descriptor at 0x45000 in the isolated map. It points back to 0x606b4, uses AR31, D1R/D2R 21, DL0, KRS15, RR31 and preserves TL14, tuning, waveform, attack times and gates. Last nonzero sample was at 124.76 ms, before even the shortest retrigger. This envelope ran in emulation. Physical hardware may differ.

Both mixes reuse A's exact dry lead, Phase 1E kick and snare, and bass source. The revised hats were placed at A's original attacks to remove four one-frame differences between emulator runs. The driver score differs only in the hat bank/program selection. No PCM was added.

## Offline bass room

B alone uses an offline Schroeder chamber on the isolated bass. Six early taps start at 15 ms. Eight parallel combs target 1.75 s RT60, followed by four all-pass diffusers per side (gain 0.62). The return alone is filtered at 90 Hz and 6.5 kHz and matched to bass RMS (factor 0.518514) before a linear 70% dry / 30% return sum. No master normalization, limiter or processing of other stems. Stereo 44.1 kHz LAME 320 kbps for both. FFmpeg decoded A at −23.9 LUFS, −8.3 dBTP and B at −24.8 LUFS, −8.6 dBTP. These peaks exclude gameplay SFX.

The pinned SDK exposes SND_ChgEfct, SND_ChgMix and SND_ChgMixPrm. The current game zeroes the 0xC000–0x1C57F reservation and stops the DSP. CUSTOM.MAP reserves 0x10040 bytes for work and 0x540 bytes at 0x1C040 for a program. No tested room program or bass-only input send and mixer return exists. A delay network estimate is 15,294 + 15,598 16-bit words, about 61.8 kB before extra taps, filters and alignment. A 32K-word ring could fit the 64 KiB reservation with shared early taps. Instruction scheduling, return routing, and isolation from other songs and SFX remain unverified. The 1,276-byte SCSP tail alone cannot hold this. A future experiment could lease the unused sequence space between 0x44C4C and 0x50490 after Drop Zone stops, preserving the victory descriptors. No runtime allocation is changed here.

## Reproduce on Linux

Use the project SDK pin, Git, Make, GCC/G++, Python with NumPy/SciPy and FFmpeg with libmp3lame. The committed SEQ allows listening without private source files. Optionally verify with `python3 tools/dance-metal/sneaky.py /path/to/Sneaky.mid`. The capture script temporarily instruments only the dedicated emulator checkout and restores its source.

```sh
set -e
bash tools/setup.sh
git clone https://github.com/libretro/yabause.git .deps/sneaky-yabause
git -C .deps/sneaky-yabause checkout --detach 8926b0c6c347f8c5c755911ddb0ac695420ffbf8
mkdir -p build/sneaky
for take in original short; do
  python3 tools/sneaky-preview/capture.py 6770 "$take" >build/sneaky/$take.raw 2>build/sneaky/$take.log
done
python3 tools/sneaky-preview/mix.py build/sneaky downloads/sneaky-phase1f1
```
