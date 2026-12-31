#include "arcade_hud.h"
#include <string.h>

#include "arcade_hud_tiles.h"
#if MF_EUGENE_COMBAT
#include "combat_config.h"
#include "eugene_combat.h"
#endif

enum { TILE_BYTES = 64, STOCK_GLYPH = 128, STOCK_SPACE = STOCK_GLYPH + ' ', RAIL_STEPS = 23 };

typedef char hud_tile_range_ok[
    MF_HUD_PATTERN_BASE >= 0x25e64000u && (MF_HUD_PATTERN_BASE & (TILE_BYTES - 1)) == 0 &&
    HUD_TILE_COUNT * TILE_BYTES <= MF_HUD_PATTERN_END - MF_HUD_PATTERN_BASE &&
    MF_HUD_PATTERN_END <= MF_HUD_CHARACTER_END &&
    MF_HUD_CHARACTER_END <= MF_HUD_MAP_BASE ? 1 : -1];
typedef char hud_palette_range_ok[
    sizeof(palette) / sizeof(*palette) <= MF_HUD_PALETTE_END - MF_HUD_PALETTE_FIRST ? 1 : -1];

mf_hud_player mf_hud_player_view(int hp, unsigned max_hp, const mf_flame_fuel *fuel)
{
    unsigned health = hp > 0 ? (unsigned)hp : 0;
    unsigned amount = fuel->amount;
    if (health > max_hp) health = max_hp;
    if (amount > MF_FUEL_CAPACITY) amount = MF_FUEL_CAPACITY;
    unsigned rail = max_hp ? health * RAIL_STEPS / max_hp : 0;
    return (mf_hud_player){
        health && !rail ? 1 : rail,
        (amount * 6 + MF_FUEL_CAPACITY - 1) / MF_FUEL_CAPACITY,
        amount <= MF_FUEL_RESTART || !mf_fuel_can_start(fuel)
    };
}

int mf_hud_layout_matches(const volatile uint16_t *sgl_regs, uintptr_t map_origin,
                          uintptr_t map_stride_probe)
{
    /* SGL 3.02j's write shadow is in VDP2 register order. Hardware configuration
       ports used here are write-only. slLocate independently checks the CPU map. */
    return map_origin == MF_HUD_MAP_BASE &&
           map_stride_probe == MF_HUD_MAP_BASE + (MF_HUD_MAP_STRIDE + 1) * 2 &&
           (sgl_regs[0x0e / 2] & 0x3200u) == 0x1200u && /* RGB555 CRAM, split B bank */
           (sgl_regs[0x20 / 2] & 0x0101u) == 1 &&       /* NBG0 on, transparent zero */
           (sgl_regs[0x28 / 2] & 0x007fu) == 0x10 &&    /* 8x8, 256 colors */
           sgl_regs[0x30 / 2] == 0x800cu &&             /* 1-word, 10-bit, B1 */
           (sgl_regs[0x3a / 2] & 3u) == 0 &&            /* 1x1 page per plane */
           (sgl_regs[0x3c / 2] & 7u) == 0 &&            /* NBG0 map offset */
           sgl_regs[0x40 / 2] == 0x3b3bu && sgl_regs[0x42 / 2] == 0x3b3bu &&
           (sgl_regs[0xe4 / 2] & 7u) == 0;              /* NBG0 palette offset */
}

