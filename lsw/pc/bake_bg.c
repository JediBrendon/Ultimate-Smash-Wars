/* bake_bg.c - bakes the 24 arena backdrops (bg0..bg23.ppm, 400x240) from small 3D scenes. Usage: bake_bg outdir [stage ...] */
#include "bake_core.h"
static C3 K(unsigned h) { return hex(h); }
static void reset(unsigned seed) { rs = seed; memset(FB, 0, (size_t)BW * BH * 3 * sizeof(float)); bake_clear(); ngl = 0; }
static void std_fog(unsigned c, float k) { FOGC = hex(c); FOGK = k; }
static void pillar_row(float x, float z0, float dz, int n, float h, float r, C3 col, C3 em) { for (int i = 0; i < n; i++) { cyl(v3(x, 0, z0 + dz * i), r, r * 0.9f, h, 14, col, em, 0.35f, 1); box(v3(x, h + 0.4f, z0 + dz * i), v3(r * 2.6f, 0.8f, r * 2.6f), col, em, 0.2f); box(v3(x, 0.3f, z0 + dz * i), v3(r * 2.6f, 0.6f, r * 2.6f), col, em, 0.2f); } }
static void floor_tiles(float x0, float x1, float z0, float z1, float y, float tile, C3 a, C3 b, C3 seam) {
    for (float z = z0; z < z1; z += tile) for (float x = x0; x < x1; x += tile) { int ck = ((int)floorf(x / tile) + (int)floorf(z / tile)) & 1; float g = 0.85f + 0.15f * hash2((int)(x / tile), (int)(z / tile));
        quad(v3(x + 0.05f, y, z + 0.05f), v3(x + tile - 0.05f, y, z + 0.05f), v3(x + tile - 0.05f, y, z + tile - 0.05f), v3(x + 0.05f, y, z + tile - 0.05f), cmul(ck ? a : b, g), c3(0, 0, 0)); }
    for (float z = z0; z <= z1; z += tile) quad(v3(x0, y + 0.01f, z - 0.05f), v3(x1, y + 0.01f, z - 0.05f), v3(x1, y + 0.01f, z + 0.05f), v3(x0, y + 0.01f, z + 0.05f), seam, seam);
}
static void mountains(float zc, float width, float hmax, float roughness, C3 lo, C3 hi, float seed, float snow) {
    for (int i = 0; i < 60; i++) { float x0 = -width + 2 * width * i / 60, x1 = -width + 2 * width * (i + 1) / 60; float h0 = hmax * (0.25f + fbm(x0 * roughness + seed, seed, 5)), h1 = hmax * (0.25f + fbm(x1 * roughness + seed, seed, 5));
        C3 c0 = cmix(lo, hi, h0 / hmax), c1 = cmix(lo, hi, h1 / hmax); if (snow > 0) { if (h0 > hmax * snow) c0 = cmix(c0, c3(1, 1, 1), 0.8f); if (h1 > hmax * snow) c1 = cmix(c1, c3(1, 1, 1), 0.8f); }
        V3 a = v3(x0, 0, zc), b = v3(x1, 0, zc), c = v3(x1, h1, zc), d = v3(x0, h0, zc); V3 n = v3(0, 0, -1); tri(a, b, c, n, n, n, lo, lo, c1, c3(0, 0, 0), c3(0, 0, 0), c3(0, 0, 0)); tri(a, c, d, n, n, n, lo, c1, c0, c3(0, 0, 0), c3(0, 0, 0), c3(0, 0, 0)); }
}
static void trees_rows(int n, float xr, float z0, float z1, float h0, float h1, float r, C3 trunk, C3 leaf, int conical) {
    for (int i = 0; i < n; i++) { float x = (rnd() * 2 - 1) * xr, z = z0 + (z1 - z0) * rnd(), h = h0 + (h1 - h0) * rnd(); cyl(v3(x, 0, z), r, r * 0.6f, h, 8, trunk, c3(0, 0, 0), 0.4f, 0);
        if (conical) { for (int k = 0; k < 4; k++) cyl(v3(x, h * (0.35f + 0.17f * k), z), r * (5.5f - k * 1.1f), r * 0.3f, h * 0.3f, 9, cmul(leaf, 0.8f + 0.1f * k), c3(0, 0, 0), 0.2f, 0); }
        else sphere(v3(x, h + r * 3, z), v3(r * 5, r * 4, r * 5), 5, 10, cmul(leaf, 0.75f + 0.3f * rnd()), c3(0, 0, 0), 0); }
}
static void windows_wall(float x, float y0, float y1, float z0, float z1, float step, C3 col, float prob, int side) {
    for (float y = y0; y < y1; y += step * 1.3f) for (float z = z0; z < z1; z += step) if (rnd() < prob) quad(v3(x, y, z), v3(x, y + step * 0.5f, z), v3(x, y + step * 0.5f, z + step * 0.5f), v3(x, y, z + step * 0.5f), col, col); (void)side; }
static void building(float x, float z, float w, float d, float h, C3 col, C3 win, float prob) { box(v3(x, h / 2, z), v3(w, h, d), col, c3(0, 0, 0), 0.4f);
    for (float y = 2; y < h - 1; y += 3.2f) for (float xx = x - w / 2 + 1.2f; xx < x + w / 2 - 1; xx += 2.4f) if (rnd() < prob) quad(v3(xx, y, z - d / 2 - 0.05f), v3(xx + 1.2f, y, z - d / 2 - 0.05f), v3(xx + 1.2f, y + 1.5f, z - d / 2 - 0.05f), v3(xx, y + 1.5f, z - d / 2 - 0.05f), win, win); }

/* ---- the scenes ---- */
static void s_battlefield(void) { reset(1); std_fog(0xb9c8e8, 0.004f); cam_set(v3(0, 6, -30), 0, -0.04f, 900); sky(K(0x3a68c8), K(0xc8d8f0), K(0x8aa0c0), 0.52f, 0.8f); sun_disc(900, 190, 28, K(0xfff6d0), K(0xffe8a0));
    cloud_layer(0.05f, 0.38f, 70, 0.5f, K(0xffffff), 3, 0.8f); mountains(120, 160, 45, 0.04f, K(0x4a6a58), K(0x8aa890), 5, 0); mountains(80, 140, 26, 0.07f, K(0x3a5a3c), K(0x5e8a4a), 9, 0);
    floor_tiles(-70, 70, -10, 60, 0, 6, K(0x8a9a78), K(0x7e8e6c), K(0x56664a)); trees_rows(26, 60, 20, 60, 6, 12, 0.7f, K(0x4a3a28), K(0x3c7a3a), 0); pillar_row(-14, -4, 12, 3, 9, 1.1f, K(0xd8d4c4), c3(0, 0, 0)); pillar_row(14, -4, 12, 3, 9, 1.1f, K(0xd8d4c4), c3(0, 0, 0)); glow_flush(); }
static void s_trench(void) { reset(2); std_fog(0x2a3038, 0.011f); cam_set(v3(0, 5, -20), 0, -0.02f, 880); sky(K(0x04050a), K(0x1c2836), K(0x10141a), 0.45f, 1); stars_sky(450, 0.3f);
    box(v3(0, -1, 70), v3(60, 2, 260), K(0x565c64), c3(0, 0, 0), 0.5f);
    for (int s = -1; s <= 1; s += 2) { float x = s * 22; for (int i = 0; i < 26; i++) { float z = 5 + i * 8, hh = 28 + 8 * hash2(i, s + 7); box(v3(x, hh / 2, z), v3(10, hh, 7), K(0x6c747c), c3(0, 0, 0), 0.5f);
            for (int g = 0; g < 9; g++) { float gy = 2 + g * 3.2f * hash2(i + g, 3) + g * 2.2f; box(v3(x - s * 5.3f, gy, z + (hash2(i, g) - 0.5f) * 4), v3(1.2f, 0.9f + hash2(g, i) * 1.5f, 1.0f + hash2(i, g + 4) * 2.4f), cmul(K(0x7e868e), 0.8f + 0.3f * hash2(g, i + 2)), c3(0, 0, 0), 0.3f); }
            for (int w = 0; w < 6; w++) if (hash2(i * 7 + w, s + 5) < 0.4f) quad(v3(x - s * 5.05f, 4 + w * 4.5f, z - 2.5f), v3(x - s * 5.05f, 4 + w * 4.5f, z + 2.5f), v3(x - s * 5.05f, 5.0f + w * 4.5f, z + 2.5f), v3(x - s * 5.05f, 5.0f + w * 4.5f, z - 2.5f), K(0xd0e4ff), K(0xa0c8ff));
            if (i % 3 == 0) { float tx = x - s * 8; cyl(v3(tx, hh, z), 2.4f, 1.6f, 1.2f, 10, K(0x80868e), c3(0, 0, 0), 0.2f, 1); box(v3(tx, hh + 2.2f, z), v3(1.2f, 1.2f, 3.2f), K(0x70767e), c3(0, 0, 0), 0.2f); box(v3(tx, hh + 2.2f, z - 3.2f), v3(0.5f, 0.5f, 3.6f), K(0x40464e), c3(0, 0, 0), 0); glow(v3(tx, hh + 2.6f, z - 5), 1.8f, K(0xff5040), 1.3f); } } }
    for (int i = 0; i < 60; i++) { float z = 8 + i * 4.2f; quad(v3(-6, 0.02f, z), v3(6, 0.02f, z), v3(6, 0.02f, z + 0.35f), v3(-6, 0.02f, z + 0.35f), K(0x363e46), K(0x1c3448)); if (i % 4 == 0) { glow(v3(-6, 0.5f, z), 0.9f, K(0x70b8ff), 0.9f); glow(v3(6, 0.5f, z), 0.9f, K(0x70b8ff), 0.9f); } }
    for (int i = 0; i < 12; i++) { float z = 25 + i * 16; float x = -4.5f + 9 * (i & 1); cyl(v3(x, 0, z), 1.2f, 1.2f, 6, 10, K(0x5c646c), c3(0, 0, 0), 0.4f, 1); glow(v3(x, 6.4f, z), 1.6f, K(0xff3020), 1); }
    glow(v3(0, 12, 230), 46, K(0xa0c0ff), 0.8f); glow(v3(0, 10, 230), 22, K(0xffffff), 0.7f); glow_flush(); }
static void s_theed(void) { reset(3); std_fog(0x2a3640, 0.0065f); cam_set(v3(0, 7, -34), 0, -0.05f, 900); sky(K(0x1c2430), K(0x384654), K(0x141a22), 0.5f, 1);
    for (int i = 0; i < 30; i++) { float z = 2 + i * 6; for (int s = -1; s <= 1; s += 2) { float wv = 0.8f + 0.2f * hash2(i, s + 3); box(v3(s * 24, 30, z), v3(5, 70, 6.2f), cmul(K(0x6a7684), wv), c3(0, 0, 0), 0.5f);
            for (int k = 0; k < 8; k++) box(v3(s * 21.3f, 3 + k * 8.5f, z), v3(0.9f, 0.8f, 6.1f), K(0x98a4b2), c3(0, 0, 0), 0.1f);
            for (int w = 0; w < 6; w++) if (hash2(i * 3 + w, s + 9) < 0.45f) quad(v3(s * 21.5f, 6 + w * 10, z - 1), v3(s * 21.5f, 6 + w * 10, z + 1), v3(s * 21.5f, 9 + w * 10, z + 1), v3(s * 21.5f, 9 + w * 10, z - 1), K(0xd0f0e8), K(0x90d8c8)); }
        box(v3(0, 66, z), v3(48, 3, 4), K(0x606a76), c3(0, 0, 0), 0.4f); }
    floor_tiles(-20, 20, -14, 200, 0, 6, K(0x768090), K(0x667080), K(0x343a44));
    for (int r = 0; r < 9; r++) { float z = 18 + r * 21; glow_beam(v3(-20, 3, z), v3(20, 3, z), 0.7f, K(0xff2010), 1.5f, 44); glow_beam(v3(-20, 8, z), v3(20, 8, z), 0.5f, K(0xff3020), 1.0f, 44);
        box(v3(-21, 6, z), v3(2.4f, 13, 2.4f), K(0x4a525c), c3(0, 0, 0), 0.3f); box(v3(21, 6, z), v3(2.4f, 13, 2.4f), K(0x4a525c), c3(0, 0, 0), 0.3f); glow(v3(-21, 12.5f, z), 1.2f, K(0xff6050), 1.4f); glow(v3(21, 12.5f, z), 1.2f, K(0xff6050), 1.4f); }
    for (int s = -1; s <= 1; s += 2) { for (int i = 0; i < 40; i++) box(v3(s * 19.6f, 1.0f, 2 + i * 5), v3(0.3f, 1.1f, 0.3f), K(0x88929e), c3(0, 0, 0), 0); box(v3(s * 19.6f, 1.6f, 100), v3(0.25f, 0.25f, 200), K(0x88929e), c3(0, 0, 0), 0); }
    box(v3(0, -1.5f, 215), v3(44, 3, 30), K(0x20262e), c3(0, 0, 0), 0); cyl(v3(0, 0, 205), 15, 15, 0.4f, 28, K(0x344452), K(0x203850), 0, 1);
    for (int k = 0; k < 7; k++) glow(v3(0, 0.6f + k * 3.0f, 205), 20 - k * 2, K(0x80c0ff), 0.55f); glow(v3(0, 1, 205), 18, K(0xc8f0ff), 0.9f); glow_flush(); }
