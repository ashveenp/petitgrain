# Petitgrain: the plan

Version 1.3, 2026-12-17. `STYLE.md` decides the music. This file decides the machine: how it is built, its screens and controls, and in
what order. Where a section number is given, it is a section of `STYLE.md`.

## What it is

Switch it on, choose or keep the settings, press PLAY, and listen to a piece that has never existed before. Or leave three to eight
notes on the keys first, and it grows from those. After about 3, 7.5 or 21 minutes (KOAN, SONATA, SUITE) it arrives at its last note and stops.

## How it is built

**Three parts, kept apart:**

| Part | What it does | Rules |
|---|---|---|
| `app/piece.c`, `piece.h` | Decides: tunes, palette, phrases, lines, hand, modules, seams. Produces a stream of notes and grains, a little ahead of time | No screen, no sound, no platform calls. Can be tested on a computer, a whole piece in under a second |
| `app/synth.c`, `synth.h` | Sounds: notes, grains, echo, room | Knows nothing about modules or tunes |
| `app/app.c` | Screen, keys, knobs, saving, and the clock that feeds one to the other | |

Grow the piece **one module ahead**, not all at once: a SONATA is up to about 400 notes and 2,600 grains, a SUITE
800 and 7,300, and knob changes must reach what has not been decided yet.

**Separate random generators inside `piece.c`,** so that one kind of decision never disturbs another: the notes, the modules, the grains, and
from 5f the form. Another, in `synth.c`, for anything that is not a musical decision.

## Budgets

