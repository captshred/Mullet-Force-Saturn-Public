/* Native SEQ/TON playback through the pinned Sega sound driver, not an SH-2 synth. */
#include <jo/jo.h>
#include <SEGA_SND.H>
#include "game.h"
#include "music.h"
#include "music_data.h"
#if MF_ARCADE_DEATH_VOCALS
#include "arcade_death_transport.h"
#include "bruce_victory_audio_data.h"
#if MF_ARCADE_HYBRID
#include "beach_contact_data.h"
#include "dance_metal_data.h"
#endif
#endif
#if MF_MEGA_ARCADE
#include "mega_arcade_data.h"
#endif
#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
#include "bruce_sfx_data.h"
#endif

extern char sddrvstsk[]; /* Existing Jo Engine driver 2.10; no second/new driver. */
static int ready,paused_state,pause_target=-1;
enum {
    MUSIC_IDLE, MUSIC_STREET, MUSIC_STOPPING, MUSIC_STARTING_BRUCE, MUSIC_BRUCE
#if MF_LEVEL1_PROGRESSION
    , MUSIC_STOPPING_VICTORY, MUSIC_STARTING_VICTORY, MUSIC_VICTORY
#if MF_MEGA_ARCADE
    , MUSIC_ARCADE, MUSIC_CASINO_PLAYING, MUSIC_ROOF
#endif
#endif
};
#if MF_LEVEL1_PROGRESSION
#include "bruce_victory_config.h"
#endif
static int music_state;
#if MF_MEGA_ARCADE
static int arcade_sequence;
#endif
#if MF_ARCADE_DEATH_VOCALS
enum { WIN_IDLE, WIN_STOP_BOSS, WIN_WAIT_VOCAL, WIN_QUIET, WIN_PLAY, WIN_DONE };
enum { WIN_QUIET_VBLANKS=30 };
static unsigned win_at;
static char *win_score;
static unsigned char win_state, win_loaded, win_paused, win_seen, bruce_final_done;
static unsigned char chug_pending, arcade_exit_prepared;
static struct { unsigned end; unsigned char phase; } chug[2];
#if MF_ARCADE_HYBRID
enum { BALL_HIT_BANK=6, BALL_HIT_FIRST_CHANNEL=5, BALL_HIT_VOICES=3 };
static struct { unsigned until; unsigned char phase,bank; } ball_voice[BALL_HIT_VOICES];
static unsigned char ball_pending,lift_pending;
/* Control 0 owns both arcade and round music. Results borrow control 3
   for You Win after Dance Metal retires. Leave the dry MIDI controls alone. */
enum { DANCE_IDLE, DANCE_STOP_ARCADE, DANCE_START, DANCE_PLAY };
static unsigned char dance, dance_paused;
enum { FINALE_PORT=3, FINALE_BANK=3 };
enum { FINALE_IDLE, FINALE_STOP, FINALE_START, FINALE_PLAY, FINALE_RESUME, FINALE_DONE };
static unsigned char finale, finale_paused;
static unsigned finale_at;

#endif
int mf_music_victory_done(void) { return win_state==WIN_DONE; }
void mf_music_juice_pickups(unsigned count)
{
    if(ready && count && chug_pending<2)
        chug_pending=count>2u-chug_pending ? 2 : chug_pending+count;
}
#endif
static unsigned int pause_mask;
static unsigned char sfx_wait[3];
static int torch_playing;
static unsigned int audio_tick,hiss_stopped_at;
static int hiss_guard;
typedef struct { int playing,pending,stopping; unsigned int stopped_at,ends_at; unsigned char hit_wait; } combat_sound;
static const unsigned char custom_ticks[9]=MF_CUSTOM_SFX_TICKS;
static combat_sound combat[3]={{0,-1,0,0,0,0},{0,-1,0,0,0,0},{0,-1,0,0,0,0}};
static const unsigned char retrigger_ticks[3]=MF_SFX_RETRIGGER_TICKS;

/* Control7 is unused by Level1's existing effects. It is a logical sequencer
   control, not a permanently reserved SCSP slot. Never stop/pause/restart an active UGH. */
static int death_pending,death_prepared,death_active,death_seen,death_retiring;
static unsigned int death_started,death_stopped_at;
int mf_music_protected(void){return death_pending || death_active || death_retiring;}
static int death_update(int events,unsigned int now)
{
    int i;
    if(death_retiring && now!=death_stopped_at)death_retiring=0;
    if(death_active) {
        SndSeqStat status;
        SND_GetSeqStat(&status,7);
        if(SND_SEQ_STAT_MODE(status)!=SND_MD_STOP && !death_seen) {
            death_seen=1;death_started=now;
        }
        /* Ignore the initial STOP before the accepted start reaches the68K.
           The score extends past PCM LEA; the sample-derived floor also guards
           a stale/early status. No short timeout can release this protection. */
        if(death_seen && SND_SEQ_STAT_MODE(status)==SND_MD_STOP &&
           now-death_started>=MF_DEATH_MIN_TICKS && SND_StopSeq(7)==SND_RET_SET) {
            /* The sample has already finished. Retire only our cached control,
               then allow a real VBlank for the68K before reuse/stage teardown. */
            death_active=0;death_retiring=1;death_stopped_at=now;
        }
    }
    if(!mf_music_protected() && (events&(MF_COMBAT_HUMAN_DEATH(0)|MF_COMBAT_HUMAN_DEATH(1)))) {
        death_pending=1;death_prepared=0;
    }
    if(mf_music_protected())for(i=0;i<3;i++)combat[i].pending=-1;
    if(death_pending) {
        if(!death_prepared) {
            if(SND_SetSeqVl(7,MF_SFX_VOLUME,0)!=SND_RET_SET)return 1;
            death_prepared=1;
        }
        if(SND_StartSeq(7,0,8,MF_SFX_PRIORITY)==SND_RET_SET) {
            death_pending=0;death_active=1;death_seen=0;
        }
    }
    return mf_music_protected();
}


static int upload_data(char *data,int bytes,unsigned int expected,unsigned int address)
{
    if(!data) return 0;
    if(bytes!=(int)expected || (bytes&3) || (address&3) || address+bytes>0x80000) {
        jo_free(data); return 0;
    }
    slDMACopy(data,(void *)((volatile unsigned char *)0x25a00000+address),bytes);
    slDMAWait(); /* Source stays live until the asynchronous DMA completes. */
    jo_free(data);
    return 1;
}
static int upload(const char *name,unsigned int expected,unsigned int address)
{
    int bytes=0;
    char *data=jo_fs_read_file(name,&bytes);
    return upload_data(data,bytes,expected,address);
}
#if MF_VEHICLE_AMBUSH
enum {
    CAR_SOUND_PORT=3, CAR_SOUND_CHANNEL=15, CAR_TONE_BANK=2,
    CAR_TON_ADDR=MF_STAGE_TON_ADDR+MF_STAGE_TON_BYTES, CAR_TON_BYTES=MF_CAR_TON_BYTES, CAR_DRIVE_NOTE=61
};
static int car_sound_playing,car_sound_setup,car_sound_triggered;
#if MF_BRUCE_RUNTIME
static unsigned car_safe_at;
#endif

static void car_sound_update(int in_pass,int requested,int paused)
{
    /* Pause and temporary SFX priority changes can stop a clip, but only
       leaving the pass arms the next one-shot. */
    if(!in_pass && !paused)car_sound_triggered=0;
    if(!requested){
        car_sound_setup=0;
        if(car_sound_playing &&
           SND_CtrlDirMidi(CAR_SOUND_PORT,0,0,CAR_SOUND_CHANNEL,CAR_DRIVE_NOTE,0)==SND_RET_SET)
            car_sound_playing=0;
        return;
    }
    if(car_sound_triggered || car_sound_playing || combat[2].pending>=0 || combat[2].stopping ||
       (combat[2].playing && (int)(audio_tick-combat[2].ends_at)<0))return;
    if(car_sound_setup==0){
        if(SND_SetSeqVl(CAR_SOUND_PORT,80,0)==SND_RET_SET)car_sound_setup=1;
    }else if(car_sound_setup==1){
        if(SND_CtrlDirMidi(CAR_SOUND_PORT,0,3,CAR_SOUND_CHANNEL,32,CAR_TONE_BANK)==SND_RET_SET)
            car_sound_setup=2;
    }else if(car_sound_setup==2){
        if(SND_CtrlDirMidi(CAR_SOUND_PORT,0,4,CAR_SOUND_CHANNEL,3,0)==SND_RET_SET)
            car_sound_setup=3;
    }else if(SND_CtrlDirMidi(CAR_SOUND_PORT,0,1,CAR_SOUND_CHANNEL,CAR_DRIVE_NOTE,110)==SND_RET_SET){
        car_sound_triggered=car_sound_playing=1;
#if MF_BRUCE_RUNTIME
        car_safe_at=audio_tick+105; /* 18441 samples at 11025 Hz plus release. */
#endif
    }
}
#endif

