#include "performance_audit.h"
#include "build-info.h"
#include "city_neon.h"
#include "world_config.h"
#if MF_LIVE_CITY_PARALLAX
#include <jo/jo.h>
#include "parallax.h"
#include "live_city_data.h"
static int live_ready,live_error;
#if MF_LEVEL1_WORLD_FLOW
#include "intersection_data.h"
#if MF_MEGA_ARCADE
#include "mega_arcade.h"
#if MF_ARCADE_HYBRID
#include "arcade_hybrid.h"
enum {
    DANCE_WALL_COLUMNS = MF_HYBRID_WIDTH / 8,
    DANCE_WALL_FIRST_ROW = 10, DANCE_WALL_ROWS = 11,
    DANCE_WALL_MAP_BYTES = DANCE_WALL_COLUMNS * DANCE_WALL_ROWS * 2,
    DANCE_WALL_TILES = MF_DJ_WALL_TILES,
    DANCE_WALL_BYTES = DANCE_WALL_MAP_BYTES + DANCE_WALL_TILES * 64,
    HYBRID_BACKDROP_TILES = 1 + DANCE_WALL_TILES
};
#define dance_wall ((unsigned char *)MF_WORLD_PACK_ADDRESS)
#endif
#define MF_ARCADE_BACKGROUND_DECODER
#include "mega_arcade_data.h"
#endif

typedef struct {
    unsigned tiles, blocks, packed_bytes, payload_bytes, offset_bytes, map_bytes, nodes;
    int width, rows;
    const short (*huffman)[2];
    const char *pack, *offsets, *map;
} world_background;

static const world_background exterior = {
    MF_INTERSECTION_TILES, MF_INTERSECTION_BLOCKS, MF_INTERSECTION_PACK_BYTES,
    MF_INTERSECTION_PACK_DATA_BYTES, MF_INTERSECTION_OFFSET_BYTES, MF_INTERSECTION_MAP_BYTES,
    MF_INTERSECTION_HUFF_NODES, MF_INTERSECTION_WIDTH, MF_INTERSECTION_ROWS,
    mf_intersection_huffman,"IXPACK.BIN","IXOFF.BIN","IXMAP.BIN"
};
#if MF_MEGA_ARCADE
static const world_background arcade = {
    MF_ARCADE_TILES, MF_ARCADE_BLOCKS, MF_ARCADE_PACK_BYTES, MF_ARCADE_PACK_DATA_BYTES,
    MF_ARCADE_OFFSET_BYTES, MF_ARCADE_MAP_BYTES, MF_ARCADE_HUFF_NODES,
    MF_ARCADE_WIDTH, MF_ARCADE_ROWS, mf_arcade_huffman,"ARPACK.BIN","AROFF.BIN","ARMAP.BIN"
};
static unsigned short exterior_palette[255];
static int world_arcade;
#if MF_ARCADE_HYBRID
static int world_stair;
static const world_background rooftop={.tiles=MF_ROOF_COLUMNS*30,.width=MF_ROOF_WIDTH,.rows=30};
static const world_background casino={.tiles=MF_CASINO_COLUMNS*30,.width=MF_CASINO_WIDTH,.rows=30};
#endif
#endif
static const world_background *background=&exterior;

static int world_camera_y(int camera)
{
#if MF_MEGA_ARCADE
#if MF_ARCADE_HYBRID
    if(background==&casino || background==&rooftop)return 0;
#endif
    if(world_arcade)return 0;
#endif
    return mf_world_camera_y(camera);
}
/* Load-time CPU source, fixed 1664-tile A0 residency. Neither SDK-owned bank
   nor the existing NBG2 skyline allocation is borrowed for facade graphics. */
static unsigned char *world_chunks;
static unsigned char *world_heap;
static unsigned char *world_packed;
/* The approved CD pack expands in place at stage load, descending by
   block. The range lies inside cartridge-independent Saturn low work RAM. */
#if MF_MEGA_ARCADE && (MF_ARCADE_TILES > MF_INTERSECTION_TILES || MF_ARCADE_TILES < MF_INTERSECTION_CACHE_TILES)
#error "Arcade tiles must fit the shared source index and cache tables"
#endif
#if MF_WORLD_SLOT_ADDRESS < 0x00200000u || (MF_WORLD_SLOT_ADDRESS & 1u) || MF_INTERSECTION_PACK_BYTES > MF_WORLD_RAW_BYTES
#error "Background tiles exceed low work RAM"
#endif
static unsigned char *world_offsets;
static unsigned short *world_refs;
static unsigned char world_decoded[512];
#define MF_WORLD_PACK_SECTOR 2048u
#define MF_WORLD_PACK_CHUNK 65536u
#define MF_WORLD_PACK_STORAGE (MF_WORLD_PACK_CHUNK+4u)
#define MF_WORLD_BACKGROUND_HEAP (MF_INTERSECTION_MAP_BYTES+4u+MF_INTERSECTION_OFFSET_BYTES+4u+MF_INTERSECTION_TILES*2u)
#define MF_WORLD_VIEW_ROWS 32
static void world_release(void) {
    if(world_heap)jo_free(world_heap);
    world_heap=world_packed=world_chunks=world_offsets=JO_NULL;
    world_refs=JO_NULL;
}
static int world_read(const char *name,void *dst,int expected) {
    int id=GFS_NameToId((Sint8 *)name),length=0;
    GfsHn file;
    Sint32 sector=0,count=0,last=0;
    if(id<0 || !(file=GFS_Open(id)))return 0;
    GFS_GetFileSize(file,&sector,&count,&last);
    GFS_Close(file);
    if(sector<=0 || count<=0 || last<=0 || last>sector ||
       count>expected/sector+1 || (count-1)*sector+last!=expected)return 0;
    return jo_fs_read_file_ptr(name,dst,&length)!=JO_NULL && length==expected;
}
/* Read only at stage load, with CD DMA still targeting high work RAM.
   The pack is one file; seek by sector before each read so a retry after
   a short transfer restarts at the same offset. */
