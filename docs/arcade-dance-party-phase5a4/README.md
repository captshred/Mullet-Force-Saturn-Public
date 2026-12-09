# Dance Party offscreen tosses and contact sound

Starting commit `3f18b0a615ea2e250d157070ac9e63c9ece52842`. Use **Pause → Section Select → DANCE FLOOR** and walk to the existing X1846 trigger. The two-second frozen introduction, 60-second round, individual scores, hit physics, and **TIME UP!** result retain the Phase 5A.3 behavior.

[Offscreen tosses in Yabause](offscreen-tosses.gif) · [Matched contact and control runs](contact.png) · [Audio conversion measurements](audio.json) · [Validation results](validation.md)

## Spawn audit

The spawn code reads the actual left camera coordinate and uses the native 320 × 240 viewport. The ball's 24 × 24 footprint is outside the viewport by 5–8 pixels for side tosses and 5 pixels for lower tosses. The spawn tick records the origin without advancing it. The renderer culls sprites whose entire rectangle is outside the viewport.

| Camera X | Left origin world X | Right origin world X | Lower origin screen Y |
| ---: | ---: | ---: | ---: |
| 1536 | 1516–1519 | 1873–1876 | 257 |
| 1690 | 1670–1673 | 2027–2030 | 257 |
| 1840 | 1820–1823 | 2177–2180 | 257 |

Side tosses start at Y183–198. Their initial horizontal velocity aims toward X1776–1936 over 43–50 ticks, with Y velocity −90 to −105. Lower tosses use Y velocity −113 to −120 and an inward aim over 52 ticks. Velocities use 1/16-pixel units per tick, with the original +3 gravity per tick. Both origin and aim vary deterministically. A 256-toss sample at each tested camera was **116 left / 114 right / 26 lower**. Two consecutive same-side tosses are allowed. The three-ball cap and 40–75 tick interval stay in place.

Incoming balls use a separate entry state. They continue simulating before visibility and only expire early if they fail to enter in 100 ticks. Normal floor and world-edge cleanup resumes once the sprite intersects the viewport. When players backtrack left of camera X1536, new tosses wait for a practical path into the stage area. The round clock keeps running.

## Contact audio

The supplied MP3 decodes to **48,000 Hz stereo, 44,928 frames, 0.936 s**. Source peaks were 0.71388 left and 0.71500 right on a full-scale 1.0 scale. The converter averages the channels, trims the low-level backing at the ends with a 2 ms guard, and subtracts the measured mono DC offset of 0.000235. The retained interval is 43,460 source frames, about **0.9054 s**. The original quieter lead-in and audible decay remain in the clip.

The converter uses a band-limited polyphase resampler and normalizes the resampled recording before rounding to signed PCM8. The 11,025 Hz version reaches **+127 / −120** without clipping. Its pre-normalization peak is 0.6630, giving a ×1.5085 full-scale gain. The bank has the existing dry-FX master gain and a separate tone program.

| Candidate | PCM8 samples / bytes | Descriptors | Guard | Padding | Total allocation |
| --- | ---: | ---: | ---: | ---: | ---: |
| 22,050 Hz | 19,965 | 88 B | 4 B | 3 B | 20,060 B |
| **11,025 Hz** | **9,983** | 88 B | 4 B | 1 B | **10,076 B** |

The 22,050 Hz candidate exceeds the available SCSP tail by 9,396 B. The selected bank occupies **[513624, 523700)** in SCSP RAM and leaves **588 B** through 524,288. Bank 6 uses direct MIDI channels 5–7 on the existing dry-FX control 7. Enemy vocals retain channels 0–2, chug retains channels 3–4, and arcade music retains control 0. Valid scored contacts enqueue one sound each. A saturated burst can retire the oldest ball voice only, with the existing three-VBlank note-off guard. Pause and restart clear pending contacts and release the ball's channels.

The four existing textures and shared lookup remain byte-identical. Final headroom is **888 B VDP1**, **29 sprite definitions**, **3,052 B linked high WRAM**, and **588 B contiguous SCSP**.

Regenerate the TON, C data header and measurement report with `python3 tools/pack-beach-contact.py /path/to/ball1.mp3` using FFmpeg, NumPy and SciPy. The MP3 master stays external.