#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
/* The pinned driver has eight playable SEQ controls. Bruce owns control 7
   during his encounter. The protected POOWAH dispatcher uses it on the street. */
enum { BRUCE_SFX_PORT=7, BRUCE_OVERLAP_PORT=3, BRUCE_SFX_BANK=2,
       BRUCE_SFX_SEQ_ADDR=CAR_TON_ADDR+MF_BRUCE_TON_BYTES };
enum { BRUCE_OVERLAP_IDLE, BRUCE_OVERLAP_STOP, BRUCE_OVERLAP_START, BRUCE_OVERLAP_PLAY };
static int bruce_overlap, bruce_overlap_seen, bruce_laugh_played;
static unsigned bruce_overlap_at;
/* Song IDs start at zero independently of the SCSP addresses. */
enum { BRUCE_JUMP_SONG, BRUCE_CHARGE_SONG, BRUCE_HURT_SONG, BRUCE_LAUGH_SONG, BRUCE_DEATH_CUE };
#if MF_ARCADE_DEATH_VOCALS
enum { CHUG_ADDR = BRUCE_SFX_SEQ_ADDR + MF_BRUCE_SEQ_BYTES,
       CHUG_BANK = 4, TONE_ARCADE = 2,
       WIN_TONE_ADDR=MF_STAGE_SEQ_ADDR+MF_ARCADE_SEQ_BYTES };
_Static_assert(WIN_TONE_ADDR+MF_YOUWIN_TONE_BYTES<=MF_STAGE_TON_ADDR &&
               MF_YOUWIN_BYTES<=MF_ARCADE_SEQ_BYTES,
               "Victory descriptors must fit after the arcade sequence");
_Static_assert(MF_YOUWIN_TONE_OFFSET+MF_YOUWIN_TONE_BYTES==MF_YOUWIN_BYTES,
               "Victory tone descriptors must be inside the jingle payload");
_Static_assert((int)DEATH_VOCAL_BANK == (int)BRUCE_SFX_BANK && MF_DEATH_VOCAL_BYTES <= MF_BRUCE_TON_BYTES,
               "Arcade vocals must fit the stage-owned tone bank");
_Static_assert(CHUG_ADDR+MF_CHUG_BYTES<=0x80000 && MF_YOUWIN_BYTES<=MF_STAGE_SEQ_BYTES,
               "Victory or chug exceeds its SCSP region");
#endif
#if MF_ARCADE_HYBRID
/* Stairwell only. A single transfer installs the score and its five
   aliases after port 0 drains. Arcade and street reload their own bytes. */
enum { STAIR_SCORE=2, CASINO_SCORE=3, SNEAKY_VOLUME=108, SNEAKY_TONE_BANK=8,
       SNEAKY_TONE_ADDR=MF_STAGE_SEQ_ADDR+8592, SNEAKY_TONE_BYTES=252,
       SNEAKY_BYTES=8592+SNEAKY_TONE_BYTES };
_Static_assert(MF_STAGE_SEQ_ADDR+SNEAKY_BYTES<=WIN_TONE_ADDR && !(SNEAKY_BYTES&3),
               "Stair score must fit below the victory descriptors");
enum { LIFT_BANK=9, LIFT_BYTES=6492, LIFT_ADDR=CAR_TON_ADDR+MF_CASINO_VOCAL_BYTES };
_Static_assert(LIFT_ADDR+LIFT_BYTES<=CAR_TON_ADDR+MF_BRUCE_TON_BYTES,"Lift tone lease");
enum { BALL_HIT_ADDR=CHUG_ADDR+MF_CHUG_BYTES,
       FINALE_ADDR=BALL_HIT_ADDR+MF_BALL_HIT_TONE_BYTES };
_Static_assert(MF_DANCE_SEQ_ADDR>=0x1c580u &&
               MF_DANCE_SEQ_ADDR+MF_DANCE_SEQ_BYTES<=MF_DANCE_LEAD_ADDR &&
               MF_DANCE_LEAD_ADDR+MF_DANCE_LEAD_BYTES<=MF_FX_SEQ_ADDR,
               "Dance Metal must fit the idle PCM/work region");
_Static_assert(FINALE_ADDR+MF_YOUWIN_BYTES<=0x80000u,"Finale sequence exceeds SCSP tail");
_Static_assert(BALL_HIT_ADDR+MF_BALL_HIT_TONE_BYTES<=0x80000u,"Ball tone exceeds SCSP tail");
_Static_assert(BALL_HIT_FIRST_CHANNEL>=DEATH_VOCAL_CHANNELS+2 &&
               BALL_HIT_FIRST_CHANNEL+BALL_HIT_VOICES<=16,"Ball channels overlap the arcade FX pool");
#endif
typedef char bruce_sfx_ram_bound[BRUCE_SFX_SEQ_ADDR+MF_BRUCE_SEQ_BYTES<=0x80000?1:-1];
static const unsigned char bruce_sfx_ticks[4]=MF_BRUCE_SFX_MIN_TICKS;
static const unsigned char bruce_cue_priority[]={3,2,0,1,4};
static int bruce_encounter, bruce_tone_owner, bruce_voice=-1, bruce_pending=-1, bruce_laugh_pending;
static int bruce_seen, bruce_stop_guard, bruce_audio_fault;
static unsigned bruce_voice_at, bruce_stopped_at, bruce_pending_at;

static int bruce_cd_upload(const char *name,unsigned size,unsigned address)
{
    int bytes=0;
    char *data=jo_fs_read_file_in_dir(name,"RICKY",&bytes);
    return upload_data(data,bytes,size,address);
}

static int bruce_sample_done(int port,int song,unsigned now,int *seen,unsigned *started)
{
    SndSeqStat status;
    int mode;
    SND_GetSeqStat(&status,port);
    mode=SND_SEQ_STAT_MODE(status);
    if(mode!=SND_MD_STOP && !*seen){
        *seen=1;
        *started=now;
    }
    /* The score has a guard after the PCM. Check both real driver status
       and the sample-derived floor, including an asynchronous start. */
#if MF_ARCADE_DEATH_VOCALS
    if(song==BRUCE_DEATH_CUE)
        return mode==SND_MD_STOP &&
            now-*started>=bruce_sfx_ticks[BRUCE_HURT_SONG]+(*seen?0u:6u);
#endif
    return mode==SND_MD_STOP &&
        now-*started >= (unsigned)(*seen ? bruce_sfx_ticks[song]+(song==BRUCE_LAUGH_SONG?0:3) : 120);
}

static int bruce_voice_reap(unsigned now)
{
    if(bruce_voice<0)return 1;
    if(!bruce_sample_done(BRUCE_SFX_PORT,
#if MF_ARCADE_DEATH_VOCALS
        bruce_voice,
#else
        bruce_voice==BRUCE_DEATH_CUE?BRUCE_HURT_SONG:bruce_voice,
#endif
        now,&bruce_seen,&bruce_voice_at))return 0;
#if MF_ARCADE_DEATH_VOCALS
    if(bruce_voice==BRUCE_DEATH_CUE)bruce_final_done=1;
#endif
    bruce_voice=-1;
    return 1;
}

/* After a lethal hit Bruce can no longer issue a landing cue. Borrow the
   world-effects control for his existing death cue during a protected laugh. */
static void bruce_overlap_update(unsigned now)
{
    SndSeqStat status;
    if(bruce_overlap==BRUCE_OVERLAP_STOP){
        if(SND_StopSeq(BRUCE_OVERLAP_PORT)!=SND_RET_SET)return;
        combat[2]=(combat_sound){.pending=-1};
        bruce_overlap_at=now;
        bruce_overlap=BRUCE_OVERLAP_START;
    }else if(bruce_overlap==BRUCE_OVERLAP_START){
        if(now-bruce_overlap_at<3)return;
        SND_GetSeqStat(&status,BRUCE_OVERLAP_PORT);
        if(SND_SEQ_STAT_MODE(status)!=SND_MD_STOP)return;
        if(SND_SetSeqVl(BRUCE_OVERLAP_PORT,105,0)!=SND_RET_SET ||
           SND_StartSeq(BRUCE_OVERLAP_PORT,BRUCE_SFX_BANK,BRUCE_HURT_SONG,MF_SFX_PRIORITY)!=SND_RET_SET)return;
        bruce_overlap_seen=0;
        bruce_overlap_at=now;
        bruce_overlap=BRUCE_OVERLAP_PLAY;
    }else if(bruce_overlap==BRUCE_OVERLAP_PLAY &&
#if MF_ARCADE_DEATH_VOCALS
        bruce_sample_done(BRUCE_OVERLAP_PORT,BRUCE_DEATH_CUE,now,&bruce_overlap_seen,&bruce_overlap_at)){
#else
        bruce_sample_done(BRUCE_OVERLAP_PORT,BRUCE_HURT_SONG,now,&bruce_overlap_seen,&bruce_overlap_at)){
#endif
#if MF_ARCADE_DEATH_VOCALS
        bruce_final_done=1;
#endif
        bruce_overlap=BRUCE_OVERLAP_IDLE;
    }
}

