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

static void kick(mf_game *g,int move)
{
    mf_enemy *e=&g->enemies[0];
    mf_player *p=&g->players[0];
    g->roxie[0].move=move;
    e->x=180*256;e->y=p->y=215*256;e->vx=0;e->facing=1;
    e->state=MF_ENEMY_WINDUP;e->timer=2;
    p->x=e->x+20*256;
    int hp=p->health;
    roxie_step(g,0);roxie_step(g,0);
    assert(e->state==MF_ENEMY_ACTIVE && p->health==hp);
    for(int t=0;t<(move==MF_ROXIE_ROLL?7:5);t++)roxie_step(g,0);
    assert(p->health==hp);
    roxie_step(g,0);
    int damage=move==MF_ROXIE_ROLL?MF_ROXIE_ROLL_DAMAGE:MF_ROXIE_FLY_DAMAGE;
    assert(p->health==hp-damage && e->hit_done && mf_hud_enemy_slot(g,0)==0);
    for(int t=0;t<5;t++){p->invulnerable=0;roxie_step(g,0);}
    assert(p->health==hp-damage);
    if(move==MF_ROXIE_FLY)assert(g->roxie[0].height>0);
    while(e->state==MF_ENEMY_ACTIVE)roxie_step(g,0);
    assert(!g->roxie[0].height && e->state==MF_ENEMY_RECOVER);
}

int main(void)
{
    mf_game g;
    boot(&g,0);
    assert(g.in_arcade && g.enemies[0].hp==MF_ROXIE_HP && mf_enemy_count(&g)==1);
    kick(&g,MF_ROXIE_ROLL);
    boot(&g,0);kick(&g,MF_ROXIE_FLY);

    boot(&g,1);
    g.players[0].x=80*256;g.players[1].x=210*256;
    g.players[0].y=g.players[1].y=217*256;
    roxie_step(&g,0);
    assert(g.enemies[0].target==1);
    g.enemies[0].x=160*256;g.enemies[0].y=217*256;g.enemies[0].facing=1;
    g.players[1].x=187*256;
    int hp=g.players[1].health;
    roxie_shoot(&g,0);roxie_shoot(&g,0);
    assert(g.roxie_gum[0].life+g.roxie_gum[1].life==MF_ROXIE_GUM_LIFE);
    for(int i=0;i<4;i++)roxie_projectiles(&g);
    assert(g.players[1].health==hp-MF_ROXIE_GUM_DAMAGE && g.roxie_slow[1]==90);
    assert(g.roxie_gum[0].splat || g.roxie_gum[1].splat);
    for(int i=0;i<MF_ROXIE_SPLAT_TICKS;i++)roxie_projectiles(&g);
    assert(!g.roxie_gum[0].splat && !g.roxie_gum[1].splat);
    g.players[1].hurt=0;
    g.players[1].invulnerable=0;
    g.roxie_slow[1]=4;
    roxie_shoot(&g,0);roxie_projectiles(&g);
    assert(g.roxie_slow[1]==4);
    for(int i=0;i<20;i++)mf_game_step_coop(&g,(unsigned[2]){0},(unsigned[2]){0});
    assert(!g.roxie_slow[1]);

    boot(&g,0);
    mf_enemy *e=&g.enemies[0];
    mf_player *p=&g.players[0];
    p->x=e->x-18*256;p->y=e->y;p->facing=1;p->attack=MF_BAT_ACTIVE_FIRST;p->bat=1;
    e->state=MF_ENEMY_WINDUP;g.roxie[0].move=MF_ROXIE_ROLL;
    player_hits(&g,p);
    assert(e->hp==MF_ROXIE_HP-3 && e->state==MF_ENEMY_HURT && g.roxie[0].knocked);
    player_hits(&g,p);
    assert(e->hp==MF_ROXIE_HP-3);
    e->hp=1;p->hit_mask=0;
    player_hits(&g,p);
    assert(e->state==MF_ENEMY_DYING && g.stage_kills==1 && g.score==MF_ENEMY_DEFEAT_SCORE);
    g.players[0].attack=0;
    for(int i=0;i<40;i++)mf_game_step(&g,0,0);
    assert(g.roxie_wave==2 && mf_enemy_count(&g)==2);
    assert(g.enemies[2].state==MF_ENEMY_ABSENT && g.encounter_kos==0);
    g.players[0].x=g.enemies[0].x;
    g.players[0].y=g.enemies[0].y;
    g.players[1]=g.players[0];
    g.players[1].x=g.enemies[1].x;
    g.players[1].y=g.enemies[1].y;
    g.enemies[0].target_lock=g.enemies[1].target_lock=0;
    roxie_step(&g,0);roxie_step(&g,1);
    assert(g.enemies[0].target==0 && g.enemies[1].target==1);
    fire_damage(&g,&g.enemies[0],1,0);
    assert(g.enemies[0].state==MF_ENEMY_HURT && g.enemies[0].burn);
    assert(g.roxie_events&MF_ROXIE_SFX_HURT);
    assert(mf_hud_enemy_slot(&g,0)==0);

    mf_hud_cache hud={0};
    mf_hud_view view={.target={4,4},.target_hp={8,4},.chuck_active=1};
    uint16_t tiles[4096]={0},palette[64]={0};
    mf_hud_upload(tiles,palette);
    mf_hud_prepare(&hud,&view);
    assert(hud.combat_next[6]==116 && hud.combat_next[10]==120);
    assert(hud.combat_next[30]==116 && hud.combat_next[34]==120);
    assert(tiles[116*32]==0x003b && palette[0x3b]!=0);
    assert(hud.combat_next[51]!=hud.combat_next[75]);
    puts("PASS Roxie encounter, hit windows, co-op targeting, gum, knockdown and score");
    printf("Phase C state %zu bytes; gum pool %zu bytes\n",sizeof(g),sizeof(g.roxie_gum));
}
