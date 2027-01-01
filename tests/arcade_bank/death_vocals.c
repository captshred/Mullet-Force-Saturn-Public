#include <assert.h>
#include <stdio.h>

#define MF_LEVEL1_PROGRESSION 1
#define MF_MEGA_ARCADE 1
#define MF_BRUCE_RUNTIME 1
#define MF_VEHICLE_AMBUSH 1
#define MF_RICKY_ENEMY 1
#define MF_LEVEL1_STAGE_CLEAR 1
#define MF_ARCADE_DEATH_VOCALS 1
#define MF_ARCADE_HYBRID 1
typedef signed char Sint8;
#define JO_PARENT_DIR ".."
int GFS_NameToId(Sint8 *);
void jo_fs_cd(const char *);
char *jo_fs_read_file_in_dir(const char *,const char *,int *);
int SND_CtrlDirMidi(int,int,int,int,int,int);
#include "../../src/music.c"
char *jo_fs_read_file(const char *name,int *size){(void)name;(void)size;assert(0);return NULL;}
void jo_free(void *ptr){(void)ptr;assert(0);}

void slDMACopy(void *source,void *destination,unsigned bytes)
{
    (void)source;
    (void)destination;
    (void)bytes;
    assert(0 && "Arcade vocals must not transfer the victory sequence");
}
void slDMAWait(void){assert(0 && "Arcade vocals must not submit DMA");}

static unsigned starts[2], stops, channel_mask, rejected, bank_writes, volume_writes;

static unsigned ball_starts, ball_stops, ball_channels, ball_banks;
static unsigned impact_at[2], impact_starts, impact_stops, vocal_at[2];
static int verify_mix;
static unsigned finale_starts, arcade_starts, dance_starts, music_stops;
static unsigned modes[8],expect_lift,jet_on,jet_starts;
static int delayed_stop, reject_dance;

int SND_SetSeqVl(int port,int volume,int fade)
{
    assert(!fade);
    if (port==7) {
        if(volume==80 || volume==127)return SND_RET_SET;
        assert(volume==105);
        ++volume_writes;
    } else if(port==FINALE_PORT)assert(volume==MF_YOUWIN_VOLUME);
    else if(!port)assert(volume==MF_MUSIC_VOLUME);
    else assert((port==5 || port==6) && volume==MF_SFX_VOLUME);
    return SND_RET_SET;
}

int SND_StartSeq(int port,int bank,int song,int priority)
{
    if(!port) {
        assert(!song && priority==MF_MUSIC_PRIORITY && modes[0]==SND_MD_STOP);
        if(bank==MF_DANCE_SEQ_BANK) {
            if(reject_dance) {--reject_dance;return 1;}
            ++dance_starts;
        } else {
            assert(bank==1);
            ++arcade_starts;
        }
        modes[0]=SND_MD_PLAY;
        return SND_RET_SET;
    }
    if(port==FINALE_PORT) {
        assert(bank==FINALE_BANK && !song && priority==MF_MUSIC_PRIORITY);
        assert(modes[0]==SND_MD_STOP);
        modes[port]=SND_MD_PLAY;
        ++finale_starts;
        return SND_RET_SET;
    }
    assert((port==5 || port==6) && !bank && song==6 && priority==MF_SFX_PRIORITY);
    impact_at[port-5]=audio_tick;++impact_starts;
    return SND_RET_SET;
}
int SND_StopSeq(int port)
{
    if(!port) {
        ++music_stops;
        if(!delayed_stop)modes[0]=SND_MD_STOP;
        return SND_RET_SET;
    }
    modes[port]=SND_MD_STOP;
    if(port!=5)return SND_RET_SET;
    ++impact_stops;
    return SND_RET_SET;
}
int SND_PauseSeq(int port)
{
    modes[port]=SND_MD_PLAY_PS;
    return SND_RET_SET;
}
int SND_ContSeq(int port)
{
    modes[port]=SND_MD_PLAY;
    return SND_RET_SET;
}
void SND_GetSeqStat(SndSeqStat *status,int port){status->mode=modes[port];}

int SND_CtrlDirMidi(int port,int priority,int command,int channel,int a,int b)
{
    static int program[DEATH_VOCAL_CHANNELS];
    assert(port==7 && priority==0 && channel>=0);
    if(channel==JET_CHANNEL){
        if(command==3)assert(a==32 && b==2);
        else if(command==4)assert(a==3);
        else if(command==1){assert(!jet_on && a==61 && b==127);jet_on=1;jet_starts++;}
        else {assert(!command && a==61 && jet_on);jet_on=0;}
        return SND_RET_SET;
    }
    if(channel>=BALL_HIT_FIRST_CHANNEL && channel<BALL_HIT_FIRST_CHANNEL+BALL_HIT_VOICES) {
        unsigned bit=1u<<channel;
        switch(command) {
        case 0:
            assert(a==60 && !b && (ball_channels&bit));
            ball_channels&=~bit;
            ++ball_stops;
            break;
        case 1:
            assert(a==60 && b==110 && !(ball_channels&bit));
            ball_channels|=bit;
            ++ball_starts;
            break;
        case 3: assert(a==32 && b==(expect_lift?LIFT_BANK:BALL_HIT_BANK)); ++ball_banks; break;
        case 4: assert(!a && !b); break;
        default: assert(0);
        }
        return SND_RET_SET;
    }
    assert(channel<DEATH_VOCAL_CHANNELS);
    switch(command) {
    case 0:
        assert(a==60 && !b && (channel_mask&(1u<<channel)));
        channel_mask&=~(1u<<channel);
        ++stops;
        break;
    case 1:
        if (rejected) { --rejected; return 1; }
        assert(a==60 && b==110 && !(channel_mask&(1u<<channel)));
        channel_mask|=1u<<channel;
        ++starts[program[channel]];
        if (verify_mix) vocal_at[program[channel]]=audio_tick;
        break;
    case 3:
        assert(a==32 && b==DEATH_VOCAL_BANK && b==2);
        ++bank_writes;
        break;
    case 4:
        assert(a>=0 && a<2 && !b);
        program[channel]=a;
        break;
    default: assert(0);
    }
    return SND_RET_SET;
}

