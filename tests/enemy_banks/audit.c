#if MF_ARCADE_ENEMY_BANK
#include <string.h>
#include "enemy_bank_config.h"
#define jo_sprite_add audit_default_sprite_add
#endif
#define mf_music_init audit_unused_music_init
#include "../sprite_audit/stubs.c"
#undef mf_music_init
volatile unsigned short bank_mock_ptmr=2,bank_mock_edsr=2;
static void bank_mock_init(void) __attribute__((constructor));
static void bank_mock_init(void){palette=0;}
int mf_music_init(void){return 1;}
void jo_sprite_free_from(int id)
{
    assert(bank_mock_ptmr==0 && (bank_mock_edsr&2));
    assert(id==138 && count>=id);count=id;
}


#if MF_ARCADE_ENEMY_BANK
#undef jo_sprite_add
static const char *area_binary;
volatile unsigned short bank_mock_fbcr;

void mf_bruce_use_palette(jo_palette *palette){(void)palette;}
void mf_bruce_restore_palette(void){} /* Bruce has not been installed at boot. */

char *jo_fs_read_file_in_dir(const char *name,const char *dir,int *length)
{
    char path[128];
    snprintf(path,sizeof(path),"build/cd/%s/%s",dir,name);
    FILE *file=fopen(path,"rb");
    if(!file)return NULL;
    assert(fseek(file,0,SEEK_END)==0);
    *length=(int)ftell(file);
    rewind(file);
    char *data=malloc(*length);
    assert(data && fread(data,1,*length,file)==(size_t)*length);
    fclose(file);
    area_binary=!strcmp(name,"HEAVY.BIN")?"COMBAT/HEAVY.BIN":
                !strcmp(name,"MJUICE.BIN")?"COMBAT/MJUICE.BIN":NULL;
    return data;
}

int jo_sprite_add(const jo_img *image)
{
    return area_binary?add(area_binary,image->width,image->height,2):audit_default_sprite_add(image);
}

void slDMACopy(void *source,void *destination,unsigned size)
{
    (void)source;
    int id=count-1;
    assert(__jo_sprite_pic[id].data==destination);
    assert(__jo_sprite_pic[id].color_mode==MF_RAT_PACKED_MODE);
    unsigned packed=(size+31u)&~31u;
    cursor-=bytes[id]-packed;
    bytes[id]=packed;
    snprintf(names[id],sizeof(names[id]),"COMBAT/RATBIRD.BIN");
}

void slDMAWait(void){}
#endif