static int bruce_stop_voice(unsigned now)
{
    if(SND_StopSeq(BRUCE_SFX_PORT)!=SND_RET_SET)return 0;
    bruce_voice=-1;
    bruce_stop_guard=1;
    bruce_stopped_at=now;
    return 1;
}

static int bruce_stop_complete(unsigned now)
{
    SndSeqStat status;
    if(!bruce_stop_guard)return 1;
    if(now-bruce_stopped_at<3)return 0;
    SND_GetSeqStat(&status,BRUCE_SFX_PORT);
    if(SND_SEQ_STAT_MODE(status)!=SND_MD_STOP)return 0;
    bruce_stop_guard=0;
    return 1;
}

static int bruce_legacy_death_update(unsigned events,unsigned now)
{
    if(bruce_encounter)events&=~(MF_COMBAT_HUMAN_DEATH(0)|MF_COMBAT_HUMAN_DEATH(1));
    return death_update(events,now);
}

static void bruce_audio_update(unsigned events,unsigned now,int legacy_death,int paused)
{
    int cue=-1;
    bruce_voice_reap(now);
    if(bruce_tone_owner!=1)return;
    if((events&MF_BRUCE_SFX_LAUGH) && !bruce_laugh_played)
        bruce_laugh_pending=1;
    if(events&MF_BRUCE_SFX_DEATH){
#if MF_ARCADE_DEATH_VOCALS
        bruce_final_done=0;
#endif
        if(bruce_voice==BRUCE_LAUGH_SONG || bruce_laugh_pending){
            if(bruce_overlap==BRUCE_OVERLAP_IDLE)bruce_overlap=BRUCE_OVERLAP_STOP;
            bruce_pending=-1;
        }else bruce_pending=BRUCE_DEATH_CUE;
    }
    bruce_overlap_update(now);
    if(!(events&MF_BRUCE_SFX_DEATH) && !paused && !legacy_death &&
       bruce_pending!=BRUCE_DEATH_CUE && !bruce_laugh_pending && bruce_voice!=BRUCE_LAUGH_SONG){
        if(events&(MF_BRUCE_SFX_JUMP|MF_BRUCE_ENTRANCE_JUMP))cue=BRUCE_JUMP_SONG;
        else if(events&MF_BRUCE_SFX_CHARGE)cue=BRUCE_CHARGE_SONG;
        else if((events&MF_BRUCE_SFX_HURT) && bruce_voice<0)cue=BRUCE_HURT_SONG;
        if(cue>=0 && (bruce_pending<0 ||
           bruce_cue_priority[cue]>=bruce_cue_priority[bruce_pending])){
            bruce_pending=cue;
            bruce_pending_at=now;
        }
    }
    if(bruce_pending>=0 && bruce_pending!=BRUCE_DEATH_CUE && now-bruce_pending_at>4)
        bruce_pending=-1;
    if(legacy_death || paused)return;
    if(bruce_laugh_pending && bruce_voice<0 && bruce_pending!=BRUCE_DEATH_CUE){
        bruce_pending=BRUCE_LAUGH_SONG;
        bruce_pending_at=now;
    }
    if(bruce_pending<0)return;
    if(bruce_voice>=0){
        if(bruce_voice==BRUCE_LAUGH_SONG)return;
        /* Preserve WOOPAH against nonlethal overlaps. */
        if(bruce_cue_priority[bruce_pending]<=bruce_cue_priority[bruce_voice])return;
        if(!bruce_stop_voice(now))return;
    }
    if(!bruce_stop_complete(now))return;
    if(SND_SetSeqVl(BRUCE_SFX_PORT,105,0)!=SND_RET_SET)return;
    if(SND_StartSeq(BRUCE_SFX_PORT,BRUCE_SFX_BANK,
                    bruce_pending==BRUCE_DEATH_CUE?BRUCE_HURT_SONG:bruce_pending,
                    (bruce_pending==BRUCE_DEATH_CUE || bruce_pending==BRUCE_LAUGH_SONG)?MF_SFX_PRIORITY:29)==SND_RET_SET){
        bruce_voice=bruce_pending;
        bruce_voice_at=now;
        bruce_seen=0;
        bruce_pending=-1;
        bruce_stop_guard=0;
        if(bruce_voice==BRUCE_LAUGH_SONG){
            bruce_laugh_pending=0;
            bruce_laugh_played=1;
        }
    }
}

static int bruce_release_bank(unsigned now)
{
    if(bruce_pending==BRUCE_DEATH_CUE || bruce_overlap!=BRUCE_OVERLAP_IDLE)return 0;
    bruce_pending=-1;
    bruce_laugh_pending=0;
    if(!bruce_voice_reap(now) &&
       (bruce_voice==BRUCE_DEATH_CUE || bruce_voice==BRUCE_LAUGH_SONG || !bruce_stop_voice(now)))return 0;
    return bruce_stop_complete(now);
}

#if MF_ARCADE_DEATH_VOCALS
static int chug_service(unsigned now,int allow);
#endif

int mf_music_bruce_bank(int requested,unsigned now)
{
#if MF_ARCADE_DEATH_VOCALS
    if(bruce_tone_owner==TONE_ARCADE)return MF_BRUCE_BANK_READY;
#endif
    /* Let any already protected street death finish before Bruce enters.
       The encounter then has exclusive use of the shared sequencer control. */
    if(requested && mf_music_protected())return MF_BRUCE_BANK_WAIT;
#if MF_ARCADE_DEATH_VOCALS
    if(requested && !bruce_encounter && !chug_service(now,0))return MF_BRUCE_BANK_WAIT;
#endif
    bruce_encounter=requested;
    if(!ready || bruce_audio_fault || bruce_tone_owner==requested)return MF_BRUCE_BANK_READY;
    if(requested){
        car_sound_update(0,0,0);
        if(car_sound_playing || (int)(now-car_safe_at)<0)return MF_BRUCE_BANK_WAIT;
        if(!bruce_cd_upload("BSFX.TON",MF_BRUCE_TON_BYTES,CAR_TON_ADDR)){
            bruce_audio_fault=1;
            return MF_BRUCE_BANK_TRANSFERRED; /* The old bank stays mapped if the read fails. */
        }
    }else{
        if(!bruce_release_bank(now))return MF_BRUCE_BANK_WAIT;
        if(!upload("CARPASS.TON",CAR_TON_BYTES,CAR_TON_ADDR)){
            bruce_audio_fault=1;
            return MF_BRUCE_BANK_TRANSFERRED;
        }
    }
    bruce_tone_owner=requested;
    if(requested)bruce_laugh_played=0;
    return MF_BRUCE_BANK_TRANSFERRED;
}

int mf_music_bruce_exit(void)
{
    return bruce_tone_owner!=1 || bruce_release_bank(audio_tick);
}
#endif

