/* props.h - 3D arena props (pillars, trees, towers, crystals, walkers...), included by model.c. Each prop is built from the same low-poly
   primitives as the fighters, in model units with its base at the origin (y is negative upward, z negative is away from the camera),
   then lit, sorted and drawn through the same pipeline so it matches the fighters. c1 is the main colour, c2 the accent. */

static void flame3(V3 o, float h, float r, int tick, int sd) {
    float fl = h * (0.85f + 0.3f * (0.5f + 0.5f * sinf(tick * 0.7f + sd * 2.1f)));
    for (int pass = 0; pass < 2; pass++) {
        float len = pass ? fl * 0.55f : fl, rr = pass ? r * 0.5f : r; u32 col = pass ? RGB(255, 236, 150) : RGB(255, 120, 30); V3 tip = add3(o, v3(0.6f * sinf(tick * 0.2f + sd), -len, 0)); V3 q[4];
        for (int i = 0; i < 4; i++) { float an = i * PI_F / 2 + 0.78f; q[i] = add3(o, v3(cosf(an) * rr, 0, sinf(an) * rr)); }
        for (int i = 0; i < 4; i++) T(q[i], q[(i + 1) & 3], tip, o, col, TK_FLAT, 1.2f + pass * 0.4f);
    }
}
static void glow_rect(V3 c, float w, float h, u32 col, float bias) { quad2(add3(c, v3(0, -h, -w)), add3(c, v3(0, -h, w)), add3(c, v3(0, h, w)), add3(c, v3(0, h, -w)), col, TK_FLAT, bias); }
static void prop_pillar(float s, u32 c1, u32 c2, int var) {
    float h = 96 * s; box(v3(0, -4 * s, 0), v3(11 * s, 0, 0), v3(0, 4 * s, 0), v3(0, 0, 11 * s), shade(c1, 0.85f), 0);
    tube(v3(0, -8 * s, 0), v3(0, -h + 10 * s, 0), 7.2f * s, 7.2f * s, 6.2f * s, 6.2f * s, 8, c1, 0, 0);
    for (int i = 0; i < 3; i++) ring3(v3(0, -(14 + i * 28) * s, 0), v3(0, 1, 0), 2.2f * s, 8.0f * s, shade(c1, 1.12f));
    box(v3(0, -h + 6 * s, 0), v3(10.5f * s, 0, 0), v3(0, 3.5f * s, 0), v3(0, 0, 10.5f * s), shade(c1, 1.1f), 0); box(v3(0, -h + 1.5f * s, 0), v3(13 * s, 0, 0), v3(0, 2 * s, 0), v3(0, 0, 13 * s), c2, 0);
    if (var == 1) tube(v3(0, -h + 14 * s, 0), v3(0, -h + 2 * s, 0), 9 * s, 9 * s, 12 * s, 12 * s, 8, shade(c1, 1.05f), 0, 0);
}
static void prop_crate(float s, u32 c1, u32 c2, int var) {
    for (int i = 0; i < 2 + (var & 1); i++) { float o = i == 0 ? 0 : (i == 1 ? 19.0f : -17.0f); float hgt = i == 0 ? 12.0f : 9.0f; float yy = i == 2 ? 0 : (i == 1 ? -24.0f - 0.0f : 0);
        float bx0 = i == 2 ? o : (i == 1 ? 3.0f : 0); V3 c = v3(bx0 * s, -(hgt + (i == 1 ? 24.0f : 0)) * s, i == 2 ? 6 * s : 0); (void)yy;
        box(c, v3(hgt * s, 0, 0), v3(0, hgt * s, 0), v3(0, 0, hgt * s), c1, 0);
        for (int b = -1; b <= 1; b += 2) box(add3(c, v3(0, b * hgt * 0.55f * s, 0)), v3(hgt * 1.04f * s, 0, 0), v3(0, 1.4f * s, 0), v3(0, 0, hgt * 1.04f * s), c2, 0.2f);
        box(add3(c, v3(hgt * 1.02f * s, 0, 0)), v3(0.6f * s, 0, 0), v3(0, hgt * 0.5f * s, 0), v3(0, 0, hgt * 0.5f * s), shade(c1, 1.2f), 0.5f); }
}
static void prop_tree(float s, u32 c1, u32 c2, int var, int tick) {
    if (var == 1) { float h = 120 * s; tube(v3(0, 0, 0), v3(0, -h * 0.75f, 0), 5 * s, 5 * s, 2.2f * s, 2.2f * s, 6, c1, 0, 0);                                  /* conifer */
        for (int i = 0; i < 5; i++) cone(v3(0, -(18 + i * 20) * s, 0), v3(0, -(48 + i * 20) * s, 0), (30 - i * 5) * s, 7, (i & 1) ? shade(c2, 0.86f) : c2); return; }
    if (var == 3) { float h = 100 * s; V3 top = v3(-10 * s, -h, 0); tube(v3(0, 0, 0), top, 4.5f * s, 4.5f * s, 3 * s, 3 * s, 6, c1, 0, 0);                         /* palm */
        for (int i = 0; i < 7; i++) { float an = i * 0.9f; V3 tp = add3(top, v3(cosf(an) * 30 * s, 12 * s, sinf(an) * 30 * s)); T(add3(top, v3(0, -3 * s, 0)), add3(top, mul3(v3(cosf(an + 0.3f), 0, sinf(an + 0.3f)), 4 * s)), tp, top, (i & 1) ? shade(c2, 0.85f) : c2, TK_TWO, 0.2f); } return; }
    float h = (var == 2 ? 190 : 110) * s, r0 = (var == 2 ? 13 : 6) * s; V3 top = v3(0, -h, 0);
    tube(v3(0, 0, 0), top, r0, r0, r0 * 0.5f, r0 * 0.5f, 7, c1, 0, 0);
    for (int i = 0; i < 4; i++) { float an = i * 1.57f + 0.4f; cone(v3(cosf(an) * r0 * 0.7f, -2 * s, sinf(an) * r0 * 0.7f), v3(cosf(an) * r0 * 1.8f, 1 * s, sinf(an) * r0 * 1.8f), r0 * 0.5f, 4, shade(c1, 0.8f)); }   /* root flare */
    float cr = (var == 2 ? 46 : 30) * s; for (int i = 0; i < 3; i++) { float an = i * 2.1f; V3 cc = add3(top, v3(cosf(an) * cr * 0.5f, (i == 0 ? 0 : 12 * s), sinf(an) * cr * 0.5f)); ell(cc, v3(cr, 0, 0), v3(0, -cr * 0.75f, 0), v3(0, 0, cr), 7, 0.5f, (i & 1) ? shade(c2, 0.82f) : c2, 0, 0); }
    (void)tick;
}
static void prop_rock(float s, u32 c1, u32 c2, int var) {
    float hs = (var == 1 ? 1.9f : 1.0f); ellm(v3(0, -10 * s * hs, 0), v3(18 * s, 0, 0), v3(0, -14 * s * hs, 0), v3(0, 0, 15 * s), 9, 2, c1, 0, 0);
    ell(v3(15 * s, -6 * s, 8 * s), v3(11 * s, 0, 0), v3(0, -8 * s, 0), v3(0, 0, 10 * s), 6, 0.45f, shade(c1, 0.88f), 0, 0); ell(v3(-14 * s, -5 * s, -6 * s), v3(10 * s, 0, 0), v3(0, -7 * s, 0), v3(0, 0, 9 * s), 6, 0.45f, shade(c1, 1.1f), 0, 0);
    if (var == 1) for (int i = 0; i < 3; i++) cone(v3((i - 1) * 8 * s, -16 * s, 0), v3((i - 1) * 6 * s, -(40 + i * 8) * s, 0), 6 * s, 5, shade(c1, 0.9f + 0.06f * i));
    (void)c2;
}
static void prop_dome(float s, u32 c1, u32 c2, int var) {
    float r = 38 * s; tube(v3(0, 0, 0), v3(0, -14 * s, 0), r, r, r, r, 9, shade(c1, 0.92f), 0, 0); ell(v3(0, -14 * s, 0), v3(r, 0, 0), v3(0, -r * 0.8f, 0), v3(0, 0, r), 9, 0.5f, c1, 4, 0);
    ring3(v3(0, -14 * s, 0), v3(0, 1, 0), 2.5f * s, r * 1.04f, c2);
    for (int i = -1; i <= 1; i++) glow_rect(v3(r * 0.93f, -(8 + 0) * s, i * r * 0.4f), 3.2f * s, 3.5f * s, RGB(255, 226, 150), 1.2f);
    box(v3(r * 0.95f, -5 * s, 0), v3(0.8f * s, 0, 0), v3(0, 5 * s, 0), v3(0, 0, 4 * s), shade(c2, 0.5f), 0.4f);
    if (var == 1) { tube(v3(0, -14 * s - r * 0.8f, 0), v3(0, -14 * s - r * 0.8f - 22 * s, 0), 1.6f * s, 1.6f * s, 0.8f * s, 0.8f * s, 5, c2, 0, 1); }
}
static void prop_spire(float s, u32 c1, u32 c2, int var, int tick) {
    float h = (var == 1 ? 210 : 150) * s; tube(v3(0, 0, 0), v3(0, -h, 0), 11 * s, 11 * s, 6 * s, 6 * s, 8, c1, 1, 0);
    for (int i = 1; i < 6; i++) { float t = i / 6.0f; ring3(v3(0, -h * t, 0), v3(0, 1, 0), 2.4f * s, (11 - 5 * t) * s * 1.18f, shade(c1, 1.15f)); }
    for (int i = 0; i < 7; i++) { float t = (i + 0.5f) / 7.0f; float rr = (11 - 5 * t) * s; u32 lc = ((i + (tick >> 5)) % 3 == 0) ? RGB(255, 236, 160) : shade(c2, 0.8f); glow_rect(v3(rr + 0.2f, -h * t, (i & 1) ? -3.0f * s : 3.0f * s), 1.6f * s, 3.0f * s, lc, 1.1f); }
    tube(v3(0, -h, 0), v3(0, -h - 20 * s, 0), 1.4f * s, 1.4f * s, 0.7f * s, 0.7f * s, 5, c2, 0, 1);
    float bl = 0.5f + 0.5f * sinf(tick * 0.12f); ell(v3(0, -h - 22 * s, 0), v3(2.4f * s, 0, 0), v3(0, -2.4f * s, 0), v3(0, 0, 2.4f * s), 5, 0.5f, mixc(c2, RGB(255, 80, 60), bl), 0, 1.0f);
}
static void prop_torch(float s, u32 c1, u32 c2, int tick) {
    tube(v3(0, 0, 0), v3(0, -42 * s, 0), 2.6f * s, 2.6f * s, 1.8f * s, 1.8f * s, 6, c1, 1, 0); tube(v3(0, -42 * s, 0), v3(0, -50 * s, 0), 2.2f * s, 2.2f * s, 5 * s, 5 * s, 7, c2, 0, 1);
    flame3(v3(0, -50 * s, 0), 18 * s, 4.2f * s, tick, (int)(s * 7));
}
static void prop_console(float s, u32 c1, u32 c2, int tick) {
    box(v3(0, -9 * s, 0), v3(17 * s, 0, 0), v3(0, 9 * s, 0), v3(0, 0, 11 * s), c1, 0); box(v3(2 * s, -22 * s, 0), v3(15 * s, 0, 0), v3(0, 4 * s, 0), v3(0, 0, 11 * s), shade(c1, 1.12f), 0);
    for (int i = 0; i < 4; i++) { u32 lc = ((tick >> 4) + i) % 3 == 0 ? RGB(255, 90, 70) : (i & 1 ? RGB(90, 220, 255) : RGB(120, 255, 140)); glow_rect(v3(17.2f * s, -(6 + (i % 2) * 5) * s, (-8 + i * 5.3f) * s), 1.6f * s, 1.6f * s, lc, 1.1f); }
    glow_rect(v3(17.3f * s, -17 * s, 0), 6 * s, 3 * s, shade(c2, 0.9f + 0.1f * sinf(tick * 0.2f)), 1.0f);
}
static void prop_turret(float s, u32 c1, u32 c2, int var, int tick) {
    tube(v3(0, 0, 0), v3(0, -9 * s, 0), 12 * s, 12 * s, 10 * s, 10 * s, 8, shade(c1, 0.8f), 1, 1);
    ell(v3(0, -13 * s, 0), v3(11 * s, 0, 0), v3(0, -8 * s, 0), v3(0, 0, 10 * s), 8, 0.5f, c1, 4, 0);
    float a = -0.5f + 0.35f * sinf(tick * 0.03f + var); V3 d = v3(cosf(a), sinf(a), 0);
    for (int sd = -1; sd <= 1; sd += 2) { V3 b0 = v3(6 * s, -13 * s, sd * 4 * s); tube(b0, add3(b0, mul3(d, 30 * s)), 1.9f * s, 1.9f * s, 1.4f * s, 1.4f * s, 6, shade(c2, 0.7f), 0, 1); ring3(add3(b0, mul3(d, 24 * s)), d, 1.6f * s, 2.4f * s, c2); }
}
static void prop_crystal(float s, u32 c1, u32 c2, int tick) {
    for (int i = 0; i < 6; i++) { float an = i * 1.05f + 0.3f, rr = (i == 0 ? 0 : 11.0f) * s; float h = (i == 0 ? 62.0f : 26.0f + (i % 3) * 11.0f) * s; V3 b0 = v3(cosf(an) * rr, 0, sinf(an) * rr);
        V3 tp = add3(b0, v3(cosf(an) * (i ? 6.0f : 0) * s, -h, sinf(an) * (i ? 6.0f : 0) * s)); float pulse = 0.88f + 0.14f * sinf(tick * 0.06f + i);
        tube(b0, add3(b0, mul3(sub3(tp, b0), 0.72f)), 6 * s, 6 * s, 4 * s, 4 * s, 5, shade(i & 1 ? c1 : c2, pulse), 0, 0); tube(add3(b0, mul3(sub3(tp, b0), 0.72f)), tp, 4 * s, 4 * s, 0.0f, 0.0f, 5, shade(i & 1 ? c1 : c2, pulse * 1.15f), 0, 0); }
}
static void prop_banner(float s, u32 c1, u32 c2, int tick) {
    tube(v3(0, 0, 0), v3(0, -100 * s, 0), 1.6f * s, 1.6f * s, 1.3f * s, 1.3f * s, 5, c2, 1, 0); tube(v3(-14 * s, -96 * s, 0), v3(14 * s, -96 * s, 0), 1.0f * s, 1.0f * s, 1.0f * s, 1.0f * s, 4, c2, 1, 1);
    float sw = sinf(tick * 0.08f) * 2.5f * s; V3 a = v3(-12 * s, -95 * s, 0), b = v3(12 * s, -95 * s, 0), c = v3(11 * s + sw, -46 * s, 1.5f * s), d = v3(-11 * s + sw, -46 * s, 1.5f * s), m = v3(0, -70 * s, sw * 0.6f);
    quad2(a, b, add3(m, v3(11 * s, 0, 0)), add3(m, v3(-11 * s, 0, 0)), c1, TK_TWO, 0); quad2(add3(m, v3(-11 * s, 0, 0)), add3(m, v3(11 * s, 0, 0)), c, d, shade(c1, 0.88f), TK_TWO, 0);
    T(d, c, v3(sw, -38 * s, 2 * s), a, shade(c1, 0.8f), TK_TWO, 0); glow_rect(v3(0.5f, -80 * s, 0), 3.5f * s, 3.5f * s, c2, 0.9f);
}
static void prop_pipe(float s, u32 c1, u32 c2, int tick) {
    tube(v3(0, 0, 0), v3(0, -78 * s, 0), 6.4f * s, 6.4f * s, 6.4f * s, 6.4f * s, 8, c1, 0, 1); for (int i = 0; i < 4; i++) ring3(v3(0, -(8 + i * 22) * s, 0), v3(0, 1, 0), 3 * s, 8.2f * s, c2);
    tube(v3(0, -60 * s, 0), v3(22 * s, -60 * s, 0), 4 * s, 4 * s, 4 * s, 4 * s, 7, shade(c1, 0.9f), 0, 1); glow_rect(v3(6.6f * s, -34 * s, 0), 1.8f * s, 1.8f * s, ((tick >> 5) & 1) ? RGB(255, 90, 60) : RGB(90, 255, 130), 1.0f);
}
static void prop_vapor(float s, u32 c1, u32 c2) {
    tube(v3(0, 0, 0), v3(0, -62 * s, 0), 4 * s, 4 * s, 2.6f * s, 2.6f * s, 6, c1, 1, 0);
    for (int i = 0; i < 4; i++) for (int sd = -1; sd <= 1; sd += 2) box(v3(0, -(14 + i * 11) * s, sd * 6 * s), v3(1.0f * s, 0, 0), v3(0, 3.4f * s, 0), v3(0, 0, 3.8f * s), shade(c2, 0.9f - 0.04f * i), 0.2f);
    ell(v3(0, -66 * s, 0), v3(6 * s, 0, 0), v3(0, -5 * s, 0), v3(0, 0, 6 * s), 6, 0.5f, c2, 0, 0);
}
static void prop_tent(float s, u32 c1, u32 c2, int var) {
    float h = (var ? 38.0f : 46.0f) * s; if (var) { for (int sd = -1; sd <= 1; sd += 2) for (int q = -1; q <= 1; q += 2) tube(v3(sd * 16 * s, 0, q * 14 * s), v3(sd * 16 * s, -28 * s, q * 14 * s), 2.2f * s, 2.2f * s, 2.0f * s, 2.0f * s, 5, c2, 0, 0);
        box(v3(0, -29 * s, 0), v3(20 * s, 0, 0), v3(0, 1.4f * s, 0), v3(0, 0, 18 * s), c2, 0); }
    float by = var ? -30.0f * s : 0; tube(v3(0, by, 0), v3(0, by - h, 0), 24 * s, 21 * s, 0.0f, 0.0f, 6, c1, 0, 0);
    glow_rect(v3(21.5f * s, by - 8 * s, 0), 5 * s, 8 * s, shade(c2, 0.4f), 0.9f);
}
static void prop_arch(float s, u32 c1, u32 c2, int var) {
    for (int sd = -1; sd <= 1; sd += 2) { box(v3(0, -3 * s, sd * 28 * s), v3(9 * s, 0, 0), v3(0, 3 * s, 0), v3(0, 0, 9 * s), shade(c1, 0.85f), 0); tube(v3(0, -6 * s, sd * 28 * s), v3(0, -(var ? 62 : 74) * s, sd * 28 * s), 6.6f * s, 6.6f * s, 5.6f * s, 5.6f * s, 7, c1, 0, 1); }
    if (!var) { box(v3(0, -80 * s, 0), v3(8 * s, 0, 0), v3(0, 5 * s, 0), v3(0, 0, 38 * s), shade(c1, 1.1f), 0); box(v3(0, -87 * s, 0), v3(6 * s, 0, 0), v3(0, 2.4f * s, 0), v3(0, 0, 33 * s), c2, 0); }
    else box(v3(0, -66 * s, -14 * s), v3(8 * s, 0, 0), v3(0, 4 * s, 0), v3(0, 0, 20 * s), shade(c1, 1.0f), 0);
}
static void prop_lamp(float s, u32 c1, u32 c2, int tick) {
    tube(v3(0, 0, 0), v3(0, -58 * s, 0), 2.2f * s, 2.2f * s, 1.5f * s, 1.5f * s, 6, c1, 1, 0); ell(v3(0, -64 * s, 0), v3(6 * s, 0, 0), v3(0, -6 * s, 0), v3(0, 0, 6 * s), 7, 0.5f, mixc(c2, WHITEC, 0.5f + 0.1f * sinf(tick * 0.1f)), 0, 0.8f);
    ring3(v3(0, -57 * s, 0), v3(0, 1, 0), 1.6f * s, 4 * s, shade(c1, 1.2f));
}
static void prop_deadtree(float s, u32 c1, u32 c2, int var, int tick) {
    V3 p0 = v3(0, 0, 0), p1 = v3(7 * s * (var ? -1 : 1), -40 * s, 2 * s), p2 = v3(-3 * s * (var ? -1 : 1), -78 * s, -2 * s), p3 = v3(5 * s, -112 * s, 0);
    tube(p0, p1, 9 * s, 8 * s, 6 * s, 6 * s, 6, c1, 0, 0); tube(p1, p2, 6 * s, 6 * s, 4 * s, 4 * s, 6, shade(c1, 1.06f), 0, 0); tube(p2, p3, 4 * s, 4 * s, 1.8f * s, 1.8f * s, 5, c1, 0, 1);
    for (int i = 0; i < 4; i++) { float an = i * 1.57f + 0.5f; cone(v3(cosf(an) * 6 * s, -2 * s, sinf(an) * 6 * s), v3(cosf(an) * 20 * s, 3 * s, sinf(an) * 20 * s), 4.5f * s, 4, shade(c1, 0.8f)); }
    tube(p1, add3(p1, v3(-24 * s, -22 * s, 6 * s)), 3 * s, 3 * s, 1.4f * s, 1.4f * s, 5, c1, 0, 1); tube(p2, add3(p2, v3(22 * s, -16 * s, -4 * s)), 2.6f * s, 2.6f * s, 1.2f * s, 1.2f * s, 5, c1, 0, 1);
    for (int i = 0; i < 4; i++) { float sw = sinf(tick * 0.05f + i) * 1.5f * s; V3 a = lerp3(p1, p2, 0.25f * i + 0.15f); T(a, add3(a, v3(5 * s, 0, 0)), add3(a, v3(2.5f * s + sw, 26 * s, 0)), a, shade(c2, 0.9f - 0.08f * i), TK_TWO, 0.2f); }   /* hanging moss */
}
static void prop_pyramid(float s, u32 c1, u32 c2) {
    for (int i = 0; i < 5; i++) { float w = (50 - i * 8) * s, h = 10 * s; box(v3(0, -(h + i * 2 * h), 0), v3(w, 0, 0), v3(0, h, 0), v3(0, 0, w * 0.8f), shade(c1, 0.9f + 0.05f * i), 0); }
    box(v3(0, -112 * s, 0), v3(12 * s, 0, 0), v3(0, 8 * s, 0), v3(0, 0, 10 * s), c2, 0); glow_rect(v3(13 * s, -112 * s, 0), 3 * s, 4 * s, shade(c2, 0.3f), 1.0f);
    for (int i = 0; i < 4; i++) box(v3(((i * 8) - 12) * s + 20 * s, -(4 + i * 2 * 10 + 6) * s + 0, 0), v3(0.2f, 0, 0), v3(0, 0.2f, 0), v3(0, 0, 0.2f), c1, 0);
}
static void deca(float x0, float x1, float y0, float y1, float z, u32 col, float bias) { quad2(v3(x0, y0, z), v3(x1, y0, z), v3(x1, y1, z), v3(x0, y1, z), col, TK_FLAT, bias); }
static void prop_walker(float s, u32 c1, u32 c2, int tick) {                                    /* an Imperial AT-AT marching left: pale panelled hull, knee discs, round feet, boxy head with the red chin stripe */
    const float f = -1.0f; float sw = sinf(tick * 0.025f) * 6 * s;
    u32 hull = shade(c1, 0.95f), hull2 = shade(c1, 0.78f), dk = RGB(34, 40, 48), joint = shade(c1, 0.72f), foot = RGB(120, 108, 96), seam = shade(c1, 0.5f);
    /* four legs: hip block, upper leg, knee disc, lower leg, ankle, round foot pad, toe */
    for (int q = 0; q < 4; q++) {
        float xo = (q & 1 ? 28.0f : -28.0f) * s, zo = (q & 2 ? 17.0f : -17.0f) * s, ph = (q & 1) ? sw : -sw, zs = zo > 0 ? 1.0f : -1.0f; float lk = zo > 0 ? 0.88f : 1.0f;
        V3 hp = v3(xo, -86 * s, zo), kn = v3(xo + f * 9 * s + ph * 0.5f, -46 * s, zo), an = v3(xo - f * 2 * s + ph, -9 * s, zo);
        box(v3(xo, -88 * s, zo), v3(10 * s, 0, 0), v3(0, 7 * s, 0), v3(0, 0, 7.5f * s), shade(joint, lk), 0);
        tube(hp, kn, 7 * s, 6.5f * s, 5.8f * s, 5.4f * s, 6, shade(hull2, lk), 0, 0);
        tube(kn, an, 5.6f * s, 5.2f * s, 5 * s, 6 * s, 6, shade(hull, lk), 0, 0);
        ellm(add3(kn, v3(0, 0, zs * 6.4f * s)), v3(8 * s, 0, 0), v3(0, -8 * s, 0), v3(0, 0, 2.6f * s), 8, 2, shade(joint, lk), 0, 0.3f);
        ellm(add3(kn, v3(0, 0, zs * 8.4f * s)), v3(4.8f * s, 0, 0), v3(0, -4.8f * s, 0), v3(0, 0, 1.6f * s), 6, 1, shade(dk, 1.5f * lk), 0, 0.5f);
        box(add3(an, v3(0, -1 * s, 0)), v3(7 * s, 0, 0), v3(0, 5 * s, 0), v3(0, 0, 7 * s), shade(joint, lk), 0);
        tube(v3(an.x, -3 * s, zo), v3(an.x, 0, zo), 11 * s, 11 * s, 12.5f * s, 12.5f * s, 8, shade(foot, lk), 1, 1);
        box(v3(an.x + f * 9 * s, -2 * s, zo), v3(7 * s, 0, 0), v3(0, 2 * s, 0), v3(0, 0, 8 * s), shade(foot, 1.08f * lk), 0);
    }
    /* hull: long body, raised rear hump, belly plate */
    box(v3(0, -100 * s, 0), v3(44 * s, 0, 0), v3(0, 12 * s, 0), v3(0, 0, 22 * s), hull, 0);
    box(v3(-f * 16 * s, -115 * s, 0), v3(18 * s, 0, 0), v3(0, 4 * s, 0), v3(0, 0, 17 * s), hull2, 0);
    box(v3(0, -87 * s, 0), v3(40 * s, 0, 0), v3(0, 3.5f * s, 0), v3(0, 0, 19 * s), shade(hull2, 0.8f), 0);
    for (int sd = -1; sd <= 1; sd += 2) {                                                                                                            /* panel seams, hatches, vents and grime on both flanks */
        float z = sd * 22.4f * s;
        for (int i = -3; i <= 3; i++) deca(i * 12.0f * s - 0.5f * s, i * 12.0f * s + 0.5f * s, -111 * s, -89 * s, z, seam, 1.1f);
        deca(-44 * s, 44 * s, -101 * s, -100 * s, z, seam, 1.1f);
        for (int i = 0; i < 9; i++) { float px = (sinf(i * 12.9f + sd) * 36.0f) * s, py = (-108 + 15 * (0.5f + 0.5f * sinf(i * 7.3f))) * s, pw = (3 + 5 * (0.5f + 0.5f * sinf(i * 3.7f))) * s, ph = (2 + 3 * (0.5f + 0.5f * sinf(i * 5.1f))) * s;
            deca(px - pw, px + pw, py - ph, py + ph, z, (i & 1) ? shade(c1, 1.18f) : shade(c1, 0.72f), 1.2f); }
        for (int i = 0; i < 4; i++) deca(f * (20 + i * 3.2f) * s, f * (20 + i * 3.2f + 1.4f) * s, -106 * s, -97 * s, z, dk, 1.3f);
        for (int i = 0; i < 3; i++) deca((-4 + i * 12.0f) * s, (4 + i * 12.0f) * s, -111 * s, -108 * s, z, dk, 1.3f);
    }
    /* neck and head */
    tube(v3(f * 42 * s, -100 * s, 0), v3(f * 54 * s, -101 * s, 0), 9 * s, 10 * s, 9 * s, 10 * s, 7, RGB(78, 86, 98), 0, 0);
    for (int i = 0; i < 3; i++) ring3(v3(f * (44 + i * 4) * s, -100.5f * s, 0), v3(1, 0, 0), 1.6f * s, 11 * s, dk);
    box(v3(f * 70 * s, -103 * s, 0), v3(17 * s, 0, 0), v3(0, 11 * s, 0), v3(0, 0, 12 * s), hull, 0);
    box(v3(f * 84 * s, -95 * s, 0), v3(8 * s, 0, 0), v3(0, 5 * s, 0), v3(0, 0, 10 * s), hull2, 0);                                                    /* sloped chin */
    box(v3(f * 70 * s, -115 * s, 0), v3(9 * s, 0, 0), v3(0, 2.5f * s, 0), v3(0, 0, 8 * s), hull2, 0);                                                 /* roof sensor */
    for (int sd = -1; sd <= 1; sd += 2) {
        float z = sd * 12.4f * s; deca(f * 62 * s, f * 82 * s, -110 * s, -105 * s, z, dk, 1.3f);                                                      /* viewport */
        deca(f * 76 * s, f * 92 * s, -97.5f * s, -94.5f * s, sd * 10.4f * s, RGB(178, 58, 44), 1.4f);                                                 /* red chin stripe */
        deca(f * 56 * s, f * 66 * s, -102 * s, -95 * s, z, shade(c1, 1.15f), 1.2f);
        tube(v3(f * 90 * s, -92 * s, sd * 4.2f * s), v3(f * 108 * s, -91 * s, sd * 4.2f * s), 1.9f * s, 1.9f * s, 1.5f * s, 1.5f * s, 5, dk, 0, 1);    /* twin chin guns */
    }
    glow_rect(v3(f * 109 * s, -91 * s, 0), 4 * s, 1.5f * s, RGB(255, 84, 60), 1.0f); (void)c2;
}
static void prop_mast(float s, u32 c1, u32 c2, int tick) {                                      /* ship mast with a sail */
    tube(v3(0, 0, 0), v3(0, -150 * s, 0), 3.4f * s, 3.4f * s, 2.4f * s, 2.4f * s, 6, c2, 1, 1); tube(v3(-30 * s, -128 * s, 0), v3(30 * s, -128 * s, 0), 1.7f * s, 1.7f * s, 1.7f * s, 1.7f * s, 5, c2, 1, 1);
    float sw = sinf(tick * 0.05f) * 3 * s; quad2(v3(-28 * s, -126 * s, 0), v3(28 * s, -126 * s, 0), v3(24 * s + sw, -40 * s, 3 * s), v3(-24 * s + sw, -40 * s, 3 * s), c1, TK_TWO, 0);
    quad2(v3(-28 * s, -126 * s, 0), v3(0, -112 * s, 6 * s), v3(sw, -80 * s, 7 * s), v3(-24 * s + sw, -40 * s, 3 * s), shade(c1, 0.9f), TK_TWO, 0.2f);
}

