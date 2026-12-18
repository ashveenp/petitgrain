/* SPDX-License-Identifier: GPL-3.0-only
 * Host check of the openings, the endings and the ways home (milestone 5d), no sound: runs piece.c headless, gathers every note, and looks for what the
 * rules of STYLE.md 7 forbid. Not part of the firmware.
 *   cc -O2 -ffp-contract=off -I base/include -I app app/piece.c app/synth.c app/tests/ending_check.c -o OUT -lm
 *   OUT [SEEDS]        (default 12 seeds, all seven sounds, every item of the ALGO list after the modules, and ALL for twelve minutes)
 * Prints a "FAIL" line for each broken rule, and a summary. Rules checked:
 *   - no note of the home note's kind before the ending's first home note (the grains of GRAINS are not notes and are not looked at here);
 *   - no note outside the mode, in any module or ending;
 *   - the same seed, sound and item give the same piece (a fingerprint of every note and grain, twice);
 *   - a drawn ending is never the one of the round before; WHOLE is never followed by ANSWER or FLOOR;
 *   - the way home asks for what was played: TOGETHER only after COUNTER, CHORDS only after PAIR, SPARKS only after DUST, ASK or HAZE (and, for 20000
 *     throws, the odds of the sketch: WHOLE, BARE and FAR 2 each, SPARKS 2, TOGETHER 6, CHORDS 4). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "piece.h"
#include "synth.h"

static const int8_t MODE[4][7] = {{0, 2, 3, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}};
static int fails;
static uint32_t KO_O, KO_M, KO_E;            /* item KOAN: the beginning, the card between and the ending put together by piece_koan */
#define KOAN 1000u
static uint32_t STILL_ON, KOAN_RUNS, KOAN_HOMES;
static uint32_t FP, NOTES, EARLY, OUTSIDE, HOMES, LAST_END_REPEAT, WHOLE_BAD, ENDS[6], WAYS[6];

#define FAIL(...) do { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } while (0)

static void run(uint32_t seed, uint32_t sound, uint32_t mode, uint32_t root, uint32_t item, double minutes)
{
    uint32_t now, total = (uint32_t)(minutes * 60.0 * 44100.0), nmod = 0;
    piece_cfg_t c = {(uint8_t)sound, (uint8_t)mode, (uint8_t)root, seed, 1, 0};
    pev_t e;
    gev_t ge;
    int last_end = -1;
    synth_init();
    FP = 2166136261u;
    NOTES = EARLY = OUTSIDE = 0;
    if (item == KOAN)
        piece_koan(KO_O, KO_M, KO_E);
    else
        piece_only(item);
    piece_start(&c, 0);
    for (now = 0; now < total; now += 256) {
        piece_run(now);
        while (nmod < piece_modules()) {
            const char *mn = piece_module_name(nmod++);
            if (!strcmp(mn, "HOME")) {
                int en = piece_ending(), w = piece_way();
                ENDS[en]++;
                WAYS[w]++;
                HOMES++;
                if (item == KOAN) {
                    int want = KO_O == 2 || KO_O == 3 ? 0 : KO_O == 4 ? 4 : 1;   /* WHOLE after a FOG, TOGETHER after a DUET, BARE otherwise */
                    KOAN_HOMES++;
                    if (en != (int)KO_E)
                        FAIL("koan %u %u %u: ending %s, not the one asked for", KO_O, KO_M, KO_E, piece_ending_name(en));
                    if (w != want && !(w == 1 && want == 0 && (en == 1 || en == 2)))
                        FAIL("koan %u %u %u: way %s", KO_O, KO_M, KO_E, piece_way_name(w));
                }
                if (item > 21 && item <= 27 && en != (int)item - 22)
                    FAIL("item %u seed %u: ending %s, not the one asked for", item, seed, piece_ending_name(en));
                if (item > 27 && last_end == en) {
                    FAIL("item %u seed %u: ending %s twice in a row", item, seed, piece_ending_name(en));
                    LAST_END_REPEAT++;
                }
                if (w == 0 && (en == 1 || en == 2)) {
                    FAIL("item %u seed %u: WHOLE before %s", item, seed, piece_ending_name(en));
                    WHOLE_BAD++;
                }
                last_end = en;
            }
        }
        while (piece_pop(now + 256, &e)) {
            uint32_t h[4] = {e.at, (uint32_t)e.note, (uint32_t)(e.vel * 1e6f), (uint32_t)(e.depth * 1e4f)}, k;
            int pc = (((int)e.note - 48 - (int)root) % 12 + 12) % 12, in = 0;
            for (k = 0; k < 4; k++) { FP ^= h[k]; FP *= 16777619u; }
            NOTES++;
            for (k = 0; k < 7; k++)
                in |= pc == MODE[mode][k];
            if (!in) OUTSIDE++;
            if (pc == 0 && (!piece_home_at() || (int32_t)(e.at - piece_home_at() + 441u) < 0)) EARLY++;
        }
        while (piece_pop_grain(now + 256, &ge)) {
            uint32_t h[3] = {ge.at, ge.g.pos, ge.g.len}, k;
            for (k = 0; k < 3; k++) { FP ^= h[k]; FP *= 16777619u; }
        }
    }
    STILL_ON = piece_playing();
    piece_stop();
}

