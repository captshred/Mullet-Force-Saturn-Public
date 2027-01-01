#include "performance_audit.h"
#include "game.h"
#if MF_ARCADE_DEATH_VOCALS
#include "arcade_death_vocals.h"
#endif
#if MF_ARCADE_HYBRID
#include "arcade_hybrid.h"
#include "stairwell.h"
#endif
#include "bruce.h"
#include "dev_sections.h"
#if MF_LEVEL1_PROGRESSION
#include "level1_progression_config.h"
#include "bruce_victory_config.h"
#endif
/* JAB BEGIN */
#include "punch_combo.h"
#include "jab_repeat.h"
/* JAB END */
/* MOMENTUM BEGIN */
#include "bat_momentum_config.h"
/* MOMENTUM END */
static int clamp(int n,int lo,int hi) { return n<lo?lo:(n>hi?hi:n); }
static int abs_i(int n) { return n<0?-n:n; }
static int sign(int n) { return n<0?-1:(n>0?1:0); }
#if MF_DASH_ENABLED
static void dash_clear(mf_dash_state *d)
{
    d->dir=d->tap_dir=d->window=d->released=d->ready=d->anim=0;
}
static void dash_input(mf_game *g,int index,unsigned held,unsigned pressed,int live,int connected)
{
    mf_player *p=&g->players[index];mf_dash_state *d=&g->dash[index];
    int punching=MF_FAST_RUNNING_BAT && p->attack && !p->bat && !p->attack_air;
    unsigned axes=held&(MF_LEFT|MF_RIGHT|MF_UP|MF_DOWN);
    unsigned h=axes&(MF_LEFT|MF_RIGHT),v=axes&(MF_UP|MF_DOWN);
    /* Signed axis: 1 horizontal, 2 vertical. Keep the first axis while
       running. Holding depth between horizontal taps still counts as a
       horizontal release, as it did before vertical running. */
    if(!h && abs_i(d->tap_dir)==1 && !(v&~d->previous))v=0;
    if(!h || (abs_i(d->dir)==2 && v))h=v;
#if MF_FAST_RUNNING_BAT
    if(!h || h!=v)pressed&=~MF_A; /* only horizontal runs can arm a running bat */
#endif
    unsigned edge=(pressed&h)&~d->previous;
    int dir=h==MF_RIGHT?1:h==MF_LEFT?-1:h==MF_UP?-2:h==MF_DOWN?2:0;
    unsigned actions=(pressed|p->buffered)&(punching?MF_B:(MF_A|MF_B));
    d->previous=axes;
    if(!live || !connected || !p->active || !p->health || p->hurt || (p->attack && !punching) ||
       p->height || p->vz || p->landing || p->torch || (p->charge && !punching) ||
       h==(MF_LEFT|MF_RIGHT) || h==(MF_UP|MF_DOWN) ||
       (h && h==v && (punching || (pressed&MF_A)))) {
        dash_clear(d);return;
    }
    if(actions) {
        /* Keep an established run until an accepted jump consumes it. */
#if MF_LEVEL1_STAGE_CLEAR
        if((actions&MF_B) && dir && d->dir==dir && g->stage==MF_STAGE_LEVEL1)return;
#endif
        dash_clear(d);return;
    }
    /* Hit-stop freezes an established dash. Punch command recognition may
       continue without starting dash movement or advancing the attack. */
    if(g->hitstop && !punching) {
        if(d->dir && d->dir==dir)return;
        dash_clear(d);return;
    }
    /* Require fresh neutral after menus, combat, landing or recovery.
       Edges arriving on the transition itself cannot arm a stale first tap. */
    if(!d->ready) {
        /* A held depth direction must not block fresh horizontal taps.
           previous still filters a held vertical input until release. */
        if(!(axes&(MF_LEFT|MF_RIGHT)))d->ready=1;
        return;
    }
    /* released==2 is a completed FF held during a punch, not movement dash. */
    if(d->released==2){
        if(dir==d->tap_dir){if(!punching){d->dir=dir;d->tap_dir=d->released=0;d->anim=-MF_DASH_ANIM_NUM;}return;}
        dash_clear(d);if(!h)d->ready=1;return;
    }
    if(d->window)--d->window;
    if(d->dir) {
        if(d->dir==dir)return;
        d->dir=d->tap_dir=d->window=d->released=d->anim=0;
    }
    if(!h) {if(d->window)d->released=1;return;}
    if(!edge)return;
    if(d->tap_dir==dir && d->window && d->released) {
        if(punching){d->released=2;d->window=0;return;}
        d->dir=dir;d->tap_dir=d->window=d->released=0;
#if MF_RUN_BAT
        d->anim=-MF_DASH_ANIM_NUM;
#else
        d->anim=(p->walk%(3*MF_DASH_BASE_HOLD))*MF_DASH_ANIM_DEN;
#endif
    }else {
        d->tap_dir=dir;d->window=MF_DASH_TAP_TICKS+1;d->released=0;
    }
}
#endif
static void torch_cancel(mf_player *p)
{
    p->torch=p->charge=p->torch_timer=p->torch_tick=p->torch_sound=0;
    p->a_blocked=1;p->buffered&=~MF_A;
}
/* A hit interrupts deployed fire, but not an A-hold charge already in progress. */
static void torch_interrupt(mf_player *p)
{
    if(p->health>0 && p->charge>0 && !p->torch) {
        p->torch_sound=0;p->buffered&=~MF_A;return;
    }
    torch_cancel(p);
}
int mf_torch_active(const mf_player *p)
{
    return p->active && p->health>0 && !p->height && !p->vz && p->torch==MF_TORCH_FIRE;
}
int mf_boxes_overlap(mf_hitbox a,mf_hitbox b)
{
    return a.left<=b.right && a.right>=b.left && a.back<=b.front &&
        a.front>=b.back && a.bottom<=b.top && a.top>=b.bottom;
}
static mf_hitbox hurtbox(int x,int y,int height,int half,int depth,int tall)
{
    mf_hitbox b={x-half,x+half,y-depth,y+depth,height+4,height+tall}; return b;
}
static mf_hitbox attackbox(int x,int y,int h,int facing,int near,int far,int low,int high)
{
    mf_hitbox b={x+(facing>0?near:-far),x+(facing>0?far:-near),y-8,y+8,h+low,h+high}; return b;
}
mf_hitbox mf_player_hurtbox(const mf_player *p) { return hurtbox(p->x/256,p->y/256,p->height/256,12,8,84); }
mf_hitbox mf_enemy_hurtbox(const mf_enemy *e) { return hurtbox(e->x/256,e->y/256,0,13,8,84); }
#if MF_ARCADE_HYBRID
static mf_hitbox stair_box_height(mf_hitbox box,int elevation)
{
    box.bottom+=elevation;box.top+=elevation;
    return box;
}

static int stair_rat(const mf_game *g,int i)
{
    return g->stairwell && g->enemy_class[i]==MF_ENEMY_STAIR_RAT;
}

static int stair_height(mf_stair_actor actor)
{
    return mf_stairwell_feet(actor).elevation;
}
#endif
#if MF_ROXIE_COMBAT
static mf_hitbox enemy_slot_hurtbox(const mf_game *g,int slot)
{
    const mf_enemy *e=&g->enemies[slot];
#if MF_ARCADE_HYBRID
    if(g->casino && g->enemy_class[slot]==MF_ENEMY_SLIC_VIC)return hurtbox(e->x/256,e->y/256,0,10,7,92);
    if(g->stairwell) {
        if(stair_rat(g,slot))
            return hurtbox(e->x>>8,e->y>>8,g->stair_flight[slot].z/MF_STAIR_RAT_Z_UNIT,14,8,24);
        return hurtbox(e->x/256,e->y/256,stair_height(g->stair_enemy[slot]),13,8,84);
    }
#endif
    if(g->in_arcade && g->enemy_class[slot]==MF_ENEMY_ROXIE)
        return hurtbox(e->x/256,e->y/256,g->roxie[slot].height,13,8,84);
#if MF_EUGENE_COMBAT
    if(g->in_arcade && g->enemy_class[slot]==MF_ENEMY_EUGENE)
        return hurtbox(e->x/256,e->y/256,0,13,8,78);
#endif
    return mf_enemy_hurtbox(e);
}
#else
#define enemy_slot_hurtbox(g,slot) mf_enemy_hurtbox(&(g)->enemies[slot])
#endif
mf_hitbox mf_player_attackbox(const mf_player *p)
{
    if(p->bat){
#if MF_FAST_RUNNING_BAT
        if(p->bat==MF_BAT_RUNNING)
            return attackbox(p->x/256,p->y/256,0,p->facing,6,MF_BAT_REACH,30,64);
#endif
        /* Rising screen arc: low outward sweep -> chest contact -> high lift.
           Air height translates this same volume; ground depth stays separate. */
        int low=p->attack<14?14:(p->attack<17?40:54);
        int high=p->attack<14?58:(p->attack<17?64:90);
        return attackbox(p->x/256,p->y/256,p->height/256,p->facing,6,MF_BAT_REACH,low,high);
    }
    return attackbox(p->x/256,p->y/256,p->height/256,p->facing,6,p->attack_air?54:52,p->attack_air?24:30,p->attack_air?45:58);
}
mf_hitbox mf_enemy_attackbox(const mf_enemy *e) { return attackbox(e->x/256,e->y/256,0,e->facing,8,40,36,64); }
static int player_active(const mf_player *p)
{
#if MF_FAST_RUNNING_BAT
    if(p->bat==MF_BAT_RUNNING)return p->active && p->health>0 && !p->hurt &&
        !p->height && !p->vz && !p->attack_air &&
        p->attack>=MF_FAST_BAT_ACTIVE_FIRST && p->attack<=MF_FAST_BAT_ACTIVE_LAST;
#endif
    if(p->bat)return p->active && p->health>0 && !p->hurt &&
        (p->attack_air?p->height>0:!p->height) &&
        p->attack>=MF_BAT_ACTIVE_FIRST && p->attack<=MF_BAT_ACTIVE_LAST;
    return p->active && p->health>0 && !p->hurt && p->attack && p->attack>=(p->attack_air?3:6) && p->attack<=(p->attack_air?15:10);
}
static void impact(mf_game *g,int x,int y,int z)
{
    g->hitstop=MF_HIT_STOP_TICKS;g->spark=8;g->spark_x=x;g->spark_y=y;g->spark_z=z;g->events|=MF_IMPACT;
}
static void drum_reset(mf_drum *d,int i)
{
    static const int xs[3]={260,425,565},ys[3]={199,176,218};
    *d=(mf_drum){0};d->x=xs[i]*256;d->y=ys[i]*256;d->hp=3;
}
#if MF_EUGENE_COMBAT
enum { ARCADE_MAIN=1, ARCADE_OPEN, ARCADE_EXTENDED, ARCADE_CLEARED,
       ARCADE_SEAM=720, ARCADE_GATE=694, ARCADE_RESPAWN=100 };

static int arcade_right(const mf_game *g)
{
#if MF_ARCADE_HYBRID
    if(g->rooftop)return MF_ROOF_WIDTH-26;
    if(g->casino)return g->penthouse?294:MF_CASINO_WIDTH-26;
    if (g->roxie_wave == ARCADE_CLEARED) return MF_HYBRID_END - 26;
#endif
    return g->roxie_wave==ARCADE_MAIN?ARCADE_GATE:MF_ARCADE_RIGHT;
}

static __attribute__((noinline,optimize("Os"))) int arcade_player_rear(int x)
{
    int rear=mf_arcade_rear(x);
#if MF_ARCADE_HYBRID
    if(x>=MF_HYBRID_START)
        rear+=(MF_DANCE_REAR-rear)*clamp(x-MF_HYBRID_START,0,MF_DANCE_REAR_RAMP)/MF_DANCE_REAR_RAMP;
#endif
    return rear;
}

#if MF_ARCADE_HYBRID
/* Feet clear the lift building through x=248 and the drums/crates from
   x=512. Sloped shoulders let a runner follow the rear edge either way. */
static int roof_rear(int x)
{
    if(x<320)return 186-clamp((x-264)/2,0,18);
    return 168+clamp((x-460)/2,0,14);
}
#endif

static __attribute__((noinline,optimize("Os"))) int arcade_player_lane(const mf_game *g,int x,int y)
{
#if MF_ARCADE_HYBRID
    if(g->casino)return clamp(y,(g->rooftop?roof_rear(x/256):MF_CASINO_REAR)*256,MF_ARCADE_FRONT*256);
#else
    (void)g;
#endif
    return clamp(y,arcade_player_rear(x/256)*256,MF_ARCADE_FRONT*256);
}

static int arcade_quota(const mf_game *g)
{
    return g->arcade_coop?14:8;
}

static void arcade_can_reset(mf_drum *can,int i)
{
    static const short x[]={179,1303,1337};
    *can=(mf_drum){.x=x[i]*256,.y=(mf_arcade_rear(x[i])+3)*256,.hp=3};
}
#endif
static int living(const mf_player *p) {return p->active && p->health>0;}
#if MF_BRUCE_RUNTIME
static int bruce_arena_active(const mf_game *g)
{
    return g->stage == MF_STAGE_LEVEL1 && g->bruce.active;
}

static void contain_arena_player(mf_player *p)
{
    p->x = clamp(p->x, MF_BRUCE_ARENA_REAR * 256, MF_BRUCE_ARENA_FRONT * 256);
    p->y = mf_world_clamp_y(p->x,p->y);
}
#endif
#if MF_LEVEL1_PROGRESSION
static const mf_encounter_definition *encounter(const mf_game *g)
{
    return &mf_encounters[g->encounter_index];
}

static int encounter_locked(const mf_game *g)
{
    return g->stage == MF_STAGE_LEVEL1 && !g->bruce.active && !g->encounter_cleared
#if MF_MEGA_ARCADE
        && !g->in_arcade
#endif
        ;
}

static int encounter_left(const mf_game *g)
{
    return g->camera+MF_ENCOUNTER_SCREEN_LEFT;
}

static int encounter_right(const mf_game *g)
{
    int screen_right=g->camera+MF_ENCOUNTER_SCREEN_RIGHT;
    int gate=encounter(g)->player_limit;
    return screen_right<gate?screen_right:gate;
}

int mf_encounter_quota(const mf_game *g)
{
    const mf_encounter_definition *e=encounter(g);
    return g->encounter_coop?e->coop_quota:e->solo_quota;
}

int mf_encounter_go(const mf_game *g)
{
    return g->started && !g->paused && g->stage == MF_STAGE_LEVEL1 &&
           !g->bruce.active && !g->bruce.approach && g->encounter_cleared
#if MF_MEGA_ARCADE
           && !g->in_arcade
#endif
           ;
}

int mf_encounter_garage_cleared(const mf_game *g)
{
    return g->encounter_index+1==MF_ENCOUNTER_COUNT && g->encounter_cleared &&
           g->encounter_kos==mf_encounter_quota(g);
}

int mf_encounter_config_valid(void)
{
    unsigned vehicle_rows=0;
    if(mf_encounters[0].activation_x!=MF_WORLD_LEFT)return 0;
    for(unsigned i=0;i<MF_ENCOUNTER_COUNT;i++) {
        const mf_encounter_definition *e=&mf_encounters[i];
        int next=i+1<MF_ENCOUNTER_COUNT?mf_encounters[i+1].activation_x:MF_BRUCE_LOT_FIRST;
        int cap=mf_encounter_camera_cap(e);
        if(!e->name || !*e->name || e->activation_x>=next || e->solo_quota<1 || e->coop_quota<e->solo_quota || e->coop_quota>99 ||
           e->restart_x<e->activation_x || e->restart_x>e->player_limit ||
           e->player_limit>=next || cap<0 || cap>=MF_BRUCE_CAMERA_MIN ||
           cap<e->activation_x-MF_ENCOUNTER_SCREEN_RIGHT || e->restart_x-142>cap ||
           (i && (cap<mf_encounter_camera_cap(&mf_encounters[i-1]) ||
                  cap<e->activation_x-MF_ENCOUNTER_SCREEN_LEFT)) ||
           e->spawn_delay<1 || e->spawn_delay>600 || e->spawn_jitter<0 || e->spawn_jitter>600 ||
           e->pair_percent<0 || e->pair_percent>100 ||
           !e->enemy_types || (e->enemy_types&~(MF_ENCOUNTER_PUNK|MF_ENCOUNTER_RICKY)) ||
           (e->dependencies&~MF_ENCOUNTER_WAIT_VEHICLE))return 0;
        if(e->dependencies&MF_ENCOUNTER_WAIT_VEHICLE) {
            if(MF_VEHICLE_TRIGGER_X<e->activation_x || MF_VEHICLE_TRIGGER_X>e->player_limit ||
               e->restart_x>MF_VEHICLE_TRIGGER_X)return 0;
            ++vehicle_rows;
        }
    }
    return vehicle_rows==1;
}

static int live_enemies(const mf_game *g)
{
    int count=0;
    for(int i=0;i<MF_ENEMIES;i++)if(g->enemies[i].hp>0 && g->enemies[i].state!=MF_ENEMY_ABSENT)++count;
    return count;
}
#endif

static unsigned punk_roll(mf_punk_ai *a)
{
    a->rng=a->rng*1664525u+1013904223u;return a->rng;
}
/* DYING actors retain their slot until normal retirement. Player defeat keeps
   the joined port active for recovery; P2 disconnect releases it below. */
int mf_enemy_count(const mf_game *g)
{
    int i,n=0;for(i=0;i<MF_ENEMIES;i++)if(g->enemies[i].state!=MF_ENEMY_ABSENT)++n;
    return n;
}
static int occupied_enemy_slots(const mf_game *g)
{
    int count=mf_enemy_count(g);
#if MF_RAT_BIRDS
    for(int i=0;i<MF_RAT_CAPACITY;i++)
        if(g->flock.birds[i].state!=MF_RAT_ABSENT)++count;
#endif
    return count;
}
int mf_enemy_limit(const mf_game *g)
{
    return g->players[0].active && g->players[1].active?3:2;
}
static int enemy_engaged(const mf_game *g,int index,int target)
{
    int i;for(i=0;i<MF_ENEMIES;i++)if(i!=index && g->enemies[i].target==target &&
        (g->enemies[i].state==MF_ENEMY_WINDUP || g->enemies[i].state==MF_ENEMY_ACTIVE))return 1;
    return 0;
}
#if MF_LEVEL1_PROGRESSION
static void hud_contact(mf_game *g,int player,int slot)
{
    if(g->enemy_class[slot]!=MF_ENEMY_SLIC_VIC && g->enemy_class[slot]!=MF_ENEMY_HANK && g->enemy_class[slot]!=MF_ENEMY_CORPORATE_PUNK && g->enemy_class[slot]!=MF_ENEMY_RICKY
#if MF_ROXIE_COMBAT
       && g->enemy_class[slot]!=MF_ENEMY_ROXIE
#if MF_EUGENE_COMBAT
       && g->enemy_class[slot]!=MF_ENEMY_EUGENE
#endif
#endif
       )return;
    g->hud_target[player]=slot+1;
    g->hud_contact_tick[player]=(unsigned)g->ticks;
}

int mf_hud_enemy_slot(const mf_game *g,int player)
{
    int slot=g->hud_target[player]-1;
    if(!living(&g->players[player]) || (unsigned)slot>=MF_ENEMIES ||
       (unsigned)g->ticks-g->hud_contact_tick[player]>=180 ||
       g->enemies[slot].state==MF_ENEMY_ABSENT || g->enemies[slot].hp<=0)return -1;
    return slot;
}
#endif

