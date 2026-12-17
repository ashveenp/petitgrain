# Petitgrain: the plan

Version 1, 2026-12-16. `STYLE.md` decides the music. This file decides the machine: how it is built, its screens and controls, and in
what order. Where a section number is given, it is a section of `STYLE.md`.

## What it is

Switch it on, choose or keep the settings, press PLAY, and listen to a piece that has never existed before. Or leave three to eight
notes on the keys first, and it grows from those. After about 3, 10 or 54 minutes it arrives at its last note and stops.

## How it is built

**Three parts, kept apart:**

| Part | What it does | Rules |
|---|---|---|
| `app/piece.c`, `piece.h` | Decides: tunes, palette, phrases, hand, modules, seams. Produces a stream of notes and grains, a little ahead of time | No screen, no sound, no platform calls. Can be tested on a computer, a whole piece in under a second |
| `app/synth.c`, `synth.h` | Sounds: notes, grains, echo, room | Knows nothing about modules or tunes |
| `app/app.c` | Screen, keys, knobs, saving, and the clock that feeds one to the other | |

Grow the piece **one module ahead**, not all at once: a standard piece is up to about 300 notes and 3,500 grains, a long one 1,500 and 14,000, and knob changes must reach
what has not been decided yet.

**Two random generators inside `piece.c`:** one for the form, one for the notes. A third, elsewhere, for anything that is not a musical
decision.

## Budgets

| | Available | Plan |
|---|---|---|
| Big buffers (the pool, 336 KB) | **264 KB**: the bare template already uses 72 KB, almost all of it the screen's canvas | seven grain recordings of 2 s (151 KB) and the echo (72 KB), both at a quarter of the sample rate and 8 bits |
| Ordinary memory (96 KB) | **68 KB** free in the bare template | notes, grains, the module being composed, the code's own variables |
| The room (65 KB in the sketch) | does not fit whole in either | split between the two, or made smaller. If both fail: shorter recordings (1.5 s), or a smaller canvas, since the LISTEN screen is nearly empty. Choose by ear, in milestone 4 at the latest, but **reserve the space from milestone 1** |
| Notes at once | to be measured | 12 |
| Grains at once | to be measured | 11 |
| Processor | to be measured | two cores if it helps, but it must also work on one |

The emulator does not tell us whether the real chip is fast enough. **Milestone 1 includes an honest estimate** of the cost of one note,
from the compiled code or the base's own profiling tools, and the result goes in `PROGRESS.md`. If 12 notes of BLOOM do not fit, that is
Ashveen's decision to make, not a detail.

## Settings

**Before the piece** (the START page, section 8): TUNE (DICE, KEYS, FIRST), MODE, SOUND, LENGTH, AFTER.

**During the piece:** K1 DISTANCE, K2 STEP, K3 REST, K4 GRAIN.

SAVE keeps the settings, the tune and the seed. Nothing is saved otherwise.

## Screens `[PROPOSAL]`

240 by 240. Black, off-white and gray, one warm accent used sparingly. Lots of empty space, small clean type. Every screen has at most four
knob values. Update `words.tsv` (the screen reader) with every screen.

- **START:** the settings above, one per line, SELECT moves and turns. Four knobs for the first four.
- **LISTEN:** almost nothing. One faint mark for each note, placed left to right as it sounds and higher on the screen the further away it
  is, fading as the note does. Knob values appear when turned and go away by themselves. No progress bar, no module name, no time.
- **KEYS:** appears when TUNE is KEYS. Each note played leaves a mark. PLAY begins.
- **END:** after the last tail, the path the piece took, module by module, and whether to keep it (SAVE).

The controls in detail are settled in the plan of milestone 6.

## Milestones

One per session. Plan first, wait for the go-ahead, build, test, publish, listen.

0. **Setup.** Done: see `PROGRESS.md`.

1. **One note.** *Read: sections 4 and 10.* The note player, driven by a table of sounds, with BLOOM and POND as its first two rows, and the
   room. The keys play it, velocity and all, for testing only. A knob moves the note from near to far (section 5). Estimate the processing cost.
   *Listen for:* does POND sound like a drop in a still pond? Compare with the sketch.