static void s_mustafar(void) { reset(4); std_fog(0x5a1a08, 0.0075f); cam_set(v3(0, 8, -30), 0, -0.05f, 900); sky(K(0x140403), K(0xc83e0c), K(0x601c08), 0.5f, 1.4f); sun_disc(260, 230, 46, K(0xffb868), K(0xff5818));
    cloud_layer(0.0f, 0.42f, 60, 0.42f, K(0x2a0c08), 7, 0.85f); mountains(120, 170, 58, 0.05f, K(0x180c0a), K(0x4a2418), 3, 0);
    for (int i = 0; i < 74; i++) { float z = 5 + i * 3; float h = 0.5f * sinf(i * 0.6f); for (int s = 0; s < 44; s++) { float x = -76 + 3.5f * s; float g = fbm(x * 0.12f, z * 0.12f, 4); C3 c = cmix(K(0xff5a10), K(0xffc040), g); if (g < 0.45f) c = cmix(K(0xc02a04), K(0xff5a10), g * 2); quad(v3(x, h, z), v3(x + 3.5f, h, z), v3(x + 3.5f, h, z + 3), v3(x, h, z + 3), cmul(c, 0.9f), cmul(c, 0.7f)); } }
    /* black basalt shore and platforms */
    for (int i = 0; i < 9; i++) { float x = -52 + 13 * i + 5 * hash2(i, 2), z = 30 + 40 * hash2(i, 5), w = 7 + 6 * hash2(i, 8); box(v3(x, 2, z), v3(w, 4, w * 0.8f), K(0x1c1614), c3(0, 0, 0), 0.5f); box(v3(x, 4.3f, z), v3(w * 0.8f, 0.6f, w * 0.65f), K(0x2e2420), c3(0, 0, 0), 0.2f); }
    /* refinery gantry: towers, struts, glowing furnace lights */
    for (int i = 0; i < 5; i++) { float x = -44 + 22 * i, z = 70 + 8 * hash2(i, 1); box(v3(x, 11, z), v3(3, 22, 3), K(0x2a2220), c3(0, 0, 0), 0.5f); box(v3(x, 22.5f, z), v3(11, 1.4f, 4), K(0x362a26), c3(0, 0, 0), 0.2f); glow(v3(x - 4, 21.5f, z - 2.2f), 2.2f, K(0xff8030), 1.2f); glow(v3(x + 4, 21.5f, z - 2.2f), 2.2f, K(0xff8030), 1.2f); }
    box(v3(-10, 11, 62), v3(70, 1.2f, 2), K(0x2e2420), c3(0, 0, 0), 0.2f); box(v3(30, 14, 66), v3(60, 1.2f, 2), K(0x2e2420), c3(0, 0, 0), 0.2f);
    /* Vader's castle: obsidian spire above a lava fall */
    cyl(v3(64, 0, 150), 12, 5, 54, 7, K(0x14100e), K(0x100404), 0.2f, 0); cyl(v3(64, 54, 150), 5, 0.8f, 26, 6, K(0x1a1412), K(0x100404), 0.1f, 0); for (int k = 0; k < 3; k++) cyl(v3(58 + k * 6, 20, 148), 3, 0.5f, 22 + k * 8, 5, K(0x14100e), c3(0, 0, 0), 0.1f, 0); glow(v3(64, 60, 148), 3, K(0xff3010), 1.2f);
    glow(v3(-60, 1, 50), 32, K(0xff5010), 0.8f); glow(v3(60, 1, 70), 38, K(0xff6020), 0.8f); glow_flush(); }
/* an oriented prism between two points in the x-y plane (rectangular cross-section, tapered): the legs and necks of walkers */
static void prism(V3 a, V3 b, float wa, float za, float wb, float zb, C3 col, C3 em) {
    V3 d = vnorm(vsub(b, a)); V3 sd = vnorm(v3(-d.y, d.x, 0)); V3 A[4], B[4]; float sx[4] = { 1, 1, -1, -1 }, sz[4] = { 1, -1, -1, 1 };
    for (int i = 0; i < 4; i++) { A[i] = vadd(a, vadd(vmul(sd, sx[i] * wa), v3(0, 0, sz[i] * za))); B[i] = vadd(b, vadd(vmul(sd, sx[i] * wb), v3(0, 0, sz[i] * zb))); }
    for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; quad(A[i], A[j], B[j], B[i], col, em); }
    quad(A[0], A[1], A[2], A[3], col, em); quad(B[0], B[1], B[2], B[3], col, em);
}
/* one Imperial AT-AT in side view: pale panelled hull with grime, boxy head with the red chin stripe, knee discs, round feet */
static void bx(V3 c, V3 half, C3 col, C3 em, float g) { box(c, vmul(half, 2.0f), col, em, g); }   /* box() takes full sizes; the walker below is laid out with half sizes */
static void atat(float x, float z, float s, float fx, int seed) {
    C3 hull = hex(0x8c97a8), hull2 = hex(0x778294), dark = hex(0x1e242c), seam = hex(0x4e5868), foot = hex(0x8a7c6e), joint = hex(0x6c7788), red = hex(0xb23a2c);
    float nz = z - 1.0f;                                                                               /* the camera sees the -z side */
    /* legs: hip block, upper leg, knee disc, lower leg, ankle, round foot pad */
    for (int l = 0; l < 4; l++) {
        float lx = x + (l < 2 ? 1 : -1) * fx * 5.4f * s, lz = z + (l & 1 ? 3.6f : -3.6f) * s; float k = (l & 1) ? 0.9f : 1.0f; C3 lc = cmul(hull2, k);
        V3 hip = v3(lx, 12.0f * s, lz), knee = v3(lx + fx * 1.9f * s, 6.4f * s, lz), ank = v3(lx - fx * 0.5f * s, 1.9f * s, lz);
        bx(v3(lx, 12.3f * s, lz), v3(1.8f * s, 1.6f * s, 1.5f * s), cmul(joint, k), c3(0, 0, 0), 0.4f);
        prism(hip, knee, 1.05f * s, 0.95f * s, 0.95f * s, 0.85f * s, lc, c3(0, 0, 0));
        prism(knee, ank, 0.9f * s, 0.8f * s, 0.8f * s, 0.9f * s, cmul(hull, k), c3(0, 0, 0));
        float sd = (l & 1) ? 1.0f : -1.0f;
        sphere(v3(knee.x, knee.y, lz + sd * 1.0f * s), v3(1.55f * s, 1.55f * s, 0.42f * s), 4, 10, cmul(joint, k), c3(0, 0, 0), 0);                     /* knee disc */
        sphere(v3(knee.x, knee.y, lz + sd * 1.25f * s), v3(0.95f * s, 0.95f * s, 0.3f * s), 3, 8, cmul(dark, 1.4f), c3(0, 0, 0), 0);
        bx(v3(ank.x, 2.0f * s, lz), v3(1.2f * s, 1.0f * s, 1.3f * s), cmul(joint, k), c3(0, 0, 0), 0.3f);
        cyl(v3(ank.x, 0, lz), 2.1f * s, 1.9f * s, 1.3f * s, 10, foot, c3(0, 0, 0), 0.7f, 1);                                                          /* round foot pad, dirty with snow melt */
        bx(v3(ank.x + fx * 1.9f * s, 0.45f * s, lz), v3(1.4f * s, 0.45f * s, 0.9f * s), cmul(foot, 1.1f), c3(0, 0, 0), 0.5f);
    }
    /* body: long hull, raised rear hump, panel seams and grime */
    bx(v3(x, 15.3f * s, z), v3(8.4f * s, 2.9f * s, 4.2f * s), hull, c3(0, 0, 0), 0.45f);
    bx(v3(x - fx * 3.0f * s, 18.6f * s, z), v3(3.4f * s, 0.9f * s, 3.4f * s), hull2, c3(0, 0, 0), 0.4f);
    bx(v3(x, 12.4f * s, z), v3(7.8f * s, 0.7f * s, 3.8f * s), cmul(hull2, 0.8f), c3(0, 0, 0), 0.5f);
    for (int i = -3; i <= 3; i++) bx(v3(x + i * 2.3f * s, 15.3f * s, nz - 3.3f * s), v3(0.07f * s, 3.0f * s, 0.03f * s), seam, c3(0, 0, 0), 0);   /* vertical panel seams */
    for (int r = 0; r < 2; r++) bx(v3(x, (14.2f + r * 2.2f) * s, nz - 3.3f * s), v3(8.2f * s, 0.06f * s, 0.03f * s), seam, c3(0, 0, 0), 0);          /* horizontal seams */
    for (int i = 0; i < 16; i++) { float px = x + (hash2(seed, i) - 0.5f) * 15.0f * s, py = (13.6f + 3.4f * hash2(seed + 5, i)) * s, pw = (0.5f + 1.3f * hash2(seed + 9, i)) * s, ph = (0.3f + 0.8f * hash2(seed + 13, i)) * s;
        bx(v3(px, py, nz - 3.32f * s), v3(pw, ph, 0.02f * s), i % 3 == 0 ? hex(0x7a8698) : (i % 3 == 1 ? hex(0xb4bdca) : hex(0x6a7688)), c3(0, 0, 0), 0); }                              /* weathered panels */
    for (int i = 0; i < 4; i++) bx(v3(x + fx * (-5.6f + i * 0.5f) * s, 14.6f * s, nz - 3.34f * s), v3(0.12f * s, 0.55f * s, 0.02f * s), dark, c3(0, 0, 0), 0);   /* vents */
    for (int i = 0; i < 3; i++) bx(v3(x - fx * (1.0f + i * 2.8f) * s, 17.0f * s, nz - 3.34f * s), v3(0.9f * s, 0.38f * s, 0.02f * s), dark, c3(0, 0, 0), 0);  /* hatches */
    /* neck: dark ribbed collar to the head */
    bx(v3(x + fx * 9.7f * s, 15.0f * s, z), v3(1.7f * s, 1.5f * s, 1.5f * s), hex(0x56606e), c3(0, 0, 0), 0.3f);
    for (int i = 0; i < 3; i++) bx(v3(x + fx * (8.8f + i * 0.9f) * s, 15.0f * s, z), v3(0.22f * s, 1.65f * s, 1.65f * s), dark, c3(0, 0, 0), 0.2f);
    /* head: boxy cab with sloped chin, sensor windows, red stripe, twin chin guns */
    float hx = x + fx * 12.6f * s, hy = 14.2f * s;
    bx(v3(hx, hy, z), v3(3.9f * s, 2.3f * s, 2.5f * s), hull, c3(0, 0, 0), 0.4f);
    prism(v3(hx + fx * 3.3f * s, hy - 0.4f * s, z), v3(hx + fx * 5.2f * s, hy - 1.9f * s, z), 1.5f * s, 2.3f * s, 0.7f * s, 1.7f * s, hull2, c3(0, 0, 0));
    bx(v3(hx + fx * 0.6f * s, hy + 1.3f * s, nz - 1.35f * s), v3(1.9f * s, 0.55f * s, 0.03f * s), dark, c3(0, 0, 0), 0);                    /* viewport */
    bx(v3(hx + fx * 3.8f * s, hy - 1.0f * s, nz - 1.5f * s), v3(1.3f * s, 0.24f * s, 0.03f * s), red, c3(0.15f, 0.02f, 0.01f), 0);       /* red chin stripe */
    bx(v3(hx - fx * 0.8f * s, hy + 0.4f * s, nz - 1.35f * s), v3(1.2f * s, 0.9f * s, 0.02f * s), hex(0x9aa5b5), c3(0, 0, 0), 0);
    for (int g = -1; g <= 1; g += 2) { bx(v3(hx + fx * 5.6f * s, hy - 2.3f * s, z + g * 1.0f * s), v3(1.4f * s, 0.2f * s, 0.2f * s), dark, c3(0, 0, 0), 0); bx(v3(hx + fx * 4.3f * s, hy - 2.0f * s, z + g * 1.0f * s), v3(0.5f * s, 0.45f * s, 0.45f * s), cmul(dark, 1.6f), c3(0, 0, 0), 0); }
    glow(v3(hx + fx * 7.1f * s, hy - 2.3f * s, z - 1.0f * s), 0.55f * s, hex(0xff5030), 0.8f);
}
static void s_hoth(void) { reset(5); std_fog(0xc8d4e4, 0.0034f); cam_set(v3(0, 7, -30), 0, -0.05f, 900); sky(K(0x7288ac), K(0xe4ecf8), K(0xdce6f2), 0.52f, 0.9f); cloud_layer(0.04f, 0.4f, 90, 0.5f, K(0xf4f8ff), 11, 0.75f);
    mountains(185, 230, 80, 0.035f, K(0x8a98ac), K(0xdde6f2), 2, 0.2f); mountains(150, 190, 46, 0.06f, K(0xaab8ca), K(0xf0f6ff), 6, 0.1f);
    terrain(-90, 90, -10, 100, 44, 44, ({ float f(float x, float z) { return 1.4f * fbm(x * 0.07f, z * 0.07f, 4) - 0.2f; } f; }), ({ C3 f(float x, float z, float y) { float s = 0.86f + 0.14f * y; (void)x; (void)z; return c3(0.9f * s, 0.94f * s, 1.0f * s); } f; }));
    /* Echo Base: ice-cave hangar door with warm light, shield generator dish, blast-door frame */
    box(v3(-36, 7, 62), v3(30, 14, 16), K(0xb4c2d4), c3(0, 0, 0), 0.4f); box(v3(-36, 4, 53.6f), v3(14, 8, 0.6f), K(0x2c3440), K(0x403018), 0.1f); glow(v3(-36, 4, 53), 9, K(0xffd890), 0.9f); box(v3(-36, 8.4f, 53.4f), v3(16, 0.8f, 1.0f), K(0x7c8898), c3(0, 0, 0), 0);
    cyl(v3(40, 0, 56), 0.5f, 0.5f, 7, 8, K(0x70788a), c3(0, 0, 0), 0.3f, 0); cyl(v3(40, 7, 56), 5.5f, 0.6f, 1.2f, 16, K(0xc8d0dc), c3(0, 0, 0), 0.1f, 1); glow(v3(40, 8.5f, 56), 2, K(0xa0d8ff), 1);
    /* trench line with sandbag-style berms and a ion cannon turret */
    for (int i = 0; i < 12; i++) { float x = -12 + i * 4.2f; box(v3(x, 0.7f, 38 + 1.5f * sinf(i)), v3(3.6f, 1.4f, 1.6f), K(0xdde4ee), c3(0, 0, 0), 0.25f); } box(v3(8, 2.2f, 42), v3(3.2f, 2.4f, 3.2f), K(0x6c7482), c3(0, 0, 0), 0.3f); box(v3(8, 3.6f, 40.2f), v3(0.6f, 0.6f, 3), K(0x40464e), c3(0, 0, 0), 0);
    /* three AT-ATs marching on Echo Base */
    atat(-6, 88, 1.4f, -1, 7); atat(52, 96, 1.4f, -1, 38); atat(84, 140, 1.2f, -1, 69);
    for (int i = 0; i < 450; i++) { int x = (int)(rnd() * BW), y = (int)(rnd() * BH); float *p = FB + ((size_t)y * BW + x) * 3; p[0] += 0.5f; p[1] += 0.5f; p[2] += 0.55f; } glow_flush(); }
