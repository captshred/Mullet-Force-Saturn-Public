#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define MF_BRUCE_RUNTIME 1
#define MF_VEHICLE_AMBUSH 1
#define MF_DEV_MODE 1
#if MF_ARCADE_DEATH_VOCALS
#define MF_MEGA_ARCADE 1
#define MF_LEVEL1_PROGRESSION 1
typedef signed char Sint8;
int GFS_NameToId(Sint8 *);
void jo_fs_cd(const char *);
#define JO_PARENT_DIR ".."
#endif
char *jo_fs_read_file_in_dir(const char *,const char *,int *);
int SND_CtrlDirMidi(int,int,int,int,int,int);
#include "../src/music.c"

static int modes[8],starts,stops,last_song,last_priority,uploads,fail_start,fail_stop;
static int laugh_stops, overlap_starts, combat_starts;
#if MF_ARCADE_DEATH_VOCALS
static int win_starts, win_uploads, win_tone_uploads, chug_starts, chug_offs, reject_chug;
#if MF_ARCADE_HYBRID
static int stair_uploads, stair_starts, casino_starts, casino_tone_uploads, stage_uploads;
#endif
static int fail_vocal_read, arcade_seq_uploads, arcade_tone_uploads;
#endif

void SND_GetSeqStat(SndSeqStat *status,int port)
{
    status->mode=modes[port];
}

int SND_SetSeqVl(int port,int volume,int fade)
{
    assert(port>=0 && port<8 && volume>=0 && !fade);
#if MF_ARCADE_HYBRID
    if(!port && arcade_sequence==CASINO_SCORE)assert(volume==MF_MUSIC_VOLUME);
    if(!port && arcade_sequence==STAIR_SCORE)assert(volume==SNEAKY_VOLUME);
#endif
    return SND_RET_SET;
}

int SND_StartSeq(int port,int bank,int song,int priority)
{
    assert(port>=0 && port<8 && bank>=0 && bank<=2);
    if(fail_start)return 1;
    last_song=song;
    last_priority=priority;
    modes[port]=SND_MD_PLAY;
    if(port==BRUCE_OVERLAP_PORT && bank==2)++overlap_starts;
    if(port==5 && bank==0)++combat_starts;
#if MF_ARCADE_DEATH_VOCALS
#if MF_ARCADE_HYBRID
    if(!port && arcade_sequence==CASINO_SCORE) {
        assert(bank==1 && !song && priority==MF_MUSIC_PRIORITY);
        ++casino_starts;
    }
    if(!port && arcade_sequence==STAIR_SCORE) {
        assert(bank==1 && !song && priority==MF_MUSIC_PRIORITY);
        ++stair_starts;
    }
#endif
    if(!port && bank==1 && song==0 && win_loaded)++win_starts;
#endif
    ++starts;
    return SND_RET_SET;
}

int SND_StopSeq(int port)
{
    if(fail_stop)return 1;
    if(port==BRUCE_SFX_PORT && bruce_voice==BRUCE_LAUGH_SONG)++laugh_stops;
    modes[port]=SND_MD_STOP;
    ++stops;
    return SND_RET_SET;
}

#if MF_ARCADE_HYBRID
static int lift_notes;
#endif
int SND_CtrlDirMidi(int port,int priority,int command,int channel,int note,int velocity)
{
#if MF_ARCADE_DEATH_VOCALS
    if(port==DEATH_VOCAL_PORT) {
        assert(!priority && channel>=DEATH_VOCAL_CHANNELS);
#if MF_ARCADE_HYBRID
        if(channel>=BALL_HIT_FIRST_CHANNEL){
            if(command==1){assert(note==60 && velocity==110);++lift_notes;}
            return SND_RET_SET;
        }
#endif
        if(command==1) {
            assert(note==60 && velocity==127);
            if(reject_chug)return 1;
            ++chug_starts;
        }
        if(command==0)++chug_offs;
        return SND_RET_SET;
    }
#endif
    assert(port==3 && !priority && !command && channel==15 && note==61 && !velocity);
    return SND_RET_SET;
}

char *jo_fs_read_file(const char *name,int *length)
{
#if MF_ARCADE_DEATH_VOCALS
    if(name[0]=='S') { *length=MF_STAGE_SEQ_BYTES; return malloc(*length); }
#endif
    assert(name[0]=='C');
    *length=CAR_TON_BYTES;
    return malloc(*length);
}

