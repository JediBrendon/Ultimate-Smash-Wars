/* Renders every fighter model into PPM contact sheets (top-screen sized) so the art can be checked without a window.
   usage: model_sheet outdir [frame] [skin] [k]   -> sheetN.ppm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "soft.h"
#include "model.h"
#include "assets_gen.h"
int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "."; int frame = argc > 2 ? atoi(argv[2]) : FR_IDLE0, skin = argc > 3 ? atoi(argv[3]) : 0; float k = argc > 4 ? (float)atof(argv[4]) : 1.5f;
    int per = 10;
    for (int s = 0; s * per < model_count(); s++) {
        gfx_target(SCR_TOP); gfx_clear(RGB(70, 84, 120));
        gfx_rect(0, 215, 400, 25, RGB(50, 56, 80));
        for (int i = 0; i < per && s * per + i < model_count(); i++) {
            int id = s * per + i, cx = 40 + (i % 5) * 80, fy = (i / 5) * 118 + 106;
            model_draw_frame(id, skin, 0, frame, cx, fy, k, 0, RGB(255, 255, 255), 10);
        }
        char p[512]; snprintf(p, sizeof p, "%s/sheet%d.ppm", out, s); FILE *f = fopen(p, "wb"); if (!f) return 1;
        fprintf(f, "P6\n400 240\n255\n"); const unsigned char *px = soft_framebuffer(SCR_TOP); for (int j = 0; j < 400 * 240; j++) fwrite(px + j * 4, 1, 3, f); fclose(f);
    }
    return 0;
}