static int world_asset_read(const char *name,unsigned char *target,unsigned packed_bytes) {
    int id=GFS_NameToId((Sint8 *)name),ok=0;
    GfsHn file;
    Sint32 sector=0,count=0,last=0;
    unsigned char *staging=JO_NULL;
    unsigned offset,bytes;
    if(id<0 || !(file=GFS_Open(id)))return 0;
    GFS_GetFileSize(file,&sector,&count,&last);
    if(sector!=MF_WORLD_PACK_SECTOR ||
       count!=(Sint32)((packed_bytes+MF_WORLD_PACK_SECTOR-1)/MF_WORLD_PACK_SECTOR) ||
       last!=(Sint32)(packed_bytes-(count-1)*MF_WORLD_PACK_SECTOR))goto done;
    staging=jo_malloc_with_behaviour(MF_WORLD_PACK_STORAGE,JO_MALLOC_TRY_REUSE_BLOCK);
    if(!staging)goto done;
    for(offset=0;offset<packed_bytes;offset+=bytes) {
        unsigned i,retry,sectors;
        bytes=packed_bytes-offset;
        if(bytes>MF_WORLD_PACK_CHUNK)bytes=MF_WORLD_PACK_CHUNK;
        sectors=(bytes+MF_WORLD_PACK_SECTOR-1)/MF_WORLD_PACK_SECTOR;
        for(retry=0;retry<3;retry++)
            if(GFS_Seek(file,offset/MF_WORLD_PACK_SECTOR,GFS_SEEK_SET)>=0 &&
               GFS_Fread(file,sectors,staging,bytes)==(Sint32)bytes)break;
        if(retry==3)goto done;
        for(i=0;i<bytes;i++)target[offset+i]=staging[i];
    }
    ok=1;
done:
    if(staging)jo_free(staging);
    GFS_Close(file);
    return ok;
}
#if MF_ARCADE_HYBRID
int mf_boot_read(const char *name,void *dst,unsigned bytes)
{
    return world_asset_read(name,dst,bytes);
}
#endif
static int world_pack_read(unsigned char *target) {
#if MF_ARCADE_HYBRID
    if(background==&exterior)return world_asset_read("ZSTREET.BIN",target,MF_WORLD_RAW_BYTES);
#endif
    return world_asset_read(background->pack,target,background->packed_bytes);
}
static int world_pack_load(void) {
    unsigned raw_bytes=background->blocks*512u;
    unsigned heap_bytes=background->map_bytes+background->offset_bytes+8u+background->tiles*2u;
#if MF_ARCADE_HYBRID
    if (background == &arcade) heap_bytes += HYBRID_BACKDROP_TILES * 2u;
#endif
    unsigned char *packed=(unsigned char *)((unsigned long)MF_WORLD_PACK_LIMIT-raw_bytes);
    if(raw_bytes>MF_WORLD_RAW_BYTES || background->packed_bytes>raw_bytes ||
       heap_bytes>MF_WORLD_BACKGROUND_HEAP || !world_pack_read(packed))return 0;
    world_packed=packed;
    if(!world_heap)
        world_heap=jo_malloc_with_behaviour(MF_WORLD_BACKGROUND_HEAP,JO_MALLOC_TRY_REUSE_BLOCK);
    if(!world_heap)return 0;
    if((unsigned long)world_heap+MF_WORLD_BACKGROUND_HEAP>0x060c0000u)return 0;
    world_chunks=world_heap;
    world_offsets=world_chunks+background->map_bytes+4u;
    world_refs=(unsigned short *)(world_offsets+background->offset_bytes+4u);
    return 1;
}

/* Independently bounded 512-byte blocks (eight source tiles), used at load. */
static unsigned world_offset(unsigned group) {
    const unsigned char *p=world_offsets+group*4;
    return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|((unsigned)p[2]<<8)|p[3];
}
static int world_decode(unsigned group) {
    unsigned at,end,bit=0,out=0;
    if(group>=background->blocks)return 0;
    at=world_offset(group);end=world_offset(group+1);
    if(at>=end || end>background->payload_bytes)return 0;
    while(out<512) {
        int node=0;unsigned n,d=0,i;
        while(node>=0) {
            if((unsigned)node>=background->nodes || at>=end)return 0;
            node=background->huffman[node][(world_packed[at]>>(7-bit))&1];
            if(++bit==8){bit=0;++at;}
        }
        n=(unsigned)(-node-1);
        if(n<256){world_decoded[out++]=(unsigned char)n;continue;}
        n=n-256+3;if(out+n>512)return 0;
        for(i=0;i<9;i++) {
            if(at>=end)return 0;
            d=(d<<1)|((world_packed[at]>>(7-bit))&1);
            if(++bit==8){bit=0;++at;}
        }
        ++d;if(d>out)return 0;
        for(i=0;i<n;i++){world_decoded[out]=world_decoded[out-d];++out;}
    }
    if(at+(bit!=0)!=end)return 0;
    return 1;
}
static int world_expand(void)
{
    unsigned group,i;
    if(world_offset(0)!=0 || world_offset(background->blocks)!=background->payload_bytes)return 0;
    for(group=background->blocks;group--;) {
        /* The output cannot overwrite bytes needed by an earlier block.
           Decode through scratch because this block's ranges may overlap. */
        if(world_offset(group)>group*512u || !world_decode(group))return 0;
        for(i=0;i<512;i++)world_packed[group*512u+i]=world_decoded[i];
    }
    return 1;
}

