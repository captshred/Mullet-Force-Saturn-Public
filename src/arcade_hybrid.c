#include <jo/jo.h>
#include "arcade_hybrid.h"

_Static_assert(sizeof(SPRITE) == 32, "SGL sprite command size");

enum {
    SCREEN_WIDTH = 320, SCREEN_HEIGHT = 240,
    FIRST_DEPTH = 780, RESTORE_DEPTH = 710,
    FLOOR_EDGE = 164, CEILING_EDGE = 79,
    TEXTURE_ROW_BYTES = MF_HYBRID_TEXTURE_WIDTH * 2,
    TEXTURE_BYTES = MF_HYBRID_TEXTURE_HEIGHT * TEXTURE_ROW_BYTES,
    PAGE_START = 720, PAGE_WIDTH = 480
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
    int ok=size==MF_HYBRID_TEXTURE_BYTES;
    for (int surface=0;ok && surface<MF_HYBRID_TEXTURE_DEFS;surface++) {
        jo_img image = {
            .width=MF_HYBRID_TEXTURE_WIDTH, .height=MF_HYBRID_TEXTURE_HEIGHT,
            .data=(jo_color *)(data+surface*TEXTURE_BYTES)
        };
        textures[surface]=jo_sprite_add(&image);
        slDMAWait();
        ok=textures[surface]==first+surface;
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
    return 1;
}

unsigned mf_hybrid_cycle(void)
{
    strips = strips == 4 ? 8 : strips == 8 ? 0 : 4;
    return strips * 2;
}

static void clip(int left, int right, int depth)
{
    SPRITE command = {
        .CTRL = FUNC_UserClip, .XA = left, .YA = 0,
        .XC = right, .YC = SCREEN_HEIGHT - 1
    };
    slSetSprite(&command, jo_int2fixed(depth));
}

/* The horizontal origin and repeat period are shared across both rooms.
   The same projected edge is used by neighboring panels and depth strips. */
#define DEPTH_SCALE(n) (256-12*(n))
#define DEPTH_ROW(n) {192*4096/DEPTH_SCALE(n), \
    FLOOR_EDGE+(SCREEN_HEIGHT-FLOOR_EDGE)*20*(n)/DEPTH_SCALE(n), \
    CEILING_EDGE-CEILING_EDGE*20*(n)/DEPTH_SCALE(n)}
static const struct { unsigned short scale; unsigned char floor, ceiling; } depth_rows[] = {
    DEPTH_ROW(0), DEPTH_ROW(1), DEPTH_ROW(2), DEPTH_ROW(3), DEPTH_ROW(4),
    DEPTH_ROW(5), DEPTH_ROW(6), DEPTH_ROW(7), DEPTH_ROW(8),
};
#undef DEPTH_ROW
#undef DEPTH_SCALE

/* Preserve the painted pillar, cabinet tops, angled neon trim and stools.
   The plateau after the furniture exposes the full projected floor. */
static int strip_left(int surface, int top, int bottom)
{
    if (!surface) return top<209 ? 1112 : MF_HYBRID_SURFACE_START;
    if (bottom<=24) return 896;
    if (bottom<=40) return 950;
    if (bottom<=56) return 1048;
    return 1192;
}

void mf_hybrid_draw(int camera)
{
    if (!strips || textures[1]<0 || MF_HYBRID_SURFACE_START-camera+1>=SCREEN_WIDTH) return;
    int right=MF_HYBRID_END-camera;
    if (right<0) return;
    if (right>=SCREEN_WIDTH) right=SCREEN_WIDTH-1;
    int center=camera+SCREEN_WIDTH/2-1;
    int last_left=-1;
    int depth=FIRST_DEPTH;
    for (int surface=0;surface<MF_HYBRID_TEXTURE_DEFS;surface++) {
        int step=8/(int)strips, rows=MF_HYBRID_TEXTURE_HEIGHT/(int)strips;
        unsigned offset=__jo_sprite_def[textures[surface]].adr*8u;
        for (int row=0;row<8;row+=step) {
            int top_row=surface ? 8-row : row;
            int bottom_row=surface ? top_row-step : top_row+step;
            int top=surface ? depth_rows[top_row].ceiling : depth_rows[top_row].floor;
            int bottom=(surface ? depth_rows[bottom_row].ceiling : depth_rows[bottom_row].floor)-1;
            int left=strip_left(surface,top,bottom)-camera+1;
            if (left>right) continue;
            if (left<0) left=0;
            if (left!=last_left) {
                clip(left,right,depth--);
                last_left=left;
            }
            /* One repeat outside each end provides coverage at the portal
               even under foreshortening. Offscreen repeats never submit. */
            for (int page=-1;page<=3;page++) {
                int x=PAGE_START+page*PAGE_WIDTH-center;
                /* At minimum scale (3/4), the 320-pixel viewport spans
                   less than +/-224 world pixels around center. */
                if (x>224 || x+PAGE_WIDTH<-224) continue;
                int a=x*depth_rows[top_row].scale/4096, d=x*depth_rows[bottom_row].scale/4096;
                int b=(x+PAGE_WIDTH)*depth_rows[top_row].scale/4096;
                int c=(x+PAGE_WIDTH)*depth_rows[bottom_row].scale/4096;
                if ((a>=right-159 && d>=right-159) || (b<=left-160 && c<=left-160)) continue;
                SPRITE command = {
                    .CTRL=FUNC_Texture | (page % 2 ? (1 << 4) : 0),
                    .PMOD=Window_In | ECdis | SPdis | (5 << 3),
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
    if (last_left>=0) clip(0,SCREEN_WIDTH-1,RESTORE_DEPTH);
}
