#define _GNU_SOURCE
#include <sys/mman.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define JO_MALLOC_TRY_REUSE_BLOCK 1
#define JO_PARENT_DIR ".."
void jo_fs_cd(const char *path);
void *jo_malloc_with_behaviour(unsigned,int);
void *jo_fs_read_file_in_dir(const char *,const char *,int *);
void slDMACopy(const void *,void *,unsigned);
void slDMAWait(void);
#include "parallax.c"
void slScrPosNbg1(int x,int y){assert((!x || x==1688*65536) && (!y || y==65536));}
unsigned char street_a0[131072],street_b0[131072];
#if MF_ARCADE_HYBRID
static int blanked,combat_dir;
void jo_fs_cd(const char *path){combat_dir=!strcmp(path,"COMBAT");}
void slTVOff(void){blanked=1;}
void slTVOn(void){blanked=0;}
void slPlaneNbg1(int size){assert(blanked && size==PL_SIZE_2x1);}
void slMapNbg1(void *a,void *b,void *c,void *d){assert(a==street_b0 && b==a && c==a && d==a);}
int slScrAutoDisp(unsigned flags){assert(flags==(NBG0ON|NBG1ON));return 0;}
void jo_palette_to_cram(unsigned short *src,unsigned short *dst,unsigned n){
 assert(blanked && n==255);
 memcpy(dst,src,n*2);
}
#endif
static unsigned char panorama[MF_INTERSECTION_WIDTH*MF_WORLD_HEIGHT];
static unsigned uploads,peak;
static unsigned char map_data[MF_INTERSECTION_MAP_BYTES],offset_data[MF_INTERSECTION_OFFSET_BYTES];
static unsigned short refs[MF_INTERSECTION_TILES];
static unsigned char packed_heap[MF_WORLD_RAW_BYTES], expected_raw[MF_WORLD_RAW_BYTES];
static void file(const char *path,void *dst,unsigned bytes) {
 FILE *f=fopen(path,"rb");assert(f && fread(dst,1,bytes,f)==bytes && fgetc(f)==EOF);fclose(f);
}
/* Test the same sector-read path used at native boot, including a
   partial final sector and a short transfer that advances the cursor. */