static void s_cloud(void) { reset(6); std_fog(0xf4c8b8, 0.0032f); cam_set(v3(0, 10, -32), 0, -0.08f, 900); sky(K(0x6a86d0), K(0xffcaa8), K(0xf0aaa4), 0.52f, 0.8f); sun_disc(990, 300, 32, K(0xfff0c8), K(0xffc080));
    cloud_layer(0.04f, 0.5f, 90, 0.45f, K(0xffe2d2), 5, 0.7f); cloud_layer(0.35f, 1.0f, 120, 0.35f, K(0xf8b8b0), 9, 0.78f);
    terrain(-190, 190, -10, 240, 44, 44, ({ float f(float x, float z) { return 2.5f * fbm(x * 0.04f, z * 0.04f, 4) - 6; } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.9f + 0.1f * y; return c3(1.0f * s, 0.8f * s, 0.78f * s); } f; }));
    /* the main tower: cream stack of discs with lit window bands, spire and beacon */
    cyl(v3(0, -20, 150), 11, 7, 120, 20, K(0xf2e8de), c3(0, 0, 0), 0.25f, 0); for (int k = 0; k < 7; k++) { float y = 8 + k * 11; cyl(v3(0, y, 150), 30 - k * 3.2f, 30 - k * 3.2f, 2.2f, 24, K(0xfaf0e6), c3(0, 0, 0), 0.2f, 1); cyl(v3(0, y + 2.2f, 150), 26 - k * 3.2f, 24 - k * 3.2f, 3.2f, 24, K(0xe8d6c6), K(0x302010), 0.15f, 0);
        for (int w = 0; w < 24; w++) { float a = w * 0.2618f; glow(v3(sinf(a) * (26.5f - k * 3.2f), y + 3.8f, 150 - cosf(a) * (26.5f - k * 3.2f)), 0.9f, K(0xffd890), 0.9f); } }
    cyl(v3(0, 85, 150), 4, 0.6f, 36, 10, K(0xf2e8de), c3(0, 0, 0), 0.1f, 0); glow(v3(0, 122, 150), 3, K(0xff6060), 1.4f);
    for (int t = -1; t <= 1; t += 2) { cyl(v3(t * 70, -5, 175), 8, 5, 70, 12, K(0xf0e2d6), c3(0, 0, 0), 0.25f, 0); for (int k = 0; k < 4; k++) cyl(v3(t * 70, 15 + k * 11, 175), 16 - k * 2, 16 - k * 2, 1.8f, 16, K(0xfaf0e6), c3(0, 0, 0), 0.2f, 1); }
    /* brick-red cloud cars with twin pods */
    for (int i = 0; i < 7; i++) { float x = -60 + 22 * i + 5 * hash2(i, 3), y = 26 + 14 * hash2(i, 4), z = 80 + 30 * hash2(i, 5); box(v3(x, y, z), v3(3.4f, 1.6f, 1.4f), K(0xb4502c), c3(0, 0, 0), 0.2f); box(v3(x, y + 0.2f, z - 0.9f), v3(1.2f, 0.9f, 0.4f), K(0x40281c), c3(0, 0, 0), 0); glow(v3(x + 2.1f, y, z), 1.0f, K(0xffb070), 1); }
    glow_flush(); }
static void s_tatooine(void) { reset(7); std_fog(0xf2d8a4, 0.0045f); cam_set(v3(0, 6, -30), 0, -0.04f, 900); sky(K(0x4a78c0), K(0xf8e4b4), K(0xe8c888), 0.52f, 0.8f);
    sun_disc(760, 250, 30, K(0xfffae0), K(0xffe0a0)); sun_disc(900, 292, 22, K(0xfff0c8), K(0xffc880)); cloud_layer(0.05f, 0.32f, 120, 0.3f, K(0xfff4dc), 4, 0.35f);
    terrain(-120, 120, -10, 150, 50, 50, ({ float f(float x, float z) { return 5.0f * fbm(x * 0.03f + 3, z * 0.045f, 4) + 1.2f * sinf(z * 0.12f + x * 0.03f); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.78f + 0.075f * y; return c3(0.96f * s, 0.78f * s, 0.46f * s); } f; }));
    mountains(165, 200, 34, 0.03f, K(0xa8764a), K(0xd8a870), 8, 0);
    /* Mos Eisley: whitewashed domes and cubes with dark door arches */
    for (int i = 0; i < 12; i++) { float x = -46 + 8 * i + 3 * hash2(i, 1), z = 62 + 18 * hash2(i, 2), w = 5 + 4 * hash2(i, 3); box(v3(x, w * 0.5f, z), v3(w, w, w * 0.9f), K(0xe8dcc0), c3(0, 0, 0), 0.35f); if (i & 1) sphere(v3(x, w, z), v3(w * 0.45f, w * 0.4f, w * 0.4f), 5, 12, K(0xf0e6cc), c3(0, 0, 0), 1); box(v3(x, w * 0.28f, z - w * 0.46f), v3(w * 0.22f, w * 0.5f, 0.3f), K(0x2c2418), c3(0, 0, 0), 0); }
    /* Lars homestead dome with the sunken courtyard and moisture vaporators */
    sphere(v3(44, 1.0f, 40), v3(7, 4.0f, 7), 6, 14, K(0xe6d6b4), c3(0, 0, 0), 1); box(v3(44, 1.6f, 33.2f), v3(2.4f, 2.6f, 0.4f), K(0x2c2418), c3(0, 0, 0), 0);
    for (int i = 0; i < 5; i++) { float x = 28 + 7 * i, z = 30 + 5 * hash2(i, 4); cyl(v3(x, 0, z), 0.5f, 0.35f, 5, 8, K(0xc8c8c0), c3(0, 0, 0), 0.3f, 0); for (int k = 0; k < 3; k++) cyl(v3(x, 2 + k * 1.2f, z), 0.9f, 0.9f, 0.4f, 8, K(0xd8d8d0), c3(0, 0, 0), 0.1f, 1); }
    /* rock arches and a bleached ribcage in the foreground dunes */
    for (int i = 0; i < 7; i++) { float x = -64 + 22 * i + 6 * hash2(i, 1), w = 3 + 3 * hash2(i, 2); box(v3(x, w * 0.5f, 24 + 8 * hash2(i, 3)), v3(w * 1.4f, w, w), K(0x9a6a40), c3(0, 0, 0), 0.5f); }
    glow_flush(); }
static void s_endor(void) { reset(8); std_fog(0x587050, 0.0085f); cam_set(v3(0, 6, -26), 0, -0.02f, 900); sky(K(0x6a9a68), K(0xc8d8a0), K(0x547048), 0.5f, 0.9f);
    terrain(-90, 90, -14, 130, 40, 40, ({ float f(float x, float z) { return 1.3f * fbm(x * 0.09f, z * 0.09f, 4); } f; }), ({ C3 f(float x, float z, float y) { float s = 0.7f + 0.25f * fbm(x * 0.2f, z * 0.2f, 3); (void)y; return c3(0.34f * s, 0.30f * s, 0.16f * s); } f; }));
    /* giant redwoods: fluted trunks with root flares, trunk bands, upper canopy */
    for (int i = 0; i < 18; i++) { float x = -70 + 8 * i + 4 * hash2(i, 1), z = 35 + 70 * hash2(i, 2), r = 3.0f + 2.4f * hash2(i, 3); cyl(v3(x, 0, z), r * 1.5f, r, 6, 12, K(0x4a2c1c), c3(0, 0, 0), 0.5f, 0); cyl(v3(x, 6, z), r, r * 0.78f, 90, 12, cmul(K(0x56301c), 0.8f + 0.4f * hash2(i, 6)), c3(0, 0, 0), 0.35f, 0);
        for (int b = 0; b < 8; b++) cyl(v3(x, 12 + b * 10, z), r * 0.9f, r * 0.9f, 0.4f, 12, K(0x3c2214), c3(0, 0, 0), 0.1f, 1); sphere(v3(x, 96, z), v3(r * 5, 9, r * 5), 5, 12, K(0x2c5a2c), c3(0, 0, 0), 0); }
    for (int i = 0; i < 34; i++) { float x = (rnd() * 2 - 1) * 70, z = 6 + 50 * rnd(); sphere(v3(x, 0.9f, z), v3(2.6f, 1.2f, 1.6f), 4, 8, cmul(K(0x3a6a30), 0.7f + 0.5f * rnd()), c3(0, 0, 0), 1); }
    /* Ewok village: round hide huts on a rope-bridged platform high in the trunks */
    box(v3(0, 24, 78), v3(46, 1.2f, 6), K(0x6a4a2c), c3(0, 0, 0), 0.4f); for (int i = 0; i < 6; i++) { float x = -18 + 7.2f * i; sphere(v3(x, 25, 78), v3(2.8f, 2.6f, 2.8f), 5, 10, K(0x8a6a44), c3(0, 0, 0), 1); box(v3(x, 25.6f, 75), v3(0.9f, 1.3f, 0.2f), K(0x2c1c10), c3(0, 0, 0), 0); } glow(v3(0, 27, 74), 4, K(0xffb860), 0.9f);
    for (int i = 0; i < 14; i++) { float x = -70 + 11 * i; glow_beam(v3(x, 100, 25), v3(x + 4, 6, 90), 5, K(0xfff0b0), 0.18f, 6); }
    glow_flush(); }
static void s_geonosis(void) { reset(9); std_fog(0xd8a068, 0.0045f); cam_set(v3(0, 6, -30), 0, -0.04f, 900); sky(K(0x7a5848), K(0xf4b47c), K(0xc47c54), 0.5f, 1); sun_disc(880, 270, 30, K(0xfff0d0), K(0xffb070)); cloud_layer(0.05f, 0.35f, 100, 0.3f, K(0xf4c8a0), 6, 0.4f);
    terrain(-130, 130, -10, 160, 50, 50, ({ float f(float x, float z) { return 3.0f * fbm(x * 0.05f, z * 0.05f, 4); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.74f + 0.1f * y; return c3(0.86f * s, 0.46f * s, 0.26f * s); } f; }));
    /* red rock spires of the Geonosian hive, with dark window slits */
    for (int i = 0; i < 18; i++) { float x = -110 + 13 * i + 5 * hash2(i, 1), z = 105 + 40 * hash2(i, 2), h = 24 + 46 * hash2(i, 3); cyl(v3(x, 0, z), 7 + 4 * hash2(i, 4), 2, h, 9, cmul(K(0xa85a34), 0.8f + 0.4f * hash2(i, 7)), c3(0, 0, 0), 0.4f, 0); for (int w = 0; w < 7; w++) box(v3(x, 4 + w * h / 8, z - 4 + w * 0.2f), v3(0.8f, 1.5f, 0.3f), K(0x2c1810), c3(0, 0, 0), 0); }
    /* the arena wall: sand-coloured stone ring with arched gate, carved relief band, spectator terraces and pillar tops */
    box(v3(0, 5, 58), v3(150, 10, 6), K(0xc89860), c3(0, 0, 0), 0.4f); box(v3(0, 7.2f, 54.8f), v3(150, 1.8f, 0.4f), K(0x9c6c3c), c3(0, 0, 0), 0); for (int i = 0; i < 26; i++) { float x = -72 + 5.8f * i; box(v3(x, 11, 58), v3(2.4f, 2.4f, 2.4f), K(0xb8884c), c3(0, 0, 0), 0.3f); box(v3(x, 4.6f, 54.9f), v3(2.6f, 5.2f, 0.4f), K(0x7c4c28), c3(0, 0, 0), 0.2f); }
    for (int t = 0; t < 4; t++) box(v3(0, 12 + t * 3.4f, 66 + t * 6), v3(160 - t * 8, 3.0f, 6), cmul(K(0xc09058), 0.9f + 0.05f * t), c3(0, 0, 0), 0.4f);
    box(v3(0, 3.4f, 54.7f), v3(10, 7, 0.5f), K(0x1c100a), c3(0, 0, 0), 0); sphere(v3(0, 7, 54.7f), v3(5, 2.2f, 0.4f), 5, 10, K(0x1c100a), c3(0, 0, 0), 1);
    for (int i = 0; i < 4; i++) { float x = -45 + 30 * i; cyl(v3(x, 11, 55), 1.2f, 1.0f, 8, 10, K(0xd0a070), c3(0, 0, 0), 0.3f, 1); }
    glow_flush(); }
