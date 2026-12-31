#ifndef MF_GAME_H
#define MF_GAME_H
#if MF_ARCADE_HYBRID
#include "stairwell.h"
/* Timers count 60 Hz simulation ticks. The texture order is the HKxx
   sequence staged by build-native.sh, including the two detached effects. */
enum {
    MF_HANK_RAISE=9, MF_HANK_AIM=20, MF_HANK_SNAP=6, MF_HANK_RECOVERY=15,
    MF_HANK_COOLDOWN=65, MF_HANK_DOWN=75,
    MF_HANK_DEFS=19, MF_HANK_BYTES=77920,
    MF_VIC_DEFS=20, MF_VIC_BYTES=88032, MF_CASINO_ORIGINAL=10, MF_CASINO_TOTAL=MF_CASINO_ORIGINAL+4
};
#endif
#include "input.h"
#ifndef MF_MEGA_ARCADE
#define MF_MEGA_ARCADE 0
#endif
#if MF_MEGA_ARCADE
#include "mega_arcade.h"
#endif
#include "combat_config.h"
#if MF_ROXIE_COMBAT
#include "roxie_combat.h"
#endif
#if MF_EUGENE_COMBAT
#include "eugene_combat.h"
#endif
#include "dash_config.h"
#include "run_bat_config.h"
#include "stage_config.h"
#include "ricky_config.h"
#include "world_config.h"
#ifndef MF_BRUCE_VICTORY_CHUG
#define MF_BRUCE_VICTORY_CHUG MF_ARCADE_DEATH_VOCALS
#endif
#if MF_LEVEL1_PROGRESSION && (!MF_LEVEL1_WORLD_FLOW || !MF_LEVEL1_STAGE_CLEAR || !MF_BRUCE_RUNTIME || !MF_VEHICLE_AMBUSH || !MF_RICKY_ENEMY)
#error Encounter progression requires the complete Level 1 world, vehicle and Bruce profile
#endif
#if MF_LEVEL1_PROGRESSION
#include "flame_fuel.h"
#include "heavy_knockback.h"
#if MF_RAT_BIRDS
#include "rat_bird.h"
#endif
#include "mullet_juice.h"
#endif
/* 24.8 ground coordinates, fixed 60 Hz NTSC simulation. */
#define MF_SCALE 256
#define MF_DRUMS 3
#define MF_PLAYERS 2
#define MF_PLAYER_MAX_HEALTH 100
#define MF_ENEMIES 3 /* Actor capacity; population is 2 solo / 3 co-op. */
#define MF_BUCK_FRAMES 15
#define MF_BUCK_ANCHOR_Y 92
#define MF_ENEMY_FRAMES 12
#define MF_BAT_FRAMES 7
enum { MF_TORCH_OFF, MF_TORCH_EQUIP, MF_TORCH_FIRE, MF_TORCH_AWAY };
enum { MF_ENEMY_ABSENT, MF_ENEMY_IDLE, MF_ENEMY_WALK, MF_ENEMY_WINDUP, MF_ENEMY_ACTIVE, MF_ENEMY_RECOVER, MF_ENEMY_HURT, MF_ENEMY_DYING };
/* JAB BEGIN */
#include "jab_config.h"
#if MF_JAB_COHESION
typedef struct {int buffer;unsigned previous;} mf_jab_repeat_state;
#endif
/* JAB END */
#if MF_ARCADE_HYBRID
enum { MF_BEACH_BALLS=3, MF_BEACH_DURATION=45*60, MF_BEACH_INTRO=120,
       MF_BEACH_RESULTS_TICKS=120, MF_BEACH_SOLO_HITS=40,
       MF_BEACH_PENALTY=MF_PLAYER_MAX_HEALTH/4,
       MF_BEACH_STAGE_CENTER=1846, MF_BEACH_SUBPIXELS=16,
       MF_BEACH_VIEW_WIDTH=320, MF_BEACH_VIEW_HEIGHT=240, MF_BEACH_HALF=12 };
