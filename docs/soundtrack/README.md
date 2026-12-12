# Mullet Force Saturn soundtrack

[Download the six-track FLAC ZIP](https://github.com/captshred/Mullet-Force-Saturn-Public/releases/download/soundtrack-flac-4ca8f4b/Mullet-Force-Saturn-Soundtrack.zip)

The export uses the staged music from THE ONE revision
`4ca8f4b0741a27a01cc6463c571184d76e0fca6a`. The music was captured in
Yabause through the native Sega Saturn sound driver and SCSP using isolated
music playback fixtures. The FLAC files preserve the capture at 44.1 kHz,
16-bit stereo. They retain the game's music levels, with no normalization,
fades, pitch correction, or sample-rate conversion.

| Track | Duration | Sequence source |
| --- | ---: | --- |
| Drop Zone (Street) | 8:41 | `assets/cd/STAGE.SEQ`, song 0 |
| Drop Zone (Bruce Encounter) | 10:23 | `assets/cd/STAGE.SEQ`, song 1 |
| Drop Zone (Mega Arcade) | 9:33 | `assets/mega-arcade/ARCADE.SEQ` |
| Dance Metal | 1:45 | `assets/music-sustain/DANCELP.SEQ` |
| You Win | 0:03 | `assets/music-rebalance/YOUWIN.SEQ` |
| Wristbreaker | 6:43 | `assets/wingsuit/WMUSIC.SEQ` |

For looping music, the ZIP plays any unique intro once, then two full passes
of the loop and the first half of the next pass. The isolated street
capture ended after its first pass, so the export repeats that captured
pass at its measured boundary. Bruce Encounter, Mega Arcade, Dance Metal
and Wristbreaker use continuous native playback across the loop points.
You Win plays once, including its release tail.

The archive includes a SHA-256 checksum for each FLAC. Each FLAC was decoded
and compared against the PCM used to encode it.
