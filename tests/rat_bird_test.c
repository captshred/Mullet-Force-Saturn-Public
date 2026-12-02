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
    assert(g.players[0].x<MF_LAST_CALL_LEFT*MF_SCALE && g.flock.sent==MF_RAT_FIRST_WAVE);
}

static void scheduling(int coop,int kill_one)
{
    mf_game g;
    setup(&g);
    if(coop) {
        recover_player(&g,1,1);
        g.players[1].x=g.players[0].x;
        g.players[1].y=224*MF_SCALE;
    }
    g.players[0].x-=1;
    if(coop)g.players[1].x-=1;
    rat_flock_step(&g);
    assert(!g.flock.triggered);
    ++g.players[0].x;

    g.enemies[0].state=MF_ENEMY_IDLE;
    rat_flock_step(&g);
    assert(g.flock.triggered && !g.flock.sent && occupied_enemy_slots(&g)==1);
    assert(g.enemies[0].state==MF_ENEMY_IDLE);
    g.spawn_wait=0;
    stage_spawns(&g);
    assert(occupied_enemy_slots(&g)==1);
    g.enemies[0].state=MF_ENEMY_ABSENT;
    rat_flock_step(&g);
    assert(g.flock.sent==MF_RAT_FIRST_WAVE && occupied_enemy_slots(&g)==3);
    assert(g.flock.birds[0].lane==178);
    assert(g.flock.birds[1].lane==(coop?224:190));
    assert(g.flock.birds[2].lane==202);
    for(int i=0;i<MF_RAT_FIRST_WAVE;i++) {
        const mf_rat_bird *bird=&g.flock.birds[i];
        assert(bird->state==MF_RAT_ENTRY);
        assert(mf_rat_screen_x(bird,g.camera,MF_SCALE)==342+i*9);
        assert(bird->lane-bird->height<0);
        assert(bird->hover_ticks>=36 && bird->hover_ticks<=40);
        assert(bird->stage_x-g.camera+MF_RAT_WIDTH/2<=320);
        assert(bird->stage_y>=MF_RAT_HEIGHT);
        for(int j=0;j<i;j++) {
            const mf_rat_bird *other=&g.flock.birds[j];
            assert(other->low_height>bird->low_height);
            assert(bird->stage_x-other->stage_x>=MF_RAT_WIDTH ||
                   bird->stage_y-other->stage_y>=MF_RAT_HEIGHT+3);
        }
    }
    enemy_spawn(&g,0,0);
    assert(g.enemies[0].state==MF_ENEMY_ABSENT);

    for(int tick=0;tick<MF_RAT_ENTRY_TICKS;tick++) {
        int x=mf_rat_screen_x(&g.flock.birds[0],g.camera,MF_SCALE);
        rat_flock_step(&g);
        assert(mf_rat_screen_x(&g.flock.birds[0],g.camera,MF_SCALE)<x);
    }
    for(int tick=0;tick<MF_RAT_HOVER_TICKS-1;tick++) {
        rat_flock_step(&g);
        for(int i=0;i<MF_RAT_FIRST_WAVE;i++) {
            const mf_rat_bird *bird=&g.flock.birds[i];
            assert(bird->state==MF_RAT_STAGE && mf_rat_pose(bird)<=MF_RAT_FLAP_B);
            assert(bird->x/MF_SCALE==bird->stage_x);
            assert(mf_rat_screen_x(bird,g.camera+2,MF_SCALE)==bird->stage_x-g.camera-2);
        }
    }
    assert(g.players[0].health==100 && g.flock.sent==MF_RAT_FIRST_WAVE);
    if(kill_one)rat_defeat(&g,&g.flock.birds[0],0);
    int second_age=0,wait_end=0,waited_for_slots=0;
    for(int tick=MF_RAT_ENTRY_TICKS+MF_RAT_HOVER_TICKS-1;tick<700;tick++) {
        mf_rat_flock before=g.flock;
        rat_flock_step(&g);
        assert(occupied_enemy_slots(&g)<=3);
        if(!before.waiting_second && g.flock.waiting_second) {
            assert(g.flock.delay>=MF_RAT_WAVE_GAP &&
                   g.flock.delay<=MF_RAT_WAVE_GAP+MF_RAT_WAVE_JITTER);
            wait_end=tick+1+g.flock.delay;
        }
        if(g.flock.waiting_second && !g.flock.delay && g.flock.sent==MF_RAT_FIRST_WAVE) {
            assert(occupied_enemy_slots(&g)>=2);
            waited_for_slots=1;
        }
        if(!second_age && g.flock.sent==MF_RAT_FLOCK) {
            int fresh=0;
            for(int i=0;i<MF_RAT_CAPACITY;i++) {
                const mf_rat_bird *bird=&g.flock.birds[i];
                if(bird->state==MF_RAT_ENTRY && !bird->age) {
                    int initial_x=342+bird->position*9;
                    assert(mf_rat_screen_x(bird,g.camera,MF_SCALE)==initial_x);
                    assert(mf_rat_screen_x(bird,g.camera-100,MF_SCALE)==initial_x+100);
                    ++fresh;
                }
                if(bird->state==before.birds[i].state && bird->state!=MF_RAT_ABSENT && bird->age)
                    assert(bird->age==before.birds[i].age+1);
            }
            assert(fresh==MF_RAT_SECOND_WAVE && tick+1>=wait_end);
            second_age=tick+1;
        }
    }
    assert(second_age>=MF_RAT_ENTRY_TICKS+MF_RAT_HOVER_TICKS+MF_RAT_DIVE_MIN_TICKS+MF_RAT_WAVE_GAP);
    if(!kill_one)assert(waited_for_slots);
    assert(g.flock.sent==MF_RAT_FLOCK && !occupied_enemy_slots(&g));
    assert(g.flock.kos==kill_one && !g.encounter_kos);
    g.players[0].x=(MF_LAST_CALL_LEFT-1)*MF_SCALE;
    rat_flock_step(&g);
    g.players[0].x=MF_LAST_CALL_LEFT*MF_SCALE;
    rat_flock_step(&g);
    assert(g.flock.sent==MF_RAT_FLOCK && !occupied_enemy_slots(&g));
    assert(mf_encounter_restart(&g) && !g.flock.triggered && !g.flock.sent);
    mf_section_init(&g,MF_SECTION_INTERSECTION);
    assert(g.flock.sent==MF_RAT_FLOCK);
}

