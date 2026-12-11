/* Renders the 40 fighter portraits (72x72 tiles, 8 per row) with the real model renderer, so menus match the battle models.
   usage: make_portraits out.ppm [skin]      then tools/portraits_to_png.py converts it to gfx/portraits.png */
#include <stdio.h>
#include <stdlib.h>
#include "soft.h"
#include "model.h"
#include "assets_gen.h"
#define P 72
int main(int argc, char **argv) {
    if (argc < 2) return 2; int skin = argc > 2 ? atoi(argv[2]) : 0; int n = model_count(); int rows = (n + 7) / 8;
    unsigned char *sheet = calloc((size_t)8 * P * rows * P, 3);
    for (int i = 0; i < n; i++) {
        const Pose *pose = model_pose(i, FR_IDLE0); float hx, hy, hr; model_head(i, skin, pose, &hx, &hy, &hr);
        float k = 4.0f; if (hr > 6.0f) k = 3.6f;
        gfx_target(SCR_TOP); gfx_clear(RGB(0, 0, 0));
        extern const unsigned char *soft_framebuffer(int);
        /* background tint from the fighter's outfit */
        int base_r = 40, base_g = 48, base_b = 70;
        for (int y = 0; y < P; y++) { float t = 1.0f - 0.3f * y / P; gfx_rect(0, y, P, 1, RGB((int)(base_r * t), (int)(base_g * t), (int)(base_b * t))); }
        model_draw(i, skin, 0, pose, (int)(36 - hx * k), (int)(28 - hy * k), k, 0, RGB(255, 255, 255), 0);
        gfx_rect(0, 0, P, 2, RGB(20, 20, 30)); gfx_rect(0, P - 2, P, 2, RGB(20, 20, 30)); gfx_rect(0, 0, 2, P, RGB(20, 20, 30)); gfx_rect(P - 2, 0, 2, P, RGB(20, 20, 30));
        const unsigned char *fb = soft_framebuffer(SCR_TOP);
        for (int y = 0; y < P; y++) for (int x = 0; x < P; x++) { unsigned char *d = sheet + (((size_t)((i / 8) * P + y)) * 8 * P + (i % 8) * P + x) * 3; const unsigned char *s = fb + ((size_t)y * 400 + x) * 4; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; }
    }
    FILE *f = fopen(argv[1], "wb"); if (!f) return 1; fprintf(f, "P6\n%d %d\n255\n", 8 * P, rows * P); fwrite(sheet, 3, (size_t)8 * P * rows * P, f); fclose(f);
    return 0;
}
