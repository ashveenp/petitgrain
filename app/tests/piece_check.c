/* SPDX-License-Identifier: GPL-3.0-only
 * Host check of the piece and the sound together (no simulator): runs piece.c into synth.c for some minutes.
 *   cc -O2 -ffp-contract=off -I base/include -I app app/piece.c app/synth.c app/tests/piece_check.c -o OUT -lm
 *   OUT SEED SOUND MODE ROOT MINUTES [out.f32 [TUNE [ONLY]]]    (TUNE 0 FIRST, 1 DICE, 3 OLD DICE)       (SOUND 0 BLOOM, 1 POND, 2 DUSK, 3 GLASS, 4 SILT, 5 EMBER, 6 HALO)
 * Prints the first events, a fingerprint of all of them (same seed, same piece), the first telling's phrases, and the
 * loudness rule of STYLE.md 5: no phrase peaks more than 8 dB above the median note, measured flat.
 * Not part of the firmware. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "piece.h"
#include "synth.h"

typedef struct { uint32_t at; int note; float vel, depth, pan; uint8_t ph; } rec_t;
static rec_t REC[4000];
static uint32_t nrec;

static uint32_t GFP, NGR;                    /* a fingerprint of all the grains, and how many were heard */
static uint32_t EARLY;                      /* notes of the home note's kind struck before the ending's first home note */
static uint32_t VMAX, STEALS;                        /* the most notes sounding at once (synth voices); */
static float PEAK;                           /* the largest sample of either side, over the whole run */
static uint32_t ONLY;                        /* 0 every module in turn, 1 .. 17 one of them alone (the 8th argument) */
static uint32_t SRC;                         /* 0 FIRST, 1 DICE (the 7th argument) */
static uint32_t run(uint32_t seed, uint32_t sound, uint32_t mode, uint32_t root, double minutes, float *rms100, uint32_t *nwin, FILE *f, int verbose)
{
    float l[256], r[256];
    uint32_t now = 0, total = (uint32_t)(minutes * 60.0 * 44100.0), fp = 2166136261u, w = 0, acc_n = 0;
    double acc = 0;
    piece_cfg_t c = {(uint8_t)sound, (uint8_t)mode, (uint8_t)root, seed, (uint8_t)SRC, 0};
    pev_t e;
    synth_init();
    nrec = 0;
    GFP = 2166136261u;
    NGR = 0;
    synth_grains_reset_stats();
    VMAX = STEALS = EARLY = 0;
    uint32_t nmod = 0;
    piece_only(ONLY);
    piece_start(&c, now);
    for (now = 0; now < total; now += 256) {
        uint32_t j, ph_seen;
        piece_run(now);
        while (verbose && nmod < piece_modules()) {
            const char *mn = piece_module_name(nmod++);
            printf("module %-8s decided at %6.1f s", mn, now / 44100.0);
            if (!strcmp(mn, "HOME"))
                printf("   way %s, ending %s", piece_way_name(piece_way()), piece_ending_name(piece_ending()));
            printf("\n");
        }
        while (piece_pop(now + 256, &e)) {
            uint32_t h[4] = {e.at, (uint32_t)e.note, (uint32_t)(e.vel * 1e6f), (uint32_t)(e.depth * 1e4f)};
            uint32_t k;
            for (k = 0; k < 4; k++) { fp ^= h[k]; fp *= 16777619u; }
            if (nrec < 4000) { REC[nrec].at = e.at; REC[nrec].note = e.note; REC[nrec].vel = e.vel; REC[nrec].depth = e.depth; REC[nrec].pan = e.pan; nrec++; }
            if (synth_voices_on() >= SYN_VOICES) STEALS++;
            if ((((int)e.note - 48 - (int)root) % 12 + 12) % 12 == 0 && (!piece_home_at() || (int32_t)(e.at - piece_home_at() + 441u) < 0)) { EARLY++; if (getenv("PC_EARLY")) printf("early note %d at %.2f s, home_at %.2f\n", e.note, e.at / 44100.0, piece_home_at() / 44100.0); }   /* a home note before the ending's first */
            synth_strike(e.sound, e.note, e.vel, e.depth, e.pan, c.mode, c.root + 0u, e.ring, e.arrive);
        }
        {
            gev_t ge;
            while (piece_pop_grain(now + 256, &ge)) {
                syn_grain_t g = ge.g;
                uint32_t h[4] = {ge.at, ge.g.pos, (uint32_t)(ge.g.gain * 1e5f), ge.g.len}, k;
                for (k = 0; k < 4; k++) { GFP ^= h[k]; GFP *= 16777619u; }
                NGR++;
                g.wait = (int32_t)(ge.at - now) > 0 ? ge.at - now : 0;
                if (!getenv("PC_NOGRAINS")) synth_grain(&g);
            }
        }
        synth_render(l, r, 256);
        if (synth_voices_on() > VMAX) VMAX = synth_voices_on();
        for (j = 0; j < 256; j++) {
            double m = 0.5 * (l[j] + r[j]);
            if (getenv("PC_STEREO")) m = sqrt(0.5 * ((double)l[j] * l[j] + (double)r[j] * r[j]));   /* the power of both sides, not of their sum: a note panned hard to one side counts as much as one in the middle */
            if (fabsf(l[j]) > PEAK) PEAK = fabsf(l[j]);
            if (fabsf(r[j]) > PEAK) PEAK = fabsf(r[j]);
            acc += m * m; acc_n++;
            if (acc_n == 4410) { if (rms100 && w < *nwin) rms100[w] = (float)(10.0 * log10(acc / acc_n + 1e-30)); w++; acc = 0; acc_n = 0; }
            if (f) { float s[2] = {l[j], r[j]}; fwrite(s, 4, 2, f); }
        }
    }
    if (nwin) *nwin = w;
    (void)verbose;
    return fp;
}

