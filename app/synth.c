/* SPDX-License-Identifier: GPL-3.0-only
 * PETITGRAIN: the sound. Ported in behaviour from reference/synth.c (the desktop sketch), not line by line.
 *
 * A note is up to 16 added sine waves. What makes one sound differ from another is a row of the table SOUNDS below:
 * a new sound is a new row, never a new branch. The echo and the room come after the notes.
 *
 * Everything that changes slowly (arrival, ring, ripple) is worked out once every CI = 32 samples, and the gains
 * glide in a straight line between those moments. Only the sine waves themselves are worked out for every sample.
 * Single-precision floats only (the chip has no double-precision unit). Time is counted in whole numbers: a
 * 32-bit phase for each sine wave, and no clock that can lose its exactness after six minutes.
 *
 * Memory (STYLE.md 10, SPEC.md "Budgets"): the big buffers are declared here at their full planned size from
 * milestone 1, so the build refuses at once if the plan does not fit. */
#include <stdint.h>
#include "plat.h"
#include "fastmath.h"
#include "synth.h"
#include "grain.h"

#define SR 44100.0f
#define CI 32u                               /* samples between two moments of slow work */
#define TAB_BITS 9
#define TAB_N (1u << TAB_BITS)
#define DROP_BELOW 3e-5f                     /* a sine wave this quiet (-90 dBFS, about the floor of the room's own memory) is dropped; was 1e-6 (-120 dB): try by ear */

/* ================================================================== memory ==== */
/* The pool (big buffers). The bare template uses 73,816 B of its 344,064 B (the screen's canvas is 69 KB of that). */
#define GRAIN_N 7u                           /* one recording for each step of the mode */
#define GRAIN_LEN 22050u                     /* 2 s at a quarter of the rate (11,025 Hz), 8 bits, mu-law */
#define ECHO_N 73868u                        /* 6.7 s at a quarter of the rate, 8 bits, mu-law */

/* Host references (tests/synth_check.c): SYN_FLOAT_ROOM and SYN_FLOAT_ECHO keep the room or the echo in floats, to measure
 * what the small memory costs. The firmware has neither. */
#ifndef ROOM_SCALE
#define ROOM_SCALE 32768.0f                  /* the room's memory holds -1 .. +1 in 16 bits (see rm_put): measured on whole sketch pieces, +-0.5 clipped on a loud passage */
#endif
#if defined(SYN_REF) || defined(SYN_FLOAT_ROOM)
typedef float rm_t;
#define RM_PUT(x) (x)
#define RM_GET(x) (x)
#else
typedef int16_t rm_t;
/* A value too small to count is cut to zero, never rounded up, so nothing hums on in the tail. */
static uint32_t room_clips;                  /* times a value did not fit: it should stay 0 in a real piece */
static inline int16_t rm_put(float x)
{
    x *= ROOM_SCALE;
    if (x > 32767.0f) {
        x = 32767.0f;
        room_clips++;
    }
    if (x < -32767.0f) {
        x = -32767.0f;
        room_clips++;
    }
    return (int16_t)x;                       /* toward zero */
}
#define RM_PUT(x) rm_put(x)
#define RM_GET(x) ((float)(x) * (1.0f / ROOM_SCALE))
#endif
#if defined(SYN_REF) || defined(SYN_FLOAT_ROOM)
#define ROOM_CLIPS 0u
#else
#define ROOM_CLIPS room_clips
#endif
#if defined(SYN_REF) || defined(SYN_FLOAT_ECHO)
typedef float eb_t;
#define ECHO_FLOAT 1
#else
typedef int8_t eb_t;
#endif

static int8_t grain_rec[GRAIN_N][GRAIN_LEN] PLAT_POOL __attribute__((used));   /* mu-law, filled by synth_grains_prepare() */
static eb_t echo_mem[ECHO_N] PLAT_POOL;

/* the room: eight delay lines (a feedback network) after four all-pass diffusers. Not all of it fits in the pool once
 * the recordings and the echo are in (the build also wants 8 KB of the pool left over), so the three longest lines are in
 * the pool and the rest in ordinary memory. */
static rm_t ln0[1931] __attribute__((aligned(4)));
static rm_t ln1[2473] __attribute__((aligned(4)));
static rm_t ln2[3109] __attribute__((aligned(4)));
static rm_t ln3[3557] __attribute__((aligned(4)));
static rm_t ln4[4159] __attribute__((aligned(4)));
static rm_t ln5[4673] PLAT_POOL __attribute__((aligned(4)));
static rm_t ln6[5237] PLAT_POOL __attribute__((aligned(4)));
static rm_t ln7[5851] PLAT_POOL __attribute__((aligned(4)));
static rm_t ap0[229], ap1[379], ap2[661], ap3[1033];

#define NLINE 8u
static rm_t *const LN[NLINE] = {ln0, ln1, ln2, ln3, ln4, ln5, ln6, ln7};
static const uint16_t LN_N[NLINE] = {1931, 2473, 3109, 3557, 4159, 4673, 5237, 5851};
static rm_t *const AP[4] = {ap0, ap1, ap2, ap3};
static const uint16_t AP_N[4] = {229, 379, 661, 1033};

uint32_t synth_room_clips(void) { return ROOM_CLIPS; }
uint32_t synth_grain_bytes(void) { return sizeof grain_rec; }
uint32_t synth_pool_bytes(void)
{
    return (uint32_t)(sizeof grain_rec + sizeof echo_mem + sizeof ln5 + sizeof ln6 + sizeof ln7);
}

