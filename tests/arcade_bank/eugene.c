#include <assert.h>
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

static void waves(int coop)
{
    mf_game g;
    boot(&g,coop);
    assert(g.roxie_wave==1 && g.enemy_class[0]==MF_ENEMY_EUGENE);
    assert(g.enemies[0].x>(g.camera+320)*256);
    int opening=0;
    for(int t=0;t<500 && !opening;t++) {
        mf_game_step(&g,0,0);
        if(g.enemies[0].state==MF_ENEMY_WINDUP)opening=g.eugene[0].move;
    }
    assert(opening==MF_EUGENE_FLING);
    for(int wave=2;wave<=3;wave++) {
        for(int i=0;i<MF_ENEMIES;i++)g.enemies[i].state=MF_ENEMY_ABSENT;
        g.eugene_shots[0].life=20;
        mf_game_step(&g,0,0);
        assert(g.roxie_wave==wave && !g.eugene_shots[0].life);
        assert(g.enemy_class[0]==MF_ENEMY_EUGENE && g.enemy_class[1]==MF_ENEMY_ROXIE);
        assert(g.enemies[0].x>(g.camera+320)*256 && g.enemies[1].grace>g.enemies[0].grace);
        if(wave==3) {
            assert(g.enemy_class[2]==MF_ENEMY_EUGENE && g.enemies[2].grace>g.enemies[1].grace);
            int entered=0;
            for(int t=0;t<300 && !entered;t++) {
                for(int p=0;p<=coop;p++) {
                    g.players[p].health=MF_PLAYER_MAX_HEALTH;
                    g.players[p].invulnerable=0;
                }
                mf_game_step(&g,0,0);
                entered=!g.eugene[0].entering && !g.roxie[1].entering && !g.eugene[2].entering;
            }
            assert(entered && mf_enemy_count(&g)==3);
        }
    }
}

static void combat(void)
{
    mf_game g;
    boot(&g,1);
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
    fire_damage(&g,e,1,0);
    assert(g.score==score+MF_ENEMY_DEFEAT_SCORE && g.stage_kills==kos+1);
    for(int i=0;i<30;i++)eugene_step(&g,0);
    assert(e->state==MF_ENEMY_ABSENT);
}

static void player_contacts(void)
{
    mf_game g;
    for(int attack=0;attack<4;attack++) {
        boot(&g,0);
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
        assert(g.eugene[0].strong_hurt==(attack>=2));
        assert(mf_hud_enemy_slot(&g,0)==0);
        player_hits(&g,p);
        assert(e->hp==MF_EUGENE_HP-cost);
        e->hp=1;p->hit_mask=0;
        player_hits(&g,p);
        assert(e->state==MF_ENEMY_DYING && g.stage_kills==1);
        assert(!(g.events&MF_COMBAT_HUMAN_DEATH(0)));
    }
    uint16_t tiles[4096]={0},colors[256]={0};
    mf_hud_upload(tiles,colors);
    assert(colors[MF_HUD_EUGENE_INK]==(0x8000u|16u|(31u<<5)|(5u<<10)));
    mf_hud_cache cache={0};
    mf_hud_view view={.target={5,0},.target_hp={MF_EUGENE_HP,0}};
    mf_hud_prepare(&cache,&view);
    assert(cache.combat_next[6]==121 && cache.combat_next[11]==121);
}

static void sandbox(int coop)
{
    mf_game g;
    boot(&g,coop);
    g.camera=MF_ARCADE_CAMERA_MAX;
    for(int p=0;p<=coop;p++)g.players[p].x=(1300+p*15)*256;
    arcade_replenish(&g);
    assert(g.roxie_wave==5);
    int counts[2]={0};
    for(int cycle=0;cycle<20;cycle++) {
        for(int t=0;t<45;t++)arcade_replenish(&g);
        int n=0;
        for(int i=0;i<MF_ENEMIES;i++) {
            mf_enemy *e=&g.enemies[i];
            if(e->state==MF_ENEMY_ABSENT)continue;
            ++n;
            ++counts[g.enemy_class[i]==MF_ENEMY_EUGENE];
            assert(e->x/256<g.camera-32 && e->x/256>=720 && e->facing==1);
            assert(e->y==mf_arcade_clamp_y(e->x,e->y));
            enemy_step(&g,i);
            assert(e->vx>0);
            e->state=MF_ENEMY_ABSENT;
        }
        assert(n==1);
    }
    assert(counts[0]==13 && counts[1]==7);
    g.camera=550;
    for(int i=0;i<4;i++) {
        for(int t=0;t<45;t++)arcade_replenish(&g);
        for(int slot=0;slot<MF_ENEMIES;slot++)
            if(g.enemies[slot].state!=MF_ENEMY_ABSENT)
                g.enemies[slot].x+=90*256;
    }
    assert(mf_enemy_count(&g)==3);
    assert(g.enemies[0].facing==-1);
    g.camera=560;
    g.players[0].x=700*256;
    arcade_replenish(&g);
    assert(g.roxie_wave==1 && mf_enemy_count(&g)==1);

    g.roxie_wave=3;
    g.enemies[0].state=MF_ENEMY_ABSENT;
    arcade_replenish(&g);
    assert(g.roxie_wave&ARCADE_FIRST_COMPLETE);
    for(int i=0;i<=coop;i++)g.players[i].x=900*256;
    arcade_replenish(&g);
    g.players[0].x=700*256;
    arcade_replenish(&g);
    assert((g.roxie_wave&ARCADE_FIRST_COMPLETE) && mf_enemy_count(&g)==0);
    mf_drum *can=&g.drums[1];
    assert(can->hp==3 && can->y==mf_arcade_clamp_y(can->x,can->y));
    mf_player *p=&g.players[0];
    p->x=can->x-24*256;p->y=can->y;p->facing=1;p->attack=6;
    player_hits(&g,p);
    assert(can->hp==2);
}

int main(void)
{
    waves(0);waves(1);combat();player_contacts();sandbox(0);sandbox(1);
    puts("PASS Eugene solo/co-op mixed waves, staggered arrivals, committed targeting, projectile bounds, dodges, interrupted sneeze, player attacks, HUD, terminal KO, sandbox mix, entrances, cap, backtrack and can hits");
}