static void camera_independence(void)
{
    mf_game fixed, scrolling;
    setup(&fixed);
    rat_flock_step(&fixed);
    scrolling=fixed;
    for(int t=0;t<MF_RAT_TIMEOUT+MF_RAT_ENTRY_TICKS+MF_RAT_HOVER_TICKS+5;++t) {
        /* Compare the same launched actors, independently of wave placement. */
        scrolling.camera=fixed.camera+(t<40?-160:t<80?125:-210);
        for(int i=0;i<MF_RAT_FIRST_WAVE;++i) {
            mf_rat_bird *bird=&scrolling.flock.birds[i];
            mf_rat_bird *reference=&fixed.flock.birds[i];
            int world=bird->x;
            assert(mf_rat_screen_x(bird,scrolling.camera,MF_SCALE)==
                   mf_rat_screen_x(reference,fixed.camera,MF_SCALE)+fixed.camera-scrolling.camera);
            assert(bird->x==world);
            rat_step(&fixed,reference);
            rat_step(&scrolling,bird);
            assert(reference->x==bird->x && reference->height==bird->height &&
                   reference->lane==bird->lane && reference->state==bird->state &&
                   reference->aim_tick==bird->aim_tick && reference->age==bird->age);
        }
        assert(fixed.players[0].health==scrolling.players[0].health);
        assert(rat_variation(&fixed,0)==rat_variation(&scrolling,0));
    }
    assert(!occupied_enemy_slots(&fixed) && !occupied_enemy_slots(&scrolling));
}

static void leaving_storefront(void)
{
    mf_game g;
    setup(&g);
    g.enemies[0].state=MF_ENEMY_IDLE;
    rat_flock_step(&g);
    assert(g.flock.triggered && !g.flock.sent);
    g.players[0].x=MF_LAST_CALL_RIGHT*MF_SCALE;
    rat_flock_step(&g);
    assert(g.flock.sent==MF_RAT_FLOCK && g.enemies[0].state==MF_ENEMY_IDLE);
    g.enemies[0].state=MF_ENEMY_ABSENT;
    g.players[0].x=MF_LAST_CALL_LEFT*MF_SCALE;
    rat_flock_step(&g);
    assert(!occupied_enemy_slots(&g));

    setup(&g);
    rat_flock_step(&g);
    g.players[0].x=MF_LAST_CALL_RIGHT*MF_SCALE;
    rat_flock_step(&g);
    assert(g.flock.sent==MF_RAT_FLOCK && occupied_enemy_slots(&g)==3);
    assert(g.flock.birds[0].age==1);
    mf_section_init(&g,MF_SECTION_GARAGE);
    assert(g.flock.sent==MF_RAT_FLOCK && !occupied_enemy_slots(&g));
}