/* ================================================================== the sounds ==== */
/* One row for each sound. The values are the sketch's (reference/synth.c, STYLE.md 4). */
typedef struct {
    const char *name;
    uint8_t kmax;                  /* highest harmonic */
    float fmax;                    /* highest frequency, Hz */
    uint8_t mode_only;             /* keep only the harmonics that are notes of the mode */
    const float *fixed;            /* strengths of harmonics 1, 2, 3 ... (0 = none), or 0: a power law with a tilt */
    float tone_lo, tone_hi;        /* arrival of the tone, seconds, for depth 0 and depth 1 (a note is only given the depth) */
    float harm_a0, harm_a1;        /* arrival of harmonic k > 1: a0 + a1 * k seconds (both 0: with the tone), at most 3 s */
    float lift;                    /* one harmonic, chosen by dice for each strike, is made this many times stronger (0: none) */
    float low_slope;               /* harmonics above the first grow as 2^((52 - note) / low_slope) (0: no) */
    float spread;                  /* strengths are changed at random by this much either way (a fraction) */
    uint8_t ripple;                /* 1 gentle (the level swells), 2 deep (a second, slightly detuned copy of each wave) */
    float dark_db;                 /* a dark sound lowers its notes by this many dB a semitone above A3 */
    /* GLASS and BRONZE give each sine wave its own line (waves); the fields above, except tone_lo, tone_hi, ripple and dark_db, are then not used */
    const struct wave_s *waves;    /* 0 for the sounds above: they take the old path, untouched */
    uint8_t nwaves, oct_weak;      /* oct_weak: the octave (a wave 1 to 2.5 times the note) gets weaker above A3, by half for each 14 semitones */
    float gain_db;                 /* the whole note is this many dB louder (negative: quieter) */
    float plus_t, plus_o;          /* a wave arrives no sooner than the tone's arrival plus this: for the tone, for the others */
    float low_t, low_o;            /* below C4, for each semitone: the tone and the overtones are this many dB quieter */
    uint8_t quick;                 /* arrives quickly, and later and softer after a silence (piece.c dress()): POND, GLASS, BRONZE, SILT, EMBER, HALO */
    uint8_t late_low;              /* below C4 everything arrives later: twice as late an octave and a quarter (15 semitones) down */
    float rec_skip;                /* the grain recordings leave out this many seconds from the strike: for a sound that opens slowly (BLOOM, DUSK) */
} sound_t;

/* a wave of a GLASS or BRONZE note. r > 0: a multiple of the note's pitch. r < 0: a note of the tune about -r semitones up (equal temperament) */
typedef struct wave_s {
    float r, a, at, rg;            /* ratio (or semitones up, negative), strength, arrival in s, ring against the tone's */
    uint8_t wb;                    /* 1: its phase swings by 0.9 radian, 2.88 times a second */
} wave_t;

static const float POND_K[8] = {0, 1.0f, 0.10f, 0.011f, 0, 0, 0, 0.005f};
static const float DUSK_K[17] = {0, 1.0f, 0.12f, 0.085f, 0.05f, 0.05f, 0.04f, 0.045f, 0.02f, 0.022f, 0.012f, 0, 0.008f, 0, 0.006f, 0, 0};

/* GLASS, after Glide, a DX7 patch Eno published in 1987: the octave arrives late and nearly as strong; a faint shimmer */
static const wave_t GLASS_W[6] = {{1, 1, 0.03f, 1, 0}, {2, 0.62f, 0.7f, 1, 0}, {3, 0.012f, 0.9f, 0.8f, 0},
                                  {7, 0.085f, 0.9f, 1, 1}, {11, 0.06f, 1.0f, 0.9f, 1}, {14, 0.02f, 1.3f, 0.8f, 1}};
/* BRONZE: a bell whose overtones are notes of the tune. They die before the tone does */
static const wave_t BRONZE_W[5] = {{1, 1, 0.15f, 1, 0}, {-16, 0.23f, 0.25f, 0.75f, 0}, {-24, 0.17f, 0.23f, 0.6f, 0},
                                   {-31, 0.12f, 0.21f, 0.5f, 0}, {-37, 0.07f, 0.20f, 0.4f, 0}};

/* SILT, EMBER, HALO (milestone 5h, reference/synth.c): all three ripple deeply (as POND) on every wave, arrive no sooner than the note's own arrival */
/* SILT: the overtones arrive first, the highest one ahead, and settle downwards onto the tone, which comes last and stays */
static const wave_t SILT_W[6] = {{1, 1, 1.64f, 1, 0}, {2, 0.34f, 1.32f, 0.42f, 0}, {3, 0.30f, 1.00f, 0.42f, 0}, {4, 0.20f, 0.68f, 0.42f, 0},
                                 {5, 0.17f, 0.36f, 0.42f, 0}, {7, 0.11f, 0.04f, 0.42f, 0}};
/* EMBER: the tone dies early; its overtones keep glowing, the octave arriving a second late */
static const wave_t EMBER_W[6] = {{1, 1, 0.05f, 0.30f, 0}, {2, 0.734f, 1.0f, 1.4f, 0}, {3, 0.243f, 0.06f, 1.4f, 0}, {4, 0.162f, 0.06f, 1.4f, 0},
                                  {5, 0.138f, 0.06f, 1.4f, 0}, {7, 0.089f, 0.06f, 1.4f, 0}};
/* HALO: the tone and three octaves above it, together from start to end */
static const wave_t HALO_W[4] = {{1, 1, 0.05f, 1, 0}, {2, 0.46f, 0.06f, 1, 0}, {4, 0.17f, 0.06f, 1, 0}, {8, 0.05f, 0.06f, 1, 0}};

