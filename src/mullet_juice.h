#ifndef MF_MULLET_JUICE_H
#define MF_MULLET_JUICE_H

enum {
    MF_JUICE_CANS = 2,
    MF_JUICE_CAN_FIRST_X = 2578,
    MF_JUICE_CAN_SPACING = 34,
    MF_JUICE_CAN_LANE = 186,
    MF_JUICE_DROP_LANE = 203,
    MF_JUICE_POP_TICKS = 20,
    MF_MULLET_JUICE_WIDTH = 24,
    MF_MULLET_JUICE_HEIGHT = 32,
    MF_MULLET_JUICE_ANCHOR_X = 12,
    MF_MULLET_JUICE_ANCHOR_Y = 32,
    MF_MULLET_JUICE_BYTES = 1536
};

enum {
    MF_JUICE_CAN_EMPTY, MF_JUICE_CAN_STOCKED, MF_JUICE_CAN_BROKEN,
    MF_JUICE_REVEALED, MF_JUICE_COLLECTED
};

typedef struct {
    unsigned char state, flame_ticks, pop_ticks;
} mf_juice_can;

static inline int mf_juice_can_x(int i)
{
    return MF_JUICE_CAN_FIRST_X+i*MF_JUICE_CAN_SPACING;
}

static inline int mf_juice_can_closed(const mf_juice_can *can)
{
    return can->state<=MF_JUICE_CAN_STOCKED;
}

#endif