static unsigned char staging[MF_WORLD_PACK_STORAGE], received[MF_WORLD_RAW_BYTES];
static unsigned cd_size=MF_INTERSECTION_PACK_BYTES;
static unsigned cd_offset, cd_seeks, cd_short_reads, cd_short_budget, cd_bad_size, cd_alloc_fail;
static int cd_open, cd_allocated;
enum { ROOF_BYTES=512+2700*64, PENT_BYTES=512+1266*64, CASINO_BYTES=512+251*30*64 };
static const char *fixture_name(void) {
 if(cd_size==ROOF_BYTES)return "ROOF.BIN";
 return cd_size==PENT_BYTES?"PENT.BIN":cd_size==MF_WORLD_RAW_BYTES?"ZSTREET.BIN":cd_size==CASINO_BYTES?"CASINO.BIN":"IXPACK.BIN";
}
int GFS_NameToId(Sint8 *name) { assert(!strcmp((const char *)name,fixture_name()));return 1; }
GfsHn GFS_Open(int id) { assert(id==1 && !cd_open);cd_open=1;return &cd_open; }
void GFS_Close(GfsHn handle) { assert(handle==&cd_open && cd_open);cd_open=0; }
void GFS_GetFileSize(GfsHn handle,Sint32 *size,Sint32 *count,Sint32 *last) {
 unsigned length=cd_size+cd_bad_size;
 assert(handle==&cd_open && cd_open);
 *size=MF_WORLD_PACK_SECTOR;*count=(length+*size-1)/ *size;*last=length-(*count-1)* *size;
}
Sint32 GFS_Seek(GfsHn handle,Sint32 offset,Sint32 mode) {
 assert(handle==&cd_open && cd_open && mode==GFS_SEEK_SET && offset>=0);
 cd_offset=(unsigned)offset*MF_WORLD_PACK_SECTOR;++cd_seeks;
 return offset;
}
Sint32 GFS_Fread(GfsHn handle,Sint32 sectors,void *dst,Sint32 length) {
 unsigned bytes=(unsigned)length;
 assert(handle==&cd_open && cd_open && cd_allocated && dst==staging);
 assert(bytes<=MF_WORLD_PACK_CHUNK && cd_offset+bytes<=cd_size);
 assert((unsigned)sectors==(bytes+MF_WORLD_PACK_SECTOR-1)/MF_WORLD_PACK_SECTOR);
 if(cd_short_budget){--cd_short_budget;++cd_short_reads;--bytes;}
 memcpy(dst,packed_heap+cd_offset,bytes);
 cd_offset+=(unsigned)sectors*MF_WORLD_PACK_SECTOR;
 return (Sint32)bytes;
}
void *jo_malloc_with_behaviour(unsigned bytes,int behavior) {
 assert(bytes==sizeof staging && behavior==JO_MALLOC_TRY_REUSE_BLOCK && !cd_allocated);
 if(cd_alloc_fail)return NULL;
 cd_allocated=1;return staging;
}
void jo_free(void *ptr) { assert(ptr==staging && cd_allocated);cd_allocated=0; }
static int read_fixture(void) {
 if(cd_size==MF_WORLD_RAW_BYTES)return world_pack_read(received);
 return world_asset_read(fixture_name(),received,cd_size);
}
static void check_pack_read(unsigned bytes) {
 cd_size=bytes;
 cd_short_reads=cd_seeks=0;
 unsigned chunks=(cd_size+MF_WORLD_PACK_CHUNK-1)/ MF_WORLD_PACK_CHUNK;
 if(cd_size==MF_WORLD_RAW_BYTES)
  file("build/cd/ZSTREET.BIN",packed_heap,cd_size);
 else if(cd_size==CASINO_BYTES)file("assets/casino/CASINO.BIN",packed_heap,cd_size);
 else if(cd_size==ROOF_BYTES)file("assets/casino/ROOF.BIN",packed_heap,cd_size);
 else if(cd_size==PENT_BYTES)file("assets/casino/PENT.BIN",packed_heap,cd_size);
 else file("assets/level1-intersection/IXPACK.BIN",packed_heap,cd_size);
 cd_short_budget=1;
 assert(read_fixture() && !cd_open && !cd_allocated);
 assert(cd_short_reads==1 && cd_seeks==chunks+1);
 assert(!memcmp(received,packed_heap,cd_size));
 cd_bad_size=1;
 assert(!read_fixture() && !cd_open && !cd_allocated);
 cd_bad_size=0;cd_alloc_fail=1;
 assert(!read_fixture() && !cd_open && !cd_allocated);
 cd_alloc_fail=0;cd_short_budget=3;
 assert(!read_fixture() && !cd_open && !cd_allocated);
 puts("PASS bounded CD staging, byte-exact pack, short-read retry, and cleanup");
}
static void load(void) {
 world_packed=packed_heap;world_chunks=map_data;world_offsets=offset_data;world_refs=refs;
 file("assets/level1-intersection/IXPACK.BIN",world_packed,MF_INTERSECTION_PACK_BYTES);
 file("assets/level1-intersection/IXOFF.BIN",world_offsets,MF_INTERSECTION_OFFSET_BYTES);
 file("assets/level1-intersection/IXMAP.BIN",world_chunks,MF_INTERSECTION_MAP_BYTES);
 file("assets/level1-intersection/IXPIX.BIN",panorama,sizeof panorama);
 assert(world_offset(0)==0 && world_offset(MF_INTERSECTION_BLOCKS)==MF_INTERSECTION_PACK_DATA_BYTES);
 for(unsigned i=0;i<MF_INTERSECTION_BLOCKS;i++){
  assert(world_decode(i));
  memcpy(expected_raw+i*512,world_decoded,512);
 }
 assert(world_expand() && !memcmp(world_packed,expected_raw,sizeof expected_raw));
 /* Every current map source decodes to its actual indexed panorama tile. */
 for(int col=0;col<MF_INTERSECTION_WIDTH/8;col++)for(int y=0;y<MF_INTERSECTION_ROWS;y++) {
  unsigned source=world_render_pattern(col,y);assert(source<MF_INTERSECTION_TILES);
  for(unsigned row=0;row<8;row++) {
   unsigned char blank[8]={0};
   assert(!memcmp(world_packed+source*64+row*8,col<160 && y<7?blank:panorama+(y*8+row)*MF_INTERSECTION_WIDTH+col*8,8));
  }
 }
 for(unsigned i=0;i<131072/2;i++){((unsigned short *)street_a0)[i]=0xcafe;((unsigned short *)street_b0)[i]=0xbabe;}
 for(unsigned i=0;i<1664;i++)world_upload(i,i);
 world_cache_reset();
}
#if MF_ARCADE_HYBRID
static unsigned arcade_pins, arcade_far_pins;
static unsigned char expected_wall[DANCE_WALL_BYTES];

