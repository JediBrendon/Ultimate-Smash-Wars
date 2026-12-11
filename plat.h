#ifndef PLAT_H
#define PLAT_H
/* Ultimate Smash Wars - platform layer. The game (game.c, ai.c, app.c, ui.c, render.c, synth.c) only talks to the
   outside world through this header. Backends: main_headless.c (tests/screenshots), main_sdl.c (PC), main_3ds.c. */

#include <stdint.h>
typedef uint32_t u32;                  /* same type libctru uses (a plain `unsigned int` clashes with it on 3DS) */
#define RGBA(r, g, b, a) (((u32)(r) << 24) | ((u32)(g) << 16) | ((u32)(b) << 8) | (u32)(a))
#define RGB(r, g, b) RGBA(r, g, b, 255)
#define COL_R(c) (((c) >> 24) & 255)
#define COL_G(c) (((c) >> 16) & 255)
#define COL_B(c) (((c) >> 8) & 255)
#define COL_A(c) ((c) & 255)

#define SCR_TOP 0
#define SCR_BOT 1
#define TOP_W 400
#define TOP_H 240
#define BOT_W 320
#define BOT_H 240

/* ---- graphics: implemented by the backend (soft.c for PC/headless, citro2d for 3DS) ---- */
void gfx_target(int screen);                       /* following draw calls go to this screen            */
void gfx_clear(u32 c);
void gfx_rect(int x, int y, int w, int h, u32 c);  /* alpha blended                                      */
void gfx_line(int x0, int y0, int x1, int y1, u32 c);
void gfx_tri(int x0, int y0, int x1, int y1, int x2, int y2, u32 c);
void gfx_circle(int cx, int cy, int r, u32 c);     /* filled                                             */
void gfx_trif(float x0, float y0, float x1, float y1, float x2, float y2, u32 c);   /* sub-pixel triangle (used by the character models) */
void gfx_trig(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2);   /* smooth-shaded triangle: colour blends between the corners */
void gfx_circlef(float cx, float cy, float r, u32 c);                               /* sub-pixel filled circle                           */
int  gfx_image(const char *name);                  /* handle for gfx/<name>, -1 if missing (cached)      */
void gfx_unload_prefix(const char *prefix);        /* frees images whose name starts with prefix; handles of those become invalid */
#define BLIT_FLIP 1       /* mirror horizontally                                           */
#define BLIT_NEAREST 2    /* no smoothing when scaled (text, pixel art)                    */
void gfx_blit(int img, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, int flip, u32 tint);

/* ---- input ---- */
enum { K_UP = 1, K_DOWN = 2, K_LEFT = 4, K_RIGHT = 8, K_A = 16, K_B = 32, K_X = 64, K_Y = 128,
       K_L = 256, K_R = 512, K_ZL = 1024, K_ZR = 2048, K_START = 4096, K_SELECT = 8192 };
typedef struct { unsigned held; float lx, ly; int touch, tx, ty; } RawIn;   /* ly: up is negative; touch coords are bottom-screen pixels */
#define MAX_PADS 4

/* ---- app entry points, called by each backend ---- */
void app_init(void);
void app_report_frame_ms(float ms);                 /* the platform reports how long each frame really took; the game lowers detail by itself if battles run slow */
int  app_frame(const RawIn pads[MAX_PADS]);        /* one 60 Hz tick: update + draw. returns 0 to quit   */

/* ---- save data ---- */
int plat_save(const void *data, int n);
int plat_load(void *data, int n);
int plat_pad_count(void);                          /* controllers usable at once (3DS: 1)                */
                  /* returns 1 if n bytes were loaded                   */

#endif
