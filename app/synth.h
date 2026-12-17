/* SPDX-License-Identifier: GPL-3.0-only
 * PETITGRAIN: the sound. Notes (added sine waves, from a table of sounds), the echo and the room.
 * Knows nothing about tunes, modules or the screen. */
#pragma once
#include <stdint.h>
#include "grain.h"

#define SYN_VOICES 12u          /* notes ringing at once (STYLE.md 10: plan for 12, the quietest goes when they run out) */
#define SYN_HARM 16u            /* harmonics in a note */

enum { SND_BLOOM, SND_POND, SND_DUSK, SND_GLASS, SND_BRONZE, SND_SILT, SND_EMBER, SND_HALO, SND_N };   /* the rows of the table of sounds (synth.c) */

/* Modes: 0 Dorian, 1 Lydian, 2 Phrygian, 3 Mixolydian. root: 0 = C .. 11 = B */
void synth_init(void);
void synth_silence(void);                 /* everything off at once (the room too) */
const char *synth_name(uint32_t sound);
int synth_quick(uint32_t sound);          /* 1 for POND, GLASS, BRONZE, SILT, EMBER, HALO: they arrive quickly, and later and softer after a silence */

/* Strike a note. vel 0..1 (the note's own loudness), depth 0 (in front of you) .. 1 (next door), pan 0 (left) ..
 * 1 (right), tune: twelve bits, one for each pitch class the tune uses (bit 0 = C; only BRONZE reads it), ring: 1 = the full ring,
 * 0.5 = half as long. Never call it from two contexts at once. */
void synth_strike(uint32_t sound, int32_t note, float vel, float depth, float pan, uint32_t mode, uint32_t root, uint32_t tune,
                  float ring, float arrive);

/* n stereo frames, floats in -1..1. n at most 256. Rendering and striking belong to the same context. */
void synth_render(float *l, float *r, uint32_t n);

/* The grains (STYLE.md 6). synth_grains_prepare() makes the seven recordings, cut from the sound the piece is played in, for a mode and a home note (it takes a moment: when a piece starts,
 * never in the audio). synth_grain_pick() says which recording and what speed give a pitch. synth_grain() starts one grain (the audio's call). */
void synth_grains_prepare(uint32_t sound, uint32_t mode, uint32_t root);
int synth_grain_pick(int32_t pitch, uint8_t *rec, float *speed);   /* 0 if no recordings have been made yet */
void synth_grain(const syn_grain_t *g);
uint32_t synth_grains_on(void);
uint32_t synth_grains_peak(void);         /* most grains sounding at once since the last reset */
uint32_t synth_grains_dropped(void);      /* grains cut short because 16 were already sounding */
uint32_t synth_grains_played(void);
uint32_t synth_grains_long(void);         /* grains that wanted to read past the end of their recording */
void synth_grains_reset_stats(void);

/* what the tests and the memory report look at */
uint32_t synth_voices_on(void);
uint32_t synth_harmonics_on(void);
uint32_t synth_pool_bytes(void);          /* what is reserved in the pool: grain recordings, echo, part of the room */
uint32_t synth_ram_bytes(void);           /* what is reserved in ordinary memory: part of the room, voices, tables */
uint32_t synth_room_clips(void);          /* times a value did not fit the room's memory (a loud piece would distort it) */
uint32_t synth_grain_bytes(void);         /* the seven grain recordings (milestone 4 fills them) */
