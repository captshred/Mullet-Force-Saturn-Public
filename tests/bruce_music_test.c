#include <assert.h>
#include <stdio.h>
#define MF_LEVEL1_PROGRESSION 1
#define MF_BRUCE_RUNTIME 1
#define MF_VEHICLE_AMBUSH 1
#define MF_RICKY_ENEMY 1
#define MF_LEVEL1_STAGE_CLEAR 1
char *jo_fs_read_file_in_dir(const char *,const char *,int *);
int SND_CtrlDirMidi(int,int,int,int,int,int);
#include "../src/music.c"

static int reject_stop, reject_start, starts[2], stops;

int SND_SetSeqVl(int port,int volume,int fade)
{
    assert(port==0 && volume==MF_MUSIC_VOLUME && fade==0);
    return SND_RET_SET;
}

int SND_StartSeq(int port,int bank,int song,int priority)
{
    assert(port==0 && bank==1 && (song==0 || song==1) && priority==MF_MUSIC_PRIORITY);
    if(reject_start)return 1;
    ++starts[song];
    return SND_RET_SET;
}

int SND_StopSeq(int port)
{
    assert(port==0);
    if(reject_stop)return 1;
    ++stops;
    return SND_RET_SET;
}

int main(void)
{
    update_music(1,0);
    assert(starts[0]==1);
    reject_stop=1;
    update_music(1,MF_BRUCE_ENTRANCE_JUMP);
    assert(stops==0 && music_state==MUSIC_STOPPING);
    reject_stop=0;
    reject_start=1;
    update_music(1,0);
    assert(stops==1 && music_state==MUSIC_STARTING_BRUCE);
    update_music(1,MF_BRUCE_ENTRANCE_JUMP);
    assert(stops==1 && starts[1]==0);
    reject_start=0;
    update_music(1,0);
    assert(starts[1]==1 && music_state==MUSIC_BRUCE);
    update_music(1,MF_COMBAT_HURT(0)|MF_BRUCE_ENTRANCE_JUMP);
    assert(starts[1]==1 && stops==1);
    update_music(0,0);
    assert(stops==2 && music_state==MUSIC_IDLE);
    update_music(1,0);
    assert(starts[0]==2);
    update_music(1,MF_BRUCE_ENTRANCE_JUMP);
    assert(starts[1]==2 && stops==3 && music_state==MUSIC_BRUCE);
    reject_stop=1;
    update_music(1,MF_BRUCE_VICTORY_MUSIC);
    assert(stops==3 && music_state==MUSIC_STOPPING_VICTORY);
    reject_stop=0;
    update_music(1,0);
    assert(stops==4 && music_state==MUSIC_VICTORY);
    update_music(1,MF_BRUCE_VICTORY_MUSIC|MF_BRUCE_ENTRANCE_JUMP);
    update_music(1,0);
    assert(stops==4 && starts[0]==2 && starts[1]==2);
    update_music(0,0);
    update_music(1,0);
    assert(starts[0]==3 && music_state==MUSIC_STREET);
    puts("PASS Bruce music: port 0 handoffs, victory stop retry, no placeholder playback, reset");
    return 0;
}