static const sound_t SOUNDS[SND_N] = {
    /* BLOOM: brighter. The tone arrives slowly, then the harmonics one after another. */
    {"BLOOM", 16, 5000.0f, 1, 0, 0.5f, 1.25f, 0.25f, 0.33f, 2.2f, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1.0f},
    /* POND: dark. Hardly more than a tone and its octave, and deep ripples; everything arrives with the tone. */
    {"POND", 7, 20000.0f, 0, POND_K, 0.022f, 0.082f, 0, 0, 0, 0, 0.2f, 2, 0.25f, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
    /* DUSK: dark like POND, but it opens slowly and keeps a colour for each step of the mode. */
    {"DUSK", 16, 1500.0f, 1, DUSK_K, 0.14f, 0.26f, 0.5f, 0.42f, 2.4f, 24.0f, 0.2f, 2, 0.25f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1.0f},
    /* GLASS: dark, deep ripple (as POND), a pure tone with its octave arriving about a second late. */
    {"GLASS", 0, 20000.0f, 0, 0, 0.022f, 0.082f, 0, 0, 0, 0, 0, 2, 0.25f, GLASS_W, 6, 1, 0, 0, 0, 0, 0, 1, 0},
    /* BRONZE: dark, deep ripple. 2.5 dB quieter, soft low notes (muffled, later), slower to arrive. */
    {"BRONZE", 0, 20000.0f, 0, 0, 0.022f, 0.082f, 0, 0, 0, 0, 0, 2, 0.25f, BRONZE_W, 5, 0, -2.5f, 0.12f, 0.16f, 0.10f, 0.28f, 1, 1},
    /* SILT: dark, quick, deep ripple. 4 dB louder, low notes a little softer, the octave weaker above A3. */
    {"SILT", 0, 20000.0f, 0, 0, 0.022f, 0.082f, 0, 0, 0, 0, 0, 2, 0.25f, SILT_W, 6, 1, 4.0f, 0, 0, 0.05f, 0.20f, 1, 0},
    /* EMBER: as SILT, 2.5 dB louder. */
    {"EMBER", 0, 20000.0f, 0, 0, 0.022f, 0.082f, 0, 0, 0, 0, 0, 2, 0.25f, EMBER_W, 6, 1, 2.5f, 0, 0, 0.05f, 0.20f, 1, 0},
    /* HALO: as SILT, 1.5 dB softer. */
    {"HALO", 0, 20000.0f, 0, 0, 0.022f, 0.082f, 0, 0, 0, 0, 0, 2, 0.25f, HALO_W, 4, 1, -1.5f, 0, 0, 0.05f, 0.20f, 1, 0},
};

const char *synth_name(uint32_t sound) { return sound < SND_N ? SOUNDS[sound].name : ""; }
/* a quick, dark sound: arrives quickly, and later and softer after a silence (piece.c dress()) */
int synth_quick(uint32_t sound) { return sound < SND_N && SOUNDS[sound].quick; }

/* ================================================================== state ==== */
typedef struct {
    uint32_t ph, inc;              /* the sine wave: phase and step, in 2^32 to a turn */
    float amp, b, a, at, env, dec; /* strength; the two arrival stages and their step each CI; ring and its step each CI */
    float gl, gr;                  /* the gains at the end of the last CI (the next glide starts here) */
    float rr, rp;                  /* gentle ripple: its speed and its start */
    float p1, p2, q1, q2;          /* deep ripple: the two phases and their steps each CI */
    float toff, tk;                /* tremble (GLASS): the phase offset now, in radians, and the wave's own start; tk 0 = does not tremble */
} harm_t;

typedef struct {
    uint8_t on, nh, ripple;
    float age;                     /* seconds since the strike */
    float vl, vr, vs;              /* left, right, and what goes to the room */
    float level;                   /* about how loud it still is: the quietest goes when the voices run out */
    harm_t h[SYN_HARM];
} voice_t;

static voice_t V[SYN_VOICES];
static float sin_tab[TAB_N + 1u];
static uint32_t rng = 0x9E3779B9u;           /* the sound's own dice: not a musical decision */

static float rnd(void)                       /* 0 .. 1 */
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (float)(rng >> 8) * (1.0f / 16777216.0f);
}

static const float MODE[4][7] = {{0, 2, 3, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}};
static float semis_of_k[SYN_HARM + 1u];      /* 12 * log2(k): how many semitones harmonic k is above the note */

static int in_mode(float semi, uint32_t mode, uint32_t root)   /* within 35 cents of a step of the mode */
{
    float p = semi - (float)root, d;
    uint32_t i;
    p -= 12.0f * fm_floorf(p * (1.0f / 12.0f));
    for (i = 0; i < 7u; i++) {
        d = fm_fabsf(p - MODE[mode & 3u][i]);
        if (d > 6.0f)
            d = 12.0f - d;
        if (d < 0.35f)
            return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ echo and room state ---- */
static float mu_tab[128];                    /* mu-law: size of each code, 0 .. 1 */
static float g8[NLINE];                      /* how much of each line is kept each pass: -60 dB in 8.5 s */
static float lpl[NLINE];
static float ef[NLINE];                      /* what rounding left over at the last write of each line: carried to the next (noise shaping) */
static uint16_t ln_i[NLINE], ap_i[4];
static uint32_t echo_i, echo_p;
static float t1, t2, t3, el_now, el_prev;    /* the echo's input filters, and the echo itself (now and a step ago) */
static float dl1, dr1, dl2, dr2, lx, ly;     /* the distance filters */
static float fade;                           /* the first 20 ms rise: no click at power-on */
static float co, co2, dgain, wgain;

#define ECHO_IN 2.2f                         /* the echo's memory holds -1 .. 1: the sound is scaled by this to fill it */

static void grains_clear(void);

void synth_silence(void)
{
    uint32_t i, j;
    for (i = 0; i < SYN_VOICES; i++)
        V[i].on = 0;
    grains_clear();
    for (i = 0; i < NLINE; i++) {
        for (j = 0; j < LN_N[i]; j++)
            LN[i][j] = RM_PUT(0.0f);
        lpl[i] = ef[i] = 0;
        ln_i[i] = 0;
    }
    for (i = 0; i < 4u; i++) {
        for (j = 0; j < AP_N[i]; j++)
            AP[i][j] = RM_PUT(0.0f);
        ap_i[i] = 0;
    }
    for (i = 0; i < ECHO_N; i++)
        echo_mem[i] = 0;
    echo_i = echo_p = 0;
    t1 = t2 = t3 = el_now = el_prev = 0;
    dl1 = dr1 = dl2 = dr2 = lx = ly = 0;
    fade = 0;
}

void synth_init(void)
{
    uint32_t i;
    float D = 0.03f;                         /* the whole piece's distance (the sketch's: 0.03) */
    for (i = 0; i <= TAB_N; i++)
        sin_tab[i] = fm_sinf(FM_TWO_PI * (float)i * (1.0f / (float)TAB_N));
    for (i = 0; i < 128u; i++)
        mu_tab[i] = (fm_exp2f(8.0f * (float)i * (1.0f / 127.0f)) - 1.0f) * (1.0f / 255.0f);
    for (i = 1; i <= SYN_HARM; i++)
        semis_of_k[i] = 12.0f * fm_log2f((float)i);
    for (i = 0; i < NLINE; i++)
        g8[i] = fm_exp2f(-3.0f * 3.32192809f * (float)LN_N[i] / (8.5f * SR));
    /* distance: the dry sound darkens and fades, the room stays */
    co = 1.0f - fm_expf(-FM_TWO_PI * (5200.0f * fm_powf(0.11f, D)) / SR);
    co2 = 1.0f - fm_expf(-FM_TWO_PI * (3000.0f * fm_powf(0.3f, D)) / SR);
    dgain = fm_powf(1.0f - D, 1.6f);
    wgain = 0.45f + 1.5f * D;
    synth_silence();
}

uint32_t synth_voices_on(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < SYN_VOICES; i++)
        n += V[i].on;
    return n;
}
uint32_t synth_harmonics_on(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < SYN_VOICES; i++)
        if (V[i].on)
            n += V[i].nh;
    return n;
}
uint32_t synth_ram_bytes(void)
{
    return (uint32_t)(sizeof V + sizeof sin_tab + sizeof mu_tab + sizeof ln0 + sizeof ln1 + sizeof ln2 + sizeof ln3 + sizeof ln4 +
                      sizeof ap0 + sizeof ap1 + sizeof ap2 + sizeof ap3);
}

