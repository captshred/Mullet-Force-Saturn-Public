#ifndef MF_ARCADE_DEATH_TRANSPORT_H
#define MF_ARCADE_DEATH_TRANSPORT_H

#include "arcade_death_vocals.h"
#include "arcade_death_vocal_data.h"

enum {
    DEATH_VOCAL_PORT = 7, DEATH_VOCAL_BANK = 2, DEATH_VOCAL_CHANNELS = 3,
    DEATH_VOCAL_NOTE = 60, DEATH_VOCAL_VOLUME = 105,
    DEATH_VOCAL_QUEUE = 6, DEATH_VOCAL_RELEASE_GUARD = 3
};
enum { VOCAL_FREE, VOCAL_BANK, VOCAL_PROGRAM, VOCAL_START, VOCAL_PLAY, VOCAL_RELEASE };
static const unsigned char vocal_ticks[] = MF_DEATH_VOCAL_TICKS;
static struct {
    unsigned char phase, cue_index;
    unsigned until;
} vocal_voice[DEATH_VOCAL_CHANNELS];
static unsigned char vocal_queue[DEATH_VOCAL_QUEUE];
static unsigned char vocal_volume_ready;

static void vocal_enqueue(unsigned requests)
{
    while (requests) {
        unsigned request = requests & MF_DEATH_VOCAL_SLOT_MASK;
        requests >>= MF_DEATH_VOCAL_SLOT_BITS;
        if (request < 2 || (request >> 1) > sizeof(vocal_ticks)) continue;
        for (unsigned i=0;i<DEATH_VOCAL_QUEUE;i++) {
            if (vocal_queue[i]) continue;
            vocal_queue[i]=request;
            break;
        }
    }
}

static int vocal_midi(unsigned channel, unsigned command, unsigned a, unsigned b)
{
    /* The pinned driver ignores priority bits on direct-MIDI commands. */
    return SND_CtrlDirMidi(DEATH_VOCAL_PORT,0,command,channel,a,b)==SND_RET_SET;
}

static void vocal_service(unsigned now, unsigned waiting_impacts, int paused)
{
    for (unsigned channel=0;channel<DEATH_VOCAL_CHANNELS;channel++) {
        unsigned phase=vocal_voice[channel].phase;
        if (phase==VOCAL_PLAY || phase==VOCAL_RELEASE) {
            if ((int)(now-vocal_voice[channel].until)<0) continue;
            if (phase==VOCAL_PLAY) {
                if (vocal_midi(channel,0,DEATH_VOCAL_NOTE,0)) {
                    vocal_voice[channel].phase=VOCAL_RELEASE;
                    vocal_voice[channel].until=now+DEATH_VOCAL_RELEASE_GUARD;
                }
                continue;
            }
            phase=vocal_voice[channel].phase=VOCAL_FREE;
        }
        if (paused) continue;
        if (phase==VOCAL_FREE) {
            unsigned i;
            for (i=0;i<DEATH_VOCAL_QUEUE;i++)
                if (vocal_queue[i] && !(waiting_impacts & (1u<<(vocal_queue[i]&1u)))) break;
            if (i==DEATH_VOCAL_QUEUE) continue;
            vocal_voice[channel].cue_index=(vocal_queue[i]>>1)-1;
            vocal_queue[i]=0;
            phase=vocal_voice[channel].phase=VOCAL_BANK;
        }
        if (!vocal_volume_ready) {
            if (SND_SetSeqVl(DEATH_VOCAL_PORT,DEATH_VOCAL_VOLUME,0)!=SND_RET_SET) return;
            vocal_volume_ready=1;
        }
        if (phase==VOCAL_BANK && vocal_midi(channel,3,32,DEATH_VOCAL_BANK))
            phase=vocal_voice[channel].phase=VOCAL_PROGRAM;
        if (phase==VOCAL_PROGRAM && vocal_midi(channel,4,vocal_voice[channel].cue_index % 2,0))
            phase=vocal_voice[channel].phase=VOCAL_START;
        if (phase==VOCAL_START && vocal_midi(channel,1,DEATH_VOCAL_NOTE,110)) {
            vocal_voice[channel].phase=VOCAL_PLAY;
            vocal_voice[channel].until=now+vocal_ticks[vocal_voice[channel].cue_index];
        }
    }
}

/* Checkpoint owns the dispatcher during reset. Per-channel note-off also
   releases direct MIDI voices whose sequence status can already say STOP. */
static int vocal_reset(void)
{
    vocal_volume_ready=0;
    for (unsigned i=0;i<DEATH_VOCAL_QUEUE;i++) vocal_queue[i]=0;
    for (unsigned i=0;i<DEATH_VOCAL_CHANNELS;i++) {
        if (vocal_voice[i].phase==VOCAL_PLAY && !vocal_midi(i,0,DEATH_VOCAL_NOTE,0)) return 0;
        vocal_voice[i].phase=VOCAL_FREE;
    }
    return 1;
}

#endif
