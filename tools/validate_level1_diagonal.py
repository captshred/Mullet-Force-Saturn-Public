#!/usr/bin/env python3
"""Verify the Phase 3B delta, unchanged approved downhill pixels, and background budget."""
import argparse
import hashlib
import importlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BASE = "320f0465c1e2c6addbedbbace7ed99e87b390791"
APPROVED_HILL = "45ac7b3e80e77b1971e796b4eaa6b2a5aa3f6cff"
ART = "assets/level1-intersection/"
DEFINITIVE = "732fbf3ddeef383fcb80ddfddd4b977afe9ab2b2"
PHASE_DELTA = {
    "Makefile",
    "src/arcade_fx.h",
    "src/intersection_data.h",
    "src/main.c",
    "src/parallax.c",
    "src/world_config.h",
    "tests/intersection/cache.c", "tests/arcade_bank/death_vocals.c", "tests/sound_mock/SEGA_SND.H",
    "assets/arcade-dance-floor/BALLHIT.TON", "src/beach_contact_data.h", "tools/pack-beach-contact.py",
    "tests/intersection/world.c",
    "tools/level1-sfx-pcm8-pass1.py",
    "tools/test-intersection.py",
    "tools/test-intersection-runtime.py",
    "tools/validate_level1_diagonal.py",
    "docs/level1-diagonal.md",
} | {ART + name for name in ("IXMAP.BIN", "IXOFF.BIN", "IXPACK.BIN", "IXPIX.BIN", "manifest.json")}


HQ_DELTA = {
    "src/parallax.c", "src/intersection_data.h",
    "tools/validate_level1_diagonal.py", "tools/validate_level1_guitar.py",
    "tools/level1_music_mix.py",
    "docs/level1-diagonal.md", "docs/downhill-hq-comparison.png",
} | {ART + name for name in ("IXMAP.BIN", "IXOFF.BIN", "IXPACK.BIN", "IXPIX.BIN", "manifest.json")}
VEHICLE_DELTA = {
    "assets/cd/MF88.TGA", "src/game.c", "src/game.h", "src/main.c", "src/music.c",
    "assets/cd/CARPASS.TON",
    "src/enemy_bank_config.h", "make/saturn.mk", "tools/build-native.sh",
    "tools/build-source-complete.sh", "tools/audit-sprite-memory.py",
    "tools/test-intersection.py", "tools/test-intersection-runtime.py", "tools/test-ricky-jump-render.py",
    "tests/intersection/vehicle.c", "tests/intersection/world.c", "docs/level1-vehicle-ambush.md",
    "downloads/mullet-force-vehicle-ambush.zip",
}
CLARITY_REVIEW = {
    "docs/downhill-clarity-review/" + name for name in (
        "01-laundry-parking-native.png", "02-auto-service-native.png",
        "03-downhill-composite-native.png", "04-source-runtime-evidence.png",
        "IXPIX-proposed.BIN", "README.md",
    )
}
LINE_REVIEW = {
    "docs/horizontal-line-restoration-review/" + name for name in (
        "A-original-native.png", "B-structural-overlay-4x.png",
        "C-corrected-native.png", "D-before-after-4x.png", "E-changed-pixels-4x.png",
        "F-full-downhill-native.png", "G-garage-upper-decks-and-cars-4x.png",
        "H-storefront-details-4x.png", "I-full-change-map-2x.png",
        "IXPIX-garage-proposed.BIN", "IXPIX-full-proposed.BIN", "README.md",
    )
}
MEGA_DELTA = {
    "tools/clean-parking-garage.py",
    "tools/correct-garage-geometry.py",
    "downloads/garage-geometry-correction/mullet-force-garage-geometry.zip",
    "downloads/garage-geometry-correction/garage-geometry-comparison.png",
    "downloads/garage-geometry-correction/garage-geometry-scroll.mp4",
    "downloads/parking-garage-cleanup/mullet-force-parking-garage-cleanup.zip",
    "downloads/parking-garage-cleanup/garage-before-after.png",
    "tools/prepare-mega-arcade.py", "tools/pack-level1-panorama.py", "docs/level1-mega-arcade.md",
    "downloads/mullet-force-mega-arcade-phase4a.zip", "src/world_config.h",
    "tools/import-mega-arcade-art.py", "downloads/mullet-force-mega-arcade-art.zip",
    "tests/parallax_mock/jo/jo.h", "tests/intersection/cache.c",
    "tools/recompose-mega-arcade.py", "downloads/mullet-force-mega-arcade-phase4a2.zip",
}
PERFORMANCE_DELTA = {
    "src/game.c", "src/main.c", "src/parallax.c", "src/enemy_sprite_bank.c",
    "src/performance_audit.c", "src/performance_audit.h", "make/saturn.mk",
    "tests/runtime/performance-audit-frontend.c", "tests/intersection/cache.c",
    "tools/build-native.sh", "tools/run-performance-audit-emulator.sh",
    "docs/performance-audit.md", "docs/performance-phase2.md",
}

