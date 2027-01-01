#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../../src/game.c"
#include "arcade_hud.h"

static void boot(mf_game *g,int coop)
{
    mf_game_init(g);
    g->started=1;
    if(coop)recover_player(g,1,1);
    mf_game_enter_arcade(g);
    g->victory_state=MF_VICTORY_INACTIVE;
    for(int p=0;p<MF_PLAYERS;p++)g->players[p].invulnerable=0;
}

static void combat(void)
{
    mf_game g;
    boot(&g,1);
    eugene_spawn(&g,0,218,0);
    mf_enemy *e=&g.enemies[0];
    mf_player *p=&g.players[0];
    g.eugene[0].entering=0;
    e->x=180*256;e->y=218*256;e->facing=1;
    p->x=252*256;p->y=e->y;
    g.players[1].x=315*256;g.players[1].y=e->y;
    int hp=p->health;
    eugene_step(&g,0);
    assert(e->state==MF_ENEMY_WINDUP && e->target==0);
    g.players[1].x=200*256;
    for(int i=0;i<MF_EUGENE_FLING_WINDUP;i++)eugene_step(&g,0);
    assert(e->state==MF_ENEMY_ACTIVE && e->target==0 && e->facing==1);
    assert(eugene_shot_slot(&g,0)<0);
    g.players[1].x=315*256;
    eugene_projectiles(&g);
    assert(p->health==hp-MF_EUGENE_FLING_DAMAGE && !g.roxie_slow[0]);
    assert(g.eugene_events&MF_EUGENE_SFX_SPLAT);
    hp=p->health;
    for(int i=0;i<20;i++)eugene_projectiles(&g);
    assert(p->health==hp);
    p->invulnerable=0;p->height=20*256;
    eugene_launch(&g,0);
    eugene_projectiles(&g);
    assert(p->health==hp);
    p->height=0;p->y=e->y+12*256;
    eugene_projectiles(&g);
    assert(p->health==hp);
    eugene_launch(&g,1);
    assert(eugene_shot_slot(&g,2)<0);

    e->state=MF_ENEMY_WINDUP;e->timer=MF_EUGENE_SNEEZE_WINDUP;
    g.eugene[0].move=MF_EUGENE_SNEEZE;
    p->y=e->y;p->x=e->x+31*256;
    fire_damage(&g,e,1,0);
    assert(e->hp && e->state==MF_ENEMY_HURT && !g.eugene[0].move);
    for(int i=0;i<21;i++)eugene_step(&g,0);
    assert(e->state!=MF_ENEMY_ACTIVE);
    e->state=MF_ENEMY_WINDUP;e->timer=1;
    g.eugene[0].move=MF_EUGENE_SNEEZE;
    eugene_step(&g,0);
    eugene_step(&g,0);
    assert(p->health==hp-MF_EUGENE_SNEEZE_DAMAGE);
    p->invulnerable=0;
    for(int i=0;i<10;i++)eugene_step(&g,0);
    assert(p->health==hp-MF_EUGENE_SNEEZE_DAMAGE);

    int score=g.score,kos=g.stage_kills;
    e->hp=1;
    fire_damage(&g,e,1,0);
    assert(e->state==MF_ENEMY_DYING && g.score==score+MF_ENEMY_DEFEAT_SCORE && g.stage_kills==kos+1);
    assert((g.eugene_events&MF_EUGENE_SFX_DEFEAT) && !(g.events&MF_COMBAT_HUMAN_DEATH(0)));
#if MF_ARCADE_DEATH_VOCALS
    assert(g.enemy_death_vocals==(MF_DEATH_VOCAL_EUGENE<<1));
    assert(g.events&MF_COMBAT_CONNECT(0));
    g.enemy_death_vocals=0;
#endif
    fire_damage(&g,e,1,0);
    assert(g.score==score+MF_ENEMY_DEFEAT_SCORE && g.stage_kills==kos+1);
    for(int i=0;i<30;i++)eugene_step(&g,0);
    assert(e->state==MF_ENEMY_ABSENT);
#if MF_ARCADE_DEATH_VOCALS
    assert(!g.enemy_death_vocals);
#endif
}

static void player_contacts(void)
{
    mf_game g;
    for(int attack=0;attack<4;attack++) {
        boot(&g,0);
        eugene_spawn(&g,0,218,0);
        mf_enemy *e=&g.enemies[0];
        mf_player *p=&g.players[0];
        e->x=150*256;e->y=218*256;
        p->x=112*256;p->y=e->y;p->facing=1;
        p->bat=attack==3;p->attack_air=attack==2;
        p->attack=attack==3?MF_BAT_ACTIVE_FIRST:6;
        p->height=attack==2?20*256:0;
        if(attack==1)g.combo[0].phase=2;
        player_hits(&g,p);
        int cost=attack==3?3:attack==2?2:1;
        assert(e->hp==MF_EUGENE_HP-cost && e->state==MF_ENEMY_HURT);
#if MF_ARCADE_DEATH_VOCALS
        assert(!g.enemy_death_vocals);
#endif
        assert(g.eugene[0].strong_hurt==(attack>=2));
        assert(mf_hud_enemy_slot(&g,0)==0);
        player_hits(&g,p);
        assert(e->hp==MF_EUGENE_HP-cost);
        e->hp=1;p->hit_mask=0;
        player_hits(&g,p);
        assert(e->state==MF_ENEMY_DYING && g.stage_kills==1);
        assert(!(g.events&MF_COMBAT_HUMAN_DEATH(0)));
#if MF_ARCADE_DEATH_VOCALS
        assert(g.enemy_death_vocals==(MF_DEATH_VOCAL_EUGENE<<1));
        assert(g.events&MF_COMBAT_CONNECT(0));
#endif
    }
    uint16_t tiles[4096]={0},colors[256]={0};
    mf_hud_upload(tiles,colors);
    assert(colors[MF_HUD_EUGENE_INK]==(0x8000u|16u|(31u<<5)|(5u<<10)));
    mf_hud_cache cache={0};
    mf_hud_view view={.target={5,0},.target_hp={MF_EUGENE_HP,0}};
    mf_hud_prepare(&cache,&view);
    assert(cache.combat_next[6]==121 && cache.combat_next[11]==121);
#if MF_ARCADE_HYBRID
    uint16_t original[4096];
    memcpy(original,tiles,sizeof tiles);
    mf_hud_brion_ink(tiles,colors);
    assert(colors[MF_HUD_EUGENE_INK]==0x92d5);
    mf_hud_cache roof={0};
    mf_hud_view boss_view={.boss_hp=MF_BRUCE_MAX_HP,.brion=1};
    mf_hud_prepare(&roof,&boss_view);
    assert(!memcmp(roof.combat_next+77,(uint8_t[]){116,117,118,119,120},5));
    for(int i=0;i<4096;i++){
        int glyph=0;
        for(int j=77;j<82;j++)glyph|=roof.combat_next[j]==i/32;
        if(!glyph)assert(original[i]==tiles[i]);
        else for(int k=0;k<16;k+=8){
            unsigned ink=(tiles[i]>>k)&255;
            assert(!ink || ink==0x40 || ink==0x20);
        }
    }
    /* Read the actual packed name pixels back across cell boundaries. */
    static const unsigned char name[5][6]={{30,27,30,27,27,30},{30,27,30,28,26,27},
        {31,12,12,12,12,31},{14,27,27,27,27,14},{27,31,31,27,27,27}};
    for(unsigned i=0;i<5;i++)for(unsigned y=0;y<6;y++){
        unsigned row=0;
        for(unsigned x=1+i*6;x<6+i*6;x++){
            unsigned pair=tiles[32*roof.combat_next[77+x/8]+4*(y+1)+(x%8)/2];
            row=(row<<1)|(((pair>>(x%2?0:8))&255)==MF_HUD_EUGENE_INK);
        }
        assert(row==name[i][y]);
    }
    mf_hud_upload(tiles,colors);
    assert(!memcmp(original,tiles,sizeof tiles) && colors[MF_HUD_EUGENE_INK]!=0x92d5);
#endif
}

static void defeat(mf_game *g,int slot)
{
    mf_enemy *e=&g->enemies[slot];
    e->hp=1;
    int ko=g->arcade_kos, score=g->score, global=g->stage_kills;
#if MF_ARCADE_DEATH_VOCALS
    g->enemy_death_vocals=0; /* The fixture advances spawn/defeat helpers directly. */
#endif
    fire_damage(g,e,1,0);
#if MF_ARCADE_DEATH_VOCALS
    unsigned cue=g->enemy_class[slot]==MF_ENEMY_EUGENE?MF_DEATH_VOCAL_EUGENE:MF_DEATH_VOCAL_ROXIE;
    assert((g->enemy_death_vocals>>(slot*MF_DEATH_VOCAL_SLOT_BITS)&MF_DEATH_VOCAL_SLOT_MASK)
           ==(cue<<1));
#endif
    fire_damage(g,e,1,0);
    assert(g->arcade_kos==ko+1 && g->stage_kills==global+1);
    assert(g->score==score+MF_ENEMY_DEFEAT_SCORE && e->state==MF_ENEMY_DYING);
    for(int t=0;t<30;t++)enemy_step(g,slot);
    assert(e->state==MF_ENEMY_ABSENT);
}

static void quota_zone(mf_game *g,int zone,int quota,int cap)
{
    int max_live=0, favored=0, clock=0, last=-ARCADE_RESPAWN;
    for(;clock<4000 && g->roxie_wave==zone;clock++) {
        int before=live_enemies(g);
        arcade_replenish(g);
        int live=live_enemies(g);
        if(live>max_live)max_live=live;
        assert(live<=cap && g->arcade_kos+live<=quota);
        if(live>before) {
            assert(clock-last>=90 && (last<0 || clock-last<=120));
            last=clock;
            int slot=0;
            while(g->enemies[slot].state!=MF_ENEMY_WALK)++slot;
            mf_enemy *e=&g->enemies[slot];
            int x=e->x/256;
            assert((x<g->camera-32 || x>g->camera+352) && x>=MF_ARCADE_LEFT && x<=MF_ARCADE_RIGHT);
            assert((x>=ARCADE_SEAM)==(zone==ARCADE_EXTENDED));
            assert(e->y==mf_arcade_clamp_y(e->x,e->y));
            favored+=g->enemy_class[slot]==(zone==ARCADE_MAIN?MF_ENEMY_EUGENE:MF_ENEMY_ROXIE);
            if(zone==ARCADE_EXTENDED)assert(e->facing==1);
            e->state=MF_ENEMY_IDLE;
            e->x=(g->camera+100+slot*30)*256;
        }
        if(live==cap || g->arcade_kos+live==quota) {
            for(int i=0;i<MF_ENEMIES;i++)
                if(g->enemies[i].state!=MF_ENEMY_ABSENT)defeat(g,i);
        }
    }
    assert(max_live==cap && g->arcade_kos==quota && g->roxie_wave==zone+1);
    assert(favored==(quota==8?5:9));
}

static void zones(int coop)
{
    mf_game g;
    boot(&g,coop);
    g.camera=ARCADE_GATE-294;
    for(int p=0;p<=coop;p++) {
        g.players[p].x=ARCADE_GATE*256;
        g.players[p].y=220*256;
        move_player_world(&g,p,20*256);
        assert(g.players[p].x==ARCADE_GATE*256);
    }
    update_camera(&g);
    assert(g.camera==400);
    quota_zone(&g,ARCADE_MAIN,coop?14:8,coop?3:2);
    assert(arcade_right(&g)==MF_ARCADE_RIGHT && g.camera==400);
    update_camera(&g);
    assert(g.camera>400 && g.camera<=400+MF_WORLD_CAMERA_STEP);
    g.players[0].x=680*256;
    if(coop)g.players[1].x=680*256;
    arcade_replenish(&g);
    assert(g.roxie_wave==ARCADE_OPEN && mf_enemy_count(&g)==0);
    g.camera=MF_ARCADE_CAMERA_MAX;
    for(int p=0;p<=coop;p++)g.players[p].x=(1300+p*20)*256;
    arcade_replenish(&g);
    assert(g.roxie_wave==ARCADE_EXTENDED && g.arcade_kos==0);
    /* The activation tick can schedule its first reserved entrant. */
    if(live_enemies(&g)) {
        g.enemies[0].state=MF_ENEMY_ABSENT;
        g.arcade_spawn_mix=g.arcade_spawn_wait=0;
    }
    quota_zone(&g,ARCADE_EXTENDED,coop?14:8,coop?3:2);
    g.players[0].x=693*256;
    arcade_replenish(&g);
    assert(g.roxie_wave==ARCADE_CLEARED && mf_enemy_count(&g)==0);
#if MF_ARCADE_HYBRID
    assert(mf_dance_floor_hint(&g));
    assert(arcade_right(&g)==MF_HYBRID_END-26);
    assert(mf_hybrid_stress(&g)==coop);
    if (coop) assert(live_enemies(&g)==3 && g.arcade_kos==14);
    g.camera=MF_HYBRID_START-150;
    for (int p=0;p<=coop;p++) {
        g.players[p].x=(MF_HYBRID_START-1)*256;
        g.players[p].y=200*256;
        move_player_world(&g,p,2*256);
        assert(g.players[p].x==(MF_HYBRID_START+1)*256);
        if(p==coop) {
            dance_floor_visit(&g);
            assert(!mf_dance_floor_hint(&g));
        }
        move_player_world(&g,p,-2*256);
        assert(g.players[p].x==(MF_HYBRID_START-1)*256);
    }
#endif

#if MF_ARCADE_HYBRID
    dance_floor_visit(&g);
    assert(!mf_dance_floor_hint(&g));
#endif
    mf_section_init(&g,MF_SECTION_ARCADE);
    assert(g.victory_state==MF_VICTORY_LOAD_ARCADE);
    mf_game_enter_arcade(&g);
    assert(g.roxie_wave==ARCADE_MAIN && !g.arcade_kos && arcade_quota(&g)==(coop?14:8));
#if MF_ARCADE_HYBRID
    assert(!g.dance_floor_entered && !g.dance_floor_light_tick && !mf_dance_floor_hint(&g));
#endif
}

static void joining(void)
{
    mf_game g;
    boot(&g,0);
    arcade_replenish(&g);
    assert(live_enemies(&g)==1);
    defeat(&g,0);
    int wait=g.arcade_spawn_wait;
    assert(wait==ARCADE_RESPAWN);
#if MF_ARCADE_HYBRID
    g.dance_floor_light_tick=MF_HYBRID_LIGHT_PERIOD-1;
#endif
    g.paused=1;
    for(int t=0;t<130;t++)mf_game_step(&g,0,0);
    assert(g.arcade_kos==1 && g.arcade_spawn_wait==wait);
    g.paused=0;
#if MF_ARCADE_HYBRID
    assert(g.dance_floor_light_tick==MF_HYBRID_LIGHT_PERIOD-1);
    int before=g.camera;
    mf_game_step(&g,0,0);
    assert(!g.dance_floor_light_tick && g.camera==before);
    mf_game_step(&g,0,0);
    assert(g.dance_floor_light_tick==1 && g.camera==before);
    wait=g.arcade_spawn_wait;
#endif
    recover_player(&g,1,1);
    assert(arcade_quota(&g)==14 && mf_enemy_limit(&g)==3);
    assert(g.arcade_kos==1 && g.arcade_spawn_wait==wait);
    g.players[1].active=0;
    assert(arcade_quota(&g)==14 && mf_enemy_limit(&g)==2);
    recover_player(&g,1,1);
    assert(arcade_quota(&g)==14 && g.arcade_kos==1);
    mf_drum *can=&g.drums[1];
    assert(can->hp==3 && can->y==mf_arcade_clamp_y(can->x,can->y));
    mf_player *p=&g.players[0];
    p->x=can->x-24*256;p->y=can->y;p->facing=1;p->attack=6;
    player_hits(&g,p);
    assert(can->hp==2);
}

static void restroom_can(mf_game *g,int slot)
{
    mf_drum *can=&g->drums[slot];
    mf_player *p=&g->players[0];
    p->x=can->x-34*256;p->y=can->y;p->facing=1;
    p->bat=0;p->attack=6;p->hit_mask=0;
    /* The normal punch can reach both cans, so verify one can at a time
       by striking the outer side and facing into the pair. */
    if(slot==2){p->x=can->x+34*256;p->facing=-1;}
    int other=g->drums[3-slot].hp;
    for(int hit=0;hit<3;hit++) {
        p->hit_mask=0;
        player_hits(g,p);
        assert(can->hp==2-hit);
        assert(g->drums[3-slot].hp==other);
    }
}

