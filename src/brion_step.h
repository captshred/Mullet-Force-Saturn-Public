/* Included beside the shared player contact routines. */
#include "brion.h"
static void brion_enter(mf_bruce *b,int state)
{
    b->state=state;
    b->timer=b->hit_players=b->moving=0;
}

static int brion_open(const mf_bruce *b)
{
    return b->active && b->health && !b->invulnerable && b->height<=16 && b->state!=BN_HURT;
}

static void brion_receive(mf_bruce *b,int damage,int bat,int dir)
{
    b->health=clamp(b->health-damage,0,MF_BRUCE_MAX_HP);
    b->invulnerable=12;
    b->height=0;
    int heavy=!b->health || bat || ++b->pressure_hits>=MF_BRUCE_PRESSURE_HITS;
    if(heavy)b->pressure_hits=0;
    b->pressure_window=!b->health?54:heavy?28:11;
    b->fall_direction=dir;
    brion_enter(b,BN_HURT);
}

static void brion_step(mf_game *g)
{
    mf_bruce *b=&g->brion;
    if(!b->active){
        if(g->camera<MF_ROOF_CAMERA)return;
        g->camera_floor=MF_ROOF_CAMERA;
        *b=(mf_bruce){.active=1,.health=MF_BRUCE_MAX_HP,.x=782*256,.y=205*256,
                      .facing=-1,.cooldown=36,.invulnerable=32,.attack_cycle=BN_PUNCH};
    }
    if(b->invulnerable)--b->invulnerable;
    if(b->cooldown)--b->cooldown;
    int t=++b->timer;
    unsigned roll=(unsigned)g->ticks*2654435761u;
    if(!living(&g->players[b->target]) || (b->state==BN_APPROACH && !b->retarget)){
        int pick=roll>>31;
        b->target=living(&g->players[pick])?pick:1-pick;
        b->retarget=90;
    }
    if(b->retarget)--b->retarget;
    const mf_player *p=&g->players[b->target];
    int dx=(p->x-b->x)/256,dy=(p->y-b->y)/256;
    int far=abs_i(dx)>105;
    switch(b->state){
    case BN_APPROACH:
        if(b->x>694*256)b->facing=-1;
        else if(dx)b->facing=dx<0?-1:1;
        if(!b->cooldown && b->x<=694*256){
            int move=BN_DEPLOY;
            if(b->attack_cycle==BN_DEPLOY || (roll&3)==0){
                if(abs_i(dy)<=12 && abs_i(dx)<=66)move=BN_PUNCH;
                else if(abs_i(dy)<=12 && far)move=BN_CHARGE;
                else if(t<100)goto approach;
            }
            b->attack_cycle=move;
            brion_enter(b,move);
            break;
        }
approach:
        b->moving=far?2:1;
        if(abs_i(dx)>44 || b->x>694*256)b->x+=b->facing*(far?768:384);
        else if(!dy)b->moving=0;
        b->y+=clamp(dy,-1,1)*256;
        break;
    case BN_PUNCH:case BN_CHARGE:
        if(b->state==BN_CHARGE && t>=12 && t<40)b->x+=b->facing*5*256;
        if(t==42){b->cooldown=32;brion_enter(b,BN_APPROACH);}
        break;
    case BN_DEPLOY:
        if(t==48){brion_enter(b,BN_LAUNCH);g->events|=MF_TORCH_IGNITE;}
        break;
    case BN_LAUNCH:
        if(t>20)b->height=(t-20)*3;
        if(t==48)brion_enter(b,b->health?BN_HOVER:BN_ESCAPE);
        break;
    case BN_HOVER:
        b->height=84+abs_i(t%24-12)/3;
        if(t==48){
            b->height=138; /* Dive masters pivot at the torso rather than the feet. */
            b->start_x=b->x;b->slam_start_y=b->y;
            b->land_x=p->x;b->slam_land_y=p->y;
            b->facing=dx<0?-1:1;
            brion_enter(b,BN_DIVE);
        }
        break;
    case BN_DIVE:{
        int k=clamp(t-12,0,24);
        b->x=b->start_x+(b->land_x-b->start_x)*k/24;
        b->y=b->slam_start_y+(b->slam_land_y-b->slam_start_y)*k/24;
        b->height=138-102*k*k/576;
        if(t==36){b->height=0;brion_enter(b,BN_IMPACT);g->events|=MF_WORLD_IMPACT;}
        break;}
    case BN_IMPACT:if(t==36)brion_enter(b,BN_LAND);break;
    case BN_LAND:if(t==36)brion_enter(b,BN_FOLD);break;
    case BN_FOLD:if(t==48){b->cooldown=45;brion_enter(b,BN_APPROACH);}break;
    case BN_HURT:
        if(b->pressure_window>11 && t<=6)b->x+=b->fall_direction*(7-t)*128;
        if(t==b->pressure_window){
            if(b->pressure_window>11)b->invulnerable=60;
            b->cooldown=b->pressure_window>11?10:8;
            brion_enter(b,b->health?BN_APPROACH:BN_DEPLOY);
        }
        break;
    case BN_ESCAPE:
        b->height+=5;
        if(t==48)brion_enter(b,BN_BLACK);
        break;
    }
    if(b->state!=BN_APPROACH || b->x<426*256)b->x=clamp(b->x,426*256,694*256);
    b->y=arcade_player_lane(g,b->x,b->y);
    if(!b->health)return;
    for(int i=0;i<2;i++){
        p=&g->players[i];
        if(!living(p)||p->invulnerable||(b->hit_players&(1<<i)))continue;
        int x=(p->x-b->x)/256*b->facing,y=abs_i(p->y-b->y)/256,h=p->height/256;
        int damage=0;
        if(b->state==BN_IMPACT && b->timer<4 && x*x+4*y*y<=52*52 && h<18)damage=24;
        if(y<=12 && b->state==BN_PUNCH && brion_pose(b)==9 && x>=0 && x<=76 && h<52)damage=24;
        if(y<=12 && b->state==BN_CHARGE && t>=12 && t<40 && x>=-16 && x<=52 && h<44)damage=18;
        if(damage){
            b->hit_players|=1<<i;
            player_take_hit(g,i,damage,p->x<b->x?-1:1);
        }
    }
}