int mf_music_init(void)
{
    int size=0,ok;
    char *map=jo_fs_read_file("CUSTOM.MAP",&size);
    SndIniDt init;
    volatile unsigned int *p;
#if MF_VEHICLE_AMBUSH
    /* Preserve all six stock map entries. One more describes the standalone
       vehicle bank. Padding covers the SDK's word-sized initialization copy. */
#if MF_ARCADE_HYBRID
    unsigned int extended_map[72]={0};
#elif MF_ARCADE_DEATH_VOCALS
    unsigned int extended_map[44]={0};
#else
    unsigned int extended_map[36]={0};
#endif
    static const unsigned char car_entries[]={
#if MF_BRUCE_RUNTIME
        0x02,CAR_TON_ADDR>>16,(CAR_TON_ADDR>>8)&255,CAR_TON_ADDR&255,0x80,0,MF_BRUCE_TON_BYTES>>8,MF_BRUCE_TON_BYTES&255,
        0x12,BRUCE_SFX_SEQ_ADDR>>16,(BRUCE_SFX_SEQ_ADDR>>8)&255,BRUCE_SFX_SEQ_ADDR&255,
        0x80,0,MF_BRUCE_SEQ_BYTES>>8,MF_BRUCE_SEQ_BYTES&255,
#else
        0x02,CAR_TON_ADDR>>16,(CAR_TON_ADDR>>8)&255,CAR_TON_ADDR&255,0x80,0,CAR_TON_BYTES>>8,CAR_TON_BYTES&255,
#endif
#if MF_ARCADE_DEATH_VOCALS
        CHUG_BANK,CHUG_ADDR>>16,(CHUG_ADDR>>8)&255,CHUG_ADDR&255,
        0x80,0,MF_CHUG_BYTES>>8,MF_CHUG_BYTES&255,
        /* Both victory sequences share these descriptors below STAGE.TON.
           Keeping the base below PCM avoids wrapping the SCSP sample address. */
        MF_YOUWIN_TONE_BANK,WIN_TONE_ADDR>>16,(WIN_TONE_ADDR>>8)&255,WIN_TONE_ADDR&255,
        0x80,0,MF_YOUWIN_TONE_BYTES>>8,MF_YOUWIN_TONE_BYTES&255,
#if MF_ARCADE_HYBRID
        BALL_HIT_BANK,BALL_HIT_ADDR>>16,(BALL_HIT_ADDR>>8)&255,BALL_HIT_ADDR&255,
        0x80,0,MF_BALL_HIT_TONE_BYTES>>8,MF_BALL_HIT_TONE_BYTES&255,
        0x10|FINALE_BANK,FINALE_ADDR>>16,(FINALE_ADDR>>8)&255,FINALE_ADDR&255,
        0x80,0,MF_YOUWIN_BYTES>>8,MF_YOUWIN_BYTES&255,
        0x10|MF_DANCE_SEQ_BANK,MF_DANCE_SEQ_ADDR>>16,(MF_DANCE_SEQ_ADDR>>8)&255,MF_DANCE_SEQ_ADDR&255,
        0x80,0,MF_DANCE_SEQ_BYTES>>8,MF_DANCE_SEQ_BYTES&255,
        MF_DANCE_LEAD_BANK,MF_DANCE_LEAD_ADDR>>16,(MF_DANCE_LEAD_ADDR>>8)&255,MF_DANCE_LEAD_ADDR&255,
        0x80,0,MF_DANCE_LEAD_BYTES>>8,MF_DANCE_LEAD_BYTES&255,
        LIFT_BANK,LIFT_ADDR>>16,(LIFT_ADDR>>8)&255,LIFT_ADDR&255,
        0x80,0,LIFT_BYTES>>8,LIFT_BYTES&255,
        SNEAKY_TONE_BANK,SNEAKY_TONE_ADDR>>16,(SNEAKY_TONE_ADDR>>8)&255,SNEAKY_TONE_ADDR&255,
        0x80,0,SNEAKY_TONE_BYTES>>8,SNEAKY_TONE_BYTES&255,
#endif
#endif
        0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff
    };
    char *original_map=map;
#endif
    ready=0;
    music_state=MUSIC_IDLE;
    if(!map || size!=MF_CUSTOM_MAP_BYTES) { if(map) jo_free(map); return 0; }
#if MF_VEHICLE_AMBUSH
    for(int i=0;i<MF_CUSTOM_MAP_BYTES-8;i++)((unsigned char *)extended_map)[i]=(unsigned char)map[i];
    for(unsigned i=0;i<sizeof(car_entries);i++)
        ((unsigned char *)extended_map)[MF_CUSTOM_MAP_BYTES-8+i]=car_entries[i];
    map=(char *)extended_map;
    _Static_assert(2*(MF_CUSTOM_MAP_BYTES-8+sizeof(car_entries))<=sizeof(extended_map),
                   "SND_Init copies the map length in words");
    size=MF_CUSTOM_MAP_BYTES-8+sizeof(car_entries);
    car_sound_triggered=car_sound_playing=car_sound_setup=0;
#endif
    /* Same SND_Init + slInitSound pairing as the compatible SRL SEQ sample.
       Driver/work 0..B000 and standard DSP/transfer reservations stay intact. */
    slSoundOffWait();
    SND_INI_PRG_ADR(init)=(Uint16 *)sddrvstsk;
    SND_INI_PRG_SZ(init)=MF_SOUND_DRIVER_BYTES;
    SND_INI_ARA_ADR(init)=(Uint16 *)map;
    SND_INI_ARA_SZ(init)=size;
    SND_Init(&init);
    SND_ChgMap(0);
    slInitSound((Uint8 *)sddrvstsk,MF_SOUND_DRIVER_BYTES,(Uint8 *)map,size);
    slDMAWait();
    /* Defined, silent DSP memory; this project uses only dry PCM voices. */
    for(p=(volatile unsigned int *)0x25a0c000;p<(volatile unsigned int *)0x25a1c580;++p) *p=0;
#if MF_VEHICLE_AMBUSH
    jo_free(original_map);
#else
    jo_free(map);
#endif
    ok=upload("FX.SEQ",MF_FX_SEQ_BYTES,MF_FX_SEQ_ADDR);
    ok=upload("FX.TON",MF_FX_TON_BYTES,MF_FX_TON_ADDR)&&ok;
    ok=upload("STAGE.SEQ",MF_STAGE_SEQ_BYTES,MF_STAGE_SEQ_ADDR)&&ok;
    ok=upload("STAGE.TON",MF_STAGE_TON_BYTES,MF_STAGE_TON_ADDR)&&ok;
#if MF_VEHICLE_AMBUSH
    ok=upload("CARPASS.TON",CAR_TON_BYTES,CAR_TON_ADDR)&&ok;
#if MF_BRUCE_RUNTIME
    bruce_encounter=bruce_tone_owner=bruce_audio_fault=bruce_stop_guard=bruce_laugh_pending=0;
    bruce_voice=bruce_pending=-1;
    car_safe_at=0;
    ok=bruce_cd_upload("BSFX.SEQ",MF_BRUCE_SEQ_BYTES,BRUCE_SFX_SEQ_ADDR)&&ok;
#endif
#endif
#if MF_ARCADE_DEATH_VOCALS
    int chug_bytes=0;
    char *chug_tone=jo_fs_read_file_in_dir("CHUG.TON","COMBAT",&chug_bytes);
    ok=upload_data(chug_tone,chug_bytes,MF_CHUG_BYTES,CHUG_ADDR)&&ok;
#if MF_ARCADE_HYBRID
    int ball_bytes=0;
    char *ball_tone=jo_fs_read_file_in_dir("BALLHIT.TON","COMBAT",&ball_bytes);
    ok=upload_data(ball_tone,ball_bytes,MF_BALL_HIT_TONE_BYTES,BALL_HIT_ADDR)&&ok;
    int dance_bytes=0;
    char *dance_data=jo_fs_read_file_in_dir("DANCELP.SEQ","COMBAT",&dance_bytes);
    ok=upload_data(dance_data,dance_bytes,MF_DANCE_SEQ_BYTES,MF_DANCE_SEQ_ADDR)&&ok;
    dance_data=jo_fs_read_file_in_dir("DANCELD.TON","COMBAT",&dance_bytes);
    ok=upload_data(dance_data,dance_bytes,MF_DANCE_LEAD_BYTES,MF_DANCE_LEAD_ADDR)&&ok;
#endif
    if(win_score)jo_free(win_score);
    int win_bytes=0;
    win_score=jo_fs_read_file_in_dir("YOUWIN.SEQ","COMBAT",&win_bytes);
    if(win_score && win_bytes!=(int)MF_YOUWIN_BYTES) {
        jo_free(win_score);
        win_score=0;
    }
    ok=win_score && ok;
#if MF_ARCADE_HYBRID
    if(win_score) {
        slDMACopy(win_score,(void *)(0x25a00000u+FINALE_ADDR),MF_YOUWIN_BYTES);
        slDMAWait();
    }
    arcade_sequence=0;
    finale=FINALE_IDLE;
    dance=DANCE_IDLE;
    dance_paused=0;
#endif
    win_state=win_loaded=win_paused=bruce_final_done=arcade_exit_prepared=0;
#endif
    *(volatile unsigned char *)0x25a004e1=0;
    slSoundOnWait();
    slSndFlush();
    slDMAWait();
    /* Use the SDK SND command interface exclusively after initialization. */
    SND_StopDsp();
    SND_SetCdDaLev(0,0);
    SND_SetTlVl(15);
    ready=ok;
    return ready;
}
int mf_music_ready(void) { return ready; }

/* Combat ports 5/6 and world destruction port 3. A confirmed collision wins over
   initiation in the same tick. Stop -> one real VBlank for RR31 -> replacement.
   The guard uses the hardware VBlank clock, not catch-up simulation steps. */
