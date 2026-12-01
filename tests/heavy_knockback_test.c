#include <assert.h>
#include <stdio.h>
#include "../src/game.c"

static void setup(mf_game *g,int pass,int coop)
{
    mf_game_init(g);
    g->started=1;
    g->street_spawns_suspended=1;
    g->encounter_index=2;
    g->camera=2080;
    g->vehicle_camera=pass?1900:2200;
    g->vehicle_tick=vehicle_passes[pass].start;
    if(coop)recover_player(g,1,1);
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        p->x=((pass?2300:2120)+i*10)*MF_SCALE;
        p->y=vehicle_passes[pass].lane*MF_SCALE;
        p->invulnerable=0;
    }
}

static void sequence(int pass)
{
    mf_game g;
    setup(&g,pass,1);
    mf_player *p=&g.players[0],*q=&g.players[1];
    int direction=vehicle_passes[pass].direction;
    p->torch=MF_TORCH_FIRE;
    p->attack=p->bat=p->charge=p->vz=1;
    g.dash[0].dir=1;
    int x=p->x,peak=0,landings=0,counts[4]={0};

    vehicle_step(&g);
    assert(p->health==50 && q->health==50 && g.vehicle_hits==3);
    assert(p->invulnerable==MF_BUCK_INVULNERABLE_TICKS && p->facing==-direction);
    assert(!p->attack && !p->bat && !p->charge && !p->torch && !p->vz && !g.dash[0].dir);
    assert(g.heavy[0].direction==direction && g.heavy[1].direction==direction);

    int vehicle_tick=g.vehicle_tick;
    mf_game_step(&g,0,MF_START);
    for(int tick=0;tick<20;tick++)mf_game_step(&g,MF_RIGHT|MF_A|MF_B,0);
    assert(g.paused && !g.heavy[0].age && p->x==x && g.vehicle_tick==vehicle_tick);
    mf_game_step(&g,0,MF_START);

    for(int tick=0;g.heavy[0].direction && tick<120;tick++) {
        int phase=mf_heavy_pose(&g.heavy[0]),age=g.heavy[0].age,before=p->x;
        mf_game_step(&g,MF_RIGHT|MF_DOWN|MF_A|MF_B,MF_A|MF_B);
        if(!g.heavy[0].direction || g.heavy[0].age!=age)++counts[phase];
        if(p->height>peak)peak=p->height;
        if(g.events&MF_COMBAT_HEAVY_HIT(0)) {
            ++landings;
            assert(!p->height && mf_heavy_pose(&g.heavy[0])==MF_HEAVY_LAND);
            assert(g.events&MF_COMBAT_HEAVY_HIT(1));
        }
        assert(p->health==50 && q->health==50 && g.vehicle_hits==3);
        assert(!p->torch && !p->attack && !p->moving);
        assert((p->x-before)*direction>=0);
        assert(p->x>=encounter_left(&g)*MF_SCALE && p->x<=encounter_right(&g)*MF_SCALE);
        assert(p->y==vehicle_passes[pass].lane*MF_SCALE);
    }
    assert(counts[0]==5 && counts[1]==24 && counts[2]==20 && counts[3]==12);
    assert(landings==1 && peak==50*MF_SCALE && (p->x-x)*direction>=65*MF_SCALE);
    assert(!g.heavy[1].direction && !p->height && !p->invulnerable);
    mf_game_step(&g,MF_B,MF_B);
    assert(p->height>0);
}

static void bounds_and_resets(void)
{
    mf_game g;
    setup(&g,0,1);
    mf_player *p=&g.players[0],*q=&g.players[1];
    p->x=2340*MF_SCALE;
    q->x=2106*MF_SCALE;
    player_take_heavy_hit(&g,0,50,1);
    g.heavy[0].age=MF_HEAVY_RECOIL_TICKS+1;
    for(int i=0;i<12;i++)heavy_knockback_step(&g,0,0);
    assert(p->x==q->x+MF_WORLD_PAIR_SPAN*MF_SCALE);
    assert(mf_encounter_restart(&g) && !g.heavy[0].direction && !g.heavy[1].direction);
    player_take_heavy_hit(&g,1,50,-1);
    mf_section_init(&g,MF_SECTION_GARAGE);
    assert(!g.heavy[0].direction && !g.heavy[1].direction);

    setup(&g,1,0);
    p->x=encounter_left(&g)*MF_SCALE;
    player_take_heavy_hit(&g,0,50,-1);
    g.heavy[0].age=MF_HEAVY_RECOIL_TICKS+1;
    heavy_knockback_step(&g,0,0);
    assert(p->x==encounter_left(&g)*MF_SCALE);
    player_take_hit(&g,0,1,1);
    assert(!g.heavy[0].direction && p->hurt==12 && p->knockback>0);
}

static void lethal_impact(void)
{
    mf_game g;
    setup(&g,0,0);
    mf_player *p=&g.players[0];
    p->health=50;
    vehicle_step(&g);
    assert(!p->health && !g.heavy[0].direction && p->defeated==MF_BUCK_RECOVERY_TICKS);
    for(int i=0;i<MF_BUCK_RECOVERY_TICKS+10;i++)mf_game_step(&g,0,0);
    assert(p->health==100 && !p->defeated && !g.heavy[0].direction);
}

int main(void)
{
    sequence(0);
    sequence(1);
    bounds_and_resets();
    lethal_impact();
    puts("PASS heavy knockback: real car contact, per-pass latch, 5/24/20/12 ticks, both directions and players, landing, pause, bounds, reset and lethal recovery");
}