char *jo_fs_read_file_in_dir(const char *name,const char *dir,int *length)
{
#if MF_ARCADE_DEATH_VOCALS
    if(dir[0]=='C') {
        if(name[0]=='D' && fail_vocal_read)return NULL;
        *length=name[0]=='D'?MF_DEATH_VOCAL_BYTES:MF_ARCADE_SEQ_BYTES;
#if MF_ARCADE_HYBRID
        if(name[0]=='S')*length=SNEAKY_BYTES;
        if(name[0]=='L')*length=6492;
        if(name[0]=='C')*length=MF_CASINO_VOCAL_BYTES;
        if(name[0]=='B')*length=MF_BALL_HIT_TONE_BYTES;
#endif
        return malloc(*length);
    }
#endif
    assert(name[0]=='B' && dir[0]=='R');
    *length=MF_BRUCE_TON_BYTES;
    return malloc(*length);
}

void jo_free(void *data){free(data);}
void slDMACopy(void *src,void *dst,unsigned bytes)
{
#if MF_ARCADE_DEATH_VOCALS
#if MF_ARCADE_HYBRID
    if((unsigned long)dst==0x25a00000u+LIFT_ADDR){assert(src && bytes==6492);return;}
    if((unsigned long)dst==0x25a00000u+BALL_HIT_ADDR){assert(src && bytes==MF_BALL_HIT_TONE_BYTES);return;}
#endif
    if((unsigned long)dst==0x25a00000u+WIN_TONE_ADDR) {
        assert(src==win_score+MF_YOUWIN_TONE_OFFSET && bytes==MF_YOUWIN_TONE_BYTES);
        assert(modes[0]==SND_MD_STOP);
        ++win_tone_uploads;
        return;
    }
    if((unsigned long)dst==0x25a00000u+MF_STAGE_SEQ_ADDR) {
#if MF_ARCADE_HYBRID
        if(bytes==MF_STAGE_SEQ_BYTES){
            assert(modes[0]==SND_MD_STOP);
            ++stage_uploads;
        }
        if(bytes==SNEAKY_BYTES){
            assert(src && modes[0]==SND_MD_STOP && modes[FINALE_PORT]==SND_MD_STOP);
            ++stair_uploads;
            return;
        }
#endif
        assert(src && (bytes==MF_YOUWIN_BYTES || bytes==MF_STAGE_SEQ_BYTES || bytes==MF_ARCADE_SEQ_BYTES));
        if(bytes==MF_ARCADE_SEQ_BYTES)++arcade_seq_uploads;
        if(bytes==MF_YOUWIN_BYTES)++win_uploads;
        return;
    }
#endif
    assert(src && (unsigned long)dst==0x25a00000u+CAR_TON_ADDR);
#if MF_ARCADE_DEATH_VOCALS
#if MF_ARCADE_HYBRID
    if(bytes==MF_CASINO_VOCAL_BYTES){
        assert(bruce_voice<0 && !modes[0]);
        ++casino_tone_uploads;
        return;
    }
#endif
    if(bytes==MF_DEATH_VOCAL_BYTES) {
        assert(bruce_voice<0 && (bruce_final_done || arcade_tone_uploads) && !modes[0]);
        ++arcade_tone_uploads;
        return;
    }
#endif
    assert(bytes==CAR_TON_BYTES || bytes==MF_BRUCE_TON_BYTES);
    ++uploads;
}
void slDMAWait(void){}
int SND_PauseSeq(int port){assert(port!=BRUCE_SFX_PORT);return SND_RET_SET;}
int SND_ContSeq(int port){assert(port!=BRUCE_SFX_PORT);return SND_RET_SET;}