/* ================================================================== strike ==== */
static float per_ci(float seconds_to_settle_x)   /* the step of a one-pole with time constant x seconds, taken once each CI */
{
    return 1.0f - fm_expf(-(float)CI / (seconds_to_settle_x * SR));
}

/* GLASS and BRONZE: each sine wave has its own line (reference/synth.c, strike()). The sound does not know what a tune is: it is handed
 * twelve bits, one for each pitch class the tune uses (bit 0 = C), and BRONZE's overtones are notes of those. */
static void strike_waves(const sound_t *S, voice_t *o, int32_t note, float vel, float at0, uint32_t mode, uint32_t root, uint32_t tune,
                         float ring)
{
    uint32_t i, nh = 0, used = 1u << ((uint32_t)note % 12u);
    float f = 440.0f * fm_exp2f((float)(note - 69) * (1.0f / 12.0f));
    float lo = (S->late_low && note < 60) ? fm_exp2f((float)(60 - note) * (1.0f / 15.0f)) : 1.0f;
    vel *= fm_db2lin(S->gain_db);
    for (i = 0; i < S->nwaves; i++) {
        const wave_t *q = &S->waves[i];
        harm_t *h;
        float ratio = q->r, st, hi = 1.0f, a, T, A, plus, semi;
        int tone = (q->r == 1.0f);
        uint32_t pc;
        if (q->r < 0) {                      /* a note of the tune about -r semitones up: not the home note, preferring one this strike lacks */
            int want = (int)(-q->r), j, up = 0;
            float best = 1e9f;
            for (j = want - 6; j <= want + 6; j++) {
                uint32_t c = (uint32_t)(note + j) % 12u;
                float far;
                if (!((tune >> c) & 1u) || c == root % 12u)
                    continue;
                far = (float)(j > want ? j - want : want - j) + (((used >> c) & 1u) ? 5.0f : 0.0f);
                if (far < best) {
                    best = far;
                    up = j;
                }
            }
            if (best > 1e8f)
                continue;
            used |= 1u << ((uint32_t)(note + up) % 12u);
            ratio = fm_exp2f((float)up * (1.0f / 12.0f));
            semi = (float)up;
        } else {
            semi = (uint32_t)q->r <= SYN_HARM ? semis_of_k[(uint32_t)q->r] : 12.0f * fm_log2f(q->r);
        }
        st = (float)note + semi;
        if (!tone && !in_mode(st, mode, root))
            continue;
        pc = (uint32_t)(st + 0.5f) % 12u;
        if (pc == root % 12u && (uint32_t)note % 12u != root % 12u && q->a > 0.05f)
            continue;                        /* the home note is never given away */
        if (f * ratio > 3600.0f)
            continue;
        if (ratio > 2.5f) {                  /* high notes keep fewer overtones */
            hi = fm_exp2f((float)(50 - note) * (1.0f / 14.0f));
            if (hi > 1.2f)
                hi = 1.2f;
        } else if (S->oct_weak && ratio > 1.0f && note > 57)
            hi = fm_exp2f((float)(57 - note) * (1.0f / 14.0f));
        a = q->a * hi * (tone ? 1.0f : 0.85f + 0.3f * rnd()) * vel;
        if (S->low_t != 0 && note < 60)
            a *= fm_db2lin(-(float)(60 - note) * (tone ? S->low_t : S->low_o));
        h = &o->h[nh++];
        h->amp = a;
        o->level += a;
        h->inc = (uint32_t)(f * ratio * (4294967296.0f / SR));
        h->ph = (uint32_t)(rnd() * 4294967040.0f);
        T = 26.0f * fm_exp2f((float)(52 - note) * (1.0f / 30.0f)) * ring * q->rg;      /* time to -60 dB */
        if (ratio > 1.0f)
            T *= fm_exp2f(-0.35f * fm_log2f(ratio));
        h->dec = fm_exp2f(-3.32192809f * 3.0f * (float)CI / (T * SR));
        h->env = 1.0f;
        plus = tone ? S->plus_t : S->plus_o;
        A = q->at > at0 + plus ? q->at : at0 + plus;
        A *= lo;
        h->at = per_ci(A * 0.4f);
        h->b = h->a = 0;
        h->gl = h->gr = 0;
        {
            float b = 0.30f + 0.18f * rnd();
            h->q1 = FM_TWO_PI * b / SR * (float)CI;
            h->q2 = FM_TWO_PI * (b * (0.75f + 0.5f * rnd())) / SR * (float)CI;
            h->p1 = FM_TWO_PI * rnd();
            h->p2 = h->p1 + 1.6f + 3.0f * rnd();
        }
        h->toff = 0;
        h->tk = q->wb ? (float)(i + 1u) : 0.0f;
    }
    o->nh = (uint8_t)nh;
    o->on = nh ? 1 : 0;
}

/* the voice that is struck: a free one, or else the quietest */
static voice_t *voice_for_strike(void)
{
    voice_t *o = &V[0];
    uint32_t i;
    float best = 1e30f;
    for (i = 0; i < SYN_VOICES; i++) {
        if (!V[i].on)
            return &V[i];
        if (V[i].level < best) {
            best = V[i].level;
            o = &V[i];
        }
    }
    return o;
}

