#include "performance_audit.h"
#include "wingsuit_audio.h"
#include <jo/jo.h>
#include "game.h"
#if MF_ARCADE_HYBRID
#include "arcade_hybrid.h"
#include "stairwell.h"
#endif
#include "music.h"
#include "art_data.h"
#include "build-info.h"
#include "bruce.h"
#if MF_ARCADE_HYBRID
#include "brion.h"
#endif
#if MF_LEVEL1_PROGRESSION
#include "bruce_victory_config.h"
#endif
#include "dev_sections.h"
#if MF_LEVEL2_WINGSUIT
#include "wingsuit_runtime.h"
#include "dev_stage_skip.h"
static volatile int stage2_owned;
#if MF_ARCADE_HYBRID
static int chase,flight_fade;
static void loading_begin(void);
static void loading_finish(void);
#endif
#endif
#include "arcade_fx.h"
#include "street.h"
#if MF_CORPORATE_PUNK
#include "corporate_animation.h"
#include "enemy_sprite_bank.h"
#include "ricky_animation.h"
#include "roxie.h"
#endif
#if MF_ANIMATION_PREVIEW
#include "animation_preview.h"
#endif
#if MF_PLAYABLE_ANIMATION
#include "player_animation.h"
#include "running_bat_visual_config.h"
#include "combat_animation_config.h"
#endif
#if MF_PARALLAX_DEMO
#include "parallax.h"
#endif
#if MF_SPRITE_GALLERY
#include "gallery.h"
#endif

#if MF_ARCADE_HYBRID
#include <string.h>
static int boot_bytes;
#endif
static mf_game game;
#if MF_MEGA_ARCADE
static volatile int arcade_background;
#endif
static int overlay=-1, diagnostics_visible;
#if MF_VEHICLE_AMBUSH
static int warning_text = -1;
#define RESET_WARNING_TEXT() (warning_text = -1)
#else
#define RESET_WARNING_TEXT() ((void)0)
#endif

#if MF_LEVEL1_PROGRESSION && MF_VDP2_STREET
#include "arcade_hud.h"
static mf_hud_cache arcade_hud;
static volatile uint16_t *volatile arcade_hud_map;

#ifdef __sh__
static void hud_initialize(void)
{
    /* Pinned SGL 3.02j copies this register shadow to VDP2 at VBlank.
       Check the active Level 1 setup before touching B1 or CRAM. */
    const volatile uint16_t *sgl_vdp2 = (const volatile uint16_t *)0x060ffcc0u;
    void *map = slLocate(0, 0);
    void *stride_probe = slLocate(1, 1);
    if (!mf_hud_layout_matches(sgl_vdp2, (uintptr_t)map, (uintptr_t)stride_probe))
        return; /* The stock HUD remains usable if the layout does not match. */
#if !MF_ARCADE_HYBRID
    slTVOff();
#endif
    mf_hud_upload((volatile uint16_t *)MF_HUD_PATTERN_BASE, (volatile uint16_t *)JO_VDP2_CRAM);
#if !MF_ARCADE_HYBRID
    slTVOn();
#endif
    arcade_hud_map = (volatile uint16_t *)map;
}
#endif

static void hud_draw(void)
{
    mf_hud_view state = {0};
    for (unsigned p = 0; p < MF_PLAYERS; ++p)
        state.player[p] = mf_hud_player_view(game.players[p].health, MF_PLAYER_MAX_HEALTH, &game.fuel[p]);
    state.chuck_active = game.players[1].active;
    state.score = game.score;
    if (game.stage == MF_STAGE_LEVEL1 && !game.bruce.active
#if MF_MEGA_ARCADE
        && !game.in_arcade
#endif
    ) {
        state.kos = game.encounter_kos;
        state.quota = mf_encounter_quota(&game);
    } else {
        state.kos = game.stage_kills;
        state.quota = 0;
    }
#if MF_ARCADE_HYBRID
    if(game.rooftop){state.kos=state.quota=0;state.brion=1;state.boss_hp=game.brion.health;}
    else if(game.penthouse){state.kos=game.pent_kos;state.quota=MF_PENT_TOTAL;}
    else if(game.casino){state.kos=game.casino_kos;state.quota=MF_CASINO_TOTAL;}
    if(game.stairwell){state.kos=game.stair_kos;state.quota=game.stair_quota;}
#endif
    if(game.started && !game.paused && game.stage==MF_STAGE_LEVEL1 &&
       game.victory_state==MF_VICTORY_INACTIVE
#if MF_MEGA_ARCADE
       && (!game.in_arcade || MF_ROXIE_COMBAT)
#endif
    ) {
#if MF_BRUCE_RUNTIME
        if(game.bruce.active && game.bruce.health>0 &&
           mf_enemy_bank_current()==&mf_bruce_bank_spec)
            state.boss_hp=game.bruce.health;
#endif
        if(!game.bruce.active)
            for(int p=0;p<MF_PLAYERS;++p) {
                int slot=mf_hud_enemy_slot(&game,p);
                if(slot<0)continue;
                state.target[p]=game.enemy_class[slot]==MF_ENEMY_RICKY?2:1;
#if MF_ROXIE_COMBAT
                if(game.enemy_class[slot]==MF_ENEMY_ROXIE)state.target[p]=4;
#if MF_EUGENE_COMBAT
                if(game.enemy_class[slot]==MF_ENEMY_EUGENE)state.target[p]=5;
#if MF_ARCADE_HYBRID
                if(game.enemy_class[slot]==MF_ENEMY_HANK)state.target[p]=6;
                if(game.enemy_class[slot]==MF_ENEMY_SLIC_VIC)state.target[p]=7;
#endif
#endif
#endif
                state.target_hp[p]=game.enemies[slot].hp;
            }
#if MF_ROXIE_COMBAT
        if(!game.in_arcade)
#endif
            state.go=mf_encounter_go(&game) && !(game.ticks & 16);
    }
    mf_hud_prepare(&arcade_hud, &state);
}

static void clear_text(void)
{
    /* Cancel any pending write before Jo or another mode takes the text map. */
    mf_hud_invalidate(&arcade_hud);
    jo_clear_screen();
    RESET_WARNING_TEXT();
    diagnostics_visible = 0;
}
#else
#define clear_text() (jo_clear_screen(), RESET_WARNING_TEXT())
#endif

#if MF_DEV_MODE
enum {
    DEV_RESUME, DEV_SELECT, DEV_RESTART, DEV_SKIP,
    DEV_GOD, DEV_REFILL, DEV_FREE_CAMERA, DEV_MENU_COUNT
};
static const char *const dev_options[] = {
    "RESUME GAME", "SECTION SELECT", "RESTART SECTION", "LEVEL SKIP",
    "GOD MODE: OFF", "REFILL HEALTH", "FREE CAMERA"
};
static mf_section current_section;
static int dev_target = -1, dev_cursor, dev_selecting, dev_menu_visible;
static unsigned dev_release[MF_PLAYERS];
static int dev_camera = -1;
static int dev_god_visible;

#if MF_ARCADE_HYBRID
static volatile unsigned stair_meter,stair_busy;
static unsigned stair_lost,stair_ticks;
#endif
static int dev_paused(void)
{
#if MF_ARCADE_HYBRID && MF_LEVEL2_WINGSUIT
    if(stage2_owned)return game.paused;
#endif
    return game.started && game.paused && game.stage == MF_STAGE_LEVEL1;
}

static void dev_draw_menu(void)
{
    int row, count;
    int show_god = game.god_mode && game.started && !game.paused &&
                   game.stage == MF_STAGE_LEVEL1;
    if (show_god != dev_god_visible) {
        jo_print(2, 26, show_god ? "GOD MODE" : "        ");
        dev_god_visible = show_god;
    }
    if (!dev_paused() && !dev_menu_visible) return;
#if MF_MEGA_ARCADE
    jo_clear_screen_line(10);
#endif
    for (row = 11; row <= 20; ++row) jo_clear_screen_line(row);
    dev_menu_visible = dev_paused();
    if (!dev_menu_visible) {
#if MF_ARCADE_HYBRID
        jo_clear_screen_line(21);
        jo_clear_screen_line(22);
        jo_clear_screen_line(23);
        jo_clear_screen_line(24);
        jo_clear_screen_line(25);
        jo_clear_screen_line(26);
        jo_clear_screen_line(27);
#endif
        return;
    }
    if (dev_target >= 0) {
        jo_print(5, 11, "LOADING SECTION");
        return;
    }
    if (dev_camera >= 0) {
        jo_printf(1, 1, "FREE CAMERA  X %04d", dev_camera);
        jo_print(1, 29, "LEFT/RIGHT  A FAST  B/START EXIT");
#if MF_ARCADE_HYBRID
        if (game.in_arcade && !game.stairwell && !game.casino) jo_print(1, 21, "C HYBRID MODE");
#endif
        return;
    }
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
    for(row=21;row<=27;row++)jo_clear_screen_line(row);
#endif
    jo_print(5, 11, dev_selecting ? "SECTION SELECT" : "DEVELOPER MENU");
    count = dev_selecting ? MF_SECTION_COUNT : DEV_MENU_COUNT;
    for (row = 0; row < count; ++row)
        jo_printf(5, 12 + row, "%s %s", row == dev_cursor ? ">" : " ",
                  dev_selecting ? mf_section_name((mf_section)row) :
#if MF_ARCADE_HYBRID && MF_LEVEL2_WINGSUIT
                  stage2_owned && row==DEV_SKIP?"BRION CHASE CINEMATIC":
                  stage2_owned && row==DEV_REFILL?"REFILL LIVES":
#endif
                  row == DEV_GOD && game.god_mode ? "GOD MODE: ON" : dev_options[row]);
#if MF_MEGA_ARCADE
    jo_print(5, 10, "UP/DOWN  A SELECT  B BACK");
#if MF_ARCADE_HYBRID
    if(stage2_owned)return;
    if(game.stairwell && !dev_selecting)
        jo_print(5,21,stair_meter?"C STAIR PERF ON ":"C STAIR PERF OFF");
    if (game.in_arcade && !game.stairwell && !game.casino && !dev_selecting) jo_print(1, 21, "C STRIPS  RIGHT+C CO-OP STRESS");
#endif
#else
    jo_print(5, 20, "UP/DOWN  A SELECT  B BACK");
#endif
}

static void dev_discard_menu_buttons(const unsigned held[2])
{
    int player;
    for (player = 0; player < MF_PLAYERS; ++player)
        dev_release[player] |= held[player] & (MF_UP | MF_DOWN | MF_A | MF_B | MF_START | MF_X);
}

static void dev_pause_input(unsigned buttons, unsigned held)
{
#if MF_ARCADE_HYBRID
    if(!stage2_owned && game.stairwell && !dev_selecting && (buttons&MF_C)){
        stair_meter=!stair_meter;
        return;
    }
    if (!stage2_owned && game.in_arcade && !game.stairwell && !game.casino && (buttons & MF_C)) {
        if (held & MF_RIGHT) {
            if (mf_hybrid_stress(&game)) game.paused=0;
            else jo_print(1, 22, "CLEAR ARCADE WITH BOTH HEROES");
        } else jo_printf(1, 22, "HYBRID STRIPS %02d", (int)mf_hybrid_cycle());
        return;
    }
#else
    (void)held;
#endif
    int count = dev_selecting ? MF_SECTION_COUNT : DEV_MENU_COUNT;
    if ((buttons & MF_START) || (!dev_selecting && (buttons & MF_B))) {
        game.paused = 0;
        return;
    }
    if (buttons & MF_B) {
#if MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
        jo_clear_screen_line(21);
#endif
        dev_selecting = 0;
        dev_cursor = DEV_SELECT;
        return;
    }
    if (buttons & MF_UP) dev_cursor = (dev_cursor + count - 1) % count;
    else if (buttons & MF_DOWN) dev_cursor = (dev_cursor + 1) % count;
    if (!(buttons & MF_A)) return;
#if MF_ARCADE_HYBRID && MF_LEVEL2_WINGSUIT
    if(stage2_owned){
        mf_wingsuit *ws=mf_ws_live();
        if(dev_selecting)dev_target=dev_cursor;
        else if(dev_cursor==DEV_RESTART)dev_target=MF_SECTION_FLIGHT;
        else if(dev_cursor==DEV_SKIP)dev_target=MF_SECTION_CHASE;
        else if(dev_cursor==DEV_REFILL){
            for(int i=0;i<2;i++)if(ws->players[i].active)ws->players[i].lives=3;
        }else if(dev_cursor==DEV_FREE_CAMERA)dev_camera=ws->camera_x/MF_WS_SCALE;
        else if(dev_cursor==DEV_GOD)game.god_mode^=1;
        else if(dev_cursor==DEV_RESUME)game.paused=0;
        else {dev_selecting=1;dev_cursor=MF_SECTION_FLIGHT;}
        return;
    }
    if(dev_selecting && dev_cursor>=MF_SECTION_CHASE){
        chase=dev_cursor==MF_SECTION_CHASE;
        game.stage=MF_STAGE_LEVEL2_ENTRY;
        game.paused=0;
        dev_selecting=0;
        return;
    }
#endif
    if (dev_selecting) dev_target = dev_cursor;
    else if (dev_cursor == DEV_RESUME) game.paused = 0;
    else if (dev_cursor == DEV_SELECT) {
        dev_selecting = 1;
        dev_cursor = current_section;
    } else if (dev_cursor == DEV_RESTART) dev_target = current_section;
    else if (dev_cursor == DEV_GOD) game.god_mode ^= 1;
    else if (dev_cursor == DEV_REFILL) mf_dev_refill_health(&game);
    else if (dev_cursor == DEV_FREE_CAMERA) {
        dev_camera = game.camera;
        clear_text();
        overlay = -1;
    }
    else {
        unsigned shortcut[2] = {MF_X, 0};
        mf_dev_stage_skip(&game, shortcut);
    }
}
/* Cull distant sprites before their world offsets reach VDP1 coordinates. */
static int dev_camera_visible(int screen_x)
{
    return dev_camera < 0 || (screen_x >= -192 && screen_x <= 512);
}

