#ifndef MF_LEVEL1_PROGRESSION_CONFIG_H
#define MF_LEVEL1_PROGRESSION_CONFIG_H

/* Included by game.c after the world, enemy and event definitions. */
enum {
    MF_ENCOUNTER_PUNK = 1u << MF_ENEMY_CORPORATE_PUNK,
    MF_ENCOUNTER_RICKY = 1u << MF_ENEMY_RICKY,
    MF_ENCOUNTER_WAIT_VEHICLE = 1u,
    MF_ENCOUNTER_SCREEN_LEFT = 26,
    MF_ENCOUNTER_SCREEN_RIGHT = 320 - 26
};

typedef struct {
    const char *name;
    int activation_x, player_limit, restart_x;
    int solo_quota, coop_quota, spawn_delay, spawn_jitter, pair_percent;
    unsigned enemy_types, dependencies;
} mf_encounter_definition;

#define MF_STREET_ENEMIES (MF_ENCOUNTER_PUNK | MF_ENCOUNTER_RICKY)
static const mf_encounter_definition mf_encounters[] = {
    /* Name              Start               Fighter gate          Restart  1P  2P Delay Jitter Pair  Enemy types        Dependencies */
    {"Opening street",    MF_WORLD_LEFT,      1279,                   100,     6,  10, 90,   60,    25,   MF_STREET_ENEMIES, 0},
    {"Intersection",     1280,               MF_WORLD_BEND_X - 1,  1570,    7,  12, 66,   54,    40,   MF_STREET_ENEMIES, 0},
    {"Downhill street",   MF_WORLD_BEND_X,    MF_WORLD_SLOPE_END - 1, 1950,    7,  12, 45,   45,    50,   MF_STREET_ENEMIES, MF_ENCOUNTER_WAIT_VEHICLE},
    {"Garage approach",   MF_WORLD_SLOPE_END, 2910,                 2640,    6,  10, 30,   36,    65,   MF_STREET_ENEMIES, 0},
};
#undef MF_STREET_ENEMIES

static inline int mf_encounter_camera_cap(const mf_encounter_definition *encounter)
{
    return encounter->player_limit - MF_ENCOUNTER_SCREEN_RIGHT;
}

#define MF_ENCOUNTER_COUNT (sizeof(mf_encounters) / sizeof(mf_encounters[0]))

#endif