| | Available | Plan |
|---|---|---|
| Memory | 464 KB in one budget, since the packed layout was switched on (Ashveen's decision, milestone 1) | seven grain recordings of 2 s (151 KB), the echo (72 KB), the room (65 KB, 16 bits), the screen's canvas (69 KB), 12 notes (13 KB). About 40 KB free after 5b: the rest of 5 and all of 6 must fit in it |
| Notes at once | 12 | the quietest goes when they run out |
| Grains at once | 16 | 11 at most so far |
| Processor | one core, estimated: 12 low BLOOM notes take 59 % at best, 99 % if the chip is slower than hoped | it must work on one core. The second one is a reserve |

The emulator does not tell us whether the real chip is fast enough. The estimate and how it was made are in `HISTORY.md`, milestone 1. If 12
notes of BLOOM do not fit on a real FM-1, that is Ashveen's decision to make, not a detail.

## Settings

**Before the piece** (the START page, section 8): TUNE (DICE, KEYS, FIRST), MODE, SOUND, FORM (KOAN, SONATA, SUITE), AFTER.

**During the piece:** K1 DISTANCE, K2 STEP, K3 REST, K4 GRAIN.

SAVE keeps the settings, the tune and the seed. Nothing is saved otherwise.

## Screens `[PROPOSAL]`

240 by 240. Black, off-white and gray, one warm accent used sparingly. Lots of empty space, small clean type. Every screen has at most four
knob values. Update `words.tsv` (the screen reader) with every screen.

- **START:** the settings above, one per line, SELECT moves and turns. Four knobs for the first four.
- **LISTEN:** approved in a film on 2026-12-17 (`STYLE.md` 8). The lines of the piece, centred, on near black (11 11 11), and nothing else: no name, no time, no marks for the notes. Knob
  values appear when turned and go away by themselves. As filmed, for a screen of 240:
  - A line is 124 wide and 8 high, 22 from one to the next. The gap of a yin line is 20. Six lines fill the middle of the screen, the first one at the bottom.
  - A line fades in over 3.5 s when its card starts. The lines already heard rest in off-white (232 228 218) at 46 %.
  - The current line is amber (236 156 66). Its brightness goes from 45 to 100 % with the loudness of the sound, in dB, smoothed over about half a second and compared with its own average over about 6 s.
    One line hands over to the next in about 2 s.
  - A moving line turns 2.5 s after its card comes back, the gap opening or closing over 5 s.
  - 16 s after the home note the amber lets go over 6 s, and all lines rest at 80 % until the end.
- **KEYS:** appears when TUNE is KEYS. Each note played leaves a mark. PLAY begins.
- **END:** after the last tail, the path the piece took, module by module, and whether to keep it (SAVE).

**A piece as trigrams** `[PROPOSAL]`, Ashveen's idea. Eight trigrams name a piece: one each for sound, mode and form, five for the piece itself (32,768 for each combination). Shown on
the END screen, entered on eight of the sixteen white keys. It gives the piece with STEP and REST at their defaults, since they change the path. A piece grown from KEYS cannot have a code: "fitting
for the fleeting character of it all". Only SAVE can keep it.

The controls in detail are discussed with Ashveen in the design chat first, then settled in the plan of milestone 6.

## Milestones

One per session. Plan first, wait for the go-ahead, build, test, publish, listen. **0 to 4 are done.** `PROGRESS.md` says where 5 stands.

0. **Setup.**

1. **One note.** *Read: sections 4 and 10.* The note player, driven by a table of sounds, with BLOOM and POND as its first two rows, and the
   room. The keys play it, velocity and all, for testing only. A knob moves the note from near to far (section 5). Estimate the processing cost.
   *Listen for:* does POND sound like a drop in a still pond? Compare with the sketch.

2. **The tune on a stage.** *Read: sections 3 (the tune), 5 and 8.* `piece.c` begins: the FIRST tune and its own phrases, STEP, REST, places,
   soft arrivals, the rule about what still rings. DUSK becomes the third row of the table.
   *Listen for:* can you hum it after a minute? Does anything poke you?

   **2b. Two more sounds.** *Read: section 4, all of it.* GLASS and BRONZE, added after milestone 2 was finished (BRONZE has since left the firmware, 2026-12-17: see the list of differences below). A short session of its own, or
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
   and the endings (5d), the seams (5e), the lines and the hand with a fast-forward and a printed path: KOAN, then SONATA (5f), the SUITE (5g),
   and three more sounds (5h). (The order was changed by Ashveen on 2026-12-17: all the modules first.) One session each.
   - **5d. Done 2026-12-18, heard and approved.** *Read: section 7, "Three forms, and the lines", "The openings", "KOAN" and "The last note".* First the four new modules EROSION, DUO, SEA and QUESTION, each
     heard alone like the others. Then the six endings, each heard after one telling of the tune, then after a whole opening (which is a KOAN whose middle line is yin). If it is too much for
     one session, stop between the two. The ways there (WHOLE, BARE...) belong to the endings.
   - **5f.** *Read: section 7, from "Three forms, and the lines" to "SONATA".* The lines replace the old hand of six cards and its weighted path. Print the lines
     with the path, so that each can be checked against the other. Compare with `reference/check.py`.
     The module TUNE is now only the opening STATEMENT, its first visit: the second and third visits built in 5a are no longer used.
   - **5g.** *Read: section 7, "SUITE".* Three hexagrams, each made by the moving lines of the one before. Two new tunes to set up in the middle of a piece, not four.
   - **5h. Done 2026-12-17, ahead of 5d, by Ashveen's order.** *Read: section 4, "SILT, EMBER and HALO".* Three rows and three calibrations. The five older
     sounds did not change at all (notes bit for bit the same). Measured in whole pieces: all three keep the 8 dB rule (at most +7.3 dB); median note level EMBER -33.5 dB, HALO -34.2, SILT -37.6, against -32 for POND and GLASS.
   - All names are provisional: Ashveen will rename sounds and modules once a version works. Keep every name that is shown or spoken in one table, and
     never compare names in the code.
   *Listen for:* whole pieces. Do two of them sound like two pieces?

6. **The instrument.** *Read: section 8.* START, LISTEN, KEYS and END screens, DISTANCE, GRAIN, FORM, AFTER, seeds, saving, the screen reader.

7. **Finishing.** *Read: sections 9 and 11.* The whole checklist, the manual (the one in `app/docs/` is still the template's), the
   screenshot, twenty pieces listened to over a week. Then, and only if Ashveen
   decides so, a conversation about real hardware.

## Comparing with the sketch

```bash
cd reference && gcc -O3 -ffast-math synth.c -o synth -lm
python3 piece.py first 1 0 3        # the FIRST tune, seed 1, Dorian, DUSK. Writes piece.f32
python3 piece.py dice 7 0 2         # a rolled tune, seed 7, Dorian, POND
python3 piece.py first 1 0 4        # the same as the first line, GLASS. 5 is BRONZE, which the firmware no longer has
python3 piece.py dice 7 0 8 KOAN FOG-MIST FLOOR   # a chosen sound (HALO), opening and ending
python3 piece.py dice 7 0 2 SONATA 798897   # chosen lines, from the bottom up: 7 yang, 8 yin, 9 and 6 the same but moving. SUITE takes a few minutes to render
python3 check.py      # composes 1,150 pieces without sound and looks for errors, about two minutes
```

**Where the firmware differs from the sketch on purpose,** by Ashveen's decision. Do not "correct" these. (The sketch was brought up to date on 2026-12-17: the forms, grains from the chosen sound, seven recordings, SILT's level.)

- DICE is version 2, and one tune in three may start an octave lower (`STYLE.md` 3). The sketch still rolls the first version.
- Phrases stand twice as far from the middle, and never close to the one before (`STYLE.md` 5).
- PAIR is 6 dB softer.
- The output is 12 dB louder, the balance being the same.
- 12 voices where the sketch has 32, and waves below -90 dBFS dropped.
- **BRONZE is not in the firmware.** It left the catalogue on 2026-12-17 (Ashveen: "Its overtones jar, and it clashes with the other sounds"); seven sounds remain. The sketch still has it, as its sound 5, and the sketch's numbers for sounds after it differ from the firmware's. The firmware's presets are numbered 0 to 6 in the order of its list (BLOOM, POND, DUSK, GLASS, SILT, EMBER, HALO), that number is what is saved, and a number not in the list loads as BLOOM. The sound no longer receives the tune's pitch classes.
- Its own table of the room's favourite pitches.

Do not commit what it writes. The firmware need not give the same piece as the sketch for the same seed: it must follow the same rules and
sound as good.