static int cmpf(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x < y ? -1 : x > y; }

int main(int ac, char **av)
{
    uint32_t seed, sound, mode, root, nw = 0, fp1, fp2, i;
    double minutes;
    static float rms[20000];
    float lev[4000], sorted[4000], med, worst = -1e9f, worst_at = 0;
    uint32_t worst_n = 0;
    FILE *f = 0;
    if (ac < 6) return 1;
    seed = (uint32_t)atoi(av[1]); sound = (uint32_t)atoi(av[2]); mode = (uint32_t)atoi(av[3]); root = (uint32_t)atoi(av[4]); minutes = atof(av[5]);
    SRC = ac > 7 ? (uint32_t)atoi(av[7]) : 0;
    ONLY = ac > 8 ? (uint32_t)atoi(av[8]) : 0;
    if (ac > 6 && av[6][0] != '-') f = fopen(av[6], "wb");   /* "-": no file */
    nw = 20000;
    fp1 = run(seed, sound, mode, root, minutes, rms, &nw, f, 1);
    if (f) fclose(f);
    {
        uint32_t nw2 = 0;
        fp2 = run(seed, sound, mode, root, minutes, 0, &nw2, 0, 0);
    }
    printf("seed %u sound %s mode %u home note MIDI %u: %u notes, fingerprint %08x, again %08x -> %s\n", seed, synth_name(sound), mode, 48 + root, nrec, fp1, fp2, fp1 == fp2 ? "same piece" : "DIFFERENT");
    {   /* where phrases stand: the first note after a silence of 3 s, against the one before it */
        uint32_t k, n = 0, close = 0; float sum = 0, mn = 1, mx = 0, lastp = -1;
        for (k = 1; k < nrec && k < 4000; k++) {
            if ((REC[k].at - REC[k - 1].at) / 44100.0 > 3.0) {
                if (lastp >= 0) { float d = fabsf(REC[k].pan - lastp); sum += d; n++; if (d < 0.2f) close++; }
                lastp = REC[k].pan;
                if (REC[k].pan < mn) mn = REC[k].pan;
                if (REC[k].pan > mx) mx = REC[k].pan;
            }
        }
        printf("places: %u phrase starts, pan from %.2f to %.2f, mean step from the one before %.2f, %u closer than 0.2\n", n, mn, mx, n ? sum / n : 0, close);
    }
    printf("grains: %u, fingerprint %08x, at most %u at once, %u cut short (16 at once), %u read past the end of their recording, peak %.1f dBFS\n", NGR, GFP, synth_grains_peak(), synth_grains_dropped(), synth_grains_long(), 20 * log10(PEAK + 1e-9));
    if (getenv("PC_DUMP"))
        for (i = 0; i < nrec; i++)
            printf("  note %7.2f s  %3d  vel %5.1f dB  depth %.2f  pan %.2f\n", REC[i].at / 44100.0, REC[i].note, 20 * log10(REC[i].vel), REC[i].depth, REC[i].pan);
    for (i = 0; i < nrec && i < 12; i++)
        printf("  %7.2f s  note %3d  vel %5.1f dB  depth %.2f\n", REC[i].at / 44100.0, REC[i].note, 20 * log10(REC[i].vel), REC[i].depth);
    /* the loudness rule: the level of each note is the loudest 100 ms in the 4 s after it; a phrase (a group of notes closer than 3.5 s) peaks at its loudest note */
    for (i = 0; i < nrec; i++) {
        uint32_t w0 = REC[i].at / 4410, k;
        float m = -200;
        for (k = w0; k < w0 + 40 && k < nw; k++) if (rms[k] > m) m = rms[k];
        lev[i] = m; sorted[i] = m;
    }
    qsort(sorted, nrec, sizeof(float), cmpf);
    med = nrec ? sorted[nrec / 2] : 0;
    {
        uint32_t s0 = 0;
        for (i = 1; i <= nrec; i++)
            if (i == nrec || REC[i].at - REC[i - 1].at > (uint32_t)(3.5 * 44100)) {
                float pk = -200; uint32_t k;
                for (k = s0; k < i; k++) if (lev[k] > pk) pk = lev[k];
                if (pk - med > worst) { worst = pk - med; worst_at = REC[s0].at / 44100.0f; worst_n = i - s0; }
                s0 = i;
            }
    }
    {   /* how loud the module is over the whole run: the mean power of the 100 ms windows, and the mean over the windows that are not near silence (within 40 dB of the loudest) */
        double all = 0, mx = -200, on = 0; uint32_t k, non = 0;
        for (k = 0; k < nw; k++) { all += pow(10, rms[k] / 10); if (rms[k] > mx) mx = rms[k]; }
        for (k = 0; k < nw; k++) if (rms[k] > mx - 40) { on += pow(10, rms[k] / 10); non++; }
        printf("mean level over the run %.1f dB, over the sounding part %.1f dB\n", 10 * log10(all / (nw ? nw : 1) + 1e-30), 10 * log10(on / (non ? non : 1) + 1e-30));
    }
    {   /* the loud moments: percentiles of the 100 ms levels, and of a 1 s average */
        static float t[20000], u[20000]; uint32_t k, j, nu = 0;
        for (k = 0; k < nw; k++) t[k] = rms[k];
        qsort(t, nw, sizeof(float), cmpf);
        for (k = 0; k + 10 <= nw; k += 5) { double a = 0; for (j = 0; j < 10; j++) a += pow(10, rms[k + j] / 10); u[nu++] = (float)(10 * log10(a / 10 + 1e-30)); }
        qsort(u, nu, sizeof(float), cmpf);
        printf("100 ms levels: p50 %.1f p90 %.1f p99 %.1f; 1 s levels: p50 %.1f p90 %.1f p99 %.1f; peak sample %.1f dBFS\n", t[nw / 2], t[nw * 9 / 10], t[nw * 99 / 100], u[nu / 2], u[nu * 9 / 10], u[nu * 99 / 100], 20 * log10(PEAK + 1e-12));
    }
    printf("median note level %.1f dB (flat, 100 ms), loudest phrase %.1f dB above it (rule: at most 8)  %s\n", med, worst, worst <= 8.0f ? "ok" : "TOO LOUD");
    printf("loudest phrase starts at %.1f s, %u notes\n", worst_at, worst_n);
    for (i = 0; i < nrec; i++)
        if (REC[i].at / 44100.0f >= worst_at - 8.0f && REC[i].at / 44100.0f <= worst_at + 8.0f)
            printf("    %7.2f s  note %3d  vel %5.1f dB  depth %.2f  level %.1f\n", REC[i].at / 44100.0, REC[i].note, 20 * log10(REC[i].vel), REC[i].depth, lev[i] - med);
    if (getenv("PC_RMS")) { FILE *q = fopen(getenv("PC_RMS"), "w"); uint32_t k; for (k = 0; q && k < nw; k++) fprintf(q, "%.2f\n", rms[k]); if (q) fclose(q); }
    printf("most notes sounding at once: %u, strikes that found all %u voices taken: %u\n", VMAX, (unsigned)SYN_VOICES, STEALS);
    printf("home notes struck before the ending's first: %u\n", EARLY);
    printf("tune an octave lower: %s\n", piece_low() ? "yes" : "no");
    printf("peak sample %.1f dBFS\n", 20 * log10(PEAK + 1e-12));
    printf("room values that did not fit: %u\n", synth_room_clips());
    return 0;
}