static void strike_to(voice_t *o, uint32_t sound, int32_t note, float vel, float depth, float pan, uint32_t mode, uint32_t root, uint32_t tune,
                      float ring, float arrive)
{
    const sound_t *S;
    uint32_t k, nh = 0, no = 0, lift_k = 0;
    uint8_t ok[SYN_HARM + 1u];
    float f, tilt, z = depth, at0, dz, db;
    S = &SOUNDS[sound];
    if (z < 0)
        z = 0;
    if (z > 1)
        z = 1;
    db = 0;
    if (S->dark_db > 0 && note > 57)
        db = -S->dark_db * (float)(note - 57);
    vel *= fm_db2lin(db);
    f = 440.0f * fm_exp2f((float)(note - 69) * (1.0f / 12.0f));
    at0 = arrive > 0 ? arrive : S->tone_lo + (S->tone_hi - S->tone_lo) * z;
    if (pan < 0)
        pan = 0;
    if (pan > 1)
        pan = 1;
    o->on = 0;
    o->age = 0;
    o->level = 0;
    o->ripple = S->ripple;
    pan += 0.05f * (rnd() * 2.0f - 1.0f);
    if (pan < 0)
        pan = 0;
    if (pan > 1)
        pan = 1;
    dz = fm_powf(1.0f - z, 1.3f);
    o->vl = (1.0f - pan) * 0.5f * dz;
    o->vr = pan * 0.5f * dz;
    o->vs = 0.125f * (1.0f + 0.5f * z);
    if (S->waves) {
        strike_waves(S, o, note, vel, at0, mode, root, tune, ring);
        return;
    }
    for (k = 2; k <= S->kmax; k++)           /* the harmonics that are notes of the mode: one of the first six is lifted */
        if (in_mode((float)note + semis_of_k[k], mode, root))
            ok[no++] = (uint8_t)k;
    if (S->lift > 0 && no)
        lift_k = ok[(uint32_t)(rnd() * (float)(no < 6u ? no : 6u))];
    tilt = 0.95f + 0.3f * (rnd() - 0.5f) + (note < 50 ? -0.15f : 0) + 0.8f * z;
    for (k = 1; k <= S->kmax; k++) {
        harm_t *h;
        float a, T, A;
        if (k > 1u && S->mode_only && !in_mode((float)note + semis_of_k[k], mode, root))
            continue;
        if (f * (float)k > S->fmax)
            continue;
        if (S->fixed) {
            if (S->fixed[k] == 0)
                continue;
            a = S->fixed[k];
            if (S->low_slope > 0 && k > 1u)
                a *= fm_exp2f((float)(52 - note) * (1.0f / S->low_slope));
            a *= (k == lift_k && S->lift > 0) ? S->lift : 1.0f + S->spread * (2.0f * rnd() - 1.0f);
        } else {
            a = fm_powf((float)k, -tilt);
            if (k >= 7u)
                a *= 0.6f;
            if (k == lift_k)
                a *= S->lift;
        }
        h = &o->h[nh++];
        h->tk = 0;
        h->amp = a * vel;
        o->level += h->amp;
        h->inc = (uint32_t)(f * (float)k * (1.0f + (rnd() - 0.5f) * 4e-4f) * (4294967296.0f / SR));
        h->ph = (uint32_t)(rnd() * 4294967040.0f);
        T = 26.0f * fm_powf((float)k, -0.6f) * fm_exp2f((float)(52 - note) * (1.0f / 30.0f)) * ring;   /* time to -60 dB */
        if (k > 1u)
            T *= 1.7f;
        h->dec = fm_exp2f(-3.32192809f * 3.0f * (float)CI / (T * SR));
        h->env = 1.0f;
        A = at0;
        if (k > 1u && (S->harm_a0 > 0 || S->harm_a1 > 0)) {
            A = S->harm_a0 + S->harm_a1 * (float)k;
            if (A < at0)
                A = at0;
        }
        if (A > 3.0f)
            A = 3.0f;
        h->at = per_ci(A * 0.4f);
        h->b = h->a = 0;
        h->gl = h->gr = 0;
        if (S->ripple == 1) {
            h->rr = (0.55f + 0.25f * rnd()) * fm_powf((float)k, 0.25f);
            h->rp = rnd() < 0.5f ? 0.0f : FM_PI;
        } else if (S->ripple == 2) {
            float b = 0.30f + 0.18f * rnd();
            h->q1 = FM_TWO_PI * b / SR * (float)CI;
            h->q2 = FM_TWO_PI * (b * (0.75f + 0.5f * rnd())) / SR * (float)CI;
            h->p1 = FM_TWO_PI * rnd();
            h->p2 = h->p1 + 1.6f + 3.0f * rnd();
        }
    }
    o->nh = (uint8_t)nh;
    o->on = nh ? 1 : 0;
}

void synth_strike(uint32_t sound, int32_t note, float vel, float depth, float pan, uint32_t mode, uint32_t root, uint32_t tune,
                  float ring, float arrive)
{
    if (sound >= SND_N)
        return;
    strike_to(voice_for_strike(), sound, note, vel, depth, pan, mode, root, tune, ring, arrive);
}

