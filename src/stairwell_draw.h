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

static void stair_screen_tile(int x,int y,int w,int h,int appearance,int key)
{
    SPRITE tile={.XA=x,.YA=y,.XB=x+w-1,.YB=y,.XC=x+w-1,.YC=y+h-1,.XD=x,.YD=y+h-1};
    stair_submit(&tile,appearance,key);
}

static __attribute__((noinline)) void stair_wall(stair_view camera)
{
    int xscroll=camera.x/2,yscroll=camera.y;
    for(int y=-120+(yscroll%64)-64;y<120;y+=64)
        for(int x=-160-(xscroll%64);x<160;x+=64)
            stair_screen_tile(x,y,64,64,MF_STAIR_WALL,900);
    for(int row=0;row<4;row++) {
        int x=(row&1?92:288)-160-xscroll,y=yscroll-82-row*129;
        stair_screen_tile(x,y,40,20,MF_STAIR_LAMP,896);
    }
}

static __attribute__((noinline)) void stair_rail(mf_stair_point a,mf_stair_point b,
                                                int post,int key,stair_view camera)
{
    if(post){
        mf_stair_point right=a,top=a,top_right=a;
        right.x+=3;top_right.x+=3;
        top.elevation+=23;top_right.elevation+=23;
        stair_quad(top,top_right,right,a,0x9ccd,key,camera);
    }
    a.elevation+=23;b.elevation+=23;
    mf_stair_point low_a=a,low_b=b;
    low_a.elevation-=3;low_b.elevation-=3;
    stair_quad(a,b,low_b,low_a,0xc8f7,key-1,camera);
}

static __attribute__((noinline)) void stairwell_draw(int camera_x,int camera_y)
{
    stair_view camera={camera_x,camera_y};
    stair_wall(camera);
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
                stair_rail(b,c,depth==far || !(depth&31),key-6,camera);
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
                if(flight) {
                    a=d;b=c;
                    a.elevation-=34;b.elevation-=34;
                    stair_quad(d,c,b,a,MF_STAIR_FASCIA,key+8,camera);
                }
                station+=step;
            }
            if(edge)for(int station=0;station<MF_STAIR_EDGE;station+=32) {
                mf_stair_point a=mf_stairwell_point(edge,station),b=mf_stairwell_point(edge,station+32);
                a.depth+=MF_STAIR_WIDTH;b.depth+=MF_STAIR_WIDTH;
                stair_rail(a,b,1,key-6,camera);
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