#if MF_ARCADE_DEATH_VOCALS
static void victory_and_chug(void)
{
    static char score[MF_YOUWIN_BYTES];
    win_score=score;
    bruce_encounter=bruce_tone_owner=1;
    music_state=MUSIC_BRUCE;
    modes[0]=SND_MD_PLAY;

    fail_start=1;
    mf_music_update(1,0,MF_BRUCE_SFX_DEATH,400);
    assert(win_state==WIN_WAIT_VOCAL && bruce_pending==BRUCE_DEATH_CUE && !win_starts);
    fail_start=0;
    mf_music_update(1,0,0,401);
    assert(bruce_voice==BRUCE_DEATH_CUE && last_song==BRUCE_HURT_SONG);
    mf_music_update(1,0,0,402);
    mf_music_update(1,0,0,438);
    assert(win_state==WIN_WAIT_VOCAL && !win_uploads);
    modes[BRUCE_SFX_PORT]=SND_MD_STOP;
    mf_music_update(1,0,0,439);
    assert(win_state==WIN_QUIET && win_uploads==1 && win_tone_uploads==1);
    for(unsigned now=440;now<469;now++)mf_music_update(1,0,0,now);
    assert(!win_starts);
    fail_start=1;
    mf_music_update(1,0,0,469);
    assert(!win_starts && win_state==WIN_QUIET);
    fail_start=0;
    mf_music_update(1,0,0,470);
    assert(win_starts==1 && win_state==WIN_PLAY);
    mf_music_update(1,0,0,471);
    mf_music_update(1,1,0,480);
    mf_music_update(1,1,0,500);
    mf_music_update(1,0,0,502);
    modes[0]=SND_MD_STOP;
    mf_music_update(1,0,0,500+MF_YOUWIN_TICKS);
    assert(!mf_music_victory_done());
    mf_music_update(1,0,0,501+MF_YOUWIN_TICKS);
    assert(mf_music_victory_done() && win_starts==1);
    /* Manual entry gates on the music stop, reads both assets before DMA,
       and leases the old Bruce region without touching either chug channel. */
    mf_music_update(0,0,0,502+MF_YOUWIN_TICKS);
    assert(!mf_music_set_arcade(1));
    mf_music_update(0,0,0,503+MF_YOUWIN_TICKS);
    fail_vocal_read=1;
    assert(!mf_music_set_arcade(1));
    assert(!arcade_seq_uploads && !arcade_tone_uploads && bruce_tone_owner==1);
    fail_vocal_read=0;
    assert(mf_music_set_arcade(1) && arcade_seq_uploads==1 && arcade_tone_uploads==1);
    assert(win_tone_uploads==2);
    assert(bruce_tone_owner==TONE_ARCADE && !win_loaded);
    assert(mf_music_bruce_bank(0,689)==MF_BRUCE_BANK_READY && mf_music_start_arcade());
    assert(!mf_music_set_arcade(0));

#if MF_ARCADE_HYBRID
    unsigned t=504+MF_YOUWIN_TICKS;
    fail_stop=1;
    assert(!mf_music_interior(t,0) && !stair_uploads);
    fail_stop=0;
    assert(!mf_music_interior(++t,0));
    modes[0]=SND_MD_PLAY;
    t+=3;
    assert(!mf_music_interior(t,0) && !stair_uploads);
    modes[0]=SND_MD_STOP;
    fail_start=1;
    assert(!mf_music_interior(++t,0) && stair_uploads==1 && !stair_starts);
    fail_start=0;
    assert(mf_music_interior(++t,0)==1 && stair_starts==1 && stair_uploads==1);
    mf_music_update(1,1,0,++t);
    mf_music_update(1,0,0,++t);
    assert(stair_starts==1 && modes[0]==SND_MD_PLAY);
    assert(!mf_music_interior(++t,0));
    t+=3;
    assert(mf_music_interior(t,0)==1 && stair_starts==2 && stair_uploads==1);
    assert(arcade_tone_uploads==1 && win_tone_uploads==2);
    assert(!mf_music_section_reset(++t,0));
    t+=3;
    assert(mf_music_section_reset(t,0));
    assert(mf_music_set_arcade(1) && mf_music_start_arcade() && arcade_seq_uploads==2);
    puts("PASS guarded Sneaky transfer, rejected commands, pause, restart, retained tones and arcade restoration");
#endif
    unsigned base=audio_tick;
    reject_chug=1;
    mf_music_juice_pickups(2);
    mf_music_update(1,0,0,base+2);
    assert(!chug_starts);
    reject_chug=0;
    mf_music_update(1,0,MF_WORLD_IMPACT,base+3);
    assert(chug_starts==2);
    mf_music_update(1,0,0,base+4);
    assert(chug_starts==2 && !chug_offs);
    assert(!mf_music_section_reset(base+5,0));
    assert(!mf_music_set_arcade(0));
    assert(mf_music_section_reset(base+8,0) && chug_offs==2);
    assert(mf_music_set_arcade(0) && bruce_tone_owner==0);
    mf_music_juice_pickups(1);
    mf_music_update(1,0,0,base+9);
    assert(chug_starts==3);
#if MF_ARCADE_HYBRID
    /* Direct section select from exterior, without first loading Drop Zone. */
    assert(!mf_music_interior(base+10,0));
    assert(mf_music_interior(base+13,0)==1);
    assert(stair_uploads==2 && stair_starts==3 && arcade_tone_uploads==2);
    assert(arcade_seq_uploads==2 && bruce_tone_owner==TONE_ARCADE);
    puts("PASS direct stairwell selection from street");
    t=base+13;
    int uploads=stage_uploads, patches=win_tone_uploads;
    for(int i=0;i<8;i++){
        assert(!mf_music_interior(++t,1));
        t+=3;
        modes[0]=SND_MD_PLAY;
        assert(!mf_music_interior(t,1) && stage_uploads==uploads);
        modes[0]=SND_MD_STOP;
        fail_start=1;
        assert(!mf_music_interior(++t,1) && stage_uploads==++uploads);
        fail_start=0;
        assert(mf_music_interior(++t,1)==1 && casino_starts==2*i+1);
        for(int j=0;j<120;j++)mf_music_update(1,0,0,++t);
        assert(casino_starts==2*i+1 && win_tone_uploads==patches);
        assert(!mf_music_interior(++t,1));
        t+=3;
        assert(mf_music_interior(t,1)==1 && casino_starts==2*i+2);
        assert(stage_uploads==uploads && arcade_tone_uploads==2+i && casino_tone_uploads==i+1);
        assert(!mf_music_interior(++t,0));
        t+=3;
        assert(mf_music_interior(t,0)==1 && win_tone_uploads==++patches);
    }
    assert(!mf_music_section_reset(++t,0));
    t+=3;
    assert(mf_music_section_reset(t,0) && mf_music_set_arcade(0));
    assert(!mf_music_interior(++t,1));
    t+=3;
    assert(mf_music_interior(t,1)==1 && casino_starts==17);
    assert(arcade_tone_uploads==10 && casino_tone_uploads==9 && win_tone_uploads==patches);
    modes[0]=SND_MD_STOP;
    mf_music_update(1,0,0,++t);
    assert(casino_starts==17);
    modes[0]=SND_MD_PLAY;
    mf_music_beach_hits(1);
    for(int j=0;j<14000;j++)mf_music_update(1,0,0,++t);
    assert(lift_notes==1);
    assert(casino_starts==17);
    modes[0]=SND_MD_STOP;
    fail_start=1;
    mf_music_update(1,0,0,++t);
    fail_start=0;
    mf_music_update(1,0,0,++t);
    assert(casino_starts==18);
    modes[0]=SND_MD_STOP;
    mf_music_update(1,0,0,++t);
    assert(casino_starts==18);
    puts("PASS casino native loop left running, stopped driver replays once after rejection");
    puts("PASS casino Level 1 song zero, stop/start retries, 8 restarts, overlay restoration and street select");
#endif
    puts("PASS arcade entry two-file rollback, tone-bank lease, and guarded vehicle restoration");
    puts("PASS native victory stop, vocal retirement, 30-VBlank gap, retry, pause, completion, and full-velocity chug overlap");
}
#endif

