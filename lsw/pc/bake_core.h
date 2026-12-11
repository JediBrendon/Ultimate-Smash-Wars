/* bake_core.h - a small offline 3D renderer used to bake the arena backdrops (pc/bake_bg.c). Perspective camera, z-buffer, Gouraud
   lighting, distance fog, emissive surfaces and additive glow. Everything is drawn at 3x resolution and filtered down to 400x240, so the
   backdrops come out smooth and anti-aliased. World space: x right, y up, z away from the camera. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define BW 1200
#define BH 720
typedef struct { float x, y, z; } V3;
typedef struct { float r, g, b; } C3;
static float *FB, *ZB;                                   /* FB: rgb float, ZB: 1/z (bigger = closer) */
static struct { V3 p; float yaw, pitch, f, cx, cy; } cam;
static V3 LD = { 0.4f, 0.8f, -0.45f }; static C3 LC = { 1, 0.95f, 0.85f }, AMB = { 0.35f, 0.38f, 0.45f }, FOGC = { 0.6f, 0.65f, 0.75f }; static float FOGK = 0.004f;
static V3 v3(float x, float y, float z) { V3 v = { x, y, z }; return v; }
static C3 c3(float r, float g, float b) { C3 c = { r, g, b }; return c; }
static C3 hex(unsigned h) { return c3(((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f); }
static C3 cmul(C3 a, float s) { return c3(a.r * s, a.g * s, a.b * s); }
static C3 cadd(C3 a, C3 b) { return c3(a.r + b.r, a.g + b.g, a.b + b.b); }
static C3 cmix(C3 a, C3 b, float t) { return c3(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
static V3 vadd(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static V3 vsub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static V3 vmul(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 vcross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static V3 vnorm(V3 a) { float l = sqrtf(vdot(a, a)); return l > 1e-8f ? vmul(a, 1.0f / l) : v3(0, 1, 0); }
static unsigned rs = 12345; static float rnd(void) { rs = rs * 1664525u + 1013904223u; return (rs >> 8) / 16777216.0f; }
static float hash2(int a, int b) { unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
static float vnoise(float x, float z) { int ix = (int)floorf(x), iz = (int)floorf(z); float fx = x - ix, fz = z - iz; fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz);
    float a = hash2(ix, iz), b = hash2(ix + 1, iz), c = hash2(ix, iz + 1), d = hash2(ix + 1, iz + 1); return (a + (b - a) * fx) * (1 - fz) + (c + (d - c) * fx) * fz; }
static float fbm(float x, float z, int o) { float s = 0, a = 0.5f; for (int i = 0; i < o; i++) { s += a * vnoise(x, z); x *= 2.03f; z *= 2.03f; a *= 0.5f; } return s; }

static void cam_set(V3 p, float yaw, float pitch, float f) { cam.p = p; cam.yaw = yaw; cam.pitch = pitch; cam.f = f; cam.cx = BW * 0.5f; cam.cy = BH * 0.5f; }
static int proj(V3 w, float *sx, float *sy, float *z) {
    V3 d = vsub(w, cam.p); float cy = cosf(cam.yaw), sy_ = sinf(cam.yaw), cp = cosf(cam.pitch), sp = sinf(cam.pitch);
    float x1 = d.x * cy - d.z * sy_, z1 = d.x * sy_ + d.z * cy, y1 = d.y; float y2 = y1 * cp - z1 * sp, z2 = y1 * sp + z1 * cp;
    if (z2 < 0.05f) return 0; *sx = cam.cx + cam.f * x1 / z2; *sy = cam.cy - cam.f * y2 / z2; *z = z2; return 1;
}
static void bake_init(void) { FB = calloc((size_t)BW * BH * 3, sizeof(float)); ZB = calloc((size_t)BW * BH, sizeof(float)); }
static void bake_clear(void) { memset(ZB, 0, (size_t)BW * BH * sizeof(float)); }
static void put(int x, int y, C3 c) { float *p = FB + ((size_t)y * BW + x) * 3; p[0] = c.r; p[1] = c.g; p[2] = c.b; }
static void sky(C3 top, C3 mid, C3 bot, float horizon_frac, float curve) {                   /* vertical gradient: top -> mid at the horizon -> bot below */
    for (int y = 0; y < BH; y++) { float t = y / (float)BH; C3 c; if (t < horizon_frac) { float u = powf(t / horizon_frac, curve); c = cmix(top, mid, u); } else c = cmix(mid, bot, (t - horizon_frac) / (1 - horizon_frac)); for (int x = 0; x < BW; x++) put(x, y, c); }
}
static C3 fogged(C3 c, float z) { float f = 1.0f - expf(-FOGK * z); return cmix(c, FOGC, f > 1 ? 1 : f); }
static void raster(const float *X, const float *Y, const float *Z, const C3 *C) {
    float minx = fminf(X[0], fminf(X[1], X[2])), maxx = fmaxf(X[0], fmaxf(X[1], X[2])), miny = fminf(Y[0], fminf(Y[1], Y[2])), maxy = fmaxf(Y[0], fmaxf(Y[1], Y[2]));
    int x0 = (int)fmaxf(0, floorf(minx)), x1 = (int)fminf(BW - 1, ceilf(maxx)), y0 = (int)fmaxf(0, floorf(miny)), y1 = (int)fminf(BH - 1, ceilf(maxy)); if (x0 > x1 || y0 > y1) return;
    float area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]); if (fabsf(area) < 1e-4f) return; float ia = 1.0f / area; float iz[3] = { 1 / Z[0], 1 / Z[1], 1 / Z[2] };
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float px = x + 0.5f, py = y + 0.5f;
        float w0 = ((X[1] - px) * (Y[2] - py) - (X[2] - px) * (Y[1] - py)) * ia, w1 = ((X[2] - px) * (Y[0] - py) - (X[0] - px) * (Y[2] - py)) * ia, w2 = 1 - w0 - w1;
        if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f) continue;
        float izp = w0 * iz[0] + w1 * iz[1] + w2 * iz[2]; size_t o = (size_t)y * BW + x; if (izp <= ZB[o]) continue; ZB[o] = izp;
        float k0 = w0 * iz[0] / izp, k1 = w1 * iz[1] / izp, k2 = w2 * iz[2] / izp; float *p = FB + o * 3;
        p[0] = C[0].r * k0 + C[1].r * k1 + C[2].r * k2; p[1] = C[0].g * k0 + C[1].g * k1 + C[2].g * k2; p[2] = C[0].b * k0 + C[1].b * k1 + C[2].b * k2;
    }
}
/* light and fog one vertex, then draw: col = base colour, em = emissive colour added after lighting (not fogged as hard) */
static C3 shade_v(V3 p, V3 n, C3 col, C3 em) {
    float d = fmaxf(0, vdot(n, vnorm(LD))); C3 l = c3(AMB.r + LC.r * d, AMB.g + LC.g * d, AMB.b + LC.b * d); C3 c = c3(col.r * l.r, col.g * l.g, col.b * l.b);
    float sx, sy, z; V3 dd = vsub(p, cam.p); z = sqrtf(vdot(dd, dd)); (void)sx; (void)sy; c = fogged(c, z); return cadd(c, cmul(em, 1.0f - 0.5f * (1.0f - expf(-FOGK * z)))); }
static void tri(V3 a, V3 b, V3 c, V3 na, V3 nb, V3 nc, C3 ca, C3 cb, C3 cc, C3 ea, C3 eb, C3 ec) {
    V3 P[3] = { a, b, c }; float X[3], Y[3], Z[3]; for (int i = 0; i < 3; i++) if (!proj(P[i], &X[i], &Y[i], &Z[i])) return;
    C3 C[3] = { shade_v(a, na, ca, ea), shade_v(b, nb, cb, eb), shade_v(c, nc, cc, ec) }; raster(X, Y, Z, C);
}
static void tri1(V3 a, V3 b, V3 c, C3 col, C3 em) { V3 n = vnorm(vcross(vsub(b, a), vsub(c, a))); if (vdot(n, vsub(cam.p, a)) < 0) n = vmul(n, -1); tri(a, b, c, n, n, n, col, col, col, em, em, em); }
static void quad(V3 a, V3 b, V3 c, V3 d, C3 col, C3 em) { tri1(a, b, c, col, em); tri1(a, c, d, col, em); }
static void quadg(V3 a, V3 b, V3 c, V3 d, C3 ca, C3 cb, C3 cc, C3 cd, C3 em) {                       /* quad with a colour per corner (vertical gradients, glows) */
    V3 n = vnorm(vcross(vsub(b, a), vsub(c, a))); if (vdot(n, vsub(cam.p, a)) < 0) n = vmul(n, -1); tri(a, b, c, n, n, n, ca, cb, cc, em, em, em); tri(a, c, d, n, n, n, ca, cc, cd, em, em, em); }
/* box with a darker base (grime / ambient occlusion) */
static void box(V3 c, V3 s, C3 col, C3 em, float grime) {
    V3 h = vmul(s, 0.5f); V3 q[8]; for (int i = 0; i < 8; i++) q[i] = v3(c.x + ((i & 1) ? h.x : -h.x), c.y + ((i & 2) ? h.y : -h.y), c.z + ((i & 4) ? h.z : -h.z));
    static const int F[6][4] = { { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 6, 7, 3 }, { 0, 1, 5, 4 }, { 4, 5, 7, 6 }, { 0, 2, 3, 1 } };
    for (int f = 0; f < 6; f++) { int a = F[f][0], b = F[f][1], cc = F[f][2], d = F[f][3]; C3 ca = (q[a].y < c.y) ? cmul(col, 1 - grime) : col, cb = (q[b].y < c.y) ? cmul(col, 1 - grime) : col, cc_ = (q[cc].y < c.y) ? cmul(col, 1 - grime) : col, cd = (q[d].y < c.y) ? cmul(col, 1 - grime) : col;
        quadg(q[a], q[b], q[cc], q[d], ca, cb, cc_, cd, em); }
}
static void cyl(V3 base, float r0, float r1, float h, int n, C3 col, C3 em, float grime, int cap) {            /* vertical cylinder / cone frustum, smooth shaded */
    for (int i = 0; i < n; i++) { float a0 = 6.2831853f * i / n, a1 = 6.2831853f * (i + 1) / n; V3 n0 = v3(cosf(a0), 0, sinf(a0)), n1 = v3(cosf(a1), 0, sinf(a1));
        V3 b0 = vadd(base, v3(n0.x * r0, 0, n0.z * r0)), b1 = vadd(base, v3(n1.x * r0, 0, n1.z * r0)), t0 = vadd(base, v3(n0.x * r1, h, n0.z * r1)), t1 = vadd(base, v3(n1.x * r1, h, n1.z * r1));
        C3 cb = cmul(col, 1 - grime); tri(b0, b1, t1, n0, n1, n1, cb, cb, col, em, em, em); tri(b0, t1, t0, n0, n1, n0, cb, col, col, em, em, em);
        if (cap) { V3 tc = vadd(base, v3(0, h, 0)); tri(tc, t0, t1, v3(0, 1, 0), v3(0, 1, 0), v3(0, 1, 0), col, col, col, em, em, em); } }
}
static void sphere(V3 c, V3 r, int nlat, int nlon, C3 col, C3 em, int upper_only) {
    for (int i = 0; i < nlat; i++) { float p0 = (upper_only ? 0 : -1.5707963f) + (upper_only ? 1.5707963f : 3.1415926f) * i / nlat, p1 = (upper_only ? 0 : -1.5707963f) + (upper_only ? 1.5707963f : 3.1415926f) * (i + 1) / nlat;
        for (int j = 0; j < nlon; j++) { float a0 = 6.2831853f * j / nlon, a1 = 6.2831853f * (j + 1) / nlon;
            V3 n00 = v3(cosf(p0) * cosf(a0), sinf(p0), cosf(p0) * sinf(a0)), n01 = v3(cosf(p0) * cosf(a1), sinf(p0), cosf(p0) * sinf(a1)), n10 = v3(cosf(p1) * cosf(a0), sinf(p1), cosf(p1) * sinf(a0)), n11 = v3(cosf(p1) * cosf(a1), sinf(p1), cosf(p1) * sinf(a1));
            V3 P00 = vadd(c, v3(n00.x * r.x, n00.y * r.y, n00.z * r.z)), P01 = vadd(c, v3(n01.x * r.x, n01.y * r.y, n01.z * r.z)), P10 = vadd(c, v3(n10.x * r.x, n10.y * r.y, n10.z * r.z)), P11 = vadd(c, v3(n11.x * r.x, n11.y * r.y, n11.z * r.z));
            tri(P00, P01, P11, n00, n01, n11, col, col, col, em, em, em); tri(P00, P11, P10, n00, n11, n10, col, col, col, em, em, em); } }
}
typedef float (*HFn)(float, float); typedef C3 (*CFn)(float, float, float);
static void terrain(float x0, float x1, float z0, float z1, int nx, int nz, HFn hf, CFn cf) {
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) {
        float xa = x0 + (x1 - x0) * i / nx, xb = x0 + (x1 - x0) * (i + 1) / nx, za = z0 + (z1 - z0) * j / nz, zb = z0 + (z1 - z0) * (j + 1) / nz;
        V3 p00 = v3(xa, hf(xa, za), za), p10 = v3(xb, hf(xb, za), za), p01 = v3(xa, hf(xa, zb), zb), p11 = v3(xb, hf(xb, zb), zb);
        V3 n = vnorm(vcross(vsub(p01, p00), vsub(p10, p00))); if (n.y < 0) n = vmul(n, -1); C3 c = cf((xa + xb) * 0.5f, (za + zb) * 0.5f, (p00.y + p11.y) * 0.5f); tri(p00, p10, p11, n, n, n, c, c, c, c3(0, 0, 0), c3(0, 0, 0), c3(0, 0, 0)); tri(p00, p11, p01, n, n, n, c, c, c, c3(0, 0, 0), c3(0, 0, 0), c3(0, 0, 0)); }
}
/* additive glow blobs (lights, suns, lasers) drawn after the geometry; hidden when something nearer covers their centre */
static struct { V3 p; float rad; C3 c; float k; } GL[6000]; static int ngl;
static void glow(V3 p, float rad, C3 c, float k) { if (ngl < 6000) { GL[ngl].p = p; GL[ngl].rad = rad; GL[ngl].c = c; GL[ngl].k = k; ngl++; } }
static void glow_flush(void) {
    for (int g = 0; g < ngl; g++) { float sx, sy, z; if (!proj(GL[g].p, &sx, &sy, &z)) continue; float R = GL[g].rad * cam.f / z; if (R < 0.7f) R = 0.7f;
        int cx = (int)sx, cy = (int)sy; int vis = 1; if (cx >= 0 && cx < BW && cy >= 0 && cy < BH && ZB[(size_t)cy * BW + cx] > 1.0f / z * 1.0005f) vis = 0; if (!vis) continue;
        for (int y = (int)fmaxf(0, sy - R); y <= (int)fminf(BH - 1, sy + R); y++) for (int x = (int)fmaxf(0, sx - R); x <= (int)fminf(BW - 1, sx + R); x++) {
            float dx = (x - sx) / R, dy = (y - sy) / R, d2 = dx * dx + dy * dy; if (d2 >= 1) continue; float f = (1 - d2); f = f * f * GL[g].k; float *p = FB + ((size_t)y * BW + x) * 3; p[0] += GL[g].c.r * f; p[1] += GL[g].c.g * f; p[2] += GL[g].c.b * f; } }
    ngl = 0;
}
static void glow_beam(V3 a, V3 b, float rad, C3 c, float k, int n) { for (int i = 0; i <= n; i++) { float t = (float)i / n; glow(v3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t), rad, c, k); } }
static void sun_disc(float sx, float sy, float R, C3 core, C3 halo) {                                               /* a sun / moon painted on the sky in screen space */
    for (int y = (int)fmaxf(0, sy - R * 3); y <= (int)fminf(BH - 1, sy + R * 3); y++) for (int x = (int)fmaxf(0, sx - R * 3); x <= (int)fminf(BW - 1, sx + R * 3); x++) {
        float d = sqrtf((x - sx) * (x - sx) + (y - sy) * (y - sy)) / R; float *p = FB + ((size_t)y * BW + x) * 3;
        if (d < 1) { p[0] = core.r; p[1] = core.g; p[2] = core.b; } else if (d < 3) { float f = powf(1 - (d - 1) / 2, 2.2f); p[0] += halo.r * f; p[1] += halo.g * f; p[2] += halo.b * f; } }
}
static void stars_sky(int n, float maxy) { for (int i = 0; i < n; i++) { int x = (int)(rnd() * BW), y = (int)(rnd() * BH * maxy); float b = 0.4f + 0.6f * rnd(); float *p = FB + ((size_t)y * BW + x) * 3; p[0] = p[1] = p[2] = b; if (rnd() < 0.08f && x + 1 < BW) { p[3] = p[4] = p[5] = b * 0.7f; } } }
static void cloud_layer(float y0, float y1, float scale, float thick, C3 col, float seed, float alpha) {           /* soft noise clouds painted on the sky */
    for (int y = (int)(y0 * BH); y < (int)(y1 * BH); y++) for (int x = 0; x < BW; x++) { if (ZB[(size_t)y * BW + x] > 0) continue; float n = fbm(x / scale + seed, y / (scale * 0.45f) + seed * 1.7f, 5); n = (n - thick) * 3.2f; if (n <= 0) continue; if (n > 1) n = 1; float fade = sinf(3.1415926f * (y - y0 * BH) / ((y1 - y0) * BH)); float a = n * alpha * fade;
        float *p = FB + ((size_t)y * BW + x) * 3; p[0] += (col.r - p[0]) * a; p[1] += (col.g - p[1]) * a; p[2] += (col.b - p[2]) * a; } }