void model_prop(int kind, int var, int x, int ground_y, float k, int tick, u32 c1, u32 c2, float s, float depth) {
    ntr = 0; ngrp = 0; nbl = 0; g_dy = 0; group(); Xf xf; xf.ox = (float)x; xf.oy = (float)ground_y; xf.k = k; xf.flip = 0; xf.mr = xf.mg = xf.mb = 1.0f; xf.wash = 0;
    switch (kind) {
    case PR_PILLAR: prop_pillar(s, c1, c2, var); break;     case PR_CRATE: prop_crate(s, c1, c2, var); break;       case PR_TREE: prop_tree(s, c1, c2, var, tick); break;
    case PR_ROCK: prop_rock(s, c1, c2, var); break;         case PR_DOME: prop_dome(s, c1, c2, var); break;         case PR_SPIRE: prop_spire(s, c1, c2, var, tick); break;
    case PR_TORCH: prop_torch(s, c1, c2, tick); break;      case PR_CONSOLE: prop_console(s, c1, c2, tick); break;  case PR_TURRET: prop_turret(s, c1, c2, var, tick); break;
    case PR_CRYSTAL: prop_crystal(s, c1, c2, tick); break;  case PR_BANNER: prop_banner(s, c1, c2, tick); break;   case PR_PIPE: prop_pipe(s, c1, c2, tick); break;
    case PR_VAPOR: prop_vapor(s, c1, c2); break;            case PR_TENT: prop_tent(s, c1, c2, var); break;         case PR_ARCH: prop_arch(s, c1, c2, var); break;
    case PR_LAMP: prop_lamp(s, c1, c2, tick); break;        case PR_DEADTREE: prop_deadtree(s, c1, c2, var, tick); break; case PR_PYRAMID: prop_pyramid(s, c1, c2); break;
    case PR_WALKER: prop_walker(s, c1, c2, tick); break;    case PR_MAST: prop_mast(s, c1, c2, tick); break;        default: return;
    }
    for (int i = 0; i < ntr; i++) { for (int j = 0; j < 3; j++) tr[i].p[j].z -= depth; tr[i].ref.z -= depth; } for (int i = 0; i < nbl; i++) { bl[i].a.z -= depth; bl[i].b.z -= depth; }
    int sh = g_shadow; g_shadow = 1; flush(&xf); g_shadow = sh;
}


