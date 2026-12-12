#ifndef MF_STAIRWELL_DRAW_H
#define MF_STAIRWELL_DRAW_H

#include "stairwell_materials.h"

typedef struct { int x,y; } stair_view;

static void stair_submit(SPRITE *quad,int appearance,int key)
{
    if((quad->XA<-160 && quad->XB<-160 && quad->XC<-160 && quad->XD<-160) ||
       (quad->XA>159 && quad->XB>159 && quad->XC>159 && quad->XD>159) ||
       (quad->YA<-120 && quad->YB<-120 && quad->YC<-120 && quad->YD<-120) ||
       (quad->YA>119 && quad->YB>119 && quad->YC>119 && quad->YD>119))return;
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
    slSetSprite(quad,jo_int2fixed(key));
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

/* A continuous stringer below the stepped lip. The lower edge uses
   the nominal pitch instead of duplicating every tread and riser. */
enum { STAIR_FACE_HEIGHT=24 };
static __attribute__((noinline)) void stair_fascia(mf_stair_point a,mf_stair_point b,
                                                   int lift_a,int lift_b,int key,stair_view camera)
{
    mf_stair_point c=b,d=a;
    c.elevation+=lift_b-STAIR_FACE_HEIGHT;
    d.elevation+=lift_a-STAIR_FACE_HEIGHT;
    stair_quad(a,b,c,d,MF_STAIR_FASCIA,key,camera);
}

static __attribute__((noinline)) void stairwell_draw(int camera_x,int camera_y)
{
    stair_view camera={camera_x,camera_y};
    for(int edge=0;edge<MF_STAIR_EDGES;edge++) {
        mf_stair_point first=mf_stair_nodes[edge],last=mf_stair_nodes[edge+1];
        int flight=first.elevation!=last.elevation;
        if(first.depth!=last.depth) {
            int near=first.depth>last.depth?first.depth:last.depth;
            int far=first.depth<last.depth?first.depth:last.depth;
            near+=MF_STAIR_WIDTH;far-=MF_STAIR_WIDTH;
            int out=first.x+mf_stair_landing_out(first.x);
            /* Only the left side is exposed by the positive X shear.
               On right turns the adjacent flights cover both ends. */
            int inset=out>first.x?2*MF_STAIR_WIDTH:0;
            mf_stair_point side={out<first.x?out:first.x,far+inset,first.elevation};
            mf_stair_point finish=side;finish.depth=near-inset;
            stair_fascia(side,finish,0,0,mf_stair_depth_key(far,first.elevation)+16,camera);
            for(int depth=far;depth<near;) {
                int band=mf_stair_landing_band(depth),end=band+8;
                if(end>near)end=near;
                mf_stair_point a={first.x,depth,first.elevation},b={out,depth,first.elevation};
                mf_stair_point c=b,d=a;c.depth=d.depth=end;
                int key=mf_stair_depth_key(band,a.elevation);
                stair_quad(a,b,c,d,MF_STAIR_LANDING_MAT,key+12,camera);
                if(end==near)stair_fascia(d,c,0,0,key+7,camera);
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
                int rise=last.elevation-first.elevation;
                int lift_a=first.elevation+rise*station/MF_STAIR_EDGE-d.elevation;
                int lift_b=first.elevation+rise*(station+step)/MF_STAIR_EDGE-c.elevation;
                stair_fascia(d,c,lift_a,lift_b,key+8,camera);
                if(!flight) {
                    if(!edge)stair_fascia(a,d,0,0,key+7,camera);
                    else stair_fascia(b,c,0,0,key+7,camera);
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

#endif
