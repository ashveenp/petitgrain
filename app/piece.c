/* SPDX-License-Identifier: GPL-3.0-only
 * PETITGRAIN: the piece. Ported in behaviour from reference/piece.py (the desktop sketch): notes(), the TUNE module's
 * three tellings, surface() (the pond has a level), the room's favourite pitches, and dress() (arrival for dark sounds).
 *
 * Milestone 2: the FIRST tune and the three phrases the tune's telling needs (A, A2, C), told over and over from
 * different places, with silence between. The general machinery (DICE, KEYS, the rest of the phrases, the form) is milestones 3 and 5.
 *
 * Two random generators, one for the form, one for the notes (the sound's own dice are in synth.c). The same tune, seed
 * and settings give the same piece. */
#include <stdint.h>
#include "fastmath.h"
#include "synth.h"
#include "piece.h"
#include "piece_cal.h"

#define SR 44100.0f

/* ---------------------------------------------------------------- dice */
typedef struct { uint32_t s; } rng_t;
static float r01(rng_t *r)                   /* 0 .. 1 */
{
    r->s ^= r->s << 13;
    r->s ^= r->s >> 17;
    r->s ^= r->s << 5;
    return (float)(r->s >> 8) * (1.0f / 16777216.0f);
}
static float runi(rng_t *r, float a, float b) { return a + (b - a) * r01(r); }
static float rgauss(rng_t *r, float sd)      /* about normal: three dice added */
{
    return (r01(r) + r01(r) + r01(r) - 1.5f) * 2.0f * sd;
}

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

