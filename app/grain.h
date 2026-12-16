/* SPDX-License-Identifier: GPL-3.0-only
 * PETITGRAIN: one grain, as the piece describes it and the sound plays it (STYLE.md 6). */
#pragma once
#include <stdint.h>

typedef struct {
    uint8_t rec;                             /* which recording (0..6: the step of the mode) */
    uint8_t shape;                           /* 0 a round bell, 1 struck (opens over a third of its length, then falls), 2 swells then closes */
    uint16_t pos;                            /* where in the recording it starts, in samples of the recording (11,025 a second) */
    uint32_t wait;                           /* output samples until it starts (the audio's block is a few ms: this is the rest) */
    uint32_t len;                            /* how long it sounds, output samples */
    float speed;                             /* how fast it reads the recording: 1 = as recorded, 2 = an octave up */
    float gain, pan, pan2, z;                /* loudness (before the level is evened out), pan at the start and the end, depth 0 (here) .. 1 (far) */
} syn_grain_t;
