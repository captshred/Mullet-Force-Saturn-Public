#include <jo/jo.h>
#include "arcade_hybrid.h"

_Static_assert(sizeof(SPRITE) == 32, "SGL sprite command size");

enum {
    SCREEN_WIDTH = 320, SCREEN_HEIGHT = 240,
    FIRST_DEPTH = 780, RESTORE_DEPTH = 710,
    FLOOR_EDGE = 164, CEILING_EDGE = 79, HORIZON = 122,
    TEXTURE_ROW_BYTES = MF_HYBRID_TEXTURE_WIDTH * 2,
    TEXTURE_BYTES = MF_HYBRID_TEXTURE_HEIGHT * TEXTURE_ROW_BYTES,
    PAGE_START = MF_HYBRID_START, PAGE_WIDTH = 304
};

static int textures[MF_HYBRID_TEXTURE_DEFS] = {-1, -1};
static unsigned strips = 4;

void mf_hybrid_invalidate(void)
{
    textures[0] = textures[1] = -1;
}

int mf_hybrid_load(int first)
{
    int size=0;
    char *data=jo_fs_read_file_in_dir("ARHYBRID.BIN","COMBAT",&size);
    if (!data) return 0;
    int ok=size==MF_HYBRID_TEXTURE_BYTES+MF_HYBRID_LIGHT_BYTES;
    for (int surface=0;ok && surface<MF_HYBRID_TEXTURE_DEFS;surface++) {
        jo_img image = {
            .width=MF_HYBRID_TEXTURE_WIDTH, .height=MF_HYBRID_TEXTURE_HEIGHT,
            .data=(jo_color *)(data+surface*TEXTURE_BYTES)
        };
        textures[surface]=jo_sprite_add(&image);
        slDMAWait();
        ok=textures[surface]==first+surface;
    }
    if (ok) {
        /* Immutable tables avoid races with the previous frame's VDP1 reads. */
        slDMACopy(data+MF_HYBRID_TEXTURE_BYTES,
                  (void *)(JO_VDP1_VRAM+MF_HYBRID_LIGHT_VRAM),MF_HYBRID_LIGHT_BYTES);
        slDMAWait();
    }
    jo_free(data);
    return ok;
}

int mf_hybrid_validate(int first, unsigned offset)
{
    for (unsigned i = 0; i < MF_HYBRID_TEXTURE_DEFS; ++i) {
        int id = textures[i];
        if (id != first + (int)i || jo_sprite_get_width(id) != MF_HYBRID_TEXTURE_WIDTH ||
            jo_sprite_get_height(id) != MF_HYBRID_TEXTURE_HEIGHT ||
            __jo_sprite_pic[id].color_mode != COL_32K ||
            __jo_sprite_def[id].adr * 8u != offset)
            return 0;
        offset += TEXTURE_BYTES;
    }
    return offset<=MF_HYBRID_LIGHT_VRAM;
}

unsigned mf_hybrid_cycle(void)
{
    strips = strips == 4 ? 8 : strips == 8 ? 0 : 4;
    return strips * 2;
}

static void clip(int left, int right, int top, int bottom, int depth)
{
    SPRITE command = {
        .CTRL = FUNC_UserClip, .XA = left, .YA = top,
        .XC = right, .YC = bottom
    };
    slSetSprite(&command, jo_int2fixed(depth));
}

/* A fixed-height eye at the center of the viewport. Both planes share
   inverse depth and one horizon. The rear cross-section meets the painted
   ceiling and floor at Y79 and Y164. */
#define DEPTH_SCALE(n) (704-57*(n))
#define DEPTH_ROW(n) {2560*704/DEPTH_SCALE(n), \
    HORIZON+(FLOOR_EDGE-HORIZON)*704/DEPTH_SCALE(n), \
    HORIZON-(HORIZON-CEILING_EDGE)*704/DEPTH_SCALE(n)}
static const struct { unsigned short scale; unsigned char floor, ceiling; } depth_rows[] = {
    DEPTH_ROW(0), DEPTH_ROW(1), DEPTH_ROW(2), DEPTH_ROW(3), DEPTH_ROW(4),
    DEPTH_ROW(5), DEPTH_ROW(6), DEPTH_ROW(7), DEPTH_ROW(8),
};
#undef DEPTH_ROW
#undef DEPTH_SCALE

void mf_hybrid_draw(int camera, unsigned light_tick)
{
    int left=MF_HYBRID_START-camera+1;
    int right=MF_HYBRID_END-camera;
    if (!strips || textures[1]<0 || left>=SCREEN_WIDTH || right<0) return;
    if (left<0) left=0;
    if (right>=SCREEN_WIDTH) right=SCREEN_WIDTH-1;
    int center=camera+SCREEN_WIDTH/2-1;
    int depth=FIRST_DEPTH;
    unsigned phase=light_tick/MF_HYBRID_LIGHT_TICK_DIVISOR;
    clip(left,right,0,SCREEN_HEIGHT-1,depth--);
    for (int surface=0;surface<MF_HYBRID_TEXTURE_DEFS;surface++) {
        int step=8/(int)strips, rows=MF_HYBRID_TEXTURE_HEIGHT/(int)strips;
        unsigned offset=__jo_sprite_def[textures[surface]].adr*8u;
        for (int row=0;row<8;row+=step) {
            int top_row=surface ? 8-row : row;
            int bottom_row=surface ? top_row-step : top_row+step;
            int top=surface ? depth_rows[top_row].ceiling : depth_rows[top_row].floor;
            int bottom=(surface ? depth_rows[bottom_row].ceiling : depth_rows[bottom_row].floor)-1;
            /* One repeat outside each end provides coverage at the portal
               even under foreshortening. Offscreen repeats never submit. */
            for (int page=-1;page<=3;page++) {
                int x=PAGE_START+page*PAGE_WIDTH-center;
                /* At minimum scale (5/8), the viewport needs 256 world
                   pixels to either side of center. */
                if (x>260 || x+PAGE_WIDTH<-260) continue;
                int a=x*depth_rows[top_row].scale/4096, d=x*depth_rows[bottom_row].scale/4096;
                int b=(x+PAGE_WIDTH)*depth_rows[top_row].scale/4096;
                int c=(x+PAGE_WIDTH)*depth_rows[bottom_row].scale/4096;
                if ((a>right-160 && d>right-160) || (b<=left-160 && c<=left-160)) continue;
                unsigned page_phase=phase;
                if (page%2) {
                    page_phase+=MF_HYBRID_LIGHT_PHASES/2;
                    if (page_phase>=MF_HYBRID_LIGHT_PHASES) page_phase-=MF_HYBRID_LIGHT_PHASES;
                }
                SPRITE command = {
                    .CTRL=FUNC_Texture,
                    .PMOD=Window_In | ECdis | SPdis | (5 << 3) | CL_Gouraud,
                    .GRDA=MF_HYBRID_LIGHT_VRAM/8+surface*MF_HYBRID_LIGHT_PHASES+page_phase,
                    .SRCA=(offset+row*(MF_HYBRID_TEXTURE_HEIGHT/8)*TEXTURE_ROW_BYTES)/8,
                    .SIZE=((MF_HYBRID_TEXTURE_WIDTH/8)<<8) | rows,
                    .XA=a, .XB=b-1, .XC=c-1, .XD=d,
                    .YA=top-120, .YB=top-120, .YC=bottom-120, .YD=bottom-120,
                };
                slSetSprite(&command,jo_int2fixed(depth));
            }
            --depth;
        }
    }
    clip(0,SCREEN_WIDTH-1,0,SCREEN_HEIGHT-1,RESTORE_DEPTH);
}
