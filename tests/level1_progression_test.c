#include <assert.h>
#include <stdio.h>
#include "../src/game.c"
#include "dev_stage_skip.h"

static void tick(mf_game *g, unsigned p1, unsigned p2, unsigned connected)
{
    const unsigned held[]={p1,p2}, pressed[]={0,0};
    int camera=g->camera, floor=g->camera_floor;
    mf_game_step_inputs(g,held,pressed,connected);
    if(!g->bruce.active) {
        assert(abs_i(g->camera-camera)<=MF_WORLD_CAMERA_STEP);
        assert(g->camera_floor>=floor && g->camera>=g->camera_floor);
    }
    if(encounter_locked(g)) {
        const mf_encounter_definition *e=encounter(g);
        assert(g->camera<=mf_encounter_camera_cap(e));
        for(int i=0;i<MF_PLAYERS;i++)
            if(living(&g->players[i]))assert(g->players[i].x<=e->player_limit*256);
    }
}

static void wait_for_spawn(mf_game *g, int coop)
{
    for(int t=0;t<180 && !live_enemies(g);t++)
        tick(g,MF_RIGHT,coop?MF_RIGHT:0,coop?3:1);
    assert(live_enemies(g)>0);
}

static void complete_street(int coop)
{
    static const int quotas[2][4]={{6,7,7,6},{10,12,12,10}};
    mf_game g;
    mf_game_init(&g);
    g.started=1;
    g.god_mode=1;
    if(coop)recover_player(&g,1,1);
    for(unsigned index=0;index<MF_ENCOUNTER_COUNT;index++) {
        const mf_encounter_definition *e=encounter(&g);
        assert(g.encounter_index==index && mf_encounter_quota(&g)==quotas[coop][index]);
        assert(!g.encounter_kos && !mf_encounter_go(&g));
        for(int t=0;t<2100 && g.players[0].x<e->player_limit*256;t++) {
            tick(&g,MF_RIGHT,coop?MF_RIGHT:0,coop?3:1);
            assert(mf_enemy_count(&g)<=mf_enemy_limit(&g));
        }
        assert(g.players[0].x==e->player_limit*256);
        assert(g.camera==mf_encounter_camera_cap(e));
        assert(g.players[0].x/256-g.camera==MF_ENCOUNTER_SCREEN_RIGHT);
        if(e->dependencies&MF_ENCOUNTER_WAIT_VEHICLE)assert(g.vehicle_tick>0);
        for(int credit=1;credit<=quotas[coop][index];credit++) {
            wait_for_spawn(&g,coop);
            int slot=0;
            while(!g.enemies[slot].hp)++slot;
            mf_enemy *victim=&g.enemies[slot];
            assert(victim->x<=e->player_limit*256);
            victim->hp=1;
            if(credit==1) {
                mf_player *p=&g.players[0];
                p->facing=-1;
                p->attack=6;
                p->hit_mask=0;
                victim->x=p->x-30*256;
                victim->y=p->y;
                victim->grace=0;
                player_hits(&g,p);
                p->attack=0;
            }else fire_damage(&g,victim,credit&1,coop?1:0);
            assert(victim->state==MF_ENEMY_DYING && g.encounter_kos==credit);
            int score=g.score, total=g.stage_kills;
            fire_damage(&g,victim,1,0);
            assert(g.score==score && g.stage_kills==total && g.encounter_kos==credit);
        }
        assert(!mf_encounter_go(&g));
        unsigned rng=g.spawn_rng;
        for(int t=0;t<VEHICLE_END+60 && !mf_encounter_go(&g);t++) {
            tick(&g,MF_RIGHT,coop?MF_RIGHT:0,coop?3:1);
            assert(g.spawn_rng==rng && g.encounter_index==index);
        }
        assert(!mf_enemy_count(&g) && mf_encounter_go(&g));
        if(index+1<MF_ENCOUNTER_COUNT) {
            for(int t=0;t<400 && g.encounter_index==index;t++)
                tick(&g,MF_RIGHT,coop?MF_RIGHT:0,coop?3:1);
            assert(g.encounter_index==index+1 && !mf_encounter_go(&g));
        }
    }
    assert(g.stage_kills==(coop?44:26) && g.stage==MF_STAGE_LEVEL1);
    for(int t=0;t<400 && !mf_bruce_approach(&g.bruce,&g);t++)
        tick(&g,MF_RIGHT,coop?MF_RIGHT:0,coop?3:1);
    assert(g.bruce.approach && !mf_encounter_go(&g));
    g.bruce.ready=1;g.street_spawns_suspended=1;
    tick(&g,0,0,coop?3:1);
    assert(g.bruce.active && g.bruce.health==MF_BRUCE_MAX_HP && !mf_encounter_go(&g));
    assert(g.events&MF_BRUCE_ENTRANCE_JUMP);
    for(int i=0;i<=coop;i++)assert(g.players[i].x>=MF_BRUCE_ARENA_REAR*256);
    int reveal_camera=g.camera;
    assert(reveal_camera>=MF_BRUCE_REVEAL_CAMERA);
    assert(g.bruce.start_x==3244*256 && g.bruce.land_x==3040*256);
    for(int t=1;t<=48;t++) {
        tick(&g,MF_LEFT,coop?MF_LEFT:0,coop?3:1);
        assert(g.bruce.x==3244*256+(3040-3244)*256*t/48);
        assert(g.bruce.height==4*78*t*(48-t)/(48*48));
        assert(!(g.events&MF_BRUCE_ENTRANCE_JUMP));
        if(t<48)assert(g.camera==reveal_camera && g.bruce.state==MF_BRUCE_ENTRANCE);
        else assert(g.bruce.state==MF_BRUCE_ENTRANCE_IMPACT && (g.events&MF_BRUCE_SFX_LAND));
    }
    for(int t=0;t<360;t++) {
        tick(&g,MF_LEFT,coop?MF_LEFT:0,coop?3:1);
        assert(g.camera>=2840);
    }
    assert(g.camera==2840);
    g.bruce.state=MF_BRUCE_READY;
    mf_bruce_receive(&g.bruce,MF_BRUCE_MAX_HP,0,1);
    for(int t=0;t<120;t++)tick(&g,0,0,coop?3:1);
    assert(g.bruce.state==MF_BRUCE_DEFEATED && g.stage_kills==(coop?44:26));
    assert(g.stage==MF_STAGE_LEVEL1);
}