void mf_hud_upload(volatile uint16_t *character_vram, volatile uint16_t *cram)
{
#if MF_ROXIE_COMBAT
    static const uint8_t roxie_glyphs[5][6] = {
        {30,27,30,28,27,27}, {14,27,27,27,27,14}, {27,27,14,14,27,27},
        {31,12,12,12,12,31}, {31,24,30,24,24,31}
    };
    _Static_assert(HUD_TILE_COUNT+5<=128,"Roxie glyphs overlap the stock font");
    for(unsigned letter=0;letter<5;letter++)
        for(unsigned row=0;row<8;row++)
            for(unsigned pair=0;pair<4;pair++) {
                unsigned mask=row<6?roxie_glyphs[letter][row]<<2:0;
                unsigned left=mask&(128u>>(pair*2))?0x3b:0;
                unsigned right=mask&(64u>>(pair*2))?0x3b:0;
                character_vram[(HUD_TILE_COUNT+letter)*32+row*4+pair]=(left<<8)|right;
            }
#endif
#if MF_EUGENE_COMBAT
    static const uint8_t enemy_glyphs[][6]={
        {31,24,30,24,24,31}, {27,27,27,27,27,14},
        {15,24,24,27,27,15}, {27,31,31,27,27,27},
#if MF_ARCADE_HYBRID
        /* H, A and K. Hank reuses Eugene's N. */
        {27,27,31,27,27,27}, {14,27,27,31,27,27}, {27,26,28,28,26,27}
#endif
    };
    enum { LETTERS=sizeof(enemy_glyphs)/sizeof(enemy_glyphs[0]) };
    _Static_assert(HUD_TILE_COUNT+5+LETTERS<=128,"Enemy glyphs overlap stock font");
    for(unsigned letter=0;letter<LETTERS;letter++)
        for(unsigned row=0;row<8;row++)
            for(unsigned pair=0;pair<4;pair++) {
                unsigned mask=row<6?enemy_glyphs[letter][row]<<2:0;
                unsigned left=mask&(128u>>(pair*2))?MF_HUD_EUGENE_INK:0;
                unsigned right=mask&(64u>>(pair*2))?MF_HUD_EUGENE_INK:0;
                character_vram[(HUD_TILE_COUNT+5+letter)*32+row*4+pair]=(left<<8)|right;
            }
#endif
    const uint8_t *src = packed_patterns;
    uint8_t history[256];
    unsigned pos = 0;
    uint16_t high = 0;

    /* Expand once, while the display is blank. Always write full VRAM words. */
    while (pos < HUD_TILE_COUNT * TILE_BYTES) {
        unsigned control = *src++;
        for (unsigned mask = 1; mask < 256 && pos < HUD_TILE_COUNT * TILE_BYTES; mask <<= 1) {
            unsigned distance = 0, count = 1;
            uint8_t literal = 0;
            if (control & mask) {
                unsigned match = *src++;
                if(match & 128u) {
                    distance=((match>>3)&15u)+1;
                    count=(match&7u)+3;
                } else {
                    count=match;
                    distance=*src++ + 1;
                }
            } else {
                literal = *src++;
            }
            while (count--) {
                uint8_t pixel = distance ? history[(pos - distance) & 255u] : literal;
                history[pos & 255u] = pixel;
                if (pos++ & 1u) *character_vram++ = high | pixel;
                else high = (uint16_t)pixel << 8;
            }
        }
    }
    for (pos = 0; pos < sizeof(palette) / sizeof(*palette); ++pos)
        cram[MF_HUD_PALETTE_FIRST + pos] = palette[pos];
#if MF_EUGENE_COMBAT
    cram[MF_HUD_EUGENE_INK]=0x8000u | 16u | (31u<<5) | (5u<<10);
#endif
}

#if MF_ARCADE_HYBRID
/* Dedicated rooftop masks. Do not flatten the anti-aliased Bruce
   tiles into a single ink or read back patterns during active scanout. */
static const uint8_t brion_letters[]={116,117,118,119,120};
void mf_hud_brion_ink(volatile uint16_t *patterns,volatile uint16_t *cram)
{
    static const unsigned char rows[5][6]={
        {30,27,30,27,27,30},{30,27,30,28,26,27},{31,12,12,12,12,31},
        {14,27,27,27,27,14},{27,31,31,27,27,27}
    };
    /* BI00.TGA pants (23,62), index 132, RGB 173/181/33. */
    cram[MF_HUD_EUGENE_INK]=0x92d5;
    /* Six-pixel pitch centers 29 ink columns at x=159 in cells 18..22.
       Build the outline across tile edges before splitting into VRAM words. */
    unsigned lines[10]={0};
    for(unsigned y=0;y<6;y++)
        for(unsigned i=0;i<5;i++)lines[y+2]|=(unsigned)rows[i][y]<<(26-6*i);
    for(unsigned y=0;y<8;y++){
        unsigned adjacent=lines[y]|lines[y+1]|lines[y+2];
        unsigned outline=adjacent | adjacent>>1 | adjacent<<1;
        for(unsigned x=0;x<40;x+=2){
            unsigned word=0;
            for(unsigned k=x;k<x+2;k++){
                unsigned bit=k<32?0x80000000u>>k:0;
                word=(word<<8)|(lines[y+1]&bit?MF_HUD_EUGENE_INK: outline&bit?MF_HUD_PALETTE_FIRST:0);
            }
            patterns[32*brion_letters[x/8]+4*y+(x%8)/2]=word;
        }
    }
}
#endif

static uint16_t pattern_name(unsigned tile)
{
    if (tile >= STOCK_GLYPH) return (uint16_t)((tile - STOCK_GLYPH) * 2);
    /* B1 begins at name 0. 8-bit patterns take two 32-byte name units. */
    return (uint16_t)((MF_HUD_PATTERN_BASE - 0x25e60000u) / 32u + tile * 2);
}

