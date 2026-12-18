/* SPDX-License-Identifier: GPL-3.0-only
 * PETITGRAIN: the piece. Decides what happens when: the tune, its phrases, where each one stands in the room, how
 * loud and how fast each note arrives, and the silence between. Produces a stream of notes, a little ahead of time.
 * No screen, no sound, no calls to the chip: a computer can run it alone (app/tests/piece_check.c). */
#pragma once
#include <stdint.h>
#include "grain.h"

#define PIECE_SR 44100u                      /* time is counted in whole samples, never in a float */

typedef struct {
    uint32_t at;                             /* sample count at which the note is struck */
    int16_t note;                            /* MIDI note */
    uint8_t sound;                           /* a row of synth.h's table */
    float vel, depth, pan, ring, arrive;     /* synth_strike's arguments (vel includes everything the stage decides) */
} pev_t;

typedef struct { uint32_t at; syn_grain_t g; } gev_t;   /* a grain, and the sample count at which it starts (g.wait is filled in by the audio) */
int piece_pop_grain(uint32_t until, gev_t *e);   /* the audio's call: the next grain due before sample `until`, 0 if none */

/* ---------------------------------------------------------------- the engine: tunes, the palette, the phrases grown from a tune (milestone 3)
 * Steps of the mode: 1 is the root (home), 5 the fifth, 9 the 2 an octave up, -2 the 5 below the root. Times in seconds at STEP 1.0. */
typedef struct { uint32_t s; } piece_rng_t;  /* a small generator: the same start gives the same numbers, always */
#define TUNE_MAX 8
#define PHRASE_MAX 12
typedef struct { int8_t d[TUNE_MAX]; float rh[TUNE_MAX]; uint8_t n; } tune_t;
typedef struct { int8_t d[PHRASE_MAX]; float rh[PHRASE_MAX]; uint8_t n; } phrase_t;
enum { PH_A, PH_A2, PH_B, PH_C, PH_D, PH_E, PH_F, PH_H, PH_N, PH_CT, PH_COUNT };   /* PH_CT: the counter-motif, in the tune's own time */
typedef struct {
    uint8_t pal, held;                       /* steps the tune uses and steps held back, one bit each: bit (d % 7), so bit 1 is the root */
    phrase_t ph[PH_COUNT];                   /* ph[PH_CT].n is 0 if no counter-motif could be written */
} grown_t;
typedef struct { int16_t note[8]; float at[8]; uint8_t n; } keys_t;   /* what the listener played: MIDI notes and the seconds they were played at */
enum { TUNE_FIRST, TUNE_DICE, TUNE_KEYS, TUNE_DICE_OLD };

void tune_first(tune_t *t);                  /* 5 7 6 4 5, gaps 1.7 0.8 0.8 2.0 */
int tune_dice_old(tune_t *t, piece_rng_t *r);  /* the first DICE, kept to compare by ear (the sketch's tune()) */
int tune_dice_ex(tune_t *t, piece_rng_t *r, int *shape);   /* as tune_dice, and says which of the six shapes (-1 on fallback) */
int tune_dice(tune_t *t, piece_rng_t *r);    /* a tune by the rules of STYLE.md 3; 1 if rolled, 0 if it fell back to FIRST */
int tune_keys(tune_t *t, uint8_t *root, const keys_t *k, uint32_t mode);   /* the home note they did not play, and their tune; 0 if fewer than 3 notes (nothing written) */
/* palette, held-back steps, the nine phrases and the counter-motif. `r` is the form's generator (the counter-motif's dice); 0 means no dice at all */
void piece_grow(const tune_t *t, uint32_t mode, uint32_t root, piece_rng_t *r, grown_t *g);
/* one small change from the original, never two (cut, late, bend, lean, shift or none); returns the name */
const char *piece_vary(const phrase_t *in, phrase_t *out, piece_rng_t *r);
/* the same line using only the palette's own steps; a note that would repeat the one before is dropped */
void piece_narrow(const phrase_t *in, uint8_t pal, phrase_t *out);

typedef struct {
    uint8_t sound, mode, root;               /* mode 0..3 (synth.h), root 0..11: C3 + root is home */
    uint32_t seed;
    uint8_t src;                             /* TUNE_FIRST, TUNE_DICE or TUNE_KEYS (KEYS also sets the root, and needs `keys`) */
    const keys_t *keys;
} piece_cfg_t;