static void check_menu_and_population(void)
{
    static const unsigned rows[]={0,0,1,2,2,3,3,3};
    mf_game g;
    mf_game_init(&g);
    for(int section=0;section<MF_SECTION_COUNT;section++) {
        mf_section_init(&g,(mf_section)section);
#if MF_MEGA_ARCADE
        if(section==MF_SECTION_ARCADE) {
            assert(g.victory_state==MF_VICTORY_LOAD_ARCADE && !g.in_arcade);
            assert(!mf_encounter_restart(&g));
            continue;
        }
#endif
        assert(g.encounter_index==rows[section]);
        assert(g.encounter_kos==(section>=MF_SECTION_BRUCE?6:0));
        assert((section>=MF_SECTION_BRUCE)==g.encounter_cleared);
        if(section<MF_SECTION_BRUCE) {
            assert(g.camera<=mf_encounter_camera_cap(encounter(&g)));
            assert(g.players[0].x<=encounter(&g)->player_limit*256);
            unsigned index=g.encounter_index;
            g.encounter_kos=2;
            assert(mf_encounter_restart(&g));
            assert(g.encounter_index==index && !g.encounter_kos && !g.encounter_cleared);
            assert(g.players[0].x==encounter(&g)->restart_x*256);
            assert(g.camera_floor==mf_world_checkpoint(g.camera));
        }else assert(!mf_encounter_restart(&g));
    }

    mf_section_init(&g,MF_SECTION_INTERSECTION);
    g.spawn_wait=1000;
    g.encounter_kos=2;
    for(int t=0;t<420;t++)tick(&g,MF_LEFT,0,1);
    assert(g.camera==1280 && g.camera_floor==1280 && g.players[0].x==1306*256);
    assert(g.encounter_index==1 && g.encounter_kos==2);

    mf_section_init(&g,MF_SECTION_VEHICLE);
    int camera=g.camera;
    g.encounter_kos=mf_encounter_quota(&g);
    tick(&g,0,0,1);
    assert(g.vehicle_tick==1 && (g.events&MF_VEHICLE_WARNING) && !mf_encounter_go(&g));
    assert(g.camera==camera);
    g.vehicle_tick=VEHICLE_END;
    tick(&g,0,0,1);
    assert(mf_encounter_go(&g));

    mf_section_init(&g,MF_SECTION_VEHICLE);
    tick(&g,0,0,1);
    g.vehicle_tick=vehicle_passes[0].start;
    g.enemies[0]=(mf_enemy){.x=g.players[0].x,.y=214*256,.hp=6,.state=MF_ENEMY_IDLE,.target=-1};
    while(g.enemies[0].hp>0 && g.vehicle_tick<vehicle_passes[0].start+vehicle_passes[0].duration)
        vehicle_step(&g);
    assert(g.enemies[0].state==MF_ENEMY_DYING && !g.encounter_kos && !g.stage_kills && !g.score);

    mf_section_init(&g,MF_SECTION_OPENING);
    mf_game_step_coop(&g,(unsigned[2]){0,0},(unsigned[2]){0,MF_START});
    assert(g.players[1].active && mf_enemy_limit(&g)==3);
    for(int i=0;i<MF_ENEMIES;i++)
        g.enemies[i]=(mf_enemy){.x=(110+i*60)*256,.y=169*256,.hp=6,.state=MF_ENEMY_IDLE,.target=-1};
    g.encounter_kos=2;
    tick(&g,0,0,1);
    assert(!g.players[1].active && live_enemies(&g)==2 && g.encounter_kos==2);
    mf_game_step_coop(&g,(unsigned[2]){0,0},(unsigned[2]){0,MF_START});
    assert(g.players[1].active && g.encounter_kos==2);
    g.players[1].health=0;g.players[1].defeated=1;
    tick(&g,0,0,3);
    assert(g.players[1].health==100 && g.encounter_kos==2);

    unsigned pressed[2]={MF_X,0};
    mf_dev_stage_skip(&g,pressed);
    assert(g.stage==MF_STAGE_LEVEL1);
    g.paused=1;
    mf_game saved=g;
    tick(&g,0,0,3);
    assert(g.ticks==saved.ticks && g.camera==saved.camera && g.encounter_kos==saved.encounter_kos);
    mf_dev_stage_skip(&g,pressed);
    assert(g.stage==MF_STAGE_LEVEL2_ENTRY && !g.paused && !mf_encounter_go(&g));
    tick(&g,MF_RIGHT,MF_RIGHT,3);
    assert(g.stage==MF_STAGE_LEVEL2_ENTRY && g.encounter_kos==2);
}

