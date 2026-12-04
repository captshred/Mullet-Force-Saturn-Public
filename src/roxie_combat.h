#ifndef MF_ROXIE_COMBAT_H
#define MF_ROXIE_COMBAT_H

/* 60 Hz simulation. Health rounds 7.5 up to eight integer hit points. */
enum {
    MF_ROXIE_HP=(MF_ENEMY_MAX_HP*5+3)/4,
    MF_ROXIE_SKATE=MF_PUNK_WALK_X*3/2,
    MF_ROXIE_CHARGE=MF_PUNK_WALK_X*22/10,
    MF_ROXIE_ROLL_DAMAGE=MF_ENEMY_DAMAGE,
    MF_ROXIE_FLY_DAMAGE=MF_ENEMY_DAMAGE*3/2,
    MF_ROXIE_GUM_DAMAGE=MF_ENEMY_DAMAGE/2,
    MF_ROXIE_SLOW_TICKS=90, MF_ROXIE_GUM_SLOTS=2,
    MF_ROXIE_SLOW_PERCENT=60, MF_ROXIE_ACCEL=54, MF_ROXIE_LANE_SPEED=250,
    MF_ROXIE_ROLL_TICKS=25, MF_ROXIE_FLY_TICKS=24,
    MF_ROXIE_GUM_LIFE=55, MF_ROXIE_SPLAT_TICKS=14, MF_ROXIE_GUM_SPEED=900,
    MF_ROXIE_GUM_WINDUP=32, MF_ROXIE_GUM_COOLDOWN=112,
    MF_ROXIE_ROLL=1, MF_ROXIE_FLY=2, MF_ROXIE_GUM=3
};
enum {
    MF_ROXIE_SFX_SKATE=1, MF_ROXIE_SFX_ROLL=2, MF_ROXIE_SFX_FLY=4,
    MF_ROXIE_SFX_SHOT=8, MF_ROXIE_SFX_SPLAT=16, MF_ROXIE_SFX_HURT=32,
    MF_ROXIE_SFX_DEFEAT=64
};
typedef struct {
    unsigned char move, attempts, gum_wait, height, knocked, entering;
} mf_roxie_actor;
typedef struct {
    int x,y;
    signed char dir;
    unsigned char life,splat,owner;
} mf_roxie_gum;
#endif