static void bake_out(const char *path, float vign, float gain) {                                                    /* 3x3 box filter down to 400x240, vignette, gamma, PPM */
    FILE *f = fopen(path, "wb"); if (!f) return; fprintf(f, "P6\n400 240\n255\n");
    for (int y = 0; y < 240; y++) for (int x = 0; x < 400; x++) { float r = 0, g = 0, b = 0; for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) { const float *p = FB + ((size_t)(y * 3 + j) * BW + x * 3 + i) * 3; r += p[0]; g += p[1]; b += p[2]; }
        r /= 9; g /= 9; b /= 9; float dx = (x - 200) / 200.0f, dy = (y - 120) / 120.0f; float v = 1.0f - vign * (dx * dx * 0.5f + dy * dy * 0.5f); r *= gain * v; g *= gain * v; b *= gain * v;
        r = r / (1 + 0.15f * r); g = g / (1 + 0.15f * g); b = b / (1 + 0.15f * b); r = powf(fminf(fmaxf(r, 0), 1), 0.92f); g = powf(fminf(fmaxf(g, 0), 1), 0.92f); b = powf(fminf(fmaxf(b, 0), 1), 0.92f);
        unsigned char o[3] = { (unsigned char)(r * 255 + 0.5f), (unsigned char)(g * 255 + 0.5f), (unsigned char)(b * 255 + 0.5f) }; fwrite(o, 1, 3, f); }
    fclose(f);
}