static void s_kamino(void) { reset(10); std_fog(0x4a5a70, 0.0085f); cam_set(v3(0, 8, -30), 0, -0.05f, 900); sky(K(0x242c38), K(0x68788a), K(0x2e3a4a), 0.5f, 0.9f); cloud_layer(0.0f, 0.5f, 70, 0.45f, K(0x1e262e), 12, 0.85f); cloud_layer(0.2f, 0.52f, 90, 0.4f, K(0x8a98a8), 13, 0.5f);
    /* storm sea: dark swells with white crests */
    terrain(-190, 190, -10, 240, 56, 56, ({ float f(float x, float z) { return 2.6f * fbm(x * 0.06f + 5, z * 0.06f, 4) * (0.6f + 0.4f * sinf(z * 0.2f)) - 4; } f; }), ({ C3 f(float x, float z, float y) { float c = fminf(fmaxf((y + 1) * 0.35f, 0), 1); (void)x; (void)z; return cmix(c3(0.10f, 0.15f, 0.20f), c3(0.62f, 0.70f, 0.78f), c * c); } f; }));
    /* Tipoca stilt city: white domed pods on tall legs with connecting walkways and window rings */
    for (int i = 0; i < 9; i++) { float x = -90 + 22 * i + 4 * hash2(i, 1), z = 90 + 55 * hash2(i, 2), h = 16 + 24 * hash2(i, 3), r = 6 + 5 * hash2(i, 4); cyl(v3(x, -4, z), 1.8f, 1.2f, h + 4, 8, K(0xd6dce2), c3(0, 0, 0), 0.4f, 0); cyl(v3(x, h, z), r, r, 3.2f, 16, K(0xe8edf0), c3(0, 0, 0), 0.2f, 1);
        sphere(v3(x, h + 3.2f, z), v3(r * 0.75f, r * 0.5f, r * 0.75f), 6, 14, K(0xf2f4f6), c3(0, 0, 0), 1); for (int w = 0; w < 14; w++) { float a = w * 0.4488f; glow(v3(x + sinf(a) * (r + 0.1f), h + 1.5f, z - cosf(a) * (r + 0.1f)), 0.55f, K(0xfff4d0), 0.9f); } box(v3(x + 11, h + 1, z), v3(14, 0.5f, 2), K(0xc8d0d8), c3(0, 0, 0), 0.2f); }
    box(v3(0, 34, 150), v3(70, 5, 24), K(0xdfe5ea), c3(0, 0, 0), 0.3f); for (int w = 0; w < 18; w++) glow(v3(-30 + w * 3.6f, 35, 137.8f), 0.7f, K(0xfff0c8), 1);
    glow(v3(-70, 90, 120), 26, K(0xb0c0ff), 0.5f); glow(v3(80, 70, 140), 18, K(0xc0d0ff), 0.45f);
    for (int i = 0; i < 260; i++) { int x = (int)(rnd() * BW); int y = (int)(rnd() * BH * 0.95f); for (int k = 0; k < 14; k++) { int xx = x - k / 3, yy = y + k; if (yy >= BH || xx < 0) break; float *p = FB + ((size_t)yy * BW + xx) * 3; p[0] += 0.12f; p[1] += 0.14f; p[2] += 0.18f; } } glow_flush(); }
static void s_coruscant(void) { reset(11); std_fog(0xe8a870, 0.0042f); cam_set(v3(0, 5, -30), 0, -0.02f, 880); sky(K(0x34447a), K(0xf8b878), K(0xd8885c), 0.5f, 0.85f); sun_disc(600, 330, 36, K(0xffe0a8), K(0xffa060)); cloud_layer(0.1f, 0.5f, 100, 0.35f, K(0xffc898), 3, 0.5f);
    /* deep canyon of towers: front rows tall and dark, far rows hazy; warm lit window grids, antennae and landing pads */
    for (int row = 0; row < 8; row++) for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 5; i++) { float x = s * (16 + row * 4 + i * 11 + 4 * hash2(i, row)), z = 10 + row * 22 + 5 * hash2(row, i), w = 8 + 6 * hash2(i, row + 4), h = 40 + 90 * hash2(i, row + 9) + row * 6;
        C3 col = cmul(K(0x4a4458), 0.7f + 0.5f * hash2(row, i + 1)); box(v3(x, h * 0.5f, z), v3(w, h, w * 0.9f), col, c3(0, 0, 0), 0.5f);
        for (float y = 3; y < h - 2; y += 3.6f) for (float xx = x - w * 0.5f + 1.0f; xx < x + w * 0.5f - 1.0f; xx += 2.2f) if (hash2((int)(xx * 3) + row, (int)(y * 2) + i) < 0.55f) { C3 wc = hash2((int)(xx * 7), (int)y) < 0.7f ? K(0xffc878) : K(0xa8d0ff); quad(v3(xx, y, z - w * 0.45f - 0.05f), v3(xx + 1.0f, y, z - w * 0.45f - 0.05f), v3(xx + 1.0f, y + 1.5f, z - w * 0.45f - 0.05f), v3(xx, y + 1.5f, z - w * 0.45f - 0.05f), wc, wc); }
        if (hash2(i, row + 20) < 0.5f) { cyl(v3(x, h, z), 0.4f, 0.2f, 12, 5, K(0x383448), c3(0, 0, 0), 0.1f, 0); glow(v3(x, h + 12, z), 1.4f, K(0xff5040), 1.2f); } else box(v3(x, h + 0.5f, z), v3(w * 1.1f, 1.0f, w), K(0x6a627c), c3(0, 0, 0), 0.2f); }
    /* speeder lanes: bright streaks and tail-lights */
    for (int l = 0; l < 4; l++) for (int i = 0; i < 12; i++) { float x = -50 + 100 * hash2(i, l), y = 18 + l * 14, z = 30 + 14 * i; glow_beam(v3(x, y, z), v3(x + 8, y, z), 0.5f, i & 1 ? K(0xff8040) : K(0xfff0c0), 0.9f, 6); }
    glow_flush(); }
static void s_naboo(void) { reset(12); std_fog(0xd8dcc8, 0.0042f); cam_set(v3(0, 6, -28), 0, -0.04f, 900); sky(K(0x5890d8), K(0xe8f0f0), K(0xc8d4b8), 0.52f, 0.85f); sun_disc(940, 220, 26, K(0xfffbe8), K(0xfff0c0)); cloud_layer(0.06f, 0.4f, 80, 0.4f, K(0xffffff), 4, 0.8f);
    terrain(-170, 170, 40, 220, 40, 30, ({ float f(float x, float z) { return 6.0f * fbm(x * 0.03f, z * 0.03f, 4) - 2; } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.8f + 0.06f * y; return c3(0.4f * s, 0.62f * s, 0.34f * s); } f; }));
    /* sandstone towers with green copper domes and brass trim, tall arched colonnade, waterfall plunge behind */
    for (int i = 0; i < 11; i++) { float x = -100 + 20 * i + 4 * hash2(i, 1), z = 95 + 40 * hash2(i, 2), h = 26 + 38 * hash2(i, 3), w = 7 + 4 * hash2(i, 4); cyl(v3(x, 0, z), w, w * 0.9f, h, 14, K(0xe2d2a8), c3(0, 0, 0), 0.35f, 0); cyl(v3(x, h, z), w * 1.1f, w * 1.1f, 1.0f, 14, K(0xc8a850), c3(0, 0, 0), 0.1f, 1); sphere(v3(x, h + 1, z), v3(w * 0.95f, w * 1.05f, w * 0.95f), 7, 14, K(0x3c9a78), c3(0, 0, 0), 1); cyl(v3(x, h + 1 + w * 1.05f, z), 0.3f, 0.1f, 5, 6, K(0xc8a850), c3(0, 0, 0), 0.1f, 0);
        for (int w2 = 0; w2 < 6; w2++) box(v3(x, 6 + w2 * (h - 8) / 6, z - w * 0.96f), v3(1.4f, 2.4f, 0.3f), K(0x6a8a8a), c3(0, 0, 0), 0); }
    box(v3(0, 6, 68), v3(130, 12, 4), K(0xe8dcb4), c3(0, 0, 0), 0.3f); for (int i = 0; i < 20; i++) { float x = -62 + 6.5f * i; cyl(v3(x, 0, 64), 1.2f, 1.1f, 12, 12, K(0xf0e6c4), c3(0, 0, 0), 0.3f, 1); sphere(v3(x + 3.25f, 9, 64), v3(3.2f, 4, 1), 5, 10, K(0x8ab8b0), c3(0, 0, 0), 1); }
    for (int i = 0; i < 3; i++) { float x = -60 + 60 * i; for (int k = 0; k < 8; k++) quadg(v3(x - 2, 38, 145), v3(x + 2, 38, 145), v3(x + 2.6f, 0, 143), v3(x - 2.6f, 0, 143), K(0xffffff), K(0xffffff), K(0xd8f0ff), K(0xd8f0ff), c3(0.1f, 0.12f, 0.14f)); }
    floor_tiles(-50, 50, -6, 40, 0, 5, K(0xe2d6b8), K(0xd6caa8), K(0x9a8e72)); glow_flush(); }
static void s_kashyyyk(void) { reset(13); std_fog(0x4a7a58, 0.0075f); cam_set(v3(0, 7, -28), 0, -0.02f, 900); sky(K(0x7ab0a0), K(0xd8f0c8), K(0x486a48), 0.5f, 0.9f);
    terrain(-110, 110, -14, 160, 40, 40, ({ float f(float x, float z) { return 2.0f * fbm(x * 0.06f, z * 0.06f, 4) - 4; } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.7f + 0.1f * y; return c3(0.22f * s, 0.42f * s, 0.24f * s); } f; }));
    /* wroshyr trunks: colossal, with spiralling buttress ribs, platform rings and rope-hung Wookiee huts */
    for (int i = 0; i < 12; i++) { float x = -88 + 16 * i + 4 * hash2(i, 1), z = 40 + 90 * hash2(i, 2), r = 6 + 4 * hash2(i, 3); cyl(v3(x, -6, z), r * 1.5f, r, 10, 14, K(0x4a3622), c3(0, 0, 0), 0.5f, 0); cyl(v3(x, 4, z), r, r * 0.8f, 110, 14, cmul(K(0x5c4228), 0.8f + 0.4f * hash2(i, 5)), c3(0, 0, 0), 0.3f, 0);
        for (int k = 0; k < 6; k++) { float a = k * 1.0472f; box(v3(x + cosf(a) * r, 40, z - sinf(a) * r), v3(0.9f, 80, 0.9f), K(0x46301c), c3(0, 0, 0), 0.4f); }
        for (int p = 0; p < 3; p++) { float py = 16 + 24 * p + 5 * hash2(i, p + 7); cyl(v3(x, py, z), r * 2.0f, r * 2.0f, 1.0f, 14, K(0x6a4c30), c3(0, 0, 0), 0.4f, 1); sphere(v3(x + r * 0.9f, py + 1, z - 2), v3(3.4f, 2.8f, 3.4f), 5, 10, K(0x8a6a44), c3(0, 0, 0), 1); glow(v3(x + r * 0.9f, py + 2, z - 5), 1.1f, K(0xffc070), 1); } sphere(v3(x, 118, z), v3(r * 4, 10, r * 4), 5, 12, K(0x2c5a34), c3(0, 0, 0), 0); }
    for (int i = 0; i < 12; i++) { float x = -80 + 14 * i; glow_beam(v3(x, 110, 20), v3(x + 8, 4, 90), 4.5f, K(0xf0ffc0), 0.14f, 6); } glow_flush(); }