/* Counts cover the union of the current rectangle and the portion of the
   previous rectangle that could still be scanned out until the next callback. */
typedef struct { int left, right, top, bottom; } world_rect;
static world_rect world_ring, world_previous, world_ahead;
#ifdef __sh__
/* CPU-only table. world_cache_reset initializes it after each pack load. */
#define world_slot ((short *)MF_WORLD_SLOT_ADDRESS)
#else
static short world_slot[MF_INTERSECTION_TILES];
#endif
static unsigned short world_source[MF_INTERSECTION_CACHE_TILES];
static unsigned world_victim, world_ahead_cursor;
static int world_last_camera,world_scroll_dir;
enum { WORLD_GUARD_COLUMNS=43, WORLD_PREFETCH_TILES=8, WORLD_PREFETCH_CELLS=48 };

static world_rect world_window(int camera)
{
    int scroll=world_camera_y(camera);
    int top=scroll>0?(scroll-1)/8:0;
    int bottom=top+MF_WORLD_VIEW_ROWS;
    world_rect result={camera/8-1,camera/8-1+WORLD_GUARD_COLUMNS,top,
        bottom<background->rows?bottom:background->rows};
    return result;
}

static int world_same_window(world_rect a,world_rect b)
{
    return a.left==b.left && a.top==b.top && a.right==b.right && a.bottom==b.bottom;
}

static unsigned world_pattern(int column,int y)
{
    int at;
    if(column<0)column=0;
    if(column>=background->width/8)column=background->width/8-1;
    at=((column/16*background->rows+y)*16+column%16)*2;
    return (unsigned)(world_chunks[at]<<8)|world_chunks[at+1];
}

static unsigned world_render_pattern(int column,int y)
{
#if MF_ARCADE_HYBRID
    if(background==&casino || background==&rooftop){
        int stride=background->width/8;
        if(column<0)column=0;
        if(column>=stride)column=stride-1;
        return y*stride+column;
    }
#endif
#if MF_MEGA_ARCADE
    if(world_arcade) {
#if MF_ARCADE_HYBRID
        _Static_assert((int)MF_HYBRID_START == (int)MF_ARCADE_WIDTH && MF_HYBRID_START % 8 == 0,
                       "Hybrid backdrop must begin after the last approved tile");
        _Static_assert(MF_ARCADE_TILES + HYBRID_BACKDROP_TILES <= MF_INTERSECTION_TILES,
                       "Hybrid backdrop exceeds the source-slot arena");
        if (column >= MF_HYBRID_START / 8) {
            unsigned x=column-MF_HYBRID_START/8;
            if (y<DANCE_WALL_FIRST_ROW || y>=DANCE_WALL_FIRST_ROW+DANCE_WALL_ROWS)
                return MF_ARCADE_TILES;
            if (x>=DANCE_WALL_COLUMNS) x=DANCE_WALL_COLUMNS-1;
            unsigned at=((y-DANCE_WALL_FIRST_ROW)*DANCE_WALL_COLUMNS+x)*2;
            return MF_ARCADE_TILES+1+((unsigned)dance_wall[at]<<8)+dance_wall[at+1];
        }
#endif
        return world_pattern(column,y);
    }
#endif
    if(column<160 && y<7)return MF_INTERSECTION_BLANK;
    return world_pattern(column,y);
}

static void world_cache_reset(void)
{
    unsigned i;
    unsigned count=background->tiles;
#if MF_ARCADE_HYBRID
    if (background == &arcade) count += HYBRID_BACKDROP_TILES;
#endif
    for(i=0;i<count;i++){world_slot[i]=-1;world_refs[i]=0;}
    for(i=0;i<MF_INTERSECTION_CACHE_TILES;i++){world_source[i]=i;world_slot[i]=(short)i;}
    world_ring=world_previous=world_ahead=(world_rect){0,0,0,0};
    world_victim=world_ahead_cursor=0;
    world_last_camera=0;world_scroll_dir=1;
}

static void world_upload(unsigned slot,unsigned source)
{
    volatile unsigned short *cells=(volatile unsigned short *)VDP2_VRAM_A0+slot*32;
    const unsigned char *pixels;
    unsigned i;
    MF_PERF_BEGIN(tile_start);
#if MF_ARCADE_HYBRID
    if (background == &arcade && source >= MF_ARCADE_TILES) {
        if (source == MF_ARCADE_TILES) {
            for (i=0;i<32;i++) cells[i]=0x9797;
            MF_PERF_END(MF_PERF_TILE_UPLOAD,tile_start);
            mf_perf_stream(64,0,0);
            return;
        }
        pixels=dance_wall+DANCE_WALL_MAP_BYTES+(source-MF_ARCADE_TILES-1)*64;
    } else
#endif
        pixels=world_packed+source*64;
    for(i=0;i<32;i++)cells[i]=(unsigned short)((pixels[2*i]<<8)|pixels[2*i+1]);
    MF_PERF_END(MF_PERF_TILE_UPLOAD,tile_start);
    mf_perf_stream(64,0,0);
}