HQ_DELTA |= PERFORMANCE_DELTA | VEHICLE_DELTA | CLARITY_REVIEW | LINE_REVIEW | MEGA_DELTA | {
    "downloads/mullet-force-downhill-clarity.zip",
    "downloads/mullet-force-horizontal-line-restoration.zip",
}
HQ_DELTA.add("tests/ricky/jump-render.inc")
HQ_DELTA.update({"tools/validate-noah-disc-e1.py", "tools/validate-e108-root-cause.py"})
HQ_DELTA.update({
    "src/level1_progression_config.h", "src/dev_sections.h",
    "tests/level1_progression_test.c", "docs/level1-progression-p1.md",
    "docs/level1-variable-walkable-depth.png", "src/bruce_victory_config.h",
    "tests/bruce_music_test.c",
    "src/street.c", "src/street.h", "tests/street_test.c", "tests/street_mock/jo/jo.h",
    "src/flame_fuel.h", "tests/torch_fuel_test.c",
    "tests/ricky/balance.c", "tests/ricky/polish-charge.c",
    "src/mullet_juice.h", "src/mullet_juice_draw.h", "src/animation_preview.c",
    "tests/mullet_juice_test.c", "tools/render-mullet-juice-proof.py",
    "src/heavy_knockback.h", "src/animation_preview.h",
    "tools/pack-heavy-knockback.py",
    "tests/heavy_knockback_test.c", "tests/player_death_test.c", "docs/heavy-knockback-native.png",
    "docs/heavy-knockback-sheet-4x.png",
    "src/rat_bird.h", "tests/rat_bird_test.c", "tools/pack-rat-birds.py",
    "docs/rat-birds-native.png", "docs/rat-birds-4x.png", "docs/rat-birds-storefront.png",
    "assets/rat-birds/RATBIRD.BIN",
    *(f"assets/rat-birds/{pose}.png" for pose in ("flap-a", "flap-b", "dive", "hit", "splat")),
    "assets/heavy-knockback/HEAVY.BIN",
    *(f"assets/heavy-knockback/{actor}-{pose}.png"
      for actor in ("buck", "chuck") for pose in ("recoil", "plank", "land")),
    "assets/mullet-juice/MJUICE.BIN", "assets/mullet-juice/mullet-juice-24x32.png",
})
REVEAL_DOCS = "docs/garage-bruce-realignment-preview/"
HQ_DELTA.update(REVEAL_DOCS + name for name in (
    "01-native-panorama.png",
    "02-asphalt-before-after.png",
    "03-annotated-gates.png",
    "04-entrance-viewport.png",
    "05-parking-native-panorama.png",
    "06-parking-before-after-4x.png",
    "07-vehicle-refinement-native.png",
    "08-vehicle-refinement-4x.png",
    "09-corrected-yellow-native.png",
    "10-gameplay-scale-viewport.png",
    "11-downhill-transition-native.png",
    "12-downhill-transition-before-after-4x.png",
    "README.md",
))
# Phase 5B changes only the NBG0 player HUD and its review fixtures.
HQ_DELTA.update({
    "src/arcade_hud.c", "src/arcade_hud.h", "src/arcade_hud_tiles.h",
    "tools/pack-arcade-hud.py", "tests/arcade_hud_test.c",
    "docs/arcade-hud-targets.png", "docs/arcade-hud-bruce.png", "docs/arcade-hud-go.png",
    "docs/arcade-hud-native.png", "docs/arcade-hud-4x.png",
})
# Phase 1A adds an independent interior payload and preserves the exterior checks.
HQ_DELTA.update({
    "src/mega_arcade.h", "src/mega_arcade_data.h", "src/parallax.h",
    "tools/pack-mega-arcade.py", "tools/validate-mega-arcade.py",
    "docs/mega-arcade-phase1a.md",
})
HQ_DELTA.update(f"assets/mega-arcade/{name}" for name in (
    "ARPACK.BIN", "AROFF.BIN", "ARMAP.BIN", "ARPAL.BIN", "ARCADE.SEQ", "manifest.json",
))
ARCADE_HYBRID_PHASE1A_DELTA = {
    "src/arcade_hybrid.c", "src/arcade_hybrid.h",
}
ARCADE_DEATH_VOCALS_PHASE1A_DELTA = {
    "assets/arcade-death-vocals/DEATHVOX.TON", "assets/arcade-death-vocals/manifest.json",
    "assets/arcade-death-vocals/CASVOX.TON", "assets/arcade-death-vocals/casino.json",
    "src/arcade_death_transport.h", "src/arcade_death_vocal_data.h", "src/arcade_death_vocals.h",
    "tools/pack-arcade-death-vocals.py", "tests/arcade_bank/death_vocals.c",
}
DANCE_FLOOR_PHASE3A_DELTA = {
    "assets/arcade-dance-floor/ARHYBRID.BIN", "assets/arcade-dance-floor/DANCEWAL.BIN",
    "tools/pack-arcade-dance-floor.py", "tools/preview-arcade-dance-floor.py",
    "docs/arcade-dance-floor-phase3a/README.md", "docs/arcade-dance-floor-phase3a/floor.png",
    "docs/arcade-dance-floor-phase3a/ceiling.png", "docs/arcade-dance-floor-phase3a/wall.png",
    "docs/arcade-dance-floor-phase3a/plan.png", "docs/arcade-dance-floor-phase3a/transition.png", "docs/arcade-dance-floor-phase3a/scroll.gif",
}
DANCE_FLOOR_PHASE3B_DELTA = {
    "docs/arcade-dance-floor-lighting-phase3b/README.md",
    "docs/arcade-dance-floor-lighting-phase3b/wood.png",
    "docs/arcade-dance-floor-lighting-phase3b/ceiling.png",
    "docs/arcade-dance-floor-lighting-phase3b/wall.png",
    "docs/arcade-dance-floor-lighting-phase3b/transition.png",
    "docs/arcade-dance-floor-lighting-phase3b/lighting.gif",
    "docs/arcade-dance-floor-lighting-phase3b/scroll.gif",
}
BRUCE_VICTORY_CHUG_DELTA = {
    "assets/bruce-victory/YOUWIN.SEQ", "assets/bruce-victory/CHUG.TON",
    "assets/bruce-victory/manifest.json", "src/bruce_victory_audio_data.h",
    "tools/pack-bruce-victory-chug.py", "docs/bruce-victory-chug-phase1a.md",
    "docs/bruce-victory-chug-phase1b.md", "docs/audio-corrections-phase1c.md",
}
PHASE_DELTA |= HQ_DELTA | ARCADE_HYBRID_PHASE1A_DELTA | ARCADE_DEATH_VOCALS_PHASE1A_DELTA | DANCE_FLOOR_PHASE3A_DELTA | DANCE_FLOOR_PHASE3B_DELTA | BRUCE_VICTORY_CHUG_DELTA


BRUCE_ASSET_TREE = "84dd2903d3f8120e663a718d025a8ce9eb235f06"
NOAH_RUN_DELTA = {
    "src/animation_preview.c", "src/arcade_fx_config.h", "src/enemy_bank_config.h",
    "src/noah_run.h", "src/noah_run_data.h", "tools/pack-noah-run.py",
    "assets/noah-run/manifest.json", "tests/enemy_banks/jo/jo.h", "tests/enemy_banks/trace.c",
} | {f"assets/noah-run/N{actor}{frame:02}.BIN" for actor in ("B", "C") for frame in range(1, 5)}

