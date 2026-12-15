#include "build-info.h"
#if MF_ARCADE_ENEMY_BANK
#include "enemy_sprite_bank.h"
#include "roxie.h"
#include "roxie_data.h"
#if MF_ARCADE_HYBRID
#include "arcade_hybrid.h"
#define HYBRID_DEFS (MF_HYBRID_TEXTURE_DEFS + MF_DJ_STAGE_DEFS + 2)
#define HYBRID_BYTES (MF_HYBRID_TEXTURE_BYTES + MF_DJ_STAGE_BYTES + MF_DJ_SPARKLE_BYTES + MF_BALL_BYTES)
#else
#define HYBRID_DEFS 0
#define HYBRID_BYTES 0
#endif
#if MF_EUGENE_COMBAT
#include "eugene_data.h"
static int eugene_ids[MF_EUGENE_DEFS];
enum { CAN_DEFS=3, CAN_BYTES=3*32*48*2 };
int mf_load_arcade_cans(int first);
int mf_load_area_juice(int expected);
#endif

static int ids[MF_ROXIE_DEFS], resident;
static jo_palette *base_palette,*flash_palette;

#if MF_ARCADE_HYBRID
/* Palette 3 has mutually exclusive owners in the three area banks. */
jo_palette *mf_casino_colors(void){return flash_palette;}
#endif

void mf_roxie_palette(jo_palette *base,jo_palette *flash)
{
    base_palette=base;
    flash_palette=flash;
}

#if MF_ARCADE_HYBRID
static unsigned short *victory_backup;

unsigned mf_roxie_victory_address(void)
{
    return (0x10000u+MF_SHARED_BYTES)/8;
}

static int victory_fence(void)
{
    JO_VDP1_PTMR=0;
    for(unsigned spin=0;spin<1000000u;spin++)
        if(JO_VDP1_EDSR&2u)return 1;
    JO_VDP1_PTMR=2;
    return 0;
}

int mf_roxie_victory_begin(const mf_game *g)
{
    const unsigned start=0x10000u+MF_SHARED_BYTES;
    _Static_assert(MF_VICTORY_BYTES<=MF_ROXIE_BYTES,"Victory exceeds Roxie texture slice");
    if(victory_backup)return 1;
    if(!g->in_arcade || !g->beach.results || g->stage!=MF_STAGE_LEVEL1)return 0;
    for(int i=0;i<MF_ENEMIES;i++)
        if(g->enemies[i].state!=MF_ENEMY_ABSENT && g->enemy_class[i]==MF_ENEMY_ROXIE)return 0;
    for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++)
        if(g->roxie_gum[i].life || g->roxie_gum[i].splat)return 0;
    if(!resident || mf_enemy_bank_current()!=&mf_arcade_bank_spec ||
       __jo_sprite_def[ids[0]].adr*8u!=start)return 0;
    int size;
    unsigned short *data=(void *)jo_fs_read_file_in_dir("VPOSE.BIN","COMBAT",&size);
    if(!data)return 0;
    if(size!=MF_VICTORY_BYTES || !victory_fence()) {
        jo_free(data);
        return 0;
    }
    volatile unsigned short *vram=(void *)(JO_VDP1_VRAM+start);
    /* Reuse the sector-read buffer as the exact restoration image. */
    for(unsigned i=0;i<MF_VICTORY_BYTES/2;i++) {
        unsigned short previous=vram[i];
        vram[i]=data[i];
        data[i]=previous;
    }
    victory_backup=data;
    JO_VDP1_PTMR=2;
    return 1;
}

int mf_roxie_victory_end(void)
{
    if(!victory_backup)return 1;
    if(!victory_fence())return 0;
    volatile unsigned short *vram=(void *)(JO_VDP1_VRAM+0x10000u+MF_SHARED_BYTES);
    for(unsigned i=0;i<MF_VICTORY_BYTES/2;i++)vram[i]=victory_backup[i];
    jo_free(victory_backup);
    victory_backup=0;
    JO_VDP1_PTMR=2;
    return 1;
}
#endif

static void invalidate(void)
{
    resident=0;
#if MF_ARCADE_HYBRID
    mf_hybrid_invalidate();
#endif
    for(int i=0;i<MF_ROXIE_DEFS;i++)ids[i]=-1;
#if MF_EUGENE_COMBAT
    for(int i=0;i<MF_EUGENE_DEFS;i++)eugene_ids[i]=-1;
#endif
}