static unsigned world_resident(unsigned source)
{
    unsigned slot;
    MF_PERF_BEGIN(lookup_start);
    if(world_slot[source]>=0) {
        MF_PERF_END(MF_PERF_LOOKUP,lookup_start);
        return (unsigned)world_slot[source];
    }
    /* The largest adjacent union is below the slot capacity, so a victim
       always exists even when a speculative upload arrives at the guard. */
    while(world_refs[world_source[world_victim]]) {
        if(++world_victim==MF_INTERSECTION_CACHE_TILES)world_victim=0;
    }
    slot=world_victim;
    MF_PERF_END(MF_PERF_LOOKUP,lookup_start);
    MF_PERF_BEGIN(bind_start);
    world_slot[world_source[slot]]=-1;
    world_source[slot]=(unsigned short)source;
    world_slot[source]=(short)slot;
    if(++world_victim==MF_INTERSECTION_CACHE_TILES)world_victim=0;
    MF_PERF_END(MF_PERF_COPY,bind_start);
    world_upload(slot,source);
    return slot;
}

enum { WORLD_UNPIN=-1, WORLD_WRITE=0, WORLD_PIN=1 };

static void world_strip(int column,int first,int end,int op)
{
    int y;
    unsigned physical=(unsigned)column&127u;
    volatile unsigned short *map=(volatile unsigned short *)VDP2_VRAM_B0+
        (physical/64)*4096+physical%64;
    for(y=first;y<end;y++) {
        unsigned source=world_render_pattern(column,y);
        if(op)world_refs[source]=(unsigned short)(world_refs[source]+op);
        else {
            unsigned slot=world_resident(source);
            MF_PERF_BEGIN(name_start);
            map[y*64]=(unsigned short)(0x1000u|slot*2u);
            MF_PERF_END(MF_PERF_NAME_TABLE,name_start);
        }
    }
    if(!op)mf_perf_stream(0,(end-first)*2,0);
}

/* Visit only entering/leaving columns and rows. Half-open rectangles avoid
   double-counting the corner on a combined horizontal and vertical step. */
static void world_difference(world_rect a,world_rect b,int op)
{
    int col,top=a.top,bottom=a.bottom;
    if(b.top<bottom)bottom=b.top;
    if(b.bottom>top)top=b.bottom;
    for(col=a.left;col<a.right;col++) {
        if(col<b.left || col>=b.right || top<=bottom)
            world_strip(col,a.top,a.bottom,op);
        else {
            if(bottom>a.top)world_strip(col,a.top,bottom,op);
            if(top<a.bottom)world_strip(col,top,a.bottom,op);
        }
    }
}

static void world_prefetch(int camera)
{
    world_rect next;
    unsigned cells=0,uploads=0;
    int follow=camera+8*world_scroll_dir;
    if(follow<0)follow=0;
    int camera_max=background->width-320;
#if MF_ARCADE_HYBRID
    if (background==&arcade) camera_max=MF_HYBRID_END-320;
#endif
    if(follow>camera_max)follow=camera_max;
    next=world_window(follow);
    if(!world_same_window(next,world_ahead)) {
        world_ahead=next;
        world_ahead_cursor=0;
    }
    while(cells<WORLD_PREFETCH_CELLS && uploads<WORLD_PREFETCH_TILES &&
          world_ahead_cursor<MF_WORLD_VIEW_ROWS+WORLD_GUARD_COLUMNS) {
        unsigned index=world_ahead_cursor++,source;
        int col,y;
        MF_PERF_BEGIN(prefetch_start);
        if(index<MF_WORLD_VIEW_ROWS) {
            col=world_scroll_dir>0?next.right-1:next.left;
            y=next.top+(int)index;
            ++cells;
            if(y>=next.bottom || (col>=world_ring.left && col<world_ring.right &&
               y>=world_ring.top && y<world_ring.bottom)) {
                MF_PERF_END(MF_PERF_PREFETCH,prefetch_start);
                continue;
            }
        } else {
            col=next.left+(int)index-MF_WORLD_VIEW_ROWS;
            y=world_scroll_dir>0?next.bottom-1:next.top;
            ++cells;
            if(y>=world_ring.top && y<world_ring.bottom) {
                MF_PERF_END(MF_PERF_PREFETCH,prefetch_start);
                continue;
            }
        }
        source=world_render_pattern(col,y);
        MF_PERF_END(MF_PERF_PREFETCH,prefetch_start);
        if(world_slot[source]<0) {
            world_resident(source);
            ++uploads;
        }
    }
}

static void world_map_update(int camera)
{
    world_rect next=world_window(camera);
    if(camera!=world_last_camera) {
        int direction=camera>world_last_camera?1:-1;
        if(direction!=world_scroll_dir)world_ahead_cursor=0;
        world_scroll_dir=direction;
        world_last_camera=camera;
    }
    if(!world_same_window(world_previous,world_ring)) {
        MF_PERF_BEGIN(unpin_start);
        world_difference(world_previous,world_ring,WORLD_UNPIN);
        world_previous=world_ring;
        MF_PERF_END(MF_PERF_MARK,unpin_start);
    }
    if(!world_same_window(next,world_ring)) {
        MF_PERF_BEGIN(pin_start);
        /* Full discontinuities (such as exiting the gallery) already rebuild
           the ring. Retain overlap for all normal one-tile edge changes. */
        if(world_ring.right>world_ring.left &&
           (next.left-world_ring.left>1 || world_ring.left-next.left>1 ||
            next.top-world_ring.top>1 || world_ring.top-next.top>1)) {
            world_difference(world_ring,(world_rect){0,0,0,0},WORLD_UNPIN);
            world_ring=(world_rect){0,0,0,0};
        }
        world_difference(next,world_ring,WORLD_PIN);
        MF_PERF_END(MF_PERF_MARK,pin_start);
        world_difference(next,world_ring,WORLD_WRITE);
        world_previous=world_ring;
        world_ring=next;
        world_ahead_cursor=0;
    }
    world_prefetch(camera);
}

