#include <jo/jo.h>
#include "arcade_hybrid.h"

_Static_assert(sizeof(SPRITE) == 32, "SGL sprite command size");

enum {
    SCREEN_WIDTH = 320, SCREEN_HEIGHT = 240,
    CLIP_DEPTH = 730, SURFACE_DEPTH = 720, RESTORE_DEPTH = 710,
    FLOOR_EDGE = 164, CEILING_EDGE = 79,
    TEXTURE_SIDE = 32, TEXTURE_ROW_BYTES = TEXTURE_SIDE * 2
};

static int textures[MF_HYBRID_TEXTURE_DEFS] = {-1, -1};
static unsigned strips = 4;

void mf_hybrid_invalidate(void)
{
    textures[0] = textures[1] = -1;
}

int mf_hybrid_load(int first)
{
    jo_color *pixels = jo_malloc(TEXTURE_SIDE * TEXTURE_ROW_BYTES);
    if (!pixels) return 0;
    jo_img image = {.width = TEXTURE_SIDE, .height = TEXTURE_SIDE, .data = pixels};
    int ok = 1;
    for (int surface = 0; surface < MF_HYBRID_TEXTURE_DEFS; ++surface) {
        for (int y = 0; y < TEXTURE_SIDE; ++y)
            for (int x = 0; x < TEXTURE_SIDE; ++x) {
                const int line = !(x & 3) || !(y & 3);
                pixels[y * TEXTURE_SIDE + x] = surface
                    ? (line ? JO_COLOR_RGB(158, 78, 173) : JO_COLOR_RGB(32, 15, 42))
                    : (line ? JO_COLOR_RGB(45, 151, 168) : JO_COLOR_RGB(11, 29, 44));
            }
        textures[surface] = jo_sprite_add(&image);
        slDMAWait();
        if (textures[surface] != first + surface) {
            ok = 0;
            break;
        }
    }
    jo_free(pixels);
    return ok;
}

int mf_hybrid_validate(int first, unsigned offset)
{
    for (unsigned i = 0; i < MF_HYBRID_TEXTURE_DEFS; ++i) {
        int id = textures[i];
        if (id != first + (int)i || jo_sprite_get_width(id) != TEXTURE_SIDE ||
            jo_sprite_get_height(id) != TEXTURE_SIDE ||
            __jo_sprite_pic[id].color_mode != COL_32K ||
            __jo_sprite_def[id].adr * 8u != offset)
            return 0;
        offset += TEXTURE_SIDE * TEXTURE_ROW_BYTES;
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

/* Each strip uses consecutive rows of the same texture. Project from fixed
   room-space X endpoints, with margins beyond the visible portal for clipping.
   The ratio rises from 192/256 at the wall to 192/160 at the near edge. */
static void edge(int camera, int row, int ceiling, Sint16 *left, Sint16 *right, Sint16 *y)
{
    int depth = ceiling ? 8 - row : row;
    int denominator = 256 - 12 * depth;
    int center = camera + SCREEN_WIDTH / 2 - 1;
    *left = ((MF_HYBRID_START - 160 - center) * 192) / denominator;
    *right = ((MF_HYBRID_END + 160 - center) * 192) / denominator;
    int span = ceiling ? CEILING_EDGE : SCREEN_HEIGHT - FLOOR_EDGE;
    int rise = (span * 20 * depth) / denominator;
    *y = (ceiling ? CEILING_EDGE - rise : FLOOR_EDGE + rise) - SCREEN_HEIGHT / 2;
}

void mf_hybrid_draw(int camera)
{
    /* Match NBG1 source X = screen X + camera - 1. User clipping keeps
       offscreen UVs intact as the threshold moves across the viewport. */
    int left = MF_HYBRID_START - camera + 1;
    int right = MF_HYBRID_END - camera;
    if (!strips || textures[1] < 0 || left >= SCREEN_WIDTH || right < 0) return;
    if (left < 0) left = 0;
    if (right >= SCREEN_WIDTH) right = SCREEN_WIDTH - 1;
    clip(left, right, CLIP_DEPTH);
    for (int surface = 0; surface < MF_HYBRID_TEXTURE_DEFS; ++surface) {
        unsigned rows = TEXTURE_SIDE / strips;
        unsigned long offset = __jo_sprite_def[textures[surface]].adr * 8u;
        SPRITE command = {
            .CTRL = FUNC_Texture, .PMOD = Window_In | ECdis | SPdis | (5 << 3),
            .SIZE = ((TEXTURE_SIDE / 8) << 8) | rows
        };
        edge(camera, 0, surface, &command.XA, &command.XB, &command.YA);
        for (unsigned i = 0; i < strips; ++i) {
            Sint16 bottom;
            edge(camera, (i + 1) * (8 / strips), surface, &command.XD, &command.XC, &bottom);
            command.YB = command.YA;
            command.YC = command.YD = bottom - (i + 1 < strips || !surface);
            command.SRCA = (offset + i * rows * TEXTURE_ROW_BYTES) / 8;
            slSetSprite(&command, jo_int2fixed(SURFACE_DEPTH));
            command.XA = command.XD;
            command.XB = command.XC;
            command.YA = bottom;
        }
    }
    clip(0, SCREEN_WIDTH - 1, RESTORE_DEPTH);
}
