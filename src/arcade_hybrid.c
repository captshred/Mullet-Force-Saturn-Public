#include <jo/jo.h>
#include "arcade_hybrid.h"

_Static_assert(sizeof(SPRITE) == 32, "SGL sprite command size");

enum {
    SCREEN_WIDTH = 320, SCREEN_HEIGHT = 240,
    FIRST_DEPTH = 780, RESTORE_DEPTH = 710,
    FLOOR_EDGE = 164, CEILING_EDGE = 79, HORIZON = 122,
    TEXTURE_ROW_BYTES = MF_HYBRID_TEXTURE_WIDTH * 2,
    TEXTURE_BYTES = MF_HYBRID_TEXTURE_HEIGHT * TEXTURE_ROW_BYTES,
    PAGE_START = MF_HYBRID_START, PAGE_WIDTH = 304,
    DJ_STAGE_SHIFT = 150
};

static int textures[MF_HYBRID_TEXTURE_DEFS] = {-1, -1};
static unsigned strips = 4;
static int stage_first = -1;

static __attribute__((noinline,optimize("Os"))) int load_block(const char *name,int id,int width,int height)
{
    int size;
    char *data=jo_fs_read_file_in_dir(name,"COMBAT",&size);
    if(!data)return 0;
    int ok=size==width*height*2;
    if(ok) {
        jo_img image={.width=width,.height=height,.data=(jo_color *)data};
        ok=jo_sprite_add(&image)==id;
        slDMAWait();
    }
    jo_free(data);
    return ok;
}

/* Rear-plane world X and projected screen Y from approved Candidate B.
   The bottom endpoints carry their own room depth row. */
static const struct {
    unsigned char width, height, top, bottom, top_row, bottom_row;
    short top_left, top_right, bottom_left, bottom_right;
} stage[] = {
    {88,  5, 159, 166, 0, 2, 1890-DJ_STAGE_SHIFT, 2103-DJ_STAGE_SHIFT, 1890-DJ_STAGE_SHIFT, 2103-DJ_STAGE_SHIFT},
    {88,  8, 166, 172, 2, 2, 1890-DJ_STAGE_SHIFT, 2103-DJ_STAGE_SHIFT, 1890-DJ_STAGE_SHIFT, 2103-DJ_STAGE_SHIFT},
    {72,  8, 133, 142, 1, 0, 1967-DJ_STAGE_SHIFT, 2043-DJ_STAGE_SHIFT, 1955-DJ_STAGE_SHIFT, 2058-DJ_STAGE_SHIFT},
    {24, 27,  48,  83, 0, 0, 1985-DJ_STAGE_SHIFT, 2024-DJ_STAGE_SHIFT, 1985-DJ_STAGE_SHIFT, 2024-DJ_STAGE_SHIFT},
};
_Static_assert(sizeof(stage)/sizeof(stage[0]) == MF_DJ_STAGE_DEFS, "DJ stage definitions");

static unsigned texture_bytes(unsigned width, unsigned height)
{
    return (width * height * 2u + 31u) & ~31u;
}

