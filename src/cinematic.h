/* Indexed 320x240 intermissions. Own the retired level's banks until the
   destination loader drains both frame buffers and installs its own map. */
#include <SEGA_SND.H>
#include "music_data.h"
typedef struct {
    unsigned short ticks, reveal;
    unsigned char count, cue;
    unsigned short cue_tick;
} mf_shot;
typedef struct {
    unsigned char id, palette, x;
    signed char y;
    unsigned short first, end;
} mf_layer;
_Static_assert(MF_CHASE_BYTES<=0xc0000,"cinematic low RAM");
_Static_assert(sizeof(mf_shot)==8 && sizeof(mf_layer)==8,"cinematic directory");

static __attribute__((noinline,optimize("Os"))) void cinematic(const char *file,unsigned bytes)
{
    unsigned char *data=(unsigned char *)0x00240000;
    PCM song={_Mono|_PCM8Bit,0,127,0,0x7800,0,0,0,0};
    jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,-256,-256,-256);
    slScrDisp(NBG0OFF|NBG1OFF|NBG2OFF);
    jo_clear_screen();
    while(!mf_music_section_reset(vblanks,0))slSynch();
    jo_fs_cd("COMBAT");
    int ok=mf_boot_read(file,data,bytes);
    jo_fs_cd(JO_PARENT_DIR);
    if(!ok || data[2]!=0 || data[3]!=2)goto done;
    unsigned scenes=data[0],audio=*(unsigned *)(data+4);
    unsigned char *pixels=data+2048+scenes*512;
    JO_VDP1_PTMR=0;
    unsigned timeout=1000000;
    while(!(JO_VDP1_EDSR&2u)){
        if(!--timeout){JO_VDP1_PTMR=2;goto done;}
    }
    jo_sprite_free_all();
    jo_palette_to_cram((unsigned short *)(data+2048),(unsigned short *)JO_VDP2_CRAM+256,scenes*256);
    for(unsigned i=0;i<scenes+data[1];i++){
        jo_img_8bits img={.width=i<scenes?320:16,.height=i<scenes?240:24,.data=JO_NULL};
        int id=jo_sprite_add_8bits_image(&img);
        unsigned n=img.width*img.height;
        /* CPU longword writes from low WRAM avoid an unsupported DMA source. */
        volatile unsigned *out=jo_sprite_get_raw_data(id);
        for(unsigned j=0;j<n/4;j++)out[j]=((unsigned *)pixels)[j];
        pixels+=n;
    }
    JO_VDP1_PTMR=2;
    jo_sprite_restore_sprite_scale();
    jo_sprite_disable_horizontal_flip();
    jo_disable_all_screen_color_filter();
    if(audio)slPCMOn(&song,(char *)pixels,audio);
    const mf_shot *shot=(const mf_shot *)(data+8);
    for(unsigned i=0;i<scenes;i++){
        const mf_layer *layers=(const mf_layer *)(shot+1);
        unsigned shown=0;
        for(unsigned t=0;t<shot->ticks;t++){
            if(shot->cue && t==shot->cue_tick)
                SND_StartSeq(5,0,shot->cue,MF_SFX_PRIORITY);
            for(unsigned j=0;j<shot->count;j++){
                const mf_layer *l=layers+j;
                int glyph=l->id>=scenes;
                if((t<l->first && !(glyph && shown)) || t>=l->end)continue;
                jo_sprite_set_palette(l->palette);
                jo_sprite_draw3D2(l->id,glyph?2*l->x:(signed char)l->x,
                                  glyph?l->y+120:l->y,glyph?90:110);
            }
            if(i+1==scenes && shot->ticks-t<=16){
                int d=16*(shot->ticks-t)-256;
                jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,d,d,d);
            }
            slSynch();
            unsigned keys=mf_input_read_port(0).pressed|mf_input_read_port(1).pressed;
            if((keys&MF_START) || reset_requested)goto stop;
            if(keys&MF_A){
                if(shown || t>=shot->reveal)break;
                shown=1;
            }
        }
        shot=(const mf_shot *)(layers+shot->count);
    }
stop:
    if(audio)slPCMOff(&song);
done:
    jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,-256,-256,-256);
    slSynch();slSynch();
    slScrDisp(NBG0ON);
}