static void enemy_spawn(mf_game *g,int index,int initial)
{
#if MF_LEVEL1_PROGRESSION
    for(int p=0;p<MF_PLAYERS;++p)
        if(g->hud_target[p]==index+1)g->hud_target[p]=0;
#endif
    mf_enemy *e=&g->enemies[index];int i,left=10000,right=10000,y=178;
    if(occupied_enemy_slots(g)>=mf_enemy_limit(g)){e->timer=1;return;}
    for(i=0;i<MF_PLAYERS;i++) if(living(&g->players[i])) {
        int x=g->players[i].x/256;
        if(x-26<left)left=x-26;
        if(MF_WORLD_RIGHT-x<right)right=MF_WORLD_RIGHT-x;
        y=g->players[i].y>200*256?178:218;
    }
#if MF_LEVEL1_STAGE_CLEAR
    (void)initial;
    /* Score candidate screen/street boundaries against BOTH players and the
       other slot. Never teleport into a player's attack/reaction space. */
    {
        static const int lanes[4]={168,188,209,229};
        int n,best=-1,bx=0,by=0;
#if MF_LEVEL1_PROGRESSION
        int alone=!live_enemies(g);
#endif
        for(n=0;n<12;n++) {
            int x,cy,quality=10000,k;
            unsigned pick=g->spawn_rng=g->spawn_rng*1664525u+1013904223u;
            cy=lanes[(pick>>16)&3];
#if MF_LEVEL1_WORLD_FLOW
#if MF_LEVEL1_PROGRESSION
            /* Sample both edges and the middle, including when co-op
               fighters are waiting at opposite walls. */
            x=n<4?encounter_left(g):n<8?encounter_right(g):g->camera+160;
            cy=lanes[n&3];
#else
            x=(n&1)?g->camera+384+(int)((pick>>8)&31u):g->camera-96;
            if(!(n&1) && x<g->camera_floor+MF_WORLD_LEFT)continue;
            if(x<MF_ENEMY_WORLD_LEFT || x>MF_ENEMY_WORLD_RIGHT)continue;
#endif
#else
            if(n<8)x=clamp(g->camera+((n&1)?344:-24),MF_WORLD_LEFT,MF_WORLD_RIGHT);
            else {x=clamp(g->camera+48+(int)((pick>>8)%225u),MF_WORLD_LEFT,MF_WORLD_RIGHT);cy=(n&1)?229:168;}
#endif
#if MF_LEVEL1_PROGRESSION
            /* Keep the four spawn lanes spread across the usable depth. */
            int rear=(mf_world_rear_y(x*256)+255)/256;
            cy=rear+(cy-MF_ROAD_BACK)*(MF_ROAD_FRONT-rear)/(MF_ROAD_FRONT-MF_ROAD_BACK);
#endif
            for(k=0;k<MF_PLAYERS;k++)if(living(&g->players[k])) {
                int dx=abs_i(x-g->players[k].x/256),dy=abs_i(cy-g->players[k].y/256);
                int d=dx+2*dy;
#if MF_LEVEL1_PROGRESSION
                if(alone ? (dx<48 && dy<24) : (dx<80 && dy<40))d=0;
#else
                if(dx<80 && dy<40)d=0;
#endif
                if(d<quality)quality=d;
            }
            for(k=0;k<MF_ENEMIES;k++)if(k!=index && g->enemies[k].state!=MF_ENEMY_ABSENT) {
                int d=abs_i(x-g->enemies[k].x/256)+2*abs_i(cy-g->enemies[k].y/256);
                if(d<48)quality=0;
            }
            if(quality>best){best=quality;bx=x;by=cy;}
        }
#if MF_LEVEL1_PROGRESSION
        if(best<(alone?48:110))return;
#else
        if(best<110)return; /* Retry later; fairness wins over a deadline. */
#endif
        left=bx;right=by;
    }
#endif
    {
        mf_punk_ai *a=&g->punk[index];
        int k;
        unsigned seed=a->rng?a->rng:(0x50554e4bu^(unsigned)(index*7919));
        *a=(mf_punk_ai){0};a->rng=seed;
        a->behavior=(int)((punk_roll(a)>>16)&3u);
        a->lane=(a->rng&256u)?1:-1;
        for(k=0;k<MF_ENEMIES;k++)if(k!=index && g->enemies[k].state!=MF_ENEMY_ABSENT) {
            if(a->behavior==g->punk[k].behavior)a->behavior=(a->behavior+1)&3;
            if(g->punk[k].lane)a->lane=-g->punk[k].lane;
        }
    }
    g->enemy_class[index]=MF_ENEMY_CORPORATE_PUNK;
#if MF_RICKY_ENEMY
    /* Two CP, mixed, then two Ricky are possible without consuming spawn_rng. */
    g->ricky_punch[index]=0;g->ricky_jump[index]=(mf_ricky_jump){0};
    if((g->ricky_spawns++%8u)>=5u)g->enemy_class[index]=MF_ENEMY_RICKY;
#if MF_LEVEL1_PROGRESSION
    if(!(encounter(g)->enemy_types&(1u<<g->enemy_class[index])))
        g->enemy_class[index]=encounter(g)->enemy_types&MF_ENCOUNTER_PUNK?
            MF_ENEMY_CORPORATE_PUNK:MF_ENEMY_RICKY;
#endif
#endif
    *e=(mf_enemy){0};e->x=(initial?(index?530:390):(right>=left?MF_WORLD_RIGHT:26))*256;
    e->y=(index?218:y)*256;e->hp=MF_ENEMY_MAX_HP;e->facing=g->players[0].x<e->x?-1:1;
    e->state=MF_ENEMY_IDLE;e->grace=MF_ENEMY_SPAWN_GRACE+index*30;e->target=-1;
#if MF_LEVEL1_STAGE_CLEAR
    e->x=left*256;e->y=right*256;e->grace=MF_ENEMY_SPAWN_GRACE;
    e->facing=g->players[0].x<e->x?-1:1;
#endif
}
static void recover_player(mf_game *g,int index,int joining)
{
#if MF_LEVEL1_PROGRESSION
    g->hud_target[index]=0;
#endif
    mf_player *p=&g->players[index],*other=&g->players[1-index];
    int x=100+index*44,y=202;
#if MF_LEVEL1_WORLD_FLOW
    x+=g->camera;
#endif
    int left=MF_WORLD_LEFT,right=MF_WORLD_RIGHT;
#if MF_MEGA_ARCADE
    if(g->in_arcade) {
        left=MF_ARCADE_LEFT;
#if MF_EUGENE_COMBAT && MF_ARCADE_HYBRID
        if(g->camera_floor==MF_DANCE_CAMERA_MIN)left=MF_DANCE_CAMERA_MIN+26;
#endif
#if MF_EUGENE_COMBAT
        right=arcade_right(g);
#else
        right=MF_ARCADE_RIGHT;
#endif
    }
#endif
    if((joining || g->players[1].active) && living(other)) {x=clamp(other->x/256+(index?40:-40),left,right);y=other->y/256;}
    if(joining) {
        int lo=clamp(g->camera+32,left,right),hi=clamp(g->camera+288,left,right);
        if(x>hi && living(other))x=other->x/256-40;
        x=clamp(x,lo,hi);
        if(living(other))y=other->y/256+(other->y>200*256?-20:20);
    }
#if MF_PUNCH_COMBO
    mf_combo_reset(g,index);
#endif
    g->dash[index]=(mf_dash_state){0};
#if MF_DASH_ENABLED
    g->running_jump[index]=0;
#endif
    g->running_bat[index]=(mf_running_bat){0};
#if MF_LEVEL1_PROGRESSION
    g->heavy[index]=(mf_heavy_knockback){0};
#endif
    *p=(mf_player){0};p->active=1;p->health=MF_PLAYER_MAX_HEALTH;p->x=x*256;p->y=mf_world_clamp_y(p->x,y*256);
#if MF_MEGA_ARCADE
    if(g->in_arcade) {
#if MF_EUGENE_COMBAT
        p->y=arcade_player_lane(g,p->x,y*256);
#else
        p->y=mf_arcade_clamp_y(p->x,y*256);
#endif
#if MF_EUGENE_COMBAT
        if(index==1 && joining && (g->roxie_wave==ARCADE_MAIN || g->roxie_wave==ARCADE_EXTENDED))
            g->arcade_coop=1;
#endif
    }
#endif
    p->facing=1;p->invulnerable=120;p->a_blocked=1;
#if MF_BRUCE_RUNTIME
    if(bruce_arena_active(g))contain_arena_player(p);
#endif
#if MF_LEVEL1_PROGRESSION
    if(encounter_locked(g)) {
        if(index==1 && joining)g->encounter_coop=1;
        p->x=clamp(p->x,encounter_left(g)*256,encounter_right(g)*256);
        p->y=mf_world_clamp_y(p->x,p->y);
    }
#endif
#if MF_LEVEL1_PROGRESSION
    if(index==1 && joining && g->juice_cans[1].state==MF_JUICE_CAN_EMPTY
#if MF_ARCADE_HYBRID
       && (!g->in_arcade || g->casino)
#elif MF_EUGENE_COMBAT
       && !g->in_arcade
#endif
       )
        g->juice_cans[1].state=MF_JUICE_CAN_STOCKED;
#endif
    /* Recovery never resets another player, an enemy, barrels or the score. */
}
void mf_game_init(mf_game *g)
{
    int i;*g=(mf_game){0};recover_player(g,0,0);g->players[0].invulnerable=0;
    for(i=0;i<MF_DRUMS;i++)drum_reset(&g->drums[i],i);
#if MF_LEVEL1_PROGRESSION
    for(i=0;i<MF_PLAYERS;i++)g->fuel[i].amount=MF_FUEL_CAPACITY;
    g->juice_cans[0].state=MF_JUICE_CAN_STOCKED;
#endif
#if MF_LEVEL1_STAGE_CLEAR
    g->spawn_rng=0x4d554c4cu;g->spawn_wait=60;
#if MF_LEVEL1_PROGRESSION
    g->spawn_wait=encounter(g)->spawn_delay;
#endif
    for(i=0;i<MF_ENEMIES;i++)g->enemies[i].state=MF_ENEMY_ABSENT;
#else
    for(i=0;i<MF_ENEMIES;i++){g->enemies[i].state=MF_ENEMY_ABSENT;g->enemies[i].timer=1;}
    for(i=0;i<mf_enemy_limit(g);i++)enemy_spawn(g,i,1);
#endif
}
#if MF_LEVEL1_STAGE_CLEAR
static void stage_defeat(mf_game *g,int index,int owner)
{
    /* Called only at the live-HP -> DYING edge, never from despawn/respawn. */
#if MF_ARCADE_HYBRID
    if(g->casino){
        g->enemies[index].timer=MF_HANK_DOWN;
        if(g->penthouse)++g->pent_kos;else ++g->casino_kos;
        ++g->stage_kills;
        return;
    }
    if(g->stairwell){
        g->stair_owned&=~(1u<<index);
        g->stair_inbound&=~(1u<<index);
        ++g->stair_kos;
        return;
    }
#endif
#if MF_ARCADE_DEATH_VOCALS
    static const unsigned char cues[] = {
        [MF_ENEMY_ROXIE]=MF_DEATH_VOCAL_ROXIE, [MF_ENEMY_EUGENE]=MF_DEATH_VOCAL_EUGENE
    };
    unsigned kind=g->enemy_class[index];
    if (g->in_arcade && kind<sizeof(cues) && cues[kind])
        g->enemy_death_vocals|=((cues[kind]<<1)|(owner&1))<<(index*MF_DEATH_VOCAL_SLOT_BITS);
#else
    (void)owner;
#endif
#if MF_ROXIE_COMBAT
    if(g->in_arcade && (g->enemy_class[index]==MF_ENEMY_ROXIE
#if MF_EUGENE_COMBAT
       || g->enemy_class[index]==MF_ENEMY_EUGENE
#endif
       )) {
        ++g->stage_kills;
#if MF_EUGENE_COMBAT
        if(g->roxie_wave==ARCADE_MAIN || g->roxie_wave==ARCADE_EXTENDED) {
            ++g->arcade_kos;
            g->arcade_spawn_wait=ARCADE_RESPAWN;
        }
#endif
        return;
    }
#endif
    if(g->stage!=MF_STAGE_LEVEL1 || (g->enemy_class[index]!=MF_ENEMY_CORPORATE_PUNK
#if MF_RICKY_ENEMY
        && g->enemy_class[index]!=MF_ENEMY_RICKY
#endif
        ))return;
    ++g->stage_kills;
#if MF_LEVEL1_PROGRESSION
    if(encounter_locked(g) && g->encounter_kos<mf_encounter_quota(g))++g->encounter_kos;
#endif
#if !MF_LEVEL1_WORLD_FLOW
    if(g->stage_kills==MF_STAGE_KILL_TARGET) {
        g->stage=MF_STAGE_SETTLING;g->stage_timer=MF_STAGE_SETTLE_TICKS;
        g->spawn_wait=g->spawn_pair=0;
    }
#endif
}
static void stage_spawns(mf_game *g)
{
    int i,free_slots;
#if MF_LEVEL1_PROGRESSION
    const mf_encounter_definition *e=encounter(g);
    int delay=e->spawn_delay, jitter=e->spawn_jitter+1, pair_percent=e->pair_percent;
#else
    static const int low[4]={90,66,45,30},span[4]={61,55,46,37},pairs[4]={25,40,50,65};
    int phase=clamp(g->stage_kills/10,0,3);
    int delay=low[phase], jitter=span[phase], pair_percent=pairs[phase];
#endif
    unsigned roll;
    if(g->stage!=MF_STAGE_LEVEL1 || g->street_spawns_suspended)return;
#if MF_LEVEL1_PROGRESSION
    if(!encounter_locked(g) || live_enemies(g)>=mf_encounter_quota(g)-g->encounter_kos)return;
#endif
    if(g->spawn_wait>0 && --g->spawn_wait>0)return;
    free_slots=mf_enemy_limit(g)-occupied_enemy_slots(g);
#if MF_RAT_BIRDS
    /* Let ground enemies finish while the scheduler holds future wave slots. */
    if(g->flock.triggered && g->flock.sent<MF_RAT_FLOCK &&
       (!g->flock.sent || g->flock.waiting_second)) {
        int reserved=g->flock.sent?MF_RAT_SECOND_WAVE:MF_RAT_FIRST_WAVE;
        int wave_slots=MF_ENEMIES-occupied_enemy_slots(g)-reserved;
        if(free_slots>wave_slots)free_slots=wave_slots;
    }
#endif
    if(free_slots<=0)return;
    for(i=0;i<MF_ENEMIES;i++)if(g->enemies[i].state==MF_ENEMY_ABSENT)break;
    enemy_spawn(g,i,0);
    if(g->enemies[i].state==MF_ENEMY_ABSENT){g->spawn_wait=15;return;}
    roll=g->spawn_rng=g->spawn_rng*1664525u+1013904223u;
    if(!g->spawn_pair && free_slots==2 && (int)((roll>>8)%100u)<pair_percent) {
        g->spawn_pair=1;g->spawn_wait=18+(int)((roll>>16)%19u);
    }else {
        g->spawn_pair=0;g->spawn_wait=delay+(int)((roll>>16)%(unsigned)jitter);
    }
}
#endif
static void choose_target(mf_game *g,mf_enemy *e,int index)
{
    int i,best=-1,cost=0;
    if(e->target_lock>0)--e->target_lock;
    if(e->target>=0 && living(&g->players[e->target]) && e->target_lock)return;
    for(i=0;i<MF_PLAYERS;i++) if(living(&g->players[i])) {
        int d=abs_i(g->players[i].x-e->x)+2*abs_i(g->players[i].y-e->y);
#if MF_ARCADE_HYBRID
        if(g->stairwell)d+=abs_i(g->stair_actor[i].edge-g->stair_enemy[index].edge)*128*256;
#endif
        /* Prefer distributing attackers, but never cross the whole street
           solely to claim a different target. Stable ties favor enemy index. */
        int k;for(k=0;k<MF_ENEMIES;k++)if(k!=index && g->enemies[k].state!=MF_ENEMY_ABSENT &&
            g->enemies[k].hp>0 && g->enemies[k].target==i)d+=64*256;
        if(best<0 || d<cost || (d==cost && i==index)){best=i;cost=d;}
    }
    e->target=best;e->target_lock=120;
}
/* Audio only: all callers resolve damage before dispatching the result.
   Incoming hits use the victim's port, replacing any interrupted attack. */
static void hit_sound(mf_game *g,int actor,int health,int inorganic)
{
    if(inorganic && health<=0)g->events|=MF_WORLD_IMPACT|MF_COMBAT_DESTROY(actor);
    else g->events|=health>0?MF_COMBAT_NONKILL(actor):MF_COMBAT_CONNECT(actor);
}

#if MF_ARCADE_HYBRID
static void stair_effect(mf_game *,mf_stair_actor);
#endif
static void player_take_hit(mf_game *g,int i,int damage,int direction)
{
    mf_player *p=&g->players[i];
#if MF_DEV_MODE
    if (!g->god_mode)
#endif
        p->health=clamp(p->health-damage,0,MF_PLAYER_MAX_HEALTH);
#if MF_DASH_ENABLED
    dash_clear(&g->dash[i]);
    g->running_jump[i]=0;
#endif
    g->running_bat[i]=(mf_running_bat){0};
/* JAB BEGIN */
#if MF_JAB_COHESION
    g->jab[i].buffer=0;
#endif
/* JAB END */
    p->invulnerable=MF_BUCK_INVULNERABLE_TICKS;p->hurt=12;p->knockback=direction*650;
#if MF_ARCADE_HYBRID
    if(g->stairwell)stair_effect(g,g->stair_actor[i]);
#endif
    p->attack=p->bat=0;p->buffered=0;torch_interrupt(p);impact(g,p->x/256,p->y/256,48+p->height/256);hit_sound(g,i,p->health,0);g->events|=MF_COMBAT_HURT(i);
    if(!p->health)p->defeated=MF_BUCK_RECOVERY_TICKS;
#if MF_LEVEL1_PROGRESSION
    g->heavy[i]=(mf_heavy_knockback){0};
#endif
}

#if MF_LEVEL1_WORLD_FLOW
static void move_player_world(mf_game *g,int index,int delta)
{
    mf_player *p=&g->players[index];
    int lo=(g->camera+26)*256,hi=(g->camera+294)*256;
    const mf_player *other=&g->players[1-index];
    int limit=MF_WORLD_RIGHT;
#if MF_MEGA_ARCADE
#if MF_EUGENE_COMBAT
    if(g->in_arcade)limit=arcade_right(g);
#else
    if(g->in_arcade)limit=MF_ARCADE_RIGHT;
#endif
#endif
    if(hi>limit*256)hi=limit*256;
#if MF_LEVEL1_PROGRESSION
    if(encounter_locked(g)) {
        lo=encounter_left(g)*256;
        hi=encounter_right(g)*256;
    }
#endif
    if(living(other)) {
        if(p->x>=other->x && delta>0 && other->x+MF_WORLD_PAIR_SPAN*256<hi)hi=other->x+MF_WORLD_PAIR_SPAN*256<p->x?p->x:other->x+MF_WORLD_PAIR_SPAN*256;
        if(p->x<other->x && delta<0 && other->x-MF_WORLD_PAIR_SPAN*256>lo)lo=other->x-MF_WORLD_PAIR_SPAN*256>p->x?p->x:other->x-MF_WORLD_PAIR_SPAN*256;
    }
    int x=clamp(p->x+delta,lo,hi);
#if MF_MEGA_ARCADE
#if MF_EUGENE_COMBAT
    if(g->in_arcade) {
#if MF_ARCADE_HYBRID
        if(g->rooftop){
            p->y=arcade_player_lane(g,x,p->y);
            p->x=x;return;
        }
        int rear=(g->casino?MF_CASINO_REAR:arcade_player_rear(x/256))*256;
#else
        int rear=arcade_player_rear(x/256)*256;
#endif
        if(p->y<rear) {
#if MF_ARCADE_HYBRID
            if(x>p->x &&
               x>=MF_HYBRID_START*256 && p->x<(MF_HYBRID_START+MF_DANCE_REAR_RAMP)*256)
                p->y=rear;
            else
#endif
                return;
        }
    }
#else
    if(g->in_arcade && p->y<mf_arcade_rear(x/256)*256)return;
#endif
#endif
    p->x=x;
}
#endif

#if MF_LEVEL1_PROGRESSION
/* Keep the normal defeat clock running through the heavy animation. The
   remaining defeat time is already in the kneeling phase at handoff. */
typedef char mf_heavy_fits_defeat_clock[
    MF_HEAVY_TOTAL < MF_BUCK_RECOVERY_TICKS ? 1 : -1];
static void player_take_heavy_hit(mf_game *g,int i,int damage,int direction)
{
    mf_player *p=&g->players[i];
    player_take_hit(g,i,damage,direction);
    g->heavy[i]=(mf_heavy_knockback){.direction=direction};
    p->facing=-direction;
    p->hurt=p->knockback=p->height=p->vz=p->landing=0;
    p->moving=p->walk=p->attack_air=p->air_bat_used=p->hit_mask=0;
    p->combo_dir=p->tap_window=p->bat_window=0;
    torch_cancel(p);
#if MF_PUNCH_COMBO
    mf_combo_reset(g,i);
#endif
}

static void heavy_knockback_step(mf_game *g,int i,unsigned held)
{
    mf_player *p=&g->players[i];
    mf_heavy_knockback *heavy=&g->heavy[i];
    if(p->invulnerable)--p->invulnerable;
    if(!p->health && p->defeated>0)--p->defeated;
    p->buffered=0;
    if(mf_heavy_pose(heavy)==MF_HEAVY_AIR) {
        int flight=heavy->age-MF_HEAVY_RECOIL_TICKS+1;
        int speed=6*MF_SCALE-(flight-1)*40;
        move_player_world(g,i,heavy->direction*speed);
#if MF_EUGENE_COMBAT
        if(g->in_arcade)p->y=arcade_player_lane(g,p->x,p->y);
        else
#endif
        p->y=mf_world_clamp_y(p->x,p->y);
        p->height=200*MF_SCALE*flight*(MF_HEAVY_AIR_TICKS-flight)/
                  (MF_HEAVY_AIR_TICKS*MF_HEAVY_AIR_TICKS);
        if(flight==MF_HEAVY_AIR_TICKS) {
            impact(g,p->x/MF_SCALE,p->y/MF_SCALE,6);
            /* Use the fighter port so the ground hit can play over the car. */
            g->events|=MF_COMBAT_NONKILL(i)|MF_COMBAT_HEAVY_HIT(i);
        }
    }
    if(++heavy->age>=MF_HEAVY_TOTAL) {
        *heavy=(mf_heavy_knockback){0};
        p->a_blocked=(held&MF_A)!=0;
    }
}
#endif

#if MF_RAT_BIRDS
static mf_hitbox rat_hurtbox(const mf_rat_bird *bird)
{
    return hurtbox(bird->x/MF_SCALE,bird->lane,bird->height,13,8,18);
}

static void rat_defeat(mf_game *g,mf_rat_bird *bird,int actor)
{
    bird->state=MF_RAT_FALL;
    bird->age=0;
    ++g->flock.kos;
    g->score+=MF_ENEMY_DEFEAT_SCORE;
    hit_sound(g,actor,0,0);
}

/* A separate deterministic pattern keeps the street spawn RNG unchanged. */
static unsigned rat_variation(const mf_game *g,int slot)
{
    unsigned seed=(unsigned)g->ticks+(unsigned)g->flock.first_launch_x*31u+slot*101u;
    return (seed*1664525u+1013904223u)>>16;
}

static void rat_enter(mf_rat_bird *bird,int position,int slot,int target,
                      int second_wave,unsigned variation,int launch_x)
{
    /* These offsets overlap the standing punch and bat reach, with the
       lower two bands also passing the flamethrower's muzzle. */
    static const int lows[MF_RAT_FIRST_WAVE]={52,33,12};
    static const int stage_x[MF_RAT_FIRST_WAVE]={225,270,298};
    static const int stage_y[MF_RAT_FIRST_WAVE]={36,52,86};
    int index=second_wave?position+1:position;
    *bird=(mf_rat_bird){.state=MF_RAT_ENTRY,.vx=-MF_RAT_DIVE_SPEED,
        .hover_ticks=MF_RAT_HOVER_TICKS+variation%(MF_RAT_HOVER_JITTER+1),
        .stage_x=launch_x+stage_x[index]+(int)(variation%5)-2,
        .launch_x=launch_x,
        .stage_y=stage_y[index]+(int)(variation%5)-2,
        .position=position,.target=target,
        .low_height=lows[slot]+(int)(variation%5)-2,
        .exit_height=190+(int)(variation%21)};
}

static void rat_windup(mf_game *g,mf_rat_bird *bird)
{
    static const int lane_offsets[MF_RAT_FIRST_WAVE]={-12,0,12};
    const mf_player *target=&g->players[bird->target];
    if(!living(target))target=&g->players[1-bird->target];
    int x=bird->stage_x;
    int y=bird->stage_y;
    if(bird->state==MF_RAT_ENTRY) {
        int entry_x=bird->launch_x+342+bird->position*9;
        x=entry_x+(x-entry_x)*bird->age/MF_RAT_ENTRY_TICKS;
        int source=-6-bird->position*8;
        y=source+(y-source)*bird->age/MF_RAT_ENTRY_TICKS;
    } else {
        int bob=bird->age%12;
        y+=(bob<6?bob:12-bob)/2;
    }
    bird->x=x*MF_SCALE;
    /* Entry and hover are above the horizontal Last Call street. */
    bird->lane=clamp(target->y/MF_SCALE+lane_offsets[bird->position],
                     MF_ROAD_BACK,MF_ROAD_FRONT);
    bird->height=bird->lane-y;
    if(bird->state==MF_RAT_ENTRY && bird->age>=MF_RAT_ENTRY_TICKS) {
        bird->state=MF_RAT_STAGE;
        bird->age=0;
    } else if(bird->state==MF_RAT_STAGE && bird->age>=bird->hover_ticks) {
        int approach=bird->x-target->x-MF_RAT_LOW_SPEED*MF_RAT_LOW_TICKS/2;
        bird->aim_tick=clamp(approach/MF_RAT_DIVE_SPEED,
                            MF_RAT_DIVE_MIN_TICKS,MF_RAT_DIVE_MAX_TICKS);
        bird->start_height=bird->height;
        bird->state=MF_RAT_SWOOP;
        bird->age=0;
    }
}

static void rat_step(mf_game *g,mf_rat_bird *bird)
{
    if(bird->state==MF_RAT_ABSENT)return;
    ++bird->age;
    if(bird->state==MF_RAT_ENTRY || bird->state==MF_RAT_STAGE) {
        rat_windup(g,bird);
        return;
    }
    if(bird->state==MF_RAT_FALL) {
        bird->x+=bird->vx/3;
        bird->height=clamp(bird->height-3-bird->age,0,200);
        if(!bird->height && bird->age>=6) {
            bird->state=MF_RAT_SPLAT;
            bird->age=0;
        }
        return;
    }
    if(bird->state==MF_RAT_SPLAT) {
        if(bird->age>=24)bird->state=MF_RAT_ABSENT;
        return;
    }
    int age=bird->age;
    int low_end=bird->aim_tick+MF_RAT_LOW_TICKS;
    if(age<=bird->aim_tick) {
        int remaining=bird->aim_tick-age,span=bird->aim_tick;
        bird->vx=-MF_RAT_DIVE_SPEED;
        bird->height=bird->low_height+
            (bird->start_height-bird->low_height)*remaining*remaining/(span*span);
    } else if(age<=low_end) {
        bird->vx=-MF_RAT_LOW_SPEED;
        bird->height=bird->low_height;
    } else {
        int rise=clamp(age-low_end,0,MF_RAT_CLIMB_TICKS);
        bird->vx=-MF_RAT_EXIT_SPEED;
        bird->height=bird->low_height+
            (bird->exit_height-bird->low_height)*rise*rise/(MF_RAT_CLIMB_TICKS*MF_RAT_CLIMB_TICKS);
    }
    bird->x+=bird->vx;
    if(!bird->hit && bird->height<=80) {
        for(int i=0;i<MF_PLAYERS;i++) {
            mf_player *p=&g->players[i];
            if(!living(p) || p->invulnerable ||
               !mf_boxes_overlap(rat_hurtbox(bird),mf_player_hurtbox(p)))continue;
            bird->hit=1;
            player_take_hit(g,i,5,bird->vx<0?-1:1);
            break;
        }
    }
    /* Exit at the wave's original left edge, even if the camera has moved. */
    if(age>low_end && (bird->x/MF_SCALE<=bird->launch_x-MF_RAT_FLIGHT_HALF_WIDTH ||
                       age>=MF_RAT_TIMEOUT))
        bird->state=MF_RAT_ABSENT;
}

static void rat_flock_step(mf_game *g)
{
    mf_rat_flock *flock=&g->flock;
    if(g->bruce.active || g->street_spawns_suspended) {
        for(int i=0;i<MF_RAT_CAPACITY;i++)flock->birds[i].state=MF_RAT_ABSENT;
        return;
    }

    const mf_player *first=&g->players[0],*second_player=&g->players[1];
    const mf_player *lead=living(first)?first:second_player;
    if(living(second_player) && second_player->x>lead->x)lead=second_player;
    int in_store=living(lead) && lead->x>=MF_LAST_CALL_LEFT*MF_SCALE &&
                 lead->x<MF_LAST_CALL_RIGHT*MF_SCALE;
    if(in_store)flock->triggered=1;
    else if(flock->triggered && living(lead))flock->sent=MF_RAT_FLOCK;

    for(int i=0;i<MF_RAT_CAPACITY;i++)rat_step(g,&flock->birds[i]);
    if(!in_store || flock->sent==MF_RAT_FLOCK)return;

    int second=flock->sent==MF_RAT_FIRST_WAVE;
    if(second) {
        for(int i=0;i<MF_RAT_CAPACITY;i++) {
            const mf_rat_bird *bird=&flock->birds[i];
            if(bird->state==MF_RAT_ENTRY || bird->state==MF_RAT_STAGE ||
               (bird->state==MF_RAT_SWOOP && bird->age<bird->aim_tick))return;
        }
        if(!flock->waiting_second) {
            flock->waiting_second=1;
            flock->delay=MF_RAT_WAVE_GAP+rat_variation(g,0)%(MF_RAT_WAVE_JITTER+1);
            return;
        }
        if(flock->delay && --flock->delay)return;
    }
    int count=second?MF_RAT_SECOND_WAVE:MF_RAT_FIRST_WAVE;
    if(occupied_enemy_slots(g)+count>MF_ENEMIES)return;

    if(!second)flock->first_launch_x=g->camera;
    for(int i=0,spawned=0;i<MF_RAT_CAPACITY && spawned<count;i++) {
        if(flock->birds[i].state!=MF_RAT_ABSENT)continue;
        unsigned variation=rat_variation(g,spawned);
        int target=(spawned+second)&1;
        if(!living(&g->players[target]))target=lead==second_player;
        int slot=second?(spawned==0?0:2):spawned;
        rat_enter(&flock->birds[i],spawned,slot,target,second,variation,g->camera);
        rat_windup(g,&flock->birds[i]);
        ++spawned;
    }
    flock->sent+=count;
}
#endif

#if MF_VEHICLE_AMBUSH
enum { VEHICLE_WARN=90, VEHICLE_FIRST=109, VEHICLE_GAP=120, VEHICLE_RETURN=126,
       VEHICLE_SECOND_START=VEHICLE_WARN+VEHICLE_FIRST+VEHICLE_GAP,
       VEHICLE_THIRD_START=VEHICLE_SECOND_START+VEHICLE_RETURN+VEHICLE_GAP,
       VEHICLE_END=VEHICLE_THIRD_START+VEHICLE_FIRST, VEHICLE_LATER_WARN=48,
       VEHICLE_MID=(MF_ROAD_BACK+MF_ROAD_FRONT)/2,
       VEHICLE_JUMP_CLEARANCE=18*256, VEHICLE_BUMPER_CLEARANCE=8*256 };
/* The upright tire contacts span roughly -64..+43 pixels from the
   texture anchor before mirroring. At 1:5 the local road moves up to
   13 pixels beneath them. Inset the two outer lanes from 168..229
   to keep both tire patches clear of the curb and near edge. */
static const struct { int start,duration,direction,lane,back,front; } vehicle_passes[]={
    {VEHICLE_WARN,VEHICLE_FIRST,1,214,VEHICLE_MID-4,MF_ROAD_FRONT},
    {VEHICLE_SECOND_START,VEHICLE_RETURN,-1,187,MF_ROAD_BACK,VEHICLE_MID+4},
    {VEHICLE_THIRD_START,VEHICLE_FIRST,1,200,200-12,200+12}
};

int mf_vehicle_warning_lane(const mf_game *g)
{
    int tick=g->vehicle_tick;
    if(tick>0 && tick<=VEHICLE_WARN)return vehicle_passes[0].lane;
    for(unsigned pass=1;pass<sizeof(vehicle_passes)/sizeof(vehicle_passes[0]);pass++)
        if(tick>vehicle_passes[pass].start-VEHICLE_LATER_WARN &&
           tick<=vehicle_passes[pass].start)return vehicle_passes[pass].lane;
    return 0;
}

#if MF_LEVEL1_PROGRESSION
static void encounter_advance(mf_game *g)
{
    unsigned next=g->encounter_index+1;
    if(!g->encounter_cleared || g->bruce.active || next>=MF_ENCOUNTER_COUNT)return;
    for(int i=0;i<MF_PLAYERS;i++) {
        if(living(&g->players[i]) && g->players[i].x>=mf_encounters[next].activation_x*256) {
            g->encounter_index=next;
            g->encounter_kos=g->encounter_cleared=0;
            g->encounter_coop=g->players[1].active;
            g->spawn_wait=encounter(g)->spawn_delay;
            g->spawn_pair=0;
            return;
        }
    }
}

static void encounter_clear(mf_game *g)
{
    if(!encounter_locked(g) || g->encounter_kos<mf_encounter_quota(g) || mf_enemy_count(g))return;
    if((encounter(g)->dependencies&MF_ENCOUNTER_WAIT_VEHICLE) && g->vehicle_tick<=VEHICLE_END)return;
    g->encounter_cleared=1;
}

static void encounter_solo_limit(mf_game *g)
{
#if MF_ARCADE_HYBRID
    if(g->casino)return; /* keep live actors when port two leaves */
#endif
    if(live_enemies(g)<=mf_enemy_limit(g))return;
    int retired=-1, farthest=-1;
    for(int i=0;i<MF_ENEMIES;i++) {
        mf_enemy *e=&g->enemies[i];
        if(e->hp<=0 || e->state==MF_ENEMY_ABSENT)continue;
        int distance=abs_i(e->x-g->players[0].x);
        if(distance>farthest){retired=i;farthest=distance;}
    }
    if(retired>=0)g->enemies[retired]=(mf_enemy){0};
}
#endif

#if MF_LEVEL1_PROGRESSION
/* Garage and later presets begin beyond the pickup checkpoint. */
static void retire_juice_cans(mf_game *g)
{
    for(int i=0;i<MF_JUICE_CANS;i++)g->juice_cans[i].state=MF_JUICE_COLLECTED;
}

static int supply_x(const mf_game *g,int i)
{
#if MF_ARCADE_HYBRID
    if(g->casino)return MF_CASINO_CAN_X+i*MF_CASINO_CAN_GAP;
#else
    (void)g;
#endif
    return mf_juice_can_x(i);
}