static void restroom_pickups(int join_before,int join_after)
{
    mf_game g;
    boot(&g,0);
    g.roxie_wave=ARCADE_CLEARED;
    g.camera=MF_ARCADE_CAMERA_MAX;
    if(join_before)recover_player(&g,1,1);
    restroom_can(&g,2);
    assert(g.juice_cans[1].state==(join_before?MF_JUICE_REVEALED:MF_JUICE_CAN_BROKEN));
    if(join_after)recover_player(&g,1,1);
    assert(g.juice_cans[1].state==(join_before?MF_JUICE_REVEALED:MF_JUICE_CAN_BROKEN));
    restroom_can(&g,1);
    assert(g.juice_cans[0].state==MF_JUICE_REVEALED);
    for(int t=0;t<MF_JUICE_POP_TICKS+MF_HIT_STOP_TICKS;t++)mf_game_step_coop(&g,(unsigned[2]){0},(unsigned[2]){0});
    assert(!g.juice_cans[0].pop_ticks);
    mf_player *recipient=&g.players[join_before || join_after?1:0];
    for(int i=0;i<=join_before;i++) {
        recipient->x=g.drums[i+1].x;recipient->y=g.drums[i+1].y;
        recipient->health=10;recipient->height=9*MF_SCALE;
        mf_game_step_coop(&g,(unsigned[2]){0},(unsigned[2]){0});
        assert(recipient->health==10);
#if MF_ARCADE_DEATH_VOCALS
        assert(!g.juice_pickups);
#endif
        recipient->height=0;
        mf_game_step_coop(&g,(unsigned[2]){0},(unsigned[2]){0});
        assert(recipient->health==60 && g.juice_cans[i].state==MF_JUICE_COLLECTED);
#if MF_ARCADE_DEATH_VOCALS
        assert(g.juice_pickups==1 && !(g.events&MF_WORLD_IMPACT));
#endif
        mf_game_step_coop(&g,(unsigned[2]){0},(unsigned[2]){0});
        assert(recipient->health==60);
#if MF_ARCADE_DEATH_VOCALS
        assert(!g.juice_pickups);
#endif
    }
    for(int t=0;t<260;t++)mf_game_step(&g,0,0);
    assert(!g.drums[1].hp && !g.drums[2].hp);
    mf_section_init(&g,MF_SECTION_ARCADE);
    mf_game_enter_arcade(&g);
    assert(g.drums[1].hp==3 && g.drums[2].hp==3);
    assert(g.juice_cans[0].state==MF_JUICE_COLLECTED && g.juice_cans[1].state==MF_JUICE_COLLECTED);
}

#if MF_ARCADE_HYBRID
static void beach_intro(int coop)
{
    mf_game g;
    boot(&g,coop);
    mf_dev_enter_dance_floor(&g);
    g.players[0].x=(MF_BEACH_STAGE_CENTER-1)*256;
    if(coop)g.players[1].x=g.players[0].x;
    mf_game_step(&g,0,0);
    assert(g.beach.phase==BEACH_WAIT && !g.beach.tick && !g.beach.balls[0].live);
    g.players[coop].x=MF_BEACH_STAGE_CENTER*256;
    g.camera=1690;
    mf_player players[2];
    memcpy(players,g.players,sizeof players);
    int camera=g.camera, lights=g.dance_floor_light_tick;
    for(int i=0;i<MF_BEACH_INTRO;i++) {
        mf_game_step_coop(&g,(unsigned[2]){MF_RIGHT|MF_A,MF_LEFT|MF_A},
                         (unsigned[2]){MF_A|MF_B,MF_A|MF_B});
        assert(!memcmp(players,g.players,sizeof players));
        assert(!g.beach.tick && !g.beach.balls[0].live && g.camera==camera);
        assert(g.beach.phase==(i==MF_BEACH_INTRO-1?BEACH_PLAY:BEACH_INTRO));
    }
    assert(g.dance_floor_light_tick==(lights+MF_BEACH_INTRO)%MF_HYBRID_LIGHT_PERIOD);
    mf_game_step(&g,0,0);
    assert(g.beach.tick==1 && g.beach.balls[0].live);
    g.paused=1;
    mf_game_step(&g,0,0);
    assert(g.beach.tick==1);
    mf_section_init(&g,MF_SECTION_DANCE_FLOOR);
    mf_game_enter_arcade(&g);
    mf_dev_enter_dance_floor(&g);
    mf_beach_round reset={0};
    assert(!memcmp(&g.beach,&reset,sizeof reset));
}

static int offscreen_side(const mf_beach_ball *ball,int camera)
{
    int x=ball->x/16-camera, y=ball->y/16;
    if(x<=-MF_BEACH_HALF-5)return 0;
    if(x>=MF_BEACH_VIEW_WIDTH+MF_BEACH_HALF+5)return 1;
    assert(y>=MF_BEACH_VIEW_HEIGHT+MF_BEACH_HALF+5);
    return 2;
}

static void offscreen_tosses(void)
{
    mf_game g;
    boot(&g,0);
    mf_dev_enter_dance_floor(&g);
    for(int camera=1536;camera<=1840;camera+=76) {
        unsigned counts[3]={0};
        g.beach=(mf_beach_round){0};
        for(int i=0;i<256;i++) {
            g.camera=camera;
            g.beach.tick=0;
            g.beach.delay=255;
            beach_spawn(&g,&g.beach.balls[0]);
            mf_beach_ball *b=&g.beach.balls[0];
            int side=offscreen_side(b,camera);
            ++counts[side];
            assert(b->vy<0 && !b->entered);
            if(side<2)assert(side==0?b->vx>0:b->vx<0);
            int reached=0,visible=0;
            for(int t=0;t<100 && b->live;t++) {
                /* Scroll away and back within the real camera limits. */
                g.camera=clamp(camera+(t%12)-6,1536,1840);
                beach_step(&g);
                visible|=b->entered;
                int x=b->x/16,y=b->y/16;
                if(b->entered && x>=1700 && x<=1998 && y>=135 && y<=204)reached=1;
            }
            assert(visible && reached && !g.beach.hit_events);
        }
        assert(counts[0]>=100 && counts[0]<=130 && counts[1]>=100 && counts[1]<=130);
        assert(counts[2]>=15 && counts[2]<=36);
        printf("PASS camera %d: %u left / %u right / %u lower, all reachable\n",
               camera,counts[0],counts[1],counts[2]);
    }
    g.beach=(mf_beach_round){.balls={{.x=1500*16,.y=190*16,.live=1}},.delay=255};
    g.camera=1840;
    for(int t=0;t<99;t++)beach_step(&g);
    assert(g.beach.balls[0].live);
    beach_step(&g);
    assert(!g.beach.balls[0].live && !g.beach.hit_events);
}

static void beach_round(void)
{
    mf_game g;
    boot(&g,1);
    mf_dev_enter_dance_floor(&g);
    g.beach.phase=BEACH_PLAY;
    g.camera=1690;
    for(int i=0;i<MF_BEACH_BALLS;i++)
        g.beach.balls[i]=(mf_beach_ball){.x=(1760+16*i)*16,.y=120*16,.live=1};
    beach_step(&g);
    assert(!g.beach.rng && !g.beach.delay);
    for(int i=0;i<MF_BEACH_BALLS;i++)
        assert(g.beach.balls[i].live && g.beach.balls[i].age==1);
    g.beach=(mf_beach_round){.phase=BEACH_PLAY};
    int sides=0, previous=0, launches=0, peak=0, last_side=0, streak=0;
    unsigned rng=0;
    while(g.beach.phase==BEACH_PLAY) {
        beach_step(&g);
        int active=0;
        for(int i=0;i<MF_BEACH_BALLS;i++) {
            mf_beach_ball *b=&g.beach.balls[i];
            if(!b->live)continue;
            ++active;
            if(!b->age) {
                int side=offscreen_side(b,g.camera);
                if(side<2)assert(side==0?b->vx>0:b->vx<0);
                streak=side==last_side?streak+1:1;
                if(side<2)assert(streak<=2);
                last_side=side;
                sides|=1<<side;
                if(previous)assert(g.beach.tick-previous>=40);
                assert(g.beach.delay>=40 && g.beach.delay<=75);
                previous=g.beach.tick;
                ++launches;
            }
        }
        if(active>peak)peak=active;
        if(active==3 && !g.beach.delay && rng)assert(g.beach.rng==rng);
        rng=g.beach.rng;
    }
    assert(sides==7 && launches>30 && peak>=2 && peak<=3);
    assert(g.beach.tick==2700 && !g.beach.hits[0] && !g.beach.hits[1]);
    for(int i=0;i<MF_BEACH_BALLS;i++)assert(!g.beach.balls[i].live);

    g.beach=(mf_beach_round){.phase=BEACH_PLAY,.delay=75,
        .balls={{.x=1850*16,.y=181*16,.live=1}}};
    mf_beach_ball *ball=&g.beach.balls[0];
    g.players[0].x=1820*256; g.players[0].y=195*256;
    g.players[0].facing=1; g.players[0].attack=7;
    g.players[1].x=1890*256; g.players[1].y=216*256;
    g.players[1].facing=-1; g.players[1].attack=0;
    beach_step(&g);
    assert(g.beach.hits[0]==1 && ball->vx==68 && g.beach.hit_events==1);
    beach_step(&g);
    assert(g.beach.hits[0]==1 && g.beach.hit_events==1);
    g.players[1].attack=7;
    beach_step(&g);
    assert(g.beach.hits[1]==1 && ball->vx==-68 && g.beach.hit_events==2);
    g.players[0].attack=0;
    beach_step(&g);
    g.players[0].attack=5;g.players[0].attack_air=1;g.players[0].height=10*256;
    beach_step(&g);
    assert(g.beach.hits[0]==2 && g.beach.hits[1]==1 && ball->vx==104 && g.beach.hit_events==3);
    assert(ball->live);

    ball->x=1850*16;ball->y=170*16;ball->contacts=0;ball->vx=ball->vy=0;
    g.players[0].attack_air=0;g.players[0].height=0;g.players[0].attack=7;
    beach_step(&g);
    assert(g.beach.hits[0]==3 && g.beach.hits[1]==1 && ball->contacts==3);
    beach_step(&g);
    assert(g.beach.hits[0]==3 && g.beach.hits[1]==1);
    puts("PASS Dance Party center trigger, frozen intro, side tosses, repeat contacts, split scores and 45-second round");
}

static void beach_results_setup(mf_game *g,int coop)
{
    boot(g,coop);
    mf_dev_enter_dance_floor(g);
    g->victory_state=MF_VICTORY_INACTIVE;
    g->beach.phase=BEACH_PLAY;
    g->beach.tick=MF_BEACH_DURATION-1;
}

static void beach_results(void)
{
    mf_game g;
    for(int coop=0;coop<=1;coop++){
        beach_results_setup(&g,coop);
        g.beach.tick=0;
        for(int n=0;n<2700;n++){
            assert(g.beach.phase==BEACH_PLAY && g.beach.tick==n);
            if(n==1200){
                g.paused=1;
                for(int i=0;i<60;i++)mf_game_step(&g,0,0);
                assert(g.beach.tick==n);
                g.paused=0;
            }
            mf_game_step(&g,0,0);
        }
        assert(g.beach.phase==BEACH_DONE && g.beach.results==MF_BEACH_RESULTS_TICKS);
    }
    static const unsigned cases[][6]={
        /* Co-op, Buck hits, Chuck hits, eligible, losers, Buck starts at. */
        {0,39,0,1,1,100}, {0,40,0,1,1,100}, {0,41,0,1,0,100},
        {1,20,10,3,2,100}, {1,10,20,3,1,100}, {1,20,20,3,0,100},
        {1,0,41,2,0,0}, {0,39,0,1,1,24},
    };
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        const unsigned *c=cases[i];
        beach_results_setup(&g,c[0]);
        g.beach.hits[0]=c[1];g.beach.hits[1]=c[2];
        g.players[0].health=c[5];
        g.beach.balls[0].live=1;
        mf_game_step(&g,0,0);
        assert(g.beach.phase==BEACH_DONE && g.beach.results==MF_BEACH_RESULTS_TICKS);
        assert(g.beach.participants==c[3] && g.beach.losers==c[4]);
        assert(g.beach.hits[0]==c[1] && g.beach.hits[1]==c[2] && !g.beach.balls[0].live);
        int hp=clamp((int)c[5]-(c[4]&1 ? MF_BEACH_PENALTY : 0),0,100);
        int x=g.players[0].x;
        assert(g.players[0].health==hp && !g.players[0].defeated);
        if(c[0])assert(g.players[1].health==(c[4]&2 ? 75 : 100));
        for(int frame=0;frame<MF_BEACH_RESULTS_TICKS;frame++) {
            mf_game_step(&g,MF_RIGHT|MF_A,MF_A);
            assert(g.players[0].health==hp && g.players[0].x==x && !g.players[0].attack);
        }
        assert(!g.beach.results);
        if(c[5] && !hp) {
            assert(g.players[0].defeated==MF_BUCK_RECOVERY_TICKS);
            for(int frame=0;frame<MF_BUCK_RECOVERY_TICKS;frame++)mf_game_step(&g,0,0);
            assert(g.players[0].health==100);
        } else if(hp) {
            mf_game_step(&g,MF_RIGHT,0);
            assert(g.players[0].x>x);
        }
        mf_game_enter_arcade(&g);
        mf_dev_enter_dance_floor(&g);
        assert(!g.beach.results && !g.beach.participants && g.camera_floor==MF_DANCE_CAMERA_MIN);
    }
    const unsigned held[2]={0,0},join[2]={0,MF_START};
    for(int seconds=30;seconds<=59;seconds+=29) {
        beach_results_setup(&g,0);
        g.beach.tick=seconds*60-1;g.beach.hits[0]=20;g.beach.hits[1]=50;
        mf_game_step_coop(&g,held,join);
        assert(g.players[1].active && !g.beach.hits[1] && g.beach.tick==seconds*60);
        while(g.beach.phase==BEACH_PLAY)mf_game_step(&g,0,0);
        assert(g.beach.participants==3 && g.beach.losers==2);
    }
    beach_results_setup(&g,0);
    mf_game_step(&g,0,0);
    mf_game_step_coop(&g,held,join);
    assert(g.players[1].active && g.players[1].health==100);
    assert(g.beach.participants==1 && g.beach.losers==1);
    puts("PASS Dance Party TIME UP outcomes, penalties, late joins, recovery and restart");
}

static void casino_mixed(void)
{
    for(int vics=1;vics<=2;vics++){
        mf_game g;
        boot(&g,1);mf_casino_enter(&g);
        for(int i=0;i<2;i++){
            g.players[i].x=(1150+245*i)*256;
            g.players[i].y=(192+28*i)*256;
        }
        for(int i=0;i<3;i++){
            int vic=i<vics;
            g.enemy_class[i]=vic?MF_ENEMY_SLIC_VIC:MF_ENEMY_HANK;
            g.enemies[i]=(mf_enemy){.x=(i==0?1200:i==1?1345:1280)*256,
                .y=g.players[i&1].y,.state=MF_ENEMY_WINDUP,.hp=vic?6:10,
                .timer=1,.facing=i==1?1:-1};
            g.vic_smash[i]=i==0;
            enemy_step(&g,i);
            assert(g.enemies[i].state==MF_ENEMY_ACTIVE);
            if(vic)assert(g.enemies[i].hit_done && !g.photo[i].life);
            else assert(g.photo[i].owner==i && g.photo[i].life==80);
        }
        assert(g.players[0].health==86 && g.players[1].health==(vics==2?92:100));
        while(g.enemies[0].hp)fire_damage(&g,&g.enemies[0],1,0);
        assert(g.enemy_death_vocals==(MF_DEATH_VOCAL_VIC<<1));
        assert((g.events&MF_COMBAT_CONNECT(0)) && !(g.events&MF_COMBAT_HUMAN_DEATH(0)));
        assert(g.casino_kos==1 && g.enemies[1].state==MF_ENEMY_ACTIVE && g.photo[2].life);
        for(int i=0;i<3;i++)enemy_step(&g,i);
        assert(g.enemies[0].state==MF_ENEMY_DYING && g.enemies[1].timer==5 && g.enemies[2].timer==5);
    }
    puts("PASS mixed same-tick kick, smash and shots, targets and isolated death");
}

