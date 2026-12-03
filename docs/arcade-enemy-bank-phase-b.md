# Mega Arcade enemy bank Phase B

The optional Phase B profile starts at THE ONE, commit
`3144e6acfcd2096a62d7d5d77e6ad0e67707ced1`. Only the phase-specific profile
enables the new bank. The exterior game and combat simulation use their original
code paths. Roxie has a scripted idle and skating sample with no hitbox, AI,
encounter quota, or gameplay slot.

## Allocation

| Area or reserve | Texture bytes | Definitions |
| --- | ---: | ---: |
| Shared prefix | 265,920 | 141 |
| Exterior props suffix prefix | 28,480 | 11 |
| Street enemies alone | 139,136 | 37 |
| Bruce alone | 162,240 | 20 |
| Street total | 433,536 | 189 |
| Bruce total | 456,640 | 172 |
| Roxie, including effects | 71,680 | 41 |
| Arcade currently resident | 337,600 | 182 |
| Currently free in arcade | 120,888 | 73 |
| Eugene reserve | 71,680 | Estimate 41 at Roxie's strip count |
| Arcade props and effects reserve | 16,384 | Set when props are authored |
| Free bytes after both reserves | 32,824 | 32 before props, if Eugene uses 41 |

The exterior group contains the three DR destructible states, car, Mullet
Juice, five rat-bird poses and their lookup table. It stays put across
street-to-Bruce swaps. Arcade entry releases 190,720 bytes against Bruce or
167,616 bytes against the street before loading Roxie. The shared prefix
retains the original hero, weapon, HUD and shared effect payloads. Its
registrations are stable across transitions. The existing suffix manager
checks persistent metadata and shared palette 4, waits three VBlanks and
requires VDP1 completion before reclaim. Exterior checkpoint selection
installs the appropriate exterior bank while rendering and simulation are
paused, then restores the panorama and music before resuming.

## Sprite conversion

The 20 unique character poses plus two effects use 41 indexed8 rectangles.
Horizontal bands remove transparent area without changing opaque coverage,
placement, or Roxie's 87-pixel standing height. All four skating poses remain.
The fourth idle time slot reuses the medium bubble pose, the gum recovery can
reuse idle, and jump landing recovery can reuse the skating glide. The preview
draws idle and skate only. Source art and the original-to-indexed comparison
are private. The two public COMBAT payloads contain only hardware-ready
texels and palette entries derived from the private approved source commit
`27e8f87f5baf96bcdf6507ac4cc8669391089f7b`.

The loader reads at most 39,488 bytes in one chunk. Slot 2 is Roxie's palette.
Slot 3 has the developer hit-flash preview until Eugene is installed. Arcade
exit restores Ricky's base and flash palettes before exterior enemy
installation. Eugene will require a flash treatment that does not evict
either active enemy palette. Slot 4 remains shared with hero weapons.

## Startup allocation check

The original Phase B startup passed the definition check at 189 but compared
433,536 accounted bytes against 418,176. The older expectation omitted the
15,360-byte MF-88 because the historical animation query did not include
that upload. Phase B counts the MF-88 in the exterior bank. Startup now
checks the complete exterior prefix plus the selected street bank. E733
shows actual and expected definitions and bytes on separate lines.

| Boot uploads in order | Definitions | Aligned bytes |
| --- | ---: | ---: |
| Shared hero, HUD, weapon, and effects textures and views | 135 | 217,280 |
| Shared heavy knockback | 6 | 48,640 |
| Exterior destructible states | 3 | 9,216 |
| MF-88 car | 1 | 15,360 |
| Mullet Juice pickup | 1 | 1,536 |
| Rat-bird poses and lookup table | 6 | 2,368 |
| Corporate Punk textures | 14 | 33,024 |
| Ricky textures | 23 | 106,112 |
| **Startup total** | **189** | **433,536** |

Run `python3 tools/audit-sprite-memory.py` after staging a native Phase B
build. It runs the actual startup loader and registers the staged
textures in a host VDP1 allocation mock. It checks each group above,
the sprite cursor, the runtime accounting query and successful boot.
The Phase B manual workflow runs this check alongside the lifecycle test.

## Validation and manual build

`python3 tools/test-arcade-enemy-bank.py` exercises the production swap manager
and actual Roxie binary loader with mocked VDP1 registers. It measures 48
successful bank swaps, validates definition counts and the registered byte
ends, checks for stale Roxie draws during the drain, preserves the shared
definitions and weapon palette, and verifies rollback after injected load
failure. Exterior fixture allocations are derived from the baseline and
modeled by the harness. SH-2 syntax checks use the pinned Jo headers.

For a manual GitHub Actions run, choose **Manual Saturn playtest build** on
`feature/arcade-enemy-bank-phase-b`, select `arcade-enemy-bank-phase-b` as
the profile and specify the feature commit SHA as `source_ref`. Developer
mode is enabled by the profile. Inspect the arcade checkpoint, return to
a street checkpoint, repeat the round trip through Bruce, and compare live
VDP1 diagnostics, palettes and frame timing. The host allocation figures
do not establish emulator or hardware frame pacing, CRAM display quality,
or final linked high-work-RAM fit.
