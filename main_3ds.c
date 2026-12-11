/* Nintendo 3DS backend (devkitPro: libctru + citro2d/citro3d + ndsp).
   NOTE: written without a 3DS toolchain here: it was reviewed against the libctru/citro2d API and syntax-checked
   against stub headers only, so the first real build is its first real test.
   The game logic, art, menus and CPU are the same files that run in the PC/headless builds.
   Draw calls are recorded per screen during app_frame() and replayed in one pass (top, then bottom). */
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "plat.h"
#include "synth.h"

/* ---- recorded draw list ---- */
enum { C_RECT, C_LINE, C_TRI, C_CIRCLE, C_BLIT, C_TRIF, C_CIRF, C_TRIG };
typedef struct { unsigned char t, flip; short x0, y0, x1, y1, x2, y2; short img, sx, sy, sw, sh; u32 col, col1, col2; } Cmd;
#define MAX_CMDS 12000                        /* every model triangle is one command (C2D_Init allows 13000): 2 full-detail fighters ~4400, peak ~5900, 4 light ones ~4000, plus props and HUD */
static Cmd *cmds[2]; static int ncmds[2], cur_screen;

static inline u32 col32(u32 c) { return C2D_Color32(COL_R(c), COL_G(c), COL_B(c), COL_A(c)); }
static Cmd *add(int t) { if (ncmds[cur_screen] >= MAX_CMDS) return NULL; Cmd *c = &cmds[cur_screen][ncmds[cur_screen]++]; memset(c, 0, sizeof *c); c->t = (unsigned char)t; return c; }

/* ---- images ---- */
typedef struct { char name[24]; C2D_SpriteSheet sheet; int w, h, text; } Img;
#define MAX_IMG 200
static Img imgs[MAX_IMG]; static int nimg;

int gfx_image(const char *name) {
    for (int i = 0; i < nimg; i++) if (imgs[i].sheet && !strcmp(imgs[i].name, name)) return i;
    int slot = -1; for (int i = 0; i < nimg; i++) if (!imgs[i].sheet) { slot = i; break; }
    if (slot < 0) { if (nimg >= MAX_IMG) return -1; slot = nimg++; }
    char path[64]; snprintf(path, sizeof path, "romfs:/gfx/%s.t3x", name);
    C2D_SpriteSheet sh = C2D_SpriteSheetLoad(path); if (!sh) return -1;
    C2D_Image im = C2D_SpriteSheetGetImage(sh, 0);
    Img *I = &imgs[slot]; memset(I, 0, sizeof *I); strncpy(I->name, name, 23); I->sheet = sh; I->w = im.subtex->width; I->h = im.subtex->height; I->text = !strcmp(name, "font");
    C3D_TexSetFilter(im.tex, GPU_LINEAR, GPU_LINEAR);                    /* everything is smooth, including the 2x anti-aliased font */
    return slot;
}
void gfx_unload_prefix(const char *prefix) {
    size_t n = strlen(prefix);
    for (int i = 0; i < nimg; i++) if (imgs[i].sheet && !strncmp(imgs[i].name, prefix, n)) { C2D_SpriteSheetFree(imgs[i].sheet); imgs[i].sheet = NULL; }
}