static int supply_closed(const mf_game *g,int i)
{
#if MF_ARCADE_HYBRID
    if(g->casino)return g->juice_cans[i].state==MF_JUICE_CAN_STOCKED;
#endif
    return mf_juice_can_closed(&g->juice_cans[i]);
}

static mf_hitbox juice_can_hurtbox(const mf_game *g,int i)
{
    return hurtbox(supply_x(g,i),MF_JUICE_CAN_LANE,0,12,5,46);
}

static void break_juice_can(mf_game *g,int i)
{
    mf_juice_can *can=&g->juice_cans[i];
    can->pop_ticks=can->state==MF_JUICE_CAN_STOCKED?MF_JUICE_POP_TICKS:0;
    can->state=can->pop_ticks?MF_JUICE_REVEALED:MF_JUICE_CAN_BROKEN;
    can->flame_ticks=0;
    impact(g,supply_x(g,i),MF_JUICE_CAN_LANE,30);
    g->events|=MF_WORLD_IMPACT;
}

static void flame_juice_cans(mf_game *g)
{
    for(int i=0;i<MF_JUICE_CANS;i++) {
        mf_juice_can *can=&g->juice_cans[i];
        if(!supply_closed(g,i))continue;
        mf_hitbox box=juice_can_hurtbox(g,i);
        if(!mf_torch_hits(&g->players[0],box) && !mf_torch_hits(&g->players[1],box)) {
            can->flame_ticks=0;
            continue;
        }
        if(++can->flame_ticks>=2*MF_TORCH_DAMAGE_TICKS)break_juice_can(g,i);
    }
}

#if MF_EUGENE_COMBAT
static void arcade_juice_break(mf_game *g,int drum)
{
    if(!g->in_arcade || !drum)return;
    mf_juice_can *drop=&g->juice_cans[drum-1];
    int stocked=drum==1 || (g->players[0].active && g->players[1].active);
    drop->state=stocked?MF_JUICE_REVEALED:MF_JUICE_CAN_BROKEN;
    drop->pop_ticks=stocked?MF_JUICE_POP_TICKS:0;
}
#endif

/* Ground coordinates are independent of the sprite's visual bob. */
static int collect_health_pickup(mf_game *g,int x,int lane,int heal)
{
    mf_player *recipient=0;
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        if(!living(p) || p->health>=MF_PLAYER_MAX_HEALTH ||
           abs_i(p->x-x*MF_SCALE)>17*MF_SCALE ||
           abs_i(p->y-lane*MF_SCALE)>9*MF_SCALE ||
           p->height>8*MF_SCALE)continue;
        if(!recipient || p->health<recipient->health)recipient=p;
    }
    if(!recipient)return 0;
    recipient->health=clamp(recipient->health+heal,0,MF_PLAYER_MAX_HEALTH);
#if MF_BRUCE_VICTORY_CHUG
    ++g->juice_pickups;
#else
    g->events|=MF_WORLD_IMPACT;
#endif
    return 1;
}

static void update_juice_drops(mf_game *g)
{
    for(int i=0;i<MF_JUICE_CANS;i++) {
        mf_juice_can *can=&g->juice_cans[i];
        if(can->state!=MF_JUICE_REVEALED)continue;
        if(can->pop_ticks) {
            --can->pop_ticks;
            continue;
        }
        int x=supply_x(g,i),lane=MF_JUICE_DROP_LANE;
#if MF_EUGENE_COMBAT
        if(g->in_arcade
#if MF_ARCADE_HYBRID
           && !g->casino
#endif
        ) {
            x=g->drums[i+1].x/MF_SCALE;
            lane=g->drums[i+1].y/MF_SCALE;
        }
#endif
        if(collect_health_pickup(g,x,lane,50))
            can->state=MF_JUICE_COLLECTED;
    }
}
#endif

static int vehicle_contact(int x,int y,int height,unsigned pass,int left,int right)
{
    /* Feet above the low bumper overhangs meet the shorter body. Sweep
       both footprints from the previous position to prevent tunneling. */
    int reach=height>=VEHICLE_BUMPER_CLEARANCE?56:64;
    return height<VEHICLE_JUMP_CLEARANCE &&
           x/256>=left-reach && x/256<=right+reach &&
           y>=vehicle_passes[pass].back*256 && y<=vehicle_passes[pass].front*256;
}

static void vehicle_step(mf_game *g)
{
    int tick=g->vehicle_tick, progress, duration, i, previous;
    unsigned pass;
    int left=g->vehicle_camera-100,right=g->vehicle_camera+420;
    g->vehicle_dir=0;
    if(!tick){
        for(i=0;i<MF_PLAYERS;i++)if(living(&g->players[i]) &&
           g->players[i].x>=MF_VEHICLE_TRIGGER_X*256){
            g->vehicle_camera=g->camera;
            g->vehicle_tick=1;
            g->events|=MF_VEHICLE_WARNING;
            break;
        }
        return;
    }
    if(tick>VEHICLE_END)return;
    ++g->vehicle_tick;
    for(pass=0;pass<sizeof(vehicle_passes)/sizeof(vehicle_passes[0]);pass++){
        if(tick<vehicle_passes[pass].start){
            g->vehicle_hits=0;
            if(pass && tick==vehicle_passes[pass].start-VEHICLE_LATER_WARN)
                g->events|=MF_VEHICLE_WARNING;
            return;
        }
        if(tick<vehicle_passes[pass].start+vehicle_passes[pass].duration)break;
    }
    if(pass==sizeof(vehicle_passes)/sizeof(vehicle_passes[0]))return;
    progress=tick-vehicle_passes[pass].start;
    duration=vehicle_passes[pass].duration;
    g->vehicle_dir=vehicle_passes[pass].direction;
    g->vehicle_lane=vehicle_passes[pass].lane;
    previous=g->vehicle_x;
    g->vehicle_x=g->vehicle_dir>0?left+(right-left)*progress/(duration-1):
                                  right-(right-left)*progress/(duration-1);
    if(!progress)previous=g->vehicle_x;
    left=previous<g->vehicle_x?previous:g->vehicle_x;
    right=previous>g->vehicle_x?previous:g->vehicle_x;
    for(i=0;i<MF_PLAYERS;i++){
        mf_player *p=&g->players[i];
        if(!living(p) || p->invulnerable || (g->vehicle_hits&(1u<<i)))continue;
        if(!vehicle_contact(p->x,p->y,p->height,pass,left,right))continue;
        g->vehicle_hits|=1u<<i;
#if MF_LEVEL1_PROGRESSION
        player_take_heavy_hit(g,i,50,g->vehicle_dir);
#else
        player_take_hit(g,i,50,g->vehicle_dir);
#endif
    }
    for(i=0;i<MF_ENEMIES;i++){
        mf_enemy *e=&g->enemies[i];
        int height=0;
#if MF_RICKY_ENEMY
        if(g->enemy_class[i]==MF_ENEMY_RICKY && g->ricky_jump[i].active)
            height=g->ricky_jump[i].height*256;
#endif
        if(e->hp<=0 || e->state==MF_ENEMY_ABSENT || e->state==MF_ENEMY_DYING ||
           !vehicle_contact(e->x,e->y,height,pass,left,right))continue;
        e->hp=0;e->state=MF_ENEMY_DYING;e->timer=30;
        e->vx=g->vehicle_dir*850;e->burn=e->burn_clock=e->fire_flash=0;
#if MF_RICKY_ENEMY
        g->ricky_jump[i].active=0;
#endif
        /* Environmental KO. The player score and spawn progression use only
           credited player KOs. */
    }
}
#endif

#if MF_ROXIE_COMBAT
#include "roxie_combat_step.h"
#if MF_EUGENE_COMBAT
#include "eugene_combat_step.h"
#if MF_ARCADE_HYBRID
int mf_dance_floor_hint(const mf_game *g)
{
    return g->in_arcade && g->roxie_wave==ARCADE_CLEARED && !g->dance_floor_entered;
}

static void dance_floor_visit(mf_game *g)
{
    if(mf_dance_floor_hint(g))
        for(int i=0;i<MF_PLAYERS;i++)
            if(g->players[i].active && g->players[i].health>0 &&
               g->players[i].x>=MF_HYBRID_START*256)
                g->dance_floor_entered=1;
}

static __attribute__((noinline,optimize("Os"))) void stairwell_trigger(mf_game *g)
{
    if(g->beach.phase!=BEACH_DONE || g->beach.results)return;
    for(int i=0;i<MF_PLAYERS;i++) {
        const mf_player *p=&g->players[i];
        if(living(p) && p->x>=MF_STAIR_TRIGGER_LEFT*256 && p->y<=MF_STAIR_TRIGGER_FRONT*256) {
            g->stair_fade=1;
            return;
        }
    }
}

__attribute__((noinline,optimize("Os"))) void mf_stairwell_enter(mf_game *g)
{
    g->rooftop=g->penthouse=g->pent_kos=g->pent_spawned=g->pent_wait=g->lift=0;
    g->casino_armed=g->casino_fade=0;
    g->casino=g->casino_loading=0;
    g->stairwell=1;
    g->in_arcade=1;
    g->beach.phase=BEACH_DONE;
    g->camera=g->camera_floor=g->stair_camera_x=0;
    g->spark=g->hitstop=0;
    g->stair_kos=g->stair_arrivals=g->stair_complete=g->stair_highwater=g->stair_next=0;
    g->stair_fraction[0]=g->stair_fraction[1]=g->stair_opening=g->stair_inbound=0;
    for(int i=0;i<MF_PLAYERS;i++)g->stair_stride[i]=0;
    g->stair_owned=g->stair_wait=0;
    for(int i=0;i<MF_ENEMIES;i++)g->stair_hidden[i]=0;
    g->stair_rng=g->ticks+0x91c53u;
    g->roxie_slow[0]=g->roxie_slow[1]=0;
    g->stair_quota=g->players[1].active?MF_STAIR_COOP_KOS:MF_STAIR_SOLO_KOS;
    for(int i=0;i<MF_ENEMIES;i++)g->enemies[i]=(mf_enemy){.state=MF_ENEMY_ABSENT};
    for(int i=0;i<MF_DRUMS;i++)g->drums[i].hp=0;
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        if(!p->active)continue;
        g->stair_actor[i]=(mf_stair_actor){.x=46+36*i,.depth=MF_STAIR_REAR_DEPTH+10*i};
        p->x=g->stair_actor[i].x*256;p->y=g->stair_actor[i].depth*256;
        p->facing=1;
        p->height=p->vz=p->landing=p->moving=p->walk=p->hurt=p->knockback=0;
        p->attack=p->attack_air=p->bat=p->buffered=p->hit_mask=0;
        p->air_bat_used=p->combo_dir=p->tap_window=p->bat_window=0;
        p->previous_directions=0;
        p->a_blocked=1;
        torch_cancel(p);
        g->heavy[i]=(mf_heavy_knockback){0};
        g->running_bat[i]=(mf_running_bat){0};
#if MF_DASH_ENABLED
        dash_clear(&g->dash[i]);
        g->running_jump[i]=0;
#endif
#if MF_PUNCH_COMBO
        mf_combo_reset(g,i);
#endif
    }
}

static unsigned casino_random(mf_game *g)
{
    g->stair_rng=g->stair_rng*1664525u+1013904223u;
    return g->stair_rng>>16;
}

/* Shuffle the suffix only. Reject triples, including the fixed opener. */
static __attribute__((noinline,optimize("Os"))) void casino_shuffle(mf_game *g)
{
    unsigned char *r=g->casino_roster;
    for(int i=0;i<MF_CASINO_ORIGINAL;i++)r[i]=i&1?MF_ENEMY_SLIC_VIC:MF_ENEMY_HANK;
    for(int retry=0;retry<24;retry++){
        for(int i=MF_CASINO_ORIGINAL-1;i>1;--i){
            int j=1+casino_random(g)%i;
            unsigned char t=r[j];r[j]=r[i];r[i]=t;
        }
        int i=2;
        while(i<MF_CASINO_ORIGINAL && (r[i]!=r[i-1] || r[i]!=r[i-2]))++i;
        if(i==MF_CASINO_ORIGINAL)return;
    }
    for(int i=0;i<MF_CASINO_ORIGINAL;i++)r[i]=i&1?MF_ENEMY_SLIC_VIC:MF_ENEMY_HANK;
}

/* A leftward crossing permanently queues the encounter. A dying actor
   still owns its slot until the last frame of the normal KO animation. */
static __attribute__((noinline,optimize("Os"))) void casino_progress(mf_game *g)
{
    /* Camera coordinates relative to the old bar. The original ten keep
       their triggers, shuffle, side selection and spawn caps. */
    static const short trigger[]={1120,1080,995,865,730,590,445,305,175,65,
                                  -68,-163,-328,-390};
    _Static_assert(sizeof trigger/sizeof *trigger==MF_CASINO_TOTAL,"Casino quota");
    int camera=g->camera-MF_CASINO_EXTENSION;
    while(g->casino_due<MF_CASINO_TOTAL && camera<=trigger[g->casino_due])++g->casino_due;
    int room=mf_enemy_limit(g)-mf_enemy_count(g);
    for(int i=0;room>0 && i<MF_ENEMIES && g->casino_spawned<g->casino_due;i++){
        if(g->enemies[i].state!=MF_ENEMY_ABSENT)continue;
        int n=g->casino_spawned;
        int extra=n>=MF_CASINO_ORIGINAL;
        /* Retain queued arrivals on a retreat, but never deploy the final
           group in the original room. Enter from beyond the viewport. */
        if(extra && camera>0)break;
        ++g->casino_spawned;
        --room;
        for(int p=0;p<MF_PLAYERS;p++)if(g->hud_target[p]==i+1)g->hud_target[p]=0;
        int kind=extra?(n==MF_CASINO_ORIGINAL+1?MF_ENEMY_HANK:MF_ENEMY_SLIC_VIC)
                      :g->casino_roster[n];
        g->enemy_class[i]=kind;
        g->hank_wait[i]=g->vic_smash[i]=0;
        g->photo[i].owner=MF_ENEMIES;
        int left=camera>=64 && (camera>1056 || n%3!=0);
        /* Flank from the right near the arch. Stagger slots if several
           arrivals were delayed by the active-enemy cap. */
        if(extra)left=g->camera>=112 && !(g->camera<=178 && (n&1));
        int x=g->camera+(left?-56:376);
        if(extra){
            if(left)x-=20*i;
            else if(g->camera<112)x+=20*i;
            if(abs_i(x-MF_CASINO_DOOR)<48)x=MF_CASINO_DOOR-48;
        }
        g->punk[i]=(mf_punk_ai){0};
        g->enemies[i]=(mf_enemy){.x=x*256,.y=(n?190+16*i:204)*256,
            .hp=kind==MF_ENEMY_HANK?MF_HANK_HP:MF_ENEMY_MAX_HP,
            .target=-1,.facing=left?1:-1,.state=MF_ENEMY_IDLE,.grace=36};
    }
}

void mf_penthouse_enter(mf_game *g)
{
    mf_stairwell_enter(g);
    g->stairwell=0;
    g->casino=g->penthouse=1;
    g->casino_fade=MF_CASINO_FADE_TICKS;
    for(int i=0;i<MF_PLAYERS;i++){
        g->hud_target[i]=0;
        g->players[i].x=(130+60*i)*256;
        g->players[i].y=(204+10*i)*256;
    }
    for(int i=0;i<MF_ENEMIES;i++)g->photo[i]=(mf_eugene_shot){0};
}

void mf_rooftop_enter(mf_game *g)
{
    /* The casino checkpoint remains the restart point. */
    mf_penthouse_enter(g);
    g->penthouse=0;
    g->rooftop=1;
    g->brion=(mf_bruce){0};
    for(int i=0;i<MF_PLAYERS;i++){
        g->players[i].x=(g->players[1].active?118+44*i:140)*256;
        g->players[i].y=(198+16*i)*256;
    }
}

static void pent_progress(mf_game *g)
{
    int count=mf_enemy_count(g);
    if(g->pent_wait){--g->pent_wait;return;}
    if(g->pent_spawned>=MF_PENT_TOTAL || count>=mf_enemy_limit(g))return;
    for(int i=0;i<MF_ENEMIES;i++){
        if(g->enemies[i].state!=MF_ENEMY_ABSENT)continue;
        int left=g->pent_spawned++%2;
        g->pent_wait=g->pent_spawned==MF_PENT_TOTAL?0:71;
        g->enemy_class[i]=MF_ENEMY_SLIC_VIC;
        g->vic_smash[i]=0;
        g->photo[i]=(mf_eugene_shot){.owner=MF_ENEMIES};
        for(int p=0;p<MF_PLAYERS;p++)if(g->hud_target[p]==i+1)g->hud_target[p]=0;
        g->enemies[i]=(mf_enemy){.x=(left?-36:356)*256,.y=(190+16*i)*256,
            .hp=MF_ENEMY_MAX_HP,.target=-1,.facing=left?1:-1,.state=MF_ENEMY_IDLE,.grace=36};
        return;
    }
}

static void lift_door(mf_game *g,unsigned connected)
{
    if(g->pent_kos!=MF_PENT_TOTAL || mf_enemy_count(g))return;
    if(g->lift<MF_LIFT_OPEN){++g->lift;return;}
    int ready=0;
    for(int i=0;i<MF_PLAYERS;i++){
        mf_player *p=&g->players[i];
        if(!(connected&(1u<<i)) || !living(p))continue;
        if(abs_i(p->x/256-160)>32 || p->y>198*256 || p->height || p->hurt ||
           p->attack || p->torch || p->charge)return;
        ready=1;
    }
    if(ready){
        for(int i=0;i<MF_PLAYERS;i++){
#if MF_DASH_ENABLED
            dash_clear(&g->dash[i]);
#endif
            g->players[i].moving=1;
        }
        ++g->lift;
    }
}

/* Arm only after the last KO animation, with someone outside the arch.
   Finishing a fight while standing at the exit must never auto-complete. */
static void casino_door(mf_game *g)
{
    if(g->casino_kos!=MF_CASINO_TOTAL || mf_enemy_count(g))return;
    unsigned alive=0,outside=0;
    for(int i=0;i<MF_PLAYERS;i++){
        const mf_player *p=&g->players[i];
        if(!living(p))continue;
        alive|=1u<<i;
        if(abs_i(p->x/256-MF_CASINO_DOOR)>32 || p->y>198*256)outside|=1u<<i;
        else if(p->height || p->hurt)return;
    }
    /* A disconnect alone is not an approach by the remaining player. */
    if(!outside && (alive & g->casino_armed))g->casino_fade=1;
    g->casino_armed=outside;
}

/* The same transient combat reset applies on either side of the door.
   Health, score, fuel and join state belong to the continuing run. */
__attribute__((noinline,optimize("Os"))) void mf_casino_enter(mf_game *g)
{
    mf_stairwell_enter(g);
    g->stairwell=0;
    g->casino=1;
    g->camera=MF_CASINO_CAMERA;
    g->roxie_wave=0;
    g->vehicle_tick=VEHICLE_END+1;
    g->vehicle_dir=g->street_spawns_suspended=0;
    g->bruce=(mf_bruce){0};
    g->flock=(mf_rat_flock){0};
    g->casino_due=g->casino_spawned=g->casino_kos=0;
    g->stair_rng^=g->spawn_rng;
    casino_shuffle(g);

    g->juice_cans[0]=(mf_juice_can){.state=MF_JUICE_CAN_STOCKED};
    g->juice_cans[1]=(mf_juice_can){.state=g->players[1].active?MF_JUICE_CAN_STOCKED:MF_JUICE_CAN_EMPTY};
    for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++)g->roxie_gum[i]=(mf_roxie_gum){0};
    for(int i=0;i<MF_EUGENE_SHOTS;i++)g->eugene_shots[i]=(mf_eugene_shot){0};
    for(int i=0;i<MF_PLAYERS;i++){
        g->hud_target[i]=0;
        mf_player *p=&g->players[i];
        if(!p->active)continue;
        p->x=(MF_CASINO_ENTRY-36*i)*256;p->y=(194+22*i)*256;p->facing=-1;
    }
    for(int i=0;i<MF_ENEMIES;i++){
        g->enemy_class[i]=MF_ENEMY_HANK;
        g->photo[i]=(mf_eugene_shot){0};
        g->hank_wait[i]=0;
        g->ricky_jump[i]=(mf_ricky_jump){0};
    }
    casino_progress(g);

}

const mf_stair_point mf_stair_nodes[MF_STAIR_EDGES+1]={
    {24,MF_STAIR_REAR_DEPTH,0}, {MF_STAIR_LEFT,MF_STAIR_REAR_DEPTH,0},
    {MF_STAIR_RIGHT,MF_STAIR_REAR_DEPTH,MF_STAIR_RISE},
    {MF_STAIR_RIGHT,MF_STAIR_FRONT_DEPTH,MF_STAIR_RISE},
    {MF_STAIR_LEFT,MF_STAIR_FRONT_DEPTH,2*MF_STAIR_RISE},
    {MF_STAIR_LEFT,MF_STAIR_REAR_DEPTH,2*MF_STAIR_RISE},
    {MF_STAIR_RIGHT,MF_STAIR_REAR_DEPTH,3*MF_STAIR_RISE},
    {MF_STAIR_RIGHT,MF_STAIR_GALLERY_DEPTH,3*MF_STAIR_RISE},
    {MF_STAIR_LEFT,MF_STAIR_GALLERY_DEPTH,3*MF_STAIR_RISE}
};

static int stair_elevation(mf_stair_point a,mf_stair_point b,int t)
{
    int rise=t/MF_STAIR_TREAD*MF_STAIR_TREAD+
        clamp(t%MF_STAIR_TREAD-MF_STAIR_FLAT,0,MF_STAIR_TREAD-MF_STAIR_FLAT)*4;
    return a.elevation+(b.elevation-a.elevation)*rise/MF_STAIR_EDGE;
}

mf_stair_point mf_stairwell_point(int edge,int station)
{
    mf_stair_point a=mf_stair_nodes[edge],b=mf_stair_nodes[edge+1];
    return (mf_stair_point){
        a.x+(b.x-a.x)*station/MF_STAIR_EDGE,
        a.depth+(b.depth-a.depth)*station/MF_STAIR_EDGE,
        stair_elevation(a,b,station)
    };
}

mf_stair_point mf_stairwell_feet(mf_stair_actor actor)
{
    mf_stair_point a=mf_stair_nodes[actor.edge],b=mf_stair_nodes[actor.edge+1];
    int z=a.elevation;
    if(a.elevation!=b.elevation)
        z=stair_elevation(a,b,(actor.x-a.x)*MF_STAIR_EDGE/(b.x-a.x));
    return (mf_stair_point){actor.x,actor.depth,z};
}

static mf_stair_actor stair_clamp(mf_stair_actor p)
{
    mf_stair_point a=mf_stair_nodes[p.edge],b=mf_stair_nodes[p.edge+1];
    int x0=a.x,x1=b.x,d0=a.depth,d1=b.depth;
    if(a.depth==b.depth){d0-=MF_STAIR_WIDTH;d1+=MF_STAIR_WIDTH;}
    else{x1+=mf_stair_landing_out(a.x);d0-=a.depth<b.depth?MF_STAIR_WIDTH:-MF_STAIR_WIDTH;
         d1+=a.depth<b.depth?MF_STAIR_WIDTH:-MF_STAIR_WIDTH;}
    p.x=clamp(p.x,x0<x1?x0:x1,x0>x1?x0:x1);
    p.depth=clamp(p.depth,d0<d1?d0:d1,d0>d1?d0:d1);
    return p;
}

static __attribute__((noinline,optimize("Os"))) mf_stair_actor stair_move(mf_stair_actor p,int dx,int dd)
{
    mf_stair_actor next={p.x+dx,p.depth+dd,p.edge},bounded=stair_clamp(next);
    if(next.x==bounded.x)return bounded;
    for(int dir=-1;dir<=1;dir+=2) {
        int edge=p.edge+dir;
        if(edge<0 || edge>=MF_STAIR_EDGES)continue;
        next.edge=edge;
        mf_stair_actor probe=stair_clamp(next);
        if(probe.x!=next.x || probe.depth!=next.depth)continue;
        /* Both rectangles meet at X. Only cross at the actual depth seam. */
        mf_stair_point seam=mf_stair_nodes[dir>0?edge:p.edge];
        if(abs_i(next.depth-seam.depth)<=MF_STAIR_WIDTH)return probe;
    }
    return bounded;
}

/* Apply fixed-point combat motion through the same connected slab bounds
   used by walking. Keep fractions unless that axis hit a physical edge. */
static int stair_motion(mf_stair_actor *actor,int *x,int *depth,int dx,int dd)
{
    mf_stair_actor old=*actor;
    int nx=(old.x*256|(*x&255))+dx,nd=(old.depth*256|(*depth&255))+dd;
    int ix=nx>>8,id=nd>>8;
    *actor=stair_move(old,ix-old.x,id-old.depth);
    *x=actor->x==ix?nx:actor->x*256;
    *depth=actor->depth==id?nd:actor->depth*256;
    return actor->x!=old.x || actor->depth!=old.depth || dx || dd;
}

/* Keep the physical deck intact for solid tests and airborne birds.
   Ground footprints extend 8 in depth and up to 13 laterally. Allow
   another 4 depth units (2 projected pixels) and 3 for the post cap. */
enum { STAIR_FRONT=MF_STAIR_WIDTH-12, STAIR_OUTER=MF_STAIR_LANDING-16 };
static mf_stair_actor stair_footprint(mf_stair_actor p)
{
    mf_stair_point a=mf_stair_nodes[p.edge],b=mf_stair_nodes[p.edge+1];
    if(!p.edge && p.x<=MF_STAIR_LEFT-16)return p; /* open floor before first post */
    int near=a.depth>b.depth?a.depth:b.depth;
    if(p.depth>near+STAIR_FRONT)p.depth=near+STAIR_FRONT;
    if(a.depth!=b.depth){
        int dir=sign(mf_stair_landing_out(a.x));
        int far=a.depth<b.depth?a.depth:b.depth;
        int inner=p.depth>far+STAIR_FRONT && p.depth<near-MF_STAIR_WIDTH?16:0;
        p.x=a.x+dir*clamp(dir*(p.x-a.x),inner,STAIR_OUTER);
    }
    return p;
}

static int stair_ground_motion(mf_stair_actor *at,int *x,int *depth,int dx,int dd)
{
    mf_stair_actor old=*at;
    int old_x=*x;
    int moved=stair_motion(at,x,depth,dx,dd);
    mf_stair_actor safe=stair_footprint(*at);
    if(safe.depth!=at->depth && (at->edge!=old.edge || old.depth>safe.depth)){
        /* At an open floor, line up with the narrower gate before crossing. */
        *at=stair_footprint(stair_clamp((mf_stair_actor){old.x,at->depth,old.edge}));
        *x=at->x==old.x?old_x:at->x*256;
        *depth=at->depth*256;
        return moved;
    }
    if(safe.x!=at->x && abs_i(safe.x-old.x)>abs_i(at->x-old.x) && dd &&
       stair_footprint(old).x==old.x){
        /* Slide around the inside post at input speed. Never snap sideways
           by a whole footprint when approaching the end of a rail. */
        *at=old;
        *depth=old.depth*256;
        *x=old_x;
        /* A diagonal slide can itself cross a gate. Resolve its new edge. */
        stair_motion(at,x,depth,sign(safe.x-old.x)*abs_i(dd),0);
        return moved;
    }
    if(safe.x!=at->x)*x=safe.x*256;
    if(safe.depth!=at->depth)*depth=safe.depth*256;
    *at=safe;
    return moved;
}

