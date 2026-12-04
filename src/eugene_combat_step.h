/* Included by game.c to use the same targeting, damage and arena rules as Roxie. */
static __attribute__((optimize("Os"),noinline)) void eugene_spawn(mf_game *g,int slot,int lane,int delay)
{
    const int x=(g->camera+358+slot*20)*256;
    g->enemies[slot]=(mf_enemy){.x=x,.y=mf_arcade_clamp_y(x,lane*256),
        .hp=MF_EUGENE_HP,.facing=-1,.state=MF_ENEMY_WALK,.grace=delay,.target=-1};
    g->enemy_class[slot]=MF_ENEMY_EUGENE;
    g->eugene[slot]=(mf_eugene_actor){.entering=1};
    g->burn_owner[slot]=0;
    for(int p=0;p<MF_PLAYERS;p++)if(g->hud_target[p]==slot+1)g->hud_target[p]=0;
}

static void arcade_clear_enemies(mf_game *g)
{
    for(int i=0;i<MF_ENEMIES;i++)g->enemies[i].state=MF_ENEMY_ABSENT;
    for(int p=0;p<MF_PLAYERS;p++)g->hud_target[p]=0;
    for(int i=0;i<MF_EUGENE_SHOTS;i++)g->eugene_shots[i]=(mf_eugene_shot){0};
    for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++)g->roxie_gum[i]=(mf_roxie_gum){0};
}

static __attribute__((optimize("Os"),noinline)) void eugene_wave(mf_game *g,int wave)
{
    arcade_clear_enemies(g);
    g->roxie_wave=wave;
    eugene_spawn(g,0,218,0);
    if(wave>=2)roxie_spawn(g,1,205,30);
    if(wave==3)eugene_spawn(g,2,225,62);
    if(g->camera+420>=720) {
        for(int i=0;i<wave;i++) {
            mf_enemy *e=&g->enemies[i];
            e->x=(g->camera-38-i*30)*256;
            e->y=mf_arcade_clamp_y(e->x,e->y);
            e->facing=1;
            if(i==1)g->roxie[i].entering=2;
            else g->eugene[i].entering=2;
        }
    }
}

static __attribute__((optimize("Os"),noinline)) void eugene_hurt(mf_game *g,int slot,int heavy)
{
    mf_enemy *e=&g->enemies[slot];
    mf_eugene_actor *actor=&g->eugene[slot];
    actor->move=0;
    actor->strong_hurt=heavy;
    g->eugene_events|=e->hp?MF_EUGENE_SFX_HURT:MF_EUGENE_SFX_DEFEAT;
    if(e->hp)e->timer=heavy?20:13;
}

static int eugene_shot_slot(const mf_game *g,int owner)
{
    int free=-1;
    for(int i=0;i<MF_EUGENE_SHOTS;i++) {
        const mf_eugene_shot *shot=&g->eugene_shots[i];
        if(shot->life || shot->splat) {
            if(shot->owner==owner)return -1;
        } else free=i;
    }
    return free;
}

static __attribute__((optimize("Os"),noinline)) void eugene_launch(mf_game *g,int slot)
{
    const mf_enemy *e=&g->enemies[slot];
    int free=eugene_shot_slot(g,slot);
    if(free<0)return;
    /* Sweep the first segment as well, even if a player closed during windup. */
    g->eugene_shots[free]=(mf_eugene_shot){
        e->x+e->facing*MF_EUGENE_SHOT_X*256,e->y,e->facing,MF_EUGENE_SHOT_LIFE,0,slot};
    g->eugene_events|=MF_EUGENE_SFX_FLING;
    g->events|=MF_SWOOSH;
}

static __attribute__((optimize("Os"),noinline)) void eugene_projectiles(mf_game *g)
{
    for(int i=0;i<MF_EUGENE_SHOTS;i++) {
        mf_eugene_shot *shot=&g->eugene_shots[i];
        if(shot->splat){--shot->splat;continue;}
        if(!shot->life)continue;
        int first=shot->life==MF_EUGENE_SHOT_LIFE;
        int from=shot->x/256;
        if(first)from-=shot->facing*(MF_EUGENE_SHOT_X-19);
        else shot->x+=shot->facing*MF_EUGENE_SHOT_SPEED;
        --shot->life;
        int x=shot->x/256,y=shot->y/256;
        if(x<MF_ARCADE_LEFT || x>MF_ARCADE_RIGHT || y<mf_arcade_rear(x)) {
            shot->life=0;
            continue;
        }
        mf_hitbox beam={from<x?from-3:x-3,from>x?from+3:x+3,y-3,y+3,
                        MF_EUGENE_SHOT_Z-3,MF_EUGENE_SHOT_Z+3};
        for(int p=0;p<MF_PLAYERS;p++) {
            mf_player *target=&g->players[p];
            /* Explicit airborne clearance makes jumping a usable dodge. */
            if(!living(target) || target->invulnerable || target->height>=16*256 ||
               abs_i(target->y-shot->y)>9*256 ||
               !mf_boxes_overlap(beam,mf_player_hurtbox(target)))continue;
            shot->x=target->x;
            player_take_hit(g,p,MF_EUGENE_FLING_DAMAGE,shot->facing);
            hud_contact(g,p,shot->owner);
            shot->life=0;shot->splat=MF_EUGENE_SPLAT;
            g->eugene_events|=MF_EUGENE_SFX_SPLAT;
            break;
        }
    }
}