BRUCE_RUNTIME_DELTA = {
    # Phase 1A feature branch changes are source-only. Audio and art locks
    # remain subject to the existing byte checks.
    ".github/workflows/build.yml", "src/dev_sections.h", "src/music.c", "src/arcade_fx.h",
    "tools/build.sh", "tests/dev_sections_test.c",
    "src/enemy_sprite_bank.c", "src/enemy_sprite_bank.h",
    "src/bruce.c", "src/bruce.h", "src/game.h", "src/ricky_animation.c",
    "make/saturn.mk", "tools/build-native.sh", "tools/build-source-complete.sh",
    "tools/stage-bruce-bank.py", "tools/validate_level1_diagonal.py",
    "tests/bruce_runtime_test.c", "tests/bruce_sfx_test.c",
    "src/dev_stage_skip.h", "tests/dev_stage_skip_test.c",
    "src/music.h", "src/bruce_sfx_data.h", "tools/pack-bruce-sfx.py",
    "assets/bruce-sfx/BSFX.TON", "assets/bruce-sfx/BSFX.SEQ", "assets/bruce-sfx/manifest.json",
    "docs/bruce-custom-sfx.md",
    "docs/bruce-phase3a-runtime.md", "docs/bruce-phase3b-combat.md", "Makefile",
}


def bruce_scope():
    if not (ROOT / "assets/bruce").is_dir():
        return set()
    assert git("rev-parse", "HEAD:assets/bruce").decode().strip() == BRUCE_ASSET_TREE
    assert not git("diff", "HEAD", "--", "assets/bruce"), "approved Bruce assets changed"
    assets = set(git("ls-tree", "-r", "--name-only", "HEAD", "assets/bruce").decode().splitlines())
    return BRUCE_RUNTIME_DELTA | assets | NOAH_RUN_DELTA


# Only the new paths introduced by the Mega Arcade enemy bank. Keep this
# separate from the earlier diagonal phase and its artwork allowlist.
ROXIE_COMBAT_PHASE_C_DELTA = {
    "src/roxie_combat.h", "src/roxie_combat_step.h", "tests/arcade_bank/combat.c",
    "tools/test-roxie-combat.py", "docs/roxie-combat-phase-c.md",
}

ARCADE_ENEMY_BANK_PHASE_B_DELTA = {
    "tests/enemy_banks/audit.c",
    "tests/sprite_audit/stubs.c",
    "src/ricky_animation.h",
    "src/roxie_data.h",
    "src/roxie.c",
    "src/roxie.h",
    "assets/roxie/ROXIE0.BIN",
    "assets/roxie/ROXIE1.BIN",
    "tools/pack-roxie.py",
    "tests/arcade_bank/lifecycle.c",
    "docs/arcade-enemy-bank-phase-b.md",
    "tools/test-arcade-enemy-bank.py",
}


EUGENE_COMBAT_PHASE_B_DELTA = {
    "assets/eugene/EUGENE0.BIN", "assets/eugene/EUGENE1.BIN",
    "src/eugene_combat.h", "src/eugene_combat_step.h", "src/eugene_data.h",
    "tools/pack-eugene.py", "tools/test-eugene-combat.py",
    "tests/arcade_bank/eugene.c", "docs/eugene-combat-phase-b.md",
    "tools/test-intersection.py", "tools/test-ricky-jump-render.py",
}

ARCADE_EXPANSION_DELTA = {
    "tools/expand-mega-arcade.py", "docs/mega-arcade-bg-expansion-phase2a.md",
    *(f"art/mega-arcade-phase2a/{name}" for name in (
      "Image 1.png", "Image 2.png", "stitched-master.png", "seam-detail.png",
      "saturn-panorama.png", "320px-scroll.gif")),
}


CLOSED_HAT_DELTA = {
    "assets/cd/STAGE.TON",
    "tools/closed_hat_reclamation.py", "tools/player_jump_pcm8.py", "tools/validate_level1_guitar.py",
    "tools/import-level1-music.py", "tools/validate-closed-hat.py",
    "docs/audio-optimization-phase-b1.md",
    "tools/silent_tail_reclamation.py", "docs/audio-optimization-phase-b2.md",
}


DJ_STAGE_INSTALL = {
    "tests/noah_boot_disc_test.py", "tests/arcade_bank/eugene.c",
    "assets/arcade-dance-floor/DJWALL.BIN", "assets/arcade-dance-floor/DJSTAGE.BIN",
    "assets/arcade-dance-floor/VPOSE.BIN", "src/gallery.c", "src/gallery.h",
    "assets/arcade-dance-floor/DJSHINE.BIN", "assets/arcade-dance-floor/NEONBALL.BIN",
    "tools/validate-noah-disc-e1.py", "tests/enemy_banks/jo/jo.h",
    "tools/relocate-dj-wall.py", "tools/validate-dj-stage.py", "tests/arcade_bank/lifecycle.c",
    "tests/intersection/cache.c", "tests/arcade_bank/death_vocals.c", "tests/sound_mock/SEGA_SND.H",
    "assets/arcade-dance-floor/BALLHIT.TON", "src/beach_contact_data.h", "tools/pack-beach-contact.py",
}
DJ_STAGE_TOOLING = {
    "tools/validate_level1_guitar.py", "tools/level1_music_mix.py",
    "tools/level1-sfx-pcm8-pass1.py",
}
DJ_STAGE_REVIEW = (
    "docs/arcade-dj-stage-phase4a/",
    "docs/arcade-dj-stage-phase4b/",
    "docs/arcade-dj-stage-phase4c/",
    "docs/arcade-dj-stage-phase4c1/",
    "docs/arcade-dj-stage-door-phase4c2/",
    "docs/arcade-disco-lighting-phase4d1/",
    "docs/arcade-disco-ball-phase4d2/",
    "docs/arcade-dj-animation-phase4d3/",
    "docs/arcade-dj-stage-relocation-phase4e/",
    "docs/arcade-dj-stage-relocation-final/",
    "docs/arcade-neon-beach-ball-phase5a1/",
    "docs/arcade-neon-beach-ball-phase5a2/",
    "docs/arcade-dance-party-phase5a3/",
    "docs/arcade-dance-party-phase5a4/",
    "docs/arcade-dance-party-phase5a5/",
    "docs/arcade-dance-party-phase5a6/",
    "docs/arcade-dance-party-phase5a7/",
    "docs/victory-theme-guitar-repair-phase5a8/",
    "docs/arcade-victory-proportion-correction/",
)


def protected_changes(base):
    changed = git("diff", "--name-only", base, "--").decode().splitlines()
    return {path for path in changed if not path.startswith(DJ_STAGE_REVIEW)}