static int stair_player_motion(mf_game *g,int i,int dx,int dd)
{
    mf_player *p=&g->players[i];
    mf_stair_actor at=g->stair_actor[i],next=at;
    int x=p->x,d=p->y;
    int moving=stair_ground_motion(&next,&x,&d,dx,dd);
    if(next.edge==7 && next.x<164 && dx<0 && g->stair_kos<g->stair_quota)return 0;
    if(living(&g->players[1-i])) {
        mf_stair_point a=mf_stairwell_feet(at),b=mf_stairwell_feet(next);
        mf_stair_point peer=mf_stairwell_feet(g->stair_actor[1-i]);
        int px=mf_stair_screen_x(peer.x,peer.depth),py=mf_stair_screen_y(peer.depth,peer.elevation);
        int gapx=abs_i(mf_stair_screen_x(b.x,b.depth)-px);
        int gapy=abs_i(mf_stair_screen_y(b.depth,b.elevation)-py);
        if((gapx>MF_STAIR_COOP_X && gapx>abs_i(mf_stair_screen_x(a.x,a.depth)-px)) ||
           (gapy>MF_STAIR_COOP_Y && gapy>abs_i(mf_stair_screen_y(a.depth,a.elevation)-py)))return 0;
    }
    p->x=x;p->y=d;g->stair_actor[i]=next;
    return moving;
}

/* Sample the same surface envelope used by the renderer. The flight hull
   is narrower than the wing artwork so wingtips can overhang the treads. */
static __attribute__((noinline)) int stair_solid(int x,int depth,int bottom,int top,int radius)
{
    for(int edge=0;edge<MF_STAIR_EDGES;edge++) {
        mf_stair_actor at={(short)x,(short)depth,(unsigned char)edge};
        mf_stair_actor near=stair_clamp(at);
        if(abs_i(near.x-x)>radius || abs_i(near.depth-depth)>radius)continue;
        at.x=x-radius;
        int low=stair_height(stair_clamp(at));
        at.x=x+radius;
        int high=stair_height(stair_clamp(at));
        if(top>=(low<high?low:high)-MF_STAIR_SLAB_HEIGHT && bottom<=(low>high?low:high))return 1;
    }
    return 0;
}

static __attribute__((noinline)) int stair_rat_contact(const mf_game *g,int i,int player)
{
    const mf_enemy *e=&g->enemies[i];
    const mf_player *p=&g->players[player];
    int x=p->x>>8,depth=p->y>>8;
    int z=stair_height(g->stair_actor[player])+p->height/256+32;
    int dx=(e->x>>8)-x,dd=(e->y>>8)-depth;
    int dz=g->stair_flight[i].z/MF_STAIR_RAT_Z_UNIT+12-z;
    for(int t=1;t<8;t++) {
        int sample=z+dz*t/8;
        if(stair_solid(x+dx*t/8,depth+dd*t/8,sample,sample,0))return 0;
    }
    return 1;
}

static void stair_effect(mf_game *g,mf_stair_actor at)
{
    g->stair_spark_key=mf_stair_actor_key(at)-2;
    g->stair_spark_elevation=stair_height(at);
}

/* Integrate a quarter of the remaining error. Drop the residual at
   rest or on reversal so a fractional step cannot pull us backwards. */
static int stair_track(int error,signed char *fraction,int limit)
{
    if(error*(*fraction)<=0)*fraction=0;
    int sum=clamp(error,-4*limit,4*limit)+*fraction;
    *fraction=sum%4;
    return sum/4;
}

static void stair_camera(mf_game *g)
{
    int high=1000,low=-1000,left=1000,right=-1000;
    for(int i=0;i<MF_PLAYERS;i++) {
        if(!g->players[i].active)continue;
        mf_stair_point p=mf_stairwell_feet(g->stair_actor[i]);
        int y=mf_stair_screen_y(p.depth,p.elevation),x=mf_stair_screen_x(p.x,p.depth);
        if(y<high)high=y;
        if(y>low)low=y;
        if(x<left)left=x;
        if(x>right)right=x;
    }
    if(right>=left) {
        int target=clamp(188-high,0,MF_STAIR_CAMERA_Y);
        if(target>218-low)target=218-low;
        g->camera+=stair_track(target-g->camera,&g->stair_fraction[1],2);
        int pan=clamp((left+right)/2-160,0,MF_STAIR_CAMERA_X);
        g->stair_camera_x+=stair_track(pan-g->stair_camera_x,&g->stair_fraction[0],4);
    }
}

enum { BEACH_LANE=216, BEACH_RADIUS=14, BEACH_GRAVITY=3 };

static void dance_lights_step(mf_game *g)
{
    if(++g->dance_floor_light_tick==MF_HYBRID_LIGHT_PERIOD)
        g->dance_floor_light_tick=0;
}

static __attribute__((noinline,optimize("Os"))) int beach_intro_step(mf_game *g)
{
    mf_beach_round *round=&g->beach;
    if(round->phase==BEACH_WAIT && g->roxie_wave==ARCADE_CLEARED) {
        for(int j=0;j<MF_PLAYERS;j++) {
            if(!living(&g->players[j]) || g->players[j].x<MF_BEACH_STAGE_CENTER*256)continue;
            round->phase=BEACH_INTRO;
            round->intro=MF_BEACH_INTRO;
            break;
        }
    }
    if(round->phase!=BEACH_INTRO)return 0;
    dance_lights_step(g);
    if(!--round->intro)round->phase=BEACH_PLAY;
    return 1;
}

static void beach_spawn(mf_game *g,mf_beach_ball *b)
{
    mf_beach_round *round=&g->beach;
    round->rng=round->rng*25173u+13849u;
    unsigned r=round->rng>>8, roll=r*20>>8;
    int aim=clamp(g->camera+MF_BEACH_VIEW_WIDTH/2+(int)(r&31)-16,1776,1936);
    int x,y,arrival,vy;
    if(roll>=18) {
        round->side_streak=0;
        x=clamp(aim+(int)(r&63)-32,g->camera+24,g->camera+MF_BEACH_VIEW_WIDTH-24);
        y=MF_BEACH_VIEW_HEIGHT+MF_BEACH_HALF+5;
        arrival=52;
        vy=-113-(int)(r&7);
    }else {
        int side=roll<9?-1:1;
        if(round->side_streak==2*side)side=-side;
        round->side_streak=side*round->side_streak>0?round->side_streak+side:side;
        int margin=MF_BEACH_HALF+5+(r&3);
        x=g->camera+(side<0?-margin:MF_BEACH_VIEW_WIDTH+margin);
        y=183+((r>>2)&15);
        arrival=43+(r&7);
        vy=-90-(int)(r&15);
    }
    *b=(mf_beach_ball){.x=x*MF_BEACH_SUBPIXELS,.y=y*MF_BEACH_SUBPIXELS,
                       .vx=(aim-x)*MF_BEACH_SUBPIXELS/arrival,.vy=vy,.live=1};
}

static void beach_finish(mf_game *g)
{
    mf_beach_round *round=&g->beach;
    unsigned eligible=(unsigned)living(&g->players[0]) | (!!living(&g->players[1]) << 1);
    round->phase=BEACH_DONE;
    round->results=MF_BEACH_RESULTS_TICKS;
    round->participants=round->result_actors=eligible;
    for(int i=0;i<MF_BEACH_BALLS;i++)round->balls[i].live=0;
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        if(!(eligible & (1u<<i)))continue;
        if(eligible==3 ? round->hits[i]<round->hits[1-i]
                       : round->hits[i]<=MF_BEACH_SOLO_HITS) {
            round->losers|=1u<<i;
            p->health=clamp(p->health-MF_BEACH_PENALTY,0,MF_PLAYER_MAX_HEALTH);
        }
#if MF_DASH_ENABLED
        dash_clear(&g->dash[i]);
        g->running_jump[i]=0;
#endif
        g->running_bat[i]=(mf_running_bat){0};
#if MF_PUNCH_COMBO
        mf_combo_reset(g,i);
#endif
        p->height=p->vz=p->landing=p->moving=p->walk=p->hurt=p->knockback=0;
        p->attack=p->attack_air=p->bat=p->buffered=0;
        p->combo_dir=p->tap_window=p->bat_window=0;
        torch_cancel(p);
    }
}

static __attribute__((noinline,optimize("Os"))) void beach_step(mf_game *g)
{
    mf_beach_round *round=&g->beach;
    if(++round->tick==MF_BEACH_DURATION) {
        beach_finish(g);
        return;
    }
    mf_beach_ball *spawned=0;
    if(round->delay)--round->delay;
    /* A player can backtrack out of the hall during the round. Wait until
       the camera has a practical path from both edges to the stage. */
    if(!round->delay && g->camera>=1536)for(int i=0;i<MF_BEACH_BALLS;i++) {
        mf_beach_ball *b=&round->balls[i];
        if(b->live)continue;
        beach_spawn(g,b);
        spawned=b;
        round->delay=40+((round->rng&127)*36>>7);
        break;
    }
    unsigned active=0;
    mf_hitbox attack[MF_PLAYERS];
    for(int j=0;j<MF_PLAYERS;j++)if(player_active(&g->players[j])) {
        active|=1u<<j;
        attack[j]=mf_player_attackbox(&g->players[j]);
    }
    for(int i=0;i<MF_BEACH_BALLS;i++) {
        mf_beach_ball *b=&round->balls[i];
        if(!b->live || b==spawned)continue;
        ++b->age;
        b->x+=b->vx;
        b->y+=b->vy;
        if(b->vy<120)b->vy+=BEACH_GRAVITY;
        int x=b->x/MF_BEACH_SUBPIXELS, y=b->y/MF_BEACH_SUBPIXELS;
        if(!b->entered) {
            int screen_x=x-g->camera;
            if(screen_x>-MF_BEACH_HALF && screen_x<MF_BEACH_VIEW_WIDTH+MF_BEACH_HALF &&
               y>-MF_BEACH_HALF && y<MF_BEACH_VIEW_HEIGHT+MF_BEACH_HALF)b->entered=1;
            else {
                if(b->age>=100)b->live=0;
                continue;
            }
        }
        int z=BEACH_LANE-y, winner=-1;
        mf_hitbox target={x-BEACH_RADIUS,x+BEACH_RADIUS,BEACH_LANE-BEACH_RADIUS,
                          BEACH_LANE+BEACH_RADIUS,z-BEACH_RADIUS,z+BEACH_RADIUS};
        b->contacts&=active;
        for(int j=0;j<MF_PLAYERS;j++) {
            unsigned bit=1u<<j;
            if(!(active&bit) || (b->contacts&bit) || !mf_boxes_overlap(attack[j],target))continue;
            b->contacts|=bit;
            if(winner<0)winner=j;
        }
        if(winner>=0) {
            const mf_player *p=&g->players[winner];
            b->vx=p->facing*(p->attack_air?104:68);
            b->vy=p->attack_air?-108:-80;
            ++round->hits[winner];
            ++round->hit_events;
        }
        if(x<MF_HYBRID_START-24 || x>=MF_HYBRID_END+24 ||
           (y>=BEACH_LANE-12 && b->vy>0))b->live=0;
    }
}

#if MF_DEV_MODE
int mf_hybrid_stress(mf_game *g)
{
    if (!g->in_arcade || g->stairwell || g->roxie_wave != ARCADE_CLEARED ||
        g->camera_floor >= MF_DANCE_CAMERA_MIN ||
        !living(&g->players[0]) || !living(&g->players[1])) return 0;

    /* Keep AI/projectile bounds identical to the approved encounter. Fight
       inside the restroom, with the new surfaces visible past the seam. */
    g->camera=MF_HYBRID_START-200;
    for (int i=0;i<MF_PLAYERS;i++) {
        g->players[i].x=(MF_HYBRID_START-68+35*i)*256;
        g->players[i].y=216*256;
    }
    for (int i=0;i<MF_ROXIE_GUM_SLOTS;i++) g->roxie_gum[i]=(mf_roxie_gum){0};
    for (int i=0;i<MF_EUGENE_SHOTS;i++) g->eugene_shots[i]=(mf_eugene_shot){0};
    for (int i=0;i<MF_ENEMIES;i++) {
        if (i==1) eugene_spawn(g,i,192,0);
        else roxie_spawn(g,i,184+4*i,0);
        g->enemies[i].x=(MF_HYBRID_START-132+37*i)*256;
        g->enemies[i].facing=1;
        g->burn_owner[i]=0;
        g->roxie[i].entering=g->eugene[i].entering=0;
    }
    return 1;
}
#endif
#endif
#endif

static int arcade_enemy_hp(const mf_game *g,int slot)
{
#if MF_ARCADE_HYBRID
    if(g->casino)return g->enemy_class[slot]==MF_ENEMY_HANK?MF_HANK_HP:MF_ENEMY_MAX_HP;
    if(g->stairwell)return g->enemy_class[slot]==MF_ENEMY_STAIR_RAT?MF_STAIR_RAT_HP:MF_ENEMY_MAX_HP;
#endif
    (void)slot;
#if MF_EUGENE_COMBAT
    if(g->in_arcade && g->enemy_class[slot]==MF_ENEMY_EUGENE)return MF_EUGENE_HP;
#endif
    return g->in_arcade?MF_ROXIE_HP:MF_ENEMY_MAX_HP;
}

static int arcade_enemy_audio(const mf_game *g,int slot)
{
    return g->in_arcade && (g->enemy_class[slot]==MF_ENEMY_ROXIE
#if MF_EUGENE_COMBAT
        || g->enemy_class[slot]==MF_ENEMY_EUGENE
#endif
        );
}
#endif

static void enemy_death_voice(mf_game *g,int slot,int owner)
{
#if MF_ARCADE_HYBRID
    /* MF_COMBAT_CONNECT already requests exactly one heavy impact. */
#if MF_ARCADE_DEATH_VOCALS
    if(g->casino && (g->enemy_class[slot]==MF_ENEMY_HANK || g->enemy_class[slot]==MF_ENEMY_SLIC_VIC)){
        unsigned cue=g->enemy_class[slot]==MF_ENEMY_HANK?MF_DEATH_VOCAL_HANK:MF_DEATH_VOCAL_VIC;
        g->enemy_death_vocals|=((cue<<1)|(owner&1))<<(slot*MF_DEATH_VOCAL_SLOT_BITS);
        return;
    }
#endif
    if(stair_rat(g,slot))return;
#endif
#if MF_ROXIE_COMBAT
    if(arcade_enemy_audio(g,slot))return;
#else
    (void)slot;
#endif
    g->events|=MF_COMBAT_HUMAN_DEATH(owner);
}

static void fire_damage(mf_game *g,mf_enemy *e,int ignite,int owner)
{
#if MF_LEVEL1_STAGE_CLEAR
    if(g->stage!=MF_STAGE_LEVEL1)return;
#endif
    if(e->hp<=0 || e->state==MF_ENEMY_ABSENT || e->state==MF_ENEMY_DYING)return;
    if(ignite)g->burn_owner[e-g->enemies]=owner;
    e->hp=clamp(e->hp-(ignite?MF_TORCH_DAMAGE:MF_BURN_DAMAGE),0,
#if MF_ROXIE_COMBAT
        arcade_enemy_hp(g,(int)(e-g->enemies))
#else
        MF_ENEMY_MAX_HP
#endif
        );e->fire_flash=4;
#if MF_LEVEL1_PROGRESSION
    if(ignite)hud_contact(g,owner,(int)(e-g->enemies));
#endif
    hit_sound(g,owner,e->hp,0);
    if(!e->hp)enemy_death_voice(g,(int)(e-g->enemies),owner);
#if MF_ARCADE_HYBRID
    if(ignite && e->hp && g->casino){
        e->state=MF_ENEMY_HURT;e->timer=g->enemy_class[e-g->enemies]==MF_ENEMY_HANK?16:7;e->vx=0;
    }
#endif
    if(ignite){if(!e->burn)e->burn_clock=MF_BURN_DAMAGE_TICKS;e->burn=MF_BURN_TICKS;}
    if(!e->hp){
        e->state=MF_ENEMY_DYING;e->timer=30;e->vx=0;e->burn=e->burn_clock=0;
        g->score+=MF_ENEMY_DEFEAT_SCORE;g->events|=MF_IMPACT;
#if MF_LEVEL1_STAGE_CLEAR
        stage_defeat(g,(int)(e-g->enemies),owner);
#endif
    }
#if MF_ROXIE_COMBAT
    int slot=(int)(e-g->enemies);
    if(g->in_arcade && g->enemy_class[slot]==MF_ENEMY_ROXIE && (!e->hp || ignite)) {
        if(e->hp)e->state=MF_ENEMY_HURT;
        roxie_hurt(g,slot,0);
    }
#if MF_EUGENE_COMBAT
    if(g->in_arcade && g->enemy_class[slot]==MF_ENEMY_EUGENE && (!e->hp || ignite)) {
        if(e->hp)e->state=MF_ENEMY_HURT;
        eugene_hurt(g,slot,0);
    }
#endif
#endif
    /* Lingering burn damage adds no HURT timer; live contact gates AI below. */
}
/* One legal attack gate for every approach, rush and counter. */
static int punk_attack(mf_game *g,int index)
{
    mf_enemy *e=&g->enemies[index];mf_punk_ai *a=&g->punk[index];
    mf_player *p=&g->players[e->target];int dx=p->x-e->x,dy=p->y-e->y;
    if(dx)e->facing=sign(dx);
    if(e->grace || !dx || abs_i(dx)>44*256 || abs_i(dy)>9*256)return 0;
    e->state=MF_ENEMY_WINDUP;e->timer=a->punches>=MF_PUNK_COUNTER_THRESHOLD?
        MF_PUNK_COUNTER_WINDUP_TICKS:MF_PUNK_WINDUP_TICKS;e->hit_done=0;
    a->phase=MF_PUNK_CLOSE;a->clock=0;return 1;
}
static void punk_pursue(mf_game *g,int index)
{
    mf_enemy *e=&g->enemies[index];
    mf_player *p=&g->players[e->target];mf_punk_ai *a=&g->punk[index];
    int dx=p->x-e->x,dy=p->y-e->y,tx=p->x,ty=p->y,sx=MF_PUNK_WALK_X,sy=MF_PUNK_WALK_Y;
    int k,lane=a->lane?a->lane:(index?1:-1),engaged=p->attack || enemy_engaged(g,index,e->target);
    if(a->phase==MF_PUNK_RUSH){
        /* Fixed direction captured after preparation: dodgeable, not homing. */
        e->x+=a->burst_x*(sx*MF_PUNK_RUSH_NUM/MF_PUNK_RUSH_DEN);
        e->y+=a->burst_y*(sy*MF_PUNK_RUSH_NUM/MF_PUNK_RUSH_DEN);
        if(--a->clock<=0)a->phase=MF_PUNK_CLOSE;
    }else{
        if(++a->age>=MF_PUNK_APPROACH_LIMIT)a->phase=MF_PUNK_CLOSE;
        /* A moving target cannot trap an enemy in an offset orbit forever. */
        if(abs_i(dx)>160*256 && a->age==40+(int)((a->rng>>8)%25u))a->lane=lane=-lane;
        if(mf_world_clamp_y(p->x,(p->y/256+lane*MF_PUNK_LANE)*256)/256-p->y/256<12 && lane>0)lane=-1;
        if(p->y/256-mf_world_clamp_y(p->x,(p->y/256+lane*MF_PUNK_LANE)*256)/256<12 && lane<0)lane=1;
        a->lane=lane;
        if(a->phase==MF_PUNK_APPROACH){
            if(a->behavior==MF_PUNK_OPPORTUNIST){
                if(!a->side)a->side=-p->facing;
                if((e->x-p->x)*a->side>=(engaged?24:40)*256)a->phase=MF_PUNK_CLOSE;
                else tx=clamp(p->x+a->side*(engaged?56:72)*256,MF_WORLD_LEFT*256,MF_WORLD_RIGHT*256);
            }
            if(a->behavior!=MF_PUNK_BRAWLER && a->phase!=MF_PUNK_CLOSE)
                ty=mf_world_clamp_y(tx,p->y+lane*MF_PUNK_LANE*256);
            if(a->behavior==MF_PUNK_FLANKER && abs_i(dx)<=76*256)a->phase=MF_PUNK_CLOSE;
            if(a->behavior==MF_PUNK_AMBUSHER && abs_i(dx)<=120*256)a->phase=MF_PUNK_CLOSE;
            if(a->phase==MF_PUNK_CLOSE){
                tx=p->x;ty=p->y;
                if(abs_i(dx)>12*256 && abs_i(dy)>9*256 && !e->grace){
                    unsigned pick=punk_roll(a);
                    a->phase=MF_PUNK_PREP;e->state=MF_ENEMY_WINDUP;
                    e->timer=a->behavior==MF_PUNK_AMBUSHER?8+(int)((pick>>16)%3u):6;
                    return; /* Existing ready pose; this state cannot damage. */
                }
                a->phase=MF_PUNK_CLOSE;
            }
        }
        if(a->phase==MF_PUNK_CLOSE){tx=p->x;ty=p->y;}
        /* Small opposite depth aims reduce stacking without body collision.
           Legal attacks are checked before this optional pursuit steering. */
        for(k=0;k<MF_ENEMIES;k++)if(k!=index) {
            const mf_enemy *other=&g->enemies[k];
            if(abs_i(e->x-other->x)<18*256 && abs_i(e->y-other->y)<10*256 &&
               other->state!=MF_ENEMY_ABSENT && other->state!=MF_ENEMY_DYING) {
                ty=mf_world_clamp_y(tx,ty+lane*6*256);break;
            }
        }
        dx=tx-e->x;dy=ty-e->y;
        /* Separate coincident roots so facing/contact cannot deadlock. */
        if(!dx){
            int side=p->x<56*256?1:p->x>584*256?-1:(index?1:-1);
            e->x+=side*sx;
        }
        if(abs_i(dx)>30*256)e->x+=sign(dx)*sx;
        else if(a->behavior==MF_PUNK_OPPORTUNIST && a->phase==MF_PUNK_APPROACH && abs_i(dx)>2*256)
            e->x+=sign(dx)*sx;
        /* Scale depth velocity to the approach vector instead of settling Y
           long before X. All arithmetic is bounded by the 588px playfield. */
        if(abs_i(dy)>3*256){
            int divisor=abs_i(dx)>abs_i(dy)?abs_i(dx):abs_i(dy);
            int step=clamp(dy*sx/divisor,-sy,sy);
            e->y+=step;
        }
    }
    e->state=MF_ENEMY_WALK;++e->walk;
    e->x=clamp(e->x,MF_ENEMY_WORLD_LEFT*256,MF_ENEMY_WORLD_RIGHT*256);e->y=mf_world_clamp_y(e->x,e->y);
}
#if MF_ARCADE_HYBRID
static int stair_range(mf_game *g,int i,int player)
{
    mf_stair_point feet=mf_stairwell_feet(g->stair_enemy[i]);
    int x=mf_stair_screen_x(feet.x,feet.depth)-g->stair_camera_x;
    return x>=16 && x<=304 && abs_i(feet.elevation-stair_height(g->stair_actor[player]))<=24;
}

static void stair_chase(mf_game *g,int i,int speed)
{
    mf_enemy *e=&g->enemies[i];
    mf_stair_actor *at=&g->stair_enemy[i];
    mf_stair_actor target=g->stair_actor[e->target];
    int x=target.x,depth=target.depth,stop=22;
    if(g->stair_opening && i==0 && at->edge==2 && at->x<=420){
        e->state=MF_ENEMY_IDLE;
        return;
    }
    if(at->edge!=target.edge) {
        int dir=at->edge<target.edge?1:-1;
        mf_stair_point seam=mf_stair_nodes[at->edge+(dir>0)];
        mf_stair_point a=mf_stair_nodes[at->edge],b=mf_stair_nodes[at->edge+1];
        depth=seam.depth;stop=0;
        /* Reach the next gate at its shared depth before crossing its X seam. */
        x=seam.x+(a.depth!=b.depth?mf_stair_landing_out(seam.x)/2:0);
        if(abs_i(at->depth-depth)<MF_STAIR_WIDTH-2) {
            if(a.depth!=b.depth)x-=mf_stair_landing_out(seam.x);
            else if(at->edge==0)x+=8;
            else x+=mf_stair_landing_out(seam.x);
        }
    }
    int dx=x-at->x,dd=depth-at->depth;
    if(abs_i(dx)>stop)e->facing=sign(dx);
    int mx=abs_i(dx)>stop?clamp(x*256-e->x,-speed,speed):0;
    int lane_speed=speed*3/4;
    int md=abs_i(dd)>2?clamp(depth*256-e->y,-lane_speed,lane_speed):0;
    int before=abs_i(at->edge-target.edge);
    stair_ground_motion(at,&e->x,&e->y,mx,md);
    /* A completed gate toward the player proves a concealed approach is
       advancing. A long route must not be recycled at its original entrance. */
    if(abs_i(at->edge-target.edge)<before)g->stair_hidden[i]=0;
    e->state=MF_ENEMY_WALK;++e->walk;
}

static unsigned stair_roll(mf_game *g)
{
    g->stair_rng=g->stair_rng*1664525u+1013904223u;
    return g->stair_rng>>16;
}

static int stair_rat_delay(mf_game *g)
{
    return MF_STAIR_RAT_WAIT+(int)(stair_roll(g)%MF_STAIR_RAT_JITTER);
}

static void stair_rat_retreat(mf_enemy *e)
{
    e->state=MF_ENEMY_RECOVER;e->timer=MF_STAIR_RAT_RECOVERY;
}

/* Keep the flight hull inside the open side of the guard rails. The
   connecting ends stay open so a bird can bank into the next lane. */
static mf_stair_actor stair_rat_lane(mf_stair_actor at)
{
    mf_stair_point a=mf_stair_nodes[at.edge],b=mf_stair_nodes[at.edge+1];
    if(a.depth==b.depth)at.depth=clamp(at.depth,a.depth-24,a.depth+23);
    else if(a.x==MF_STAIR_LEFT)at.x=clamp(at.x,a.x-40,a.x);
    else at.x=clamp(at.x,a.x,a.x+40);
    return at;
}

/* X and depth use the shaft's connected navigation corridor. Altitude is
   integrated separately and the body has to clear the actual slab volumes. */
static __attribute__((noinline,optimize("Os"))) void stair_rat_move(mf_game *g,int i,int dx,int dd,int dz)
{
    mf_enemy *e=&g->enemies[i];
    mf_stair_flight *bird=&g->stair_flight[i];
    mf_stair_actor at=g->stair_enemy[i];
    int x=e->x,depth=e->y,z=bird->z+dz;
    stair_motion(&at,&x,&depth,dx,dd);
    mf_stair_actor lane=stair_rat_lane(at);
    if(lane.x!=at.x)x=lane.x*256;
    if(lane.depth!=at.depth)depth=lane.depth*256;
    at=lane;
    int floor=stair_height(at),bottom=z/MF_STAIR_RAT_Z_UNIT;
    if(bottom<floor+6 || stair_solid(at.x,at.depth,bottom,bottom+24,5)){
        /* Rise in place before proceeding over a riser. A descending dive
           that reaches the floor keeps its last clear altitude. */
        floor=stair_height(g->stair_enemy[i]);
        z=bird->z+(dz>0?dz:0);
        bottom=z/MF_STAIR_RAT_Z_UNIT;
        if(bottom>=floor+6 && !stair_solid(e->x>>8,e->y>>8,bottom,bottom+24,5))bird->z=z;
        return;
    }
    if((x>>8)!=(e->x>>8))e->facing=sign(x-e->x);
    g->stair_enemy[i]=at;e->x=x;e->y=depth;bird->z=z;
}

