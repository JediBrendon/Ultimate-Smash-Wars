/* Small UI toolkit: bitmap-font text, panels, bars, buttons, portraits, backgrounds. */
#include "app.h"

int ui_img_font = -1, ui_img_logo = -1, ui_img_port = -1, ui_img_title = -1;

void ui_init(void) {
    ui_img_font = gfx_image("font"); ui_img_logo = gfx_image("logo"); ui_img_port = gfx_image("portraits"); ui_img_title = gfx_image("title_bg");
}

int ui_text_w(const char *s, int scale) { return (int)strlen(s) * GLYPH_W * scale; }

void ui_text_plain(int x, int y, const char *s, u32 col, int scale) {
    for (; *s; s++, x += GLYPH_W * scale) {
        int c = (unsigned char)*s - 32; if (c <= 0 || c > 94) continue;
        gfx_blit(ui_img_font, (c % 16) * GLYPH_W * GLYPH_SRC, (c / 16) * GLYPH_H * GLYPH_SRC, GLYPH_W * GLYPH_SRC, GLYPH_H * GLYPH_SRC, x, y, GLYPH_W * scale, GLYPH_H * scale, 0, col);
    }
}
void ui_text(int x, int y, const char *s, u32 col, int scale) {
    ui_text_plain(x + scale, y + scale, s, RGBA(0, 0, 0, (COL_A(col) * 190) / 255), scale);
    ui_text_plain(x, y, s, col, scale);
}
void ui_text_c(int cx, int y, const char *s, u32 col, int scale) { ui_text(cx - ui_text_w(s, scale) / 2, y, s, col, scale); }
void ui_text_r(int rx, int y, const char *s, u32 col, int scale) { ui_text(rx - ui_text_w(s, scale), y, s, col, scale); }

int ui_wrap(int x, int y, int w, const char *s, u32 col) {
    int maxc = w / GLYPH_W; char line[96]; int n = 0;
    while (*s) {
        const char *e = s; int last_space = -1, len = 0;
        while (e[len] && e[len] != '\n' && len < maxc) { if (e[len] == ' ') last_space = len; len++; }
        if (e[len] && e[len] != '\n' && last_space > 0) len = last_space;
        n = len < 95 ? len : 95; memcpy(line, s, (size_t)n); line[n] = 0;
        ui_text(x, y, line, col, 1); y += GLYPH_H + 2;
        s += len; if (*s == ' ' || *s == '\n') s++;
    }
    return y;
}

