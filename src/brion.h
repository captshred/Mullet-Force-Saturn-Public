#ifndef MF_BRION_H
#define MF_BRION_H
enum { BN_APPROACH, BN_PUNCH, BN_CHARGE, BN_DEPLOY, BN_LAUNCH, BN_HOVER,
       BN_RISE, BN_PASS, BN_RETURN, BN_DIVE, BN_IMPACT, BN_LAND, BN_FOLD, BN_HURT, BN_ESCAPE, BN_BLACK,
       BN_BATTED, BN_RUN_BACK };
enum { BN_FLIGHT_HEIGHT=40, BN_SPEED=12, BN_WAIT=18, BN_PASS_END=BN_WAIT+576/BN_SPEED };
/* Animation directory indices in BRION.BIN. Height is in screen pixels. */
static inline int brion_pose(const mf_bruce *b)
{
    int t=b->timer;
    switch(b->state){
    case BN_APPROACH:return !b->moving?(t/8)%6:b->moving==2?35+(t/4)%12:23+(t/6)%12;
    case BN_PUNCH:return t<6?6:t<20?7:t<23?8:t<28?9:t<32?10:11;
    case BN_CHARGE:return t<12?1:35+(t/3)%12;
    case BN_DEPLOY:return 47+t/4;
    case BN_LAUNCH:return 59+t/4;
    case BN_HOVER:return 71+t/4;
    case BN_RISE:return 71+(t/4)%12;
    case BN_PASS:return 94; /* BV11 */
    case BN_RETURN:return t<36?71+(t/4)%12:70-(t-36)/3;
    case BN_DIVE:return 83+t/3;
    case BN_IMPACT:return 95+t/3;
    case BN_LAND:return 107+t/3;
    case BN_FOLD:return 58-t/4;
    case BN_BATTED:return 20;
    case BN_RUN_BACK:return 35+(t/3)%12;
    case BN_HURT:
        if(!b->health)return t<9?20:t<38?21:22;
        if(b->pressure_window==28)return t<6?20:t<20?21:22;
        return t<3?20:t<7?21:22;
    case BN_ESCAPE:return 119+(t<36?t/12:3);
    default:return 0;
    }
}
#endif