static void casino_rosters(void)
{
    unsigned seen[1024]={0},unique=0,smashes=0;
    for(unsigned seed=0;seed<512;seed++){
        mf_game g;
        boot(&g,0);g.spawn_rng=seed;
        mf_casino_enter(&g);
        unsigned bits=0,hanks=0;
        for(int i=0;i<10;i++){
            int kind=g.casino_roster[i];
            assert(kind==MF_ENEMY_HANK || kind==MF_ENEMY_SLIC_VIC);
            if(kind==MF_ENEMY_HANK){bits|=1u<<i;hanks++;}
            if(i>=2)assert(kind!=g.casino_roster[i-1] || kind!=g.casino_roster[i-2]);
        }
        if(!seen[bits]++)unique++;
        assert((bits&1) && hanks==5 && mf_enemy_count(&g)==1 && !g.casino_kos);
        unsigned char roster[10];memcpy(roster,g.casino_roster,10);
        g.camera=0;casino_progress(&g);
        assert(mf_enemy_count(&g)==2);
        unsigned zero[]={0,0};
        mf_game_step_inputs(&g,zero,(unsigned[]){0,MF_START},3);
        assert(g.players[1].active && mf_enemy_count(&g)==3);
        mf_game_step_inputs(&g,zero,zero,1);
        assert(!g.players[1].active && mf_enemy_count(&g)==3);
        assert(!memcmp(roster,g.casino_roster,10));
        g.enemies[2].state=MF_ENEMY_ABSENT;
        casino_progress(&g);assert(mf_enemy_count(&g)==2 && g.casino_spawned==3);
        mf_enemy *e=g.enemies;
        g.enemy_class[0]=MF_ENEMY_SLIC_VIC;
        *e=(mf_enemy){.x=120*256,.y=200*256,.state=MF_ENEMY_IDLE,.hp=6};
        g.camera=0;g.players[0].x=170*256;g.players[0].y=e->y;
        vic_step(&g,0);
        assert(e->state==MF_ENEMY_WINDUP);
        smashes+=g.vic_smash[0];
    }
    assert(unique>=20 && smashes>130 && smashes<210);
    printf("PASS 512 casino seeds, %u orders, %u smashes, late join and disconnect\n",unique,smashes);
}

static void vic_combat(void)
{
    for(int smash=0;smash<2;smash++)for(int test=0;test<6;test++){
        mf_game g;
        boot(&g,1);mf_casino_enter(&g);
        int side=test&1?-1:1;
        mf_enemy *e=&g.enemies[0];
        g.enemy_class[0]=MF_ENEMY_SLIC_VIC;
        *e=(mf_enemy){.x=1280*256,.y=204*256,.state=MF_ENEMY_WINDUP,
            .hp=6,.facing=side,.timer=smash?21:15};
        g.vic_smash[0]=smash;
        for(int p=0;p<2;p++){
            g.players[p].x=e->x+side*(test==2?-50:50)*256;
            g.players[p].y=e->y+(test==3?24:0)*256;
            if(test==1 && !p)g.players[p].invulnerable=60;
            if(test==4)g.players[p].height=62*256;
        }
        for(int t=e->timer;t>1;t--)enemy_step(&g,0);
        assert(g.players[0].health==100 && e->facing==side && e->timer==1);
        if(test==5){
            fire_damage(&g,e,1,0);
            assert(e->state==MF_ENEMY_HURT);e->burn=0;
            for(int i=0;i<7;i++)enemy_step(&g,0);
            assert(e->state==MF_ENEMY_IDLE && g.players[0].health==100);
            continue;
        }
        for(int t=6;t;t--){
            enemy_step(&g,0);
            assert(e->state==MF_ENEMY_ACTIVE && e->timer==t);
            if(smash && test==2)g.players[0].x=e->x+side*50*256;
        }
        assert(e->hit_done==(test<2));
        int damage=smash?14:8;
        assert(g.players[0].health==100-(test==0?damage:0));
        assert(g.players[1].health==100-(test==1?damage:0));
        enemy_step(&g,0);assert(e->state==MF_ENEMY_RECOVER);
        while(e->hp)fire_damage(&g,e,1,0);
        fire_damage(&g,e,1,0);
        assert(g.casino_kos==1 && e->state==MF_ENEMY_DYING);
    }
    puts("PASS Vic contact, lock, invulnerability, one hit, evasion, interruption and KO");
}

static void hank_volley(void)
{
    mf_game g;
    boot(&g,1);
    mf_casino_enter(&g);
    g.camera=995;
    g.casino_roster[1]=g.casino_roster[2]=MF_ENEMY_HANK; /* synthetic volley */
    casino_progress(&g);
    for(int i=0;i<2;i++){
        g.players[i].x=(1100+230*i)*256;
        g.players[i].y=204*256;
    }
    for(int i=0;i<3;i++){
        mf_enemy *e=&g.enemies[i];
        assert(e->hp==10 && g.enemy_class[i]==MF_ENEMY_HANK);
        e->x=(1160+55*i)*256;
        e->y=204*256;
        e->grace=0;
        e->target=i&1;
        e->target_lock=10;
        enemy_step(&g,i);
        assert(e->state==MF_ENEMY_WINDUP);
    }
    for(int t=0;t<29;t++)for(int i=0;i<3;i++)enemy_step(&g,i);
    for(int i=0;i<3;i++){
        assert(g.photo[i].owner==i && g.photo[i].life==80);
        assert(g.photo[i].facing==((i&1)?1:-1));
        assert(g.enemies[i].state==MF_ENEMY_ACTIVE);
    }
    for(int t=0;t<30;t++)for(int i=0;i<3;i++)photo_step(&g,&g.photo[i]);
    assert(g.players[0].health==91 && g.players[1].health==91);
    assert(!g.photo[0].life && !g.photo[1].life && g.photo[2].life);
    for(int i=0;i<3;i++){
        while(g.enemies[i].hp)fire_damage(&g,&g.enemies[i],1,0);
        assert(((g.enemy_death_vocals>>(i*MF_DEATH_VOCAL_SLOT_BITS))&15)==(MF_DEATH_VOCAL_HANK<<1));
        assert((g.events&MF_COMBAT_CONNECT(0)) && !(g.events&MF_COMBAT_HUMAN_DEATH(0)));
        for(int j=0;j<=i;j++)enemy_step(&g,j);
        assert(g.enemies[i].state==MF_ENEMY_DYING);
        if(i)assert(g.enemies[i].timer==g.enemies[i-1].timer+1);
    }
    mf_section_init(&g,MF_SECTION_CASINO);
    for(int i=0;i<3;i++)assert(!g.photo[i].life && !g.hank_wait[i]);
}

static void hank_combat(void)
{
    for(int side=-1;side<=1;side+=2){
        mf_game g;
        boot(&g,1);
        mf_casino_enter(&g);
        g.camera=1080;g.casino_roster[1]=MF_ENEMY_HANK;casino_progress(&g);
        mf_enemy *e=&g.enemies[1];
        e->grace=0;
        e->x=1280*256;
        int victim=side>0?0:1;
        for(int i=0;i<2;i++){
            mf_player *p=&g.players[i];
            p->x=e->x+side*100*256;
            p->y=e->y;
            p->invulnerable=i==victim?0:99;
        }
        e->target=victim;
        e->target_lock=10;
        enemy_step(&g,1);
        for(int t=29;t;t--){
            assert(e->state==MF_ENEMY_WINDUP && e->timer==t && !g.photo[1].life);
            enemy_step(&g,1);
        }
        assert(g.photo[1].facing==side && g.photo[1].life==80 && g.beach.hit_events==1);
        for(int t=6;t;t--){
            assert(e->state==MF_ENEMY_ACTIVE && e->timer==t);
            enemy_step(&g,1);
        }
        for(int t=15;t;t--){
            assert(e->state==MF_ENEMY_RECOVER && e->timer==t);
            enemy_step(&g,1);
        }
        assert(e->state==MF_ENEMY_IDLE && g.hank_wait[1]==65);
        mf_eugene_shot shot=g.photo[1];
        int hp=g.enemies[0].hp;
        g.enemies[0].x=e->x+side*50*256;
        g.enemies[0].y=e->y;
        for(int t=0;t<40;t++)photo_step(&g,&g.photo[1]);
        assert(!g.photo[1].life && g.players[victim].health==100-MF_EUGENE_FLING_DAMAGE);
        assert(g.players[1-victim].health==100 && g.enemies[0].hp==hp && e->hp==10);
        g.photo[1]=shot;
        for(int j=0;j<2;j++){
            g.players[j].invulnerable=0;
            g.players[j].height=24*256;
        }
        for(int t=0;t<50;t++)photo_step(&g,&g.photo[1]);
        assert(!g.photo[1].life && g.players[victim].health==100-MF_EUGENE_FLING_DAMAGE);
        g.photo[1]=shot;g.photo[1].life=1;
        photo_step(&g,&g.photo[1]);
        assert(!g.photo[1].life);
        g.photo[1]=shot;
        mf_player *p=&g.players[0];
        recover_player(&g,0,1);p->y=e->y;
        p->x=e->x-side*36*256;p->height=0;p->attack=6;p->facing=side;
        player_hits(&g,p);
        assert(e->hp==9 && e->state==MF_ENEMY_HURT && mf_hud_enemy_slot(&g,0)==1);
        for(int t=0;t<16;t++)enemy_step(&g,1);
        assert(e->state==MF_ENEMY_IDLE);
        p->x=e->x-side*36*256;p->hit_mask=0;e->hp=1;
        player_hits(&g,p);
        assert(e->state==MF_ENEMY_DYING);
        photo_step(&g,&g.photo[1]);
        assert(g.photo[1].x==shot.x+side*MF_EUGENE_SHOT_SPEED);
        mf_section_init(&g,MF_SECTION_CASINO);
        assert(!g.photo[1].life && g.enemies[0].hp==10 && !g.enemies[1].hp);
    }
    puts("PASS Hank both directions, timed release, hit, jump, KO, detached photo, restart");
}

static void casino_ambush(void)
{
    const int thresholds[]={500,405,240,178};
    mf_game g;
    boot(&g,0);
    mf_casino_enter(&g);
    g.enemies[0].state=MF_ENEMY_ABSENT;
    g.casino_spawned=g.casino_due=g.casino_kos=10;
    for(int n=0;n<4;n++){
        g.camera=thresholds[n]+1;
        casino_progress(&g);
        assert(!mf_enemy_count(&g) && g.casino_due==10+n);
        --g.camera;
        casino_progress(&g);
        assert(mf_enemy_count(&g)==1 && g.casino_spawned==11+n);
        assert(g.enemy_class[0]==(n==1?MF_ENEMY_HANK:MF_ENEMY_SLIC_VIC));
        int x=g.enemies[0].x/256;
        assert(x>=16 && x<568 && abs_i(x-272)>=48);
        assert(x<g.camera || x>g.camera+320);
        g.enemies[0].state=MF_ENEMY_ABSENT;
        ++g.casino_kos;
    }
    g.players[0].x=272*256;g.players[0].y=190*256;
    g.players[1]=g.players[0];g.players[1].x=400*256;
    casino_door(&g);
    assert(!g.casino_fade);
    g.players[1].active=0;
    casino_door(&g);
    assert(!g.casino_fade);
    g.players[0].y=205*256;
    casino_door(&g);
    g.players[0].y=192*256;
    g.players[1].active=1;g.players[1].health=0;
    casino_door(&g);
    assert(g.casino_fade==1);
    puts("PASS casino four threshold crossings, offscreen entry, disconnect and living-only exit");
}

enum flyby_case { GROUNDED, CLEAR_JUMP, LATER_CLEAR, LATE_JUMP, EARLY_JUMP, COUNTER, LETHAL_BAT };
static void flyby_contact(mf_game g,int hero,int dir,enum flyby_case mode)
{
    mf_bruce *b=&g.brion;
    mf_player *p=&g.players[hero];
    unsigned none[2]={0},jump[2]={0};
    g.god_mode=g.hitstop=0;
    brion_enter(b,BN_PASS);
    b->timer=mode==EARLY_JUMP?0:BN_WAIT;b->height=BN_FLIGHT_HEIGHT;b->facing=dir;
    b->x=(560-dir*(mode>=COUNTER?64:288))*256;
    b->y=200*256;b->invulnerable=0;
    b->health=mode==LETHAL_BAT?15:75;
    g.players[1-hero].x=420*256;
    p->x=560*256;p->y=b->y;p->facing=-dir;
    p->height=p->vz=p->hurt=p->invulnerable=p->hit_mask=p->attack=p->bat=0;
    p->health=MF_PLAYER_MAX_HEALTH;
    if(mode>=COUNTER){
        p->bat=1;p->attack=MF_BAT_ACTIVE_FIRST;
        mf_game_step_coop(&g,none,none);
        assert(g.hitstop && g.spark && p->health==MF_PLAYER_MAX_HEALTH);
        assert(g.events&(mode==LETHAL_BAT?MF_COMBAT_CONNECT(hero):MF_COMBAT_NONKILL(hero)));
        if(mode==LETHAL_BAT){assert(!b->health && b->state==BN_HURT);return;}
        assert(b->health==60 && b->state==BN_BATTED && !b->height);
        int off=0;
        for(int t=0;t<60 && b->state==BN_BATTED;t++){
            assert(brion_pose(b)==20 && !b->hit_players);
            if((560*256-b->x)*dir>=224*256)off++;
            else if(b->timer>1)assert((560*256-b->x)*dir==64*256+(b->timer-1)*48*256/5);
            mf_game_step_coop(&g,none,none);
        }
        /* Half-step 17 clears the boundary. Finish step 18 to match
           the old endpoint, then retain all 19 recovery ticks. */
        assert(off==20 && b->state==BN_RUN_BACK);
        assert((560*256-b->x)*dir==64*256+9*96*256/5);
        for(int t=0;t<40 && b->state==BN_RUN_BACK;t++){
            assert(brion_pose(b)>=35 && brion_pose(b)<47);
            mf_game_step_coop(&g,none,none);
        }
        assert(b->state==BN_APPROACH && g.camera==400);
        return;
    }
    jump[hero]=MF_B;
    int press=mode==GROUNDED?-1:mode==LATE_JUMP?20:mode==LATER_CLEAR?16:6;
    for(int t=0;t<50;t++)
        mf_game_step_coop(&g,none,t==press?jump:none);
    assert(p->health==MF_PLAYER_MAX_HEALTH-((mode==CLEAR_JUMP || mode==LATER_CLEAR)?0:12));
}

static void aerial_check(mf_game g)
{
    mf_bruce *b=&g.brion;
    g.god_mode=0;
    for(int i=0;i<2;i++)if(living(&g.players[i]))
        for(int d=-1;d<=1;d+=2)
            for(int m=GROUNDED;m<=LETHAL_BAT;m++)flyby_contact(g,i,d,m);
    g.spawn_rng=1000;
    b->invulnerable=0;
    brion_enter(b,BN_HOVER);
    b->timer=47;
    brion_step(&g);
    assert(b->state==BN_RISE);
    for(int t=0;t<36;t++)brion_step(&g);
    for(int dir=-1;dir<=1;dir+=2){
        assert(b->state==BN_PASS && b->facing==dir && !brion_open(b));
        int lane=b->y;
        for(int j=0;j<2;j++){
            mf_player *p=&g.players[j];
            p->x=560*256;
            p->y=lane+(j?((lane>205*256?-24:24)*256):0);
            p->health=MF_PLAYER_MAX_HEALTH;
            p->height=p->invulnerable=p->hurt=0;
        }
        for(int t=0;t<75;t++){
            assert(brion_pose(b)==94 && b->y==lane && b->height==40);
            int ticks=clamp(t-18,0,57);
            assert(b->x==560*256+dir*(-288*256+ticks*51*256/5));
            brion_step(&g);
        }
        assert(g.players[0].health==MF_PLAYER_MAX_HEALTH-12);
        assert(g.players[1].health==MF_PLAYER_MAX_HEALTH);
    }
    assert(b->state==BN_RETURN && b->height==304);
    for(int i=0;i<120;i++)brion_step(&g);
    assert(b->state==BN_APPROACH && !b->height);
    for(int st=BN_DEPLOY;st<=BN_FOLD;st++){
        b->state=st;b->health=75;b->timer=4;
        brion_receive(b,1,0,1);
        assert(b->health==74 && b->state==st && b->timer==4);
        brion_receive(b,3,1,1);
        assert(b->health==(st==BN_PASS?59:71) && b->state==(st==BN_PASS?BN_BATTED:BN_HURT) && !b->height && !b->hit_players);
        b->state=st;
        brion_receive(b,71,0,1);
        assert(!b->health && b->state==BN_HURT);
    }
    puts("PASS locked flyby lanes, both swept passes, evasion, return and aerial interruption");
}

