#ifndef MF_ENEMY_BANK_MOCK_JO_H
#define MF_ENEMY_BANK_MOCK_JO_H
#include "../../hud_panel/jo/jo.h"
#define COL_256 1
#define COL_32K 0
extern volatile unsigned short bank_mock_ptmr,bank_mock_edsr;
#define JO_VDP1_PTMR bank_mock_ptmr
#define JO_VDP1_EDSR bank_mock_edsr
void jo_sprite_free_from(int);
#if MF_NOAH_RUN
#define MF_NOAH_HOST_CACHE 1
char *jo_fs_read_file_in_dir(const char *, const char *, int *);
void slDMACopy(void *, void *, unsigned);
void slDMAWait(void);
#endif
#if MF_ARCADE_ENEMY_BANK
#define JO_TV_WIDTH_2 160
#define JO_TV_HEIGHT_2 120
typedef int FIXED;
typedef struct {int dir;} SPR_ATTR;
#define SPR_ATTRIBUTE(...) ((SPR_ATTR){0})
#define jo_int2fixed(value) ((value)*65536)
void slDispSprite4P(FIXED *,FIXED,SPR_ATTR *);
void jo_clear_screen(void);
#endif
#endif