static __attribute__((noinline,optimize("Os"))) void stair_rat_step(mf_game *g,int i)
{
    mf_enemy *e=&g->enemies[i];
    mf_stair_flight *bird=&g->stair_flight[i];
    mf_stair_actor at=g->stair_enemy[i];
    if(e->state==MF_ENEMY_ACTIVE && (e->target<0 || !living(&g->players[e->target])))
        stair_rat_retreat(e);
    if(e->state!=MF_ENEMY_ACTIVE)choose_target(g,e,i);
    if(e->target<0)return;
    mf_player *p=&g->players[e->target];
    mf_stair_actor target=g->stair_actor[e->target];
    int floor=stair_height(at),x=target.x,depth=target.depth,z=floor+54;
    int speed=MF_STAIR_RAT_FLAP,vertical=40;
    int near=at.edge==target.edge && abs_i(x-at.x)<=84 && abs_i(depth-at.depth)<=30;
    ++e->walk;
    /* Descend through the checked column, then start the usual delay
       once the whole bird has entered the frame. */
    if((g->stair_inbound&(1u<<i)) && e->state==MF_ENEMY_WALK){
        if(bird->z>(floor+69)*MF_STAIR_RAT_Z_UNIT){
            stair_rat_move(g,i,0,0,-vertical);
            return;
        }
        int sx=mf_stair_screen_x(at.x,at.depth)-g->stair_camera_x;
        int sy=mf_stair_screen_y(at.depth,bird->z/MF_STAIR_RAT_Z_UNIT)+g->camera;
        if(sx>=20 && sx<=300 && sy>=24 && sy<=224)g->stair_inbound&=~(1u<<i);
    }
    if(e->state==MF_ENEMY_WINDUP && !--e->timer) {
        bird->dive_x=x;bird->dive_depth=depth;
        bird->dive_z=stair_height(target)+18+clamp(p->height/256,0,26);
        e->state=MF_ENEMY_ACTIVE;e->timer=MF_STAIR_RAT_DIVE;
        g->events|=MF_SWOOSH;
    }
    if(e->state==MF_ENEMY_ACTIVE) {
        x=bird->dive_x;depth=bird->dive_depth;z=bird->dive_z;
        speed=MF_STAIR_RAT_RUSH;vertical=76;
    }else if(at.edge!=target.edge) {
        int dir=at.edge<target.edge?1:-1;
        mf_stair_point seam=mf_stair_nodes[at.edge+(dir>0)];
        depth=seam.depth;x=seam.x;
        if(abs_i(at.depth-depth)<=5) {
            if(mf_stair_nodes[at.edge].depth!=mf_stair_nodes[at.edge+1].depth)
                x-=mf_stair_landing_out(seam.x);
            else if(at.edge==0)x+=8;
            else if(at.edge==7)x+=8;
            else x+=mf_stair_landing_out(seam.x);
        }
        if(e->state==MF_ENEMY_WINDUP)stair_rat_retreat(e);
    }else {
        int side=(e->walk&64)?1:-1;
        if(e->state==MF_ENEMY_WINDUP) {
            x=at.x;depth=at.depth;z=floor+64;
            e->facing=x<=target.x?1:-1;
        }else {
            x+=side*46;depth+=(e->walk&32)?17:-17;
            z=floor+((e->walk&32)?46:66);
            if(e->state==MF_ENEMY_RECOVER) {
                x+=(at.x<target.x?-1:1)*30;z=floor+72;
            }else if(near && e->timer<=0 && !e->grace) {
                e->state=MF_ENEMY_WINDUP;e->timer=MF_STAIR_RAT_WINDUP;
            }
        }
        mf_stair_actor goal=stair_clamp((mf_stair_actor){x,depth,at.edge});
        x=goal.x;depth=goal.depth;
    }
    if(e->state==MF_ENEMY_RECOVER && !--e->timer) {
        e->state=MF_ENEMY_WALK;e->timer=stair_rat_delay(g);e->target_lock=0;
    }else if(e->state==MF_ENEMY_WALK && e->timer>0 && !(g->stair_inbound&(1u<<i)))--e->timer;

    z=clamp(z,floor+11,MF_STAIR_RISE*3+100);
    stair_rat_move(g,i,clamp(x*256-e->x,-speed,speed),
        clamp(depth*256-e->y,-speed/2,speed/2),
        clamp(z*MF_STAIR_RAT_Z_UNIT-bird->z,-vertical,vertical));

    if(e->state==MF_ENEMY_ACTIVE){
        mf_hitbox strike=enemy_slot_hurtbox(g,i);
        mf_hitbox body=stair_box_height(mf_player_hurtbox(p),stair_height(target));
        int visible=mf_stair_screen_x(e->x>>8,e->y>>8)-g->stair_camera_x;
        int screen_y=mf_stair_screen_y(e->y>>8,bird->z/MF_STAIR_RAT_Z_UNIT)+g->camera;
        if(!p->invulnerable && visible>=12 && visible<=308 && screen_y>=10 && screen_y<=240 &&
           mf_boxes_overlap(strike,body) && stair_rat_contact(g,i,e->target)) {
            int direction=(p->x>=e->x)?1:-1;
            player_take_hit(g,e->target,MF_STAIR_RAT_DAMAGE,direction);
            hud_contact(g,e->target,i);
            stair_rat_retreat(e);
        }else if(!--e->timer)stair_rat_retreat(e);
    }
}
#endif
#if MF_RICKY_ENEMY
/* Independent Ricky controller. Shared burn/hurt/death processing runs first.
   Attack direction is captured at commitment; neither windup nor recovery hits. */
static void ricky_step(mf_game *g,int index)
{
    mf_enemy *e=&g->enemies[index];mf_player *p;int dx,dy,i;
    mf_ricky_jump *jump=&g->ricky_jump[index];
    int striking=1,damage=MF_ENEMY_DAMAGE;
    if(e->state==MF_ENEMY_WINDUP) {
        if(--e->timer>0)return;
        e->state=MF_ENEMY_ACTIVE;e->timer=g->ricky_punch[index]?3:4;
        if(jump->active) {
            int destination=e->x;
            jump->start_x=e->x;jump->start_y=e->y;
            if(e->target>=0 && living(&g->players[e->target])) {
                p=&g->players[e->target];destination=p->x-e->facing*22*256;
                jump->dy=clamp(p->y-e->y,-12*256,12*256);
            } else jump->dy=0;
            destination=clamp(destination,MF_WORLD_LEFT*256,MF_WORLD_RIGHT*256);
            jump->dx=(destination-e->x)*e->facing>0?destination-e->x:0;
#if MF_LEVEL1_PROGRESSION
            jump->dy=mf_world_clamp_y(e->x+jump->dx,e->y+jump->dy)-e->y;
#endif
            e->timer=MF_RICKY_JUMP_AIR;
        }
        g->events|=MF_SWOOSH;
    }
    if(e->state==MF_ENEMY_ACTIVE) {
        mf_hitbox strike=attackbox(e->x/256,e->y/256,0,e->facing,10,g->ricky_punch[index]?40:82,36,64);
        if(jump->active) {
            int t=MF_RICKY_JUMP_AIR-e->timer;
            /* Captured endpoints; no target reads or homing in flight. */
            e->x=jump->start_x+jump->dx*(t+1)/MF_RICKY_JUMP_AIR;
            e->y=jump->start_y+jump->dy*(t+1)/MF_RICKY_JUMP_AIR;
#if MF_LEVEL1_PROGRESSION
            e->y=mf_world_clamp_y(e->x,e->y);
#endif
            jump->height=4*MF_RICKY_JUMP_LIFT*(t+1)*(MF_RICKY_JUMP_AIR-t-1)/(MF_RICKY_JUMP_AIR*MF_RICKY_JUMP_AIR);
            striking=t>=MF_RICKY_JUMP_ACTIVE_FIRST && t<MF_RICKY_JUMP_ACTIVE_FIRST+MF_RICKY_JUMP_ACTIVE_TICKS;
            damage=MF_RICKY_JUMP_DAMAGE;
            strike=attackbox(e->x/256,e->y/256,jump->height,e->facing,18,MF_RICKY_JUMP_REACH,56,76);
        }
        for(i=0;i<MF_PLAYERS;i++){
            p=&g->players[i];
            mf_hitbox target=mf_player_hurtbox(p);
#if MF_ARCADE_HYBRID
            if(g->stairwell){
                if(!stair_range(g,index,i))continue;
                target=stair_box_height(target,stair_height(g->stair_actor[i])-stair_height(g->stair_enemy[index]));
            }
#endif
            if(striking && !(e->hit_done&(1<<i)) && living(p) && !p->invulnerable && (p->x-e->x)*e->facing>0 &&
               mf_boxes_overlap(strike,target)){
                e->hit_done|=1<<i;
                player_take_hit(g,i,damage,e->facing);
#if MF_LEVEL1_PROGRESSION
                hud_contact(g,i,index);
#endif
            }
        }
        if(--e->timer<=0){e->state=MF_ENEMY_RECOVER;e->timer=jump->active?MF_RICKY_JUMP_RECOVERY:24;jump->height=0;}
        return;
    }
    if(e->state==MF_ENEMY_RECOVER){if(--e->timer>0)return;e->state=MF_ENEMY_IDLE;jump->active=0;}
    choose_target(g,e,index);if(e->target<0){e->state=MF_ENEMY_IDLE;return;}
    p=&g->players[e->target];dx=p->x-e->x;dy=p->y-e->y;
    if(dx)e->facing=sign(dx);
    if(dx && abs_i(dy)<=MF_RICKY_ATTACK_LANE*256 && !e->grace
#if MF_ARCADE_HYBRID
       && (!g->stairwell || stair_range(g,index,e->target))
#endif
    ) {
        int range=abs_i(dx)/256;
        int can_jump=!jump->cooldown && range>=MF_RICKY_JUMP_MIN && range<=MF_RICKY_JUMP_MAX &&
            e->x>=MF_WORLD_LEFT*256 && e->x<=MF_WORLD_RIGHT*256;
        if(can_jump && (jump->last!=3 || range>MF_RICKY_CHAIN_RANGE)
#if MF_ARCADE_HYBRID
           && !g->stairwell
#endif
        ) {
            jump->active=1;jump->cooldown=MF_RICKY_JUMP_COOLDOWN;jump->last=3;
            g->ricky_punch[index]=0;e->state=MF_ENEMY_WINDUP;e->timer=MF_RICKY_JUMP_WINDUP;e->hit_done=0;return;
        }
        if(range<=MF_RICKY_CHAIN_RANGE) {
            /* Overlap allows a different valid move instead of a same-move loop.
               Recovery/cooldowns and walking speed are unchanged. */
            g->ricky_punch[index]=range<=36 && (jump->last!=1 || range<28);
            jump->last=g->ricky_punch[index]?1:2;
            e->state=MF_ENEMY_WINDUP;e->timer=g->ricky_punch[index]?12:22;e->hit_done=0;return;
        }
    }
#if MF_ARCADE_HYBRID
    if(g->stairwell){stair_chase(g,index,240);return;}
#endif
    e->state=MF_ENEMY_WALK;++e->walk;
    if(abs_i(dx)>32*256)e->x+=sign(dx)*240;
    else if(!dx)e->x+=(index?1:-1)*240;
    if(abs_i(dy)>3*256) {
        int divisor=abs_i(dx)>abs_i(dy)?abs_i(dx):abs_i(dy);
        e->y+=clamp(dy*240/divisor,-170,170);
    }
    e->x=clamp(e->x,MF_ENEMY_WORLD_LEFT*256,MF_ENEMY_WORLD_RIGHT*256);e->y=mf_world_clamp_y(e->x,e->y);
}
#endif
#if MF_ARCADE_HYBRID
static void photo_step(mf_game *g,mf_eugene_shot *s)
{
    if(!s->life)return;
    int x=(s->x+=s->facing*MF_EUGENE_SHOT_SPEED)/256;
    if(!--s->life || x<g->camera-12 || x>g->camera+331){
        s->life=0;
        return;
    }
    mf_hitbox box=hurtbox(x,s->y/256,54,11,4,18);
    for(int j=0;j<MF_PLAYERS;j++){
        mf_player *p=&g->players[j];
        if(living(p) && !p->invulnerable && p->height<16*256 &&
           mf_boxes_overlap(box,mf_player_hurtbox(p))){
            player_take_hit(g,j,MF_EUGENE_FLING_DAMAGE,s->facing);
            if(s->owner<MF_ENEMIES && g->enemies[s->owner].hp>0)hud_contact(g,j,s->owner);
            s->life=0;
            break;
        }
    }
}

/* Vic owns a committed facing until recovery. A smash resolves once at
   contact, while the boot remains dangerous through the extension. */
static __attribute__((noinline,optimize("Os"))) void vic_step(mf_game *g,int slot)
{
    mf_enemy *e=&g->enemies[slot];
    if(e->state==MF_ENEMY_DYING){
        if(!--e->timer)e->state=MF_ENEMY_ABSENT;
        return;
    }
    if(e->grace)--e->grace;
    if(e->state==MF_ENEMY_HURT){
        e->x+=e->vx;e->vx=e->vx*3/4;
        if(!--e->timer){e->state=MF_ENEMY_IDLE;e->grace=10;}
        return;
    }
    int smash=g->vic_smash[slot];
    if(e->state==MF_ENEMY_RECOVER){
        if(!--e->timer){e->state=MF_ENEMY_IDLE;e->grace=20;}
        return;
    }
    if(e->state==MF_ENEMY_WINDUP){
        if(--e->timer)return;
        e->state=MF_ENEMY_ACTIVE;e->timer=6;
        g->events|=MF_SWOOSH;
    }else if(e->state==MF_ENEMY_ACTIVE && !--e->timer){
        e->state=MF_ENEMY_RECOVER;e->timer=smash?15:9;
        return;
    }
    if(e->state==MF_ENEMY_ACTIVE){
        if(e->hit_done || (smash && e->timer!=6))return;
        int d=e->facing,x=e->x/256;
        int near=smash?49:21,far=smash?80:62;
        mf_hitbox box={x+(d>0?near:-far),x+(d>0?far:-near),
            e->y/256-5,e->y/256+5,smash?31:50,smash?53:64};
        for(int i=0;i<MF_PLAYERS;i++){
            mf_player *p=&g->players[i];
            if(!living(p)||p->invulnerable||!mf_boxes_overlap(box,mf_player_hurtbox(p)))continue;
            e->hit_done=1;
            player_take_hit(g,i,smash?14:8,d);
            if(smash)g->events|=MF_WORLD_IMPACT;
            hud_contact(g,i,slot);
            break;
        }
        return;
    }
    choose_target(g,e,slot);
    e->state=MF_ENEMY_IDLE;
    if(e->target<0)return;
    mf_player *p=&g->players[e->target];
    int dx=p->x-e->x,dy=p->y-e->y,r=abs_i(dx)/256;
    if(dx)e->facing=sign(dx);
    int sx=e->x/256-g->camera;
    if(!e->grace && sx>=18 && sx<=302 && abs_i(dy)<=7*256 && r>=13 && r<=71){
        g->vic_smash[slot]=r>=40 && casino_random(g)%3==0;
        e->state=MF_ENEMY_WINDUP;e->timer=g->vic_smash[slot]?21:15;
        e->hit_done=0;
        return;
    }
    int goal=p->x/256-g->camera-e->facing*(44+8*slot);
    if(goal<18 || goal>302)goal=p->x/256-g->camera+e->facing*46;
    int step=clamp(goal,18,302)-sx;
    if(abs_i(step)>2 || abs_i(dy)>2*256){
        e->state=MF_ENEMY_WALK;
        e->walk=(e->walk+1)%32;
        if(abs_i(step)>2)e->x+=sign(step)*240;
        if(abs_i(dy)>2*256)e->y+=sign(dy)*180;
    }
}

static void hank_step(mf_game *g,int slot)
{
    mf_enemy *e=&g->enemies[slot];
    if(e->state==MF_ENEMY_DYING){
        if(!--e->timer)e->state=MF_ENEMY_ABSENT;
        return;
    }
    if(e->grace)--e->grace;
    if(g->hank_wait[slot])--g->hank_wait[slot];
    if(e->state==MF_ENEMY_HURT){
        e->x+=e->vx;
        e->vx=e->vx*3/4;
        g->hank_wait[slot]=35;
        if(!--e->timer)e->state=MF_ENEMY_IDLE;
        return;
    }
    if(e->state==MF_ENEMY_WINDUP){
        if(!--e->timer){
            e->state=MF_ENEMY_ACTIVE;
            e->timer=MF_HANK_SNAP;
            g->photo[slot]=(mf_eugene_shot){.x=e->x+19*256*e->facing,.y=e->y,
                .facing=e->facing,.life=80,.owner=slot};
            /* Reuse the loaded short contact sample and its existing queue. */
            ++g->beach.hit_events;
        }
        return;
    }
    if(e->state==MF_ENEMY_ACTIVE){
        if(!--e->timer){e->state=MF_ENEMY_RECOVER;e->timer=MF_HANK_RECOVERY;}
        return;
    }
    if(e->state==MF_ENEMY_RECOVER){
        if(!--e->timer){e->state=MF_ENEMY_IDLE;g->hank_wait[slot]=MF_HANK_COOLDOWN;}
        return;
    }
    choose_target(g,e,slot);
    e->state=MF_ENEMY_IDLE;
    if(e->target<0)return;
    mf_player *p=&g->players[e->target];
    int dx=p->x-e->x,dy=p->y-e->y,d=abs_i(dx);
    if(dx)e->facing=sign(dx);
    int screen=e->x/256-g->camera;
    if(!e->grace && !g->hank_wait[slot] && !g->photo[slot].life && screen>=24 && screen<=296 &&
       abs_i(dy)<=7*256 && d>=40*256 && d<=182*256){
        e->state=MF_ENEMY_WINDUP;
        e->timer=MF_HANK_RAISE+MF_HANK_AIM; /* lock direction */
        return;
    }
    /* Fan out between attacks. If pinned at a screen edge, pass the
       target to regain a firing lane instead of retreating offscreen. */
    static const unsigned char range[MF_ENEMIES]={164,66,115};
    int tx=p->x/256-g->camera;
    int side=-e->facing;
    if((side<0 && tx<76) || (side>0 && tx>244))side=-side;
    int room=(side<0?tx:320-tx)-28;
    int distance=clamp(range[slot],0,room);
    if(slot==2)distance=clamp(room-42,45,115);
    if(slot==1)distance=clamp(room-84,45,66);
    int goal=tx+side*distance;
    int step=abs_i(goal-screen)>3?sign(goal-screen):0;
    dy+=((slot-1)*5)*256;
    if((dy<0 && e->y<=MF_CASINO_REAR*256) ||
       (dy>0 && e->y>=MF_ARCADE_FRONT*256))dy=0;
    if(step || abs_i(dy)>2*256){
        e->state=MF_ENEMY_WALK;
        e->walk=(e->walk+1)%27;
        e->x+=step*192;
        if(abs_i(dy)>2*256)e->y+=sign(dy)*144;
    }
}
#endif