static void s_jedha(void) { reset(14); std_fog(0xe0c898, 0.0055f); cam_set(v3(0, 6, -28), 0, -0.03f, 900); sky(K(0x5a7ab0), K(0xf2deb4), K(0xd8b880), 0.5f, 0.9f); cloud_layer(0.05f, 0.3f, 110, 0.3f, K(0xffeccc), 8, 0.35f);
    terrain(-130, 130, -10, 150, 46, 46, ({ float f(float x, float z) { return 4.0f * fbm(x * 0.04f, z * 0.05f, 4); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.8f + 0.08f * y; return c3(0.84f * s, 0.7f * s, 0.5f * s); } f; }));
    /* sandstone old city: stacked blocks, flat roofs, a stepped temple dome, and the Star Destroyer hanging overhead */
    for (int i = 0; i < 26; i++) { float x = -92 + 7.4f * i + 2 * hash2(i, 1), z = 50 + 42 * hash2(i, 2), w = 5 + 5 * hash2(i, 3), h = 6 + 18 * hash2(i, 4); box(v3(x, h * 0.5f, z), v3(w, h, w), cmul(K(0xdac8a0), 0.8f + 0.3f * hash2(i, 5)), c3(0, 0, 0), 0.4f); box(v3(x, h + 0.5f, z), v3(w * 1.1f, 1.0f, w * 1.1f), K(0xc8b488), c3(0, 0, 0), 0.2f); if (hash2(i, 9) < 0.4f) box(v3(x, h * 0.35f, z - w * 0.5f - 0.1f), v3(w * 0.22f, h * 0.4f, 0.3f), K(0x3a2c1c), c3(0, 0, 0), 0); }
    for (int t = 0; t < 5; t++) box(v3(0, 4 + t * 7, 120), v3(60 - t * 10, 8, 40 - t * 6), cmul(K(0xe0cea6), 0.95f - 0.03f * t), c3(0, 0, 0), 0.4f); sphere(v3(0, 36, 120), v3(11, 9, 11), 8, 16, K(0xf0e2bc), c3(0, 0, 0), 1); glow(v3(0, 48, 110), 3, K(0x80c8ff), 1.2f);
    { V3 c = v3(30, 58, 175); box(c, v3(120, 6, 36), K(0x8a909c), c3(0, 0, 0), 0.3f); for (int k = 1; k < 6; k++) box(vadd(c, v3(0, 2.0f * k, 0)), v3(120 - 17 * k, 2.6f, 36 - 5.6f * k), K(0x7c828e), c3(0, 0, 0), 0.2f); box(vadd(c, v3(52, 9, 0)), v3(10, 12, 12), K(0x70767f), c3(0, 0, 0), 0.2f); for (int e = 0; e < 3; e++) glow(vadd(c, v3(60, 4 + e * 2.5f, -17)), 3.0f, K(0x90c0ff), 0.9f); }
    glow_flush(); }
static void s_dagobah(void) { reset(15); std_fog(0x52644a, 0.012f); cam_set(v3(0, 5, -24), 0, -0.01f, 900); sky(K(0x3a4a3a), K(0x7c8c6c), K(0x2a362a), 0.5f, 1); cloud_layer(0.0f, 0.6f, 70, 0.35f, K(0x8a9a80), 14, 0.5f);
    terrain(-90, 90, -14, 120, 40, 40, ({ float f(float x, float z) { return 0.8f * fbm(x * 0.1f, z * 0.1f, 4) - 1; } f; }), ({ C3 f(float x, float z, float y) { float w = fbm(x * 0.08f + 9, z * 0.08f, 3); (void)y; return w < 0.42f ? c3(0.10f, 0.16f, 0.12f) : c3(0.20f, 0.26f, 0.14f); } f; }));
    /* gnarled mangrove trees with arching buttress roots, hanging vines, mist banks and Yoda's mud hut */
    for (int i = 0; i < 20; i++) { float x = -80 + 8.4f * i + 3 * hash2(i, 1), z = 28 + 70 * hash2(i, 2), r = 1.6f + 1.8f * hash2(i, 3), h = 28 + 26 * hash2(i, 4); cyl(v3(x, 0, z), r, r * 0.6f, h, 8, K(0x3c3022), c3(0, 0, 0), 0.5f, 0);
        for (int k = 0; k < 6; k++) { float a = k * 1.0472f + hash2(i, k); V3 b = v3(x + cosf(a) * r * 3.4f, 0, z + sinf(a) * r * 3.4f), t = v3(x + cosf(a) * r * 0.6f, 5 + 3 * hash2(k, i), z + sinf(a) * r * 0.6f); cyl(b, r * 0.45f, r * 0.2f, t.y, 6, K(0x32281c), c3(0, 0, 0), 0.4f, 0); box(vadd(t, v3(cosf(a) * 0.5f, -1, 0)), v3(0.4f, 0.4f, 0.4f), K(0x32281c), c3(0, 0, 0), 0); }
        sphere(v3(x, h, z), v3(r * 6, 6, r * 6), 5, 10, K(0x2c4a2c), c3(0, 0, 0), 0); for (int v = 0; v < 6; v++) cyl(v3(x + (hash2(v, i) - 0.5f) * r * 8, h - 10 * hash2(i, v + 3), z), 0.12f, 0.1f, 10 * hash2(i, v + 3), 4, K(0x2a4a28), c3(0, 0, 0), 0, 0); }
    sphere(v3(38, 0, 50), v3(6, 5.2f, 6), 6, 12, K(0x6a5a40), c3(0, 0, 0), 1); box(v3(38, 1.6f, 44.2f), v3(2, 3, 0.4f), K(0x1c1812), c3(0, 0, 0), 0); glow(v3(38, 2, 43.5f), 3.2f, K(0xffc070), 0.7f);
    for (int i = 0; i < 10; i++) glow(v3(-70 + 16 * i, 1.5f, 30 + 40 * hash2(i, 1)), 22, K(0x9ab096), 0.3f); glow_flush(); }
static void s_barge(void) { reset(16); std_fog(0xf2d098, 0.0045f); cam_set(v3(0, 6, -28), 0, -0.04f, 900); sky(K(0x4a78c0), K(0xf8e0a8), K(0xe8c080), 0.5f, 0.8f); sun_disc(780, 255, 30, K(0xfffae0), K(0xffd890)); cloud_layer(0.05f, 0.3f, 120, 0.3f, K(0xfff0d4), 7, 0.3f);
    terrain(-130, 130, -10, 160, 50, 50, ({ float f(float x, float z) { return 4.0f * fbm(x * 0.035f, z * 0.05f, 4) + 1.0f * sinf(z * 0.13f); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.8f + 0.07f * y; return c3(0.95f * s, 0.76f * s, 0.46f * s); } f; }));
    /* the Great Pit of Carkoon: sunken bowl with a toothed mouth and tentacle stubs */
    cyl(v3(-30, 3.2f, 78), 22, 4, 2.4f, 28, K(0x6a3a22), K(0x100804), 0.2f, 1); for (int k = 0; k < 20; k++) { float a = k * 0.314f; cyl(v3(-30 + sinf(a) * 8.5f, 5.0f, 78 - cosf(a) * 8.5f), 0.6f, 0, 3.6f, 5, K(0xf0e6c8), c3(0, 0, 0), 0.2f, 0); } glow(v3(-30, 5.4f, 78), 9, K(0x2a0a04), 0.8f);
    /* Jabba's sail barge: long dark-wood hull, tall rear deck, three triangular sails, hovering over the dunes */
    box(v3(34, 14, 112), v3(60, 6, 16), K(0x40342c), c3(0, 0, 0), 0.4f); box(v3(18, 20, 112), v3(22, 8, 13), K(0x4c3c30), c3(0, 0, 0), 0.3f); for (int k = 0; k < 8; k++) box(v3(8 + k * 7, 18, 103.8f), v3(0.4f, 3.6f, 0.3f), K(0x2a2018), c3(0, 0, 0), 0);
    for (int s = 0; s < 3; s++) { float x = 34 + s * 14; quadg(v3(x, 17, 112), v3(x + 8, 17, 112), v3(x + 2.5f, 52 - s * 6, 112), v3(x + 1.5f, 52 - s * 6, 112), K(0xe8d8b4), K(0xd8c8a0), K(0xc8b888), K(0xc8b888), c3(0, 0, 0)); cyl(v3(x + 1.5f, 17, 112), 0.25f, 0.2f, 35 - s * 6, 5, K(0x30261c), c3(0, 0, 0), 0.1f, 0); }
    box(v3(10, 12, 112), v3(6, 3, 8), K(0x38302a), c3(0, 0, 0), 0.2f); glow(v3(4, 14, 108), 1.4f, K(0xff8040), 1.0f);
    for (int i = 0; i < 4; i++) { float x = 40 - 22 * i, z = 60 + 8 * i; box(v3(x, 4, z), v3(10, 1.2f, 3), K(0x5a4638), c3(0, 0, 0), 0.3f); box(v3(x + 5, 4.6f, z), v3(1.4f, 2.6f, 0.4f), K(0x4a3a2c), c3(0, 0, 0), 0); } glow_flush(); }
static void s_yavin(void) { reset(17); std_fog(0x8aa890, 0.0068f); cam_set(v3(0, 6, -28), 0, -0.02f, 900); sky(K(0xd88850), K(0xf8d8a0), K(0x6a8a5a), 0.5f, 0.9f);
    /* the gas giant Yavin: huge banded orange disc low in the sky */
    for (int y = 0; y < BH * 0.55f; y++) for (int x = 0; x < BW; x++) { float dx = (x - 420) / 330.0f, dy = (y - 270) / 330.0f, d = dx * dx + dy * dy; if (d > 1) continue; float band = 0.5f + 0.5f * sinf(dy * 16 + 2 * fbm(x * 0.02f, y * 0.1f, 3)); float shade = 0.5f + 0.5f * (1 - d) * (0.6f + 0.4f * (-dx + 0.3f)); C3 c = cmix(K(0xe89850), K(0xb85a2c), band); float *p = FB + ((size_t)y * BW + x) * 3; p[0] = c.r * shade * 1.1f; p[1] = c.g * shade * 1.1f; p[2] = c.b * shade * 1.1f; }
    cloud_layer(0.05f, 0.3f, 100, 0.3f, K(0xffe0b0), 15, 0.25f);
    terrain(-120, 120, -10, 160, 44, 44, ({ float f(float x, float z) { return 2.4f * fbm(x * 0.05f, z * 0.05f, 4); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.7f + 0.1f * y; return c3(0.18f * s, 0.34f * s, 0.18f * s); } f; }));
    trees_rows(40, 90, 40, 110, 10, 24, 0.9f, K(0x4a3a28), K(0x2c6a30), 0);
    /* Massassi temple: stepped stone pyramid with a flat crown, central stair, side torches and the hangar mouth */
    for (int t = 0; t < 8; t++) box(v3(0, 3 + t * 6, 124), v3(86 - t * 9.5f, 6.2f, 62 - t * 7), cmul(K(0x8a8a76), 0.9f - 0.015f * t), c3(0, 0, 0), 0.45f); box(v3(0, 51, 124), v3(14, 3, 12), K(0x9a9a84), c3(0, 0, 0), 0.2f);
    for (int t = 0; t < 8; t++) box(v3(0, 3 + t * 6, 92.6f - t * 3.3f), v3(8, 6.2f, 1), K(0xa0a08a), c3(0, 0, 0), 0.3f); box(v3(0, 5, 92.4f), v3(14, 9, 0.5f), K(0x24241c), c3(0, 0, 0), 0); glow(v3(0, 5, 92), 6, K(0xffd890), 0.7f);
    for (int s = -1; s <= 1; s += 2) glow(v3(s * 9, 54, 92), 1.2f, K(0xff9030), 1.2f);
    for (int i = 0; i < 30; i++) { float x = (rnd() * 2 - 1) * 70, z = 8 + 30 * rnd(); sphere(v3(x, 1.1f, z), v3(2.4f, 1.2f, 1.6f), 4, 8, cmul(K(0x3a7a34), 0.7f + 0.5f * rnd()), c3(0, 0, 0), 1); } glow_flush(); }
static void s_scarif(void) { reset(18); std_fog(0xa8d0e0, 0.0045f); cam_set(v3(0, 6, -28), 0, -0.04f, 900); sky(K(0x3a88d0), K(0xe8f4f8), K(0xb8e0e8), 0.52f, 0.8f); sun_disc(940, 210, 26, K(0xffffff), K(0xfff0d0)); cloud_layer(0.05f, 0.4f, 90, 0.4f, K(0xffffff), 16, 0.7f);
    /* turquoise lagoon, white sand beach, palms, citadel tower rising in the distance with its shield-gate arc */
    terrain(-170, 170, -10, 100, 40, 30, ({ float f(float x, float z) { return z < 36 ? 0.5f * fbm(x * 0.06f, z * 0.06f, 3) : -1.2f; } f; }), ({ C3 f(float x, float z, float y) { (void)x; if (z < 36) return c3(0.95f, 0.92f, 0.78f); float s = 0.85f + 0.1f * sinf(z * 0.3f + x * 0.1f); (void)y; return c3(0.16f * s, 0.62f * s, 0.7f * s); } f; }));
    mountains(150, 190, 40, 0.04f, K(0x4a8a6a), K(0x88b898), 4, 0);
    for (int i = 0; i < 14; i++) { float x = -80 + 12 * i + 4 * hash2(i, 1), z = 12 + 18 * hash2(i, 2), h = 9 + 5 * hash2(i, 3); cyl(v3(x, 0, z), 0.55f, 0.35f, h, 6, K(0x6a4e2e), c3(0, 0, 0), 0.3f, 0); for (int f = 0; f < 7; f++) { float a = f * 0.8976f; box(v3(x + cosf(a) * 2.2f, h - 0.4f - 0.3f * (f & 1), z + sinf(a) * 2.2f), v3(4.4f, 0.4f, 0.8f), K(0x2c7a34), c3(0, 0, 0), 0.2f); } }
    cyl(v3(0, 0, 160), 11, 7, 120, 16, K(0xe0e6ea), c3(0, 0, 0), 0.3f, 0); for (int k = 0; k < 6; k++) cyl(v3(0, 18 + k * 17, 160), 14 - k, 14 - k, 2.2f, 16, K(0xf4f6f8), c3(0, 0, 0), 0.2f, 1); sphere(v3(0, 120, 160), v3(10, 6, 10), 6, 12, K(0xdfe4e8), c3(0, 0, 0), 1); glow(v3(0, 130, 160), 2.4f, K(0xff7050), 1.2f);
    for (int a = 0; a < 40; a++) { float t = a / 39.0f * 3.1416f; glow(v3(-70 * cosf(t), 22 + 70 * sinf(t), 150), 2.5f, K(0x90d0ff), 0.7f); }
    glow_flush(); }