/* ---- gfx API: record only ---- */
void gfx_target(int s) { cur_screen = s ? 1 : 0; }
void gfx_clear(u32 c) { Cmd *k = add(C_RECT); if (k) { k->x0 = 0; k->y0 = 0; k->x1 = cur_screen ? BOT_W : TOP_W; k->y1 = TOP_H; k->col = c | 0xFF; } }
void gfx_rect(int x, int y, int w, int h, u32 c) { Cmd *k = add(C_RECT); if (k) { k->x0 = (short)x; k->y0 = (short)y; k->x1 = (short)w; k->y1 = (short)h; k->col = c; } }
void gfx_line(int x0, int y0, int x1, int y1, u32 c) { Cmd *k = add(C_LINE); if (k) { k->x0 = (short)x0; k->y0 = (short)y0; k->x1 = (short)x1; k->y1 = (short)y1; k->col = c; } }
void gfx_tri(int x0, int y0, int x1, int y1, int x2, int y2, u32 c) { Cmd *k = add(C_TRI); if (k) { k->x0 = (short)x0; k->y0 = (short)y0; k->x1 = (short)x1; k->y1 = (short)y1; k->x2 = (short)x2; k->y2 = (short)y2; k->col = c; } }
void gfx_circle(int cx, int cy, int r, u32 c) { Cmd *k = add(C_CIRCLE); if (k) { k->x0 = (short)cx; k->y0 = (short)cy; k->x1 = (short)r; k->col = c; } }
static inline short fx16(float v) { if (v > 2000.0f) v = 2000.0f; if (v < -2000.0f) v = -2000.0f; return (short)lroundf(v * 16.0f); }
void gfx_trif(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) {
    Cmd *k = add(C_TRIF); if (k) { k->x0 = fx16(x0); k->y0 = fx16(y0); k->x1 = fx16(x1); k->y1 = fx16(y1); k->x2 = fx16(x2); k->y2 = fx16(y2); k->col = c; }
}
void gfx_trig(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2) {
    Cmd *k = add(C_TRIG); if (k) { k->x0 = fx16(x0); k->y0 = fx16(y0); k->x1 = fx16(x1); k->y1 = fx16(y1); k->x2 = fx16(x2); k->y2 = fx16(y2); k->col = c0; k->col1 = c1; k->col2 = c2; }
}
void gfx_circlef(float cx, float cy, float r, u32 c) { Cmd *k = add(C_CIRF); if (k) { k->x0 = fx16(cx); k->y0 = fx16(cy); k->x1 = fx16(r); k->col = c; } }
void gfx_blit(int img, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, int flip, u32 tint) {
    if (img < 0 || img >= nimg || !imgs[img].sheet) return;
    Cmd *k = add(C_BLIT); if (!k) return;
    k->img = (short)img; k->sx = (short)sx; k->sy = (short)sy; k->sw = (short)sw; k->sh = (short)sh; k->x0 = (short)dx; k->y0 = (short)dy; k->x1 = (short)dw; k->y1 = (short)dh; k->flip = (unsigned char)(flip & BLIT_FLIP); k->col = tint;
}

