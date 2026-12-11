#ifndef MF_STAIRWELL_MATERIALS_H
#define MF_STAIRWELL_MATERIALS_H

enum {
    MF_STAIR_WALL, MF_STAIR_TREAD_MAT, MF_STAIR_RISER, MF_STAIR_FASCIA,
    MF_STAIR_LANDING_MAT, MF_STAIR_DOOR, MF_STAIR_LAMP, MF_STAIR_MATERIALS,
    MF_STAIR_TEXTURE_BYTES=16896
};
static const unsigned char mf_stair_texture_size[MF_STAIR_MATERIALS][2]={
    {64,64},{16,32},{16,32},{16,16},{32,16},{32,64},{32,16}
};
extern unsigned short mf_stair_texture[MF_STAIR_MATERIALS];

/* SGL command source units are eight bytes. Zero means the bank is absent. */
static inline unsigned mf_stair_texture_cmd_size(unsigned material)
{
    return (mf_stair_texture_size[material][0]/8<<8)|mf_stair_texture_size[material][1];
}

#endif
