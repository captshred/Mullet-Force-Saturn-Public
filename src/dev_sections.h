#ifndef MF_DEV_SECTIONS_H
#define MF_DEV_SECTIONS_H

#include "game.h"

#if MF_DEV_MODE
#if !MF_LEVEL1_WORLD_FLOW || !MF_BRUCE_RUNTIME || !MF_VEHICLE_AMBUSH
#error Developer sections require the complete Level 1 profile
#endif

typedef enum {
    MF_SECTION_OPENING, MF_SECTION_ION, MF_SECTION_INTERSECTION,
    MF_SECTION_DOWNHILL, MF_SECTION_VEHICLE, MF_SECTION_GARAGE,
    MF_SECTION_BRUCE, MF_SECTION_APRON,
#if MF_MEGA_ARCADE
    MF_SECTION_ARCADE,
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
    MF_SECTION_DANCE_FLOOR,
    MF_SECTION_STAIRWELL, MF_SECTION_CASINO, MF_SECTION_LOBBY, MF_SECTION_ROOF, MF_SECTION_CHASE, MF_SECTION_FLIGHT,
#endif
#endif
    MF_SECTION_COUNT
} mf_section;

#if MF_MEGA_ARCADE
static inline int mf_section_is_arcade(mf_section section)
{
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
    return section == MF_SECTION_ARCADE || section == MF_SECTION_DANCE_FLOOR;
#else
    return section == MF_SECTION_ARCADE;
#endif
}
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
void mf_dev_enter_dance_floor(mf_game *game);
#endif
#endif

const char *mf_section_name(mf_section section);
mf_section mf_section_current(const mf_game *game, mf_section previous);
void mf_dev_refill_health(mf_game *game);
void mf_section_init(mf_game *game, mf_section section);
#if MF_LEVEL1_PROGRESSION
int mf_encounter_restart(mf_game *game);
#endif
#endif

#endif
