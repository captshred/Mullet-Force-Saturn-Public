#include "build-info.h"
#if MF_ARCADE_ENEMY_BANK
#include "enemy_sprite_bank.h"
#include "roxie.h"
#include "roxie_data.h"

static int ids[MF_ROXIE_DEFS], resident;
static jo_palette *base_palette,*flash_palette;

void mf_roxie_palette(jo_palette *base,jo_palette *flash)
{
    base_palette=base;
    flash_palette=flash;
}

static void invalidate(void)
{
    resident=0;
    for(int i=0;i<MF_ROXIE_DEFS;i++)ids[i]=-1;
}

static int load_chunk(const char *name,int expected,int first,int stop)
{
    int size=0,offset=first?0:512,ok=0;
    char *file=jo_fs_read_file_in_dir(name,"COMBAT",&size);
    if(!file)return 0;
    if(size==expected) {
        if(!first)for(int i=0;i<255;i++) {
            const unsigned char *color=(const unsigned char *)file+2*i;
            base_palette->data[i]=(color[0]<<8)|color[1];
        }
        ok=1;
        for(int i=first;i<stop;i++) {
            unsigned w=roxie_pieces[i].w,h=roxie_pieces[i].h;
            int bytes=(w*h+31u)&~31u;
            if(bytes>size-offset){ok=0;break;}
            jo_img_8bits image={.width=w,.height=h,.data=(unsigned char *)file+offset};
            ids[i]=jo_sprite_add_8bits_image(&image);
            if(ids[i]<0){ok=0;break;}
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
    if(!load_chunk("ROXIE0.BIN",MF_ROXIE_CHUNK_0_BYTES,0,MF_ROXIE_CHUNK_SPLIT) ||
       !load_chunk("ROXIE1.BIN",MF_ROXIE_CHUNK_1_BYTES,MF_ROXIE_CHUNK_SPLIT,MF_ROXIE_DEFS))return 0;
    /* Slot 3 can host Eugene when he lands. This preview uses it for a
       palette-only flash, which allocates neither pixels nor definitions. */
    for(int i=0;i<255;i++) {
        unsigned color=base_palette->data[i];
        unsigned r=(color&31)+10,g=((color>>5)&31)+3,b=((color>>10)&31)/2;
        flash_palette->data[i]=0x8000u|(r>31?31:r)|((g>31?31:g)<<5)|(b<<10);
    }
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
    return end==0x10000u+MF_SHARED_BYTES+MF_ROXIE_BYTES;
}

const mf_enemy_bank_spec mf_arcade_bank_spec={
    MF_ENEMY_BANK_ARCADE,MF_ROXIE_DEFS,MF_ROXIE_BYTES,install,invalidate,validate
};

_Static_assert(MF_ROXIE_BYTES<=71680u,"Roxie texture budget exceeded");
_Static_assert(MF_SHARED_BYTES+MF_ROXIE_BYTES+71680u+16384u<=458488u,"Arcade reserves exceeded");

static void draw_pose(unsigned frame,int x,int y,int height,int direction,int flash)
{
    if(!resident)return;
    if(x<-96 || x>416)return;
    jo_sprite_set_palette(flash?flash_palette->id:base_palette->id);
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
        draw_pose(frame,e->x/256-camera,e->y/256,height,e->facing,e->flash || e->fire_flash);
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
