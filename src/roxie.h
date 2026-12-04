#ifndef MF_ROXIE_H
#define MF_ROXIE_H
#if MF_ARCADE_ENEMY_BANK
void mf_roxie_palette(jo_palette *,jo_palette *);
#if MF_ROXIE_COMBAT
void mf_roxie_draw_combat(const mf_game *,int camera);
#if MF_EUGENE_COMBAT
void mf_eugene_draw_combat(const mf_game *,int camera);
#endif
#else
void mf_roxie_draw(unsigned tick,int camera,int flash);
#endif
#endif
#endif
