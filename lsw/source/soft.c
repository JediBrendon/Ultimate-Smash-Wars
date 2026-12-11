/* Software rasterizer + asset pack reader. Pixels are RGBA bytes everywhere. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "soft.h"

typedef struct { char name[24]; int w, h; unsigned off, size; unsigned char *px; } Img;
#define MAX_IMG 400
static Img imgs[MAX_IMG]; static int nimg;
static unsigned char *pak; static long pak_len;
/* Everything is drawn at SS x the logical size and box-filtered down when the frame is read: this is the anti-aliasing (smooth model and effect edges). */
#ifndef LSW_SS
#define LSW_SS 2
#endif
#define SS LSW_SS
static unsigned char *fbuf[2], *obuf[2]; static int cur;
static const int FWL[2] = { TOP_W, BOT_W }, FHL[2] = { TOP_H, BOT_H };
static const int FW[2] = { TOP_W * LSW_SS, BOT_W * LSW_SS }, FH[2] = { TOP_H * LSW_SS, BOT_H * LSW_SS };

static void ensure_fb(void) { for (int i = 0; i < 2; i++) if (!fbuf[i]) { fbuf[i] = calloc((size_t)FW[i] * FH[i] * 4, 1); obuf[i] = calloc((size_t)FWL[i] * FHL[i] * 4, 1); } }
const unsigned char *soft_framebuffer(int s) {
    ensure_fb(); const unsigned char *f = fbuf[s]; unsigned char *o = obuf[s]; int W = FW[s];
    for (int y = 0; y < FHL[s]; y++) for (int x = 0; x < FWL[s]; x++) { unsigned a[3] = { 0, 0, 0 };
        for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) { const unsigned char *p = f + ((size_t)(y * SS + j) * W + x * SS + i) * 4; a[0] += p[0]; a[1] += p[1]; a[2] += p[2]; }
        unsigned char *q = o + ((size_t)y * FWL[s] + x) * 4; q[0] = (unsigned char)((a[0] + SS * SS / 2) / (SS * SS)); q[1] = (unsigned char)((a[1] + SS * SS / 2) / (SS * SS)); q[2] = (unsigned char)((a[2] + SS * SS / 2) / (SS * SS)); q[3] = 255; }
    return o; }
int soft_fb_width(int s) { return FWL[s]; }
int soft_fb_height(int s) { return FHL[s]; }

int soft_load_pak(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    fseek(f, 0, SEEK_END); pak_len = ftell(f); fseek(f, 0, SEEK_SET);
    pak = malloc((size_t)pak_len); if (!pak || fread(pak, 1, (size_t)pak_len, f) != (size_t)pak_len) { fclose(f); return 0; }
    fclose(f);
    if (memcmp(pak, "LSWP", 4)) return 0;
    unsigned n; memcpy(&n, pak + 4, 4); if (n > MAX_IMG) n = MAX_IMG;
    for (unsigned i = 0; i < n; i++) {
        const unsigned char *e = pak + 8 + i * 40; Img *im = &imgs[i];
        memcpy(im->name, e, 24); unsigned short w, h; memcpy(&w, e + 24, 2); memcpy(&h, e + 26, 2);
        im->w = w; im->h = h; memcpy(&im->off, e + 28, 4); memcpy(&im->size, e + 32, 4); im->px = NULL;
    }
    nimg = (int)n; return nimg;
}

static void rle_decode(Img *im) {
    size_t npx = (size_t)im->w * im->h; unsigned char *out = malloc(npx * 4), *o = out;
    const unsigned char *p = pak + im->off, *end = p + im->size; size_t left = npx;
    while (p < end && left) {
        unsigned c = *p++;
        if (c & 0x80) { size_t n = (c & 0x7F) + 1; if (n > left) n = left; for (size_t k = 0; k < n; k++) { memcpy(o, p, 4); o += 4; } p += 4; left -= n; }
        else { size_t n = c + 1; if (n > left) n = left; memcpy(o, p, n * 4); o += n * 4; p += n * 4; left -= n; }
    }
    if (left) memset(o, 0, left * 4);
    im->px = out;
}

