#ifndef MF_RAT_BIRD_H
#define MF_RAT_BIRD_H

enum {
    /* Production IXPIX storefront seams, including the left divider. */
    MF_LAST_CALL_LEFT=976, MF_LAST_CALL_RIGHT=1266,
    MF_RAT_CAPACITY=2, MF_RAT_FLOCK=4, MF_RAT_STAGGER=42,
    MF_RAT_WIDTH=32, MF_RAT_HEIGHT=20, MF_RAT_SPLAT_HEIGHT=16,
    MF_RAT_DEFS=5, MF_RAT_BYTES=32*(4*20+16)
};
enum { MF_RAT_FLAP_A, MF_RAT_FLAP_B, MF_RAT_DIVE, MF_RAT_HIT_FRAME, MF_RAT_SPLAT_FRAME };
enum { MF_RAT_ABSENT, MF_RAT_SWOOP, MF_RAT_FALL, MF_RAT_SPLAT };

typedef struct {
    int x, lane, height, vx;
    unsigned char state, age, aim_tick, hit;
} mf_rat_bird;
typedef struct {
    mf_rat_bird birds[MF_RAT_CAPACITY];
    unsigned char triggered, sent, delay, kos;
} mf_rat_flock;

static inline int mf_rat_pose(const mf_rat_bird *bird)
{
    if(bird->state==MF_RAT_SPLAT)return MF_RAT_SPLAT_FRAME;
    if(bird->state==MF_RAT_FALL)return MF_RAT_HIT_FRAME;
    if(bird->age>=8 && bird->age<bird->aim_tick)return MF_RAT_DIVE;
    return (bird->age/5)&1;
}
#endif
