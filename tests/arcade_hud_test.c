#include "arcade_hud.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { VRAM_WORDS = (MF_HUD_PATTERN_END - MF_HUD_PATTERN_BASE) / 2, SENTINEL = 0xdead };
static uint16_t patterns[VRAM_WORDS + 2], cram[256], map[MF_HUD_MAP_STRIDE * 30];
static mf_hud_cache cache;

static uint16_t cell(unsigned x, unsigned y)
{
    return map[y * MF_HUD_MAP_STRIDE + x];
}

static unsigned pixel_index(unsigned x, unsigned y)
{
    unsigned name=cell(x/8,y/8);
    if(name<512)return 0;
    unsigned offset=(name-512)*32+(y%8)*8+x%8;
    unsigned word=patterns[1+offset/2];
    return offset&1 ? word&255 : word>>8;
}

static int owned(unsigned x, unsigned y)
{
    if(y==5)return (x>=33 && x<38) || (x>=18 && x<23);
    if(y==6 || y==7)return x>=2 && x<38;
    if (y < 1 || y > 4) return 0;
    return (x >= 2 && x < 14) || (x >= 26 && x < 38) ||
           (y != 4 && x >= 15 && x < 25);
}

static void check_layout(void)
{
    uint16_t regs[0x120 / 2] = {0};
    regs[0x0e / 2] = 0x1327;
    regs[0x20 / 2] = 7;
    regs[0x28 / 2] = 0x1010;
    regs[0x30 / 2] = 0x800c;
    regs[0x40 / 2] = regs[0x42 / 2] = 0x3b3b;
    const uintptr_t stride_probe = MF_HUD_MAP_BASE + 130;
    assert(mf_hud_layout_matches(regs, MF_HUD_MAP_BASE, stride_probe));
    assert(!mf_hud_layout_matches(regs, MF_HUD_MAP_BASE - 8192, stride_probe));
    assert(!mf_hud_layout_matches(regs, MF_HUD_MAP_BASE, stride_probe + 2));
    static const unsigned invalid[] = {0x0e, 0x20, 0x28, 0x30, 0x3a, 0x3c, 0x40, 0x42, 0xe4};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        unsigned word = invalid[i] / 2;
        regs[word] ^= invalid[i] == 0x0e ? 0x2000 : 1;
        assert(!mf_hud_layout_matches(regs, MF_HUD_MAP_BASE, stride_probe));
        regs[word] ^= invalid[i] == 0x0e ? 0x2000 : 1;
    }

    for (unsigned i = 0; i < VRAM_WORDS + 2; ++i) patterns[i] = SENTINEL;
    for (unsigned i = 0; i < 256; ++i) cram[i] = SENTINEL;
    mf_hud_upload(patterns + 1, cram);
    assert(patterns[0] == SENTINEL);
    uint32_t hash = 2166136261u;
    for (unsigned i = 1; i <= 89 * 32; ++i) {
        unsigned hi = patterns[i] >> 8, lo = patterns[i] & 255;
        assert(hi == 0 || (hi >= MF_HUD_PALETTE_FIRST && hi < MF_HUD_PALETTE_END));
        assert(lo == 0 || (lo >= MF_HUD_PALETTE_FIRST && lo < MF_HUD_PALETTE_END));
        hash = (hash ^ hi) * 16777619u;
        hash = (hash ^ lo) * 16777619u;
    }
    assert(hash == 0x6468038u); /* Native RGB555 tile indices after upload. */
    for(unsigned i=89*32+1;i<=116*32;++i) {
        unsigned hi=patterns[i]>>8, lo=patterns[i]&255;
        assert(hi==0 || (hi>=MF_HUD_PALETTE_FIRST && hi<MF_HUD_PALETTE_END));
        assert(lo==0 || (lo>=MF_HUD_PALETTE_FIRST && lo<MF_HUD_PALETTE_END));
    }
    for (unsigned i = 116 * 32 + 1; i < VRAM_WORDS + 2; ++i) assert(patterns[i] == SENTINEL);
    for (unsigned i = 0; i < 256; ++i)
        assert((cram[i] != SENTINEL) == (i >= MF_HUD_PALETTE_FIRST && i < MF_HUD_PALETTE_END));
}

static unsigned render(const mf_hud_view *view)
{
    mf_hud_prepare(&cache, view);
    return mf_hud_commit(&cache, map);
}