void piece_start(const piece_cfg_t *cfg, uint32_t now);
void piece_stop(void);                       /* nothing new is decided; what already rings is left to ring */
int piece_playing(void);
void piece_set_sound(uint32_t sound);
void piece_knobs(float step, float rest);    /* STEP 0.7 .. 2.2 and REST 2 .. 25 s: they act at the next phrase / the next silence */

void piece_only(uint32_t m);                 /* for listening, until the form exists: 0 plays every module in turn, 1 .. 21 one of them over and over, 22 .. an ending, a way home
                                              * or an opening followed by home, over and over (piece_only_count() items in all) */
uint32_t piece_only_count(void);
/* A KOAN put together by hand (the test build's K1, K2 and K3), played from the next piece_start: one beginning (0 NONE, then the openings), one card
 * between (0 NONE, then fifteen cards), one ending (0 .. 5). The piece plays once and stops itself after the ending's tail (piece_playing() is 0). */
void piece_koan(uint32_t opening, uint32_t middle, uint32_t ending);
uint32_t piece_opening_count(void);
uint32_t piece_middle_count(void);
uint32_t piece_ending_count(void);
const char *piece_opening_name(uint32_t i);
const char *piece_middle_name(uint32_t i);
const char *piece_only_name(uint32_t m);     /* "ALL", then the module names (TUNE .. RAIN) */
/* the temporary test screen: where the piece is in the module's cycle. `sounding` 0: step k of the visit is decided and waits out its silence */
typedef struct { uint8_t mod, visit, k, n, sounding, part; const char *name; } piece_view_t;   /* part: 0 beginning, 1 middle, 2 ending (a koan put together by hand) */
int piece_view(uint32_t now, piece_view_t *v);   /* 0 when nothing plays */
uint32_t piece_module_count(void);           /* modules that can be asked for alone */
const char *piece_module_title(uint32_t m);  /* the name of module m (0 .. count - 1) */
void piece_run(uint32_t now);                /* the main loop's call: decides the next phrase when the last one has ended */
int piece_pop(uint32_t until, pev_t *e);     /* the audio's call: the next note due before sample `until`, 0 if none */

/* for the tests */
int piece_test_way(uint32_t played, uint32_t seed);   /* the way home a seed gives when these modules were played (bit m: module m of piece.c's list) */
int piece_way(void);                         /* the way home and the ending decided last (WHOLE, BARE, FAR, SPARKS, TOGETHER, CHORDS / ARRIVAL, ANSWER ...) */
int piece_ending(void);
const char *piece_way_name(int w);
const char *piece_ending_name(int e);
uint32_t piece_home_at(void);                /* the sample at which the first home note sounds, 0 if home has not been decided */
uint32_t piece_phrases(void);                /* phrases decided so far */
uint32_t piece_notes(void);                  /* notes decided so far */
uint32_t piece_modules(void);                /* modules begun so far */
const char *piece_module_name(uint32_t i);   /* the i-th module begun (last 64) */
const char *piece_phrase_name(uint32_t i);   /* "A", "A2", "C", "double E" ... of the i-th phrase decided (last 64) */
int piece_low(void);                         /* 1 if this piece's tune was put an octave lower */
const tune_t *piece_tune(void);              /* the tune the piece was started with */
const grown_t *piece_grown(void);

/* The grains (STYLE.md 6, milestone 4). The gestures GRAIN_GATHER .. GRAIN_RUSTLE and the comet tail, one at a time, for the tests.
 * Writes at most `max` grains into `out` and returns how many. `seed` starts the dice; times are in samples from 0; the recordings must
 * have been made (synth_grains_prepare). kind GRAIN_COMET: `d` is how long it lasts, in seconds, and `pitch` the only pitch it draws from. */
enum { GRAIN_GATHER, GRAIN_SHATTER, GRAIN_BOUNCE, GRAIN_FLUTTER, GRAIN_SMEAR, GRAIN_RUSTLE, GRAIN_COMET };
int piece_test_grains(uint32_t seed, int kind, int pitch, float g, float pan, float z, float d, gev_t *out, int max);
uint32_t piece_grains(void);                 /* grains decided so far */