static void dev_camera_input(unsigned held, unsigned pressed)
{
    int direction = !!(held & MF_RIGHT) - !!(held & MF_LEFT);
    if (pressed & (MF_B | MF_START)) {
        dev_camera = -1;
        clear_text();
        return;
    }
    dev_camera += direction * ((held & MF_A) ? 8 : 2);
    if (dev_camera < 0) dev_camera = 0;
    int maximum=MF_WORLD_CAMERA_MAX;
#if MF_MEGA_ARCADE
    if(game.in_arcade)maximum=MF_ARCADE_CAMERA_MAX;
#if MF_ARCADE_HYBRID
    if(stage2_owned)maximum=MF_WS_CAMERA_MAX/MF_WS_SCALE;
    else if (game.stairwell) dev_camera=maximum=game.camera;
    else if(game.rooftop)maximum=MF_ROOF_CAMERA;
    else if(game.casino)maximum=game.penthouse?0:MF_CASINO_CAMERA;
    else if (game.in_arcade) {
        maximum=MF_HYBRID_END-320;
        if (game.camera_floor == MF_DANCE_CAMERA_MIN && dev_camera < game.camera_floor)
            dev_camera = game.camera_floor;
        if (pressed & MF_C) jo_printf(1, 22, "HYBRID STRIPS %02d", (int)mf_hybrid_cycle());
    }
#endif
#endif
    if (dev_camera > maximum) dev_camera = maximum;
}
#endif

static int explosion=-1,spark_explosion;
static int street[5],buck[MF_BUCK_FRAMES],chuck[MF_BUCK_FRAMES],enemy[MF_ENEMY_FRAMES],bat[2][MF_BAT_FRAMES],bat_legs,air_legs[3],normal_lower[MF_NORMAL_LOWERS],torch_art[2][3],flame[4],embers[2],charge_cue,drum[3],shadow,spark,bar,panel;
#if MF_VEHICLE_AMBUSH
static int vehicle_sprite;
#endif
static jo_palette street_palette,buck_palette,chuck_palette,enemy_palette,burn_palette,fire_palette;
#if MF_ENEMY_SPRITE_BANKS
#if MF_ARCADE_HYBRID
jo_palette *mf_vic_colors(void){return &burn_palette;}
#endif
void mf_restore_burn_colors(void)
{
    for(int i=0;i<255;i++) {
        unsigned c=enemy_palette.data[i];unsigned r=(c&31)+10,g=((c>>5)&31)+3,b=((c>>10)&31)/2;
        if(r>31)r=31;
        if(g>31)g=31;
        burn_palette.data[i]=0x8000|r|(g<<5)|(b<<10);
    }
}
#endif

static int asset_error,asset_stage,asset_index;
#if MF_ENEMY_SPRITE_BANKS
static unsigned bank_actual_defs,bank_expected_defs,bank_actual_bytes,bank_expected_bytes;
#endif
#if MF_SPRITE_GALLERY && !MF_ARCADE_HYBRID
static int asset_diagnostic_view;
#endif
static char asset_item[16];
static int core_init_complete;
static void asset_failure(int code,const char *name,int index)
{
    int i;
    if(asset_error)return;
    asset_error=code;asset_index=index;
    for(i=0;i<15 && name[i];i++)asset_item[i]=name[i];
    asset_item[i]=0;
}
static int create_palette(jo_palette *palette,int code)
{
    if(palette->data)return 1;
    palette->id=-1;palette->data=JO_NULL;jo_create_palette(palette);
    if(!palette->data || palette->id<0 || palette->id>=8) {
        asset_failure(code,"PALETTE",0);return 0;
    }
    return 1;
}
static int load_indexed(const char *name,int index)
{
    int id=jo_sprite_add_tga(JO_ROOT_DIR,name,1);
    if(id<0)asset_failure(asset_stage,name,index);
    return id;
}
static void draw_asset_diagnostics(void)
{
    jo_print(1,2,asset_error?"ASSET INITIALIZATION FAILED":"ASSET INITIALIZATION OK");
    jo_printf(1,4,"ASSET E%03d ITEM %s I%d",asset_error,asset_item,asset_index);
    jo_printf(1,5,"JO CORE%d STREET NAMES%d",core_init_complete,
        mf_street_diagnostics()->root_executable>=0 && mf_street_diagnostics()->root_street>=0);
    mf_street_diagnostic_draw(7);
    jo_printf(1,17,"MUSIC READY%d",mf_music_ready());
    jo_printf(1,19,"VDP2 %d  GALLERY %d",MF_VDP2_STREET,MF_SPRITE_GALLERY);
#if MF_LEVEL1_PROGRESSION && MF_VDP2_STREET
    if (!asset_error) jo_print(1,20,arcade_hud_map ? "HUD NBG0 READY" : "HUD STOCK FALLBACK");
#endif
    jo_printf(1,21,"SHA 1/2 %.20s",MF_BUILD_COMMIT);
    jo_printf(1,22,"SHA 2/2 %.20s",sizeof(MF_BUILD_COMMIT)>20?MF_BUILD_COMMIT+20:"");
    jo_printf(1,23,"SRC %.12s",MF_BUILD_SOURCE);
#if MF_ENEMY_SPRITE_BANKS
    if(asset_error==733) {
        jo_printf(1,24,"DEFS ACT %u EXP %u",bank_actual_defs,bank_expected_defs);
        jo_printf(1,25,"BYTES ACT %u EXP %u",bank_actual_bytes,bank_expected_bytes);
    }
#endif
    if(!asset_error)jo_print(1,25,"C RETURN TO GALLERY");
}
static volatile unsigned int vblanks;
static unsigned int last_vblank,last_input_vblank=~0u,pending[2];
static mf_input sampled_input[2];
enum { RESET_CHORD = MF_START | MF_A | MF_B | MF_C };
#if MF_ARCADE_HYBRID
#include "stairwell_input.h"
static stair_history stair_inputs;
static unsigned stair_dynamic;
#if !MF_DEV_MODE
static unsigned stair_lost;
#endif
#endif
static volatile unsigned reset_requested;
static unsigned reset_armed[2];

static void poll_reset_chord(void)
{
    unsigned port;
#if MF_ARCADE_HYBRID
    unsigned pads[2];
#endif

    /* Jo's peripheral callback runs first. Latch short presses even while
       the main thread is in a synchronous disc or sound startup operation. */
    for (port = 0; port < 2; ++port) {
        mf_input input = mf_input_read_port(port);
#if MF_ARCADE_HYBRID
        pads[port]=stair_pack(input.held,input.pressed,input.connected);
#endif
        if (!input.connected) {
            reset_armed[port] = 0;
        } else if ((input.held & RESET_CHORD) != RESET_CHORD) {
            reset_armed[port] = 1;
        } else if (reset_armed[port]) {
            reset_armed[port] = 0;
            reset_requested = 1;
        }
    }
#if MF_ARCADE_HYBRID
    stair_publish(&stair_inputs,vblanks+1,pads[0],pads[1]);
#endif
}

static void clock_tick(void)
{
    ++vblanks;
#if MF_ARCADE_HYBRID && MF_DEV_MODE
    if(stair_meter && !(JO_VDP1_EDSR&2u))++stair_busy;
#endif
    mf_perf_vblank();
#if MF_LEVEL1_PROGRESSION && MF_VDP2_STREET && defined(__sh__)
    if (arcade_hud_map && (JO_VDP2_TVSTAT & 8u)) mf_hud_commit(&arcade_hud, arcade_hud_map);
#endif
#if MF_CITY_NEON
    #if MF_LEVEL2_WINGSUIT
    if(!stage2_owned)
    #endif
#if MF_MEGA_ARCADE
    if(!arcade_background)
#endif
    mf_street_animate(vblanks);
#endif
}
static int load(const char *name)
{
    int id=jo_sprite_add_tga(JO_ROOT_DIR,name,JO_COLOR_RGB(255,0,255));
    if(id<0)asset_failure(asset_stage,name,0);
    return id;
}
#if MF_LEVEL1_PROGRESSION
static int load_heavy_textures(void)
{
    int size=0,ok=0;
    char *file=jo_fs_read_file_in_dir("HEAVY.BIN","COMBAT",&size);
    if(!file)return 0;
    if(size==MF_HEAVY_BYTES) {
        int offset=0;
        ok=1;
        for(int i=0;i<MF_HEAVY_TEXTURES;i++) {
            jo_img image;
            image.width=mf_heavy_width(i%3);
            image.height=mf_heavy_height(i%3);
            image.data=(jo_color *)(file+offset);
            if(jo_sprite_add(&image)!=MF_HEAVY_FIRST_ID+i) {
                ok=0;
                break;
            }
            offset+=image.width*image.height*2;
        }
        slDMAWait();
    }
    jo_free(file);
    return ok;
}
#if MF_RAT_BIRDS
static int load_rat_textures(void)
{
    int size=0,offset=0;
    char *file=jo_fs_read_file_in_dir("RATBIRD.BIN","COMBAT",&size);
    if(!file)return 0;
    if(size==MF_RAT_BYTES) {
        for(int i=0;i<MF_RAT_DEFS;i++) {
            jo_img_8bits image={.width=MF_RAT_WIDTH,
                .height=i==MF_RAT_SPLAT_FRAME?MF_RAT_SPLAT_HEIGHT:MF_RAT_HEIGHT,
                .data=JO_NULL};
            int id=jo_sprite_add_8bits_image(&image);
            if(id!=MF_RAT_FIRST_ID+i)break;
            /* Jo's allocator derives the next address from this storage
               exponent. The renderer supplies lookup mode explicitly. */
            __jo_sprite_pic[id].color_mode=MF_RAT_PACKED_MODE;
            int bytes=image.width*image.height/2;
            slDMACopy(file+offset,jo_sprite_get_raw_data(id),bytes);
            offset+=(bytes+31)&~31;
        }
        if(offset==MF_RAT_BYTES-MF_RAT_LUT_BYTES) {
            jo_img_8bits lut={.width=8,.height=4,.data=(unsigned char *)file+offset};
            int id=jo_sprite_add_8bits_image(&lut);
            if(id==MF_RAT_LUT_ID && !(__jo_sprite_def[id].adr&3u))
                offset+=MF_RAT_LUT_BYTES;
        }
        slDMAWait();
    }
    jo_free(file);
    return offset==MF_RAT_BYTES;
}
#endif

#endif

static const char *const drum_names[]={"DR0.TGA","DR1.TGA","DR2.TGA"};

#if MF_ARCADE_ENEMY_BANK
static int load_cans(int first,int count)
{
    jo_set_tga_default_palette(JO_NULL);
    for(int i=0;i<count;i++) {
        drum[i]=load(drum_names[i]);
        if(drum[i]!=first+i || jo_sprite_get_width(drum[i])!=32 ||
           jo_sprite_get_height(drum[i])!=48 || __jo_sprite_pic[drum[i]].color_mode!=COL_32K)return 0;
    }
    return 1;
}

int mf_load_arcade_cans(int first){return load_cans(first,3);}
#if MF_ARCADE_HYBRID
int mf_load_casino_can(int first){return load_cans(first,1);}
#endif
static int juice_sprite_id;
int mf_load_area_juice(int expected)
{
    int size=0,id=-1;
    char *pixels=jo_fs_read_file_in_dir("MJUICE.BIN","COMBAT",&size);
    if(pixels && size==MF_MULLET_JUICE_BYTES) {
        jo_img image={.width=MF_MULLET_JUICE_WIDTH,.height=MF_MULLET_JUICE_HEIGHT,.data=(jo_color *)pixels};
        id=jo_sprite_add(&image);
        slDMAWait();
    }
    if(pixels)jo_free(pixels);
    juice_sprite_id=id;
    return id==expected;
}

int mf_area_exterior_load(void)
{
    if(!mf_load_arcade_cans(MF_SHARED_DEFS))return 0;
    vehicle_sprite=load_indexed("MF88.TGA",0);
    if(vehicle_sprite!=MF_SHARED_DEFS+3 || jo_sprite_get_width(vehicle_sprite)*
       jo_sprite_get_height(vehicle_sprite)!=15360 || __jo_sprite_pic[vehicle_sprite].color_mode!=COL_256)return 0;
    return mf_load_area_juice(MF_MULLET_JUICE_ID) && load_rat_textures();
}
#endif

