/* AI balance check: same-level CPU mirror matches over many pairings; reports finish rate, length, self-KO share. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/game.h"
int main(int argc, char **argv) {
    int cap = argc > 1 ? atoi(argv[1]) : 14400; int stage = argc > 2 ? atoi(argv[2]) : 0;
    Match *m = malloc(sizeof *m);
    printf("lvl  finished  mean_len(s)  KOs/match  selfKO%%\n");
    for (int lv = 1; lv <= 9; lv += (lv == 1 ? 2 : 2)) {
        int fin = 0, n = 0; long len = 0; int kos = 0, self = 0;
        for (int a = 0; a < NUM_FIGHTERS; a++) {
            int pre[2] = { a, (a + 7) % NUM_FIGHTERS }, sk[2] = { 0, 1 }, cpu[2] = { 1, 1 }, l[2] = { lv, lv };
            match_init(m, stage, 2, pre, sk, cpu, l, 77u + a); Pad none[MAX_F]; memset(none, 0, sizeof none);
            int f = 0; for (; f < cap && !m->over; f++) match_step(m, none);
            n++; fin += m->over; len += f; kos += m->stat_kos; self += m->stat_selfko;
        }
        printf(" %d    %3d%%      %6.1f       %5.1f     %3d%%\n", lv, fin * 100 / n, len / (float)n / 60.0f, kos / (float)n, kos ? self * 100 / kos : 0);
    }
    free(m); return 0;
}
