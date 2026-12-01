#include <assert.h>
#include <stdio.h>
#include "../src/game.c"

static void tick(mf_game *g,unsigned held,unsigned edge)
{
    mf_game_step(g,held,edge);
}

static void init(mf_game *g)
{
    mf_game_init(g);
    tick(g,MF_START,MF_START);
    g->street_spawns_suspended=1;
}

static void charge(mf_game *g)
{
    unsigned start=g->fuel[0].amount;
    tick(g,MF_A,MF_A);
    for(int i=1;i<MF_TORCH_CHARGE_TICKS-1;i++)tick(g,MF_A,0);
    assert(g->players[0].charge==MF_TORCH_CHARGE_TICKS-1);
    assert(!mf_torch_active(&g->players[0]));
    assert(g->fuel[0].amount==start);
    tick(g,MF_A,0);
    assert(mf_torch_active(&g->players[0]));
    assert(g->fuel[0].amount==start-MF_FUEL_DRAIN);
    assert(g->events&MF_TORCH_HISS);
}

static void depletion_and_regeneration(void)
{
    mf_game g;
    init(&g);
    charge(&g);
    for(int i=1;i<MF_FUEL_UPDATE_HZ*MF_FUEL_BURN_SECONDS-1;i++) {
        tick(&g,MF_A,0);
        assert(mf_torch_active(&g.players[0]));
    }
    assert(g.fuel[0].amount==MF_FUEL_DRAIN);
    tick(&g,MF_A,0);
    assert(!g.fuel[0].amount && g.fuel[0].lock==MF_FUEL_AWAIT_RELEASE);
    assert(!g.players[0].torch && !(g.events&(MF_TORCH_HISS|MF_TORCH_IGNITE)));

    for(int i=0;i<MF_FUEL_DELAY_TICKS;i++)tick(&g,MF_A,0);
    assert(!g.fuel[0].amount);
    for(int i=0;i<MF_FUEL_UPDATE_HZ*MF_FUEL_REFILL_SECONDS;i++)tick(&g,MF_A,0);
    assert(g.fuel[0].amount==MF_FUEL_CAPACITY);
    assert(!g.players[0].charge && !mf_fuel_can_start(&g.fuel[0]));
    tick(&g,0,0);
    charge(&g);
}

static void restart_threshold(void)
{
    mf_game g;
    init(&g);
    g.fuel[0]=(mf_flame_fuel){.lock=MF_FUEL_AWAIT_RELEASE};
    tick(&g,0,0);
    assert(g.fuel[0].lock==MF_FUEL_RELEASED);
    g.fuel[0].amount=MF_FUEL_RESTART-MF_FUEL_REGEN;
    assert(!mf_fuel_can_start(&g.fuel[0]));
    tick(&g,MF_A,MF_A);
    assert(!g.players[0].charge && g.fuel[0].amount==MF_FUEL_RESTART);
    for(int i=0;i<MF_TORCH_CHARGE_TICKS;i++)tick(&g,MF_A,0);
    assert(!g.players[0].charge && !g.players[0].torch);
    tick(&g,0,0);
    g.fuel[0].amount=MF_FUEL_RESTART;
    assert(mf_fuel_can_start(&g.fuel[0]));
    tick(&g,MF_A,MF_A);
    assert(g.players[0].charge==1);
}

static void pause_and_interruption(void)
{
    mf_game g;
    init(&g);
    charge(&g);
    unsigned remaining=g.fuel[0].amount;
    tick(&g,MF_START|MF_A,MF_START);
    for(int i=0;i<MF_FUEL_DELAY_TICKS+5;i++)tick(&g,MF_A,0);
    assert(g.paused && !g.players[0].torch && !(g.events&MF_TORCH_HISS));
    assert(g.fuel[0].amount==remaining && g.fuel[0].delay==MF_FUEL_DELAY_TICKS);
    tick(&g,MF_START,MF_START);
    assert(!g.paused && g.fuel[0].delay==MF_FUEL_DELAY_TICKS-1);

    init(&g);
    charge(&g);
    remaining=g.fuel[0].amount;
    player_take_hit(&g,0,50,1);
    tick(&g,MF_A,0);
    assert(!g.players[0].torch && !(g.events&MF_TORCH_HISS));
    assert(g.fuel[0].amount==remaining && g.fuel[0].delay==MF_FUEL_DELAY_TICKS-1);
    for(int i=1;i<MF_FUEL_DELAY_TICKS;i++)tick(&g,MF_A,0);
    assert(g.fuel[0].amount==remaining && !g.players[0].torch);
    tick(&g,MF_A,0);
    assert(g.fuel[0].amount==remaining+MF_FUEL_REGEN);

    init(&g);
    charge(&g);
    remaining=g.fuel[0].amount;
    player_take_hit(&g,0,100,1);
    g.players[0].defeated=1;
    while(g.hitstop)tick(&g,MF_A,0);
    tick(&g,MF_A,0);
    assert(g.players[0].health==100 && g.fuel[0].amount==remaining);
}

