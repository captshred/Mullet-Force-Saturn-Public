#ifndef MF_STAIRWELL_DRAW_H
#define MF_STAIRWELL_DRAW_H

#include "stairwell_materials.h"

typedef struct { int x,y; } stair_view;

/* The wall is fully resident on NBG1. Its inactive world-map workspace
   can hold the entire projected SGL list and two visibility bit planes. */
enum { STAIR_CAPACITY=416, STAIR_WORDS=STAIR_CAPACITY/32 };
typedef struct { SPRITE sprite; FIXED depth; } stair_command;
typedef struct {
    unsigned count;
    unsigned x[MF_STAIR_CAMERA_X+2][STAIR_WORDS];
    unsigned y[MF_STAIR_CAMERA_Y+2][STAIR_WORDS];
    stair_command list[STAIR_CAPACITY];
} stair_scene;
#ifdef __sh__
static stair_scene *stair_cache;
#else
static stair_scene stair_fixture;
static stair_scene *stair_cache=&stair_fixture;
#endif

/* Mark inclusive camera intervals by toggling their endpoints. A prefix
   XOR at load time gives exact four-corner culling for every camera. */
static void stair_interval(unsigned plane[][STAIR_WORDS],int limit,int size,
                           int a,int b,int c,int d,unsigned index)
{
    int lo=a,hi=a;
    if(b<lo)lo=b;
    if(c<lo)lo=c;
    if(d<lo)lo=d;
    if(b>hi)hi=b;
    if(c>hi)hi=c;
    if(d>hi)hi=d;
    lo-=size-1;
    if(lo<0)lo=0;
    if(hi>limit)hi=limit;
    if(lo>hi)return;
    unsigned mask=1u<<(index&31);
    plane[lo][index>>5]^=mask;
    plane[hi+1][index>>5]^=mask;
}

static void stair_submit(SPRITE *quad,int appearance,int key)
{
    unsigned n=stair_cache->count++;
    if(n>=STAIR_CAPACITY)return;
    stair_interval(stair_cache->x,MF_STAIR_CAMERA_X,320,
        quad->XA+160,quad->XB+160,quad->XC+160,quad->XD+160,n);
    stair_interval(stair_cache->y,MF_STAIR_CAMERA_Y,240,
        119-quad->YA,119-quad->YB,119-quad->YC,119-quad->YD,n);
    quad->PMOD=ECdis|SPdis;
    if(appearance<MF_STAIR_MATERIALS && mf_stair_texture[appearance]) {
        quad->CTRL=FUNC_Texture;
        if(appearance==MF_STAIR_POST)quad->PMOD=ECdis;
        quad->PMOD|=5<<3; /* RGB555 replacement, with all source pixels opaque. */
        quad->SRCA=mf_stair_texture[appearance];
        quad->SIZE=mf_stair_texture_cmd_size(appearance);
    }else{
        quad->CTRL=FUNC_Polygon;
        quad->COLR=appearance<MF_STAIR_MATERIALS?0x94a5:appearance;
    }
    stair_cache->list[n]=(stair_command){*quad,jo_int2fixed(key)};
}

static __attribute__((noinline)) void stair_quad(mf_stair_point a,mf_stair_point b,
                                               mf_stair_point c,mf_stair_point d,
                                               int appearance,int key,stair_view camera)
{
    /* Source U grows with world X even when the walk route reverses. */
    if(a.x>b.x){mf_stair_point tmp=a;a=b;b=tmp;tmp=d;d=c;c=tmp;}
    int x=-160-camera.x,y=camera.y-120;
    SPRITE quad={
        .XA=mf_stair_screen_x(a.x,a.depth)+x,.YA=mf_stair_screen_y(a.depth,a.elevation)+y,
        .XB=mf_stair_screen_x(b.x,b.depth)+x,.YB=mf_stair_screen_y(b.depth,b.elevation)+y,
        .XC=mf_stair_screen_x(c.x,c.depth)+x,.YC=mf_stair_screen_y(c.depth,c.elevation)+y,
        .XD=mf_stair_screen_x(d.x,d.depth)+x,.YD=mf_stair_screen_y(d.depth,d.elevation)+y
    };
    stair_submit(&quad,appearance,key);
}