/* ---------------------------------------------------------------- the tune, in steps of the mode */
static const int8_t MODE[4][7] = {{0, 2, 3, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}};
static int fdiv(int a, int b) { int q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
static int cls(int d) { int m = d % 7; return m < 0 ? m + 7 : m; }
static int is_home(int d) { return cls(d) == 1; }          /* step 1 is the root: never played before the end */

typedef struct { int8_t d[8]; float rh[8]; uint8_t n; } phrase_t;
enum { PH_A, PH_A2, PH_C, PH_N };
static const char *const PH_NAME[PH_N] = {"A", "A2", "C"};

static struct {
    uint8_t on, sound, mode, root;
    uint16_t tune;                           /* the pitch classes the tune uses (its palette), for BRONZE */
    phrase_t ph[PH_N];
    uint32_t t_decide;                       /* when the last phrase ends: then the silence is drawn and the next phrase decided */
    uint32_t step_i;                         /* where in the cycle of tellings */
    float m_prev, extra_s;                   /* the last phrase's share of the silence; extra rest after a whole telling */
    float rest_scale;                        /* the piece's own: 1.3 * (0.75, 1, 1 or 1.25), as the sketch */
    float k_step, k_rest;
    rng_t R, F;
    uint32_t last_at;                        /* when the last note struck, for "a note after a silence" */
    uint8_t have_last;
    uint32_t phrases, notes;
    uint8_t names[64];
} P = {.k_step = 1.45f, .k_rest = 12.0f};

static int step_pitch(int d)
{
    return 48 + P.root + 12 * fdiv(d - 1, 7) + MODE[P.mode & 3u][((d - 1) % 7 + 7) % 7];
}

/* what the tune uses, and the phrases that follow from it (piece.py palette() and grow2()) */
static void build_phrases(void)
{
    static const int8_t A[5] = {5, 7, 6, 4, 5};
    static const float RH[5] = {0, 1.7f, 2.5f, 3.3f, 5.3f};
    uint8_t pal = 0, i, n = 5;
    int e;
    static const int8_t borrow[6] = {2, -2, 4, 1, -1, 3};
    phrase_t *a = &P.ph[PH_A], *a2 = &P.ph[PH_A2], *c = &P.ph[PH_C];
    for (i = 0; i < n; i++) {
        a->d[i] = A[i];
        a->rh[i] = RH[i];
        pal |= (uint8_t)(1u << cls(A[i]));
    }
    a->n = n;
    for (i = 0; i < 6; i++) {                /* one or two notes are not a colour: borrow the nearest */
        uint8_t cnt = 0, k;
        for (k = 0; k < 7; k++)
            cnt += (pal >> k) & 1u;
        if (cnt < 3 && !is_home(A[0] + borrow[i]))
            pal |= (uint8_t)(1u << cls(A[0] + borrow[i]));
    }
    P.tune = 0;                              /* the palette's pitch classes: what BRONZE's overtones are made of (never a held-back step) */
    for (i = 0; i < 7; i++)
        if ((pal >> i) & 1u)
            P.tune |= (uint16_t)(1u << ((P.root + MODE[P.mode & 3u][i ? i - 1 : 6]) % 12u));
    *a2 = *a;                                /* A2: another ending, the next note of the palette below */
    e = A[n - 1] - 1;
    while (!((pal >> cls(e)) & 1u) || is_home(e))
        e--;
    a2->d[n - 1] = (int8_t)e;
    *c = *a;                                 /* C: broken off, A without its last note, the fourth one late */
    c->n = (uint8_t)(n - 1);
    c->rh[n - 2] = RH[n - 2] + 0.9f;
}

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

/* piece.py notes(), then surface(), the room's favourites, and dress() for the dark sounds */
static uint32_t tell(const phrase_t *ph, uint32_t t0, float z, float pan, float step, float g_db, float ring)
{
    uint8_t i, n = ph->n;
    int maxd = ph->d[0];
    for (i = 1; i < n; i++)
        if (ph->d[i] > maxd)
            maxd = ph->d[i];
    for (i = 0; i < n; i++) {
        float q = z + 0.03f * (float)i, gap, at, db, v;
        int p = step_pitch(ph->d[i]);
        uint32_t t;
        float dt = ph->rh[i] * step + rgauss(&P.R, 0.02f);
        pev_t e;
        if (q < 0)
            q = 0;
        if (q > 0.97f)
            q = 0.97f;
        gap = i ? (ph->rh[i] - ph->rh[i - 1]) * step : 9.0f;
        at = (i == 0 ? 1.25f : 0.50f + 0.16f * (gap - 1.0f > 0 ? gap - 1.0f : 0)) + 0.2f * q;
        db = -13.0f * q - (p > 59 ? (float)(p - 59) * 0.3f : 0) - (p < 50 ? (float)(50 - p) * 0.22f : 0) +
             (ph->d[i] == maxd ? 1.0f : 0) - (i == 0 ? 2.0f : 0) + g_db;
        t = t0 + (uint32_t)((dt > 0 ? dt : 0) * SR);
        e.ring = (i == n - 1u ? 1.0f : 0.55f) * ring;
        v = fm_db2lin(db);
        v = surface(t, p, v, q, e.ring);
        {
            int ci = p - 33;                 /* the room's favourite pitches */
            if (ci < 0)
                ci = 0;
            if (ci > 47)
                ci = 47;
            v *= fm_db2lin(-0.1f * (float)PIECE_CAL[P.sound][ci]);
        }
        if (P.sound != SND_BLOOM) {          /* dress(): the dark sounds arrive quickly, and later and softer after a silence */
            int pond = synth_quick(P.sound);
            int after_silence = !P.have_last || (float)(t - P.last_at) * (1.0f / SR) > 3.5f;
            at = pond ? 0.022f + 0.06f * q : 0.14f + 0.12f * q;
            if (after_silence) {
                v *= fm_db2lin(pond ? -2.5f : -1.5f);
                at += pond ? 0.03f : 0.16f;
            }
        }
        P.last_at = t;
        P.have_last = 1;
        e.at = t;
        e.note = (int16_t)p;
        e.sound = P.sound;
        e.tune = P.tune;
        e.vel = v;
        e.depth = q;
        e.pan = pan;
        e.arrive = at;
        push(&e);
        P.notes++;
    }
    return t0 + (uint32_t)(ph->rh[n - 1] * step * SR);
}

/* ---------------------------------------------------------------- the telling: the sketch's TUNE module, three ways in turn */
typedef struct { uint8_t ph; float z, pan, g, m; uint8_t last; } tell_t;   /* m: how much of the silence follows; last: the end of a telling */
static const tell_t TELLING[] = {
    {PH_A, .12f, .46f, -2.5f, .6f, 0}, {PH_A2, .28f, .54f, -2.5f, .6f, 0}, {PH_A, .5f, .62f, -2.5f, .6f, 0}, {PH_C, .2f, .46f, -2.5f, .6f, 1},
    {PH_A, .85f, .65f, 1.5f, .8f, 0},  {PH_A, .12f, .46f, -2.5f, .7f, 1},
    {PH_A2, .3f, .56f, -2.0f, .6f, 0}, {PH_C, .15f, .46f, -2.5f, .7f, 1},
};
#define TELLING_N (sizeof TELLING / sizeof TELLING[0])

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
    build_phrases();
    P.step_i = 0;
    P.m_prev = 0;
    P.extra_s = 0;
    P.phrases = P.notes = 0;
    P.have_last = 0;
    n_rings = 0;
    P.t_decide = now;
    P.k_step = k_step;
    P.k_rest = k_rest;
    flush();                                 /* notes left from a piece before are dropped, not played into this one */
    P.on = 1;
}

void piece_stop(void)
{
    P.on = 0;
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
        const tell_t *s = &TELLING[P.step_i];
        uint32_t t0;
        if (P.phrases == 0) {
            t0 = now + (uint32_t)(1.5f * SR);
        } else {                             /* the silence is drawn now, so REST acts at once on the next one */
            float rest = P.k_rest * P.rest_scale * P.m_prev * runi(&P.R, 0.8f, 1.25f) + P.extra_s;
            t0 = P.t_decide + (uint32_t)(rest * SR);
        }
        P.extra_s = 0;
        P.t_decide = tell(&P.ph[s->ph], t0, s->z, s->pan, P.k_step, s->g, 1.0f);
        P.m_prev = s->m;
        P.names[P.phrases & 63u] = s->ph;
        P.phrases++;
        if (s->last)
            P.extra_s = 5.0f;                /* the sketch: a breath after a whole telling */
        P.step_i = (P.step_i + 1u) % TELLING_N;
    }
}

uint32_t piece_phrases(void) { return P.phrases; }
uint32_t piece_notes(void) { return P.notes; }
const char *piece_phrase_name(uint32_t i) { return PH_NAME[P.names[i & 63u] % PH_N]; }