static void replay(int s) {
    for (int i = 0; i < ncmds[s]; i++) {
        const Cmd *c = &cmds[s][i]; u32 col = col32(c->col);
        switch (c->t) {
        case C_RECT: C2D_DrawRectSolid((float)c->x0, (float)c->y0, 0.0f, (float)c->x1, (float)c->y1, col); break;
        case C_LINE: C2D_DrawLine((float)c->x0, (float)c->y0, col, (float)c->x1, (float)c->y1, col, 1.0f, 0.0f); break;
        case C_TRI: C2D_DrawTriangle((float)c->x0, (float)c->y0, col, (float)c->x1, (float)c->y1, col, (float)c->x2, (float)c->y2, col, 0.0f); break;
        case C_TRIF: C2D_DrawTriangle(c->x0 / 16.0f, c->y0 / 16.0f, col, c->x1 / 16.0f, c->y1 / 16.0f, col, c->x2 / 16.0f, c->y2 / 16.0f, col, 0.0f); break;
        case C_TRIG: C2D_DrawTriangle(c->x0 / 16.0f, c->y0 / 16.0f, col, c->x1 / 16.0f, c->y1 / 16.0f, col32(c->col1), c->x2 / 16.0f, c->y2 / 16.0f, col32(c->col2), 0.0f); break;
        case C_CIRF: C2D_DrawCircleSolid(c->x0 / 16.0f, c->y0 / 16.0f, 0.0f, c->x1 / 16.0f, col); break;
        case C_CIRCLE: C2D_DrawCircleSolid((float)c->x0, (float)c->y0, 0.0f, (float)c->x1, col); break;
        case C_BLIT: {
            const Img *I = &imgs[c->img]; if (!I->sheet) break;
            C2D_Image im = C2D_SpriteSheetGetImage(I->sheet, 0); const Tex3DS_SubTexture *b = im.subtex;
            float fx0 = (float)c->sx / I->w, fx1 = (float)(c->sx + c->sw) / I->w, fy0 = (float)c->sy / I->h, fy1 = (float)(c->sy + c->sh) / I->h;
            float u0 = b->left + (b->right - b->left) * fx0, u1 = b->left + (b->right - b->left) * fx1;
            float v0 = b->top + (b->bottom - b->top) * fy0, v1 = b->top + (b->bottom - b->top) * fy1;
            if (c->flip) { float t = u0; u0 = u1; u1 = t; }
            Tex3DS_SubTexture st = { (u16)c->sw, (u16)c->sh, u0, v0, u1, v1 };
            C2D_Image part = { im.tex, &st }; C2D_DrawParams p = { { (float)c->x0, (float)c->y0, (float)c->x1, (float)c->y1 }, { 0.0f, 0.0f }, 0.0f, 0.0f };
            C2D_ImageTint tint; unsigned r = COL_R(c->col), g = COL_G(c->col), bl = COL_B(c->col), a = COL_A(c->col);
            if (I->text && (r < 250 || g < 250 || bl < 250)) C2D_PlainImageTint(&tint, col, 1.0f);              /* text: solid colour, glyph alpha */
            else if (r >= 250 && g >= 250 && bl >= 250) C2D_AlphaImageTint(&tint, a / 255.0f);
            else C2D_PlainImageTint(&tint, col, 0.55f);                                                       /* sprites: blend toward the tint colour */
            C2D_DrawImage(part, &p, &tint); break; }
        }
    }
}

/* ---- save data ---- */
#define SAVE_PATH "sdmc:/3ds/usw/save.bin"
int plat_pad_count(void) { return 1; }
int plat_save(const void *d, int n) {
    mkdir("sdmc:/3ds", 0777); mkdir("sdmc:/3ds/usw", 0777);
    FILE *f = fopen(SAVE_PATH, "wb"); if (!f) return 0; int ok = fwrite(d, 1, (size_t)n, f) == (size_t)n; fclose(f); return ok;
}
int plat_load(void *d, int n) { FILE *f = fopen(SAVE_PATH, "rb"); if (!f) return 0; int ok = fread(d, 1, (size_t)n, f) == (size_t)n; fclose(f); return ok; }

/* ---- audio (ndsp) ---- */
#define ABUFS 4
#define ASAMPLES 512
static ndspWaveBuf wbuf[ABUFS]; static short *abuf[ABUFS]; static int audio_ok;
static void audio_init(void) {
    if (R_FAILED(ndspInit())) return;                                   /* no dspfirm.cdc: run silently */
    ndspSetOutputMode(NDSP_OUTPUT_STEREO); ndspChnReset(0); ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, (float)SYNTH_RATE); ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
    for (int i = 0; i < ABUFS; i++) {
        abuf[i] = (short *)linearAlloc(ASAMPLES * 4); if (!abuf[i]) return;
        memset(&wbuf[i], 0, sizeof wbuf[i]); wbuf[i].data_vaddr = abuf[i]; wbuf[i].nsamples = ASAMPLES; wbuf[i].status = NDSP_WBUF_DONE;
    }
    audio_ok = 1;
}
static void audio_pump(void) {
    if (!audio_ok) return;
    for (int i = 0; i < ABUFS; i++) if (wbuf[i].status == NDSP_WBUF_DONE) {
        synth_mix(abuf[i], ASAMPLES); DSP_FlushDataCache(abuf[i], ASAMPLES * 4); ndspChnWaveBufAdd(0, &wbuf[i]);
    }
}

