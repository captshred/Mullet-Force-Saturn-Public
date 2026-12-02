#ifndef MF_RAT_BIRD_H
#define MF_RAT_BIRD_H

enum {
    /* Production IXPIX storefront seams, including the left divider. */
    MF_LAST_CALL_LEFT=976, MF_LAST_CALL_RIGHT=1266,
    MF_RAT_CAPACITY=3, MF_RAT_FIRST_WAVE=3, MF_RAT_SECOND_WAVE=2,
    MF_RAT_FLOCK=MF_RAT_FIRST_WAVE+MF_RAT_SECOND_WAVE,
    MF_RAT_ENTRY_TICKS=24, MF_RAT_HOVER_TICKS=36, MF_RAT_HOVER_JITTER=4,
    MF_RAT_DIVE_MIN_TICKS=22, MF_RAT_DIVE_MAX_TICKS=42,
    MF_RAT_LOW_TICKS=18,
    MF_RAT_CLIMB_TICKS=32, MF_RAT_WAVE_GAP=14, MF_RAT_WAVE_JITTER=10,
    MF_RAT_TIMEOUT=230,
    /* Horizontal speed in 1/256 px per tick. */
    MF_RAT_DIVE_SPEED=768, MF_RAT_LOW_SPEED=512, MF_RAT_EXIT_SPEED=576,
    MF_RAT_WIDTH=40, MF_RAT_HEIGHT=24, MF_RAT_SPLAT_HEIGHT=20,
    /* Preserve the approved flight culling boundaries and formation. */
    MF_RAT_FLIGHT_HALF_WIDTH=19,
    MF_RAT_DEFS=5, MF_RAT_LUT_BYTES=32,
    MF_RAT_BYTES=4*((MF_RAT_WIDTH*MF_RAT_HEIGHT/2+31)&~31)+
                 ((MF_RAT_WIDTH*MF_RAT_SPLAT_HEIGHT/2+31)&~31)+MF_RAT_LUT_BYTES,
    /* SGL COL_16 storage exponent and VDP1 16-color lookup mode. */
    MF_RAT_PACKED_MODE=3, MF_RAT_LOOKUP_ATTR=1<<3
};
enum { MF_RAT_FLAP_A, MF_RAT_FLAP_B, MF_RAT_DIVE, MF_RAT_HIT_FRAME, MF_RAT_SPLAT_FRAME };
enum { MF_RAT_ABSENT, MF_RAT_ENTRY, MF_RAT_STAGE, MF_RAT_SWOOP, MF_RAT_FALL, MF_RAT_SPLAT };

typedef struct {
    int x, lane, height, vx;
    unsigned char state, age, hover_ticks, aim_tick, hit;
    unsigned char start_height, low_height, exit_height;
    unsigned short stage_x;
    unsigned char stage_y, position, target;
} mf_rat_bird;
typedef struct {
    mf_rat_bird birds[MF_RAT_CAPACITY];
    unsigned char triggered, sent, delay, kos;
    unsigned char waiting_second;
} mf_rat_flock;

static inline int mf_rat_screen_x(const mf_rat_bird *bird,int camera,int scale)
{
    if(bird->state==MF_RAT_ENTRY) {
        int source=342+bird->position*9;
        return source+(bird->stage_x-source)*bird->age/MF_RAT_ENTRY_TICKS;
    }
    if(bird->state==MF_RAT_STAGE)return bird->stage_x;
    return bird->x/scale-camera;
}

static inline int mf_rat_pose(const mf_rat_bird *bird)
{
    if(bird->state==MF_RAT_SPLAT)return MF_RAT_SPLAT_FRAME;
    if(bird->state==MF_RAT_FALL)return MF_RAT_HIT_FRAME;
    if(bird->state==MF_RAT_SWOOP && bird->age<=bird->aim_tick+MF_RAT_LOW_TICKS)return MF_RAT_DIVE;
    return (bird->age/5)&1;
}
#endif