static void load_assets(void)
{
    int i;
    static const char *bu[]={"BU00.TGA","BU01.TGA","BU02.TGA","BU03.TGA","BU04.TGA","BU05.TGA","BU06.TGA","BU07.TGA","BU08.TGA","BU09.TGA","BU10.TGA","BU11.TGA","BU12.TGA","BU13.TGA","BU14.TGA"};
    jo_color *pixels;
    jo_img img;
#if MF_LEVEL1_PROGRESSION
    if(!mf_encounter_config_valid()){asset_failure(109,"ENCOUNTER CONFIG",0);return;}
#endif
    if(!create_palette(&street_palette,100))return;
    if(!mf_street_load(&street_palette,street)){asset_failure(110,"STREET",0);return;}
    if(!create_palette(&buck_palette,200))return;
    asset_stage=210;
    jo_set_tga_default_palette(&buck_palette);
    for(i=0;i<MF_BUCK_FRAMES;i++) {
        /* The pinned 8-bit TGA loader adds one to raw indices. Raw zero
           is our magenta key, so transparent palette index is one. */
/* PLAYERHURT BEGIN */
        #if MF_PLAYER_HURT
        if(i==8){buck[i]=-1;continue;}
/* PLAYERDEATH BEGIN */
#if MF_PLAYER_DEATH
        if(i==13){buck[i]=-1;continue;}
#endif
/* PLAYERDEATH END */
        #endif
/* PLAYERHURT END */
#if MF_ARCADE_FX
        if(i==1) {
            jo_set_tga_default_palette(JO_NULL);
            explosion=load("EXPLODE.TGA");
            jo_set_tga_default_palette(&buck_palette);
            buck[i]=-1;
            if(explosion<0 || jo_sprite_get_width(explosion)!=32 || jo_sprite_get_height(explosion)!=32)
                asset_failure(211,"EXPLODE.TGA",i);
            continue;
        }
#endif
#if MF_LEGACY_SPRITE_PHASE2
        buck[i]=-1; /* All fallback pieces are superseded; EXPLODE above stays. */
#else
        if(MF_HQ_JUMP && (i==11 || i==12 || i==14))buck[i]=-1;
        else buck[i]=load_indexed(bu[i],i);
#endif
        (void)bu;

    }
#if MF_LEGACY_SPRITE_CLEANUP
    /* No production input creates the old planted/aerial bat. Keep explicit
       invalid IDs instead of accidentally treating static zero as a sprite. */
    for(i=0;i<MF_BAT_FRAMES;i++)bat[0][i]=-1;
    bat_legs=-1;for(i=0;i<3;i++)air_legs[i]=-1;
#else
    for(i=0;i<MF_BAT_FRAMES;i++) {
        char name[12]="BT00.TGA";name[2]='0'+i/10;name[3]='0'+i%10;
        bat[0][i]=load_indexed(name,i);
    }
    bat_legs=load_indexed("LEGS.TGA",0);
    for(i=0;i<3;i++) {
        char name[12]="AL0.TGA";name[2]='0'+i;
        air_legs[i]=load_indexed(name,i);
    }
#endif
    for(i=0;i<MF_NORMAL_LOWERS;i++) {
#if MF_LEGACY_SPRITE_PHASE2
        normal_lower[i]=-1;continue;
#endif
        char name[12]="NL00.TGA";name[2]='0'+i/10;name[3]='0'+i%10;
/* PLAYERDEATH BEGIN */
#if MF_PLAYER_DEATH
        if(i==13){normal_lower[i]=-1;continue;}
#endif
/* PLAYERDEATH END */
        if(MF_HQ_JUMP && (i==11 || i==12 || i==14))normal_lower[i]=-1;
        else normal_lower[i]=load_indexed(name,i);
    }
    #if !MF_HQ_TORCH
    for(i=0;i<3;i++) {
        char name[12]="TU0.TGA";name[2]='0'+i;
        torch_art[0][i]=load_indexed(name,i);
    }
    #endif
    if(!create_palette(&chuck_palette,300))return;
    asset_stage=310;
    jo_set_tga_default_palette(&chuck_palette);
    for(i=0;i<MF_BUCK_FRAMES;i++) {
        char name[12]="CH00.TGA";
#if MF_LEGACY_SPRITE_PHASE2
        chuck[i]=-1;continue;
#endif
        name[2]='0'+i/10;name[3]='0'+i%10;
/* PLAYERHURT BEGIN */
        #if MF_PLAYER_HURT
        if(i==8){chuck[i]=-1;continue;}
/* PLAYERDEATH BEGIN */
#if MF_PLAYER_DEATH
        if(i==13){chuck[i]=-1;continue;}
#endif
/* PLAYERDEATH END */
        #endif
/* PLAYERHURT END */
        if(MF_HQ_JUMP && (i==11 || i==12 || i==14))chuck[i]=-1;
        else chuck[i]=load_indexed(name,i);
    }
#if MF_LEGACY_SPRITE_CLEANUP
    for(i=0;i<MF_BAT_FRAMES;i++)bat[1][i]=-1;
#else
    for(i=0;i<MF_BAT_FRAMES;i++) {
        char name[12]="CT00.TGA";name[2]='0'+i/10;name[3]='0'+i%10;
        bat[1][i]=load_indexed(name,i);
    }
#endif
    #if !MF_HQ_TORCH
    for(i=0;i<3;i++) {
        char name[12]="TC0.TGA";name[2]='0'+i;
        torch_art[1][i]=load_indexed(name,i);
    }
    #endif
    if(!create_palette(&enemy_palette,400))return;
    asset_stage=410;
    jo_set_tga_default_palette(&enemy_palette);
    for(i=0;i<MF_ENEMY_FRAMES;i++) {
        char name[12]="EN00.TGA";
        name[2]='0'+i/10;name[3]='0'+i%10;
/* CPHQ BEGIN */
        #if MF_CP_HQ_COMBAT
        enemy[i]=-1; /* Every existing state is covered by the shared HQ bank. */
        (void)name;
        #else
/* CPHQ END */
        enemy[i]=load_indexed(name,i);
/* CPHQ BEGIN */
        #endif
/* CPHQ END */

    }
    #if MF_CORPORATE_PUNK && !MF_ENEMY_SPRITE_BANKS
    asset_stage=415;
    if(!mf_corporate_load(&enemy_palette)){asset_failure(415,"CP TEXTURES",0);return;}
    #endif
    /* Palette-only warm flashes: no duplicated enemy texture bank. */
    if(!create_palette(&burn_palette,420))return;
#if !MF_ENEMY_SPRITE_BANKS
    for(i=0;i<255;i++) {
        unsigned c=enemy_palette.data[i];unsigned r=(c&31)+10,g=((c>>5)&31)+3,b=((c>>10)&31)/2;
        if(r>31)r=31;
        if(g>31)g=31;
        burn_palette.data[i]=0x8000|r|(g<<5)|(b<<10);
    }
#endif
    if(!create_palette(&fire_palette,500))return;
    asset_stage=510;jo_set_tga_default_palette(&fire_palette);
    for(i=0;i<4;i++) {
        char name[12]="FL0.TGA";name[2]='0'+i;
        flame[i]=load_indexed(name,i);
    }
    embers[0]=load_indexed("EM0.TGA",0);embers[1]=load_indexed("EM1.TGA",1);
    charge_cue=load_indexed("CHARGE.TGA",0);

    jo_set_tga_default_palette(JO_NULL);
    asset_stage=600;
#if !MF_ARCADE_ENEMY_BANK
    for(i=0;i<3;i++) drum[i]=load(drum_names[i]);
#endif
    shadow=load("SHADOW.TGA"); spark=load("HIT.TGA");
    /* Share one scratch allocation between the two sequential uploads. */
    enum {
        bar_width = 80, bar_height = 8,
        panel_width = MF_HUD_PANEL_WIDTH, panel_height = 40,
        bar_pixels = bar_width * bar_height,
        panel_pixels = panel_width * panel_height
    };
    pixels=jo_malloc((bar_pixels > panel_pixels ? bar_pixels : panel_pixels) * sizeof(*pixels));
    if(!pixels) {asset_failure(610,"HUD MEMORY",0);return;}
    img.width=bar_width; img.height=bar_height; img.data=pixels;
    for(i=0;i<bar_pixels;i++)
        pixels[i]=(i/bar_width==0 || i/bar_width==bar_height-1 || i%bar_width==0 || i%bar_width==bar_width-1)
            ?JO_COLOR_RGB(164,201,195):JO_COLOR_RGB(64,187,155);
    bar=jo_sprite_add(&img);
    if(bar<0)asset_failure(620,"HUD BAR",0);
    img.width=panel_width; img.height=panel_height;
    for(i=0;i<panel_pixels;i++)
        pixels[i]=(i/panel_width==0 || i/panel_width==panel_height-1)
            ?JO_COLOR_RGB(124,66,112):JO_COLOR_RGB(12,18,34);
    panel=jo_sprite_add(&img);
    if(panel<0)asset_failure(621,"HUD PANEL",0);
    jo_free(pixels);
    mf_music_init();
#if MF_SPRITE_GALLERY
    if(!asset_error && !mf_gallery_load(panel))asset_failure(700,"GALLERY",0);
#if MF_HQ_TORCH
    if(!asset_error && !mf_hq_torch_load(enemy_palette.id))asset_failure(710,"HQ TORCH",0);
#if MF_HQ_JUMP
    if(!asset_error && !mf_hq_jump_load())asset_failure(720,"HQ JUMP",0);
/* PLAYERHURT BEGIN */
#if MF_PLAYER_HURT
    if(!asset_error && !mf_player_hurt_load())asset_failure(721,"HQ HURT",0);
/* PLAYERDEATH BEGIN */
#if MF_PLAYER_DEATH
    if(!asset_error && !mf_player_death_load())asset_failure(722,"HQ DEATH",0);
#endif
/* PLAYERDEATH END */
#endif
/* PLAYERHURT END */
#endif
#endif
#if MF_PUNCH_COMBO
    if(!asset_error && !mf_cross_load())asset_failure(730,"CROSS",0);
#if MF_ARCADE_FX
    if(!asset_error && (jo_get_last_sprite_id()+1!=MF_FX_DEFINITIONS-MF_RICKY_EXTRA_DEFS-3*MF_ARCADE_ENEMY_BANK-(MF_ENEMY_SPRITE_BANKS?MF_ENEMY_CP_DEFS:0) ||
                       mf_animation_texture_bytes()!=MF_FX_TEXTURE_BYTES-MF_RICKY_EXTRA_BYTES-MF_ENEMY_DEFERRED_BYTES-MF_DEFERRED_DRUM_BYTES))
        asset_failure(731,"FX BUDGET",0);
#endif
#endif
#if MF_ARCADE_ENEMY_BANK
    if(!asset_error && (!load_heavy_textures() || jo_get_last_sprite_id()+1!=MF_SHARED_DEFS ||
       mf_animation_texture_bytes()!=MF_SHARED_BYTES || !mf_area_exterior_load()))
        asset_failure(738,"AREA PREFIX",0);
    mf_roxie_palette(&buck_palette,&chuck_palette);
#else
#if MF_VEHICLE_AMBUSH
    if(!asset_error){
        asset_stage=736;
        jo_set_tga_default_palette(JO_NULL);
        vehicle_sprite=load_indexed("MF88.TGA",0);
    }
#endif
#if MF_LEVEL1_PROGRESSION
    if(!asset_error) {
        int size=0;
        char *pixels=jo_fs_read_file_in_dir("MJUICE.BIN","COMBAT",&size);
        int id=-1;
        if(pixels && size==MF_MULLET_JUICE_BYTES) {
            jo_img image;
            image.width=MF_MULLET_JUICE_WIDTH;
            image.height=MF_MULLET_JUICE_HEIGHT;
            image.data=(jo_color *)pixels;
            id=jo_sprite_add(&image);
        }
        if(pixels)jo_free(pixels);
        if(id!=MF_MULLET_JUICE_ID)asset_failure(737,"MULLET JUICE",id);
    }
    if(!asset_error && !load_heavy_textures())asset_failure(738,"HEAVY KNOCKBACK",0);
#if MF_RAT_BIRDS
    if(!asset_error && !load_rat_textures())asset_failure(739,"RAT-BIRDS",0);
#endif
#endif
#endif
#if MF_ENEMY_SPRITE_BANKS
#if MF_RICKY_ENEMY
#if MF_ARCADE_HYBRID && MF_LEVEL2_WINGSUIT
    if(stage2_owned)mf_ricky_restore_palette();
    else
#endif
    if(!asset_error && !mf_ricky_palette(&buck_palette,&chuck_palette))asset_failure(734,"RICKY PALETTE",0);
#if MF_BRUCE_RUNTIME
    mf_bruce_use_palette(&buck_palette);
#endif
    const mf_enemy_bank_spec *boot_bank=&mf_ricky_bank_spec;
#else
    const mf_enemy_bank_spec *boot_bank=&mf_corporate_bank_spec;
#endif
    if(!asset_error && !mf_enemy_bank_boot(boot_bank,&enemy_palette))
        asset_failure(732,"ENEMY BANK",mf_enemy_bank_diagnostics()->error);
    if(!asset_error) {
    mf_restore_burn_colors();
        unsigned actual_defs=jo_get_last_sprite_id()+1;
        unsigned actual_bytes=mf_animation_texture_bytes();
#if MF_ARCADE_ENEMY_BANK
        /* The accounting query includes the entire exterior prefix, including
           the area-owned car, plus the installed street enemy bank. */
        unsigned expected_defs=MF_ENEMY_PREFIX_DEFS+boot_bank->definitions;
        unsigned expected_bytes=MF_ENEMY_PREFIX_BYTES+boot_bank->bytes;
#else
        unsigned expected_defs=MF_FX_DEFINITIONS+MF_VEHICLE_AMBUSH+MF_PICKUP_DEFS+MF_HEAVY_PREFIX_DEFS+MF_RAT_PREFIX_DEFS;
        unsigned expected_bytes=MF_FX_TEXTURE_BYTES+MF_PICKUP_BYTES+MF_HEAVY_PREFIX_BYTES+MF_RAT_PREFIX_BYTES;
#endif
        if(actual_defs!=expected_defs || actual_bytes!=expected_bytes) {
            bank_actual_defs=actual_defs;
            bank_expected_defs=expected_defs;
            bank_actual_bytes=actual_bytes;
            bank_expected_bytes=expected_bytes;
            asset_failure(733,"BANK BUDGET",0);
        }
    }
#endif
#if MF_PARALLAX_DEMO
#if MF_ARCADE_HYBRID
    boot_bytes=0;
#endif
    if(!asset_error && !mf_parallax_load())asset_failure(800,"PARALLAX",mf_parallax_error());
#endif
#endif
}
static int depth_key(int ground,int tag) {return 650-2*ground+tag;}
#if MF_LEVEL1_PROGRESSION
#include "mullet_juice_draw.h"
#endif
static void draw_shadow(int x,int ground,int height)
{
    int scale=65536-height*180;
    jo_sprite_change_sprite_scale_xy_fixed(scale,65536);
    jo_sprite_draw3D(shadow,x-160,ground-2-120,400);
    jo_sprite_restore_sprite_scale();
}
static void health_bar(int x,int y,int width,int value,int maximum)
{
    int fill=width*value/maximum;
    jo_sprite_change_sprite_scale_xy_fixed(width*65536/MF_HUD_PANEL_WIDTH,8*65536/40);
    jo_sprite_draw3D(panel,x+width/2-160,y+4-120,185);
    if(fill>0) {
        jo_sprite_change_sprite_scale_xy_fixed(fill*65536/80,65536);
        jo_sprite_draw3D(bar,x+fill/2-160,y+4-120,180);
    }
    jo_sprite_restore_sprite_scale();
}
#if MF_LEVEL1_PROGRESSION
static void fuel_gauge(int x,const mf_flame_fuel *fuel)
{
    enum { segments=6, width=11, stride=13, top=35, bottom=40 };
    int filled=(fuel->amount*segments+MF_FUEL_CAPACITY-1)/MF_FUEL_CAPACITY;
    int low=fuel->amount<=MF_FUEL_RESTART || !mf_fuel_can_start(fuel);
    jo_color lit=low?JO_COLOR_RGB(255,120,16):JO_COLOR_RGB(255,207,48);
    jo_color empty=low?JO_COLOR_RGB(88,37,24):JO_COLOR_RGB(40,37,44);
    SPR_ATTR attr=SPR_ATTRIBUTE(No_Texture,No_Palet,No_Gouraud,CL32KRGB,sprPolygon);
    for(int i=0;i<segments;i++,x+=stride) {
        FIXED left=jo_int2fixed(x-JO_TV_WIDTH_2);
        FIXED right=jo_int2fixed(x+width-1-JO_TV_WIDTH_2);
        FIXED y0=jo_int2fixed(top-JO_TV_HEIGHT_2);
        FIXED y1=jo_int2fixed(bottom-JO_TV_HEIGHT_2);
        FIXED corners[4][2]={{left,y0},{right,y0},{right,y1},{left,y1}};
        attr.colno=i<filled?lit:empty;
        slDispSprite4P(&corners[0][0],jo_int2fixed(180),&attr);
    }
}
#endif
static void draw_anchored(int sprite,int x,int y,const short *anchor,int facing,int depth)
{
    jo_sprite_draw3D2(sprite,x-(facing>0?anchor[0]:jo_sprite_get_width(sprite)-anchor[0]),y-anchor[1],depth);
}
#if MF_LEVEL1_PROGRESSION
/* Use the same compositor offset for the scenery, sprites and HUD. */
static int victory_display(void)
{
    static int previous;
    int fade=game.victory_state==MF_VICTORY_FADE && !game.paused ? game.victory_tick : 0;
#if MF_MEGA_ARCADE
    if(game.victory_state==MF_VICTORY_LOAD_ARCADE)fade=MF_VICTORY_FADE_TICKS;
    if(game.victory_state==MF_VICTORY_FADE_IN)fade=game.victory_tick;
#else
    if(game.victory_state==MF_VICTORY_INTERIOR)fade=MF_VICTORY_FADE_TICKS;
#endif
#if MF_ARCADE_HYBRID
    if(game.casino && game.casino_fade && !game.paused)
        fade=(game.casino_fade*MF_VICTORY_FADE_TICKS)/MF_CASINO_FADE_TICKS;
    if(game.rooftop && game.brion.state==BN_ESCAPE && game.brion.timer>36 && !game.paused)
        fade=(game.brion.timer-36)*MF_VICTORY_FADE_TICKS/MF_CASINO_FADE_TICKS;
    if(game.lift>MF_LIFT_ASCEND && !game.paused)
        fade=(game.lift-MF_LIFT_ASCEND)*MF_VICTORY_FADE_TICKS/(MF_LIFT_END-MF_LIFT_ASCEND);
    if(game.stair_fade)fade=game.stair_fade*MF_VICTORY_FADE_TICKS/MF_STAIR_FADE_TICKS;
#endif
    if(fade!=previous) {
        if(fade) {
            short offset=(short)(-256*fade/MF_VICTORY_FADE_TICKS);
            jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,offset,offset,offset);
        }else jo_disable_all_screen_color_filter();
        previous=fade;
    }
    return fade==MF_VICTORY_FADE_TICKS;
}
#endif