static void check_empty_gate_spawn(void)
{
    mf_game g;
    mf_game_init(&g);
    g.started=1;
    recover_player(&g,1,1);
    for(unsigned i=0;i<MF_ENCOUNTER_COUNT;i++) {
        g.encounter_index=i;
        const mf_encounter_definition *e=encounter(&g);
        g.camera=mf_encounter_camera_cap(e);
        g.camera_floor=mf_world_checkpoint(g.camera);
        for(int x=g.camera+26;x<=e->player_limit;x+=13)
            for(int y=x;y<=e->player_limit;y+=13)
                for(int lane=168;lane<=229;lane+=15) {
                    g.players[0].x=x*256;g.players[1].x=y*256;
                    g.players[0].y=lane*256;g.players[1].y=(397-lane)*256;
                    g.enemies[0]=(mf_enemy){0};
                    g.spawn_wait=0;
                    stage_spawns(&g);
                    assert(live_enemies(&g)==1 && g.enemies[0].x<=e->player_limit*256);
                }
    }
}

static void check_reveal_interlock(void)
{
    mf_game g;
    mf_game_init(&g);
    mf_section_init(&g,MF_SECTION_GARAGE);
    assert(mf_encounter_camera_cap(encounter(&g))==2616 && encounter(&g)->player_limit==2910 &&
           encounter(&g)->restart_x==2640 && mf_encounter_quota(&g)==6);
    mf_section_init(&g,MF_SECTION_BRUCE);
    assert(g.camera==2860 && g.players[0].x==3002*256 && g.encounter_kos==6);
    assert(mf_bruce_approach(&g.bruce,&g));
    --g.camera;
    assert(!mf_bruce_approach(&g.bruce,&g));
    ++g.camera;
    g.players[0].x-=256;
    assert(!mf_bruce_approach(&g.bruce,&g));
    g.players[0].x+=256;
    g.encounter_cleared=0;
    assert(!mf_bruce_approach(&g.bruce,&g));
    g.bruce.ready=1;
    mf_bruce_step(&g.bruce,&g);
    assert(!g.bruce.active);
    g.encounter_cleared=1;
    g.encounter_kos=5;
    assert(!mf_bruce_approach(&g.bruce,&g));
    g.encounter_kos=6;
    --g.encounter_index;
    assert(!mf_bruce_approach(&g.bruce,&g));
    ++g.encounter_index;
    g.enemies[0].state=MF_ENEMY_DYING;
    assert(!mf_bruce_approach(&g.bruce,&g));
    g.enemies[0].state=MF_ENEMY_ABSENT;
    recover_player(&g,1,1);
    g.players[1].x=(MF_BRUCE_ARENA_REAR-1)*256;
    assert(!mf_bruce_approach(&g.bruce,&g));
    ++g.players[1].x;
    assert(!mf_bruce_approach(&g.bruce,&g));
    g.players[1].x=MF_BRUCE_ARENA_REAR*256;
    assert(mf_bruce_approach(&g.bruce,&g));
}

static void check_arena_combat(void)
{
    mf_game g;
    mf_game_init(&g);
    mf_section_init(&g,MF_SECTION_BRUCE);
    recover_player(&g,1,1);
    g.bruce.ready=1;
    mf_bruce_step(&g.bruce,&g);
    assert(g.bruce.active);
    for(int dir=-1;dir<=1;dir+=2) {
        g.bruce.state=MF_BRUCE_CHARGE;
        g.bruce.timer=27;
        g.bruce.facing=dir;
        g.bruce.x=(dir<0?MF_BRUCE_ARENA_REAR+40:MF_BRUCE_ARENA_FRONT-40)*256;
        int start=g.bruce.x;
        for(int t=0;t<80 && g.bruce.state!=MF_BRUCE_READY;t++) {
            mf_bruce_step(&g.bruce,&g);
            assert(g.bruce.x>=MF_BRUCE_ARENA_REAR*256 && g.bruce.x<=MF_BRUCE_ARENA_FRONT*256);
        }
        assert(g.bruce.state==MF_BRUCE_READY && (g.bruce.x-start)*dir>0);
    }
    g.bruce.x=2940*256;g.bruce.y=203*256;
    g.bruce.cooldown=0;g.bruce.attack_cycle=2;
    g.players[0].x=3025*256;g.players[0].y=183*256;
    g.players[1].x=3065*256;g.players[1].y=203*256;
    mf_bruce_step(&g.bruce,&g);
    assert(g.bruce.state==MF_BRUCE_SLAM && g.bruce.land_x==g.players[0].x && g.bruce.slam_land_y==183*256);
    int peaked=0;
    for(int t=0;t<75;t++) {
        mf_bruce_step(&g.bruce,&g);
        assert(g.bruce.x>=MF_BRUCE_ARENA_REAR*256 && g.bruce.x<=MF_BRUCE_ARENA_FRONT*256);
        assert(g.bruce.y>=mf_world_rear_y(g.bruce.x));
        if(g.bruce.height==55)peaked=1;
    }
    assert(peaked && !g.bruce.height && g.bruce.state==MF_BRUCE_READY);
    g.bruce.x=2940*256;g.bruce.target=-1;g.bruce.cooldown=60;
    g.players[0].x=3110*256;
    g.players[1].x=2880*256;
    mf_bruce_step(&g.bruce,&g);
    assert(g.bruce.target==1 && g.bruce.x<2940*256 && g.bruce.facing==-1);
}