/* ================================================================== rendering ==== */
static void voice_chunk(voice_t *v, uint32_t len, float *xl, float *xr)
{
    float inv = 1.0f / (float)len, rd = 0, phb = 0, e = 0, nm = 1, level = 0;
    int32_t j;
    uint32_t i;
    v->age += (float)CI * (1.0f / SR);
    if (v->ripple == 1) {
        rd = 0.42f * (1.0f - fm_expf(-v->age * (1.0f / 1.5f)));
        phb = FM_TWO_PI * (3.2f * (1.0f - fm_expf(-v->age * (1.0f / 7.0f))) + 0.10f * v->age);
    } else if (v->ripple == 2) {
        e = 0.78f * (1.0f - fm_expf(-v->age * (1.0f / 0.9f)));
        nm = fm_rsqrtf(1.0f + e * e);
    }
    for (j = (int32_t)v->nh - 1; j >= 0; j--) {
        harm_t *h = &v->h[j];
        float s, tl, tr, dgl, dgr, gl, gr;
        uint32_t ph, inc;
        h->b += (1.0f - h->b) * h->at;
        h->a += (h->b - h->a) * h->at;
        h->env *= h->dec;
        s = h->amp * h->a * h->env;
        if (h->a > 0.5f && s < DROP_BELOW) {         /* too quiet to matter: gone */
            v->h[j] = v->h[v->nh - 1u];
            v->nh--;
            continue;
        }
        level += h->amp * h->env;
        if (v->ripple == 1) {
            float w = phb * h->rr + h->rp;
            tl = s * (1.0f - rd * 0.5f * (1.0f - fm_cosf(w)));
            tr = s * (1.0f - rd * 0.5f * (1.0f - fm_cosf(w + 0.9f)));
        } else if (v->ripple == 2) {
            float c1, c2;
            h->p1 += h->q1;
            h->p2 += h->q2;
            c1 = fm_cosf(h->p1);
            c2 = fm_cosf(h->p2);
            tl = s * fm_sqrtf(1.0f + 2.0f * e * c1 + e * e) * nm;
            tr = s * fm_sqrtf(1.0f + 2.0f * e * c2 + e * e) * nm;
        } else {                             /* no ripple (the grain recordings) */
            tl = tr = s;
        }
        gl = h->gl;
        gr = h->gr;
        dgl = (tl - gl) * inv;
        dgr = (tr - gr) * inv;
        ph = h->ph;
        inc = h->inc;
        if (h->tk > 0) {                     /* tremble: the phase swings 0.9 rad, 2.88 times a second (the step of this chunk is spread over it) */
            float ta = 2.88f * v->age, no;
            ta -= (float)(int32_t)ta;
            no = 0.9f * fm_sinf(FM_TWO_PI * ta + h->tk);
            inc += (uint32_t)(int32_t)((no - h->toff) * inv * 683565275.6f);
            h->toff = no;
        }
        for (i = 0; i < len; i++) {
            uint32_t ix = ph >> (32u - TAB_BITS);
            float fr = (float)(int32_t)(ph & ((1u << (32u - TAB_BITS)) - 1u)) * (1.0f / (float)(1u << (32u - TAB_BITS)));
            float y = sin_tab[ix] + (sin_tab[ix + 1u] - sin_tab[ix]) * fr;
            xl[i] += y * gl;
            xr[i] += y * gr;
            gl += dgl;
            gr += dgr;
            ph += inc;
        }
        h->ph = ph;
        h->gl = tl;
        h->gr = tr;
    }
    v->level = level;
    if (!v->nh)
        v->on = 0;
}

static int8_t mu_enc(float m)
{
    float a = fm_fabsf(m);
    int32_t c;
    if (a > 1.0f)
        a = 1.0f;
    c = (int32_t)(fm_log2f(1.0f + 255.0f * a) * (127.0f / 8.0f) + 0.5f);
    return (int8_t)(m < 0 ? -c : c);
}
static float mu_dec(int8_t c) { return c < 0 ? -mu_tab[-c] : mu_tab[c]; }


/* ================================================================== the grains ==== */
/* Seven recordings, one for each step of the mode, of the sound the piece is played in (the sound's own row, struck from the strike, with no ripple; a sound
 * that opens slowly leaves out its first second: rec_skip) in a fixed octave; every other pitch is reached by reading faster or
 * slower, by octaves (the sketch keeps one recording for each of 40 pitches). They are made when a piece starts (the sound, the mode and the home note are known),
 * at 44,100 Hz as the sketch does, then three one-pole filters and every fourth sample, and written in mu-law. */
#ifndef GREC_LO
#define GREC_LO 58                           /* each recording is the note of its step between this MIDI note and the eleven above it */
#endif
#define GREC_SECS 1.9f
#define GFADE 550u                           /* 50 ms at the recordings' rate */
static int8_t grain_note[GRAIN_N];           /* MIDI note each was recorded at */
static int8_t grain_of_pc[12];               /* pitch class -> recording, or -1 */
static volatile uint8_t grain_lock;          /* the recordings are being made: no grain is played */
static uint8_t grain_ready;
static voice_t Vg;                           /* the voice the recordings are played by (the notes' own voices are left alone) */

#define GRAIN_MAX 16u
typedef struct {
    const int8_t *rec;
    float pos, step;                         /* where in the recording, and how far it moves in one output sample */
    uint32_t wait, age, len;
    float gain, pan, pan2, dz;
    float gl, gr, gs;                        /* the gains at the end of the last chunk */
    uint8_t shape, on;
} grain_t;
static grain_t GR[GRAIN_MAX];
static uint32_t grains_peak, grains_dropped, grains_played, grains_long;

uint32_t synth_grains_on(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < GRAIN_MAX; i++)
        n += GR[i].on;
    return n;
}
uint32_t synth_grains_peak(void) { return grains_peak; }
uint32_t synth_grains_dropped(void) { return grains_dropped; }
uint32_t synth_grains_played(void) { return grains_played; }
uint32_t synth_grains_long(void) { return grains_long; }
void synth_grains_reset_stats(void) { grains_peak = grains_dropped = grains_played = grains_long = 0; }

static void grains_clear(void)
{
    uint32_t i;
    for (i = 0; i < GRAIN_MAX; i++)
        GR[i].on = 0;
}

static void grain_render(uint32_t sound, uint32_t j, int32_t note, uint32_t mode, uint32_t root)
{
    float xl[CI], xr[CI], ta = 0, tb = 0, tc = 0;
    uint32_t s, i, total = (uint32_t)(GREC_SECS * SR), skip = (uint32_t)(SOUNDS[sound].rec_skip * SR), len;
    rng = 0x2545F491u + 977u * j;            /* the recordings have their own dice: a piece's notes do not depend on them */
    strike_to(&Vg, sound, note, 1.0f, 0.0f, 0.5f, mode, root, 0u, 1.0f, 0.0f);
    Vg.ripple = 0;                           /* no ripple in the recordings (GLASS keeps its trembling: that is not the ripple) */
    for (i = 0; i < GRAIN_LEN; i++)
        grain_rec[j][i] = 0;
    for (s = 0; s < skip + total; s += CI) {
        len = skip + total - s < CI ? skip + total - s : CI;
        for (i = 0; i < len; i++)
            xl[i] = xr[i] = 0;
        voice_chunk(&Vg, len, xl, xr);
        for (i = 0; i < len; i++) {
            float q = xl[i] * 0.5f;
            uint32_t u = s + i;
            ta += (q - ta) * 0.35f;          /* (the filters run through the part left out too, so the recording does not start from rest) */
            tb += (ta - tb) * 0.35f;
            tc += (tb - tc) * 0.35f;
            if (u >= skip && ((u - skip) & 3u) == 0u) {
                uint32_t idx = (u - skip) >> 2, nrec = total >> 2;
                float m = tc;
                if (idx + GFADE > nrec)      /* the last 50 ms fade out: a grain read past what was recorded (a high pitch read fast) does not end in a click */
                    m *= 0.5f + 0.5f * fm_cosf(FM_PI * (float)(idx + GFADE - nrec) * (1.0f / (float)GFADE));
                grain_rec[j][idx] = mu_enc(m);
            }
        }
    }
    Vg.on = 0;
}

