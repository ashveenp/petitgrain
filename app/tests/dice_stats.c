/* SPDX-License-Identifier: GPL-3.0-only
 * Host tool: rolls many tunes with the old DICE and the new one and prints the same measurements for both (milestone 3 follow-up).
 *   cc -O2 -ffp-contract=off -I base/include -I app app/piece.c app/synth.c app/tests/dice_stats.c -o OUT -lm
 *   OUT [count]
 * Not part of the firmware. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "piece.h"

static const char *SH[] = {"arch", "fall", "leap+fill", "question/answer", "wave", "climb"};

static void measure(const char *name, int isnew, int N)
{
    int first[12] = {0}, len[9] = {0}, rng[10] = {0}, ints[7] = {0}, nint = 0, sh[7] = {0}, wide = 0, fb = 0, i, j, k, chg[8] = {0};
    int lastlong = 0, same_int = 0;
    static int8_t seqs[20000][8];
    static float pats[20000][8];
    static char *keys[20000];
    int distinct_pat = 0, maxpat = 0;
    piece_rng_t r = {0x9e3779b9u};
    for (i = 0; i < 20; i++) { r.s ^= r.s << 13; r.s ^= r.s >> 17; r.s ^= r.s << 5; }
    for (i = 0; i < N; i++) {
        tune_t t;
        int shape = -1, ok, mn = 99, mx = 0, nch = 0, lastst = 0;
        float gmax = 0;
        memset(seqs[i], 0, 8);
        if (isnew) ok = tune_dice_ex(&t, &r, &shape);
        else ok = tune_dice_old(&t, &r);
        if (!ok) { fb++; continue; }
        sh[shape < 0 ? 6 : shape]++;
        first[t.d[0] > 11 ? 11 : t.d[0]]++;
        len[t.n]++;
        for (j = 0; j < t.n; j++) { if (t.d[j] < mn) mn = t.d[j]; if (t.d[j] > mx) mx = t.d[j]; }
        rng[mx - mn]++;
        wide += mx - mn >= 5;
        for (j = 0; j + 1 < t.n; j++) {
            int st = t.d[j + 1] - t.d[j], a = st < 0 ? -st : st;
            ints[a > 6 ? 6 : a]++; nint++;
            if (j > 0 && (st > 0) != (lastst > 0)) nch++;
            lastst = st;
            seqs[i][j] = (int8_t)st;
            pats[i][j] = t.rh[j + 1] - t.rh[j];
            if (t.rh[j + 1] - t.rh[j] > gmax) gmax = t.rh[j + 1] - t.rh[j];
        }
        chg[nch > 7 ? 7 : nch]++;
        lastlong += (t.rh[t.n - 1] - t.rh[t.n - 2]) >= gmax - 0.001f;
    }
    printf("\n== %s: %d tunes, %d fell back to FIRST\n", name, N, fb);
    printf("first note:"); for (k = 2; k <= 11; k++) printf(" %d:%.0f%%", k, 100.0 * first[k] / N); printf("\n");
    printf("notes:"); for (k = 4; k <= 7; k++) printf(" %d:%.0f%%", k, 100.0 * len[k] / N); printf("\n");
    printf("range (highest minus lowest step):"); for (k = 2; k <= 8; k++) printf(" %d:%.0f%%", k, 100.0 * rng[k] / N); printf("   5 or more: %.0f%%\n", 100.0 * wide / N);
    printf("intervals (steps):"); for (k = 1; k <= 6; k++) printf(" %d%s:%.0f%%", k, k == 6 ? "+" : "", 100.0 * ints[k] / nint); printf("\n");
    printf("direction changes:"); for (k = 0; k <= 5; k++) printf(" %d:%.0f%%", k, 100.0 * chg[k] / N); printf("\n");
    if (isnew) { printf("shapes:"); for (k = 0; k < 6; k++) printf(" %s %.0f%%", SH[k], 100.0 * sh[k] / N); printf("\n"); }
    printf("last gap is the longest: %.0f%%\n", 100.0 * lastlong / N);
    /* the most common interval pattern and the most common gap pattern */
    {
        static int cnt[20000], cntp[20000];
        for (i = 0; i < N; i++) { cnt[i] = 0; cntp[i] = 0; }
        for (i = 0; i < N; i += 1) {
            int c1 = 0, c2 = 0;
            if (i % 5) continue;
            for (j = 0; j < N; j++) {
                c1 += !memcmp(seqs[i], seqs[j], 8);
                c2 += !memcmp(pats[i], pats[j], sizeof pats[i]);
            }
            if (c1 > maxpat) maxpat = c1;
            if (c2 > distinct_pat) distinct_pat = c2;
        }
        printf("commonest interval pattern: %.1f%% of tunes   commonest gap pattern: %.1f%%\n", 100.0 * maxpat / N, 100.0 * distinct_pat / N);
    }
    (void)keys; (void)same_int;
}

int main(int argc, char **argv)
{
    int N = argc > 1 ? atoi(argv[1]) : 5000;
    if (N > 20000) N = 20000;
    measure("old DICE", 0, N);
    measure("new DICE", 1, N);
    return 0;
}
