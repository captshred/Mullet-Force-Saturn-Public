# Bruce victory jingle and Mullet Juice chug

The experiment starts from `f9ba568c243061aa36798ea7d2c2ba764e0cda53`.
The Eugene playtest profile stages the two new runtime assets within
`COMBAT`. The owner source archives stay private.

## Supplied MIDI

All four stems are SMF format 0, 480 PPQN, one track and source channel 1.
They have no program changes or controllers. At tick 1,489,440 the export
sets 160 BPM and emits 4/4, 3/4, then 4/4 at the same position. The earlier
120 BPM segment has no notes. Import removes the shared 1,551.5-second
export lead-in. The end marker shifts from tick 1,493,280 to 3,840 or
3.000 seconds. Onsets, gates, pitches of the melodic parts, and velocities
are retained. Native bend events quantize the source's default ±2-semitone
bend to the resident instruments' 7-bit, ±12-semitone representation.

| Stem | Notes | MIDI keys | Velocities | Runtime MIDI channels |
| --- | ---: | --- | --- | --- |
| GTR1.mid | 18 | 62–77 | 93–115 | 1 |
| GTR2.mid | 19 | 67–81 | 93–115 | 2–3 |
| BASS.mid | 14 | 36–49 | 123 | 5 |
| DRUMS.mid | 27 | 35–52 | 123–127 | 13–16 |

Peak polyphony is five simultaneously gated notes before envelope release.
Both guitars use program 0, the approved open guitar at SCSP address
`0x052688` (21,874 PCM bytes, musical root 48), and retain independent
notes, gates and bends. Bass uses program 2, root 36, at `0x05A968`.
Drum keys 35 and 36 share kick program 3. The remaining routes use snare
38→4, low tom 43→12, mid tom 45→11, high tom 48→10, crash 49→7, and
china 52→9. Drum samples play at their resident roots. All layers retain
their resident sample data, tuning and envelopes. The manifest records
each program, sample address, byte count and exact PCM hash.

## Runtime and allocation

On Bruce's lethal cue the music port requests a stop, while the existing
protected hurt cue plays, including the overlap path during the laugh.
The driver must report STOP for the final hurt and the sample-derived
minimum must have elapsed. A six-VBlank margin applies when PLAY was
never observed after an accepted command. The quiet count starts only
after the protected controls and boss music retire. It waits 30 NTSC
VBlanks, then starts the 180-VBlank non-looping score. The walk is released
by the final STOP after the score's duration. The six-VBlank start grace
also applies to the jingle if PLAY was never observed. A rejected start
leaves it pending. Pause freezes the quiet clock and pauses/resumes the
jingle. The protected final vocal itself finishes naturally. Developer
section reset retires the audio controls and restores the original score
before inherited gameplay resumes.

`YOUWIN.SEQ` is preloaded into the CPU heap at sound initialization
(2,032 payload bytes plus allocator overhead). Once the old music is
stopped, it uploads into `0x043BE0–0x0443CF` inside the existing sequence
reservation. `STAGE.TON` at `0x05245C` stays resident. Arcade entry loads
the approved arcade sequence in the same reservation, and an outdoor
checkpoint restores the stage sequence. The usual Bruce/vehicle tone
swap keeps its existing ownership and protection.

The chug uses a dedicated successful-pickup count. Outdoor and arcade
pickups retain the existing 50 HP heal. Can impacts and other world
impacts retain their previous routing. Two direct MIDI channels on the
dry effects control can overlap, outside the three arcade vocal
channels. The PCM peak is 127, the tone uses TL 0 and note velocity 127.
The shared dry-effects control uses its existing volume 105, so the
chug does not raise the enemy vocal gain.

The source chug is unsigned PCM8 stereo at 44,100 Hz, 53,623 frames
(1.216 s). The 0.300-second low-level lead-in is trimmed. Both gulps
and their timing are retained in signed PCM8 mono, 2,756.25 Hz, 2,525
frames (0.916 s). That sample rate is a fidelity trade-off for keeping
the sound resident across both areas without repacking approved audio.
The 2,620-byte bank loads once at startup, at `0x07F4F8–0x07FF33`.
SCSP high-water rises from 521,464 to 524,084 bytes, leaving 204 bytes.
The linked high WRAM end is `0x060BF1D4`, leaving 3,628 bytes below SGL.

## Hardware checks

Confirm one Bruce vocal, a half-second pause, the full four-part cue,
then the automatic walk in solo and co-op. Pause during silence and
during the cue, then use a developer checkpoint to check for stuck
notes or the wrong stage track. Compare chug audibility outdoors and in
the arcade, including two pickups in quick succession and a concurrent
Roxie or Eugene defeat. The native driver timing, reconstructed pitch
bends and the bandwidth of the chug need Saturn listening checks.