static int actor_screen_y(int x,int lane,int camera)
{
#if MF_MEGA_ARCADE
    if(game.in_arcade)return lane;
#endif
    return mf_world_screen_y(x,lane,camera);
}

#if MF_ARCADE_HYBRID
#include "stairwell_draw.h"
#if MF_DEV_MODE
static void stair_display(unsigned now,int active)
{
    static unsigned base,previous,frames,peak,high,busy,lost,ticks,reject,shown;
    if(!active || !stair_meter || game.paused){
        if(shown){
            jo_clear_screen_line(8);jo_clear_screen_line(9);jo_clear_screen_line(10);
            shown=0;
        }
        frames=0;
        return;
    }
    if(!frames){
        base=previous=now;
        busy=stair_busy;lost=stair_lost;ticks=stair_ticks;reject=stair_rejected;
        peak=high=0;
    }
    unsigned gap=now-previous;
    previous=now;
    if(gap>peak)peak=gap;
    if(stair_submitted>high)high=stair_submitted;
    ++frames;
    unsigned span=now-base;
    if(span<60)return;
    unsigned rate=frames-1;
    jo_printf(1,8,"FPS%2u SIM%2u MISS%3u MAX%2u DYN%u  ",rate*60/span,
              (stair_ticks-ticks)*60/span,span>rate?span-rate:0,peak,stair_dynamic);
    jo_printf(1,9,"STAIR%3u CULL%3u PEAK%3u     ",stair_submitted,
              stair_cache->count-stair_submitted,high);
    jo_printf(1,10,"BUSY%3u REJ%3u DROP%3u        ",stair_busy-busy,stair_rejected-reject,stair_lost-lost);
    shown=1;
    base=now;frames=1;peak=high=0;
    busy=stair_busy;lost=stair_lost;ticks=stair_ticks;reject=stair_rejected;
}
#endif
#endif

#if MF_ARCADE_HYBRID
/* SV00..19. Anchor is measured from texture left, including side padding. */
static __attribute__((noinline,optimize("Os"))) void vic_sprite(int pose,int x,int y,int d,int z)
{
    static const signed char pivot[]={15,19,31,19,27,7,19,23,6,7,5,7,4,25,61,73,-60};
    int id=MF_CASINO_HANK_FIRST+MF_HANK_DEFS+pose;
    int left=pose>=17?0:pivot[pose];
    jo_sprite_draw3D2(id,x-(d>0?left:jo_sprite_get_width(id)-left),y-jo_sprite_get_height(id),z);
}
static __attribute__((noinline,optimize("Os"))) void draw_vic(const mf_enemy *e,int x,int y,int smash)
{
    int d=e->facing,t=e->timer,pose=0,z=depth_key(y,0);
    jo_sprite_set_palette(5);
    switch(e->state){
    case MF_ENEMY_WALK:pose=1+e->walk/8;break;
    case MF_ENEMY_WINDUP:
        pose=smash?(t>6?9:10):(t>9?5:6);
        if(pose==10)vic_sprite(16,x,y-68,d,z+1);
        break;
    case MF_ENEMY_ACTIVE:
        pose=smash?(e->hit_done?11:12):7;
        if(pose==11){
            vic_sprite(17,x+75*d,y-44,d,z-2);
            vic_sprite(18,x+61*d,y-18,d,z-2);
            vic_sprite(19,x+71*d,y-32,d,z-2);
        }
        break;
    case MF_ENEMY_RECOVER:pose=smash?0:8;break;
    case MF_ENEMY_HURT:pose=13;break;
    case MF_ENEMY_DYING:
        pose=t>MF_HANK_DOWN-6?13:t>MF_HANK_DOWN-12?14:15;
        break;
    }
    vic_sprite(pose,x,y,d,z);
}

