/* Included beside the shared player contact routines. */
#include "brion.h"
static void brion_enter(mf_bruce *b,int state)
{
    b->state=state;
    b->timer=b->hit_players=b->moving=0;
}

static int brion_open(const mf_bruce *b)
{
    return b->active && b->health && !b->invulnerable && b->state!=BN_HURT && b->state<BN_BATTED &&
           (b->state!=BN_PASS || (b->x>372*256 && b->x<748*256));
}

static void brion_receive(mf_bruce *b,int damage,int bat,int dir)
{
    if(bat && b->state==BN_PASS)damage=MF_BRUCE_MAX_HP/5;
    b->health=clamp(b->health-damage,0,MF_BRUCE_MAX_HP);
    /* Keep applying confirmed damage, but only a bat breaks flight. */
    if(b->health && !bat && b->state>=BN_DEPLOY && b->state<=BN_FOLD){
        b->invulnerable=4;
        return;
    }
    b->invulnerable=12;
    b->height=0;
    if(b->health && bat && b->state==BN_PASS){
        b->pressure_hits=0;
        brion_enter(b,BN_BATTED);
        return;
    }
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
        if(!b->health)b->x+=clamp(560*256-b->x,-768,768);
        if(t>20)b->height=(t-20)*3;
        if(t==48)brion_enter(b,b->health?BN_HOVER:BN_ESCAPE);
        break;
    case BN_HOVER:
        b->height=84+abs_i(t%24-12)/3;
        if(t==48){
            g->spawn_rng=g->spawn_rng*1664525u+1013904223u;
            if(g->spawn_rng>>31){
                brion_enter(b,BN_RISE);
                break;
            }
            b->height=138; /* Dive masters pivot at the torso rather than the feet. */
            b->start_x=b->x;b->slam_start_y=b->y;
            b->land_x=p->x;b->slam_land_y=p->y;
            b->facing=dx<0?-1:1;
            brion_enter(b,BN_DIVE);
        }
        break;
    case BN_RISE:
        b->height=88+6*t;
        if(t==36){
            b->facing=-1;
            b->x=848*256;
            b->y=p->y;
            b->height=BN_FLIGHT_HEIGHT;
            brion_enter(b,BN_PASS);
        }
        return;
    case BN_PASS:
        /* Both endpoints clear even the longest exhaust. Lock depth while
           hidden, then move 576 pixels including the two offscreen margins. */
        if(t<=BN_WAIT)return;
        /* 10.2 pixels per tick, rounded only at fixed-point precision. */
        b->x+=b->facing*(2611+((t-BN_WAIT)%5==0));
        if(t==BN_PASS_END){
            if(b->facing<0){
                b->facing=1;
                b->x=272*256;
                b->y=p->y;
                brion_enter(b,BN_PASS);
            }else{
                b->x=560*256;
                b->height=304;
                b->facing=p->x<b->x?-1:1;
                brion_enter(b,BN_RETURN);
            }
            return;
        }
        break;
    case BN_BATTED:
        /* Hold the contact frame through global hitstop. Count the pause
           from the moment the hurt sprite fully clears the arena. */
        if(t==1)return;
        /* Complete both halves of the old 19.2 px step before parking.
           Five 8.8 increments sum to exactly 48 pixels. */
        if((560*256-b->x)*b->facing<224*256 || ((t&1) && b->cooldown==18)){
            static const short speed[]={2457,2458,2457,2458,2458};
            b->x-=b->facing*speed[(t-2)%5];
            b->cooldown=19;
        }else if(!b->cooldown)brion_enter(b,BN_RUN_BACK);
        return;
    case BN_RUN_BACK:
        b->x+=b->facing*4*256;
        if((560*256-b->x)*b->facing<=132*256){
            b->cooldown=24;
            brion_enter(b,BN_APPROACH);
        }
        return;
    case BN_RETURN:
        b->height=t<36?304-6*t:clamp(88-4*(t-36),0,88);
        if(t==72)brion_enter(b,BN_FOLD);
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
        b->height=b->y/256-112+t/2;
        if(t==36+MF_CASINO_FADE_TICKS){
            g->casino_fade=MF_CASINO_FADE_TICKS;
            brion_enter(b,BN_BLACK);
        }
        break;
    }
    if(b->state!=BN_PASS){
        if(b->state!=BN_APPROACH || b->x<426*256)b->x=clamp(b->x,426*256,694*256);
        b->y=arcade_player_lane(g,b->x,b->y);
    }
    if(!b->health)return;
    for(int i=0;i<2;i++){
        p=&g->players[i];
        if(!living(p)||p->invulnerable||(b->hit_players&(1<<i)))continue;
        int x=(p->x-b->x)/256*b->facing,y=abs_i(p->y-b->y)/256,h=p->height/256;
        int damage=0;
        /* Sweep the same lane and reach. Only the damage ceiling drops
           from 53 to 27 pixels. Hero hurtboxes begin four pixels above feet. */
        if(b->state==BN_PASS && x>=-16-11 && x<=60 && y<=12 && h+4<=27)damage=12;
        if(b->state==BN_IMPACT && b->timer<4 && x*x+4*y*y<=52*52 && h<18)damage=24;
        if(y<=12 && b->state==BN_PUNCH && brion_pose(b)==9 && x>=0 && x<=76 && h<52)damage=24;
        if(y<=12 && b->state==BN_CHARGE && t>=12 && t<40 && x>=-16 && x<=52 && h<44)damage=18;
        if(damage){
            b->hit_players|=1<<i;
            player_take_hit(g,i,damage,b->state==BN_PASS?b->facing:(p->x<b->x?-1:1));
        }
    }
}
