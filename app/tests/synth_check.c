/* SPDX-License-Identifier: GPL-3.0-only
 * Host check of the sound alone (no simulator): renders strikes with the real synth.c and writes raw float32 stereo.
 *   cc -O2 -ffp-contract=off -I base/include -I app app/tests/synth_check.c -o OUT -lm              (the small-memory sound)
 *   cc -O2 -ffp-contract=off -DSYN_REF -I base/include -I app app/tests/synth_check.c -o OUT_ref -lm (same, in floats)
 *   OUT SOUND NOTE VEL DEPTH SECONDS out.f32 [more strikes: SOUND NOTE VEL DEPTH AT_SECONDS ...]
 * Not part of the firmware. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "synth.c"
int main(int c, char **a)
{
    float l[256], r[256];
    uint32_t n, total, i, nstr = 0;
    struct { uint32_t snd; int note; float vel, depth; uint32_t at; } st[64];
    double secs;
    FILE *f;
    clock_t t0;
    uint32_t peak_h = 0, peak_v = 0;
    if (c < 7) return 1;
    secs = atof(a[5]);
    st[nstr].snd = (uint32_t)atoi(a[1]); st[nstr].note = atoi(a[2]); st[nstr].vel = (float)atof(a[3]);
    st[nstr].depth = (float)atof(a[4]); st[nstr].at = 0; nstr++;
    for (i = 7; i + 4 < (uint32_t)c + 0 && nstr < 64; i += 5) {
        st[nstr].snd = (uint32_t)atoi(a[i]); st[nstr].note = atoi(a[i + 1]); st[nstr].vel = (float)atof(a[i + 2]);
        st[nstr].depth = (float)atof(a[i + 3]); st[nstr].at = (uint32_t)(atof(a[i + 4]) * 44100.0); nstr++;
    }
    synth_init();
    f = fopen(a[6], "wb");
    total = (uint32_t)(secs * 44100.0);
    t0 = clock();
    for (n = 0; n < total; n += 256) {
        uint32_t k, j;
        for (k = 0; k < nstr; k++)
            if (st[k].at >= n && st[k].at < n + 256)
                synth_strike(st[k].snd, st[k].note, st[k].vel, st[k].depth, 0.5f, 0, 2, 0xFFFu, 1.0f, 0);
        synth_render(l, r, 256);
        if (synth_harmonics_on() > peak_h) peak_h = synth_harmonics_on();
        if (synth_voices_on() > peak_v) peak_v = synth_voices_on();
        for (j = 0; j < 256; j++) { float s[2] = {l[j], r[j]}; fwrite(s, 4, 2, f); }
    }
    fclose(f);
    fprintf(stderr, "rendered %.1f s in %.2f s of this computer's time; most voices %u, most sine waves %u\n", secs,
            (double)(clock() - t0) / CLOCKS_PER_SEC, peak_v, peak_h);
    fprintf(stderr, "room values that did not fit: %u\n", synth_room_clips());
    fprintf(stderr, "reserved: pool %u B (grain recordings %u), ordinary memory %u B\n", synth_pool_bytes(), synth_grain_bytes(), synth_ram_bytes());
    return 0;
}