void synth_grains_prepare(uint32_t sound, uint32_t mode, uint32_t root)
{
    uint32_t j, keep = rng;
    grain_lock = 1;
    for (j = 0; j < 12u; j++)
        grain_of_pc[j] = -1;
    for (j = 0; j < GRAIN_N; j++) {
        uint32_t pc = (root + (uint32_t)MODE[mode & 3u][j]) % 12u;
        int32_t note = GREC_LO + (int32_t)((pc + 12u - (uint32_t)GREC_LO % 12u) % 12u);
        grain_note[j] = (int8_t)note;
        grain_of_pc[pc] = (int8_t)j;
        grain_render(sound < SND_N ? sound : 0u, j, note, mode & 3u, root % 12u);
    }
    grains_clear();
    synth_grains_reset_stats();
    rng = keep;
    grain_ready = 1;
    grain_lock = 0;
}

/* the recording for a pitch (a note of the mode: any octave) and how fast to read it so that it sounds at that pitch */
int synth_grain_pick(int32_t pitch, uint8_t *rec, float *speed)
{
    int32_t pc = ((pitch % 12) + 12) % 12, j, d;
    if (!grain_ready)
        return 0;
    j = grain_of_pc[pc];
    if (j < 0) {                             /* not a note of the mode (the piece never asks): the nearest one */
        for (d = 1; d < 6 && j < 0; d++) {
            if (grain_of_pc[(pc + d) % 12] >= 0)
                j = grain_of_pc[(pc + d) % 12];
            else if (grain_of_pc[(pc + 12 - d) % 12] >= 0)
                j = grain_of_pc[(pc + 12 - d) % 12];
        }
        if (j < 0)
            j = 0;
        pitch = grain_note[j] + ((pitch - grain_note[j]) / 12) * 12;
    }
    *rec = (uint8_t)j;
    *speed = fm_exp2f((float)(pitch - grain_note[j]) * (1.0f / 12.0f));
    return 1;
}

static float grain_win(uint8_t sh, float w)
{
    if (w < 0)
        w = 0;
    if (w > 1.0f)
        w = 1.0f;
    if (sh == 0)
        return 0.5f - 0.5f * fm_cosf(FM_TWO_PI * w);
    if (sh == 1)
        return w < 0.35f ? 0.5f - 0.5f * fm_cosf(FM_PI * w * (1.0f / 0.35f)) : fm_powf((1.0f - w) * (1.0f / 0.65f), 1.8f);
    return w > 0.7f ? 0.5f + 0.5f * fm_cosf(FM_PI * (w - 0.7f) * (1.0f / 0.3f)) : fm_powf(w * (1.0f / 0.7f), 1.8f);
}

void synth_grain(const syn_grain_t *g)
{
    uint32_t i, k = GRAIN_MAX, n_src, u0, stride, cnt = 0;
    float e2 = 1e-12f, gn, step;
    grain_t *o;
    if (grain_lock || !grain_ready || g->rec >= GRAIN_N || g->len == 0)
        return;
    for (i = 0; i < GRAIN_MAX; i++)
        if (!GR[i].on) {
            k = i;
            break;
        }
    if (k == GRAIN_MAX) {                    /* none free: the one nearest its end goes */
        float best = -1;
        for (i = 0; i < GRAIN_MAX; i++) {
            float f = (float)GR[i].age / (float)GR[i].len;
            if (GR[i].wait == 0 && f > best) {
                best = f;
                k = i;
            }
        }
        if (k == GRAIN_MAX)
            return;
        grains_dropped++;
    }
    o = &GR[k];
    step = g->speed * 0.25f;
    /* the sketch evens out the level of every grain: .11 over the root mean square of the slice it reads. Looked at every `stride` samples */
    u0 = g->pos;
    n_src = (uint32_t)((float)g->len * step) + 1u;
    stride = 1u + n_src / 512u;
    if (u0 + n_src > GRAIN_LEN)
        grains_long++;
    for (i = u0; i < u0 + n_src && i < GRAIN_LEN; i += stride) {
        float m = mu_dec(grain_rec[g->rec][i]);
        e2 += m * m;
    }
    for (i = u0; i < u0 + n_src; i += stride)
        cnt++;
    e2 = fm_sqrtf(e2 / (float)(cnt ? cnt : 1u));
    gn = 0.11f / e2;
    if (gn > 16.0f)
        gn = 16.0f;
    if (gn < 0.3f)
        gn = 0.3f;
    o->rec = grain_rec[g->rec];
    o->pos = (float)g->pos;
    o->step = step;
    o->wait = g->wait;
    o->age = 0;
    o->len = g->len;
    o->gain = g->gain * gn;
    o->pan = g->pan;
    o->pan2 = g->pan2;
    o->dz = 1.0f - g->z;
    o->gl = o->gr = o->gs = 0;
    o->shape = g->shape;
    o->on = 1;
    grains_played++;
    {
        uint32_t n = synth_grains_on();
        if (n > grains_peak)
            grains_peak = n;
    }
}