static void check_arena_edge(int coop,mf_section section)
{
    mf_game g;
    mf_game_init(&g);
    if(coop)recover_player(&g,1,1);
    mf_section_init(&g,section);
    g.god_mode=1;
    g.bruce.ready=1;
    assert(MF_BRUCE_ARENA_REAR==2866 && MF_BRUCE_ARENA_FRONT==3174);
    for(int t=0;t<440;t++)tick(&g,MF_RIGHT,coop?MF_RIGHT:0,coop?3:1);
    assert(g.camera==2880);
    for(int i=0;i<=coop;i++) {
        assert(g.players[i].x==MF_BRUCE_ARENA_FRONT*256);
        assert(g.players[i].x/256-g.camera==294);
        g.players[i].hurt=3;
        g.players[i].knockback=1800;
    }
    tick(&g,MF_RIGHT,coop?MF_RIGHT:0,coop?3:1);
    for(int i=0;i<=coop;i++)assert(g.players[i].x==MF_BRUCE_ARENA_FRONT*256);
}

static void check_variable_depth(int coop)
{
    mf_game g;
    mf_game_init(&g);
    mf_section_init(&g,MF_SECTION_DOWNHILL);
    g.camera=2280;
    g.camera_floor=mf_world_checkpoint(g.camera);
    g.encounter_kos=7;g.encounter_cleared=1;
    g.vehicle_tick=VEHICLE_END+1;
    g.players[0].x=2380*256;g.players[0].y=MF_ROAD_BACK*256;
    if(coop) {
        recover_player(&g,1,1);
        g.players[1].x=2340*256;g.players[1].y=MF_ROAD_BACK*256;
    }
    assert(mf_world_rear_y(2399*256)==168*256);
    assert(mf_world_rear_y(2440*256)==171*256);
    assert(mf_world_rear_y(2520*256)==178*256+128);
    assert(mf_world_rear_y(3002*256)==183*256);
    int airborne=0,landed=0;
    for(int t=0;t<180;t++) {
        const unsigned move=MF_RIGHT|(t<75?MF_UP:0);
        const unsigned held[]={move,coop?move:0};
        const unsigned pressed[]={t==55?MF_B:0,0};
        int prev_x=g.players[0].x,prev_y=g.players[0].y;
        mf_game_step_inputs(&g,held,pressed,coop?3:1);
        assert(g.players[0].x>prev_x);
        assert(g.players[0].y-prev_y<256);
        for(int i=0;i<=coop;i++) {
            assert(g.players[i].y>=mf_world_rear_y(g.players[i].x));
            assert(g.players[i].y<=MF_ROAD_FRONT*256);
        }
        if(g.players[0].height)airborne=1;
        if(airborne && !g.players[0].height)landed=1;
    }
    assert(landed && g.players[0].x>2560*256 && g.players[0].y==183*256);

    mf_section_init(&g,MF_SECTION_DOWNHILL);
    g.encounter_cleared=1;g.camera=2370;g.vehicle_tick=VEHICLE_END+1;
    g.players[0].x=2479*256;g.players[0].y=mf_world_rear_y(g.players[0].x);
    g.players[0].hurt=2;g.players[0].knockback=650;
    int previous=g.players[0].y;
    tick(&g,0,0,1);
    assert(g.players[0].y==mf_world_rear_y(g.players[0].x) && g.players[0].y>previous);

    for(int section=MF_SECTION_GARAGE;section<MF_SECTION_COUNT;section++) {
        mf_section_init(&g,(mf_section)section);
        assert(g.players[0].y>=mf_world_rear_y(g.players[0].x));
    }
    mf_section_init(&g,MF_SECTION_GARAGE);
    assert(mf_encounter_restart(&g) && g.players[0].y>=183*256);
    g.players[0].y=183*256;
    recover_player(&g,1,1);
    assert(g.players[1].y>=mf_world_rear_y(g.players[1].x));
    g.spawn_wait=0;
    stage_spawns(&g);
    assert(live_enemies(&g)>0 && g.enemies[0].y>=mf_world_rear_y(g.enemies[0].x));

    for(int ricky=0;ricky<=1;ricky++) {
        mf_enemy *e=&g.enemies[0];
        *e=(mf_enemy){.x=2700*256,.y=183*256,.hp=6,.state=MF_ENEMY_IDLE,.target=-1};
        g.enemy_class[0]=ricky?MF_ENEMY_RICKY:MF_ENEMY_CORPORATE_PUNK;
        g.players[0].x=2785*256;g.players[1].x=2795*256;
        g.players[0].y=g.players[1].y=183*256;
        g.god_mode=1;g.spawn_wait=1000;g.camera=2540;
        int engaged=0;
        for(int t=0;t<160;t++) {
            tick(&g,0,0,3);
            assert(e->y>=mf_world_rear_y(e->x) && e->y<=MF_ROAD_FRONT*256);
            if(e->state==MF_ENEMY_ACTIVE)engaged=1;
        }
        assert(engaged);
    }
}

