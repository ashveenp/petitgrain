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
    for (i = 0; i < 7; i++)
        if ((pal >> i) & 1u)
            g->tune |= (uint16_t)(1u << ((root + MODE[mode & 3u][i ? i - 1 : 6]) % 12u));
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
    uint16_t tune;                           /* the pitch classes the tune uses (its palette), for BRONZE */
    tune_t tn;
    grown_t g;
    uint32_t t_decide;                       /* when the last step ends: then the silence is drawn and the next step decided */
    uint32_t step_i;                         /* where in the cycle of steps */
    float m_prev, extra_s;                   /* the last step's share of the silence; extra rest after a whole telling */
    float rest_scale;                        /* the piece's own: 1.3 * (0.75, 1, 1 or 1.25), as the sketch */
    float k_step, k_rest;
    piece_rng_t R, F;
    uint32_t last_at;                        /* when the last note struck, for "a note after a silence" */
    uint8_t have_last;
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
    if (room < 0.12f * v * v * w)
        room = 0.12f * v * v * w;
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
static uint32_t tell(const phrase_t *ph, uint32_t t0, float z, float pan, float step, float g_db, float ring)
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
             (ph->d[i] == maxd ? 1.0f : 0) - (i == 0 ? 2.0f : 0) + g_db;
        w.t = t0 + (uint32_t)((dt > 0 ? dt : 0) * SR);
        w.ring = (i == n - 1u ? 1.0f : 0.55f) * ring;
        w.v = fm_db2lin(db);
        w.q = q;
        w.pan = pan;
        w.p = (int16_t)p;
        add_raw(&w);
        P.notes++;
    }
    return t0 + (uint32_t)(ph->rh[n - 1] * step * SR);
}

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
    if (P.sound != SND_BLOOM) {              /* dress(): the dark sounds arrive quickly, and later and softer after a silence */
        int quick = synth_quick(P.sound);
        int after_silence = !P.have_last || (float)(t - P.last_at) * (1.0f / SR) > 3.5f;
        at = quick ? 0.022f + 0.06f * w->q : 0.14f + 0.12f * w->q;
        if (after_silence) {
            v *= fm_db2lin(quick ? -2.5f : -1.5f);
            at += quick ? 0.03f : 0.16f;
        }
    }
    P.last_at = t;
    P.have_last = 1;
    e.at = t;
    e.note = (int16_t)p;
    e.sound = P.sound;
    e.tune = P.tune;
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

/* ---------------------------------------------------------------- the steps. Until the form exists (milestone 5), PLAY goes round this list:
 * the sketch's TUNE module (three tellings), and then, as scaffolding to be heard, a visit to each of the other phrases, the counter-motif
 * and the far double, in the places the sketch gives them */
enum { K_TELL, K_VARY, K_CT_ALONE, K_TOGETHER, K_DOUBLE };
typedef struct { uint8_t kind, ph; float z, pan, g, m; uint8_t last; } step_t;   /* m: how much of the silence follows; last: the end of a telling */
static const step_t STEPS[] = {
    {K_TELL, PH_A, .12f, .46f, -2.5f, .6f, 0}, {K_TELL, PH_A2, .28f, .54f, -2.5f, .6f, 0}, {K_TELL, PH_A, .5f, .62f, -2.5f, .6f, 0},
    {K_TELL, PH_C, .2f, .46f, -2.5f, .6f, 1}, {K_TELL, PH_A, .85f, .65f, 1.5f, .8f, 0}, {K_TELL, PH_A, .12f, .46f, -2.5f, .7f, 1},
    {K_TELL, PH_A2, .3f, .56f, -2.0f, .6f, 0}, {K_TELL, PH_C, .15f, .46f, -2.5f, .7f, 1},
    /* scaffolding: each phrase once, with one small change, in the sketch's WANDER places */
    {K_VARY, PH_B, .08f, .45f, 0, .6f, 0}, {K_VARY, PH_D, .55f, .68f, 0, .6f, 0}, {K_VARY, PH_E, .28f, .36f, 0, .6f, 0},
    {K_VARY, PH_F, .82f, .50f, 0, .6f, 0}, {K_VARY, PH_H, .15f, .58f, 0, .6f, 0}, {K_TELL, PH_N, .45f, .30f, 0, .6f, 0},
    /* the counter-motif alone twice, then with the tune (the sketch's COUNTER module) */
    {K_CT_ALONE, PH_CT, .2f, .62f, -1.0f, .6f, 0}, {K_CT_ALONE, PH_CT, .5f, .66f, 0, .6f, 0}, {K_TOGETHER, PH_A, .15f, .38f, -2.5f, .8f, 0},
    /* the far double, two phrases (the sketch's DOUBLE module) */
    {K_DOUBLE, PH_E, 0, 0, 0, .8f, 0}, {K_DOUBLE, PH_B, 0, 0, 0, .8f, 1},
};
#define STEPS_N (sizeof STEPS / sizeof STEPS[0])

