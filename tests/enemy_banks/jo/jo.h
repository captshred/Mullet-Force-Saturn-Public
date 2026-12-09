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
#if MF_ARCADE_HYBRID
typedef short Sint16;
typedef struct {
    unsigned short CTRL, LINK, PMOD, COLR, SRCA, SIZE;
    Sint16 XA, YA, XB, YB, XC, YC, XD, YD;
    unsigned short GRDA, DMMY;
} SPRITE;
enum { FUNC_Texture=2, FUNC_Polygon=4, FUNC_UserClip=8, Window_In=0x400, ECdis=0x80, SPdis=0x40 };
enum { CL_Gouraud=4 };
void slDMACopy(void *, void *, unsigned);
bool slSetSprite(SPRITE *, FIXED);
#endif
#endif
#endif

#define CL16Look (1 << 3)