static void check_camera_walls(void)
{
    static const int caps[]={985,1625,2265,2616};
    for(unsigned i=0;i<MF_ENCOUNTER_COUNT;i++) {
        mf_game g;
        mf_game_init(&g);
        g.started=1;
        g.encounter_index=i;
        g.camera=caps[i];
        g.camera_floor=mf_world_checkpoint(g.camera);
        g.vehicle_tick=VEHICLE_END+1;
        g.spawn_wait=1;
        recover_player(&g,1,1);
        assert(mf_encounter_camera_cap(encounter(&g))==caps[i]);
        int left=(caps[i]+26)*256, right=(caps[i]+294)*256;
        g.players[0].x=left;
        g.players[1].x=right;
        for(int k=0;k<MF_PLAYERS;k++) {
            g.players[k].y=200*256;
            g.players[k].hurt=3;
            g.players[k].knockback=k?1800:-1800;
        }
        /* Ground knockback and held directions cannot cross either edge. */
        for(int t=0;t<8;t++) {
            tick(&g,MF_LEFT,MF_RIGHT,3);
            assert(g.players[0].x==left && g.players[1].x==right);
            for(int k=0;k<MF_ENEMIES;k++)
                if(g.enemies[k].hp)assert(g.enemies[k].x>=left && g.enemies[k].x<=right);
        }
        assert(live_enemies(&g)>0);
    }
}

static void check_lethal_victory_cue(void)
{
    mf_game g;
    mf_game_init(&g);
    mf_section_init(&g,MF_SECTION_BRUCE);
    mf_player *p=&g.players[0];
    p->attack=6;p->facing=1;p->y=203*256;
    g.bruce=(mf_bruce){.active=1,.ready=1,.health=1,.state=MF_BRUCE_READY,
                       .x=p->x+30*256,.y=p->y};

    tick(&g,0,0,1);
    assert(!g.bruce.health && (g.events&MF_BRUCE_SFX_DEATH));
    assert(!(g.events&MF_BRUCE_VICTORY_MUSIC));
    int t=0;
    for(;t<20 && g.victory_state!=MF_VICTORY_HOLD;t++) {
        tick(&g,0,0,1);
        assert(!(g.events&MF_BRUCE_SFX_DEATH));
    }
    assert(t>1 && g.victory_state==MF_VICTORY_HOLD && (g.events&MF_BRUCE_VICTORY_MUSIC));
}

