#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/game.c"

enum { PROOF_CAMERA=2440, CAN_SPRITE=17, JUICE_SPRITE=139, SPARK_SPRITE=18 };
typedef struct { int id,x,y,depth; } draw_call;
static draw_call draws[4];
static int draw_count;

static void jo_sprite_draw3D2(int id,int x,int y,int depth)
{
    assert(draw_count<4);
    draws[draw_count++]=(draw_call){id,x,y,depth};
}
static int jo_sprite_get_width(int id) {(void)id;return 16;}
static int jo_sprite_get_height(int id) {(void)id;return 16;}
static int depth_key(int ground,int tag) {return 650-2*ground+tag;}
#include "mullet_juice_draw.h"

static void setup(mf_game *g,int coop)
{
    mf_game_init(g);
    g->started=1;
    g->street_spawns_suspended=1;
    g->camera=PROOF_CAMERA;
    g->encounter_index=3;
    g->vehicle_tick=VEHICLE_END+1;
    if(coop)recover_player(g,1,1);
}

static void place(mf_player *p,int x,int lane,int health)
{
    p->x=x*MF_SCALE;
    p->y=lane*MF_SCALE;
    p->height=p->vz=0;
    p->health=health;
}

static void strike(mf_game *g,int who,int target,int bat)
{
    mf_player *p=&g->players[who];
    int direction=target==0?-1:1;
    place(p,mf_juice_can_x(target)-20*direction,MF_JUICE_CAN_LANE,100);
    p->facing=direction;
    p->bat=bat;
    p->attack=bat?MF_BAT_ACTIVE_FIRST:8;
    p->hit_mask=0;
    player_hits(g,p);
    assert(p->hit_mask&(1u<<(MF_DRUMS+MF_ENEMIES+1+target)));
    assert(g->events&MF_WORLD_IMPACT);
}

static void join(mf_game *g)
{
    const unsigned start[]={0,MF_START};
    mf_game_step_coop(g,start,start);
    assert(g->players[1].active);
}

static void leave(mf_game *g)
{
    const unsigned none[]={0,0};
    mf_game_step_inputs(g,none,none,1);
    assert(!g->players[1].active);
}

static void break_and_stock(void)
{
    mf_game g;
    setup(&g,0);
    assert(g.juice_cans[0].state==MF_JUICE_CAN_STOCKED);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_EMPTY);
    strike(&g,0,1,1);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_BROKEN);
    join(&g);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_BROKEN);
    strike(&g,0,0,0);
    assert(g.juice_cans[0].state==MF_JUICE_REVEALED);
    g.events=0;
    player_hits(&g,&g.players[0]);
    assert(!g.events);
    leave(&g);join(&g);
    assert(g.juice_cans[0].state==MF_JUICE_REVEALED);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_BROKEN);

    setup(&g,0);
    strike(&g,0,0,0);
    join(&g);
    assert(g.juice_cans[0].state==MF_JUICE_REVEALED);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_STOCKED);
    leave(&g);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_EMPTY);
    join(&g);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_STOCKED);
    strike(&g,1,1,1);
    leave(&g);
    assert(g.juice_cans[1].state==MF_JUICE_REVEALED);

    setup(&g,0);
    join(&g);
    assert(g.juice_cans[0].state==MF_JUICE_CAN_STOCKED);
    assert(g.juice_cans[1].state==MF_JUICE_CAN_STOCKED);
}

static void flame_and_collision(void)
{
    mf_game g;
    setup(&g,0);
    mf_player *p=&g.players[0];
    place(p,MF_JUICE_CAN_FIRST_X-25,MF_JUICE_CAN_LANE,100);
    p->facing=-1;
    p->attack=8;
    player_hits(&g,p);
    assert(mf_juice_can_closed(&g.juice_cans[0]));
    p->facing=1;
    p->y+=15*MF_SCALE;
    player_hits(&g,p);
    assert(mf_juice_can_closed(&g.juice_cans[0]));
    p->y=MF_JUICE_CAN_LANE*MF_SCALE;
    p->torch=MF_TORCH_FIRE;
    for(int i=1;i<2*MF_TORCH_DAMAGE_TICKS;i++)flame_juice_cans(&g);
    assert(mf_juice_can_closed(&g.juice_cans[0]));
    p->torch=MF_TORCH_OFF;
    flame_juice_cans(&g);
    assert(!g.juice_cans[0].flame_ticks);
    p->torch=MF_TORCH_FIRE;
    for(int i=0;i<2*MF_TORCH_DAMAGE_TICKS;i++)flame_juice_cans(&g);
    assert(g.juice_cans[0].state==MF_JUICE_REVEALED);
}