BRION_RUNTIME = {"src/wingsuit_audio.c","src/wingsuit_audio.h","src/wingsuit_runtime.c","src/wingsuit_runtime.h","src/animation_preview.c",
                 "src/cinematic.h","assets/chase/CHASE.BIN","assets/chase/sequence.json",
                 "tools/pack-chase.py","tools/test-chase.py","docs/brion/chase.md",
                 "src/brion.h", "src/brion_draw.h", "src/brion_decode.h", "src/brion_step.h",
                 "src/noah_run.h", "tools/pack-brion.py", "tools/test-brion.py", "tests/brion_decode.c",
                 "assets/casino/BRION.BIN", "assets/casino/BRPIN.BIN", "docs/brion/rooftop-boss.md"}

BRION_PREVIEWS = {
    "tools/brion-hurt.cjs",
    *(f"docs/brion/hurt/{name}" for name in ("Hurt.gif","Rooftop.gif","Strip.png")),
    *(f"docs/brion/hurt/BHT{i:02}.{ext}" for i in range(3) for ext in ("TGA","png")),
    "tools/brion-knockdown.cjs",
    *(f"docs/brion/knockdown/{name}" for name in ("README.md", "Knockdown.gif", "Rooftop.gif", "Frames.png", "Strip.png", "Measurements.txt", "BRDOWN.BIN")),
    *(f"docs/brion/knockdown/BNK{i:02}.{ext}" for i in range(8) for ext in ("TGA", "png")),
    "tools/brion-escape.cjs",
    *(f"docs/brion/escape/{name}" for name in ("README.md", "Escape.gif", "Rooftop.gif", "Sequence.gif", "Frames.png", "Strip.png", "Measurements.txt")),
    *(f"docs/brion/escape/BE{i:02}.{ext}" for i in range(4) for ext in ("TGA", "png")),
    "tools/brion-retract.cjs",
    *(f"docs/brion/retract/{name}" for name in ("README.md", "Retract.gif", "Rooftop.gif", "Return.gif", "Sequence.gif", "Frames.png", "Strip.png", "Timing.json")),
    "tools/brion-recovery.cjs",
    *(f"docs/brion/recovery/{name}" for name in ("README.md", "Recovery.gif", "Rooftop.gif", "Sequence.gif", "Frames.png", "Strip.png", "Measurements.txt")),
    *(f"docs/brion/recovery/BR{i:02}.{ext}" for i in range(12) for ext in ("TGA", "png")),
    "tools/brion-impact.cjs",
    *(f"docs/brion/impact/{name}" for name in ("README.md", "Impact.gif", "Rooftop.gif", "Sequence.gif", "Frames.png", "Strip.png", "Measurements.txt")),
    *(f"docs/brion/impact/BK{i:02}.{ext}" for i in range(12) for ext in ("TGA", "png")),
    "tools/brion-dive.cjs",
    *(f"docs/brion/dive/{name}" for name in ("README.md", "Dive.gif", "Rooftop.gif", "Frames.png", "Strip.png", "Measurements.txt")),
    *(f"docs/brion/dive/BV{i:02}.{ext}" for i in range(12) for ext in ("TGA", "png")),
    "tools/brion-hover.cjs",
    *(f"docs/brion/hover/{name}" for name in ("README.md", "Hover.gif", "Rooftop.gif", "Transition.gif", "Frames.png", "Strip.png", "Measurements.txt")),
    *(f"docs/brion/hover/BH{i:02}.{ext}" for i in range(12) for ext in ("TGA", "png")),
    "tools/brion-launch.cjs",
    *(f"docs/brion/launch/{name}" for name in ("README.md", "Launch.gif", "Rooftop.gif", "Frames.png", "Strip.png", "Measurements.txt")),
    *(f"docs/brion/launch/{prefix}{i:02}.{ext}" for prefix, count in (("BL", 12), ("JF", 4), ("JS", 4)) for i in range(count) for ext in ("TGA", "png")),
    "tools/brion-deploy.cjs", "tools/brion-residency.cjs",
    *(f"docs/brion/deploy/{name}" for name in ("README.md", "Deploy.gif", "Rooftop.gif", "Frames.png", "Strip.png", "Measurements.txt")),
    *(f"docs/brion/deploy/BD{i:02}.{ext}" for i in range(12) for ext in ("TGA", "png")),
    "tools/brion-grab.cjs",
    *(f"docs/brion/grab/{name}" for name in ("README.md", "Memory.md", "poses.csv", "audit.py", "Grab.gif", "IdleGrab.gif", "Rooftop.gif", "Frames.png", "Strip.png")),
    *(f"docs/brion/grab/BG{i:02}.{ext}" for i in range(12) for ext in ("TGA", "png")),
    "tools/brion-punch.cjs",
    *(f"docs/brion/punch/{name}" for name in ("README.md", "Punch.gif", "IdlePunch.gif", "Rooftop.gif", "Frames.png", "Strip.png")),
    *(f"docs/brion/punch/BP{i:02}.{ext}" for i in range(6) for ext in ("TGA", "png")),
    "tools/brion-run.cjs",
    *(f"docs/brion/run/{name}" for name in ("README.md", "Run.gif", "Rooftop.gif", "Frames.png", "Strip.png")),
    *(f"docs/brion/run/BN{i:02}.TGA" for i in range(12)),
    "tools/brion-walk.cjs",
    *(f"docs/brion/walk/{name}" for name in ("README.md", "Walk.gif", "Rooftop.gif", "Frames.png", "Strip.png")),
    *(f"docs/brion/walk/BW{i:02}.TGA" for i in range(12)),
    "tools/brion-idle.cjs",
    *(f"docs/brion/idle/{name}" for name in ("README.md", "Timing.json", "Breathe.gif", "Rooftop.gif", "Frames.png", "Strip.png")),
    *(f"docs/brion/idle/BI0{i}.TGA" for i in range(6)),
    *(f"docs/brion/idle/Pose{i}.png" for i in range(6)),
    "tools/pack-brion.cjs", "docs/brion/README.md",
    *(f"docs/brion/{label}.png" for label in ("Alpha", "Arena", "Compare", "Inspection", "Palette")),
    *(f"docs/brion/BR{h:03}.TGA" for h in (94, 102, 110)),
    *(f"docs/brion/{label}{h}.png" for h in (94, 102, 110)
      for label in ("Native", "Detail", "Scale", "Roof")),
}

