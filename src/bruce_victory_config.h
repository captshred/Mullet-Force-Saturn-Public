#ifndef MF_BRUCE_VICTORY_CONFIG_H
#define MF_BRUCE_VICTORY_CONFIG_H

enum {
    MF_VICTORY_HOLD_TICKS = 180,
    MF_VICTORY_WALK_SPEED = 390, /* 24.8 fixed point, identical to regular walk */
    MF_VICTORY_TARGET_X = 3080,
    MF_VICTORY_TARGET_Y = 206,
    MF_VICTORY_COOP_SPACING = 20,
    MF_VICTORY_FADE_X = 3060,
    MF_VICTORY_FADE_APPROACH = 24, /* Both heroes must be this close to their marks. */
    MF_VICTORY_FADE_TICKS = 30,
    MF_VICTORY_MUSIC_SONG = -1 /* No cue installed. Future song ID in the stage sequence. */
};

#endif
