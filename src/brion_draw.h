#include "brion.h"
#include "brion_decode.h"
#define BN_CACHE ((unsigned char *)0x0025f800u)
_Static_assert(BN_PACK<=484096 && BN_PIN<=BN_PACK,"rooftop low WRAM");
enum { BN_FIRST=MF_SHARED_DEFS, BN_DYNAMIC=BN_FIRST+23 };
static int bn_front,bn_key,bn_last;
static unsigned char *bn_page;
jo_palette *mf_vic_colors(void);
static void brion_reset(void)
{
    if(bn_page && arcade_hud_map)
        mf_hud_upload((volatile uint16_t *)MF_HUD_PATTERN_BASE,(volatile uint16_t *)JO_VDP2_CRAM);
    bn_page=0;
    bn_key=bn_last=-1;
    bn_front=0;
}
static int brion_install(jo_palette *unused)
{
    (void)unused;
    bn_page=mf_roof_workspace();
    if(arcade_hud_map)mf_hud_brion_ink((volatile uint16_t *)MF_HUD_PATTERN_BASE,(volatile uint16_t *)JO_VDP2_CRAM);
    if(!bn_page)return 0;
    jo_fs_cd("COMBAT");
    int ok=mf_boot_read("BRPIN.BIN",BN_CACHE,BN_BODY+BN_PIN);
    jo_fs_cd(JO_PARENT_DIR);
    if(!ok)return 0;
    jo_palette_to_cram((unsigned short *)BN_CACHE+1,mf_vic_colors()->data,255);
    for(int i=0;i<27;i++){
        unsigned char *f=BN_CACHE+512+i*12;
        jo_img_8bits image={.width=128,.height=160,.data=JO_NULL};
        if(i<23){
            image.width=f[4];image.height=f[5];
            unsigned n=image.width*image.height,off=brion_offset(f);
            if(!n || n>BN_SLOT || off>BN_PIN-n)return 0;
            memcpy(bn_page,BN_CACHE+BN_BODY+off,n);
            image.data=bn_page;
        }
        /* Last descriptor permanently marks the suffix end for retirement. */
        if(i==26){image.width=8;image.height=4;}
        if(jo_sprite_add_8bits_image(&image)!=BN_FIRST+i)return 0;
        slDMAWait();
    }
    jo_fs_cd("COMBAT");
    ok=mf_boot_read("BRION.BIN",BN_CACHE,BN_PACK);
    jo_fs_cd(JO_PARENT_DIR);
    return ok;
}
static int brion_validate(int first)
{
    void *raw=jo_sprite_get_raw_data(BN_DYNAMIC);
    return first==BN_FIRST && (unsigned long)raw
        ==JO_VDP1_VRAM+0x10000u+MF_SHARED_BYTES+BN_PIN;
}
/* Same prefix and palette retirement as Vic. */
static const mf_enemy_bank_spec brion_bank={
    MF_ENEMY_BANK_CASINO,27,BN_PIN+3*BN_SLOT+32,brion_install,brion_reset,brion_validate
};

static int brion_upload(int pose)
{
    if(pose<23)return BN_FIRST+pose;
    if(bn_last!=pose){
        const unsigned char *f=BN_CACHE+512+12*pose;
        int base=f[8];
        unsigned char *key=bn_page+BN_SLOT;
        if(base<23 || base>pose)return -1;
        if(bn_key!=base){
            if(!brion_decode(BN_CACHE,base,key,0))return -1;
            bn_key=base;
        }
        if(base!=pose && !brion_decode(BN_CACHE,pose,bn_page,key))return -1;
        JO_VDP1_PTMR=0;
        if(JO_VDP1_EDSR&2u){
            bn_front=(bn_front+1)%3;
            int id=BN_DYNAMIC+bn_front;
            slDMACopy(base==pose?key:bn_page,jo_sprite_get_raw_data(id),(f[4]*f[5]+31)&~31);
            slDMAWait();
            __jo_sprite_def[id].width=f[4];
            __jo_sprite_def[id].height=f[5];
            __jo_sprite_def[id].size=(f[4]<<5)|f[5];
            bn_last=pose;
        }
        JO_VDP1_PTMR=2;
    }
    return bn_last<0?-1:BN_DYNAMIC+bn_front;
}
static void brion_part(int pose,int x,int y,int z,int facing)
{
    int id=brion_upload(pose);
    if(id<0)return;
    const unsigned char *f=BN_CACHE+512+12*(pose<23?pose:bn_last);
    if(facing<0)jo_sprite_enable_horizontal_flip();
    jo_sprite_draw3D2(id,x-(facing<0?f[4]-f[6]:f[6])-1,y-f[7]-!(f[5]&1),z);
    jo_sprite_disable_horizontal_flip();
}
static void brion_draw(const mf_bruce *b,int x,int y)
{
    if(b->state==BN_BLACK)return;
    int z=depth_key(y,0),pose=brion_pose(b);
    if(b->height<140 && b->state!=BN_ESCAPE)draw_shadow(x,y,b->height);
    jo_sprite_restore_sprite_scale();
    jo_sprite_disable_horizontal_flip();
    jo_sprite_set_palette(mf_vic_colors()->id);
    for(int side=-1;side<=1;side+=2){
        if(pose>=63 && pose<=85)
            brion_part(12+(b->timer/3)%4,x+side*50,y-b->height+(pose>=83?29:-21),z+1,side);
        if(b->state==BN_IMPACT && b->timer<16)
            brion_part(16+b->timer/4,x+side*(32+b->timer*2),y,z-1,side);
    }
    brion_part(pose,x,y-b->height,z,b->facing);
    if(b->state==BN_PASS && bn_last==94){
        /* BV11 pivot (104,72). The far outlet under the wing at
           (64,54) projects above the near exhaust at (82,71). */
        int f=(b->timer/3)%4;
        for(int near=0;near<2;near++){
            int a=(x-160-(near?22:40)*b->facing)*65536;
            int end=a-b->facing*(near?64:52)*65536;
            int mid=(y-b->height-120-(near?1:18))*65536;
            int r=(near?10:7)*65536;
            const jo_pos2D_fixed quad[4]={{a,mid-r},{a,mid+r},{end,mid+r},{end,mid-r}};
            jo_sprite_draw_4p_fixed(BN_FIRST+12+f,quad,(z-1)*65536,true);
        }
    }
}
