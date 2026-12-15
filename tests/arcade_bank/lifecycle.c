#define _DEFAULT_SOURCE
#include <assert.h>
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "build-info.h"
#include "enemy_sprite_bank.h"
#include "roxie.h"
#if MF_ARCADE_HYBRID
#include "arcade_hybrid.h"
#include "stairwell_materials.h"
#include "corporate_animation.h"
#endif

jo_texture_definition __jo_sprite_def[255];
jo_picture_definition __jo_sprite_pic[255];
volatile unsigned short bank_mock_ptmr,bank_mock_edsr=2,bank_mock_fbcr;
static int last=-1, draws, frees, palette_id, uploads, fail_upload;
#if MF_EUGENE_COMBAT
static struct { int id,x,y,depth; } props[8];
static int prop_count, capture_props;
#endif
static unsigned end=0x10000;
#if MF_ARCADE_HYBRID
static int stair_upload;
#endif
static jo_color colors[3][255];
static jo_palette base={2,colors[0]},flash={3,colors[1]},weapons={4,colors[2]};

static int push(unsigned width,unsigned height,int mode)
{
    int id=++last;
    assert(id<255 && end<=0x7fef8);
    __jo_sprite_def[id]=(jo_texture_definition){width,height,end/8,(width/8<<8)|height};
    __jo_sprite_pic[id]=(jo_picture_definition){(void *)(JO_VDP1_VRAM+end),id,mode};
    end+=(width*height*(mode==COL_256?1:2)+31u)&~31u;
    return id;
}

static void allocate(unsigned defs,unsigned bytes)
{
    assert(defs && bytes>=defs*32 && !(bytes&31));
    for(unsigned i=0;i<defs;i++) {
        unsigned units=(bytes/32)/(defs-i);
        push(32,units,COL_256);
        bytes-=units*32;
    }
    assert(!bytes);
}

void *jo_sprite_get_raw_data(int id){return __jo_sprite_pic[id].data;}
int jo_get_last_sprite_id(void){return last;}
int jo_sprite_get_width(int id){return __jo_sprite_def[id].width;}
int jo_sprite_get_height(int id){return __jo_sprite_def[id].height;}
void jo_sprite_free_from(int id)
{
    assert(!bank_mock_ptmr && id>0 && id<=last);
    end=__jo_sprite_def[id].adr*8;
    last=id-1;
    frees++;
}
char *jo_fs_read_file_in_dir(const char *name,const char *dir,int *size)
{
    char path[80];
    assert(!strcmp(dir,"COMBAT"));
    const char *folder=name[0]=='E'?"eugene":"roxie";
#if MF_ARCADE_HYBRID
    stair_upload=!strcmp(name,"STARMAT.BIN");
    if(stair_upload)folder="stairwell";
    if (!strcmp(name,"ARHYBRID.BIN") || !strcmp(name,"DJSTAGE.BIN") || !strcmp(name,"DJSHINE.BIN") || !strcmp(name,"NEONBALL.BIN") || !strcmp(name,"VPOSE.BIN")) folder="arcade-dance-floor";
#endif
    snprintf(path,sizeof(path),"assets/%s/%s",folder,name);
    FILE *f=fopen(path,"rb");
    assert(f && fseek(f,0,SEEK_END)==0);
    *size=ftell(f);
    rewind(f);
    char *data=malloc(*size);
    assert(data && fread(data,1,*size,f)==(unsigned)*size);
    fclose(f);
    return data;
}
void jo_free(void *data){free(data);}
void slDMAWait(void){}
#if MF_ARCADE_HYBRID
static SPRITE commands[64];
static FIXED depths[64];
static unsigned command_count;
static unsigned char light_tables[MF_HYBRID_LIGHT_BYTES];

void slDMACopy(void *source,void *destination,unsigned bytes)
{
    assert((unsigned long)destination==JO_VDP1_VRAM+MF_HYBRID_LIGHT_VRAM);
    assert(bytes==sizeof(light_tables) && !bank_mock_ptmr);
    memcpy(light_tables,source,bytes);
}

