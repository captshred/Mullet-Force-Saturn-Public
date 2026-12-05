/* Included by game.c to reuse targeting, hitboxes and the damage dispatcher. */
static void roxie_spawn(mf_game *g,int slot,int y,unsigned delay)
{
    int x=g->camera+320+56+slot*28;
    mf_enemy *e=&g->enemies[slot];
    *e=(mf_enemy){.x=x*256,.y=mf_arcade_clamp_y(x*256,y*256),.hp=MF_ROXIE_HP,
                  .facing=-1,.state=MF_ENEMY_WALK,.target=-1,.grace=delay};
    g->enemy_class[slot]=MF_ENEMY_ROXIE;
    g->roxie[slot]=(mf_roxie_actor){.entering=1};
    for(int i=0;i<MF_PLAYERS;i++)if(g->hud_target[i]==slot+1)g->hud_target[i]=0;
}

static void roxie_move(mf_enemy *e,int target_speed,int lane)
{
    int delta=target_speed-e->vx;
    e->vx+=clamp(delta,-MF_ROXIE_ACCEL,MF_ROXIE_ACCEL);
    /* An entrance can begin on the right apron beyond the last world tile.
       Only inward travel is permitted there. The regular world clamp resumes
       as soon as Roxie crosses the arcade boundary. */
    int right=e->x>MF_ARCADE_ENCOUNTER_RIGHT*256?e->x:MF_ARCADE_ENCOUNTER_RIGHT*256;
    int x=clamp(e->x+e->vx,MF_ARCADE_LEFT*256,right);
    if(x!=e->x+e->vx)e->vx=0;
    e->x=x;
    e->y=mf_arcade_clamp_y(x,e->y+clamp(lane-e->y,-MF_ROXIE_LANE_SPEED,MF_ROXIE_LANE_SPEED));
    if(abs_i(e->vx)>64)++e->walk;
}

static void roxie_hurt(mf_game *g,int slot,int heavy)
{
    mf_roxie_actor *r=&g->roxie[slot];
    mf_enemy *e=&g->enemies[slot];
    r->height=0;r->move=0;
    if(!e->hp){g->roxie_events|=MF_ROXIE_SFX_DEFEAT;return;}
    r->knocked=heavy;
    e->timer=heavy?30:14;
    g->roxie_events|=MF_ROXIE_SFX_HURT;
}

static void roxie_shoot(mf_game *g,int slot)
{
    mf_enemy *e=&g->enemies[slot];
    int free=-1;
    for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++) {
        mf_roxie_gum *gum=&g->roxie_gum[i];
        if((gum->life || gum->splat) && gum->owner==slot)return;
        if(!gum->life && !gum->splat)free=i;
    }
    if(free<0)return;
    g->roxie_gum[free]=(mf_roxie_gum){e->x+e->facing*20*256,e->y,e->facing,MF_ROXIE_GUM_LIFE,0,slot};
    g->roxie[slot].gum_wait=MF_ROXIE_GUM_COOLDOWN;
    g->roxie_events|=MF_ROXIE_SFX_SHOT;
}

static void roxie_projectiles(mf_game *g)
{
    for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++) {
        mf_roxie_gum *gum=&g->roxie_gum[i];
        if(gum->splat){--gum->splat;continue;}
        if(!gum->life)continue;
        --gum->life;
        gum->x+=gum->dir*MF_ROXIE_GUM_SPEED;
        int x=gum->x/256,y=gum->y/256;
        if(x<MF_ARCADE_LEFT || x>MF_ARCADE_ENCOUNTER_RIGHT || y<mf_arcade_rear(x)) {
            gum->life=0;
            continue;
        }
        mf_hitbox shot={x-4,x+4,y-4,y+4,45,53};
        for(int p=0;p<MF_PLAYERS;p++) {
            mf_player *player=&g->players[p];
            if(!living(player) || player->invulnerable ||
               !mf_boxes_overlap(shot,mf_player_hurtbox(player)))continue;
            player_take_hit(g,p,MF_ROXIE_GUM_DAMAGE,gum->dir);
            if(!g->roxie_slow[p])g->roxie_slow[p]=MF_ROXIE_SLOW_TICKS;
            hud_contact(g,p,gum->owner);
            gum->life=0;gum->splat=MF_ROXIE_SPLAT_TICKS;
            g->roxie_events|=MF_ROXIE_SFX_SPLAT;
            break;
        }
    }
}