/* ---- main ---- */
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    osSetSpeedupEnable(true);                                           /* New 3DS: 804 MHz (ignored on old models) */
    gfxInitDefault(); romfsInit(); C3D_Init(C3D_DEFAULT_CMDBUF_SIZE); C2D_Init(13000); C2D_Prepare();
#ifdef LSW_SS3DS
    /* Anti-aliasing: draw the top screen at 800x480 and let the display transfer average 2x2 pixels down to 400x240.
       This is the one part that has never run on a real console. If the top screen is black or the game crashes at start,
       set SS3DS := 0 in Makefile.3ds and rebuild. */
    C3D_RenderTarget *top = C3D_RenderTargetCreate(240 * 2, 400 * 2, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTargetSetOutput(top, GFX_TOP, GFX_LEFT, GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |
        GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_XY));
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
#else
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT), *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
#endif
    cmds[0] = (Cmd *)malloc(sizeof(Cmd) * MAX_CMDS); cmds[1] = (Cmd *)malloc(sizeof(Cmd) * MAX_CMDS);
    audio_init(); app_init();
    int running = 1; unsigned long long last_ms = osGetTime();
    while (aptMainLoop() && running) {
        { unsigned long long now = osGetTime(); app_report_frame_ms((float)(now - last_ms)); last_ms = now; }
        hidScanInput(); u32 h = hidKeysHeld();
        RawIn pads[MAX_PADS]; memset(pads, 0, sizeof pads);
        if (h & KEY_DUP) pads[0].held |= K_UP; if (h & KEY_DDOWN) pads[0].held |= K_DOWN; if (h & KEY_DLEFT) pads[0].held |= K_LEFT; if (h & KEY_DRIGHT) pads[0].held |= K_RIGHT;
        if (h & KEY_A) pads[0].held |= K_A; if (h & KEY_B) pads[0].held |= K_B; if (h & KEY_X) pads[0].held |= K_X; if (h & KEY_Y) pads[0].held |= K_Y;
        if (h & KEY_L) pads[0].held |= K_L; if (h & KEY_R) pads[0].held |= K_R; if (h & KEY_ZL) pads[0].held |= K_ZL; if (h & KEY_ZR) pads[0].held |= K_ZR;
        if (h & KEY_START) pads[0].held |= K_START; if (h & KEY_SELECT) pads[0].held |= K_SELECT;
        circlePosition cp; hidCircleRead(&cp); pads[0].lx = cp.dx / 156.0f; pads[0].ly = -cp.dy / 156.0f;
        if (pads[0].lx > -0.15f && pads[0].lx < 0.15f) pads[0].lx = 0; if (pads[0].ly > -0.15f && pads[0].ly < 0.15f) pads[0].ly = 0;
        if (h & KEY_TOUCH) { touchPosition tp; hidTouchRead(&tp); pads[0].touch = 1; pads[0].tx = tp.px; pads[0].ty = tp.py; }

        ncmds[0] = ncmds[1] = 0; cur_screen = 0;
        if (!app_frame(pads)) running = 0;
        audio_pump();

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(0, 0, 0, 255)); C2D_SceneBegin(top);
#ifdef LSW_SS3DS
        C2D_SceneSize(400, 240, true);                                  /* keep the game's 400x240 coordinates on the 800x480 target */
#endif
        replay(0);
        C2D_TargetClear(bot, C2D_Color32(0, 0, 0, 255)); C2D_SceneBegin(bot); replay(1);
        C3D_FrameEnd(0);
    }
    for (int i = 0; i < nimg; i++) if (imgs[i].sheet) C2D_SpriteSheetFree(imgs[i].sheet);
    if (audio_ok) { ndspChnReset(0); for (int i = 0; i < ABUFS; i++) linearFree(abuf[i]); ndspExit(); }
    free(cmds[0]); free(cmds[1]); C2D_Fini(); C3D_Fini(); romfsExit(); gfxExit();
    return 0;
}
