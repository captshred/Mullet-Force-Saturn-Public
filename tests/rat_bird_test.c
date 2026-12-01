#include <assert.h>
#include <stdio.h>
#include "../src/game.c"

static void setup(mf_game *g)
{
    mf_game_init(g);
    g->started=1;
    g->camera=820;
    g->players[0].x=MF_LAST_CALL_LEFT*MF_SCALE;
    g->players[0].y=190*MF_SCALE;
    g->players[0].invulnerable=0;
}

static void crossing(void)
{
    mf_game g;
    setup(&g);
    g.spawn_wait=100;
    recover_player(&g,1,1);
    g.players[0].x=(MF_LAST_CALL_LEFT-25)*MF_SCALE;
    g.players[1].x=(MF_LAST_CALL_LEFT-1)*MF_SCALE;
    unsigned held[2]={0,MF_RIGHT},pressed[2]={0,0};
    mf_game_step_coop(&g,held,pressed);
    assert(g.players[1].x>=MF_LAST_CALL_LEFT*MF_SCALE);
    assert(g.players[0].x<MF_LAST_CALL_LEFT*MF_SCALE && g.flock.sent==1);
}

static void scheduling(void)
{
    mf_game g;
    setup(&g);
    g.players[0].x-=1;
    rat_flock_step(&g);
    assert(!g.flock.triggered);
    ++g.players[0].x;
    g.enemies[0].state=g.enemies[1].state=MF_ENEMY_IDLE;
    rat_flock_step(&g);
    assert(g.flock.triggered && !g.flock.sent);
    recover_player(&g,1,1);
    g.enemies[2].state=MF_ENEMY_IDLE;
    rat_flock_step(&g);
    assert(!g.flock.sent && occupied_enemy_slots(&g)==3);
    g.enemies[2].state=MF_ENEMY_ABSENT;
    g.players[1].x=(MF_LAST_CALL_LEFT+20)*MF_SCALE;
    g.players[1].y=224*MF_SCALE;
    rat_flock_step(&g);
    assert(g.flock.sent==1 && g.flock.birds[0].vx<0);
    assert(g.flock.birds[0].x==(g.camera+336)*MF_SCALE);
    assert(g.flock.birds[0].lane==190 && occupied_enemy_slots(&g)==3);
    enemy_spawn(&g,2,0);
    assert(g.enemies[2].state==MF_ENEMY_ABSENT);
    g.enemies[1].state=MF_ENEMY_ABSENT;
    for(int i=0;i<MF_RAT_STAGGER;i++)rat_flock_step(&g);
    assert(g.flock.sent==2 && g.flock.birds[1].lane==224);
    for(int i=0;i<650;i++) {
        rat_flock_step(&g);
        assert(occupied_enemy_slots(&g)<=3);
    }
    assert(g.flock.sent==4 && occupied_enemy_slots(&g)==1 && !g.flock.kos);
    g.players[0].x=950*MF_SCALE;
    rat_flock_step(&g);
    g.players[0].x=976*MF_SCALE;
    rat_flock_step(&g);
    assert(g.flock.sent==4 && !g.flock.kos);
    assert(mf_encounter_restart(&g) && !g.flock.triggered && !g.flock.sent);
    mf_section_init(&g,MF_SECTION_INTERSECTION);
    assert(g.flock.sent==4);
}

static void flight(int direction,int dodge,int invulnerable)
{
    mf_game g;
    setup(&g);
    mf_player *p=&g.players[0];
    p->invulnerable=invulnerable;
    mf_rat_bird bird;
    rat_enter(&bird,&g,p,direction);
    if(dodge)p->y+=25*MF_SCALE;
    int lowest=bird.height,rose=0;
    for(int i=0;bird.state && i<150;i++) {
        int before=bird.x,high=bird.height;
        rat_step(&g,&bird);
        assert((bird.x-before)*direction>0);
        if(bird.height<lowest)lowest=bird.height;
        if(bird.height>high)rose=1;
        if(i<8)assert(p->health==100);
        if(!invulnerable)p->invulnerable=0; /* Exercise the per-bird hit latch. */
    }
    assert(!bird.state && lowest==34 && rose);
    assert(p->health==(dodge || invulnerable?100:95));
    assert(!g.heavy[0].direction);
}

static void weapons(void)
{
    for(int attack=0;attack<4;attack++) {
        mf_game g;
        setup(&g);
        mf_player *p=&g.players[0];
        p->facing=1;
        mf_rat_bird *bird=&g.flock.birds[0];
        *bird=(mf_rat_bird){.state=MF_RAT_SWOOP,.x=p->x+35*MF_SCALE,
            .lane=p->y/MF_SCALE,.height=34,.vx=-5*MF_SCALE};
        if(attack==3) {
            p->torch=MF_TORCH_FIRE;
            torch_hits(&g,p);
        } else {
            p->attack=attack==2?MF_BAT_ACTIVE_FIRST:6;
            p->bat=attack==2;
            p->attack_air=attack==1;
            p->height=attack==1?12*MF_SCALE:0;
            player_hits(&g,p);
        }
        assert(bird->state==MF_RAT_FALL && mf_rat_pose(bird)==MF_RAT_HIT_FRAME);
        assert(g.flock.kos==1 && !g.stage_kills && !g.encounter_kos);
        g.encounter_kos=mf_encounter_quota(&g);
        encounter_clear(&g);
        assert(g.encounter_cleared);
        for(int i=0;bird->state==MF_RAT_FALL && i<20;i++)rat_step(&g,bird);
        assert(bird->state==MF_RAT_SPLAT && mf_rat_pose(bird)==MF_RAT_SPLAT_FRAME);
        for(int i=0;i<24;i++)rat_step(&g,bird);
        assert(!bird->state && p->health==100 && g.flock.kos==1);
    }
}

static void pause_and_bruce(void)
{
    mf_game g;
    setup(&g);
    rat_flock_step(&g);
    assert(g.flock.sent==1);
    mf_game_step(&g,0,MF_START);
    for(int i=0;i<90;i++)mf_game_step(&g,0,0);
    assert(g.paused && !g.flock.birds[0].age && g.flock.sent==1);
    g.bruce.active=1;
    rat_flock_step(&g);
    assert(!g.flock.birds[0].state && g.flock.sent==1);
    assert(sizeof(mf_rat_flock)==44);
}

int main(void)
{
    crossing();
    scheduling();
    flight(-1,0,0);
    flight(1,0,0);
    flight(-1,1,0);
    flight(-1,0,200);
    weapons();
    pause_and_bruce();
    puts("PASS Rat-Birds: storefront entry, cap, stagger, targeting, both directions, dodge, all weapons, quota isolation, pause and restart");
}
