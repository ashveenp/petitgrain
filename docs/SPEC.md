# Petitgrain: the plan

Version 1.4, 2026-12-18. `STYLE.md` decides the music. This file decides the machine: how it is built, its screens and controls, and in
what order. Where a section number is given, it is a section of `STYLE.md`.

## What it is

Switch it on, choose or keep the settings, press PLAY, and listen to a piece that has never existed before. Or leave three to eight
notes on the keys first, and it grows from those. After about 3, 7 or 20 minutes (KOAN, SONATA, SUITE) it arrives at its last note and stops.

## How it is built

**Three parts, kept apart:**

| Part | What it does | Rules |
|---|---|---|
| `app/piece.c`, `piece.h` | Decides: tunes, palette, phrases, lines, hand, path, modules, seams. Produces a stream of notes and grains, a little ahead of time | No screen, no sound, no platform calls. Can be tested on a computer, a whole piece in under a second |
| `app/synth.c`, `synth.h` | Sounds: notes, grains, echo, room | Knows nothing about modules or tunes |
| `app/app.c` | Screen, keys, knobs, saving, and the clock that feeds one to the other | |

The path (which cards, in which order) depends only on the lines and the form's dice, so it can be decided whole, before the first note. The notes and grains
themselves are grown **one module ahead**, not all at once: a SONATA is up to about 400 notes and 2,600 grains, a SUITE 800 and 7,300, and a turn of PACE must reach what
has not been decided yet.

**Separate random generators inside `piece.c`,** so that one kind of decision never disturbs another: the notes, the modules, the grains, and
from 5g the lines and the form. Another, in `synth.c`, for anything that is not a musical decision.

## Budgets

