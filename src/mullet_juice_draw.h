#ifndef MF_MULLET_JUICE_DRAW_H
#define MF_MULLET_JUICE_DRAW_H

/* The same draw path is exercised by the viewport regression. */
static void draw_mullet_juice(const mf_game *g,int camera,int can_sprite,
                              int juice_sprite,int sparkle)
{
    if(g->stage!=MF_STAGE_LEVEL1)return;
    for(int i=0;i<MF_JUICE_CANS;i++) {
        const mf_juice_can *can=&g->juice_cans[i];
        int world_x=mf_juice_can_x(i),can_lane=MF_JUICE_CAN_LANE,drop_lane=MF_JUICE_DROP_LANE;
#if MF_EUGENE_COMBAT
#if MF_ARCADE_HYBRID
        if(g->casino){
            if(can->state==MF_JUICE_CAN_EMPTY)continue;
            world_x=MF_CASINO_CAN_X+i*MF_CASINO_CAN_GAP;
        }else
#endif
        if(g->in_arcade) {
            if(can->state!=MF_JUICE_REVEALED)continue;
            world_x=g->drums[i+1].x/MF_SCALE;
            can_lane=drop_lane=g->drums[i+1].y/MF_SCALE;
        }
#endif
        int x=world_x-camera;
        if(x<=-16 || x>=336)continue;
        if(mf_juice_can_closed(can)) {
            int y=mf_world_screen_y(world_x,MF_JUICE_CAN_LANE,camera);
#if MF_ARCADE_HYBRID
            if(g->casino)y=can_lane;
#endif
            jo_sprite_draw3D2(can_sprite,x-16,y-46,depth_key(y,0));
        }else if(can->state==MF_JUICE_REVEALED) {
            int lane=drop_lane;
            int lift;
            if(can->pop_ticks) {
                int t=MF_JUICE_POP_TICKS-can->pop_ticks;
                lane=can_lane+(drop_lane-can_lane)*t/MF_JUICE_POP_TICKS;
                lift=72*t*can->pop_ticks/(MF_JUICE_POP_TICKS*MF_JUICE_POP_TICKS);
            }else {
                unsigned phase=(unsigned)g->ticks/5%6;
                lift=phase<=3?phase:6-phase;
            }
            int y=mf_world_screen_y(world_x,lane,camera);
#if MF_EUGENE_COMBAT
            if(g->in_arcade)y=lane;
#endif
            int depth=depth_key(y,0);
            jo_sprite_draw3D2(juice_sprite,x-MF_MULLET_JUICE_ANCHOR_X,
                             y-MF_MULLET_JUICE_ANCHOR_Y-lift,depth);
            if(!can->pop_ticks && (unsigned)g->ticks%64<8)
                jo_sprite_draw3D2(sparkle,x+4-jo_sprite_get_width(sparkle)/2,
                                 y-28-lift-jo_sprite_get_height(sparkle)/2,depth-1);
        }
    }
}

#if MF_EUGENE_COMBAT
static void draw_arcade_props(const mf_game *g,int camera,const int cans[3],
                              int juice,int impact,int explosion,void (*shadow_draw)(int,int,int))
{
    if(!g->in_arcade || mf_enemy_bank_current()!=&mf_arcade_bank_spec)return;
    jo_sprite_restore_sprite_scale();
    jo_sprite_disable_horizontal_flip();
    draw_mullet_juice(g,camera,cans[0],juice,impact);
    mf_draw_drums(g,camera,cans,impact,explosion,shadow_draw);
}
#endif

#endif