static void casino_play(int coop)
{
    mf_game g;
    boot(&g,coop);
    mf_stairwell_enter(&g);
    g.score=1234;
    for(int i=0;i<=coop;i++){
        g.stair_actor[i]=(mf_stair_actor){165,-148,7};
        g.players[i].health=83-i;
    }
    unsigned both[2]={MF_LEFT,MF_LEFT},none[2]={0};
    for(int t=0;t<8;t++)mf_game_step_coop(&g,both,none);
    assert(!g.stair_complete && !g.stair_fade);
    g.stair_kos=g.stair_arrivals=g.stair_quota;
    for(int t=0;t<8;t++)mf_game_step_coop(&g,both,none);
    assert(g.stair_complete && !g.stair_fade);
    unsigned enter[2]={coop?0:MF_UP,coop?MF_UP:0};
    mf_game_step_coop(&g,enter,enter);
    assert(g.casino_loading && g.stair_fade==1);
    for(int t=1;t<MF_STAIR_FADE_TICKS;t++)mf_game_step_coop(&g,both,none);
    assert(g.stair_fade==MF_STAIR_FADE_TICKS && !g.casino);
    mf_flame_fuel fuel=g.fuel[0];
    mf_casino_enter(&g);
    for(int t=0;t<MF_STAIR_FADE_TICKS;t++)mf_game_step_coop(&g,both,none);
    assert(g.casino && !g.stairwell && !g.stair_fade && !g.casino_loading);
    assert(!memcmp(&fuel,&g.fuel[0],sizeof fuel) && g.score==1234 && g.camera==1688);
    assert(mf_section_current(&g,MF_SECTION_STAIRWELL)==MF_SECTION_CASINO);
    for(int i=0;i<=coop;i++){
        assert(g.players[i].health==83-i && g.players[i].x==(1968-i*36)*256);
        assert(g.players[i].facing==-1);
    }
    assert(live_enemies(&g)==1 && g.enemy_class[0]==MF_ENEMY_HANK);
    assert(g.enemies[0].x/256+32<g.camera);
    int hp=g.players[0].health+g.players[1].health;
    for(int t=0;t<700 && hp==g.players[0].health+g.players[1].health;t++)
        mf_game_step_coop(&g,none,none);
    assert(hp>g.players[0].health+g.players[1].health);
    /* Restart, then beat Hank with player inputs at contact range. */
    mf_section_init(&g,MF_SECTION_CASINO);
    assert(g.camera==1688 && g.enemies[0].hp==10 && g.players[0].x==1968*256);
    g.god_mode=1;
    for(int t=0;t<1400 && g.enemies[0].hp>0;t++){
        unsigned keys[2]={0};
        for(int i=0;i<=coop;i++){
            int x=g.enemies[0].x-g.players[i].x,y=g.enemies[0].y-g.players[i].y;
            if(abs_i(y)>4*256)keys[i]|=y>0?MF_DOWN:MF_UP;
            if(abs_i(x)>34*256 || g.players[i].facing!=sign(x))keys[i]|=x>0?MF_RIGHT:MF_LEFT;
            else if(!(t%6))keys[i]|=MF_A;
        }
        mf_game_step_coop(&g,keys,keys);
    }
    assert(!g.enemies[0].hp && g.score>1234);
    mf_section_init(&g,MF_SECTION_CASINO);
    assert(g.casino_spawned==1 && g.casino_due==1);
    for(int t=0;t<80;t++)mf_game_step_coop(&g,none,none);
    for(int pass=0;pass<2;pass++){
        unsigned key=pass?MF_RIGHT:MF_LEFT;
        for(int t=0;t<1500;t++){
            int camera=g.camera;
            mf_game_step_coop(&g,(unsigned[]){key,key},none);
            assert(g.camera>=0 && g.camera<=1688 && abs_i(camera-g.camera)<=MF_WORLD_CAMERA_STEP);
            for(int j=0;j<=coop;j++)assert(g.players[j].y>=186*256 && g.players[j].y<=229*256);
        }
        assert(g.camera==(pass?1688:0) && g.casino && g.casino_due==14);
        assert(g.casino_spawned==2+coop && live_enemies(&g)==2+coop);
    }
    int score=g.score;
    int vics=0,hanks=0;
    for(int ko=0;ko<10;ko++){
        int slot=0;
        while(slot<3 && !g.enemies[slot].hp)slot++;
        assert(slot<3);
        mf_enemy *e=&g.enemies[slot];
        if(g.enemy_class[slot]==MF_ENEMY_HANK)++hanks;
        else {assert(g.enemy_class[slot]==MF_ENEMY_SLIC_VIC);++vics;}
        while(e->hp)fire_damage(&g,e,1,0);
        assert(e->state==MF_ENEMY_DYING);
        for(int t=0;t<85;t++)mf_game_step_coop(&g,none,none);
        assert(g.casino_spawned==clamp(3+coop+ko,0,10) && g.casino_kos==ko+1);
    }
    assert(vics==5 && hanks==5 && !live_enemies(&g) && g.score==score+10*MF_ENEMY_DEFEAT_SCORE);
    /* The queued suffix waits through a retreat. Walk all the way back
       to the extension, checking offscreen positions on the arrival tick. */
    for(int t=0;t<1500;t++){
        int before=g.casino_spawned;
        mf_game_step_coop(&g,both,none);
        assert(!g.casino_fade && g.casino_kos==10);
        if(g.casino_spawned>before){
            assert(g.camera<=568 && mf_enemy_count(&g)<=2+coop);
            for(int i=0;i<3;i++){
                mf_enemy *e=&g.enemies[i];
                if(!e->hp || e->grace<35)continue;
                int x=e->x/256;
                assert(x>=16 && x<568 && abs_i(x-272)>=40);
                assert(x<g.camera || x>g.camera+320);
                assert(e->y>=186*256 && e->y<=229*256);
            }
        }
    }
    assert(!g.camera && g.casino_spawned==12+coop);
    for(int j=0;j<=coop;j++){
        g.players[j].x=(262+20*j)*256;
        g.players[j].y=190*256;
    }
    for(int ko=10;ko<14;ko++){
        int slot=0;
        while(slot<3 && !g.enemies[slot].hp)slot++;
        assert(slot<3);
        if(g.enemy_class[slot]==MF_ENEMY_HANK)++hanks;
        else {assert(g.enemy_class[slot]==MF_ENEMY_SLIC_VIC);++vics;}
        while(g.enemies[slot].hp)fire_damage(&g,&g.enemies[slot],1,0);
        for(int t=0;t<85;t++){
            mf_game_step_coop(&g,none,none);
            assert(!g.casino_fade && g.casino_kos==ko+1);
        }
    }
    assert(g.casino_spawned==14 && hanks==6 && vics==8 && !mf_enemy_count(&g));
    assert(g.score==score+14*MF_ENEMY_DEFEAT_SCORE);
    /* A last kill under the arch is not an exit. Walk out, then back.
       In co-op Buck waits under the arch for Chuck. */
    unsigned away[2]={coop?0:MF_DOWN,MF_DOWN};
    unsigned approach[2]={coop?0:MF_UP,MF_UP};
    for(int t=0;t<30;t++)mf_game_step_coop(&g,away,none);
    assert(!g.casino_fade && g.casino_armed);
    for(int t=0;t<60 && !g.casino_fade;t++)mf_game_step_coop(&g,approach,none);
    assert(g.casino_fade==1);
    int frozen=g.ticks;
    for(int t=2;t<=54;t++){
        mf_game_step_coop(&g,both,both);
        assert(g.casino_fade==t && g.ticks==frozen && !g.events);
    }
    for(int t=0;t<120;t++)mf_game_step_coop(&g,both,none);
    assert(g.casino_fade==54 && g.ticks==frozen && g.casino_kos==14);
    mf_game before=g;
    mf_penthouse_enter(&g);
    assert(g.casino && g.penthouse && !g.camera && g.casino_kos==14 && !g.pent_kos);
    assert(g.score==before.score && !memcmp(g.fuel,before.fuel,sizeof g.fuel));
    for(int i=0;i<2;i++){
        assert(g.players[i].active==before.players[i].active);
        assert(g.players[i].health==before.players[i].health);
    }
    for(int t=54;t;t--){
        assert(g.casino_fade==t && !g.pent_spawned);
        mf_game_step_coop(&g,both,both);
    }
    int last=-72,peak=0;
    for(int t=0;t<1600 && !g.lift;t++){
        int n=g.pent_spawned;
        for(int j=0;j<=coop;j++)g.players[j].invulnerable=60;
        mf_game_step_coop(&g,none,none);
        int count=mf_enemy_count(&g);
        assert(!g.camera && count<=2+coop && g.casino_kos==14);
        if(count>peak)peak=count;
        if(n!=g.pent_spawned){
            assert(g.pent_spawned==n+1 && t-last>=72);
            last=t;
            int edge=0;
            for(int i=0;i<3;i++)if(g.enemies[i].grace>=35 && g.enemies[i].hp){
                assert(g.enemy_class[i]==MF_ENEMY_SLIC_VIC);
                int x=g.enemies[i].x/256;
                assert(x<0 || x>320);
                ++edge;
            }
            assert(edge==1);
        }
        if(count || g.pent_kos<6)assert(!g.lift);
        if(t>220 && !(t%80))for(int i=0;i<3;i++){
            mf_enemy *e=&g.enemies[i];
            if(!e->hp || e->x<0 || e->x>320*256)continue;
            while(e->hp)fire_damage(&g,e,1,0);
            if(g.pent_kos==6)e->timer=89;
            break;
        }
    }
    assert(g.lift==1 && g.pent_spawned==6 && g.pent_kos==6 && peak==2+coop);
    for(int i=0;i<=coop;i++)g.players[i].y=220*256;
    for(int t=0;t<80;t++)mf_game_step_coop(&g,none,none);
    assert(g.lift==MF_LIFT_OPEN);
    g.players[0].x=150*256;g.players[0].y=190*256;
    if(coop){
        mf_game_step_coop(&g,none,none);
        assert(g.lift==MF_LIFT_OPEN);
        mf_game alternate=g;
        mf_game_step_inputs(&alternate,none,none,1);
        assert(alternate.lift>MF_LIFT_OPEN);
        alternate=g;
        alternate.players[0].y=220*256;
        alternate.players[1].y=190*256;
        mf_game_step_inputs(&alternate,none,none,2);
        assert(alternate.lift>MF_LIFT_OPEN);
        alternate=g;alternate.players[1].health=0;
        mf_game_step_coop(&alternate,none,none);
        assert(alternate.lift>MF_LIFT_OPEN);
        g.players[1].x=174*256;g.players[1].y=190*256;
    }
    for(int t=0;t<200;t++)mf_game_step_coop(&g,none,none);
    assert(g.lift==MF_LIFT_END && !g.paused);
    before=g;
    mf_rooftop_enter(&g);
    assert(g.rooftop && !g.penthouse && !g.lift && !g.camera && !g.camera_floor);
    assert(g.score==before.score && !memcmp(g.fuel,before.fuel,sizeof g.fuel));
    for(int j=0;j<=coop;j++){
        assert(g.players[j].health==before.players[j].health && g.players[j].active);
        assert(g.players[j].x==(coop?118+44*j:140)*256 && g.players[j].y==(198+16*j)*256);
    }
    for(int t=54;t;t--){
        assert(g.casino_fade==t && g.ticks==before.ticks);
        mf_game_step_coop(&g,both,both);
    }
    mf_game_step_coop(&g,none,none);
    mf_game_step_coop(&g,none,(unsigned[]){MF_START,0});
    int stopped=g.ticks;
    for(int t=0;t<60;t++)mf_game_step_coop(&g,both,none);
    assert(g.paused && g.ticks==stopped && !g.camera);
    mf_game_step_coop(&g,none,(unsigned[]){MF_START,0});
    assert(!g.paused);
    unsigned directions[]={MF_UP,MF_RIGHT,MF_LEFT,MF_DOWN,MF_RIGHT,MF_LEFT};
    for(int leg=0;leg<6;leg++){
        unsigned held[2]={directions[leg],directions[leg]};
        mf_game_step_coop(&g,none,none);
        mf_game_step_coop(&g,held,held);
        mf_game_step_coop(&g,none,none);
        mf_game_step_coop(&g,held,held);
        int dir=leg==0?-2:leg==3?2:directions[leg]==MF_RIGHT?1:-1;
        for(int t=0;t<(dir==1?52:500);t++){
            int prev=g.camera;
            mf_game_step_coop(&g,held,none);
            assert(!mf_enemy_count(&g) && !g.lift && !g.casino_fade && g.rooftop);
            assert(g.camera>=0 && g.camera<=400 && abs_i(g.camera-prev)<=MF_WORLD_CAMERA_STEP);
            for(int j=0;j<=coop;j++){
                mf_player *actor=&g.players[j];
                int x=actor->x/256,y=actor->y/256;
                assert(g.dash[j].dir==dir && x>=26 && x<=694 && y<=229);
                assert(y>=(x<=264?186:x>=488?182:168));
            }
        }
        if(leg==0)assert(g.players[0].y==186*256);
        if(leg==3)assert(g.players[0].y==229*256);
        if(dir==1)assert(!g.brion.active && g.players[0].x>140*256);
        if(dir==-1)assert(!g.camera && g.players[0].x==26*256);
    }
    g.players[0].x=360*256;g.camera=200;
    if(coop)g.players[1].x=396*256;
    for(int t=0;t<90;t++)mf_game_step_coop(&g,(unsigned[]){MF_UP,MF_UP},none);
    assert(g.players[0].y==168*256);
    mf_game_step_coop(&g,none,(unsigned[]){MF_B,0});
    assert(g.players[0].height);
    for(int t=0;t<90;t++)mf_game_step_coop(&g,none,none);
    mf_game_step_coop(&g,(unsigned[]){MF_A,0},(unsigned[]){MF_A,0});
    assert(g.players[0].attack);
    for(int t=0;t<3600;t++)mf_game_step_coop(&g,none,none);
    assert(g.rooftop && !mf_enemy_count(&g) && !g.lift && !g.casino_fade && !g.victory_state);
    for(int t=0;t<300 && !g.brion.active;t++)
        mf_game_step_coop(&g,(unsigned[]){MF_RIGHT,MF_RIGHT},none);
    mf_bruce *boss=&g.brion;
    aerial_check(g);
    g.spawn_rng=1;
    assert(boss->active && boss->health==MF_BRUCE_MAX_HP && g.camera_floor==400);
    mf_game_step_coop(&g,none,(unsigned[]){MF_START,0});
    int frozen_pose=boss->timer;
    mf_game_step_coop(&g,none,none);
    assert(g.paused && boss->timer==frozen_pose);
    mf_game_step_coop(&g,none,(unsigned[]){MF_START,0});
    unsigned seen=0;

    for(int t=0;t<350;t++){
        mf_game_step_coop(&g,(unsigned[]){MF_LEFT,MF_LEFT},none);
        assert(g.camera==400 && g.players[0].x>=426*256);
        assert(brion_pose(boss)<123);
        seen|=1u<<boss->state;
        if(boss->state==BN_HOVER)assert(boss->height>=84);
        if(boss->state==BN_IMPACT)assert(boss->x==boss->land_x);
    }
    assert(seen&(1u<<BN_DIVE)); assert(seen&(1u<<BN_FOLD));
    mf_player *hero=&g.players[0];
    hero->health=MF_PLAYER_MAX_HEALTH;
    hero->invulnerable=hero->hurt=hero->height=0;
    g.god_mode=0;
    boss->x=hero->x+40*256;boss->y=hero->y;boss->facing=-1;
    brion_enter(boss,BN_PUNCH);boss->timer=21;
    brion_step(&g);
    assert(hero->health==MF_PLAYER_MAX_HEALTH);
    brion_step(&g);
    assert(hero->health<MF_PLAYER_MAX_HEALTH);
    hero->hurt=hero->bat=hero->attack_air=hero->hit_mask=0;
    hero->attack=8;hero->facing=1;
    boss->invulnerable=0;
    player_hits(&g,hero);
    assert(boss->health==MF_BRUCE_MAX_HP-1 && boss->state==BN_HURT);
    brion_receive(boss,3,1,1);
    assert(!brion_open(boss) && boss->state==BN_HURT);
    for(int t=0;t<28;t++){
        assert(!boss->height && brion_pose(boss)==(t<6?20:t<20?21:22));
        brion_step(&g);
    }
    assert(boss->state==BN_APPROACH && boss->invulnerable);
    boss->health=1;boss->invulnerable=hero->hit_mask=0;
    boss->x=hero->x+40*256;
    player_hits(&g,hero);
    assert(!boss->health && boss->state==BN_HURT);
    for(int t=0;t<54;t++){
        assert(boss->state==BN_HURT && !boss->height && !brion_open(boss));
        brion_step(&g);
    }
    assert(boss->state==BN_DEPLOY);
    for(int t=0;t<350;t++){
        mf_game_step_coop(&g,none,none);
        seen|=1u<<boss->state;
    }
    assert((seen&(1u<<BN_ESCAPE)) && boss->state==BN_BLACK && g.casino_fade==54 && !g.victory_state);
    printf("PASS rooftop %dP arrival, traversal, lock, pause, dive, punch, standing stagger and escape\n",coop+1);
    for(int i=0;i<6;i++){
        mf_section_init(&g,MF_SECTION_OPENING);
        assert(!g.casino && !g.in_arcade);
        mf_section_init(&g,MF_SECTION_STAIRWELL);
        assert(!g.casino && g.stairwell);
        mf_section_init(&g,MF_SECTION_CASINO);
        assert(g.casino && !g.casino_armed && !g.casino_fade && !g.stairwell && g.camera==1688 && g.players[1].active==coop);
    }
    mf_section_init(&g,MF_SECTION_LOBBY);
    assert(g.penthouse && !g.rooftop && !g.lift && !g.camera && g.players[1].active==coop);
    assert(g.players[0].x==130*256 && (!coop || g.players[1].x==190*256));
    for(int t=0;t<60;t++)mf_game_step_coop(&g,none,none);
    assert(g.pent_spawned && mf_enemy_count(&g));
    mf_section_init(&g,MF_SECTION_ROOF);
    assert(g.rooftop && g.camera==400 && !g.brion.active && g.players[1].active==coop);
    mf_game_step_coop(&g,none,none);
    for(int t=0;t<60 && !g.brion.active;t++)mf_game_step_coop(&g,none,none);
    assert(g.brion.active && g.brion.health==MF_BRUCE_MAX_HP && g.brion.state==BN_APPROACH);
    printf("PASS casino %dP door, fade, carry, 14 KOs (8 Vic + 6 Hank), exit approach and hold, free scroll, warps and restart\n",coop+1);
}