static void stair_post(mf_stair_point foot,int key,stair_view camera)
{
    /* The opaque core of the resident post is centered in its transparent border. */
    /* A seam post shares its base with a depth-sorted landing band.
       Sorting it at the flight center lets that deck cut off its foot. */
    if(foot.x==MF_STAIR_RIGHT || foot.x==MF_STAIR_LEFT)
        key=mf_stair_depth_key(mf_stair_landing_band(foot.depth),foot.elevation)-6;
    mf_stair_point left=foot,right=foot;
    left.x-=3;right.x+=3;
    mf_stair_point top=left,top_right=right;
    top.elevation+=MF_STAIR_RAIL_HEIGHT;top_right.elevation+=MF_STAIR_RAIL_HEIGHT;
    stair_quad(top,top_right,right,left,MF_STAIR_POST,key,camera);
}

static __attribute__((noinline)) void stair_rail(mf_stair_point a,mf_stair_point b,
                                                int post,int terminal,int key,stair_view camera)
{
    if(post)stair_post(a,key,camera);
    if(terminal)stair_post(b,key,camera);
    a.elevation+=MF_STAIR_RAIL_HEIGHT;b.elevation+=MF_STAIR_RAIL_HEIGHT;
    mf_stair_point low_a=a,low_b=b;
    low_a.elevation-=4;low_b.elevation-=4;
    stair_quad(a,b,low_b,low_a,MF_STAIR_RAIL,key-1,camera);
}

/* The same drop is used for flights, flats and their exposed ends. The cap
   projects straight down from the existing tread edge in world space. */
static __attribute__((noinline)) void stair_fascia(mf_stair_point a,mf_stair_point b,
                                                   int material,int key,stair_view camera)
{
    mf_stair_point c=b,d=a;
    c.elevation-=MF_STAIR_SLAB_HEIGHT;d.elevation-=MF_STAIR_SLAB_HEIGHT;
    stair_quad(a,b,c,d,material,key,camera);
}

