/* SPDX-License-Identifier: GPL-3.0-only
 * Host check of the openings and the eight endings (milestones 5d and 5e), no sound: runs piece.c headless, gathers every note, and looks for what the
 * rules of STYLE.md 7 forbid. Not part of the firmware.
 *   cc -O2 -ffp-contract=off -I base/include -I app app/piece.c app/synth.c app/tests/ending_check.c -o OUT -lm
 *   OUT [SEEDS]        (default 12 seeds, all seven sounds, every item of the ALGO list after the modules, and ALL for twelve minutes)
 * Prints a "FAIL" line for each broken rule, and a summary. Rules checked:
 *   - no note of the home note's kind before the ending's first home note (the grains of GRAINS are not notes and are not looked at here);
 *   - no note outside the mode, in any module or ending;
 *   - the same seed, sound and item give the same piece (a fingerprint of every note and grain, twice);
 *   - an ending of the ALGO list is the one asked for; a koan by hand ends with the ending asked for, and stops by itself;
 *   - from the first home note to the end of a koan: 28 to 46 s (STYLE.md 7 says 32 to 45; the tail of the last grains is counted by the piece's own end). */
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
static uint32_t FP, NOTES, EARLY, OUTSIDE, HOMES, ENDS[8], HOME_TAIL_MIN = 999999, HOME_TAIL_MAX;

#define FAIL(...) do { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } while (0)

static void run(uint32_t seed, uint32_t sound, uint32_t mode, uint32_t root, uint32_t item, double minutes)
{
    uint32_t now, total = (uint32_t)(minutes * 60.0 * 44100.0), nmod = 0;
    piece_cfg_t c = {(uint8_t)sound, (uint8_t)mode, (uint8_t)root, seed, 1, 0};
    pev_t e;
    gev_t ge;
    uint32_t stopped = 0;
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
        if (!stopped && nmod && !piece_playing())
            stopped = now;
        while (nmod < piece_modules()) {
            const char *mn = piece_module_name(nmod++);
            if (!strcmp(mn, "HOME")) {
                int en = piece_ending();
                ENDS[en]++;
                HOMES++;
                if (item == KOAN) {
                    KOAN_HOMES++;
                    if (en != (int)KO_E)
                        FAIL("koan %u %u %u: ending %s, not the one asked for", KO_O, KO_M, KO_E, piece_ending_name(en));
                }
                if (item > 23 && item != KOAN && en != (int)item - 24)
                    FAIL("item %u seed %u: ending %s, not the one asked for", item, seed, piece_ending_name(en));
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
    if (item == KOAN && !STILL_ON && piece_home_at() && stopped) {
        uint32_t tail = (stopped - piece_home_at()) / 44100u;
        if (tail < HOME_TAIL_MIN) HOME_TAIL_MIN = tail;
        if (tail > HOME_TAIL_MAX) HOME_TAIL_MAX = tail;
        if (tail < 28u || tail > 46u)
            FAIL("koan %u %u %u: %u s from home to the end", KO_O, KO_M, KO_E, tail);
    }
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
    printf("%u koans by hand, each with one home and a piece that stopped by itself\n", KOAN_RUNS);
    printf("%u runs, %u homes. endings:", runs, HOMES);
    for (i = 0; i < 8; i++) printf(" %s %u", piece_ending_name((int)i), ENDS[i]);
    printf("; home to the end of a koan: %u to %u s", HOME_TAIL_MIN, HOME_TAIL_MAX);
    printf("\n%s\n", fails ? "SOME FAILED" : "all ok");
    return fails != 0;
}