static int load_chunk(const char *name,int expected,int first,int stop,int eugene)
{
    int size=0,offset=first?0:512,ok=0;
    jo_palette *palette=eugene?flash_palette:base_palette;
    int *handles=ids;
#if MF_EUGENE_COMBAT
    if(eugene)handles=eugene_ids;
#endif
    char *file=jo_fs_read_file_in_dir(name,"COMBAT",&size);
    if(!file)return 0;
    if(size==expected) {
        if(!first)for(int i=0;i<255;i++) {
            const unsigned char *color=(const unsigned char *)file+2*i;
            palette->data[i]=(color[0]<<8)|color[1];
        }
        ok=1;
        for(int i=first;i<stop;i++) {
            unsigned w,h;
#if MF_EUGENE_COMBAT
            if(eugene){w=eugene_pieces[i].w;h=eugene_pieces[i].h;}
            else
#endif
            {w=roxie_pieces[i].w;h=roxie_pieces[i].h;}
            int bytes=(w*h+31u)&~31u;
            if(bytes>size-offset){ok=0;break;}
            jo_img_8bits image={.width=w,.height=h,.data=(unsigned char *)file+offset};
            handles[i]=jo_sprite_add_8bits_image(&image);
            if(handles[i]<0){ok=0;break;}
            offset+=bytes;
        }
        slDMAWait();
    }
    jo_free(file);
    return ok && offset==size;
}

static int install(jo_palette *shared)
{
    if(shared || !base_palette || base_palette->id!=2 || !flash_palette || flash_palette->id!=3)return 0;
    if(!load_chunk("ROXIE0.BIN",MF_ROXIE_CHUNK_0_BYTES,0,MF_ROXIE_CHUNK_SPLIT,0) ||
       !load_chunk("ROXIE1.BIN",MF_ROXIE_CHUNK_1_BYTES,MF_ROXIE_CHUNK_SPLIT,MF_ROXIE_DEFS,0))return 0;
#if MF_EUGENE_COMBAT
    if(!load_chunk("EUGENE0.BIN",MF_EUGENE_CHUNK_0_BYTES,0,MF_EUGENE_SPLIT,1) ||
       !load_chunk("EUGENE1.BIN",MF_EUGENE_CHUNK_1_BYTES,MF_EUGENE_SPLIT,MF_EUGENE_DEFS,1) ||
       !mf_load_arcade_cans(MF_SHARED_DEFS+MF_ROXIE_DEFS+MF_EUGENE_DEFS) ||
       !mf_load_area_juice(MF_SHARED_DEFS+MF_ROXIE_DEFS+MF_EUGENE_DEFS+CAN_DEFS))return 0;
#else
    /* Slot 3 can host Eugene when he lands. This preview uses it for a
       palette-only flash, which allocates neither pixels nor definitions. */
    for(int i=0;i<255;i++) {
        unsigned color=base_palette->data[i];
        unsigned r=(color&31)+10,g=((color>>5)&31)+3,b=((color>>10)&31)/2;
        flash_palette->data[i]=0x8000u|(r>31?31:r)|((g>31?31:g)<<5)|(b<<10);
    }
#endif
#if MF_ARCADE_HYBRID
    if (!mf_hybrid_load(MF_SHARED_DEFS + MF_ROXIE_DEFS + MF_EUGENE_DEFS + CAN_DEFS + 1))
        return 0;
#endif
    resident=1;
    return 1;
}

static int validate(int first)
{
    unsigned end=0x10000u+MF_SHARED_BYTES;
    if(!resident)return 0;
    for(int i=0;i<MF_ROXIE_DEFS;i++) {
        int id=ids[i],w=roxie_pieces[i].w,h=roxie_pieces[i].h;
        if(id!=first+i || jo_sprite_get_width(id)!=w || jo_sprite_get_height(id)!=h ||
           __jo_sprite_pic[id].color_mode!=COL_256 ||
           (unsigned long)jo_sprite_get_raw_data(id)-JO_VDP1_VRAM!=end)return 0;
        end+=(w*h+31u)&~31u;
    }
    if(end!=0x10000u+MF_SHARED_BYTES+MF_ROXIE_BYTES)return 0;
#if MF_EUGENE_COMBAT
    for(int i=0;i<MF_EUGENE_DEFS;i++) {
        int id=eugene_ids[i],w=eugene_pieces[i].w,h=eugene_pieces[i].h;
        if(id!=first+MF_ROXIE_DEFS+i || jo_sprite_get_width(id)!=w ||
           jo_sprite_get_height(id)!=h || __jo_sprite_pic[id].color_mode!=COL_256 ||
           (unsigned long)jo_sprite_get_raw_data(id)-JO_VDP1_VRAM!=end)return 0;
        end+=(w*h+31u)&~31u;
    }
    if(end!=0x10000u+MF_SHARED_BYTES+MF_ROXIE_BYTES+MF_EUGENE_BYTES)return 0;
#if MF_ARCADE_HYBRID
    if (!mf_hybrid_validate(first + MF_ROXIE_DEFS + MF_EUGENE_DEFS + CAN_DEFS + 1,
                            end + CAN_BYTES + MF_MULLET_JUICE_BYTES))
        return 0;
#endif
#endif
    return 1;
}

