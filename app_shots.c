/* Drives the real app with scripted/random input and saves top+bottom screens as PPM at chosen frames: app_shots pak outdir seed f1 f2 ... */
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
static void dump(const char *dir, long f) {
    char p[512]; snprintf(p, sizeof p, "%s/app%05ld.ppm", dir, f); FILE *o = fopen(p, "wb"); if (!o) return;
    fprintf(o, "P6\n720 240\n255\n");
    const unsigned char *t = soft_framebuffer(SCR_TOP), *b = soft_framebuffer(SCR_BOT);
    for (int y = 0; y < 240; y++) { for (int x = 0; x < 720; x++) { const unsigned char *px = x < 400 ? t + ((size_t)y * 400 + x) * 4 : (b + ((size_t)y * 320 + (x - 400)) * 4); fputc(px[0], o); fputc(px[1], o); fputc(px[2], o); } }
    fclose(o);
}
int main(int argc, char **argv) {
    if (argc < 5) return 1; if (!soft_load_pak(argv[1])) return 2; r = (unsigned)atol(argv[3]);
    long want[64]; int nw = 0; for (int i = 4; i < argc && nw < 64; i++) want[nw++] = atol(argv[i]);
    long last = 0; for (int i = 0; i < nw; i++) if (want[i] > last) last = want[i];
    app_init(); RawIn pads[MAX_PADS]; memset(pads, 0, sizeof pads); short abuf[2 * 533]; unsigned hold = 0;
    for (long f = 0; f <= last; f++) {
        memset(pads, 0, sizeof pads);
        if (f > 40 && f % 45 == 0) hold = (rnd() % 4 == 0) ? K_A : ((rnd() % 3 == 0) ? (rnd() % 2 ? K_DOWN : K_RIGHT) : 0); else if (f % 45 == 3) hold = 0;
        pads[0].held = hold;
        app_frame(pads); if (f % 5 == 0) synth_mix(abuf, 533);
        for (int i = 0; i < nw; i++) if (want[i] == f) dump(argv[2], f);
    }
    soft_shutdown(); return 0;
}