int main(int ac, char **av)
{
    uint32_t seeds = ac > 1 ? (uint32_t)atoi(av[1]) : 12, sd, snd, item, runs = 0, i;
    for (sd = 1; sd <= seeds; sd++)
        for (snd = 0; snd < 7; snd++)
            for (item = 0; item <= piece_only_count(); item++) {
                uint32_t mode, root, f1, bad_early, bad_out;
                if (item >= 1 && item <= 17)
                    continue;                          /* the older modules are checked by piece_check and the tests */
                mode = (sd + snd) & 3u;
                root = (sd * 5u + snd) % 12u;
                run(sd, snd, mode, root, item, item ? 3.6 : 12.0);
                f1 = FP; bad_early = EARLY; bad_out = OUTSIDE;
                runs++;
                if (item == 0 && EARLY)
                    FAIL("ALL seed %u sound %u: %u home notes though home was never reached", sd, snd, EARLY);
                else if (bad_early)
                    FAIL("item %u seed %u sound %u mode %u root %u: %u home notes before the ending's first", item, sd, snd, mode, root, bad_early);
                if (bad_out)
                    FAIL("item %u seed %u sound %u mode %u root %u: %u notes outside the mode", item, sd, snd, mode, root, bad_out);
                if (sd <= 2 && snd <= 1) {
                    run(sd, snd, mode, root, item, item ? 3.6 : 12.0);
                    if (FP != f1)
                        FAIL("item %u seed %u sound %u: not the same piece twice", item, sd, snd);
                }
            }
    {   /* a koan by hand: every beginning, every card between (and none), every ending, 3 seeds, two sounds: home once, in the end the piece stops by itself */
        uint32_t o, m, e, n = 0;
        for (o = 0; o < piece_opening_count(); o++)
            for (m = 0; m < piece_middle_count(); m++)
                for (e = 0; e < piece_ending_count(); e++) {
                    if ((o * 7u + m * 3u + e) % 5u)
                        continue;                          /* a fifth of the 768 combinations, spread over all three */
                    KO_O = o; KO_M = m; KO_E = e;
                    run(1 + n % 3u, n % 7u, n % 4u, (n * 5u) % 12u, KOAN, 8.0);
                    n++;
                    KOAN_RUNS++;
                    if (STILL_ON)
                        FAIL("koan %u %u %u: still playing after 8 minutes", o, m, e);
                    if (EARLY)
                        FAIL("koan %u %u %u: %u home notes before the ending's first", o, m, e, EARLY);
                    if (OUTSIDE)
                        FAIL("koan %u %u %u: %u notes outside the mode", o, m, e, OUTSIDE);
                }
        if (KOAN_HOMES != KOAN_RUNS)
            FAIL("koans: %u runs, %u homes", KOAN_RUNS, KOAN_HOMES);
    }
    {   /* the way home asks for what was played */
        uint32_t cnt[6] = {0}, played, n = 20000, r;
        static const uint32_t DUSTY = (1u << 3) | (1u << 2) | (1u << 15), CT = 1u << 5, PR = 1u << 12;   /* DUST, ASK, HAZE; COUNTER; PAIR (the module numbers of piece.c) */
        for (r = 0; r < n; r++)
            cnt[piece_test_way(DUSTY | CT | PR, r + 1)]++;
        printf("ways with everything played (20000): WHOLE %.3f BARE %.3f FAR %.3f SPARKS %.3f TOGETHER %.3f CHORDS %.3f (sketch: %.3f %.3f %.3f %.3f %.3f %.3f)\n",
               cnt[0] / (float)n, cnt[1] / (float)n, cnt[2] / (float)n, cnt[3] / (float)n, cnt[4] / (float)n, cnt[5] / (float)n, 2 / 18.f, 2 / 18.f, 2 / 18.f, 2 / 18.f, 6 / 18.f, 4 / 18.f);
        for (played = 0; played < 8; played++) {
            uint32_t m = ((played & 1u) ? DUSTY : 0) | ((played & 2u) ? CT : 0) | ((played & 4u) ? PR : 0);
            for (r = 0; r < 2000; r++) {
                int w = piece_test_way(m, r + 1);
                if (w == 3 && !(m & DUSTY)) FAIL("SPARKS without DUST, ASK or HAZE");
                if (w == 4 && !(m & CT)) FAIL("TOGETHER without COUNTER");
                if (w == 5 && !(m & PR)) FAIL("CHORDS without PAIR");
            }
        }
    }
    printf("%u koans by hand, each with one home and a piece that stopped by itself\n", KOAN_RUNS);
    printf("%u runs, %u homes. endings:", runs, HOMES);
    for (i = 0; i < 6; i++) printf(" %s %u", piece_ending_name((int)i), ENDS[i]);
    printf("; ways:");
    for (i = 0; i < 6; i++) printf(" %s %u", piece_way_name((int)i), WAYS[i]);
    printf("\n%s\n", fails ? "SOME FAILED" : "all ok");
    return fails != 0;
}
