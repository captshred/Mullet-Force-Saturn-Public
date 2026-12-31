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
    int ok=mf_boot_read("BRPIN.BIN",BN_CACHE,BN_BODY+BN_PIN+MF_JET_BYTES);
    if(ok)mf_music_jet_install(BN_CACHE+BN_BODY+BN_PIN);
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

static int jet_length(const mf_bruce *b){return 64+6*((b->timer/3)%4);}
static int brion_powered(const mf_bruce *b)
{
    int pose=brion_pose(b);
    if(!((pose>=63 && pose<=94) || pose>=119))return 0;
    const unsigned char *f=BN_CACHE+512+12*pose;
    int x=b->x/256-MF_ROOF_CAMERA-(b->facing<0?f[4]-f[6]:f[6])-1;
    int y=b->y/256-b->height-f[7]-!(f[5]&1);
    /* The escape exhaust is baked into its cropped frame. Keep the
       same note through the launch/escape boundary until its last row. */
    if(!b->health && b->state==BN_ESCAPE)return y+f[5]>0;
    /* On exit the live exhaust can extend past the cropped body. */
    if(b->state==BN_PASS){
        int tail=b->x/256-MF_ROOF_CAMERA-b->facing*(40+jet_length(b));
        return b->facing>0 ? x+f[4]>0 && tail<320 : x<320 && tail>0;
    }
    return x<320 && x+f[4]>0 && y<240 && y+f[5]>0;
}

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
        /* BV11 includes the lower exhaust. Only strip its silhouette
           in the decoded pass page, leaving the smash key and source intact. */
        if(pose==94 && game.brion.state==BN_PASS){
            static const unsigned char edge[]={47,47,47,47,48,48,49,50,51,52,54,55,57,59,61,62,61,59,57,55,53,52,49,44,42,41,40};
            for(unsigned j=0;j<sizeof(edge);j++)memset(bn_page+(35+j)*152,0,edge[j]);
        }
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
    if(b->state==BN_BATTED){
        if(b->facing<0)jo_sprite_enable_horizontal_flip();
        /* Rotate the 72x102 hurt crop about its center. Positive screen
           angles roll clockwise on a rightward home run. */
        static const short sine[]={0,50,98,142,181,213,237,251,256,251,237,213,181,142,98,50,
                                   0,-50,-98,-142,-181,-213,-237,-251,-256,-251,-237,-213,-181,-142,-98,-50};
        int a=(-(b->timer-1)*b->facing)&31;
        int c=sine[(a+8)&31]*256,s=sine[a]*256;
        int cx=(x-160)*65536,cy=(y-170)*65536;
        jo_pos2D_fixed corners[4];
        for(int i=0;i<4;i++){
            int dx=i==1 || i==2?36:-36,dy=i<2?-51:51;
            corners[i]=(jo_pos2D_fixed){cx+c*dx-s*dy,cy+s*dx+c*dy};
        }
        jo_sprite_draw_4p_fixed(BN_FIRST+20,corners,z*65536,true);
        jo_sprite_disable_horizontal_flip();
        return;
    }
    brion_part(pose,x,y-b->height,z,b->facing);
    if(b->state==BN_PASS && bn_last==94){
        /* Upper wing outlet (64,54) relative to the BV11 pivot (104,72). */
        int f=(b->timer/3)%4;
        int a=(x-160-40*b->facing)*65536;
        int end=a-b->facing*jet_length(b)*65536;
        int mid=(y-b->height-138)*65536;
        int r=(10+f)*65536;
        const jo_pos2D_fixed quad[4]={{a,mid-r},{a,mid+r},{end,mid+r},{end,mid-r}};
        jo_sprite_draw_4p_fixed(BN_FIRST+12+f,quad,(z-1)*65536,true);
    }
}