static unsigned arcade_pattern(int col,int y)
{
 if(col<180) {
  if(col<0)col=0;
  unsigned at=((col/16*MF_ARCADE_ROWS+y)*16+col%16)*2;
  return (unsigned)map_data[at]<<8 | map_data[at+1];
 }
 if(y<10 || y>=21)return MF_ARCADE_TILES;
 if(col>=270)col=269;
 unsigned at=((y-10)*90+col-180)*2;
 return MF_ARCADE_TILES+1+((unsigned)expected_wall[at]<<8)+expected_wall[at+1];
}

static unsigned arcade_word(unsigned source,int row,int pair)
{
 if(source==MF_ARCADE_TILES)return 0x9797;
 const unsigned char *tile=source<MF_ARCADE_TILES?packed_heap+source*64:
     expected_wall+DANCE_WALL_MAP_BYTES+(source-MF_ARCADE_TILES-1)*64;
 unsigned at=row*8+pair*2;
 return (unsigned)tile[at]<<8 | tile[at+1];
}
#endif
static void visible(int camera) {
 world_rect view=world_window(camera);
 for(int col=view.left;col<view.right;col++)for(int y=view.top;y<view.bottom;y++) {
  unsigned physical=(unsigned)col&127,p=((unsigned short *)street_b0)[physical/64*4096+y*64+physical%64];
  assert((p&0xf000)==0x1000 && !(p&1));unsigned slot=(p&4095)/2;assert(slot<1664);
  unsigned source=world_render_pattern(col,y);
#if MF_ARCADE_HYBRID
  if(world_arcade)assert(source==arcade_pattern(col,y));
#endif
  assert(world_source[slot]==source && world_slot[source]==(int)slot);
  for(int row=0;row<8;row++)for(int pair=0;pair<4;pair++) {
   unsigned word=((unsigned short *)street_a0)[slot*32+row*4+pair];
   int source_col=col<0?0:col>=MF_INTERSECTION_WIDTH/8?MF_INTERSECTION_WIDTH/8-1:col;
   unsigned at=(y*8+row)*MF_INTERSECTION_WIDTH+source_col*8+pair*2;
   unsigned expected=col<160 && y<7?0:(panorama[at]<<8)|panorama[at+1];
#if MF_ARCADE_HYBRID
   if(world_arcade)expected=arcade_word(source,row,pair);
#endif
   assert(word==expected);
  }
 }
 for(unsigned i=106496/2;i<131072/2;i++)assert(((unsigned short *)street_a0)[i]==0xcafe);
 for(unsigned i=16384/2;i<131072/2;i++)assert(((unsigned short *)street_b0)[i]==0xbabe);
}
static void update(int camera) {
 unsigned short before[1664];memcpy(before,world_source,sizeof before);world_map_update(camera);
 unsigned count=0;for(unsigned i=0;i<1664;i++)count+=before[i]!=world_source[i];uploads+=count;if(count>peak)peak=count;
}
#if MF_ARCADE_HYBRID
static void check_dj_streaming(void)
{
 uintptr_t page=MF_WORLD_PACK_ADDRESS & ~(uintptr_t)0xfff;
 size_t mapped_bytes=MF_WORLD_PACK_LIMIT-page;
 void *room=mmap((void *)page,mapped_bytes,PROT_READ|PROT_WRITE,
                 MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
 assert(room==(void *)page);
 file("assets/arcade-dance-floor/DJWALL.BIN",expected_wall,sizeof expected_wall);
 memcpy(dance_wall,expected_wall,sizeof expected_wall);
 background=&arcade;
 world_arcade=1;
 file("assets/mega-arcade/ARPACK.BIN",world_packed,MF_ARCADE_PACK_BYTES);
 file("assets/mega-arcade/AROFF.BIN",world_offsets,MF_ARCADE_OFFSET_BYTES);
 file("assets/mega-arcade/ARMAP.BIN",world_chunks,MF_ARCADE_MAP_BYTES);
 assert(world_expand());
 for(unsigned i=0;i<1664;i++)world_upload(i,i);
 world_cache_reset();
 unsigned previous_peak=peak;
 peak=0;
 for(int reverse=0;reverse<2;reverse++)for(int i=0;i<=1840;i++) {
  int camera=reverse?1840-i:i;
  update(camera);
  visible(camera);
  if(i)visible(camera+(reverse?1:-1));
  unsigned pinned=0;
  for(unsigned j=0;j<MF_ARCADE_TILES+HYBRID_BACKDROP_TILES;j++)pinned+=refs[j]!=0;
  if(pinned>arcade_pins)arcade_pins=pinned;
  if(camera==1840 && pinned>arcade_far_pins)arcade_far_pins=pinned;
 }
 unsigned sequential=peak;
 const int jumps[]={1122,1840,1440,1700,1838,1840,1280,1600,0,1840};
 for(unsigned i=0;i<sizeof(jumps)/sizeof(jumps[0]);i++){
  update(jumps[i]);
  visible(jumps[i]);
 }
 assert(arcade_pins==1320 && arcade_far_pins==205 && sequential==8);
 printf("PASS DJ wall streamed both directions and rapid jumps: %u pinned peak, %u far-right, %u sequential tile uploads peak (%u B)\n",
        arcade_pins,arcade_far_pins,sequential,sequential*64);
 peak=previous_peak;
 assert(!munmap(room,mapped_bytes));
}
#endif
int main(void) {
 check_pack_read(MF_INTERSECTION_PACK_BYTES);
 load();
#if MF_ARCADE_HYBRID
 check_pack_read(MF_WORLD_RAW_BYTES);
 assert(!memcmp(packed_heap,expected_raw,sizeof expected_raw));
#endif
 for(int direction=0;direction<2;direction++)for(int i=0;i<=MF_WORLD_CAMERA_MAX;i++) {
  int camera=direction?MF_WORLD_CAMERA_MAX-i:i;update(camera);visible(camera);
  if(i)visible(direction?camera+1:camera-1);
 }
 assert(peak<=74+WORLD_PREFETCH_TILES && uploads>0);unsigned sequential_peak=peak;
 for(int round=0;round<3;round++){load();for(int c=0;c<=MF_WORLD_CAMERA_MAX;c+=320){update(c);visible(c);}}
 /* Reverse at sub-tile steps in both the downhill and flat sections. */
 for(int base=0;base<=MF_WORLD_CAMERA_MAX-16;base+=37){
  update(base);visible(base);
  for(int i=0;i<16;i+=2){update(base+i);visible(base+i);if(i)visible(base+i-2);}
  for(int i=14;i>=0;i-=2){update(base+i);visible(base+i);if(i<14)visible(base+i+2);}
 }
 /* An intentionally short offset is rejected without crossing the buffer. */
 file("assets/level1-intersection/IXPACK.BIN",world_packed,MF_INTERSECTION_PACK_BYTES);
 unsigned char prefix[4];memcpy(prefix,world_offsets,4);
 world_offsets[3]=1;assert(!world_expand());memcpy(world_offsets,prefix,4);
 /* Truncated offsets/streams and bad back-references never overrun scratch. */
 file("assets/level1-intersection/IXPACK.BIN",world_packed,MF_INTERSECTION_PACK_BYTES);
 unsigned char saved[4];memcpy(saved,world_offsets+4,4);
 memset(world_offsets+4,0,4);assert(!world_decode(0));memcpy(world_offsets+4,saved,4);
 for(unsigned value=0;value<256;value++) {
  unsigned char old=world_packed[0];world_packed[0]=(unsigned char)value;
  (void)world_decode(0);world_packed[0]=old;
 }
 assert(!world_decode(MF_INTERSECTION_BLOCKS));
 printf("PASS diagonal tile codec, all cameras both ways, current and prior ring guards pinned, VRAM bounds, cold resets and invalid streams. Peak %u tile uploads (%u bytes).\n",sequential_peak,sequential_peak*64);
#if MF_ARCADE_HYBRID
 check_dj_streaming();
 check_pack_read(CASINO_BYTES);
 background=&casino;
 world_stair=2;
 world_refs=refs;
 world_packed=received+512;
 unsigned casino_pins=0,casino_uploads=0;
 assert(MF_CASINO_WIDTH==2008 && MF_CASINO_CAMERA==1688 && MF_CASINO_COLUMNS==251);
 for(int pass=0;pass<2;pass++){
  world_arcade=pass;
  for(unsigned i=0;i<1664;i++)world_upload(i,i);
  world_cache_reset();
  for(int step=0;step<=3376;step++){
   int camera=step<1688?1688-step:step-1688;
   unsigned before=uploads,pins=0;
   update(camera);
   for(unsigned i=0;i<251*30;i++)pins+=refs[i]!=0;
   if(pins>casino_pins)casino_pins=pins;
   if(step && uploads-before>casino_uploads)casino_uploads=uploads-before;
   for(int col=camera/8;col<=(camera+319)/8;col++)for(int y=0;y<30;y++){
    unsigned entry=((unsigned short *)street_b0)[(col&127)/64*4096+y*64+col%64];
    unsigned slot=(entry&4095)/2;
    assert((entry&0xf001)==0x1000 && slot<1664);
    const unsigned char *tile=world_packed+64*(251*y+col);
    for(int k=0;k<32;k++)
     assert(((unsigned short *)street_a0)[slot*32+k]==(tile[k*2]<<8|tile[k*2+1]));
   }
  }
 }
 for(unsigned i=106496/2;i<131072/2;i++)assert(((unsigned short *)street_a0)[i]==0xcafe);
 for(unsigned i=16384/2;i<131072/2;i++)assert(((unsigned short *)street_b0)[i]==0xbabe);
 assert(casino_pins==1320 && casino_uploads<=38);
 printf("PASS casino VRAM words every camera both ways twice, %u pinned, %u sequential tile uploads peak\n",
        casino_pins,casino_uploads);
 check_pack_read(PENT_BYTES);
 uintptr_t page=MF_WORLD_PACK_ADDRESS & ~(uintptr_t)0xfff;
 size_t bytes=MF_WORLD_PACK_LIMIT-page;
 void *room=mmap((void *)page,bytes,PROT_READ|PROT_WRITE,
                 MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
 assert(room==(void *)page);
 unsigned short palette[255];
 world_heap=(unsigned char *)refs;
 assert(mf_parallax_set_penthouse(palette) && world_stair==3 && !combat_dir && !blanked);
 assert(!memcmp(palette,received+2,sizeof palette));
 assert(!memcmp(world_packed,received+512,PENT_BYTES-512));
 for(int y=0;y<30;y++)for(int x=0;x<40;x++)
  assert(((unsigned short *)street_b0)[y*64+x]==0x1000+(y*40+x)*2);
 for(int i=0;i<PENT_CELLS*32;i++)
  assert(((unsigned short *)street_a0)[i]==(world_packed[2*i]<<8|world_packed[2*i+1]));
 for(int t=0;t<=MF_LIFT_END;t++){
  mf_parallax_lift(t);
  for(int y=0;y<11;y++)for(int x=0;x<6;x++){
   int cell=(((unsigned short *)street_b0)[(10+y)*64+17+x]&4095)/2;
   assert(cell<PENT_CELLS);
   if(!t || t>=MF_LIFT_ASCEND)assert(cell==(10+y)*40+17+x);
   if(t>=MF_LIFT_OPEN && t<=MF_LIFT_BOARD)assert(cell==1200+y*6+x);
  }
 }
 check_pack_read(ROOF_BYTES);
 assert(mf_parallax_set_rooftop(palette) && world_stair==4 && !combat_dir && !blanked);
 assert(!memcmp(palette,received+2,sizeof palette));
 assert(!memcmp(world_packed,received+512,ROOF_BYTES-512));
 unsigned roof_peak=0,roof_pins=0;
 for(int t=0;t<=800;t++){
  int cam=t<=400?t:800-t;
  unsigned before=uploads,pins=0;
  if(t)update(cam); /* Validate the preloaded first frame too. */
  for(int n=0;n<2700;n++)pins+=refs[n]!=0;
  if(pins>roof_pins)roof_pins=pins;
  if(uploads-before>roof_peak)roof_peak=uploads-before;
  for(int col=cam/8;col<=(cam+319)/8;col++)for(int y=0;y<30;y++){
   unsigned name=((unsigned short *)street_b0)[col/64*4096+y*64+col%64];
   unsigned slot=(name&4095)/2;
   assert((name&0xf001)==0x1000 && slot<1664);
   const unsigned char *tile=received+512+(y*90+col)*64;
   for(int i=0;i<32;i++)
    assert(((unsigned short *)street_a0)[slot*32+i]==(tile[i*2]<<8|tile[i*2+1]));
  }
 }
 assert(roof_pins<=1320 && roof_peak<=38);
 printf("PASS rooftop first frame, 401 camera positions both ways, %u pins, %u peak uploads\n",roof_pins,roof_peak);
 check_pack_read(CASINO_BYTES);
 assert(mf_parallax_set_casino(palette) && world_stair==2 && !combat_dir && !blanked);
 assert(!memcmp(world_packed,received+512,CASINO_BYTES-512));
 assert(!munmap(room,bytes));
 puts("PASS penthouse sector read, tile words and sliding door maps");
#endif
}
