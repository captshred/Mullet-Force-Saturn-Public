#ifndef MF_WINGSUIT_RUNTIME_H
#define MF_WINGSUIT_RUNTIME_H
#include <jo/jo.h>
#include "input.h"
#if MF_ARCADE_HYBRID
#include "wingsuit.h"
mf_wingsuit *mf_ws_live(void);
void mf_ws_menu(int god,int camera);
#endif
void mf_ws_runtime_begin(int coop,jo_palette *background,unsigned now);
void mf_ws_runtime_frame(const mf_input input[2],unsigned pressed[2],unsigned now);
#endif