static int world_install(void)
{
    unsigned i;
    if(!world_pack_load() ||
       !world_read(background->offsets,world_offsets,background->offset_bytes) ||
       !world_read(background->map,world_chunks,background->map_bytes))return 0;
    for(i=0;i<background->map_bytes;i+=2)
        if(((unsigned)(world_chunks[i]<<8)|world_chunks[i+1])>=background->tiles)return 0;
#if MF_ARCADE_HYBRID
    /* The opening panorama is already expanded on disc. */
    if(background!=&exterior)
#endif
        if(!world_expand())return 0;
#if MF_ARCADE_HYBRID
    if(background==&arcade) {
        _Static_assert(DANCE_WALL_BYTES + MF_ARCADE_BLOCKS*512u <= MF_WORLD_RAW_BYTES,
                       "Dance wall overlaps expanded arcade tiles");
        if(!world_asset_read("DJWALL.BIN",dance_wall,DANCE_WALL_BYTES))return 0;
        for(i=0;i<DANCE_WALL_MAP_BYTES;i+=2)
            if(((unsigned)dance_wall[i]<<8)+dance_wall[i+1]>=DANCE_WALL_TILES)return 0;
    }
#endif
    for(i=0;i<MF_INTERSECTION_CACHE_TILES;i++)world_upload(i,i);
    world_cache_reset();
    return 1;
}

#if MF_ARCADE_HYBRID
/* No streaming while the static stair wall owns NBG1. world_install
   replaces maps and references on exit, casino resets its own refs. */
void *mf_stair_workspace(unsigned bytes)
{
    return world_stair==1 && bytes<=MF_WORLD_BACKGROUND_HEAP ? world_heap : JO_NULL;
}

/* Two existing B0 pages become a 512x1024 NBG1 plane pair. A0 and palette
   bank 1 retain their current owners and are restored by world_install. */
int mf_parallax_set_stair(unsigned short *palette)
{
    enum {COLS=58, ROWS=82, HEADER=258, NAMES=COLS*ROWS};
    if(world_stair==1)return 1;
    int size;
    unsigned short *data=(unsigned short *)jo_fs_read_file_in_dir("STARWAL.BIN","COMBAT",&size);
    if(!data)return 0;
    unsigned count=size>=2?data[0]:0;
    int ok=count && count<=MF_INTERSECTION_CACHE_TILES &&
           size==(int)((HEADER+NAMES)*2+count*64);
    for(int i=0;ok && i<NAMES;i++)ok=data[HEADER+i]<count;
    if(ok){
        slTVOff();
        if(!world_arcade && !world_stair)
            for(int i=0;i<255;i++)exterior_palette[i]=palette[i];
        jo_palette_to_cram(data+2,palette,255);
        slDMACopy(data+HEADER+NAMES,(void *)VDP2_VRAM_A0,count*64);
        slDMAWait();
        volatile unsigned short *map=(volatile unsigned short *)VDP2_VRAM_B0;
        for(int y=0;y<128;y++)for(int x=0;x<64;x++) {
            unsigned name=y<ROWS && x<COLS?data[HEADER+y*COLS+x]:0;
            map[y*64+x]=0x1000u|name*2u;
        }
        void *lower=(void *)(VDP2_VRAM_B0+8192);
        slPlaneNbg1(PL_SIZE_1x1);
        slMapNbg1((void *)VDP2_VRAM_B0,(void *)VDP2_VRAM_B0,lower,lower);
        slScrPosNbg1(0,415*65536);
        ok=slScrAutoDisp(NBG0ON|NBG1ON)>=0;
        world_stair=ok;
        slTVOn();
    }
    jo_free(data);
    return ok;
}

/* Reuse the panorama arena, pin tables and 43-column streaming window.
   Row-major storage makes a separate source name table unnecessary. */
enum { PENT_CELLS=40*30+6*11 };
_Static_assert(PENT_CELLS<=MF_INTERSECTION_CACHE_TILES,"Penthouse residency");

void mf_parallax_lift(int tick)
{
    volatile unsigned short *map=(volatile unsigned short *)VDP2_VRAM_B0;
    int gap=tick<MF_LIFT_OPEN?tick/8:tick<=MF_LIFT_BOARD?3:
            tick<MF_LIFT_ASCEND?(MF_LIFT_ASCEND-tick+7)/8:0;
    for(int y=0;y<11;y++)for(int x=0;x<6;x++){
        int source=x<3?x+gap:x-gap;
        int cell=x>=3-gap && x<3+gap?1200+y*6+x:(10+y)*40+17+source;
        map[(10+y)*64+17+x]=0x1000u|cell*2u;
    }
    if(tick>=MF_LIFT_ASCEND && tick<MF_LIFT_END)
        slScrPosNbg1(0,((tick/3)&1)*65536);
}

