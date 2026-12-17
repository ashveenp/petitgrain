/* SPDX-License-Identifier: GPL-3.0-only
 * Host check of one gesture (or comet) at a time, with the real piece.c and synth.c.
 *   cc -O2 -ffp-contract=off -I base/include -I app app/piece.c app/synth.c app/tests/grain_gest.c -o OUT -lm
 *   OUT KIND PITCH SEEDS SECONDS [MODE ROOT [out.f32]]    KIND 0 gather 1 shatter 2 bounce 3 flutter 4 smear 5 rustle 6 comet (SECONDS long)
 * For each seed prints: grains, the level of the whole render (rms, dBFS) over the gesture and SECONDS after it, the peak, and the most grains at once.
 * The gesture is at 10 s, so that a gather has room to come in. Not part of the firmware. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "piece.h"
#include "synth.h"
int main(int c, char **a)
{
    static gev_t ev[3000];
    uint32_t seeds, secs, mode = 0, root = 4, s;
    int kind, pitch;
    FILE *f = 0;
    if (c < 5) return 1;
    kind = atoi(a[1]); pitch = atoi(a[2]); seeds = (uint32_t)atoi(a[3]); secs = (uint32_t)atoi(a[4]);
    if (c > 6) { mode = (uint32_t)atoi(a[5]); root = (uint32_t)atoi(a[6]); }
    if (c > 7) f = fopen(a[7], "wb");
    for (s = 1; s <= seeds; s++) {
        float l[256], r[256], peak = 0;
        double acc = 0, n_acc = 0;
        uint32_t n, total = (10u + secs) * 44100u, ne, k = 0;
        synth_init();
        synth_grains_prepare(getenv("GR_SOUND") ? (uint32_t)atoi(getenv("GR_SOUND")) : 0u, mode, root);
        synth_grains_reset_stats();
        ne = (uint32_t)piece_test_grains(s * 2654435761u + 12345u, kind, pitch, 1.0f, 0.5f, 0.3f, (float)secs, ev, 3000);
        for (n = 0; n < total; n += 256) {
            while (k < ne && (int32_t)(ev[k].at - (n + 256u)) < 0) {
                syn_grain_t g = ev[k].g;
                g.wait = ev[k].at > n ? ev[k].at - n : 0;
                synth_grain(&g);
                k++;
            }
            synth_render(l, r, 256);
            if (n >= 7u * 44100u) {
                uint32_t j;
                for (j = 0; j < 256; j++) {
                    acc += 0.5 * ((double)l[j] * l[j] + (double)r[j] * r[j]);
                    n_acc += 1;
                    if (fabsf(l[j]) > peak) peak = fabsf(l[j]);
                    if (fabsf(r[j]) > peak) peak = fabsf(r[j]);
                }
            }
            if (f) { uint32_t j; for (j = 0; j < 256; j++) { float x[2] = {l[j], r[j]}; fwrite(x, 4, 2, f); } }
        }
        printf("%u %.2f %.2f %u %u\n", ne, 10.0 * log10(acc / n_acc + 1e-30), 20.0 * log10(peak + 1e-30), synth_grains_peak(), synth_grains_long());
    }
    return 0;
}