/* HK00..18 live immediately after the two casino pickups. */
static void hank_sprite(int pose,int x,int y,int z)
{
    int id=MF_CASINO_HANK_FIRST+pose;
    jo_sprite_draw3D2(id,x-jo_sprite_get_width(id)/2,y-jo_sprite_get_height(id),z);
}
static void draw_hank(const mf_enemy *e,int x,int y)
{
    int pose=0,t=e->timer,d=e->facing,z=depth_key(y,0);
    jo_sprite_set_palette(3);
    switch(e->state){
    case MF_ENEMY_WALK: pose=1+e->walk/9;break;
    case MF_ENEMY_WINDUP: pose=t>MF_HANK_AIM?4:5;break;
    case MF_ENEMY_ACTIVE:
        pose=6;
        hank_sprite(8,x+2*d,y-54,z-1);
        break;
    case MF_ENEMY_RECOVER: pose=7;break;
    case MF_ENEMY_HURT: pose=t>9?10:11;break;
    case MF_ENEMY_DYING:{
        int age=MF_HANK_DOWN-1-t;
        pose=age<9?12:age<15?13:14;
        if(age>=9){
            int u=age-9;
            if(u>30)u=30;
            int h=4+((30-u)*(65*30+201*u))/900;
            hank_sprite(15+u/10,x-d*(36+3*u),y-h,z-1);
        }
        x-=d*(age<9?10:age<15?33:49);
        break;
    }
    }
    hank_sprite(pose,x,y,z);
}
#endif
#if MF_ARCADE_HYBRID
#include "brion_draw.h"
#endif
static void draw_game(void)
{
    MF_PERF_BEGIN(render_start);
    int i,j,x,y,depth,mode;
#if !(MF_LEVEL1_PROGRESSION && MF_VDP2_STREET)
    int engaged;
#endif
    int camera = game.camera;
#if MF_ARCADE_HYBRID
    unsigned winners=game.beach.results ? game.beach.result_actors & ~game.beach.losers : 0;
    if(winners && !mf_roxie_victory_begin(&game))winners=0;
#endif
#if MF_LEVEL1_PROGRESSION
    if(victory_display()) {
        MF_PERF_END(MF_PERF_RENDER,render_start);
        return;
    }
#endif
#if MF_DEV_MODE
    if (dev_camera >= 0) camera = dev_camera;
#endif
#if MF_ARCADE_HYBRID
    if(game.stairwell) {
        if(!stair_cache)return;
        /* Enable only with auto-draw live and CEF already set. Never
           spin on a stopped VDP1 during the bank exchange. */
        if(!stair_dynamic && !game.stair_fade && mf_enemy_bank_ready() &&
           (JO_VDP1_EDSR&2u))stair_dynamic=slDynamicFrame(ON)!=0;
        mf_parallax_stair_draw(game.stair_camera_x,game.camera);
        stairwell_draw(game.stair_camera_x,game.camera);
    }
    else
#endif
    mf_street_draw(street,street_palette.id,camera);
#if MF_ARCADE_HYBRID
    if(game.penthouse)mf_parallax_lift(game.lift);
    if (game.in_arcade && !game.stairwell && !game.casino && mf_enemy_bank_current() == &mf_arcade_bank_spec) {
        mf_hybrid_draw(camera,game.dance_floor_light_tick);
        if(game.beach.phase==BEACH_INTRO)mf_beach_title(game.beach.intro);
        if(game.beach.phase==BEACH_PLAY)mf_beach_draw(camera,&game.beach);
    }
#endif
#if MF_MEGA_ARCADE
    if(!game.in_arcade) {
#endif
#if MF_VEHICLE_AMBUSH
    if(game.vehicle_dir
#if MF_DEV_MODE
       && dev_camera_visible(game.vehicle_x-camera)
#endif
    ){
        int ground=actor_screen_y(game.vehicle_x,game.vehicle_lane,camera);
        jo_sprite_set_palette(street_palette.id);
        if(game.vehicle_dir<0)jo_sprite_enable_horizontal_flip();
        jo_sprite_draw3D2(vehicle_sprite,game.vehicle_x-camera-96,ground-68,depth_key(ground,0));
        jo_sprite_disable_horizontal_flip();
    }
#endif
#if MF_LEVEL1_PROGRESSION
#if MF_EUGENE_COMBAT
    draw_mullet_juice(&game,camera,drum[0],juice_sprite_id,spark);
#else
    draw_mullet_juice(&game,camera,drum[0],MF_MULLET_JUICE_ID,spark);
#endif
#if MF_RAT_BIRDS
    for(int i=0;i<MF_RAT_CAPACITY;i++) {
        const mf_rat_bird *bird=&game.flock.birds[i];
        if(bird->state==MF_RAT_ABSENT)continue;
        int x=mf_rat_screen_x(bird,camera,MF_SCALE),wx=bird->x/MF_SCALE;
        if(x<=-MF_RAT_FLIGHT_HALF_WIDTH || x>=320+MF_RAT_FLIGHT_HALF_WIDTH)continue;
        int ground=actor_screen_y(wx,bird->lane,camera);
        mf_rat_bird_draw(bird,x,ground,depth_key(ground,0));
    }
#endif
#endif
    mf_draw_drums(&game,camera,drum,spark,explosion,draw_shadow);
#if MF_ARCADE_HYBRID
    }
    if(!game.in_arcade || (game.casino && mf_enemy_bank_current()==&mf_casino_bank_spec)){

    if(game.casino)for(int slot=0;slot<MF_ENEMIES;slot++){
        const mf_eugene_shot *photo=&game.photo[slot];
        if(!photo->life)continue;
        int ground=photo->y/256;
        jo_sprite_set_palette(3);
        if(photo->facing<0)jo_sprite_enable_horizontal_flip();
        hank_sprite(9,photo->x/256-camera,ground-57,depth_key(ground,-1));
        jo_sprite_disable_horizontal_flip();
    }
#endif
    for(j=0;j<MF_ENEMIES;j++) {
        mf_enemy *e=&game.enemies[j];int frame=mf_enemy_frame(&game,j);
        x=e->x/256-camera;y=actor_screen_y(e->x/256,e->y/256,camera);
        if(e->state==MF_ENEMY_ABSENT || x<-100 || x>420)continue;
#if MF_RICKY_ENEMY
        draw_shadow(x,y,game.enemy_class[j]==MF_ENEMY_RICKY && game.ricky_jump[j].active && e->state==MF_ENEMY_ACTIVE?24+game.ricky_jump[j].height:0);
#else
        draw_shadow(x,y,0);
#endif
        if(e->facing<0)jo_sprite_enable_horizontal_flip();
#if MF_ARCADE_HYBRID
        if(game.casino){
            if(game.enemy_class[j]==MF_ENEMY_SLIC_VIC)draw_vic(e,x,y,game.vic_smash[j]);
            else draw_hank(e,x,y);
        }else
#endif
        {
            jo_sprite_set_palette(e->fire_flash?burn_palette.id:enemy_palette.id);i=enemy[frame];
            #if MF_RICKY_ENEMY
            if(game.enemy_class[j]==MF_ENEMY_RICKY)mf_ricky_draw(&game,j,x,y,depth_key(y,0));
            else
            #endif
            #if MF_CORPORATE_PUNK
            if(!mf_corporate_draw(&game,j,x,y,depth_key(y,0)))
            #endif
            jo_sprite_draw3D2(i,x-(e->facing>0?enemy_anchor[frame][0]:jo_sprite_get_width(i)-enemy_anchor[frame][0]),
                             y-enemy_anchor[frame][1]-MF_CORPORATE_PUNK,depth_key(y,0));
        }
        jo_sprite_disable_horizontal_flip();
        if(e->burn && e->hp>0){
            jo_sprite_set_palette(fire_palette.id);
            jo_sprite_draw3D2(embers[(game.ticks/4)%2],x-13,y-58,depth_key(y,-1));
            jo_sprite_draw3D2(embers[(game.ticks/4+1)%2],x+7,y-42,depth_key(y,-1));
        }
    }
#if MF_BRUCE_RUNTIME
    if(game.bruce.active && mf_enemy_bank_current()==&mf_bruce_bank_spec) {
        x=game.bruce.x/256-camera;
        y=actor_screen_y(game.bruce.x/256,game.bruce.y/256,camera);
        if(x>=-112 && x<=432) {
            draw_shadow(x,y,game.bruce.height);
            mf_bruce_draw(&game.bruce,x,y,depth_key(y,0));
            if(game.bruce.impact)
                jo_sprite_draw3D2(spark,x-16,y-24,depth_key(y,-1));
        }
    }
#endif
#if MF_MEGA_ARCADE
    }
#endif
#if MF_ARCADE_ENEMY_BANK
#if MF_EUGENE_COMBAT
#if MF_ARCADE_HYBRID
    if(game.rooftop && game.brion.active && mf_enemy_bank_current()==&brion_bank)
        brion_draw(&game.brion,game.brion.x/256-camera,game.brion.y/256);
    if(game.casino && !game.rooftop && mf_enemy_bank_current()==&mf_casino_bank_spec){
        jo_sprite_restore_sprite_scale();
        jo_sprite_disable_horizontal_flip();
        draw_mullet_juice(&game,camera,drum[0],juice_sprite_id,spark);
    }
    if(!game.stairwell && !game.casino)
#endif
    draw_arcade_props(&game,camera,drum,juice_sprite_id,spark,explosion,draw_shadow);
#endif
    if(game.in_arcade && mf_enemy_bank_current()==&mf_arcade_bank_spec
#if MF_ARCADE_HYBRID
       && !game.stairwell
#endif
    ) {
#if MF_ROXIE_COMBAT
        mf_roxie_draw_combat(&game,camera);
#if MF_EUGENE_COMBAT
        mf_eugene_draw_combat(&game,camera);
#endif
#else
        mf_roxie_draw(game.ticks,camera,game.debug && game.ticks%120u<4);
#endif
    }
#endif
#if MF_ARCADE_HYBRID
    if(game.stairwell)for(int slot=0;slot<MF_ENEMIES;slot++){
        const mf_enemy *e=&game.enemies[slot];
        if(e->state==MF_ENEMY_ABSENT)continue;
        mf_stair_actor at=game.stair_enemy[slot];
        mf_stair_point feet=mf_stairwell_feet(at);
        int sx=mf_stair_screen_x(feet.x,feet.depth)-game.stair_camera_x;
        int sy=mf_stair_screen_y(feet.depth,feet.elevation)+game.camera;
        int flight=game.enemy_class[slot]==MF_ENEMY_STAIR_RAT?
            game.stair_flight[slot].z/MF_STAIR_RAT_Z_UNIT-feet.elevation:0;
        if(sx<-80 || sx>400 || sy-flight<-16 || sy-flight>320)continue;
        int key=mf_stair_actor_key(at)-slot;
        if(sy>=-16 && sy<=256)jo_sprite_draw3D(shadow,sx-160,sy-122,key+2);
        if(game.enemy_class[slot]==MF_ENEMY_RICKY){
            if(e->facing<0)jo_sprite_enable_horizontal_flip();
            mf_ricky_draw(&game,slot,sx,sy,key);
            jo_sprite_disable_horizontal_flip();
        }else{
            mf_rat_bird bird={.vx=e->facing,.age=e->walk,
                .height=flight,
                .state=e->state==MF_ENEMY_DYING?(flight?MF_RAT_FALL:MF_RAT_SPLAT):
                       e->state==MF_ENEMY_ACTIVE?MF_RAT_SWOOP:
                       e->state==MF_ENEMY_WINDUP || e->state==MF_ENEMY_HURT?MF_RAT_FALL:MF_RAT_STAGE};
            if(bird.state==MF_RAT_SWOOP)bird.age=0;
            mf_rat_bird_draw(&bird,sx,sy,key);
        }
    }
#endif
    for(j=0;j<MF_PLAYERS;j++) {
        mf_player *p=&game.players[j];int frame=mf_player_frame(&game,j);
        const short (*anchor)[2]=j?chuck_anchor:buck_anchor;
        if(!p->active)continue;
        x=p->x/256-camera;
        y=actor_screen_y(p->x/256,p->y/256,camera);
#if MF_ARCADE_HYBRID
        if(game.lift>MF_LIFT_OPEN){
            if(game.lift>=MF_LIFT_BOARD || !p->health)continue;
            int t=game.lift-MF_LIFT_OPEN;
            x+=((game.players[1].active && game.players[1].health?150+20*j:160)-x)*t/(MF_LIFT_BOARD-MF_LIFT_OPEN);
            y+=(168-y)*t/(MF_LIFT_BOARD-MF_LIFT_OPEN);
        }
#endif
        int actor_depth=depth_key(y,0);
#if MF_ARCADE_HYBRID
        if(game.stairwell) {
            mf_stair_point at=mf_stairwell_feet(game.stair_actor[j]);
            x=mf_stair_screen_x(at.x,at.depth)-game.stair_camera_x;
            y=mf_stair_screen_y(at.depth,at.elevation)+game.camera;
            actor_depth=mf_stair_actor_key(game.stair_actor[j])-j;
        }
#endif
#if MF_DEV_MODE
        if (!dev_camera_visible(x)) continue;
#endif
#if MF_ARCADE_HYBRID
        if(game.stairwell)jo_sprite_draw3D(shadow,x-160,y-122,actor_depth+2);
        else
#endif
        draw_shadow(x,y,p->height/256);
#if MF_ARCADE_HYBRID
        if(winners & (1u<<j)) {
            mf_beach_victory_draw(j,x,y,p->facing,actor_depth,mf_gallery_palette_id());
            continue;
        }
#if MF_PLAYER_DEATH
        if(game.beach.results && (game.beach.losers & game.beach.result_actors & (1u<<j))) {
            mf_player_results_kneel(p,j,x,y,actor_depth);
            continue;
        }
#endif
#endif
/* PLAYERHURT BEGIN */
#if MF_PLAYER_HURT
        int hurt_visible=p->health>0 && p->hurt>0;
#else
        int hurt_visible=0;
#endif
/* PLAYERHURT END */
        if(
#if MF_BRUCE_RUNTIME
           game.street_spawns_suspended || p->x/256>=MF_BRUCE_LOT_RETURN ||
#endif
#if MF_LEVEL1_PROGRESSION
           game.heavy[j].direction ||
#endif
           hurt_visible || !p->health || !p->invulnerable || p->invulnerable>=112 || (game.ticks&4)) {
            if(p->facing<0)jo_sprite_enable_horizontal_flip();
#if MF_PLAYABLE_ANIMATION
/* PLAYERHURT BEGIN */
#if MF_PLAYER_HURT
/* PLAYERDEATH BEGIN */
#if MF_PLAYER_DEATH
#if MF_LEVEL1_PROGRESSION
            if(mf_player_heavy_draw(&game,j,x,y,actor_depth)) {
                /* The same root drives the air arc and recovery pose. */
            }else
#endif
            if(mf_player_death_draw(&game,j,x,y,actor_depth)) {
                /* Reuse the unmodified simulation defeat clock. */
            }else
#endif
/* PLAYERDEATH END */
            if(mf_player_hurt_draw(&game,j,x,y,actor_depth)) {
                /* Existing hurt and invulnerability clock; no simulation changes. */
            }else
#endif
/* PLAYERHURT END */
#if MF_HQ_JUMP
            if(mf_hq_jump_draw(&game,j,x,y,actor_depth)) {
                /* Pure phase selection; existing world root and shadow. */
            }else
#endif
#if MF_COMBAT_ANIMATION
            if(mf_combat_prototype_draw(&game,j,x,y,actor_depth)) {
                /* Limited high-detail key-pose study; simulation is untouched. */
            }else
#endif
            if(mf_player_animation_draw(&game,j,x,y,actor_depth)) {
                /* Complete high-detail idle/walk, same simulation root/depth. */
            }else
#endif
            if(p->torch && p->health && !p->hurt){
                int pose=p->torch==MF_TORCH_EQUIP?0:(p->torch==MF_TORCH_FIRE?1:2);
#if MF_HQ_TORCH
                mf_hq_torch_draw(&game,j,x,y,actor_depth);
                (void)pose;
                if(p->facing<0)jo_sprite_enable_horizontal_flip();
#else
                int lower=buck_lower_for_frame[p->moving?2+(p->walk/5)%6:0];
                jo_sprite_set_palette(buck_palette.id);
                draw_anchored(normal_lower[lower],x,y,normal_lower_anchor[lower],p->facing,actor_depth);
                jo_sprite_set_palette(j?chuck_palette.id:buck_palette.id);
                draw_anchored(torch_art[j][pose],x,y,j?chuck_torch_anchor[pose]:buck_torch_anchor[pose],p->facing,actor_depth-1);
                #endif
            }else if(p->bat && p->attack && p->health && !p->hurt) {
                frame=mf_bat_frame(p);
                jo_sprite_set_palette(buck_palette.id);
                if(p->attack_air && p->height){
                    int leg=air_lower_for_frame[frame];
                    draw_anchored(air_legs[leg],x,y-p->height/256,air_legs_anchor[leg],p->facing,actor_depth);
                }else draw_anchored(bat_legs,x,y,bat_legs_anchor,p->facing,actor_depth);
                jo_sprite_set_palette(j?chuck_palette.id:buck_palette.id);
                draw_anchored(bat[j][frame],x,y-p->height/256,j?chuck_bat_anchor[frame]:buck_bat_anchor[frame],p->facing,actor_depth-1);
#if MF_RUNNING_BAT_VISUALS
                if(game.running_bat[j].active)mf_running_bat_metal_draw(j,frame,x,y-p->height/256,p->facing,actor_depth-2);
#endif
            }else{
                int lower=j?chuck_lower_for_frame[frame]:buck_lower_for_frame[frame];
                jo_sprite_set_palette(buck_palette.id);
                draw_anchored(normal_lower[lower],x,y-p->height/256,normal_lower_anchor[lower],p->facing,actor_depth);
                i=j?chuck[frame]:buck[frame];jo_sprite_set_palette(j?chuck_palette.id:buck_palette.id);
                draw_anchored(i,x,y-p->height/256,anchor[frame],p->facing,actor_depth);
            }
            jo_sprite_disable_horizontal_flip();
        }
        /* Flame remains visible over the unchanged hurt pose and through
           invulnerability flicker, using exactly the collision eligibility. */
        if(mf_torch_active(p)) {
            int f=(game.ticks/3+j)%4;jo_sprite_set_palette(fire_palette.id);
            if(p->facing<0)jo_sprite_enable_horizontal_flip();
            draw_anchored(flame[f],x,y,flame_anchor[f],p->facing,actor_depth-2);
            jo_sprite_disable_horizontal_flip();
        }
    }
    for(j=0;j<MF_PLAYERS;j++)if(game.players[j].charge>=MF_TORCH_CUE_TICKS && (game.ticks&4)){
        mf_player *p=&game.players[j];
#if MF_DEV_MODE
        if (!dev_camera_visible(p->x/256-camera)) continue;
#endif
        jo_sprite_set_palette(fire_palette.id);
        y=actor_screen_y(p->x/256,p->y/256,camera);
        int cx=p->x/256-camera,key=depth_key(y,-2);
#if MF_ARCADE_HYBRID
        if(game.stairwell){
            mf_stair_actor at=game.stair_actor[j];
            mf_stair_point feet=mf_stairwell_feet(at);
            cx=mf_stair_screen_x(feet.x,feet.depth)-game.stair_camera_x;
            y=mf_stair_screen_y(feet.depth,feet.elevation)+game.camera;
            key=mf_stair_actor_key(at)-2;
        }
#endif
        jo_sprite_draw3D2(charge_cue,cx+p->facing*20-4,y-49,key);
    }
#if MF_ARCADE_HYBRID
    if(game.stairwell){
        if(game.spark)jo_sprite_draw3D2(spark_explosion?explosion:spark,
            mf_stair_screen_x(game.spark_x,game.spark_y)-game.stair_camera_x-16,
            mf_stair_screen_y(game.spark_y,game.stair_spark_elevation)+game.camera-game.spark_z-16,
            game.stair_spark_key);
    }else
#endif
#if MF_DEV_MODE
    if (dev_camera_visible(game.spark_x-camera))
#endif
    mf_fx_draw_spark_at(&game,spark,explosion,spark_explosion,depth_key(actor_screen_y(game.spark_x,game.spark_y,camera),-1),camera);
#if MF_DEV_MODE
    if (dev_camera >= 0) {
        dev_draw_menu();
        MF_PERF_END(MF_PERF_RENDER,render_start);
        return;
    }
#endif
#if MF_LEVEL1_PROGRESSION && MF_VDP2_STREET
    if (arcade_hud_map) hud_draw();
    else
#endif
    {
        health_bar(16,25,80,game.players[0].health,MF_PLAYER_MAX_HEALTH);
#if MF_LEVEL1_PROGRESSION
        fuel_gauge(16,&game.fuel[0]);
#endif
        jo_print(2,1,"BUCK");jo_printf(14,1,"%06d",game.score);
        jo_printf(2,2,"HP %03d",game.players[0].health);
        if(game.players[1].active) {
            jo_print(27,1,"CHUCK       ");jo_printf(27,2,"HP %03d",game.players[1].health);
            health_bar(216,25,88,game.players[1].health,MF_PLAYER_MAX_HEALTH);
#if MF_LEVEL1_PROGRESSION
            fuel_gauge(216,&game.fuel[1]);
#endif
        }else{jo_print(24,1,"P2 PRESS START");jo_print(27,2,"        ");}
    }
#if !(MF_LEVEL1_PROGRESSION && MF_VDP2_STREET)
    jo_clear_screen_line(5);
    for(j=0;j<MF_ENEMIES;j++) {
        mf_enemy *e=&game.enemies[j];
        engaged=e->state!=MF_ENEMY_ABSENT && e->x/256>camera-40 && e->x/256<camera+360;
        if(engaged) {
            /* Keep the approved solo layout; fit all three co-op bars inside
               the 320px/40-column display, including after P2 disconnects. */
            int spacing=mf_enemy_limit(&game)==3 || game.enemies[MF_ENEMIES-1].state!=MF_ENEMY_ABSENT?12:26;
            health_bar(16+j*(spacing==12?100:208),50,80,e->hp,MF_ENEMY_MAX_HP);
            jo_printf(2+j*spacing,5,"SUIT%d %d",j+1,e->hp);
            if(e->state==MF_ENEMY_WINDUP)jo_print(10+j*spacing,5,"!");
        }
    }
#endif
#if MF_LEVEL1_STAGE_CLEAR
#if MF_LEVEL1_WORLD_FLOW
#if MF_LEVEL1_PROGRESSION
#if MF_VDP2_STREET
    if (!arcade_hud_map)
#endif
    {
        if(game.stage==MF_STAGE_LEVEL1 && !game.bruce.active
#if MF_MEGA_ARCADE
           && !game.in_arcade
#endif
        )
            jo_printf(14,3,"KO %02d/%02d  ",game.encounter_kos,mf_encounter_quota(&game));
        else jo_printf(14,3,"KOs %04d  ",game.stage_kills);
    }
#if MF_VDP2_STREET
    if (!arcade_hud_map)
#endif
        jo_print(34,3,mf_encounter_go(&game) && !(game.ticks & 16)?"GO >":"    ");
#else
    jo_printf(14,3,"KOs %04d",game.stage_kills);
#endif
#else
    jo_printf(14,3,"KOs %02d/40",game.stage_kills);
#endif
#endif
#if MF_VEHICLE_AMBUSH
    {
        int lane=mf_vehicle_warning_lane(&game);
        static char *const warnings[] = {
            "            ", "CAR FAR     ", "CAR CENTER  ", "CAR NEAR    "
        };
        int text = lane == 0 ? 0 : lane < 200 ? 1 : lane == 200 ? 2 : 3;
        if (text != warning_text) {
            jo_print(14,4,warnings[text]);
            warning_text = text;
        }
    }
#endif
    mode=!game.started?1:(game.paused?2:0);
#if MF_LEVEL1_STAGE_CLEAR
    if(!mode && game.stage>=MF_STAGE_CLEAR)mode=game.stage==MF_STAGE_CLEAR?3:4;
#endif
    if(mode) {
#if MF_HUD_PANEL_MEMORY
        /* Original SGL center-zoom uses size-1 and truncates the half-size:
           CMDCTRL=0xa01, A=(0,64), B=(255,39) -> x33..288, y165..204.
           Match those inclusive edges without the HV angle workaround. */
        static const jo_pos2D_fixed corners[4]={
            {-127*65536,45*65536},{128*65536,45*65536},
            {128*65536,84*65536},{-127*65536,84*65536}
        };
        jo_sprite_draw_4p_fixed(panel,corners,180*65536,true);
#else
        jo_sprite_draw3D2(panel,32,164,180);
#endif
    }
    if(mode!=overlay) {
        jo_clear_screen_line(21);jo_clear_screen_line(23);
        if(mode==1) {jo_print(10,21,"MULLET FORCE");jo_print(9,23,"PRESS START TO PLAY");}
        else if(mode==2) {jo_print(16,21,"PAUSED");jo_print(9,23,"START TO CONTINUE");}
#if MF_LEVEL1_STAGE_CLEAR
        else if(mode==3)jo_print(13,21,"STAGE CLEAR");
        else if(mode==4){jo_print(15,21,"LEVEL 2");jo_print(13,23,"COMING NEXT");}
#endif
        overlay=mode;
    }
#if MF_ARCADE_HYBRID
    static int dance_hud;
    int show_round=game.in_arcade && game.beach.phase!=BEACH_WAIT &&
        (game.beach.phase!=BEACH_DONE || game.beach.results);
    if(show_round) {
        if(dance_hud!=2)jo_clear_screen_line(27);
        unsigned participants=game.beach.phase==BEACH_DONE ? game.beach.participants
            : 1u | (game.players[1].active ? 2u : 0u);
        for(int i=0;i<MF_PLAYERS;i++) {
            int column=i?24:2;
            if(participants & (1u<<i))jo_printf(column,5,"BALL%05d",game.beach.hits[i]*100);
            else jo_print(column,5,"         ");
        }
        if(game.beach.phase==BEACH_DONE)jo_print(16,27,"TIME UP!");
        else jo_printf(16,27,"TIME %02d ",(MF_BEACH_DURATION-game.beach.tick+59)/60);
        dance_hud=2;
    } else {
        if(dance_hud==2) {
            jo_print(2,5,"         ");
            jo_print(24,5,"         ");
            jo_clear_screen_line(27);
            dance_hud=0;
        }
        if(game.stairwell) {
            jo_print(10,27,game.stair_complete?"UP TO ENTER CASINO  ":
                game.stair_kos>=game.stair_quota?"CASINO DOOR OPEN    ":"CASINO DOOR LOCKED  ");
            dance_hud=1;
        } else if(!mode && mf_dance_floor_hint(&game)) {
            jo_print(24,27,"DANCE FLOOR >");
            dance_hud=1;
        } else if(dance_hud) {
            jo_clear_screen_line(27);
            dance_hud=0;
        }
    }
#endif
    if(game.debug) {
        diagnostics_visible = 1;
        for(j=0;j<2;j++) {
            mf_input *in=&sampled_input[j];
            jo_printf(1,8+j*2,"P%d S%02d ID%02x T%d OK%d RAW%04x",j+1,in->sdk_slot,in->device_id,in->type,in->connected,in->raw);
            jo_printf(1,9+j*2,"PUSH%04x HELD%02x EDGE%02x      ",in->raw_pressed,in->held,in->pressed);
        }
        jo_printf(1,12,"S0-5 %02x %02x %02x %02x %02x %02x",jo_inputs[0].id,jo_inputs[1].id,jo_inputs[2].id,jo_inputs[3].id,jo_inputs[4].id,jo_inputs[5].id);
        jo_printf(1,13,"S6-B %02x %02x %02x %02x %02x %02x",jo_inputs[6].id,jo_inputs[7].id,jo_inputs[8].id,jo_inputs[9].id,jo_inputs[10].id,jo_inputs[11].id);
        jo_printf(1,14,"P2 ACTIVE%d X%03d Y%03d BAT%d   ",game.players[1].active,game.players[1].x/256,game.players[1].y/256,game.players[1].bat);
        jo_printf(1,15,"BUILD %.12s SRC %.8s",MF_BUILD_COMMIT,MF_BUILD_SOURCE);
        jo_printf(1,16,"NATIVE MUSIC READY %d",mf_music_ready());
#if MF_PLAYABLE_ANIMATION
        jo_printf(1,17,"HIGH DETAIL MOVEMENT B%02d C%02d",mf_player_animation_pose(&game,0),mf_player_animation_pose(&game,1));
        jo_printf(1,18,"VDP1 %u/458488",mf_animation_texture_bytes());
#endif
    }else if (diagnostics_visible) {
        diagnostics_visible = 0;
        for(i=8;i<=16;i++)jo_clear_screen_line(i);
#if MF_PLAYABLE_ANIMATION
        jo_clear_screen_line(17);jo_clear_screen_line(18);
#endif
    }

    MF_PERF_END(MF_PERF_RENDER,render_start);
#if MF_DEV_MODE
#if MF_ARCADE_HYBRID
    if(stair_meter || game.stairwell)stair_display(vblanks,game.stairwell && !game.stair_fade);
    if(!game.stairwell)stair_meter=0;
#endif
    dev_draw_menu();
#endif
}
#if MF_ARCADE_HYBRID
/* Finish the large wall read before starting the first bar. The parallax
   loader returns immediately on retries and same-room restarts. */
