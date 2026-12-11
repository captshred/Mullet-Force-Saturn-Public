#ifndef MF_RICKY_ANIMATION_H
#define MF_RICKY_ANIMATION_H
#include "ricky_config.h"
#if MF_RICKY_ENEMY
#include "game.h"
#include "enemy_sprite_bank.h"
extern const mf_enemy_bank_spec mf_ricky_bank_spec;
/* Boot-only: base slot 2 and reclaimed legacy Chuck slot 3. */
int mf_ricky_palette(jo_palette *,jo_palette *);
#if MF_ARCADE_ENEMY_BANK
void mf_ricky_restore_palette(void);
#endif
void mf_ricky_invalidate_poses(void);
int mf_ricky_load_poses(int first);
int mf_ricky_validate_poses(int first,unsigned end);
int mf_ricky_pose(const mf_game *,int);
/* Explicit pose API also exposes jump and turn artwork without new movement mechanics. */
int mf_ricky_draw_pose(int pose,int facing,int x,int ground,int depth);
int mf_ricky_draw(const mf_game *,int,int,int,int);
#endif
#endif
