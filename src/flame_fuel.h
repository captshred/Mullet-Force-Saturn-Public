#ifndef MF_FLAME_FUEL_H
#define MF_FLAME_FUEL_H

/* One tick per Level 1 NTSC gameplay update. Units give exact integer rates. */
enum {
    MF_FUEL_UPDATE_HZ = 60,
    MF_FUEL_BURN_SECONDS = 4,
    MF_FUEL_DELAY_TICKS = 2 * MF_FUEL_UPDATE_HZ,
    MF_FUEL_REFILL_SECONDS = 8,
    MF_FUEL_CAPACITY = MF_FUEL_UPDATE_HZ * MF_FUEL_BURN_SECONDS * MF_FUEL_REFILL_SECONDS,
    MF_FUEL_DRAIN = MF_FUEL_REFILL_SECONDS,
    MF_FUEL_REGEN = MF_FUEL_BURN_SECONDS,
    MF_FUEL_RESTART = (MF_FUEL_CAPACITY + 4) / 5
};

enum { MF_FUEL_READY, MF_FUEL_AWAIT_RELEASE, MF_FUEL_RELEASED };

typedef struct {
    unsigned short amount, delay, lock;
} mf_flame_fuel;

static inline void mf_fuel_release(mf_flame_fuel *fuel)
{
    if (fuel->lock == MF_FUEL_AWAIT_RELEASE) fuel->lock = MF_FUEL_RELEASED;
}

static inline int mf_fuel_can_start(const mf_flame_fuel *fuel)
{
    return fuel->amount && (fuel->lock == MF_FUEL_READY ||
        (fuel->lock == MF_FUEL_RELEASED && fuel->amount >= MF_FUEL_RESTART));
}

/* Call once per live update. Return true on the last emitting tick. */
static inline int mf_fuel_step(mf_flame_fuel *fuel, int emitting)
{
    if (emitting) {
        fuel->delay = MF_FUEL_DELAY_TICKS;
        if (fuel->amount <= MF_FUEL_DRAIN) {
            fuel->amount = 0;
            fuel->lock = MF_FUEL_AWAIT_RELEASE;
            return 1;
        }
        fuel->amount -= MF_FUEL_DRAIN;
        fuel->lock = MF_FUEL_READY;
    } else if (fuel->delay) {
        --fuel->delay;
    } else if (fuel->amount < MF_FUEL_CAPACITY) {
        unsigned amount = fuel->amount + MF_FUEL_REGEN;
        fuel->amount = amount < MF_FUEL_CAPACITY ? amount : MF_FUEL_CAPACITY;
    }
    return 0;
}

#endif