int gfx_image(const char *name) {
    for (int i = 0; i < nimg; i++) if (!strcmp(imgs[i].name, name)) { if (!imgs[i].px) rle_decode(&imgs[i]); return i; }
    return -1;
}
void gfx_unload_prefix(const char *prefix) {
    size_t n = strlen(prefix);
    for (int i = 0; i < nimg; i++) if (imgs[i].px && !strncmp(imgs[i].name, prefix, n)) { free(imgs[i].px); imgs[i].px = NULL; }
}
void soft_shutdown(void) { for (int i = 0; i < nimg; i++) free(imgs[i].px); free(pak); free(fbuf[0]); free(fbuf[1]); free(obuf[0]); free(obuf[1]); }

void gfx_target(int s) { cur = s; ensure_fb(); }
void gfx_clear(u32 c) {
    unsigned char *p = fbuf[cur]; int n = FW[cur] * FH[cur];
    for (int i = 0; i < n; i++, p += 4) { p[0] = COL_R(c); p[1] = COL_G(c); p[2] = COL_B(c); p[3] = 255; }
}
static inline void put(int x, int y, unsigned r, unsigned g, unsigned b, unsigned a) {
    if ((unsigned)x >= (unsigned)FW[cur] || (unsigned)y >= (unsigned)FH[cur] || !a) return;
    unsigned char *p = fbuf[cur] + ((size_t)y * FW[cur] + x) * 4;
    if (a >= 255) { p[0] = r; p[1] = g; p[2] = b; return; }
    p[0] = (unsigned char)((r * a + p[0] * (255 - a) + 127) / 255);
    p[1] = (unsigned char)((g * a + p[1] * (255 - a) + 127) / 255);
    p[2] = (unsigned char)((b * a + p[2] * (255 - a) + 127) / 255);
}
void gfx_rect(int x, int y, int w, int h, u32 c) {
    x *= SS; y *= SS; w *= SS; h *= SS;
    int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > FW[cur]) x1 = FW[cur]; if (y1 > FH[cur]) y1 = FH[cur];
    for (int j = y; j < y1; j++) for (int i = x; i < x1; i++) put(i, j, COL_R(c), COL_G(c), COL_B(c), COL_A(c));
}
static void line1(int x0, int y0, int x1, int y1, u32 c) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (int guard = 0; guard < 4000; guard++) {
        put(x0, y0, COL_R(c), COL_G(c), COL_B(c), COL_A(c));
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
void gfx_line(int x0, int y0, int x1, int y1, u32 c) { x0 *= SS; y0 *= SS; x1 *= SS; y1 *= SS; for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) line1(x0 + i, y0 + j, x1 + i, y1 + j, c); }
void gfx_tri(int x0, int y0, int x1, int y1, int x2, int y2, u32 c) {
    x0 *= SS; y0 *= SS; x1 *= SS; y1 *= SS; x2 *= SS; y2 *= SS;
    int minx = x0 < x1 ? (x0 < x2 ? x0 : x2) : (x1 < x2 ? x1 : x2), maxx = x0 > x1 ? (x0 > x2 ? x0 : x2) : (x1 > x2 ? x1 : x2);
    int miny = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2), maxy = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);
    if (minx < 0) minx = 0; if (miny < 0) miny = 0; if (maxx >= FW[cur]) maxx = FW[cur] - 1; if (maxy >= FH[cur]) maxy = FH[cur] - 1;
    long area = (long)(x1 - x0) * (y2 - y0) - (long)(x2 - x0) * (y1 - y0); if (!area) return;
    for (int y = miny; y <= maxy; y++) for (int x = minx; x <= maxx; x++) {
        long w0 = (long)(x1 - x) * (y2 - y) - (long)(x2 - x) * (y1 - y), w1 = (long)(x2 - x) * (y0 - y) - (long)(x0 - x) * (y2 - y), w2 = (long)(x0 - x) * (y1 - y) - (long)(x1 - x) * (y0 - y);
        if (area > 0 ? (w0 >= 0 && w1 >= 0 && w2 >= 0) : (w0 <= 0 && w1 <= 0 && w2 <= 0)) put(x, y, COL_R(c), COL_G(c), COL_B(c), COL_A(c));
    }
}
void gfx_circle(int cx, int cy, int r, u32 c) {
    cx *= SS; cy *= SS; r *= SS;
    for (int j = -r; j <= r; j++) { int w = (int)sqrtf((float)(r * r - j * j) + 0.5f); for (int i = -w; i <= w; i++) put(cx + i, cy + j, COL_R(c), COL_G(c), COL_B(c), COL_A(c)); }
}