static int casino_wall(unsigned short *palette,int room)
{
    int pent=room==3,roof=room==4;
    int camera=room==2?MF_CASINO_CAMERA:0;
    _Static_assert(MF_ROOF_COLUMNS*30>=MF_INTERSECTION_CACHE_TILES &&
                   MF_ROOF_COLUMNS<=MF_CASINO_COLUMNS,"Rooftop cache and staging");
    enum { SIZE=512+MF_CASINO_COLUMNS*30*64 };
    _Static_assert(SIZE<=MF_WORLD_RAW_BYTES && MF_CASINO_COLUMNS*30<=MF_INTERSECTION_TILES,"Casino arena");
    int size=pent?512+PENT_CELLS*64:roof?512+MF_ROOF_COLUMNS*30*64:SIZE;
    if(world_stair==room)return 1;
    unsigned char *data=(unsigned char *)((unsigned long)MF_WORLD_PACK_LIMIT-size);
    jo_fs_cd("COMBAT");
    int ok=world_asset_read(roof?"ROOF.BIN":pent?"PENT.BIN":"CASINO.BIN",data,size);
    jo_fs_cd(JO_PARENT_DIR);
    if(!ok || !world_heap)return 0;
    slTVOff();
    if(!world_arcade && !world_stair)
        for(int i=0;i<255;i++)exterior_palette[i]=palette[i];
    jo_palette_to_cram((unsigned short *)data+1,palette,255);
    background=roof?&rooftop:&casino;
    world_packed=data+512;
    world_refs=(unsigned short *)world_heap;
    world_stair=room;
    slPlaneNbg1(PL_SIZE_2x1);
    void *map=(void *)VDP2_VRAM_B0;
    slMapNbg1(map,map,map,map);
    unsigned cells=pent?PENT_CELLS:MF_INTERSECTION_CACHE_TILES;
    for(unsigned i=0;i<cells;i++)world_upload(i,i);
    if(pent){
        for(int y=0;y<30;y++)for(int x=0;x<40;x++)
            ((volatile unsigned short *)map)[64*y+x]=0x1000u|(40*y+x)*2u;
    }else{
        world_cache_reset();
        world_map_update(camera);
    }
    slScrPosNbg1(camera*65536,0);
    ok=slScrAutoDisp(NBG0ON|NBG1ON)>=0;
    slTVOn();
    return ok;
}

int mf_parallax_set_casino(unsigned short *palette){return casino_wall(palette,2);}
int mf_parallax_set_penthouse(unsigned short *palette){return casino_wall(palette,3);}
void *mf_roof_workspace(void)
{
    _Static_assert(6144+40960<=MF_WORLD_BACKGROUND_HEAP && MF_ROOF_COLUMNS*60<=6144,"roof scratch");
    return world_heap && (world_stair==3 || world_stair==4)?world_heap+6144:JO_NULL;
}
int mf_parallax_set_rooftop(unsigned short *palette){return casino_wall(palette,4);}

void mf_parallax_stair_draw(int x,int y)
{
    slScrPosNbg1((x/2)*65536,(415-y)*65536);
}
#endif

