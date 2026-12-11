#ifndef MF_STAIRWELL_H
#define MF_STAIRWELL_H

enum {
    MF_STAIR_EDGE = 64, MF_STAIR_EDGES = 7,
    MF_STAIR_END = MF_STAIR_EDGE * MF_STAIR_EDGES,
    MF_STAIR_WIDTH = 12, MF_STAIR_RISE = 60,
    MF_STAIR_TREAD = 8, MF_STAIR_FLAT = 6,
    MF_STAIR_DEPTH = 36, MF_STAIR_CAMERA_MAX = 144,
    MF_STAIR_COOP_SPAN = 80
};

typedef struct {
    short x, depth, elevation;
} mf_stair_point;

/* Station is a fixed fraction along a route edge. The node table defines
   both the walkable route and the surfaces submitted by the renderer. */
mf_stair_point mf_stairwell_point(int station);

static inline int mf_stair_screen_x(int x,int depth) {return x+depth/3;}
static inline int mf_stair_screen_y(int depth,int elevation) {return 210+depth/2-elevation;}
static inline int mf_stair_depth_key(int depth) {return 480-2*depth;}

#endif
