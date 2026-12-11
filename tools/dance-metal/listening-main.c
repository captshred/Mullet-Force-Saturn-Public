#include <jo/jo.h>
#include "music.h"

static unsigned int frames;

static void update_score(void)
{
    mf_music_update(1, 0, 0, ++frames);
}

void jo_main(void)
{
    jo_core_init(JO_COLOR_RGB(9, 12, 29));
    jo_printf(3, 5, "MULLET FORCE / DANCE METAL");
    if (mf_music_init()) {
        jo_printf(3, 8, "Audio test   280 BPM");
        jo_printf(3, 10, "Bars 1-2 intro / Bars 3-26 loop");
        jo_core_add_callback(update_score);
    } else {
        jo_printf(3, 8, "Could not load the sound banks");
    }
    jo_core_run();
}
