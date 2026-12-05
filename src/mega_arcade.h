#ifndef MF_MEGA_ARCADE_H
#define MF_MEGA_ARCADE_H

enum {
    MF_ARCADE_WIDTH = 2032,
    MF_ARCADE_ENCOUNTER_CAMERA_MAX = 1120,
    MF_ARCADE_ENCOUNTER_RIGHT = 1414,
    MF_ARCADE_ROWS = 30,
    MF_ARCADE_LEFT = 26,
    MF_ARCADE_RIGHT = 1936,
    MF_ARCADE_CAMERA_MAX = MF_ARCADE_WIDTH - 320,
    MF_ARCADE_FRONT = 229,
    MF_ARCADE_ENTRY_X = 92,
    MF_ARCADE_ENTRY_Y = 216,
    MF_ARCADE_ENTRY_SPACING = 24
};

/* Feet-space limits, including clearance in front of cabinets and stools.
   The center opening reaches back toward the snack counter. */
static inline int mf_arcade_rear(int x)
{
    if (x < 31) return 219;
    if (x < 53) return 207;
    if (x < 188) return 201;
    if (x < 300) return 180;
    if (x < 385) return 187;
    if (x < 478) return 151;
    if (x < 586) return 182;
    if (x < 735) return 202;
    if (x < 945) return 210;
    if (x < 1050) return 203;
    if (x < 1160) return 190;
    if (x >= 1664) return 184; /* Stage and palm bases */
    return 172;
}

static inline int mf_arcade_clamp_y(int x, int y)
{
    int rear = mf_arcade_rear(x / 256) * 256;
    if (y < rear) return rear;
    return y > MF_ARCADE_FRONT * 256 ? MF_ARCADE_FRONT * 256 : y;
}

#endif