static int g_ui_t;                                                     /* frame counter, updated by ui_stars, drives the glints and the pulse */
static u32 mulc(u32 c, int num, int den) { return RGBA(COL_R(c) * num / den > 255 ? 255 : COL_R(c) * num / den, COL_G(c) * num / den > 255 ? 255 : COL_G(c) * num / den, COL_B(c) * num / den > 255 ? 255 : COL_B(c) * num / den, COL_A(c)); }
/* a rectangle with its four corners cut off at 45 degrees, the angular console look of Star Wars interfaces */
static void cham_fill(int x, int y, int w, int h, int c, u32 col) {
    if (c * 2 > h) c = h / 2; if (c * 2 > w) c = w / 2;
    gfx_rect(x + c, y, w - 2 * c, h, col); gfx_rect(x, y + c, c, h - 2 * c, col); gfx_rect(x + w - c, y + c, c, h - 2 * c, col);
    gfx_tri(x, y + c, x + c, y, x + c, y + c, col); gfx_tri(x + w, y + c, x + w - c, y, x + w - c, y + c, col);
    gfx_tri(x, y + h - c, x + c, y + h, x + c, y + h - c, col); gfx_tri(x + w, y + h - c, x + w - c, y + h, x + w - c, y + h - c, col);
}
static void cham_line(int x, int y, int w, int h, int c, u32 col) {
    if (c * 2 > h) c = h / 2; if (c * 2 > w) c = w / 2;
    gfx_rect(x + c, y, w - 2 * c, 1, col); gfx_rect(x + c, y + h - 1, w - 2 * c, 1, col); gfx_rect(x, y + c, 1, h - 2 * c, col); gfx_rect(x + w - 1, y + c, 1, h - 2 * c, col);
    gfx_line(x, y + c, x + c, y, col); gfx_line(x + w - 1, y + c, x + w - 1 - c, y, col); gfx_line(x, y + h - 1 - c, x + c, y + h - 1, col); gfx_line(x + w - 1, y + h - 1 - c, x + w - 1 - c, y + h - 1, col);
}
void ui_panel(int x, int y, int w, int h, u32 fill, u32 border) {
    int c = h >= 40 ? 5 : (h >= 20 ? 3 : 2);
    cham_fill(x, y, w, h, c, fill);
    if (h >= 24) { gfx_rect(x + c, y + 1, w - 2 * c, h / 3, RGBA(120, 170, 255, 14)); for (int yy = y + 3; yy < y + h - 2; yy += 3) gfx_rect(x + 2, yy, w - 4, 1, RGBA(0, 0, 0, 34)); }   /* faint holo sheen and scanlines */
    cham_line(x, y, w, h, c, border);
    u32 acc = RGBA(120, 200, 255, 200);                                                                  /* bright corner ticks */
    gfx_rect(x + c + 1, y, 5, 1, acc); gfx_rect(x + w - c - 6, y + h - 1, 5, 1, acc);
}
void ui_bar(int x, int y, int w, int h, float frac, u32 col) {
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    gfx_rect(x, y, w, h, RGBA(6, 10, 22, 230));
    int fw = (int)((w - 2) * frac + 0.5f); if (fw > 0) { gfx_rect(x + 1, y + 1, fw, h - 2, mulc(col, 70, 100)); gfx_rect(x + 1, y + 1, fw, (h - 2 + 1) / 2, col); }
    if (h > 4) for (int sx = x + 5; sx < x + w - 2; sx += 6) gfx_rect(sx, y + 1, 1, h - 2, RGBA(6, 10, 22, 150));       /* segment ticks */
    if (fw > 0 && h > 4) gfx_rect(x + 1, y + 1, fw, 1, RGBA(255, 255, 255, 90));
    gfx_rect(x, y, w, 1, RGBA(150, 190, 255, 90)); gfx_rect(x, y + h - 1, w, 1, RGBA(0, 0, 0, 150)); gfx_rect(x, y, 1, h, RGBA(150, 190, 255, 70)); gfx_rect(x + w - 1, y, 1, h, RGBA(150, 190, 255, 70));
}
void ui_button(int x, int y, int w, int h, const char *label, int selected) {
    int c = h >= 26 ? 5 : 3;
    int pulse = selected ? 20 + (int)(18.0f * (1.0f + sinf(g_ui_t * 0.12f))) : 0;
    u32 fill = selected ? RGBA(96 + pulse, 68 + pulse / 2, 14, 245) : RGBA(14, 24, 52, 225);
    u32 border = selected ? RGB(255, 214, 64) : RGBA(86, 130, 205, 255);
    cham_fill(x, y, w, h, c, fill);
    gfx_rect(x + c, y + 1, w - 2 * c, h / 2, selected ? RGBA(255, 226, 120, 40) : RGBA(120, 170, 255, 14));          /* top sheen */
    cham_line(x, y, w, h, c, border);
    if (selected) {                                                                                                  /* gold glow, chevrons and a bright sweep */
        cham_line(x - 1, y - 1, w + 2, h + 2, c + 1, RGBA(255, 214, 64, 70));
        int sw = (g_ui_t * 3) % (w + 40) - 20; if (sw > 2 && sw < w - 8) gfx_rect(x + sw, y + 2, 3, h - 4, RGBA(255, 244, 190, 70));
        int cy = y + h / 2, ch = h >= 26 ? 5 : 3; gfx_tri(x - 10, cy - ch, x - 10, cy + ch, x - 4, cy, RGB(255, 214, 64)); gfx_tri(x + w + 10, cy - ch, x + w + 10, cy + ch, x + w + 4, cy, RGB(255, 214, 64));
    } else { gfx_rect(x + c + 2, y + h - 2, 6, 1, RGBA(120, 200, 255, 200)); gfx_rect(x + w - c - 8, y + 1, 6, 1, RGBA(120, 200, 255, 200)); }
    int sc = (h >= 26 && ui_text_w(label, 2) <= w - 8) ? 2 : 1;
    ui_text_c(x + w / 2, y + (h - GLYPH_H * sc) / 2, label, selected ? RGB(255, 236, 150) : RGB(226, 236, 255), sc);
}
int ui_hit(const Nav *n, int x, int y, int w, int h) { return n->tap && n->tx >= x && n->tx < x + w && n->ty >= y && n->ty < y + h; }

