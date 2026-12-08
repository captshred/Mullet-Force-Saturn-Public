/* Included in a disposable copy of the existing arcade bank host test. */
static void relocated_frame(FILE *output, int camera, unsigned tick)
{
    command_count = 0;
    mf_hybrid_draw(camera, tick);
    for (unsigned i = 0; i < command_count; i++) {
        const SPRITE *c = &commands[i];
        int depth = depths[i] / 65536;
        int source = c->SRCA - __jo_sprite_def[218].adr;
        int table = c->CTRL == FUNC_Texture && c->GRDA ?
            c->GRDA - MF_HYBRID_LIGHT_VRAM / 8 : -1;
        unsigned color = depth == 708 ? c->GRDA : c->COLR;
        fprintf(output, "%d,%u,%d,%u,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u\n",
                camera, tick, depth, c->CTRL, source, c->SIZE,
                c->XA, c->YA, c->XB, c->YB, c->XC, c->YC, c->XD, c->YD, table, color);
    }
}

static void relocated_preview(int shift)
{
    FILE *output = fopen(getenv("MF_RELOCATION_TRACE"), "w");
    assert(output);
    int center = 1840 - shift;
    /* Baseline also samples virtual cameras solely for anchor equivalence. */
    int trace_limit = shift ? 1840 : 2080;
    for (int camera = 1120; camera <= trace_limit; camera++)
        relocated_frame(output, camera, 74);
    for (unsigned frame = 0; frame < 180; frame++) {
        int offset = frame <= 90 ? frame : 180 - frame;
        int camera = 1120 + offset * 8;
        unsigned tick = frame * 4 % MF_HYBRID_LIGHT_PERIOD;
        unsigned forward_tick = offset * 4 % MF_HYBRID_LIGHT_PERIOD;
        if (camera != center && (frame <= 90 || tick != forward_tick))
            relocated_frame(output, camera, tick);
    }
    for (unsigned tick = 0; tick < MF_HYBRID_LIGHT_PERIOD; tick += 4)
        relocated_frame(output, center, tick);
    assert(!fclose(output));

    unsigned peak[3] = {0};
    for (unsigned mode = 0; mode < 3; mode++) {
        for (int camera = 1120; camera <= 1840; camera++) {
            for (unsigned tick = 0; tick < MF_HYBRID_LIGHT_PERIOD; tick++) {
                command_count = 0;
                mf_hybrid_draw(camera, tick);
                if (command_count > peak[mode]) peak[mode] = command_count;
            }
        }
        mf_hybrid_cycle();
    }
    printf("default=%u high=%u off=%u\n", peak[0], peak[1], peak[2]);
}
