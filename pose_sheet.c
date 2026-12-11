/* Renders every pose of one fighter into pose.ppm (6 x 8 grid on a 400x240-per-page basis). usage: pose_sheet out.ppm preset [skin] */
#include <stdio.h>
#include <stdlib.h>
#include "soft.h"
#include "model.h"
#include "assets_gen.h"
int main(int argc, char **argv) {
    int id = atoi(argv[2]), skin = argc > 3 ? atoi(argv[3]) : 0; gfx_target(SCR_TOP); gfx_clear(RGB(70, 84, 120));
    for (int f = 0; f < FR_COUNT; f++) { int cx = 33 + (f % 12) * 33, fy = 52 + (f / 12) * 56; model_draw_frame(id, skin, 0, f, cx, fy, 0.9f, 0, RGB(255, 255, 255), 5); gfx_rect(cx - 15, fy + 1, 30, 1, RGB(50, 56, 80)); }
    FILE *o = fopen(argv[1], "wb"); fprintf(o, "P6\n400 240\n255\n"); const unsigned char *px = soft_framebuffer(SCR_TOP); for (int j = 0; j < 400 * 240; j++) fwrite(px + j * 4, 1, 3, o); fclose(o); return 0;
}