#if MF_MEGA_ARCADE
int mf_parallax_set_arcade(int interior, unsigned short *palette)
{
    unsigned int colors[129]; /* Aligned, with room for Jo's trailing NUL. */
    int ok;
    if(world_arcade==interior
#if MF_ARCADE_HYBRID
       && !world_stair
#endif
    )return live_ready;
    if(interior && GFS_NameToId((Sint8 *)"COMBAT")<0)return 0;
    slTVOff();
    background=interior?&arcade:&exterior;
    if(interior)jo_fs_cd("COMBAT");
    ok=(!interior || world_read("ARPAL.BIN",colors,512)) && world_install();
    if(interior)jo_fs_cd(JO_PARENT_DIR);
    if(!ok || slScrAutoDisp(NBG0ON|NBG1ON|(interior?0:NBG2ON))<0) {
        live_ready=0;live_error=861;slTVOn();return 0;
    }
    if(interior) {
#if MF_ARCADE_HYBRID
        if(!world_stair)
#endif
        for(unsigned i=0;i<255;i++)exterior_palette[i]=palette[i];
        jo_palette_to_cram((unsigned short *)colors+1,palette,255);
    }else jo_palette_to_cram(exterior_palette,palette,255);
#if MF_ARCADE_HYBRID
    if(world_stair) {
        slPlaneNbg1(PL_SIZE_2x1);
        slMapNbg1((void *)VDP2_VRAM_B0,(void *)VDP2_VRAM_B0,
                  (void *)VDP2_VRAM_B0,(void *)VDP2_VRAM_B0);
        world_stair=0;
    }
#endif
    world_arcade=interior;
    world_map_update(0);
    slTVOn();
    return 1;
}
#endif
#endif
static int live_copy(const char *name,void *dst,int bytes)
{
    int length=0;char *data=jo_fs_read_file(name,&length);
    if(!data)return 0;
    if(length!=bytes){jo_free(data);return 0;}
    jo_dma_copy(data,dst,bytes);jo_free(data);return 1;
}
int mf_parallax_load(void)
{
    void *cells,*map;live_ready=live_error=0;
#if !MF_ARCADE_HYBRID
    slTVOff();
#endif
#if MF_ARCADE_HYBRID
    background=&exterior;
    world_stair=world_arcade=0;
    static void *sky,*names;
    if(!sky)sky=jo_vdp2_malloc(JO_VDP2_RAM_MAP_NBG1,MF_LIVE_SKY_BYTES);
    if(!names)names=jo_vdp2_malloc(JO_VDP2_RAM_MAP_NBG1,16384);
    cells=sky;map=names;
#else
    cells=jo_vdp2_malloc(JO_VDP2_RAM_MAP_NBG1,MF_LIVE_SKY_BYTES);
    map=jo_vdp2_malloc(JO_VDP2_RAM_MAP_NBG1,16384);
#endif
    if(cells!=(void *)(VDP2_VRAM_B0+0x4000) || map!=(void *)(VDP2_VRAM_B0+0x4000+MF_LIVE_SKY_BYTES))goto failed;
    if(!live_copy("LCSKY.BIN",cells,MF_LIVE_SKY_BYTES) || !live_copy("LCMAP.BIN",map,16384))goto failed;
    slCharNbg2(COL_TYPE_256,CHAR_SIZE_1x1);slPageNbg2(cells,0,PNB_1WORD|CN_12BIT);
    slPlaneNbg2(PL_SIZE_2x1);slMapNbg2(map,map,map,map);
    slPriorityNbg2(1);slPriorityNbg1(2);
    slScrWindow1(1,1,319,55);slScrWindowModeNbg2(win1_IN);
    if(slScrAutoDisp(NBG0ON|NBG1ON|NBG2ON)<0)goto failed;
#if MF_LEVEL1_WORLD_FLOW
    if(!world_install())goto failed;
#endif
    live_ready=1;
#if !MF_ARCADE_HYBRID
    slTVOn();
#endif
    return 1;
failed:
#if MF_LEVEL1_WORLD_FLOW
    world_release();
#endif
    live_error=860;
#if !MF_ARCADE_HYBRID
    slTVOn();
#endif
    return 0;
}
void mf_parallax_game_draw(int camera)
{
    if(!live_ready)return;
#if MF_LEVEL1_WORLD_FLOW
    MF_PERF_BEGIN(stream_start);
#if MF_ARCADE_HYBRID
    if(world_stair!=3)
#endif
        world_map_update(camera);
    MF_PERF_END(MF_PERF_STREAM,stream_start);
#if MF_ARCADE_HYBRID
    if(background==&casino || background==&rooftop){
        slScrPosNbg1(camera*65536,0);
        slScrWindow0(0,0,319,239);
        return;
    }
#endif
#endif
    /* Same +1 raster registration and border culling as the approved street.
       Fractional quarter-speed fixed point avoids integer-camera stepping. */
#if MF_LEVEL1_WORLD_FLOW
    int camera_y=world_camera_y(camera);
    slScrPosNbg1((camera-1)*65536,(camera_y-1)*65536);
    slScrWindow0(camera%128==0?1:0,camera_y==0?1:0,319,239);
#if MF_MEGA_ARCADE
    if(world_arcade)return;
#endif
#else
    slScrPosNbg1((camera-1)*65536,-65536);
    slScrWindow0(camera%128==0?1:0,1,319,239);
#endif
    slScrWindow1(camera<4 || camera%128==0?1:0,1,319,55);
    slScrPosNbg2(camera*16384-65536,-65536);
}
int mf_parallax_error(void){return live_error;}
int mf_parallax_active(void){return 0;}
int mf_parallax_enter(void){return 0;}
void mf_parallax_leave(void){
#if MF_LEVEL1_WORLD_FLOW
    world_release();
    live_ready=0;
#endif
}
void mf_parallax_update(unsigned h,unsigned t){(void)h;(void)t;}
void mf_parallax_draw(void){}
void mf_parallax_labels(void){}

#elif MF_PARALLAX_DEMO
#include <jo/jo.h>
#include "input.h"
#include "parallax.h"

/* B0 ownership: existing street ring [0,0x4000), skyline cells
   [0x4000,0x6000), skyline map [0x6000,0x8000). A1/B1 stay SDK-owned. */