static int interior_load(unsigned now,int casino)
{
    arcade_background=2;
    if(!(casino==2?mf_parallax_set_penthouse(street_palette.data):casino?mf_parallax_set_casino(street_palette.data):mf_parallax_set_stair(street_palette.data))){
        asset_failure(861,casino?"CASINO WALL":"STAIRWELL WALL",0);
        return -1;
    }
    if(casino)stair_cache=0;
    if(!casino && !stair_cache && !stair_prepare(mf_stair_workspace(sizeof(stair_scene)))){
        asset_failure(861,"STAIR CACHE",0);
        return -1;
    }
    int status=mf_music_interior(now,casino);
    if(status<0)asset_failure(861,casino?"CASINO MUSIC":"STAIRWELL MUSIC",0);
    return status;
}
#endif

#if MF_ARCADE_HYBRID && MF_LEVEL2_WINGSUIT
#include "cinematic.h"
#if MF_DEV_MODE
/* Level 2 replaces VDP1, both playfields and the SCSP driver. Reuse the
   original VDP2 allocations and boot loader before ordinary dev dispatch. */
static void return_to_level_one(int target,int coop)
{
    int god=game.god_mode;
    jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,-256,-256,-256);
    slSynch();slSynch();slSynch();
    jo_sprite_free_all();
    arcade_background=0;
    jo_clear_screen();
    loading_begin();
    if(slIntBackCancel())asset_failure(873,"PAD STOP",0);
    else{
        load_assets();
        if(slGetPeripheral())asset_failure(874,"PAD START",0);
    }
    if(!asset_error)hud_initialize();
    mf_game_init(&game);
    game.started=1;
    game.god_mode=god;
    game.players[1].active=coop;
    mf_section_init(&game,MF_SECTION_OPENING);
    current_section=MF_SECTION_OPENING;
    dev_cursor=DEV_RESUME;
    dev_selecting=dev_menu_visible=0;
    stage2_owned=0;
    loading_finish();
    if(!asset_error){
        if(target==MF_SECTION_CHASE){
            chase=1;
            game.stage=MF_STAGE_LEVEL2_ENTRY;
        }else dev_target=target;
    }
    last_vblank=vblanks;
}