void mf_hybrid_invalidate(void)
{
    textures[0] = textures[1] = stage_first = -1;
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
    if (!ok) return 0;

    /* Release the larger hybrid upload before reading the stage suffix. */
    data=jo_fs_read_file_in_dir("DJSTAGE.BIN","COMBAT",&size);
    if (!data) return 0;
    ok=size==MF_DJ_STAGE_BYTES;
    unsigned offset=0;
    int stage_base=first+MF_HYBRID_TEXTURE_DEFS;
    for (unsigned i=0;ok && i<MF_DJ_STAGE_DEFS;i++) {
        unsigned bytes=texture_bytes(stage[i].width,stage[i].height);
        if (offset+bytes>(unsigned)size) { ok=0; break; }
        jo_img image={.width=stage[i].width,.height=stage[i].height,.data=(jo_color *)(data+offset)};
        ok=jo_sprite_add(&image)==stage_base+(int)i;
        slDMAWait();
        offset+=bytes;
    }
    jo_free(data);
    if (!ok || offset!=MF_DJ_STAGE_BYTES) return 0;

    int sparkle=stage_base+MF_DJ_STAGE_DEFS;
    if(!load_block("DJSHINE.BIN",sparkle,MF_DJ_SPARKLE_SIZE,MF_DJ_SPARKLE_SIZE))return 0;
    /* Jo owns the allocation as one byte block. Only the explicit LUT-mode
       commands below draw from it, using four offsets into the same block. */
    if(!load_block("NEONBALL.BIN",sparkle+1,8,MF_BALL_BYTES/16))return 0;
    stage_first=stage_base;
    return 1;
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
    if (stage_first!=first+MF_HYBRID_TEXTURE_DEFS) return 0;
    for (unsigned i=0;i<MF_DJ_STAGE_DEFS;i++) {
        int id=stage_first+(int)i;
        if (jo_sprite_get_width(id)!=stage[i].width || jo_sprite_get_height(id)!=stage[i].height ||
            __jo_sprite_pic[id].color_mode!=COL_32K || __jo_sprite_def[id].adr*8u!=offset)
            return 0;
        offset+=texture_bytes(stage[i].width,stage[i].height);
    }
    int sparkle=stage_first+MF_DJ_STAGE_DEFS;
    return jo_sprite_get_width(sparkle)==MF_DJ_SPARKLE_SIZE &&
           jo_sprite_get_height(sparkle)==MF_DJ_SPARKLE_SIZE &&
           __jo_sprite_pic[sparkle].color_mode==COL_32K &&
           __jo_sprite_def[sparkle].adr*8u==offset &&
           __jo_sprite_def[sparkle+1].adr*8u==offset+MF_DJ_SPARKLE_BYTES &&
           jo_sprite_get_width(sparkle+1)==8 &&
           jo_sprite_get_height(sparkle+1)==MF_BALL_BYTES/16 &&
           offset+MF_DJ_SPARKLE_BYTES+MF_BALL_BYTES<=MF_HYBRID_LIGHT_VRAM;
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

static int stage_x(int world, int center, unsigned row)
{
    return (world-center)*depth_rows[row].scale/depth_rows[0].scale;
}

static __attribute__((noinline)) void draw_stage(int camera, unsigned tick)
{
    if (stage_first<0) return;
    int center=camera+SCREEN_WIDTH/2-1;
    for (unsigned i=0;i<MF_DJ_STAGE_DEFS;i++) {
        int a=stage_x(stage[i].top_left,center,stage[i].top_row);
        int b=stage_x(stage[i].top_right,center,stage[i].top_row);
        int d=stage_x(stage[i].bottom_left,center,stage[i].bottom_row);
        int c=stage_x(stage[i].bottom_right,center,stage[i].bottom_row);
        if ((b<=-160 && c<=-160) || (a>=160 && d>=160)) continue;
        SPRITE command={
            /* Replacement RGB555 with transparent zero (ball silhouette).
               Keep the SDK system clip active and disable texture end codes. */
            .CTRL=FUNC_Texture, .PMOD=ECdis | (5 << 3),
            .SRCA=__jo_sprite_def[stage_first+i].adr,
            .SIZE=((stage[i].width/8)<<8) | stage[i].height,
            .XA=a, .XB=b-1, .XC=c-1, .XD=d,
            .YA=stage[i].top-120, .YB=stage[i].top-120,
            .YC=stage[i].bottom-121, .YD=stage[i].bottom-121,
        };
        if (i==1) {
            /* Reuse the floor ramp and reverse the sweep at mid-cycle. */
            unsigned phase=(tick<120?tick:240-tick)>>3;
            command.PMOD|=CL_Gouraud;
            command.GRDA=MF_HYBRID_LIGHT_VRAM/8+phase;
        }
        /* After the room surfaces and clip restore, before shadows and actors. */
        slSetSprite(&command,jo_int2fixed(RESTORE_DEPTH-1-(int)i));
    }
}

/* 60 ticks per phrase. Four world edges repeat in each immutable bank.
   Reverse the ceiling in Crossfire; Chase traverses two laps of its ramp. */
enum { PHRASE_TICKS = MF_HYBRID_LIGHT_PERIOD/4 };
_Static_assert(MF_HYBRID_LIGHT_PHASES==3*16+8*4, "Disco table banks");

static void light_tables_for_surface(unsigned tables[4], unsigned phrase,
                                     unsigned tick, unsigned surface)
{
    unsigned base=MF_HYBRID_LIGHT_VRAM/8+surface*MF_HYBRID_LIGHT_PHASES;
    if (phrase==3) {
        base+=48u+(tick*8u/PHRASE_TICKS)*4u;
        for (unsigned column=0;column<4;column++) tables[column]=base+column;
        return;
    }
    unsigned phase=tick*(phrase==2 ? 32u : 16u)/PHRASE_TICKS;
    if (phrase==1 && surface) phase=0u-phase;
    base+=phrase*16u;
    for (unsigned column=0;column<4;column++)
        tables[column]=base+((phase+column*4u)&15u);
}

static void draw_room(int camera, unsigned light_tick)
{
    int left=MF_HYBRID_START-camera+1;
    int right=MF_HYBRID_END-camera;
    if (!strips || textures[1]<0 || left>=SCREEN_WIDTH || right<0) return;
    if (left<0) left=0;
    if (right>=SCREEN_WIDTH) right=SCREEN_WIDTH-1;
    int center=camera+SCREEN_WIDTH/2-1;
    int depth=FIRST_DEPTH;
    if (light_tick>=MF_HYBRID_LIGHT_PERIOD) light_tick=0;
    unsigned phrase=light_tick/PHRASE_TICKS;
    unsigned tick=light_tick%PHRASE_TICKS;
    clip(left,right,0,SCREEN_HEIGHT-1,depth--);
    for (int surface=0;surface<MF_HYBRID_TEXTURE_DEFS;surface++) {
        int step=8/(int)strips, rows=MF_HYBRID_TEXTURE_HEIGHT/(int)strips;
        unsigned offset=__jo_sprite_def[textures[surface]].adr*8u;
        unsigned tables[4];
        light_tables_for_surface(tables,phrase,tick,(unsigned)surface);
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
                SPRITE command = {
                    .CTRL=FUNC_Texture,
                    .PMOD=Window_In | ECdis | SPdis | (5 << 3) | CL_Gouraud,
                    .GRDA=tables[(unsigned)page&3u],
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

enum {
    REFLECTION_DEPTH=705, FACET_DEPTH=704, SPARKLE_DEPTH=703,
    TURN_TICKS=60
};
_Static_assert(MF_HYBRID_LIGHT_PERIOD%TURN_TICKS==0,"Disco turn must loop with the room clock");

#define DISCO_RGB(r,g,b) (0x8000u | (r) | (g)<<5 | (b)<<10)

static __attribute__((noinline,optimize("Os"))) void disco_glint(int x,int y,unsigned rx,unsigned ry,unsigned color,int depth,int diamond)
{
    if (x+(int)rx<-160 || x-(int)rx>=160) return;
    y-=120;
    SPRITE command={
        .CTRL=FUNC_Polygon, .PMOD=ECdis | SPdis, .COLR=color,
        .XA=diamond?x:x-(int)rx, .YA=y-(int)ry,
        .XB=x+(int)rx, .YB=diamond?y:y-(int)ry,
        .XC=diamond?x:x+(int)rx, .YC=y+(int)ry,
        .XD=x-(int)rx, .YD=diamond?y:y+(int)ry,
    };
    slSetSprite(&command,jo_int2fixed(depth));
}

static __attribute__((optimize("Os"))) void draw_reflections(int center,unsigned tick)
{
    /* The wall spot stays left of the stage art. Floor spots sort below actors. */
    static const short world_x[]={1845-DJ_STAGE_SHIFT,1925-DJ_STAGE_SHIFT,2005-DJ_STAGE_SHIFT};
    static const unsigned char y[]={128,38,198};
    static const unsigned short tint[]={DISCO_RGB(9,2,10),DISCO_RGB(2,10,11),DISCO_RGB(10,5,11)};
    if (!strips) return;
    for (unsigned i=0;i<3;i++) {
        unsigned phase=(tick+i*17u)%TURN_TICKS;
        unsigned travel=phase<30?phase:60-phase;
        unsigned color=tint[i]+(travel/3)*0x421u;
        disco_glint(world_x[i]-center+(int)travel*2-30,y[i]+(int)travel/6,
                    2+travel/9,i==2?2:1,color,REFLECTION_DEPTH,1);
    }
}

static __attribute__((noinline,optimize("Os"))) void draw_disco_ball(int center,unsigned tick)
{
    static const unsigned char span[]={10,14,16,12};
    static const unsigned short tint[]={
        DISCO_RGB(16,19,21),DISCO_RGB(10,18,20),DISCO_RGB(18,9,20),DISCO_RGB(12,13,21)
    };
    static const signed char flash_x[]={-11,8,4,-4,13,-9,1,11};
    static const unsigned char flash_y[]={68,65,77,63,71,75,68,75};
    int ball=(stage[3].top_left+stage[3].top_right)/2-center;
    if (ball+28<-160 || ball-28>=160) return;

    /* A highlight band crosses the globe without touching the suspension.
       Each row arrives at a different longitude; glints narrow at the limbs. */
    for (unsigned i=0;i<4;i++) {
        unsigned turn=(tick+i*8u)%TURN_TICKS;
        unsigned limb=turn<30?turn:60-turn;
        if (limb<5) continue;
        unsigned color=tint[i]+(limb/3)*0x421u;
        int x=ball+(int)(turn*2u*span[i]/TURN_TICKS)-span[i];
        disco_glint(x,63+(int)i*4,1+limb/13,1,color,FACET_DEPTH,0);
    }

    for (unsigned i=0;i<3;i++) {
        unsigned step=tick+i*19u;
        unsigned age=step%TURN_TICKS;
        if (!age || age>=43) continue;
        unsigned point=((step/TURN_TICKS)*2u+i*3u)&7u;
        unsigned peak=i==0?13u:9u+i;
        unsigned radius=1+peak*(age<7?age*5u:43u-age)/36u;
        unsigned tall=radius+radius/4u;
        int x=ball+flash_x[point], y=(int)flash_y[point]-120;
        SPRITE command={
            .CTRL=FUNC_Texture, .PMOD=ECdis | (5 << 3),
            .SRCA=__jo_sprite_def[stage_first+MF_DJ_STAGE_DEFS].adr,
            .SIZE=(1<<8)|MF_DJ_SPARKLE_SIZE,
            .XA=x-(int)radius, .XB=x+(int)radius, .XC=x+(int)radius, .XD=x-(int)radius,
            .YA=y-(int)tall, .YB=y-(int)tall, .YC=y+(int)tall, .YD=y+(int)tall,
        };
        slSetSprite(&command,jo_int2fixed(SPARKLE_DEPTH));
    }
}

static __attribute__((noinline)) void draw_equalizer(int camera,int center,unsigned tick)
{
    /* Dim only the luminous ends of three existing cabinet bands.
       The shared peak recurs at the room-clock loop boundary. */
    if (camera<1680-DJ_STAGE_SHIFT || tick<8) return;
    for (unsigned band=0;band<3;band++) {
        unsigned step=(tick+band*5u)&15u;
        unsigned cover=step<4 ? 3-step : (step-4)>>2;
        if (cover)
            disco_glint(1993-DJ_STAGE_SHIFT+(int)band*11-center,band==1?151:154,
                        5,cover,DISCO_RGB(2,0,3),702,0);
    }
}

void mf_hybrid_draw(int camera, unsigned light_tick)
{
    if (light_tick>=MF_HYBRID_LIGHT_PERIOD) light_tick=0;
    draw_room(camera,light_tick);
    draw_stage(camera,light_tick);
    if (stage_first<0 || camera+SCREEN_WIDTH<=MF_HYBRID_START+1) return;
    int center=camera+SCREEN_WIDTH/2-1;
    draw_reflections(center,light_tick);
    draw_disco_ball(center,light_tick);
    draw_equalizer(camera,center,light_tick);
}

__attribute__((noinline,optimize("Os"))) void mf_beach_draw(int camera,const mf_beach_round *round)
{
    if(stage_first<0)return;
    unsigned lut=__jo_sprite_def[stage_first+MF_DJ_STAGE_DEFS+1].adr;
    for(int i=0;i<MF_BEACH_BALLS;i++) {
        const mf_beach_ball *b=&round->balls[i];
        int x=b->x/MF_BEACH_SUBPIXELS-camera, y=b->y/MF_BEACH_SUBPIXELS;
        if(!b->live || x<=-MF_BEACH_HALF || x>=MF_BEACH_VIEW_WIDTH+MF_BEACH_HALF ||
           y<=-MF_BEACH_HALF || y>=MF_BEACH_VIEW_HEIGHT+MF_BEACH_HALF)continue;
        SPRITE command={
            .CTRL=FUNC_Texture, .PMOD=ECdis | CL16Look, .COLR=lut,
            .SRCA=lut+(MF_BALL_LUT_BYTES+((b->age>>2)&3)*MF_BALL_POSE_BYTES)/8,
            .SIZE=(3<<8)|MF_BALL_SIZE,
            .XA=x-172, .XB=x-149, .XC=x-149, .XD=x-172,
            .YA=y-132, .YB=y-132, .YC=y-109, .YD=y-109,
        };
        slSetSprite(&command,jo_int2fixed(399));
    }
}

void mf_beach_victory_draw(int actor,int x,int y,int facing,int depth,int palette)
{
    int height=actor ? MF_CHUCK_VICTORY_HEIGHT : MF_BUCK_VICTORY_HEIGHT;
    int left=x-MF_VICTORY_WIDTH/2-160,top=y-height+1-120;
    int right=left+MF_VICTORY_WIDTH-1,bottom=top+height-1;
    SPRITE command={
        .CTRL=FUNC_Texture | (facing<0 ? 16 : 0),
        .PMOD=ECdis | (4<<3), /* 256-color bank, index zero transparent. */
        .COLR=palette*256,
        .SRCA=mf_roxie_victory_address()+(actor ? MF_BUCK_VICTORY_BYTES/8 : 0),
        .SIZE=(MF_VICTORY_WIDTH/8<<8)|height,
        .XA=left,.XB=right,.XC=right,.XD=left,
        .YA=top,.YB=top,.YC=bottom,.YD=bottom,
    };
    slSetSprite(&command,jo_int2fixed(depth));
}

/* Large lettering uses the room's existing untextured polygon primitive. */
void mf_beach_title(unsigned tick)
{
    static const unsigned short letters[]={
        0x6b6e, 0x2bed, 0x5ffd, 0x7927, 0x79a7, 0x0, 0x6ba4, 0x2bed, 0x6bad, 0x7492, 0x5a92, 0x2482
    };
    static const unsigned short colors[]={0x83ff,0xfc1f,0xffe0,0xffff};
    if(tick&8)return;
    disco_glint(0,122,148,23,DISCO_RGB(2,0,5),201,0);
    unsigned color=colors[(tick>>4)&3];
    for(unsigned i=0;i<sizeof letters/sizeof *letters;i++) {
        unsigned bits=letters[i];
        for(int y=4;y>=0;y--)for(int x=2;x>=0;x--,bits>>=1)
            if(bits&1)disco_glint((int)i*24+x*6-141,108+y*7,3,3,color,200,0);
    }
}