static int combat_port(int actor) {return actor==2?3:5+actor;}
static void combat_update(int player,int events,unsigned int now,unsigned int elapsed)
{
    combat_sound *c=&combat[player];int port=combat_port(player),song=-1;
    if(c->playing && (int)(now-c->ends_at)>=0)c->playing=0;
    c->hit_wait=elapsed>=c->hit_wait?0:c->hit_wait-elapsed;
    if(events&(MF_COMBAT_JAB(player)|MF_COMBAT_BAT(player)|MF_COMBAT_HURT(player)))c->hit_wait=0;
    if(player==2 && (events&(MF_WORLD_IMPACT|MF_BRUCE_SFX_LAND))) {
        song=2;
    }else if(player==2 && (events&MF_VEHICLE_WARNING)){
        song=7;
    }else if(events&MF_COMBAT_CONNECT(player)) {
        song=6;c->hit_wait=4; /* Lethal results always take precedence. */
    }else if((events&MF_COMBAT_NONKILL(player)) && !c->hit_wait) {
        song=(events&MF_COMBAT_HEAVY_HIT(player))?6:0;c->hit_wait=4;
    }else if(events&(MF_COMBAT_BAT(player)|MF_COMBAT_JAB(player)))song=5;
    if(player<2 && song<0 && (events&MF_COMBAT_DESTROY(player))) {
        c->pending=-1;if(c->playing)c->stopping=1;
    }
    if(song>=0) {
        c->pending=song;
        if(c->playing && !c->stopping)c->stopping=1;
    }
    if(c->stopping==1) {
        if(SND_StopSeq(port)!=SND_RET_SET)return;
        c->playing=0;c->stopping=2;c->stopped_at=now;
        return;
    }
    if(c->stopping==2) {
        if(now==c->stopped_at)return;
        c->stopping=0;
    }
    if(c->pending>=0 && SND_SetSeqVl(port,MF_SFX_VOLUME,0)==SND_RET_SET &&
       SND_StartSeq(port,0,c->pending,MF_SFX_PRIORITY)==SND_RET_SET) {
        c->ends_at=now+custom_ticks[c->pending];c->playing=1;c->pending=-1;
    }
}
static int start_music(int song)
{
    return SND_SetSeqVl(0,MF_MUSIC_VOLUME,0)==SND_RET_SET &&
           SND_StartSeq(0,1,song,MF_MUSIC_PRIORITY)==SND_RET_SET;
}

#if MF_MEGA_ARCADE

#if MF_ARCADE_HYBRID
enum { ROOF_SCORE=4, JET_CHANNEL=10, JET_NOTE=61 };
static unsigned char jet_phase,jet_escape;
#endif
static unsigned music_stop_tick;
#if MF_ARCADE_DEATH_VOCALS
void mf_music_enemy_defeats(unsigned requests)
{
    if (ready && arcade_sequence) vocal_enqueue(requests);
}
#endif
typedef char arcade_sequence_fits[MF_ARCADE_SEQ_BYTES<=MF_STAGE_SEQ_BYTES?1:-1];

#if MF_ARCADE_DEATH_VOCALS
static int arcade_tone_ready(unsigned now)
{
    if(mf_music_protected())return 0;
    car_sound_update(0,0,0);
    if(car_sound_playing || (int)(now-car_safe_at)<0)return 0;
    return bruce_tone_owner!=1 || bruce_release_bank(now);
}
#endif

#if MF_ARCADE_DEATH_VOCALS
static void upload_win_tone(void)
{
    slDMACopy(win_score+MF_YOUWIN_TONE_OFFSET,
              (void *)(0x25a00000u+WIN_TONE_ADDR),MF_YOUWIN_TONE_BYTES);
    slDMAWait();
}
#endif

int mf_music_set_arcade(int interior)
{
    int ok;
    if(!ready)return 0;
#if MF_ARCADE_DEATH_VOCALS
    if(arcade_sequence==interior && !win_loaded)return 1;
    if(interior ? !win_score || !mf_music_arcade_stopped(audio_tick) : !arcade_exit_prepared)return 0;
    /* Validate both CD reads before touching either SCSP region. All upload
       addresses and lengths below are fixed/aligned and the DMAs are joined. */
    int seq_bytes=0,tone_bytes=0;
    unsigned seq_size=interior?MF_ARCADE_SEQ_BYTES:MF_STAGE_SEQ_BYTES;
    unsigned tone_size=interior?MF_DEATH_VOCAL_BYTES:CAR_TON_BYTES;
    const char *name="ARCADE.SEQ", *voices="DEATHVOX.TON";
#if MF_ARCADE_HYBRID
    if(interior==STAIR_SCORE){
        name="SNEAKY.SEQ";
        seq_size=SNEAKY_BYTES;
    }
#endif
    int combat_file=interior;
#if MF_ARCADE_HYBRID
    /* Death vocals occupy only the start of Bruce's retired tone lease.
       Keep bank 6 intact for Hank and load the lift into its own tail. */
    if(interior==CASINO_SCORE){
        int bytes=0;
        char *fx=jo_fs_read_file_in_dir("LIFT.TON","COMBAT",&bytes);
        if(!upload_data(fx,bytes,LIFT_BYTES,LIFT_ADDR))return 0;
    }
    /* Level 1 song zero occupies the entire sequence region, including
       the victory patch overlay. Keep the separate interior vocal bank. */
    if(interior==CASINO_SCORE){
        voices="CASVOX.TON";
        tone_size=MF_CASINO_VOCAL_BYTES;
        combat_file=0;
        seq_size=MF_STAGE_SEQ_BYTES;
    }
#endif
    char *score=combat_file?jo_fs_read_file_in_dir(name,"COMBAT",&seq_bytes):
                        jo_fs_read_file("STAGE.SEQ",&seq_bytes);
#if MF_ARCADE_HYBRID
    /* Arcade and stairs share vocals. Casino swaps bank 2 at blackout. */
    if(interior && interior!=CASINO_SCORE && arcade_sequence && arcade_sequence!=CASINO_SCORE && arcade_sequence!=ROOF_SCORE && !win_loaded) {
        if(!upload_data(score,seq_bytes,seq_size,MF_STAGE_SEQ_ADDR))return 0;
        arcade_sequence=interior;
        return 1;
    }
#endif
    char *tone=interior?jo_fs_read_file_in_dir(voices,"COMBAT",&tone_bytes):
                       jo_fs_read_file("CARPASS.TON",&tone_bytes);
    if(!score || !tone || seq_bytes!=(int)seq_size || tone_bytes!=(int)tone_size) {
        if(score)jo_free(score);
        if(tone)jo_free(tone);
        return 0;
    }
    ok=upload_data(score,seq_bytes,seq_size,MF_STAGE_SEQ_ADDR);
    ok=upload_data(tone,tone_bytes,tone_size,CAR_TON_ADDR)&&ok;
    if(ok) {
        if(combat_file)upload_win_tone();
        bruce_tone_owner=interior?TONE_ARCADE:0;
        bruce_encounter=0;
        arcade_exit_prepared=0;
    }
#else
    if(arcade_sequence==interior)return 1;
    if(interior) {
        if(GFS_NameToId((Sint8 *)"COMBAT")<0)return 0;
        jo_fs_cd("COMBAT");
        ok=upload("ARCADE.SEQ",MF_ARCADE_SEQ_BYTES,MF_STAGE_SEQ_ADDR);
        jo_fs_cd(JO_PARENT_DIR);
    }else ok=upload("STAGE.SEQ",MF_STAGE_SEQ_BYTES,MF_STAGE_SEQ_ADDR);
#endif
    if(ok) {
        arcade_sequence=interior;
#if MF_ARCADE_DEATH_VOCALS
        win_loaded=0;
        win_state=WIN_IDLE;
#if MF_ARCADE_HYBRID
        finale=FINALE_IDLE;
        dance=DANCE_IDLE;
        dance_paused=0;
#endif
#endif
    }
    return ok;
}

int mf_music_arcade_stopped(unsigned now)
{
    SndSeqStat status;
    if(!ready || music_state!=MUSIC_IDLE || now==music_stop_tick)return 0;
    SND_GetSeqStat(&status,0);
    return SND_SEQ_STAT_MODE(status)==SND_MD_STOP
#if MF_ARCADE_DEATH_VOCALS
        && arcade_tone_ready(now)
#endif
        ;
}

int mf_music_start_arcade(void)
{
    if(music_state==MUSIC_ARCADE)return 1;
    if(!arcade_sequence || music_state!=MUSIC_IDLE)return 0;
#if MF_ARCADE_HYBRID
    if(arcade_sequence==STAIR_SCORE){
        if(SND_SetSeqVl(0,SNEAKY_VOLUME,0)!=SND_RET_SET ||
           SND_StartSeq(0,1,0,MF_MUSIC_PRIORITY)!=SND_RET_SET)return 0;
    }else
#endif
    if(!start_music(0))return 0;
#if MF_ARCADE_DEATH_VOCALS
    arcade_exit_prepared=0;
#endif
    music_state=MUSIC_ARCADE;
    return 1;
}
#endif

