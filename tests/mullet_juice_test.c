#include <assert.h>
#include <stdio.h>
#include "../src/game.c"

static void place(mf_player *p,int health)
{
    p->x=MF_MULLET_JUICE_X*MF_SCALE;
    p->y=MF_MULLET_JUICE_LANE*MF_SCALE;
    p->height=p->vz=0;
    p->health=health;
}

static void setup(mf_game *g)
{
    mf_game_init(g);
    mf_section_init(g,MF_SECTION_DOWNHILL);
    g->camera=mf_encounter_camera_cap(encounter(g));
    g->street_spawns_suspended=1;
    place(&g->players[0],50);
}

static void finish_ambush(mf_game *g)
{
    g->vehicle_tick=VEHICLE_END+1;
    assert(mf_mullet_juice_available(g));
}

static void no_input(mf_game *g)
{
    mf_game_step(g,0,0);
}

static void solo_collection(void)
{
    mf_game g;
    setup(&g);
    g.vehicle_tick=VEHICLE_END-1;
    no_input(&g);
    assert(!mf_mullet_juice_available(&g) && g.players[0].health==50);
    no_input(&g);
    assert(g.mullet_juice_consumed && !mf_mullet_juice_available(&g));
    assert(g.players[0].health==75 && (g.events&MF_WORLD_IMPACT));
    g.players[0].x-=80*MF_SCALE;
    no_input(&g);
    place(&g.players[0],50);
    no_input(&g);
    assert(g.players[0].health==50 && !(g.events&MF_WORLD_IMPACT));
}

static void eligibility(void)
{
    mf_game g;
    setup(&g);
    finish_ambush(&g);
    mf_player *p=&g.players[0];
    place(p,100);
    no_input(&g);
    assert(!g.mullet_juice_consumed && p->health==100);
    place(p,90);
    p->x-=18*MF_SCALE;
    no_input(&g);
    assert(!g.mullet_juice_consumed && p->health==90);
    place(p,90);
    p->y+=10*MF_SCALE;
    no_input(&g);
    assert(!g.mullet_juice_consumed && p->health==90);
    place(p,90);
    p->height=9*MF_SCALE;
    no_input(&g);
    assert(!g.mullet_juice_consumed && p->health==90);
    p->height=p->vz=0;
    g.paused=1;
    int ticks=g.ticks;
    no_input(&g);
    assert(!g.mullet_juice_consumed && p->health==90 && g.ticks==ticks);
    g.paused=0;
    no_input(&g);
    assert(g.mullet_juice_consumed && p->health==100);
}

static void coop_priority(void)
{
    for(int mode=0;mode<3;mode++) {
        mf_game g;
        setup(&g);
        finish_ambush(&g);
        recover_player(&g,1,1);
        place(&g.players[0],mode==2?100:55);
        place(&g.players[1],mode==1?55:30);
        no_input(&g);
        assert(g.mullet_juice_consumed);
        assert(g.players[0].health==(mode==2?100:mode==1?80:55));
        assert(g.players[1].health==55);
    }
}

static void lifecycle(void)
{
    mf_game g;
    setup(&g);
    finish_ambush(&g);
    no_input(&g);
    assert(g.mullet_juice_consumed);
    g.players[0].health=0;
    g.players[0].defeated=1;
    no_input(&g);
    assert(g.players[0].health==100 && g.mullet_juice_consumed);

    const unsigned join[]={0,MF_START};
    mf_game_step_coop(&g,join,join);
    assert(g.players[1].active && g.mullet_juice_consumed);

    assert(mf_encounter_restart(&g));
    assert(!g.mullet_juice_consumed && !mf_mullet_juice_available(&g));
    finish_ambush(&g);
    g.camera=mf_encounter_camera_cap(encounter(&g));
    place(&g.players[0],100);
    place(&g.players[1],70);
    no_input(&g);
    assert(g.players[1].health==95 && g.mullet_juice_consumed);

    mf_section_init(&g,MF_SECTION_VEHICLE);
    assert(!g.mullet_juice_consumed && !mf_mullet_juice_available(&g));
    mf_section_init(&g,MF_SECTION_GARAGE);
    assert(!mf_mullet_juice_available(&g));
    assert(mf_encounter_restart(&g) && !mf_mullet_juice_available(&g));
}

int main(void)
{
    assert(MF_MULLET_JUICE_WIDTH*MF_MULLET_JUICE_HEIGHT*2==MF_MULLET_JUICE_BYTES);
    solo_collection();
    eligibility();
    coop_priority();
    lifecycle();
    puts("PASS Mullet Juice: ambush gate, overlap, pause, co-op priority, clamp, single use and checkpoint lifecycle");
}
