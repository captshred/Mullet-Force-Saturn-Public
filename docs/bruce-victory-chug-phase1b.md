# Bruce victory and Mullet Juice Phase 1B

Parent `91eb785ada00e59fe9ef51e5a0946991a9a53d40`.

## SCSP bank audit

Addresses below use exclusive end offsets. The driver, work areas and DSP
layout stay as in the approved custom map. The driver program is 26,610
bytes within its existing driver/work region.

| Range | Bytes | Contents and lifetime |
| --- | ---: | --- |
| 000000–00B000 | 45,056 | Driver and driver work, reserved throughout |
| 00B000–00C000 | 4,096 | Existing system/guard space, untouched |
| 00C000–01C040 | 65,600 | DSP area, map 0x30, reserved throughout |
| 01C040–01C580 | 1,344 | DSP program/coefficients, map 0x20, reserved throughout |
| 01C580–024580 | 32,768 | Existing transfer/driver allocation, untouched |
| 024580–0246F0 | 368 | FX sequence bank 0, resident |
| 0246F0–043BE0 | 128,240 | FX tone bank 0, resident combat and other effects |
| 043BE0–05245C | 59,516 | Sequence bank 1, one of stage 59,516 B, victory 2,032 B, arcade 11,316 B |
| 05245C–074E38 | 141,788 | Tone bank 1, resident stage/arcade guitar, bass and drums |
| 074E38–0796A4 | 18,540 | Tone bank 2 while on the street, vehicle |
| 074E38–07B7B4 | 27,004 | Same tone bank 2 during Bruce and victory |
| 074E38–078AD4 | 15,516 | Same tone bank 2 inside the arcade, Roxie and Eugene |
| 07B7B4–07B85C | 168 | Bruce sequence bank 2, retained, callable only with Bruce tones installed |
| 07B85C–07DDC0 | 9,572 | Chug tone bank 4, resident across both areas |
| 07DDC0–080000 | 8,768 | Unallocated tail |

Phase 1A loaded vocals at startup because bank 3 was a fixed dedicated
map entry and the arcade handoff only changed its score. The new map
shares bank 2 and has no bank 3 entry. Bank 2 is mapped to its maximum
27,004-byte extent. Exactly one owner can issue notes against it.
Bank 4 has its own nonoverlapping mapping and retains both chug channels
regardless of bank 2 ownership.

| Section | Simultaneous current payload and system reservations | Occupied including full bank 1 sequence reservation |
| --- | ---: | ---: |
| Street | 507,056 B | 507,056 B |
| Bruce fight | 515,520 B | 515,520 B |
| Victory jingle | 458,036 B | 515,520 B |
| Arcade | 455,832 B | 504,032 B |

The first column excludes inactive bytes in the shared regions, even
if old bytes remain physically present. The peak and highest allocated
address both occur at `0x07DDC0` exclusive (515,520 bytes). Relative to
Phase 1A, the dedicated 15,516-byte vocal reservation is reclaimed,
the chug grows by 6,952 bytes, and free tail grows by 8,564 bytes.
The 2,032-byte victory score is still preloaded in the CPU heap.

### Ownership and failure handling

Startup installs the vehicle tone and chug, with no arcade vocal upload.
The existing vehicle completion deadline guards the switch to Bruce.
At the existing black arcade handoff, music must report STOP and the
vehicle or Bruce controls must clear their release guards. The handoff
reads and checks both the score and the vocal file before transferring
either one, so a missing or invalid-size file leaves the old SCSP
payloads and ownership intact. Each DMA is joined before publishing the
new owner. The normal handoff can go straight from Bruce tones to the
arcade vocals. Bank 2 vehicle and Bruce dispatch are inhibited while the
arcade owns it.

On checkpoint exit from the arcade, direct notes receive note-off, accepted
stops must be visible for all controls, and the existing three-VBlank
release guard must pass before the vehicle and street files replace the
shared regions. A reset during the protected final Bruce vocal first
waits for the final cue to retire. The existing drum, combat, death and
vehicle assets retain their original PCM and mix.

## Chug and jingle

The entire chug source (44,100 Hz unsigned PCM8 stereo, 53,623 frames,
1.21594 s) is resampled with an anti-aliasing polyphase FIR. The mono
signed PCM8 result has 9,480 frames at the verified Bruce pitch ratio
`44100 / 2^2.5` (about 7,795.85 Hz), or 1.21603 s.
There is no trim, fade, gain normalization, or clipped sample.
PCM peak is 120 and RMS is 14.024 counts. The tone remains at TL 0 and
note velocity 127. The dedicated pickup count, the 50 HP heal and the
two chug channels remain in place.

The source jingle was 160 BPM. The imported 480 PPQN native score uses
384,615 microseconds per quarter note (156.00016 BPM, rounding to the
integer field). Its 3,840 ticks now last 3.07692 seconds. The completion
floor is 185 NTSC VBlanks and the native driver must report STOP.
The existing protected Bruce cue, 30-VBlank quiet interval, pause
handling and victory walk gate remain in place.

The shared guitar PCM measures 0.697 peak and 0.173 RMS relative to
full scale. Its resident TL is 0. The victory guitars use velocities
93–115, while the two resident Drop Zone scores use open-guitar median
velocity 76. Phase 1A used CC7=127 and sequence volume 108. Phase 1B
sets CC7=78 for both guitar parts and 120 for bass and drums, with
sequence volume 100. Under a linear control comparison, this is about
−4.90 dB for the guitars and −1.16 dB for the rhythm section. These are
control ratios, not measured Saturn loudness. Independent guitar channels,
original velocities, shared PCM, and all guitar and drum notes are
retained. The unchanged Drop Zone scores still use volume 108.

Bass moves from MIDI 36–49 to 24–37. The resident bass layer accepts
keys 0–127 and uses musical root 36. The two existing scores already
exercise bass down to 25; the new bottom note is one semitone below that.
The native sample root and envelope are unchanged.

The native ELF links at `0x060BF334`, leaving 3,276 bytes below SGL.
Host checks cover sequence timing, mix settings, bass transposition,
native completion and retries, the protected cue, arcade bank handoff
and rollback, arcade note-off and restoration, chug overlap, and
unchanged render/gameplay paths. Original-hardware testing remains
needed for the perceived mix, low bass note, audible chug fidelity,
and the sound driver's exact transition behavior.