void gfx_trif(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) {
    x0 *= SS; y0 *= SS; x1 *= SS; y1 *= SS; x2 *= SS; y2 *= SS;
    float minx = fminf(x0, fminf(x1, x2)), maxx = fmaxf(x0, fmaxf(x1, x2)), miny = fminf(y0, fminf(y1, y2)), maxy = fmaxf(y0, fmaxf(y1, y2));
    int ix0 = (int)floorf(minx), ix1 = (int)ceilf(maxx), iy0 = (int)floorf(miny), iy1 = (int)ceilf(maxy);
    if (ix0 < 0) ix0 = 0; if (iy0 < 0) iy0 = 0; if (ix1 >= FW[cur]) ix1 = FW[cur] - 1; if (iy1 >= FH[cur]) iy1 = FH[cur] - 1;
    float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0); if (fabsf(area) < 1e-6f) return;
    float inv = 1.0f / area;
    for (int y = iy0; y <= iy1; y++) for (int x = ix0; x <= ix1; x++) {
        float px = x + 0.5f, py = y + 0.5f;
        float w0 = ((x1 - px) * (y2 - py) - (x2 - px) * (y1 - py)) * inv, w1 = ((x2 - px) * (y0 - py) - (x0 - px) * (y2 - py)) * inv, w2 = 1.0f - w0 - w1;
        if (w0 >= 0 && w1 >= 0 && w2 >= 0) put(x, y, COL_R(c), COL_G(c), COL_B(c), COL_A(c));
    }
}
void gfx_trig(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2) {
    x0 *= SS; y0 *= SS; x1 *= SS; y1 *= SS; x2 *= SS; y2 *= SS;
    float minx = fminf(x0, fminf(x1, x2)), maxx = fmaxf(x0, fmaxf(x1, x2)), miny = fminf(y0, fminf(y1, y2)), maxy = fmaxf(y0, fmaxf(y1, y2));
    int ix0 = (int)floorf(minx), ix1 = (int)ceilf(maxx), iy0 = (int)floorf(miny), iy1 = (int)ceilf(maxy);
    if (ix0 < 0) ix0 = 0; if (iy0 < 0) iy0 = 0; if (ix1 >= FW[cur]) ix1 = FW[cur] - 1; if (iy1 >= FH[cur]) iy1 = FH[cur] - 1;
    float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0); if (fabsf(area) < 1e-6f) return;
    float inv = 1.0f / area;
    for (int y = iy0; y <= iy1; y++) for (int x = ix0; x <= ix1; x++) {
        float px = x + 0.5f, py = y + 0.5f;
        float w0 = ((x1 - px) * (y2 - py) - (x2 - px) * (y1 - py)) * inv, w1 = ((x2 - px) * (y0 - py) - (x0 - px) * (y2 - py)) * inv, w2 = 1.0f - w0 - w1;
        if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
            float r = w0 * COL_R(c0) + w1 * COL_R(c1) + w2 * COL_R(c2), g = w0 * COL_G(c0) + w1 * COL_G(c1) + w2 * COL_G(c2), b = w0 * COL_B(c0) + w1 * COL_B(c1) + w2 * COL_B(c2), a = w0 * COL_A(c0) + w1 * COL_A(c1) + w2 * COL_A(c2);
            put(x, y, (unsigned)(r + 0.5f), (unsigned)(g + 0.5f), (unsigned)(b + 0.5f), (unsigned)(a + 0.5f));
        }
    }
}
void gfx_circlef(float cx, float cy, float r, u32 c) {
    cx *= SS; cy *= SS; r *= SS;
    int y0 = (int)floorf(cy - r), y1 = (int)ceilf(cy + r), x0 = (int)floorf(cx - r), x1 = (int)ceilf(cx + r); float r2 = r * r;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float dx = x + 0.5f - cx, dy = y + 0.5f - cy; if (dx * dx + dy * dy <= r2) put(x, y, COL_R(c), COL_G(c), COL_B(c), COL_A(c)); }
}