const mf_enemy_bank_spec mf_arcade_bank_spec={
#if MF_EUGENE_COMBAT
    MF_ENEMY_BANK_ARCADE,MF_ROXIE_DEFS+MF_EUGENE_DEFS+CAN_DEFS+1+HYBRID_DEFS,MF_ROXIE_BYTES+MF_EUGENE_BYTES+CAN_BYTES+MF_MULLET_JUICE_BYTES+HYBRID_BYTES,
#else
    MF_ENEMY_BANK_ARCADE,MF_ROXIE_DEFS,MF_ROXIE_BYTES,
#endif
    install,invalidate,validate
};

_Static_assert(MF_ROXIE_BYTES<=71680u,"Roxie texture budget exceeded");
_Static_assert(MF_SHARED_BYTES+MF_ROXIE_BYTES+71680u+16384u+HYBRID_BYTES<=458488u,"Arcade reserves exceeded");

#if MF_ARCADE_HYBRID
_Static_assert(0x10000u+MF_SHARED_BYTES+MF_ROXIE_BYTES+71680u+16384u+HYBRID_BYTES
               <=MF_HYBRID_LIGHT_VRAM,"Arcade textures and props overlap lighting tables");
#endif

static void draw_pose(unsigned frame,int x,int y,int height,int direction,int flash)
{
    if(!resident)return;
    if(x<-96 || x>416)return;
#if MF_EUGENE_COMBAT
    /* The shared bank owns slot 3 for Eugene. Blink without remapping slot 2. */
    if(flash && (flash&2))return;
    jo_sprite_set_palette(base_palette->id);
#else
    jo_sprite_set_palette(flash?flash_palette->id:base_palette->id);
#endif
    jo_sprite_restore_sprite_scale();
    if(direction<0)jo_sprite_enable_horizontal_flip();
    else jo_sprite_disable_horizontal_flip();
    for(int i=roxie_frames[frame].first;i<roxie_frames[frame].first+roxie_frames[frame].count;i++) {
        int left=direction>0?x+roxie_pieces[i].x:x-roxie_pieces[i].x-roxie_pieces[i].w;
        jo_sprite_draw3D2(ids[i],left,y-height+roxie_pieces[i].y,650-2*y);
    }
    jo_sprite_disable_horizontal_flip();
}

#if MF_ROXIE_COMBAT
#if MF_EUGENE_COMBAT
_Static_assert(CAN_BYTES+MF_MULLET_JUICE_BYTES<=16384u,"Arcade prop reserve exceeded");
_Static_assert(MF_EUGENE_BYTES<=71680u,"Eugene texture reserve exceeded");
_Static_assert(MF_SHARED_DEFS+MF_ROXIE_DEFS+MF_EUGENE_DEFS+CAN_DEFS+1+HYBRID_DEFS<=JO_MAX_SPRITE,
               "Mixed arcade sprite definition capacity exceeded");

static void draw_eugene_pose(unsigned frame,int x,int y,int height,int facing)
{
    if(!resident || x<-104 || x>424)return;
    jo_sprite_set_palette(flash_palette->id);
    jo_sprite_restore_sprite_scale();
    if(facing<0)jo_sprite_enable_horizontal_flip();
    else jo_sprite_disable_horizontal_flip();
    for(int i=eugene_frames[frame].first;i<eugene_frames[frame].first+eugene_frames[frame].count;i++) {
        int left=facing>0?x+eugene_pieces[i].x:x-eugene_pieces[i].x-eugene_pieces[i].w;
        jo_sprite_draw3D2(eugene_ids[i],left,y-height+eugene_pieces[i].y,650-2*y);
    }
    jo_sprite_disable_horizontal_flip();
}