static void player_cells(mf_hud_cache *cache, const mf_hud_player *player, unsigned index)
{
    unsigned offset = index ? MF_HUD_PLAYER_COLS + MF_HUD_CENTER_COLS : 0;
    for (unsigned col = 0; col < MF_HUD_PLAYER_COLS; ++col) {
        cache->next[0][offset + col] = name_and_frame[index][0][col];
        cache->next[1][offset + col] = name_and_frame[index][1][col];
        cache->next[3][offset + col] = torch_row[player->low][player->fuel][col];
    }
    uint8_t *rail=cache->next[2]+offset;
    int fill=player->rail;
    rail[0]=rail_left[fill<2?fill:2];
    for(int col=1;col<11;++col) {
        int local=fill-2*col+1;
        rail[col]=rail_body[local<0?0:local>3?3:local];
    }
    rail[11]=rail_right[fill>21?fill-21:0];
}

static unsigned digits(uint8_t *out, unsigned value, unsigned minimum, const uint8_t *tiles)
{
    /* Build backwards, then reverse inside the caller's ten-cell scratch. */
    unsigned count = 0;
    do {
        out[count++] = tiles[value % 10];
        value /= 10;
    } while (value || count < minimum);
    for (unsigned a = 0; a < count / 2; ++a) {
        uint8_t tmp = out[a];
        out[a] = out[count - 1 - a];
        out[count - 1 - a] = tmp;
    }
    return count;
}

static void center(mf_hud_cache *cache, unsigned row, const uint8_t *text, unsigned count)
{
    unsigned offset = MF_HUD_PLAYER_COLS + (MF_HUD_CENTER_COLS - count) / 2;
    for (unsigned i = 0; i < count; ++i)
        cache->next[row][offset + i] = text[i];
}

static void combat_bar(uint8_t *cells,unsigned x,unsigned width,unsigned kind,unsigned hp,unsigned max)
{
    unsigned fill=(hp*(width-2)+max-1)/max;
    uint8_t *rail=cells+x;
    rail[0]=target_caps[0];
    for(unsigned col=1;col<width-1;++col)
        rail[col]=target_rails[(kind==2?2:0)+(col<=fill)];
    rail[width-1]=target_caps[1];
}