static void check_victory(unsigned survivors,int x0,int x1,int y0,int y1)
{
    mf_game g;
    mf_game_init(&g);
    mf_section_init(&g,MF_SECTION_BRUCE);
    g.players[0].active=!!(survivors&1);
    g.players[1].active=!!(survivors&2);
    g.players[0].health=43;
    g.players[1].health=57;
    g.players[0].x=x0*256;
    g.players[1].x=x1*256;
    g.players[0].y=y0*256;
    g.players[1].y=y1*256;
    g.players[0].height=128;g.players[0].vz=1000;
    for(int i=0;i<MF_PLAYERS;i++) {
        g.players[i].attack=5;g.players[i].hurt=20;g.players[i].knockback=900;
    }
    g.score=1234;g.stage_kills=26;g.spawn_wait=1;
    g.bruce=(mf_bruce){.active=1,.ready=1,.health=1,.state=MF_BRUCE_READY,
                      .x=2980*256,.y=203*256};
    mf_bruce_receive(&g.bruce,1,0,1);
    assert(!g.bruce.health);
    int starts=0;
    for(int t=0;g.victory_state!=MF_VICTORY_HOLD && t<30;t++) {
        tick(&g,MF_LEFT|MF_A,MF_RIGHT|MF_B,survivors);
        assert(g.victory_state==MF_VICTORY_DEFEAT || g.victory_state==MF_VICTORY_HOLD);
        if(g.events&MF_BRUCE_VICTORY_MUSIC)++starts;
    }
    assert(starts==1 && g.bruce.state==MF_BRUCE_DEFEATED && !g.victory_tick);
    const unsigned manual[]={MF_LEFT|MF_A|MF_B,MF_LEFT|MF_A|MF_B};
    int x[]={g.players[0].x,g.players[1].x};
    for(int t=1;t<=MF_VICTORY_HOLD_TICKS;t++) {
#if MF_BRUCE_VICTORY_CHUG
        /* No amount of elapsed gameplay time can release this hold. */
        assert(g.victory_state==MF_VICTORY_HOLD);
        if(t==MF_VICTORY_HOLD_TICKS)g.victory_audio_done=1;
#endif
        mf_game_step_inputs(&g,manual,manual,1); /* Unplugging P2 preserves the cast. */
        assert(!(g.events&MF_BRUCE_VICTORY_MUSIC));
        assert(g.victory_state==(t<MF_VICTORY_HOLD_TICKS?MF_VICTORY_HOLD:MF_VICTORY_WALK));
        for(int i=0;i<MF_PLAYERS;i++)if(survivors&(1u<<i)) {
            const mf_player *p=&g.players[i];
            assert(p->active && p->x==x[i] && p->facing==1 && !p->moving);
            assert(!p->attack && !p->hurt && !p->knockback && !p->torch);
        }
    }
    assert(!g.players[0].active || !g.players[0].height);
    const unsigned pause[]={MF_START,0};
    int fade_ticks=0, diagonal[2]={0}, horizontal[2]={0};
#if MF_MEGA_ARCADE
    const int black=MF_VICTORY_LOAD_ARCADE;
#else
    const int black=MF_VICTORY_INTERIOR;
#endif
    for(int t=0;t<420 && g.victory_state!=black;t++) {
        int camera=g.camera;
        int y[]={g.players[0].y,g.players[1].y};
        mf_game_step_inputs(&g,manual,manual,survivors);
        assert(abs_i(g.camera-camera)<=MF_WORLD_CAMERA_STEP && g.stage==MF_STAGE_LEVEL1);
        assert(!(g.events&MF_BRUCE_VICTORY_MUSIC));
        for(int i=0;i<MF_PLAYERS;i++)if(survivors&(1u<<i)) {
            assert(abs_i(g.players[i].x-x[i])<=MF_VICTORY_WALK_SPEED);
            int rear=mf_world_rear_y(g.players[i].x);
            assert(g.players[i].x<=MF_WORLD_RIGHT*256 && g.players[i].y>=rear);
            assert(g.players[i].y<=y[i]);
            if(g.players[i].x!=x[i]) {
                if(g.players[i].y<y[i])diagonal[i]=1;
                if(g.players[i].y==rear && y[i]==rear)horizontal[i]=1;
            }
            assert(!g.players[i].attack && !g.players[i].height);
            x[i]=g.players[i].x;
        }
        if(survivors==3) {
            int gap=abs_i(g.players[0].x-g.players[1].x);
            int initial_gap=abs_i(x0-x1)*256;
            int spacing=MF_VICTORY_COOP_SPACING*256;
            assert(gap>=(initial_gap<spacing?initial_gap:spacing));
        }
        if(g.victory_state==MF_VICTORY_FADE) {
            assert(g.victory_tick==fade_ticks++);
            if(fade_ticks==1) {
                mf_game_step_inputs(&g,manual,pause,3);
                assert(g.paused && !g.victory_tick);
                mf_game_step_inputs(&g,manual,manual,3);
                assert(g.paused && !g.victory_tick && g.victory_state==MF_VICTORY_FADE);
                mf_game_step_inputs(&g,manual,pause,3);
                assert(!g.paused && g.victory_tick==fade_ticks++);
                for(int i=0;i<MF_PLAYERS;i++)x[i]=g.players[i].x;
            }
        }
    }
    assert(fade_ticks==MF_VICTORY_FADE_TICKS && g.victory_state==black);
    assert(!mf_enemy_count(&g) && g.spawn_wait==1);
    for(int i=0;i<MF_PLAYERS;i++)if(survivors&(1u<<i)) {
        int expected=MF_VICTORY_TARGET_X;
        if(survivors==3)expected+=((i==0)==(x0>x1)?1:-1)*MF_VICTORY_COOP_SPACING/2;
        assert(g.players[i].x==expected*256 && g.players[i].y==mf_world_rear_y(expected*256));
        assert(horizontal[i]);
        assert(diagonal[i]==((i==0?y0:y1)>183));
    }
    unsigned skip[]={MF_X,0};
    mf_dev_stage_skip(&g,skip);
    assert(g.stage==MF_STAGE_LEVEL1);
    mf_game_step_inputs(&g,manual,manual,3);
    assert(g.victory_state==black && !g.events);
    assert(g.score==1234 && g.stage_kills==26 && g.players[0].health==43 && g.players[1].health==57);
    assert((unsigned)(g.players[0].active+2*g.players[1].active)==survivors);
    assert(mf_section_current(&g,MF_SECTION_GARAGE)==MF_SECTION_BRUCE);
#if MF_MEGA_ARCADE
    int fuel=g.fuel[0].amount;
    mf_game_enter_arcade(&g);
    assert(g.victory_tick==MF_VICTORY_FADE_TICKS-1 && !g.camera && !g.camera_floor);
    assert(g.in_arcade && !g.bruce.active && !g.vehicle_dir && !encounter_locked(&g));
    assert(mf_section_current(&g,MF_SECTION_GARAGE)==MF_SECTION_ARCADE);
    for(int i=0;i<MF_PLAYERS;i++)if(survivors&(1u<<i)) {
        int expected=MF_ARCADE_ENTRY_X;
        if(survivors==3)expected+=(i==g.victory_right_player?1:-1)*MF_ARCADE_ENTRY_SPACING/2;
        assert(g.players[i].x==expected*256 && g.players[i].y==MF_ARCADE_ENTRY_Y*256);
    }
    for(int t=0;t<MF_VICTORY_FADE_TICKS-1;t++)
        mf_game_step_inputs(&g,manual,manual,survivors);
    assert(!g.victory_state && !g.paused && g.score==1234 && g.fuel[0].amount==fuel);
    assert(g.players[0].health==43 && g.players[1].health==57 && g.stage_kills==26);
    assert((unsigned)(g.players[0].active+2*g.players[1].active)==survivors);
#endif
    mf_game_step_inputs(&g,manual,pause,3);
    assert(g.paused);
    mf_dev_stage_skip(&g,skip);
    assert(g.stage==MF_STAGE_LEVEL2_ENTRY);
    mf_section_init(&g,MF_SECTION_BRUCE);
    assert(!g.victory_state && !g.victory_tick && !g.bruce.active);
    mf_section_init(&g,MF_SECTION_APRON);
    tick(&g,0,0,3);
    assert(!g.victory_state);
}