static void check_victory_lease(void)
{
    const size_t count=MF_VICTORY_BYTES;
    unsigned char *arena=mmap((void *)JO_VDP1_VRAM,0x80000,PROT_READ|PROT_WRITE,
                              MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(arena==(void *)JO_VDP1_VRAM);
    unsigned char *lease=arena+0x10000+MF_SHARED_BYTES;
    for(size_t i=0;i<count+2;i++)(lease-1)[i]=(unsigned char)(i*19);
    unsigned char original[MF_VICTORY_BYTES];
    memcpy(original,lease,count);
    int size=0;
    char *poses=jo_fs_read_file_in_dir("VPOSE.BIN","COMBAT",&size);
    assert(size==(int)count);
    mf_game game={.in_arcade=1,.stage=MF_STAGE_LEVEL1,.beach.results=1};
    game.roxie_gum[0].life=1;
    assert(!mf_roxie_victory_begin(&game) && !memcmp(lease,original,count));
    game.roxie_gum[0].life=0;
    bank_mock_edsr=0;
    assert(!mf_roxie_victory_begin(&game) && !memcmp(lease,original,count));
    bank_mock_edsr=2;
    assert(mf_roxie_victory_begin(&game) && mf_roxie_victory_begin(&game));
    assert(!memcmp(lease,poses,count) && lease[-1]==0 && lease[count]==(unsigned char)((count+1)*19));
    command_count=0;
    mf_beach_victory_draw(0,80,200,1,400,5);
    mf_beach_victory_draw(1,160,210,-1,390,5);
    assert(command_count==2 && last+1==226);
    for(unsigned actor=0;actor<2;actor++) {
        assert(commands[actor].SRCA==(0x10000+MF_SHARED_BYTES+actor*MF_BUCK_VICTORY_BYTES)/8);
        assert(commands[actor].COLR==5*256 && commands[actor].SIZE==(actor ? 0x964 : 0x962));
        assert(commands[actor].CTRL==(FUNC_Texture | actor*16));
        assert(commands[actor].YC==(actor ? 90 : 80));
        assert(commands[actor].YC-commands[actor].YA==(actor ? 99 : 97));
        assert(commands[actor].XC-commands[actor].XA==71);
    }
    bank_mock_edsr=0;
    assert(!mf_roxie_victory_end() && !memcmp(lease,poses,count));
    bank_mock_edsr=2;
    assert(mf_roxie_victory_end() && mf_roxie_victory_end());
    assert(!memcmp(lease,original,count) && last+1==226);
    assert(munmap(arena,0x80000)==0);
    jo_free(poses);
    puts("PASS fenced Roxie texture lease, simultaneous poses, failure retry and exact restoration");
}

static unsigned table_color(unsigned table,unsigned corner)
{
    unsigned index=(table-MF_HYBRID_LIGHT_VRAM/8)*8+corner*2;
    assert(index<sizeof(light_tables));
    return (unsigned)light_tables[index]<<8|light_tables[index+1];
}

int jo_sprite_add(const jo_img *im)
{
    if (fail_upload && ++uploads==fail_upload) return -1;
    int id=last+1;
    if(stair_upload) {
        unsigned material=id-MF_ENEMY_PREFIX_DEFS-MF_RICKY_RESIDENT_DEFS;
        assert(material<MF_STAIR_MATERIALS);
        assert(im->width==mf_stair_texture_size[material][0] &&
               im->height==mf_stair_texture_size[material][1]);
        const unsigned char *data=(const unsigned char *)im->data;
        for(unsigned i=0;i<im->width*im->height*2u;i+=2)
            assert((data[i]&0x80) || (material==MF_STAIR_POST && !data[i] && !data[i+1]));
        return push(im->width,im->height,COL_32K);
    }
    static const int dimensions[4][2]={{88,5},{88,8},{72,8},{24,27}};
    if (id<220) {
        assert(im->width==MF_HYBRID_TEXTURE_WIDTH && im->height==MF_HYBRID_TEXTURE_HEIGHT);
    } else if (id<224) {
        assert(im->width==dimensions[id-220][0] && im->height==dimensions[id-220][1]);
    } else if(id==224) {
        assert(im->width==8 && im->height==8);
    } else {
        assert(id==225 && im->width==8 && im->height==MF_BALL_BYTES/16);
        return push(im->width,im->height,COL_32K);
    }
    const unsigned char *pixels=(const unsigned char *)im->data;
    for (unsigned i=0;i<im->width*im->height*2u;i+=2) assert((pixels[i]&0x80) || (id>=223 && !pixels[i] && !pixels[i+1]));
    if (id<220) assert(pixels[0]!=pixels[2*im->width+2] || pixels[1]!=pixels[2*im->width+3]);
    return push(im->width,im->height,COL_32K);
}
bool slSetSprite(SPRITE *command,FIXED depth)
{
    assert(command_count<sizeof(commands)/sizeof(commands[0]));
    commands[command_count]=*command;
    depths[command_count++]=depth;
    return true;
}

static unsigned peak_commands[2], peak_stage;
static unsigned peak_effects[3], peak_abc[2][3], peak_booth[2];

static unsigned trim_disco_commands(int camera)
{
    unsigned count[4]={0,0,0,0};
    unsigned first=command_count;
    for (unsigned i=0;i<command_count;i++) {
        if (depths[i]==708*65536) {
            assert(commands[i].GRDA>=MF_HYBRID_LIGHT_VRAM/8);
            assert(commands[i].GRDA<MF_HYBRID_LIGHT_VRAM/8+MF_HYBRID_LIGHT_PHASES);
            assert(commands[i].SRCA==__jo_sprite_def[221].adr);
            commands[i].GRDA=0;
            commands[i].PMOD&=~CL_Gouraud;
        }
    }
    while (first && depths[first-1]<=705*65536) --first;
    for (unsigned i=first;i<command_count;i++) {
        const SPRITE *c=&commands[i];
        int depth=depths[i]/65536;
        assert(depth>=702 && depth<=705 && camera>=1122);
        if (i) assert(depths[i]<=depths[i-1]);
        assert(!c->GRDA);
        if (depth==703) {
            assert(c->CTRL==FUNC_Texture && c->PMOD==(ECdis | (5 << 3)));
            assert(c->SRCA==__jo_sprite_def[224].adr && c->SIZE==0x108);
        } else {
            assert(c->CTRL==FUNC_Polygon && c->PMOD==(ECdis | SPdis) && (c->COLR&0x8000));
        }
        if (depth==702) {
            assert(camera>=1530 && c->YA>=25 && c->YC<=37);
            ++count[3];
        } else ++count[depth-703];
    }
    assert(count[0]<=3 && count[1]<=4 && count[2]<=3 && count[3]<=3);
    for (unsigned i=0;i<3;i++) if (peak_effects[i]<count[i]) peak_effects[i]=count[i];
    command_count=first;
    return count[0]+count[1]+count[2]+count[3];
}
static unsigned check_stage_commands(int camera)
{
    unsigned stage_count=0;
    for (unsigned i=0;i<command_count;i++) {
        const SPRITE *c=&commands[i];
        if (c->CTRL!=FUNC_Texture || c->PMOD!=(ECdis | (5 << 3))) {
            assert(!stage_count);
            continue;
        }
        assert(camera>=1422 && c->YA>=48-120 && c->YC<172-120 && c->YA<=c->YC);
        assert(c->GRDA==0 && depths[i]<710*65536 && depths[i]>400*65536);
        if (i) assert(depths[i]<depths[i-1]);
        int id=220;
        while (id<224 && c->SRCA!=__jo_sprite_def[id].adr) ++id;
        assert(id<224 && c->SIZE==__jo_sprite_def[id].size);
        ++stage_count;
    }
    assert(stage_count<=MF_DJ_STAGE_DEFS);
    if (stage_count>peak_stage) peak_stage=stage_count;
    return stage_count;
}

static void check_hybrid(unsigned quads,int camera)
{
    command_count=0;
    mf_hybrid_draw(camera,0);
    trim_disco_commands(camera);
    command_count-=check_stage_commands(camera);
    if (!quads) {
        assert(!command_count);
        return;
    }
    assert(command_count>=3);
    unsigned mode=quads==16;
    if(command_count>peak_commands[mode]) peak_commands[mode]=command_count;
    unsigned rows=MF_HYBRID_TEXTURE_HEIGHT/(quads/2);
    int left=-1, last_y=-121, previous_end=-1;
    int portal=MF_HYBRID_START-camera+1;
    for (unsigned i=0;i<command_count-1;i++) {
        const SPRITE *cmd=&commands[i];
        if(i) assert(depths[i]<=depths[i-1]);
        if (cmd->CTRL==FUNC_UserClip) {
            left=cmd->XA;
            last_y=-121;
            assert(left==(portal<0?0:portal) && cmd->XC==319);
            continue;
        }
        assert(left>=0 && cmd->CTRL==FUNC_Texture);
        assert(cmd->PMOD==(Window_In|ECdis|SPdis|40|CL_Gouraud));
        assert(cmd->SIZE==((MF_HYBRID_TEXTURE_WIDTH/8)<<8|rows));
        unsigned surface=cmd->YA>=0?0:1;
        unsigned table=cmd->GRDA-MF_HYBRID_LIGHT_VRAM/8;
        assert(table/MF_HYBRID_LIGHT_PHASES==surface);
        assert(table_color(cmd->GRDA,0)==table_color(cmd->GRDA,3));
        assert(table_color(cmd->GRDA,1)==table_color(cmd->GRDA,2));
        unsigned base=__jo_sprite_def[218+surface].adr;
        assert(cmd->SRCA>=base && (cmd->SRCA-base)%(rows*MF_HYBRID_TEXTURE_WIDTH/4)==0);
        assert(cmd->SRCA-base<MF_HYBRID_TEXTURE_WIDTH*MF_HYBRID_TEXTURE_HEIGHT/4);
        assert(cmd->YA<=cmd->YC && cmd->YA==cmd->YB && cmd->YC==cmd->YD);
        assert(cmd->XA>=-1024 && cmd->XB<=1023 && cmd->XD>=-1024 && cmd->XC<=1023);
        if (last_y==cmd->YA) {
            assert(previous_end+1==cmd->XA);
            assert(commands[i-1].XC+1==cmd->XD && commands[i-1].SRCA==cmd->SRCA);
            assert(table_color(commands[i-1].GRDA,1)==table_color(cmd->GRDA,0));
        }
        last_y=cmd->YA;
        previous_end=cmd->XB;
    }
    /* Scan each projected row with the same endpoint convention used by
       the software preview. Every portal pixel must be covered exactly once. */
    for(int y=0;y<240;y++) {
        if(y>=79 && y<164) continue;
        int next=left;
        for(unsigned i=1;i<command_count-1;i++) {
            const SPRITE *c=&commands[i];
            int top=c->YA+120,bottom=c->YC+120;
            if(y<top || y>bottom) continue;
            int span=bottom-top, offset=y-top;
            int start=160+c->XA+(span?(c->XD-c->XA)*offset/span:0);
            int end=160+c->XB+(span?(c->XC-c->XB)*offset/span:0);
            if(end<left || start>319) continue;
            if(start<left) start=left;
            if(end>319) end=319;
            assert(start==next && end>=start);
            next=end+1;
        }
        assert(next==320);
    }
    assert(commands[command_count-1].CTRL==FUNC_UserClip && commands[command_count-1].XA==0);
    assert(depths[command_count-1]>400*65536);
}
static void check_hybrid_reversal(int camera)
{
    SPRITE reference[64];
    check_hybrid(8,camera);
    unsigned count=command_count;
    memcpy(reference,commands,count*sizeof(reference[0]));
    check_hybrid(8,camera+1);
    assert(command_count!=count || memcmp(reference,commands,count*sizeof(reference[0])));
    check_hybrid(8,camera);
    assert(command_count==count && !memcmp(reference,commands,count*sizeof(reference[0])));
}
static void check_lighting(unsigned strips)
{
    const int stops[]={1122,1296,1512,1680,1840};
    unsigned changing[2]={0,0};
    unsigned registered[2][MF_HYBRID_LIGHT_PERIOD][4]={0};
    for (unsigned k=0;k<sizeof(stops)/sizeof(stops[0]);k++) {
        int camera=stops[k];
        check_hybrid(strips,camera);
        SPRITE reference[64];
        unsigned prior[64]={0};
        unsigned count=command_count;
        memcpy(reference,commands,count*sizeof(reference[0]));
        for (unsigned tick=0;tick<MF_HYBRID_LIGHT_PERIOD;tick++) {
            command_count=0;
            mf_hybrid_draw(camera,tick);
            trim_disco_commands(camera);
            command_count-=check_stage_commands(camera);
            assert(command_count==count);
            for (unsigned i=1;i+1<count;i++) {
                SPRITE *c=&commands[i];
                unsigned table=c->GRDA-MF_HYBRID_LIGHT_VRAM/8;
                unsigned surface=c->YA>=0?0:1;
                unsigned index=table%MF_HYBRID_LIGHT_PHASES;
                unsigned phrase=tick/60;
                assert(table/MF_HYBRID_LIGHT_PHASES==surface);
                assert(phrase==3?index>=48:index/16==phrase);
                assert(table_color(c->GRDA,0)==table_color(c->GRDA,3));
                assert(table_color(c->GRDA,1)==table_color(c->GRDA,2));
                if ((!surface && c->YA==44) || (surface && c->YC==-42)) {
                    /* At the rear edge the renderer uses its 5/8 scale.
                       Re-identify the same world repeat at each camera stop. */
                    int x=surface?c->XD:c->XA;
                    int page=-1;
                    for (;page<=3;page++)
                        if ((1440+page*304-camera-159)*5/8==x) break;
                    assert(page<=3);
                    unsigned *slot=&registered[surface][tick][(unsigned)page&3u];
                    if (*slot) assert(*slot==c->GRDA);
                    *slot=c->GRDA;
                }
                if (tick) {
                    for (unsigned corner=0;corner<2;corner++) {
                        unsigned a=table_color(prior[i],corner),b=table_color(c->GRDA,corner);
                        for (unsigned shift=0;shift<15;shift+=5)
                            assert(abs((int)((a>>shift)&31)-(int)((b>>shift)&31))<=6);
                    }
                }
                prior[i]=c->GRDA;
                changing[surface]+=table_color(c->GRDA,0)!=table_color(reference[i].GRDA,0);
                if (tick%60==0) {
                    assert(table_color(c->GRDA,0)==table_color(reference[i].GRDA,0));
                    assert(table_color(c->GRDA,1)==table_color(reference[i].GRDA,1));
                }
                if (i+2<count && c->YA==commands[i+1].YA)
                    assert(table_color(c->GRDA,1)==table_color(commands[i+1].GRDA,0));
                c->GRDA=reference[i].GRDA;
            }
            assert(!memcmp(reference,commands,count*sizeof(reference[0])));
        }
    }
    assert(changing[0] && changing[1]);
}
static void check_disco_motion(unsigned strips)
{
    SPRITE reference[64];
    command_count=0;
    mf_hybrid_draw(1690,11);
    unsigned effect_count=trim_disco_commands(1690);
    assert(effect_count>4);
    memcpy(reference,commands+command_count,effect_count*sizeof(reference[0]));
    command_count=0;
    mf_hybrid_draw(1689,11);
    assert(trim_disco_commands(1689)==effect_count);
    for (unsigned i=0;i<effect_count;i++) {
        SPRITE command=commands[command_count+i];
        --command.XA; --command.XB; --command.XC; --command.XD;
        assert(!memcmp(&command,reference+i,sizeof(command)));
    }
    command_count=0;
    mf_hybrid_draw(1690,MF_HYBRID_LIGHT_PERIOD);
    unsigned zero_count=command_count;
    memcpy(reference,commands,zero_count*sizeof(reference[0]));
    command_count=0;
    mf_hybrid_draw(1690,0);
    assert(command_count==zero_count && !memcmp(reference,commands,zero_count*sizeof(reference[0])));

    /* Count actual command peaks across every camera/tick combination. */
    unsigned *max=peak_abc[strips==16];
    for (int camera=1122;camera<=1840;camera++) {
        for (unsigned tick=0;tick<MF_HYBRID_LIGHT_PERIOD;tick++) {
            command_count=0;
            mf_hybrid_draw(camera,tick);
            if (command_count>peak_booth[strips==16]) peak_booth[strips==16]=command_count;
            unsigned facets=0, stars=0, spots=0, room=command_count;
            while (room && depths[room-1]<=705*65536) {
                int depth=depths[--room]/65536;
                facets+=depth==704;
                stars+=depth==703;
                spots+=depth==705;
            }
            unsigned a=room+facets, b=a+stars, c=b+spots;
            if (a>max[0]) max[0]=a;
            if (b>max[1]) max[1]=b;
            if (c>max[2]) max[2]=c;
        }
    }
}

static void preview_frame(FILE *file,FILE *effects,int camera,unsigned tick)
{
    command_count=0;
    mf_hybrid_draw(camera,tick);
    if (effects) {
        for (unsigned i=0;i<command_count;i++) {
            const SPRITE *c=&commands[i];
            if (depths[i]>705*65536 && depths[i]!=708*65536) continue;
            fprintf(effects,"%d,%u,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d\n",camera,tick,
                    depths[i]/65536,c->CTRL,depths[i]==708*65536?c->GRDA:c->COLR,c->XA,c->YA,c->XB,c->YB,c->XC,c->YC,c->XD,c->YD);
        }
    }
    trim_disco_commands(camera);
    if (!getenv("MF_DJ_STAGE_PREVIEW")) command_count-=check_stage_commands(camera);
    for (unsigned i=0;i<command_count;i++) {
        const SPRITE *c=&commands[i];
        int source=c->SRCA-__jo_sprite_def[218].adr;
        int table=c->CTRL==FUNC_Texture && c->GRDA ? c->GRDA-MF_HYBRID_LIGHT_VRAM/8 : -1;
        fprintf(file,"%d,%u,%u,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                camera,tick,c->CTRL,source,c->SIZE,c->XA,c->YA,c->XB,c->YB,c->XC,c->YC,c->XD,c->YD,table);
    }
}
static void write_hybrid_preview(void)
{
    const char *path=getenv("MF_HYBRID_PREVIEW_CSV");
    if (!path) return;
    FILE *file=fopen(path,"w");
    assert(file);
    const char *fx_path=getenv("MF_DISCO_BALL_PREVIEW_CSV");
    FILE *effects=fx_path?fopen(fx_path,"w"):NULL;
    assert(!fx_path || effects);
    for (int camera=1088;camera<=1840;camera+=8)
        preview_frame(file,effects,camera,(camera-1088)/2%MF_HYBRID_LIGHT_PERIOD);
    for (unsigned tick=0;tick<MF_HYBRID_LIGHT_PERIOD;tick+=MF_HYBRID_LIGHT_TICK_DIVISOR*2)
        if(tick!=(1512-1088)/2) preview_frame(file,effects,1512,tick);
    if (getenv("MF_DISCO_PREVIEW")) {
        for (int camera=1512;camera<=1840;camera+=328)
            for (unsigned tick=0;tick<MF_HYBRID_LIGHT_PERIOD;tick+=2)
                if (tick!=(unsigned)(camera-1088)/2%MF_HYBRID_LIGHT_PERIOD &&
                    (camera!=1512 || tick%(MF_HYBRID_LIGHT_TICK_DIVISOR*2)))
                    preview_frame(file,effects,camera,tick);
    }
    assert(!fclose(file));
    if (effects) assert(!fclose(effects));
}

#endif
int jo_sprite_add_8bits_image(const jo_img_8bits *im)
{
    if(fail_upload && ++uploads==fail_upload)return -1;
    return push(im->width,im->height,COL_256);
}
void jo_sprite_set_palette(int id){palette_id=id;}
void jo_sprite_restore_sprite_scale(void){}
void jo_sprite_disable_horizontal_flip(void){}
void jo_sprite_enable_horizontal_flip(void){}
void jo_sprite_draw3D2(int id,int x,int y,int z)
{
#if MF_EUGENE_COMBAT
    if(capture_props) {
        assert(id>=0 && id<=last && prop_count<8);
        props[prop_count].id=id;props[prop_count].x=x;
        props[prop_count].y=y;props[prop_count++].depth=z;
        return;
    }
#endif
    (void)x;(void)y;(void)z;
    assert(palette_id==2 || palette_id==3 || palette_id==4);
    assert(id>=MF_SHARED_DEFS && id<=last);
    draws++;
}
void mf_bruce_restore_palette(void){colors[0][0]=0x1111;}
void mf_ricky_restore_palette(void){colors[0][0]=0x1111;colors[1][0]=0x2222;}
int mf_area_exterior_load(void)
{
    assert(last==MF_SHARED_DEFS-1 && !bank_mock_ptmr);
    allocate(MF_ENEMY_PREFIX_DEFS-MF_SHARED_DEFS,MF_ENEMY_PREFIX_BYTES-MF_SHARED_BYTES);
    return 1;
}

#if MF_EUGENE_COMBAT
int mf_load_area_juice(int expected)
{
    return push(24,32,COL_32K)==expected;
}
int mf_load_casino_can(int first){return push(32,48,COL_32K)==first;}
int mf_load_arcade_cans(int first)
{
    assert(last+1==first);
    for(int i=0;i<3;i++)push(32,48,COL_32K);
    return 1;
}
#endif

#if MF_EUGENE_COMBAT
#include "arcade_fx.h"
static int depth_key(int y,int offset){return 650-2*y+offset;}
#include "mullet_juice_draw.h"
static void prop_shadow(int x,int y,int height){(void)x;(void)y;(void)height;}

static void check_arcade_props(int ready)
{
    mf_game game={.in_arcade=1,.stage=MF_STAGE_LEVEL1,.ticks=10};
    const int camera=1120, cans[]={214,215,216}, juice=217;
    const int impact=10, explosion=11;
    for(int i=0;i<MF_DRUMS;i++)game.drums[i].respawn=20;
    game.drums[1]=(mf_drum){.x=1303*256,.y=175*256,.hp=3};
    game.drums[2]=(mf_drum){.x=1337*256,.y=175*256,.hp=3};
    for(int i=0;i<MF_JUICE_CANS;i++)game.juice_cans[i].state=MF_JUICE_COLLECTED;
    capture_props=1;prop_count=0;
    draw_arcade_props(&game,camera,cans,juice,impact,explosion,prop_shadow);
    assert(prop_count==(ready?2:0));
    if(ready) {
        for(int i=0;i<3;i++) {
            assert(__jo_sprite_pic[cans[i]].color_mode==COL_32K);
            assert(jo_sprite_get_width(cans[i])==32 && jo_sprite_get_height(cans[i])==48);
        }
        assert(__jo_sprite_pic[juice].color_mode==COL_32K);
        assert(jo_sprite_get_width(juice)==24 && jo_sprite_get_height(juice)==32);
        assert(props[0].id==214 && props[0].x==167 && props[0].y==129 && props[0].depth==300);
        assert(props[1].id==214 && props[1].x==201 && props[1].y==129 && props[1].depth==300);
        game.drums[1].hp=2;game.drums[2].hp=1;prop_count=0;
        draw_arcade_props(&game,camera,cans,juice,impact,explosion,prop_shadow);
        assert(prop_count==2 && props[0].id==215 && props[1].id==216);
        game.drums[1].hp=0;game.juice_cans[0].state=MF_JUICE_REVEALED;prop_count=0;
        draw_arcade_props(&game,camera,cans,juice,impact,explosion,prop_shadow);
        assert(prop_count==3 && props[0].id==juice && props[0].x==171 &&
               props[0].y==141 && props[0].depth==300);
        assert(props[1].id==explosion && props[1].x==167 && props[1].depth==299);
        game.drums[1].respawn=20;game.juice_cans[0].state=MF_JUICE_COLLECTED;prop_count=0;
        draw_arcade_props(&game,camera,cans,juice,impact,explosion,prop_shadow);
        assert(prop_count==1 && props[0].id==216);
    }
    capture_props=0;
}
#endif

static int street_load(jo_palette *shared)
{
    assert(!shared || shared==&weapons);
    assert(colors[0][0]==0x1111 && colors[1][0]==0x2222);
    allocate(37,139136);
    return 1;
}
static int boss_load(jo_palette *shared)
{
    assert(!shared && colors[0][0]==0x1111);
    colors[0][0]=0x3333;
    allocate(20,162240);
    return 1;
}
static void invalidate(void){}
static int validate(int id){return id==MF_ENEMY_PREFIX_DEFS;}
#if MF_ARCADE_HYBRID
static unsigned short vic_data[256];
static jo_palette vic_palette={5,vic_data};
jo_palette *mf_vic_colors(void){return &vic_palette;}
void mf_restore_burn_colors(void){vic_data[0]=0;}
void jo_set_tga_default_palette(jo_palette *p){
    assert(!p || p==&flash || p==&vic_palette);
    if(p==&vic_palette)vic_data[0]=1;
}
int jo_sprite_add_tga(void *root,const char *name,int transparent)
{
    unsigned char hdr[18];
    char path[100];
    assert(transparent==1 && !bank_mock_ptmr);
    if(root){
        assert(!strcmp(root,"COMBAT"));
        snprintf(path,sizeof(path),"build/cd/COMBAT/%s",name);
    }else
    snprintf(path,sizeof(path),"assets/corporate-punk-%s/%s",name[1]=='P'?"lighting":"hq-combat",name);
    FILE *f=fopen(path,"rb");
    assert(f && fread(hdr,1,sizeof(hdr),f)==sizeof(hdr) && hdr[16]==8);
    fclose(f);
    return push(hdr[12]+256*hdr[13],hdr[14]+256*hdr[15],COL_256);
}
void mf_ricky_invalidate_poses(void){}
int mf_ricky_load_poses(int first)
{
    assert(first==last+1);
    allocate(MF_RICKY_RESIDENT_DEFS,MF_RICKY_RESIDENT_BYTES);
    return 1;
}
int mf_ricky_validate_poses(int first,unsigned base)
{
    return first==MF_ENEMY_PREFIX_DEFS && base==0x10000+MF_ENEMY_PREFIX_BYTES;
}
#endif
static const mf_enemy_bank_spec street={2,37,139136,street_load,invalidate,validate};
static const mf_enemy_bank_spec boss={3,20,162240,boss_load,invalidate,validate};

#if MF_EUGENE_COMBAT
static void draw_mixed(int stress)
{
    mf_game game={0};
    for(int i=0;i<3;i++) {
        game.enemies[i]=(mf_enemy){.x=(100+i*40)*256,.y=215*256,.state=MF_ENEMY_IDLE,.facing=1};
        game.enemy_class[i]=i==1?MF_ENEMY_ROXIE:MF_ENEMY_EUGENE;
    }
    if(stress) {
        for(int i=0;i<3;i++) {
            game.enemies[i].state=MF_ENEMY_ACTIVE;
            game.enemies[i].timer=10;
            game.eugene[i].move=MF_EUGENE_FLING;
        }
        game.roxie[1].move=MF_ROXIE_ROLL;
        for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++)
            game.roxie_gum[i]=(mf_roxie_gum){160*256,215*256,1,1,0,1};
        for(int i=0;i<MF_EUGENE_SHOTS;i++)
            game.eugene_shots[i]=(mf_eugene_shot){180*256,215*256,1,1,0,i};
    }
    mf_roxie_draw_combat(&game,0);
    mf_eugene_draw_combat(&game,0);
}
static void draw_fixture(void){draw_mixed(0);}
#else
static void draw_fixture(void){mf_roxie_draw(0,0,0);}
#endif
static unsigned tick;
static void swap(const mf_enemy_bank_spec *target)
{
    int previous=frees,submitted=draws;
    assert(mf_enemy_bank_checkpoint(target,tick));
    assert(mf_enemy_bank_service(tick)==MF_BANK_DRAIN);
    assert(mf_enemy_bank_service(++tick)==MF_BANK_DRAIN);
    assert(mf_enemy_bank_service(tick)==MF_BANK_DRAIN);
    assert(mf_enemy_bank_service(++tick)==MF_BANK_DRAIN && frees==previous);
    draw_fixture();
    assert(draws==submitted);
#if MF_EUGENE_COMBAT
    check_arcade_props(0);
#endif
    assert(mf_enemy_bank_service(++tick)==MF_BANK_READY);
    assert(mf_enemy_bank_current()==target && frees==previous+1);
}

int main(void)
{
    jo_texture_definition preserved[MF_SHARED_DEFS];
    colors[2][0]=0x4444;
    mf_ricky_restore_palette();
    mf_roxie_palette(&base,&flash);
    allocate(MF_SHARED_DEFS,MF_SHARED_BYTES);
    memcpy(preserved,__jo_sprite_def,sizeof(preserved));
    assert(mf_area_exterior_load());
    assert(mf_enemy_bank_boot(&street,&weapons));
    assert(last+1==189 && end-0x10000==433536);
    for(int i=0;i<16;i++) {
        swap(&boss);
        assert(last+1==172 && end-0x10000==456640);
        swap(&mf_arcade_bank_spec);
#if MF_EUGENE_COMBAT
#if MF_ARCADE_HYBRID
        assert(last+1==226 && end-0x10000==450464);
        assert(MF_SHARED_BYTES+mf_enemy_bank_bytes()==450464);
        if(!i)check_victory_lease();
        check_hybrid(0,1121);
        mf_beach_round beach={.balls={
            {.x=1800*16,.y=141*16,.live=1},
            {.x=1816*16,.y=161*16,.live=1,.age=4},
            {.x=1832*16,.y=181*16,.live=1,.age=12}
        }};
        command_count=0;
        mf_beach_draw(1720,&beach);
        assert(command_count==3 && last+1==226);
        for(unsigned b=0;b<3;b++) {
            unsigned pose=b==2?3:b;
            assert(commands[b].COLR==__jo_sprite_def[225].adr);
            assert(commands[b].SRCA==commands[b].COLR+(32+288*pose)/8);
            assert(commands[b].SIZE==0x318 && commands[b].PMOD==(ECdis | (1<<3)));
        }
        beach.balls[0].x=(1720-17)*16;
        beach.balls[1].x=(1720+320+17)*16;
        beach.balls[2].y=257*16;
        command_count=0;
        mf_beach_draw(1720,&beach);
        assert(command_count==0);

        if (!i) {
            for (int camera=1122;camera<=1840;camera++) check_hybrid(8,camera);
            check_lighting(8);
            check_disco_motion(8);
            write_hybrid_preview();
        }
        check_hybrid_reversal(1122); /* X1440 is entering the viewport. */
        check_hybrid_reversal(1440); /* Camera itself crosses X1440. */
        command_count=0;
        mf_hybrid_draw(1690,0);
        trim_disco_commands(1690);
        assert(check_stage_commands(1690)==4);
        SPRITE reference_stage[4];
        memcpy(reference_stage,commands+command_count-4,sizeof(reference_stage));
        command_count=0;
        mf_hybrid_draw(1689,87);
        trim_disco_commands(1689);
        assert(check_stage_commands(1689)==4);
        assert(memcmp(reference_stage,commands+command_count-4,sizeof(reference_stage)));
        assert(mf_hybrid_cycle()==16);
        if (!i) {
            for (int camera=1122;camera<=1840;camera++) check_hybrid(16,camera);
            check_lighting(16);
            check_disco_motion(16);
        }
        check_hybrid(16,1296);
        command_count=0;
        mf_hybrid_draw(1690,87);
        trim_disco_commands(1690);
        assert(check_stage_commands(1690)==4);
        assert(!memcmp(reference_stage,commands+command_count-4,sizeof(reference_stage)));
        assert(mf_hybrid_cycle()==0);
        command_count=0;
        mf_hybrid_draw(1690,21);
        trim_disco_commands(1690);
        assert(command_count==4 && !memcmp(reference_stage,commands,sizeof(reference_stage)));
        check_hybrid(0,1296);
        assert(mf_hybrid_cycle()==8);
#else
        assert(last+1==218 && end-0x10000==419808);
        assert(MF_SHARED_BYTES+mf_enemy_bank_bytes()==419808);
#endif
        check_arcade_props(1);
        int previous_draws=draws;
        draw_fixture();
        assert(draws-previous_draws==3 && palette_id==3);
        previous_draws=draws;
        draw_mixed(1);
        assert(draws-previous_draws==13);
        assert(colors[0][0]!=0x1111 && colors[1][0]!=0x2222);
#else
        assert(last+1==182 && end-0x10000==337600);
        assert(MF_SHARED_BYTES+mf_enemy_bank_bytes()==337600);
        for(unsigned t=0;t<480;t++)mf_roxie_draw(t,0,t==0);
        assert(draws>0 && colors[1][1]!=colors[0][1]);
#endif
        swap(&street);
#if MF_ARCADE_HYBRID
        check_hybrid(0,1296);
#endif
        assert(last+1==189 && end-0x10000==433536);
    }
#if MF_ARCADE_HYBRID
    swap(&mf_stair_bank_spec); /* exterior -> direct checkpoint */
    assert(last+1==MF_ENEMY_PREFIX_DEFS+MF_RICKY_RESIDENT_DEFS+MF_STAIR_MATERIALS);
    assert(end-0x10000==MF_ENEMY_PREFIX_BYTES+MF_RICKY_RESIDENT_BYTES+MF_STAIR_TEXTURE_BYTES);
    swap(&mf_arcade_bank_spec);
    assert(!mf_stair_texture[MF_STAIR_TREAD_MAT] && last+1==226);
    swap(&mf_stair_bank_spec); /* live room entry retires the arcade suffix */
    assert(last+1==MF_ENEMY_PREFIX_DEFS+MF_RICKY_RESIDENT_DEFS+MF_STAIR_MATERIALS && mf_stair_texture[MF_STAIR_DOOR]);
    swap(&street);
    assert(!mf_stair_texture[MF_STAIR_DOOR] && last+1==189);
    for(int n=0;n<8;n++){
        swap(&mf_stair_bank_spec);
        if(!n)printf("Stair %u B %d defs. Shared %u B %d defs.\n",end-65536,last+1,MF_SHARED_BYTES,MF_SHARED_DEFS);
        swap(&mf_casino_bank_spec);
        assert(!mf_stair_texture[MF_STAIR_DOOR] && mf_enemy_bank_bytes()==4608+77920+88032);
        assert(last+1==MF_SHARED_DEFS+2+19+20 && end==65536+MF_SHARED_BYTES+4608+77920+88032);
        assert(vic_data[0] && last+1==182 && end-65536==436480);
        assert(MF_CASINO_HANK_FIRST==MF_SHARED_DEFS+2);
        mf_game room={0};
        room.enemies[0].state=MF_ENEMY_IDLE;
        jo_sprite_set_palette(4);
        int start=draws;
        assert(mf_corporate_draw(&room,0,52,204,300) && draws==start);
        swap(&mf_arcade_bank_spec);
        assert(last+1==226);
        swap(&mf_casino_bank_spec);
        assert(vic_data[0] && last+1==182 && end-65536==436480);
        swap(&mf_corporate_bank_spec);
        assert(!vic_data[0]);
        start=draws;
        jo_sprite_set_palette(4);
        assert(mf_corporate_draw(&room,0,52,204,300) && draws==start+4);
        swap(&street);
        assert(last+1==189);
    }
    puts("PASS 48 casino cycle swaps, 436480 bytes / 182 definitions, Trevor restored outside casino");
    puts("PASS fenced stairwell material bank, shared prefix, and arcade/exterior checkpoint reloads");
#endif
    assert(!memcmp(preserved,__jo_sprite_def,sizeof(preserved)) && colors[2][0]==0x4444);
#if MF_EUGENE_COMBAT
#if MF_ARCADE_HYBRID
    fail_upload=81; /* Fail on the ball block after the stage is installed. */
#else
    fail_upload=44; /* Fail in Eugene after Roxie and slot-3 palette install. */
#endif
#else
    fail_upload=3;
#endif
    assert(mf_enemy_bank_checkpoint(&mf_arcade_bank_spec,tick));
    assert(mf_enemy_bank_service(++tick)==MF_BANK_DRAIN);
    assert(mf_enemy_bank_service(++tick)==MF_BANK_DRAIN);
    assert(mf_enemy_bank_service(++tick)==MF_BANK_FAILED);
    assert(last+1==MF_SHARED_DEFS && end-0x10000==MF_SHARED_BYTES);
#if MF_ARCADE_HYBRID
    command_count=0;
    mf_hybrid_draw(1840,0);
    assert(!command_count);
#endif
#if MF_EUGENE_COMBAT
    assert(colors[0][0]==0x1111 && colors[1][0]==0x2222 && colors[2][0]==0x4444);
#if MF_ARCADE_HYBRID
    check_hybrid(0,1296);
    assert(peak_stage==4 && peak_effects[0]==3 && peak_effects[1]==4 && peak_effects[2]==3);
    printf("PASS 48 swaps, 450464 bytes / 226 definitions, 0/8/16 strips, clipping, UV reversal and stage rollback; room peaks %u/%u and stage peak %u commands\n",
           peak_commands[0],peak_commands[1],peak_stage);
    assert(peak_abc[0][0]==32 && peak_abc[0][1]==35 && peak_abc[0][2]==38);
    assert(peak_abc[1][0]==50 && peak_abc[1][1]==53 && peak_abc[1][2]==56);
    assert(peak_booth[0]==40 && peak_booth[1]==58);
    printf("PASS DJ animation peak default/high: %u/%u\n",peak_booth[0],peak_booth[1]);
    printf("PASS disco peak default/high: A %u/%u, B %u/%u, C %u/%u\n",
           peak_abc[0][0],peak_abc[1][0],peak_abc[0][1],peak_abc[1][1],peak_abc[0][2],peak_abc[1][2]);
#else
    puts("PASS 48 swaps, 419808 mixed arcade bytes / 218 definitions, can damage IDs, explosion and juice draws, palette and rollback");
#endif
#else
    puts("PASS 48 swaps, 337600 arcade bytes / 182 definitions, fence and failure rollback");
#endif
}