void mf_eugene_draw_combat(const mf_game *g,int camera)
{
    static const unsigned char idle[]={0,1,2,1};
    for(int slot=0;slot<MF_ENEMIES;slot++) {
        const mf_enemy *e=&g->enemies[slot];
        const mf_eugene_actor *actor=&g->eugene[slot];
        if(e->state==MF_ENEMY_ABSENT || g->enemy_class[slot]!=MF_ENEMY_EUGENE)continue;
        int x=e->x/256-camera,y=e->y/256;
        unsigned frame=idle[(g->ticks/11+slot)&3];
        switch(e->state) {
        case MF_ENEMY_WALK: frame=3+((e->walk/6)&3);break;
        case MF_ENEMY_WINDUP:
            frame=actor->move==MF_EUGENE_FLING?7+(e->timer<=16):10+(e->timer<=20);
            break;
        case MF_ENEMY_ACTIVE: frame=actor->move==MF_EUGENE_FLING?9:12;break;
        case MF_ENEMY_HURT: frame=13+actor->strong_hurt;break;
        case MF_ENEMY_DYING: frame=e->timer>22?15:e->timer>14?16:17;break;
        }
        draw_eugene_pose(frame,x,y,0,e->facing);
        if(frame==12)draw_eugene_pose(20,x+e->facing*MF_EUGENE_SPRAY_X,y,MF_EUGENE_SPRAY_Z,e->facing);
    }
    for(int i=0;i<MF_EUGENE_SHOTS;i++) {
        const mf_eugene_shot *shot=&g->eugene_shots[i];
        if(shot->life || shot->splat)
            draw_eugene_pose(shot->splat?19:18,shot->x/256-camera,shot->y/256,
                             MF_EUGENE_SHOT_Z,shot->facing);
    }
}
#endif

void mf_roxie_draw_combat(const mf_game *g,int camera)
{
    static const unsigned char idle[]={0,1,2,1};
    for(int slot=0;slot<MF_ENEMIES;slot++) {
        const mf_enemy *e=&g->enemies[slot];
        const mf_roxie_actor *r=&g->roxie[slot];
        if(e->state==MF_ENEMY_ABSENT || g->enemy_class[slot]!=MF_ENEMY_ROXIE)continue;
        unsigned frame;
        switch(e->state) {
        case MF_ENEMY_WINDUP:
            if(r->move==MF_ROXIE_GUM)
                frame=e->timer>24?0:e->timer>16?1:e->timer>8?2:12;
            else frame=r->move==MF_ROXIE_ROLL?7:10;
            break;
        case MF_ENEMY_ACTIVE:
            frame=r->move==MF_ROXIE_ROLL?(e->timer>18?8:e->timer>=10?9:3):
                  r->move==MF_ROXIE_FLY?(e->timer>=8?11:4):13;
            break;
        case MF_ENEMY_DYING:
            frame=e->timer>22?16:e->timer>15?17:18;
            break;
        case MF_ENEMY_HURT:
            frame=r->knocked?(e->timer>22?16:e->timer>15?17:18):e->timer>7?14:15;
            break;
        case MF_ENEMY_RECOVER: frame=r->knocked?19:3+((e->walk/6)&3);break;
        case MF_ENEMY_WALK: frame=3+((e->walk/6)&3);break;
        default: frame=idle[(g->ticks/12)&3];break;
        }
        /* The authored airborne kick already includes a 19px origin offset. */
        int height=r->height-(frame==11?19:0);
        draw_pose(frame,e->x/256-camera,e->y/256,height,e->facing,
#if MF_EUGENE_COMBAT
                  e->flash?e->flash:e->fire_flash
#else
                  e->flash || e->fire_flash
#endif
                  );
    }
    for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++) {
        const mf_roxie_gum *gum=&g->roxie_gum[i];
        if(gum->life || gum->splat)
            draw_pose(gum->splat?21:20,gum->x/256-camera,gum->y/256,49,gum->dir,0);
    }
}
#else
void mf_roxie_draw(unsigned tick,int camera,int flash)
{
    static const unsigned char idle[]={0,1,2,1};
    unsigned phase=tick%480u, leg=phase%240u;
    int direction=phase<240?1:-1, x=direction>0?180:348;
    unsigned frame;
    if(leg<96)frame=idle[(leg/12)%4];
    else {
        x+=direction*(int)((leg-96)*168/144);
        frame=3+((leg-96)/6)%4;
    }
    draw_pose(frame,x-camera,208,0,direction,flash);
}
#endif
#endif