#if MF_MEGA_ARCADE
static void explore_arcade(void)
{
    mf_game g;
    mf_game_init(&g);
    mf_section_init(&g,MF_SECTION_ARCADE);
    mf_game_enter_arcade(&g);
    for(int t=0;t<MF_VICTORY_FADE_TICKS;t++)tick(&g,0,0,1);

    for(int t=0;t<MF_ARCADE_WIDTH;t++) {
        int previous=g.camera;
        tick(&g,MF_RIGHT,0,1);
        assert(g.camera>=previous && g.camera-previous<=4);
    }
    assert(g.players[0].x==MF_ARCADE_RIGHT*256 && g.camera==MF_ARCADE_CAMERA_MAX);
    unsigned idle[]={0,0},join[]={0,MF_START},jump[]={MF_B,0};
    mf_game_step_inputs(&g,idle,join,3);
    assert(g.players[1].active && g.players[1].x<=MF_ARCADE_RIGHT*256);
    assert(g.players[1].y>=mf_arcade_rear(g.players[1].x/256)*256);
    mf_game_step_inputs(&g,idle,jump,3);
    assert(g.players[0].height>0 && (g.events&MF_JUMP_SOUND));
    for(int t=0;t<500;t++) {
        tick(&g,MF_LEFT,0,3);
        assert(abs_i(g.players[0].x-g.players[1].x)<=MF_WORLD_PAIR_SPAN*256);
    }
    for(int t=0;t<MF_ARCADE_WIDTH;t++)tick(&g,MF_LEFT|MF_DOWN,MF_LEFT|MF_DOWN,3);
    assert(!g.camera && !g.camera_floor && g.players[0].x==MF_ARCADE_LEFT*256);

    g.camera=250;
    g.players[0].x=450*256;
    g.players[0].y=185*256;
    for(int t=0;t<70;t++)tick(&g,MF_UP,0,1);
    assert(g.players[0].y==151*256);
    for(int t=0;t<45;t++)tick(&g,MF_RIGHT,0,1);
    assert(g.players[0].x/256==477);
    for(int t=0;t<50;t++)tick(&g,MF_RIGHT|MF_DOWN,0,1);
    assert(g.players[0].x/256>478);
    for(int t=0;t<100;t++)tick(&g,MF_DOWN,0,1);
    assert(g.players[0].y==MF_ARCADE_FRONT*256);
    assert(!live_enemies(&g) && !g.bruce.active && !g.vehicle_dir);
    assert(!mf_encounter_restart(&g));
    mf_section_init(&g,MF_SECTION_ARCADE);
    assert(!g.in_arcade && g.victory_state==MF_VICTORY_LOAD_ARCADE);
    mf_section_init(&g,MF_SECTION_OPENING);
    assert(!g.in_arcade && !g.victory_state && encounter_locked(&g));
}
#endif

static void check_drop_in_quotas(void)
{
    static const mf_section starts[]={MF_SECTION_OPENING,MF_SECTION_INTERSECTION,
                                      MF_SECTION_DOWNHILL,MF_SECTION_GARAGE};
    const unsigned idle[]={0,0}, join[]={0,MF_START};
    for(unsigned i=0;i<MF_ENCOUNTER_COUNT;i++) {
        mf_game g;
        mf_game_init(&g);
        mf_section_init(&g,starts[i]);
        const mf_encounter_definition *e=encounter(&g);
        assert(g.encounter_index==i && mf_encounter_quota(&g)==e->solo_quota);
        g.vehicle_tick=VEHICLE_END+1;
        g.spawn_wait=500;
        g.encounter_kos=e->solo_quota-2;
        int earned=g.encounter_kos;
        unsigned seed=g.spawn_rng;
        mf_game_step_inputs(&g,idle,join,3);
        assert(g.players[1].active && mf_enemy_limit(&g)==3);
        assert(g.encounter_kos==earned && mf_encounter_quota(&g)==e->coop_quota);
        assert(!mf_encounter_go(&g) && g.spawn_rng==seed && g.spawn_wait==499);
        g.players[1].health=0;
        g.players[1].defeated=4;
        mf_game_step_inputs(&g,idle,idle,3);
        assert(mf_encounter_quota(&g)==e->coop_quota);
        mf_game_step_inputs(&g,idle,idle,1);
        assert(!g.players[1].active && mf_enemy_limit(&g)==2);
        assert(g.encounter_kos==earned && mf_encounter_quota(&g)==e->coop_quota);
        assert(mf_encounter_restart(&g));
        assert(!g.encounter_kos && mf_encounter_quota(&g)==e->solo_quota);

        /* Join on the tick that otherwise awards GO after the last solo KO. */
        g.vehicle_tick=VEHICLE_END+1;
        g.encounter_kos=e->solo_quota;
        mf_game_step_inputs(&g,idle,join,3);
        assert(g.encounter_kos==e->solo_quota && mf_encounter_quota(&g)==e->coop_quota);
        assert(!mf_encounter_go(&g));
        assert(mf_encounter_restart(&g));
        assert(!g.encounter_kos && mf_encounter_quota(&g)==e->coop_quota);

        mf_section_init(&g,MF_SECTION_BRUCE);
        assert(g.players[1].active && g.encounter_cleared && mf_encounter_garage_cleared(&g));
        assert(g.encounter_kos==10 && mf_encounter_quota(&g)==10);
        mf_game_init(&g); /* The same fresh state used after a global reset. */
        assert(!g.players[1].active && !g.encounter_kos && mf_encounter_quota(&g)==6);

        /* Once GO is earned, the completed quota stays frozen. */
        mf_section_init(&g,starts[i]);
        g.vehicle_tick=VEHICLE_END+1;
        g.encounter_kos=e->solo_quota;
        mf_game_step_inputs(&g,idle,idle,1);
        assert(mf_encounter_go(&g));
        mf_game_step_inputs(&g,idle,join,3);
        assert(g.players[1].active && mf_encounter_go(&g));
        assert(g.encounter_kos==e->solo_quota && mf_encounter_quota(&g)==e->solo_quota);
        if(i+1<MF_ENCOUNTER_COUNT) {
            for(int t=0;t<900 && g.encounter_index==i;t++)tick(&g,MF_RIGHT,MF_RIGHT,3);
            assert(g.encounter_index==i+1 && !g.encounter_kos);
            assert(mf_encounter_quota(&g)==encounter(&g)->coop_quota);
        }else assert(mf_encounter_garage_cleared(&g));
    }
}

