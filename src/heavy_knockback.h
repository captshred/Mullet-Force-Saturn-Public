#ifndef MF_HEAVY_KNOCKBACK_H
#define MF_HEAVY_KNOCKBACK_H

enum {
    MF_HEAVY_RECOIL_TICKS=5,
    MF_HEAVY_AIR_TICKS=24,
    MF_HEAVY_LAND_TICKS=20,
    MF_HEAVY_KNEEL_TICKS=12,
    MF_HEAVY_LAND_START=MF_HEAVY_RECOIL_TICKS+MF_HEAVY_AIR_TICKS,
    MF_HEAVY_KNEEL_START=MF_HEAVY_LAND_START+MF_HEAVY_LAND_TICKS,
    MF_HEAVY_TOTAL=MF_HEAVY_KNEEL_START+MF_HEAVY_KNEEL_TICKS,
    MF_HEAVY_TEXTURES=6,
    MF_HEAVY_BYTES=2*(48*48+2*96*32)*2
};

enum { MF_HEAVY_RECOIL, MF_HEAVY_AIR, MF_HEAVY_LAND, MF_HEAVY_KNEEL };

typedef struct {
    signed char direction;
    unsigned char age;
} mf_heavy_knockback;

static inline int mf_heavy_pose(const mf_heavy_knockback *heavy)
{
    if(heavy->age<MF_HEAVY_RECOIL_TICKS)return MF_HEAVY_RECOIL;
    if(heavy->age<MF_HEAVY_LAND_START)return MF_HEAVY_AIR;
    if(heavy->age<MF_HEAVY_KNEEL_START)return MF_HEAVY_LAND;
    return MF_HEAVY_KNEEL;
}

static inline int mf_heavy_width(int pose) {return pose==MF_HEAVY_RECOIL?48:96;}
static inline int mf_heavy_height(int pose) {return pose==MF_HEAVY_RECOIL?48:32;}

/* Source art faces right, with the airborne head leading toward the left. */
static inline int mf_heavy_left(int center,int pose,int direction)
{
    int anchor=pose==MF_HEAVY_RECOIL?24:43;
    return center-(direction<0?anchor:mf_heavy_width(pose)-anchor);
}

#endif