static void preview(const char *path, const mf_hud_view *view)
{
    assert(render(view));
    FILE *file = fopen(path, "wb");
    assert(file);
    fprintf(file, "P6\n320 240\n255\n");
    for (unsigned y = 0; y < 240; ++y) {
        for (unsigned x = 0; x < 320; ++x) {
            uint16_t name = cell(x / 8, y / 8);
            unsigned r = 17, g = 17, b = 25;
            if (owned(x / 8, y / 8) && name >= 512) {
                unsigned offset = (name - 512) * 32 + (y % 8) * 8 + x % 8;
                uint16_t pair = patterns[1 + offset / 2];
                unsigned index = offset & 1 ? pair & 255 : pair >> 8;
                if (index) {
                    uint16_t color = cram[index];
                    r = (color & 31) * 255 / 31;
                    g = (color >> 5 & 31) * 255 / 31;
                    b = (color >> 10 & 31) * 255 / 31;
                }
            }
            const unsigned char rgb[3] = {r, g, b};
            assert(fwrite(rgb, sizeof(rgb), 1, file) == 1);
        }
    }
    assert(fclose(file) == 0);
}

int main(int argc, char **argv)
{
    mf_flame_fuel full = {.amount = MF_FUEL_CAPACITY};
    mf_flame_fuel low = {.amount = MF_FUEL_RESTART, .lock = MF_FUEL_RELEASED};
    mf_flame_fuel empty = {.lock = MF_FUEL_AWAIT_RELEASE};

    check_layout();
    for (unsigned i = 0; i < sizeof(map) / sizeof(*map); ++i) map[i] = SENTINEL;
    assert(mf_hud_player_view(-1, 100, &empty).rail == 0);
    assert(mf_hud_player_view(1, 100, &empty).rail == 1);
    assert(mf_hud_player_view(100, 100, &full).rail == 23);
    assert(mf_hud_player_view(99, 100, &full).rail == 22);
    assert(mf_hud_player_view(50, 100, &low).rail == 11);
    assert(mf_hud_player_view(50, 100, &low).fuel == 2);
    assert(mf_hud_player_view(50, 100, &low).low);
    assert(mf_hud_player_view(0, 100, &empty).fuel == 0);
    assert(!mf_hud_player_view(100, 100, &full).low);
    mf_flame_fuel locked = {.amount = MF_FUEL_CAPACITY, .lock = MF_FUEL_AWAIT_RELEASE};
    assert(mf_hud_player_view(100, 100, &locked).low);

    mf_hud_view view = {
        .player = {mf_hud_player_view(100, 100, &full), mf_hud_player_view(100, 100, &full)},
        .quota = 6
    };
    unsigned first = render(&view);
    assert(first == MF_HUD_OWNED_CELLS + MF_HUD_COMBAT_CELLS);
    assert(render(&view) == 0);
    assert(!cache.pending);
    assert(cell(36, 1) == 'P' * 2 && cell(37, 1) == '2' * 2);
    assert(cell(27, 2) == 'P' * 2 && cell(37, 2) == 'T' * 2);
    assert(cell(26, 3) == ' ' * 2 && cell(26, 4) == ' ' * 2);
    const uint16_t zero = cell(17, 2);
    for (unsigned x = 17; x < 23; ++x) assert(cell(x, 2) == zero);
    uint16_t solo_quota = cell(23, 3);

    ++view.score;
    unsigned one_digit = render(&view);
    assert(one_digit == 1 && cell(22, 2) != zero);
    const uint16_t one = cell(22, 2);
    view.score = UINT_MAX;
    assert(render(&view) && cell(15, 2) != ' ' * 2 && cell(24, 2) != ' ' * 2);
    view.score = 1;
    view.chuck_active = 1; view.quota = 10;
    unsigned joined = render(&view);
    assert(joined > 0 && cell(26, 3) >= 512);
    assert(cell(23, 3) != solo_quota);
    assert(cell(22, 2) == one);
    for (unsigned y = 0; y < 30; ++y)
        for (unsigned x = 0; x < 64; ++x)
            assert((cell(x, y) != SENTINEL) == owned(x, y));

    uint16_t p2_before = cell(33, 3), p2_fuel = cell(33, 4);
    view.player[0] = mf_hud_player_view(0, 100, &empty);
    unsigned damage_and_fuel = render(&view);
    assert(damage_and_fuel > 0 && damage_and_fuel <= 24);
    assert(cell(33, 3) == p2_before && cell(33, 4) == p2_fuel);
    view.player[1] = mf_hud_player_view(57, 100, &low);
    assert(render(&view) && cell(33, 3) != p2_before && cell(33, 4) != p2_fuel);
    view.quota = 0; view.kos = 42;
    assert(render(&view));
    assert(cell(18, 3) != ' ' * 2 && cell(19, 3) == ' ' * 2); /* KOs 0042 */

    /* Free-camera/victory clears and Level 2 handoff cancel queued writes. */
    view.score = 24850;
    mf_hud_prepare(&cache, &view);
    mf_hud_invalidate(&cache);
    memset(map, 0, sizeof(map));
    map[2 * MF_HUD_MAP_STRIDE + 2] = 'L' * 2;
    assert(mf_hud_commit(&cache, map) == 0 && cell(2, 2) == 'L' * 2);
    unsigned restored = render(&view);
    assert(restored == MF_HUD_OWNED_CELLS + MF_HUD_COMBAT_CELLS && render(&view) == 0);

    view.target[0]=1; view.target[1]=2;
    view.target_hp[0]=3; view.target_hp[1]=6;
    assert(render(&view) && cell(2,6)>=512 && cell(26,6)>=512);
    assert(render(&view)==0);
    assert(cram[0x3a]==0x876f && cram[0x3f]==0x9478 && cram[0x37]==0x99df);
    assert(pixel_index(23,48)==0x3a && pixel_index(215,48)==0x3f);
    assert(pixel_index(24,59)==0x37 && pixel_index(216,59)==0x37);
    for(unsigned hp=0;hp<=6;++hp) {
        view.target_hp[0]=hp;
        render(&view);
        assert(pixel_index(22,59)==0 && pixel_index(23,59)==0x22);
        assert(pixel_index(104,59)==0x22 && pixel_index(105,59)==0);
        assert(pixel_index(103,59)==(hp==6?0x37:0x29));
        assert(pixel_index(24,59)==(hp?0x37:0x29));
    }
    view.target[0]=2;
    assert(render(&view)>0 && pixel_index(23,48)==0x3f && pixel_index(24,59)==0x37);
    for(unsigned x=16;x<304;++x) {
        assert(!pixel_index(x,54) && !pixel_index(x,55));
    }
    uint16_t player_cell=cell(2,1);
    view.chuck_active=0;
    assert(render(&view) && cell(26,6)==' '*2);
    view.chuck_active=1; view.boss_hp=42;
    assert(render(&view) && cell(2,6)==' '*2 && cell(18,5)>=512 && cell(7,6)>=512);
    assert(cell(2,1)==player_cell);
    assert(cram[0x39]==0xfe00);
    for(unsigned x=144;x<184;++x)
        assert(!pixel_index(x,46) && !pixel_index(x,47));
    for(unsigned col=18;col<23;++col) {
        assert(cell(col,7)==' '*2);
        for(unsigned row=0;row<6;++row) {
            unsigned ink=0;
            for(unsigned x=0;x<8;++x)ink|=pixel_index(144+(col-18)*7+x,40+row)==0x39;
            assert(ink);
        }
    }
    for(unsigned hp=1;hp<=75;++hp) {
        view.boss_hp=hp;
        render(&view);
        assert(pixel_index(62,51)==0 && pixel_index(63,51)==0x22);
        assert(pixel_index(256,51)==0x22 && pixel_index(257,51)==0);
        assert(pixel_index(64,51)==0x3b);
        assert(pixel_index(255,51)==(hp>=72?0x3b:0x29));
    }
    view.boss_hp=0; view.target[0]=view.target[1]=0; view.go=1;
    assert(render(&view) && cell(33,5)>=512 && cell(18,5)==' '*2 && cell(7,6)==' '*2);
    view.go=0;
    assert(render(&view)==4 && cell(33,5)==' '*2);

    printf("PASS NBG0 ranges, RGB555/index upload, HP/fuel, score/KO, ownership and handoff\n"
           "Map writes: initial %u, unchanged 0, one score digit %u, join %u, "
           "P1 empty HP/fuel %u, restore %u\n",
           first, one_digit, joined, damage_and_fuel, restored);
    if (argc >= 2) {
        mf_flame_fuel partial = {.amount = MF_FUEL_CAPACITY * 4 / 6};
        view.player[0] = mf_hud_player_view(81, 100, &partial);
        view.player[1] = mf_hud_player_view(63, 100, &full);
        view.kos = 4; view.quota = 6;
        view.target[0]=1; view.target_hp[0]=6;
        view.target[1]=2; view.target_hp[1]=3;
        preview(argv[1], &view);
        if(argc>=3) {
            view.boss_hp=58;
            preview(argv[2], &view);
        }
        if(argc>=4) {
            view.boss_hp=0; view.target[0]=view.target[1]=0; view.go=1;
            preview(argv[3], &view);
        }
    }
    return 0;
}