static void flight_frame(unsigned now)
{
    mf_wingsuit *ws=mf_ws_live();
    unsigned buttons=pending[0],pads[2]={sampled_input[0].held,sampled_input[1].held};
    int menu=ws && ws->paused;
    if(menu){
        pending[0]=pending[1]=0;
        if(dev_camera>=0)dev_camera_input(pads[0],buttons);
        else dev_pause_input(buttons,pads[0]);
        dev_discard_menu_buttons(pads);
        if(dev_target>=0){
            int target=dev_target,coop=ws->players[1].active;
            dev_target=-1;
            dev_selecting=dev_menu_visible=game.paused=0;
            dev_cursor=DEV_RESUME;
            if(target==MF_SECTION_FLIGHT)mf_ws_runtime_begin(coop,&street_palette,now);
            else return_to_level_one(target,coop);
            return;
        }
        ws->paused=game.paused;
        if(!game.paused)dev_cursor=dev_selecting=0;
    }
    mf_ws_menu(game.god_mode,dev_camera);
    mf_ws_runtime_frame(sampled_input,pending,now);
    if(ws){
        game.paused=ws->paused;
        if(game.paused){
            pending[0]=pending[1]=0;
            dev_discard_menu_buttons(pads);
        }
        if(menu || game.paused)dev_draw_menu();
    }
}
#endif
#endif
static void update(void)
{
    unsigned now,steps,i,j,held[2],pressed[2];
    /* Jo polls peripherals during VBlank even before Chuck joins. Sample its
       active-low push fields only once per VBlank, not once per render callback. */
    now=vblanks;
#if MF_ARCADE_HYBRID
    if(stair_dynamic && (!game.stairwell || game.stair_fade
#if MF_DEV_MODE
       || dev_target>=0
#endif
    )){
        slDynamicFrame(OFF);
        stair_dynamic=0;
    }
#if MF_DEV_MODE
    if(dev_target>=0 && dev_target!=MF_SECTION_STAIRWELL)stair_cache=0;
#endif
    if((!game.beach.results || game.stage!=MF_STAGE_LEVEL1
#if MF_DEV_MODE
        || dev_target>=0
#endif
       ) && !mf_roxie_victory_end())return;
#endif
    if(now!=last_input_vblank){
        for(j=0;j<2;j++){
            sampled_input[j]=mf_input_read_port(j);
            if ((sampled_input[j].held & RESET_CHORD) == RESET_CHORD) {
                /* A chord held across boot must neither reset again nor
                   activate any of its component buttons. */
                sampled_input[j].held &= ~RESET_CHORD;
                sampled_input[j].pressed &= ~RESET_CHORD;
                pending[j] &= ~RESET_CHORD;
            }
#if MF_LEVEL2_WINGSUIT && MF_DEV_STAGE_SKIP
            /* Never buffer an X edge from gameplay into the pause menu. */
            if(!game.paused)sampled_input[j].pressed&=~MF_X;
#endif
#if MF_DEV_MODE
            dev_release[j] &= sampled_input[j].held | sampled_input[j].pressed;
            sampled_input[j].held &= ~dev_release[j];
            sampled_input[j].pressed &= ~dev_release[j];
#endif
            if(!sampled_input[j].connected)pending[j]=0;else pending[j]|=sampled_input[j].pressed;
        }
        last_input_vblank=now;
    }
    if (reset_requested) {
        pending[0] = pending[1] = 0;
        /* This boundary is outside the loading/audio call stacks. Finish
           queued DMA and let SGL arbitrate SYSRES with peripheral polling. */
        slDMAWait();
        reset_requested = 0;
        if (slSystemReset())
            reset_requested = 1; /* SGL did not accept the command yet. */
        return;
    }
#if MF_DEV_MODE
    if (dev_target >= 0) {
        unsigned menu_held[2] = {sampled_input[0].held, sampled_input[1].held};
        dev_discard_menu_buttons(menu_held);
        pending[0] = pending[1] = 0;
        last_vblank = now;
#if MF_ARCADE_ENEMY_BANK
        if(!mf_section_is_arcade((mf_section)dev_target)) {
            const mf_enemy_bank_spec *target=dev_target>=MF_SECTION_BRUCE?&mf_bruce_bank_spec:&mf_ricky_bank_spec;
#if MF_ARCADE_HYBRID
            if(dev_target>=MF_SECTION_CASINO)target=&mf_casino_bank_spec;
            if(dev_target==MF_SECTION_ROOF){
                if(!mf_music_roof_silence(now))return;
                /* The bank installer borrows scratch from the rooftop heap. */
                if(!mf_parallax_set_rooftop(street_palette.data)){
                    asset_failure(861,"ROOFTOP",0);dev_target=-1;return;
                }
                arcade_background=2;
                target=&brion_bank;
            }
            if(dev_target==MF_SECTION_STAIRWELL)target=&mf_stair_bank_spec;
#endif
            if(mf_enemy_bank_diagnostics()->state==MF_BANK_DRAIN)mf_enemy_bank_service(now);
            if(mf_enemy_bank_diagnostics()->state==MF_BANK_FAILED) {
                asset_failure(864,"CHECKPOINT VDP1",mf_enemy_bank_diagnostics()->error);
                dev_target=-1;
                return;
            }
            if(!mf_enemy_bank_ready())return;
            if(mf_enemy_bank_current()!=target) {
                if(!mf_enemy_bank_checkpoint(target,now)) {
                    asset_failure(864,"CHECKPOINT VDP1",mf_enemy_bank_diagnostics()->error);
                    dev_target=-1;
                }
                return;
            }
        }
#endif
#if MF_ARCADE_HYBRID
        if(dev_target>=MF_SECTION_STAIRWELL && dev_target!=MF_SECTION_ROOF) {
            int status=interior_load(now,dev_target-MF_SECTION_STAIRWELL);
            if(status<0){
                dev_target=-1;
                return;
            }
            if(!status)return;
        }
        if(dev_target>=MF_SECTION_STAIRWELL || mf_music_section_reset(now, dev_target == MF_SECTION_APRON)){
#else
        if (mf_music_section_reset(now, dev_target == MF_SECTION_APRON)) {
#endif
            current_section = (mf_section)dev_target;
#if MF_MEGA_ARCADE
#if MF_ARCADE_HYBRID
            if(current_section<MF_SECTION_STAIRWELL)
#endif
            if(!mf_section_is_arcade(current_section) && arcade_background) {
                if(!mf_parallax_set_arcade(0,street_palette.data) || !mf_music_set_arcade(0)) {
                    asset_failure(862,"ARCADE EXIT",0);
                    dev_target=-1;
                    return;
                }
                arcade_background=0;
            }
#endif
#if MF_LEVEL1_PROGRESSION
            if(dev_selecting || dev_cursor != DEV_RESTART || !mf_encounter_restart(&game))
#endif
#if MF_ARCADE_HYBRID
                if(current_section==MF_SECTION_CASINO)game.spawn_rng^=now*2654435761u;
#endif
                mf_section_init(&game, current_section);
            spark_explosion = 0;
            last_vblank=vblanks;
            dev_cursor = DEV_RESUME;
            dev_selecting = 0;
            dev_target = -1;
        }
#if MF_ARCADE_ENEMY_BANK
        if(dev_target<0)draw_game();
#else
        draw_game();
#endif
        return;
    }
#endif
#if MF_ENEMY_SPRITE_BANKS
    if(!asset_error && !mf_enemy_bank_ready() && !stage2_owned) {
        MF_PERF_BEGIN(service_start);
        unsigned state=mf_enemy_bank_service(now);
        MF_PERF_END(MF_PERF_BANK,service_start);
        now=vblanks;last_vblank=now;pending[0]=pending[1]=0;
        MF_PERF_BEGIN(drain_audio);
        int started=game.started;
#if MF_MEGA_ARCADE
        if(game.victory_state==MF_VICTORY_LOAD_ARCADE)started=0;
#endif
        mf_music_update(started,game.paused,0,now);
        MF_PERF_END(MF_PERF_AUDIO,drain_audio);
        if(state!=MF_BANK_READY) {
#if MF_MEGA_ARCADE
            if(state==MF_BANK_FAILED && game.victory_state==MF_VICTORY_LOAD_ARCADE) {
                asset_failure(864,"ARCADE VDP1",mf_enemy_bank_diagnostics()->error);
                jo_disable_all_screen_color_filter();
                draw_asset_diagnostics();
                return;
            }
#endif
#if MF_ARCADE_HYBRID
            if(state==MF_BANK_FAILED && game.stair_fade) {
                asset_failure(864,"STAIRWELL VDP1",mf_enemy_bank_diagnostics()->error);
                jo_disable_all_screen_color_filter();
                draw_asset_diagnostics();
                return;
            }
#endif
            if(state==MF_BANK_FAILED)jo_printf(3,12,"ENEMY BANK FAILED E%u",mf_enemy_bank_diagnostics()->error);
#if MF_BRUCE_RUNTIME
            /* Street slots are empty and their handles invalidated. The
               remaining scene only references the persistent sprite prefix. */
            if(state==MF_BANK_DRAIN)draw_game();
#endif
            return;
        }
    }
#endif
    #if MF_LEVEL2_WINGSUIT
    if(stage2_owned){
#if MF_ARCADE_HYBRID && MF_DEV_MODE
        flight_frame(now);
#else
        mf_ws_runtime_frame(sampled_input,pending,now);
#endif
#if MF_ARCADE_HYBRID
        /* Keep the three-frame stage drain black, then reveal the Level 2 intro. */
        if(flight_fade && --flight_fade<16){
            short d=-16*flight_fade;
            if(flight_fade)jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,d,d,d);
            else jo_disable_all_screen_color_filter();
        }
#endif
        return;
    }
    #endif
    if(asset_error) {
#if MF_MEGA_ARCADE
        if(game.victory_state==MF_VICTORY_LOAD_ARCADE)jo_disable_all_screen_color_filter();
#endif
        draw_asset_diagnostics();return;
    }
#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
    int sound_bank=
#if MF_ARCADE_DEATH_VOCALS
        game.victory_state==MF_VICTORY_LOAD_ARCADE ? MF_BRUCE_BANK_READY :
#endif
        mf_music_bruce_bank(mf_enemy_bank_current()==&mf_bruce_bank_spec
#if MF_MEGA_ARCADE
        && !game.in_arcade && game.victory_state!=MF_VICTORY_LOAD_ARCADE
#endif
        ,now);
    if(sound_bank==MF_BRUCE_BANK_WAIT){
        int started=game.started;
#if MF_MEGA_ARCADE
        if(game.victory_state==MF_VICTORY_LOAD_ARCADE)started=0;
#endif
        mf_music_update(started,game.paused,0,now);
        last_vblank=vblanks;pending[0]=pending[1]=0;
        draw_game();return;
    }
    if(sound_bank==MF_BRUCE_BANK_TRANSFERRED)last_vblank=now=vblanks;
#endif

#if MF_MEGA_ARCADE
    if(game.victory_state==MF_VICTORY_LOAD_ARCADE) {
        /* At least one completed black VBlank before replacing either bank. */
        if(now==last_vblank)return;
        pending[0]=pending[1]=0;
        if(!mf_music_ready()) {
            asset_failure(863,"ARCADE MUSIC",0);
            return;
        }
        mf_music_update(0,0,0,now);
#if MF_ARCADE_ENEMY_BANK
        if(mf_enemy_bank_current()!=&mf_arcade_bank_spec) {
            if(!mf_enemy_bank_prepare(&mf_arcade_bank_spec,&game,now))asset_failure(864,"ARCADE VDP1",0);
#else
        if(mf_enemy_bank_current()) {
            if(!mf_enemy_bank_prepare(JO_NULL,&game,now))asset_failure(864,"ARCADE VDP1",0);
#endif
        }else if(mf_music_arcade_stopped(now)) {
            if(arcade_background!=1) {
                arcade_background=1; /* Suspend the exterior CRAM animator. */
                if(!mf_parallax_set_arcade(1,street_palette.data)) {
                    asset_failure(861,"ARCADE BG",mf_parallax_error());
                    return;
                }
            }
            if(!mf_music_set_arcade(1)) {
                asset_failure(863,"ARCADE MUSIC",0);
                return;
            }
            if(mf_music_start_arcade()) {
                mf_game_enter_arcade(&game);
#if MF_DEV_MODE && MF_ARCADE_HYBRID && MF_EUGENE_COMBAT
                if(current_section==MF_SECTION_DANCE_FLOOR)mf_dev_enter_dance_floor(&game);
#endif
                clear_text();
                overlay=-1;
            }
        }
        last_vblank=vblanks;
        draw_game();
        return;
    }
#endif

#if MF_SPRITE_GALLERY && !MF_ARCADE_HYBRID
    if(mf_gallery_active() && ((pending[0]|pending[1])&MF_C)) {
        asset_diagnostic_view=!asset_diagnostic_view;
        pending[0]&=~MF_C;pending[1]&=~MF_C;clear_text();
    }
    if(asset_diagnostic_view) {
        pending[0]=pending[1]=0;last_vblank=now;draw_asset_diagnostics();return;
    }
#endif
#if MF_SPRITE_GALLERY && !MF_ARCADE_HYBRID
    if(mf_gallery_active()) {
        unsigned gallery_pressed=pending[0]|pending[1];
        pending[0]=pending[1]=0;
#if MF_ANIMATION_PREVIEW
        if(gallery_pressed&MF_DOWN) {
#if MF_PARALLAX_DEMO
            if(mf_parallax_active())mf_parallax_leave();
#endif
#if MF_SWAGGER_WALK || MF_ORIGINAL_THREE_WALK
            if(!mf_animation_active())jo_print(2,23,MF_RUN_BAT?"RESIDENT WALK / RUN REVIEW":"LOADING SIX-FRAME REVIEW BANK");
#endif
            if(!mf_animation_toggle()){asset_failure(710,"REVIEW BANK",0);return;}clear_text();
        }
        if(mf_animation_active()) {
            if(gallery_pressed&MF_START){mf_animation_leave();clear_text();}
            else {
                mf_animation_update(sampled_input[0].held|sampled_input[1].held,gallery_pressed,now-last_vblank);last_vblank=now;
                mf_animation_draw(street,street_palette.id);return;
            }
        }
#endif
#if MF_PARALLAX_DEMO
        if(gallery_pressed&MF_B) {
            if(mf_parallax_active())mf_parallax_leave();else mf_parallax_enter();
            clear_text();
        }
        if((gallery_pressed&MF_START) && mf_parallax_active())mf_parallax_leave();
        mf_parallax_update(sampled_input[0].held|sampled_input[1].held,now-last_vblank);
#endif
        last_vblank=now;
        if(mf_gallery_update(gallery_pressed)) {
            mf_gallery_draw(street,street_palette.id);
#if MF_PARALLAX_DEMO
            if(mf_parallax_active())mf_parallax_labels();
            else jo_printf(2,27,"B PARALLAX PREVIEW  ERROR %03d",mf_parallax_error());
#endif
#if MF_ANIMATION_PREVIEW
#if MF_ORIGINAL_THREE_WALK
            jo_print(1,25,"ORIGINAL THREE / DOWN SIX REVIEW");
#elif MF_SWAGGER_WALK
            jo_print(1,25,"SWAGGER GAME / DOWN LOAD SIX REVIEW");
#else
            jo_print(2,25,"DOWN ANIMATION POLISH REVIEW");
#endif
#endif
            return;
        }
        clear_text();overlay=-1;
        draw_game();return;
    }
#endif
#if MF_ARCADE_HYBRID
    int roof=game.lift==MF_LIFT_END;
    if(roof || (game.casino_fade==MF_CASINO_FADE_TICKS && !game.penthouse && !game.rooftop)){
        pending[0]=pending[1]=0;
        if(roof && !mf_music_roof_silence(now))return;
        if(roof && mf_enemy_bank_current()!=&brion_bank){
            if(!mf_enemy_bank_checkpoint(&brion_bank,now))asset_failure(864,"BRION",0);
            return;
        }
        if(!(roof?mf_parallax_set_rooftop(street_palette.data):mf_parallax_set_penthouse(street_palette.data))){
            asset_failure(861,roof?"ROOFTOP":"PENTHOUSE",0);return;
        }
        if(roof)mf_rooftop_enter(&game);else mf_penthouse_enter(&game);
        last_vblank=vblanks;
        draw_game();return;
    }
    if(game.stair_fade) {
        pending[0]=pending[1]=0;
        if(now!=last_vblank) {
            last_vblank=now;
            int casino=game.casino_loading;
            if((casino || (!game.stairwell && !game.casino)) && game.stair_fade==MF_STAIR_FADE_TICKS) {
                const mf_enemy_bank_spec *target=casino?&mf_casino_bank_spec:&mf_stair_bank_spec;
                if(mf_enemy_bank_current()==target) {
                    int status=interior_load(now,casino);
                    if(status<0){
                        jo_disable_all_screen_color_filter();
                        draw_asset_diagnostics();
                        return;
                    }
                    if(!status){if(!casino)draw_game();return;}
                    if(casino)mf_casino_enter(&game);else mf_stairwell_enter(&game);
#if MF_DEV_MODE
                    current_section=casino?MF_SECTION_CASINO:MF_SECTION_STAIRWELL;
#endif
                }else if(mf_enemy_bank_ready()) {
                    if(!mf_enemy_bank_checkpoint(target,now)) {
                        asset_failure(864,"STAIRWELL VDP1",mf_enemy_bank_diagnostics()->error);
                        jo_disable_all_screen_color_filter();
                        draw_asset_diagnostics();
                        return;
                    }
                }
            }else {
                const unsigned locked[2]={0,0};
                mf_music_update(1,0,0,now);
                mf_game_step_inputs(&game,locked,locked,3);
            }
        }
        draw_game();
        return;
    }
#endif
    for(j=0;j<2;j++)held[j]=sampled_input[j].held;
#if MF_ARCADE_HYBRID
    int replay=game.stairwell && !game.paused;
#if MF_DEV_MODE
    replay=replay && dev_camera<0;
#endif
    if(replay)steps=stair_batch(now,&last_vblank,&stair_lost);
    else
#endif
    {steps=now-last_vblank;last_vblank=now;}
    /* Fixed NTSC VBlank clock, including simultaneous controller edges. */
    if(steps>6)steps=6;
    for(i=0;i<steps;i++) {
        unsigned connected=(sampled_input[0].connected?1u:0u)|(sampled_input[1].connected?2u:0u);
        for(j=0;j<2;j++){pressed[j]=pending[j];pending[j]=0;}
#if MF_ARCADE_HYBRID
        if(replay){
            unsigned pads[2];
            if(!stair_read(&stair_inputs,last_vblank-steps+i+1,pads)){
                ++stair_lost;
                continue;
            }
            connected=(pads[0]>>16)|((pads[1]>>16)<<1);
            for(j=0;j<2;j++){
                held[j]=pads[j]&255u;
                pressed[j]=(pads[j]>>8)&255u;
#if MF_DEV_MODE
                held[j]&=~dev_release[j];
                pressed[j]&=~dev_release[j];
#endif
            }
        }
#endif
#if MF_PLAYABLE_ANIMATION || MF_CORPORATE_PUNK
        int before_tick=game.ticks;
#endif
#if MF_ARCADE_FX
        unsigned previous_hits[MF_PLAYERS];
        for(j=0;j<MF_PLAYERS;j++)previous_hits[j]=(unsigned)game.players[j].hit_mask;
#endif
#if MF_DEV_MODE
        int menu_was_open = dev_paused();
        if (dev_camera >= 0) {
            dev_camera_input(held[0], pressed[0]);
            mf_music_update(game.started, game.paused, game.vehicle_dir ? MF_VEHICLE_PASS : 0, now);
            if (dev_camera >= 0) continue;
            dev_discard_menu_buttons(held);
            for (j = 0; j < MF_PLAYERS; ++j)
                dev_release[j] |= held[j] & (MF_LEFT | MF_RIGHT);
            break;
        }
#endif
#if MF_LEVEL2_WINGSUIT
        mf_dev_stage_skip(&game,pressed);
#endif
#if MF_DEV_MODE
        if (menu_was_open) {
            if (dev_paused()) dev_pause_input(pressed[0], held[0]);
            dev_discard_menu_buttons(held);
            if (!dev_paused()) {
                dev_cursor = DEV_RESUME;
                dev_selecting = 0;
                pending[0] = pending[1] = 0;
            }
            if (dev_target < 0 && game.stage==MF_STAGE_LEVEL1)
                mf_music_update(game.started, game.paused, game.vehicle_dir ? MF_VEHICLE_PASS : 0, now);
            if (game.stage != MF_STAGE_LEVEL2_ENTRY) break;
            held[0] = held[1] = pressed[0] = pressed[1] = 0;
        }
#endif
#if MF_BRUCE_RUNTIME
        if(game.started && !game.paused && game.stage==MF_STAGE_LEVEL1
#if MF_MEGA_ARCADE
           && !game.in_arcade
#endif
        ) {
            int approach=mf_bruce_approach(&game.bruce,&game);
            const mf_enemy_bank_spec *bank=mf_enemy_bank_current();
            game.bruce.ready=bank==&mf_bruce_bank_spec;
            game.street_spawns_suspended=approach || game.bruce.ready;
            if(
#if MF_MEGA_ARCADE
               !bank ||
#endif
               (approach && bank==&mf_ricky_bank_spec) ||
               (!approach && bank==&mf_bruce_bank_spec)) {
                const mf_enemy_bank_spec *next=approach?&mf_bruce_bank_spec:&mf_ricky_bank_spec;
                MF_PERF_BEGIN(prepare_start);
                int prepared=mf_enemy_bank_prepare(next,&game,now);
                MF_PERF_END(MF_PERF_BANK,prepare_start);
                if(prepared) {draw_game();return;}
            }
        }
#endif
#if MF_ARCADE_HYBRID
        if(!game.beach.results && !mf_roxie_victory_end())return;
#endif
#if MF_ARCADE_HYBRID
        /* Keep the last results tick until audio has queued the arcade resume. */
        if(game.beach.results==1 && mf_music_beach_finale_hold())++game.beach.results;
#endif
#if MF_ARCADE_HYBRID
        int beach_phase=game.beach.phase,prior_lift=game.lift;
#endif
        MF_PERF_BEGIN(logic_start);
        mf_game_step_inputs(&game,held,pressed,connected);
#if MF_ARCADE_HYBRID && MF_DEV_MODE
        if(replay)++stair_ticks;
#endif
#if MF_DEV_MODE
        if (game.stage != MF_STAGE_LEVEL1) game.god_mode = 0;
        else if (!game.paused) current_section = mf_section_current(&game, current_section);
#endif
#if MF_ARCADE_FX
        spark_explosion=mf_fx_spark_explosion(&game,previous_hits,spark_explosion);
#endif
#if MF_PLAYABLE_ANIMATION
        if(game.ticks!=before_tick)mf_player_animation_step(&game);
#endif
#if MF_CORPORATE_PUNK
        if(game.ticks!=before_tick)mf_corporate_step(&game);
#endif
#if MF_VEHICLE_AMBUSH
        if(game.vehicle_dir)game.events|=MF_VEHICLE_PASS;
#endif
        MF_PERF_END(MF_PERF_LOGIC,logic_start);
        MF_PERF_BEGIN(audio_start);
#if MF_ARCADE_DEATH_VOCALS
        mf_music_enemy_defeats(game.enemy_death_vocals);
#if MF_ARCADE_HYBRID
        if(game.rooftop && game.brion.active)
            mf_music_brion(game.brion.health,!game.paused && brion_powered(&game.brion));
        if(beach_phase==BEACH_WAIT && game.beach.phase==BEACH_INTRO)
            mf_music_beach_intro();
        if(!prior_lift && game.lift)mf_music_lift();
        else mf_music_beach_hits(game.beach.hit_events);
        if(game.beach.results==MF_BEACH_RESULTS_TICKS)mf_music_beach_finale();
#endif
        mf_music_juice_pickups(game.juice_pickups);
#endif
        /* A paused warp must retire its old score without continuing it. */
#if MF_DEV_MODE && MF_LEVEL2_WINGSUIT
        int audio_paused=game.paused || (game.stage==MF_STAGE_LEVEL2_ENTRY && menu_was_open);
#else
        int audio_paused=game.paused;
#endif
        mf_music_update(game.started,audio_paused,game.events,now);
#if MF_ARCADE_DEATH_VOCALS
        game.victory_audio_done=mf_music_victory_done();
#endif
        MF_PERF_END(MF_PERF_AUDIO,audio_start);
#if MF_ARCADE_HYBRID
        if(game.stair_fade || (replay && game.paused)){last_vblank=now;break;}
#endif
#if MF_MEGA_ARCADE
        if(game.victory_state==MF_VICTORY_LOAD_ARCADE) {
            last_vblank=vblanks;
            break;
        }
#endif
#if MF_LEVEL2_WINGSUIT
#if MF_ARCADE_HYBRID
        if(game.rooftop && game.brion.state==BN_BLACK){
            chase=1;
            game.stage=MF_STAGE_LEVEL2_ENTRY;
        }
#endif
        if(game.stage==MF_STAGE_LEVEL2_ENTRY && !mf_music_protected()
#if MF_BRUCE_RUNTIME && MF_VEHICLE_AMBUSH
           && mf_music_bruce_exit()
#endif
        ){
#if MF_ENEMY_SPRITE_BANKS
#if MF_ARCADE_HYBRID
            if(!mf_roxie_victory_end())return;
#endif
            mf_enemy_bank_retire();
#endif
#if MF_LEVEL1_PROGRESSION
            game.victory_state=MF_VICTORY_INACTIVE;
            victory_display();
#endif
            mf_parallax_leave(); /* Release Phase 3A CPU decode cache before Level 2. */
#if MF_DEV_MODE
            dev_draw_menu();
#endif
#if MF_LEVEL1_PROGRESSION && MF_VDP2_STREET
            mf_hud_invalidate(&arcade_hud); /* Level 2 clears and takes over the map. */
            arcade_hud_map = JO_NULL;
#endif
            game.paused=0;
            stage2_owned=1;pending[0]=pending[1]=0;
#if MF_ARCADE_HYBRID
            if(chase){
                cinematic("CHASE.BIN",MF_CHASE_BYTES);
                chase=0;
                flight_fade=19;
                now=vblanks;
            }
#endif
            mf_ws_runtime_begin(game.players[1].active,&street_palette,now);return;
        }
#endif
    }
    draw_game();
}
#if MF_PERFORMANCE_AUDIT
static void audit_update(void)
{
    unsigned i,enemies=0,flags=0;
#if MF_LEVEL2_WINGSUIT
    if(stage2_owned){update();return;}
#endif
    mf_perf_begin();
    update();
    if(game.players[1].active)flags|=MF_PERF_P2;
    for(i=0;i<MF_PLAYERS;i++)
        if(mf_torch_active(&game.players[i]))flags|=MF_PERF_TORCH;
    for(i=0;i<MF_ENEMIES;i++)
        if(game.enemies[i].state!=MF_ENEMY_ABSENT)++enemies;
#if MF_VEHICLE_AMBUSH
    if(game.vehicle_dir)flags|=MF_PERF_VEHICLE;
#endif
#if MF_BRUCE_RUNTIME
    if(game.bruce.active)flags|=MF_PERF_BRUCE;
#endif
#if MF_LEVEL1_WORLD_FLOW
    if(mf_world_camera_y(game.camera)>0)flags|=MF_PERF_DOWNHILL;
#endif
#if MF_ENEMY_SPRITE_BANKS
    {
        const mf_enemy_bank_spec *bank=mf_enemy_bank_current();
        mf_perf_bank(mf_enemy_bank_diagnostics()->state,bank?bank->kind:0,0);
    }
#endif
    if(game.started)flags|=MF_PERF_PLAYING;
    if(game.paused)flags|=MF_PERF_PAUSED;
    mf_perf_end(flags,game.camera,enemies,game.ticks);
#if MF_LEVEL2_WINGSUIT
    if(stage2_owned)return;
#endif
    mf_perf_overlay(jo_is_pad1_key_pressed(JO_KEY_Y),game.started && !asset_error);
}
#endif

#if MF_ARCADE_HYBRID
/* The startup TGA cache occupies the same low WRAM as the retired title.
   Invalidate it before parallax claims the area. Later bank changes use CD. */
#undef jo_sprite_add_tga
extern int jo_sprite_add_tga(const char *,const char *,jo_color);
typedef struct { unsigned size; char dir[12],name[16]; } boot_entry;
#define BOOT_BASE ((char *)0x00260000)

int mf_boot_sprite(const char *dir,const char *name,jo_color key)
{
    int left=boot_bytes;
    char *p=BOOT_BASE;
    while(left>=(int)sizeof(boot_entry)) {
        const boot_entry *entry=(const boot_entry *)p;
        p+=sizeof(*entry);
        left-=sizeof(*entry);
        if(!entry->size || entry->size>(unsigned)left)break;
        if(!strcmp(entry->name,name) && !strcmp(entry->dir,dir?dir:""))
            return jo_sprite_add_tga_from_stream(p,key);
        p+=entry->size;
        left-=entry->size;
    }
    return jo_sprite_add_tga(dir,name,key);
}

/* Approved RGB555 layers in disc order. Coordinates are top left.
   Only the selected effect is submitted, behind the fixed metal. */
enum { TITLE_ART=328192, PROMPT_BYTES=104*14*2, TITLE_MAX=256*139*2 };
static const unsigned char title_height[5]={115,124,139,131,132};
static const unsigned char title_y[5]={53,38,23,31,30};

static int title_upload(const char *src,jo_color *pixels,int width,int height)
{
    jo_img image={.width=width,.height=height,.data=pixels};
    memcpy(pixels,src,width*height*2);
    int id=jo_sprite_add(&image);
    slDMAWait(); /* The next upload reuses the same high-WRAM buffer. */
    return id;
}

static int title_load(int ids[6],int audio_bytes)
{
    _Static_assert(TITLE_ART+PROMPT_BYTES<=457208,"title Gouraud boundary");
    _Static_assert(TITLE_ART<0xa0000,"title art workspace");
    if(!mf_boot_read("ZTITLE.BIN",BOOT_BASE,TITLE_ART))return 0;
    jo_color *pixels=jo_malloc(TITLE_MAX);
    if(!pixels)return 0;
    unsigned offset=0;
    for(int i=0;i<5;i++) {
        unsigned bytes=256u*title_height[i]*2;
        if(bytes>TITLE_MAX || offset+bytes>TITLE_ART)goto fail;
        ids[i]=title_upload(BOOT_BASE+offset,pixels,256,title_height[i]);
        if(ids[i]<0)goto fail;
        offset+=bytes;
    }
    /* Release graphics staging before the next CD staging allocation. */
    jo_free(pixels);
    if(offset!=TITLE_ART || !mf_boot_read("TITLE.BIN",BOOT_BASE,PROMPT_BYTES+audio_bytes))return 0;
    pixels=jo_malloc(PROMPT_BYTES);
    if(!pixels)return 0;
    ids[5]=title_upload(BOOT_BASE,pixels,104,14);
    jo_free(pixels);
    return ids[5]>=0;
fail:
    jo_free(pixels);
    return 0;
}

static void title_draw(const int ids[6],unsigned tick)
{
    /* Eight poses per 60 NTSC syncs, alternating eight and seven ticks. */
    unsigned effect=1+(tick%30)*4/30;
    jo_sprite_draw3D2(ids[effect],32,title_y[effect],110);
    jo_sprite_draw3D2(ids[0],32,title_y[0],100);
}

static void title_screen(void)
{
    enum { THEME=231392*2, BOOM=15840 };
    char *base=BOOT_BASE+PROMPT_BYTES;
    int ids[6];
    unsigned tick=0;
    PCM theme={_Mono|_PCM16Bit,0,127,0,0,0,0,0,0};
    PCM blast={_Mono|_PCM8Bit,2,127,0,0x7800,0,0,0,0};
    _Static_assert(PROMPT_BYTES+THEME+BOOM<0xa0000,"title audio workspace");
    if(!title_load(ids,THEME+BOOM)) {
        asset_failure(870,"TITLE LOAD",0);
        jo_sprite_free_all();
        return;
    }
    jo_set_default_background_color(JO_COLOR_Black);
    slPCMOn(&theme,base,THEME);
    do {
        title_draw(ids,tick);
        if(tick%60<40)jo_sprite_draw3D2(ids[5],108,192,90);
        slSynch();
        tick=(tick+1)%60;
    } while(!(mf_input_read().pressed&MF_START));
    slPCMOff(&theme);

    unsigned phase=tick;
    for(tick=1;tick<=50;++tick) {
        if(tick==4) {
            /* SGL reuses the final 16 KiB PCM ring. Clear stale 16-bit
               samples before the explosion switches to signed 8-bit. */
            for(volatile unsigned *p=(volatile unsigned *)0x25a7c000;
                p<(volatile unsigned *)0x25a80000;++p)*p=0;
            slPCMOn(&blast,base+THEME,BOOM);
        }
        if(tick<=16) {
            short d=-(short)(tick*16);
            jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,d,d,d);
            title_draw(ids,phase+tick-1);
        }
        slSynch();
    }
    slPCMOff(&blast);
    slSynch();
    jo_sprite_free_all();
}