static void flight(int dodge,int invulnerable)
{
    mf_game g;
    setup(&g);
    mf_player *p=&g.players[0];
    p->invulnerable=invulnerable;
    mf_rat_bird bird;
    rat_enter(&bird,1,1,0,0,0,g.camera);
    while(bird.state!=MF_RAT_SWOOP)rat_step(&g,&bird);
    if(dodge)p->y+=25*MF_SCALE;
    int lowest=bird.height,rose=0;
    for(int i=0;bird.state && i<MF_RAT_TIMEOUT;i++) {
        int before=bird.x,high=bird.height;
        rat_step(&g,&bird);
        int expected=bird.age<=bird.aim_tick?MF_RAT_DIVE_SPEED:
                    bird.age<=bird.aim_tick+MF_RAT_LOW_TICKS?MF_RAT_LOW_SPEED:MF_RAT_EXIT_SPEED;
        assert(before-bird.x==expected);
        if(bird.height<lowest)lowest=bird.height;
        if(bird.height>high)rose=1;
        if(bird.age<=bird.aim_tick/3)assert(p->health==100);
        if(!invulnerable)p->invulnerable=0; /* Exercise the per-bird hit latch. */
    }
    assert(!bird.state && lowest==bird.low_height && rose);
    assert(p->health==(dodge || invulnerable?100:95));
    assert(!g.heavy[0].direction);
}

static void attack_windows(void)
{
    for(int slot=0;slot<MF_RAT_FIRST_WAVE;slot++) {
        mf_game g;
        setup(&g);
        mf_player *p=&g.players[0];
        p->invulnerable=240;
        mf_rat_bird bird;
        rat_enter(&bird,slot,slot,0,0,0,g.camera);
        while(bird.state!=MF_RAT_SWOOP)rat_step(&g,&bird);
        int reaches=0,early=0,plateau=0;
        while(bird.state==MF_RAT_SWOOP && bird.age<bird.aim_tick+MF_RAT_LOW_TICKS) {
            rat_step(&g,&bird);
            p->facing=bird.x>=p->x?1:-1;
            p->attack=6;
            if(mf_boxes_overlap(mf_player_attackbox(p),rat_hurtbox(&bird))) {
                ++reaches;
                early|=bird.age<bird.aim_tick;
            }
            if(bird.age>bird.aim_tick) {
                assert(bird.height==bird.low_height);
                ++plateau;
            }
        }
        assert(early && reaches>=8 && plateau==MF_RAT_LOW_TICKS);
    }
}

static void weapons(void)
{
    for(int attack=0;attack<4;attack++)for(int facing=-1;facing<=1;facing+=2) {
        mf_game g;
        setup(&g);
        mf_player *p=&g.players[0];
        p->facing=facing;
        mf_rat_bird *bird=&g.flock.birds[0];
        *bird=(mf_rat_bird){.state=MF_RAT_SWOOP,.x=p->x+35*MF_SCALE*facing,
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
    assert(g.flock.sent==MF_RAT_FIRST_WAVE);
    mf_game_step(&g,0,MF_START);
    for(int i=0;i<90;i++)mf_game_step(&g,0,0);
    assert(g.paused && !g.flock.birds[0].age && g.flock.sent==MF_RAT_FIRST_WAVE);
    g.bruce.active=1;
    rat_flock_step(&g);
    assert(!g.flock.birds[0].state && g.flock.sent==MF_RAT_FIRST_WAVE);
    assert(sizeof(mf_rat_flock)==104);
}

int main(void)
{
    crossing();
    camera_independence();
    scheduling(0,0);
    scheduling(1,1);
    leaving_storefront();
    flight(0,0);
    flight(1,0);
    flight(0,200);
    attack_windows();
    weapons();
    pause_and_bruce();
    puts("PASS Rat-Birds: camera-independent flight, storefront entry and exit, 3+2 waves, cap, windup, speed, heights, targeting, dodge, all weapons, quotas, pause and restart");
}
