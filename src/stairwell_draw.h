#ifndef MF_STAIRWELL_DRAW_H
#define MF_STAIRWELL_DRAW_H

typedef struct { int x,y; } stair_view;

static __attribute__((noinline)) void stair_quad(mf_stair_point a,mf_stair_point b,
                                               mf_stair_point c,mf_stair_point d,
                                               int color,int key,stair_view camera)
{
    int x=-160-camera.x,y=camera.y-120;
    SPRITE quad={
        .CTRL=FUNC_Polygon,.PMOD=ECdis|SPdis,.COLR=color,
        .XA=mf_stair_screen_x(a.x,a.depth)+x,.YA=mf_stair_screen_y(a.depth,a.elevation)+y,
        .XB=mf_stair_screen_x(b.x,b.depth)+x,.YB=mf_stair_screen_y(b.depth,b.elevation)+y,
        .XC=mf_stair_screen_x(c.x,c.depth)+x,.YC=mf_stair_screen_y(c.depth,c.elevation)+y,
        .XD=mf_stair_screen_x(d.x,d.depth)+x,.YD=mf_stair_screen_y(d.depth,d.elevation)+y
    };
    if((quad.XA<-160 && quad.XB<-160 && quad.XC<-160 && quad.XD<-160) ||
       (quad.XA>159 && quad.XB>159 && quad.XC>159 && quad.XD>159) ||
       (quad.YA<-120 && quad.YB<-120 && quad.YC<-120 && quad.YD<-120) ||
       (quad.YA>119 && quad.YB>119 && quad.YC>119 && quad.YD>119))return;
    slSetSprite(&quad,jo_int2fixed(key));
}

static __attribute__((noinline)) void stairwell_draw(int camera_x,int camera_y)
{
    stair_view camera={camera_x,camera_y};
    SPRITE wall={.CTRL=FUNC_Polygon,.PMOD=ECdis|SPdis,.COLR=0x94a5,
                 .XA=-160,.YA=-120,.XB=159,.YB=-120,
                 .XC=159,.YC=119,.XD=-160,.YD=119};
    slSetSprite(&wall,jo_int2fixed(900));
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
                stair_quad(a,b,c,d,0xc631,mf_stair_depth_key(band,a.elevation)+12,camera);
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
                stair_quad(a,b,c,d,ramp?0xa94a:flight?0xbdef:0xc631,key+12,camera);
                if(flight) {
                    a=d;b=c;
                    a.elevation-=34;b.elevation-=34;
                    stair_quad(d,c,b,a,0x9ce7,key+8,camera);
                }
                station+=step;
            }
        }
    }
    mf_stair_point a=mf_stair_nodes[MF_STAIR_EDGES];
    a.depth-=MF_STAIR_WIDTH;
    mf_stair_point b=a,c=a,d=a;
    b.x+=58;c.x+=58;c.elevation+=108;d.elevation+=108;
    stair_quad(a,b,c,d,0x8842,mf_stair_depth_key(a.depth,a.elevation)+4,camera);
}

#endif