#if MF_ARCADE_DEATH_VOCALS
/* The music port is stopped before replacing only its sequence region.
   STAGE.TON remains resident, including the shared guitar voice. */
static void win_service(unsigned now,unsigned elapsed,int paused,int protected)
{
    SndSeqStat status;
    if(win_state==WIN_STOP_BOSS) {
        if(SND_StopSeq(0)!=SND_RET_SET)return;
        win_at=now;
        win_state=WIN_WAIT_VOCAL;
    }
    SND_GetSeqStat(&status,0);
    int mode=SND_SEQ_STAT_MODE(status);
    if(win_state==WIN_WAIT_VOCAL) {
        if(paused || protected || !bruce_final_done || now-win_at<3 ||
           mode!=SND_MD_STOP || bruce_laugh_pending || !bruce_release_bank(now))return;
        if(!win_loaded) {
            if(!win_score)return;
            slDMACopy(win_score,(void *)((volatile unsigned char *)0x25a00000+MF_STAGE_SEQ_ADDR),
                      MF_YOUWIN_BYTES);
            slDMAWait();
            upload_win_tone();
            win_loaded=1;
        }
        win_at=now;
        win_state=WIN_QUIET;
    } else if(win_state==WIN_QUIET) {
        if(paused) { win_at+=elapsed; return; }
        if(now-win_at<WIN_QUIET_VBLANKS ||
           SND_SetSeqVl(0,MF_YOUWIN_VOLUME,0)!=SND_RET_SET ||
           SND_StartSeq(0,1,0,MF_MUSIC_PRIORITY)!=SND_RET_SET)return;
        win_at=now;
        win_seen=win_paused=0;
        win_state=WIN_PLAY;
    } else if(win_state==WIN_PLAY) {
        if(paused || win_paused)win_at+=elapsed;
        if(paused!=win_paused) {
            if((paused?SND_PauseSeq(0):SND_ContSeq(0))!=SND_RET_SET)return;
            win_paused=paused;
            return;
        }
        if(paused)return;
        if(mode!=SND_MD_STOP) {
            win_seen=1;
            return;
        }
        if(now-win_at>=MF_YOUWIN_TICKS+(win_seen?0:6u))win_state=WIN_DONE;
    }
}

#if MF_ARCADE_HYBRID
/* The casino tone lease stays intact. Stop every port at black and keep
   the normal stage and casino restart paths disarmed until section reset. */
int mf_music_roof_silence(unsigned now)
{
    if(music_state==MUSIC_ROOF && dance==DANCE_IDLE && !jet_phase)return 1;
    if(!mf_music_section_reset(now,0))return 0;
    music_state=MUSIC_ROOF;
    arcade_sequence=ROOF_SCORE;
    bruce_tone_owner=TONE_ARCADE;
    return 1;
}

void mf_music_jet_install(void *tone)
{
    _Static_assert(MF_JET_BYTES<=MF_BRUCE_TON_BYTES,"roof bank 2 lease");
    slDMACopy(tone,(void *)(0x25a00000u+CAR_TON_ADDR),MF_JET_BYTES);
    slDMAWait();
}

/* Direct MIDI on the retired interior vocal port. Retry rejected commands
   without replaying accepted note-ons. */
static void jet_sound(int on)
{
    if(!on){
        if(jet_phase!=4 || vocal_midi(JET_CHANNEL,0,JET_NOTE,0))jet_phase=0;
        return;
    }
    if(!jet_phase && SND_SetSeqVl(7,jet_escape?127:80,0)==SND_RET_SET)jet_phase=1;
    if(jet_phase==1 && vocal_midi(JET_CHANNEL,3,32,DEATH_VOCAL_BANK))jet_phase=2;
    if(jet_phase==2 && vocal_midi(JET_CHANNEL,4,3,0))jet_phase=3;
    if(jet_phase==3 && vocal_midi(JET_CHANNEL,1,JET_NOTE,127))jet_phase=4;
}

void mf_music_brion(int alive,int powered)
{
    if(!ready || music_state!=MUSIC_ROOF)return;
    if(!alive){
        if(dance!=DANCE_PLAY || SND_StopSeq(0)==SND_RET_SET)dance=DANCE_IDLE;
    }else if(dance==DANCE_IDLE)dance=DANCE_START;
    jet_escape=!alive && powered;
    jet_sound(powered);
}

void mf_music_beach_intro(void)
{
    if(ready && arcade_sequence && music_state==MUSIC_ARCADE &&
       dance==DANCE_IDLE && finale==FINALE_IDLE)
        dance=DANCE_STOP_ARCADE;
}

static __attribute__((noinline,optimize("Os"))) void dance_service(int paused)
{
    if(!paused && dance==DANCE_STOP_ARCADE && SND_StopSeq(0)==SND_RET_SET)
        dance=DANCE_START;
    /* Driver commands are consumed in queue order. A rejected start retries
       without issuing another stop or retriggering an accepted song. */
    if(!paused && dance==DANCE_START &&
       SND_StartSeq(0,MF_DANCE_SEQ_BANK,0,MF_MUSIC_PRIORITY)==SND_RET_SET)
        dance=DANCE_PLAY;
    if(dance==DANCE_PLAY && paused!=dance_paused &&
       (paused?SND_PauseSeq(0):SND_ContSeq(0))==SND_RET_SET)
        dance_paused=paused;
}

void mf_music_beach_finale(void)
{
    if(ready && arcade_sequence && music_state==MUSIC_ARCADE && finale==FINALE_IDLE)
        finale=FINALE_STOP;
}

int mf_music_beach_finale_hold(void)
{
    return finale>FINALE_IDLE && finale<FINALE_DONE;
}

static __attribute__((noinline,optimize("Os"))) void finale_service(unsigned now,unsigned elapsed,int paused)
{
    SndSeqStat status;
    if(finale==FINALE_STOP && !paused && SND_StopSeq(0)==SND_RET_SET) {
        dance=DANCE_IDLE;
        dance_paused=0;
        finale_at=now;
        finale=FINALE_START;
    }
    if(finale==FINALE_START && !paused && now!=finale_at) {
        SND_GetSeqStat(&status,0);
        if(SND_SEQ_STAT_MODE(status)!=SND_MD_STOP)return;
        SND_GetSeqStat(&status,FINALE_PORT);
        if(SND_SEQ_STAT_MODE(status)!=SND_MD_STOP)return;
        if(SND_SetSeqVl(FINALE_PORT,MF_YOUWIN_VOLUME,0)!=SND_RET_SET ||
           SND_StartSeq(FINALE_PORT,FINALE_BANK,0,MF_MUSIC_PRIORITY)!=SND_RET_SET)return;
        finale=FINALE_PLAY;
        finale_at=now;
        finale_paused=0;
    } else if(finale==FINALE_PLAY) {
        if(paused || finale_paused)finale_at+=elapsed;
        if(paused!=finale_paused) {
            if((paused?SND_PauseSeq(FINALE_PORT):SND_ContSeq(FINALE_PORT))==SND_RET_SET)
                finale_paused=paused;
            return;
        }
        if(paused || now-finale_at<MF_YOUWIN_TICKS)return;
        SND_GetSeqStat(&status,FINALE_PORT);
        if(SND_SEQ_STAT_MODE(status)==SND_MD_STOP)finale=FINALE_RESUME;
    }
    if(finale==FINALE_RESUME && !paused && start_music(0))
        finale=FINALE_DONE;
}

void mf_music_lift(void)
{
    if(ready && arcade_sequence==CASINO_SCORE)lift_pending=1;
}

void mf_music_beach_hits(unsigned count)
{
    if(ready && arcade_sequence && count)
        ball_pending=count>6u-ball_pending?6:ball_pending+count;
}

/* Only the ball's own voices can be retired to service a burst. The existing
   vocal/chug dispatcher gets the first opportunity to submit MIDI commands. */
