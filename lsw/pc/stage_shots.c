/* Renders one battle frame of every arena (or the ones given) to PPM files, so the 3D props and floors can be checked without a window.
 * usage: stage_shots assets.pak outdir [stage ...]  ->  outdir/stageN.ppm   (build with soft.c, game.c, ai.c, data_gen.c, render.c, model.c, ui.c, synth.c) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/game.h"
#include "../source/app.h"
#include "../source/soft.h"
int main(int argc, char **argv) {
    if (argc < 3 || !soft_load_pak(argv[1])) { fprintf(stderr, "usage: stage_shots assets.pak outdir [stage...]\n"); return 2; }
    Match *m = malloc(sizeof *m); int list[NUM_STAGES], n = 0;
    for (int i = 3; i < argc; i++) list[n++] = atoi(argv[i]); if (!n) for (int i = 0; i < NUM_STAGES; i++) list[n++] = i;
    for (int q = 0; q < n; q++) {
        int pre[2] = { 0, 1 }, skin[2] = { 0, 0 }, cpu[2] = { 0, 0 }, lv[2] = { 0, 0 };
        match_init(m, list[q], 2, pre, skin, cpu, lv, 5u + (unsigned)list[q]); render_begin(m);
        for (int f = 0; f < 150; f++) { Pad pd[MAX_F]; memset(pd, 0, sizeof pd); match_step(m, pd); render_update(m, 0); }
        gfx_target(SCR_TOP); render_top(m, 0, 0);
        char p[512]; snprintf(p, sizeof p, "%s/stage%d.ppm", argv[2], list[q]); FILE *f = fopen(p, "wb"); if (!f) return 1;
        fprintf(f, "P6\n400 240\n255\n"); const unsigned char *px = soft_framebuffer(SCR_TOP); for (int j = 0; j < 400 * 240; j++) fwrite(px + j * 4, 1, 3, f); fclose(f);
    }
    free(m); return 0;
}