/* ---- interactive props (the ones the Force throws and a saber cuts): lit 3D objects built around their own centre, then turned to the prop's rotation ---- */
static void ob_crate(float hw, float hh, int dmg) {
    float hd = (hw < hh ? hw : hh) * 0.9f; u32 base = dmg ? RGB(78, 82, 92) : RGB(98, 104, 118), dk = RGB(40, 44, 54), lt = RGB(154, 160, 174), yel = dmg ? RGB(176, 146, 46) : RGB(228, 188, 52);
    box(v3(0, 0, 0), v3(hw, 0, 0), v3(0, hh, 0), v3(0, 0, hd), base, 0);
    box(v3(0, 0, hd), v3(hw * 0.8f, 0, 0), v3(0, hh * 0.8f, 0), v3(0, 0, 1.0f), shade(base, 0.8f), 0.3f);                                   /* recessed panel */
    for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) {
        box(v3(sx * hw * 0.93f, sy * hh * 0.93f, 0), v3(hw * 0.11f, 0, 0), v3(0, hh * 0.11f, 0), v3(0, 0, hd * 1.04f), dk, 0.2f);                  /* corner posts */
        ellm(v3(sx * hw * 0.6f, sy * hh * 0.6f, hd + 1.0f), v3(1.6f, 0, 0), v3(0, -1.6f, 0), v3(0, 0, 1.2f), 6, 2, lt, 0, 0.6f); }                /* rivets */
    box(v3(0, -hh * 0.96f, 0), v3(hw, 0, 0), v3(0, hh * 0.07f, 0), v3(0, 0, hd * 1.05f), lt, 0.2f); box(v3(0, hh * 0.96f, 0), v3(hw, 0, 0), v3(0, hh * 0.07f, 0), v3(0, 0, hd * 1.05f), dk, 0.2f);
    quad2(v3(-hw * 0.72f, -hh * 0.72f, hd + 0.8f), v3(-hw * 0.56f, -hh * 0.72f, hd + 0.8f), v3(hw * 0.72f, hh * 0.72f, hd + 0.8f), v3(hw * 0.56f, hh * 0.72f, hd + 0.8f), dk, TK_TWO, 0.4f);   /* cross brace */
    quad2(v3(hw * 0.72f, -hh * 0.72f, hd + 0.8f), v3(hw * 0.56f, -hh * 0.72f, hd + 0.8f), v3(-hw * 0.72f, hh * 0.72f, hd + 0.8f), v3(-hw * 0.56f, hh * 0.72f, hd + 0.8f), dk, TK_TWO, 0.4f);
    for (int i = 0; i < 5; i++) box(v3(-hw * 0.62f + i * hw * 0.31f, hh * 0.55f, hd + 1.0f), v3(hw * 0.085f, 0, 0), v3(0, hh * 0.1f, 0), v3(0, 0, 0.5f), (i & 1) ? yel : dk, 0.5f);   /* hazard stripe */
    tube(v3(-hw * 0.26f, -hh * 0.36f, hd + 1.6f), v3(hw * 0.26f, -hh * 0.36f, hd + 1.6f), 1.2f, 1.2f, 1.2f, 1.2f, 6, lt, 1, 1);                    /* carry handle */
    if (dmg) { box(v3(-hw * 0.3f, hh * 0.2f, hd + 1.2f), v3(hw * 0.26f, 0, 0), v3(0, hh * 0.18f, 0), v3(0, 0, 0.5f), RGB(22, 20, 22), 0.6f); box(v3(hw * 0.4f, -hh * 0.5f, hd + 1.2f), v3(hw * 0.15f, 0, 0), v3(0, hh * 0.12f, 0), v3(0, 0, 0.5f), RGB(22, 20, 22), 0.6f); }
}
static void ob_barrel(float hw, float hh, int dmg) {
    u32 body = dmg ? RGB(56, 78, 68) : RGB(72, 100, 88), band = RGB(152, 158, 162), dk = RGB(30, 40, 36), yel = dmg ? RGB(176, 146, 46) : RGB(228, 188, 52); float r = hw * 0.95f;
    tube(v3(0, hh, 0), v3(0, -hh, 0), r * 0.9f, r * 0.9f, r * 0.9f, r * 0.9f, 16, body, 1, 1);
    tube(v3(0, hh * 0.5f, 0), v3(0, -hh * 0.5f, 0), r * 1.0f, r * 1.0f, r * 1.0f, r * 1.0f, 16, body, 0, 0);                              /* the barrel's belly */
    for (int q = 0; q < 4; q++) { float yy = hh * (-0.82f + q * 0.55f); ring3(v3(0, yy, 0), v3(0, 1, 0), hh * 0.1f, r * (q == 1 || q == 2 ? 1.04f : 0.96f), band); }   /* rolled hoops */
    ring3(v3(0, hh * 0.08f, 0), v3(0, 1, 0), hh * 0.16f, r * 1.05f, yel); ring3(v3(0, hh * 0.08f, 0), v3(0, 1, 0), hh * 0.02f, r * 1.06f, dk);   /* hazard band */
    ellm(v3(0, -hh, 0), v3(r * 0.9f, 0, 0), v3(0, -r * 0.3f, 0), v3(0, 0, r * 0.9f), 14, 3, shade(band, 0.8f), 4, 0.3f);                      /* lid */
    ellm(v3(r * 0.3f, -hh - r * 0.2f, r * 0.3f), v3(r * 0.16f, 0, 0), v3(0, -r * 0.14f, 0), v3(0, 0, r * 0.16f), 8, 2, shade(band, 1.2f), 0, 0.5f);   /* bung */
    box(v3(0, -hh * 0.25f, r * 0.96f), v3(r * 0.36f, 0, 0), v3(0, hh * 0.14f, 0), v3(0, 0, 0.6f), dk, 0.5f);                                      /* stencil plate */
    if (dmg) box(v3(-r * 0.4f, hh * 0.4f, r * 0.96f), v3(r * 0.3f, 0, 0), v3(0, hh * 0.22f, 0), v3(0, 0, 0.5f), RGB(20, 18, 18), 0.6f);
}
static void ob_stone(float hw, float hh, int dmg) {
    float hd = (hw < hh ? hw : hh) * 0.95f; u32 base = dmg ? RGB(128, 120, 108) : RGB(160, 150, 136), lt = shade(base, 1.18f), dk = shade(base, 0.6f);
    box(v3(0, 0, 0), v3(hw, 0, 0), v3(0, hh, 0), v3(0, 0, hd), base, 0);
    box(v3(0, -hh * 0.94f, 0), v3(hw * 0.96f, 0, 0), v3(0, hh * 0.08f, 0), v3(0, 0, hd * 0.98f), lt, 0.2f);                                       /* chiselled top edge */
    box(v3(0, hh * 0.94f, 0), v3(hw * 0.98f, 0, 0), v3(0, hh * 0.08f, 0), v3(0, 0, hd * 1.0f), dk, 0.2f);
    box(v3(0, -hh * 0.02f, hd), v3(hw, 0, 0), v3(0, hh * 0.025f, 0), v3(0, 0, 0.8f), dk, 0.4f);                                                  /* mortar line */
    box(v3(-hw * 0.04f, -hh * 0.5f, hd), v3(hw * 0.02f, 0, 0), v3(0, hh * 0.46f, 0), v3(0, 0, 0.8f), dk, 0.4f);
    box(v3(hw * 0.3f, hh * 0.5f, hd), v3(hw * 0.02f, 0, 0), v3(0, hh * 0.46f, 0), v3(0, 0, 0.8f), dk, 0.4f);
    ellm(v3(hw * 0.42f, -hh * 0.5f, hd + 0.6f), v3(hw * 0.2f, 0, 0), v3(0, -hh * 0.2f, 0), v3(0, 0, 0.6f), 10, 2, dk, 0, 0.5f);                    /* carved ring glyph */
    ellm(v3(hw * 0.42f, -hh * 0.5f, hd + 1.0f), v3(hw * 0.1f, 0, 0), v3(0, -hh * 0.1f, 0), v3(0, 0, 0.4f), 8, 2, base, 0, 0.7f);
    for (int sx = -1; sx <= 1; sx += 2) box(v3(sx * hw * 0.92f, hh * 0.72f, hd * 0.3f), v3(hw * 0.12f, 0, 0), v3(0, hh * 0.2f, 0), v3(0, 0, hd * 0.7f), dk, 0.5f);   /* chipped corners */
    if (dmg) box(v3(-hw * 0.5f, -hh * 0.2f, hd + 0.4f), v3(hw * 0.24f, 0, 0), v3(0, hh * 0.04f, 0), v3(0, 0, 0.4f), RGB(30, 26, 24), 0.7f);
}
static void ob_pod(float hw, float hh, int dmg, int tick) {                                                                                       /* a supply pod: ribbed capsule with a status light */
    u32 body = dmg ? RGB(110, 104, 96) : RGB(138, 130, 120), band = RGB(176, 166, 150), dk = RGB(70, 66, 62); float hd = (hw < hh ? hw : hh) * 0.9f;
    box(v3(0, 0, 0), v3(hw, 0, 0), v3(0, hh * 0.92f, 0), v3(0, 0, hd), body, 0);
    for (int sx = -1; sx <= 1; sx += 2) ellm(v3(sx * hw * 0.98f, 0, 0), v3(hw * 0.12f, 0, 0), v3(0, -hh * 0.92f, 0), v3(0, 0, hd), 10, 4, shade(body, 0.9f), 0, 0.2f);
    box(v3(0, -hh * 0.95f, 0), v3(hw, 0, 0), v3(0, hh * 0.06f, 0), v3(0, 0, hd * 1.02f), band, 0.2f);
    for (int g = -1; g <= 1; g += 2) box(v3(g * hw * 0.42f, 0, hd), v3(hw * 0.05f, 0, 0), v3(0, hh * 0.92f, 0), v3(0, 0, 0.8f), dk, 0.4f);
    ellm(v3(0, -hh * 0.3f, hd + 0.8f), v3(hw * 0.14f, 0, 0), v3(0, -hh * 0.14f, 0), v3(0, 0, 0.8f), 8, 2, ((tick / 20) & 1) ? RGB(120, 255, 150) : RGB(60, 150, 90), 0, 0.9f);
    box(v3(0, hh * 0.4f, hd), v3(hw * 0.5f, 0, 0), v3(0, hh * 0.1f, 0), v3(0, 0, 0.8f), dk, 0.5f);
}
void model_prop_obj(int kind, float x, float y, float k, float rot, float w, float h, int chunk, int hp, int tick) {
    ntr = 0; ngrp = 0; nbl = 0; g_dy = 0; group(); Xf xf; xf.ox = x; xf.oy = y; xf.k = k; xf.flip = 0; xf.mr = xf.mg = xf.mb = 1.0f; xf.wash = 0;
    float hw = w * 0.5f, hh = h * 0.5f; int dmg = !chunk && hp > 0 && hp <= 1; g_shine = 55; g_bias = 0;
    switch (kind) { case 0: ob_crate(hw, hh, dmg); break; case 1: ob_barrel(hw, hh, dmg); break; case 2: ob_stone(hw, hh, dmg); break; default: ob_pod(hw, hh, dmg, tick); break; }
    g_shine = 0;
    if (chunk && hp) { float ex = hp > 0 ? -hw : hw, hd = (hw < hh ? hw : hh) * 0.95f; quad2(v3(ex - 1.6f, -hh, hd + 1.6f), v3(ex + 1.6f, -hh, hd + 1.6f), v3(ex + 1.6f, hh, hd + 1.6f), v3(ex - 1.6f, hh, hd + 1.6f), RGB(255, 176, 76), TK_FLAT, 0.9f); }   /* the glowing saber cut */
    float cs = cosf(rot), sn = sinf(rot);
    for (int i = 0; i < ntr; i++) { Tr *t = &tr[i];
        for (int j = 0; j < 3; j++) { V3 *p = &t->p[j]; float px = p->x * cs - p->y * sn, py = p->x * sn + p->y * cs; p->x = px; p->y = py;
            if (t->smooth) { V3 *n = &t->n[j]; float nx = n->x * cs - n->y * sn, ny = n->x * sn + n->y * cs; n->x = nx; n->y = ny; } }
        { float px = t->ref.x * cs - t->ref.y * sn, py = t->ref.x * sn + t->ref.y * cs; t->ref.x = px; t->ref.y = py; } }
    int sh = g_shadow; g_shadow = 0; flush(&xf); g_shadow = sh;
}