static void s_starkiller(void) { reset(19); std_fog(0x3a4858, 0.0068f); cam_set(v3(0, 7, -30), 0, -0.04f, 900); sky(K(0x242e3c), K(0xe0c0a8), K(0x8a6a60), 0.5f, 1); sun_disc(600, 300, 44, K(0xffe8c0), K(0xff7030)); glow_beam(v3(0, 260, 230), v3(600 * 0.1f, 40, 150), 14, K(0xff5030), 0.3f, 12);
    terrain(-140, 140, -10, 170, 50, 50, ({ float f(float x, float z) { return 2.0f * fbm(x * 0.04f, z * 0.04f, 4); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.84f + 0.1f * y; return c3(0.88f * s, 0.9f * s, 0.96f * s); } f; }));
    /* snowy pine forest at dusk; the base: dark angular towers, trench channels and the oscillator ring */
    trees_rows(70, 100, 20, 120, 12, 28, 0.8f, K(0x3a2c22), K(0x1c4a34), 1);
    for (int i = 0; i < 6; i++) { float x = -80 + 28 * i, z = 130 + 14 * hash2(i, 2), h = 40 + 36 * hash2(i, 3); box(v3(x, h * 0.5f, z), v3(14, h, 12), K(0x3a424c), c3(0, 0, 0), 0.5f); box(v3(x, h + 1, z), v3(18, 2, 14), K(0x4a525e), c3(0, 0, 0), 0.2f); for (int w = 0; w < 5; w++) glow(v3(x, 8 + w * h / 6, z - 6.1f), 1.0f, K(0xff9060), 1.0f); }
    cyl(v3(60, 0, 140), 22, 20, 30, 24, K(0x353d47), c3(0, 0, 0), 0.4f, 1); cyl(v3(60, 30, 140), 16, 6, 4, 24, K(0x2a323c), K(0x401810), 0.2f, 1); glow(v3(60, 34, 140), 18, K(0xff4020), 0.9f);
    for (int i = 0; i < 300; i++) { int x = (int)(rnd() * BW), y = (int)(rnd() * BH); float *p = FB + ((size_t)y * BW + x) * 3; p[0] += 0.4f; p[1] += 0.42f; p[2] += 0.5f; } glow_flush(); }
static void s_takodana(void) { reset(20); std_fog(0x6a8a6a, 0.0072f); cam_set(v3(0, 6, -28), 0, -0.03f, 900); sky(K(0x4a7ab8), K(0xdcead0), K(0x7a9a78), 0.5f, 0.9f); cloud_layer(0.05f, 0.4f, 90, 0.4f, K(0xffffff), 17, 0.6f);
    terrain(-130, 130, -10, 170, 46, 46, ({ float f(float x, float z) { return 3.0f * fbm(x * 0.04f, z * 0.05f, 4) - (z > 60 && fabsf(x) < 60 ? 2.2f : 0); } f; }), ({ C3 f(float x, float z, float y) { (void)x; if (z > 62 && fabsf(x) < 56) return c3(0.14f, 0.36f, 0.42f); float s = 0.7f + 0.1f * y; (void)z; return c3(0.22f * s, 0.44f * s, 0.2f * s); } f; }));
    trees_rows(60, 110, 12, 110, 10, 22, 0.9f, K(0x4a3a28), K(0x2e6a34), 0);
    /* Maz's castle on the lake shore: weathered grey stone keep, round windows, arched hall, stepped roofs, warm light */
    box(v3(0, 9, 130), v3(46, 18, 18), K(0x8a8a84), c3(0, 0, 0), 0.4f); box(v3(-18, 17, 130), v3(14, 34, 14), K(0x92928c), c3(0, 0, 0), 0.4f); box(v3(18, 14, 130), v3(14, 28, 14), K(0x92928c), c3(0, 0, 0), 0.4f); sphere(v3(0, 18, 130), v3(14, 6, 9), 5, 12, K(0x7a7a74), c3(0, 0, 0), 1);
    for (int k = 0; k < 6; k++) { glow(v3(-20 + k * 8, 10, 120.6f), 1.3f, K(0xffd890), 1.1f); } for (int k = 0; k < 3; k++) { glow(v3(-18, 18 + k * 7, 122.6f), 1.0f, K(0xffd890), 1.0f); glow(v3(18, 14 + k * 6, 122.6f), 1.0f, K(0xffd890), 1.0f); }
    box(v3(0, 4, 120.6f), v3(10, 8, 0.6f), K(0x2c2418), K(0x302010), 0); glow_flush(); }
static void s_mandalore(void) { reset(21); std_fog(0xa8b0c0, 0.0052f); cam_set(v3(0, 6, -30), 0, -0.04f, 900); sky(K(0x2c3250), K(0x8c96b2), K(0x585e78), 0.5f, 1); cloud_layer(0.05f, 0.45f, 90, 0.4f, K(0x8a92aa), 18, 0.55f);
    terrain(-140, 140, -10, 170, 50, 50, ({ float f(float x, float z) { return 3.0f * fbm(x * 0.04f, z * 0.045f, 4); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.72f + 0.1f * y; return c3(0.6f * s, 0.54f * s, 0.5f * s); } f; }));
    /* Sundari: glassy domes joined by arched walkways, dark ruined shells, beskar-grey towers */
    for (int i = 0; i < 6; i++) { float x = -90 + 36 * i + 6 * hash2(i, 1), z = 85 + 35 * hash2(i, 2), r = 14 + 10 * hash2(i, 3); sphere(v3(x, 0, z), v3(r, r * 0.82f, r), 8, 18, cmix(K(0x9ab8d0), K(0x6a8aa8), hash2(i, 5)), K(0x081018), 1); for (int k = 0; k < 6; k++) { float a = k * 1.0472f; box(v3(x + cosf(a) * r * 0.55f, r * 0.45f, z + sinf(a) * r * 0.55f), v3(0.5f, r * 0.9f, 0.5f), K(0x5a6678), c3(0, 0, 0), 0.2f); } cyl(v3(x, 0, z), r * 1.02f, r * 1.02f, 1.4f, 18, K(0x606a7a), c3(0, 0, 0), 0.3f, 1);
        box(v3(x + 22, 5, z), v3(24, 1.2f, 3), K(0x78828e), c3(0, 0, 0), 0.2f); box(v3(x + 6, 17 + r * 0.5f, z + 22), v3(5, 30, 5), K(0x4a5262), c3(0, 0, 0), 0.4f); glow(v3(x + 6, 33 + r * 0.5f, z + 22), 1.6f, K(0xa0d8ff), 1.2f); }
    for (int i = 0; i < 9; i++) { float x = -72 + 18 * i, z = 40 + 25 * hash2(i, 4), h = 6 + 12 * hash2(i, 5); box(v3(x, h * 0.5f, z), v3(7, h, 6), K(0x403c44), c3(0, 0, 0), 0.5f); box(v3(x + 1, h * 0.8f, z), v3(3, h * 0.4f, 6.2f), K(0x2c2830), c3(0, 0, 0), 0); } glow_flush(); }
static void s_exegol(void) { reset(22); std_fog(0x2a1830, 0.0075f); cam_set(v3(0, 7, -30), 0, -0.04f, 900); sky(K(0x0a0612), K(0x4c2a5c), K(0x1a1020), 0.5f, 1.2f); cloud_layer(0.0f, 0.5f, 70, 0.45f, K(0x1a1024), 19, 0.9f); stars_sky(80, 0.2f);
    terrain(-140, 140, -10, 170, 50, 50, ({ float f(float x, float z) { return 3.5f * fbm(x * 0.05f, z * 0.05f, 4); } f; }), ({ C3 f(float x, float z, float y) { (void)x; (void)z; float s = 0.6f + 0.1f * y; return c3(0.16f * s, 0.12f * s, 0.2f * s); } f; }));
    /* jagged Sith citadel: spires, broken arches, a vast obelisk with ember glow, wreck-strewn fleet silhouettes under red lightning */
    for (int i = 0; i < 16; i++) { float x = -100 + 13 * i + 5 * hash2(i, 1), z = 60 + 60 * hash2(i, 2), h = 20 + 60 * hash2(i, 3); cyl(v3(x, 0, z), 4 + 3 * hash2(i, 4), 0.2f, h, 5, K(0x1c1424), K(0x080410), 0.4f, 0); if (hash2(i, 7) < 0.4f) glow(v3(x, h * 0.5f, z - 3), 2.6f, K(0xc03040), 0.9f); }
    box(v3(0, 36, 140), v3(70, 72, 28), K(0x1a1220), c3(0, 0, 0), 0.5f); cyl(v3(0, 72, 140), 18, 0.8f, 56, 6, K(0x201628), c3(0, 0, 0), 0.3f, 0); for (int k = 0; k < 8; k++) glow(v3(-28 + k * 8, 10 + 8 * (k & 1), 125.6f), 2.0f, K(0xff3040), 1.0f);
    for (int s = -1; s <= 1; s += 2) { box(v3(s * 40, 14, 100), v3(5, 28, 5), K(0x241a2c), c3(0, 0, 0), 0.4f); } box(v3(0, 29, 100), v3(86, 5, 5), K(0x241a2c), c3(0, 0, 0), 0.3f);
    for (int i = 0; i < 4; i++) { float x = -60 + 40 * i, y = 95 + 14 * (i & 1), z = 190; box(v3(x, y, z), v3(48, 3, 22), K(0x2a2430), c3(0, 0, 0), 0.3f); box(v3(x + 18, y + 3, z), v3(10, 5, 8), K(0x30283a), c3(0, 0, 0), 0.2f); glow(v3(x + 22, y + 1, z - 10), 1.8f, K(0xff6040), 1.2f); }
    for (int b = 0; b < 5; b++) { float x = -80 + 40 * b + 10 * hash2(b, 4); glow_beam(v3(x, 190, 220), v3(x + 14 * (hash2(b, 6) - 0.5f), 4, 150), 3, K(0xff3a50), 0.9f, 22); glow_beam(v3(x, 190, 220), v3(x + 14 * (hash2(b, 6) - 0.5f), 4, 150), 1.2f, K(0xffffff), 0.8f, 22); }
    glow_flush(); }

