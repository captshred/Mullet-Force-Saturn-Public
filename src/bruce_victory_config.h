#ifndef MF_BRUCE_VICTORY_CONFIG_H
#define MF_BRUCE_VICTORY_CONFIG_H

enum {
    MF_VICTORY_HOLD_TICKS = 180,
    MF_VICTORY_WALK_SPEED = 390, /* 24.8 fixed point, identical to regular walk */
    MF_VICTORY_TARGET_X = 3098,
    MF_VICTORY_TARGET_Y = 158,
    MF_VICTORY_REAR_Y = 158,
    MF_VICTORY_CLEAR_CARS_X = 3000,
    MF_VICTORY_COOP_SPACING = 20,
    MF_VICTORY_FADE_X = 3060,
    MF_VICTORY_FADE_Y = 184,
    MF_VICTORY_FADE_APPROACH = 24, /* Maximum X distance to each mark at fade start. */
    MF_VICTORY_FADE_TICKS = 30,
    MF_VICTORY_MUSIC_SONG = -1 /* No cue installed. Future song ID in the stage sequence. */
};

#endif
