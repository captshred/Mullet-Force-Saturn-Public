#ifndef MF_STAIRWELL_INPUT_H
#define MF_STAIRWELL_INPUT_H
/* One writer (Jo VBlank) and one reader (game loop). Publish both pads
   before clock_tick advances vblanks. Aligned SH-2 word accesses only. */
enum { STAIR_HISTORY=16, STAIR_BACKLOG=12, STAIR_BATCH=6 };
typedef struct { unsigned stamp,pad[2]; } stair_sample;
typedef struct { volatile stair_sample slot[STAIR_HISTORY]; } stair_history;
static inline unsigned stair_pack(unsigned held,unsigned pressed,unsigned connected)
{
    if(!connected)return 0;
    if((held&RESET_CHORD)==RESET_CHORD){held&=~RESET_CHORD;pressed&=~RESET_CHORD;}
    /* X belongs to the paused toolkit, never replay it in live play. */
    return (held&255u)|((pressed&255u)<<8)|65536u;
}
static inline void stair_publish(stair_history *h,unsigned seq,unsigned a,unsigned b)
{
    volatile stair_sample *s=h->slot+(seq&(STAIR_HISTORY-1));
    s->stamp=~seq;
    s->pad[0]=a;s->pad[1]=b;
    s->stamp=seq;
}
static inline int stair_read(const stair_history *h,unsigned seq,unsigned pads[2])
{
    const volatile stair_sample *s=h->slot+(seq&(STAIR_HISTORY-1));
    if(s->stamp!=seq)return 0;
    pads[0]=s->pad[0];pads[1]=s->pad[1];
    return s->stamp==seq;
}
static inline unsigned stair_batch(unsigned now,unsigned *last,unsigned *lost)
{
    unsigned n=now-*last;
    if(n>STAIR_BACKLOG){
        *lost+=n-STAIR_BACKLOG;
        *last=now-STAIR_BACKLOG;
        n=STAIR_BACKLOG;
    }
    if(n>STAIR_BATCH)n=STAIR_BATCH;
    *last+=n;
    return n;
}
#endif
