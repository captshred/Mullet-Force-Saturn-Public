#ifndef MF_PARALLAX_H
#define MF_PARALLAX_H
/* Low work RAM, shared with the Noah run cache's overlap check.
   The source-slot table sits immediately below the largest tile expansion. */
#define MF_WORLD_PACK_LIMIT 0x00300000u
#define MF_WORLD_RAW_BYTES (MF_INTERSECTION_BLOCKS*512u)
#define MF_WORLD_PACK_ADDRESS (MF_WORLD_PACK_LIMIT-MF_WORLD_RAW_BYTES)
#define MF_WORLD_SLOT_ADDRESS (MF_WORLD_PACK_ADDRESS-MF_INTERSECTION_TILES*2u)

/* Optional gallery-only demonstration. No simulation or CD access while moving. */
void mf_parallax_game_draw(int camera);
int mf_parallax_load(void);
#if MF_MEGA_ARCADE
int mf_parallax_set_arcade(int interior, unsigned short *palette);
#endif
#if MF_ARCADE_HYBRID
int mf_boot_read(const char *name,void *dst,unsigned bytes);
int mf_parallax_set_rooftop(unsigned short *palette);
int mf_parallax_set_penthouse(unsigned short *palette);
void mf_parallax_lift(int tick);
int mf_parallax_set_casino(unsigned short *palette);
void *mf_roof_workspace(void);
void *mf_stair_workspace(unsigned bytes);
int mf_parallax_set_stair(unsigned short *palette);
void mf_parallax_stair_draw(int x,int y);
#endif
int mf_parallax_enter(void);
void mf_parallax_leave(void);
int mf_parallax_active(void);
void mf_parallax_update(unsigned held,unsigned ticks);
void mf_parallax_draw(void);
void mf_parallax_labels(void);
int mf_parallax_error(void);
#endif