static void pickup_and_reset(void)
{
    mf_game g;
    setup(&g,1);
    strike(&g,0,0,0);
    strike(&g,1,1,1);
    assert(g.juice_cans[0].state==MF_JUICE_REVEALED && g.juice_cans[1].state==MF_JUICE_REVEALED);
    g.events=0;
    mf_player *p=&g.players[0],*q=&g.players[1];
    place(p,mf_juice_can_x(0),MF_JUICE_DROP_LANE,30);
    place(q,mf_juice_can_x(1),MF_JUICE_DROP_LANE,90);
    g.paused=1;
    int ticks=g.ticks;
    mf_game_step(&g,0,0);
    assert(g.ticks==ticks && g.juice_cans[0].pop_ticks==MF_JUICE_POP_TICKS);
    g.paused=0;
    for(int i=0;i<MF_JUICE_POP_TICKS;i++)update_juice_drops(&g);
    assert(p->health==30 && q->health==90);
    p->height=9*MF_SCALE;
    q->health=100;
    update_juice_drops(&g);
    assert(p->health==30 && g.juice_cans[1].state==MF_JUICE_REVEALED);
    p->height=0;
    p->y+=10*MF_SCALE;
    update_juice_drops(&g);
    assert(p->health==30);
    p->y=MF_JUICE_DROP_LANE*MF_SCALE;
    p->x-=18*MF_SCALE;
    update_juice_drops(&g);
    assert(p->health==30);
    p->x=mf_juice_can_x(0)*MF_SCALE;
    q->health=90;
    update_juice_drops(&g);
    assert(p->health==80 && q->health==100);
#if MF_BRUCE_VICTORY_CHUG
    assert(g.juice_pickups==2 && !(g.events&MF_WORLD_IMPACT));
#endif
    place(p,mf_juice_can_x(0)-80,MF_JUICE_DROP_LANE,50);
    update_juice_drops(&g);
    place(p,mf_juice_can_x(0),MF_JUICE_DROP_LANE,50);
    update_juice_drops(&g);
    assert(p->health==50);
    recover_player(&g,0,0);leave(&g);join(&g);
    assert(g.juice_cans[0].state==MF_JUICE_COLLECTED && g.juice_cans[1].state==MF_JUICE_COLLECTED);
    mf_section_init(&g,MF_SECTION_DOWNHILL);
    assert(mf_encounter_restart(&g));
    for(int i=0;i<MF_JUICE_CANS;i++)assert(g.juice_cans[i].state==MF_JUICE_CAN_STOCKED);
    mf_section_init(&g,MF_SECTION_GARAGE);
    assert(mf_encounter_restart(&g));
    for(int i=0;i<MF_JUICE_CANS;i++)assert(g.juice_cans[i].state==MF_JUICE_COLLECTED);
}

static void approach_from_downhill(void)
{
    mf_game g;
    setup(&g,0);
    g.encounter_index=2;
    g.encounter_cleared=1;
    g.camera=mf_encounter_camera_cap(encounter(&g));
    place(&g.players[0],encounter(&g)->player_limit,MF_JUICE_CAN_LANE,100);
    for(int tick=0;tick<240 && g.players[0].x<mf_juice_can_x(1)*MF_SCALE;tick++)
        mf_game_step(&g,MF_RIGHT,0);
    assert(g.encounter_index==3 && g.players[0].x>=mf_juice_can_x(1)*MF_SCALE);
    assert(g.camera+320>mf_juice_can_x(1)+16);
    assert(g.camera<mf_juice_can_x(0)-16);
    for(int i=0;i<MF_JUICE_CANS;i++) {
        int x=mf_juice_can_x(i)*MF_SCALE;
        assert(mf_world_rear_y(x)<=MF_JUICE_CAN_LANE*MF_SCALE);
    }
}

static void viewport(mf_game *g,int revealed,int proof)
{
    draw_count=0;
    draw_mullet_juice(g,PROOF_CAMERA,CAN_SPRITE,JUICE_SPRITE,SPARK_SPRITE);
    assert(draw_count==(revealed?4:2));
    for(int i=0;i<MF_JUICE_CANS;i++) {
        draw_call d=draws[revealed?2*i:i];
        int x=mf_juice_can_x(i)-PROOF_CAMERA;
        int ground=revealed?203:186;
        assert(d.id==(revealed?JUICE_SPRITE:CAN_SPRITE));
        assert(d.x==x-(revealed?12:16));
        assert(d.y==ground-(revealed?32:46));
        assert(d.depth==650-2*ground);
        if(revealed) {
            draw_call sparkle=draws[2*i+1];
            assert(sparkle.id==SPARK_SPRITE && sparkle.depth==d.depth-1);
        }
        assert(d.x>=0 && d.x+32<=320 && d.y>=0 && d.y+48<=240);
    }
    if(proof)for(int i=0;i<draw_count;i++)
        printf("%d %d %d %d %d\n",revealed,draws[i].id,draws[i].x,draws[i].y,draws[i].depth);
}

static void visibility(int proof)
{
    mf_game g;
    setup(&g,1);
    viewport(&g,0,proof);
    strike(&g,0,0,0);
    strike(&g,1,1,1);
    draw_count=0;
    g.juice_cans[0].pop_ticks=g.juice_cans[1].pop_ticks=10;
    draw_mullet_juice(&g,PROOF_CAMERA,CAN_SPRITE,JUICE_SPRITE,SPARK_SPRITE);
    assert(draw_count==2 && draws[0].y==144 && draws[0].depth==262);
    g.juice_cans[0].pop_ticks=g.juice_cans[1].pop_ticks=0;
    viewport(&g,1,proof);
    draw_count=0;
    draw_mullet_juice(&g,2000,CAN_SPRITE,JUICE_SPRITE,SPARK_SPRITE);
    assert(!draw_count);
}

int main(int argc,char **argv)
{
    if(argc==2 && !strcmp(argv[1],"--viewport")){visibility(1);return 0;}
    break_and_stock();
    flame_and_collision();
    pickup_and_reset();
    approach_from_downhill();
    visibility(0);
    puts("PASS two trash cans: punch/bat/flame, stock transitions, healing, pause/reset/backtracking and viewport draw coordinates");
    return 0;
}