static struct {
    void *cells,*map;
    int active,camera,base,error,uploads,last_bytes,tags[8];
} preview;
/* Includes space for Jo's read_file_ptr trailing NUL and word alignment. */
static unsigned char chunks[4804];
static volatile unsigned short *street_map(void)
{return (volatile unsigned short *)VDP2_VRAM_B0;}
static unsigned short pattern(int source,int row,int x)
{
    int i=((source*30+row)*16+x)*2;
    return (unsigned short)((chunks[i]<<8)|chunks[i+1]);
}
static int size_matches(int id,int expected)
{
    GfsHn file=GFS_Open(id);
    Sint32 sector=0,count=0,last=0;
    if(!file)return 0;
    GFS_GetFileSize(file,&sector,&count,&last);GFS_Close(file);
    if(sector<=0 || count<=0 || count>expected/sector+1)return 0;
    return (count-1)*sector+last==expected;
}
static int read_exact(const char *name,void *dst,int size,int code)
{
    int id=GFS_NameToId((Sint8 *)name),length=-1;
    if(id<0 || !size_matches(id,size)){preview.error=code;return 0;}
    if(!jo_fs_read_file_ptr(name,dst,&length) || length!=size){preview.error=code+1;return 0;}
    return 1;
}
int mf_parallax_error(void){return preview.error;}
int mf_parallax_active(void){return preview.active;}
int mf_parallax_load(void)
{
    void *buffer;
    int i;
    preview.error=0;
    if(!read_exact("PCHUNK.BIN",chunks,4800,810))return 0;
    for(i=0;i<2400;i++) {
        unsigned p=(unsigned)(chunks[i*2]<<8)|chunks[i*2+1];
        if((p>>12)!=1 || (p&1) || (p&4095)>=MF_STREET_CELL_BYTES/32u){preview.error=812;return 0;}
    }
    preview.cells=jo_vdp2_malloc(JO_VDP2_RAM_MAP_NBG1,8192);
    preview.map=jo_vdp2_malloc(JO_VDP2_RAM_MAP_NBG1,8192);
    if(preview.cells!=(void *)(VDP2_VRAM_B0+0x4000)
       || preview.map!=(void *)(VDP2_VRAM_B0+0x6000)){preview.error=820;return 0;}
    /* FAST allocation makes the temporary block size exact (not a larger
       previously freed TGA block). No retained heap allocation. */
    buffer=jo_malloc_with_behaviour(8193,JO_FAST_ALLOCATION);
    if(!buffer){preview.error=821;return 0;}
    slTVOff();
    if(!read_exact("PSKY.BIN",buffer,8192,830))goto failed;
    jo_dma_copy(buffer,preview.cells,8192);
    if(!read_exact("PSMAP.BIN",buffer,8192,840))goto failed;
    jo_dma_copy(buffer,preview.map,8192);
    jo_free(buffer);slTVOn();return 1;
failed:
    jo_free(buffer);slTVOn();return 0;
}
static void fill_chunk(int world)
{
    int row,x,slot=world%8;
    volatile unsigned short *map=street_map();
    for(row=0;row<30;row++)for(x=0;x<16;x++) {
        int column=slot*16+x;
        map[(column/64)*4096+row*64+column%64]=pattern(world%5,row,x);
    }
    preview.tags[slot]=world;preview.uploads++;preview.last_bytes+=960;
}
static void ensure_cache(void)
{
    int world,base=preview.camera/128-2;
    if(base<0)base=0;
    if(base>56)base=56;
    preview.base=base;preview.last_bytes=0;
    /* Moving <=48px/update means at most one newly needed 128px chunk.
       Its physical slot is outside both old and next visible viewports.
       These 16-bit writes never alter an actively displayed tile column. */
    for(world=base;world<base+8;world++)
        if(preview.tags[world%8]!=world)fill_chunk(world);
}
int mf_parallax_enter(void)
{
    int i;
    if(preview.error || !preview.map)return 0;
    slTVOff();
    preview.camera=preview.uploads=0;
    for(i=0;i<8;i++)preview.tags[i]=-1;
    for(i=0;i<8192;i++)street_map()[i]=0x1000;
    ensure_cache();
    slCharNbg2(COL_TYPE_256,CHAR_SIZE_1x1);
    slPageNbg2(preview.cells,0,PNB_1WORD|CN_12BIT);
    slPlaneNbg2(PL_SIZE_1x1);
    slMapNbg2(preview.map,preview.map,preview.map,preview.map);
    slPriorityNbg2(1);slPriorityNbg1(2);
    slScrWindow1(0,1,319,55);
    slScrWindowModeNbg2(win1_IN);
    if(slScrAutoDisp(NBG0ON|NBG1ON|NBG2ON)<0) {
        preview.error=850;mf_parallax_leave();return 0;
    }
    preview.active=1;mf_parallax_draw();slTVOn();return 1;
}
void mf_parallax_leave(void)
{
    int page,row,x;
    slTVOff();preview.active=0;
    /* Restore every original map word, including padding, without a CD read. */
    for(page=0;page<2;page++)for(row=0;row<64;row++)for(x=0;x<64;x++) {
        int column=page*64+x;
        street_map()[page*4096+row*64+x]=row<30 && column<80
            ?pattern(column/16,row,column%16):0x1000;
    }
    slScrDisp(NBG2OFF);
    slPriorityNbg1(1);slScrWindow0(1,1,319,239);
    slScrPosNbg1(-65536,-65536);
    if(slScrAutoDisp(NBG0ON|NBG1ON)<0)preview.error=851;
    slTVOn();
}
void mf_parallax_update(unsigned held,unsigned ticks)
{
    int step;
    if(!preview.active)return;
    if(ticks>6)ticks=6;
    step=(held&MF_UP)?8:2;
    if((held&MF_RIGHT) && !(held&MF_LEFT))preview.camera+=step*(int)ticks;
    if((held&MF_LEFT) && !(held&MF_RIGHT))preview.camera-=step*(int)ticks;
    if(preview.camera<0)preview.camera=0;
    if(preview.camera>7872)preview.camera=7872;
    ensure_cache();
}
void mf_parallax_draw(void)
{
    /* Street maintains the validated +1,+1 screen registration. Skyline is
       behind it; the demo opens only the upper 55px of the old opaque sky. */
    slScrPosNbg1((preview.camera-1)*65536,-65536);
    slScrWindow0(preview.camera==0?1:0,56,319,239);
    slScrPosNbg2((preview.camera/4)*65536,0);
}
void mf_parallax_labels(void)
{
    jo_clear_screen_line(2);jo_clear_screen_line(4);jo_clear_screen_line(6);
    jo_print(5,2,"PARALLAX STREAMING TEST       ");
    jo_printf(5,4,"CAM %04d/7872 SKY %04d   ",preview.camera,preview.camera/4);
    jo_printf(5,6,"CACHE %02d..%02d LOADS %03d ",preview.base,preview.base+7,preview.uploads);
    jo_print(2,27,"LEFT RIGHT MOVE  UP FAST  B GALLERY");
}
#endif