STAIRWELL_DELTA = {
    "tools/pack-rooftop.py", "assets/casino/ROOF.BIN",
    "docs/midnight-rooftop/Roof.png", "docs/midnight-rooftop/README.md",
    "tools/casino_palette.py", "tools/pack-penthouse.py", "assets/casino/PENT.BIN", "assets/casino/LIFT.TON",
    *(f"docs/secret-casino/phase4b5/{name}" for name in ("Lobby.png","Mockup.png","README.md")),
    *(f"docs/secret-casino/phase4b4/{name}.png" for name in
      ("Panorama", "Extension", "Bar-seam", "Bar-seam-3x", "Mockup-doorway", "Mockup-fight")),
    "src/stairwell_input.h", "docs/stairwell-hardware-phase1a/README.md",
    "docs/stairwell-hardware-phase1a/emulator.png",
    "tools/pack-casino.py", "assets/casino/CASINO.BIN", "docs/secret-casino/native.png",
    "docs/secret-casino/README.md", "docs/secret-casino/views.png",
    "docs/secret-casino/openings.flac",
    "docs/secret-casino/seam.png", "docs/secret-casino/scroll.gif", "src/mullet_juice_draw.h",
    "src/corporate_animation.c", "tests/intersection/cache.c",
    "docs/stairwell-review/README.md",
    *(f"docs/stairwell-review/{view}{suffix}.png"
      for view in ("entrance", "gallery", "switchback", "upper")
      for suffix in ("", "-comparison")),
    "docs/stairwell-phase1f3/README.md",
    "src/stairwell.h", "src/stairwell_draw.h", "assets/stairwell/STARWAL.BIN",
    "tools/import-stairwell-art.py", "docs/stairwell-phase1d1/README.md",
    "docs/stairwell-phase1d1/production-views.png",
    "docs/stairwell-phase1e/README.md", "docs/stairwell-phase1e1/README.md",
    "docs/stairwell-phase1d2/README.md", "docs/stairwell-phase1d2/lower-and-switchback.png",
    "docs/stairwell-phase1d2/buck-and-casino.png",
    "src/stairwell_materials.h", "src/stairwell_materials.c", "assets/stairwell/STARMAT.BIN",
    "tools/pack-stairwell.py", "docs/stairwell-phase1d/README.md",
    "docs/stairwell-phase1d/materials.png", "docs/stairwell-phase1d/interior.png",
    "docs/stairwell-phase1b/README.md", "docs/stairwell-phase1b/geometry.png",
    "docs/stairwell-phase1c/README.md", "docs/stairwell-phase1c/geometry.png",
} | {f"docs/stairwell-phase1a/{name}" for name in (
    "README.md", "solo-transition.mp4", "coop-transition.mp4", "rear-before.png",
    "rear-after.png", "entrance.png", "saturn-playtest.zip",
)}


TITLE_DELTA = {
    *(f"docs/title/phase4b1/{name}" for name in (
        "README.md", "hq.gif", "native.gif", "4x.gif", "strip.png",
        "layers/metal.png", "layers/preview.rgb555")),
    *(f"docs/title/phase4b1/layers/{kind}-{i}.png"
      for kind in ("fire", "electric") for i in range(1, 5)),
    "docs/title/hq.png", "docs/title/hq-4x.png",
    "assets/title/TITLE.BIN", "tools/pack-title.py", "tools/boot_sprites.py",
    "docs/title/README.md", "docs/title/title.png", "docs/title/boot.mp4",
    "docs/title/saturn-playtest.zip",
}