/* Own the display across all startup loaders. The fade remains latched
   independently of TV output, including the first VDP1 buffer swaps. */
static void loading_begin(void)
{
    jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,-256,-256,-256);
    slTVOff();
    _Static_assert(MF_BOOT_BYTES<0xa0000,"boot cache workspace");
    if(mf_boot_read("ZBOOT.BIN",BOOT_BASE,MF_BOOT_BYTES))boot_bytes=MF_BOOT_BYTES;
}

static void loading_finish(void)
{
    jo_set_default_background_color(JO_COLOR_RGB(9,12,29));
    jo_set_screen_color_filter_a(JO_ALL_SCROLL_SCREEN,-256,-256,-256);
    if(!asset_error && !mf_music_ready())asset_failure(872,"STAGE MUSIC",0);
    if(asset_error) {
        /* Keep failed loads on the diagnostic text plane only. */
        slScrAutoDisp(NBG0ON);
        draw_asset_diagnostics();
    } else {
        /* Prime both buffers from the same initial state, without advancing
           simulation. clock_tick is not registered yet, so commit HUD here. */
        for(int i=0;i<2;i++) {
            draw_game();
            if(arcade_hud_map)mf_hud_commit(&arcade_hud,arcade_hud_map);
            slSynch();
        }
    }
    slTVOn();
    /* Keep the offset active through the first live scanout as well. */
    if(!asset_error)draw_game();
    slSynch();
    jo_disable_all_screen_color_filter();
}
#endif

void jo_main(void)
{
    jo_core_init(JO_COLOR_RGB(9,12,29));
    core_init_complete=1;
    jo_core_add_vblank_callback(poll_reset_chord);
#if MF_ARCADE_HYBRID
    title_screen();
    loading_begin();
#else
    jo_print(10,12,"LOADING NEON DISTRICT");
#endif
    load_assets();
#if MF_LEVEL1_PROGRESSION && MF_VDP2_STREET && defined(__sh__)
    if (!asset_error) hud_initialize();
#endif
    clear_text();
    mf_game_init(&game);
#if MF_ARCADE_HYBRID
    /* The gallery loader supplies shared poses, but its UI is compiled out. */
    game.started=1;
#endif
#if MF_PERFORMANCE_AUDIT
    mf_perf_init();
#endif
#if MF_ARCADE_HYBRID
    loading_finish();
#endif
    jo_core_add_vblank_callback(clock_tick);
    last_vblank=vblanks;
#if MF_LEVEL2_WINGSUIT
    mf_ws_audio_trace_clock(&vblanks);
#endif
#if MF_PERFORMANCE_AUDIT
    jo_core_add_callback(audit_update);
#else
    jo_core_add_callback(update);
#endif
    jo_core_run();
}
