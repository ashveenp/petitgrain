/* SPDX-License-Identifier: GPL-3.0-only
 * Host check: plays a note list written by the sketch (reference/piece.py: "time midi loudness depth attack ring pan mode")
 * through the real synth.c, to compare with the sketch's own sound, and counts how much is sounding at once.
 *   cc -O2 -ffp-contract=off -I base/include -I app app/tests/synth_play.c -o OUT -lm
 *   OUT SOUND ROOT notes.txt out.f32 [seconds [TUNE]]     (SOUND 0 BLOOM .. 4 BRONZE; ROOT the sketch's BASE % 12; TUNE the sketch's PALM, default 0xFFF)
 * Not part of the firmware. */
#include <stdio.h>
#include <stdlib.h>
#include "synth.c"
typedef struct { double t; int n; double v, z, at, rg, pan; int md; } ev_t;
static ev_t E[9000];
int main(int c, char **a)
{
    float l[256], r[256];
    uint32_t sound, root, tune = 0xFFFu, ne = 0, e = 0, total, n, peak_v = 0, peak_h = 0;
    uint64_t sum_h = 0, blocks = 0;
    FILE *f;
    if (c < 5) return 1;
    sound = (uint32_t)atoi(a[1]); root = (uint32_t)atoi(a[2]);
    if (c > 6) tune = (uint32_t)strtoul(a[6], 0, 0);
    f = fopen(a[3], "r");
    while (ne < 9000 && fscanf(f, "%lf %d %lf %lf %lf %lf %lf %d", &E[ne].t, &E[ne].n, &E[ne].v, &E[ne].z, &E[ne].at,
                               &E[ne].rg, &E[ne].pan, &E[ne].md) == 8) ne++;
    fclose(f);
    total = (uint32_t)((c > 5 ? atof(a[5]) : E[ne - 1].t + 60.0) * 44100.0);
    synth_init();
    f = fopen(a[4], "wb");
    for (n = 0; n < total; n += 256) {
        uint32_t j;
        double t = n / 44100.0;
        while (e < ne && E[e].t <= t + 256 / 44100.0) {
            synth_strike(sound, E[e].n, (float)E[e].v, (float)E[e].z, (float)E[e].pan, (uint32_t)E[e].md, root, tune, (float)E[e].rg, (float)E[e].at);
            e++;
        }
        synth_render(l, r, 256);
        j = synth_harmonics_on(); sum_h += j; blocks++;
        if (j > peak_h) peak_h = j;
        if (synth_voices_on() > peak_v) peak_v = synth_voices_on();
        for (j = 0; j < 256; j++) { float s[2] = {l[j], r[j]}; fwrite(s, 4, 2, f); }
    }
    fclose(f);
    fprintf(stderr, "%u notes; most notes at once %u, most sine waves at once %u (average %.1f); room values that did not fit: %u\n",
            ne, peak_v, peak_h, (double)sum_h / (double)blocks, synth_room_clips());
    return 0;
}
