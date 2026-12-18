/* SPDX-License-Identifier: GPL-3.0-only
 * PETITGRAIN: the piece. Ported in behaviour from reference/piece.py (the desktop sketch): notes(), the TUNE module's
 * three tellings, surface() (the pond has a level), the room's favourite pitches, and dress() (arrival for dark sounds).
 *
 * Milestone 2: the FIRST tune told over and over from different places, with silence between.
 * Milestone 3: the engine. Any tune (FIRST, DICE, KEYS), its palette, the nine phrases and the counter-motif grown from it (piece.py
 * tune(), listen(), palette(), grow(), grow2(), counter(), vary()), and the far double. The form (which module when) is milestone 5:
 * until then PLAY tells the tune and then, as scaffolding, visits each phrase in turn.
 *
 * Two random generators, one for the form, one for the notes (the sound's own dice are in synth.c). The same tune, seed
 * and settings give the same piece. */
#include <stdint.h>
#include "fastmath.h"
#include "synth.h"
#include "piece.h"
#include "piece_cal.h"

#define memset __builtin_memset                /* the firmware has no <string.h>; the compiler's own calls are there */
#define memcpy __builtin_memcpy
#define memcmp __builtin_memcmp

#define SR 44100.0f

/* ---------------------------------------------------------------- the queue between the main loop and the audio */
#define Q_N 32u
static pev_t Q[Q_N];
static volatile uint32_t q_head, q_tail;     /* the main loop writes head, the audio reads tail */
static volatile uint8_t flush_req;
static volatile uint32_t flush_to;           /* what was queued when a flush was asked for: only that is dropped */
static void flush(void) { flush_to = q_head; flush_req = 1; }

static void push(const pev_t *e)
{
    uint32_t h = q_head, n = (h + 1u) % Q_N;
    if (n == q_tail)
        return;                              /* full: a note is lost rather than a clock */
    Q[h] = *e;
    q_head = n;
}

int piece_pop(uint32_t until, pev_t *e)
{
    if (flush_req) {
        q_tail = flush_to;
        flush_req = 0;
    }
    if (q_tail == q_head || (int32_t)(Q[q_tail].at - until) >= 0)
        return 0;
    *e = Q[q_tail];
    q_tail = (q_tail + 1u) % Q_N;
    return 1;
}


/* ================================================================ the engine: a tune, its palette, the phrases that grow from it ====
 * Pure functions: the same tune, mode, root and dice give the same answer, whenever they are called. Nothing here knows about time
 * or about the piece in progress, so a new tune can be set up in the middle of a piece (LONG does it four times). */