static void roxie_step(mf_game *g,int slot)
{
    mf_enemy *e=&g->enemies[slot];
    mf_roxie_actor *r=&g->roxie[slot];
    if(r->gum_wait)--r->gum_wait;
    if(e->state==MF_ENEMY_DYING) {
        roxie_move(e,0,e->y);
        if(--e->timer<=0)e->state=MF_ENEMY_ABSENT;
        return;
    }
    if(e->state==MF_ENEMY_HURT) {
        roxie_move(e,0,e->y);
        if(--e->timer<=0){e->state=MF_ENEMY_RECOVER;e->timer=r->knocked?15:12;}
        return;
    }
    if(e->state==MF_ENEMY_RECOVER) {
        roxie_move(e,r->knocked?0:e->facing*MF_ROXIE_SKATE/2,e->y);
        if(--e->timer<=0) {
            e->state=MF_ENEMY_WALK;e->grace=20+slot*12;r->knocked=0;r->move=0;
        }
        return;
    }
    if(r->entering) {
        /* Wait offscreen to stagger the pair, then cross the viewport edge
           under ordinary skating acceleration. No targeting until visible. */
        if(e->grace){--e->grace;return;}
#if MF_EUGENE_COMBAT
        if(r->entering==2) {
            roxie_move(e,MF_ROXIE_SKATE,e->y);
            if(e->x<(g->camera+22)*256)return;
        } else
#endif
        {
            roxie_move(e,-MF_ROXIE_SKATE,e->y);
            if(e->x>MF_ARCADE_ENCOUNTER_RIGHT*256 || e->x>(g->camera+298)*256)return;
        }
        r->entering=0;
    }
    if(e->state==MF_ENEMY_WINDUP) {
        roxie_move(e,0,e->y);
        if(--e->timer<=0) {
            e->state=MF_ENEMY_ACTIVE;e->hit_done=0;
            e->timer=r->move==MF_ROXIE_ROLL?MF_ROXIE_ROLL_TICKS:
                r->move==MF_ROXIE_FLY?MF_ROXIE_FLY_TICKS:12;
            if(r->move==MF_ROXIE_GUM)roxie_shoot(g,slot);
            else g->roxie_events|=r->move==MF_ROXIE_FLY?MF_ROXIE_SFX_FLY:MF_ROXIE_SFX_ROLL;
        }
        return;
    }
    if(e->state==MF_ENEMY_ACTIVE) {
        int fly=r->move==MF_ROXIE_FLY, gum=r->move==MF_ROXIE_GUM;
        int age=(fly?MF_ROXIE_FLY_TICKS:MF_ROXIE_ROLL_TICKS)-e->timer;
        r->height=fly?age*(MF_ROXIE_FLY_TICKS-age)/6:0;
        roxie_move(e,gum?0:e->facing*MF_ROXIE_CHARGE,e->y);
        if(!gum && age>=(fly?5:7) && age<=(fly?16:15) && !e->hit_done) {
            mf_hitbox hit=attackbox(e->x/256,e->y/256,r->height,e->facing,7,42,4,42);
            for(int p=0;p<MF_PLAYERS;p++) {
                mf_player *target=&g->players[p];
                if(!living(target) || target->invulnerable || !mf_boxes_overlap(hit,mf_player_hurtbox(target)))continue;
                e->hit_done=1;
                player_take_hit(g,p,fly?MF_ROXIE_FLY_DAMAGE:MF_ROXIE_ROLL_DAMAGE,e->facing);
                hud_contact(g,p,slot);
                break;
            }
        }
        if(--e->timer<=0) {
            r->height=0;e->state=MF_ENEMY_RECOVER;e->timer=fly?24:18;
        }
        return;
    }

    choose_target(g,e,slot);
    if(e->target<0){roxie_move(e,0,e->y);return;}
    mf_player *p=&g->players[e->target];
    int dx=p->x-e->x,distance=abs_i(dx),dir=dx?sign(dx):e->facing;
    if(e->grace)--e->grace;
    if(!e->grace && distance>=22*256 && distance<=65*256 &&
       abs_i(p->y-e->y)<=7*256 && !enemy_engaged(g,slot,e->target) &&
       e->x>=(g->camera+12)*256 && e->x<=(g->camera+308)*256) {
        static const unsigned char attacks[]={
            MF_ROXIE_GUM, MF_ROXIE_ROLL, MF_ROXIE_GUM, MF_ROXIE_ROLL,
            MF_ROXIE_GUM, MF_ROXIE_FLY, MF_ROXIE_GUM, MF_ROXIE_ROLL
        };
        r->move=attacks[r->attempts%sizeof(attacks)];
        if(r->move==MF_ROXIE_GUM && r->gum_wait)r->move=MF_ROXIE_ROLL;
        else ++r->attempts;
        e->facing=dir;e->state=MF_ENEMY_WINDUP;
        e->timer=r->move==MF_ROXIE_GUM?MF_ROXIE_GUM_WINDUP:15;
        return;
    }
    int retreat=e->grace>9 && distance<82*256;
    if(distance<28*256)retreat=1;
    int lane=retreat?p->y+(slot?12:-12)*256:p->y;
    int old_walk=e->walk;
    roxie_move(e,(retreat?-dir:dir)*MF_ROXIE_SKATE,lane);
    if(abs_i(e->vx)>80)e->facing=sign(e->vx);
    e->state=MF_ENEMY_WALK;
    if(old_walk/24!=e->walk/24)g->roxie_events|=MF_ROXIE_SFX_SKATE;
}
