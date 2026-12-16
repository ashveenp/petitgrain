/* SPDX-License-Identifier: GPL-3.0-only
 * PETITGRAIN: the piece. Decides what happens when: the tune, its phrases, where each one stands in the room, how
 * loud and how fast each note arrives, and the silence between. Produces a stream of notes, a little ahead of time.
 * No screen, no sound, no calls to the chip: a computer can run it alone (app/tests/piece_check.c). */
#pragma once
#include <stdint.h>

#define PIECE_SR 44100u                      /* time is counted in whole samples, never in a float */

typedef struct {
    uint32_t at;                             /* sample count at which the note is struck */
    int16_t note;                            /* MIDI note */
    uint8_t sound;                           /* a row of synth.h's table */
    uint16_t tune;                           /* the pitch classes the tune uses, twelve bits, bit 0 = C (synth_strike's `tune`) */
    float vel, depth, pan, ring, arrive;     /* synth_strike's arguments (vel includes everything the stage decides) */
} pev_t;

typedef struct {
    uint8_t sound, mode, root;               /* mode 0..3 (synth.h), root 0..11: C3 + root is home */
    uint32_t seed;
} piece_cfg_t;

void piece_start(const piece_cfg_t *cfg, uint32_t now);
void piece_stop(void);                       /* nothing new is decided; what already rings is left to ring */
int piece_playing(void);
void piece_set_sound(uint32_t sound);
void piece_knobs(float step, float rest);    /* STEP 0.7 .. 2.2 and REST 2 .. 25 s: they act at the next phrase / the next silence */

void piece_run(uint32_t now);                /* the main loop's call: decides the next phrase when the last one has ended */
int piece_pop(uint32_t until, pev_t *e);     /* the audio's call: the next note due before sample `until`, 0 if none */

/* for the tests */
uint32_t piece_phrases(void);                /* phrases decided so far */
uint32_t piece_notes(void);                  /* notes decided so far */
const char *piece_phrase_name(uint32_t i);   /* "A", "A2", "C" ... of the i-th phrase decided (last 64) */