/* 22: the Jedi Temple Council Chamber at sunset: round marble floor with a golden medallion, tall silver piers, the great windows over Coruscant, hovering council seats */
static void s_temple(void) { reset(23); std_fog(0xe8b890, 0.0034f); cam_set(v3(0, 7, -28), 0, -0.03f, 900);
    sky(K(0x7a3c70), K(0xf2a468), K(0xe89a60), 0.56f, 0.8f); sun_disc(860, 250, 34, K(0xfff2cc), K(0xffc08a)); cloud_layer(0.1f, 0.5f, 90, 0.35f, K(0xffc090), 7, 0.55f);
    for (int i = 0; i < 46; i++) { float x = -150 + 6.8f * i + 3 * hash2(i, 1), z = 150 + 120 * hash2(i, 2), h = 12 + 50 * hash2(i, 3), w = 5 + 6 * hash2(i, 4);
        building(x, z, w, w * 0.9f, h, cmul(K(0x6a5870), 0.6f + 0.5f * hash2(i, 5)), K(0xffd890), 0.35f); if (hash2(i, 6) < 0.3f) cyl(v3(x, h, z), 0.5f, 0.1f, 14, 6, K(0x887090), c3(0, 0, 0), 0.2f, 0); }
    for (int l = 0; l < 3; l++) for (int k = 0; k < 14; k++) glow(v3(-120 + 19 * k + 5 * l, 52 + 11 * l, 180 + 25 * l), 1.1f, K(0xffe0a0), 1.0f);
    floor_tiles(-80, 80, -10, 90, 0, 5, K(0xe2cfa8), K(0xd8c298), K(0xa08a5c));
    cyl(v3(0, 0.02f, 28), 30, 30, 0.2f, 40, K(0xd8b868), c3(0, 0, 0), 0.2f, 1); cyl(v3(0, 0.25f, 28), 26, 26, 0.1f, 40, K(0xe8cf88), c3(0, 0, 0), 0.1f, 1); cyl(v3(0, 0.36f, 28), 12, 12, 0.1f, 36, K(0xb08040), c3(0, 0, 0), 0.2f, 1);
    for (int a = 0; a < 16; a++) { float an = a * 0.3927f; box(v3(sinf(an) * 19, 0.45f, 28 + cosf(an) * 19), v3(3.4f, 0.1f, 1.0f), K(0xb88848), c3(0, 0, 0), 0.1f); }
    for (int p = -2; p <= 2; p++) { float x = p * 38; box(v3(x, 34, 110), v3(8, 76, 6), K(0xa8a4a8), c3(0, 0, 0), 0.4f); box(v3(x, 70, 110), v3(10, 3, 7), K(0xc8c0b0), c3(0, 0, 0), 0.3f); }
    box(v3(0, 74, 110), v3(200, 6, 6), K(0xb0aaa8), c3(0, 0, 0), 0.3f);
    for (int s2 = -1; s2 <= 1; s2 += 2) { cyl(v3(s2 * 58, 0, 40), 6, 5, 95, 14, K(0xb4b0b0), c3(0, 0, 0), 0.35f, 1); cyl(v3(s2 * 58, 40, 40), 6.6f, 6.6f, 1.6f, 14, K(0xd8b060), c3(0, 0, 0), 0.2f, 1); cyl(v3(s2 * 58, 8, 40), 6.4f, 6.4f, 1.2f, 14, K(0xd8b060), c3(0, 0, 0), 0.2f, 1); }
    for (int k = -4; k <= 4; k++) { float x = k * 11, z = 66 + 3.5f * fabsf((float)k) * 0.5f; box(v3(x, 3, z), v3(8, 2, 7), K(0xd8d4cc), c3(0, 0, 0), 0.3f); box(v3(x, 8, z + 3.2f), v3(8, 9, 1.6f), K(0xd0ccc4), c3(0, 0, 0), 0.3f);
        box(v3(x, 5, z), v3(6.4f, 2.4f, 5.4f), K(0xb04838), c3(0, 0, 0), 0.2f); box(v3(x, 9, z + 2.5f), v3(6, 6.6f, 0.8f), K(0xa83c30), c3(0, 0, 0), 0.2f); }
    for (int b = -2; b <= 2; b++) glow_beam(v3(b * 38 + 19, 72, 108), v3(b * 38 + 19 - 34, 2, 30), 3.6f, K(0xffd098), 0.16f, 26);
    glow_flush(); }
/* 23: the same Temple on the night of Order 66: bronze pillars in smoke, fires burning at the far end, fallen clones and Jedi across the floor */
static void s_temple66(void) { reset(24); std_fog(0x5a2c24, 0.0058f); cam_set(v3(0, 7, -28), 0, -0.03f, 900);
    sky(K(0x2a1418), K(0x7a3020), K(0x4a2018), 0.54f, 0.7f); cloud_layer(0.0f, 0.6f, 60, 0.6f, K(0x3a2420), 5, 0.7f);
    for (int i = 0; i < 34; i++) { float x = -140 + 8.5f * i + 3 * hash2(i, 1), z = 170 + 100 * hash2(i, 2), h = 20 + 70 * hash2(i, 3), w = 5 + 6 * hash2(i, 4); building(x, z, w, w * 0.9f, h, cmul(K(0x2a1c20), 0.6f + 0.6f * hash2(i, 5)), K(0xffa060), 0.08f);
        if (hash2(i, 6) < 0.35f) glow_beam(v3(x, h, z), v3(x, h + 10 + 14 * hash2(i, 7), z), 2.6f, K(0xff7020), 0.9f, 10); }
    floor_tiles(-80, 80, -10, 100, 0, 6, K(0x4c3c36), K(0x40322e), K(0x8a5a30));
    for (int s2 = -1; s2 <= 1; s2 += 2) for (int r = 0; r < 2; r++) for (int i = 0; i < 6; i++) { float x = s2 * (36 + r * 28), z = 6 + 22 * i + 8 * r;
        cyl(v3(x, 0, z), 5.2f, 4.8f, 70, 14, K(0x8c5632), c3(0, 0, 0), 0.5f, 1); for (int b = 0; b < 3; b++) cyl(v3(x, 8 + b * 24, z), 5.6f, 5.6f, 2.4f, 14, K(0xc88a48), c3(0, 0, 0), 0.3f, 1);
        cyl(v3(x, 70, z), 6.2f, 6.2f, 3, 14, K(0x6a4028), c3(0, 0, 0), 0.4f, 1); }
    box(v3(0, 40, 210), v3(60, 90, 4), K(0xffb070), K(0xffb070), 0); glow(v3(0, 40, 207), 70, K(0xff9040), 0.7f);
    for (int b = -3; b <= 3; b++) glow_beam(v3(b * 8, 60, 205), v3(b * 22, 2, 60), 3.0f, K(0xff9850), 0.14f, 26);
    cyl(v3(-70, 0, 70), 7, 6, 4, 12, K(0x504038), c3(0, 0, 0), 0.4f, 1); cyl(v3(-70, 4, 70), 4.4f, 2.6f, 38, 10, K(0x6a5a50), c3(0, 0, 0), 0.5f, 1); sphere(v3(-70, 44, 70), v3(2.6f, 3, 2.6f), 6, 10, K(0x70605a), c3(0, 0, 0), 0);
    for (int i = 0; i < 26; i++) { float x = (rnd() * 2 - 1) * 34, z = 4 + rnd() * 86; int clone = rnd() < 0.62f;
        if (clone) { box(v3(x, 0.6f, z), v3(1.8f, 0.9f, 3.8f), K(0xd8d4cc), c3(0, 0, 0), 0.5f); box(v3(x, 0.45f, z - 0.2f), v3(1.5f, 0.5f, 3.2f), K(0x1c1c20), c3(0, 0, 0), 0.5f); sphere(v3(x, 1.0f, z + 2.3f), v3(0.9f, 0.9f, 0.9f), 5, 8, K(0xcfcac2), c3(0, 0, 0), 0); }
        else { box(v3(x, 0.4f, z), v3(2.2f, 0.7f, 4.4f), K(0x7a6040), c3(0, 0, 0), 0.5f); sphere(v3(x, 0.8f, z + 2.6f), v3(0.8f, 0.8f, 0.8f), 5, 8, K(0xc8a888), c3(0, 0, 0), 0); } }
    for (int i = 0; i < 6; i++) { float x = (rnd() * 2 - 1) * 60, z = 20 + rnd() * 120; glow_beam(v3(x, 0, z), v3(x, 7 + 4 * rnd(), z), 2.8f, K(0xff7020), 0.9f, 10); }
    for (int i = 0; i < 70; i++) glow(v3((rnd() * 2 - 1) * 80, 2 + rnd() * 60, 10 + rnd() * 160), 0.5f, K(0xff8030), 1.0f);
    glow_flush(); }

/* 24: Palpatine's office: a red wall with a curved window onto the Coruscant skyline, red carpet, a dais with a central disc, lamp pedestals and gold statues */
static void s_office(void) { reset(25); std_fog(0x6a3038, 0.0028f); cam_set(v3(0, 7, -28), 0, -0.02f, 900);
    sky(K(0x86b4dc), K(0xd2e6f6), K(0xb4cfe4), 0.58f, 0.8f); cloud_layer(0.05f, 0.5f, 110, 0.3f, K(0xf0f6ff), 3, 0.5f);
    for (int i = 0; i < 40; i++) { float x = -170 + 8.6f * i + 3 * hash2(i, 1), z = 150 + 140 * hash2(i, 2), h = 24 + 80 * hash2(i, 3), w = 5 + 7 * hash2(i, 4);
        building(x, z, w, w * 0.9f, h, cmul(K(0x8aa0b8), 0.7f + 0.4f * hash2(i, 5)), K(0xfff0c8), 0.25f); if (hash2(i, 6) < 0.3f) cyl(v3(x, h, z), 0.5f, 0.1f, 18, 6, K(0xa0b0c4), c3(0, 0, 0), 0.2f, 0); }
    for (int k = 0; k < 26; k++) { float x = -90 + 7.2f * k + 3 * hash2(k, 9), y = 22 + 16 * hash2(k, 10), z = 120 + 90 * hash2(k, 11); box(v3(x, y, z), v3(3.2f, 0.5f, 1.4f), K(0x54606c), K(0xffe0a0), 0.1f); }
    float wz = 66;                                                                                                            /* the back wall, with an oval window cut out of it */
    box(v3(0, 41, wz), v3(150, 12, 2.4f), K(0x7a1c2c), c3(0, 0, 0), 0.3f); box(v3(0, 4, wz), v3(150, 8, 2.4f), K(0x741828), c3(0, 0, 0), 0.3f);
    box(v3(-52, 22, wz), v3(46, 30, 2.4f), K(0x781a2a), c3(0, 0, 0), 0.3f); box(v3(52, 22, wz), v3(46, 30, 2.4f), K(0x781a2a), c3(0, 0, 0), 0.3f);
    box(v3(0, 8.6f, wz - 1.4f), v3(60, 1.2f, 1.2f), K(0x3a2a30), c3(0, 0, 0), 0.2f); box(v3(0, 25.4f, wz - 1.4f), v3(60, 1.2f, 1.2f), K(0x3a2a30), c3(0, 0, 0), 0.2f);
    box(v3(0, 47, 30), v3(180, 5, 90), K(0x3a2630), c3(0, 0, 0), 0.4f); box(v3(0, 43.5f, 52), v3(120, 2, 28), K(0x4a2a34), c3(0, 0, 0), 0.3f);
    floor_tiles(-90, 90, -16, 80, 0, 6, K(0x8c1830), K(0x82142c), K(0x601024));
    cyl(v3(0, 0.02f, 46), 22, 22, 0.25f, 40, K(0x52605e), c3(0, 0, 0), 0.3f, 1);
    for (int st = 0; st < 3; st++) cyl(v3(0, 0.2f + st * 1.2f, 46), 17 - st * 3.2f, 16 - st * 3.2f, 1.3f, 36, K(0x4a5656), c3(0, 0, 0), 0.3f, 1);
    cyl(v3(0, 3.7f, 46), 9, 9, 0.5f, 36, K(0x5a6a68), K(0xffd890), 0.15f, 1); cyl(v3(0, 4.15f, 46), 7.6f, 7.6f, 0.3f, 32, K(0x2a3636), c3(0, 0, 0), 0.2f, 1); glow(v3(0, 4.4f, 46), 8, K(0xffd890), 0.5f);
    for (int s2 = -1; s2 <= 1; s2 += 2) { for (int c = 0; c < 2; c++) { float x = s2 * (14 + c * 9); cyl(v3(x, 0, 56 + c * 2), 3.6f, 3.2f, 5.2f - c, 14, K(0x4e5a58), c3(0, 0, 0), 0.3f, 1); } }
    for (int s2 = -1; s2 <= 1; s2 += 2) { float x = s2 * 52;                                                              /* gold statues at the sides */
        cyl(v3(x, 0, 52), 3.4f, 3.0f, 3, 12, K(0x2e2a2c), c3(0, 0, 0), 0.4f, 1); cyl(v3(x, 3, 52), 2.2f, 1.2f, 18, 12, K(0x7a6a34), K(0x201808), 0.3f, 1); sphere(v3(x, 22, 52), v3(1.6f, 2.0f, 1.6f), 8, 12, K(0x8a7a3c), K(0x201808), 0);
        box(v3(x, 14, 51), v3(4.2f, 12, 1.2f), K(0x5a4c28), c3(0, 0, 0), 0.3f); box(v3(s2 * 62, 24, 40), v3(10, 52, 30), K(0x6e1626), c3(0, 0, 0), 0.4f); }
    for (int s2 = -1; s2 <= 1; s2 += 2) { float x = s2 * 30, z = 24;                                                         /* lamp pedestals with glowing disc shades */
        cyl(v3(x, 0, z), 2.6f, 2.0f, 2, 14, K(0x3a4244), c3(0, 0, 0), 0.3f, 1); cyl(v3(x, 2, z), 0.45f, 0.45f, 6, 8, K(0x2a2c30), c3(0, 0, 0), 0.2f, 1);
        cyl(v3(x, 8, z), 5.8f, 4.2f, 0.9f, 22, K(0x40464a), c3(0, 0, 0), 0.2f, 1); cyl(v3(x, 7.7f, z), 4.4f, 5.4f, 0.45f, 22, K(0xffe8b0), K(0xffe0a0), 0.05f, 1); glow(v3(x, 7.4f, z), 6.5f, K(0xffe0a0), 0.9f); }
    glow_beam(v3(0, 30, wz - 3), v3(0, 6, 46), 12, K(0xcfe0ff), 0.07f, 24);
    glow_flush(); }
