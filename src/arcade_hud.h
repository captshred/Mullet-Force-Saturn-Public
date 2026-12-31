#ifndef MF_ARCADE_HUD_H
#define MF_ARCADE_HUD_H

#include <stdint.h>
#include "flame_fuel.h"

enum {
    MF_HUD_PATTERN_BASE = 0x25e64000u,
    MF_HUD_PATTERN_END = 0x25e66000u,
    MF_HUD_CHARACTER_END = 0x25e68000u,
    MF_HUD_MAP_BASE = 0x25e76000u,
    MF_HUD_PALETTE_FIRST = 0x20,
#if MF_EUGENE_COMBAT
    MF_HUD_EUGENE_INK = 0x40,
    MF_HUD_PALETTE_END = 0x41,
#else
    MF_HUD_PALETTE_END = 0x40,
#endif
    MF_HUD_MAP_STRIDE = 64,
    MF_HUD_ROWS = 4,
    MF_HUD_PLAYER_COLS = 12,
    MF_HUD_CENTER_COLS = 10,
    MF_HUD_COLS = 2 * MF_HUD_PLAYER_COLS + MF_HUD_CENTER_COLS,
    MF_HUD_COMBAT_CELLS = 5 + 2 * 36 + 5,
    MF_HUD_OWNED_CELLS = MF_HUD_ROWS * MF_HUD_COLS - MF_HUD_CENTER_COLS
};

typedef struct {
    unsigned rail, fuel, low;
} mf_hud_player;

typedef struct {
    mf_hud_player player[2];
    unsigned target[2], target_hp[2], boss_hp, go;
#if MF_ARCADE_HYBRID
    unsigned brion;
#endif
    unsigned chuck_active, score, kos, quota; /* Quota zero uses the cumulative KO display. */
} mf_hud_view;

typedef struct {
    uint8_t next[MF_HUD_ROWS][MF_HUD_COLS];
    uint8_t shadow[MF_HUD_ROWS][MF_HUD_COLS];
    uint8_t combat_next[MF_HUD_COMBAT_CELLS], combat_shadow[MF_HUD_COMBAT_CELLS];
    mf_hud_view last;
    unsigned valid;
    volatile unsigned pending;
    unsigned prepared;
} mf_hud_cache;

mf_hud_player mf_hud_player_view(int hp, unsigned max_hp, const mf_flame_fuel *fuel);
int mf_hud_layout_matches(const volatile uint16_t *sgl_regs, uintptr_t map_origin,
                          uintptr_t map_stride_probe);
#if MF_ARCADE_HYBRID
void mf_hud_brion_ink(volatile uint16_t *patterns,volatile uint16_t *cram);
#endif
void mf_hud_upload(volatile uint16_t *character_vram, volatile uint16_t *cram);
void mf_hud_prepare(mf_hud_cache *cache, const mf_hud_view *view);
unsigned mf_hud_commit(mf_hud_cache *cache, volatile uint16_t *map);
void mf_hud_invalidate(mf_hud_cache *cache);

#endif
