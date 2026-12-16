/* SPDX-License-Identifier: GPL-3.0-only
 * The room's favourite pitches: how many tenths of a dB louder than their neighbours each pitch (MIDI 33 .. 80) comes out
 * of this firmware's own room, for BLOOM, POND and DUSK. Made by app/tests/synth_cal.c; the sketch's own table is useless here. */
static const int8_t PIECE_CAL[3][48] = {
    {-4, 14, -5, -39, -5, -5, -57, 19, -9, -9, -8, -42, 51, -11, 15, -13, 70, 6, -25, 61, 53, -39, -38, -44, 38, 7, 0, 39, 55, -1, -13, 24, 15, -9, 1, -29, 21, 18, 9, -43, -9, 11, -19, -14, -23, 5, -3, -19},
    {-38, 9, -40, -34, -10, -7, -40, -36, 17, -9, -6, -19, 53, -3, -7, -19, 13, 15, -7, 69, 70, -5, -13, -15, 59, 34, 7, 55, 70, 10, -11, 39, 15, -29, 7, -38, 30, 13, -3, -35, -15, -4, -30, -36, -20, -9, -21, -30},
    {-37, 4, -34, -43, -11, -26, -43, -19, 29, -16, -15, -38, 53, -14, 5, 3, 21, 31, 4, 70, 70, -29, -43, -9, 63, 27, 1, 69, 57, -2, 8, 31, 22, 1, -14, -16, 33, -6, -16, -39, -12, -4, -15, -17, -27, -19, -24, -42}
};