static __attribute__((noinline,optimize("Os"))) void stair_build(void)
{
    stair_view camera={0,0};
    for(int edge=0;edge<MF_STAIR_EDGES;edge++) {
        mf_stair_point first=mf_stair_nodes[edge],last=mf_stair_nodes[edge+1];
        int flight=first.elevation!=last.elevation;
        if(first.depth!=last.depth) {
            int near=first.depth>last.depth?first.depth:last.depth;
            int far=first.depth<last.depth?first.depth:last.depth;
            near+=MF_STAIR_WIDTH;far-=MF_STAIR_WIDTH;
            int out=first.x+mf_stair_landing_out(first.x);
            for(int depth=far;depth<near;) {
                int band=mf_stair_landing_band(depth),end=band+8;
                if(end>near)end=near;
                mf_stair_point a={first.x,depth,first.elevation},b={out,depth,first.elevation};
                mf_stair_point c=b,d=a;c.depth=d.depth=end;
                int key=mf_stair_depth_key(band,a.elevation);
                stair_quad(a,b,c,d,MF_STAIR_LANDING_MAT,key+12,camera);
                stair_fascia(b,c,MF_STAIR_FASCIA,key+8,camera);
                if(end==near)stair_fascia(d,c,MF_STAIR_FASCIA,key+7,camera);
                stair_rail(b,c,depth==far || !(depth&31),end==near,key-6,camera);
                depth=end;
            }
        }else{
            int key=mf_stair_depth_key(first.depth,first.elevation);
            for(int station=0;station<MF_STAIR_EDGE;) {
                int ramp=flight && station%MF_STAIR_TREAD==MF_STAIR_FLAT;
                int step=flight?(ramp?MF_STAIR_TREAD-MF_STAIR_FLAT:MF_STAIR_FLAT):MF_STAIR_EDGE;
                mf_stair_point a=mf_stairwell_point(edge,station),b=mf_stairwell_point(edge,station+step),c=b,d=a;
                a.depth-=MF_STAIR_WIDTH;b.depth-=MF_STAIR_WIDTH;
                c.depth+=MF_STAIR_WIDTH;d.depth+=MF_STAIR_WIDTH;
                int material=flight?(ramp?MF_STAIR_RISER:MF_STAIR_TREAD_MAT):MF_STAIR_LANDING_MAT;
                stair_quad(a,b,c,d,material,key+12,camera);
                stair_fascia(d,c,MF_STAIR_FASCIA,key+8,camera);
                if(!flight) {
                    if(!edge)stair_fascia(a,d,MF_STAIR_FASCIA,key+7,camera);
                    else stair_fascia(b,c,MF_STAIR_FASCIA,key+7,camera);
                }else if(ramp) {
                    /* Keep the collision ramp cap. A vertical panel under
                       its high lip defines the riser without moving feet. */
                    mf_stair_point low_far=b,low_near=c;
                    low_far.elevation=a.elevation;low_near.elevation=d.elevation;
                    stair_quad(b,c,low_near,low_far,MF_STAIR_RISER,key+13,camera);
                }
                station+=step;
            }
            if(edge)for(int station=0;station<MF_STAIR_EDGE;station+=32) {
                mf_stair_point a=mf_stairwell_point(edge,station),b=mf_stairwell_point(edge,station+32);
                a.depth+=MF_STAIR_WIDTH;b.depth+=MF_STAIR_WIDTH;
                stair_rail(a,b,1,station+32==MF_STAIR_EDGE,key-6,camera);
            }
        }
    }
    mf_stair_point a=mf_stair_nodes[MF_STAIR_EDGES];
    a.depth-=MF_STAIR_WIDTH;
    mf_stair_point b=a,c=a,d=a;
    b.x+=58;c.x+=58;c.elevation+=108;d.elevation+=108;
    stair_quad(d,c,b,a,MF_STAIR_DOOR,mf_stair_depth_key(a.depth,a.elevation)+4,camera);
}

static int stair_prepare(void *memory)
{
    stair_cache=memory;
    if(!stair_cache)return 0;
    __builtin_memset(stair_cache,0,sizeof(*stair_cache));
    stair_build();
    for(int i=1;i<=MF_STAIR_CAMERA_X;i++)
        for(int j=0;j<STAIR_WORDS;j++)stair_cache->x[i][j]^=stair_cache->x[i-1][j];
    for(int i=1;i<=MF_STAIR_CAMERA_Y;i++)
        for(int j=0;j<STAIR_WORDS;j++)stair_cache->y[i][j]^=stair_cache->y[i-1][j];
    return stair_cache->count<=STAIR_CAPACITY;
}

static unsigned stair_submitted,stair_rejected;
static __attribute__((noinline)) void stairwell_draw(int camera_x,int camera_y)
{
#ifndef __sh__
    if(!stair_cache->count)stair_prepare(stair_cache);
#endif
    const unsigned *x=stair_cache->x[camera_x],*y=stair_cache->y[camera_y];
    unsigned submitted=0;
    for(unsigned w=0;w<STAIR_WORDS;w++){
        unsigned visible=x[w]&y[w];
        if(!visible)continue;
        const stair_command *item=&stair_cache->list[w*32];
        do {
            if(visible&1){
                SPRITE q __attribute__((aligned(4)))=item->sprite;
                q.XA-=camera_x;q.XB-=camera_x;q.XC-=camera_x;q.XD-=camera_x;
                q.YA+=camera_y;q.YB+=camera_y;q.YC+=camera_y;q.YD+=camera_y;
                if(slSetSprite(&q,item->depth))++submitted;
                else ++stair_rejected;
            }
            ++item;
            visible>>=1;
        }while(visible);
    }
    stair_submitted=submitted;
}

#endif