void ui_portrait(int preset, int x, int y, int size) {
    gfx_blit(ui_img_port, (preset % 8) * PORTRAIT_SRC, (preset / 8) * PORTRAIT_SRC, PORTRAIT_SRC, PORTRAIT_SRC, x, y, size, size, 0, WHITE);
}
void ui_logo(int cx, int y, int w) { gfx_blit(ui_img_logo, 0, 0, 512, 150, cx - w / 2, y, w, w * 150 / 512, 0, WHITE); }

void ui_bg(int idx, int dim) {
    char nm[16]; int img = ui_img_title; if (idx >= 0) { snprintf(nm, sizeof nm, "bg%d", idx); img = gfx_image(nm); }
    gfx_blit(img, 0, 0, 400, 240, 0, 0, 400, 240, 0, WHITE);
    if (dim > 0) gfx_rect(0, 0, 400, 240, RGBA(0, 0, 10, dim));
    for (int i = 0; i < 7; i++) {                                                                                       /* cinematic vignette */
        int a = (7 - i) * (7 - i) * 2; gfx_rect(0, i * 3, 400, 3, RGBA(0, 0, 8, a)); gfx_rect(0, 240 - (i + 1) * 3, 400, 3, RGBA(0, 0, 8, a));
        gfx_rect(i * 3, 0, 3, 240, RGBA(0, 0, 8, a / 2)); gfx_rect(400 - (i + 1) * 3, 0, 3, 240, RGBA(0, 0, 8, a / 2));
    }
}
void ui_fade_overlay(int a) { if (a > 0) gfx_rect(0, 0, 400, 240, RGBA(0, 0, 0, a > 255 ? 255 : a)); }

void ui_stars(int w, int h, int t) {
    g_ui_t = t; unsigned s = 2463534242u;
    for (int i = 0; i < 70; i++) {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5; int x = (int)(s % (unsigned)w); s ^= s << 13; s ^= s >> 17; s ^= s << 5; int y = (int)(s % (unsigned)h);
        int layer = i % 3; int drift = (t * (layer + 1)) / 14; x = ((x - drift) % w + w) % w;                          /* three parallax layers drifting past */
        int tw = (t / 6 + i * 7) % 24; int a = tw < 12 ? 80 + tw * 14 : 80 + (24 - tw) * 14;
        gfx_rect(x, y, (layer == 2) ? 2 : 1, (layer == 2) ? 2 : 1, RGBA(200, 215, 255, a));
    }
    int ph = t % 300; if (ph < 14) {                                                                                      /* a shooting star every few seconds */
        int sx = 60 + (t / 300 * 97) % (w - 120), sy = 8 + (t / 300 * 53) % (h / 3); int len = ph * 7;
        for (int k = 0; k < len; k += 2) gfx_rect(sx - k, sy + k / 4, 2, 1, RGBA(210, 230, 255, 200 - k * 2 > 0 ? 200 - k * 2 : 0));
    }
}