static __attribute__((noinline,optimize("Os"))) int beach_contact_service(unsigned now,int allow)
{
    int oldest=-1, stopped=1;
    if(!allow)lift_pending=ball_pending=0;
    for(int i=0;i<BALL_HIT_VOICES;i++) {
        unsigned channel=BALL_HIT_FIRST_CHANNEL+i;
        unsigned phase=ball_voice[i].phase;
        if(phase==VOCAL_PLAY) {
            if(!allow || (int)(now-ball_voice[i].until)>=0) {
                if(vocal_midi(channel,0,DEATH_VOCAL_NOTE,0)) {
                    ball_voice[i].phase=VOCAL_RELEASE;
                    ball_voice[i].until=now+DEATH_VOCAL_RELEASE_GUARD;
                }
            }else if(oldest<0 || (int)(ball_voice[i].until-ball_voice[oldest].until)<0)
                oldest=i;
            stopped=0;
            continue;
        }
        if(phase==VOCAL_RELEASE && (int)(now-ball_voice[i].until)<0) {
            stopped=0;
            continue;
        }
        if(!allow) { ball_voice[i].phase=VOCAL_FREE; continue; }
        if(phase==VOCAL_RELEASE)phase=ball_voice[i].phase=VOCAL_FREE;
        if(phase==VOCAL_FREE && (lift_pending || ball_pending)) {
            ball_voice[i].bank=lift_pending?LIFT_BANK:BALL_HIT_BANK;
            if(lift_pending)lift_pending=0;
            else --ball_pending;
            phase=ball_voice[i].phase=VOCAL_BANK;
        }
        if(phase==VOCAL_FREE)continue;
        if(!vocal_volume_ready) {
            if(SND_SetSeqVl(DEATH_VOCAL_PORT,DEATH_VOCAL_VOLUME,0)!=SND_RET_SET)return 0;
            vocal_volume_ready=1;
        }
        if(phase==VOCAL_BANK && vocal_midi(channel,3,32,ball_voice[i].bank))
            phase=ball_voice[i].phase=VOCAL_PROGRAM;
        if(phase==VOCAL_PROGRAM && vocal_midi(channel,4,0,0))
            phase=ball_voice[i].phase=VOCAL_START;
        if(phase==VOCAL_START && vocal_midi(channel,1,DEATH_VOCAL_NOTE,110)) {
            ball_voice[i].phase=VOCAL_PLAY;
            ball_voice[i].until=now+MF_BALL_HIT_TICKS;
        }
    }
    if(allow && (lift_pending || ball_pending) && oldest>=0) {
        for(int i=0;i<BALL_HIT_VOICES;i++)if(ball_voice[i].phase!=VOCAL_PLAY)return stopped;
        if(vocal_midi(BALL_HIT_FIRST_CHANNEL+oldest,0,DEATH_VOCAL_NOTE,0)) {
            ball_voice[oldest].phase=VOCAL_RELEASE;
            ball_voice[oldest].until=now+DEATH_VOCAL_RELEASE_GUARD;
        }
    }
    return stopped;
}
#endif

/* Two direct MIDI channels on the existing dry-SFX control, outside the
   three enemy vocal channels. Natural PCM end drives the release guard. */
static int chug_service(unsigned now,int allow)
{
    int stopped=1;
    if(!allow)chug_pending=0;
    for(unsigned i=0;i<2;i++) {
        unsigned channel=DEATH_VOCAL_CHANNELS+i;
        if(chug[i].phase==VOCAL_PLAY) {
            if((int)(now-chug[i].end)>=0 && vocal_midi(channel,0,DEATH_VOCAL_NOTE,0)) {
                chug[i].phase=VOCAL_RELEASE;
                chug[i].end=now+DEATH_VOCAL_RELEASE_GUARD;
            }
            stopped=0;
            continue;
        }
        if(chug[i].phase==VOCAL_RELEASE && (int)(now-chug[i].end)<0) {
            stopped=0;
            continue;
        }
        if(!allow) { chug[i].phase=VOCAL_FREE; continue; }
        if(chug[i].phase==VOCAL_RELEASE)chug[i].phase=VOCAL_FREE;
        if(chug[i].phase==VOCAL_FREE && chug_pending) {
            --chug_pending;
            chug[i].phase=VOCAL_BANK;
        }
        if(chug[i].phase==VOCAL_FREE)continue;
        if(!vocal_volume_ready) {
            if(SND_SetSeqVl(DEATH_VOCAL_PORT,DEATH_VOCAL_VOLUME,0)!=SND_RET_SET)return 0;
            vocal_volume_ready=1;
        }
        if(chug[i].phase==VOCAL_BANK && vocal_midi(channel,3,32,CHUG_BANK))
            chug[i].phase=VOCAL_PROGRAM;
        if(chug[i].phase==VOCAL_PROGRAM && vocal_midi(channel,4,0,0))
            chug[i].phase=VOCAL_START;
        if(chug[i].phase==VOCAL_START && vocal_midi(channel,1,DEATH_VOCAL_NOTE,127)) {
            chug[i].phase=VOCAL_PLAY;
            chug[i].end=now+MF_CHUG_TICKS;
        }
    }
    return stopped;
}
#endif

static void update_music(int started,int events)
{
    /* Player respawn keeps the current encounter. A new stage starts idle. */
    if(!started) {
        if(music_state!=MUSIC_IDLE && SND_StopSeq(0)==SND_RET_SET) {
            music_state=MUSIC_IDLE;
#if MF_MEGA_ARCADE
            music_stop_tick=audio_tick;
#endif
        }
        return;
    }
#if MF_LEVEL1_PROGRESSION && !MF_ARCADE_DEATH_VOCALS
    if((events&MF_BRUCE_VICTORY_MUSIC) && music_state<MUSIC_STOPPING_VICTORY)
        music_state=MUSIC_STOPPING_VICTORY;
    if(music_state==MUSIC_STOPPING_VICTORY && SND_StopSeq(0)==SND_RET_SET)
        music_state=MUSIC_STARTING_VICTORY;
    if(music_state==MUSIC_STARTING_VICTORY &&
       (MF_VICTORY_MUSIC_SONG<0 || start_music(MF_VICTORY_MUSIC_SONG)))
        music_state=MUSIC_VICTORY;
#endif
    if((music_state==MUSIC_IDLE || music_state==MUSIC_STREET) &&
       (events&MF_BRUCE_ENTRANCE_JUMP))
        music_state=MUSIC_STOPPING;
    if(music_state==MUSIC_IDLE && start_music(0))music_state=MUSIC_STREET;
    /* The native queue consumes the stop and start in submission order.
       Retry rejected commands without submitting a second accepted stop. */
    if(music_state==MUSIC_STOPPING && SND_StopSeq(0)==SND_RET_SET)
        music_state=MUSIC_STARTING_BRUCE;
    if(music_state==MUSIC_STARTING_BRUCE && start_music(1))
        music_state=MUSIC_BRUCE;
}

#if MF_DEV_MODE || MF_ARCADE_HYBRID
/* The scene loader owns audio until all accepted stops have reached the
   driver. Keep tone ownership and the vehicle sample's reuse deadline. */
int mf_music_section_reset(unsigned now, int post_bruce)
{
    static unsigned stopped, stopped_at;
    unsigned port;
    if (!ready) return 1;
#if MF_ARCADE_DEATH_VOCALS
    if((win_state==WIN_STOP_BOSS || win_state==WIN_WAIT_VOCAL) && !bruce_final_done) {
        bruce_audio_update(0,now,0,0);
        if(!bruce_final_done)return 0;
    }
#endif

    car_sound_update(0, 0, 0);
    if (car_sound_playing) return 0;
#if MF_ARCADE_DEATH_VOCALS
    if (!vocal_reset()) return 0;
#if MF_ARCADE_HYBRID
    jet_sound(0);
    if(jet_phase || !beach_contact_service(now,0))return 0;
#endif
    for(unsigned i=0;i<2;i++) {
        if(chug[i].phase==VOCAL_PLAY && !vocal_midi(DEATH_VOCAL_CHANNELS+i,0,DEATH_VOCAL_NOTE,0))
            return 0;
        chug[i].phase=VOCAL_FREE;
    }
    chug_pending=0;
#endif
    for (port = 0; port < 8; ++port) {
        if (stopped & (1u << port)) continue;
        if (SND_StopSeq(port) != SND_RET_SET) return 0;
        stopped |= 1u << port;
        stopped_at = now;
    }
    if (now - stopped_at < 3) return 0;
    for (port = 0; port < 8; ++port) {
        SndSeqStat status;
        SND_GetSeqStat(&status, port);
        if (SND_SEQ_STAT_MODE(status) != SND_MD_STOP) return 0;
    }

#if MF_ARCADE_DEATH_VOCALS
    if(win_loaded && !upload("STAGE.SEQ",MF_STAGE_SEQ_BYTES,MF_STAGE_SEQ_ADDR))return 0;
    arcade_exit_prepared=1;
#if MF_ARCADE_HYBRID
    finale=FINALE_IDLE;
    dance=DANCE_IDLE;
    dance_paused=0;
#endif
    win_state=WIN_IDLE;
    win_loaded=win_paused=bruce_final_done=0;
#endif
    music_state = post_bruce ? MUSIC_STARTING_BRUCE : MUSIC_IDLE;
    audio_tick = now;
    pause_mask = paused_state = torch_playing = hiss_guard = 0;
    pause_target = -1;
    for (port = 0; port < 3; ++port) {
        combat[port] = (combat_sound){.pending = -1};
        sfx_wait[port] = 0;
    }
    death_pending = death_prepared = death_active = death_seen = death_retiring = 0;
    bruce_voice = bruce_pending = -1;
    bruce_seen = bruce_stop_guard = bruce_laugh_pending = bruce_laugh_played = 0;
    bruce_overlap = BRUCE_OVERLAP_IDLE;
    stopped = 0;
    return 1;
}
#endif

