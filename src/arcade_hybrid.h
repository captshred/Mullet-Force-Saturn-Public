#ifndef MF_ARCADE_HYBRID_H
#define MF_ARCADE_HYBRID_H

enum {
    MF_HYBRID_SURFACE_START = 724,
    MF_HYBRID_START = 1440,
    MF_HYBRID_WIDTH = 720,
    MF_HYBRID_END = MF_HYBRID_START + MF_HYBRID_WIDTH,
    MF_HYBRID_TEXTURE_WIDTH = 160,
    MF_HYBRID_TEXTURE_HEIGHT = 32,
    MF_HYBRID_TEXTURE_DEFS = 2,
    MF_HYBRID_TEXTURE_BYTES = MF_HYBRID_TEXTURE_DEFS * MF_HYBRID_TEXTURE_WIDTH * MF_HYBRID_TEXTURE_HEIGHT * 2
};

int mf_hybrid_load(int first);
int mf_hybrid_validate(int first, unsigned offset);
void mf_hybrid_invalidate(void);
void mf_hybrid_draw(int camera);
unsigned mf_hybrid_cycle(void);

#endif