/* 25: the Galactic Senate: a dome wall of hover-pods in curved rows, the Chancellor's pod on its platform, the tall central tower, a dark floor with a gold arc */
static void s_senate(void) { reset(26); std_fog(0x1a2030, 0.0030f); cam_set(v3(0, 16, -34), 0, -0.07f, 900);
    sky(K(0x06080e), K(0x10141e), K(0x161a24), 0.5f, 0.8f);
    for (int r = 0; r < 8; r++) { float y = 7 + r * 7.2f, R = 66 + r * 1.6f; int cnt = 15 + r;
        for (int k = 0; k < cnt; k++) { float an = (-1.05f + 2.1f * k / (float)(cnt - 1)); float x = sinf(an) * R * 1.05f, z = 42 + cosf(an) * R * 0.92f; if (z < 58) continue;
            float tilt = 0.0f; cyl(v3(x, y, z), 5.0f, 3.6f, 1.8f, 14, K(0x30343e), c3(0, 0, 0), 0.4f, 1); cyl(v3(x, y + 1.7f, z), 5.2f, 5.2f, 0.45f, 14, K(0xb4cef0), K(0xaed0ff), 0.05f, 1); cyl(v3(x, y + 2.1f, z), 4.0f, 4.0f, 0.3f, 14, K(0x1a1c24), c3(0, 0, 0), 0.2f, 1);
            box(v3(x, y + 3.0f, z + 2.2f), v3(2.6f, 2.0f, 1.0f), K(0x1c1e26), c3(0, 0, 0), 0.2f); (void)tilt; if (hash2(r * 41 + k, 3) < 0.4f) glow(v3(x, y + 1.6f, z - 5.4f), 1.2f, K(0xffc060), 0.9f); } }
    floor_tiles(-110, 110, -20, 90, 0, 7, K(0x22252c), K(0x1c1f26), K(0x101216));
    cyl(v3(0, 0.02f, 44), 52, 52, 0.3f, 52, K(0x1c1f26), c3(0, 0, 0), 0.3f, 1); cyl(v3(0, 0.34f, 44), 44, 44, 0.12f, 52, K(0xc8a24a), K(0x5a4018), 0.1f, 1); cyl(v3(0, 0.48f, 44), 43, 43, 0.12f, 52, K(0x1c1f26), c3(0, 0, 0), 0.2f, 1);
    cyl(v3(0, 0, 50), 17, 15, 3.4f, 36, K(0x474c58), c3(0, 0, 0), 0.4f, 1); cyl(v3(0, 3.4f, 50), 16, 16.4f, 1.4f, 36, K(0x585e6c), c3(0, 0, 0), 0.3f, 1); cyl(v3(0, 4.6f, 50), 12.6f, 12.6f, 0.6f, 36, K(0x14161c), c3(0, 0, 0), 0.3f, 1);
    for (int a = 0; a < 18; a++) { float an = a * 0.349f; box(v3(sinf(an) * 12.4f, 5.2f, 50 + cosf(an) * 12.4f), v3(3.6f, 0.4f, 0.8f), K(0xe8eef8), K(0xdfeaff), 0.05f); }
    box(v3(0, 10, 62), v3(5, 9, 3), K(0x2c3038), c3(0, 0, 0), 0.3f); box(v3(0, 13, 60.6f), v3(3.2f, 3.4f, 0.6f), K(0xc8503c), K(0xff8060), 0.1f);
    box(v3(-26, 40, 92), v3(3.6f, 80, 3.6f), K(0x14161c), c3(0, 0, 0), 0.3f); box(v3(-26, 40, 90.2f), v3(0.8f, 76, 0.4f), K(0xffa848), K(0xffa040), 0.05f); cyl(v3(-26, 80, 92), 4.6f, 3.4f, 4.4f, 14, K(0xc8ccd4), K(0x8aaaff), 0.2f, 1);
    for (int s2 = -1; s2 <= 1; s2 += 2) for (int c = 0; c < 2; c++) { float x = s2 * (46 + c * 26), z = 40 + c * 10; cyl(v3(x, 0, z), 9, 8, 3, 28, K(0x484d5a), c3(0, 0, 0), 0.4f, 1); cyl(v3(x, 3, z), 8.4f, 8.4f, 1.0f, 28, K(0x5a606e), c3(0, 0, 0), 0.3f, 1); cyl(v3(x, 4, z), 6.4f, 6.4f, 0.5f, 28, K(0x14161c), c3(0, 0, 0), 0.3f, 1); box(v3(x, 7.4f, z + 5), v3(4, 3, 1.4f), K(0x3a4048), K(0x203050), 0.2f); }
    glow_beam(v3(0, 95, 80), v3(0, 12, 56), 5, K(0xaac8ff), 0.12f, 30);
    glow_flush(); }
/* 26: the Emperor's throne room on the second Death Star: a dark octagonal hall, a panoramic window onto the forest moon, the raised throne and glowing wall ribs */
static void s_throne(void) { reset(27); std_fog(0x161424, 0.0036f); cam_set(v3(0, 8, -30), 0, -0.02f, 900);
    sky(K(0x020206), K(0x06060e), K(0x0a0a14), 0.5f, 0.8f); stars_sky(360, 0.95f);
    sphere(v3(40, 38, 330), v3(95, 95, 95), 22, 40, K(0x3c7a4c), K(0x0a1c10), 0); sphere(v3(40, 38, 328), v3(97, 97, 97), 14, 30, K(0x8ab8d0), K(0x0c1822), 1);
    sphere(v3(-90, 52, 300), v3(60, 60, 60), 20, 36, K(0x4c505a), K(0x08090c), 0); for (int k = 0; k < 6; k++) glow(v3(-90 + 18 * k, 50 + 3 * k, 240), 2.4f, K(0xffffff), 0.6f);
    float wz = 74;
    box(v3(0, 46, wz), v3(170, 10, 3), K(0x24242e), c3(0, 0, 0), 0.4f); box(v3(0, 2, wz), v3(170, 10, 3), K(0x22222c), c3(0, 0, 0), 0.4f);
    box(v3(-64, 24, wz), v3(42, 40, 3), K(0x26262f), c3(0, 0, 0), 0.4f); box(v3(64, 24, wz), v3(42, 40, 3), K(0x26262f), c3(0, 0, 0), 0.4f);
    for (int k = -3; k <= 3; k++) box(v3(k * 14, 25, wz - 1.2f), v3(1.4f, 36, 1.4f), K(0x1c1c24), c3(0, 0, 0), 0.3f);
    box(v3(-70, 24, 36), v3(6, 56, 90), K(0x20202a), c3(0, 0, 0), 0.4f); box(v3(70, 24, 36), v3(6, 56, 90), K(0x20202a), c3(0, 0, 0), 0.4f); box(v3(0, 52, 36), v3(150, 5, 100), K(0x1a1a22), c3(0, 0, 0), 0.4f);
    for (int k = 0; k < 7; k++) { float z = 6 + k * 10; for (int s2 = -1; s2 <= 1; s2 += 2) { box(v3(s2 * 64.5f, 24, z), v3(1.2f, 50, 2.0f), K(0x2e2e3a), c3(0, 0, 0), 0.3f); box(v3(s2 * 63.5f, 26, z), v3(0.5f, 40, 0.5f), K(0x6a9cff), K(0x4070ff), 0.05f); } }
    floor_tiles(-90, 90, -16, 78, 0, 6, K(0x2a2a34), K(0x24242e), K(0x12121a));
    box(v3(0, 0.1f, 40), v3(10, 0.1f, 76), K(0x3a3a48), K(0x1c2c50), 0.1f);
    box(v3(0, 2, 58), v3(34, 4, 18), K(0x2e2e3a), c3(0, 0, 0), 0.3f); box(v3(0, 5.2f, 61), v3(20, 2.4f, 11), K(0x34343f), c3(0, 0, 0), 0.3f); box(v3(0, 6.5f, 61), v3(21, 0.3f, 12), K(0x3a3a48), K(0x1a2a50), 0.1f);
    box(v3(0, 8.8f, 62), v3(5.4f, 2, 4.6f), K(0x14141c), c3(0, 0, 0), 0.2f); box(v3(0, 16.5f, 64), v3(6.6f, 16, 1.8f), K(0x121219), c3(0, 0, 0), 0.2f); box(v3(0, 25.6f, 64), v3(4.4f, 3, 1.4f), K(0x16161e), c3(0, 0, 0), 0.2f);
    for (int s2 = -1; s2 <= 1; s2 += 2) { float x = s2 * 18; cyl(v3(x, 0, 66), 2.0f, 1.8f, 14, 8, K(0x7a1018), c3(0, 0, 0), 0.4f, 1); sphere(v3(x, 14.8f, 66), v3(1.5f, 1.7f, 1.5f), 8, 10, K(0x6a0c14), c3(0, 0, 0), 0); cyl(v3(x, 11, 64), 0.4f, 0.4f, 5, 6, K(0x302020), c3(0, 0, 0), 0.2f, 1); }
    glow_beam(v3(0, 36, wz - 4), v3(0, 8, 56), 14, K(0x6a8aff), 0.02f, 24); for (int k = -3; k <= 3; k++) glow(v3(k * 14, 8, wz - 2), 5, K(0x6a9cff), 0.3f);
    glow_flush(); }
/* 27: the Cloud City reactor shaft: a catwalk over a huge shaft ringed with pipes and glowing rungs, a central reactor column, hot orange and pink light from below */
static void s_reactor(void) { reset(28); std_fog(0x7a3a40, 0.0042f); cam_set(v3(0, 9, -30), 0, -0.04f, 900);
    sky(K(0x240c30), K(0xc4584a), K(0xffb070), 0.6f, 1.0f);
    for (int k = 0; k < 12; k++) { float y = -30 + 9 * k; box(v3(0, y, 110), v3(150, 1.6f, 3.4f), K(0x585464), K(0x5a2a1a), 0.3f); box(v3(0, y + 0.9f, 108), v3(146, 0.4f, 0.4f), K(0xffa060), K(0xff8040), 0.05f); }
    for (int k = -6; k <= 6; k++) { if (k > -3 && k < 3) continue; float x = k * 11; box(v3(x, 20, 112), v3(2.4f, 100, 2.8f), K(0x4a4658), K(0x3a1c18), 0.4f); }
    cyl(v3(0, -40, 150), 14, 10, 150, 24, K(0x626070), K(0x2a1410), 0.4f, 1); for (int k = 0; k < 16; k++) { float y = -34 + 9 * k; cyl(v3(0, y, 150), 14.8f, 14.8f, 1.0f, 24, K(0xffa060), K(0xff9050), 0.1f, 1); }
    for (int s2 = -1; s2 <= 1; s2 += 2) for (int k = 0; k < 4; k++) cyl(v3(s2 * (52 + k * 6), -20, 80 + k * 6), 3.4f, 3.4f, 90, 12, K(0x5c586a), K(0x2a1612), 0.5f, 1);
    for (int k = 0; k < 40; k++) glow(v3(-110 + 5.6f * k + 2 * hash2(k, 2), -12 + 6 * hash2(k, 3), 100 + 60 * hash2(k, 4)), 14 + 10 * hash2(k, 5), K(0xff8a5a), 0.8f);
    for (int k = 0; k < 24; k++) glow(v3(-60 + 5 * k, -22, 60 + 40 * hash2(k, 8)), 22, K(0xffc0a0), 0.5f);
    floor_tiles(-80, 80, -10, 16, 0, 3, K(0x6e6a7a), K(0x625e72), K(0x32323e));
    for (int k = 0; k <= 26; k++) { float x = -78 + 6 * k; box(v3(x, 3, 15.5f), v3(0.5f, 6, 0.5f), K(0x3a3a46), c3(0, 0, 0), 0.2f); } box(v3(0, 6, 15.5f), v3(160, 0.4f, 0.5f), K(0x4a4a58), c3(0, 0, 0), 0.2f); box(v3(0, 3.2f, 15.5f), v3(160, 0.3f, 0.4f), K(0x4a4a58), c3(0, 0, 0), 0.2f);
    for (int k = 0; k < 4; k++) { float x = -56 + k * 37; box(v3(x, -3, 4), v3(2, 6, 14), K(0x4a4856), K(0x2a1612), 0.3f); }
    glow_flush(); }
typedef void (*SceneFn)(void);
static const SceneFn SC[28] = { s_battlefield, s_trench, s_theed, s_mustafar, s_hoth, s_cloud, s_tatooine, s_endor, s_geonosis, s_kamino, s_coruscant, s_naboo, s_kashyyyk, s_jedha, s_dagobah, s_barge, s_yavin, s_scarif, s_starkiller, s_takodana, s_mandalore, s_exegol, s_temple, s_temple66, s_office, s_senate, s_throne, s_reactor };
static const float VG[28] = { 0.25f, 0.5f, 0.45f, 0.3f, 0.2f, 0.25f, 0.2f, 0.35f, 0.25f, 0.4f, 0.3f, 0.2f, 0.4f, 0.25f, 0.45f, 0.2f, 0.3f, 0.2f, 0.35f, 0.25f, 0.3f, 0.5f, 0.3f, 0.5f, 0.30f, 0.50f, 0.50f, 0.45f };
int main(int argc, char **argv) { if (argc < 2) { fprintf(stderr, "usage: bake_bg outdir [stage...]\n"); return 1; } bake_init();
    for (int s = 0; s < 28; s++) { int want = argc == 2; for (int a = 2; a < argc; a++) if (atoi(argv[a]) == s) want = 1; if (!want) continue; SC[s](); char p[512]; snprintf(p, sizeof p, "%s/bg%d.ppm", argv[1], s); bake_out(p, VG[s], 1.0f); fprintf(stderr, "stage %d done\n", s); } return 0; }