static void casino_supplies(int coop)
{
    mf_game g;
    boot(&g,coop);
    mf_casino_enter(&g);
    g.god_mode=1;
    unsigned none[2]={0};
    g.camera=868;
    assert(supply_x(&g,0)==1014 && supply_x(&g,1)==1054);
    g.players[0].x=974*256;
    g.players[0].y=186*256;
    g.players[0].facing=1;
    if(coop)g.players[1].x=1118*256;
    assert(supply_closed(&g,0) && supply_closed(&g,1)==coop);
    for(int i=0;i<2;i++){
        if(i && !coop){
            mf_game_step_coop(&g,none,(unsigned[]){0,MF_START});
            assert(supply_closed(&g,1));
            mf_game_step_inputs(&g,none,none,1);
            assert(!supply_closed(&g,1));
            mf_game_step_coop(&g,none,(unsigned[]){0,MF_START});
        }
        int x=supply_x(&g,i);
        g.players[0].x=(x-36)*256;
        g.players[0].y=186*256;
        g.players[1].x=1118*256;
        for(int t=0;t<90 && supply_closed(&g,i);t++){
            unsigned keys[2]={t%8?0:MF_A,0};
            mf_game_step_coop(&g,keys,keys);
        }
        assert(g.juice_cans[i].state==MF_JUICE_REVEALED);
        g.players[i].x=x*256;
        g.players[i].y=203*256;
        g.players[i].health=30;
        int glugs=0;
        for(int t=0;t<50;t++){
            mf_game_step_coop(&g,none,none);
            glugs+=g.juice_pickups;
        }
        assert(g.players[i].health==80 && glugs==1 && g.juice_cans[i].state==MF_JUICE_COLLECTED);
    }
    mf_game_step_inputs(&g,none,none,1);
    mf_game_step_coop(&g,none,(unsigned[]){0,MF_START});
    assert(!supply_closed(&g,0) && !supply_closed(&g,1));
    mf_section_init(&g,MF_SECTION_CASINO);
    assert(supply_closed(&g,0) && supply_closed(&g,1));
    puts("PASS casino cans, melee, healing, single GLUG requests, late join and restart");
}

static void casino_parity(void)
{
    mf_game a,b;
    boot(&a,0);mf_casino_enter(&a);
    a.players[0].x=510*256;a.players[0].y=212*256;
    a.camera=320;
    b=a;b.casino=0;
    for(int t=0;t<110;t++){
        unsigned held=t<6?0:t<11?MF_UP|MF_LEFT:t==11 || t==13?0:t<55?MF_LEFT:MF_RIGHT;
        unsigned press=t==12 || t==14?MF_LEFT:t==19?MF_B:t==23 || t==75?MF_A:0;
        for(int j=0;j<2;j++){
            mf_game *g=j?&b:&a;
            mf_player *p=&g->players[0];
            gesture_step(p,held,press);
            dash_input(g,0,held,press,1,1);
            player_step(g,0,held,press);
            if(t==14)assert(g->dash[0].dir);
            if(t==19)assert(g->running_jump[0]);
            update_camera(g);
        }
        assert(!memcmp(a.players,b.players,sizeof a.players) && a.camera==b.camera);
    }
    puts("PASS casino and arcade player motion parity");
}

static void stairwell_transition(int coop)
{
    mf_game g;
    beach_results_setup(&g,coop);
    g.beach.hits[0]=20;
    g.beach.hits[1]=20;
    g.camera=MF_HYBRID_END-320;
    for(int i=0;i<=coop;i++) {
        g.players[i].x=(MF_STAIR_TRIGGER_LEFT-68+68*i)*256;
        g.players[i].y=MF_DANCE_REAR*256;
    }
    if(!coop)g.players[0].x=MF_STAIR_TRIGGER_LEFT*256;
    mf_game_step(&g,0,0);
    assert(g.beach.results==MF_BEACH_RESULTS_TICKS && !g.stair_fade);
    while(g.beach.results) {
        mf_game_step(&g,MF_A,MF_A);
        assert(!g.stair_fade);
    }
    g.players[coop].y=MF_ARCADE_FRONT*256;
    mf_game_step(&g,0,0);
    assert(!g.stair_fade && g.beach.phase==BEACH_DONE && !live_enemies(&g));
    g.players[coop].x=MF_STAIR_TRIGGER_LEFT*256;
    g.players[coop].y=MF_STAIR_TRIGGER_FRONT*256;
    g.players[0].health=83;
    if(coop)g.players[1].health=60;
    g.score=1234;
    mf_game_step(&g,0,0);
    assert(g.stair_fade==1);
    int x=g.players[0].x,ticks=g.ticks;
    for(int i=1;i<=MF_STAIR_FADE_TICKS;i++)
        mf_game_step(&g,MF_LEFT|MF_A|MF_B,MF_A|MF_B|MF_START);
    assert(g.stair_fade==MF_STAIR_FADE_TICKS && !g.stairwell);
    assert(g.ticks==ticks && g.players[0].x==x && !g.paused);
    mf_stairwell_enter(&g); /* The Saturn loader commits after audio drains. */
    for(int i=0;i<MF_STAIR_FADE_TICKS;i++)
        mf_game_step(&g,MF_RIGHT,0);
    assert(!g.stair_fade && g.stairwell && g.stair_actor[0].x==46 && g.stair_actor[0].edge==0);
    assert(g.players[0].health==83 && g.players[1].active==coop && g.score==1234);
    if(coop)assert(g.players[1].health==60 && g.stair_actor[1].x==82 && g.stair_actor[1].edge==0);
    assert(g.camera==0 && !g.stair_fade && !live_enemies(&g));
    assert(mf_section_current(&g,MF_SECTION_DANCE_FLOOR)==MF_SECTION_STAIRWELL);
    mf_section_init(&g,MF_SECTION_STAIRWELL);
    assert(g.stair_actor[0].x==46 && g.stair_actor[0].edge==0 && g.players[0].health==83 && g.score==1234);
    if(coop)assert(g.players[1].active && g.players[1].health==60);
    printf("PASS %s stairwell gate, locked fades, persistent state, room bounds and checkpoint restart\n",
           coop?"co-op Chuck-led":"solo Buck-led");
}

/* Submit the real room through the same SGL mock used for the arcade bank. */
#define MF_ARCADE_ENEMY_BANK 1
#include "../enemy_banks/jo/jo.h"
#undef MF_ARCADE_ENEMY_BANK
#include "stairwell_draw.h"

unsigned short mf_stair_texture[MF_STAIR_MATERIALS];
static struct {SPRITE quad;int key;} stair_commands[320];
static unsigned stair_material_seen;
static unsigned stair_command_count;

bool slSetSprite(SPRITE *quad,FIXED depth)
{
    assert(stair_command_count<sizeof stair_commands/sizeof *stair_commands);
    if(quad->CTRL==FUNC_Texture) {
        unsigned material=quad->SRCA-9000u;
        assert(material<MF_STAIR_MATERIALS && quad->SIZE==mf_stair_texture_cmd_size(material));
        assert(quad->PMOD==(ECdis|(material==MF_STAIR_POST?0:SPdis)|(5<<3)) && !quad->GRDA);
        if(material==MF_STAIR_FASCIA) {
            assert(quad->SIZE==((32/8<<8)|14));
            assert(quad->YD-quad->YA==34 && quad->YC-quad->YB==34);
        }
        if(material==MF_STAIR_POST) {
            assert(quad->XA==quad->XD && quad->XB==quad->XC);
            assert(quad->YD-quad->YA==46 && quad->YC-quad->YB==46);
        }
        assert(quad->XA<=quad->XB && quad->XD<=quad->XC);
        stair_material_seen|=1u<<material;
    }
    stair_commands[stair_command_count].quad=*quad;
    stair_commands[stair_command_count++].key=depth/65536;
    return true;
}

static int stair_covers(SPRITE q,int x,int y)
{
    const int xs[]={q.XA,q.XB,q.XC,q.XD},ys[]={q.YA,q.YB,q.YC,q.YD};
    int positive=0,negative=0;
    for(int i=0;i<4;i++) {
        int j=(i+1)%4;
        int cross=(xs[j]-xs[i])*(y-ys[i])-(ys[j]-ys[i])*(x-xs[i]);
        positive|=cross>0;negative|=cross<0;
    }
    return !(positive && negative);
}

static int stair_occluded(mf_stair_actor actor,int camera_x,int camera_y,int height)
{
    mf_stair_point p=mf_stairwell_feet(actor);
    int x=mf_stair_screen_x(p.x,p.depth)-camera_x-160;
    int y=mf_stair_screen_y(p.depth,p.elevation)+camera_y-120-height;
    int key=mf_stair_actor_key(actor);
    for(unsigned i=0;i<stair_command_count;i++)
        if(stair_commands[i].key<key && stair_covers(stair_commands[i].quad,x,y))return 1;
    return 0;
}

static void stairwell_slab_faces(void)
{
    int risers=0;
    for(int edge=0;edge<MF_STAIR_EDGES;edge++) {
        mf_stair_point a=mf_stair_nodes[edge],b=mf_stair_nodes[edge+1];
        if(a.elevation!=b.elevation)continue;
        int x=(a.x+b.x)/2,depth=(a.depth+b.depth)/2;
        int across=a.depth!=b.depth;
        int face_x=across?x+mf_stair_landing_out(x):x;
        int face_depth=across?depth:depth+MF_STAIR_WIDTH;
        int screen_x=mf_stair_screen_x(x,depth),screen_y=mf_stair_screen_y(depth,a.elevation);
        int cx=clamp(screen_x-160,0,MF_STAIR_CAMERA_X);
        int cy=clamp(155-screen_y,0,MF_STAIR_CAMERA_Y);
        int fx=mf_stair_screen_x(face_x,face_depth)-cx-160;
        int fy=mf_stair_screen_y(face_depth,a.elevation)+cy-120;
        int deck=0,face=0;
        stair_command_count=0;
        stairwell_draw(cx,cy);
        for(unsigned i=0;i<stair_command_count;i++){
            SPRITE q=stair_commands[i].quad;
            int material=q.SRCA? q.SRCA-9000:-1;
            if(material==MF_STAIR_FASCIA && q.XA==q.XD && q.XB==q.XC &&
               q.YD-q.YA==MF_STAIR_SLAB_HEIGHT && q.YC-q.YB==MF_STAIR_SLAB_HEIGHT &&
               stair_covers(q,fx,fy+MF_STAIR_SLAB_HEIGHT/2))face=1;
            if(material==MF_STAIR_LANDING_MAT &&
               stair_covers(q,screen_x-cx-160,screen_y+cy-120)){
                assert(stair_commands[i].key>mf_stair_actor_key((mf_stair_actor){x,depth,edge}));
                deck=1;
            }
            assert(q.CTRL==FUNC_Texture);
            risers+=material==MF_STAIR_RISER && q.XA==q.XD && q.XB==q.XC &&
                q.YD-q.YA>=7 && q.YD-q.YA<=8;
        }
        assert(deck && face);
    }
    assert(risers);
    assert(mf_stair_screen_x(200,64)-mf_stair_screen_x(200,-64)==16);
    puts("PASS five slabs: existing deck support, upright 34-pixel faces, underside planes and vertical riser lips");
}

static void stairwell_terminals(void)
{
    for(int edge=1;edge<8;edge++)for(int end=0;end<2;end++){
        mf_stair_point p=mf_stair_nodes[edge+end];
        mf_stair_point a=mf_stair_nodes[edge],b=mf_stair_nodes[edge+1];
        if(a.depth!=b.depth){
            p.x+=mf_stair_landing_out(p.x);
            p.depth+=(end?1:-1)*sign(b.depth-a.depth)*MF_STAIR_WIDTH;
        }else p.depth+=MF_STAIR_WIDTH;
        int x=mf_stair_screen_x(p.x,p.depth),y=mf_stair_screen_y(p.depth,p.elevation);
        for(int offset=-40;offset<=40;offset+=40){
            int cx=clamp(x-160+offset,0,MF_STAIR_CAMERA_X);
            int cy=clamp(145-y+offset,0,MF_STAIR_CAMERA_Y);
            int px=x-cx-160,py=y+cy-120,posts=0,rails=0,key=0;
            stair_command_count=0;
            stairwell_draw(cx,cy);
            for(unsigned i=0;i<stair_command_count;i++){
                SPRITE q=stair_commands[i].quad;
                if(q.SRCA==mf_stair_texture[MF_STAIR_POST] && q.XA+3==px && q.YD==py){
                    posts++;
                    key=stair_commands[i].key;
                }
                if(q.SRCA==mf_stair_texture[MF_STAIR_RAIL] &&
                   stair_covers(q,px,py-MF_STAIR_RAIL_HEIGHT))rails++;
            }
            assert(posts==1 && rails);
            for(unsigned i=0;i<stair_command_count;i++){
                SPRITE q=stair_commands[i].quad;
                if(q.SRCA==mf_stair_texture[MF_STAIR_LANDING_MAT] && stair_commands[i].key<key)
                    assert(!stair_covers(q,px,py-2));
            }
        }
    }
}

enum { RESET_CHORD=MF_START|MF_A|MF_B|MF_C };
#include "stairwell_input.h"
static void stair_input_test(void)
{
    stair_history history={0};
    unsigned start=~0u-4,last=start,lost=0,pads[2];
    assert(stair_pack(RESET_CHORD|MF_X,RESET_CHORD|MF_X,1)==65536);
    for(unsigned i=1;i<=10;i++){
        unsigned a=(i==2 || i==4)?MF_A:0;
        unsigned b=i==2?MF_B:0;
        stair_publish(&history,start+i,stair_pack(MF_LEFT|a,a,1),
                      stair_pack(MF_RIGHT|b,b,i!=7));
    }
    for(unsigned batch=0;batch<3;batch++){
        unsigned n=stair_batch(start+10,&last,&lost);
        assert(n==(batch==0?6u:batch==1?4u:0u));
        for(unsigned j=1;j<=n;j++){
            unsigned seq=last-n+j,i=seq-start;
            assert(stair_read(&history,seq,pads));
            assert(pads[0]==65536u+MF_LEFT+((i==2 || i==4)?257u*MF_A:0u));
            assert(pads[1]==(i==7?0u:65536u+MF_RIGHT+(i==2?257u*MF_B:0u)));
        }
    }
    assert(!lost && last==start+10);
    for(unsigned i=1;i<=18;i++)stair_publish(&history,last+i,i,0);
    assert(!stair_read(&history,last+1,pads));
    assert(stair_batch(start+28,&last,&lost)==6 && lost==6 && last==start+22);
    assert(stair_batch(start+28,&last,&lost)==6 && lost==6 && last==start+28);
}

