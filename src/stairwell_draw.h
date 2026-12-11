#ifndef MF_STAIRWELL_DRAW_H
#define MF_STAIRWELL_DRAW_H

static __attribute__((noinline)) void stair_quad(mf_stair_point a,mf_stair_point b,
                                               mf_stair_point c,mf_stair_point d,
                                               int color,int key,int camera)
{
    int y=camera-120;
    SPRITE quad={
        .CTRL=FUNC_Polygon,.PMOD=ECdis|SPdis,.COLR=color,
        .XA=mf_stair_screen_x(a.x,a.depth)-160,.YA=mf_stair_screen_y(a.depth,a.elevation)+y,
        .XB=mf_stair_screen_x(b.x,b.depth)-160,.YB=mf_stair_screen_y(b.depth,b.elevation)+y,
        .XC=mf_stair_screen_x(c.x,c.depth)-160,.YC=mf_stair_screen_y(c.depth,c.elevation)+y,
        .XD=mf_stair_screen_x(d.x,d.depth)-160,.YD=mf_stair_screen_y(d.depth,d.elevation)+y
    };
    slSetSprite(&quad,jo_int2fixed(key));
}

static __attribute__((noinline)) void stairwell_draw(int camera)
{
    SPRITE wall={.CTRL=FUNC_Polygon,.PMOD=ECdis|SPdis,.COLR=0x94a5,
                 .XA=-160,.YA=-120,.XB=159,.YB=-120,
                 .XC=159,.YC=119,.XD=-160,.YD=119};
    slSetSprite(&wall,jo_int2fixed(780));
    for(int edge=0;edge<MF_STAIR_EDGES;edge++) {
        int start=edge*MF_STAIR_EDGE,end=start+MF_STAIR_EDGE;
        mf_stair_point first=mf_stairwell_point(start),last=mf_stairwell_point(end);
        int flight=first.elevation!=last.elevation;
        int key=mf_stair_depth_key((first.depth+last.depth)/2);
        if(first.depth!=last.depth) {
            mf_stair_point a=first,b=last;
            a.x-=MF_STAIR_WIDTH;b.x-=MF_STAIR_WIDTH;
            first.x+=MF_STAIR_WIDTH;last.x+=MF_STAIR_WIDTH;
            stair_quad(a,first,last,b,0xc631,key+4,camera);
        }else{
            for(int station=start;station<end;) {
                int ramp=flight && station%MF_STAIR_TREAD==MF_STAIR_FLAT;
                int step=flight?(ramp?MF_STAIR_TREAD-MF_STAIR_FLAT:MF_STAIR_FLAT):MF_STAIR_EDGE;
                mf_stair_point a=mf_stairwell_point(station),b=mf_stairwell_point(station+step),c=b,d=a;
                a.depth-=MF_STAIR_WIDTH;b.depth-=MF_STAIR_WIDTH;
                c.depth+=MF_STAIR_WIDTH;d.depth+=MF_STAIR_WIDTH;
                stair_quad(a,b,c,d,ramp?0xa94a:flight?0xbdef:0xc631,key+4,camera);
                if(flight) {
                    a=d;b=c;
                    a.elevation-=18;b.elevation-=18;
                    stair_quad(d,c,b,a,0x9ce7,key+3,camera);
                }
                station+=step;
            }
        }
    }
    mf_stair_point a=mf_stairwell_point(MF_STAIR_END);
    a.depth-=MF_STAIR_WIDTH;
    mf_stair_point b=a,c=a,d=a;
    b.x+=21;c.x+=21;c.elevation+=37;d.elevation+=37;
    stair_quad(a,b,c,d,0x8842,mf_stair_depth_key(a.depth)+4,camera);
}

#endif