static __attribute__((noinline)) void enemy_step(mf_game *g,int index)
{
    mf_enemy *e=&g->enemies[index];mf_player *p;int dx,dy,i;
#if MF_LEVEL1_STAGE_CLEAR
    if(g->stage!=MF_STAGE_LEVEL1 && e->state!=MF_ENEMY_DYING)return;
#endif
#if MF_RICKY_ENEMY
    if(g->enemy_class[index]==MF_ENEMY_RICKY) {
        mf_ricky_jump *jump=&g->ricky_jump[index];
        if(jump->cooldown>0)--jump->cooldown;
        if(e->state!=MF_ENEMY_WINDUP && e->state!=MF_ENEMY_ACTIVE && e->state!=MF_ENEMY_RECOVER)
            jump->active=jump->height=0;
    }
#endif
    /* Count simulation ticks, including hurt/recovery, but excluding hit-stop.
       Disengagement cannot bank a counter indefinitely. */
    if(g->punk[index].expiry && --g->punk[index].expiry==0)g->punk[index].punches=0;
    if(e->state==MF_ENEMY_ABSENT || e->state==MF_ENEMY_DYING)
        g->punk[index].punches=g->punk[index].expiry=0;
    if(e->fire_flash)--e->fire_flash;
    if(e->burn && e->hp>0){
        --e->burn;if(e->burn_clock>0 && --e->burn_clock==0){fire_damage(g,e,0,g->burn_owner[index]);e->burn_clock=MF_BURN_DAMAGE_TICKS;}
        if(!e->burn)e->burn_clock=0;
    }
    if(e->state==MF_ENEMY_ABSENT){
#if !MF_LEVEL1_STAGE_CLEAR
        if(e->timer>0 && --e->timer==0)enemy_spawn(g,index,0);
#endif
        return;
    }
    if(e->flash)--e->flash;
#if MF_ARCADE_HYBRID
    if(g->casino){
        if(g->enemy_class[index]==MF_ENEMY_SLIC_VIC)vic_step(g,index);
        else hank_step(g,index);
        return;
    }
#endif
#if MF_ROXIE_COMBAT
    if(g->in_arcade && g->enemy_class[index]==MF_ENEMY_ROXIE) {
        roxie_step(g,index);
        return;
    }
#if MF_EUGENE_COMBAT
    if(g->in_arcade && g->enemy_class[index]==MF_ENEMY_EUGENE) {
        eugene_step(g,index);
        return;
    }
#endif
#endif
    if(e->state==MF_ENEMY_DYING){

#if MF_ARCADE_HYBRID
        if(stair_rat(g,index)){
            int floor=stair_height(g->stair_enemy[index])*MF_STAIR_RAT_Z_UNIT;
            mf_stair_flight *bird=&g->stair_flight[index];
            bird->z=clamp(bird->z-96,floor,bird->z);
        }else if(g->stairwell)stair_ground_motion(&g->stair_enemy[index],&e->x,&e->y,e->vx,0);
        else
#endif
        e->x=clamp(e->x+e->vx,MF_ENEMY_WORLD_LEFT*256,MF_ENEMY_WORLD_RIGHT*256);
        e->vx=e->vx*3/4;
        if(--e->timer<=0){e->state=MF_ENEMY_ABSENT;e->timer=MF_ENEMY_RESPAWN_TICKS;}return;
    }
#if MF_LEVEL1_WORLD_FLOW
    if(
#if MF_ARCADE_HYBRID
       !g->stairwell && !g->casino &&
#endif
       e->x<(g->camera-128)*256 && (e->x<g->camera_floor*256 || g->street_spawns_suspended)) {
        /* Offscreen retirement is not a defeat and never changes KO/score. */
        e->state=MF_ENEMY_ABSENT;e->hp=e->burn=e->burn_clock=0;return;
    }
#endif
    if(e->grace)--e->grace;
    /* Contact, not the lingering burn timer or damage cadence, gates stun.
       Cancel queued attacks so release resumes AI without a delayed strike. */
    for(i=0;i<MF_PLAYERS;i++) {
        mf_hitbox body=mf_enemy_hurtbox(e);
#if MF_ARCADE_HYBRID
        if(g->stairwell)body=stair_box_height(enemy_slot_hurtbox(g,index),
            -stair_height(g->stair_actor[i]));
#endif
        if(!living(&g->players[i]) || !mf_torch_hits(&g->players[i],body))continue;
#if MF_ARCADE_HYBRID
        if(stair_rat(g,index)){
            if(!stair_rat_contact(g,index,i))continue;
            if(e->state!=MF_ENEMY_RECOVER)stair_rat_retreat(e);
            break;
        }
#endif
        e->state=MF_ENEMY_IDLE;e->timer=0;e->hit_done=0;
        g->punk[index].phase=MF_PUNK_CLOSE;g->punk[index].clock=0;
#if MF_RICKY_ENEMY
        g->ricky_punch[index]=0;g->ricky_jump[index].active=g->ricky_jump[index].height=0;
#endif
        return;
    }
    if(e->state==MF_ENEMY_HURT){
        g->punk[index].phase=MF_PUNK_CLOSE;g->punk[index].clock=0;

#if MF_ARCADE_HYBRID
        if(stair_rat(g,index)){
            stair_rat_move(g,index,e->vx,0,16);
            e->vx=e->vx*7/8;
            if(--e->timer<=0)stair_rat_retreat(e);
            return;
        }
        if(g->stairwell)stair_ground_motion(&g->stair_enemy[index],&e->x,&e->y,e->vx,0);
        else
#endif
        e->x=clamp(e->x+e->vx,MF_ENEMY_WORLD_LEFT*256,MF_ENEMY_WORLD_RIGHT*256);
        e->vx=e->vx*7/8;
        if(--e->timer<=0){e->state=MF_ENEMY_RECOVER;e->timer=g->enemy_class[index]==MF_ENEMY_CORPORATE_PUNK?
            (g->punk[index].punches>=MF_PUNK_COUNTER_THRESHOLD?MF_PUNK_COUNTER_RECOVERY:
             g->punk[index].punches>=MF_PUNK_PRESSURE_BUILD?MF_PUNK_PRESSURE_RECOVERY:MF_PUNK_NORMAL_RECOVERY):24;}return;
    }
#if MF_LEVEL1_WORLD_FLOW
    /* Spawn apron: walk into a visible telegraph position before handing the
       actor to the unchanged combat controller. No clamp warp or hidden windup. */
    if(
#if MF_ARCADE_HYBRID
       !g->stairwell && !g->casino &&
#endif
       e->target<0 && (e->state==MF_ENEMY_IDLE || e->state==MF_ENEMY_WALK) &&
       (e->x<(g->camera+26)*256 || e->x>(g->camera+300)*256)) {
        e->facing=e->x<(g->camera+26)*256?1:-1;
        e->x+=e->facing*240;e->state=MF_ENEMY_WALK;++e->walk;return;
    }
#endif
#if MF_RICKY_ENEMY
    if(g->enemy_class[index]==MF_ENEMY_RICKY){ricky_step(g,index);return;}
#endif
#if MF_ARCADE_HYBRID
    if(g->stairwell){stair_rat_step(g,index);return;}
#endif
    if(e->state==MF_ENEMY_WINDUP && g->punk[index].phase==MF_PUNK_PREP){
        choose_target(g,e,index);
        if(e->target<0){e->state=MF_ENEMY_IDLE;g->punk[index].phase=MF_PUNK_APPROACH;return;}
        if(punk_attack(g,index))return; /* Legal opening overrides movement prep. */
        if(--e->timer<=0){
            p=&g->players[e->target];
            g->punk[index].phase=MF_PUNK_RUSH;g->punk[index].clock=10+(int)((punk_roll(&g->punk[index])>>16)%9u);
            g->punk[index].burst_x=sign(p->x-e->x);g->punk[index].burst_y=sign(p->y-e->y);
            e->state=MF_ENEMY_WALK;
        }
        return;
    }
    if(e->state==MF_ENEMY_WINDUP && --e->timer<=0){e->state=MF_ENEMY_ACTIVE;e->timer=MF_ENEMY_ACTIVE_TICKS;g->events|=MF_SWOOSH;}
    if(e->state==MF_ENEMY_ACTIVE){
        for(i=0;i<MF_PLAYERS;i++){
            p=&g->players[i];
            if(!(e->hit_done&(1<<i)) && living(p) && !p->invulnerable && (p->x-e->x)*e->facing>0 &&
               mf_boxes_overlap(mf_enemy_attackbox(e),mf_player_hurtbox(p))){
                e->hit_done|=1<<i;
                player_take_hit(g,i,MF_ENEMY_DAMAGE,e->facing);
#if MF_LEVEL1_PROGRESSION
                hud_contact(g,i,index);
#endif
            }
        }
        if(--e->timer<=0){e->state=MF_ENEMY_RECOVER;
            e->timer=g->enemy_class[index]==MF_ENEMY_CORPORATE_PUNK?MF_PUNK_ATTACK_RECOVERY+index*6:MF_ENEMY_RECOVERY_TICKS+index*12;
            g->punk[index].phase=MF_PUNK_APPROACH;g->punk[index].age=0;g->punk[index].side=0;
            g->punk[index].lane=(punk_roll(&g->punk[index])&256u)?1:-1;
        }return;
    }
    if(e->state==MF_ENEMY_WINDUP)return;
    if(e->state==MF_ENEMY_RECOVER){if(--e->timer>0)return;e->state=MF_ENEMY_IDLE;
        if(g->enemy_class[index]!=MF_ENEMY_CORPORATE_PUNK)return;
    }
    choose_target(g,e,index);if(e->target<0){e->state=MF_ENEMY_IDLE;return;}
    p=&g->players[e->target];dx=p->x-e->x;dy=p->y-e->y;
    if(dx)e->facing=sign(dx);
    if(g->enemy_class[index]==MF_ENEMY_CORPORATE_PUNK){
        if(punk_attack(g,index))return;
        if(e->grace && dx && abs_i(dx)<=44*256 && abs_i(dy)<=9*256){e->state=MF_ENEMY_IDLE;return;}
        punk_pursue(g,index);return;
    }
    if(abs_i(dx)<=44*256 && abs_i(dy)<=9*256){
        e->state=MF_ENEMY_IDLE;
        /* Both existing slots may commit independently. Shared per-player
           invulnerability still resolves simultaneous contact only once. */
        if(!e->grace){
            e->state=MF_ENEMY_WINDUP;
            e->timer=g->enemy_class[index]==MF_ENEMY_CORPORATE_PUNK?
                (g->punk[index].punches>=MF_PUNK_COUNTER_THRESHOLD?MF_PUNK_COUNTER_WINDUP_TICKS:MF_PUNK_WINDUP_TICKS):MF_ENEMY_WINDUP_TICKS;
            e->hit_done=0;
        }
    }else{
        e->state=MF_ENEMY_WALK;++e->walk;
        if(abs_i(dx)>40*256)e->x+=sign(dx)*220;
        if(abs_i(dy)>4*256)e->y+=sign(dy)*150;
        e->x=clamp(e->x,MF_ENEMY_WORLD_LEFT*256,MF_ENEMY_WORLD_RIGHT*256);e->y=mf_world_clamp_y(e->x,e->y);
    }
}
static void clear_gesture(mf_player *p){p->combo_dir=p->tap_window=p->bat_window=0;}
static void gesture_step(mf_player *p,unsigned held,unsigned pressed)
{
    unsigned directions=held&(MF_LEFT|MF_RIGHT);
    unsigned edges=pressed&(MF_LEFT|MF_RIGHT)&~p->previous_directions;
    int dir=edges==MF_RIGHT?1:edges==MF_LEFT?-1:0;
    p->previous_directions=directions;
    if(p->tap_window)--p->tap_window;
    if(p->bat_window)--p->bat_window;
    if(!p->active || !p->health || p->hurt || p->attack ||
       (p->torch && p->torch!=MF_TORCH_AWAY && (held&MF_A)) ||
#if MF_FAST_RUNNING_BAT
       p->height || p->vz ||
#else
       ((p->height || p->vz) && p->air_bat_used) ||
#endif
       (pressed&MF_B) || directions==(MF_LEFT|MF_RIGHT) ||
       (p->combo_dir && p->facing!=p->combo_dir)){
        clear_gesture(p);return;
    }
    if(!dir)return;
    if(dir!=p->facing){clear_gesture(p);return;}
    if(p->bat_window && p->combo_dir==dir)return; /* No third-tap extension. */
    if(p->tap_window && p->combo_dir==dir){
        p->tap_window=0;p->bat_window=MF_BAT_ATTACK_TICKS+1;
    }else{p->combo_dir=dir;p->tap_window=MF_BAT_TAP_TICKS+1;p->bat_window=0;}
}
static void torch_input(mf_game *g,int index,unsigned held,unsigned pressed,int connected)
{
    mf_player *p=&g->players[index];
    p->torch_sound=0;
    if(!connected || !p->active || !p->health || p->height || p->vz){
        torch_cancel(p);
        if(connected && p->active && p->health>0 && !(held&MF_A))p->a_blocked=0;
        return;
    }
    if(!(held&MF_A)){
        p->charge=0;p->a_blocked=0;
        if(p->torch==MF_TORCH_EQUIP || p->torch==MF_TORCH_FIRE){p->torch=MF_TORCH_AWAY;p->torch_timer=MF_TORCH_AWAY_TICKS;}
    }
    /* Hurt cannot start a fresh hold, but an existing hold may reach 60.
       Fire ignited during hurt stays active until another hit or cancellation. */
    if(p->hurt && !p->charge && p->torch!=MF_TORCH_FIRE) {
        torch_cancel(p);if(!(held&MF_A))p->a_blocked=0;return;
    }
    if(p->torch==MF_TORCH_AWAY){
        if(((pressed&MF_A) && !p->a_blocked) || (pressed&MF_B))p->torch=0;
        else {if(--p->torch_timer<=0)p->torch=0;return;}
    }
    if(p->torch==MF_TORCH_EQUIP){if(--p->torch_timer<=0){p->torch=MF_TORCH_FIRE;p->torch_tick=0;}return;}
    if(p->torch==MF_TORCH_FIRE)return;
    if((pressed&MF_B) || p->bat || ((pressed&MF_A) && p->bat_window && p->combo_dir==p->facing)){
        p->charge=0;p->a_blocked=1;return;
    }
    if(p->a_blocked || !(held&MF_A))return;
#if MF_LEVEL1_PROGRESSION
    if(!mf_fuel_can_start(&g->fuel[index]))return;
#endif
    if((pressed&MF_A) && !p->charge)p->charge=1;
    else if(p->charge>0)++p->charge;
    if(p->charge>=MF_TORCH_CHARGE_TICKS){
        /* Sample this tick's facing before player movement: no equip delay. */
        if((held&(MF_LEFT|MF_RIGHT))==MF_LEFT)p->facing=-1;
        else if((held&(MF_LEFT|MF_RIGHT))==MF_RIGHT)p->facing=1;
        p->torch=MF_TORCH_FIRE;p->torch_timer=0;p->torch_tick=0;
        p->charge=0;p->a_blocked=1;p->torch_sound=1;p->attack=p->bat=p->attack_air=0;clear_gesture(p);
    }
}
#if MF_LEVEL1_PROGRESSION
static void torch_fuel_step(mf_game *g,unsigned emitting)
{
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        if(p->active && mf_fuel_step(&g->fuel[i],emitting&(1u<<i)))
            torch_cancel(p);
    }
}
#endif
static void torch_events(mf_game *g)
{
    int i;for(i=0;i<MF_PLAYERS;i++){
        mf_player *p=&g->players[i];
        if(p->torch==MF_TORCH_FIRE)g->events|=MF_TORCH_HISS;
        if(p->torch_sound && p->torch)g->events|=MF_TORCH_IGNITE;
    }
}
int mf_torch_hits(const mf_player *p,mf_hitbox b)
{
    int x=p->x/256,y=p->y/256,near,far,lo,hi;
    if(!mf_torch_active(p) || y+8<b.back || y-8>b.front)return 0;
    near=p->facing>0?b.left-x:x-b.right;far=p->facing>0?b.right-x:x-b.left;
    near=clamp(near,MF_TORCH_NOZZLE_X-4,MF_TORCH_END_X+4);
    if(far<MF_TORCH_NOZZLE_X-4 || (p->facing>0?b.left-x:x-b.right)>MF_TORCH_END_X+4)return 0;
    far=clamp(far,MF_TORCH_NOZZLE_X,MF_TORCH_END_X);
    near=clamp(near,MF_TORCH_NOZZLE_X,MF_TORCH_END_X);
    lo=MF_TORCH_NOZZLE_Z*(MF_TORCH_END_X-far)/(MF_TORCH_END_X-MF_TORCH_NOZZLE_X)-5;
    hi=MF_TORCH_NOZZLE_Z*(MF_TORCH_END_X-near)/(MF_TORCH_END_X-MF_TORCH_NOZZLE_X)+5;
    return b.bottom<=hi && b.top>=lo;
}
#if MF_BRUCE_RUNTIME
#if MF_DEV_MODE
typedef struct {
    const char *name;
    int boundary, entry, camera;
} mf_section_definition;

static const mf_section_definition sections[MF_SECTION_COUNT] = {
    {"OPENING STREET", MF_WORLD_LEFT, 100, 0},
    {"ION ARCADE", 397, 450, 308},
    {"INTERSECTION", 1280, 1570, 1428},
    {"DOWNHILL STREET", MF_WORLD_BEND_X, 1950, 1808},
    {"VEHICLE AMBUSH", MF_VEHICLE_TRIGGER_X, MF_VEHICLE_TRIGGER_X, 2098},
    {"PARKING GARAGE", MF_WORLD_SLOPE_END, MF_BRUCE_LOT_RETURN, 2498},
    {"BRUCE MINI-BOSS", MF_BRUCE_LOT_FIRST, MF_BRUCE_LOT_FIRST, MF_BRUCE_REVEAL_CAMERA},
    {"MEGA ARCADE APRON", MF_BRUCE_ARCADE_DOORS, MF_BRUCE_ARCADE_DOORS, MF_WORLD_CAMERA_MAX},
#if MF_MEGA_ARCADE
    {"MEGA ARCADE INTERIOR", 0, MF_ARCADE_ENTRY_X, 0},
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
    {"DANCE FLOOR", 0, 0, 0},
    {"STAIRWELL", 0, 0, 0},
    {"SECRET CASINO", 0, MF_CASINO_ENTRY, MF_CASINO_CAMERA},
    {"ELEVATOR LOBBY", 0, 130, 0},
    {"ROOFTOP BOSS", 0, 520, MF_ROOF_CAMERA},
    {"BRION CHASE CINEMATIC", 0, 0, 0},
    {"LEVEL 2 WINGSUIT", 0, 0, 0},
#endif
#endif
};

const char *mf_section_name(mf_section section)
{
    return sections[section].name;
}

mf_section mf_section_current(const mf_game *g, mf_section previous)
{
    int i, lead = MF_WORLD_LEFT, living_players = 0;
    for (i = 0; i < MF_PLAYERS; ++i) {
        if (!living(&g->players[i])) continue;
        ++living_players;
        if (g->players[i].x / 256 > lead) lead = g->players[i].x / 256;
    }
#if MF_LEVEL1_PROGRESSION
#if MF_MEGA_ARCADE
    if (g->in_arcade) {
#if MF_EUGENE_COMBAT && MF_ARCADE_HYBRID
        if (g->rooftop) return MF_SECTION_ROOF;
        if (g->penthouse) return MF_SECTION_LOBBY;
        if (g->casino) return MF_SECTION_CASINO;
        if (g->stairwell) return MF_SECTION_STAIRWELL;
        if (g->camera_floor == MF_DANCE_CAMERA_MIN) return MF_SECTION_DANCE_FLOOR;
#endif
        return mf_section_is_arcade(previous) ? previous : MF_SECTION_ARCADE;
    }
#endif
    if (g->victory_state) return MF_SECTION_BRUCE;
#endif
    if (!living_players) return previous;
    if (lead >= sections[MF_SECTION_APRON].boundary &&
        g->bruce.active && g->bruce.state == MF_BRUCE_DEFEATED)
        return MF_SECTION_APRON;
    if (g->bruce.active) return MF_SECTION_BRUCE;
    if (previous == MF_SECTION_VEHICLE && g->vehicle_tick > 0 &&
        g->vehicle_tick <= VEHICLE_END) return MF_SECTION_VEHICLE;
    for (i = MF_SECTION_BRUCE; i > MF_SECTION_OPENING; --i)
        if (lead >= sections[i].boundary) return (mf_section)i;
    return MF_SECTION_OPENING;
}

void mf_dev_refill_health(mf_game *g)
{
    int i;
    for (i = 0; i < MF_PLAYERS; ++i)
        if (living(&g->players[i])) g->players[i].health = MF_PLAYER_MAX_HEALTH;
}

__attribute__((optimize("Os"))) void mf_section_init(mf_game *g, mf_section section)
{
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
    if(section==MF_SECTION_CASINO && g->casino){
        g->paused=0;
        mf_casino_enter(g);
        return;
    }
    if(section==MF_SECTION_STAIRWELL && g->stairwell) {
        g->paused=0;
        mf_stairwell_enter(g);
        return;
    }
#endif
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
    unsigned casino_seed=(unsigned)g->ticks ^ g->spawn_rng;
#endif
    const mf_section_definition *def = &sections[section];
    int coop = g->players[1].active, debug = g->debug, god_mode = g->god_mode;
    mf_game_init(g);
    g->god_mode = god_mode;
    g->started = 1;
    g->debug = debug;
#if MF_MEGA_ARCADE
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
    if(section==MF_SECTION_ROOF){
        if(coop)recover_player(g,1,1);
        mf_rooftop_enter(g);
        g->camera=g->camera_floor=MF_ROOF_CAMERA;
        for(int i=0;i<2;i++)g->players[i].x+=(MF_ROOF_CAMERA-18)*256;
        return;
    }
    if(section==MF_SECTION_LOBBY){
        if(coop)recover_player(g,1,1);
        mf_penthouse_enter(g);
        return;
    }
    if(section==MF_SECTION_CASINO){
        g->spawn_rng^=casino_seed;
        if(coop)recover_player(g,1,1);
        mf_casino_enter(g);
        return;
    }
    if(section==MF_SECTION_STAIRWELL) {
        if(coop)recover_player(g,1,1);
        mf_stairwell_enter(g);
        return;
    }
#endif
    if(mf_section_is_arcade(section)) {
        if(coop)recover_player(g,1,1);
        g->victory_right_player=1;
        g->victory_state=MF_VICTORY_LOAD_ARCADE;
        return;
    }
#endif
    g->camera = def->camera;
    g->camera_floor = mf_world_checkpoint(g->camera);
    g->players[0].x = def->entry * 256;
#if MF_RAT_BIRDS
    if(def->entry>=MF_LAST_CALL_RIGHT)g->flock.sent=MF_RAT_FLOCK;
#endif
    if (coop) {
        recover_player(g, 1, 1);
        g->players[1].x = (def->entry + (section == MF_SECTION_OPENING ? 40 : -36)) * 256;
        g->players[1].invulnerable = 0;
    }
    if (section > MF_SECTION_VEHICLE) g->vehicle_tick = VEHICLE_END + 1;
#if MF_LEVEL1_PROGRESSION
    while(g->encounter_index+1<MF_ENCOUNTER_COUNT &&
          mf_encounters[g->encounter_index+1].activation_x<=def->entry)
        ++g->encounter_index;
    const mf_encounter_definition *e=encounter(g);
    g->spawn_wait=e->spawn_delay;
    if(e->activation_x>=MF_WORLD_SLOPE_END)retire_juice_cans(g);
    if(section>=MF_SECTION_BRUCE) {
        g->encounter_kos=mf_encounter_quota(g);
        g->encounter_cleared=1;
    }
    else {
        /* A tuned gate can move behind a fixed developer landmark. A
           section reset must still start inside its selected encounter. */
        g->camera=clamp(g->camera,0,mf_encounter_camera_cap(e));
        g->camera_floor=mf_world_checkpoint(g->camera);
        int right=encounter_right(g);
        for(int i=0;i<MF_PLAYERS;i++)
            if(g->players[i].active)
                g->players[i].x=clamp(g->players[i].x,encounter_left(g)*256,right*256);
    }
#endif
#if MF_LEVEL1_PROGRESSION
    for(int i=0;i<MF_PLAYERS;i++)
        if(g->players[i].active)g->players[i].y=mf_world_clamp_y(g->players[i].x,g->players[i].y);
#endif
    if (section >= MF_SECTION_BRUCE) g->street_spawns_suspended = 1;
    if (section == MF_SECTION_APRON) {
        g->bruce.active = 1;
        g->bruce.state = MF_BRUCE_DEFEATED;
        g->bruce.x = (MF_BRUCE_ARCADE_DOORS - 80) * 256;
        g->bruce.y = 203 * 256;
        g->bruce.facing = -1;
    }
}
#if MF_LEVEL1_PROGRESSION
int mf_encounter_restart(mf_game *g)
{
#if MF_MEGA_ARCADE
    if(g->in_arcade || g->victory_state)return 0;
#endif
    if(g->bruce.active || g->players[0].x>=MF_BRUCE_LOT_FIRST*256 ||
       (living(&g->players[1]) && g->players[1].x>=MF_BRUCE_LOT_FIRST*256))return 0;
    unsigned index=g->encounter_index;
    const mf_encounter_definition *e=encounter(g);
    mf_section_init(g,MF_SECTION_OPENING);
    g->encounter_index=index;
    g->spawn_wait=e->spawn_delay;
    g->camera=clamp(e->restart_x-142,0,mf_encounter_camera_cap(e));
    g->camera_floor=mf_world_checkpoint(g->camera);
    g->players[0].x=e->restart_x*256;
#if MF_RAT_BIRDS
    if(e->restart_x>=MF_LAST_CALL_RIGHT)g->flock.sent=MF_RAT_FLOCK;
#endif
    if(g->players[1].active)
        g->players[1].x=clamp(e->restart_x+(index?-36:40),g->camera+26,e->player_limit)*256;
    for(int i=0;i<MF_PLAYERS;i++)
        if(g->players[i].active)g->players[i].y=mf_world_clamp_y(g->players[i].x,g->players[i].y);
    if(e->activation_x>MF_VEHICLE_TRIGGER_X)g->vehicle_tick=VEHICLE_END+1;
    if(e->activation_x>=MF_WORLD_SLOPE_END)retire_juice_cans(g);
    return 1;
}
#endif
#endif

