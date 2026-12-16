/* SPDX-License-Identifier: GPL-3.0-only
 * The room's favourite pitches (STYLE.md 5): strikes every pitch from MIDI 33 to 80 once, in each sound, through this
 * firmware's own room, and measures how loud it comes out (flat, the first 30 s, both channels). What the pitches share
 * (louder when low, quieter when high: a straight line through them) is left alone; what is left over is the room
 * ringing on some pitches, and that is what piece.c takes away again, in tenths of a dB.
 *   cc -O2 -ffp-contract=off -I base/include -I app app/synth.c app/tests/synth_cal.c -o OUT -lm
 *   OUT > app/piece_cal.h        (the whole header, ready to use)
 * Not part of the firmware. */
#include <stdio.h>
#include <math.h>
#include "synth.h"

int main(void)
{
    static double L[SND_N][48];
    int s, p, i;
    printf("/* SPDX-License-Identifier: GPL-3.0-only\n"
           " * The room's favourite pitches: how many tenths of a dB louder than their neighbours each pitch (MIDI 33 .. 80) comes out\n"
           " * of this firmware's own room, for each sound. Made by app/tests/synth_cal.c; the sketch's own table is useless here. */\n"
           "static const int8_t PIECE_CAL[%d][48] = {\n", (int)SND_N);
    for (s = 0; s < (int)SND_N; s++) {
        double sx = 0, sy = 0, sxx = 0, sxy = 0, a, b;
        for (p = 33; p <= 80; p++) {
            float l[256], r[256];
            double e = 0;
            long n, total = 30L * 44100L;
            synth_init();
            synth_strike((uint32_t)s, p, 0.3f, 0.3f, 0.5f, 0, 4, 0xAD6u, 1.0f, 0);   /* E Dorian: BRONZE's overtones are notes of the mode */
            for (n = 0; n < total; n += 256) {
                int j;
                synth_render(l, r, 256);
                for (j = 0; j < 256; j++) e += (double)l[j] * l[j] + (double)r[j] * r[j];
            }
            L[s][p - 33] = 10.0 * log10(e / (double)total + 1e-30);
            sx += p; sy += L[s][p - 33]; sxx += (double)p * p; sxy += p * L[s][p - 33];
        }
        b = (48 * sxy - sx * sy) / (48 * sxx - sx * sx);
        a = (sy - b * sx) / 48;
        printf("    {");
        for (i = 0; i < 48; i++) {
            double c = L[s][i] - (a + b * (33 + i));
            long t = lround(c * 10.0);
            if (t > 70) t = 70;
            if (t < -70) t = -70;
            printf("%ld%s", t, i < 47 ? ", " : "");
        }
        printf("}%s\n", s < (int)SND_N - 1 ? "," : "");
    }
    printf("};\n");
    return 0;
}