static void last_tick_and_hitstop(void)
{
    mf_game g;
    init(&g);
    charge(&g);
    g.fuel[0].amount=MF_FUEL_DRAIN;
    g.players[0].torch_tick=0;
    mf_drum *drum=&g.drums[0];
    drum->x=g.players[0].x+MF_TORCH_NOZZLE_X*256;
    drum->y=g.players[0].y;
    assert(drum->hp>0);
    int hp=drum->hp;
    tick(&g,MF_A,0);
    assert(drum->hp<hp && !g.players[0].torch && !(g.events&MF_TORCH_HISS));

    init(&g);
    charge(&g);
    g.hitstop=1;
    int ticks=g.ticks;
    unsigned remaining=g.fuel[0].amount;
    tick(&g,MF_A,0);
    assert(ticks==g.ticks && g.fuel[0].amount==remaining-MF_FUEL_DRAIN);
    remaining=g.fuel[0].amount;
    tick(&g,0,0);
    assert(!mf_torch_active(&g.players[0]) && !(g.events&MF_TORCH_HISS));
    assert(g.fuel[0].lock==MF_FUEL_READY && g.fuel[0].amount==remaining);
}

static void coop_and_checkpoints(void)
{
    mf_game g;
    init(&g);
    charge(&g);
    unsigned p1=g.fuel[0].amount;
    const unsigned held[]={MF_A,MF_START}, join[]={0,MF_START}, none[]={0,0};
    mf_game_step_coop(&g,held,join);
    assert(g.players[1].active && g.fuel[1].amount==MF_FUEL_CAPACITY);
    assert(g.fuel[0].amount==p1-MF_FUEL_DRAIN);

    const unsigned both[]={MF_A,MF_A}, p2_edge[]={0,MF_A};
    mf_game_step_coop(&g,both,p2_edge);
    for(int i=1;i<MF_TORCH_CHARGE_TICKS;i++)mf_game_step_coop(&g,both,none);
    assert(mf_torch_active(&g.players[1]));
    assert(g.fuel[1].amount==MF_FUEL_CAPACITY-MF_FUEL_DRAIN);
    g.fuel[0].amount=MF_FUEL_DRAIN;
    mf_game_step_coop(&g,both,none);
    assert(!g.players[0].torch && mf_torch_active(&g.players[1]) && (g.events&MF_TORCH_HISS));

    unsigned p2=g.fuel[1].amount;
    mf_game_step_inputs(&g,both,none,1);
    assert(!g.players[1].active && !g.players[1].torch && !(g.events&MF_TORCH_HISS));
    assert(g.fuel[1].amount==p2);
    mf_game_step_coop(&g,held,join);
    assert(g.players[1].active && g.fuel[1].amount==p2);

    assert(mf_encounter_restart(&g));
    for(int i=0;i<MF_PLAYERS;i++)assert(g.fuel[i].amount==MF_FUEL_CAPACITY && !g.fuel[i].lock);
    g.fuel[0].amount=g.fuel[1].amount=0;
    mf_section_init(&g,MF_SECTION_DOWNHILL);
    for(int i=0;i<MF_PLAYERS;i++)assert(g.fuel[i].amount==MF_FUEL_CAPACITY);
}

int main(void)
{
    assert(sizeof(((mf_game *)0)->fuel)==12);
    depletion_and_regeneration();
    restart_threshold();
    pause_and_interruption();
    last_tick_and_hitstop();
    coop_and_checkpoints();
    puts("PASS Level 1 torch fuel: timing, restart lock, pause, damage, recovery, co-op and checkpoints");
    return 0;
}