enum { BEACH_WAIT, BEACH_INTRO, BEACH_PLAY, BEACH_DONE };
typedef struct {
    unsigned short x;
    short y;
    signed char vx,vy;
    unsigned char age,live,contacts,entered;
} mf_beach_ball;
typedef struct {
    mf_beach_ball balls[MF_BEACH_BALLS];
    unsigned short tick,rng,hits[2];
    unsigned char delay,intro,phase,hit_events,results,participants,losers,result_actors;
    signed char side_streak;
} mf_beach_round;
#endif
typedef struct { int left,right,back,front,bottom,top; } mf_hitbox;
typedef struct { int x,y,vx,hp,facing,state,timer,walk,hit_done,grace,flash,target,target_lock,burn,burn_clock,fire_flash; } mf_enemy;
/* Per-player sound events; low legacy bits retain their gameplay meaning. */
#define MF_COMBAT_JAB(i) (1u << (5+3*(i)))
#define MF_COMBAT_BAT(i) (1u << (6+3*(i)))
#define MF_COMBAT_CONNECT(i) (1u << (7+3*(i)))
#define MF_COMBAT_HEAVY_HIT(i) (1u << (18+(i))) /* confirmed cross/jump-kick hit */
#define MF_COMBAT_HUMAN_DEATH(i) (1u << (20+(i))) /* enemy only, never player */
#define MF_VEHICLE_WARNING (1u<<22)
#define MF_VEHICLE_PASS (1u<<23)
#define MF_BRUCE_ENTRANCE_JUMP (1u<<24)
#define MF_BRUCE_SFX_JUMP (1u<<25)
#define MF_BRUCE_SFX_CHARGE (1u<<26)
#define MF_BRUCE_SFX_HURT (1u<<27)
#define MF_BRUCE_SFX_LAUGH (1u<<28)
#define MF_BRUCE_SFX_DEATH (1u<<29)
#define MF_BRUCE_SFX_LAND (1u<<30)
#define MF_BRUCE_VICTORY_MUSIC (1u<<31)
#define MF_WORLD_IMPACT (1u<<11) /* inorganic destruction only */
#define MF_COMBAT_HURT(i) (1u << (16+(i)))
#define MF_COMBAT_DESTROY(i) (1u << (14+(i)))
#define MF_COMBAT_NONKILL(i) (1u << (12+(i)))
enum { MF_SWOOSH=1, MF_JUMP_SOUND=2, MF_IMPACT=4, MF_TORCH_HISS=8, MF_TORCH_IGNITE=16 };
typedef struct { int x,y,hp,flash,vx,respawn; } mf_drum;
typedef struct {
    int active,x,y,height,vz,facing,attack,attack_air,hit_mask,walk,moving;
    int health,landing,invulnerable,hurt,knockback,defeated;
    int bat,air_bat_used,combo_dir,tap_window,bat_window;
    int torch,charge,torch_timer,torch_tick,a_blocked,torch_sound;
    unsigned previous_directions;
    unsigned buffered;
} mf_player;
/* Per-game/per-player movement state, outside the approved combat/player ABI. */
typedef struct {
    int dir,tap_dir,window,released,ready,anim;
    unsigned previous;
} mf_dash_state;
enum { MF_ENEMY_CORPORATE_PUNK, MF_ENEMY_SPECIAL, MF_ENEMY_RICKY, MF_ENEMY_ROXIE, MF_ENEMY_EUGENE, MF_ENEMY_STAIR_RAT, MF_ENEMY_HANK, MF_ENEMY_SLIC_VIC };
enum { MF_PUNK_BRAWLER, MF_PUNK_FLANKER, MF_PUNK_AMBUSHER, MF_PUNK_OPPORTUNIST };
enum { MF_PUNK_APPROACH, MF_PUNK_PREP, MF_PUNK_RUSH, MF_PUNK_CLOSE };
typedef struct {
    int punches,expiry;
    unsigned rng; /* Separate stream: never consumes the approved spawn RNG. */
    int behavior,lane,phase,age,clock,side,burst_x,burst_y;
} mf_punk_ai;
/* Fast profile: active/pending are zero or 1 + the captured run pose (0..3). */
typedef struct { int active,carry,dir,pending; } mf_running_bat;
#if MF_PUNCH_COMBO
typedef struct {int next,phase,timeout;} mf_punch_combo;
#endif
#if MF_RICKY_ENEMY
typedef struct {int cooldown,active,start_x,start_y,dx,dy,height,last;} mf_ricky_jump;
#endif
#if MF_BRUCE_RUNTIME
typedef struct {
    int x, y, facing, target, retarget, moving, animation, active, approach;
    int state, timer, height, start_x, land_x, health, cooldown, invulnerable;
    int ready, hit_players, attack_cycle, impact, fall_direction;
    int slam_start_y, slam_land_y;
    int pressure_hits, pressure_window, counter_cooldown;
} mf_bruce;
#endif
#if MF_LEVEL1_PROGRESSION
enum {
    MF_VICTORY_INACTIVE, MF_VICTORY_DEFEAT, MF_VICTORY_HOLD,
    MF_VICTORY_WALK, MF_VICTORY_FADE,
#if MF_MEGA_ARCADE
    MF_VICTORY_LOAD_ARCADE, MF_VICTORY_FADE_IN,
#endif
    MF_VICTORY_INTERIOR
};
#endif
typedef struct {
    mf_player players[MF_PLAYERS];
    mf_enemy enemies[MF_ENEMIES];
    mf_drum drums[MF_DRUMS];
    int camera,score,broken,started,paused,debug,ticks,events;
    int hitstop,spark,spark_x,spark_y,spark_z;
    mf_dash_state dash[MF_PLAYERS];
    mf_running_bat running_bat[MF_PLAYERS];
    int enemy_class[MF_ENEMIES]; /* Explicit KO eligibility, not HP-based. */
#if MF_LEVEL1_STAGE_CLEAR
    int stage,stage_kills,stage_timer,spawn_wait,spawn_pair;
    unsigned spawn_rng;
#endif
/* JAB BEGIN */
#if MF_JAB_COHESION
    mf_jab_repeat_state jab[MF_PLAYERS];
#endif
/* JAB END */
    /* Per-slot pressure; no changes to approved enemy/player render ABI. */
    mf_punk_ai punk[MF_ENEMIES];
    int burn_owner[MF_ENEMIES]; /* Sound attribution only; no damage/state changes. */
#if MF_PUNCH_COMBO
    mf_punch_combo combo[MF_PLAYERS];
#endif
#if MF_RICKY_ENEMY
    unsigned ricky_spawns; /* Separate deterministic class schedule; no spawn RNG consumption. */
    int ricky_punch[MF_ENEMIES];
#endif
#if MF_LEVEL1_WORLD_FLOW
    int camera_floor; /* Configurable progression floor; no actor warps. */
#endif
#if MF_RICKY_ENEMY
    mf_ricky_jump ricky_jump[MF_ENEMIES]; /* Appended: preserve existing ABI prefix. */
#endif
#if MF_VEHICLE_AMBUSH
    int vehicle_tick,vehicle_camera,vehicle_x,vehicle_dir,vehicle_lane;
    unsigned vehicle_hits;
#endif
    int street_spawns_suspended;
#if MF_BRUCE_RUNTIME
    mf_bruce bruce;
#endif
#if MF_DASH_ENABLED
    unsigned char running_jump[MF_PLAYERS];
#endif
#if MF_DEV_MODE
    int god_mode;
#endif
#if MF_LEVEL1_PROGRESSION
    unsigned encounter_index;
    int encounter_kos, encounter_cleared;
    unsigned char encounter_coop; /* Latched until the next encounter or restart. */
#if MF_MEGA_ARCADE
    unsigned char in_arcade;
#if MF_ROXIE_COMBAT
    unsigned char roxie_wave,roxie_events,roxie_slow[MF_PLAYERS];
    mf_roxie_actor roxie[MF_ENEMIES];
    mf_roxie_gum roxie_gum[MF_ROXIE_GUM_SLOTS];
#if MF_EUGENE_COMBAT
#if MF_ARCADE_HYBRID
    unsigned char dance_floor_entered, dance_floor_light_tick;
    unsigned char stairwell, stair_fade, casino, casino_loading, casino_due, casino_spawned;
    mf_bruce brion;
    unsigned char rooftop,penthouse,pent_kos,pent_spawned,pent_wait,lift;
    unsigned char casino_roster[MF_CASINO_ORIGINAL],casino_kos,casino_armed,casino_fade,vic_smash[MF_ENEMIES];
    unsigned char hank_wait[MF_ENEMIES];
    mf_eugene_shot photo[MF_ENEMIES]; /* Can outlive the firing pose and owner. */
    mf_stair_actor stair_actor[MF_PLAYERS], stair_enemy[MF_ENEMIES];
    mf_stair_flight stair_flight[MF_ENEMIES];
    unsigned stair_rng;
    unsigned char stair_kos, stair_arrivals, stair_quota, stair_complete;
    unsigned char stair_next, stair_highwater;
    short stair_spark_elevation, stair_spark_key;
    short stair_camera_x;
    signed char stair_fraction[2];
    unsigned char stair_owned, stair_wait, stair_stride[MF_PLAYERS];
    unsigned short stair_hidden[MF_ENEMIES];
    unsigned char stair_opening, stair_inbound;
    mf_beach_round beach;
#endif
    unsigned char eugene_events, arcade_spawn_wait, arcade_spawn_mix, arcade_kos, arcade_coop;
    mf_eugene_actor eugene[MF_ENEMIES];
#if MF_ARCADE_DEATH_VOCALS
    unsigned short enemy_death_vocals;
#endif
    mf_eugene_shot eugene_shots[MF_EUGENE_SHOTS];
#endif
#endif
#endif
    unsigned short victory_tick;
    unsigned char victory_state, victory_right_player;
#if MF_BRUCE_VICTORY_CHUG
    unsigned char juice_pickups, victory_audio_done;
#endif
    mf_flame_fuel fuel[MF_PLAYERS];
    mf_juice_can juice_cans[MF_JUICE_CANS];
    mf_heavy_knockback heavy[MF_PLAYERS];
    unsigned hud_contact_tick[MF_PLAYERS];
    unsigned char hud_target[MF_PLAYERS]; /* Slot plus one. Cleared before slot reuse. */
#if MF_RAT_BIRDS
    mf_rat_flock flock;
#endif
#endif
} mf_game;
#if MF_LEVEL1_PROGRESSION
int mf_encounter_quota(const mf_game *g);
int mf_encounter_go(const mf_game *g);
int mf_hud_enemy_slot(const mf_game *g, int player);
int mf_encounter_garage_cleared(const mf_game *g);
int mf_encounter_config_valid(void);
#endif
#if MF_VEHICLE_AMBUSH
enum { MF_VEHICLE_TRIGGER_X=2240 };
int mf_vehicle_warning_lane(const mf_game *g);
#endif
int mf_enemy_count(const mf_game *g);
int mf_enemy_limit(const mf_game *g);
#if MF_MEGA_ARCADE
void mf_game_enter_arcade(mf_game *game);
#if MF_ARCADE_HYBRID
int mf_dance_floor_hint(const mf_game *g);
enum {
    MF_CASINO_EXTENSION=568, MF_CASINO_WIDTH=1440+MF_CASINO_EXTENSION,
    MF_CASINO_COLUMNS=MF_CASINO_WIDTH/8, MF_CASINO_CAMERA=MF_CASINO_WIDTH-320,
    MF_CASINO_ENTRY=MF_CASINO_WIDTH-40, MF_CASINO_REAR=186,
    MF_CASINO_CAN_X=MF_CASINO_EXTENSION+446, MF_CASINO_CAN_GAP=40,
    MF_ROOF_WIDTH=720, MF_ROOF_CAMERA=MF_ROOF_WIDTH-320, MF_ROOF_COLUMNS=MF_ROOF_WIDTH/8,
    MF_PENT_TOTAL=6, MF_LIFT_OPEN=24, MF_LIFT_BOARD=54, MF_LIFT_ASCEND=78, MF_LIFT_END=150,
    MF_CASINO_DOOR=272, MF_CASINO_FADE_TICKS=54
};
void mf_rooftop_enter(mf_game *g);
void mf_penthouse_enter(mf_game *g);
void mf_casino_enter(mf_game *g);
void mf_stairwell_enter(mf_game *g);
#endif
#if MF_ARCADE_HYBRID && MF_DEV_MODE
int mf_hybrid_stress(mf_game *game);
#endif
#endif
void mf_game_init(mf_game *g);
void mf_game_step(mf_game *g,unsigned held,unsigned pressed);
void mf_game_step_coop(mf_game *g,const unsigned held[2],const unsigned pressed[2]);
void mf_game_step_inputs(mf_game *g,const unsigned held[2],const unsigned pressed[2],unsigned connected);
int mf_torch_active(const mf_player *);
int mf_torch_hits(const mf_player *p,mf_hitbox target);
int mf_player_frame(const mf_game *g,int player);
int mf_buck_frame(const mf_game *g);
int mf_bat_frame(const mf_player *p);
int mf_enemy_frame(const mf_game *g,int enemy);
int mf_boxes_overlap(mf_hitbox a,mf_hitbox b);
mf_hitbox mf_player_hurtbox(const mf_player *p);
mf_hitbox mf_enemy_hurtbox(const mf_enemy *e);
mf_hitbox mf_player_attackbox(const mf_player *p);
mf_hitbox mf_enemy_attackbox(const mf_enemy *e);
#endif