/* adds the grains of one chunk to the dry left and right and to what goes to the echo and the room (the sketch: .62, .62, .30) */
static void grains_chunk(float *l, float *r, float *sd, uint32_t len)
{
    uint32_t n, i;
    if (grain_lock) {
        for (n = 0; n < GRAIN_MAX; n++)
            GR[n].on = 0;
        return;
    }
    for (n = 0; n < GRAIN_MAX; n++) {
        grain_t *o = &GR[n];
        uint32_t st = 0, run;
        float w0, w1, wn, pp, tl, tr, ts, dgl, dgr, dgs, gl, gr, gs, inv, ps;
        if (!o->on)
            continue;
        if (o->wait >= len) {
            o->wait -= len;
            continue;
        }
        st = o->wait;
        o->wait = 0;
        run = len - st;
        w0 = (float)o->age / (float)o->len;
        o->age += run;
        w1 = (float)o->age / (float)o->len;
        wn = grain_win(o->shape, w1 > 1.0f ? 1.0f : w1);
        (void)w0;
        pp = o->pan + (o->pan2 - o->pan) * (w1 > 1.0f ? 1.0f : w1);
        tl = wn * o->gain * (1.0f - pp) * o->dz * 0.62f;
        tr = wn * o->gain * pp * o->dz * 0.62f;
        ts = wn * o->gain * 0.30f;
        inv = 1.0f / (float)run;
        dgl = (tl - o->gl) * inv;
        dgr = (tr - o->gr) * inv;
        dgs = (ts - o->gs) * inv;
        gl = o->gl;
        gr = o->gr;
        gs = o->gs;
        ps = o->pos;
        for (i = st; i < len; i++) {
            int32_t ii = (int32_t)ps;
            float fr = ps - (float)ii, x;
            if (ii + 1 >= (int32_t)GRAIN_LEN)
                x = 0;
            else
                x = mu_dec(o->rec[ii]) * (1.0f - fr) + mu_dec(o->rec[ii + 1]) * fr;
            gl += dgl;
            gr += dgr;
            gs += dgs;
            l[i] += x * gl;
            r[i] += x * gr;
            sd[i] += x * gs;
            ps += o->step;
        }
        o->pos = ps;
        o->gl = tl;
        o->gr = tr;
        o->gs = ts;
        if (o->age >= o->len || o->pos >= (float)GRAIN_LEN)
            o->on = 0;
    }
}

static void chunk(float *outl, float *outr, uint32_t len)
{
    float l[CI], r[CI], sd[CI], xl[CI], xr[CI];
    uint32_t i, n;
    for (i = 0; i < len; i++)
        l[i] = r[i] = sd[i] = 0;
    for (n = 0; n < SYN_VOICES; n++) {
        voice_t *v = &V[n];
        if (!v->on)
            continue;
        for (i = 0; i < len; i++)
            xl[i] = xr[i] = 0;
        voice_chunk(v, len, xl, xr);
        for (i = 0; i < len; i++) {
            l[i] += xl[i] * v->vl;
            r[i] += xr[i] * v->vr;
            sd[i] += (xl[i] + xr[i]) * v->vs;
        }
    }
    grains_chunk(l, r, sd, len);
    for (i = 0; i < len; i++) {
        float in = sd[i], z, y8[NLINE], S = 0, wl = 0, wr = 0, el, q0, q1;
        uint32_t m;
        /* the echo: runs at a quarter of the rate, its memory is 8 bits */
        t1 += (in * ECHO_IN - t1) * 0.35f;
        t2 += (t1 - t2) * 0.35f;
        t3 += (t2 - t3) * 0.35f;
        if (echo_p == 0) {
#ifdef ECHO_FLOAT
            float ec = echo_mem[echo_i];
#else
            float ec = mu_dec(echo_mem[echo_i]);
#endif
            float w;
            el_prev = el_now;
            el_now += (ec - el_now) * 0.453f;
            w = t3 + el_now * 0.42f;
#ifdef ECHO_FLOAT
            echo_mem[echo_i] = w;
#else
            echo_mem[echo_i] = mu_enc(w);
#endif
            if (++echo_i >= ECHO_N)
                echo_i = 0;
        }
        el = (el_prev + (el_now - el_prev) * (float)(echo_p + 1u) * 0.25f) * (1.0f / ECHO_IN);
        echo_p = (echo_p + 1u) & 3u;
        /* the room */
        z = in * 0.8f + el * 0.55f;
        for (m = 0; m < 4u; m++) {
            float y = RM_GET(AP[m][ap_i[m]]), w = z + 0.62f * y;
            AP[m][ap_i[m]] = RM_PUT(w);
            z = y - 0.62f * w;
            if (++ap_i[m] >= AP_N[m])
                ap_i[m] = 0;
        }
        for (m = 0; m < NLINE; m++) {
            lpl[m] += (RM_GET(LN[m][ln_i[m]]) - lpl[m]) * 0.22f;
            y8[m] = lpl[m] * g8[m];
            S += y8[m];
        }
        for (m = 0; m < NLINE; m++) {
            float y = y8[m];
            {
                float v = z * 0.3f + y - S * 0.25f + ef[m], e2;
                rm_t q = RM_PUT(v);
                e2 = v - RM_GET(q);
                ef[m] = e2 > 4.0f / ROOM_SCALE ? 4.0f / ROOM_SCALE : e2 < -4.0f / ROOM_SCALE ? -4.0f / ROOM_SCALE : e2;
                LN[m][ln_i[m]] = q;
            }
            if (++ln_i[m] >= LN_N[m])
                ln_i[m] = 0;
            if (m & 1u)
                wr += (m & 2u) ? y : -y;
            else
                wl += (m & 2u) ? y : -y;
        }
        /* distance: the dry sound fades and darkens, the room stays */
        dl1 += (l[i] - dl1) * co;
        dr1 += (r[i] - dr1) * co;
        dl2 += (dl1 - dl2) * co;
        dr2 += (dr1 - dr2) * co;
        lx += ((wl + el * 0.25f * 0.97f) - lx) * co2;
        ly += ((wr + el * 0.25f * 0.97f) - ly) * co2;
        if (fade < 1.0f) {
            fade += 1.0f / (0.02f * SR);
            if (fade > 1.0f)
                fade = 1.0f;
        }
        q0 = (dl2 * dgain + lx * wgain) * 0.5f * fade;
        q1 = (dr2 * dgain + ly * wgain) * 0.5f * fade;
        outl[i] = q0 > 1.0f ? 1.0f : q0 < -1.0f ? -1.0f : q0;
        outr[i] = q1 > 1.0f ? 1.0f : q1 < -1.0f ? -1.0f : q1;
    }
}

void synth_render(float *l, float *r, uint32_t n)
{
    uint32_t done = 0;
    while (done < n) {
        uint32_t len = n - done < CI ? n - done : CI;
        chunk(l + done, r + done, len);
        done += len;
    }
}