#if MF_ARCADE_HYBRID
/* Both entry paths poll at black. Never reissue an accepted reset while
   waiting for the tone lease or retrying a rejected StartSeq. */
int mf_music_interior(unsigned now,int casino)
{
    static int drained;
    if(!ready)return -1;
    if(!drained){
        if(!mf_music_section_reset(now,0))return 0;
        drained=1;
    }
    mf_music_update(0,0,0,now);
    if(!mf_music_arcade_stopped(now))return 0;
    if(!mf_music_set_arcade(casino?CASINO_SCORE:STAIR_SCORE)){
        drained=0;
        return -1;
    }
    if(!mf_music_start_arcade())return 0;
    drained=0;
    return 1;
}
#endif

void mf_music_update(int started,int paused,int events,unsigned int now)
{
    int i,protected,music_events=events;unsigned int elapsed=now-audio_tick;audio_tick=now;
    if(!ready)return;
#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
    protected=bruce_legacy_death_update(events,now);
#if MF_ARCADE_DEATH_VOCALS
    if(protected)vocal_volume_ready=0; /* Legacy death owns the port gain. */
#endif
    bruce_audio_update(events,now,protected,paused);
#else
    protected=death_update(events,now);
#endif
#if MF_VEHICLE_AMBUSH
    int vehicle_pass=started && (events&MF_VEHICLE_PASS);
#if MF_BRUCE_RUNTIME
    if(bruce_tone_owner!=0)vehicle_pass=0;
#endif
    car_sound_update(vehicle_pass,vehicle_pass && !paused && !protected && !(events&(MF_WORLD_IMPACT|MF_BRUCE_SFX_LAND)),
                     started && paused);
#endif
#if MF_ARCADE_HYBRID
    if(!started || paused || (protected && !jet_escape))jet_sound(0);
    if(!started || paused || protected || !arcade_sequence)beach_contact_service(now,0);
#endif
    if(protected)events&=MF_TORCH_HISS;
    if(paused || paused_state)for(i=0;i<3;i++)if(combat[i].playing)combat[i].ends_at+=elapsed;
    if(torch_playing && (!started || paused || !(events&MF_TORCH_HISS))) {
        if(SND_StopSeq(4)==SND_RET_SET){torch_playing=0;hiss_guard=1;hiss_stopped_at=now;}
    }
    if(!started) {
        update_music(0,0);
        for(i=0;i<3;i++) {
            combat[i].pending=-1;
            if(combat[i].playing && SND_StopSeq(combat_port(i))==SND_RET_SET)combat[i].playing=0;
        }
        return;
    }
#if MF_ARCADE_DEATH_VOCALS
    if((music_events&MF_BRUCE_SFX_DEATH) && win_state==WIN_IDLE) {
        win_state=WIN_STOP_BOSS;
        music_state=MUSIC_VICTORY;
    }
    if(win_state!=WIN_IDLE && win_state!=WIN_DONE)win_service(now,elapsed,paused,protected);
    chug_service(now,!paused && !protected && !bruce_encounter && win_state==WIN_IDLE);
#endif
    if(!paused)update_music(1,music_events);
#if MF_ARCADE_HYBRID
    /* Song zero loops to tick zero. Some drivers stop at its end marker.
       Arm only after PLAY so delayed command acceptance cannot double-start.
       Loader-owned stops return above or run outside gameplay updates. */
    if(arcade_sequence==CASINO_SCORE){
        SndSeqStat status;
        SND_GetSeqStat(&status,0);
        int mode=SND_SEQ_STAT_MODE(status);
        if(mode==SND_MD_PLAY && music_state==MUSIC_ARCADE)
            music_state=MUSIC_CASINO_PLAYING;
        else if(!paused && mode==SND_MD_STOP && music_state==MUSIC_CASINO_PLAYING && start_music(0))
            music_state=MUSIC_ARCADE;
    }
    if(mf_music_beach_finale_hold())finale_service(now,elapsed,paused);
    else if(dance!=DANCE_IDLE)dance_service(paused);
#endif
    /* Dance and victory have dedicated control-0 transports. The ordinary
       score shares the acknowledged pause mask with the sound effects. */
    if(paused!=paused_state || pause_target>=0) {
        if(pause_target!=paused){pause_target=paused;pause_mask=0;}
        for(i=0;i<7;i++)if(i!=4 && !(pause_mask&(1u<<i))) {
#if MF_ARCADE_HYBRID
            if(!i && (dance!=DANCE_IDLE || win_state!=WIN_IDLE ||
                      mf_music_beach_finale_hold() || music_state==MUSIC_ROOF)){
                pause_mask|=1;
                continue;
            }
            if(i==FINALE_PORT && mf_music_beach_finale_hold()){
                pause_mask|=1u<<i;
                continue;
            }
#endif
#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
            if(i==BRUCE_OVERLAP_PORT && bruce_overlap!=BRUCE_OVERLAP_IDLE){
                pause_mask|=1u<<i;
                continue;
            }
#endif
            if((paused?SND_PauseSeq(i):SND_ContSeq(i))==SND_RET_SET)pause_mask|=1u<<i;
        }
        if(pause_mask!=0x6f)return;
        paused_state=paused;pause_mask=0;pause_target=-1;
        /* A collision awaiting a replacement must not become a stale hit on resume. */
        if(paused)for(i=0;i<3;i++)combat[i].pending=-1;
    }
    if(paused) {
#if MF_ARCADE_DEATH_VOCALS
        if (arcade_sequence) vocal_service(now,0,1);
#endif
        return;
    }
    for(i=0;i<3;i++)sfx_wait[i]=elapsed>=sfx_wait[i]?0:sfx_wait[i]-elapsed;
    if(protected) {
        for(i=0;i<3;i++) {
            combat[i].hit_wait=elapsed>=combat[i].hit_wait?0:combat[i].hit_wait-elapsed;
            if(combat[i].playing && (int)(now-combat[i].ends_at)>=0)combat[i].playing=0;
        }
        return; /* Requests are discarded, never queued for a later burst. */
    }
    /* Shared ignition/hiss and original jump retain their sounds.
       No ignition cooldown bypass: at most one retirement tail per legacy port. */
    if(hiss_guard && now-hiss_stopped_at>=3)hiss_guard=0;
    if((events&MF_TORCH_HISS) && !torch_playing && !hiss_guard) {
        if(SND_SetSeqVl(4,MF_SFX_VOLUME,0)==SND_RET_SET &&
           SND_StartSeq(4,0,4,MF_SFX_PRIORITY)==SND_RET_SET)torch_playing=1;
    }
    for(i=0;i<2;i++)if(((i==0 && (events&MF_TORCH_IGNITE)) ||
       (i==1 && (events&MF_JUMP_SOUND))) && !sfx_wait[i]) {
        int port=i+1;
        if(SND_StopSeq(port)!=SND_RET_SET)continue;
        if(SND_SetSeqVl(port,MF_SFX_VOLUME,0)!=SND_RET_SET)continue;
        if(SND_StartSeq(port,0,i==0?3:i,MF_SFX_PRIORITY)==SND_RET_SET)sfx_wait[i]=retrigger_ticks[i];
    }
    for(i=0;i<3;i++){
#if MF_ARCADE_HYBRID
        if(i==2 && mf_music_beach_finale_hold())continue;
#endif
#if MF_VEHICLE_AMBUSH
        if(i==2 && (car_sound_playing
#if MF_BRUCE_RUNTIME
                   || bruce_overlap!=BRUCE_OVERLAP_IDLE
#endif
                   ))continue;
#endif
        combat_update(i,i==2?(int)(events&(MF_WORLD_IMPACT|MF_BRUCE_SFX_LAND|MF_VEHICLE_WARNING)):events,now,elapsed);
    }
#if MF_ARCADE_DEATH_VOCALS
    if (arcade_sequence)
        vocal_service(now,(combat[0].pending==6)|((combat[1].pending==6)<<1),0);
#if MF_ARCADE_HYBRID
    if(arcade_sequence)beach_contact_service(now,1);
#endif
#endif
}
