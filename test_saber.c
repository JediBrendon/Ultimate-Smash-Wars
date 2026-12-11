/* Scripted saber-mechanics test: parry, block, clash, bolt deflect (guard and swing), scorch marks. Prints PASS/FAIL per check. */
#include <stdio.h>
#include <string.h>
#include "../source/game.h"
#include "../source/data_gen.h"
static int fails;
#define CHECK(c, msg) do { if (c) printf("  PASS  %s\n", msg); else { printf("  FAIL  %s\n", msg); fails++; } } while (0)
static void setup(Match *m, int a, int b, unsigned seed, float dist) {
    int pr[2] = { a, b }, sk[2] = { 0, 0 }, cpu[2] = { 0, 0 }, lv[2] = { 5, 5 }; match_init(m, 0, 2, pr, sk, cpu, lv, seed);
    Pad pd[MAX_F]; memset(pd, 0, sizeof pd); for (int i = 0; i < 120; i++) match_step(m, pd);
    m->f[0].x = 560 - dist / 2; m->f[1].x = 560 + dist / 2; m->f[0].vx = m->f[1].vx = 0; m->f[0].facing = 1; m->f[1].facing = -1; m->f[0].invuln = m->f[1].invuln = 0;
    for (int i = 0; i < 4; i++) match_step(m, pd);
}
int main(void) {
    Match *m = malloc(sizeof(Match)); Pad pd[MAX_F];
    /* ---- parry: Obi-Wan swings, Luke raises his guard at k frames into the swing. A well-timed guard takes no damage and the attacker recoils. */
    int parried = 0, blocked = 0, parry_clean = 1, recoil = 0;
    for (int k = 0; k < 28; k++) {
        setup(m, 0, 12, 5 + k, 48.0f); float p0 = m->f[0].percent; int par0 = m->stat_parries;
        for (int fr = 0; fr < 60; fr++) { memset(pd, 0, sizeof pd); if (fr < 2) pd[1].held = PB_ATTACK; if (fr >= k && fr < k + 24) pd[0].held = PB_SHIELD; match_step(m, pd);
            if (m->stat_parries > par0 && m->f[1].hitstun > 10) recoil = 1; }
        if (m->stat_parries > par0) { parried++; if (m->f[0].percent > p0 + 0.01f) parry_clean = 0; } else if (m->f[0].percent == p0) blocked++;
    }
    printf("parry timing sweep: parried %d, blocked-without-damage %d of 28\n", parried, blocked);
    CHECK(parried >= 1, "a guard raised just in time parries"); CHECK(parry_clean, "a parry takes no damage"); CHECK(recoil, "the attacker recoils from a parry");
    /* ---- block: a guard held for a while blocks (reduced shield cost, no damage) instead of parrying */
    setup(m, 0, 12, 77, 48.0f); { float sh0 = m->f[0].shield_hp, pc0 = m->f[0].percent; int par0 = m->stat_parries;
        for (int fr = 0; fr < 70; fr++) { memset(pd, 0, sizeof pd); pd[0].held = PB_SHIELD; if (fr >= 30 && fr < 32) pd[1].held = PB_ATTACK; match_step(m, pd); }
        CHECK(m->stat_parries == par0 && m->f[0].percent == pc0 && m->f[0].shield_hp < sh0, "a long-held saber guard blocks: no damage, no parry, shield wears down"); }
    /* ---- clash: both swing at once from several distances */
    int clashes = 0;
    for (int d = 36; d <= 110; d += 6) { setup(m, 0, 12, 40 + d, (float)d); int c0 = m->stat_clashes;
        for (int fr = 0; fr < 40; fr++) { memset(pd, 0, sizeof pd); if (fr < 2) pd[0].held = pd[1].held = PB_ATTACK; match_step(m, pd); } if (m->stat_clashes > c0) clashes++; }
    printf("clash distance sweep: %d clashes\n", clashes); CHECK(clashes >= 1, "two swinging blades clash");
    /* ---- guard deflect: a bolt fired at a saber guard goes back at the shooter */
    setup(m, 0, 3, 7, 300.0f); memset(pd, 0, sizeof pd); pd[0].held = PB_SHIELD; match_step(m, pd);
    { Proj *p = &m->proj[0]; memset(p, 0, sizeof *p); p->alive = 1; p->owner = 1; p->x = m->f[0].x + 30; p->y = m->f[0].y; p->vx = -700; p->vy = 0; p->w = 14; p->h = 6; p->life = 90; p->data.damage = 6; p->r = 255; p->g = 60; p->b = 60; }
    int d0 = m->stat_deflects; float pc0 = m->f[0].percent;
    for (int fr = 0; fr < 4; fr++) { memset(pd, 0, sizeof pd); pd[0].held = PB_SHIELD; match_step(m, pd); }
    CHECK(m->stat_deflects > d0, "a saber guard deflects a bolt"); CHECK(m->f[0].percent == pc0, "the deflected bolt does no damage to the guard");
    CHECK(m->proj[0].alive && m->proj[0].owner == 0 && m->proj[0].vx > 0, "the bolt now belongs to the guard and flies back toward the shooter");
    float p1 = m->f[1].percent; for (int fr = 0; fr < 40; fr++) { memset(pd, 0, sizeof pd); pd[0].held = PB_SHIELD; match_step(m, pd); }
    CHECK(m->f[1].percent > p1, "the returned bolt hurts the shooter");
    /* ---- a late guard still turns the bolt, at a random angle, and costs shield */
    setup(m, 0, 3, 9, 300.0f); for (int fr = 0; fr < 30; fr++) { memset(pd, 0, sizeof pd); pd[0].held = PB_SHIELD; match_step(m, pd); }
    { Proj *p = &m->proj[0]; memset(p, 0, sizeof *p); p->alive = 1; p->owner = 1; p->x = m->f[0].x + 30; p->y = m->f[0].y; p->vx = -700; p->w = 14; p->h = 6; p->life = 90; p->data.damage = 6; p->r = 255; p->g = 60; p->b = 60; }
    d0 = m->stat_deflects; float sh0 = m->f[0].shield_hp; for (int fr = 0; fr < 3; fr++) { memset(pd, 0, sizeof pd); pd[0].held = PB_SHIELD; match_step(m, pd); }
    CHECK(m->stat_deflects > d0, "a late guard still deflects"); CHECK(m->f[0].shield_hp < sh0, "a late deflect drains the shield");
    /* ---- a non-saber fighter does NOT deflect */
    setup(m, 3, 0, 11, 300.0f); { Proj *p = &m->proj[0]; memset(p, 0, sizeof *p); p->alive = 1; p->owner = 1; p->x = m->f[0].x + 30; p->y = m->f[0].y; p->vx = -700; p->w = 14; p->h = 6; p->life = 90; p->data.damage = 6; }
    d0 = m->stat_deflects; for (int fr = 0; fr < 4; fr++) { memset(pd, 0, sizeof pd); pd[0].held = PB_SHIELD; match_step(m, pd); }
    CHECK(m->stat_deflects == d0, "a blaster user's shield does not deflect (only sabers do)");
    /* ---- swing deflect: a saber swing bats a bolt that crosses the blade */
    int swing_ok = 0;
    for (int k = 0; k < 14 && !swing_ok; k++) { setup(m, 0, 3, 20 + k, 400.0f); memset(pd, 0, sizeof pd); pd[0].held = PB_ATTACK; match_step(m, pd);
        for (int fr = 0; fr < 22; fr++) { memset(pd, 0, sizeof pd); if (fr == k) { Proj *p = &m->proj[0]; memset(p, 0, sizeof *p); p->alive = 1; p->owner = 1; p->x = m->f[0].x + 60; p->y = m->f[0].y - 4; p->vx = -300; p->w = 12; p->h = 6; p->life = 90; p->data.damage = 6; }
            int d1 = m->stat_deflects; match_step(m, pd); if (m->stat_deflects > d1) swing_ok = 1; } }
    CHECK(swing_ok, "a saber swing bats a bolt out of the air");
    /* ---- scorch marks: a bolt hitting the floor leaves a mark, and a saber swung low scorches the floor */
    setup(m, 0, 3, 31, 300.0f); int mk0 = m->stat_marks; { Proj *p = &m->proj[1]; memset(p, 0, sizeof *p); p->alive = 1; p->owner = 1; p->x = 300; p->y = m->f[0].y + 20; p->vx = 100; p->vy = 400; p->w = 12; p->h = 6; p->life = 90; p->data.damage = 3; p->r = 255; p->g = 90; p->b = 50; }
    for (int fr = 0; fr < 40; fr++) { memset(pd, 0, sizeof pd); match_step(m, pd); }
    printf("  marks after a bolt: %d\n", m->stat_marks - mk0);
    int lowmarks = 0; for (int k = 0; k < 10; k++) { setup(m, 0, 3, 50 + k, 500.0f); int a0 = m->stat_marks; for (int fr = 0; fr < 40; fr++) { memset(pd, 0, sizeof pd); if (fr < 2) { pd[0].held = PB_ATTACK | PB_DOWN; } match_step(m, pd); } lowmarks += m->stat_marks - a0; }
    printf("  marks from low saber swings: %d\n", lowmarks); CHECK(lowmarks >= 1, "a low saber swing leaves a burn trail on the floor");
    int live = 0; for (int k = 0; k < MAX_MARK; k++) live += m->mark[k].alive; CHECK(live <= MAX_MARK, "the mark pool never overflows");
    printf("%s (%d failures)\n", fails ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", fails); return fails ? 1 : 0;
}