int main(void)
{
    /* P1 Roxie, P2 Eugene and a second Roxie in a single tick. */
    vocal_enqueue(2u|(5u<<4)|(2u<<8));
    vocal_service(10,3,0);
    assert(!bank_writes);
    rejected=1;
    vocal_service(11,0,0);
    assert(starts[0]==1 && starts[1]==1 && bank_writes==3);
    vocal_service(12,0,0);
    assert(starts[0]==2 && starts[1]==1 && channel_mask==7 && bank_writes==3 && volume_writes==1);
    vocal_enqueue(4);
    vocal_service(13,0,0);
    assert(channel_mask==7 && !stops);
    vocal_service(60,0,1);
    assert(!channel_mask && stops==3);
    vocal_service(63,0,1);
    assert(starts[1]==1);
    vocal_service(64,0,0);
    assert(starts[1]==2 && channel_mask);
    vocal_enqueue(2);
    assert(vocal_reset());
    vocal_service(65,0,0);
    assert(!channel_mask && stops==4 && starts[0]==2 && starts[1]==2);
    ready=arcade_sequence=verify_mix=1;
    music_state=MUSIC_ARCADE;
    audio_tick=70;
    combat[0].playing=1;
    combat[0].ends_at=80;
    mf_music_enemy_defeats(2u|(5u<<4));
    mf_music_update(1,0,MF_COMBAT_CONNECT(0)|MF_COMBAT_CONNECT(1),71);
    assert(impact_stops==1 && !impact_at[0] && !vocal_at[0]);
    assert(impact_at[1]==71 && vocal_at[1]==71);
    mf_music_update(1,0,0,72);
    assert(impact_at[0]==72 && vocal_at[0]==72 && channel_mask==3);
    assert(music_state==MUSIC_ARCADE && !mf_music_protected());
    puts("PASS arcade vocals: original impact gain/timing, overlap, command retry, pause and reset");
    mf_music_beach_hits(1);
    mf_music_update(1,0,0,73);
    assert(ball_starts==1 && ball_stops==0 && channel_mask==3);
    mf_music_beach_hits(2);
    mf_music_update(1,0,0,74);
    assert(ball_starts==3 && ball_banks==3 && ball_channels==0xe0 && channel_mask==3);
    mf_music_update(1,0,0,75);
    assert(ball_starts==3);
    mf_music_beach_hits(1);
    mf_music_update(1,0,0,76);
    assert(ball_stops==1 && ball_channels==0xc0 && channel_mask==3);
    mf_music_update(1,0,0,78);
    assert(ball_starts==3);
    mf_music_update(1,0,0,79);
    assert(ball_starts==4 && ball_channels==0xe0 && channel_mask==3);
    mf_music_update(1,1,0,80);
    assert(modes[0]==SND_MD_PLAY_PS);
    assert(!ball_channels && ball_stops==4 && channel_mask==3);
    mf_music_update(1,0,0,84);
    assert(modes[0]==SND_MD_PLAY);
    assert(!ball_channels && ball_starts==4 && music_state==MUSIC_ARCADE);
    mf_music_beach_hits(1);
    beach_contact_service(85,1);
    assert(!beach_contact_service(86,0) && !ball_channels);
    assert(!beach_contact_service(88,0) && beach_contact_service(89,0));
    puts("PASS ball FX: isolated port-7 channels, overlaps, oldest-ball-only retrigger, pause and restart drain");

    modes[0]=SND_MD_PLAY;
    modes[FINALE_PORT]=SND_MD_STOP;
    reject_dance=1;
    mf_music_beach_intro();
    dance_service(0);
    assert(dance==DANCE_START && music_stops==1 && !dance_starts);
    mf_music_beach_intro();
    dance_service(0);
    assert(dance==DANCE_PLAY && music_stops==1 && dance_starts==1);
    dance_service(0);
    assert(dance_starts==1);
    dance_service(1);
    assert(modes[0]==SND_MD_PLAY_PS);
    dance_service(0);
    assert(modes[0]==SND_MD_PLAY && dance_starts==1);
    puts("PASS Dance Metal: ordered handoff, start retry, one intro, pause and continue");

    delayed_stop=1;
    mf_music_beach_finale();
    finale_service(100,1,0);
    assert(dance==DANCE_IDLE && finale==FINALE_START && music_stops==2 && !finale_starts);
    finale_service(101,1,0);
    assert(!finale_starts && music_stops==2);
    modes[0]=SND_MD_STOP;
    delayed_stop=0;
    finale_service(102,1,0);
    mf_music_beach_finale();
    assert(finale_starts==1 && mf_music_beach_finale_hold());
    finale_service(120,1,1);
    assert(modes[FINALE_PORT]==SND_MD_PLAY_PS);
    finale_service(140,20,0);
    assert(modes[FINALE_PORT]==SND_MD_PLAY);
    modes[FINALE_PORT]=SND_MD_STOP;
    finale_service(300,160,0);
    assert(mf_music_beach_finale_hold() && !arcade_starts);
    finale_service(313,13,0);
    assert(!mf_music_beach_finale_hold() && arcade_starts==1);
    assert(finale_starts==1 && modes[0]==SND_MD_PLAY);
    puts("PASS finale: retire Dance Metal, one You Win, pause/continue, full decay and restart arcade theme");
    /* Live stair entry leaves score transport running through fade and bank drain. */
    for(unsigned frame=314;frame<404;frame++){
        mf_music_update(1,0,0,frame);
        assert(arcade_starts==1 && music_stops==2 && modes[0]==SND_MD_PLAY);
    }
    unsigned previous_impacts=impact_starts;
    unsigned previous_vocals=starts[0]+starts[1];
    mf_music_update(1,0,MF_COMBAT_CONNECT(0)|MF_COMBAT_HEAVY_HIT(0),404);
    mf_music_update(1,0,0,405);
    mf_music_update(1,0,0,420);
    assert(impact_starts==previous_impacts+1 && starts[0]+starts[1]==previous_vocals);
    assert(arcade_starts==1 && music_stops==2 && modes[0]==SND_MD_PLAY);
    puts("PASS one heavy impact for overlapping lethal and heavy-hit flags, with no human vocal");
    puts("PASS resumed Drop Zone keeps its original sequence through stair fade and bank-drain ticks");
    arcade_sequence=CASINO_SCORE;
    music_state=MUSIC_CASINO_PLAYING;
    verify_mix=1;
    mf_music_enemy_defeats((MF_DEATH_VOCAL_HANK<<1) | (((MF_DEATH_VOCAL_VIC<<1)|1)<<4));
    mf_music_update(1,0,MF_COMBAT_CONNECT(0)|MF_COMBAT_CONNECT(1),440);
    assert(impact_at[0]==440 && impact_at[1]==440 && vocal_at[0]==440 && vocal_at[1]==440);
    assert(channel_mask==3 && !mf_music_protected());
    mf_music_update(1,0,0,460);
    assert(channel_mask==1);
    mf_music_update(1,0,0,464);
    assert(!channel_mask);
    puts("PASS Hank and Vic overlap P1/P2 lethal hits with independent releases");
    for(int pass=0;pass<2;pass++){
        unsigned now=500+pass*200;
        arcade_sequence=CASINO_SCORE;
        music_state=MUSIC_CASINO_PLAYING;
        for(int i=0;i<8;i++)modes[i]=SND_MD_PLAY;
        for(int i=0;i<30 && !mf_music_roof_silence(now);i++)++now;
        assert(music_state==MUSIC_ROOF && dance==DANCE_IDLE);
        for(int i=0;i<8;i++)assert(modes[i]==SND_MD_STOP);
        for(int i=0;i<40;i++)mf_music_update(1,0,0,++now);
        assert(modes[0]==SND_MD_STOP);
        unsigned count=dance_starts;
        reject_dance=1;
        for(int i=0;i<80;i++){
            mf_music_brion(1,0);
            mf_music_update(1,i==30,0,++now);
        }
        assert(dance_starts==count+1 && dance==DANCE_PLAY && modes[0]==SND_MD_PLAY);
    }
    mf_music_brion(1,1);
    mf_music_brion(1,1);
    assert(jet_starts==1 && jet_on);
    mf_music_brion(1,0);
    assert(!jet_on);
    mf_music_brion(1,1);
    mf_music_brion(0,0);
    assert(!jet_on && modes[0]==SND_MD_STOP);
    mf_music_brion(0,1);
    assert(jet_on && jet_starts==3 && modes[0]==SND_MD_STOP);
    mf_music_update(1,1,0,805);
    assert(!jet_on);
    arcade_sequence=CASINO_SCORE;
    puts("PASS jet sustain, offscreen stop, lethal cutoff, powered escape and pause");
    unsigned banks=ball_banks;
    mf_music_beach_hits(1);
    beach_contact_service(900,1);
    assert(ball_banks==banks+1);
    expect_lift=1;
    mf_music_lift();
    beach_contact_service(901,1);
    assert(ball_banks==banks+2);
    puts("PASS casino photo pop and dedicated elevator tone");
    puts("PASS two roof resets, all ports silent, Dance Metal retry and single accepted start");
}
