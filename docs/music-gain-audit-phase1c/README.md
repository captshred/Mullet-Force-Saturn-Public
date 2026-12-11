# Phase 1C — Music volume, velocity and SCSP gain audit

## Findings

**Dance Metal's guitars are louder per note because of velocity.** The street theme and Dance Metal use the same open-guitar PCM, template TL, velocity curve, and sequence level. Drop Zone's usual velocity-76 guitar notes use runtime TL 51. Dance Metal's velocity-90 notes use TL 37, or **+5.25 dB** at the SCSP attenuation stage. The muted guitar shows the same difference. Dance Metal's kick, snare, open hat, crash and toms run about **3.75 dB below** their typical Drop Zone counterparts at the TL stage. The guitar and drum shifts together account for a **9 dB change in the guitar-to-drum gain relationship** for those representative hits. The attack density, pitch and gate patterns also differ.

**The Phase 1B lead boost is separate.** The lead uses one additional voice reading the same PCM, with the original voice still at TL 37 and the added layer at TL 79 in the capture. The isolated six-second A/B measured **+1.26 dB RMS**. The boost does not account for the loud rhythm guitar. The score requests lead pan 80, while both keyed lead layers were centered in Yabause. This is a score-to-register discrepancy already present in the reference lead capture.

**You Win uses stronger guitar velocities and specially boosted cymbal descriptors.** Guitar TL 31 at the opening is **7.50 dB above** a typical Drop Zone guitar note. The crash and china have template TL 2 for You Win instead of TL 18 for Drop Zone. The register change at velocity 127 was **45 → 29**, or **+6.00 dB**. Both victory triggers use the same artistic settings. The previous sample-address repair recovered audible PCM without editing the notes, level controls, or attenuation fields.

The measured integrated loudness was **−19.5 LUFS for Drop Zone's audible traversal, −16.8 for Dance Metal's first pass, and −15.6 for You Win**. These are whole-mix measurements of different arrangements. No capture in the audit hit a PCM16 clipping rail.

## Revisions and production routes

| Item | Verified revision |
|---|---|
| Current remote THE ONE | `7df48f615afaa08ecd558727940f467f08970163` |
| Latest remote Dance Metal integration | `cf776a6196ce2a85d16b91179630ef1af82bc541` |
| Approved standalone audio | `f856f7db3958369d9870d17c49f3babb83b2a446` |
| MP3-only follow-up to the standalone | `9da699f2560bb19feaa1abd3620ecffabab387c3` |

| Playback path | Sequence and start | Tone selection |
|---|---|---|
| Drop Zone street | `assets/cd/STAGE.SEQ`, bank 1, song 0, control 0. `update_music` → `start_music`. | `assets/cd/STAGE.TON`, bank 1 at `0x5245C` |
| Drop Zone Bruce entry | Same SEQ, song 1, with entrance material and the street loop. | Bank 1 |
| Drop Zone arcade edit | `assets/mega-arcade/ARCADE.SEQ`, overlaid in the bank-1 sequence window, song 0. The program and PCM definitions remain resident. | Bank 1 |
| Approved Dance Metal listening disc | `assets/dance-metal/DANCE.SEQ` staged as `STAGE.SEQ`, control 0 via the normal start path. | Bank 1 for all five tracks |
| Dance Metal Phase 1B | `assets/dance-metal/DANCELP.SEQ`, bank 4, song 0, control 0. `dance_service` inherits the arcade control's volume. | Bank 1, except Track 4 uses `DANCELD.TON`, bank 7, with two aliases of program 0 PCM |
| You Win after Bruce | `assets/bruce-victory/YOUWIN.SEQ`, loaded into the bank-1 sequence window, song 0, control 0. | Bank 1 plus bank 5 descriptors at `0x50490` |
| You Win at TIME UP | Same `YOUWIN.SEQ`, preloaded as bank 3, song 0, control 3. | Same bank 1 and bank 5 definitions |

