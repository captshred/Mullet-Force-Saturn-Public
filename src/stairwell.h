#ifndef MF_STAIRWELL_H
#define MF_STAIRWELL_H

enum {
    MF_STAIR_EDGE=128, MF_STAIR_EDGES=8,
    MF_STAIR_WIDTH=30, MF_STAIR_LANDING=48,
    MF_STAIR_RISE=120, MF_STAIR_REAR_DEPTH=-64, MF_STAIR_FRONT_DEPTH=64,
    MF_STAIR_GALLERY_DEPTH=-148, MF_STAIR_LEFT=108, MF_STAIR_RIGHT=416,
    MF_STAIR_TREAD=8, MF_STAIR_FLAT=6,
    MF_STAIR_CAMERA_X=274, MF_STAIR_CAMERA_Y=415,
    MF_STAIR_COOP_X=212, MF_STAIR_COOP_Y=80,
    MF_STAIR_SLAB_HEIGHT=34,
    MF_STAIR_SOLO_KOS=10, MF_STAIR_COOP_KOS=14,
    MF_STAIR_RAT_HP=2, MF_STAIR_RAT_DAMAGE=6,
    MF_STAIR_RAT_WINDUP=14, MF_STAIR_RAT_DIVE=26, MF_STAIR_RAT_RECOVERY=22,
    MF_STAIR_RAT_WAIT=30, MF_STAIR_RAT_JITTER=50,
    MF_STAIR_RAT_FLAP=640, MF_STAIR_RAT_RUSH=1152, MF_STAIR_RAT_Z_UNIT=16
};

typedef struct { short x, depth, elevation; } mf_stair_point;
typedef struct { short x, depth; unsigned char edge; } mf_stair_actor;
typedef struct { short z, dive_x, dive_depth, dive_z; } mf_stair_flight;

extern const mf_stair_point mf_stair_nodes[MF_STAIR_EDGES+1];
mf_stair_point mf_stairwell_point(int edge,int station);
mf_stair_point mf_stairwell_feet(mf_stair_actor actor);

static inline int mf_stair_screen_x(int x,int depth) {return 44+x+depth/8;}
static inline int mf_stair_screen_y(int depth,int elevation) {return 224+depth/2-elevation;}
static inline int mf_stair_depth_key(int depth,int elevation) {return 500-2*depth-elevation/4;}
static inline int mf_stair_landing_out(int x) {return x==MF_STAIR_LEFT?-MF_STAIR_LANDING:MF_STAIR_LANDING;}
static inline int mf_stair_landing_band(int depth) {return (depth+192)/16*16-184;}
static inline int mf_stair_actor_key(mf_stair_actor actor)
{
    mf_stair_point a=mf_stair_nodes[actor.edge],b=mf_stair_nodes[actor.edge+1];
    int depth=a.depth==b.depth?a.depth:mf_stair_landing_band(actor.depth);
    int low=a.elevation<b.elevation?a.elevation:b.elevation;
    return mf_stair_depth_key(depth,low)-(actor.depth-depth)/8;
}
#endif