#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
#if MF_ARCADE_HYBRID
#include "brion_step.h"
#endif
static void bruce_damage_sound(mf_game *g,int before,int strong)
{
    int after=g->bruce.health;
    if(after>=before)return;
    if(!after){
        g->events|=MF_BRUCE_SFX_DEATH;
        return;
    }
    if(before>MF_BRUCE_MAX_HP/5 && after<=MF_BRUCE_MAX_HP/5)
        g->events|=MF_BRUCE_SFX_LAUGH;
    if(strong)g->events|=MF_BRUCE_SFX_HURT;
}
#endif
static mf_hitbox bruce_hurtbox(const mf_bruce *bruce)
{
#if MF_ARCADE_HYBRID
    if(bruce->state==BN_PASS && !bruce->ready)
        return hurtbox(bruce->x/256+22*bruce->facing,bruce->y/256,bruce->height-36,38,4,49);
#endif
    return hurtbox(bruce->x/256,bruce->y/256,bruce->height,25,10,80);
}
#endif
static void torch_hits(mf_game *g,mf_player *p)
{
    int i;
#if MF_LEVEL1_STAGE_CLEAR
    if(g->stage!=MF_STAGE_LEVEL1)return;
#endif
    if(!mf_torch_active(p))return;
    if(p->torch_tick>0)--p->torch_tick;
    if(p->torch_tick)return;
    p->torch_tick=MF_TORCH_DAMAGE_TICKS;
#if MF_BRUCE_RUNTIME
#if MF_ARCADE_HYBRID
    if(g->rooftop){
        if(brion_open(&g->brion) && mf_torch_hits(p,bruce_hurtbox(&g->brion))){
            brion_receive(&g->brion,MF_TORCH_DAMAGE,0,p->facing);
            g->events|=MF_IMPACT;
        }
        return;
    }
#endif
    if(mf_bruce_vulnerable(&g->bruce) && mf_torch_hits(p,bruce_hurtbox(&g->bruce))) {
#if MF_VEHICLE_AMBUSH
        int before=g->bruce.health;
#endif
        mf_bruce_receive(&g->bruce,MF_TORCH_DAMAGE,0,p->facing);
#if MF_VEHICLE_AMBUSH
        bruce_damage_sound(g,before,0);
#endif
        g->events|=MF_IMPACT;
    }
#endif
#if MF_RAT_BIRDS
    for(i=0;i<MF_RAT_CAPACITY;i++) {
        mf_rat_bird *bird=&g->flock.birds[i];
        if(bird->state==MF_RAT_SWOOP && mf_torch_hits(p,rat_hurtbox(bird)))
            rat_defeat(g,bird,(int)(p-g->players));
    }
#endif
    for(i=0;i<MF_ENEMIES;i++){
        mf_hitbox target=enemy_slot_hurtbox(g,i);
#if MF_ARCADE_HYBRID
        if(g->stairwell)target=stair_box_height(target,-stair_height(g->stair_actor[p-g->players]));
#endif
        if(!mf_torch_hits(p,target))continue;
#if MF_ARCADE_HYBRID
        if(stair_rat(g,i) && !stair_rat_contact(g,i,(int)(p-g->players)))continue;
#endif
        fire_damage(g,&g->enemies[i],1,(int)(p-g->players));
    }
#if MF_ARCADE_HYBRID
    if(g->stairwell || g->casino)return;
#endif
    for(i=0;i<MF_DRUMS;i++){
        mf_drum *d=&g->drums[i];
        if(d->hp && mf_torch_hits(p,hurtbox(d->x/256,d->y/256,0,12,5,46))){
            d->hp=clamp(d->hp-MF_TORCH_DAMAGE,0,3);hit_sound(g,(int)(p-g->players),d->hp,1);d->flash=4;g->score+=10;
            if(!d->hp){
                ++g->broken;g->score+=100;g->events|=MF_IMPACT;
#if MF_EUGENE_COMBAT
                arcade_juice_break(g,i);
#endif
            }
        }
    }
}
static void player_step(mf_game *g,int index,unsigned held,unsigned pressed)
{
    mf_player *p=&g->players[index];int dx=0,dy=0,speed,horizontal_speed;
    if(!p->active)return;
#if MF_ARCADE_HYBRID
    if(g->stairwell){
        p->x=g->stair_actor[index].x*256|(p->x&255);
        p->y=g->stair_actor[index].depth*256|(p->y&255);
    }
#endif
#if MF_LEVEL1_PROGRESSION
    if(g->heavy[index].direction) {
        heavy_knockback_step(g,index,held);
        return;
    }
#endif
    pressed|=p->buffered;p->buffered=0;
#if MF_FAST_RUNNING_BAT
    if(g->running_bat[index].pending){
        int transition=MF_JAB_REPEAT_COUNTER;
#if MF_PUNCH_COMBO
        if(g->combo[index].phase==2)transition+=MF_CROSS_RECOVERY_EXTRA;
#endif
        if(!p->attack || (!p->bat && !p->attack_air && p->attack>=transition)){
            p->attack=0;pressed|=MF_A;
        }
    }
#endif
/* JAB BEGIN */
#if MF_JAB_COHESION
    if(pressed&MF_B)g->jab[index].buffer=0;
    if(!(pressed&MF_B) && mf_jab_repeat_consume(g,index)) {
        p->attack=1;p->bat=p->attack_air=0;p->hit_mask=0;clear_gesture(p);
#if MF_PUNCH_COMBO
        mf_combo_begin(g,index);
#endif
        g->events|=MF_SWOOSH|MF_COMBAT_JAB(index);
    }
#endif
/* JAB END */
#if MF_RUN_BAT
    if(p->hurt || !p->health)g->running_bat[index]=(mf_running_bat){0};
#endif
    if(p->invulnerable)--p->invulnerable;
    if(!p->health){
        if(p->defeated>0 && --p->defeated==0){recover_player(g,index,0);g->players[index].a_blocked=(held&MF_A)!=0;}
        return;
    }
    if(p->landing)--p->landing;
    if(p->hurt){
#if MF_ARCADE_HYBRID
        if(g->stairwell){
            --p->hurt;
            stair_player_motion(g,index,p->knockback,0);
            p->knockback=p->knockback*3/4;
        }else
#endif
        {
        int lo=MF_WORLD_LEFT,hi=MF_WORLD_RIGHT;
#if MF_LEVEL1_PROGRESSION
        if(encounter_locked(g)) {
            lo=encounter_left(g);
            hi=encounter_right(g);
        }
#endif
#if MF_EUGENE_COMBAT
        if(g->in_arcade){lo=MF_ARCADE_LEFT;hi=arcade_right(g);}
#endif
        --p->hurt;p->x=clamp(p->x+p->knockback,lo*256,hi*256);p->knockback=p->knockback*3/4;
#if MF_LEVEL1_PROGRESSION
#if MF_EUGENE_COMBAT
        if(g->in_arcade)p->y=arcade_player_lane(g,p->x,p->y);
        else
#endif
            p->y=mf_world_clamp_y(p->x,p->y);
#endif
        }
    }
    else{
        if(!p->torch){
        /* Jump wins over an ordinary grounded punch at every animation tick.
           Resolve before A and before damage; preserve specials and hurt guards. */
        if((pressed&MF_B) && !p->height && !p->vz && p->attack && !p->bat && !p->attack_air){
            p->attack=p->attack_air=p->hit_mask=0;
            p->buffered&=~MF_A;pressed&=~MF_A;
#if MF_JAB_COHESION
            g->jab[index].buffer=0;
#endif
            g->running_bat[index]=(mf_running_bat){0};
        }
        if((pressed&MF_B) && !p->height && !p->vz && !p->attack){
#if MF_PUNCH_COMBO
            mf_combo_reset(g,index);
#endif
#if MF_DASH_ENABLED
            g->running_jump[index]=abs_i(g->dash[index].dir);
            dash_clear(&g->dash[index]);
#endif
            p->landing=0;p->vz=1510;p->air_bat_used=0;clear_gesture(p);torch_cancel(p);
            /* Even forward+B cannot contribute a stale grounded first tap. */
            p->previous_directions=held&(MF_LEFT|MF_RIGHT);g->events|=MF_JUMP_SOUND;
        }
        if((pressed&MF_A) && !p->attack){
#if MF_RUN_BAT
            if(g->running_bat[index].pending && !(pressed&MF_B) && !p->height && !p->vz) {
                mf_running_bat *rb=&g->running_bat[index];
                rb->active=rb->pending;rb->pending=0;rb->carry=MF_RUNNING_BAT_CARRY_TICKS;
/* MOMENTUM BEGIN */
#if MF_BAT_MOMENTUM
                rb->carry=MF_BAT_SLIDE_TICKS;
#endif
/* MOMENTUM END */
                p->bat=MF_FAST_RUNNING_BAT?MF_BAT_RUNNING:1;p->facing=rb->dir;
            }else
#endif
#if MF_FAST_RUNNING_BAT
            p->bat=0; /* Only an eligible dash may deploy the horizontal bat. */
#else
            p->bat=p->bat_window>0 && p->combo_dir==p->facing &&
                (!(p->height || p->vz) || !p->air_bat_used);
#endif
            p->attack=1;p->attack_air=MF_FAST_RUNNING_BAT?(p->height || p->vz)!=0:p->height>0;p->hit_mask=0;clear_gesture(p);
#if MF_PUNCH_COMBO
            if(!p->bat && !p->attack_air)mf_combo_begin(g,index);
            else mf_combo_reset(g,index);
#endif
            if(p->bat){p->charge=0;p->a_blocked=1;}
            if(p->bat && p->attack_air)p->air_bat_used=1;
            if(!p->bat)g->events|=MF_SWOOSH;
            if(p->bat)g->events|=MF_COMBAT_BAT(index);
            else if(!p->attack_air)g->events|=MF_COMBAT_JAB(index);
        }
        }
        if(held&MF_LEFT)dx--;
        if(held&MF_RIGHT)dx++;
        if(held&MF_UP)dy--;
        if(held&MF_DOWN)dy++;
    }
    speed=p->torch?MF_TORCH_WALK_SPEED:p->charge?390:(p->bat && p->attack && !p->attack_air?0:((p->attack && !p->attack_air)?100:390));
#if MF_DASH_ENABLED
    if(g->dash[index].dir)speed=speed*MF_DASH_SPEED_NUM/MF_DASH_SPEED_DEN;
#endif
#if MF_RUN_BAT
    if(g->running_bat[index].active) {
        mf_running_bat *rb=&g->running_bat[index];
        dx=rb->carry?rb->dir:0;dy=0;speed=MF_RUNNING_BAT_SPEED;
/* MOMENTUM BEGIN */
#if MF_BAT_MOMENTUM
        speed=MF_BAT_SLIDE_START*rb->carry/MF_BAT_SLIDE_TICKS;
#endif
/* MOMENTUM END */
        if(rb->carry)--rb->carry;
    }
#endif
    horizontal_speed=speed;
#if MF_DASH_ENABLED
    if(g->running_jump[index])horizontal_speed=speed*MF_DASH_SPEED_NUM/MF_DASH_SPEED_DEN;
    if(g->running_jump[index]==2)speed=horizontal_speed;
#endif
#if MF_ROXIE_COMBAT
    if(g->in_arcade && g->roxie_slow[index]) {
        speed=speed*MF_ROXIE_SLOW_PERCENT/100;
        horizontal_speed=horizontal_speed*MF_ROXIE_SLOW_PERCENT/100;
    }
#endif
    if(dx && dy){speed=speed*181/256;horizontal_speed=horizontal_speed*181/256;}
    if(dx && (!p->attack || p->charge) && !p->torch)p->facing=dx;
    int advance_stride=1;
#if MF_ARCADE_HYBRID
    if(g->stairwell){
        int mx=dx*horizontal_speed*2,my=dy*speed*3/2;
        int airborne=p->height || p->vz;
        int locomotion=(!p->attack || p->attack_air) && !p->torch;
        if(horizontal_speed==(dy&&dx?275:390) && locomotion)
        {
            mx=dx*(dy?512:768);
            my=dy*512;
        }
        if((dx || dy) && locomotion
#if MF_RUN_BAT
           && !g->running_bat[index].active
#endif
        ){
            int percent=75;
#if MF_DASH_ENABLED
            if(g->dash[index].dir || g->running_jump[index])percent=60;
#endif
            mx=mx*percent/100;my=my*percent/100;
            if(!airborne){
                int phase=g->stair_stride[index]+percent;
                advance_stride=phase>=100;
#if MF_DASH_ENABLED
                if(g->dash[index].anim<0)advance_stride=1;
#endif
                g->stair_stride[index]=phase%100;
            }
        }else g->stair_stride[index]=0;
        stair_player_motion(g,index,mx,my);
    }
    else
#endif
    {
#if MF_LEVEL1_WORLD_FLOW
    move_player_world(g,index,dx*horizontal_speed);
#else
    p->x=clamp(p->x+dx*horizontal_speed,MF_WORLD_LEFT*256,MF_WORLD_RIGHT*256);
#endif
#if MF_MEGA_ARCADE
    if(g->in_arcade)
#if MF_EUGENE_COMBAT
        p->y=arcade_player_lane(g,p->x,p->y+dy*speed*3/4);
#else
        p->y=mf_arcade_clamp_y(p->x,p->y+dy*speed*3/4);
#endif
    else
#endif
        p->y=mf_world_clamp_y(p->x,p->y+dy*speed*3/4);
    }
    p->moving=dx||dy;
    if(!p->moving)p->walk=0;
    else if(advance_stride)++p->walk;
#if MF_DASH_ENABLED
    if(advance_stride && g->dash[index].dir)g->dash[index].anim=(g->dash[index].anim+MF_DASH_ANIM_NUM)%
#if MF_RUN_BAT
        (4*MF_RUN_FRAME_HOLD*MF_DASH_ANIM_NUM);
#else
        MF_DASH_ANIM_CYCLE;
#endif
#endif
    if(p->height || p->vz){p->height+=p->vz;p->vz-=74;
        if(p->height<=0){
            p->height=0;p->vz=0;p->landing=6;clear_gesture(p);
#if MF_DASH_ENABLED
            g->running_jump[index]=0;
#endif
            if(p->bat && p->attack_air){
                /* Never restart active frames or reset the per-target mask. */
                p->attack=MF_BAT_LAND_RECOVERY_START;p->attack_air=0;
            }else if(p->attack_air)p->attack=0;
        }}
}
static int contact_height(const mf_player *p,int target_top)
{
    mf_hitbox b=mf_player_attackbox(p);
    int bottom=b.bottom>4?b.bottom:4,top=b.top<target_top?b.top:target_top;
    return (bottom+top)/2;
}
/* Shared confirmed-hit classification; lethal destruction keeps its own sound. */
static void heavy_hit_sound(mf_game *g,const mf_player *p,int health)
{
    if(health>0 && !p->bat && (p->attack_air
#if MF_PUNCH_COMBO
        || g->combo[p-g->players].phase==2
#endif
        ))g->events|=MF_COMBAT_HEAVY_HIT((int)(p-g->players));
}
static void player_hits(mf_game *g,mf_player *p)
{
    int i;
#if MF_LEVEL1_STAGE_CLEAR
    if(g->stage!=MF_STAGE_LEVEL1)return;
#endif
    if(!player_active(p))return;
#if MF_BRUCE_RUNTIME
    {
        const unsigned bruce_bit=1u<<(MF_DRUMS+MF_ENEMIES);
        mf_bruce *bruce=&g->bruce;
#if MF_ARCADE_HYBRID
        if(g->rooftop)bruce=&g->brion;
        /* Player contact runs before flight damage. Include this tick's
           forward sweep and let a simultaneous co-op bat beat hit immunity. */
        int counter=g->rooftop && bruce->state==BN_PASS && p->bat &&
                    bruce->health && bruce->x>372*256 && bruce->x<748*256;
        if((g->rooftop?(counter || brion_open(bruce)):mf_bruce_vulnerable(bruce)) &&
#else
        if(mf_bruce_vulnerable(bruce) &&
#endif
           !(p->hit_mask&bruce_bit) &&
           (bruce->x-p->x)*p->facing>0 &&
           mf_boxes_overlap(mf_player_attackbox(p),bruce_hurtbox(bruce))) {
#if MF_VEHICLE_AMBUSH
            int before=bruce->health;
#endif
            p->hit_mask|=bruce_bit;
#if MF_ARCADE_HYBRID
            if(g->rooftop)brion_receive(bruce,p->bat?3:(p->attack_air?2:1),p->bat!=0,p->facing);
            else
#endif
            mf_bruce_receive(bruce,p->bat?3:(p->attack_air?2:1),p->bat!=0,p->facing);
            hit_sound(g,(int)(p-g->players),bruce->health,0);
            heavy_hit_sound(g,p,bruce->health);
#if MF_VEHICLE_AMBUSH
#if MF_ARCADE_HYBRID
            if(!g->rooftop)
#endif
            bruce_damage_sound(g,before,p->bat || p->attack_air
#if MF_PUNCH_COMBO
                || g->combo[p-g->players].phase==2
#endif
            );
#else
            if(!bruce->health)g->events|=MF_COMBAT_HUMAN_DEATH((int)(p-g->players));
#endif
            impact(g,bruce->x/256,bruce->y/256,48+bruce->height);
        }
    }
#endif
    for(i=0;i<MF_DRUMS;i++){
        mf_drum *d=&g->drums[i];
        if(d->hp && !(p->hit_mask&(1<<i)) && (d->x-p->x)*p->facing>0 &&
           mf_boxes_overlap(mf_player_attackbox(p),hurtbox(d->x/256,d->y/256,0,12,5,46))){
            p->hit_mask|=1<<i;
#if MF_FAST_RUNNING_BAT
            if(p->bat==MF_BAT_RUNNING)d->hp=0;
            else
#endif
            d->hp=clamp(d->hp-(p->bat?MF_BAT_DAMAGE:1),0,3);
            hit_sound(g,(int)(p-g->players),d->hp,1);
            heavy_hit_sound(g,p,d->hp);
            d->flash=10;d->vx=p->facing*(p->bat?MF_BAT_KNOCKBACK:850);g->score+=10;
            impact(g,d->x/256,d->y/256,p->bat?contact_height(p,46):36);if(!d->hp){
                ++g->broken;g->score+=100;
#if MF_EUGENE_COMBAT
                arcade_juice_break(g,i);
#endif
            }
        }
    }
    mf_hitbox strike=mf_player_attackbox(p);
#if MF_ARCADE_HYBRID
    if(g->stairwell)strike=stair_box_height(strike,stair_height(g->stair_actor[p-g->players]));
#endif
    for(i=0;i<MF_ENEMIES;i++){
        mf_enemy *e=&g->enemies[i];int bit=1<<(MF_DRUMS+i);
#if MF_LEVEL1_STAGE_CLEAR
        if(g->stage!=MF_STAGE_LEVEL1)break;
#endif
        if(e->hp>0 && e->state!=MF_ENEMY_ABSENT && !(p->hit_mask&bit) && (e->x-p->x)*p->facing>0 &&
           mf_boxes_overlap(strike,enemy_slot_hurtbox(g,i))){
#if MF_ARCADE_HYBRID
            if(stair_rat(g,i) && !stair_rat_contact(g,i,(int)(p-g->players)))continue;
#endif
            p->hit_mask|=bit;
            if(g->enemy_class[i]==MF_ENEMY_CORPORATE_PUNK){
                if(p->bat || p->attack_air)g->punk[i].punches=g->punk[i].expiry=0;
                else {
                    if(g->punk[i].punches<MF_PUNK_COUNTER_THRESHOLD)++g->punk[i].punches;
                    g->punk[i].expiry=MF_PUNK_PRESSURE_EXPIRY;
                }
            }
            /* Enemy bat damage differs from the unchanged drum damage. */
            e->hp=clamp(e->hp-(p->bat?3:(p->attack_air?2:1)),0,
#if MF_ROXIE_COMBAT
                arcade_enemy_hp(g,i)
#else
                MF_ENEMY_MAX_HP
#endif
                );
            hit_sound(g,(int)(p-g->players),e->hp,0);
#if MF_LEVEL1_PROGRESSION
                hud_contact(g,(int)(p-g->players),i);
#endif
            /* Audio classification only; the existing hit mask owns suppression. */
            if(!e->hp)enemy_death_voice(g,i,(int)(p-g->players));
            heavy_hit_sound(g,p,e->hp);
            e->state=e->hp?MF_ENEMY_HURT:MF_ENEMY_DYING;e->timer=e->hp?
                (g->enemy_class[i]==MF_ENEMY_CORPORATE_PUNK?
                 (g->punk[i].punches>=MF_PUNK_COUNTER_THRESHOLD?MF_PUNK_COUNTER_HURT:
                  g->punk[i].punches>=MF_PUNK_PRESSURE_BUILD?MF_PUNK_PRESSURE_HURT:MF_PUNK_NORMAL_HURT):18):30;e->vx=p->facing*(p->bat?MF_BAT_KNOCKBACK:850);e->flash=10;
#if MF_ARCADE_HYBRID
            if(g->casino){
                e->facing=-p->facing;
                if(e->hp)e->timer=g->enemy_class[i]==MF_ENEMY_HANK?16:7; /* enemy_step consumes one tick now */
            }
#endif
#if MF_ROXIE_COMBAT
            if(g->in_arcade && g->enemy_class[i]==MF_ENEMY_ROXIE)
                roxie_hurt(g,i,p->bat || p->attack_air);
#if MF_EUGENE_COMBAT
            if(g->in_arcade && g->enemy_class[i]==MF_ENEMY_EUGENE)
                eugene_hurt(g,i,p->bat || p->attack_air);
#endif
#endif
#if MF_ARCADE_HYBRID
            if(g->stairwell){
                stair_effect(g,g->stair_enemy[i]);
                if(stair_rat(g,i))g->stair_spark_elevation=g->stair_flight[i].z/MF_STAIR_RAT_Z_UNIT-32;
            }
#endif
            impact(g,e->x/256,e->y/256,p->bat?contact_height(p,84):48);if(!e->hp){
                g->score+=MF_ENEMY_DEFEAT_SCORE;
#if MF_LEVEL1_STAGE_CLEAR
                stage_defeat(g,i,(int)(p-g->players));
#endif
            }
        }
    }
#if MF_ARCADE_HYBRID
    if(g->stairwell)return;
#endif
#if MF_RAT_BIRDS
    for(i=0;i<MF_RAT_CAPACITY;i++) {
        mf_rat_bird *bird=&g->flock.birds[i];
        int bit=1<<(MF_DRUMS+MF_ENEMIES+1+MF_JUICE_CANS+i);
        if(bird->state==MF_RAT_SWOOP && !(p->hit_mask&bit) &&
           (bird->x-p->x)*p->facing>0 &&
           mf_boxes_overlap(mf_player_attackbox(p),rat_hurtbox(bird))) {
            p->hit_mask|=bit;
            rat_defeat(g,bird,(int)(p-g->players));
        }
    }
#endif
#if MF_LEVEL1_PROGRESSION
    if(p->bat || !p->attack_air) {
        for(i=0;i<MF_JUICE_CANS;i++) {
            int bit=1<<(MF_DRUMS+MF_ENEMIES+1+i); /* After Bruce's bit. */
            if(supply_closed(g,i) && !(p->hit_mask&bit) &&
               (supply_x(g,i)*MF_SCALE-p->x)*p->facing>0 &&
               mf_boxes_overlap(mf_player_attackbox(p),juice_can_hurtbox(g,i))) {
                p->hit_mask|=bit;
                break_juice_can(g,i);
            }
        }
    }
#endif
}
#if MF_LEVEL1_STAGE_CLEAR
static void stage_transition_step(mf_game *g)
{
    int i;
    if(g->stage==MF_STAGE_LEVEL2_ENTRY)return;
    if(g->stage==MF_STAGE_SETTLING) {
        if(g->hitstop){--g->hitstop;return;}
        ++g->ticks;if(g->spark)--g->spark;
        for(i=0;i<MF_ENEMIES;i++)if(g->enemies[i].state==MF_ENEMY_DYING)enemy_step(g,i);
        for(i=0;i<MF_PLAYERS;i++) {
            mf_player *p=&g->players[i];
            /* Finish the existing strike/landing without taking new input,
               healing players or allowing any further damage. */
            if(p->height || p->vz){p->height+=p->vz;p->vz-=74;if(p->height<=0)p->height=p->vz=0;}
            int total=p->bat==MF_BAT_RUNNING?MF_FAST_BAT_TOTAL_TICKS:(p->bat?MF_BAT_TOTAL_TICKS:24);
#if MF_PUNCH_COMBO
            if(!p->bat && !p->attack_air && g->combo[i].phase==2)total=MF_CROSS_TOTAL_TICKS;
#endif
            if(p->attack && ++p->attack>total)p->attack=p->bat=0;
        }
    }
    if(--g->stage_timer>0)return;
    if(g->stage==MF_STAGE_SETTLING) {
        g->stage=MF_STAGE_CLEAR;g->stage_timer=MF_STAGE_CLEAR_TICKS;
        for(i=0;i<MF_PLAYERS;i++) {
            mf_player *p=&g->players[i];
            p->attack=p->bat=p->attack_air=p->moving=p->buffered=0;
            torch_cancel(p);g->running_bat[i]=(mf_running_bat){0};
            g->dash[i]=(mf_dash_state){0};
        }
    }else g->stage=MF_STAGE_LEVEL2_ENTRY;
}
#endif
static void update_camera(mf_game *g)
{
#if MF_LEVEL1_WORLD_FLOW
#if MF_LEVEL1_PROGRESSION
    /* Hold the readable reveal view until the entrance touches down. */
    if(bruce_arena_active(g) && g->bruce.state==MF_BRUCE_ENTRANCE)return;
#endif
    {
        int i,minx=MF_WORLD_RIGHT,maxx=MF_WORLD_LEFT,count=0,target,delta;
        int camera_min=g->camera_floor;
#if MF_BRUCE_RUNTIME
        if(bruce_arena_active(g) && camera_min<MF_BRUCE_CAMERA_MIN)
            camera_min=MF_BRUCE_CAMERA_MIN;
#endif
        for(i=0;i<MF_PLAYERS;i++)if(living(&g->players[i])) {
            int x=g->players[i].x/256;if(x<minx)minx=x;if(x>maxx)maxx=x;++count;
        }
        if(count) {
            target=count==1?minx-142:(minx+maxx)/2-160;
            if(target>minx-26)target=minx-26;
            int camera_max=MF_WORLD_CAMERA_MAX;
#if MF_LEVEL1_PROGRESSION
            if(encounter_locked(g))camera_max=mf_encounter_camera_cap(encounter(g));
#if MF_MEGA_ARCADE
            if(g->in_arcade)camera_max=MF_ARCADE_CAMERA_MAX;
#if MF_EUGENE_COMBAT
            if(g->in_arcade && g->roxie_wave==ARCADE_MAIN)
                camera_max=ARCADE_GATE-294;
#if MF_ARCADE_HYBRID
            if (g->in_arcade && g->roxie_wave == ARCADE_CLEARED)
                camera_max=MF_HYBRID_END-320;
            if(g->rooftop)camera_max=MF_ROOF_CAMERA;
            else if(g->casino)camera_max=g->penthouse?0:MF_CASINO_CAMERA;
#endif
#endif
#endif
#endif
            target=clamp(target,camera_min,camera_max);
            delta=clamp(target-g->camera,-MF_WORLD_CAMERA_STEP,MF_WORLD_CAMERA_STEP);
            g->camera+=delta;
#if MF_MEGA_ARCADE && MF_EUGENE_COMBAT && MF_ARCADE_HYBRID
            /* The movement tether already limits feet to camera + 26. Wait
               for all living players before making its left edge permanent. */
            if(g->in_arcade && g->roxie_wave==ARCADE_CLEARED &&
               g->camera>=MF_DANCE_CAMERA_MIN && minx>=MF_DANCE_CAMERA_MIN+26)
                g->camera_floor=MF_DANCE_CAMERA_MIN;
#endif
#if MF_MEGA_ARCADE
            if(!g->in_arcade)
#endif
                if(mf_world_checkpoint(g->camera)>g->camera_floor)g->camera_floor=mf_world_checkpoint(g->camera);
        }
    }
#else
    if(living(&g->players[1]))g->camera=clamp((living(&g->players[0])?(g->players[0].x+g->players[1].x)/512:g->players[1].x/256)-160,0,320);
    else g->camera=clamp(g->players[0].x/256-142,0,320);
#endif
}

#if MF_LEVEL1_PROGRESSION
static void victory_begin(mf_game *g)
{
    g->victory_state=MF_VICTORY_DEFEAT;
    g->hitstop=g->spark=0;
    g->street_spawns_suspended=1;
    g->victory_right_player=g->players[1].x>=g->players[0].x;
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        if(!p->active)continue;
        g->heavy[i]=(mf_heavy_knockback){0};
        p->attack=p->attack_air=p->bat=p->hurt=p->knockback=p->landing=0;
        p->moving=p->walk=p->buffered=0;
        p->facing=1;
        clear_gesture(p);
        torch_cancel(p);
        g->dash[i]=(mf_dash_state){0};
        g->running_bat[i]=(mf_running_bat){0};
#if MF_DASH_ENABLED
        g->running_jump[i]=0;
#endif
    }
}

#if MF_MEGA_ARCADE
void mf_game_enter_arcade(mf_game *g)
{
    int coop=g->players[0].active && g->players[1].active;
    g->in_arcade=1;
#if MF_ARCADE_HYBRID
    g->dance_floor_entered=0;
    g->dance_floor_light_tick=0;
    g->beach=(mf_beach_round){0};
#endif
#if MF_ARCADE_DEATH_VOCALS
    g->enemy_death_vocals=0;
#endif
    g->victory_state=MF_VICTORY_FADE_IN;
    g->victory_tick=MF_VICTORY_FADE_TICKS-1;
    g->camera=g->camera_floor=0;
    g->bruce=(mf_bruce){0};
    g->vehicle_tick=VEHICLE_END+1;
    g->vehicle_dir=0;
    g->street_spawns_suspended=0;
    retire_juice_cans(g);
    for(int i=0;i<MF_ENEMIES;i++)g->enemies[i]=(mf_enemy){0};
#if MF_ROXIE_COMBAT
    for(int i=0;i<MF_DRUMS;i++)g->drums[i]=(mf_drum){0};
#if MF_RAT_BIRDS
    g->flock=(mf_rat_flock){0};
#endif
    for(int i=0;i<MF_ROXIE_GUM_SLOTS;i++)g->roxie_gum[i]=(mf_roxie_gum){0};
    for(int i=0;i<MF_PLAYERS;i++)g->roxie_slow[i]=0;
#if MF_EUGENE_COMBAT
    arcade_begin(g,ARCADE_MAIN);
    for(int i=0;i<MF_DRUMS;i++)arcade_can_reset(&g->drums[i],i);
#else
    g->roxie_wave=1;
    roxie_spawn(g,0,214,0);
#endif
#endif
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        if(!p->active)continue;
        int offset=coop?(i==g->victory_right_player?1:-1)*MF_ARCADE_ENTRY_SPACING/2:0;
        p->x=(MF_ARCADE_ENTRY_X+offset)*256;
        p->y=MF_ARCADE_ENTRY_Y*256;
        p->height=p->vz=p->moving=p->walk=0;
        g->hud_target[i]=0;
    }
}
#if MF_DEV_MODE && MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
__attribute__((noinline,optimize("Os"))) void mf_dev_enter_dance_floor(mf_game *g)
{
    /* The normal handoff already cleared combat state and initialized audio
       and both graphics banks. Start from the indoor post-clear state. */
    arcade_begin(g,ARCADE_CLEARED);
    g->dance_floor_entered=1;
    g->camera=g->camera_floor=MF_DANCE_CAMERA_MIN;
    for(int i=0;i<MF_PLAYERS;i++) {
        if(!g->players[i].active)continue;
        g->players[i].x=(MF_HYBRID_START+40+24*i)*256;
        g->players[i].facing=1;
    }
}
#endif

#endif

