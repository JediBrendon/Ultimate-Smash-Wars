#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/game.h"
#include "../source/app.h"
#include "../source/soft.h"
int main(int argc, char **argv) {
    if (argc < 5 || !soft_load_pak(argv[1])) return 2; Match *m = malloc(sizeof *m);
    int stage = atoi(argv[3]); int pre[2] = { atoi(argv[4]), atoi(argv[5]) }, skin[2] = { 0, 0 }, cpu[2] = { 1, 1 }, lv[2] = { 8, 8 };
    match_init(m, stage, 2, pre, skin, cpu, lv, 77u); render_begin(m); int shots = 0;
    for (int f = 0; f < 1400 && shots < 12; f++) { Pad pd[MAX_F]; memset(pd, 0, sizeof pd); for (int q = 0; q < m->n; q++) ai_think(m, q, &pd[q]); match_step(m, pd); render_update(m, 1);
        int hot = (m->f[0].hurt_flash > 6 || m->f[1].hurt_flash > 6 || (m->f[0].has_atk && m->f[0].hit_active) || (m->f[1].has_atk && m->f[1].hit_active));
        static int last = -99; if (f > 100 && hot && f - last > 12) { last = f; gfx_target(SCR_TOP); render_top(m, 0, 0);
            char p[512]; snprintf(p, sizeof p, "%s/fx%02d.ppm", argv[2], shots++); FILE *o = fopen(p, "wb"); fprintf(o, "P6\n400 240\n255\n"); const unsigned char *px = soft_framebuffer(SCR_TOP); for (int j = 0; j < 400 * 240; j++) fwrite(px + j * 4, 1, 3, o); fclose(o); } }
    printf("shots %d\n", shots); return 0; }
