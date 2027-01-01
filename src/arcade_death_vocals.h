#ifndef MF_ARCADE_DEATH_VOCALS_H
#define MF_ARCADE_DEATH_VOCALS_H

/* Each area loads two programs in bank 2. Cues retain separate durations. */
enum { MF_DEATH_VOCAL_NONE, MF_DEATH_VOCAL_ROXIE, MF_DEATH_VOCAL_EUGENE, MF_DEATH_VOCAL_HANK, MF_DEATH_VOCAL_VIC };
enum { MF_DEATH_VOCAL_SLOT_BITS = 4, MF_DEATH_VOCAL_SLOT_MASK = 15 };

#endif
