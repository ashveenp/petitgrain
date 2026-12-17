/* SPDX-License-Identifier: GPL-3.0-only
 * Host check of the grain recordings and the grain player alone (no simulator).

 *   OUT rec MODE ROOT out.bin      writes the seven recordings, 7 x 22,050 signed bytes (mu-law)
 *   OUT play MODE ROOT out.f32     plays one of each shape, then a burst of 40 grains at once, and prints what the player did
 * Not part of the firmware. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "synth.c"
int main(int c, char **a)
{
    uint32_t mode, root;
    clock_t t0;
    if (c < 5) return 1;
    mode = (uint32_t)atoi(a[2]);
    root = (uint32_t)atoi(a[3]);
    synth_init();
    t0 = clock();
    synth_grains_prepare(getenv("GR_SOUND") ? (uint32_t)atoi(getenv("GR_SOUND")) : 0u, mode, root);
    printf("recordings made in %.3f s of this computer\n", (double)(clock() - t0) / CLOCKS_PER_SEC);
    if (!strcmp(a[1], "rec")) {
        FILE *f = fopen(a[4], "wb");
        fwrite(grain_rec, 1, sizeof grain_rec, f);
        fclose(f);
        for (uint32_t j = 0; j < GRAIN_N; j++) printf("recording %u: note %d\n", j, grain_note[j]);
    } else {
        float l[256], r[256];
        FILE *f = fopen(a[4], "wb");
        uint32_t total = 44100u * 6u, i, n;
        for (n = 0; n < total; n += 256u) {
            if (n == 0) {
                for (i = 0; i < 3; i++) {
                    syn_grain_t g = {(uint8_t)(i * 2u), (uint8_t)i, 2000, 44100u * (i + 1u) * 2u / 3u * 0u + i * 22050u, 20000, 2.0f, 1.0f, 0.5f, 0.5f, 0.3f};
                    synth_grain(&g);
                }
            }
            synth_render(l, r, 256);
            for (i = 0; i < 256; i++) { fwrite(&l[i], 4, 1, f); fwrite(&r[i], 4, 1, f); }
        }
        fclose(f);
        printf("peak at once %u, dropped %u, played %u\n", synth_grains_peak(), synth_grains_dropped(), synth_grains_played());
    }
    return 0;
}