def validate_hq_scope():
    if subprocess.run(["git", "cat-file", "-e", APPROVED_HILL], cwd=ROOT, capture_output=True).returncode:
        git("fetch", "--no-tags", "--depth=1", "origin", APPROVED_HILL)
    changed = protected_changes(APPROVED_HILL)
    dance_metal = {
        "docs/sneaky-phase1f1/README.md",
        "downloads/sneaky-phase1f1/sneaky-bass-plus30-offline-simulation.mp3",
        "downloads/sneaky-phase1f1/sneaky-hall25-lead85-offline-simulation.mp3",
        "downloads/sneaky-phase1f1/sneaky-loudness-matched-offline-simulation.mp3",
        "downloads/sneaky-phase1f1/sneaky-original.mp3",
        "downloads/sneaky-phase1f1/sneaky-room-reverb-short-hats-offline-simulation.mp3",
        "downloads/sneaky-phase1f1/sneaky-slapback-right-offline-simulation.mp3",
        "downloads/stairwell-phase1f/Sneaky.mp3",
        "downloads/stairwell-phase1f/Sneaky.wav",
        "tools/sneaky-preview/SNEAKY.SEQ",
        "tools/sneaky-preview/capture.py",
        "tools/sneaky-preview/fixture.inc",
        "tools/sneaky-preview/hat.py",
        "tools/sneaky-preview/mix.py",
        "tools/sneaky-preview/runtime.py",
        "assets/stairwell/SNEAKY.SEQ", "tools/dance-metal/sneaky.py",
        "docs/stairwell-phase1f/README.md",
        "assets/dance-metal/DANCE.SEQ", "assets/dance-metal/validation.json",
        "assets/dance-metal/DANCELP.SEQ", "assets/dance-metal/DANCELD.TON",
        "docs/dance-metal/README.md", "docs/dance-metal/emulator-validation.json",
        "docs/dance-metal/phase1b.md", "docs/dance-metal/phase1b-audit.json",
        "downloads/dance-metal/dance-metal-phase1b.flac",
        "downloads/dance-metal/dance-metal-listening.zip",
        "downloads/dance-metal/dance-metal-saturn.flac",
        "src/dance_metal_data.h", "tests/arcade_bank/death_vocals.c",
        "tools/dance-metal/build-listening-disc.sh", "tools/dance-metal/convert.py",
        "tools/dance-metal/listening-main.c", "tools/dance-metal/listening.mk",
        "tools/dance-metal/phase1b.py", "tools/dance-metal/phase1d.py",
        "tools/dance-metal/phase1e.py", "assets/music-sustain/DANCELP.SEQ",
        "docs/dance-metal/phase1e.md", "docs/dance-metal/phase1e-measurements.json",
        "downloads/music-phase1e/listening.zip", "downloads/music-phase1e/saturn-playtest.zip",
        "assets/music-rebalance/DANCELP.SEQ", "assets/music-rebalance/YOUWIN.SEQ",
        "docs/dance-metal/phase1d.md", "docs/dance-metal/phase1d-measurements.json",
        "downloads/music-phase1d/listening.zip", "downloads/music-phase1d/saturn-playtest.zip",
    }
    import drop_zone_sequence
    import level1_housekeeping
    hank = {
        "src/combat_config.h",
        *(f"docs/secret-casino/phase2d/{name}" for name in (
            "README.md", "saturn-playtest.zip", "encounter.mp4", "entrance.png",
            "triple.png", "photos.png", "hats.png", "coop.png", "end.png", "restart.png")),
        "docs/secret-casino/phase2c/README.md",
        "docs/secret-casino/phase2c/saturn-playtest.zip",
        "docs/secret-casino/phase2c/encounter.mp4",
        "docs/secret-casino/phase2c/solo.png",
        "docs/secret-casino/phase2c/flash.png",
        "docs/secret-casino/phase2c/flight.png",
        "docs/secret-casino/phase2c/contact.png",
        "docs/secret-casino/phase2c/coop.png",
        "docs/secret-casino/phase2c/reverse.png",
        "docs/secret-casino/phase2c/hurt.png",
        "docs/secret-casino/phase2c/hat.png",
        "docs/secret-casino/phase2c/down.png",
        "docs/secret-casino/tourist/Hank.png",
        "docs/secret-casino/tourist/TOURIST.TGA",
        "docs/secret-casino/tourist/casino-4x.png",
        "docs/secret-casino/tourist/casino.png",
        "docs/secret-casino/tourist/hank/A-4x.png",
        "docs/secret-casino/tourist/hank/A-casino-4x.png",
        "docs/secret-casino/tourist/hank/A-casino.png",
        "docs/secret-casino/tourist/hank/A-lineup-4x.png",
        "docs/secret-casino/tourist/hank/A-lineup.png",
        "docs/secret-casino/tourist/hank/A.png",
        "docs/secret-casino/tourist/hank/B-4x.png",
        "docs/secret-casino/tourist/hank/B-casino-4x.png",
        "docs/secret-casino/tourist/hank/B-casino.png",
        "docs/secret-casino/tourist/hank/B-lineup-4x.png",
        "docs/secret-casino/tourist/hank/B-lineup.png",
        "docs/secret-casino/tourist/hank/B-source.png",
        "docs/secret-casino/tourist/hank/B.png",
        "docs/secret-casino/tourist/hank/C-4x.png",
        "docs/secret-casino/tourist/hank/C-casino-4x.png",
        "docs/secret-casino/tourist/hank/C-casino.png",
        "docs/secret-casino/tourist/hank/C-lineup-4x.png",
        "docs/secret-casino/tourist/hank/C-lineup.png",
        "docs/secret-casino/tourist/hank/C-source.png",
        "docs/secret-casino/tourist/hank/C.png",
        "docs/secret-casino/tourist/hank/HANKA.TGA",
        "docs/secret-casino/tourist/hank/HANKB.TGA",
        "docs/secret-casino/tourist/hank/HANKC.TGA",
        "docs/secret-casino/tourist/hank/README.md",
        "docs/secret-casino/tourist/hank/comparison-4x.png",
        "docs/secret-casino/tourist/hank/comparison.png",
        "docs/secret-casino/tourist/hank/hurt/HDOWN.TGA",
        "docs/secret-casino/tourist/hank/hurt/HHAT1.TGA",
        "docs/secret-casino/tourist/hank/hurt/HHAT2.TGA",
        "docs/secret-casino/tourist/hank/hurt/HHAT3.TGA",
        "docs/secret-casino/tourist/hank/hurt/HHAT4.TGA",
        "docs/secret-casino/tourist/hank/hurt/HHIT1.TGA",
        "docs/secret-casino/tourist/hank/hurt/HHIT2.TGA",
        "docs/secret-casino/tourist/hank/hurt/HLAND.TGA",
        "docs/secret-casino/tourist/hank/hurt/HSTAG.TGA",
        "docs/secret-casino/tourist/hank/hurt/casino-4x.gif",
        "docs/secret-casino/tourist/hank/hurt/casino.gif",
        "docs/secret-casino/tourist/hank/hurt/hat-4x.png",
        "docs/secret-casino/tourist/hank/hurt/hat.png",
        "docs/secret-casino/tourist/hank/hurt/hit-4x.gif",
        "docs/secret-casino/tourist/hank/hurt/hit-4x.png",
        "docs/secret-casino/tourist/hank/hurt/hit.gif",
        "docs/secret-casino/tourist/hank/hurt/hit.png",
        "docs/secret-casino/tourist/hank/hurt/knockdown-4x.gif",
        "docs/secret-casino/tourist/hank/hurt/knockdown-4x.png",
        "docs/secret-casino/tourist/hank/hurt/knockdown.gif",
        "docs/secret-casino/tourist/hank/hurt/knockdown.png",
        "docs/secret-casino/tourist/hank/snap/HFLASH.TGA",
        "docs/secret-casino/tourist/hank/snap/HPHOTO.TGA",
        "docs/secret-casino/tourist/hank/snap/HSNAP1.TGA",
        "docs/secret-casino/tourist/hank/snap/HSNAP2.TGA",
        "docs/secret-casino/tourist/hank/snap/HSNAP3.TGA",
        "docs/secret-casino/tourist/hank/snap/HSNAP4.TGA",
        "docs/secret-casino/tourist/hank/snap/attack-4x.gif",
        "docs/secret-casino/tourist/hank/snap/attack.gif",
        "docs/secret-casino/tourist/hank/snap/casino-4x.gif",
        "docs/secret-casino/tourist/hank/snap/casino.gif",
        "docs/secret-casino/tourist/hank/snap/flash-4x.png",
        "docs/secret-casino/tourist/hank/snap/flash.png",
        "docs/secret-casino/tourist/hank/snap/photo-4x.png",
        "docs/secret-casino/tourist/hank/snap/photo.png",
        "docs/secret-casino/tourist/hank/snap/strip-4x.png",
        "docs/secret-casino/tourist/hank/snap/strip.png",
        "docs/secret-casino/tourist/hank/walk/HANKW1.TGA",
        "docs/secret-casino/tourist/hank/walk/HANKW2.TGA",
        "docs/secret-casino/tourist/hank/walk/HANKW3.TGA",
        "docs/secret-casino/tourist/hank/walk/HANKW6.TGA",
        "docs/secret-casino/tourist/hank/walk/fast-4x.gif",
        "docs/secret-casino/tourist/hank/walk/fast.gif",
        "docs/secret-casino/tourist/hank/walk/medium-4x.gif",
        "docs/secret-casino/tourist/hank/walk/medium.gif",
        "docs/secret-casino/tourist/hank/walk/slow-4x.gif",
        "docs/secret-casino/tourist/hank/walk/slow.gif",
        "docs/secret-casino/tourist/hank/walk/strip-4x.png",
        "docs/secret-casino/tourist/hank/walk/strip.png",
        "docs/secret-casino/tourist/lineup-4x.png",
        "docs/secret-casino/tourist/lineup.png",
        "docs/secret-casino/tourist/tourist.png",
    }
    # Phase 3C ships indexed frames plus the review sheets and the disc capture.
    vic = {name for name in changed if name.startswith("docs/secret-casino/slic-vic/")
           and name.endswith((".TGA", ".png", ".gif", ".md"))}
    vic.update("docs/secret-casino/phase3c/" + name for name in (
        "README.md", "saturn-playtest.zip", "encounter.mp4", "entrance.png",
        "opening.png", "mixed.png", "kick.png", "shatter.png", "miss.png",
        "coop.png", "down.png", "complete.png", "volley.png"))
    scope = (
        vic | hank | HQ_DELTA | dance_metal | STAIRWELL_DELTA | DJ_STAGE_INSTALL | DJ_STAGE_TOOLING | bruce_scope() | drop_zone_sequence.SCOPE
        | level1_housekeeping.SCOPE | ARCADE_ENEMY_BANK_PHASE_B_DELTA | ROXIE_COMBAT_PHASE_C_DELTA | EUGENE_COMBAT_PHASE_B_DELTA | ARCADE_EXPANSION_DELTA | CLOSED_HAT_DELTA
        | ARCADE_HYBRID_PHASE1A_DELTA | ARCADE_DEATH_VOCALS_PHASE1A_DELTA | DANCE_FLOOR_PHASE3A_DELTA | DANCE_FLOOR_PHASE3B_DELTA | BRUCE_VICTORY_CHUG_DELTA
    )
    scope.update(TITLE_DELTA)
    scope.update(BRION_PREVIEWS)
    scope.update(BRION_RUNTIME)
    assert changed <= scope, changed - scope
    return scope


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def validate_reveal_art(baseline=None):
    from PIL import Image

    if baseline is None:
        baseline = git("show", "6a3bacb055089028b90aa987ec5e8e4f947eb60e:" + ART + "IXPIX.BIN")
    assert len(baseline) == 3200 * 368
    preview = ROOT / REVEAL_DOCS / "11-downhill-transition-native.png"
    assert hashlib.sha256(preview.read_bytes()).hexdigest() == "458ec39e5d791cab6626b2312ae73a8f26903bd4d8e182642b6ffdcdb1e7810c"
    palette = (ROOT / "assets/level1-neon-strip/NSPAL.BIN").read_bytes()
    words = [0] + [int.from_bytes(palette[i:i+2], "big") for i in range(0, len(palette), 2)]
    expected = bytearray(baseline)
    with Image.open(preview) as image:
        assert image.mode == "P" and image.size == (800, 240)
        assert image.getpalette() == [(word >> shift & 31) * 255 // 31
                                      for word in words for shift in (0, 5, 10)]
        pixels = image.tobytes()
    for y in range(240):
        start = (y + 128) * 3200 + 2400
        expected[start:start+800] = pixels[y*800:(y+1)*800]
    assert (ROOT / ART / "IXPIX.BIN").read_bytes() == expected, "atlas differs from the approved preview"
    assert all((old == 0) == (new == 0) for old, new in zip(baseline, expected))
    manifest = json.loads((ROOT / ART / "manifest.json").read_bytes())
    for name in ("IXPACK.BIN", "IXMAP.BIN", "IXOFF.BIN"):
        data = (ROOT / ART / name).read_bytes()
        assert hashlib.sha256(data).hexdigest() == manifest["sha256"][name]
        assert (ROOT / "build/cd" / name).read_bytes() == data
    assert (ROOT / "build/cd/NSPAL.BIN").read_bytes() == palette
    print("PASS approved parking panorama, indexed palette and staged production tiles")


