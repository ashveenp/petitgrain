/* SPDX-License-Identifier: GPL-3.0-only
 * Host tool for the engine of piece.c (milestone 3): reads cases on standard input, prints what the engine makes of them.
 * app/tests/engine_check.py writes the cases, runs this, and compares with the sketch (reference/piece.py).
 *   cc -O2 -ffp-contract=off -I base/include -I app app/piece.c app/synth.c app/tests/engine_check.c -o OUT -lm
 * Cases:   G mode root n d1..dn t1..tn          palette, held-back steps, the nine phrases, the counter-motif (no dice)
 *          K mode n t1 p1 .. tn pn              a tune from played keys: steps, times, home note
 *          D count seed                         `count` tunes rolled by the first DICE (the sketch's tune()), one per line
 *          N count seed                         `count` tunes rolled by the new DICE (six shapes), the shape first on each line
 * Not part of the firmware. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "piece.h"

static void show(const char *name, const phrase_t *p)
{
    uint32_t i;
    printf("%s", name);
    for (i = 0; i < p->n; i++)
        printf(" %d", p->d[i]);
    printf(" |");
    for (i = 0; i < p->n; i++)
        printf(" %.2f", p->rh[i]);
    printf("\n");
}

int main(void)
{
    char c[8];
    while (scanf("%7s", c) == 1) {
        if (c[0] == 'G') {
            tune_t t;
            grown_t g;
            int mode, root, n, i;
            static const char *const NM[PH_COUNT] = {"A", "A2", "B", "C", "D", "E", "F", "H", "N", "CT"};
            if (scanf("%d %d %d", &mode, &root, &n) != 3) return 1;
            memset(&t, 0, sizeof t);
            t.n = (uint8_t)n;
            for (i = 0; i < n; i++) { int d; if (scanf("%d", &d) != 1) return 1; t.d[i] = (int8_t)d; }
            for (i = 0; i < n; i++) { float x; if (scanf("%f", &x) != 1) return 1; t.rh[i] = x; }
            piece_grow(&t, (uint32_t)mode, (uint32_t)root, 0, &g);
            printf("pal");
            for (i = 0; i < 7; i++) if ((g.pal >> i) & 1) printf(" %d", i);
            printf(" held");
            { static const int8_t H[6] = {2, 3, 4, 5, 6, 0}; for (i = 0; i < 6; i++) if ((g.held >> H[i]) & 1) printf(" %d", H[i]); }
            printf(" tune %u\n", g.tune);
            for (i = 0; i < PH_COUNT; i++)
                show(NM[i], &g.ph[i]);
        } else if (c[0] == 'K') {
            keys_t k;
            tune_t t;
            uint8_t root = 0;
            int mode, n, i, ok;
            if (scanf("%d %d", &mode, &n) != 2) return 1;
            memset(&k, 0, sizeof k);
            k.n = (uint8_t)n;
            for (i = 0; i < n; i++) { int p; float x; if (scanf("%f %d", &x, &p) != 2) return 1; k.at[i] = x; k.note[i] = (int16_t)p; }
            ok = tune_keys(&t, &root, &k, (uint32_t)mode);
            if (!ok) { printf("none\n"); continue; }
            printf("root %d\n", root);
            { phrase_t p; memset(&p, 0, sizeof p); p.n = t.n; for (i = 0; i < t.n; i++) { p.d[i] = t.d[i]; p.rh[i] = t.rh[i]; } show("tune", &p); }
        } else if (c[0] == 'D' || c[0] == 'N') {
            int isnew = c[0] == 'N';
            int count, i, j;
            unsigned seed;
            piece_rng_t r;
            if (scanf("%d %u", &count, &seed) != 2) return 1;
            r.s = seed ? seed : 1u;
            for (i = 0; i < 8; i++) { r.s ^= r.s << 13; r.s ^= r.s >> 17; r.s ^= r.s << 5; }
            for (i = 0; i < count; i++) {
                tune_t t;
                int shape = -1, ok = isnew ? tune_dice_ex(&t, &r, &shape) : tune_dice_old(&t, &r);
                if (isnew) printf("%d ", shape);
                printf("%d", ok);
                for (j = 0; j < t.n; j++) printf(" %d", t.d[j]);
                printf(" |");
                for (j = 0; j < t.n; j++) printf(" %.2f", t.rh[j]);
                printf("\n");
            }
        }
    }
    return 0;
}
