#ifndef MF_ARCADE_HYBRID_H
#define MF_ARCADE_HYBRID_H

#include "game.h"

enum {
    MF_HYBRID_START = 1440,
    /* NBG1 samples world X = camera - 1 at the left screen edge. */
    MF_DANCE_CAMERA_MIN = MF_HYBRID_START + 1,
    MF_HYBRID_WIDTH = 720,
    MF_HYBRID_END = MF_HYBRID_START + MF_HYBRID_WIDTH,
    MF_DANCE_REAR = 185,
    MF_DANCE_REAR_RAMP = 32,
    MF_STAIR_TRIGGER_LEFT = 2105,
    MF_STAIR_TRIGGER_FRONT = 194,
    MF_STAIR_FADE_TICKS = 24,
    MF_STAIR_REAR = 150,
    MF_STAIR_RIGHT = 294,
    MF_HYBRID_TEXTURE_WIDTH = 128,
    MF_HYBRID_TEXTURE_HEIGHT = 48,
    MF_HYBRID_TEXTURE_DEFS = 2,
    MF_HYBRID_TEXTURE_BYTES = MF_HYBRID_TEXTURE_DEFS * MF_HYBRID_TEXTURE_WIDTH * MF_HYBRID_TEXTURE_HEIGHT * 2,
    MF_DJ_STAGE_DEFS = 4,
    MF_DJ_STAGE_BYTES = 4768,
    MF_DJ_SPARKLE_SIZE = 8,
    MF_DJ_SPARKLE_BYTES = MF_DJ_SPARKLE_SIZE * MF_DJ_SPARKLE_SIZE * 2,
    MF_BALL_SIZE = 24,
    MF_BALL_POSES = 4,
    MF_BALL_LUT_BYTES = 32,
    MF_BALL_POSE_BYTES = MF_BALL_SIZE * MF_BALL_SIZE / 2,
    MF_BALL_BYTES = MF_BALL_LUT_BYTES + MF_BALL_POSES * MF_BALL_POSE_BYTES,
    MF_VICTORY_WIDTH=72, MF_BUCK_VICTORY_HEIGHT=98, MF_CHUCK_VICTORY_HEIGHT=100,
    MF_BUCK_VICTORY_BYTES=MF_VICTORY_WIDTH*MF_BUCK_VICTORY_HEIGHT,
    MF_VICTORY_BYTES=MF_BUCK_VICTORY_BYTES+MF_VICTORY_WIDTH*MF_CHUCK_VICTORY_HEIGHT,
    MF_DJ_WALL_TILES = 294,
    MF_HYBRID_LIGHT_PHASES = 80,
    MF_HYBRID_LIGHT_TICK_DIVISOR = 3,
    MF_HYBRID_LIGHT_PERIOD = MF_HYBRID_LIGHT_PHASES * MF_HYBRID_LIGHT_TICK_DIVISOR,
    MF_HYBRID_LIGHT_BYTES = MF_HYBRID_TEXTURE_DEFS * MF_HYBRID_LIGHT_PHASES * 8,
    MF_HYBRID_LIGHT_VRAM = 0x7fef8u - MF_HYBRID_LIGHT_BYTES
};

int mf_hybrid_load(int first);
int mf_hybrid_validate(int first, unsigned offset);
void mf_hybrid_invalidate(void);
void mf_hybrid_draw(int camera, unsigned light_tick);
void mf_beach_title(unsigned tick);
unsigned mf_roxie_victory_address(void);
int mf_roxie_victory_begin(const mf_game *);
int mf_roxie_victory_end(void);
void mf_beach_victory_draw(int,int,int,int,int,int);
void mf_beach_draw(int camera, const mf_beach_round *round);
unsigned mf_hybrid_cycle(void);

#endif
