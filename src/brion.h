#ifndef MF_BRION_H
#define MF_BRION_H
enum { BN_APPROACH, BN_PUNCH, BN_CHARGE, BN_DEPLOY, BN_LAUNCH, BN_HOVER,
       BN_DIVE, BN_IMPACT, BN_LAND, BN_FOLD, BN_HURT, BN_DOWN, BN_ESCAPE, BN_BLACK };
/* Animation directory indices in BRION.BIN. Height is in screen pixels. */
static inline int brion_pose(const mf_bruce *b)
{
    int t=b->timer;
    static const unsigned char fall[]={0,1,2,3,4,5,6,7,7,7,7,7,7,6,4,3,2,1,0};
    switch(b->state){
    case BN_APPROACH:return !b->moving?(t/8)%6:b->moving==2?40+(t/4)%12:28+(t/6)%12;
    case BN_PUNCH:return t<6?6:t<20?7:t<23?8:t<28?9:t<32?10:11;
    case BN_CHARGE:return t<12?1:40+(t/3)%12;
    case BN_DEPLOY:return 52+t/4;
    case BN_LAUNCH:return 64+t/4;
    case BN_HOVER:return 76+t/4;
    case BN_DIVE:return 88+t/3;
    case BN_IMPACT:return 100+t/3;
    case BN_LAND:return 112+t/3;
    case BN_FOLD:return 63-t/4;
    case BN_HURT:return 20;
    case BN_DOWN:return 20+fall[t/4];
    case BN_ESCAPE:return 124+t/12;
    default:return 0;
    }
}
#endif