static void check_hud_targets(void)
{
    mf_game g;
    mf_game_init(&g);
    recover_player(&g,1,1);
    for(int i=0;i<MF_ENEMIES;++i) {
        g.enemies[i]=(mf_enemy){.hp=MF_ENEMY_MAX_HP,.state=MF_ENEMY_WALK};
        g.enemy_class[i]=i==1?MF_ENEMY_RICKY:MF_ENEMY_CORPORATE_PUNK;
    }
    assert(mf_hud_enemy_slot(&g,0)==-1 && mf_hud_enemy_slot(&g,1)==-1);
    fire_damage(&g,&g.enemies[0],1,0);
    fire_damage(&g,&g.enemies[1],1,1);
    assert(mf_hud_enemy_slot(&g,0)==0 && mf_hud_enemy_slot(&g,1)==1);
    fire_damage(&g,&g.enemies[1],1,0);
    assert(mf_hud_enemy_slot(&g,0)==1 && mf_hud_enemy_slot(&g,1)==1);
    fire_damage(&g,&g.enemies[2],1,0);
    assert(mf_hud_enemy_slot(&g,0)==2 && mf_hud_enemy_slot(&g,1)==1);
    g.ticks=179;
    assert(mf_hud_enemy_slot(&g,0)==2);
    g.ticks=180;
    assert(mf_hud_enemy_slot(&g,0)==-1);
    fire_damage(&g,&g.enemies[2],1,0);
    g.enemies[2].state=MF_ENEMY_ABSENT;
    assert(mf_hud_enemy_slot(&g,0)==-1);
    enemy_spawn(&g,2,1);
    assert(mf_hud_enemy_slot(&g,0)==-1 && g.hud_target[0]==0);
    hud_contact(&g,1,0);
    g.enemies[0].hp=0;
    assert(mf_hud_enemy_slot(&g,1)==-1);
    hud_contact(&g,1,1);
    recover_player(&g,1,0);
    assert(mf_hud_enemy_slot(&g,1)==-1);
    mf_section_init(&g,MF_SECTION_OPENING);
    assert(!g.hud_target[0] && !g.hud_target[1]);
    puts("PASS HUD target contact, independence, same enemy, expiry, despawn, reuse, defeat and reset");
}

int main(void)
{
    check_hud_targets();
    assert(mf_encounter_config_valid());
    assert(MF_ENCOUNTER_COUNT==4);
    complete_street(0);
    complete_street(1);
    check_drop_in_quotas();
    check_menu_and_population();
    check_empty_gate_spawn();
    check_reveal_interlock();
    check_arena_combat();
    for(int coop=0;coop<=1;coop++) {
        check_arena_edge(coop,MF_SECTION_BRUCE);
        check_arena_edge(coop,MF_SECTION_APRON);
    }
    check_variable_depth(0);
    check_variable_depth(1);
    check_camera_walls();
    check_lethal_victory_cue();
    check_victory(1,2900,3000,229,183);
    check_victory(1,3174,3000,183,183);
    check_victory(2,3000,3174,183,229);
    check_victory(3,3174,2890,229,183);
    check_victory(3,2890,3000,183,229);
    check_victory(3,3150,3174,183,229);
#if MF_MEGA_ARCADE
    explore_arcade();
    puts("PASS Mega Arcade: black-screen handoff, solo and co-op traversal, jump, collisions, camera tether and checkpoint reset");
#endif
    puts("PASS P1: four encounter quotas, gates, exact credit, spawn cutoff, solo/co-op, checkpoints, vehicle, Bruce, pause handoff, variable walkable depth and victory cinematic");
}