static void stairwell_projection(void)
{
    int lower_only=0,under=0,three_in_view=0;
    stair_input_test();
    unsigned peak=0,total=0;
    for(int i=0;i<MF_STAIR_MATERIALS;i++)mf_stair_texture[i]=9000+i;
    for(int x=0;x<=MF_STAIR_CAMERA_X;x++)
        for(int y=0;y<=MF_STAIR_CAMERA_Y;y++) {
            stair_command_count=0;
            stairwell_draw(x,y);
            assert(stair_command_count==stair_submitted && !stair_rejected);
            total+=stair_command_count;
            if(stair_command_count>peak)peak=stair_command_count;
            int visible=0;
            for(int edge=1;edge<=5;edge+=2) {
                mf_stair_point a=mf_stair_nodes[edge];
                int key=mf_stair_depth_key(a.depth,a.elevation)+12;
                for(unsigned i=0;i<stair_command_count;i++)
                    if(stair_commands[i].key==key && stair_commands[i].quad.SRCA==mf_stair_texture[MF_STAIR_TREAD_MAT])visible|=1<<edge;
            }
            three_in_view|=visible==((1<<1)|(1<<3)|(1<<5));
        }
    for(int edge=1;edge<=5;edge+=2)
        for(int t=3;t<MF_STAIR_EDGE;t+=MF_STAIR_TREAD) {
            mf_stair_point p=mf_stairwell_point(edge,t);
            mf_stair_actor actor={p.x,p.depth+12,edge};
            p=mf_stairwell_feet(actor);
            int x=mf_stair_screen_x(p.x,p.depth),y=mf_stair_screen_y(p.depth,p.elevation);
            int camera_x=clamp(x-160,0,MF_STAIR_CAMERA_X);
            int camera_y=clamp(150-y,0,MF_STAIR_CAMERA_Y);
            stair_command_count=0;
            stairwell_draw(camera_x,camera_y);
            int key=mf_stair_depth_key(mf_stair_nodes[edge].depth,mf_stair_nodes[edge].elevation)+12;
            int support=0;
            for(unsigned i=0;i<stair_command_count;i++)
                if(stair_commands[i].key==key &&
                   stair_covers(stair_commands[i].quad,x-camera_x-160,y+camera_y-120))support=1;
            assert(support);
            if(edge==1) {
                int body=stair_occluded(actor,camera_x,camera_y,68);
                int legs=stair_occluded(actor,camera_x,camera_y,12);
                lower_only|=legs && !body;
                under|=body && !stair_occluded(actor,camera_x,camera_y,0);
            }
        }
    assert(mf_stair_actor_key((mf_stair_actor){260,MF_STAIR_REAR_DEPTH,1})>
           mf_stair_actor_key((mf_stair_actor){260,MF_STAIR_REAR_DEPTH,5}));
    assert(mf_stair_actor_key((mf_stair_actor){260,MF_STAIR_FRONT_DEPTH,3})<
           mf_stair_actor_key((mf_stair_actor){260,MF_STAIR_REAR_DEPTH,5}));
    assert(lower_only && under && three_in_view && peak==229 && total==14809558 && stair_cache->count==408);
    assert(stair_material_seen==(1u<<MF_STAIR_MATERIALS)-1);
    stairwell_slab_faces(); stairwell_terminals();
    printf("PASS textured stairwell VDP1: %u peak commands, tread support, lower-body mask, underpass and three flights in view\n",peak);
}

static void stair_input(mf_game *g,unsigned button,int ticks)
{
    while(ticks--) {
        int x=g->stair_camera_x,y=g->camera;
        mf_stair_point feet=mf_stairwell_feet(g->stair_actor[0]);
        mf_game_step(g,button,0);
        mf_stair_point next=mf_stairwell_feet(g->stair_actor[0]);
        assert(abs_i(next.elevation-feet.elevation)<=8);
        assert(abs_i(g->stair_camera_x-x)<=4 && abs_i(g->camera-y)<=2);
        assert(g->stair_camera_x>=0 && g->stair_camera_x<=MF_STAIR_CAMERA_X);
        assert(g->camera>=0 && g->camera<=MF_STAIR_CAMERA_Y);
    }
}

static void stairwell_traversal(void)
{
    mf_game g;
    beach_results_setup(&g,0);
    mf_stairwell_enter(&g);
    g.stair_arrivals=g.stair_quota;g.stair_kos=g.stair_quota;
    stair_input(&g,MF_DOWN,25);
    assert(g.stair_actor[0].depth==MF_STAIR_REAR_DEPTH+MF_STAIR_WIDTH);
    stair_input(&g,MF_UP,20);
    stair_input(&g,MF_RIGHT,180);
    assert(g.stair_actor[0].edge==2 && g.stair_camera_x>0);
    stair_input(&g,MF_DOWN,85);
    stair_input(&g,MF_LEFT,162);
    assert(g.stair_actor[0].edge==4 && g.stair_actor[0].depth==MF_STAIR_FRONT_DEPTH-1);
    stair_input(&g,MF_UP,85);
    stair_input(&g,MF_RIGHT,162);
    assert(g.stair_actor[0].edge==6 && mf_stairwell_feet(g.stair_actor[0]).elevation==360);
    stair_input(&g,MF_UP,56);
    stair_input(&g,MF_LEFT,162);
    assert(g.stair_actor[0].edge==7 && g.stair_actor[0].x==MF_STAIR_LEFT);
    stair_input(&g,MF_RIGHT,162);
    stair_input(&g,MF_DOWN,56);
    stair_input(&g,MF_LEFT,162);
    assert(g.stair_actor[0].edge==4 && g.stair_actor[0].depth==MF_STAIR_REAR_DEPTH);
    stair_input(&g,MF_DOWN,85);
    stair_input(&g,MF_RIGHT,162);
    stair_input(&g,MF_UP,85);
    stair_input(&g,MF_LEFT,210);
    assert(g.stair_actor[0].edge==0 && g.stair_actor[0].x==24 && !g.camera && !g.stair_camera_x);

    beach_results_setup(&g,1);
    mf_stairwell_enter(&g);
    g.stair_arrivals=g.stair_quota;g.stair_kos=g.stair_quota;
    for(int i=0;i<180;i++)mf_game_step_coop(&g,(unsigned[]){0,MF_RIGHT},(unsigned[]){0,0});
    assert(g.stair_actor[1].edge==1 && g.stair_actor[1].x<MF_STAIR_RIGHT);
    assert(g.stair_actor[1].x-g.stair_actor[0].x<=MF_STAIR_COOP_X+3);
    g.stair_actor[0]=(mf_stair_actor){MF_STAIR_RIGHT-20,MF_STAIR_REAR_DEPTH,1};
    g.stair_actor[1]=(mf_stair_actor){MF_STAIR_RIGHT-26,MF_STAIR_FRONT_DEPTH,3};
    for(int i=0;i<200;i++)mf_game_step_coop(&g,(unsigned[]){0,MF_LEFT},(unsigned[]){0,0});
    assert(g.stair_actor[0].edge==1 && g.stair_actor[1].edge==3 && g.stair_actor[1].x>MF_STAIR_LEFT);
    for(int i=0;i<MF_PLAYERS;i++){
        mf_stair_point p=mf_stairwell_feet(g.stair_actor[i]);
        int y=mf_stair_screen_y(p.depth,p.elevation)+g.camera;
        assert(y>=110 && y<=218);
    }
    puts("PASS expanded switchbacks: all surfaces both ways, lateral clearance, continuous rise, two-axis tracking and co-op framing");
}

static void stair_fixture_enemy(mf_game *g,int kind,mf_stair_actor at)
{
    g->stair_enemy[0]=at;
    g->enemy_class[0]=kind;
    g->enemies[0]=(mf_enemy){.x=at.x*256,.y=at.depth*256,.hp=MF_ENEMY_MAX_HP,
        .facing=-1,.target=-1,.state=MF_ENEMY_RECOVER,.timer=10000};
}

static void stairwell_moves(void)
{
    for(int player=0;player<2;player++) {
        mf_game g;
        beach_results_setup(&g,player);
        mf_stairwell_enter(&g);g.stair_arrivals=g.stair_quota;
        g.stair_actor[player]=(mf_stair_actor){135,-64,1};
        stair_fixture_enemy(&g,MF_ENEMY_RICKY,(mf_stair_actor){161,-64,1});
        unsigned held[2]={0},pressed[2]={0};
        mf_player *p=&g.players[player];
        mf_game_step_coop(&g,held,pressed);
        held[player]=pressed[player]=MF_A;
        mf_game_step_coop(&g,held,pressed);
        held[player]=pressed[player]=0;
        for(int i=0;i<25;i++)mf_game_step_coop(&g,held,pressed);
        assert(g.enemies[0].hp==MF_ENEMY_MAX_HP-1);
        held[player]=pressed[player]=MF_B;
        mf_game_step_coop(&g,held,pressed);
        assert(p->height>0 && p->vz>0);
        held[player]=pressed[player]=MF_A;
        mf_game_step_coop(&g,held,pressed);
        assert(p->attack_air);
        held[player]=pressed[player]=0;
        for(int i=0;i<52;i++)mf_game_step_coop(&g,held,pressed);
        assert(!p->height && !p->vz && g.stair_actor[player].edge==1);
        assert(g.enemies[0].hp==MF_ENEMY_MAX_HP-3);
        stair_fixture_enemy(&g,MF_ENEMY_RICKY,(mf_stair_actor){178,-64,1});
        held[player]=pressed[player]=MF_RIGHT;
        mf_game_step_coop(&g,held,pressed);
        held[player]=pressed[player]=0;
        mf_game_step_coop(&g,held,pressed);
        held[player]=pressed[player]=MF_RIGHT|MF_A;
        mf_game_step_coop(&g,held,pressed);
        assert(p->bat);
        held[player]=pressed[player]=0;
        for(int i=0;i<42;i++)mf_game_step_coop(&g,held,pressed);
        assert(g.enemies[0].hp==MF_ENEMY_MAX_HP-3);

        g.stair_actor[player]=(mf_stair_actor){142,-64,1};
        stair_fixture_enemy(&g,MF_ENEMY_RICKY,(mf_stair_actor){185,-64,1});
        held[player]=pressed[player]=MF_A;
        mf_game_step_coop(&g,held,pressed);
        pressed[player]=0;
        int used=0;
        for(int i=0;i<125;i++){
            mf_game_step_coop(&g,held,pressed);
            used|=mf_torch_active(p);
        }
        assert(used && g.enemies[0].hp<MF_ENEMY_MAX_HP);
    }
    puts("PASS Buck and Chuck stair punches, jump kick/landing, running bat and fuel-driven torch");
}

static void stairwell_vertical_contacts(void)
{
    mf_game g;
    beach_results_setup(&g,0);
    mf_stairwell_enter(&g);
    g.stair_actor[0]=(mf_stair_actor){150,-64,1};
    mf_player *p=&g.players[0];
    p->x=150*256;p->y=-64*256;p->facing=1;p->attack=6;
    stair_fixture_enemy(&g,MF_ENEMY_RICKY,(mf_stair_actor){175,-64,5});
    player_hits(&g,p);
    assert(g.enemies[0].hp==MF_ENEMY_MAX_HP && !p->hit_mask);
    g.stair_actor[0]=(mf_stair_actor){402,-64,1};
    p->x=402*256;
    stair_fixture_enemy(&g,MF_ENEMY_RICKY,(mf_stair_actor){426,-64,2});
    player_hits(&g,p);
    assert(g.enemies[0].hp==MF_ENEMY_MAX_HP-1);
    player_hits(&g,p);
    assert(g.enemies[0].hp==MF_ENEMY_MAX_HP-1);
    puts("PASS stacked flights reject melee, adjoining landing accepts one confirmed hit");
}

static void stairwell_entrances(void)
{
    mf_game g;
    beach_results_setup(&g,0);
    mf_stairwell_enter(&g);
    int seen=0;
    g.players[0].invulnerable=240;
    for(int tick=0;tick<180 && g.stair_actor[0].edge<2;tick++){
        mf_game_step(&g,MF_RIGHT,0);
        if(!g.stair_arrivals)continue;
        mf_stair_actor r=g.stair_enemy[0];
        int sx=mf_stair_screen_x(r.x,r.depth)-g.stair_camera_x;
        if(!seen)assert(sx>=356);
        seen=1;
        if(g.stair_actor[0].x<367)assert(r.edge==2 && r.x>=419);
        if(g.stair_actor[0].x>=367)assert(sx<320 && r.x>=380);
    }
    assert(seen && g.stair_actor[0].edge==2);
    for(int run=0;run<=1;run++)for(int direction=-1;direction<=1;direction+=2){
        mf_stairwell_enter(&g);
        g.stair_arrivals=g.stair_quota;
        g.stair_actor[0]=(mf_stair_actor){250,-64,1};
        unsigned key=direction>0?MF_RIGHT:MF_LEFT;
        stair_input(&g,0,6);
        mf_game_step(&g,key,key);
        mf_game_step(&g,0,0);
        mf_game_step(&g,key,run?key:0);
        int before=g.players[0].x;
        stair_input(&g,key,10);
        assert((g.players[0].x-before)*direction==10*(run?795:576));
        g.stair_actor[0]=(mf_stair_actor){65,-64,0};
        stair_input(&g,key,5);
        before=g.players[0].x;
        stair_input(&g,key,1);
        assert((g.players[0].x-before)*direction==(run?795:576));
    }

    for(int edge=0;edge<=7;edge++)for(int t=0;t<=128;t+=2){
        mf_stairwell_enter(&g);
        mf_stair_point p=mf_stairwell_point(edge,t);
        g.stair_actor[0]=stair_footprint((mf_stair_actor){p.x,p.depth,edge});
        p=mf_stairwell_feet(g.stair_actor[0]);
        g.players[0].x=p.x*256;g.players[0].y=p.depth*256;
        for(int n=0;n<240;n++)stair_camera(&g);
        g.stair_highwater=7;g.stair_arrivals=9;
        stair_progress(&g);
        assert(g.stair_arrivals==10);
        mf_stair_actor r=g.stair_enemy[0];
        int sx=mf_stair_screen_x(r.x,r.depth)-g.stair_camera_x;
        assert(sx<=-44 || sx>=364);
        for(int n=0;n<2000 && g.enemies[0].state!=MF_ENEMY_WINDUP;n++){
            stair_progress(&g);enemy_step(&g,0);
        }
        assert(g.enemies[0].state==MF_ENEMY_WINDUP);
    }
    int directions=0;
    for(int edge=1;edge<=7;edge++)for(int seed=1;seed<=12;seed++){
        mf_stairwell_enter(&g);
        mf_stair_point p=mf_stairwell_point(edge,64);
        g.stair_actor[0]=stair_footprint((mf_stair_actor){p.x,p.depth,edge});
        p=mf_stairwell_feet(g.stair_actor[0]);
        g.players[0].x=p.x*256;g.players[0].y=p.depth*256;
        for(int t=0;t<240;t++)stair_camera(&g);
        g.stair_rng=seed;g.stair_arrivals=1;
        stair_progress(&g);
        assert(g.stair_arrivals==2);
        mf_stair_actor at=g.stair_enemy[0];
        int x=mf_stair_screen_x(at.x,at.depth)-g.stair_camera_x;
        int y=mf_stair_screen_y(at.depth,g.stair_flight[0].z/16)+g.camera;
        assert(x<=-28 || x>=348 || y<=-12);
        directions|=x<=-28?1:x>=348?2:4;
        int visible=0;
        for(int t=0;t<900 && g.enemies[0].state!=MF_ENEMY_WINDUP;t++){
            enemy_step(&g,0);
            at=g.stair_enemy[0];
            int z=g.stair_flight[0].z/16;
            assert(!stair_solid(at.x,at.depth,z,z+24,5));
            x=mf_stair_screen_x(at.x,at.depth)-g.stair_camera_x;
            y=mf_stair_screen_y(at.depth,z)+g.camera;
            if(x>=20 && x<=300 && y>=24 && y<=224)visible++;
        }
        assert(visible>=16 && g.enemies[0].state==MF_ENEMY_WINDUP);
    }
    assert(directions==7);
    puts("PASS moving-camera Ricky entry, bidirectional walk/run ratios, three airborne approaches and readable first dives");
}