/* bilinear tap, accumulating premultiplied colour (weight w) */
static void tap(const Img *im, int sx, int sy, int sw, int sh, float u, float v, float w, float *pr, float *pg, float *pb, float *pa) {
    int u0 = (int)floorf(u), v0 = (int)floorf(v); float fu = u - u0, fv = v - v0;
    int ua = u0 < 0 ? 0 : (u0 >= sw ? sw - 1 : u0), ub = u0 + 1 < 0 ? 0 : (u0 + 1 >= sw ? sw - 1 : u0 + 1);
    int va = v0 < 0 ? 0 : (v0 >= sh ? sh - 1 : v0), vb = v0 + 1 < 0 ? 0 : (v0 + 1 >= sh ? sh - 1 : v0 + 1);
    const unsigned char *q[4] = { im->px + ((size_t)(sy + va) * im->w + sx + ua) * 4, im->px + ((size_t)(sy + va) * im->w + sx + ub) * 4,
                                  im->px + ((size_t)(sy + vb) * im->w + sx + ua) * 4, im->px + ((size_t)(sy + vb) * im->w + sx + ub) * 4 };
    float wt[4] = { (1 - fu) * (1 - fv), fu * (1 - fv), (1 - fu) * fv, fu * fv };
    for (int k = 0; k < 4; k++) { float al = q[k][3] / 255.0f * wt[k] * w; *pa += al; *pr += q[k][0] * al; *pg += q[k][1] * al; *pb += q[k][2] * al; }
}

void gfx_blit(int img, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, int flip, u32 tint) {
    if (img < 0 || img >= nimg || !imgs[img].px || dw <= 0 || dh <= 0) return;
    dx *= SS; dy *= SS; dw *= SS; dh *= SS;
    const Img *im = &imgs[img]; if (sx < 0 || sy < 0 || sx + sw > im->w || sy + sh > im->h) return;
    unsigned tr = COL_R(tint), tg = COL_G(tint), tb = COL_B(tint), ta = COL_A(tint);
    int y0 = dy < 0 ? -dy : 0, y1 = dy + dh > FH[cur] ? FH[cur] - dy : dh, x0 = dx < 0 ? -dx : 0, x1 = dx + dw > FW[cur] ? FW[cur] - dx : dw;
    int nearest = (dw == sw && dh == sh) || (flip & BLIT_NEAREST); flip &= BLIT_FLIP;
    float rx = (float)sw / dw, ry = (float)sh / dh; int multi = rx > 1.4f || ry > 1.4f;      /* shrinking a lot: take 4 taps so thin lines stay smooth */
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) {
        int ii = flip ? dw - 1 - i : i;
        unsigned r, g, b, a;
        if (nearest) {
            int si = dw == sw ? ii : ii * sw / dw, sj = dh == sh ? j : j * sh / dh;
            const unsigned char *p = im->px + ((size_t)(sy + sj) * im->w + sx + si) * 4; a = p[3]; if (!a) continue; r = p[0]; g = p[1]; b = p[2];
        } else {                                              /* bilinear, premultiplied, clamped to the sub-rectangle */
            float u = (ii + 0.5f) * rx - 0.5f, v = (j + 0.5f) * ry - 0.5f, pr = 0, pg = 0, pb = 0, pa = 0;
            if (multi) { for (int k = 0; k < 4; k++) tap(im, sx, sy, sw, sh, u + ((k & 1) - 0.5f) * rx * 0.5f, v + ((k >> 1) - 0.5f) * ry * 0.5f, 0.25f, &pr, &pg, &pb, &pa); }
            else tap(im, sx, sy, sw, sh, u, v, 1.0f, &pr, &pg, &pb, &pa);
            if (pa < 0.02f) continue; a = (unsigned)(pa * 255.0f + 0.5f); r = (unsigned)(pr / pa); g = (unsigned)(pg / pa); b = (unsigned)(pb / pa);
        }
        r = r * tr / 255; g = g * tg / 255; b = b * tb / 255; a = a * ta / 255;
        put(dx + i, dy + j, r, g, b, a);
    }
}
