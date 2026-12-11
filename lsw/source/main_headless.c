/* Headless backend: runs the real app with a scripted input file and writes screenshots (PPM).
   Usage: lsw_headless <assets.pak> <script.txt> <outdir> [audio.wav]
   Script commands (one per line, # comments):
     wait N                       run N frames with no input
     press PAD KEY[+KEY..] [N]    hold keys on a pad for N frames (default 3), e.g. press 0 A+RIGHT 10
     stick PAD LX LY N            analog stick for N frames
     touch X Y [N]                touch the bottom screen for N frames (default 3)
     shot NAME                    save NAME_top.ppm and NAME_bot.ppm
     quit                         stop */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "soft.h"
#include "synth.h"

static const char *KN[] = { "UP", "DOWN", "LEFT", "RIGHT", "A", "B", "X", "Y", "L", "R", "ZL", "ZR", "START", "SELECT" };
static unsigned parse_keys(const char *s) {
    unsigned m = 0; char buf[128]; strncpy(buf, s, 127); buf[127] = 0;
    for (char *t = strtok(buf, "+"); t; t = strtok(NULL, "+")) for (int i = 0; i < 14; i++) if (!strcmp(t, KN[i])) m |= 1u << i;
    return m;
}
int plat_pad_count(void) { return 4; }
static unsigned char save_buf[4096]; static int save_len;
int plat_save(const void *d, int n) { if (n > 4096) return 0; memcpy(save_buf, d, n); save_len = n; return 1; }
int plat_load(void *d, int n) { if (save_len != n) return 0; memcpy(d, save_buf, n); return 1; }

static void write_ppm(const char *dir, const char *name, const char *suffix, int screen) {
    char path[512]; snprintf(path, sizeof path, "%s/%s_%s.ppm", dir, name, suffix);
    FILE *f = fopen(path, "wb"); if (!f) { perror(path); return; }
    int w = soft_fb_width(screen), h = soft_fb_height(screen); const unsigned char *p = soft_framebuffer(screen);
    fprintf(f, "P6\n%d %d\n255\n", w, h); for (int i = 0; i < w * h; i++) fwrite(p + i * 4, 1, 3, f); fclose(f);
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: %s assets.pak script.txt outdir [audio.wav]\n", argv[0]); return 2; }
    if (!soft_load_pak(argv[1])) { fprintf(stderr, "cannot load %s\n", argv[1]); return 2; }
    FILE *sc = fopen(argv[2], "r"); if (!sc) { perror(argv[2]); return 2; }
    FILE *wav = argc > 4 ? fopen(argv[4], "wb") : NULL; long wav_bytes = 0;
    if (wav) { unsigned char hdr[44] = { 0 }; fwrite(hdr, 1, 44, wav); }
    app_init();
    RawIn pads[MAX_PADS]; memset(pads, 0, sizeof pads);
    char line[256]; int running = 1, frame = 0;
    #define TICK() do { if (!app_frame(pads)) running = 0; frame++;                                                        \
        if (wav) { short buf[2 * 533]; synth_mix(buf, 533); fwrite(buf, 4, 533, wav); wav_bytes += 533 * 4; } } while (0)
    while (running && fgets(line, sizeof line, sc)) {
        char a[64] = "", b[64] = "", c[64] = ""; int n1 = 0, n2 = 0, n3 = 0; if (line[0] == '#' || line[0] == '\n') continue;
        if (sscanf(line, "wait %d", &n1) == 1) { memset(pads, 0, sizeof pads); for (int i = 0; i < n1 && running; i++) TICK(); }
        else if (sscanf(line, "press %d %63s %d", &n1, a, &n2) >= 2) {
            if (sscanf(line, "press %d %63s %d", &n1, a, &n2) < 3) n2 = 3;
            memset(pads, 0, sizeof pads); pads[n1].held = parse_keys(a);
            for (int i = 0; i < n2 && running; i++) TICK();
            memset(pads, 0, sizeof pads); for (int i = 0; i < 2 && running; i++) TICK();     /* release so the next press registers */
        } else if (sscanf(line, "stick %d %63s %63s %d", &n1, a, b, &n2) == 4) {
            memset(pads, 0, sizeof pads); pads[n1].lx = (float)atof(a); pads[n1].ly = (float)atof(b);
            for (int i = 0; i < n2 && running; i++) TICK();
        } else if (sscanf(line, "touch %d %d %d", &n1, &n2, &n3) >= 2) {
            if (sscanf(line, "touch %d %d %d", &n1, &n2, &n3) < 3) n3 = 3;
            memset(pads, 0, sizeof pads); pads[0].touch = 1; pads[0].tx = n1; pads[0].ty = n2;
            for (int i = 0; i < n3 && running; i++) TICK();
            memset(pads, 0, sizeof pads); for (int i = 0; i < 2 && running; i++) TICK();
        } else if (sscanf(line, "shot %63s", c) == 1) { write_ppm(argv[3], c, "top", SCR_TOP); write_ppm(argv[3], c, "bot", SCR_BOT); }
        else if (!strncmp(line, "quit", 4)) break;
        else fprintf(stderr, "bad script line: %s", line);
    }
    if (wav) {
        unsigned char h[44]; unsigned sr = 32000, br = sr * 4, ds = (unsigned)wav_bytes, cs = ds + 36; short fmt = 1, ch = 2, ba = 4, bits = 16; unsigned fs = 16;
        memcpy(h, "RIFF", 4); memcpy(h + 4, &cs, 4); memcpy(h + 8, "WAVEfmt ", 8); memcpy(h + 16, &fs, 4); memcpy(h + 20, &fmt, 2); memcpy(h + 22, &ch, 2);
        memcpy(h + 24, &sr, 4); memcpy(h + 28, &br, 4); memcpy(h + 32, &ba, 2); memcpy(h + 34, &bits, 2); memcpy(h + 36, "data", 4); memcpy(h + 40, &ds, 4);
        fseek(wav, 0, SEEK_SET); fwrite(h, 1, 44, wav); fclose(wav);
    }
    fprintf(stderr, "ran %d frames\n", frame); soft_shutdown(); return 0;
}
