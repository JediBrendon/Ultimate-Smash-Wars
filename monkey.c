/* Monkey test: feeds random input (buttons, sticks, touches) to the real app for many frames under ASAN/UBSAN. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/soft.h"
#include "../source/synth.h"
int plat_pad_count(void) { return 4; }
int plat_save(const void *d, int n) { (void)d; (void)n; return 1; }
int plat_load(void *d, int n) { (void)d; (void)n; return 0; }
static unsigned r = 1;
static unsigned rnd(void) { r = r * 1664525u + 1013904223u; return r >> 8; }
int main(int argc, char **argv) {
    long frames = argc > 2 ? atol(argv[2]) : 100000; r = argc > 3 ? (unsigned)atol(argv[3]) : 1;
    if (!soft_load_pak(argv[1])) return 2;
    app_init(); RawIn pads[MAX_PADS]; memset(pads, 0, sizeof pads); short abuf[2 * 533];
    unsigned hold[MAX_PADS] = { 0 }; int touch_left = 0;
    for (long f = 0; f < frames; f++) {
        for (int p = 0; p < MAX_PADS; p++) {
            if (rnd() % 12 == 0) { hold[p] = 0; int nb = rnd() % 3; for (int k = 0; k < nb; k++) hold[p] |= 1u << (rnd() % 14); }
            pads[p].held = hold[p]; pads[p].lx = (rnd() % 5 == 0) ? ((int)(rnd() % 200) - 100) / 100.0f : 0; pads[p].ly = (rnd() % 7 == 0) ? ((int)(rnd() % 200) - 100) / 100.0f : 0;
            if (hold[p] & K_START && rnd() % 3) pads[p].held &= ~K_START;      /* keep START rare so matches progress */
        }
        if (touch_left <= 0 && rnd() % 90 == 0) { touch_left = 2; pads[0].tx = rnd() % 320; pads[0].ty = rnd() % 240; }
        pads[0].touch = touch_left > 0; if (touch_left > 0) touch_left--;
        if (!app_frame(pads)) app_init();                    /* EXIT chosen: restart the app and keep going */
        if (f % 5 == 0) synth_mix(abuf, 533);
    }
    printf("monkey ok (%ld frames)\n", frames); soft_shutdown(); return 0;
}