static void stairwell_retries(void)
{
    mf_game g;
    beach_results_setup(&g,0);
    mf_stairwell_enter(&g);
    /* Force the preferred opening behind the right admission margin.
       Each legal pan still has a concealed side route for either class. */
    for(int edge=0;edge<8;edge++)for(int pan=0;pan<=MF_STAIR_CAMERA_X;pan++){
        g.stair_camera_x=pan;
        for(int rat=0;rat<2;rat++)for(int side=-1;side<=1;side+=2){
            mf_stair_point p=mf_stairwell_point(edge,64);
            mf_stair_actor a=stair_clamp((mf_stair_actor){p.x,p.depth+30*side,edge});
            g.stair_rng=1; /* side search */
            assert(stair_entry(&g,&a,rat));
            int x=mf_stair_screen_x(a.x,a.depth)-pan;
            assert(x<=-(rat?28:44) || x>=320+(rat?28:44));
        }
    }
    g.stair_actor[0]=(mf_stair_actor){367,-64,1};
    g.stair_camera_x=240;
    stair_progress(&g);
    assert(g.stair_arrivals==1 && !g.stair_kos && g.stair_owned==1);
    g.enemies[0].state=MF_ENEMY_ABSENT;
    g.enemies[0].hp=1;
    for(int t=g.stair_next;t>0;t--)stair_progress(&g);
    assert(g.stair_arrivals==1 && g.enemies[0].hp==1 && live_enemies(&g)==1);
    /* Freeze an actor well outside the frame, including after all
       admissions. Recovery must re-enter without consuming another KO. */
    g.stair_enemy[0]=(mf_stair_actor){24,-64,0};
    g.stair_arrivals=g.stair_quota;
    for(int t=0;t<600;t++)stair_progress(&g);
    assert(g.stair_enemy[0].x!=24 && !g.stair_kos && g.enemies[0].hp==1);
    assert(g.stair_arrivals==g.stair_quota && !g.stair_complete);
    mf_stairwell_enter(&g);
    assert(!g.stair_owned && !g.stair_wait && !g.stair_hidden[0] && !live_enemies(&g));
}

static void stairwell_rail_limits(void)
{
    int n=0;
    for(int edge=0;edge<8;edge++)for(int t=0;t<=128;t+=2)for(int lateral=-48;lateral<=48;lateral+=3){
        mf_stair_point p=mf_stairwell_point(edge,t);
        int across=edge==2||edge==4||edge==6;
        mf_stair_actor a=stair_footprint(stair_clamp((mf_stair_actor){p.x+(across?lateral:0),p.depth+(across?0:lateral),edge}));
        for(int dir=-1;dir<=1;dir++)for(int up=-1;up<=1;up++)for(int k=0;k<2;k++){
            mf_stair_actor b=a;
            int x=b.x*256+127,d=b.depth*256+127;
            stair_ground_motion(&b,&x,&d,dir*(k?795:576),up*384);
            mf_stair_actor bound=stair_footprint(stair_clamp(b));
            assert(bound.x==b.x && bound.depth==b.depth && (x>>8)==b.x && (d>>8)==b.depth);
            n++;
        }
    }
    printf("PASS %d stairwell footprint steps\n",n);


    for(int edge=1;edge<8;edge++){
        mf_game g;
        beach_results_setup(&g,1);mf_stairwell_enter(&g);
        g.stair_arrivals=g.stair_quota;
        mf_stair_point a=mf_stair_nodes[edge],b=mf_stair_nodes[edge+1];
        int across=a.depth!=b.depth,near=a.depth>b.depth?a.depth:b.depth;
        for(int j=0;j<2;j++){
            mf_stair_point p=mf_stairwell_point(edge,64);
            if(across)p.x+=mf_stair_landing_out(a.x)/2;
            g.stair_actor[j]=(mf_stair_actor){p.x,p.depth,edge};
            g.players[j].x=p.x*256;g.players[j].y=p.depth*256;
        }
        for(int t=0;t<145;t++){
            unsigned key=MF_DOWN;
            if(across && t<24)key=a.x==MF_STAIR_LEFT?MF_LEFT:MF_RIGHT;
            unsigned press=t==8 || t==103?MF_B:0;
            mf_game_step_coop(&g,(unsigned[]){key,key},(unsigned[]){press,press});
            for(int j=0;j<2;j++){
                mf_stair_actor at=g.stair_actor[j];
                assert(at.edge==edge && at.depth+8<=near+MF_STAIR_WIDTH-4);
                if(across)assert(abs_i(at.x-a.x)+13<=MF_STAIR_LANDING-3);
            }
        }
        for(int j=0;j<2;j++)assert(g.stair_actor[j].depth==near+18);
    }
}

static void stairwell_pace(void)
{
    mf_game g;
    for(int j=0;j<2;j++)for(int edge=0;edge<8;edge++)
    for(int run=0;run<2;run++)for(int dir=-1;dir<=1;dir+=2){
        beach_results_setup(&g,j);
        mf_stairwell_enter(&g);
        g.stair_arrivals=g.stair_quota;
        mf_stair_point p=mf_stairwell_point(edge,64);
        if(edge==2 || edge==6){p.x+=16;p.depth=-64;}
        if(edge==4){p.x-=16;p.depth=64;}
        for(int i=0;i<=j;i++){
            g.stair_actor[i]=(mf_stair_actor){p.x,p.depth,edge};
            g.players[i].x=p.x*256;g.players[i].y=p.depth*256;
        }
        unsigned key=dir>0?MF_RIGHT:MF_LEFT,held[2]={0},pressed[2]={0};
        for(int t=0;t<6;t++)mf_game_step_coop(&g,held,pressed);
        held[j]=pressed[j]=key;
        mf_game_step_coop(&g,held,pressed);
        held[j]=pressed[j]=0;
        mf_game_step_coop(&g,held,pressed);
        held[j]=key;pressed[j]=run?key:0;
        mf_game_step_coop(&g,held,pressed);
        pressed[j]=0;
        int before=g.players[j].x;
        for(int t=0;t<3;t++)mf_game_step_coop(&g,held,pressed);
        assert(g.stair_actor[j].edge==edge && dir*(g.players[j].x-before)==3*(run?795:576));
        /* Reset just the location to provide room for takeoff on short flats. */
        g.players[j].x=p.x*256;g.stair_actor[j].x=p.x;
        int height=0,vz=1510;
        for(int tick=0;tick<42;tick++){
            before=g.players[j].x;
            pressed[j]=tick==0?MF_B:tick==1?MF_A:0;
            if(tick==4)held[j]=0;
            mf_game_step_coop(&g,held,pressed);
            height+=vz;vz-=74;
            assert(g.players[j].height==(height<0?0:height));
            if(tick==1)assert(g.players[j].attack_air);
            if(tick<4)assert(dir*(g.players[j].x-before)==(run?795:576));
        }
        assert(!g.players[j].height && !g.players[j].vz);
    }
}

/* Walk the connected route in either direction, including depth gates. */
static void stair_route_step(mf_game *g,int player,int dir)
{
    mf_stair_actor at=g->stair_actor[player];
    mf_stair_point end=mf_stair_nodes[at.edge+(dir>0)];
    int dx=sign(end.x-at.x),dd=clamp(end.depth-at.depth,-2,2);
    if(at.edge==2 || at.edge==4 || at.edge==6)
        dx=dd?0:sign(-mf_stair_landing_out(end.x));
    else if(!dx)dx=sign(end.x-mf_stair_nodes[at.edge+(dir<0)].x);
    stair_player_motion(g,player,dx*795,dd*256);
}

static void stairwell_stress(void)
{
    int worst=0,cap=0,classes=0;
    for(int mode=0;mode<3;mode++)for(int seed=0;seed<64;seed++){
        mf_game g;
        beach_results_setup(&g,mode==1);
        mf_stairwell_enter(&g);
        g.stair_rng=seed*7919u+43;
        int wait=0,contacts=0,scenario=seed%4;
        for(int tick=0;tick<12000 && !g.stair_complete;tick++){
            if(mode==2 && !g.players[1].active && g.stair_kos>=3)
                mf_game_step_coop(&g,(unsigned[]){0,MF_START},(unsigned[]){0,MF_START});
            int dir=1;
            if(g.stair_kos<g.stair_quota){
                if(!scenario)dir=0;
                if(scenario==1 && g.stair_actor[0].x>=367)dir=0;
                if(scenario==2 && g.stair_kos>=3)dir=-1;
            }
            for(int j=0;j<2;j++)if(g.players[j].active){
                g.players[j].invulnerable=100;
                if(dir)stair_route_step(&g,j,dir);
            }
            stair_camera(&g);
            assert(g.stair_camera_x>=0 && g.stair_camera_x<=MF_STAIR_CAMERA_X);
            assert(g.camera>=0 && g.camera<=MF_STAIR_CAMERA_Y);
            int sent=g.stair_arrivals,free_slot=0;
            for(int i=0;i<3;i++)free_slot|=g.enemies[i].state==MF_ENEMY_ABSENT;
            stair_progress(&g);
            if(free_slot && sent<g.stair_quota && !g.stair_next && sent==g.stair_arrivals){
                if(++wait>worst)worst=wait;
            }else wait=0;
            int kinds=0;
            for(int i=0;i<3;i++){
                mf_enemy *e=&g.enemies[i];
                if(!e->hp){enemy_step(&g,i);continue;}
                int rat=stair_rat(&g,i);
                kinds|=rat?2:1;
                mf_stair_actor p=g.stair_enemy[i],bound=stair_clamp(p);
                assert(p.x==bound.x && p.depth==bound.depth);
                enemy_step(&g,i);
                int j=e->target;
                if(j<0)continue;
                /* Require an actual dive through the player's hitbox or a
                   visible in-range Ricky windup before applying test damage. */
                if(rat){
                    if(e->state!=MF_ENEMY_ACTIVE || !stair_rat_contact(&g,i,j) ||
                       !mf_boxes_overlap(enemy_slot_hurtbox(&g,i),stair_box_height(
                          mf_player_hurtbox(&g.players[j]),stair_height(g.stair_actor[j]))))continue;
                }else if(e->state!=MF_ENEMY_WINDUP || !stair_range(&g,i,j))continue;
                while(e->hp)fire_damage(&g,e,1,j);
                contacts++;
            }
            classes|=1<<kinds;
            int live=live_enemies(&g);
            if(live>cap)cap=live;
            assert(live<=3 && live+contacts==g.stair_arrivals && contacts==g.stair_kos);
            assert(!g.stair_complete || contacts==g.stair_quota);
        }
        if(!g.stair_complete)fprintf(stderr,"stall mode%d seed%d edge%d x%d d%d kos%d sent%d\n",mode,seed,g.stair_actor[0].edge,g.stair_actor[0].x,g.stair_actor[0].depth,g.stair_kos,g.stair_arrivals);
        assert(g.stair_complete && contacts==(mode?14:10));
    }
    assert(cap==3 && (classes&6)==6 && worst<120);
    printf("PASS 192 stair routes, 64 solo, 64 co-op, 64 joins, max ready deferral %d ticks\n",worst);
}

static void stairwell_enemy_progress(void)
{
    const unsigned ricky=(1u<<0)|(1u<<3)|(1u<<6)|(1u<<9)|(1u<<12);
    for(int coop=0;coop<=1;coop++) {
        mf_game g;
        beach_results_setup(&g,0);
        mf_stairwell_enter(&g);
        assert(g.stair_quota==10);
        g.stair_actor[0]=(mf_stair_actor){223,-64,1};
        stair_progress(&g);
        assert(!live_enemies(&g));
        g.stair_actor[0].x=224;
        stair_progress(&g);
        assert(g.stair_arrivals==1 && live_enemies(&g)==1 && g.enemy_class[0]==MF_ENEMY_RICKY);
        assert(g.stair_enemy[0].edge==2 && g.stair_enemy[0].x==456);
        g.stair_actor[0].x=367;
        int delay=g.stair_next;
        for(int t=1;t<delay;t++)stair_progress(&g);
        assert(g.stair_arrivals==1);
        stair_progress(&g);
        assert(g.stair_arrivals==2 && live_enemies(&g)==2 && g.enemy_class[1]==MF_ENEMY_STAIR_RAT);
        g.stair_actor[0]=(mf_stair_actor){165,MF_STAIR_GALLERY_DEPTH,7};
        assert(!stair_player_motion(&g,0,-512,0) && !g.stair_complete);
        for(int i=0;i<MF_ENEMIES;i++)g.enemies[i].grace=0;
        int peak=0;
        while(g.stair_kos<g.stair_quota) {
            int sent=g.stair_arrivals;
            for(int t=0;t<100;t++) {
                int n=g.stair_arrivals;
                stair_progress(&g);
                assert(g.stair_arrivals<=n+1);
                if(g.stair_arrivals>n){
                    int slot=0;
                    while(slot<MF_ENEMIES && g.enemies[slot].grace!=(g.enemy_class[slot]==MF_ENEMY_RICKY?45:16))slot++;
                    assert(slot<MF_ENEMIES && g.enemy_class[slot]==((ricky&(1u<<n))?MF_ENEMY_RICKY:MF_ENEMY_STAIR_RAT));
                    g.enemies[slot].grace=0;
                }
                for(int i=0;i<MF_ENEMIES;i++)g.enemies[i].grace=0;
            }
            int live=live_enemies(&g);
            if(live>peak)peak=live;
            assert(live>0 && live<=3);
            assert(g.stair_arrivals<=g.stair_quota && g.stair_arrivals>=sent);
            for(int n=0;n<MF_ENEMIES;n++) {
                mf_enemy *e=&g.enemies[n];
                if(!e->hp)continue;
                while(e->hp)fire_damage(&g,e,1,0);
                int kos=g.stair_kos;
                fire_damage(&g,e,1,0);
                assert(kos==g.stair_kos && e->state==MF_ENEMY_DYING);
                for(int t=0;t<30;t++)enemy_step(&g,n);
            }
            if(coop && !g.players[1].active && g.stair_kos==10) {
                unsigned char sent=g.stair_arrivals;
                mf_game_step_coop(&g,(unsigned[]){0,MF_START},(unsigned[]){0,MF_START});
                assert(g.players[1].active && g.stair_quota==14 && g.stair_kos==10);
                assert(g.stair_arrivals<=sent+1);
            }
        }
        assert(peak==3 && g.stair_kos==(coop?14:10) && g.stair_kos==g.stair_arrivals);
        g.stair_actor[0]=(mf_stair_actor){159,MF_STAIR_GALLERY_DEPTH,7};
        stair_progress(&g);
        assert(g.stair_complete && g.stage==MF_STAGE_LEVEL1);
        if(!coop){
            mf_game_step_coop(&g,(unsigned[]){0,MF_START},(unsigned[]){0,MF_START});
            assert(g.stair_quota==10 && g.stair_complete);
        }
        mf_stairwell_enter(&g);
        assert(!g.stair_kos && !g.stair_arrivals && !g.stair_complete && !live_enemies(&g));
    }
    puts("PASS first landing Ricky, solo/co-op individual arrivals, cap of three, terminal-only KOs, late join, door and restart");
}

static void stair_fixture_bird(mf_game *g,mf_stair_actor at,int height)
{
    stair_fixture_enemy(g,MF_ENEMY_STAIR_RAT,at);
    g->stair_flight[0]=(mf_stair_flight){.z=(stair_height(at)+height)*MF_STAIR_RAT_Z_UNIT};
    g->enemies[0].state=MF_ENEMY_WALK;
    g->enemies[0].hp=MF_STAIR_RAT_HP;
    g->enemies[0].timer=1;
}

