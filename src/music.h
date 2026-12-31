#ifndef MF_MUSIC_H
#define MF_MUSIC_H
#if MF_ARCADE_HYBRID
/* Loader poll: -1 read failure, 0 waiting for driver, 1 playing. */
int mf_music_roof_silence(unsigned now);
#define MF_JET_BYTES 25872
void mf_music_jet_install(void *tone);
void mf_music_brion(int alive,int powered);
int mf_music_interior(unsigned now,int casino);
void mf_music_beach_intro(void);
void mf_music_lift(void);
void mf_music_beach_hits(unsigned count);
void mf_music_beach_finale(void);
int mf_music_beach_finale_hold(void);
#endif
int mf_music_init(void);
#if MF_ARCADE_DEATH_VOCALS
void mf_music_enemy_defeats(unsigned requests);
void mf_music_juice_pickups(unsigned count);
int mf_music_victory_done(void);
#endif
void mf_music_update(int started,int paused,int events,unsigned int vblank);
int mf_music_ready(void);
#if MF_MEGA_ARCADE
int mf_music_set_arcade(int interior);
int mf_music_arcade_stopped(unsigned now);
int mf_music_start_arcade(void);
#endif
#if MF_DEV_MODE || MF_ARCADE_HYBRID
int mf_music_section_reset(unsigned now, int post_bruce);
#endif
int mf_music_protected(void);
#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
enum { MF_BRUCE_BANK_WAIT, MF_BRUCE_BANK_READY, MF_BRUCE_BANK_TRANSFERRED };
int mf_music_bruce_bank(int requested,unsigned int now);
int mf_music_bruce_exit(void);
#endif
#endif