static void victory_step(mf_game *g)
{
#if MF_MEGA_ARCADE
    if(g->victory_state==MF_VICTORY_LOAD_ARCADE)return;
    if(g->victory_state==MF_VICTORY_FADE_IN) {
        if(--g->victory_tick==0)g->victory_state=MF_VICTORY_INACTIVE;
        return;
    }
#else
    if(g->victory_state==MF_VICTORY_INTERIOR)return;
#endif
    torch_fuel_step(g,0);
    ++g->ticks;
    for(int i=0;i<MF_PLAYERS;i++) {
        mf_player *p=&g->players[i];
        if(living(p) && (p->height || p->vz)) {
            p->height+=p->vz;
            p->vz-=74;
            if(p->height<=0)p->height=p->vz=0;
        }
    }
    if(g->victory_state==MF_VICTORY_DEFEAT) {
        mf_bruce_step(&g->bruce,g);
        if(g->bruce.state==MF_BRUCE_DEFEATED) {
            g->victory_state=MF_VICTORY_HOLD;
            g->events|=MF_BRUCE_VICTORY_MUSIC;
        }
        return;
    }
    if(g->victory_state==MF_VICTORY_HOLD) {
#if MF_BRUCE_VICTORY_CHUG
        if(g->victory_audio_done) {
#else
        if(++g->victory_tick>=MF_VICTORY_HOLD_TICKS) {
#endif
            g->victory_state=MF_VICTORY_WALK;
            g->victory_tick=0;
        }
        return;
    }

    int coop=living(&g->players[0]) && living(&g->players[1]);
    int ready=1,lead=MF_WORLD_LEFT;
    int right=g->victory_right_player;
    int spacing=MF_VICTORY_COOP_SPACING*256;
    /* Preserve the initial order and build up spacing without moving either hero abruptly. */
    int gap=g->players[right].x-g->players[1-right].x;
    int min_gap=gap<spacing?gap:spacing;
    for(int slot=0;slot<MF_PLAYERS;slot++) {
        int i=slot?1-right:right;
        mf_player *p=&g->players[i];
        if(!living(p))continue;
        int offset=coop?(i==g->victory_right_player?1:-1)*MF_VICTORY_COOP_SPACING/2:0;
        int goal_x=(MF_VICTORY_TARGET_X+offset)*256;
        int goal_y=mf_world_rear_y(goal_x);
        int speed=MF_VICTORY_WALK_SPEED;
        if(p->x!=goal_x && p->y!=goal_y)speed=speed*181/256;
        int dx=clamp(goal_x-p->x,-speed,speed);
        int lane_speed=speed*3/4;
        int dy=clamp(goal_y-p->y,-lane_speed,lane_speed);
        if(coop && i==right && dx<0)
            dx=clamp(dx,g->players[1-right].x+min_gap-p->x,0);
        if(coop && i!=right && dx>0)
            dx=clamp(dx,0,g->players[right].x-min_gap-p->x);
        p->x+=dx;
        p->y=mf_world_clamp_y(p->x,p->y+dy);
        p->facing=dx<0?-1:1;
        p->moving=dx || dy;
        p->walk=p->moving?p->walk+1:0;
        if(p->x/256>lead)lead=p->x/256;
        if(abs_i(goal_x-p->x)>MF_VICTORY_FADE_APPROACH*256 || p->y!=goal_y)
            ready=0;
    }
    update_camera(g);
    if(g->victory_state==MF_VICTORY_WALK) {
        if(ready && (lead>=MF_VICTORY_FADE_X || lead==MF_WORLD_LEFT))
            g->victory_state=MF_VICTORY_FADE;
    }else if(++g->victory_tick>=MF_VICTORY_FADE_TICKS) {
#if MF_MEGA_ARCADE
        g->victory_state=MF_VICTORY_LOAD_ARCADE;
#else
        g->victory_state=MF_VICTORY_INTERIOR;
#endif
    }
}
#endif

#if MF_ARCADE_HYBRID
/* Idle/walk anchors reach 36 px either way, flying wings reach 20.
   Reserve another eight for the admission tick's motion and camera pan.
   Search connected surfaces, preferring a short route to the lead. */
static __attribute__((noinline,optimize("Os"))) int stair_entry(mf_game *g,mf_stair_actor *at,int rat)
{
    int choice=rat?stair_roll(g)%3:0;
    int best=10000,z=0,margin=rat?28:44;
    mf_stair_actor goal=*at;
    if(rat && choice==2){
        mf_stair_actor air=stair_rat_lane(goal);
        int floor=stair_height(air);
        int top=mf_stair_screen_y(air.depth,0)+g->camera+12;
        int sx=mf_stair_screen_x(air.x,air.depth)-g->stair_camera_x;
        if(sx>=32 && sx<=288 && top>floor+70 &&
           !stair_solid(air.x,air.depth,floor+48,top+24,5)){
            *at=air;
            return top;
        }
    }
    for(int edge=0;edge<MF_STAIR_EDGES;edge++)for(int side=0;side<2;side++){
        mf_stair_actor p=goal;
        p.edge=edge;
        p=stair_clamp(p);
        if(rat)p=stair_rat_lane(p);
        int boundary=side?320+margin:-margin;
        p.x=boundary+g->stair_camera_x-mf_stair_screen_x(0,p.depth);
        p=stair_clamp(p);
        if(rat)p=stair_rat_lane(p);
        int sx=mf_stair_screen_x(p.x,p.depth)-g->stair_camera_x;
        if(side?sx<boundary:sx>boundary)continue;
        int cost=abs_i(edge-goal.edge)*160+abs_i(p.x-goal.x)+abs_i(p.depth-goal.depth);
        if(rat && choice==side)cost-=112;
        if(cost>=best)continue;
        int height=stair_height(p)+48;
        if(rat && stair_solid(p.x,p.depth,height,height+24,5))continue;
        best=cost;*at=p;z=height;
    }
    return z;
}

static __attribute__((noinline,optimize("Os"))) void stair_progress(mf_game *g)
{
    /* Index is the number already admitted. Later Ricky arrivals are
       separated by Ratbirds, while the last four extend the co-op route. */
    static const unsigned char route[]={1,1,2,2,3,3,4,5,5,6,6,6,7,7};
    const unsigned ricky=(1u<<0)|(1u<<3)|(1u<<6)|(1u<<9)|(1u<<12);
    int lead=-1,slot=-1;
    for(int i=0;i<MF_PLAYERS;i++)if(living(&g->players[i])) {
        mf_stair_actor at=g->stair_actor[i];
        if(lead<0 || at.edge>g->stair_actor[lead].edge ||
           (at.edge==1 && g->stair_actor[lead].edge==1 && at.x>g->stair_actor[lead].x))lead=i;
        if(g->stair_kos>=g->stair_quota && at.edge==7 && at.x<=160)g->stair_complete=1;
    }
    if(lead<0)return;
    mf_stair_actor at=g->stair_actor[lead];
    if(at.edge>g->stair_highwater)g->stair_highwater=at.edge;
    int approach=at.edge>=2 || (at.edge==1 && at.x>=224);
    if(at.edge>=2 || (at.edge==1 && at.x>=367))g->stair_opening=0;
    if(g->stair_next)--g->stair_next;

    /* An admission owns its slot until stage_defeat. An absent owner
       owes a replacement of the same class, even after the last admission.
       Allow a long chase, but never recycle a visible actor or a corpse. */
    int retry=-1;
    for(int i=0;i<MF_ENEMIES;i++){
        mf_enemy *e=&g->enemies[i];
        if(g->stair_owned&(1u<<i)){
            if(e->state==MF_ENEMY_DYING)continue;
            if(e->state!=MF_ENEMY_ABSENT){
                mf_stair_actor p=g->stair_enemy[i];
                int z=stair_rat(g,i)?g->stair_flight[i].z/MF_STAIR_RAT_Z_UNIT:stair_height(p);
                int x=mf_stair_screen_x(p.x,p.depth)-g->stair_camera_x;
                int y=mf_stair_screen_y(p.depth,z)+g->camera;
                int margin=stair_rat(g,i)?28:44;
                if((x>-margin && x<320+margin && y>=-12 && y<=336) ||
                   (e->state!=MF_ENEMY_WALK && e->state!=MF_ENEMY_IDLE))
                    g->stair_hidden[i]=0;
                else if(++g->stair_hidden[i]>=600)e->state=MF_ENEMY_ABSENT;
            }
            if(e->state==MF_ENEMY_ABSENT)retry=i;
        }else if(slot<0 && e->state==MF_ENEMY_ABSENT)slot=i;
    }
    if(g->stair_next)return;
    if(retry>=0)slot=retry;
    else{
        if(slot<0 || g->stair_arrivals>=g->stair_quota)return;
        /* The route sets preferred timing, never a permanent prerequisite. */
        int ready=g->stair_arrivals?
            !g->stair_opening && g->stair_highwater>=route[g->stair_arrivals]:approach;
        if(!ready && ++g->stair_wait<120)return;
    }
    int rat=retry>=0?stair_rat(g,slot):!(ricky&(1u<<g->stair_arrivals));
    int altitude=0;
    g->stair_opening=0;
    if(!g->stair_arrivals && mf_stair_screen_x(456,MF_STAIR_REAR_DEPTH)-g->stair_camera_x>=364){
        at=(mf_stair_actor){456,MF_STAIR_REAR_DEPTH,2};
        g->stair_opening=approach && g->stair_actor[lead].edge==1 && g->stair_actor[lead].x<367;
    }else{
        altitude=stair_entry(g,&at,rat);
        if(!altitude)return;
    }
    int hp=retry>=0 && g->enemies[slot].hp>0?g->enemies[slot].hp:
        (rat?MF_STAIR_RAT_HP:MF_ENEMY_MAX_HP);
    g->stair_hidden[slot]=g->stair_wait=0;
    g->stair_owned|=1u<<slot;
    g->stair_inbound&=~(1u<<slot);
    g->stair_enemy[slot]=at;
    g->enemy_class[slot]=rat?MF_ENEMY_STAIR_RAT:MF_ENEMY_RICKY;
    g->enemies[slot]=(mf_enemy){.x=at.x*256,.y=at.depth*256,.hp=hp,
        .state=rat?MF_ENEMY_WALK:MF_ENEMY_IDLE,.facing=at.x>g->stair_actor[lead].x?-1:1,
        .target=-1,.grace=rat?16:45};
    g->ricky_jump[slot]=(mf_ricky_jump){0};
    g->ricky_punch[slot]=0;
    if(rat){
        g->stair_inbound|=1u<<slot;
        g->stair_flight[slot]=(mf_stair_flight){.z=altitude*MF_STAIR_RAT_Z_UNIT};
        g->enemies[slot].timer=stair_rat_delay(g);
    }
    if(retry<0)++g->stair_arrivals;
    g->stair_next=62+(unsigned char)(stair_roll(g)%29u);
}
#endif

void mf_game_step_inputs(mf_game *g,const unsigned held[2],const unsigned pressed[2],unsigned connected)
{
    int i;
#if MF_DASH_ENABLED
    int was_live=g->started && !g->paused;
#endif
    g->events=0;
#if MF_ARCADE_HYBRID
    g->beach.hit_events=0;
#endif
#if MF_BRUCE_VICTORY_CHUG
    g->juice_pickups=0;
#endif
#if MF_ROXIE_COMBAT
    g->roxie_events=0;
#if MF_ARCADE_DEATH_VOCALS
    g->enemy_death_vocals=0;
#endif
#if MF_EUGENE_COMBAT
    g->eugene_events=0;
#endif
#endif
#if MF_LEVEL1_PROGRESSION
    unsigned emitting=0;
    for(i=0;i<MF_PLAYERS;i++)
        if((connected&(1u<<i)) && g->players[i].active && !(held[i]&MF_A))
            mf_fuel_release(&g->fuel[i]);
    if(g->stage==MF_STAGE_LEVEL1 && g->started) {
        if(!g->victory_state && g->bruce.active && !g->bruce.health &&
           g->bruce.state!=MF_BRUCE_DEFEATED)victory_begin(g);
        if(g->victory_state) {
            /* Keep the existing pause menu and pause-only developer skip. */
#if MF_MEGA_ARCADE
            if(g->victory_state<MF_VICTORY_LOAD_ARCADE)
#endif
                if(pressed[0]&MF_START)g->paused^=1;
            if(!g->paused)victory_step(g);
            return;
        }
    }
#endif
#if MF_ARCADE_HYBRID
    if(g->rooftop && g->brion.state==BN_BLACK){
        if(g->casino_fade<MF_CASINO_FADE_TICKS)++g->casino_fade;
        return;
    }
    if(g->casino && g->casino_fade){
        if(g->penthouse || g->rooftop)--g->casino_fade;
        else if(g->casino_fade<MF_CASINO_FADE_TICKS)++g->casino_fade;
        return;
    }
    if(g->lift>MF_LIFT_OPEN){
        if(g->lift<MF_LIFT_BOARD)
            for(i=0;i<MF_PLAYERS;i++)++g->players[i].walk;
        if(g->lift<MF_LIFT_END)++g->lift;
        return;
    }
    if(g->stair_fade) {
        if((g->stairwell && !g->casino_loading) || g->casino)--g->stair_fade;
        else if(g->stair_fade<MF_STAIR_FADE_TICKS)++g->stair_fade;
        return;
    }
#endif
    if(!(connected&2u) && g->players[1].active) {
#if MF_ARCADE_HYBRID
        g->beach.result_actors &= ~2u;
#endif
#if MF_DASH_ENABLED
        g->running_jump[1]=0;
#endif
        g->players[1].active=0;g->players[1].attack=0;g->players[1].buffered=0;
        torch_cancel(&g->players[1]);
#if MF_LEVEL1_PROGRESSION
        g->heavy[1]=(mf_heavy_knockback){0};
        if(g->juice_cans[1].state==MF_JUICE_CAN_STOCKED)
            g->juice_cans[1].state=MF_JUICE_CAN_EMPTY;
#endif
    }
    /* The normal developer profile keeps its pause tools without this shortcut. */
#if MF_DEV_MODE && defined(MF_C_DIAGNOSTICS) && MF_C_DIAGNOSTICS
    if(pressed[0]&MF_C)g->debug^=1;
#endif
    if(pressed[0]&MF_START){if(!g->started)g->started=1;else g->paused^=1;}
    /* P2 Start only joins; never touches the P1 pause state. */
    if((connected&2u) && !g->players[1].active && (pressed[1]&MF_START)){
        g->started=1;recover_player(g,1,1);
#if MF_ARCADE_HYBRID
        if(g->stairwell) {
            g->stair_actor[1]=g->stair_actor[0];
            if(!g->stair_complete)g->stair_quota=MF_STAIR_COOP_KOS;
        }
        if(g->in_arcade && g->beach.phase!=BEACH_DONE)g->beach.hits[1]=0;
#endif
    }
    if(!g->started || g->paused){
        for(i=0;i<MF_PLAYERS;i++){
#if MF_DASH_ENABLED
            dash_clear(&g->dash[i]);g->dash[i].previous=held[i];
#endif
            g->running_bat[i]=(mf_running_bat){0};
            torch_cancel(&g->players[i]);
/* JAB BEGIN */
#if MF_JAB_COHESION
            g->jab[i].buffer=0;g->jab[i].previous=held[i]&MF_A;
#endif
/* JAB END */
            if((connected&(1u<<i)) && !(held[i]&MF_A))g->players[i].a_blocked=0;
        }
        return;
    }
#if MF_LEVEL1_STAGE_CLEAR
    if(g->stage!=MF_STAGE_LEVEL1){
#if MF_VEHICLE_AMBUSH
        g->vehicle_tick=VEHICLE_END+1;
        g->vehicle_dir=0;
#endif
        stage_transition_step(g);return;
    }
#endif
#if MF_ARCADE_HYBRID
    if(g->in_arcade && !g->stairwell && !g->casino) {
        if(beach_intro_step(g))return;
        if(g->beach.results) {
            dance_lights_step(g);
            if(--g->beach.results)return;
            for(i=0;i<MF_PLAYERS;i++)
                if((g->beach.losers & g->beach.result_actors & (1u<<i)) && !g->players[i].health)
                    g->players[i].defeated=MF_BUCK_RECOVERY_TICKS;
            return;
        }
    }
#endif
    for(i=0;i<MF_PLAYERS;i++){
#if MF_LEVEL1_PROGRESSION
        if(g->heavy[i].direction) {
            g->players[i].previous_directions=held[i]&(MF_LEFT|MF_RIGHT);
#if MF_DASH_ENABLED
            g->dash[i].previous=held[i];
#endif
            continue;
        }
#endif
        gesture_step(&g->players[i],held[i],pressed[i]);
/* JAB BEGIN */
#if MF_JAB_COHESION
#if MF_PUNCH_COMBO
        mf_combo_tick(g,i,(connected&(1u<<i))!=0);
#endif
        mf_jab_repeat_capture(g,i,held[i],pressed[i],(connected&(1u<<i))!=0);
#endif
/* JAB END */
#if MF_FAST_RUNNING_BAT
        /* Resolve the second direction edge before classifying A. */
        dash_input(g,i,held[i],pressed[i],was_live,(connected&(1u<<i))!=0);
#endif
#if MF_RUN_BAT
        {
            mf_player *p=&g->players[i];mf_running_bat *rb=&g->running_bat[i];
            if(!(connected&(1u<<i)) || !p->health || p->hurt || (pressed[i]&MF_B))rb->pending=0;
            /* The selected fast profile includes a dash armed on this tick.
               Hit-stop may buffer an already established dash/A classification. */
            if(was_live && (connected&(1u<<i)) && p->active && p->health && !p->hurt &&
               (!p->attack || (!p->bat && !p->attack_air)) && !p->height && !p->vz && !p->landing && !p->torch &&
               (g->dash[i].dir || (g->dash[i].released==2 && g->dash[i].tap_dir)) && (pressed[i]&MF_A) && !(pressed[i]&MF_B) &&
               (held[i]&(MF_LEFT|MF_RIGHT))==((g->dash[i].dir?g->dash[i].dir:g->dash[i].tap_dir)>0?MF_RIGHT:MF_LEFT)) {
                rb->pending=1;rb->dir=g->dash[i].dir?g->dash[i].dir:g->dash[i].tap_dir;
#if MF_FAST_RUNNING_BAT
                /* Capture pose without changing the gameplay ABI or depending
                   on a previous render callback (immediate/catch-up inputs). */
                if(g->dash[i].anim>0)rb->pending+=(g->dash[i].anim/(MF_RUN_FRAME_HOLD*MF_DASH_ANIM_NUM))%4;
#endif
                p->charge=0;p->a_blocked=1;
            }
#if MF_FAST_RUNNING_BAT
            if(rb->pending)dash_clear(&g->dash[i]);
#endif
            if(!rb->pending)torch_input(g,i,held[i],pressed[i],(connected&(1u<<i))!=0);
        }
#else
        torch_input(g,i,held[i],pressed[i],(connected&(1u<<i))!=0);
#endif
#if MF_DASH_ENABLED && !MF_FAST_RUNNING_BAT
        dash_input(g,i,held[i],pressed[i],was_live,(connected&(1u<<i))!=0);
#endif
    }
    if(g->hitstop){
        --g->hitstop;
        for(i=0;i<MF_PLAYERS;i++)if(g->players[i].active)g->players[i].buffered|=pressed[i]&(MF_A|MF_B);
#if MF_LEVEL1_PROGRESSION
        /* Hit-stop freezes damage, while the deployed flame still renders. */
        for(i=0;i<MF_PLAYERS;i++)if(mf_torch_active(&g->players[i]))emitting|=1u<<i;
        torch_fuel_step(g,emitting);
#endif
        torch_events(g);
        return;
    }
    ++g->ticks;if(g->spark)--g->spark;
#if MF_LEVEL1_PROGRESSION
#if MF_MEGA_ARCADE && !MF_EUGENE_COMBAT
    if(!g->in_arcade)
#endif
        encounter_solo_limit(g);
#endif
    for(i=0;i<MF_PLAYERS;i++)player_step(g,i,held[i],pressed[i]);
#if MF_LEVEL1_PROGRESSION
#if MF_MEGA_ARCADE
    if(!g->in_arcade)
#endif
        encounter_advance(g);
#endif
#if MF_MEGA_ARCADE
    if(!g->in_arcade) {
#endif
#if MF_BRUCE_RUNTIME
    if(bruce_arena_active(g)) {
        for(i=0;i<MF_PLAYERS;i++)
            if(g->players[i].active)contain_arena_player(&g->players[i]);
    }
#endif
    /* Shared camera tether, no physical body collision or friendly fire. Both
       living players remain visible and can cross each other freely. */
#if !MF_LEVEL1_WORLD_FLOW
    if(living(&g->players[0]) && living(&g->players[1])){
        int mid=(g->players[0].x+g->players[1].x)/2;
        for(i=0;i<MF_PLAYERS;i++) {
            mf_player *p=&g->players[i];
            p->x=clamp(p->x,mid-130*256,mid+130*256);
#if MF_LEVEL1_PROGRESSION
            p->y=mf_world_clamp_y(p->x,p->y);
#endif
        }
    }
#endif
    for(i=0;i<MF_DRUMS;i++){
        mf_drum *d=&g->drums[i];if(d->flash)--d->flash;
        if(!d->hp){if(++d->respawn>=240)drum_reset(d,i);continue;}
        d->x=clamp(d->x+d->vx,24*256,616*256);d->vx=d->vx*7/8;if(abs_i(d->vx)<8)d->vx=0;
    }
    for(i=0;i<MF_PLAYERS;i++){
        player_hits(g,&g->players[i]);
#if MF_LEVEL1_PROGRESSION
        if(mf_torch_active(&g->players[i]))emitting|=1u<<i;
#endif
        torch_hits(g,&g->players[i]);
    }
#if MF_LEVEL1_PROGRESSION
    flame_juice_cans(g);
#endif
    MF_PERF_BEGIN(ai_start);
    for(i=0;i<MF_ENEMIES;i++) {
        enemy_step(g,i);
#if MF_LEVEL1_PROGRESSION
        if(encounter_locked(g) && g->enemies[i].hp>0)
            g->enemies[i].x=clamp(g->enemies[i].x,encounter_left(g)*256,encounter_right(g)*256);
        if(g->enemies[i].state!=MF_ENEMY_ABSENT)
            g->enemies[i].y=mf_world_clamp_y(g->enemies[i].x,g->enemies[i].y);
#endif
    }
#if MF_BRUCE_RUNTIME
    if(g->stage==MF_STAGE_LEVEL1 && g->bruce.ready) {
        mf_bruce *bruce=&g->bruce;
        int was_active=bruce->active;
#if MF_VEHICLE_AMBUSH
        int previous_state=bruce->state,previous_height=bruce->height;
#endif
        mf_bruce_step(bruce,g);
#if MF_VEHICLE_AMBUSH
        if(previous_height>0 && bruce->height==0 &&
           ((previous_state==MF_BRUCE_ENTRANCE && bruce->state==MF_BRUCE_ENTRANCE_IMPACT) ||
            (bruce->state==previous_state && (previous_state==MF_BRUCE_SLAM || previous_state==MF_BRUCE_COUNTER))))
            g->events|=MF_BRUCE_SFX_LAND;
        if(bruce->state!=previous_state) {
            if(bruce->state==MF_BRUCE_SLAM || bruce->state==MF_BRUCE_COUNTER)
                g->events|=MF_BRUCE_SFX_JUMP;
            else if(bruce->state==MF_BRUCE_CHARGE)g->events|=MF_BRUCE_SFX_CHARGE;
        }
#endif
        if(!was_active && bruce->active) {
            g->events|=MF_BRUCE_ENTRANCE_JUMP;
            g->street_spawns_suspended=1;
            /* The reveal requires living fighters to be inside the arena.
               Legacy profiles can still need the original containment. */
            for(i=0;i<MF_PLAYERS;i++)
                if(g->players[i].active)contain_arena_player(&g->players[i]);
            g->camera=clamp(g->camera,MF_BRUCE_CAMERA_MIN,MF_WORLD_CAMERA_MAX);
        }
        for(i=0;i<MF_PLAYERS;i++) {
            int damage;
            if(bruce->hit_players&(1u<<i))continue;
            damage=mf_bruce_strike(bruce,&g->players[i]);
            if(damage) {
                bruce->hit_players|=1u<<i;
                player_take_hit(g,i,damage,g->players[i].x<bruce->x?-1:1);
            }
        }
    }
#endif
#if MF_RAT_BIRDS
    rat_flock_step(g);
#endif
    MF_PERF_END(MF_PERF_AI,ai_start);
#if MF_LEVEL1_STAGE_CLEAR
    stage_spawns(g);
#endif
#if MF_MEGA_ARCADE
    }
    else {
#if MF_ARCADE_HYBRID
        if(g->stairwell || g->casino) {
            if(g->stairwell){
                stair_progress(g);
                for(int j=0;j<MF_PLAYERS;j++)if(g->stair_complete && living(&g->players[j]) &&
                   g->stair_actor[j].edge==7 && g->stair_actor[j].x<=160 && (held[j]&MF_UP)){
                    g->casino_loading=g->stair_fade=1;
                    return;
                }
            }else if(!g->rooftop){
                if(g->penthouse)pent_progress(g);else casino_progress(g);
                for(int j=0;j<MF_ENEMIES;j++)photo_step(g,&g->photo[j]);
                flame_juice_cans(g);
            }
            for(i=0;i<MF_PLAYERS;i++){
                player_hits(g,&g->players[i]);
                if(mf_torch_active(&g->players[i]))emitting|=1u<<i;
                torch_hits(g,&g->players[i]);
            }
            if(g->rooftop)brion_step(g);
            for(i=0;i<MF_ENEMIES;i++)if(g->enemies[i].state!=MF_ENEMY_ABSENT){
                enemy_step(g,i);
                if(g->casino){
                    mf_enemy *e=&g->enemies[i];
                    if(g->penthouse)e->x=clamp(e->x,-36*256,356*256);
                    else e->x=clamp(e->x,16*256,(MF_CASINO_WIDTH-16)*256);
                    e->y=arcade_player_lane(g,e->x,e->y);
                }
            }
        }else
#endif
        {
#if MF_ROXIE_COMBAT
        for(i=0;i<MF_PLAYERS;i++)if(g->roxie_slow[i])--g->roxie_slow[i];
        for(i=0;i<MF_PLAYERS;i++) {
            player_hits(g,&g->players[i]);
            if(mf_torch_active(&g->players[i]))emitting|=1u<<i;
            torch_hits(g,&g->players[i]);
        }
        for(i=0;i<MF_ENEMIES;i++)if(g->enemies[i].state!=MF_ENEMY_ABSENT)enemy_step(g,i);
        roxie_projectiles(g);
#if MF_EUGENE_COMBAT
        eugene_projectiles(g);
        arcade_replenish(g);
#if MF_ARCADE_HYBRID
        dance_floor_visit(g);
        if(g->beach.phase==BEACH_PLAY)beach_step(g);
        stairwell_trigger(g);
        dance_lights_step(g);
#endif
        for(i=0;i<MF_DRUMS;i++) {
            mf_drum *can=&g->drums[i];
            if(can->flash)--can->flash;
            if(!can->hp) {
                if(!i && ++can->respawn>=240)arcade_can_reset(can,i);
                if(i && can->respawn<20)++can->respawn;
            } else if(can->vx) {
                can->x=clamp(can->x+can->vx,MF_ARCADE_LEFT*256,MF_ARCADE_RIGHT*256);
                can->y=mf_arcade_clamp_y(can->x,can->y);
                can->vx=can->vx*7/8;
            }
        }
#else
        if(g->roxie_wave==1 && g->enemies[0].state==MF_ENEMY_ABSENT) {
            g->roxie_wave=2;
            for(int j=0;j<MF_ROXIE_GUM_SLOTS;j++)g->roxie_gum[j]=(mf_roxie_gum){0};
            roxie_spawn(g,0,216,0);
            roxie_spawn(g,1,206,14);
        }
#endif
#else
        for(i=0;i<MF_PLAYERS;i++)if(mf_torch_active(&g->players[i]))emitting|=1u<<i;
#endif
        }
    }
#endif
    for(i=0;i<MF_PLAYERS;i++){
        mf_player *p=&g->players[i];
#if MF_FAST_RUNNING_BAT
        /* One deployment whoosh; CONNECT is emitted only by a valid hit.
           The legacy generic swoosh event remains for planted attacks. */
        int total=p->bat==MF_BAT_RUNNING?MF_FAST_BAT_TOTAL_TICKS:(p->bat?MF_BAT_TOTAL_TICKS:24);
        if(p->bat==1 && p->attack==MF_BAT_ACTIVE_FIRST)g->events|=MF_SWOOSH;
#if MF_PUNCH_COMBO
        if(!p->bat && !p->attack_air && g->combo[i].phase==2)total=MF_CROSS_TOTAL_TICKS;
#endif
        if(p->attack && ++p->attack>total)p->attack=p->bat=0;
#else
        if(p->bat && p->attack==MF_BAT_ACTIVE_FIRST)g->events|=MF_SWOOSH;
        if(p->attack && ++p->attack>(p->bat?MF_BAT_TOTAL_TICKS:24))p->attack=p->bat=0;
#endif
        if(!p->attack && !g->running_bat[i].pending)g->running_bat[i]=(mf_running_bat){0};
    }
#if MF_LEVEL1_PROGRESSION
    /* Let the last fuel unit reach damage and contact stun before cancelling. */
    torch_fuel_step(g,emitting);
#else
    torch_events(g);
#endif
#if MF_VEHICLE_AMBUSH
#if MF_MEGA_ARCADE
    if(!g->in_arcade) {
#endif
    vehicle_step(g);
#if MF_LEVEL1_PROGRESSION
    encounter_clear(g);
#if MF_MEGA_ARCADE
    }
#endif
#if !MF_EUGENE_COMBAT && MF_MEGA_ARCADE
    if(!g->in_arcade)
#endif
        update_juice_drops(g);
    torch_events(g);
#endif
    if(g->vehicle_tick>0 && g->vehicle_tick<=VEHICLE_END)return;
#endif
#if MF_ARCADE_HYBRID
    if(g->stairwell){stair_camera(g);return;}
    if(g->penthouse)lift_door(g,connected);else if(g->casino && !g->rooftop)casino_door(g);
#endif
    update_camera(g);
}
void mf_game_step_coop(mf_game *g,const unsigned held[2],const unsigned pressed[2])
{
    mf_game_step_inputs(g,held,pressed,3);
}
void mf_game_step(mf_game *g,unsigned held,unsigned pressed)
{
    unsigned h[2]={held,0},p[2]={pressed,0};mf_game_step_coop(g,h,p);
}
int mf_player_frame(const mf_game *g,int player)
{
    const mf_player *p=&g->players[player];
    if(!p->health)return 13;
    if(p->hurt)return 8;
    if(p->height)return p->attack?14:(p->vz>1200?11:12);
    if(p->attack)return p->attack<6?8:(p->attack<=10?9:10);
    if(p->landing)return 13;
    if(p->moving)return 2+(p->walk/5)%6;
    return (g->ticks/32)%2;
}
int mf_bat_frame(const mf_player *p)
{
    int t=p->attack;
    if(t<6)return 0;
    if(t<12)return 1;
    if(t<14)return 2;
    if(t<17)return 3;
    if(t<20)return 4;
    if(t<28)return 5;
    return 6;
}
int mf_buck_frame(const mf_game *g){return mf_player_frame(g,0);}
int mf_enemy_frame(const mf_game *g,int enemy)
{
    const mf_enemy *e=&g->enemies[enemy];
    if(e->state==MF_ENEMY_DYING)return e->timer>15?10:11;
    if(e->state==MF_ENEMY_HURT)return 9;
    if(e->state==MF_ENEMY_WINDUP)return 6;
    if(e->state==MF_ENEMY_ACTIVE)return 7;
    if(e->state==MF_ENEMY_RECOVER)return 8;
    if(e->state==MF_ENEMY_WALK)return 2+(e->walk/7)%4;
    return (g->ticks/40)%2;
}