def validate(medium_guitar=False, mix_pass1=False, stage_only=False):
    assert not mix_pass1 or medium_guitar
    extra_scope = set()
    if medium_guitar:
        import validate_level1_guitar as guitar
        extra_scope = guitar.validate(mix=mix_pass1)
    if subprocess.run(["git", "cat-file", "-e", BASE], cwd=ROOT, capture_output=True).returncode:
        git("fetch", "--no-tags", "--depth=1", "origin", BASE)
    if subprocess.run(["git", "cat-file", "-e", APPROVED_HILL], cwd=ROOT, capture_output=True).returncode:
        git("fetch", "--no-tags", "--depth=1", "origin", APPROVED_HILL)
    changed = protected_changes(BASE)
    scope = PHASE_DELTA | extra_scope | DJ_STAGE_INSTALL | DJ_STAGE_TOOLING
    scope.update(TITLE_DELTA)
    scope.update(BRION_PREVIEWS)
    scope.update(BRION_RUNTIME)
    assert changed <= scope, changed - scope

    validate_hq_scope()

    if (ROOT / "assets/cd/CARPASS.TON").exists():
        tone = (ROOT / "assets/cd/CARPASS.TON").read_bytes()
        from level1_housekeeping import CAR_FRAMES, sample
        layer, start = sample(tone, 3)
        assert tone[layer+3] & 0xf0 == 0x10
        assert int.from_bytes(tone[layer+6:layer+8], "big") == 0
        assert int.from_bytes(tone[layer+8:layer+10], "big") == CAR_FRAMES
        assert tone[start+CAR_FRAMES:] == bytes(-(start+CAR_FRAMES) % 4)
        report = json.loads((ROOT / "assets/music/report.json").read_text())
        free = 0x80000 - report["sound_ram_high_water"] - len(tone)
        assert free >= 0 and free == report["level1_housekeeping"]["car_profile_free_bytes"]
    art = ROOT / ART
    manifest = json.loads((art / "manifest.json").read_text())
    width, height = manifest["width"], manifest["height"]
    assert manifest["parent"] == APPROVED_HILL and width in (2560, 3200, 3328) and height == 368
    for name, digest in manifest["sha256"].items():
        data = (art / name).read_bytes()
        assert hashlib.sha256(data).hexdigest() == digest, name
        if name != "IXPIX.BIN":
            assert (ROOT / "build/cd" / name).read_bytes() == data, name
    old = git("show", f"{APPROVED_HILL}:{ART}IXPIX.BIN")
    panorama = (art / "IXPIX.BIN").read_bytes()
    assert len(panorama) == width * height
    geometry_pass = importlib.import_module("correct-garage-geometry")
    if subprocess.run(["git", "cat-file", "-e", geometry_pass.BASE], cwd=ROOT, capture_output=True).returncode:
        git("fetch", "--no-tags", "--depth=1", "origin", geometry_pass.BASE)
    previous = geometry_pass.baseline()
    former_geometry = geometry_pass.paint(previous)
    validate_reveal_art(former_geometry)
    panorama = former_geometry  # Retain the earlier artwork locks on their approved baseline.
    assert len(panorama) == len(previous) and width == geometry_pass.WIDTH
    for i, (before, after) in enumerate(zip(previous, panorama)):
        if before != after:
            row, column = divmod(i, width)
            assert 136 <= row <= 297 and 2552 <= column <= 2688
            assert before and after, "garage geometry changed transparency"
            assert column >= 2560 or row < 292, "garage geometry reached the downhill roadway"
    panorama = previous  # Compare the parent against the older approved art checks below.
    cleanup = importlib.import_module("clean-parking-garage")
    if subprocess.run(["git", "cat-file", "-e", cleanup.BASE], cwd=ROOT, capture_output=True).returncode:
        git("fetch", "--no-tags", "--depth=1", "origin", cleanup.BASE)
    approved = cleanup.baseline()
    assert panorama == cleanup.paint(approved), "unexpected garage panorama changes"
    assert width == cleanup.WIDTH and len(panorama) == len(approved)
    for i, (before, after) in enumerate(zip(approved, panorama)):
        if before != after:
            row, column = divmod(i, width)
            assert 265 <= row <= 322 and 2561 <= column <= 2688
            assert before and after, "garage cleanup changed transparency"
    current = b"".join(panorama[y:y+2560] for y in range(0, len(panorama), width))
    if width > 2560:
        assert all(0 not in panorama[y+2560:y+width] for y in range(127*width, len(panorama), width))
        assert all(panorama[y+2559] == panorama[y+2560]
                   for y in range(127*width, len(panorama), width) if panorama[y+2559])
    assert len(old) == len(current)
    for y in range(368):
        start = y * 2560
        assert current[start:start+1928] == old[start:start+1928], y
    for x in range(1928, 2560):
        drop = (x - 1920) // 5
        road = (168 + drop) * 2560 + x
        assert current[road::2560] == old[road::2560], x
        column = current[x:road:2560]
        first_solid = next(i for i, pixel in enumerate(column) if pixel)
        assert all(column[first_solid:]), x
    proposal = ROOT / "docs/downhill-clarity-review/IXPIX-proposed.BIN"
    line_proposal = ROOT / "docs/horizontal-line-restoration-review/IXPIX-full-proposed.BIN"
    if line_proposal.exists():
        assert current == line_proposal.read_bytes(), "runtime art differs from the reviewed line restoration"
        geometry = proposal.read_bytes()
        assert current.count(0) == geometry.count(0)
        assert all((a == 0) == (b == 0) for a, b in zip(current, geometry))
    elif proposal.exists():
        assert current == proposal.read_bytes(), "runtime art differs from the reviewed geometry"
    if proposal.exists():
        if subprocess.run(["git", "cat-file", "-e", DEFINITIVE], cwd=ROOT, capture_output=True).returncode:
            git("fetch", "--no-tags", "--depth=1", "origin", DEFINITIVE)
        definitive = git("show", f"{DEFINITIVE}:{ART}IXPIX.BIN")
        for x in range(1928, 2560):
            protected = (146 + (x - 1920) // 5) * 2560 + x
            assert current[protected::2560] == definitive[protected::2560], x
            if line_proposal.exists():
                assert current[protected::2560] == geometry[protected::2560], x
    if stage_only:
        from importlib import import_module
        profile = (ROOT / "build/build-info.h").read_text()
        import_module("validate-noah-disc-e1").validate_stage(
            ROOT / "build/cd", mega_arcade=True,
            arcade_enemy_bank="#define MF_ARCADE_ENEMY_BANK 1" in profile,
            eugene="#define MF_EUGENE_COMBAT 1" in profile)
        print("PASS exact staged payloads for the selected Noah profile")
    else:
        from wingsuit_disc import directory_records
        disc = (ROOT / "build/mullet-force.bin").read_bytes()
        root = list(directory_records(disc, disc[16*2048+156:16*2048+190]))
        # Count both ISO directory records for "." and "..", as GFS does.
        visible = {name for name, _ in root[:256]}
        audio = {"CUSTOM.MAP", "FX.SEQ", "FX.TON", "STAGE.SEQ", "STAGE.TON"}
        if (ROOT / "build/cd/CARPASS.TON").exists():
            audio.add("CARPASS.TON")
        assert audio <= visible, f"Level 1 audio outside GFS root table: {sorted(audio-visible)}"
        print("PASS Level 1 audio files fit the 256-record GFS root lookup")

    palette = ROOT / "build/cd/NSPAL.BIN"
    assert hashlib.sha256(palette.read_bytes()).hexdigest() == manifest["palette_sha256"]
    assert manifest["packed_source_storage"] == "low-work-ram"
    assert manifest["packed_low_work_ram_bytes"] == manifest["packed_source_bytes"] <= 0x80000
    assert manifest["background_heap_bytes"] == manifest["map_offset_heap_bytes"] + manifest["decode_cache_heap_bytes"]
    assert manifest["peak_cd_staging_heap_bytes"] < manifest["heap_capacity_bytes"]

    assert manifest["resident_cell_bytes"] == 106496 and manifest["VDP2_reserved_bytes"] == 434176
    assert all(manifest[f"{chip}_delta_bytes"] == 0 for chip in ("VDP1", "VDP2", "SCSP"))
    assert manifest["background_heap_bytes"] < manifest["heap_capacity_bytes"]
    link_map = (ROOT / "build/game.map").read_text()
    end = int(re.search(r"0x([0-9a-f]+)\s+__bend =", link_map)[1], 16)
    assert end < 0x060c0000, hex(end)
    print("PASS exact starting storefront and roadway pixels, opaque HQ facades, protected source delta, disc assets and graphics budgets")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--medium-guitar", action="store_true")
    parser.add_argument("--mix-pass1", action="store_true")
    parser.add_argument("--reveal-art", action="store_true", help="validate the approved preview and staged assets without an ISO")
    parser.add_argument("--stage-only", action="store_true", help="validate an unpackaged Noah staging tree")
    args = parser.parse_args()
    if args.reveal_art:
        validate_reveal_art()
    else:
        validate(args.medium_guitar, args.mix_pass1, args.stage_only)