| | Available | Plan |
|---|---|---|
| Memory | 464 KB in one budget, since the packed layout was switched on (Ashveen's decision, milestone 1) | seven grain recordings of 2 s (151 KB), the echo (72 KB), the room (65 KB, 16 bits), the screen's canvas (69 KB), 12 notes (13 KB). About 40 KB free after 5d: the rest of 5 and all of 6 must fit in it |
| Notes at once | 12 | the quietest goes when they run out |
| Grains at once | 16 | 11 at most so far |
| Processor | one core, estimated: 12 low BLOOM notes take 59 % at best, 99 % if the chip is slower than hoped | it must work on one core. The second one is a reserve |

The emulator does not tell us whether the real chip is fast enough. The estimate and how it was made are in `HISTORY.md`, milestone 1. If 12
notes of BLOOM do not fit on a real FM-1, that is Ashveen's decision to make, not a detail.

## Settings

**Before the piece** (the START page, section 8): TUNE (DICE, KEYS, FIRST), MODE, SOUND, FORM (KOAN, SONATA, SUITE), AFTER.

**During the piece:** K1 LIGHT, K2 ROOM, K3 ECHO, K4 PACE, eight values each, the 4th by default. They replace DISTANCE, STEP, REST and GRAIN.

SAVE keeps the settings, the tune and the seed. Nothing is saved otherwise. How many pieces it holds, and whether it keeps the four knobs, is still to be decided.

## Screens `[PROPOSAL]`

240 by 240. Black, off-white and gray, one warm accent used sparingly. Lots of empty space, small clean type. Every screen has at most four
knob values. Update `words.tsv` (the screen reader) with every screen. **No screen
and no word ever names the home note.**

- **START:** the settings above, one per line, SELECT moves and turns. Four knobs for the first four.
- **LISTEN:** approved in a film on 2026-12-17 (`STYLE.md` 8). The lines of the piece, centred, on near black (11 11 11), and nothing else: no name, no time, no marks for the notes. A knob
  shows its trigram, its name and its value while it is turned, then they go away by themselves. As filmed, for a screen of 240:
  - A line is 124 wide and 8 high, 22 from one to the next. The gap of a yin line is 20. Six lines fill the middle of the screen, the first one at the bottom.
  - A line fades in over 3.5 s when its card starts. The lines already heard rest in off-white (232 228 218) at 46 %.
  - The current line is amber (236 156 66). Its brightness goes from 45 to 100 % with the loudness of the sound, in dB, smoothed over about half a second and compared with its own average over about 6 s.
    One line hands over to the next in about 2 s.
  - A moving line turns 2.5 s after the other card of its pair begins, the gap opening or closing over 5 s.
  - SUITE, approved in a film on 2026-12-18: three figures side by side, left to right. A line is 60 wide and 6 high, 18 from one to the next, yin gap 10, 16 between two figures.
    The finished figures rest at 30 %. At the end each figure shows its lines as they turned.
  - 16 s after the home note the amber lets go over 6 s, and all lines rest at 80 % until the end.
- **KEYS:** appears when TUNE is KEYS. Each note played leaves a mark. PLAY begins.
- **END:** after the last tail, the path the piece took, module by module, and whether to keep it (SAVE).

**A piece as trigrams** `[PROPOSAL]`, Ashveen's idea. Eight trigrams name a piece: one each for sound, mode and form, five for the piece itself (32,768 for each combination). Shown on
the END screen, entered on eight of the sixteen white keys. The four knobs never change the piece, so the code always gives the same one. A piece grown from KEYS cannot have a code: "fitting
for the fleeting character of it all". Only SAVE can keep it.

What is still open (the buttons, before and after a piece, SAVE, the codes) is settled with Ashveen in the design chat before milestone 6c: `STYLE.md` 8, the end.

## Milestones

One per session. Plan first, wait for the go-ahead, build, test, publish, listen. `PROGRESS.md` says where we are. How the finished ones went is in `HISTORY.md`.

**Done and heard:** 0 setup, 1 one note, 2 the tune on a stage, 3 the engine (dice, palette, phrases, counter-motif), 4 the grains, 5a to 5c the modules,
5d the openings and endings as they were on 2026-12-17, and three more sounds, SILT, EMBER and HALO. 5e is built (CANOPY, CROWD, LAST, MEETING and the changes above).

**Renumbered on 2026-12-18,** so that the letters follow the order of work. Before that date, in `HISTORY.md` and in comments in the code, 5e meant the seams (now 5f), 5f the lines (now 5g), 5g the SUITE (now 5h) and 5h the three sounds (done).

5. **The modules and the form.** *Read: section 7, only the parts named below.* In this order:
   - **5e, built 2026-12-18, waiting for Ashveen's ears. The rest of the vocabulary.** *Read: "The sixteen cards" (CANOPY), "The eight openings", "The eight endings".* It changes what 5d built, so it comes first, while that is fresh.
     - New: the card CANOPY, the opening CROWD, the endings LAST and MEETING.
     - Changed: EROSION (holes, no grains), FLOOR and GRAINS, and what follows the home note in every ending.
     - Gone: the separate way home, its six ways and its odds.
     - The koan by hand stays the way to hear them: 8 beginnings, 16 cards, 8 endings.
     *Listen for:* is home clear after FLOOR's last note? Do the eight endings close in different ways?
   - **5f. The seams.** *Read: "Blurring the seams".* Between an opening, a card and an ending, the koan by hand is enough to hear them.
     *Listen for:* can you spot them? Does a yin ending come out of silence after RAIN?
   - **5g. The lines.** *Read: "The lines", "KOAN", "SONATA", "The same for all three".* The pairs, the lines cast by the dice, the hand, the two climbs, with a fast-forward. Print the lines with
     the path, so that each can be checked against the other. `reference/check.py` shows which rules to check, and how, from the path alone.
     The path no longer looks at the clock, so there is no length to aim at, no card is played a third time, and all of it can be decided when PLAY is pressed.
     *Listen for:* whole SONATAS. Does the second climb feel like a return, or a repeat?
   - **5h. The SUITE.** *Read: "SUITE".* Three hexagrams, each made by the moving lines of the one before. A new tune to set up in the middle of a piece, twice.

6. **The instrument.** *Read: section 8.* Too much for one session, so in three parts:
   - **6a. The four knobs:** LIGHT, ROOM, ECHO, PACE. They replace DISTANCE. Measure what LIGHT costs the processor, and that a click glides.
   - **6b. The lines on the screen:** LISTEN, for the three forms, with the knobs' trigrams. Everything in it is approved in films.
   - **6c. Before and after:** START, KEYS and END, FORM, MODE, AFTER, seeds, SAVE, the buttons, the screen reader. **It waits for the design chat** (the open questions at the end of section 8).

7. **Finishing.** *Read: sections 9 and 11.* The whole checklist, the manual (the one in `app/docs/` is still the template's), the
   screenshot, twenty pieces listened to over a week. Then, and only if Ashveen decides so, a conversation about real hardware.

All names are provisional: Ashveen will rename sounds and modules once a version works. Keep every name that is shown or spoken in one table, and never compare names in the code.

## Comparing with the sketch

```bash
cd reference && gcc -O3 -ffast-math synth.c -o synth -lm
python3 piece.py first 1 0 3        # the FIRST tune, seed 1, Dorian, DUSK. Writes piece.f32
python3 piece.py dice 7 0 7         # a rolled tune, HALO. A sound's number is the firmware's preset plus one
python3 piece.py dice 7 0 2 SONATA 798897                # chosen lines, from the bottom up: 7 yang, 8 yin, 9 and 6 the same but moving. A SUITE takes a minute or two to render
python3 piece.py dice 7 0 2 KOAN 788 CROWD STILL LAST    # a chosen opening, card and ending. LIGHT=8 ROOM=1 ECHO=6 PACE=2 turn the knobs
python3 check.py                    # composes 1,150 pieces without sound and checks every rule of the form
```

**Where the firmware differs from the sketch on purpose,** by Ashveen's decision. Do not "correct" these. (The sketch was brought up to date on 2026-12-18: the pairs, the openings and endings, the two climbs, the
knobs, BRONZE out.)

- DICE is version 2, and one tune in three may start an octave lower (`STYLE.md` 3). The sketch still rolls the first version.
- Phrases stand twice as far from the middle, and never close to the one before (`STYLE.md` 5).
- PAIR is 6 dB softer.
- REST is 12 s, the sketch's 12.5.
- The output is 12 dB louder, the balance being the same.
- 12 voices where the sketch has 32, and waves below -90 dBFS dropped.
- Its own table of the room's favourite pitches.

Do not commit what it writes. The firmware need not give the same piece as the sketch for the same seed: it must follow the same rules and
sound as good.