int main(void)
{
    ready=1;
    car_sound_playing=1;
    car_safe_at=110;
    assert(!mf_music_bruce_bank(1,109) && !uploads && !car_sound_playing);
    assert(mf_music_bruce_bank(1,110) && uploads==1 && bruce_tone_owner==1);
    assert(mf_music_bruce_bank(1,111) && uploads==1);

    fail_start=1;
    bruce_audio_update(MF_BRUCE_ENTRANCE_JUMP,111,0,0);
    assert(!starts);
    fail_start=0;
    bruce_audio_update(0,112,0,0);
    assert(starts==1 && last_song==BRUCE_JUMP_SONG && last_priority==29);
    bruce_audio_update(MF_BRUCE_SFX_LAND|MF_BRUCE_SFX_HURT|MF_BRUCE_SFX_LAUGH,113,0,0);
    bruce_audio_update(MF_BRUCE_SFX_CHARGE,114,0,0);
    assert(!stops && starts==1 && bruce_laugh_pending);
    modes[BRUCE_SFX_PORT]=SND_MD_STOP;
    bruce_audio_update(0,130,0,0);
    assert(starts==1);
    bruce_audio_update(0,190,0,0);
    assert(starts==2 && last_song==BRUCE_LAUGH_SONG && last_priority==MF_SFX_PRIORITY);
    assert(!bruce_laugh_pending && bruce_laugh_played);

    music_state=MUSIC_BRUCE;
    mf_music_update(1,0,MF_BRUCE_SFX_CHARGE|MF_COMBAT_JAB(0),191);
    assert(combat_starts==1 && !laugh_stops && bruce_voice==BRUCE_LAUGH_SONG);
    fail_stop=1;
    mf_music_update(1,0,MF_BRUCE_SFX_DEATH|MF_BRUCE_SFX_LAUGH,192);
    assert(!overlap_starts && !laugh_stops && !bruce_laugh_pending);
    fail_stop=0;
    mf_music_update(1,0,0,193);
    mf_music_update(1,1,0,196);
    assert(overlap_starts==1 && last_song==BRUCE_HURT_SONG);
    assert(modes[BRUCE_SFX_PORT]==SND_MD_PLAY && modes[BRUCE_OVERLAP_PORT]==SND_MD_PLAY);
    mf_music_update(1,0,0,197);
    modes[BRUCE_OVERLAP_PORT]=SND_MD_STOP;
    modes[BRUCE_SFX_PORT]=SND_MD_STOP;
    mf_music_update(1,0,0,236);
    assert(bruce_voice==BRUCE_LAUGH_SONG && !laugh_stops);
    assert(mf_music_bruce_bank(0,236)==MF_BRUCE_BANK_WAIT);
    mf_music_update(1,0,0,245);
    assert(bruce_voice<0 && bruce_overlap==BRUCE_OVERLAP_IDLE && !laugh_stops);
    bruce_audio_update(MF_BRUCE_SFX_LAUGH,246,0,0);
    assert(bruce_voice<0 && !bruce_laugh_pending);
    assert(mf_music_bruce_bank(0,247)==MF_BRUCE_BANK_TRANSFERRED && uploads==2);

    /* Legacy POOWAH still owns control 7 until its full natural completion. */
    assert(bruce_legacy_death_update(MF_COMBAT_HUMAN_DEATH(1),250));
    assert(last_song==8 && death_active);
    assert(mf_music_bruce_bank(1,251)==MF_BRUCE_BANK_WAIT && uploads==2);
    assert(bruce_legacy_death_update(0,251));
    modes[BRUCE_SFX_PORT]=SND_MD_STOP;
    assert(bruce_legacy_death_update(0,297) && !death_active);
    assert(!bruce_legacy_death_update(0,298));
    assert(mf_music_bruce_bank(1,298)==MF_BRUCE_BANK_TRANSFERRED && uploads==3);

#if MF_ARCADE_DEATH_VOCALS
    /* The prior overlap fixture has no score; the next fixtures own fresh state. */
    win_state=WIN_IDLE;
#endif
    /* Two successive section restarts clear both leased controls and one-shot state. */
    for(unsigned now=300;now<320;now+=10){
        bruce_audio_update(MF_BRUCE_SFX_LAUGH,now,0,0);
        bruce_audio_update(MF_BRUCE_SFX_DEATH,now+1,0,0);
        bruce_audio_update(0,now+4,0,0);
        assert(bruce_voice==BRUCE_LAUGH_SONG && bruce_overlap==BRUCE_OVERLAP_PLAY);
        assert(!mf_music_section_reset(now+5,0));
        assert(mf_music_section_reset(now+8,0));
        assert(bruce_voice<0 && !bruce_laugh_played && bruce_overlap==BRUCE_OVERLAP_IDLE);
    }
    puts("PASS Bruce laugh protection, combat overlap, lethal cue, legacy POOWAH and repeated resets");
#if MF_ARCADE_DEATH_VOCALS
    victory_and_chug();
#endif
}