static __attribute__((optimize("Os"),noinline)) void eugene_step(mf_game *g,int slot)
{
    mf_enemy *e=&g->enemies[slot];
    mf_eugene_actor *actor=&g->eugene[slot];
    if(actor->cooldown)--actor->cooldown;
    if(e->state==MF_ENEMY_DYING || e->state==MF_ENEMY_HURT || e->state==MF_ENEMY_RECOVER) {
        roxie_move(e,0,e->y);
        if(--e->timer<=0) {
            if(e->state==MF_ENEMY_DYING)e->state=MF_ENEMY_ABSENT;
            else {e->state=MF_ENEMY_IDLE;e->grace=14+slot*8;}
        }
        return;
    }
    if(actor->entering) {
        if(e->grace){--e->grace;return;}
#if MF_EUGENE_COMBAT
        if(actor->entering==2) {
            roxie_move(e,MF_EUGENE_WALK,e->y);
            if(e->x<(g->camera+22)*256)return;
        } else
#endif
        {
            roxie_move(e,-MF_EUGENE_WALK,e->y);
            if(e->x>MF_ARCADE_RIGHT*256 || e->x>(g->camera+296)*256)return;
        }
        actor->entering=0;
        e->grace=slot*9;
    }
    if(e->state==MF_ENEMY_WINDUP) {
        if(--e->timer>0)return;
        e->state=MF_ENEMY_ACTIVE;e->hit_done=0;
        if(actor->move==MF_EUGENE_FLING) {
            eugene_launch(g,slot);
            e->timer=MF_EUGENE_FLING_ACTIVE;
        } else {
            e->timer=MF_EUGENE_SNEEZE_ACTIVE;
            g->eugene_events|=MF_EUGENE_SFX_SNEEZE;
            g->events|=MF_SWOOSH;
        }
        return;
    }
    if(e->state==MF_ENEMY_ACTIVE) {
        if(actor->move==MF_EUGENE_SNEEZE && !e->hit_done) {
            mf_hitbox strike=attackbox(e->x/256,e->y/256,0,e->facing,8,56,31,65);
            for(int p=0;p<MF_PLAYERS;p++) {
                mf_player *target=&g->players[p];
                if(!living(target) || target->invulnerable ||
                   !mf_boxes_overlap(strike,mf_player_hurtbox(target)))continue;
                e->hit_done=1;
                player_take_hit(g,p,MF_EUGENE_SNEEZE_DAMAGE,e->facing);
                hud_contact(g,p,slot);
                break;
            }
        }
        if(--e->timer<=0){e->state=MF_ENEMY_RECOVER;e->timer=MF_EUGENE_RECOVERY;}
        return;
    }

    choose_target(g,e,slot);
    if(e->target<0){e->vx=0;e->state=MF_ENEMY_IDLE;return;}
    const mf_player *p=&g->players[e->target];
    int dx=p->x-e->x, range=abs_i(dx)/256, dir=dx?sign(dx):e->facing;
    int x=e->x/256, lane=abs_i(p->y-e->y)/256;
    int left=clamp(g->camera+13,MF_ARCADE_LEFT,MF_ARCADE_RIGHT);
    int right=clamp(g->camera+307,MF_ARCADE_LEFT,MF_ARCADE_RIGHT);
    int room=dir>0?x-left:right-x;
    if(e->grace)--e->grace;
    int close=range<=MF_EUGENE_SNEEZE_RANGE && lane<=10;
    int fling=range>=MF_EUGENE_FLING_MIN && range<=MF_EUGENE_FLING_MAX &&
        lane<=5 && eugene_shot_slot(g,slot)>=0;
    /* Favor ranged attacks; proximity and room determine defensive exceptions. */
    int sneeze=close && (room<24 || (actor->attempts && actor->attempts%3==2));
    if(!actor->cooldown && !e->grace && x>=left && x<=right && (fling || sneeze) &&
       (!enemy_engaged(g,slot,e->target) || (sneeze && room<12))) {
        actor->move=sneeze?MF_EUGENE_SNEEZE:MF_EUGENE_FLING;
        ++actor->attempts;
        actor->cooldown=MF_EUGENE_COOLDOWN+slot*9;
        e->vx=0;e->facing=dir;e->state=MF_ENEMY_WINDUP;
        e->timer=sneeze?MF_EUGENE_SNEEZE_WINDUP:MF_EUGENE_FLING_WINDUP;
        g->eugene_events|=sneeze?MF_EUGENE_SFX_INHALE:MF_EUGENE_SFX_PICK;
        return;
    }
    int retreat=range<75;
    int speed=retreat?-dir*MF_EUGENE_RETREAT:range>134?dir*MF_EUGENE_WALK:0;
    int goal=p->y;
    if(x<left || x>right) speed=x<left?MF_EUGENE_WALK:-MF_EUGENE_WALK;
    else if(retreat && room<15) {
        /* Leave the corner by passing on a different lane when possible. */
        int rear=mf_arcade_rear(x)*256;
        goal=p->y-rear>(MF_ARCADE_FRONT*256-p->y)?rear:MF_ARCADE_FRONT*256;
        speed=lane>=12 || room<4?dir*MF_EUGENE_WALK:0;
    }
    if((g->ticks+slot*17)%111<16 && range>=80 && range<=145 && lane<9) {
        speed=0;goal=e->y;
    }
    int old_y=e->y;
    roxie_move(e,speed,goal);
    if(abs_i(e->vx)<=64 && e->y!=old_y)++e->walk;
    e->facing=dir;
    e->state=(abs_i(e->vx)>64 || e->y!=old_y)?MF_ENEMY_WALK:MF_ENEMY_IDLE;
}

