#ifndef MF_STAIRWELL_MATERIALS_H
#define MF_STAIRWELL_MATERIALS_H

enum {
    MF_STAIR_TREAD_MAT, MF_STAIR_RISER, MF_STAIR_FASCIA, MF_STAIR_LANDING_MAT,
    MF_STAIR_DOOR, MF_STAIR_RAIL, MF_STAIR_POST, MF_STAIR_MATERIALS,
    MF_STAIR_TEXTURE_BYTES=12032, MF_STAIR_RAIL_HEIGHT=46
};
static const unsigned char mf_stair_texture_size[MF_STAIR_MATERIALS][2]={
    {16,32},{16,24},{32,24},{32,16},{40,80},{32,8},{8,48}
};
extern unsigned short mf_stair_texture[MF_STAIR_MATERIALS];

/* SGL command source units are eight bytes. Zero means the bank is absent. */
static inline unsigned mf_stair_texture_cmd_size(unsigned material)
{
    /* The 32x24 stringer contains a second, dark band below the trim.
       Map only the upper panel to the full face. Keep the bank layout intact. */
    unsigned rows=material==MF_STAIR_FASCIA?14:mf_stair_texture_size[material][1];
    return (mf_stair_texture_size[material][0]/8<<8)|rows;
}

#endif
