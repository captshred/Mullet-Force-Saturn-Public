#include "build-info.h"
#include "enemy_sprite_bank.h"
#include "stairwell_materials.h"

unsigned short mf_stair_texture[MF_STAIR_MATERIALS];

static void stair_material_invalidate(void)
{
    for(int i=0;i<MF_STAIR_MATERIALS;i++)mf_stair_texture[i]=0;
}

static int stair_material_load(jo_palette *palette)
{
    int size;
    (void)palette;
    char *data=jo_fs_read_file_in_dir("STARMAT.BIN","COMBAT",&size);
    if(!data)return 0;
    int ok=size==MF_STAIR_TEXTURE_BYTES,offset=0;
    for(int i=0;ok && i<MF_STAIR_MATERIALS;i++) {
        int width=mf_stair_texture_size[i][0],height=mf_stair_texture_size[i][1];
        int bytes=width*height*2;
        if(offset+bytes>size){ok=0;break;}
        jo_img image={.width=width,.height=height,.data=(jo_color *)(data+offset)};
        int id=jo_sprite_add(&image);
        slDMAWait();
        ok=id==MF_SHARED_DEFS+i;
        if(ok)mf_stair_texture[i]=__jo_sprite_def[id].adr;
        offset+=bytes;
    }
    jo_free(data);
    return ok && offset==size;
}

static int stair_material_validate(int first)
{
    unsigned offset=(0x10000u+MF_SHARED_BYTES)/8;
    for(int i=0;i<MF_STAIR_MATERIALS;i++){
        int width=mf_stair_texture_size[i][0],height=mf_stair_texture_size[i][1];
        int id=first+i;
        if(mf_stair_texture[i]!=offset || __jo_sprite_pic[id].color_mode!=COL_32K ||
           jo_sprite_get_width(id)!=width || jo_sprite_get_height(id)!=height)return 0;
        offset+=width*height/4;
    }
    return 1;
}

const mf_enemy_bank_spec mf_stair_bank_spec={
    MF_ENEMY_BANK_STAIR,MF_STAIR_MATERIALS,MF_STAIR_TEXTURE_BYTES,
    stair_material_load,stair_material_invalidate,stair_material_validate
};