/* Keep the original wave number while the second area's pool is active. */
enum { ARCADE_SECOND_AREA=4, ARCADE_FIRST_COMPLETE=8 };
static __attribute__((optimize("Os"),noinline)) void arcade_replenish(mf_game *g)
{
    int area=g->roxie_wave&ARCADE_SECOND_AREA, second=0, slot=-1;
    for(int p=0;p<MF_PLAYERS;p++)if(living(&g->players[p])) {
        if(g->players[p].x<(area?720:752)*256){second=0;break;}
        second=ARCADE_SECOND_AREA;
    }
    if(area!=second) {
        int wave=g->roxie_wave&3;
        int complete=g->roxie_wave&ARCADE_FIRST_COMPLETE;
        if(second || complete) {
            arcade_clear_enemies(g);
            g->roxie_wave=wave|second|complete;
        } else eugene_wave(g,wave);
        g->arcade_spawn_wait=24;
        return;
    }
    for(int i=0;i<MF_ENEMIES;i++)
        if(g->enemies[i].state==MF_ENEMY_ABSENT)slot=i;
        else if(!area)return;
    if(!area) {
        if(g->roxie_wave<3)eugene_wave(g,g->roxie_wave+1);
        else g->roxie_wave|=ARCADE_FIRST_COMPLETE;
        return;
    }
    if(g->arcade_spawn_wait){--g->arcade_spawn_wait;return;}
    if(slot<0)return;
    int x=0,left=0;
    for(int candidate=0;candidate<4;candidate++) {
        left=candidate>=2;
        x=g->camera+(left?-38:358)+(left?-1:1)*(candidate&1)*60;
        if(x<720 || x>MF_ARCADE_RIGHT){x=0;continue;}
        int blocked=0;
        for(int i=0;i<MF_ENEMIES;i++) {
            const mf_enemy *e=&g->enemies[i];
            const mf_drum *can=&g->drums[i];
            if((e->state!=MF_ENEMY_ABSENT && abs_i(e->x/256-x)<30) ||
               (can->hp && abs_i(can->x/256-x)<26))blocked=1;
        }
        for(int p=0;p<MF_PLAYERS;p++)
            if(living(&g->players[p]) && abs_i(g->players[p].x/256-x)<30)blocked=1;
        if(!blocked)break;
        x=0;
    }
    if(!x)return;
    int y=mf_arcade_rear(x)+8+(slot&1)*8;
    if(g->arcade_spawn_mix<13) {
        roxie_spawn(g,slot,y,0);
        g->roxie[slot].entering=1+left;
    } else {
        eugene_spawn(g,slot,y,0);
        g->eugene[slot].entering=1+left;
    }
    g->enemies[slot].x=x*256;
    g->enemies[slot].y=mf_arcade_clamp_y(x*256,y*256);
    g->enemies[slot].facing=left?1:-1;
    g->arcade_spawn_mix+=13;
    if(g->arcade_spawn_mix>=20)g->arcade_spawn_mix-=20;
    g->arcade_spawn_wait=44;
}