static const int8_t MODE[4][7] = {{0, 2, 3, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}};
static int fdiv(int a, int b) { int q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
static int cls(int d) { int m = d % 7; return m < 0 ? m + 7 : m; }
static int is_home(int d) { return cls(d) == 1; }          /* step 1 is the root: never played before the end */
static int fix(int d, int way) { return is_home(d) ? d + way : d; }
static int in_pal(uint8_t pal, int d) { return (pal >> cls(d)) & 1; }
static float r2(float x) { return fm_floorf(x * 100.0f + 0.5f) / 100.0f; }   /* round(x, 2) */
static int clampi(int x, int a, int b) { return x < a ? a : x > b ? b : x; }

static float r01(piece_rng_t *r)                 /* 0 .. 1; with no generator, always 0 (the tests use this for the counter-motif) */
{
    if (!r)
        return 0.0f;
    r->s ^= r->s << 13;
    r->s ^= r->s >> 17;
    r->s ^= r->s << 5;
    return (float)(r->s >> 8) * (1.0f / 16777216.0f);
}
static uint32_t rpick(piece_rng_t *r, uint32_t n) { uint32_t k = (uint32_t)(r01(r) * (float)n); return k >= n ? n - 1u : k; }   /* 0 .. n-1 */
static float runi(piece_rng_t *r, float a, float b) { return a + (b - a) * r01(r); }
static float rgauss(piece_rng_t *r, float sd)    /* about normal: three dice added */
{
    return (r01(r) + r01(r) + r01(r) - 1.5f) * 2.0f * sd;
}

/* ---------------------------------------------------------------- tunes */
void tune_first(tune_t *t)
{
    static const int8_t A[5] = {5, 7, 6, 4, 5};
    static const float RH[5] = {0, 1.7f, 2.5f, 3.3f, 5.3f};
    uint32_t i;
    memset(t, 0, sizeof *t);
    for (i = 0; i < 5; i++) {
        t->d[i] = A[i];
        t->rh[i] = RH[i];
    }
    t->n = 5;
}

/* the first DICE (milestone 3), kept as TUNE_DICE_OLD for comparing by ear; milestone 6 removes it.
   piece.py tune(): 4 to 7 notes between the 2 and the 10, never the root, steps and one or two leaps, one top note, ends on 2..6 */
int tune_dice_old(tune_t *t, piece_rng_t *R)
{
    static const int8_t NN[7] = {4, 5, 5, 5, 6, 6, 7}, D0[7] = {5, 5, 5, 3, 4, 7, 2}, SS[10] = {-1, -1, 1, 1, -1, 1, -2, 2, 3, -3};
    static const float GG[5] = {0.8f, 0.8f, 1.2f, 1.5f, 1.9f};
    uint32_t tries;
    for (tries = 0; tries < 20000u; tries++) {
        int d[TUNE_MAX], st[TUNE_MAX], n = NN[rpick(R, 7)], i, mn, mx, cnt_mx = 0, leaps[TUNE_MAX], nl = 0, ok, nd = 0, up = 0, dn = 0;
        float g[TUNE_MAX], gmin = 1e9f, gmax = 0;
        uint32_t cl = 0;
        d[0] = D0[rpick(R, 7)];
        for (i = 1; i < n; i++) {
            int s = SS[rpick(R, 10)], x = d[i - 1] + s;
            if (is_home(x))
                x += s > 0 ? 1 : -1;
            d[i] = x;
        }
        mn = mx = d[0];
        for (i = 0; i < n; i++) {
            if (d[i] < mn) mn = d[i];
            if (d[i] > mx) mx = d[i];
        }
        for (i = 0; i < n; i++) {
            int j, dup = 0;
            cnt_mx += d[i] == mx;
            for (j = 0; j < i; j++)
                dup |= d[j] == d[i];
            nd += !dup;
            cl |= 1u << cls(d[i]);
        }
        for (i = 0; i + 1 < n; i++) {
            st[i] = d[i + 1] - d[i];
            if (st[i] > 1 || st[i] < -1)
                leaps[nl++] = i;
            if (st[i] > 0) up = 1; else dn = 1;
        }
        ok = mn >= 2 && mx <= 10 && mx - mn >= 2 && mx - mn <= 6 && cnt_mx == 1 && nl >= 1 && nl <= 2 && d[n - 1] >= 2 && d[n - 1] <= 6 &&
             d[n - 1] != mx && nd >= (n - 1 < 4 ? n - 1 : 4);
        if (ok) {
            int nc = 0, k;
            for (k = 0; k < 7; k++)
                nc += (cl >> k) & 1u;
            ok = nc >= 3 && nc <= 4;
        }
        if (ok)
            for (i = 0; i < nl; i++) {
                int a = leaps[i];
                if (!(a + 1 >= n - 1 || st[a] * st[a + 1] < 0 || st[a + 1] == 1 || st[a + 1] == -1))
                    ok = 0;
            }
        if (!ok || !(up && dn))
            continue;
        for (i = 0; i < n - 1; i++) {
            g[i] = GG[rpick(R, 5)];
            if (g[i] < gmin) gmin = g[i];
            if (g[i] > gmax) gmax = g[i];
        }
        if (gmax / gmin < 1.8f || g[n - 2] < 1.2f)
            continue;
        memset(t, 0, sizeof *t);
        t->n = (uint8_t)n;
        {
            float sum = 0;
            for (i = 0; i < n; i++) {
                t->d[i] = (int8_t)d[i];
                t->rh[i] = r2(sum);
                if (i < n - 1)
                    sum += g[i];
            }
        }
        return 1;
    }
    tune_first(t);
    return 0;
}


/* ---------------------------------------------------------------- the new DICE: six tune shapes (STYLE.md 3, [PROPOSAL])
   A shape draws the steps; one common check keeps what STYLE.md 3 always asked (4 to 7 notes, 3 or 4 steps of the mode, never the root,
   one top note, not ending on it); then a rhythm style draws the gaps from seven lengths. */
enum { SH_ARCH, SH_FALL, SH_LEAPFILL, SH_QA, SH_WAVE, SH_CLIMB, SH_N };
static const float GV[7] = {0.6f, 0.8f, 1.0f, 1.2f, 1.5f, 1.9f, 2.4f};
enum { RY_EVEN, RY_ALT, RY_FAST, RY_SLOW, RY_BREATH };

static int pick_step(piece_rng_t *R, const int8_t *tab, uint32_t n) { return tab[rpick(R, n)]; }
static int move(int x, int s) { return fix(x + s, s > 0 ? 1 : -1); }

static int dice_ok(const int *d, int n, int shape)
{
    int i, mn = d[0], mx = d[0], top = 0, nd = 0, nl = 0, ch = 0, nc = 0, last = 0;
    uint32_t cl = 0;
    for (i = 0; i < n; i++) {
        int j, dup = 0;
        if (d[i] < 2 || d[i] > 10 || is_home(d[i])) return 0;
        if (d[i] < mn) mn = d[i];
        if (d[i] > mx) mx = d[i];
        for (j = 0; j < i; j++) dup |= d[j] == d[i];
        nd += !dup;
        cl |= 1u << cls(d[i]);
    }
    for (i = 0; i < n; i++) top += d[i] == mx;
    for (i = 0; i < 7; i++) nc += (cl >> i) & 1u;
    { static const int8_t MINR[SH_N] = {3, 4, 4, 4, 4, 5}; if (mx - mn < MINR[shape]) return 0; }
    if (top != 1 || mx - mn > 7 || d[n - 1] < 2 || d[n - 1] > 6 || d[n - 1] == mx) return 0;
    if (nd < (n - 1 < 4 ? n - 1 : 4) || nc < 3 || nc > 4) return 0;
    for (i = 0; i + 1 < n; i++) {
        int st = d[i + 1] - d[i], a = st < 0 ? -st : st;
        if (a == 0 || a > 5) return 0;
        if (a >= 2) nl++;
        if (a >= 3 && i + 2 < n) {                    /* after a big leap: turn back, or step on */
            int nx = d[i + 2] - d[i + 1];
            if (!(nx * st < 0 || nx == 1 || nx == -1)) return 0;
        }
        if (i > 0 && (st > 0) != (last > 0)) ch++;
        last = st;
    }
    if (nl > 2 && shape != SH_WAVE) return 0;
    if (nl > 3) return 0;
    if (shape == SH_WAVE && (ch < 3 || ch > 4)) return 0;
    if (shape == SH_FALL && d[n - 1] > 4) return 0;
    return 1;
}

/* the pitches of one shape: n, d[], and in a question and answer the gap after which the pause comes (else -1) */
static void shape_steps(int shape, piece_rng_t *R, int *d, int *np, int *brk)
{
    static const int8_t S_ARCH[10] = {-1, -1, 1, 1, -1, 1, -2, 2, 3, -3}, S_FALL[7] = {-1, -1, -1, -1, -2, -3, 1};
    static const int8_t S_FILL[8] = {-1, -1, -1, -2, 1, 1, -2, 2}, S_QA[6] = {1, -1, 1, -1, 2, -2}, S_WAVE[5] = {1, 1, 2, 2, 3};
    static const int8_t S_UP[8] = {1, 1, 1, 2, 2, 3, 3, 4}, S_BACK[3] = {-1, -1, -2};
    static const int8_t D_FALL[4] = {7, 9, 10, 9}, D_FILL[5] = {2, 3, 3, 4, 5};
    int n = 4 + (int)rpick(R, 4), i;
    *brk = -1;
    switch (shape) {
    case SH_ARCH: {
        static const int8_t NN[7] = {4, 5, 5, 5, 6, 6, 7}, D0[7] = {5, 5, 5, 3, 4, 7, 2};
        n = NN[rpick(R, 7)];
        d[0] = D0[rpick(R, 7)];
        for (i = 1; i < n; i++) d[i] = move(d[i - 1], pick_step(R, S_ARCH, 10));
        break; }
    case SH_FALL:
        d[0] = D_FALL[rpick(R, 4)];
        for (i = 1; i < n; i++) d[i] = move(d[i - 1], pick_step(R, S_FALL, 7));
        break;
    case SH_LEAPFILL: {
        int lp = 1 + (int)rpick(R, 2), dn = rpick(R, 3) == 0 ? -1 : 1;   /* mostly a leap up, sometimes down */
        n = 4 + (int)rpick(R, 4);
        d[0] = dn > 0 ? D_FILL[rpick(R, 5)] : D_FALL[rpick(R, 4)];
        if (lp == 2) d[1] = move(d[0], rpick(R, 2) ? 1 : -1);
        d[lp] = move(d[lp - 1], dn * (3 + (int)rpick(R, 3)));   /* a fourth, a fifth or a sixth */
        for (i = lp + 1; i < n; i++) d[i] = move(d[i - 1], dn * pick_step(R, S_FILL, 8));
        break; }
    case SH_QA: {
        int a = 2 + (int)rpick(R, 2), b = 2 + (int)rpick(R, 2), dirn;
        n = a + b;
        d[0] = 3 + (int)rpick(R, 5);
        dirn = rpick(R, 2) ? 1 : -1;
        for (i = 1; i < a; i++) d[i] = move(d[i - 1], dirn * (1 + (int)rpick(R, 2)));
        d[a] = move(d[a - 1], pick_step(R, S_QA, 6));
        for (i = a + 1; i < n; i++) d[i] = move(d[i - 1], -dirn * (1 + (int)rpick(R, 2)));
        *brk = a - 1;
        break; }
    case SH_WAVE: {
        int dirn = rpick(R, 2) ? 1 : -1;
        n = 5 + (int)rpick(R, 3);
        d[0] = 3 + (int)rpick(R, 6);
        for (i = 1; i < n; i++) {
            if (i > 1 && r01(R) < 0.8f) dirn = -dirn;
            d[i] = move(d[i - 1], dirn * pick_step(R, S_WAVE, 5));
        }
        break; }
    default: {                                        /* SH_CLIMB */
        int back = 1 + (int)rpick(R, 2);
        n = 4 + (int)rpick(R, 4);
        d[0] = 2 + (int)rpick(R, 5);
        for (i = 1; i < n; i++) d[i] = move(d[i - 1], i < n - back ? pick_step(R, S_UP, 8) : pick_step(R, S_BACK, 3));
        break; }
    }
    *np = n;
}

static int sort_desc(float *g, int n) { int i, j; for (i = 1; i < n; i++) { float x = g[i]; for (j = i - 1; j >= 0 && g[j] < x; j--) g[j + 1] = g[j]; g[j + 1] = x; } return n; }

/* the gaps: n-1 of them, by one of five styles; 0 if they break the rules (longest >= 1.8 x shortest, the last not short) */
static int shape_gaps(int style, int ng, int brk, piece_rng_t *R, float *g)
{
    int i, pause = brk >= 0 ? brk : (ng > 1 ? (int)rpick(R, (uint32_t)(ng - 1)) : 0);
    float gmin = 1e9f, gmax = 0;
    for (i = 0; i < ng; i++) {
        switch (style) {
        case RY_EVEN: g[i] = GV[rpick(R, 4)]; break;                                  /* 0.8 1.0 1.2, plus one long */
        case RY_ALT: g[i] = ((ng - 1 - i) & 1) == 0 ? GV[4 + rpick(R, 3)] : GV[rpick(R, 3)]; break;   /* long and short, ending long */
        case RY_FAST: g[i] = GV[2 + rpick(R, 5)]; break;
        case RY_SLOW: g[i] = GV[rpick(R, 6)]; break;
        default: g[i] = GV[rpick(R, 3)]; break;                                           /* the breath: short around one long */
        }
    }
    if (style == RY_FAST || style == RY_SLOW) {
        sort_desc(g, ng);
        if (style == RY_SLOW)
            for (i = 0; i < ng / 2; i++) { float x = g[i]; g[i] = g[ng - 1 - i]; g[ng - 1 - i] = x; }
        if (style == RY_FAST) g[ng - 1] = GV[5 + rpick(R, 2)];
    }
    if (style == RY_EVEN) g[rpick(R, (uint32_t)ng)] = GV[4 + rpick(R, 3)];
    if (style == RY_BREATH || brk >= 0) {
        for (i = 0; i < ng; i++) if (i != pause) g[i] = GV[rpick(R, 4)];
        g[pause] = GV[4 + rpick(R, 3)];
        if (pause != ng - 1) g[ng - 1] = GV[3 + rpick(R, 3)];
    }
    if (g[ng - 1] < 1.2f && !(style == RY_EVEN || style == RY_BREATH || brk >= 0)) return 0;
    if (g[ng - 1] < 1.2f)
        g[ng - 1] = GV[3 + rpick(R, 3)];
    for (i = 0; i < ng; i++) {
        if (g[i] < gmin) gmin = g[i];
        if (g[i] > gmax) gmax = g[i];
    }
    return gmax / gmin >= 1.8f && g[ng - 1] >= 1.2f;
}

int tune_dice_ex(tune_t *t, piece_rng_t *R, int *shape_out)
{
    static const int8_t STY[SH_N][3] = {{RY_EVEN, RY_ALT, RY_SLOW}, {RY_SLOW, RY_EVEN, RY_BREATH}, {RY_FAST, RY_BREATH, RY_EVEN},
                                        {RY_BREATH, RY_BREATH, RY_BREATH}, {RY_ALT, RY_EVEN, RY_ALT}, {RY_SLOW, RY_EVEN, RY_FAST}};
    int shape = (int)rpick(R, SH_N), tries, i;
    for (tries = 0; tries < 20000; tries++) {
        int d[TUNE_MAX], n = 0, brk, k;
        float g[TUNE_MAX], sum = 0;
        shape_steps(shape, R, d, &n, &brk);
        if (n < 4 || n > TUNE_MAX - 1 || !dice_ok(d, n, shape))
            continue;
        for (k = 0; k < 6; k++)
            if (shape_gaps(STY[shape][rpick(R, 3)], n - 1, brk, R, g))
                break;
        if (k == 6)
            continue;
        memset(t, 0, sizeof *t);
        t->n = (uint8_t)n;
        for (i = 0; i < n; i++) {
            t->d[i] = (int8_t)d[i];
            t->rh[i] = r2(sum);
            if (i < n - 1) sum += g[i];
        }
        if (shape_out) *shape_out = shape;
        return 1;
    }
    tune_first(t);
    if (shape_out) *shape_out = -1;
    return 0;
}
int tune_dice(tune_t *t, piece_rng_t *R) { return tune_dice_ex(t, R, 0); }

/* piece.py listen(): the home note the listener did not play, the notes slid into the mode, their rhythm kept in proportion */
int tune_keys(tune_t *t, uint8_t *root_out, const keys_t *k, uint32_t mode)
{
    int16_t pn[8];
    float pt[8];
    int n = k ? k->n : 0, i, j, best_root = 0, best_sc = 1 << 30, root, base, sum = 0, sh;
    int d[8];
    uint32_t pcs = 0;
    const int8_t *M = MODE[mode & 3u];
    if (n < 3)
        return 0;
    if (n > 8)
        n = 8;
    for (i = 0; i < n; i++) {
        pn[i] = k->note[i];
        pt[i] = k->at[i];
    }
    for (i = 1; i < n; i++) {                /* sorted by (time, pitch) */
        int16_t p = pn[i];
        float tt = pt[i];
        for (j = i - 1; j >= 0 && (pt[j] > tt || (pt[j] == tt && pn[j] > p)); j--) {
            pn[j + 1] = pn[j];
            pt[j + 1] = pt[j];
        }
        pn[j + 1] = p;
        pt[j + 1] = tt;
    }
    for (i = 0; i < n; i++)
        pcs |= 1u << (((pn[i] % 12) + 12) % 12);
    for (root = 0; root < 12; root++) {
        uint32_t sc_set = 0, bad;
        int out = 0, r = 0, has5 = 0, has3 = 0, last = 0, sc;
        for (i = 0; i < 7; i++)
            sc_set |= 1u << ((root + M[i]) % 12);
        bad = pcs & ~sc_set;
        for (i = 0; i < 12; i++)
            out += (bad >> i) & 1u;
        for (i = 0; i < n; i++) {
            int rel = (((pn[i] - root) % 12) + 12) % 12, deg = 0;
            r += (((pn[i] % 12) + 12) % 12) == root;
            for (j = 0; j < 7; j++)
                if (M[j] == rel)
                    deg = j + 1;
            if (deg == 5) has5 = 1;
            if (deg == 3) has3 = 1;
            last = deg;
        }
        sc = 100 * out + 40 * r - (has5 ? 3 : 0) - (last == 2 || last == 3 || last == 5 ? 2 : 0) - (has3 ? 1 : 0);
        if (sc < best_sc) {
            best_sc = sc;
            best_root = root;
        }
    }
    root = best_root;
    base = root + 48;
    for (i = 0; i < n; i++) {
        int x = pn[i], o, idx = 0;
        for (;;) {                           /* a foreign note slides down to the mode */
            int rel = (((x - root) % 12) + 12) % 12;
            for (j = 0; j < 7; j++)
                if (M[j] == rel)
                    break;
            if (j < 7) { idx = j; break; }
            x--;
        }
        o = fdiv(x - base, 12);
        d[i] = 7 * o + idx + 1;
        sum += d[i];
    }
    {
        float v = (5.0f - (float)sum / (float)n) / 7.0f, f = fm_floorf(v), df = v - f, rr;
        rr = df < 0.5f ? f : df > 0.5f ? f + 1.0f : ((((int)f) & 1) == 0 ? f : f + 1.0f);   /* round half to even, as Python */
        sh = 7 * (int)rr;
    }
    memset(t, 0, sizeof *t);
    t->n = (uint8_t)n;
    {
        float g[8], sorted[8], md, cum = 0;
        for (i = 0; i + 1 < n; i++)
            g[i] = sorted[i] = pt[i + 1] - pt[i];
        for (i = 1; i < n - 1; i++) {
            float v = sorted[i];
            for (j = i - 1; j >= 0 && sorted[j] > v; j--)
                sorted[j + 1] = sorted[j];
            sorted[j + 1] = v;
        }
        md = sorted[(n - 1) / 2];
        if (md < 0.05f)
            md = 0.05f;
        for (i = 0; i < n; i++) {
            t->d[i] = (int8_t)fix(d[i] + sh, 1);
            t->rh[i] = r2(cum);
            if (i < n - 1) {
                float x = g[i] / md * 1.2f;
                cum += x < 0.6f ? 0.6f : x > 2.6f ? 2.6f : x;
            }
        }
    }
    *root_out = (uint8_t)root;
    return 1;
}

/* ---------------------------------------------------------------- phrases */
static void ph_from_tune(phrase_t *p, const tune_t *t)
{
    uint32_t i;
    memset(p, 0, sizeof *p);
    for (i = 0; i < t->n; i++) {
        p->d[i] = t->d[i];
        p->rh[i] = t->rh[i];
    }
    p->n = t->n;
}
static void ph_add(phrase_t *p, int d, float t)
{
    if (p->n < PHRASE_MAX) {
        p->d[p->n] = (int8_t)clampi(d, -100, 100);
        p->rh[p->n] = t;
        p->n++;
    }
}
static void ph_cum(phrase_t *p, const float *g, int m)   /* times from gaps: 0, g0, g0+g1 ... (m gaps, m+1 times) */
{
    float sum = 0;
    int i;
    for (i = 0; i <= m; i++) {
        p->rh[i] = r2(sum);
        if (i < m)
            sum += g[i];
    }
}
static int snap(int d, uint8_t pal)
{
    static const int8_t K[7] = {0, -1, 1, -2, 2, -3, 3};
    int i;
    for (i = 0; i < 7; i++)
        if (in_pal(pal, d + K[i]) && !is_home(d + K[i]))
            return d + K[i];
    return d;
}

void piece_narrow(const phrase_t *in, uint8_t pal, phrase_t *out)
{
    phrase_t o;
    uint32_t i;
    memset(&o, 0, sizeof o);
    for (i = 0; i < in->n; i++) {
        int q = snap(in->d[i], pal);
        if (o.n && q == o.d[o.n - 1])
            continue;
        o.d[o.n] = (int8_t)q;
        o.rh[o.n] = in->rh[i];
        o.n++;
    }
    if (o.n < 2) {
        for (i = 0; i < in->n; i++)
            o.d[i] = (int8_t)snap(in->d[i], pal);
        memcpy(o.rh, in->rh, sizeof o.rh);
        o.n = in->n;
    }
    *out = o;
}

static void sort_ints(int *a, int n)
{
    int i, j;
    for (i = 1; i < n; i++) {
        int v = a[i];
        for (j = i - 1; j >= 0 && a[j] > v; j--)
            a[j + 1] = a[j];
        a[j + 1] = v;
    }
}

/* piece.py grow(): the phrases made from the tune, before the palette (B D E F H N; A2 and C are made in grow2) */
static void grow_raw(const tune_t *t, phrase_t T[PH_COUNT])
{
    int n = t->n, i, k, mx = t->d[0], mn = t->d[0], a, b, m;
    float gap[TUNE_MAX], g[PHRASE_MAX] = {0};
    for (i = 0; i < n; i++) {
        if (t->d[i] > mx) mx = t->d[i];
        if (t->d[i] < mn) mn = t->d[i];
        if (i < n - 1)
            gap[i] = t->rh[i + 1] - t->rh[i];
    }
    /* B: the same shape, higher */
    memset(&T[PH_B], 0, sizeof(phrase_t));
    for (i = 0; i < n; i++)
        ph_add(&T[PH_B], fix(t->d[i] + 2, 1), t->rh[i]);
    /* D: low, slow, at most 5 notes */
    memset(&T[PH_D], 0, sizeof(phrase_t));
    m = n < 5 ? n : 5;
    for (i = 0; i < m; i++)
        ph_add(&T[PH_D], fix(clampi(t->d[i] - 7, -4, 2), -1), 0);
    for (i = 0; i < m - 1; i++)
        g[i] = gap[i] * 1.5f + 0.4f;
    ph_cum(&T[PH_D], g, m - 1);
    /* E: backwards, moved up so that its top is the 12 */
    memset(&T[PH_E], 0, sizeof(phrase_t));
    for (i = 0; i < n; i++)
        ph_add(&T[PH_E], fix(t->d[n - 1 - i] + 12 - mx, 1), 0);
    for (i = 0; i < n - 1; i++)
        g[i] = gap[n - 2 - i] * 1.1f;
    ph_cum(&T[PH_E], g, n - 1);
    /* F: its widest leap, made at least a sixth */
    memset(&T[PH_F], 0, sizeof(phrase_t));
    {
        int bi = 0, bw = -1;
        for (i = 0; i < n - 1; i++) {
            int w = t->d[i + 1] - t->d[i];
            w = w < 0 ? -w : w;
            if (w > bw) {
                bw = w;
                bi = i;
            }
        }
        a = t->d[bi] < t->d[bi + 1] ? t->d[bi] : t->d[bi + 1];
        b = t->d[bi] < t->d[bi + 1] ? t->d[bi + 1] : t->d[bi];
        ph_add(&T[PH_F], fix(a, 1), 0);
        ph_add(&T[PH_F], fix(a + (b - a + 2 > 5 ? b - a + 2 : 5), 1), 2.2f);
    }
    /* H: from the 12 down by the sizes of the tune's own steps, then a low -2, in the tune's rhythm */
    memset(&T[PH_H], 0, sizeof(phrase_t));
    {
        int h[10], nh = 1;
        h[0] = 12;
        k = 0;
        while (h[nh - 1] > 3 && nh < 9) {
            int s = t->d[(k + 1) % n] - t->d[k % n];
            s = s < 0 ? -s : s;
            s = s < 1 ? 1 : s > 3 ? 3 : s;
            h[nh] = fix(h[nh - 1] - s, -1);
            nh++;
            k++;
        }
        for (i = 0; i < nh; i++)
            ph_add(&T[PH_H], h[i], 0);
        ph_add(&T[PH_H], -2, 0);
        for (i = 0; i < nh; i++)
            g[i] = gap[i % (n - 1)] * 1.15f;
        ph_cum(&T[PH_H], g, nh);
    }
    /* N: a low -2, then the tune's notes in rising order and a little beyond */
    memset(&T[PH_N], 0, sizeof(phrase_t));
    {
        int up[TUNE_MAX + 2], nu = 0, u2[6], n2 = 0;
        for (i = 0; i < n; i++)
            up[nu++] = fix(t->d[i], 1);
        up[nu++] = fix(t->d[0] + 4, 1);
        up[nu++] = fix(mx + 1, 1);
        sort_ints(up, nu);
        for (i = 0; i < nu && n2 < 6; i++)
            if ((i == 0 || up[i] != up[i - 1]) && up[i] >= 2)
                u2[n2++] = up[i];
        /* (sorted(set(...)) first, then those >= 2, then the first six: a repeated value is only skipped when it follows its twin) */
        if (n2) {
            ph_add(&T[PH_N], -2, 0);
            for (i = 0; i < n2; i++)
                ph_add(&T[PH_N], u2[i], 0);
            ph_add(&T[PH_N], fix(u2[n2 - 1] - 1, -1), 0);
            g[0] = 1.8f;
            for (i = 0; i < n2; i++)
                g[i + 1] = gap[i % (n - 1)] * 1.1f;
            ph_cum(&T[PH_N], g, n2 + 1);
        }
    }
}

void piece_grow(const tune_t *t, uint32_t mode, uint32_t root, piece_rng_t *r, grown_t *g)
{
    static const int8_t borrow[6] = {2, -2, 4, 1, -1, 3}, HELD[6] = {2, 3, 4, 5, 6, 0};
    phrase_t T[PH_COUNT], A, *U = g->ph;
    uint8_t pal = 0;
    int i, n = t->n, e, nc, mx = t->d[0], mn = t->d[0];
    memset(g, 0, sizeof *g);
    for (i = 0; i < n; i++) {
        if (t->d[i] > mx) mx = t->d[i];
        if (t->d[i] < mn) mn = t->d[i];
    }
    for (i = 0; i < n; i++)
        pal |= (uint8_t)(1u << cls(t->d[i]));
    for (i = 0; i < 6; i++) {                /* one or two notes are not a colour: borrow the nearest */
        nc = 0;
        for (e = 0; e < 7; e++)
            nc += (pal >> e) & 1u;
        if (nc < 3 && !is_home(t->d[0] + borrow[i]))
            pal |= (uint8_t)(1u << cls(t->d[0] + borrow[i]));
    }
    g->pal = pal;
    for (i = 0; i < 6; i++)
        if (!((pal >> HELD[i]) & 1u))
            g->held |= (uint8_t)(1u << HELD[i]);
    grow_raw(t, T);
    ph_from_tune(&A, t);
    for (i = PH_B; i <= PH_N; i++)
        if (i != PH_C)
            piece_narrow(&T[i], pal, &U[i]);
    U[PH_A] = A;
    U[PH_A2] = A;                            /* A2: another ending, the next note of the palette below */
    e = t->d[n - 1] - 1;
    for (i = 0; i < 14 && (!in_pal(pal, e) || is_home(e)); i++)
        e--;
    U[PH_A2].d[n - 1] = (int8_t)e;
    {
        int same = U[PH_B].n == n && !memcmp(U[PH_B].d, A.d, (uint32_t)n);
        if (same || U[PH_B].n < 3) {         /* the tune backwards, in its own rhythm turned round */
            memset(&U[PH_B], 0, sizeof(phrase_t));
            for (i = 0; i < n; i++)
                ph_add(&U[PH_B], t->d[n - 1 - i], r2(t->rh[n - 1] - t->rh[n - 1 - i]));
        }
    }
    memset(&U[PH_C], 0, sizeof(phrase_t));   /* C: broken off before its last note (the sketch: a tune of 3 notes keeps only 2) */
    if (n > 3) {
        for (i = 0; i < n - 1; i++)
            ph_add(&U[PH_C], t->d[i], t->rh[i]);
        U[PH_C].rh[n - 2] = r2(t->rh[n - 2] + 0.9f);
    } else {
        ph_add(&U[PH_C], t->d[0], 0);
        ph_add(&U[PH_C], t->d[1], 2.1f);
    }
    {
        static const int8_t K5[4] = {PH_D, PH_E, PH_H, PH_N};
        for (i = 0; i < 4; i++) {
            int k = K5[i];
            if (U[k].n < 3) {
                phrase_t tmp;
                memset(&tmp, 0, sizeof tmp);
                if (k == PH_D) {
                    for (e = 0; e < n; e++)
                        ph_add(&tmp, t->d[e] - 7, t->rh[e]);
                    U[k] = tmp;
                } else {
                    int dd[TUNE_MAX + 1], nd = 0;
                    if (k != PH_N) {
                        for (e = 0; e < n; e++)
                            dd[nd++] = t->d[n - 1 - e];
                    } else {
                        for (e = 0; e < n; e++)
                            dd[nd++] = t->d[e];
                        sort_ints(dd, nd);
                        {
                            int m2 = 0, mx = dd[nd - 1];
                            for (e = 0; e < nd; e++)
                                if (e == 0 || dd[e] != dd[e - 1])
                                    dd[m2++] = dd[e];
                            dd[m2++] = mx + 7;
                            nd = m2;
                        }
                    }
                    for (e = 0; e < nd && e < n; e++)
                        ph_add(&tmp, dd[e], t->rh[e]);
                    piece_narrow(&tmp, pal, &U[k]);
                }
            }
        }
    }
    for (i = 0; i < PH_CT; i++)
        if (U[i].n < 2)
            U[i] = A;
    /* the counter-motif: a second voice that moves when the tune waits, goes the other way and keeps its distance */
    {
        int idx[TUNE_MAX], ng = n - 1, m, j, cand[8], ncand = 0, lowv[20], nl = 0, up;
        float on[5], gp[TUNE_MAX];
        int non = 0;
        float sum = 0;
        for (i = 0; i < ng; i++) {
            idx[i] = i;
            gp[i] = t->rh[i + 1] - t->rh[i];
        }
        for (i = 1; i < ng; i++) {           /* the longest gaps first, ties by position: a stable sort */
            int v = idx[i];
            for (j = i - 1; j >= 0 && gp[idx[j]] < gp[v]; j--)
                idx[j + 1] = idx[j];
            idx[j + 1] = v;
        }
        m = ng < 3 ? ng : 3;
        for (i = 0; i < m; i++)
            on[non++] = t->rh[idx[i]] + 0.52f * gp[idx[i]];
        on[non++] = t->rh[n - 1] + 1.5f;
        if (r01(r) < 0.4f)
            on[non++] = t->rh[n - 1] + 3.1f;
        for (i = 1; i < non; i++) {          /* sorted */
            float v = on[i];
            for (j = i - 1; j >= 0 && on[j] > v; j--)
                on[j + 1] = on[j];
            on[j + 1] = v;
        }
        for (i = 0; i < n; i++)
            sum += (float)t->d[i];
        up = sum / (float)n < 5.0f;
        for (i = -5; i < 13; i++)
            if (in_pal(pal, i) && !is_home(i))
                lowv[nl++] = i;
        {
            int pass;
            for (pass = 0; pass < 2; pass++) {
                int above = pass == 0 ? up : !up;   /* the first try: above the tune if it is low, else below; the second try: the other side */
                ncand = 0;
                if (above) {
                    for (i = 0; i < nl && ncand < 7; i++)
                        if (lowv[i] > mx)
                            cand[ncand++] = lowv[i];
                } else {
                    int all[20], na = 0, s0;
                    for (i = 0; i < nl; i++)
                        if (lowv[i] < mn)
                            all[na++] = lowv[i];
                    s0 = na > 7 ? na - 7 : 0;
                    for (i = s0; i < na; i++)
                        cand[ncand++] = all[i];
                }
                if (ncand >= 3)
                    break;
            }
        }
        if (ncand < 2) {                     /* too few notes beside the tune: the nearest allowed ones below and above it */
            int c3[3], k3;
            c3[0] = snap(mn - 7, pal);
            c3[1] = snap(mn - 3, pal);
            c3[2] = snap(mx + 3, pal);
            sort_ints(c3, 3);
            ncand = 0;
            for (k3 = 0; k3 < 3; k3++)
                if (k3 == 0 || c3[k3] != c3[k3 - 1])
                    cand[ncand++] = c3[k3];
        }
        {   /* every line of `non` notes from the candidates (never the same note twice running), by points; the best, with a little dice */
            int p[5], dig[5], sndi[5], best[5], found = 0, tot = 1, c, L;
            float bscore = -1e30f;
            for (i = 0; i < non; i++) {      /* the tune's sounding step at each time the counter-motif plays */
                int s = 0;
                for (j = 0; j < n; j++)
                    if (t->rh[j] <= on[i])
                        s = t->d[j];
                sndi[i] = s;
            }
            for (i = 0; i < non; i++)
                tot *= ncand;
            for (c = 0; c < tot; c++) {      /* odometer: the last note changes fastest, as in a depth-first search in the list's order */
                float sc = 0;
                int x = c, ok = 1, mxp, mnp, nd;
                for (i = non - 1; i >= 0; i--) {
                    dig[i] = x % ncand;
                    x /= ncand;
                }
                for (i = 0; i < non; i++) {
                    p[i] = cand[dig[i]];
                    if (i && p[i] == p[i - 1] && ncand >= 2)
                        ok = 0;
                }
                if (!ok)
                    continue;
                for (i = 0; i < non; i++) {
                    int q = ((sndi[i] - p[i]) % 7 + 7) % 7;
                    sc += (q >= 2 && q <= 5) ? 2.0f : (q == 1 || q == 6) ? -1.0f : 0.0f;
                }
                for (i = 0; i + 1 < non; i++) {
                    int v = sndi[i + 1] - sndi[i], w = p[i + 1] - p[i], vw = v * w;
                    sc += vw < 0 ? 2.0f : vw > 0 ? -1.0f : 0.0f;
                    if (w > 5 || w < -5)
                        sc -= 2.0f;
                }
                mxp = mnp = p[0];
                nd = 0;
                for (i = 0; i < non; i++) {
                    int dup = 0;
                    if (p[i] > mxp) mxp = p[i];
                    if (p[i] < mnp) mnp = p[i];
                    for (j = 0; j < i; j++)
                        dup |= p[j] == p[i];
                    nd += !dup;
                }
                sc += 1.5f * (float)nd + 1.1f * (float)(mxp - mnp > 6 ? 6 : mxp - mnp);
                sc += r01(r) * 0.9f;
                if (!found || sc > bscore) {
                    found = 1;
                    bscore = sc;
                    for (L = 0; L < non; L++)
                        best[L] = p[L];
                }
            }
            if (found)
                for (i = 0; i < non; i++)
                    ph_add(&U[PH_CT], best[i], r2(on[i]));
        }
    }
}

/* piece.py vary(): one small change from the original, never two. A tune of 3 notes or fewer is only leaned on or bent */
const char *piece_vary(const phrase_t *in, phrase_t *out, piece_rng_t *r)
{
    static const char *const NAMES6[6] = {"cut", "late", "bend", "lean", "shift", "none"}, *const NAMES3[3] = {"lean", "bend", "none"};
    int n = in->n, i;
    const char *k = n > 3 ? NAMES6[rpick(r, 6)] : NAMES3[rpick(r, 3)];
    *out = *in;
    if (k[0] == 'c')                         /* cut: the last note is missing */
        out->n--;
    else if (k[0] == 'l' && k[1] == 'a') {   /* late: the first note is missing */
        float t1 = in->rh[1];
        for (i = 1; i < n; i++) {
            out->d[i - 1] = in->d[i];
            out->rh[i - 1] = in->rh[i] - t1;
        }
        out->n--;
    } else if (k[0] == 'b') {                /* bend: the last note moves one step */
        int o = in->d[n - 1], x = o + (rpick(r, 2) ? 1 : -1);
        if (is_home(x))
            x = 2 * o - x;
        out->d[n - 1] = (int8_t)x;
    } else if (k[0] == 'l') {                /* lean: one gap is stretched by 70 % */
        int a = 1 + (int)rpick(r, (uint32_t)(n - 1));
        float x = (in->rh[a] - in->rh[a - 1]) * 0.7f;
        for (i = a; i < n; i++)
            out->rh[i] += x;
    } else if (k[0] == 's') {                /* shift: the whole phrase moves one step */
        int s = rpick(r, 2) ? 1 : -1;
        for (i = 0; i < n; i++) {
            int e = in->d[i] + s;
            out->d[i] = (int8_t)(is_home(e) ? e + s : e);
        }
    }
    return k;
}

/* ================================================================ the piece ==== */
static struct {
    uint8_t on, sound, mode, root, src;
    tune_t tn;
    grown_t g;
    uint32_t t_decide;                       /* when the last step ends: then the silence is drawn and the next step decided */
    uint8_t sw;                              /* MODULE was turned while playing: switch at the next gap */
    uint8_t mod, only, pl;                   /* the module being played; the one asked for alone (0: all in turn, else 1 + module); the place in WANDER's six */
    uint32_t sub, order;                     /* which step of the module's visit is next; how many visits so far */
    uint32_t visit[24];                      /* visits to each module (the second is not the first) */
    uint8_t si;                              /* the place in the script of a listening item (an opening, a telling, home) */
    int8_t forced_end;                       /* the item's own ending (-1: the dice choose) */
    int8_t end, last_end;                    /* HOME's ending, and the one before (a new ending is not the same as the last) */
    uint8_t ero[8];                          /* EROSION: the order in which the notes will go */
    uint32_t home_at;                        /* the sample at which the first home note sounds (the sketch's HOME_AT) */
    uint8_t have_home, round_new;
    uint8_t koan_on, ended, part;            /* a KOAN put together by hand (piece_koan): its modules, whether home has been played (the piece then stops by itself), which part is playing (0 beginning, 1 middle, 2 ending) */
    uint8_t script[4], ns, n_open;
    uint32_t sea_end;                        /* SEA: about when the rocking stops */
    int8_t mist[4], strg[3];                 /* MIST's drops, STRANGER's held-back notes (as steps, the root's octave up for step 0) */
    uint8_t nmist, nstrg;
    uint8_t open, open_pend;                 /* STRANGER has made the held-back notes part of the palette (open_pend: at the next step decided) */
    uint8_t dust[2];                         /* DUST's two phrases */
    float shoal_j[6];                        /* SHOAL: each phrase's own small shift from the beat of 4.2 s (seconds) */
    uint32_t shoal_e;                        /* SHOAL: when its last phrase ends */
    uint8_t mlog[64];                        /* the modules begun, the last 64 */
    uint32_t modules;
    float rest_pre;                          /* the silence after a step, if it was already drawn (for the comet that starts before it ends), else -1 */
    float m_prev, extra_s;                   /* the last step's share of the silence; extra rest after a whole telling */
    float rest_scale;                        /* the piece's own: 1.3 * (0.75, 1, 1 or 1.25), as the sketch */
    float k_step, k_rest;
    piece_rng_t R, F, G, M;                  /* G: the grains' own dice: they change nothing in the notes. M: the modules' own */
    uint32_t grains;
    uint32_t last_at;                        /* when the last note struck, for "a note after a silence" */
    uint8_t have_last;
    float pan_last;                          /* where the last phrase stood, left (0) to right (1) */
    uint8_t have_pan;
    uint32_t phrases, notes;
    const char *names[64];
    uint8_t low;                             /* 1: the tune was put an octave lower (DICE only) */
    float lag;                               /* the far double's lag, seconds: grows each time, up to 8.5 */
    int32_t used[PH_COUNT];                  /* when each phrase was last used by `other()`, -1 never */
    int32_t use_n;
} P = {.k_step = 1.45f, .k_rest = 12.0f};

#define LOW_FLOOR 40                         /* E2, 82 Hz: below it the FM-1's own speaker gives only the harmonics (STYLE.md 8) */
static int step_pitch(int d)
{
    return 48 + P.root + 12 * fdiv(d - 1, 7) + MODE[P.mode & 3u][((d - 1) % 7 + 7) % 7];
}

int piece_low(void) { return P.low; }
const tune_t *piece_tune(void) { return &P.tn; }
const grown_t *piece_grown(void) { return &P.g; }

static const char *const PH_NAME[PH_COUNT] = {"A", "A2", "B", "C", "D", "E", "F", "H", "N", "CT"};

/* ---------------------------------------------------------------- the stage: from a note to what the synth is told */
#define CAP 0.3f
#define RING_N 48u
static struct { uint32_t t; float x, T; } rings[RING_N];
static uint32_t n_rings;

/* the pond has a level: a note is struck more softly when what still rings is already loud. Low notes count more */
static float surface(uint32_t t, int p, float v, float z, float rg)
{
    float w = (fm_powf(1.0f - z, 2.6f) + 0.22f) * (p < 51 ? 4.0f : p < 56 ? 2.6f : p < 60 ? 1.2f : 1.0f);
    float now = 0, room, T = 26.0f * fm_exp2f((float)(52 - p) * (1.0f / 30.0f)) * rg;
    uint32_t i, k = 0;
    for (i = 0; i < n_rings; i++) {
        float dt = (float)(t - rings[i].t) * (1.0f / SR);
        if (dt < rings[i].T) {
            now += rings[i].x * fm_exp2f(-19.9315686f * dt / rings[i].T);
            rings[k++] = rings[i];
        }
    }
    n_rings = k;
    room = CAP - now;
    {   /* from the first home note on, a home note (any octave) is held to less: it is never pushed far down by what rings (the sketch's .9 against .12) */
        float fl = 0.12f;
        if (P.have_home && (int32_t)(t - P.home_at + 441u) >= 0 && (((p - 48 - (int)P.root) % 12) + 12) % 12 == 0)
            fl = 0.9f;
        if (room < fl * v * v * w)
            room = fl * v * v * w;
    }
    if (v * v * w > room)
        v = fm_sqrtf(room / w);
    if (n_rings == RING_N) {                 /* full: the oldest goes (it is the quietest by now) */
        for (i = 1; i < RING_N; i++)
            rings[i - 1] = rings[i];
        n_rings--;
    }
    rings[n_rings].t = t;
    rings[n_rings].x = v * v * w;
    rings[n_rings].T = T;
    n_rings++;
    return v;
}


/* A note decided is first only a wish: when it sounds, how loud before the pond's level, the depth. Notes wait here in the order of
 * their time (a counter-motif plays between the notes of the tune, a far double comes back while the phrase is still going), and are
 * given their final loudness and arrival one at a time, in time order, as they come due: the sketch does the same on its sorted list. */
typedef struct { uint32_t t; float v, q, ring, at, pan; int16_t p; } raw_t;
#define RING_SOFT 1.21f                      /* a note with exactly this ring keeps its own arrival (the sketch's SOFT: CANOPY) */
#define PEND_N 64u
static raw_t pend[PEND_N];
static uint32_t n_pend;
#define HORIZON (2u * 44100u)                /* notes go to the audio's queue this long before they sound */

static void add_raw(const raw_t *w)
{
    uint32_t i = n_pend;
    if (n_pend == PEND_N)
        return;                              /* full: a note is lost rather than a clock */
    while (i > 0 && (int32_t)(pend[i - 1].t - w->t) > 0) {
        pend[i] = pend[i - 1];
        i--;
    }
    pend[i] = *w;
    n_pend++;
}

/* piece.py notes(): what a phrase asks for, note by note */
/* last_db, last_ring: the last note a little softer and shorter than the rest (FLOOR: the tune's last note must not cover home); 0 and 0 change nothing */
static uint32_t tell_x(const phrase_t *ph, uint32_t t0, float z, float pan, float step, float g_db, float ring, float last_db, float last_ring)
{
    uint8_t i, n = ph->n;
    int maxd = ph->d[0];
    for (i = 1; i < n; i++)
        if (ph->d[i] > maxd)
            maxd = ph->d[i];
    for (i = 0; i < n; i++) {
        float q = z + 0.03f * (float)i, gap, db;
        int p = step_pitch(ph->d[i]);
        float dt = ph->rh[i] * step + rgauss(&P.R, 0.02f);
        raw_t w;
        if (q < 0)
            q = 0;
        if (q > 0.97f)
            q = 0.97f;
        gap = i ? (ph->rh[i] - ph->rh[i - 1]) * step : 9.0f;
        w.at = (i == 0 ? 1.25f : 0.50f + 0.16f * (gap - 1.0f > 0 ? gap - 1.0f : 0)) + 0.2f * q;
        db = -13.0f * q - (p > 59 ? (float)(p - 59) * 0.3f : 0) - (p < 50 ? (float)(50 - p) * 0.22f : 0) +
             (ph->d[i] == maxd ? 1.0f : 0) - (i == 0 ? 2.0f : 0) + g_db + (i == n - 1u ? last_db : 0);
        w.t = t0 + (uint32_t)((dt > 0 ? dt : 0) * SR);
        w.ring = (i == n - 1u ? (last_ring > 0 ? last_ring : 1.0f) : 0.55f) * ring;
        w.v = fm_db2lin(db);
        w.q = q;
        w.pan = pan;
        w.p = (int16_t)p;
        add_raw(&w);
        P.notes++;
    }
    return t0 + (uint32_t)(ph->rh[n - 1] * step * SR);
}

static uint32_t tell(const phrase_t *ph, uint32_t t0, float z, float pan, float step, float g_db, float ring)
{
    return tell_x(ph, t0, z, pan, step, g_db, ring, 0, 0);
}

/* The seven sounds were never at one level (K-weighted over four 6-minute pieces each: SILT -33.1, GLASS -34.8, POND -35.2, DUSK -35.7, BLOOM -36.1,
 * EMBER -36.7, HALO -37.1 dB; the sketch had the same gap). Ashveen heard it on 2026-12-18. These trims bring all seven to about -35.5, notes and grains alike. */
static const float SOUND_TRIM_DB[SND_N] = {0.6f, 0.0f, 0.0f, -0.7f, -2.4f, 1.2f, 1.6f};

/* surface(), the room's favourites, and dress() for the dark sounds: the note as the synth is told */
static void finalize(const raw_t *w)
{
    pev_t e;
    float v = w->v, at = w->at;
    int p = w->p;
    uint32_t t = w->t;
    v = surface(t, p, v, w->q, w->ring);
    {
        int ci = p - 33;                     /* the room's favourite pitches */
        if (ci < 0)
            ci = 0;
        if (ci > 47)
            ci = 47;
        v *= fm_db2lin(-0.1f * (float)PIECE_CAL[P.sound][ci]);
    }
    v *= fm_db2lin(SOUND_TRIM_DB[P.sound % SND_N]);
    if (P.sound != SND_BLOOM) {              /* dress(): the dark sounds arrive quickly, and later and softer after a silence */
        int quick = synth_quick(P.sound);
        int after_silence = !P.have_last || (float)(t - P.last_at) * (1.0f / SR) > 3.5f;
        float own = at;
        at = quick ? 0.022f + 0.06f * w->q : 0.14f + 0.12f * w->q;
        if (after_silence) {
            v *= fm_db2lin(quick ? -2.5f : -1.5f);
            at += quick ? 0.03f : 0.16f;
        }
        if (w->ring == RING_SOFT && own > at)
            at = own;                        /* CANOPY's notes keep their own slow arrival */
    }
    P.last_at = t;
    P.have_last = 1;
    e.at = t;
    e.note = (int16_t)p;
    e.sound = P.sound;
    e.vel = v;
    e.depth = w->q;
    e.pan = w->pan;
    e.ring = w->ring;
    e.arrive = at;
    push(&e);
}

static void release(uint32_t now)
{
    uint32_t k = 0;
    while (k < n_pend && (int32_t)(pend[k].t - (now + HORIZON)) < 0) {
        finalize(&pend[k]);
        k++;
    }
    if (k) {
        uint32_t i;
        for (i = k; i < n_pend; i++)
            pend[i - k] = pend[i];
        n_pend -= k;
    }
}


/* ---------------------------------------------------------------- the grains (STYLE.md 6; piece.py gr, gather .. rustle, comet, line)
 * A gesture is worked out all at once when its note comes near, from its own dice, so the same tune, seed and settings give the same grains
 * whenever the main loop happens to run. Grains are not given a level by surface(): the sound evens each one out when it starts. */
#define GQ_N 64u
static gev_t GQ[GQ_N];
static volatile uint32_t gq_head, gq_tail;
static volatile uint8_t gflush_req;
static volatile uint32_t gflush_to;

int piece_pop_grain(uint32_t until, gev_t *e)
{
    if (gflush_req) {
        gq_tail = gflush_to;
        gflush_req = 0;
    }
    if (gq_tail == gq_head || (int32_t)(GQ[gq_tail].at - until) >= 0)
        return 0;
    *e = GQ[gq_tail];
    gq_tail = (gq_tail + 1u) % GQ_N;
    return 1;
}

#define GPEND_N 160u
static gev_t gpend[GPEND_N];
static uint32_t n_gpend;
static gev_t *tbuf;                          /* the tests: grains go here instead */
static int tmax, tn;

static void gpend_add(const gev_t *e)
{
    uint32_t i = n_gpend;
    if (tbuf) {                              /* the tests: in time order, as the real list is */
        uint32_t j = (uint32_t)tn;
        if (tn >= tmax)
            return;
        while (j > 0 && (int32_t)(tbuf[j - 1u].at - e->at) > 0) {
            tbuf[j] = tbuf[j - 1u];
            j--;
        }
        tbuf[j] = *e;
        tn++;
        return;
    }
    if (n_gpend == GPEND_N)
        return;                              /* full: a grain is lost rather than a clock (the feed leaves room, so it does not happen) */
    while (i > 0 && (int32_t)(gpend[i - 1].at - e->at) > 0) {
        gpend[i] = gpend[i - 1];
        i--;
    }
    gpend[i] = *e;
    n_gpend++;
    P.grains++;
}

static void grain_release(uint32_t now)
{
    uint32_t k = 0;
    while (k < n_gpend && (int32_t)(gpend[k].at - (now + HORIZON)) < 0) {
        uint32_t h = gq_head, n = (h + 1u) % GQ_N;
        if (n == gq_tail)
            break;                           /* the audio's queue is full: the rest waits */
        GQ[h] = gpend[k];
        GQ[h].g.gain *= fm_db2lin(SOUND_TRIM_DB[P.sound % SND_N]);
        gq_head = n;
        k++;
    }
    if (k) {
        uint32_t i;
        for (i = k; i < n_gpend; i++)
            gpend[i - k] = gpend[i];
        n_gpend -= k;
    }
}

/* piece.py gr(): one grain. t and dt: the gesture's time (samples) and the grain's offset from it (seconds, may be negative). p: MIDI pitch.
 * off: where in the recording (seconds), dur: how long it sounds, sp: speed (2 = an octave up). p2 < -50: the pan does not move. */
static void gr(uint32_t t, float dt, int p, float off, float dur, float sp, float g, float pan, float p2, float z, uint8_t sh)
{
    gev_t e;
    uint8_t rec;
    float k, room;
    int pos;
    while (p < 40)
        p += 12;
    if (!synth_grain_pick(p, &rec, &k))
        return;
    sp *= k;                                 /* the recording is not at this pitch: octaves are reached by speed */
    room = 1.85f - dur * sp;
    if (off > room)
        off = room;
    if (off < 0.02f)
        off = 0.02f;
    pos = (int)(off * 11025.0f);
    if (pos > 22049)
        pos = 22049;
    if (p2 < -50.0f)
        p2 = pan;
    e.at = t + (uint32_t)(int32_t)(dt * SR);
    e.g.rec = rec;
    e.g.shape = sh;
    e.g.pos = (uint16_t)pos;
    e.g.wait = 0;
    e.g.len = (uint32_t)(dur * SR) + 1u;
    e.g.speed = sp;
    e.g.gain = g;
    e.g.pan = pan < 0.03f ? 0.03f : pan > 0.97f ? 0.97f : pan;
    e.g.pan2 = p2 < 0.03f ? 0.03f : p2 > 0.97f ? 0.97f : p2;
    e.g.z = z > 0.97f ? 0.97f : z;
    gpend_add(&e);
}

static float gchoice4(piece_rng_t *R, float a, float b, float c, float d)
{
    float v[4];
    v[0] = a; v[1] = b; v[2] = c; v[3] = d;
    return v[rpick(R, 4)];
}
static float cents(piece_rng_t *R, float c) { return fm_exp2f(runi(R, -c, c) * (1.0f / 1200.0f)); }
static float spow(float x, float y) { return x > 0 ? fm_powf(x, y) : 0; }

static void core(piece_rng_t *R, uint32_t t, int p, float g, float pan, float z)
{
    static const float cg[3] = {0.75f, 1.0f, 0.65f};
    int i;
    for (i = 0; i < 3; i++) {
        float off = runi(R, 0.25f, 0.4f), pn = pan + runi(R, -0.12f, 0.12f);
        gr(t, (float)i * 0.17f, p, off, 0.5f, 2.0f, g * cg[i], pn, -99.0f, z, 0);
    }
}

static void g_gather(piece_rng_t *R, uint32_t t, int p, float g, float pan, float z)
{
    int i;
    for (i = 0; i < 20; i++) {
        float u = spow((float)i * 0.05f, 0.55f), dt = -1.2f * (1.0f - u) + runi(R, -0.02f, 0.02f), off = runi(R, 0.1f, 1.3f);
        float sp = u < 0.7f ? gchoice4(R, 1, 2, 2, 4) : 2.0f, pn = pan + (1.0f - u) * runi(R, -0.5f, 0.5f);
        gr(t, dt, p, off, 0.035f + 0.1f * u * u, sp, g * (0.15f + 0.55f * u), pn, pan, z + 0.15f, 2);
    }
    core(R, t, p, g * 0.85f, pan, z);
}

static void g_shatter(piece_rng_t *R, uint32_t t, int p, float g, float pan, float z)
{
    float x = 0.34f, gap = 0.045f;
    int i;
    static const float sp5[5] = {2, 2, 4, 4, 1};
    core(R, t, p, g * 0.8f, pan, z);
    for (i = 0; i < 18; i++) {
        float u = (float)i * (1.0f / 18.0f), off = runi(R, 0.1f, 1.4f), dur = runi(R, 0.035f, 0.09f), sp = sp5[rpick(R, 5)];
        float lv = g * 0.62f * spow(1.0f - u, 1.1f) * runi(R, 0.5f, 1.0f), pn = pan + u * runi(R, -0.5f, 0.5f);
        gr(t, x, p, off, dur, sp, lv, pn, -99.0f, z + 0.15f + 0.45f * u, 1);
        x += gap * runi(R, 0.5f, 1.6f);
        gap *= 1.1f;
    }
}

static void g_bounce(piece_rng_t *R, uint32_t t, int p, float g, float pan, float z)
{
    float x = 0, gap = 0.34f, o = runi(R, 0.2f, 0.5f), s = rpick(R, 2) ? 1.0f : -1.0f;
    int i;
    for (i = 0; i < 12; i++) {
        float d = gap * 1.25f + 0.04f;
        gr(t, x, p, o + (float)i * 0.015f, d < 0.30f ? d : 0.30f, 2.0f, g * (0.72f - 0.045f * (float)i), pan + s * (float)i * 0.03f, -99.0f,
           z + 0.1f + 0.02f * (float)i, i < 3 ? 0 : 1);
        x += gap;
        gap *= 0.82f;
    }
}

static void g_flutter(piece_rng_t *R, uint32_t t, int p, float g, float pan, float z)
{
    float x = 0, s = rpick(R, 2) ? 1.0f : -1.0f, D = 1.8f;
    while (x < D) {
        float u = x / D, sn = fm_sinf(FM_PI * u), sp = r01(R) < 0.85f ? 2.0f : 4.0f, lv = g * 0.55f * spow(sn, 1.2f) * runi(R, 0.6f, 1.1f);
        gr(t, x, p, 0.2f + 0.9f * u, 0.085f, sp, lv, pan - s * 0.42f * (1.0f - 2.0f * u), -99.0f, z + 0.1f, 0);
        x += (1.0f / (8.0f + 10.0f * sn)) * runi(R, 0.85f, 1.15f);
    }
    core(R, t + (uint32_t)(0.1f * SR), p, g * 0.5f, pan, z);
}

static void g_smear(piece_rng_t *R, uint32_t t, int p, float g, float pan, float z)
{
    int i;
    for (i = 0; i < 9; i++) {
        float off = 0.15f + 0.09f * (float)i, dur = runi(R, 0.4f, 0.8f), sp, pn, p2;
        sp = gchoice4(R, 1, 2, 2, 2) * cents(R, 14.0f);
        pn = pan + runi(R, -0.4f, 0.4f);
        p2 = pan + runi(R, -0.4f, 0.4f);
        gr(t, (float)i * 0.16f, p, off, dur, sp, g * 0.5f * fm_sinf(FM_PI * (float)(i + 1) * 0.1f), pn, p2, z, 0);
    }
}

static const float BETA_Q[33] = {0.0000f, 0.0785f, 0.1174f, 0.1494f, 0.1776f, 0.2035f, 0.2279f, 0.2512f, 0.2736f, 0.2955f, 0.3167f, 0.3377f,
    0.3585f, 0.3790f, 0.3995f, 0.4201f, 0.4406f, 0.4614f, 0.4825f, 0.5038f, 0.5255f, 0.5476f, 0.5704f, 0.5938f, 0.6180f, 0.6436f, 0.6707f,
    0.6998f, 0.7315f, 0.7671f, 0.8086f, 0.8623f, 1.0000f};   /* the inverse of the Beta(1.8, 2.2) distribution, at 32nds */
static float beta_1822(piece_rng_t *R)
{
    float u = r01(R) * 32.0f, f;
    uint32_t i = (uint32_t)u;
    if (i > 31u)
        i = 31u;
    f = u - (float)i;
    return BETA_Q[i] + (BETA_Q[i + 1u] - BETA_Q[i]) * f;
}

static void g_rustle(piece_rng_t *R, uint32_t t, int p, float g, float pan, float z)
{
    int i;
    for (i = 0; i < 22; i++) {
        float dt = 1.1f * beta_1822(R), off = runi(R, 0.05f, 1.6f), dur = runi(R, 0.010f, 0.028f), sp = gchoice4(R, 1, 2, 4, 4);
        float lv = g * 0.6f * runi(R, 0.4f, 1.2f), pn = pan + runi(R, -0.45f, 0.45f), zz = z + runi(R, 0, 0.3f);
        gr(t, dt, p, off, dur, sp, lv, pn, -99.0f, zz, 0);
    }
    core(R, t, p, g * 0.4f, pan, z);
}

typedef void (*gesture_fn)(piece_rng_t *, uint32_t, int, float, float, float);
static const gesture_fn GEST[6] = {g_gather, g_shatter, g_bounce, g_flutter, g_smear, g_rustle};
#define GEST_ALL 0x3Fu

/* the comet tail: it falls fast to the edge of hearing, then stays there and only gets rarer. One grain at a time, so a long tail takes no room */
typedef struct {
    uint32_t t;
    float x, D, a, g, rate;
    int16_t ps[PHRASE_MAX];
    uint8_t nps, on;
    piece_rng_t R;
} comet_t;
#define COMET_N 6u
static comet_t comets[COMET_N];

static void comet_one(comet_t *c)
{
    piece_rng_t *R = &c->R;
    float u = c->x / c->D, lev, pan, z, off, dur, sp;
    static const float lv5[5] = {0.5f, 0.7f, 1.0f, 1.0f, 1.7f};
    int p;
    uint8_t sh;
    lev = (0.030f + 0.16f * fm_expf(-u * 9.0f)) * lv5[rpick(R, 5)];
    p = r01(R) < 0.55f ? c->ps[c->nps - 1u] : c->ps[rpick(R, c->nps)];
    off = runi(R, 0.1f, 1.2f);
    dur = runi(R, 0.04f, 0.13f);
    sp = gchoice4(R, 2, 4, 4, 4);
    pan = 0.5f + 0.42f * fm_sinf(c->a + u * 5.0f) + runi(R, -0.15f, 0.15f);
    z = 0.25f + 0.4f * u;
    sh = (uint8_t)(rpick(R, 3) == 0 ? 0 : 1);
    gr(c->t, c->x, p, off, dur, sp, c->g * lev, pan, -99.0f, z, sh);
    c->x += -fm_logf(1.0f - r01(R)) / (c->rate * spow(1.0f - u, 1.4f) + 0.5f);
}

static void comet_start(piece_rng_t *seed_from, uint32_t t, const int16_t *ps, uint8_t nps, float g, float D, float rate)
{
    uint32_t i;
    comet_t *c = 0;
    for (i = 0; i < COMET_N; i++)
        if (!comets[i].on) {
            c = &comets[i];
            break;
        }
    if (!c || !nps)
        return;                              /* no room for another tail: this one is not heard */
    c->t = t;
    c->x = 0;
    c->D = D;
    c->g = g;
    c->rate = rate;
    c->nps = nps > PHRASE_MAX ? PHRASE_MAX : nps;
    for (i = 0; i < c->nps; i++)
        c->ps[i] = ps[i];
    c->R.s = (uint32_t)(r01(seed_from) * 4294967040.0f) | 1u;
    c->a = runi(&c->R, 0, 6.28f);
    c->on = 1;
}

/* piece.py line(): a gesture for each note of a phrase, never the same twice in a row, then the tail */
typedef struct {
    phrase_t ph;
    uint32_t t0;
    float step, g, pan, z, tail;
    uint8_t i, on, kinds, first, last;       /* first: 1 + the gesture for the first note, 0 = by dice */
    piece_rng_t R;
} gline_t;
#define GLINE_N 3u
static gline_t glines[GLINE_N];

static void gline_start(const phrase_t *ph, uint32_t t0, float g, float pan, float z, float step, uint8_t first, float tail, uint8_t kinds)
{
    uint32_t i;
    gline_t *l = 0;
    for (i = 0; i < GLINE_N; i++)
        if (!glines[i].on) {
            l = &glines[i];
            break;
        }
    if (!l || !ph->n)
        return;
    l->ph = *ph;
    l->t0 = t0;
    l->g = g;
    l->pan = pan;
    l->z = z;
    l->step = step;
    l->first = first;
    l->tail = tail;
    l->kinds = kinds;
    l->i = 0;
    l->last = 0xFF;
    l->R.s = (uint32_t)(r01(&P.G) * 4294967040.0f) | 1u;
    l->on = 1;
}

/* the moment the last gesture of a line starts (what the sketch's line() returns) */
static uint32_t gline_end(const phrase_t *ph, uint32_t t0, float step)
{
    return t0 + (uint32_t)(ph->rh[ph->n - 1u] * step * SR);
}

static void gline_one(gline_t *l)
{
    uint8_t k, n = 0, cand[6], j;
    uint32_t t = l->t0 + (uint32_t)(l->ph.rh[l->i] * l->step * SR);
    if (l->i == 0 && l->first)
        k = (uint8_t)(l->first - 1u);
    else {
        for (j = 0; j < 6u; j++)
            if (((l->kinds >> j) & 1u) && j != l->last)
                cand[n++] = j;
        k = n ? cand[rpick(&l->R, n)] : 0;
    }
    l->last = k;
    GEST[k](&l->R, t, step_pitch(l->ph.d[l->i]), l->g, l->pan, l->z);
    l->i++;
}

/* HAZE's cloud (piece.py HAZE_): grains drawn out until they touch, on two or three notes. One grain at a time, like the comet, so a cloud of 34 s
 * takes no room in the lists. The sketch's numbers: a grain every 0.22 to 0.42 s, 1.45 or 2.9 s long, up to 7 cents out of tune, a swelling level. */
typedef struct { uint32_t t; float x, D; int8_t ch[3]; uint8_t n, on; piece_rng_t R; } cloud_t;
static cloud_t cloud;

static void cloud_one(cloud_t *c)
{
    piece_rng_t *R = &c->R;
    float u = c->x / c->D, sp, w, g, dur, off, spc, pan, p2, z;
    uint8_t k = 0;
    if (u > 0.2f) {                          /* the first fifth stays on the first note, then the three take turns, drifting from one to the next */
        float f = u * (float)c->n + runi(R, -0.35f, 0.35f);
        k = f > 0 ? (uint8_t)f : 0;
        if (k >= c->n)
            k = (uint8_t)(c->n - 1u);
    }
    sp = rpick(R, 3) == 2u ? 1.0f : 0.5f;    /* (0.5, 0.5, 1): an octave under, mostly */
    w = u * 0.96f + 0.04f;
    w = w < 0 ? 0 : w > 1.0f ? 1.0f : w;
    g = 0.5f * spow(fm_sinf(FM_PI * w), 0.7f);
    dur = 1.45f / sp * runi(R, 0.75f, 1.0f);
    off = runi(R, 0.1f, 0.4f);
    spc = sp * cents(R, 7.0f);
    pan = runi(R, 0.1f, 0.9f);
    p2 = runi(R, 0.1f, 0.9f);
    z = runi(R, 0.35f, 0.65f);
    gr(c->t, c->x, step_pitch(c->ch[k]), off, dur, spc, g, pan, p2, z, 0);
    c->x += runi(R, 0.22f, 0.42f);
}

/* RAIN's drops (piece.py RAIN_): the tune, fast and light and high, thickening to about 4 notes a second, then thinning. One note at a time, just ahead of
 * its sound: it is a note and not a grain, so it goes through the stage like any other (the pond's level, the room, the dark sounds' arrival). */
typedef struct { uint32_t t, i; float x, D; uint8_t on; piece_rng_t R; } rain_t;
static rain_t rain;

static void rain_one(rain_t *r)
{
    const phrase_t *a = &P.g.ph[PH_A];
    piece_rng_t *R = &r->R;
    float u = r->x / r->D, sn, rate, z, pan, db, iv;
    int d, p, base = 48 + (int)P.root, top = base < 55 ? 24 : 19;
    uint32_t oct, q, adv;
    raw_t w;
    sn = fm_sinf(FM_PI * spow(u, 0.8f));
    rate = 0.7f + 3.4f * sn * sn;
    oct = rpick(R, 4);                       /* (0, 1, 1, 1): three in four an octave up */
    z = runi(R, 0.25f, 0.75f);
    q = r01(R) < 0.12f;                      /* now and then a louder, longer drop */
    pan = runi(R, 0.12f, 0.88f);
    iv = -fm_logf(1.0f - r01(R));
    adv = r01(R) < 0.85f ? 1u : 2u;
    d = a->d[r->i % a->n] + (oct ? 7 : 0);
    p = step_pitch(d);
    if (p - base > top) {
        d -= 7;
        p = step_pitch(d);
    }
    db = -13.0f * z * 0.6f - 0.5f + (q ? 3.0f : 0.0f) - (p > 59 ? (float)(p - 59) * 0.2f : 0.0f);
    w.t = r->t + (uint32_t)(r->x * SR);
    w.v = fm_db2lin(db);
    w.q = z;
    w.ring = q ? 0.3f : 0.10f;
    w.at = 0.06f;
    w.pan = pan;
    w.p = (int16_t)p;
    add_raw(&w);
    P.notes++;
    r->x += iv * 0.35f / rate + 0.65f / rate;
    r->i += adv;
}

static void rain_feed(uint32_t now)
{
    while (rain.on) {
        if (rain.x >= rain.D || !P.g.ph[PH_A].n) {
            rain.on = 0;
            break;
        }
        if ((int32_t)(rain.t + (uint32_t)(rain.x * SR) - (now + HORIZON)) >= 0 || n_pend + 2u > PEND_N)
            break;
        rain_one(&rain);
    }
}

/* CROWD (piece.py CROWD_): all the notes of the tune at once, out of order, far and light; they thin out, slow down, come closer and fall into order.
 * One note at a time, just ahead of its sound, like RAIN's drops: 40 s of up to 4 notes a second would fill the list of notes waiting. */
typedef struct { uint32_t t, i; float x, D; int8_t last; uint8_t on; piece_rng_t R; } crowd_t;
static crowd_t crowd;

static void crowd_one(crowd_t *c)
{
    const phrase_t *a = &P.g.ph[PH_A];
    piece_rng_t *R = &c->R;
    float u = c->x / c->D, rate, z, w, db, at;
    int d, q, p, o, dn, nc = 0, cand[TUNE_MAX], j;
    raw_t r;
    rate = 0.75f + 2.9f * spow(1.0f - u, 1.5f) * (0.35f + c->x / 5.0f > 1.0f ? 1.0f : 0.35f + c->x / 5.0f);
    if (r01(R) < spow(u, 1.3f)) {            /* in order, more and more often */
        d = a->d[c->i % a->n];
        c->i++;
    } else {
        for (j = 0; j < a->n; j++)
            if (a->d[j] != c->last)
                cand[nc++] = a->d[j];
        d = nc ? cand[rpick(R, (uint32_t)nc)] : a->d[0];
    }
    c->last = (int8_t)d;
    o = r01(R) < 0.62f * spow(1.0f - u, 0.8f);
    dn = !o && r01(R) < 0.22f * (1.0f - u);
    q = o ? d + 7 : dn ? d - 7 : d;
    p = step_pitch(q);
    if (p > 81 || p < LOW_FLOOR) {           /* too high for the room, or under what the speaker gives */
        q = d;
        p = step_pitch(q);
        o = dn = 0;
    }
    z = (0.82f - 0.52f * u) + runi(R, -0.1f, 0.1f);
    z += 0.12f * (1.0f - c->x / 5.0f > 0 ? 1.0f - c->x / 5.0f : 0);
    z = z > 0.92f ? 0.92f : z;
    w = 0.40f * spow(1.0f - u, 0.6f);
    /* coming closer in depth, but no louder (the sketch: 5 dB louder); the late notes poked up on the FM-1 (Ashveen, 2026-12-18) */
    db = -13.0f * (z + 0.52f * u) * 0.8f - 4.5f - (p > 62 ? (float)(p - 62) * 0.22f : 0) - (dn ? 3.0f : 0);
    at = 0.10f + 0.10f * (1.0f - u);
    r.t = c->t + (uint32_t)(c->x * SR);
    r.v = fm_db2lin(db);
    r.q = z;
    r.ring = 0.30f + 0.55f * spow(u, 1.5f);
    r.at = at;
    r.pan = 0.5f + runi(R, -w, w);
    r.p = (int16_t)p;
    add_raw(&r);
    P.notes++;
    c->x += (0.65f + 0.35f * -fm_logf(1.0f - r01(R))) / rate;
}
static void crowd_feed(uint32_t now)
{
    while (crowd.on) {
        if (crowd.x >= crowd.D || !P.g.ph[PH_A].n) {
            crowd.on = 0;
            break;
        }
        if ((int32_t)(crowd.t + (uint32_t)(crowd.x * SR) - (now + HORIZON)) >= 0 || n_pend + 2u > PEND_N)
            break;
        crowd_one(&crowd);
    }
}

/* Grains that stay on the home note, one at a time (piece.py: FLOOR's cloud() and GRAINS' long tail). kind 0: FLOOR's pedal let go, 25 s, an octave under
 * or the same, swelling in and fading; kind 1: GRAINS' tail, from 1.3 s after home for 27 s, rarer and rarer. Only home: STYLE.md 7, "After home, home
 * must be what one hears". */
typedef struct { uint32_t t; float x, D, gp, k; uint8_t on, kind; piece_rng_t R; } hg_t;
static hg_t hg;

static void hg_one(hg_t *h)
{
    piece_rng_t *R = &h->R;
    float u = h->x / h->D, sp, off, dur, g, pan, p2, z;
    int p;
    if (h->kind == 0) {
        sp = rpick(R, 3) == 2u ? 1.0f : 0.5f;
        p = step_pitch(rpick(R, 2) ? 8 : 1);
        if (p < 50)
            p += 12;
        off = runi(R, 0.1f, 0.4f);
        dur = 1.45f / sp * runi(R, 0.8f, 1.0f);
        g = 0.40f * h->k * (u * 6.0f > 1.0f ? 1.0f : u * 6.0f) * spow(1.0f - u, 0.9f);
        pan = runi(R, 0.1f, 0.9f);
        p2 = runi(R, 0.1f, 0.9f);
        z = 0.35f + 0.45f * u;
        gr(h->t, h->x, p, off, dur, sp * cents(R, 6.0f), g, pan, p2, z, 0);
        h->x += runi(R, 0.34f, 0.6f) * (1.0f + 1.2f * u);
    } else {
        sp = rpick(R, 3) == 0u ? 0.5f : 1.0f;
        p = step_pitch(r01(R) < 0.7f ? 8 : 1);
        off = runi(R, 0.1f, 0.5f);
        dur = runi(R, 0.6f, 1.2f);
        g = 0.40f * spow(1.0f - u, 1.2f) + 0.05f;
        pan = runi(R, 0.3f, 0.7f);
        p2 = runi(R, 0.1f, 0.9f);
        z = 0.28f + 0.5f * u;
        gr(h->t, h->x, p, off, dur, sp, g, pan, p2, z, 0);
        h->x += h->gp * runi(R, 0.8f, 1.2f);
        h->gp *= 1.17f;
    }
}

static void grains_feed(uint32_t now)
{
    uint32_t i;
    while (hg.on) {
        if (hg.x >= hg.D) {
            hg.on = 0;
            break;
        }
        if ((int32_t)(hg.t + (uint32_t)(hg.x * SR) - (now + HORIZON)) >= 0 || n_gpend + 4u > GPEND_N)
            break;
        hg_one(&hg);
    }
    while (cloud.on) {
        if (cloud.x >= cloud.D) {
            cloud.on = 0;
            break;
        }
        if ((int32_t)(cloud.t + (uint32_t)(cloud.x * SR) - (now + HORIZON)) >= 0 || n_gpend + 4u > GPEND_N)
            break;
        cloud_one(&cloud);
    }
    for (i = 0; i < GLINE_N; i++) {
        gline_t *l = &glines[i];
        while (l->on) {
            uint32_t tn;
            if (l->i >= l->ph.n) {           /* the last gesture is made: the tail follows it half a second after */
                int16_t ps[PHRASE_MAX];
                uint8_t j;
                for (j = 0; j < l->ph.n; j++)
                    ps[j] = (int16_t)step_pitch(l->ph.d[j]);
                if (l->tail > 0)
                    comet_start(&l->R, gline_end(&l->ph, l->t0, l->step) + (uint32_t)(0.5f * SR), ps, l->ph.n, l->g, l->tail, 9.0f);
                l->on = 0;
                break;
            }
            tn = l->t0 + (uint32_t)(l->ph.rh[l->i] * l->step * SR);
            if ((int32_t)(tn - (uint32_t)(1.2f * SR) - (now + HORIZON)) >= 0 || n_gpend + 48u > GPEND_N)
                break;
            gline_one(l);
        }
    }
    for (i = 0; i < COMET_N; i++) {
        comet_t *c = &comets[i];
        while (c->on) {
            if (c->x >= c->D) {
                c->on = 0;
                break;
            }
            if ((int32_t)(c->t + (uint32_t)(c->x * SR) - (now + HORIZON)) >= 0 || n_gpend + 4u > GPEND_N)
                break;
            comet_one(c);
        }
    }
}

static void grains_clear(void)
{
    uint32_t i;
    for (i = 0; i < GLINE_N; i++)
        glines[i].on = 0;
    for (i = 0; i < COMET_N; i++)
        comets[i].on = 0;
    cloud.on = 0;
    hg.on = 0;
    crowd.on = 0;
    rain.on = 0;
    n_gpend = 0;
    gflush_to = gq_head;
    gflush_req = 1;
}

uint32_t piece_grains(void) { return P.grains; }

/* for the tests: one gesture, or one comet, on its own */
int piece_test_grains(uint32_t seed, int kind, int pitch, float g, float pan, float z, float d, gev_t *out, int max)
{
    piece_rng_t R;
    R.s = seed ? seed : 1u;
    tbuf = out;
    tmax = max;
    tn = 0;
    if (kind >= 0 && kind < 6) {
        GEST[kind](&R, 10u * 44100u, pitch, g, pan, z);
    } else {
        comet_t c;
        int16_t ps[1];
        ps[0] = (int16_t)pitch;
        c.t = 10u * 44100u;
        c.x = 0;
        c.D = d;
        c.g = g;
        c.rate = 9.0f;
        c.ps[0] = ps[0];
        c.nps = 1;
        c.on = 1;
        c.R = R;
        c.a = runi(&c.R, 0, 6.28f);
        while (c.x < c.D && tn < tmax)
            comet_one(&c);
    }
    tbuf = 0;
    return tn;
}

/* ---------------------------------------------------------------- the modules (milestone 5)
 * A module is one episode of the piece (STYLE.md 7), made of a few steps; each step is one call the sketch makes (a phrase told, broken, doubled,
 * carried by grains). There are twenty-three so far (5a to 5e; EROSION, DUO, SEA, QUESTION and CROWD are for openings and are never cards) and no form yet:
 * they follow one another in a fixed order, or one of them alone, over and over, for listening (piece_only). The same list goes on with the eight endings.
 * The form (the lines, the hand, the dice) comes in 5g, the seams in 5f.
 * A module's steps are worked out one at a time, just ahead of their notes. */
enum { M_TUNE, M_WANDER, M_ASK, M_DUST, M_DOUBLE, M_COUNTER, M_SEED, M_MIST, M_STILL, M_DEEP, M_CLIMB, M_STRANGER, M_PAIR,
       M_TIDE, M_SHOAL, M_HAZE, M_RAIN, M_CANOPY,
       M_EROSION, M_DUO, M_SEA, M_QUESTION, M_CROWD,  /* only for openings, never dealt as cards */
       M_N,
       M_HOME = M_N, M_TOTAL };              /* not a module to ask for: home, the ending */
_Static_assert(M_TOTAL <= 24, "P.visit has a place for each module");
static const char *const MOD_NAME[M_TOTAL] = {"TUNE", "WANDER", "ASK", "DUST", "DOUBLE", "COUNTER", "SEED", "MIST", "STILL", "DEEP", "CLIMB", "STRANGER", "PAIR",
                                               "TIDE", "SHOAL", "HAZE", "RAIN", "CANOPY", "EROSION", "DUO", "SEA", "QUESTION", "CROWD", "HOME"};
/* the eight endings (STYLE.md 7, "The eight endings"). An ending is one thing, whole: it brings the tune (or what is left of it) and home */
enum { E_ARRIVAL, E_ANSWER, E_FLOOR, E_AFTERTHOUGHT, E_GATHERING, E_GRAINS, E_LAST, E_MEETING, E_N };
static const char *const END_NAME[E_N] = {"ARRIVAL", "ANSWER", "FLOOR", "AFTERTHOUGHT", "GATHERING", "GRAINS", "LAST", "MEETING"};
/* What the ALGO list offers after the modules (temporary, until the lines of 5g): one ending, over and over. */
typedef struct { const char *name; int8_t end; } item_t;
static const item_t ITEMS[] = {
    {"ARRIVAL", E_ARRIVAL}, {"ANSWER", E_ANSWER}, {"FLOOR", E_FLOOR}, {"AFTERTHOUGHT", E_AFTERTHOUGHT},
    {"GATHERING", E_GATHERING}, {"GRAINS", E_GRAINS}, {"LAST", E_LAST}, {"MEETING", E_MEETING},
};
/* The beginnings, the cards between and the endings that the test build lets the listener put together with K1, K2 and K3 (a KOAN by hand, until the lines
 * of 5g choose them): a beginning is NONE or one or two modules; the middle is NONE or one card, any of the sixteen (the form's rules are not applied
 * here); the ending is one of the eight. */
typedef struct { const char *name; uint8_t n, mods[2]; } opening_t;
static const opening_t OPENINGS[] = {
    {"NONE", 0, {0}}, {"STATEMENT", 1, {M_TUNE}}, {"FOG MIST", 2, {M_MIST, M_SEED}}, {"FOG HAZE", 2, {M_HAZE, M_SEED}},
    {"DUET", 2, {M_COUNTER, M_DUO}}, {"SEA", 1, {M_SEA}}, {"QUESTION", 1, {M_QUESTION}}, {"EROSION", 1, {M_EROSION}}, {"CROWD", 1, {M_CROWD}},
};
#define OPENING_N ((uint32_t)(sizeof OPENINGS / sizeof OPENINGS[0]))
static const uint8_t MIDDLES[] = {M_MIST, M_STILL, M_DEEP, M_STRANGER, M_WANDER, M_ASK, M_CLIMB, M_PAIR, M_COUNTER, M_DOUBLE, M_DUST, M_TIDE, M_SHOAL, M_HAZE, M_RAIN, M_CANOPY};
#define MIDDLE_N ((uint32_t)(sizeof MIDDLES / sizeof MIDDLES[0]) + 1u)   /* and NONE, the first */
static struct { uint8_t on, o, m, e; } koan;
#define ITEM_N ((uint32_t)(sizeof ITEMS / sizeof ITEMS[0]))
enum { K_TELL, K_WANDER, K_CT_ALONE, K_TOGETHER, K_DOUBLE, K_GRAINS, K_BROKEN,
       K_SEED, K_MIST, K_STILL, K_DEEP, K_CLIMB1, K_CLIMB2, K_STR_ONE, K_STR_ALL, K_STR_TAKE, K_PAIR,
       K_TIDE, K_SHOAL, K_HAZE, K_RAIN, K_CANOPY,
       K_EROSION, K_DUO, K_SEA, K_QUESTION, K_QEND, K_CROWD, K_END, K_NONE };
/* z, pan: the sketch's depth and place; g: a level in dB (a plain level for the grain lines); m: how much of the silence follows; tail: the comet's length;
 * kinds: the gestures allowed (bit 0 gather .. bit 5 rustle); lead: seconds before a grain line starts; z2: the counter-motif's own depth; k: which step */
/* gap: if more than 0, the next step starts this many seconds after this one starts (the sketch's S['t'] += ...), not after its silence;
 * d1: a step (a drop, a held-back note, how many notes of the tune); sp: three sparks for a comet; wide: PAIR's second note a wide way below */
typedef struct { uint8_t kind, ph; float z, pan, g, m; float tail; uint8_t kinds; float lead, z2; uint8_t k; float gap; int8_t d1, sp[3]; uint8_t nsp, wide; } step_t;

/* the sketch's six places for WANDER, as (depth, place), taken in turn from a start the piece draws */
static const float PLACES[6][2] = {{.08f, .45f}, {.6f, .68f}, {.28f, .36f}, {.82f, .5f}, {.15f, .58f}, {.45f, .3f}};

static int other_phrase(const int8_t *names, int n)  /* the least recently used of the names, a dice roll between equals (piece.py other()) */
{
    int8_t o[5], i, j, best = 0;
    for (i = 0; i < n; i++)
        o[i] = names[i];
    for (i = (int8_t)(n - 1); i > 0; i--) {  /* a shuffle */
        int8_t tmp;
        j = (int8_t)rpick(&P.F, (uint32_t)i + 1u);
        tmp = o[i];
        o[i] = o[j];
        o[j] = tmp;
    }
    for (i = 1; i < n; i++)
        if (P.used[o[i]] < P.used[o[best]])
            best = i;
    P.used[o[best]] = P.use_n++;
    return o[best];
}

static uint8_t pal_(void) { return P.open ? (uint8_t)(P.g.pal | P.g.held) : P.g.pal; }   /* the palette, with the held-back notes once STRANGER has let them in */

/* `k` distinct steps from lo .. hi that are in the palette and are not the root, in an order the modules' dice choose (piece.py lows(), sp()) */
static uint32_t sample_steps(int lo, int hi, uint32_t k, int8_t *out)
{
    int8_t c[16];
    uint32_t n = 0, i;
    int d;
    for (d = lo; d <= hi && n < 16u; d++)
        if (in_pal(pal_(), d) && !is_home(d))
            c[n++] = (int8_t)d;
    if (k > n)
        k = n;
    for (i = 0; i < k; i++) {                /* the first k of a shuffle */
        uint32_t j = i + rpick(&P.M, n - i);
        int8_t t = c[i];
        c[i] = c[j];
        c[j] = t;
        out[i] = c[i];
    }
    return k;
}
static void sparks(step_t *s) { s->nsp = (uint8_t)sample_steps(4, 12, 3, s->sp); }   /* sp(): three steps in the high octave */

/* HOME: the ending, drawn when home begins; it is not the one of the last round */
static void home_choose(void)
{
    int e = P.forced_end;
    if (e < 0) {
        e = (int)rpick(&P.F, E_N - 1u);
        if (P.last_end >= 0 && e >= P.last_end)
            e++;                             /* any of the seven others */
    }
    P.end = (int8_t)e;
    P.last_end = (int8_t)e;
}

/* the steps of the module being played, step k of its visit number P.visit[mod]: fills `s` and returns how many steps the visit has */
static uint32_t module_step(step_t *s)
{
    static const int8_t WANDER_N[5] = {PH_D, PH_E, PH_F, PH_B, PH_H}, ASK_N[4] = {PH_A, PH_E, PH_B, PH_H};
    static const step_t TUNE0[4] = {{K_TELL, PH_A, .12f, .46f, -2.5f, .6f}, {K_TELL, PH_A2, .28f, .54f, -2.5f, .6f},
                                    {K_TELL, PH_A, .5f, .62f, -2.5f, .6f}, {K_TELL, PH_C, .2f, .46f, -2.5f, .6f}};
    static const step_t TUNE1[2] = {{K_TELL, PH_A, .85f, .65f, 1.5f, .8f}, {K_TELL, PH_A, .12f, .46f, -2.5f, .7f}};   /* from next door, then here */
    static const step_t TUNE2[2] = {{K_TELL, PH_A2, .3f, .56f, -2.0f, .6f}, {K_TELL, PH_C, .15f, .46f, -2.5f, .7f}}; /* the answer, then broken off */
    uint32_t v = P.visit[P.mod], k = P.sub;
    uint8_t i;
    *s = (step_t){0};
    s->kinds = GEST_ALL;
    s->k = (uint8_t)k;
    switch (P.mod) {
    case M_TUNE:
        *s = v == 0 ? TUNE0[k] : v == 1 ? TUNE1[k] : TUNE2[k];
        return v == 0 ? 4u : 2u;
    case M_WANDER: {                         /* three derived phrases from three places, the second answered by grains */
        s->kind = K_WANDER;
        s->ph = (uint8_t)other_phrase(WANDER_N, 5);
        P.pl = (uint8_t)((P.pl + 1u) % 6u);
        s->z = PLACES[P.pl][0];
        s->pan = PLACES[P.pl][1];
        if (s->ph == PH_D && s->z > .55f)
            s->z = .55f;
        s->m = k == 1 ? .9f : 1.0f;
        return 3u;
    }
    case M_ASK:                              /* three phrases broken off by the notes and finished by the grains */
        s->kind = K_BROKEN;
        s->ph = (uint8_t)other_phrase(ASK_N, 4);
        s->z = .15f; s->pan = .42f; s->g = 1.15f; s->m = .7f; s->tail = 11;
        return 3u;
    case M_DUST:                             /* two phrases carried by grains alone */
        if (k == 0) {
            static const int8_t N4[4] = {PH_A, PH_E, PH_B, PH_H};
            uint32_t a = rpick(&P.M, 4), b = rpick(&P.M, 3);
            if (b >= a)
                b++;
            P.dust[0] = (uint8_t)N4[a];
            P.dust[1] = (uint8_t)N4[b];
        }
        s->kind = K_GRAINS;
        s->ph = P.dust[k];
        s->z = .12f; s->pan = .5f; s->g = 1.15f; s->m = .9f; s->lead = 1.5f;
        s->tail = k ? 17.0f : 10.0f;
        s->kinds = k ? GEST_ALL : 0x19;      /* the first only gathers, flutters and smears */
        return 2u;
    case M_DOUBLE:                           /* two phrases, each followed by two ever more distant copies */
        s->kind = K_DOUBLE;
        s->m = .8f;
        return 2u;
    case M_SEED: {                           /* the tune assembles itself: two notes, then more, then all */
        int n = P.g.ph[PH_A].n, ks[4], nk = 0, c[4], j, q;
        c[0] = 2; c[1] = (n + 2) / 2; c[2] = n - 1; c[3] = n;
        for (j = 0; j < 4; j++) {            /* sorted(set({2, (n+2)//2, n-1, n})) */
            for (q = 0; q < nk && ks[q] != c[j]; q++)
                ;
            if (q == nk && c[j] >= 1 && c[j] <= n)
                ks[nk++] = c[j];
        }
        for (j = 1; j < nk; j++)
            for (q = j; q > 0 && ks[q - 1] > ks[q]; q--) {
                int t = ks[q]; ks[q] = ks[q - 1]; ks[q - 1] = t;
            }
        s->kind = K_SEED;
        s->ph = PH_A;
        s->d1 = (int8_t)ks[k < (uint32_t)nk ? k : (uint32_t)nk - 1u];
        s->z = nk > 1 ? .62f - .5f * (float)k / (float)(nk - 1) : .62f;
        s->pan = k & 1u ? .38f : .62f;
        s->g = -1.0f; s->m = .65f; s->tail = 7;
        return (uint32_t)nk;
    }
    case M_MIST: {                           /* four low drops, each with a few sparks; the second visit has other drops */
        if (k == 0)
            P.nmist = (uint8_t)sample_steps(-9, 0, 4, P.mist);
        if (!P.nmist) {
            s->kind = K_NONE;
            return 1u;
        }
        s->kind = K_MIST;
        s->d1 = P.mist[k % P.nmist];
        s->z = runi(&P.M, .2f, .55f);
        s->pan = runi(&P.M, .3f, .7f);
        sparks(s);
        s->gap = runi(&P.M, 7.0f, 10.5f) + (k + 1u == P.nmist ? 3.0f : 0.0f);
        return P.nmist;
    }
    case M_STILL: {                          /* one drop, one long tail, almost nothing */
        int8_t d[1];
        if (!sample_steps(-9, 0, 1, d)) {
            s->kind = K_NONE;
            return 1u;
        }
        s->kind = K_STILL;
        s->d1 = d[0];
        s->z = .25f; s->pan = .5f;
        sparks(s);
        s->lead = 3.0f;
        s->gap = runi(&P.M, 30.0f, 38.0f);
        return 1u;
    }
    case M_DEEP: {                           /* a drop, then the tune an octave down, very slow; the second visit, the low walk (D) */
        int8_t d[1];
        s->kind = K_DEEP;
        s->nsp = (uint8_t)sample_steps(-9, 0, 1, d);   /* (nsp: whether there is a drop at all) */
        s->d1 = s->nsp ? d[0] : 0;
        s->ph = (v & 1u) == 0 ? PH_A : PH_D;
        s->z = (v & 1u) == 0 ? .15f : .3f; s->pan = (v & 1u) == 0 ? .5f : .4f;
        s->g = (v & 1u) == 0 ? -8.0f : -6.0f;
        s->m = 1.1f;
        return 1u;
    }
    case M_CLIMB:                            /* the rising phrase and grains on its last three notes, then again, its second half an octave higher */
        s->ph = PH_N;
        s->kind = k == 0 ? K_CLIMB1 : K_CLIMB2;
        s->z = k == 0 ? .25f : .3f; s->pan = k == 0 ? .46f : .54f;
        s->g = k == 0 ? 0 : -1.5f;
        s->m = k == 0 ? .8f : 1.1f;
        return 2u;
    case M_STRANGER: {                       /* the notes the tune never used, one by one, alone and close, each answered from far; then together */
        if (k == 0) {                        /* the held-back steps (0 is the seventh: the octave up), three at most, in an order the dice choose */
            static const int8_t ORD[6] = {2, 3, 4, 5, 6, 0};
            uint32_t j, n = 0;
            for (j = 0; j < 6u; j++)
                if ((P.g.held >> ORD[j]) & 1u && n < 3u)
                    P.strg[n++] = (int8_t)(ORD[j] < 2 ? ORD[j] + 7 : ORD[j]);
            P.nstrg = (uint8_t)n;
            for (j = n; j > 1u; j--) {       /* a shuffle */
                uint32_t q = rpick(&P.M, j);
                int8_t t = P.strg[j - 1u];
                P.strg[j - 1u] = P.strg[q];
                P.strg[q] = t;
            }
        }
        if (!P.nstrg) {                      /* the tune uses every step of the mode: nothing to bring (the form will never deal this card then) */
            s->kind = K_NONE;
            return 1u;
        }
        if ((v & 1u) == 0) {              /* (heard alone, over and over, the two visits take turns) */
            if (k < P.nstrg) {
                s->kind = K_STR_ONE;
                s->d1 = P.strg[k];
                s->ph = PH_A;
                s->m = .55f; s->gap = 0;
            } else {
                s->kind = K_STR_ALL;
                s->m = .8f;
            }
            return (uint32_t)P.nstrg + 1u;
        }
        s->kind = K_STR_TAKE;                /* the tune takes one in, as its last note */
        s->ph = PH_A;
        s->z = .12f; s->pan = .46f; s->g = -1.5f; s->m = 1.0f;
        return 1u;
    }
    case M_PAIR:                             /* the tune in slow pairs of notes struck together; then backwards, from far; the second visit, wider pairs first */
        s->kind = K_PAIR;
        s->ph = PH_A;
        s->z = k == 0 ? .15f : .6f; s->pan = .5f;
        s->wide = (uint8_t)(k == 0 ? (v & 1u) : !(v & 1u));
        s->m = .6f;
        return 2u;
    case M_TIDE: {                           /* two low notes rock to and fro for 40 s, the tune floats over them; the second visit, the high arc instead */
        int8_t c[9];
        uint32_t n = 0, j, best = 1;
        float bs = 1e9f;
        int d;
        for (d = -5; d <= 3; d++)
            if (in_pal(pal_(), d) && !is_home(d))
                c[n++] = (int8_t)d;
        if (n < 2u) {
            s->kind = K_NONE;
            return 1u;
        }
        for (j = 1; j < n; j++) {            /* the second note: about a third above the first, a roll of the dice between near ones */
            int x = c[j] - c[0] - 3;
            float sc = (float)(x < 0 ? -x : x) + runi(&P.M, 0.0f, 0.8f);
            if (sc < bs) {
                bs = sc;
                best = j;
            }
        }
        s->kind = K_TIDE;
        s->d1 = c[0];
        s->sp[0] = c[best];
        s->ph = (v & 1u) == 0 ? PH_A : PH_E;
        s->m = .8f;
        return 1u;
    }
    case M_SHOAL: {                          /* six phrases enter one after another, 4.2 s apart (give or take 0.6 s) and cross; grains tell the E phrase from 14 s */
        static const uint8_t SP[6] = {PH_A, PH_E, PH_D, PH_A2, PH_B, PH_H};
        static const float SZ[6] = {.35f, .5f, .4f, .6f, .5f, .65f}, SPAN[6] = {.28f, .72f, .5f, .35f, .66f, .45f};
        if (k == 0)
            for (i = 0; i < 6u; i++)
                P.shoal_j[i] = runi(&P.M, -0.6f, 0.6f);
        s->kind = K_SHOAL;
        s->ph = SP[k % 6u];
        s->z = SZ[k % 6u]; s->pan = SPAN[k % 6u]; s->g = -2.5f; s->m = 1.1f;
        s->gap = k < 5u ? 4.2f + P.shoal_j[k + 1u] - P.shoal_j[k] : 0;
        return 6u;
    }
    case M_HAZE:                             /* a slow cloud of grains on two or three notes, 34 s; one fragment inside it; the second visit, a whole phrase */
        s->nsp = (uint8_t)sample_steps(3, 8, 3, s->sp);
        if (!s->nsp) {
            s->kind = K_NONE;
            return 1u;
        }
        s->kind = K_HAZE;
        s->ph = (v & 1u) == 0 ? PH_A : PH_A2;
        s->m = .35f;
        return 1u;
    case M_RAIN:                             /* the tune, fast, light and high, thickening to about 4 notes a second, then thinning into sparks */
        s->kind = K_RAIN;
        s->ph = PH_A;
        s->m = .9f;
        return 1u;
    case M_CANOPY:                           /* five or six soft notes climb over one another and all stay; then the start of the tune, high. The second visit: from the top down */
        s->kind = K_CANOPY;
        s->ph = PH_A;
        s->d1 = (int8_t)(v ? 1 : 0);
        s->m = .9f;
        return 1u;
    case M_CROWD:                            /* about 40 s of the tune's notes at once, out of order; then the tune, alone */
        s->kind = K_CROWD;
        s->ph = PH_A;
        s->m = .8f;
        return 1u;
    case M_EROSION: {                        /* the tune, a note fewer each time, a lost note leaving a hole, until one is left */
        uint32_t n = P.g.ph[PH_A].n, j;
        if (k == 0) {                        /* the order in which the notes will go */
            for (j = 0; j < n; j++)
                P.ero[j] = (uint8_t)j;
            for (j = n; j > 1u; j--) {
                uint32_t q = rpick(&P.M, j);
                uint8_t t = P.ero[j - 1u];
                P.ero[j - 1u] = P.ero[q];
                P.ero[q] = t;
            }
        }
        s->kind = K_EROSION;
        s->ph = PH_A;
        s->m = .5f;
        return n < 6u ? n : 6u;              /* as many tellings as the tune has notes, six at most */
    }
    case M_DUO: {                            /* two rounds: the high arc with the counter-motif in front, then the tune in front and the counter-motif behind */
        static const float DZ[2][2] = {{.45f, .12f}, {.12f, .55f}}, DP[2] = {.3f, .4f};
        if (!P.g.ph[PH_CT].n) {              /* no counter-motif could be written: nothing to play (the form will never deal this opening then) */
            s->kind = K_NONE;
            return 1u;
        }
        s->kind = K_DUO;
        s->ph = k == 0 ? PH_E : PH_A;
        s->z = DZ[k & 1u][0]; s->z2 = DZ[k & 1u][1]; s->pan = DP[k & 1u];
        s->m = .75f;
        return 2u;
    }
    case M_SEA: {                            /* two low notes for 104 s; over them the tune at 13 s, the high arc in grains at 40 s, B at 63 s, the answer at 84 s */
        static const float GAP[5] = {13.0f, 27.0f, 23.0f, 21.0f, 0};
        int8_t c[9];
        uint32_t n = 0, j, best = 1;
        float bs = 1e9f;
        int d;
        s->kind = K_SEA;
        s->gap = GAP[k % 5u];
        s->m = .3f;
        if (k == 0) {                        /* the two notes: as TIDE's */
            for (d = -5; d <= 3; d++)
                if (in_pal(pal_(), d) && !is_home(d))
                    c[n++] = (int8_t)d;
            if (n < 2u) {
                s->kind = K_NONE;
                s->gap = 0;
                return 1u;
            }
            for (j = 1; j < n; j++) {
                int x = c[j] - c[0] - 3;
                float sc = (float)(x < 0 ? -x : x) + runi(&P.M, 0.0f, 0.8f);
                if (sc < bs) {
                    bs = sc;
                    best = j;
                }
            }
            s->d1 = c[0];
            s->sp[0] = c[best];
        }
        return 5u;
    }
    case M_QUESTION: {                       /* four phrases broken off by the notes, the grains finish them (one nobody answers); then the other way round */
        static const float QZ[4] = {.12f, .5f, .25f, .15f}, QP[4] = {.42f, .62f, .36f, .55f};
        int n = P.g.ph[PH_A].n, c;
        s->kind = k < 4u ? K_QUESTION : K_QEND;
        s->m = k < 4u ? .62f : .7f;
        if (k < 4u) {
            s->ph = k == 2u ? PH_E : PH_A;
            c = k == 0 ? (n - 2 > 2 ? n - 2 : 2) : k == 1 ? 1 : k == 2 ? n - 1 : (n / 2 > 2 ? n / 2 : 2);
            if (c > (int)P.g.ph[s->ph].n - 1)
                c = (int)P.g.ph[s->ph].n - 1;
            if (c < 1)
                c = 1;
            s->d1 = (int8_t)c;
            s->z = QZ[k]; s->pan = QP[k];
            if (k == 1u)                     /* nobody answers: the next one starts 9 s after the break */
                s->gap = P.g.ph[PH_A].rh[c] * P.k_step + 9.0f;
        } else {
            s->ph = PH_A;
        }
        return 5u;
    }
    case M_HOME:                             /* the ending, whole */
        home_choose();
        s->kind = K_END;
        s->d1 = P.end;
        s->m = .3f;
        return 1u;
    default:                                 /* COUNTER: alone twice, then with the tune; the second visit, together twice, the second further off */
        if (v == 0 && k < 2) {
            s->kind = K_CT_ALONE;
            s->ph = PH_CT;
            s->z = k ? .5f : .2f; s->pan = k ? .66f : .62f; s->g = k ? 0 : -1.0f; s->m = .6f;
        } else {
            s->kind = K_TOGETHER;
            s->ph = PH_A;
            i = (uint8_t)(v == 0 ? 0 : k);
            s->z = i ? .5f : .15f; s->z2 = i ? .4f : .2f; s->pan = .38f; s->g = -2.5f; s->m = .8f;
        }
        return v == 0 ? 3u : 2u;
    }
}

/* Where a phrase stands, left to right (milestone 4 follow-up, Ashveen's wish: a repeat or an answer comes from somewhere else, not only from further away).
 * The sketch's places hug the middle (0.30 to 0.70); they are pushed out to twice their distance from it, and a phrase never stands within 0.3 of the one
 * before it: if it would, it takes the mirror place, and if that is no better, the place 0.3 away on the other side. No dice: the notes are untouched. */
#define PAN_SPREAD 2.0f
#define PAN_APART 0.3f
static float stretch(float raw)
{
    float p = 0.5f + (raw - 0.5f) * PAN_SPREAD;
    return p < 0.08f ? 0.08f : p > 0.92f ? 0.92f : p;
}
static float place(float raw)
{
    float p = stretch(raw), d = p - P.pan_last, m;
    if (P.have_pan && (d < 0 ? -d : d) < PAN_APART) {
        m = 1.0f - p;
        d = m - P.pan_last;
        if ((d < 0 ? -d : d) >= PAN_APART)
            p = m;
        else
            p = P.pan_last < 0.5f ? P.pan_last + PAN_APART : P.pan_last - PAN_APART;
    }
    P.pan_last = p;
    P.have_pan = 1;
    return p;
}

static phrase_t ph_one(int8_t d) { phrase_t p; memset(&p, 0, sizeof p); p.d[0] = d; p.n = 1; return p; }
static phrase_t ph_many(const int8_t *d, uint32_t n)
{
    phrase_t p;
    uint32_t i;
    memset(&p, 0, sizeof p);
    for (i = 0; i < n && i < PHRASE_MAX; i++)
        p.d[i] = d[i];
    p.n = (uint8_t)(n < PHRASE_MAX ? n : PHRASE_MAX);
    return p;
}

/* a comet tail on the pitches of a phrase (and a second one's); `rate`: how many grains a second at first (9 in nearly every tail) */
static void comet_rate(uint32_t t, const phrase_t *a, const phrase_t *b, float g, float D, float rate)
{
    int16_t ps[PHRASE_MAX];
    uint8_t j, n = 0;
    for (j = 0; j < a->n && n < PHRASE_MAX; j++)
        ps[n++] = (int16_t)step_pitch(a->d[j]);
    for (j = 0; b && j < b->n && n < PHRASE_MAX; j++)
        ps[n++] = (int16_t)step_pitch(b->d[j]);
    comet_start(&P.G, t, ps, n, g, D, rate);
}
static void comet_on(uint32_t t, const phrase_t *a, const phrase_t *b, float g, float D) { comet_rate(t, a, b, g, D, 9.0f); }

/* SEA's rocking (piece.py SEA_): two low notes, 2.9 s apart (up to 7 % either way), for 104 s, near at first, far in the middle, near again. A note at a time,
 * just ahead of its sound, as RAIN's drops are: 36 notes decided at once would fill the list of notes waiting. */
typedef struct { uint32_t t, i; float x, D; int8_t ch[2]; uint8_t on; piece_rng_t R; } sea_t;
static sea_t sea;

static void sea_one(sea_t *c)
{
    float u = c->x / c->D, z = 0.75f - 0.5f * spow(fm_sinf(FM_PI * u), 0.6f);
    phrase_t one = ph_one(c->ch[c->i & 1u]);
    tell(&one, c->t + (uint32_t)(c->x * SR), z, stretch(0.4f + 0.2f * (float)(c->i & 1u)), P.k_step, -4.5f, 0.45f);
    c->x += 2.9f * runi(&c->R, 0.93f, 1.07f);
    c->i++;
}
static void sea_feed(uint32_t now)
{
    while (sea.on) {
        if (sea.x >= sea.D) {
            sea.on = 0;
            break;
        }
        if ((int32_t)(sea.t + (uint32_t)(sea.x * SR) - (now + HORIZON)) >= 0 || n_pend + 2u > PEND_N)
            break;
        sea_one(&sea);
    }
}

/* a home note: no stage rules of a phrase's note (no first note, no highest note), only its depth: the sketch's hn() */
static void home_note(uint32_t t, int d, float g, float z, float at, float rg, float pan)
{
    raw_t w;
    w.t = t;
    w.v = fm_db2lin(-13.0f * z + g);
    w.q = z;
    w.ring = rg;
    w.at = at;
    w.pan = pan;
    w.p = (int16_t)step_pitch(d);
    add_raw(&w);
    P.notes++;
}
static uint32_t secs(float x) { return (uint32_t)(x * SR); }

/* PAIR came out the loudest module in the full mix (mean 2 dB over TUNE, 4 over WANDER, CLIMB and DEEP: two notes at once, struck steadily, with hardly a gap) and Ashveen heard it: both notes of every pair are this much softer than the sketch has them */
#define PAIR_TRIM_DB 6.0f

/* The six endings (STYLE.md 7, "The last note"; piece.py after `reveal==`). `t0` is where the ending begins (S['t']). Returns when it ends: 28 to 38 s
 * after the last note. The home note is never loud and is hidden until here: every home note of the piece is in this function (and the grains of GRAINS,
 * in the seconds before the first). P.home_at is the moment the first one sounds: the stage lets a home note through after it (surface()). */
static uint32_t do_ending(int e, uint32_t t0, const char **name)
{
    const phrase_t *A = &P.g.ph[PH_A], *C = &P.g.ph[PH_C];
    float st = P.k_step;
    int last = A->d[A->n - 1u], near = (last - 1 < 0 ? 1 - last : last - 1) <= (last - 8 < 0 ? 8 - last : last - 8) ? 1 : 8;
    uint32_t t, end, ee, i;
    *name = END_NAME[e % E_N];
    switch (e) {
    case E_ARRIVAL: {                        /* the closing phrase stops one step short; a breath of 4 s; home, low, then the octave above */
        phrase_t tail;
        tail.n = 4; tail.d[0] = 8; tail.d[1] = 5; tail.d[2] = 9; tail.d[3] = 12;
        ee = tell(C, t0, 0.15f, place(0.5f), st, -2.5f, 1.0f);
        t = ee + secs(4.2f);
        home_note(t, -6, -5.0f, 0.30f, 2.2f, 1.1f, 0.5f);
        home_note(t + secs(0.5f), 1, -5.0f, 0.35f, 2.2f, 1.1f, 0.5f);
        comet_rate(t + secs(3.5f), &tail, 0, 1.1f, 26.0f, 11.0f);
        end = t + secs(38.0f);
        break;
    }
    case E_ANSWER: {                         /* the tune once more, and this time it takes its last step */
        ee = tell(A, t0, 0.14f, place(0.46f), st * 1.1f, -2.0f, 1.0f);
        t = ee + secs(st * 1.9f);
        home_note(t, near, -3.5f, 0.12f, 0.5f, 1.2f, 0.46f);
        home_note(t + secs(7.0f), near - 7, -8.0f, 0.45f, 2.2f, 1.1f, 0.5f);
        end = t + secs(36.0f);
        break;
    }
    case E_FLOOR: {                          /* home is there underneath before anyone announces it; the tune ends on top of it */
        float f = st * 1.35f;
        uint32_t t1 = tell(&P.g.ph[PH_A2], t0, 0.45f, stretch(0.56f), st * 1.2f, -1.5f, 1.0f) + secs(5.5f);   /* its answer first, from further off: home never comes 5 s after the last card */
        ee = tell_x(A, t1, 0.2f, place(0.5f), f, -2.0f, 1.0f, -3.0f, 0.4f);   /* the tune's last note, one step from home, is 3 dB softer and dies quickly */
        t = t1 + secs(A->rh[A->n / 2u] * f + 0.4f);
        home_note(t, -6, -4.5f, 0.30f, 4.2f, 1.5f, 0.5f);
        home_note(t + secs(1.2f), 1, -7.0f, 0.40f, 4.2f, 1.4f, 0.5f);
        hg.t = ee + secs(1.2f);              /* long faint grains on the home note only, like a pedal let go */
        hg.x = 0;
        hg.D = 17.0f;                        /* the sketch has 25 s at 2.4: on the FM-1 it rang too long and too loud (Ashveen, 2026-12-18) */
        hg.k = 1.5f;                         /* 4 dB softer */
        hg.kind = 0;
        hg.R.s = (uint32_t)(r01(&P.G) * 4294967040.0f) | 1u;
        hg.on = 1;
        end = ee + secs(36.0f);
        if ((int32_t)(t + secs(42.0f) - end) > 0)
            end = t + secs(42.0f);
        break;
    }
    case E_AFTERTHOUGHT: {                   /* it sounds finished. It was not: 17 to 19 s with nothing new, then home, high and half way back */
        ee = tell(C, t0, 0.2f, place(0.5f), st, -2.5f, 1.0f);
        comet_on(ee + secs(1.0f), C, 0, 0.8f, 9.0f);
        t = ee + secs(17.0f + runi(&P.R, 0.0f, 2.0f));
        home_note(t, 8, -1.0f, 0.50f, 0.5f, 1.1f, 0.56f);
        home_note(t + secs(5.5f), 1, -6.0f, 0.62f, 0.5f, 1.2f, 0.44f);
        end = t + secs(34.0f);
        break;
    }
    case E_GATHERING: {                      /* the different notes of the tune come back one by one, highest first, and all stay; home completes them */
        phrase_t order;
        int8_t seen[7];
        uint32_t x = t0, k, j, n = 0;
        for (k = 0; k < 7u; k++)
            seen[k] = 99;
        for (i = 0; i < A->n; i++)
            seen[cls(A->d[i])] = A->d[i];    /* the last of each kind of step */
        memset(&order, 0, sizeof order);
        for (k = 0; k < 7u; k++)
            if (seen[k] != 99)
                order.d[n++] = seen[k];
        for (k = 1; k < n; k++)              /* highest first */
            for (j = k; j > 0 && order.d[j - 1u] < order.d[j]; j--) {
                int8_t tmp = order.d[j];
                order.d[j] = order.d[j - 1u];
                order.d[j - 1u] = tmp;
            }
        order.n = (uint8_t)n;
        for (k = 0; k < n; k++) {
            phrase_t one = ph_one(order.d[k]);
            tell(&one, x, 0.22f + 0.04f * (float)k, stretch(0.5f + ((k & 1u) ? -0.16f : 0.16f)), st, -3.0f, 1.5f);
            x += secs(runi(&P.R, 3.1f, 4.2f));
        }
        t = x + secs(1.2f);
        home_note(t, 1, -5.0f, 0.22f, 0.6f, 1.3f, 0.5f);
        home_note(t + secs(0.6f), -6, -6.0f, 0.30f, 2.2f, 1.1f, 0.5f);
        {   /* one gesture of grains, 8 s later: a gather, a smear or a flutter */
            static const uint8_t ONE[3] = {GRAIN_GATHER, GRAIN_SMEAR, GRAIN_FLUTTER};
            piece_rng_t R;
            R.s = (uint32_t)(r01(&P.G) * 4294967040.0f) | 1u;
            GEST[ONE[rpick(&P.G, 3)]](&R, t + secs(8.0f), step_pitch(8), 0.8f, 0.5f, 0.35f);
        }
        end = t + secs(34.0f);
        break;
    }
    case E_GRAINS: {                         /* the grains tell the tune, find the home note by themselves, far and sparse, then nearer and closer; then the notes */
        piece_rng_t R;
        float x;
        gline_start(A, t0 + secs(1.0f), 1.1f, 0.5f, 0.2f, st * 1.1f, 0, 8.0f, GEST_ALL);
        ee = gline_end(A, t0 + secs(1.0f), st * 1.1f);
        t = ee + secs(11.5f);
        R.s = (uint32_t)(r01(&P.G) * 4294967040.0f) | 1u;
        for (x = -7.5f; x < 1.0f;) {         /* the only place in the piece where grains may sound the home note before the sound does */
            float u = (x + 7.5f) / 8.5f;
            static const float SPD[3] = {0.5f, 1.0f, 1.0f};
            int p = step_pitch(r01(&R) < 0.7f ? 8 : 1);
            float off = runi(&R, 0.1f, 0.5f), dur = runi(&R, 0.5f, 1.1f), sp = SPD[rpick(&R, 3)], pn = runi(&R, 0.15f, 0.85f), p2 = runi(&R, 0.3f, 0.7f);
            gr(t, x, p, off, dur, sp, 0.10f + 0.34f * spow(u, 1.5f), pn, p2, 0.6f - 0.35f * u, 0);
            x += 0.75f - 0.45f * u;
        }
        home_note(t, 1, -4.0f, 0.20f, 1.2f, 1.3f, 0.5f);
        home_note(t + secs(0.5f), -6, -6.0f, 0.32f, 2.2f, 1.1f, 0.5f);
        hg.t = t;                            /* then the grains stay on home, rarer and rarer, for 27 s */
        hg.x = 1.3f;
        hg.D = 27.0f;
        hg.gp = 0.5f;
        hg.kind = 1;
        hg.R.s = (uint32_t)(r01(&P.G) * 4294967040.0f) | 1u;
        hg.on = 1;
        end = t + secs(36.0f);
        break;
    }
    case E_LAST: {                           /* the tune, then its second half alone, then its last note alone, about 7 s apart; the last goes home */
        uint32_t n = A->n, x = t0, k, f, j;
        static const float LZ[2] = {0.16f, 0.30f};
        for (k = 0; k < 2u; k++) {
            uint32_t m = k == 0 ? n : (n / 2u < 2u ? 2u : n / 2u);
            phrase_t w;
            f = n - m;
            memset(&w, 0, sizeof w);
            for (j = 0; j < m; j++) {
                w.d[j] = A->d[f + j];
                w.rh[j] = A->rh[f + j] - A->rh[f];
            }
            w.n = (uint8_t)m;
            ee = tell(&w, x, LZ[k], stretch(0.5f + (k == 0 ? -0.06f : 0.06f)), st * (k == 0 ? 1.1f : 1.25f), -2.5f, 1.0f);
            x = ee + secs(7.2f);
        }
        {
            phrase_t one = ph_one((int8_t)last);
            tell(&one, x, 0.16f, stretch(0.5f), st, -3.0f, 1.3f);
        }
        t = x + secs(5.2f);
        home_note(t, near, -4.0f, 0.20f, 0.9f, 1.4f, 0.5f);
        home_note(t + secs(6.5f), near - 7, -8.0f, 0.45f, 2.2f, 1.1f, 0.5f);
        {   /* one gesture of grains, 11 s after home */
            piece_rng_t R;
            R.s = (uint32_t)(r01(&P.G) * 4294967040.0f) | 1u;
            GEST[GRAIN_SMEAR](&R, t + secs(11.0f), step_pitch(near + 7) < 60 ? step_pitch(near + 7) : step_pitch(near), 0.8f, 0.5f, 0.35f);
        }
        end = t + secs(32.0f);
        break;
    }
    default: {                               /* MEETING: the tune and the counter-motif; then one voice comes down, the other climbs, in turn, slower and slower, to the middle */
        int up[3], dn[3], nu = 0, nd = 0, d, j;
        uint32_t x, e1, e2;
        float gp = 2.1f;
        e1 = tell(A, t0, 0.14f, stretch(0.36f), st, -3.0f, 1.0f);
        e2 = P.g.ph[PH_CT].n ? tell(&P.g.ph[PH_CT], t0, 0.18f, stretch(0.68f), st, -2.5f, 1.0f) : t0;
        x = ((int32_t)(e2 - e1) > 0 ? e2 : e1) + secs(4.5f);
        for (d = 2; d < 8 && nu < 3; d++)    /* the three steps of the palette just above home, taken from the top down */
            if (in_pal(pal_(), d))
                up[nu++] = d;
        for (d = -5; d < 1; d++)             /* the three just below it, from the bottom up: the last three in the palette */
            if (in_pal(pal_(), d)) {
                if (nd == 3)
                    for (j = 0; j < 2; j++)
                        dn[j] = dn[j + 1];
                else
                    nd++;
                dn[nd - 1] = d;
            }
        for (j = 0; j < 3; j++) {
            float w = 0.20f - 0.055f * (float)j;
            int iu = nu ? nu - 1 - (j - 3 + nu < 0 ? 0 : j - 3 + nu) : 0, id = nd ? (j - 3 + nd < 0 ? 0 : j - 3 + nd) : 0;
            phrase_t pu = ph_one(nu ? (int8_t)up[iu] : 5), pd = ph_one(nd ? (int8_t)dn[id] : -2);
            tell(&pu, x, 0.20f, stretch(0.5f - w), st, -4.0f, 1.0f);
            tell(&pd, x + secs(gp * 0.5f), 0.22f, stretch(0.5f + w), st, -4.0f, 1.0f);
            x += secs(gp);
            gp += 0.45f;
        }
        t = x + secs(1.1f);
        home_note(t, 1, -7.0f, 0.20f, 0.9f, 1.3f, 0.46f);
        home_note(t + secs(0.22f), 1, -7.0f, 0.22f, 0.9f, 1.3f, 0.54f);
        home_note(t + secs(2.4f), -6, -8.0f, 0.36f, 2.2f, 1.2f, 0.5f);
        comet_rate(t + secs(4.0f), A, 0, 1.0f, 24.0f, 9.0f);
        end = t + secs(36.0f);
        break;
    }
    }
    P.home_at = t;
    P.have_home = 1;
    return end;
}

/* one step: returns when it ends */
static uint32_t do_step(const step_t *s, uint32_t t0, const char **name)
{
    const phrase_t *a = &P.g.ph[s->ph];
    float st = P.k_step;
    float pn = (s->kind == K_GRAINS || s->kind == K_DOUBLE || s->kind == K_PAIR || s->kind == K_NONE || s->kind >= K_TIDE) ? s->pan : place(s->pan);   /* the grain lines keep the sketch's places, the double's copies, the pairs and the last four modules are set below */
    *name = PH_NAME[s->ph];
    switch (s->kind) {
    case K_WANDER: {                         /* a phrase with one small change; the second, then answered by grains from the other side, the others by a tail */
        phrase_t v, nr;
        uint32_t e;
        if (a->n > 3)
            *name = piece_vary(a, &v, &P.R);
        else
            v = *a;
        piece_narrow(&v, pal_(), &nr);
        e = tell(&nr, t0, s->z, pn, st, 0, 1.0f);
        if (s->k == 1) {
            uint32_t g0 = e + (uint32_t)(3.5f * SR);
            gline_start(&nr, g0, 0.85f, 1.0f - s->pan, 0.35f, st * 0.9f, 0, 11.0f, GEST_ALL);
            return gline_end(&nr, g0, st * 0.9f);
        }
        comet_on(e + (uint32_t)(1.5f * SR), &nr, 0, 0.9f, 9.0f);
        return e;
    }
    case K_CT_ALONE: {
        phrase_t c = *a;
        uint32_t i;
        if (!c.n)
            return t0;
        for (i = c.n; i-- > 0;)
            c.rh[i] -= a->rh[0];
        *name = "counter-motif";
        return tell(&c, t0, s->z, pn, st, s->g, 1.0f);
    }
    case K_TOGETHER: {
        uint32_t e1 = tell(a, t0, s->z, pn, st, s->g, 1.0f), e2 = t0;
        if (P.g.ph[PH_CT].n)
            e2 = tell(&P.g.ph[PH_CT], t0, s->z2, stretch(0.66f), st, -1.5f, 1.0f);
        *name = "A with counter-motif";
        return (int32_t)(e2 - e1) > 0 ? e2 : e1;
    }
    case K_DOUBLE: {
        static const int8_t DOUBLE_N[4] = {PH_E, PH_B, PH_A, PH_H};
        int n = other_phrase(DOUBLE_N, 4);
        float l = P.lag;
        uint32_t lag = (uint32_t)(l * SR), e1, e2, e;
        static const char *const DN[PH_COUNT] = {"double A", "", "double B", "", "", "double E", "", "double H", "", ""};
        P.lag = l + 2.4f > 8.5f ? 8.5f : l + 2.4f;
        *name = DN[n];
        e1 = tell(&P.g.ph[n], t0, 0.22f, place(0.36f), st, 0, 1.0f);
        tell(&P.g.ph[n], t0 + lag, 0.75f, stretch(0.70f), st * 1.06f, 0, 1.0f);
        e2 = tell(&P.g.ph[n], t0 + 2u * lag, 0.93f, stretch(0.50f), st * 1.12f, 0, 1.0f);
        e = (int32_t)(e2 - e1) > 0 ? e2 : e1;
        comet_on(e + (uint32_t)(1.0f * SR), &P.g.ph[n], 0, 0.9f, 8.0f);
        return e;
    }
    case K_GRAINS: {                         /* a phrase told by grains alone: line(), the sketch's GRAINS */
        uint32_t g0 = t0 + (uint32_t)(s->lead * SR);
        if (a->n < 1)
            return t0;
        gline_start(a, g0, s->g, s->pan, s->z, st * 1.1f, 0, s->tail, s->kinds);
        *name = "grains";
        return gline_end(a, g0, st * 1.1f);
    }
    case K_BROKEN: {                         /* the notes stop half way and grains finish it, the first one a gather */
        phrase_t head, rest;
        if (a->n < 2)
            return t0;
        uint32_t c = (uint32_t)a->n / 2u + (rpick(&P.G, 3) == 2u ? (uint32_t)-1 : 0u), i;
        if (c < 1u)
            c = 1u;
        if (c >= a->n)
            c = a->n > 1 ? a->n - 1u : 1u;
        head = *a;
        head.n = (uint8_t)c;
        rest.n = (uint8_t)(a->n - c);
        for (i = 0; i < rest.n; i++) {
            rest.d[i] = a->d[c + i];
            rest.rh[i] = a->rh[c + i] - a->rh[c];
        }
        *name = "broken, then grains";
        tell(&head, t0, s->z, pn, st, 0, 1.0f);
        if (rest.n)
            gline_start(&rest, t0 + (uint32_t)(a->rh[c] * st * SR), s->g, 0.55f, 0.2f, st, 1u + GRAIN_GATHER, s->tail, GEST_ALL);
        return t0 + (uint32_t)(a->rh[a->n - 1u] * st * SR);
    }
    case K_SEED: {                           /* the first notes of the tune, then more, then all; a tail after each */
        phrase_t pre = *a;
        uint32_t e;
        pre.n = (uint8_t)(s->d1 < a->n ? s->d1 : a->n);
        e = tell(&pre, t0, s->z, pn, st, s->g, 1.0f);
        comet_on(e + (uint32_t)(1.5f * SR), &pre, 0, 0.8f, s->tail);
        *name = "A, the first notes";
        return e;
    }
    case K_MIST:
    case K_STILL: {                          /* a drop (one low note), then a few high sparks */
        phrase_t d, sp;
        uint32_t t1 = t0 + (uint32_t)(s->lead * SR);
        d = ph_one(s->d1);
        sp = ph_many(s->sp, s->nsp);
        tell(&d, t1, s->z, pn, st, -2.0f, 1.0f);
        if (s->kind == K_MIST)
            comet_on(t0 + (uint32_t)(2.0f * SR), &sp, 0, 1.1f, 9.0f);
        else
            comet_on(t0 + (uint32_t)(8.0f * SR), &sp, 0, 1.0f, 19.0f);
        *name = s->kind == K_MIST ? "drop" : "one drop";
        return t1;
    }
    case K_DEEP: {                           /* a drop; 7 s later the tune an octave down, very slow (or the phrase D) */
        phrase_t d, w = *a;
        uint32_t t1 = t0 + (uint32_t)(7.0f * SR), e, i;
        if (s->ph == PH_A) {                 /* an octave below the tune as it was first made: a tune already put down for the piece stays where it is */
            for (i = 0; i < w.n && !P.low; i++)
                w.d[i] = (int8_t)(w.d[i] - 7);
            *name = "tune, octave down";
        } else {
            *name = "D, the low walk";
        }
        if (s->nsp) {
            d = ph_one(s->d1);
            tell(&d, t0, 0.2f, stretch(0.5f), st, -3.0f, 1.0f);
        }
        e = tell(&w, t1, s->z, pn, st * (s->ph == PH_A ? 1.9f : 1.6f), s->g, 1.0f);
        return e + (uint32_t)(4.0f * SR);
    }
    case K_CLIMB1: {                         /* the rising phrase, and 3 s after it grains on its last three notes */
        phrase_t l3;
        uint32_t e = tell(a, t0, s->z, pn, st * 1.1f, 0, 1.0f), i, n3 = a->n < 3u ? a->n : 3u;
        static const float RH3[3] = {0.0f, 1.4f, 2.9f};
        memset(&l3, 0, sizeof l3);
        for (i = 0; i < n3; i++) {
            l3.d[i] = a->d[a->n - n3 + i];
            l3.rh[i] = RH3[i];
        }
        l3.n = (uint8_t)n3;
        gline_start(&l3, e + (uint32_t)(3.0f * SR), 0.9f, 0.6f, 0.3f, st, 0, 12.0f, GEST_ALL);
        *name = "N, then grains";
        return e + (uint32_t)(6.0f * SR);
    }
    case K_CLIMB2: {                         /* again, the second half an octave higher; a long tail on the last three notes as they first were */
        phrase_t up = *a, l3;
        uint32_t e, i, n3 = a->n < 3u ? a->n : 3u;
        for (i = a->n / 2u; i < a->n; i++)
            up.d[i] = (int8_t)(up.d[i] + 7);
        e = tell(&up, t0, s->z, pn, st * 1.1f, s->g, 1.0f);
        memset(&l3, 0, sizeof l3);
        for (i = 0; i < n3; i++)
            l3.d[i] = a->d[a->n - n3 + i];
        l3.n = (uint8_t)n3;
        comet_on(e + (uint32_t)(2.0f * SR), &l3, 0, 1.1f, 16.0f);
        *name = "N, higher";
        return e + (uint32_t)(3.0f * SR);
    }
    case K_STR_ONE: {                        /* a held-back note alone and close, a tail on it; 10.5 s later the start of the tune, from far */
        phrase_t h = ph_one(s->d1), pair = ph_one(s->d1), ans = *a;
        uint32_t t1 = t0 + (uint32_t)(10.5f * SR);
        pair.d[1] = s->d1;
        pair.n = 2;
        tell(&h, t0, 0.05f, pn, st, 0, 1.3f);
        comet_on(t0 + (uint32_t)(3.0f * SR), &pair, 0, 1.1f, 9.0f);
        ans.n = a->n < 2u ? a->n : 2u;
        *name = "held-back note";
        return tell(&ans, t1, 0.8f, stretch(0.68f), st, 1.0f, 1.0f);
    }
    case K_STR_ALL: {                        /* the held-back notes together: one after the other, far apart in time, all left to ring */
        phrase_t h;
        uint32_t i;
        memset(&h, 0, sizeof h);
        for (i = 0; i < P.nstrg; i++) {
            h.d[i] = P.strg[i];
            h.rh[i] = 2.4f * (float)i;
        }
        h.n = P.nstrg;
        tell(&h, t0, 0.1f, pn, st, 0, 1.0f);
        P.open_pend = 1;                     /* from the next step decided, the later phrases may use them */
        *name = "held-back notes";
        return t0 + (uint32_t)(2.4f * (float)P.nstrg * st * SR);
    }
    case K_STR_TAKE: {                       /* the tune, its last note one of the held-back ones (the nearest to it) */
        phrase_t w = *a, hh = ph_many(P.strg, P.nstrg);
        int last = w.d[w.n - 1u] + (P.low ? 7 : 0), best = P.strg[0], i;
        uint32_t e;
        for (i = 1; i < P.nstrg; i++) {
            int da = P.strg[i] - last, db = best - last;
            if ((da < 0 ? -da : da) < (db < 0 ? -db : db))
                best = P.strg[i];
        }
        w.d[w.n - 1u] = (int8_t)(best - (P.low ? 7 : 0));
        e = tell(&w, t0, s->z, pn, st, s->g, 1.0f);
        comet_on(e + (uint32_t)(2.0f * SR), &hh, 0, 1.0f, 12.0f);
        *name = "tune takes one in";
        return e;
    }
    case K_PAIR: {                           /* each note of the tune with a note under it, struck together (the second a hair late), slowly */
        uint32_t i, t = t0;
        for (i = 0; i < a->n; i++) {
            uint32_t j = s->k ? a->n - 1u - i : i;
            int d = a->d[j], u = 0, x;
            phrase_t one = ph_one((int8_t)d), two;
            float g = -3.0f - PAIR_TRIM_DB - (i == 0 ? 1.0f : 0.0f);
            static const int8_t NARROW[4] = {2, 3, 4, 5}, WIDE[4] = {5, 4, 3, 2};
            for (x = 0; x < 4 && !u; x++) {
                int c = d - (s->wide ? WIDE[x] : NARROW[x]);
                if (in_pal(pal_(), c) && !is_home(c))
                    u = c;
            }
            two = ph_one((int8_t)(u ? u : d - 7));
            tell(&one, t, s->z, stretch(s->pan - 0.14f), st, g, 1.0f);
            tell(&two, t + (uint32_t)(runi(&P.M, 0.04f, 0.14f) * SR), s->z, stretch(s->pan + 0.14f), st, g - 1.0f, 1.0f);
            t += (uint32_t)(st * runi(&P.M, 2.1f, 2.9f) * SR);
        }
        P.pan_last = 0.5f;                   /* the pair stands in the middle: the next phrase is placed against that */
        P.have_pan = 1;
        *name = s->k ? "A backwards, in pairs" : "A in pairs";
        return t;
    }
    case K_TIDE: {                           /* 14 strikes of two low notes, 2.75 s apart (up to 7 % either way): near at first, far in the middle, near again; the tune from 13 s */
        phrase_t one;
        uint32_t t = t0, i;
        for (i = 0; i < 14u; i++) {
            float z = 0.75f - 0.55f * fm_sinf(FM_PI * (float)i / 13.0f), sw = runi(&P.M, 0.93f, 1.07f);
            one = ph_one(i & 1u ? s->sp[0] : s->d1);
            tell(&one, t, z, stretch(0.42f + 0.16f * (float)(i & 1u)), st, -4.5f, 0.45f);
            t += (uint32_t)(2.75f * sw * SR);
        }
        if (s->ph == PH_A)
            tell(a, t0 + (uint32_t)(13.0f * SR), 0.55f, place(0.6f), st * 1.2f, 0, 1.0f);
        else
            tell(a, t0 + (uint32_t)(13.0f * SR), 0.35f, place(0.5f), st, -2.0f, 1.0f);
        *name = s->ph == PH_A ? "low notes, the tune over them" : "low notes, the high arc";
        return t;
    }
    case K_SHOAL: {                          /* one of the six phrases; the last step ends when the last phrase does */
        uint32_t e = tell(a, t0, s->z, place(s->pan), st * runi(&P.M, 0.85f, 1.1f), s->g, 1.0f);
        if (s->k == 0 || (int32_t)(e - P.shoal_e) > 0)
            P.shoal_e = e;
        if (s->k == 3)                       /* grains tell the E phrase from 14 s into the module (3 x 4.2 s = 12.6 s, give or take) */
            gline_start(&P.g.ph[PH_E], t0 + (uint32_t)(1.4f * SR), 0.6f, 0.5f, 0.5f, st, 0, 14.0f, GEST_ALL);
        return s->k == 5 ? P.shoal_e : e;
    }
    case K_HAZE: {                           /* the cloud, and from 15 s the first three notes of the tune (or a whole phrase) inside it */
        phrase_t f = *a;
        uint32_t i;
        cloud.t = t0;
        cloud.x = 0;
        cloud.D = 34.0f;
        cloud.n = s->nsp;
        for (i = 0; i < 3u; i++)
            cloud.ch[i] = s->sp[i];
        cloud.R.s = (uint32_t)(r01(&P.G) * 4294967040.0f) | 1u;
        cloud.on = 1;
        if (s->ph == PH_A && f.n > 3u)
            f.n = 3;
        tell(&f, t0 + (uint32_t)(15.0f * SR), 0.35f, place(0.5f), st, 0, 1.0f);
        *name = s->ph == PH_A ? "cloud, a fragment" : "cloud, a phrase";
        return t0 + (uint32_t)(37.0f * SR);
    }
    case K_RAIN: {                           /* 20 to 26 s of drops, then one comet on the tune an octave up */
        float D = runi(&P.M, 20.0f, 26.0f);
        phrase_t h = *a;
        uint32_t i;
        rain.t = t0;
        rain.x = 0;
        rain.i = 0;
        rain.D = D;
        rain.R.s = (uint32_t)(r01(&P.M) * 4294967040.0f) | 1u;
        rain.on = 1;
        for (i = 0; i < h.n; i++)
            if (h.d[i] < 6)
                h.d[i] = (int8_t)(h.d[i] + 7);
        comet_on(t0 + (uint32_t)((D - 2.0f) * SR), &h, 0, 1.1f, 15.0f);
        *name = "rain";
        return t0 + (uint32_t)((D + 6.0f) * SR);
    }
    case K_EROSION: {                        /* the tune, a note fewer each time; a lost note leaves a hole, its time passes in silence. No grains at all */
        static const char *const EN[6] = {"all notes", "one gone", "two gone", "three gone", "four gone", "one left"};
        uint32_t i, k = s->k, n = a->n, times = n < 6u ? n : 6u, ng, e;
        float z = 0.12f + 0.07f * (float)k, ep = 0.5f + ((k & 1u) ? 0.10f : -0.08f);
        uint8_t is_gone[PHRASE_MAX];
        ng = (uint32_t)fm_floorf((float)k * (float)(n - 1u) / (float)(times - 1u) + 0.5f);
        if (ng > n - 1u)
            ng = n - 1u;
        memset(is_gone, 0, sizeof is_gone);
        for (i = 0; i < ng; i++)
            is_gone[P.ero[i]] = 1;
        for (i = 0; i < n; i++)
            if (!is_gone[i]) {
                phrase_t one = ph_one(a->d[i]);
                tell(&one, t0 + (uint32_t)(a->rh[i] * st * SR), z + 0.02f * (float)i, stretch(ep), st, -2.0f, 1.0f + 0.06f * (float)k);
            }
        e = t0 + (uint32_t)(a->rh[n - 1u] * st * SR);
        if (k + 1u == times)
            e += (uint32_t)(2.0f * SR);
        P.pan_last = stretch(ep);            /* the next phrase is placed against where this one stood */
        P.have_pan = 1;
        *name = EN[k % 6u];
        return e;
    }
    case K_CROWD: {                          /* the crowd (fed a note at a time), then the tune alone, close, after 2.4 s */
        float D = 40.0f;
        crowd.t = t0;
        crowd.x = 0;
        crowd.i = 0;
        crowd.D = D;
        crowd.last = -99;
        crowd.R.s = (uint32_t)(r01(&P.M) * 4294967040.0f) | 1u;
        crowd.on = 1;
        *name = "a crowd, then the tune";
        return tell(a, t0 + (uint32_t)((D + 2.4f) * SR), 0.12f, 0.5f, st * 1.05f, -2.0f, 1.0f);
    }
    case K_CANOPY: {                         /* a wide chord, one soft note after another, all staying, with a hole where home would be; then the tune's start, high */
        int c[26], nc = 0, best[6], nb = 0, bd = 0, tries, d, j;
        uint32_t t = t0, e, i;
        phrase_t hi;
        for (d = -9; d <= 16; d++) {
            int q = step_pitch(d);
            if (in_pal(pal_(), d) && !is_home(d) && q >= 40 && q <= 74)
                c[nc++] = d;
        }
        if (!nc)
            return t0;
        for (tries = 0; tries < 60; tries++) {   /* wide apart below, closer above, no two notes a semitone apart in any octave: the best of 60 tries */
            int x[6], nx = 0, lo[26], nlo = 0, gap, dist = 0;
            uint8_t seen = 0;
            for (j = 0; j < nc; j++)
                if (step_pitch(c[j]) <= 48)
                    lo[nlo++] = c[j];
            x[nx++] = nlo ? lo[rpick(&P.M, (uint32_t)nlo)] : c[0];
            for (gap = 0; gap < 5; gap++) {
                static const int8_t GAP[5] = {7, 5, 4, 3, 3};
                int q[26], nq = 0, last = step_pitch(x[nx - 1]);
                for (j = 0; j < nc; j++) {
                    int df = step_pitch(c[j]) - last, m, ok = 1, y;
                    if (df < GAP[gap] || df > GAP[gap] + 6)
                        continue;
                    for (y = 0; y < nx; y++) {
                        m = (((step_pitch(c[j]) - step_pitch(x[y])) % 12) + 12) % 12;
                        if (m == 1 || m == 11)
                            ok = 0;
                    }
                    if (ok)
                        q[nq++] = c[j];
                }
                if (!nq)
                    break;
                x[nx++] = q[rpick(&P.M, nq < 2 ? (uint32_t)nq : 2u)];
            }
            for (j = 0; j < nx; j++)
                seen |= (uint8_t)(1u << cls(x[j]));
            for (j = 0; j < 7; j++)
                dist += (seen >> j) & 1;
            if (nx > nb || (nx == nb && dist > bd)) {
                nb = nx;
                bd = dist;
                memcpy(best, x, sizeof x);
            }
        }
        for (i = 0; i < (uint32_t)nb; i++) {     /* from the bottom up, the second time from the top down: each note a little softer than the one before, the highest and lowest softer still */
            int dd = best[s->d1 ? (uint32_t)nb - 1u - i : i], q = step_pitch(dd);
            float fi = (float)i, z = s->d1 ? 0.16f + 0.03f * fi : 0.30f - 0.025f * fi;
            float g = -3.5f - 0.35f * (q < 55 ? (float)(55 - q) : 0) - 0.35f * (q > 62 ? (float)(q - 62) : 0) - 0.8f * fi, jit = rgauss(&P.R, 0.05f);
            raw_t w;
            w.t = t + (jit > 0 ? (uint32_t)(jit * SR) : 0u);
            w.v = fm_db2lin(-13.0f * z + g);
            w.q = z;
            w.ring = RING_SOFT;
            w.at = 0.12f + 0.02f * (q < 56 ? (float)(56 - q) : 0);
            w.pan = 0.5f + (0.06f + 0.05f * fi) * ((i & 1u) ? -1.0f : 1.0f);
            w.p = (int16_t)q;
            add_raw(&w);
            P.notes++;
            t += (uint32_t)(runi(&P.M, 2.9f, 3.7f) * (1.0f - 0.05f * fi) * SR);
        }
        hi = *a;
        hi.n = (uint8_t)((a->n + 1u) / 2u < 2u ? 2u : (a->n + 1u) / 2u);
        for (i = 0; i < hi.n; i++)
            if (step_pitch(hi.d[i]) + 12 <= 79)
                hi.d[i] = (int8_t)(hi.d[i] + 7);
        e = tell(&hi, t + (uint32_t)(2.5f * SR), 0.42f, place(0.46f), st * 1.15f, -3.0f, 1.0f);
        *name = s->d1 ? "a chord from the top down" : "a chord climbing";
        return (int32_t)(e + (uint32_t)(6.0f * SR) - (t + (uint32_t)(14.0f * SR))) > 0 ? e + (uint32_t)(6.0f * SR) : t + (uint32_t)(14.0f * SR);
    }
    case K_DUO: {                            /* the counter-motif starts 0.9 s after the other voice, in its own place */
        phrase_t c = P.g.ph[PH_CT];
        uint32_t e1, e2, i;
        float o0 = c.rh[0];
        for (i = 0; i < c.n; i++)
            c.rh[i] = c.rh[i] - o0 + 0.9f;
        e1 = tell(a, t0, s->z, place(s->pan), st, -2.0f, 1.0f);
        e2 = tell(&c, t0, s->z2, stretch(s->k ? 0.7f : 0.62f), st, -1.5f, 1.0f);
        if ((int32_t)(e2 - e1) > 0)
            e1 = e2;
        comet_on(e1 + (uint32_t)(1.0f * SR), &P.g.ph[PH_CT], 0, 0.9f, 8.0f);
        *name = s->k ? "A, counter-motif behind" : "high arc, counter-motif in front";
        return e1;
    }
    case K_SEA: {
        static const char *const SN[5] = {"low notes rocking", "the tune over them", "the high arc, in grains", "B, far off", "the answer, close"};
        uint32_t e = t0;
        *name = SN[s->k % 5u];
        switch (s->k) {
        case 0:                              /* the rocking: 104 s, noted as it comes */
            sea.t = t0;
            sea.x = 0;
            sea.i = 0;
            sea.D = 104.0f;
            sea.ch[0] = s->d1;
            sea.ch[1] = s->sp[0];
            sea.R.s = (uint32_t)(r01(&P.M) * 4294967040.0f) | 1u;
            sea.on = 1;
            P.sea_end = t0 + secs(104.0f + 1.45f);
            break;
        case 1:
            tell(a, t0, 0.5f, place(0.62f), st * 1.15f, -0.5f, 1.0f);
            break;
        case 2:
            gline_start(&P.g.ph[PH_E], t0, 1.1f, 0.35f, 0.3f, st * 1.1f, 0, 10.0f, GEST_ALL);
            break;
        case 3:
            tell(&P.g.ph[PH_B], t0, 0.62f, place(0.4f), st * 1.1f, 0, 1.0f);
            break;
        default:
            tell(&P.g.ph[PH_A2], t0, 0.2f, place(0.58f), st * 1.05f, -2.0f, 1.0f);
            e = P.sea_end;
            break;
        }
        return e;
    }
    case K_QUESTION: {                       /* the notes stop before the end; the grains finish it, beginning with a gather. Once nobody answers */
        phrase_t rest;
        uint32_t c = (uint32_t)s->d1, i, e, g0;
        phrase_t head = *a;
        float pq = s->pan;
        if (a->n < 2u)
            return t0;
        head.n = (uint8_t)c;
        tell(&head, t0, s->z, place(pq), st, -1.5f, 1.0f);
        e = t0 + (uint32_t)(a->rh[c] * st * SR);
        *name = s->k == 1 ? "broken off, unanswered" : "broken off, grains finish";
        if (s->k == 1)
            return e;
        memset(&rest, 0, sizeof rest);
        rest.n = (uint8_t)(a->n - c);
        for (i = 0; i < rest.n; i++) {
            rest.d[i] = a->d[c + i];
            rest.rh[i] = a->rh[c + i] - a->rh[c];
        }
        g0 = e + (uint32_t)(0.4f * (float)s->k * SR);
        gline_start(&rest, g0, 1.15f, 1.0f - pq, 0.25f, st * 1.05f, 1u + GRAIN_GATHER, 9.0f, GEST_ALL);
        return gline_end(&rest, g0, st * 1.05f);
    }
    case K_QEND: {                           /* the other way round: the grains begin, the notes finish */
        phrase_t head = *a, rest;
        uint32_t c = a->n / 2u, i, tn;
        if (a->n < 2u)
            return t0;
        if (c < 1u)
            c = 1;
        head.n = (uint8_t)c;
        memset(&rest, 0, sizeof rest);
        rest.n = (uint8_t)(a->n - c);
        for (i = 0; i < rest.n; i++) {
            rest.d[i] = a->d[c + i];
            rest.rh[i] = a->rh[c + i] - a->rh[c];
        }
        gline_start(&head, t0, 1.15f, 0.6f, 0.25f, st * 1.05f, 1u + GRAIN_GATHER, 5.0f, GEST_ALL);
        tn = t0 + (uint32_t)(a->rh[c] * st * 1.05f * SR) + (uint32_t)(0.6f * SR);
        *name = "the grains ask, the notes answer";
        return tell(&rest, tn, 0.14f, place(0.44f), st, -2.0f, 1.0f);
    }
    case K_END:
        return do_ending(s->d1, t0, name);
    case K_NONE:
        *name = "nothing to play";
        return t0;
    default:
        return tell(a, t0, s->z, pn, st, s->g, 1.0f);
    }
}

/* the module that follows: the one asked for alone, or the six in turn (until the form exists) */
static uint8_t pick_module(void)
{
    if (P.koan_on) {                         /* the beginning, the card between, home: once */
        uint32_t i = P.si++;
        if (i >= P.ns)
            i = P.ns - 1u;
        P.part = (uint8_t)(i < P.n_open ? 0 : i + 1u < P.ns ? 1 : 2);
        return P.script[i];
    }
    if (P.only > M_N) {                      /* an item of the list after the modules: an ending, over and over */
        P.visit[M_HOME] = 0;
        P.round_new = 1;                     /* (home_at is forgotten when this round's first step is decided: the last home notes have sounded by then) */
        P.forced_end = ITEMS[P.only - M_N - 1u].end;
        return (uint8_t)M_HOME;
    }
    return P.only ? (uint8_t)(P.only - 1u) : (uint8_t)(P.order++ % M_N);
}
static void module_next(void) { P.mod = pick_module(); }

/* ---- what the temporary test screen shows (milestone 5b, part 1; milestone 6 replaces it): the last few steps decided, each with the moment
 * its first note really sounds (the piece decides a step as the one before ends, but its notes sound only after the silence), and, for the
 * step decided last, what to put back if it is cancelled because MODULE was turned during that silence */
typedef struct { uint8_t mod, visit, k, n, part; uint32_t t_first; char name[24]; } vstep_t;
#define VQ_N 4u
static vstep_t vq[VQ_N];
static uint32_t vq_n;
static struct {
    uint8_t ok, mod;
    uint32_t sub, order, modules, phrases, t_decide, t0;
    uint32_t visit[sizeof P.visit / sizeof P.visit[0]];
    float extra_s, rest_pre, m_prev;
} wsnap;

static void view_name(const step_t *s, const char *name, char *b)
{
    const char *l = PH_NAME[s->ph], *w = "";
    uint32_t i = 0;
    switch (s->kind) {
    case K_WANDER: w = name != l ? name : ""; break;
    case K_GRAINS: w = "grains"; break;
    case K_BROKEN: w = "broken"; break;
    case K_CT_ALONE: l = "counter-motif"; break;
    case K_TOGETHER: l = "A with counter-motif"; break;
    case K_DOUBLE: l = name; break;
    default:
        if (s->kind >= K_SEED)
            l = name;
        break;
    }
    for (; *l && i < 22u; l++)
        b[i++] = *l;
    if (*w && i < 21u) {
        b[i++] = ' ';
        for (; *w && i < 23u; w++)
            b[i++] = *w;
    }
    b[i] = 0;
}

void piece_start(const piece_cfg_t *c, uint32_t now)
{
    float k_step = P.k_step, k_rest = P.k_rest;
    static const float scale[4] = {0.75f, 1.0f, 1.0f, 1.25f};
    uint32_t i;
    P.sound = c->sound < SND_N ? c->sound : 0;
    P.mode = c->mode & 3u;
    P.root = c->root % 12u;
    P.R.s = c->seed ? c->seed : 1u;
    P.F.s = c->seed * 7919u + 13u;
    if (!P.F.s)
        P.F.s = 1u;
    P.G.s = c->seed * 40503u + 7u;
    if (!P.G.s)
        P.G.s = 1u;
    P.M.s = c->seed * 69069u + 1u;
    if (!P.M.s)
        P.M.s = 1u;
    for (i = 0; i < 8; i++) { r01(&P.R); r01(&P.F); r01(&P.G); r01(&P.M); }      /* warm up: a small seed starts the generator too gently */
    P.rest_scale = 1.3f * scale[(uint32_t)(r01(&P.F) * 4.0f) & 3u];
    P.src = c->src;
    if (c->src == TUNE_KEYS && c->keys && c->keys->n >= 3) {
        uint8_t root = P.root;
        tune_keys(&P.tn, &root, c->keys, P.mode);
        P.root = root;
    } else if (c->src == TUNE_FIRST) {
        tune_first(&P.tn);
    } else if (c->src == TUNE_DICE_OLD) {
        tune_dice_old(&P.tn, &P.R);
    } else {
        tune_dice(&P.tn, &P.R);
    }
    piece_grow(&P.tn, P.mode, P.root, &P.F, &P.g);
    P.low = 0;
    if (c->src == TUNE_DICE && rpick(&P.R, 3) == 0) {       /* one DICE tune in three starts an octave lower, if its lowest note is not below E2 */
        static const uint8_t TUNE_PH[3] = {PH_A, PH_A2, PH_C};
        int k, j, ok = 1;
        for (k = 0; k < 3; k++)
            for (j = 0; j < P.g.ph[TUNE_PH[k]].n; j++)
                ok &= step_pitch(P.g.ph[TUNE_PH[k]].d[j] - 7) >= LOW_FLOOR;
        if (ok) {                                           /* only the tune and its two cousins go down; B, D, E ... keep the places they were written for */
            for (k = 0; k < 3; k++)
                for (j = 0; j < P.g.ph[TUNE_PH[k]].n; j++)
                    P.g.ph[TUNE_PH[k]].d[j] = (int8_t)(P.g.ph[TUNE_PH[k]].d[j] - 7);
            P.low = 1;
        }
    }
    P.sub = 0;
    P.order = 0;
    P.sw = 0;
    vq_n = 0;
    wsnap.ok = 0;
    P.modules = 0;
    P.pl = (uint8_t)rpick(&P.M, 6);
    for (i = 0; i < sizeof P.visit / sizeof P.visit[0]; i++)
        P.visit[i] = 0;
    P.si = 0;
    P.forced_end = -1;
    P.last_end = -1;
    P.end = E_ARRIVAL;
    P.have_home = P.round_new = 0;
    sea.on = 0;
    crowd.on = 0;
    P.open = P.open_pend = 0;
    P.nmist = P.nstrg = 0;
    P.koan_on = koan.on;
    P.ended = 0;
    P.part = 0;
    if (koan.on) {                           /* the script: the beginning's modules, the card, home; the way home and the ending are the listener's */
        const opening_t *o = &OPENINGS[koan.o % OPENING_N];
        uint32_t j;
        P.ns = 0;
        for (j = 0; j < o->n; j++)
            P.script[P.ns++] = o->mods[j];
        P.n_open = P.ns;
        if (koan.m % MIDDLE_N)
            P.script[P.ns++] = MIDDLES[koan.m % MIDDLE_N - 1u];
        P.script[P.ns++] = M_HOME;
        P.forced_end = (int8_t)(koan.e % E_N);
    }
    module_next();
    P.rest_pre = -1.0f;
    P.m_prev = 0;
    P.extra_s = 0;
    P.phrases = P.notes = 0;
    P.have_last = 0;
    P.have_pan = 0;
    P.lag = 1.6f;
    P.use_n = 0;
    for (i = 0; i < PH_COUNT; i++)
        P.used[i] = -1;
    n_rings = 0;
    n_pend = 0;
    P.grains = 0;
    grains_clear();
    synth_grains_prepare(P.sound, P.mode, P.root);   /* the seven recordings, cut from this sound: a moment's work, here and not in the audio. A sound changed during the piece waits for the next PLAY */
    P.t_decide = now;
    P.k_step = k_step;
    P.k_rest = k_rest;
    flush();                                 /* notes left from a piece before are dropped, not played into this one */
    P.on = 1;
}

void piece_stop(void)
{
    P.on = 0;
    sea.on = 0;
    n_pend = 0;
    flush();
    grains_clear();
}

int piece_playing(void) { return P.on; }
void piece_set_sound(uint32_t s) { if (s < SND_N) P.sound = (uint8_t)s; }
void piece_knobs(float step, float rest)
{
    P.k_step = step < 0.7f ? 0.7f : step > 2.2f ? 2.2f : step;
    P.k_rest = rest < 2.0f ? 2.0f : rest > 25.0f ? 25.0f : rest;
}

static void open_palette(void)
{
    static const uint8_t K[5] = {PH_B, PH_D, PH_E, PH_H, PH_N};
    phrase_t T[PH_COUNT];
    uint32_t i;
    P.open_pend = 0;
    P.open = 1;
    grow_raw(&P.tn, T);
    for (i = 0; i < 5; i++)
        piece_narrow(&T[K[i]], pal_(), &P.g.ph[K[i]]);
}

/* MODULE was turned while a step waits out its silence and none of its notes has gone to the audio yet: the step is taken back (its notes, its grains
 * and its tails) and the new module is decided at once, about 2 s on. What already rings is left to ring. */
static void undo_wait(uint32_t now)
{
    uint32_t i, k;
    for (k = 0; k < n_pend && (int32_t)(pend[k].t - wsnap.t0) < 0; k++)
        ;
    n_pend = k;
    for (i = 0; i < GLINE_N; i++)
        if (glines[i].on && (int32_t)(glines[i].t0 - wsnap.t0) >= 0)
            glines[i].on = 0;
    for (i = 0; i < COMET_N; i++)
        if (comets[i].on && (int32_t)(comets[i].t - wsnap.t0) >= 0)
            comets[i].on = 0;
    if (cloud.on && (int32_t)(cloud.t - wsnap.t0) >= 0)
        cloud.on = 0;
    if (rain.on && (int32_t)(rain.t - wsnap.t0) >= 0)
        rain.on = 0;
    if (crowd.on && (int32_t)(crowd.t - wsnap.t0) >= 0)
        crowd.on = 0;
    if (hg.on && (int32_t)(hg.t - wsnap.t0) >= 0)
        hg.on = 0;
    if (sea.on && (int32_t)(sea.t - wsnap.t0) >= 0)
        sea.on = 0;
    if (vq_n)
        vq_n--;
    P.mod = wsnap.mod;
    P.sub = wsnap.sub;
    P.order = wsnap.order;
    P.modules = wsnap.modules;
    P.phrases = wsnap.phrases;
    P.extra_s = wsnap.extra_s;
    P.rest_pre = wsnap.rest_pre;
    P.m_prev = wsnap.m_prev;
    for (i = 0; i < sizeof wsnap.visit / sizeof wsnap.visit[0]; i++)
        P.visit[i] = wsnap.visit[i];
    P.t_decide = now;
    P.open_pend = 0;
    wsnap.ok = 0;
}

void piece_run(uint32_t now)
{
    uint32_t guard = 0;
    if (P.on && P.sw && wsnap.ok && (int32_t)(wsnap.t0 - HORIZON - now) > 0)
        undo_wait(now);
    while (P.on && !P.ended && (int32_t)(now - P.t_decide) >= 0 && guard++ < 4u) {
        step_t s;
        uint32_t t0, tend, n, i, first;
        const char *name;
        int swgap = 0;
        if (P.open_pend)
            open_palette();                  /* STRANGER's held-back notes have been heard: the later phrases may use them */
        wsnap.ok = 1;                         /* what to put back if this step is taken back */
        wsnap.mod = P.mod; wsnap.sub = P.sub; wsnap.order = P.order; wsnap.modules = P.modules; wsnap.phrases = P.phrases;
        wsnap.extra_s = P.extra_s; wsnap.rest_pre = P.rest_pre; wsnap.m_prev = P.m_prev; wsnap.t_decide = P.t_decide;
        for (i = 0; i < sizeof wsnap.visit / sizeof wsnap.visit[0]; i++)
            wsnap.visit[i] = P.visit[i];
        if (P.sw) {                          /* MODULE was turned: the new one begins after a short gap, the old one is not finished */
            P.sw = 0;
            P.mod = pick_module();
            P.sub = 0;
            P.extra_s = 0;
            P.rest_pre = -1.0f;
            swgap = P.phrases > 0;
        }
        if (P.round_new && P.sub == 0) {
            P.round_new = 0;
            P.have_home = 0;
        }
        if (P.sub == 0) {
            P.mlog[P.modules & 63u] = P.mod;
            P.modules++;
        }
        n = module_step(&s);
        if (P.phrases == 0) {
            t0 = now + (uint32_t)(1.5f * SR);
        } else {                             /* the silence is drawn now, so REST acts at once on the next one */
            float rest = swgap ? 2.0f : P.rest_pre >= 0 ? P.rest_pre : P.k_rest * P.rest_scale * P.m_prev * runi(&P.R, 0.8f, 1.25f);
            t0 = P.t_decide + (uint32_t)((rest + P.extra_s) * SR);
        }
        P.rest_pre = -1.0f;
        P.extra_s = 0;
        tend = do_step(&s, t0, &name);
        wsnap.t0 = t0;
        first = t0 + (uint32_t)(s.lead * SR);
        if (vq_n == VQ_N) {
            for (i = 1; i < VQ_N; i++)
                vq[i - 1] = vq[i];
            vq_n--;
        }
        vq[vq_n].mod = P.mod; vq[vq_n].visit = (uint8_t)(P.visit[P.mod] + 1u); vq[vq_n].k = (uint8_t)P.sub; vq[vq_n].n = (uint8_t)n;
        vq[vq_n].t_first = first;
        vq[vq_n].part = P.part;
        view_name(&s, name, vq[vq_n].name);
        vq_n++;
        P.t_decide = tend;
        P.m_prev = s.m;
        if (s.gap > 0) {                     /* the next step starts a set time after this one did: it is decided 4 s before that, with those 4 s as its silence */
            uint32_t nxt = t0 + (uint32_t)(s.gap * SR), ahead = nxt - (uint32_t)(4.0f * SR);
            P.t_decide = ahead;
            P.rest_pre = 4.0f;
        }
        P.names[P.phrases & 63u] = name;
        P.phrases++;
        if (P.sub + 1u >= n) {               /* the module's last step */
            if (P.mod == M_TUNE || P.mod == M_COUNTER) {   /* a tail that starts a few seconds before the next phrase: the silence is drawn now */
                float lead = P.mod == M_TUNE ? 3.0f : 5.0f, r = P.k_rest * P.rest_scale * s.m * runi(&P.R, 0.8f, 1.25f);
                P.rest_pre = r;
                comet_on(tend + (uint32_t)((r > lead ? r - lead : 0) * SR), &P.g.ph[PH_A], P.mod == M_COUNTER ? &P.g.ph[PH_CT] : 0,
                         P.mod == M_TUNE ? 1.0f : 0.9f, P.mod == M_TUNE ? 11.0f : 10.0f);
            }
            if (P.mod == M_TUNE)
                P.extra_s = 5.0f;            /* the sketch: a breath after a whole telling */
            P.visit[P.mod]++;
            P.sub = 0;
            if (P.koan_on && P.mod == M_HOME)
                P.ended = 1;                 /* the ending's tail is the end of the piece */
            else
                module_next();
        } else {
            P.sub++;
        }
    }
    if (P.on && P.ended && (int32_t)(now - P.t_decide) >= 0)
        piece_stop();                        /* the tail has sounded: nothing is left to decide, and PLAY begins a new piece */
    if (P.on) {
        grains_feed(now);
        rain_feed(now);
        crowd_feed(now);
        sea_feed(now);
        release(now);
        grain_release(now);
    }
}

void piece_only(uint32_t m)
{
    uint8_t o = (uint8_t)(m > M_N + ITEM_N ? 0 : m);
    koan.on = 0;                             /* (the tests' own list, and ALL, are not a koan) */
    if (o != P.only) {
        if (P.on)
            P.sw = 1;                        /* the change is made at the next gap, not when the module ends */
        P.si = 0;
    }
    P.only = o;
}
void piece_koan(uint32_t opening, uint32_t middle, uint32_t ending)
{
    koan.on = 1;
    koan.o = (uint8_t)(opening % OPENING_N);
    koan.m = (uint8_t)(middle % MIDDLE_N);
    koan.e = (uint8_t)(ending % E_N);
    P.only = 0;
}
uint32_t piece_opening_count(void) { return OPENING_N; }
uint32_t piece_middle_count(void) { return MIDDLE_N; }
uint32_t piece_ending_count(void) { return E_N; }
const char *piece_opening_name(uint32_t i) { return OPENINGS[i % OPENING_N].name; }
const char *piece_middle_name(uint32_t i) { return i % MIDDLE_N ? MOD_NAME[MIDDLES[i % MIDDLE_N - 1u]] : "NONE"; }
uint32_t piece_module_count(void) { return M_N; }
uint32_t piece_only_count(void) { return M_N + ITEM_N; }
const char *piece_module_title(uint32_t m) { return MOD_NAME[m % M_N]; }

int piece_view(uint32_t now, piece_view_t *v)
{
    uint32_t i, w = vq_n, c = vq_n;
    const vstep_t *e;
    if (!P.on || !vq_n)
        return 0;
    for (i = 0; i < vq_n; i++)
        if ((int32_t)(vq[i].t_first - now) > 0) {
            w = i;
            break;
        }
    if (w == vq_n)                           /* no step waits: the last one is sounding */
        c = vq_n - 1u;
    e = &vq[w < vq_n ? w : c];
    v->mod = e->mod;
    v->visit = e->visit;
    v->k = e->k;
    v->n = e->n;
    v->part = e->part;
    v->sounding = w == vq_n;
    v->name = e->name;
    return 1;
}
const char *piece_only_name(uint32_t m)
{
    return m && m <= M_N ? MOD_NAME[m - 1u] : m > M_N && m <= M_N + ITEM_N ? ITEMS[m - M_N - 1u].name : "ALL";
}
uint32_t piece_modules(void) { return P.modules; }
const char *piece_module_name(uint32_t i) { return MOD_NAME[P.mlog[i & 63u] % M_TOTAL]; }
int piece_ending(void) { return P.end; }
const char *piece_ending_name(int e) { return END_NAME[(uint32_t)e % E_N]; }
uint32_t piece_home_at(void) { return P.have_home ? P.home_at : 0; }
uint32_t piece_phrases(void) { return P.phrases; }
uint32_t piece_notes(void) { return P.notes; }
const char *piece_phrase_name(uint32_t i) { return P.names[i & 63u] ? P.names[i & 63u] : ""; }