static int other_phrase(void)                /* the least recently used of E B A H, a dice roll between equals (piece.py other()) */
{
    static const int8_t NAMES[4] = {PH_E, PH_B, PH_A, PH_H};
    int8_t o[4], i, j, best = 0;
    for (i = 0; i < 4; i++)
        o[i] = NAMES[i];
    for (i = 3; i > 0; i--) {                /* a shuffle */
        int8_t tmp;
        j = (int8_t)rpick(&P.F, (uint32_t)i + 1u);
        tmp = o[i];
        o[i] = o[j];
        o[j] = tmp;
    }
    for (i = 1; i < 4; i++)
        if (P.used[o[i]] < P.used[o[best]])
            best = i;
    P.used[o[best]] = P.use_n++;
    return o[best];
}

/* one step: returns when it ends */
static uint32_t do_step(const step_t *s, uint32_t t0, const char **name)
{
    const phrase_t *a = &P.g.ph[s->ph];
    float st = P.k_step;
    *name = PH_NAME[s->ph];
    switch (s->kind) {
    case K_VARY: {
        phrase_t v, nr;
        if (a->n > 3)
            *name = piece_vary(a, &v, &P.R);
        else
            v = *a;
        piece_narrow(&v, P.g.pal, &nr);
        return tell(&nr, t0, s->z, s->pan, st, s->g, 1.0f);
    }
    case K_CT_ALONE: {
        phrase_t c = *a;
        uint32_t i;
        if (!c.n)
            return t0;
        for (i = c.n; i-- > 0;)
            c.rh[i] -= a->rh[0];
        *name = "counter-motif";
        return tell(&c, t0, s->z, s->pan, st, s->g, 1.0f);
    }
    case K_TOGETHER: {
        uint32_t e1 = tell(a, t0, s->z, s->pan, st, s->g, 1.0f), e2 = t0;
        if (P.g.ph[PH_CT].n)
            e2 = tell(&P.g.ph[PH_CT], t0, 0.2f, 0.66f, st, -1.5f, 1.0f);
        *name = "A with counter-motif";
        return (int32_t)(e2 - e1) > 0 ? e2 : e1;
    }
    case K_DOUBLE: {
        int n = other_phrase();
        float l = P.lag;
        uint32_t lag = (uint32_t)(l * SR), e1, e2;
        static const char *const DN[PH_COUNT] = {"double A", "", "double B", "", "", "double E", "", "double H", "", ""};
        P.lag = l + 2.4f > 8.5f ? 8.5f : l + 2.4f;
        *name = DN[n];
        e1 = tell(&P.g.ph[n], t0, 0.22f, 0.36f, st, 0, 1.0f);
        tell(&P.g.ph[n], t0 + lag, 0.75f, 0.70f, st * 1.06f, 0, 1.0f);
        e2 = tell(&P.g.ph[n], t0 + 2u * lag, 0.93f, 0.50f, st * 1.12f, 0, 1.0f);
        return (int32_t)(e2 - e1) > 0 ? e2 : e1;
    }
    default:
        return tell(a, t0, s->z, s->pan, st, s->g, 1.0f);
    }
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
    for (i = 0; i < 8; i++) { r01(&P.R); r01(&P.F); }      /* warm up: a small seed starts the generator too gently */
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
    P.tune = P.g.tune;
    P.step_i = 0;
    P.m_prev = 0;
    P.extra_s = 0;
    P.phrases = P.notes = 0;
    P.have_last = 0;
    P.lag = 1.6f;
    P.use_n = 0;
    for (i = 0; i < PH_COUNT; i++)
        P.used[i] = -1;
    n_rings = 0;
    n_pend = 0;
    P.t_decide = now;
    P.k_step = k_step;
    P.k_rest = k_rest;
    flush();                                 /* notes left from a piece before are dropped, not played into this one */
    P.on = 1;
}

void piece_stop(void)
{
    P.on = 0;
    n_pend = 0;
    flush();
}

int piece_playing(void) { return P.on; }
void piece_set_sound(uint32_t s) { if (s < SND_N) P.sound = (uint8_t)s; }
void piece_knobs(float step, float rest)
{
    P.k_step = step < 0.7f ? 0.7f : step > 2.2f ? 2.2f : step;
    P.k_rest = rest < 2.0f ? 2.0f : rest > 25.0f ? 25.0f : rest;
}

void piece_run(uint32_t now)
{
    uint32_t guard = 0;
    while (P.on && (int32_t)(now - P.t_decide) >= 0 && guard++ < 4u) {
        const step_t *s = &STEPS[P.step_i];
        uint32_t t0;
        const char *name;
        if (P.phrases == 0) {
            t0 = now + (uint32_t)(1.5f * SR);
        } else {                             /* the silence is drawn now, so REST acts at once on the next one */
            float rest = P.k_rest * P.rest_scale * P.m_prev * runi(&P.R, 0.8f, 1.25f) + P.extra_s;
            t0 = P.t_decide + (uint32_t)(rest * SR);
        }
        P.extra_s = 0;
        P.t_decide = do_step(s, t0, &name);
        P.m_prev = s->m;
        P.names[P.phrases & 63u] = name;
        P.phrases++;
        if (s->last)
            P.extra_s = 5.0f;                /* the sketch: a breath after a whole telling */
        P.step_i = (P.step_i + 1u) % STEPS_N;
    }
    if (P.on)
        release(now);
}

uint32_t piece_phrases(void) { return P.phrases; }
uint32_t piece_notes(void) { return P.notes; }
const char *piece_phrase_name(uint32_t i) { return P.names[i & 63u] ? P.names[i & 63u] : ""; }