void mf_hud_prepare(mf_hud_cache *cache, const mf_hud_view *view)
{
    enum { GOLD_SLASH = 10, GOLD_O, GOLD_K, GOLD_SMALL_S };
    static const char join[] = "PRESS START";
    uint8_t text[MF_HUD_CENTER_COLS];
    unsigned width, n;

    if (cache->pending || (cache->prepared &&
        !memcmp(view, &cache->last, sizeof(*view)))) return;

    for (unsigned row = 0; row < MF_HUD_ROWS; ++row)
        for (unsigned col = 0; col < MF_HUD_COLS; ++col)
            cache->next[row][col] = STOCK_SPACE;

    player_cells(cache, &view->player[0], 0);
    if (view->chuck_active) {
        player_cells(cache, &view->player[1], 1);
    } else {
        unsigned offset = MF_HUD_PLAYER_COLS + MF_HUD_CENTER_COLS;
        cache->next[0][offset + 10] = STOCK_GLYPH + 'P';
        cache->next[0][offset + 11] = STOCK_GLYPH + '2';
        for (unsigned i = 0; i < sizeof(join) - 1; ++i)
            cache->next[1][offset + 1 + i] = (uint8_t)(STOCK_GLYPH + join[i]);
    }

    center(cache, 0, score_title, sizeof(score_title));
    width = digits(text, view->score, 6, score_digits);
    center(cache, 1, text, width);

    text[0] = gold_glyphs[GOLD_K]; text[1] = gold_glyphs[GOLD_O];
    if (view->quota) {
        text[2] = STOCK_SPACE;
        /* Stage quotas are two digits. Reserve one extra digit for progress. */
        n = digits(text + 3, view->kos > 999u ? 999u : view->kos, 2, gold_glyphs);
        text[3 + n] = gold_glyphs[GOLD_SLASH];
        width = 4 + n + digits(text + 4 + n, view->quota > 999u ? 999u : view->quota, 2, gold_glyphs);
    } else {
        text[2] = gold_glyphs[GOLD_SMALL_S];
        text[3] = STOCK_SPACE;
        width = 4 + digits(text + 4, view->kos > 999999u ? 999999u : view->kos, 4, gold_glyphs);
    }
    center(cache, 2, text, width);
    memset(cache->combat_next,STOCK_SPACE,sizeof(cache->combat_next));
    if(view->go)memcpy(cache->combat_next,go_tiles,sizeof(go_tiles));
    if(view->boss_hp) {
        memcpy(cache->combat_next+77,target_labels[2],5);
#if MF_ARCADE_HYBRID
        if(view->brion)memcpy(cache->combat_next+77,brion_letters,5);
#endif
        combat_bar(cache->combat_next+5,5,26,2,view->boss_hp,75);
    } else {
        for(unsigned p=0;p<2;++p)
            if(view->target[p] && (!p || view->chuck_active)) {
                unsigned kind=view->target[p]-1;
#if MF_ROXIE_COMBAT
                if(kind==3) {
                    for(unsigned i=0;i<5;i++)cache->combat_next[6+p*24+i]=HUD_TILE_COUNT+i;
                    combat_bar(cache->combat_next+41,p*24,12,0,view->target_hp[p],8);
                    continue;
                }
#endif
#if MF_EUGENE_COMBAT
#if MF_ARCADE_HYBRID
                if(kind==6) {
                    static const uint8_t vic[]={STOCK_GLYPH+'V',STOCK_GLYPH+'I',STOCK_GLYPH+'C'};
                    memcpy(cache->combat_next+6+p*24,vic,sizeof vic);
                    combat_bar(cache->combat_next+41,p*24,12,0,view->target_hp[p],MF_ENEMY_MAX_HP);
                    continue;
                }
                if(kind==5) {
                    static const uint8_t name[]={4,5,3,6};
                    for(unsigned i=0;i<sizeof(name);i++)cache->combat_next[6+p*24+i]=HUD_TILE_COUNT+5+name[i];
                    combat_bar(cache->combat_next+41,p*24,12,0,view->target_hp[p],MF_HANK_HP);
                    continue;
                }
#endif
                if(kind==4) {
                    static const uint8_t name[]={0,1,2,0,3,0};
                    for(unsigned i=0;i<sizeof(name);i++)cache->combat_next[6+p*24+i]=HUD_TILE_COUNT+5+name[i];
                    combat_bar(cache->combat_next+41,p*24,12,0,view->target_hp[p],MF_EUGENE_HP);
                    continue;
                }
#endif
                memcpy(cache->combat_next+5+p*24,target_labels[kind],7);
                combat_bar(cache->combat_next+41,p*24,12,kind,view->target_hp[p],6);
            }
    }
    cache->last = *view;
    cache->prepared = 1;
    /* Publish only after the complete cell array is ready for the VBlank IRQ. */
    __asm__ volatile ("" ::: "memory");
    cache->pending = 1;
}

unsigned mf_hud_commit(mf_hud_cache *cache, volatile uint16_t *map)
{
    unsigned writes = 0;
    if (!cache->pending) return 0;
    __asm__ volatile ("" ::: "memory");
    for (unsigned row = 0; row < MF_HUD_ROWS; ++row) {
        volatile uint16_t *line = map + (row + 1) * MF_HUD_MAP_STRIDE;
        for (unsigned col = 0; col < MF_HUD_COLS; ++col) {
            uint8_t tile = cache->next[row][col];
            unsigned x;
            if (col < MF_HUD_PLAYER_COLS) x = col + 2;
            else if (col >= MF_HUD_PLAYER_COLS + MF_HUD_CENTER_COLS) x = col + 4;
            else {
                if (row == 3) continue; /* Legacy location and car warnings own this span. */
                x = col + 3;
            }
            if (!cache->valid || cache->shadow[row][col] != tile) {
                line[x] = pattern_name(tile);
                cache->shadow[row][col] = tile;
                ++writes;
            }
        }
    }
    for(unsigned i=0;i<MF_HUD_COMBAT_CELLS;++i) {
        uint8_t tile=cache->combat_next[i];
        if(!cache->valid || cache->combat_shadow[i]!=tile) {
            unsigned offset=i<5 ? 5*MF_HUD_MAP_STRIDE+33+i :
                (i<41 ? 6*MF_HUD_MAP_STRIDE+2+i-5 :
                 i<77 ? 7*MF_HUD_MAP_STRIDE+2+i-41 : 5*MF_HUD_MAP_STRIDE+18+i-77);
            map[offset]=pattern_name(tile);
            cache->combat_shadow[i]=tile;
            ++writes;
        }
    }
    cache->valid = 1;
    __asm__ volatile ("" ::: "memory");
    cache->pending = 0;
    return writes;
}

void mf_hud_invalidate(mf_hud_cache *cache)
{
    cache->pending = 0;
    __asm__ volatile ("" ::: "memory");
    cache->prepared = cache->valid = 0;
}
