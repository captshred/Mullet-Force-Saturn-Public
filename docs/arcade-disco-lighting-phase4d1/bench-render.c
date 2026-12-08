/* Host-only CPU comparison. Command sink replaces SGL/VDP1. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <jo/jo.h>
#include "arcade_hybrid.h"

jo_texture_definition __jo_sprite_def[255];
jo_picture_definition __jo_sprite_pic[255];
static unsigned next_id, offset=0x10000;
static unsigned checksum, submissions;

char *jo_fs_read_file_in_dir(const char *name, const char *dir, int *size)
{
    (void)dir;
    *size=!strcmp(name,"ARHYBRID.BIN") ? MF_HYBRID_TEXTURE_BYTES+MF_HYBRID_LIGHT_BYTES : MF_DJ_STAGE_BYTES;
    return calloc(1,(size_t)*size);
}

int jo_sprite_add(const jo_img *image)
{
    unsigned id=next_id++;
    __jo_sprite_def[id].adr=offset/8;
    offset+=(image->width*image->height*2u+31u)&~31u;
    return id;
}

void jo_free(void *ptr) { free(ptr); }
void slDMAWait(void) {}
void slDMACopy(void *a,void *b,unsigned n) { (void)a; (void)b; (void)n; }

bool slSetSprite(SPRITE *c,FIXED depth)
{
    checksum+=c->CTRL+c->GRDA+c->SRCA+(unsigned)depth;
    ++submissions;
    return true;
}

int main(void)
{
    assert(mf_hybrid_load(0));
    const unsigned frames=720000;
    for (int mode=0;mode<2;mode++) {
        submissions=0;
        clock_t start=clock();
        for (unsigned frame=0;frame<frames;frame++)
            mf_hybrid_draw(1122+(int)(frame%719), frame%240);
        double us=(clock()-start)*1000000.0/CLOCKS_PER_SEC/frames;
        printf("%s %.3f us/frame, %u submissions, checksum %u\n",
               mode?"high":"default",us,submissions,checksum);
        mf_hybrid_cycle();
    }
}