The callable sequence level is **108** on all audited routes. The scores use CC7 and CC11 **127** on all playing channels. Once initialized, the game's native driver uses SCSP master setting **15**, disables DSP processing, and sets CD-DA level to zero. The comparison below uses the street song as the reference. The alternate Drop Zone entry and arcade files are decoded in the inventory, with runtime observations limited to the captured routes. [Transport and initialization](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/src/music.c#L426) · [Street and arcade starts](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/src/music.c#L609) · [Intro and finale dispatch](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/src/main.c#L1640)

The pinned SDK is Jo Engine `556d081146211b6a1cfa6591d70f9487d406758b`. The game loads 26,610 bytes of SDDRV 2.10 from `Compiler/COMMON/SGL_302j/INC/SDDRVS.DAT`, SHA-256 `68890ee4a49fd0c341bc3f0a48643e4db4b175df0b0d7dacfeb88306340052b6`. The SDK command prototypes are at `SEGA_SND.H:423–436`. [Driver blob](https://github.com/johannes-fetz/joengine/blob/556d081146211b6a1cfa6591d70f9487d406758b/Compiler/COMMON/SGL_302j/INC/SDDRVS.DAT#L1)

## Packed PCM and tone inventory

Peak and RMS below are over the packed mono sample frames, excluding guards. PCM8 is normalized by 128 and PCM16 by 32,768. The runtime identifier is the physical SCSP sample start, which is unchanged when a tone alias is selected. The historical source filenames are relative to `MF_Instrument_Samples`. The current open sample is the later **Medium** rebuild from that guitar source family. Source masters are private, so raw source-file peak, RMS and full source-to-packed gain are unavailable.

| Bank 1 program | Instrument / authoring source | SCSP PCM | Signed bits / kHz | Root MIDI | PCM peak / RMS dBFS | Template TL |
|---:|---|---|---|---:|---|---:|
| 0 | Open guitar / `Guitar:Bass/Guitars - Open.wav`, Medium rebuild | `0x52688` | 16 / 22.05 | 48 | −3.14 / −15.24 | 0 |
| 1 | Palm-muted guitar / `Guitar:Bass/Guitars - Mute.wav` | `0x57C00` | 8 / 11.025 | 48 | −2.77 / −9.55 | 0 |
| 2 | Bass / `Guitar:Bass/Bass.wav` | `0x5A968` | 16 / 11.025 | 36 | −9.07 / −13.17 | 0 |
| 3 | Kick / `Drums/Kick.wav` | `0x5BCFC` | 16 / 11.025 | 36 | −2.53 / −14.34 | 2 |
| 4 | Snare / `Drums/Snare.wav` | `0x5DFEC` | 8 / 22.05 | 38 | −2.50 / −16.53 | 4 |
| 6 | Open hat / `Drums/Hihat Open.wav` | `0x606B4` | 8 / 22.05 | 46 | −9.47 / −26.50 | 14 |
| 7 | Crash / `Drums/Cymbal.wav` | `0x63618` | 8 / 22.05 | 49 | −7.18 / −22.50 | 18 |
| 8 | Ride / `Drums/Ride.wav` | `0x67B04` | 8 / 22.05 | 51 | −8.52 / −23.08 | 16 |
| 9 | China / `Drums/China.wav` | `0x6BFF0` | 8 / 22.05 | 52 | −6.02 / −23.55 | 18 |
| 10 | Tom 1 / `Drums/Tom 1.wav` | `0x704DC` | 8 / 11.025 | 48 | −2.50 / −19.64 | 7 |
| 11 | Tom 2 / `Drums/Tom 2.wav` | `0x71D50` | 8 / 11.025 | 47 | −2.50 / −14.96 | 7 |
| 12 | Tom 3 / `Drums/Tom 3.wav` | `0x735C4` | 8 / 11.025 | 43 | −2.50 / −17.04 | 7 |

Program 5 is an unused descriptor for the same open-hat PCM after closed-hat reclamation. The velocity curve selector is 0 except for bass (1). All playing layers have AR 31, D1R 0, D2R 0, DL 0, RR 31, fine tune 0, template direct send 7, template pan 0, and a ±12-semitone bend header. The open sample loops from frame 4,344 to 10,937, and bass from 1,830 to 2,503. Other roles use one-shot waveforms. The native tuning key is root plus 12 semitones for 22.05 kHz, or root plus 24 for 11.025 kHz, so the requested root plays at the sample's packed rate. The packed drum amplitude includes the established midpoint multiplier 0.957745 before integer rounding. Import gains, trims, fades, loop crossfades and this later drum adjustment are baked into PCM and are common to all routes that use those samples. There is no current per-song PCM multiplication.

The [JSON inventory](inventory.json) contains per-sample hashes, offsets, frame counts, tuning, historical gain provenance, the exact sequence hashes and per-instrument/per-layer note distributions, mean velocities, channel controls, envelopes, curve bytes, and captured TL/pan/send combinations. The [CSV](instrument-gain.csv) provides a flat version of the instrument-use inventory. [Importer and source names](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/import-level1-music.py#L15) · [Medium PCM and loop validation](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/validate_level1_guitar.py#L31) · [Midpoint curve and drum scaling](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/level1_music_mix.py#L16)

## Shared instruments at the SCSP

Values below are representative observed runtime registers at the cited velocities. dB is the nominal **TL-stage** sustain gain relative to packed PCM at full direct send, before envelope, pan and final mixing. The Drop and You Win cymbal rows use constant-velocity samples. The complete histograms and other observed TL values are in the inventory. Runtime slot records were sampled per video frame, so their histogram weights are keyed slot-frames, independent of the sequence note-count weights.

| Song | Shared instrument | Source / native velocity | Runtime TL | Other gain and routing | TL-stage gain |
|---|---|---:|---:|---|---:|
| Drop Zone | Open guitar, common attack | 76 | 51 | Program 0 TL 0, pan varies | −19.13 dB |
| Dance Metal | Open guitar, rhythm | 90 | 37 | Same template, centered | −13.88 dB |
| Dance Metal | Open guitar, lead | 90 | 37 + 79, parallel | One shared PCM, same sustain layer plus lead-only layer, captured centered | −12.56 dB nominal sum from observed TL |
| You Win | Open guitar, opening on both parts | 115 | 31 | Bank 5 program 0, template TL 5, centered | −11.63 dB |
| Drop Zone | Muted guitar, common attack | 76 | 51 | Program 1 TL 0 | −19.13 dB |
| Dance Metal | Muted guitar | 90 | 37 | Same template | −13.88 dB |
| Drop Zone | Bass, common attack | 76 | 39 | Dedicated bass curve | −14.63 dB |
| Dance Metal / You Win | Bass | 90 / 123 | 27 / 27 | Same dedicated curve | −10.13 dB |
| Drop Zone / Dance Metal / You Win | Kick | 127 / 90 / high-velocity 123–127 cue | 29 / 39 / 29 | Program 3 TL 2 | −10.88 / −14.63 / −10.88 dB |
| Drop Zone / Dance Metal / You Win | Snare, common loud attacks | 127 / 90 / 127 | 31 / 41 / 31 | Program 4 TL 4 | −11.63 / −15.38 / −11.63 dB |
| Drop Zone / Dance Metal | Open hat | 127 / 90 | 41 / 51 | Program 6 TL 14 | −15.38 / −19.13 dB |
| Drop Zone / Dance Metal / You Win | Crash | 127 / 90 / 127 | 45 / 55 / 29 | You Win template TL 2 instead of 18 | −16.88 / −20.63 / −10.88 dB |
| Drop Zone / You Win | China | 127 / 127 | 45 / 29 | You Win bank 5 alias like crash | −16.88 / −10.88 dB |
| Drop Zone | Ride | 127 | 43 | No Dance Metal or You Win ride | −16.13 dB |
| Drop Zone / Dance Metal / You Win | Toms 2 and 3 | Loud 121–127 / 90 / 127 | 33 / 43 / 33 | Same native templates | −12.38 / −16.13 / −12.38 dB |
| Drop Zone / You Win | Tom 1 | 125–127 / 125–127 | 33 / 33 | No Dance Metal Tom 1 | −12.38 dB |

The captured Dance Metal dry send is 7. Its pan command requests 80 for the lead, but captured DIPAN is 0 on both layers. The reference lead capture also returns DIPAN 0. Drop Zone uses CC10 48, 64 and 80 with observed DIPAN 19, 0 and 4 for open guitar. Its encoder places per-attack CC10 after program selection. Dance Metal places CC10 before program selection in its two setup blocks. Command order is a concrete difference to isolate in a later diagnostic. The available evidence establishes the pan mismatch in this driver/emulator path, with the precise responsible firmware instruction still unidentified. [Drop Zone packet generation](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/level1_audio.py#L61) · [Dance Metal setup order](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/dance-metal/convert.py#L146)

## Velocity and the signal path

1. **Authoring.** Drop Zone's pitched parts come from GP data with dynamics, accent and articulation adjustments made during the original import. Its drum source uses MIDI velocities, and the importer preserves retained drum velocities while enforcing gates and lane limits. In the current street SEQ, 866 of 1,001 open-guitar attacks and 1,191 of 1,233 muted-guitar attacks are velocity 76. Some guitar attacks use 49, 57, 65 and 88. All **1,604** Dance Metal source UltraBox MIDI attacks are velocity **90**, and every one survives into both approved SEQs, including the drums. No velocity normalization was applied. UltraBox reference synth effects, CC7, and 36 lead CC11 events are outside the native gain policy. You Win's packer copies source MIDI velocity and transposes the pitched keys. Its piano-roll authoring masters were outside this audit. [Drop Zone importer](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/import-level1-music.py#L63) · [Dance Metal velocity and gates](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/dance-metal/convert.py#L91) · [You Win importer](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/pack-bruce-victory-chug.py#L62)
2. **Native score.** Gated Sega SEQ packets carry key, velocity, gate and delta. CC32 followed by a program change selects the native TON descriptor. CC7, CC11, CC10, the sequence level and the descriptor's velocity selector are driver inputs. Samples resolve by adding the selected tone-bank base to the descriptor-relative address. This is one sequence format for all three works. The SH-2 loads the original SDDRV 2.10 machine code from the pinned Jo/SGL SDK, then submits transport and level commands. It does not interpret every note or scale its samples in the game loop. [Packet decoder](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/seq.py#L4) · [Driver load and transport](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/src/music.c#L492)
3. **Driver transfer.** Velocity is active. The shared TON curve bytes are `19 10 36 09 31 66 13 5d 7a 2b` (hex), and bass uses `19 10 3d 09 31 6c 13 5d 7c 2b`. Identical guitar tone, pan, CC7/11 and control volume give **v76 → TL51** and **v90 → TL37**. The v90 to v76 ratio is **1.83×** from the TL law, whereas the raw velocity ratio is 1.18×. It is inappropriate to treat velocity as a linear amplitude multiplier. The **exact general firmware velocity-to-TL expression**, including interpolation, rounding and interaction with arbitrary CC7/CC11 and port levels, was unavailable. The linked SDK provides an opaque 68000 driver image and the audit extracted the observed transfer points from register data. The historical midpoint probe also documents step coalescing across template values, so adding a desired number to a TON byte is insufficient to certify a hardware TL change. [Tone velocity table and layer packing](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/level1_audio.py#L100) · [Prior quantization probe](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/docs/level1-music-mix-pass1.md#L7)
4. **SCSP output.** For programmed register TL, nominal attenuation is `−0.375 × TL dB` and linear gain is `10^(-0.375 × TL / 20)`. The sampled Yabause 0.9.15 core implements the TL coefficient as `round(1024 × 10^(-0.3762 × TL / 20)) / 1024` before envelope rounding. A dry slot applies PCM pitch and loop, envelope and TL, then direct level and stereo pan. The summed channels feed the master/output stage. A template TL is one firmware input, not a separate attenuation to add a second time after reading the register. Sequence level 108 and CC7/CC11 127 are likewise inputs to the observed values. The table gives TL-stage gains and controlled relative comparisons. Absolute sample-to-DAC gain including hardware envelope timing, mixer rounding and analog output remains unavailable. [Yabause TL table and sample path](https://github.com/libretro/yabause/blob/8926b0c6c347f8c5c755911ddb0ac695420ffbf8/yabause/src/scsp.c#L4426)

## Dance Metal and You Win checks

- The Dance Metal rhythm emphasizes program 0 before the lead enters. At each lead gate the alias comprises one original-amplitude layer and one intentionally quieter layer. No additional sample exists, there is one bank reroute in each initialization block, and there is no extra SH-2 level multiplier. The descriptor's 44-step intentional attenuation becomes a 42-count difference in observed runtime TL. Summing the nominal adjacent dry-layer gains from the actual registers yields +1.31 dB relative to its primary layer. The six-second lead-only capture gives +1.26 dB RMS and +1.2 LU, consistent with a single boost. All tracks together peak at nine held slots in the revised score, versus seven in the original listening score. The earlier fixture estimated 16 with 50 ms tails and measured 15 keyed slots with injected music and SFX. There was no clipping there, and the audit does not certify a full-game hardware limit. [Phase 1B descriptor generation](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/dance-metal/phase1b.py#L23) · [Phase 1B native stress data](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/docs/dance-metal/phase1b-audit.json)
- Drop Zone has 4,902 attacks in its 277,920-tick street score and a measured 15 keyed slots. Dance Metal has 1,604 in 19,968 ticks and about **36 attacks per nominal second** versus **23** for Drop Zone. Faster attacks, different keys and gates, center placement, and the quieter drum balance can all affect perceived aggression. They cannot explain away the register-confirmed +5.25 dB guitar difference. There is no indication of a duplicated rhythm voice.
- You Win has **18 GTR1 and 19 GTR2 notes**, each spanning velocities **93–115** with 12 attacks at 115 per part. Its two parts share the same centered descriptor. Observed pooled guitar TL values are **31, 35, 37 and 39**. The crash and china hits use velocity 127 and the dedicated TL 2 descriptors. The cue has four crash hits and one china hit. Bass (14 attacks at velocity 123), kick, snare and all three toms retain bank 1. The same 78-note You Win sequence and 108 sequence level are used by Bruce and TIME UP. Their control IDs and handoffs differ, so coincident sound and timing can differ. Existing approved captures register **−15.6 LUFS** on both routes. The previous fix changed only alias address fields, restoring reads of the correct resident guitar and cymbal samples. Earlier capture evidence matches the other guitar registers either side of the repair. [You Win tone generation](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/tools/pack-bruce-victory-chug.py#L134) · [Victory sample-address repair](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/docs/victory-theme-guitar-repair-phase5a8/README.md#L16) · [Bruce and TIME UP transport](https://github.com/captshred/Mullet-Force-Saturn-Public/blob/cf776a6196ce2a85d16b91179630ef1af82bc541/src/music.c#L725)

## Listening measurements

Yabause libretro 0.9.15/HLE produced the 44.1 kHz stereo captures. Drop Zone used the original committed street SEQ, TON and fixed map in an isolated driver disc. Dance Metal and the integrated You Win cue came from the Phase 1B production-audio fixture. The lead A/B reuses the Phase 1B isolated captures. The approved full-scene Bruce and TIME UP captures come from the prior address-repair review and are separately labeled.

The three-second comparisons use the first audible entrance and representative mid/late windows. They keep the recorded levels, omit boot and transfer silence, and do not alter density or tempo. The longer metrics use the audible traversal or cue as available. Per-note conclusions come from registers and the matched lead A/B. Integrated and short-term loudness use FFmpeg EBU R128, true peak uses its oversampled meter, and RMS averages power across both channels. Crest factor is sample peak minus RMS in dB. A clipped-sample count counts rail-valued decoded samples and cannot rule out upstream analog or internal saturation.

| Capture | Duration | Peak dBFS / dBTP | RMS dBFS | LUFS-I | 3s LUFS range | Crest dB | Rail samples |
|---|---:|---|---:|---:|---|---:|---:|
| Drop Zone, audible traversal | 208.37 s | −5.39 / −5.3 | −21.05 | −19.5 | −21.3 to −16.8 | 15.66 | 0 |
| Dance Metal, first pass | 43.85 s | −5.54 / −5.5 | −19.44 | −16.8 | −18.1 to −15.8 | 13.90 | 0 |
| You Win, Phase 1B fixture | 3.17 s | −5.84 / −5.6 | −18.85 | −15.6 | −15.8 to −15.6 | 13.01 | 0 |
| You Win, approved Bruce | 3.17 s | −6.15 / −5.9 | −18.83 | −15.6 | −15.7 to −15.5 | 12.68 | 0 |
| You Win, approved TIME UP | 3.17 s | −5.85 / −5.6 | −18.83 | −15.6 | −15.8 to −15.6 | 12.98 | 0 |
| Lead only, reference | 6 s | −13.02 / −12.3 | −28.71 | −23.5 | −23.9 to −23.1 | 15.68 | 0 |
| Lead only, Phase 1B | 6 s | −11.77 / −11.0 | −27.45 | −22.3 | −22.6 to −21.8 | 15.68 | 0 |

Equal three-second entrance/middle/late windows measured **−21.3 / −19.7 / −20.0 LUFS** for Drop Zone and **−17.1 / −16.4 / −16.3 LUFS** for Dance Metal. The first three seconds of You Win measured **−15.6 LUFS**. This establishes a repeatable mix-level difference in these samples. The standalone Drop Zone fixture captured 208.37 seconds of audible material, then silence, despite a loop marker in the file. Its repeat behavior was unverified in this fixture, and its measured duration is the audible traversal only. The integrated game, physical hardware, and an isolated Drop Zone versus Dance Metal rhythm PCM A/B through the analog output remain unverified. [Machine-readable measurement windows](loudness.json)

- [Drop Zone diagnostic phrase](drop_phrase_12s.flac)
- [Dance Metal Phase 1B listening capture](../../downloads/dance-metal/dance-metal-phase1b.flac)
- [You Win, Phase 1B audio fixture](you_win_phase1b_full_cue.flac)
- [Lead reference](lead_reference_6s.flac) · [Lead boost](lead_boost_6s.flac)

## Ranked recommendations for a later approved mix pass

1. **Calibrate the shared guitar and drum reference first.** A/B Dance Metal rhythm and mute at **−4.50 to −5.25 dB** from their current registers, equivalent to **+12 to +14 programmed TL counts** around TL 37. TL 51 is the directly verified Drop Zone v76 anchor. Use a song-local gain or velocity policy so Drop Zone stays protected, and verify the resulting register because template counts quantize. Keep relative percussion accents, with a first audition at present drum levels. A separate small drum lift is an artistic choice if the mix still feels light. The raw Drop Zone-to-Dance Metal drum delta is **10 TL counts / 3.75 dB** and is a comparison ceiling for an audition, since a blanket lift can reduce headroom.
2. **Resolve the lead pan discrepancy independently of level.** Compare CC10 immediately before and after program selection in an authorized probe and require the intended DIPAN in the register trace. Preserve a lead-to-rhythm offset around **+1.2 dB** if preferred in listening. If later work can create roughly **3–4 TL counts** of lead-only headroom under a common guitar reference, test a one-voice equivalent against the safe Phase 1B mix and its measured stereo placement. Do not use a PCM edit on the shared open guitar to correct lead-only balance.
3. **Decide how much louder the jingle should be.** Treat its stronger velocities and cymbal aliases as intentional until approved otherwise. A useful A/B is **−2 to −3 dB** on the cue, or about **+6 to +8 effective TL counts** as an initial per-instrument test. If cymbals dominate, audition **−1.5 to −3 dB** on the bank-5 cymbal aliases alone (**+4 to +8 effective TL counts**). Compare both triggers using the same settings. The address repair is a confirmed historical defect already corrected. The preferred cue-to-stage loudness is a subjective decision.
4. **Make calibration auditable across songs.** Keep fixed reference settings for the music control and channel defaults, and publish a measured velocity-to-register lookup for open, mute, bass and percussion at common levels. Preserve intended musical dynamics and source note data. Compare representative matched-duration windows as well as complete forms. Recheck real gameplay with concurrent music, impact, ball and other effects, measure peak and true peak, and track keyed plus releasing voices against the 32 physical slots. Use the confirmed Drop Zone mix as the listening anchor, with repeatable headroom checks before adopting changes.

This branch contains diagnostic documentation and derived listening excerpts only. The production scores, sample banks, driver and game code match their audited inputs.