2. **The tune on a stage.** *Read: sections 3 (the tune), 5 and 8.* `piece.c` begins: the FIRST tune and its own phrases, STEP, REST, places,
   soft arrivals, the rule about what still rings. DUSK becomes the third row of the table.
   *Listen for:* can you hum it after a minute? Does anything poke you?

   **2b. Two more sounds.** *Read: section 4, all of it.* GLASS and BRONZE, added after milestone 2 was finished. A short session of its own, or
   the first step of milestone 3. The table of sounds learns to describe each sine wave separately, and `synth_strike` receives the pitch classes
   of the tune (twelve bits, from `piece.c`). Measure both sounds for `piece_cal.h`. Compare with the sketch: sounds 4 and 5. BLOOM, POND and DUSK must
   not change at all.
   *Listen for:* GLASS, does the octave bloom late without poking on high notes? BRONZE, is it a bell, and are the low notes soft enough?

3. **The engine.** *Read: section 3.* DICE, the palette, the phrases grown from a tune, the counter-motif, small variations, the far double.
   Port from `reference/piece.py` and compare its output with the sketch's for the same tune.
   *Listen for:* at least ten openings. Some rolls will be dull: which, and why?

4. **The grains.** *Read: section 6.* The recordings (seven, one per step of the mode), then one gesture at a time, then the comet tails.
   This is where memory decides. The grains were approved "as they are": compare closely.
   *Listen for:* are they as good as in the sketch? Are the tails at the threshold of hearing?

5. **The modules.** *Read: section 7.* Two or three at a time, each heard alone (5a: six, 5b: seven, 5c: TIDE, SHOAL, HAZE, RAIN). Then the openings
   and the endings (5d), the seams (5e), the hand and the dice with a fast-forward and a printed path (5f), the three lengths: STANDARD, MINIATURE,
   then LONG (5g), and three more sounds (5h). (The order was changed by Ashveen on 2026-12-17: all the modules first.) One session each.
   - **5d.** *Read: section 7, "Three lengths" (the MINIATURE part) and "The last note".* First the four new modules EROSION, DUO, SEA and QUESTION, each
     heard alone like the others. Then the six endings, each heard after one telling of the tune, then after a whole miniature shape. If it is too much for
     one session, stop between the two. The ways there (WHOLE, BARE...) belong to the endings.
   - **5h.** *Read: section 4, "SILT, EMBER and HALO".* Three rows and three calibrations. It depends on nothing else in 5, so it can be done at any
     moment Ashveen likes. The five older sounds must not change at all.
   - All names are provisional: Ashveen will rename sounds and modules once a version works. Keep every name that is shown or spoken in one table, and
     never compare names in the code.
   *Listen for:* whole pieces. Do two of them sound like two pieces?

6. **The instrument.** *Read: section 8.* START, LISTEN, KEYS and END screens, DISTANCE, GRAIN, LENGTH, AFTER, seeds, saving, the screen reader.

7. **Finishing.** *Read: sections 9 and 11.* The whole checklist, the manual, twenty pieces listened to over a week. Then, and only if Ashveen
   decides so, a conversation about real hardware.

## Comparing with the sketch

```bash
cd reference && gcc -O3 -ffast-math synth.c -o synth -lm
python3 piece.py first 1 0 3        # the FIRST tune, seed 1, Dorian, DUSK. Writes piece.f32
python3 piece.py dice 7 0 2         # a rolled tune, seed 7, Dorian, POND
python3 piece.py first 1 0 4        # the same as the first line, GLASS. 5 is BRONZE
python3 piece.py dice 7 0 8 MINIATURE FOG FLOOR   # a chosen sound (HALO), shape and ending
python3 piece.py dice 7 0 5 MINIATURE   # about 3 minutes. LONG makes 54, and takes several minutes to render
```

Do not commit what it writes. The firmware need not give the same piece as the sketch for the same seed: it must follow the same rules and
sound as good.