static void stairwell_enemy_navigation(void)
{
    for(int kind=0;kind<2;kind++) {
        mf_game g;
        beach_results_setup(&g,0);mf_stairwell_enter(&g);g.stair_arrivals=g.stair_quota;
        mf_stair_actor entry={70,-64,0};
        if(kind)stair_fixture_bird(&g,entry,48);
        else stair_fixture_enemy(&g,MF_ENEMY_RICKY,entry);
        g.stair_actor[0]=(mf_stair_actor){170,MF_STAIR_GALLERY_DEPTH,7};
        mf_enemy *e=&g.enemies[0];e->timer=1;
        int peak=0,windup=0,dives=0,miss=0,hit=0,min_height=1000,max_height=0;
        int first_wait=0,different_wait=0,previous=e->state;
        for(int n=0;n<6500;n++){
            /* Make the first dive miss, then verify the next can hit. */
            if(kind && !miss)g.players[0].invulnerable=2;
            mf_game_step(&g,0,0);
            if(g.stair_enemy[0].edge>peak)peak=g.stair_enemy[0].edge;
            windup|=e->state==MF_ENEMY_WINDUP;
            if(e->state==MF_ENEMY_ACTIVE && previous!=MF_ENEMY_ACTIVE)dives++;
            if(e->state==MF_ENEMY_RECOVER && previous==MF_ENEMY_ACTIVE) {
                if(g.players[0].health==MF_PLAYER_MAX_HEALTH)miss=1;
                else hit=1;
            }
            if(kind){
                int bottom=g.stair_flight[0].z/MF_STAIR_RAT_Z_UNIT;
                int h=bottom-stair_height(g.stair_enemy[0]);
                assert(h>=6 && !stair_solid(e->x>>8,e->y>>8,bottom,bottom+24,5));
                if(h<min_height)min_height=h;
                if(h>max_height)max_height=h;
                if(e->state==MF_ENEMY_WALK && previous==MF_ENEMY_RECOVER){
                    assert(e->timer>=MF_STAIR_RAT_WAIT && e->timer<MF_STAIR_RAT_WAIT+MF_STAIR_RAT_JITTER);
                    if(!first_wait)first_wait=e->timer;
                    different_wait|=first_wait!=e->timer;
                }
            }
            previous=e->state;
            if(kind?(hit && different_wait):g.players[0].health<MF_PLAYER_MAX_HEALTH)break;
        }
        assert(peak==7 && windup);
        if(kind)assert(miss && hit && dives>=2 && different_wait && max_height-min_height>30);
        else assert(g.players[0].health==MF_PLAYER_MAX_HEALTH-MF_ENEMY_DAMAGE);
        g.stair_actor[0]=entry;
        for(int n=0;n<4500 && g.stair_enemy[0].edge;n++)mf_game_step(&g,0,0);
        assert(g.stair_enemy[0].edge==0);
    }
    puts("PASS two-way pursuit, safe variable-altitude flight, jitter, missed and successful dives, and repeated retreat");
}

static void stairwell_bird_space(void)
{
    mf_game g;
    beach_results_setup(&g,1);mf_stairwell_enter(&g);
    g.stair_actor[0]=(mf_stair_actor){180,-64,1};
    g.stair_actor[1]=(mf_stair_actor){220,-64,1};
    for(int i=0;i<MF_PLAYERS;i++){
        g.players[i].x=g.stair_actor[i].x*256;
        g.players[i].y=-64*256;
        g.players[i].invulnerable=1000;
    }
    stair_fixture_bird(&g,(mf_stair_actor){200,-64,1},48);
    g.stair_enemy[1]=g.stair_enemy[0];
    g.stair_flight[1]=g.stair_flight[0];
    g.enemies[1]=g.enemies[0];
    g.enemy_class[1]=MF_ENEMY_STAIR_RAT;
    mf_game panned=g;
    panned.stair_camera_x=100;panned.camera=180;
    for(int t=0;t<220;t++)for(int i=0;i<2;i++){
        stair_rat_step(&g,i);
        stair_rat_step(&panned,i);
        assert(g.enemies[i].x==panned.enemies[i].x && g.enemies[i].y==panned.enemies[i].y);
        assert(g.stair_flight[i].z==panned.stair_flight[i].z);
    }
    assert(g.enemies[0].target==0 && g.enemies[1].target==1);
    /* A stacked rear flight stands between the player and this bird. */
    stair_fixture_bird(&g,(mf_stair_actor){200,-64,5},22);
    assert(!stair_rat_contact(&g,0,0));
    puts("PASS camera-independent flight, distributed co-op targeting, and slab-blocked contact");
}

static void stairwell_bird_weapons(void)
{
    for(int weapon=0;weapon<4;weapon++){
        mf_game g;
        beach_results_setup(&g,0);mf_stairwell_enter(&g);
        /* Use the flat first switchback to isolate combat ranges. */
        g.stair_actor[0]=(mf_stair_actor){426,-64,2};
        mf_player *p=&g.players[0];
        p->x=426*256;p->y=-64*256;p->facing=1;p->attack=6;
        stair_fixture_bird(&g,(mf_stair_actor){449,-64,2},weapon==1?52:28);
        if(weapon==1){p->attack_air=1;p->height=30*256;}
        if(weapon==2){p->bat=1;p->attack=14;}
        if(weapon==3){p->torch=MF_TORCH_FIRE;p->torch_tick=0;}
        if(weapon==0) {
            player_hits(&g,p);
            assert(g.enemies[0].hp==1 && !g.stair_kos);
            enemy_step(&g,0);
            assert(g.enemies[0].state==MF_ENEMY_HURT);
            p->hit_mask=0;
        }
        g.events=0;
        if(weapon==3){
            while(g.enemies[0].hp){p->torch_tick=0;torch_hits(&g,p);}
        }else player_hits(&g,p);
        assert(g.stair_kos==1 && g.enemies[0].state==MF_ENEMY_DYING);
        assert((g.events&MF_COMBAT_CONNECT(0)) && !(g.events&MF_COMBAT_HUMAN_DEATH(0)));
    }
    mf_game g;
    beach_results_setup(&g,0);mf_stairwell_enter(&g);
    stair_fixture_enemy(&g,MF_ENEMY_RICKY,(mf_stair_actor){426,-64,2});
    g.enemies[0].hp=1;
    fire_damage(&g,&g.enemies[0],1,0);
    assert(g.events&MF_COMBAT_HUMAN_DEATH(0));
    puts("PASS Ratbird jab, jump kick, bat and torch defeat, single heavy cue, Ricky vocal");
}

static void stairwell_rear_boundary(void)
{
    mf_game g;
    beach_results_setup(&g,1);
    g.beach.phase=BEACH_DONE;
    g.players[0].y=g.players[1].y=MF_DANCE_REAR*256;
    const unsigned up[2]={MF_UP,MF_UP}, jump[2]={MF_B,MF_A};
    mf_game_step_coop(&g,up,jump);
    g.players[1].hurt=4;
    g.players[1].knockback=400;
    for(int i=0;i<40;i++) {
        const unsigned none[2]={0,0};
        mf_game_step_coop(&g,up,none);
        for(int p=0;p<2;p++)assert(g.players[p].y==MF_DANCE_REAR*256);
    }
    assert(arcade_player_rear(MF_HYBRID_START-1)==172);
    int previous=172;
    for(int x=MF_HYBRID_START;x<=MF_HYBRID_START+MF_DANCE_REAR_RAMP;x++) {
        int rear=arcade_player_rear(x);
        assert(rear>=previous && rear<=previous+1);
        previous=rear;
    }
    puts("PASS Dance Floor feet boundary during jump, attack and knockback and continuous entrance ramp");
}

static void dance_floor_camera_lock(void)
{
    mf_game g;
    boot(&g,1);
    arcade_begin(&g, ARCADE_CLEARED);
    g.camera=MF_DANCE_CAMERA_MIN-10;
    g.players[0].x=(MF_DANCE_CAMERA_MIN+260)*256;
    g.players[1]=g.players[0];
    g.players[1].x=(MF_DANCE_CAMERA_MIN-5)*256;
    for(int i=0;i<120;i++)update_camera(&g);
    assert(g.camera<MF_DANCE_CAMERA_MIN && !g.camera_floor);
    assert(mf_section_current(&g,MF_SECTION_ARCADE)==MF_SECTION_ARCADE);
    g.players[1].x=(MF_DANCE_CAMERA_MIN+130)*256;
    for(int i=0;i<120;i++)update_camera(&g);
    assert(g.camera>=MF_DANCE_CAMERA_MIN && g.camera_floor==MF_DANCE_CAMERA_MIN);
    assert(mf_section_current(&g,MF_SECTION_ARCADE)==MF_SECTION_DANCE_FLOOR);
    for(int i=0;i<200;i++) {
        move_player_world(&g,0,-2*256);
        move_player_world(&g,1,-2*256);
        update_camera(&g);
    }
    assert(g.camera==MF_DANCE_CAMERA_MIN);
    assert(g.players[0].x==(MF_DANCE_CAMERA_MIN+26)*256);
    assert(g.players[1].x==(MF_DANCE_CAMERA_MIN+26)*256);
    recover_player(&g,0,0);
    assert(g.players[0].x==(MF_DANCE_CAMERA_MIN+26)*256);

    boot(&g,0);
    arcade_begin(&g, ARCADE_CLEARED);
    g.camera=MF_HYBRID_START-210;
    g.players[0].x=(MF_HYBRID_START-68)*256;
    for(int i=0;i<360 && !g.camera_floor;i++)mf_game_step(&g,MF_RIGHT,0);
    assert(g.camera_floor==MF_DANCE_CAMERA_MIN);
    for(int i=0;i<360;i++)mf_game_step(&g,MF_LEFT,0);
    assert(g.camera==MF_DANCE_CAMERA_MIN);
    assert(g.players[0].x==(MF_DANCE_CAMERA_MIN+26)*256);
}

static void dance_floor_warp(void)
{
    mf_game g;
    mf_game_init(&g);
    assert(!strcmp(mf_section_name(MF_SECTION_DANCE_FLOOR),"DANCE FLOOR"));
    assert(mf_section_is_arcade(MF_SECTION_DANCE_FLOOR));
    for(int coop=0;coop<=1;coop++) {
        g.players[1].active=coop;
        for(int pass=0;pass<3;pass++) {
            if(pass==1) {
                mf_section_init(&g,MF_SECTION_ARCADE);
                mf_game_enter_arcade(&g);
                arcade_replenish(&g);
                assert(live_enemies(&g)>0);
            }
            mf_section_init(&g,MF_SECTION_DANCE_FLOOR);
            assert(g.victory_state==MF_VICTORY_LOAD_ARCADE && !g.in_arcade);
            mf_game_enter_arcade(&g);
            mf_dev_enter_dance_floor(&g);
            assert(g.in_arcade && g.roxie_wave==ARCADE_CLEARED && !live_enemies(&g));
            assert(mf_section_current(&g,MF_SECTION_DANCE_FLOOR)==MF_SECTION_DANCE_FLOOR);
            assert(g.camera_floor==MF_DANCE_CAMERA_MIN && !g.dance_floor_light_tick && !mf_dance_floor_hint(&g));
            assert(g.players[1].active==coop);
            for(int p=0;p<=coop;p++) {
                assert(g.players[p].x==(MF_HYBRID_START+40+24*p)*256);
                assert(g.players[p].facing==1 && g.players[p].y==MF_ARCADE_ENTRY_Y*256);
            }
            for(unsigned tick=0;tick<MF_VICTORY_FADE_TICKS+5;tick++)mf_game_step(&g,0,0);
            assert(g.dance_floor_light_tick && !live_enemies(&g));
            int spawn_camera=g.camera;
            for(int step=0;step<600;step++) {
                for(int p=0;p<=coop;p++)move_player_world(&g,p,2*256);
                update_camera(&g);
            }
            assert(g.players[0].x==(MF_HYBRID_END-26)*256 && g.camera==MF_HYBRID_END-320);
            for(int step=0;step<500;step++) {
                for(int p=0;p<=coop;p++)move_player_world(&g,p,-2*256);
                update_camera(&g);
            }
            assert(g.camera==spawn_camera && g.camera_floor==MF_DANCE_CAMERA_MIN);
            for(int p=0;p<=coop;p++)
                assert(g.players[p].x==(MF_DANCE_CAMERA_MIN+26)*256);
        }
    }
    puts("PASS developer dance-floor warp from street/arcade, restart, solo/co-op, light clock, reverse scrolling and original right boundary");
}
#endif

#if MF_ARCADE_HYBRID && MF_DASH_ENABLED
static void vertical_runs(void)
{
    for(int area=0;area<5;area++)for(int j=0;j<2;j++)for(int sign=-1;sign<=1;sign+=2){
        mf_game g;
        boot(&g,1);
        if(!area)mf_section_init(&g,MF_SECTION_OPENING);
        if(area==2)mf_stairwell_enter(&g);
        if(area>=3)mf_casino_enter(&g);
        if(area==4)mf_penthouse_enter(&g);
        mf_player *p=&g.players[j];
        p->x=150*256;p->y=211*256;
        unsigned key=sign<0?MF_UP:MF_DOWN;
        int facing=p->facing;
        dash_input(&g,j,0,0,1,1);
        for(int t=0;t<20;t++){
            dash_input(&g,j,key,key,1,1);
            assert(!g.dash[j].dir);
        }
        dash_input(&g,j,0,0,1,1);
        dash_input(&g,j,key,key,1,1);
        assert(!g.dash[j].dir);
        dash_input(&g,j,0,0,1,1);
        dash_input(&g,j,key,key,1,1);
        assert(g.dash[j].dir==2*sign && !g.dash[1-j].dir);
        int speed=390*MF_DASH_SPEED_NUM/MF_DASH_SPEED_DEN;
        int y=p->y;
        player_step(&g,j,key,0);
        assert(p->facing==facing);
        if(area!=2)assert(p->y-y==sign*(speed*3/4));
        if(area==4){
            int x=p->x;y=p->y;
            dash_input(&g,j,key|MF_RIGHT,MF_RIGHT,1,1);
            player_step(&g,j,key|MF_RIGHT,MF_RIGHT);
            assert(p->x-x==speed*181/256 && p->y-y==sign*(speed*181/256*3/4));
            for(int t=0;t<60;t++)player_step(&g,j,key,0);
            assert(p->y==(sign>0?229:186)*256);
        }
        mf_game other=g;
        dash_input(&other,j,0,0,1,1);assert(!other.dash[j].dir);
        other=g;other.players[j].hurt=5;
        dash_input(&other,j,key,0,1,1);assert(!other.dash[j].dir);
        dash_input(&g,j,sign>0?MF_UP:MF_DOWN,0,1,1);
        assert(!g.dash[j].dir);
    }
    /* Exercise the production controller path including bat classification. */
    for(int gap=MF_DASH_TAP_TICKS;gap<=MF_DASH_TAP_TICKS+1;gap++){
        mf_game g;
        boot(&g,1);mf_casino_enter(&g);mf_penthouse_enter(&g);
        unsigned keys[2]={MF_UP,MF_DOWN},idle[2]={0};
        for(int t=0;t<56;t++)mf_game_step_inputs(&g,idle,idle,3);
        mf_game_step_inputs(&g,keys,keys,3);
        for(int t=1;t<gap;t++)mf_game_step_inputs(&g,idle,idle,3);
        mf_game_step_inputs(&g,keys,keys,3);
        int run=gap==MF_DASH_TAP_TICKS?2:0;
        assert(g.dash[0].dir==-run && g.dash[1].dir==run);
        keys[0]|=MF_A|MF_LEFT;keys[1]|=MF_B;
        mf_game_step_inputs(&g,keys,(unsigned[]){MF_A|MF_LEFT,MF_B},3);
        assert(!g.dash[0].dir && !g.running_bat[0].active && !g.running_bat[0].pending);
        assert(!g.dash[1].dir && g.running_jump[1]==run);
    }
    puts("PASS vertical taps, hold, reversal, hurt, speed, diagonal and lane limits across five areas");
}
#endif
int main(void)
{
    zones(0);zones(1);joining();combat();player_contacts();
#if MF_ARCADE_HYBRID
#if MF_DASH_ENABLED
    vertical_runs();
#endif
    beach_results();
    casino_mixed();casino_rosters();vic_combat();hank_volley();hank_combat();casino_ambush();casino_play(0);casino_play(1);casino_supplies(0);casino_supplies(1);casino_parity();
    stairwell_transition(0); stairwell_transition(1); stairwell_rear_boundary(); stairwell_traversal(); stairwell_entrances(); stairwell_projection();
    stairwell_moves(); stairwell_vertical_contacts(); stairwell_enemy_progress();
    stairwell_retries(); stairwell_pace(); stairwell_rail_limits(); stairwell_stress();
    stairwell_enemy_navigation(); stairwell_bird_space(); stairwell_bird_weapons();
    dance_floor_camera_lock();
    dance_floor_warp();
    beach_intro(0); beach_intro(1); offscreen_tosses(); beach_round();
#endif
    restroom_pickups(0,0);restroom_pickups(1,0);restroom_pickups(0,1);
    puts("PASS arcade quotas, solo/co-op caps, timed offscreen entrances, gates, backtracking, join/leave, checkpoint, can hits and Eugene combat");
}
