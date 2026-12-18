# Progress

The state of things now. Keep this file short (under 900 words). The full log of every session is in `HISTORY.md`.

**Now: 5e, the rest of the vocabulary** (renumbered, see `SPEC.md`). Plan first, then wait for Ashveen. Everything built so far is heard and approved.

**The design moved after 5d** (2026-12-18, `STYLE.md` 7 and 8, heard in the sketch):

- Eight openings, sixteen cards, eight endings, in yin and yang pairs. New: CANOPY, CROWD, LAST, MEETING. EROSION loses its grains, the six ways home go, each ending has its own close.
- A moving line turns its card into the other of its pair. A KOAN's middle line is always a card, or both of a pair if it moves.
- The path: two climbs of the lines, never looking at the clock.
- The knobs of a playing piece: LIGHT, ROOM, ECHO, PACE. The home note is never shown.

## Done and heard

| Milestone | What | Heard |
|---|---|---|
| 0 to 2b | Setup. The note player, echo and room. The tune on a stage. BLOOM, POND, DUSK, GLASS | yes |
| 3 | DICE (version 2), KEYS as a function, phrases, counter-motif | yes, except KEYS, which has no screen yet |
| 4 | Grains, wider stereo places | yes |
| 5a, 5b | 13 modules: TUNE, WANDER, ASK, DUST, DOUBLE, COUNTER, SEED, MIST, STILL, DEEP, CLIMB, STRANGER, PAIR | yes |
| 5c | TIDE, SHOAL, HAZE, RAIN | yes |
| - | SILT, EMBER, HALO as presets 4 to 6 | yes |
| 5d | EROSION, DUO, SEA, QUESTION; the six endings; the six ways home; a koan built by hand with K1, K2, K3 | yes: "many many koans, all fine" |
| - | BRONZE out. Grains cut from the chosen sound at PLAY | yes |

**The emulator** (https://ashveenp.github.io/petitgrain/emu/) lets Ashveen build a KOAN by hand: K1 the beginning, K2 the card between, K3 the ending, all with the vocabulary of 5d; NONE is possible for the first two. PRESET picks the sound; STEP and REST are fixed (1.45, 12 s); ALGO and K4 do nothing. PLAY plays the koan once, and it stops by itself. While it plays only PLAY answers.

## Left in milestone 5

One part per session, in this order (details in `SPEC.md`): **5e** the rest of the vocabulary, **5f** the seams, **5g** the lines (KOAN, then SONATA), **5h** the SUITE. Then 6a, 6b, 6c.

## Measured

- **Memory free:** 40,184 B with the packed layout (5d cost 128 B). The build keeps 8 KB spare besides.
- **Processor:** an estimate only: 59 % of one core at best for 12 low BLOOM notes, 99 % if the chip is slower. 10 grains add 10 %.
- **Tests:** all pass (`basic`, `companion`, `synth`, `piece`, `grains`, `screens`, `preset_range`), and `app/tests/ending_check.c` (1,932 runs).
- **5d:** the 8 dB rule holds everywhere (at most 7.6 dB, BLOOM). SEA reaches the 12 voices and cuts the quietest in 0 to 8 strikes of its 104 s (SHOAL 65, RAIN 51 in 3 minutes).
- **Presets:** 0 BLOOM, 1 POND, 2 DUSK, 3 GLASS, 4 SILT, 5 EMBER, 6 HALO, saved as that number.

## Temporary, to be removed

- The test screen and the K1, K2, K3 choice of a koan: useful until the lines are cast (5g), gone at the latest in 6c. `piece_only` and its lists stay for `piece_check.c` and `ending_check.c`.
- Mode and home note are fixed at Dorian and E (6c).
- `tune_dice_old` and `tune_first` in `piece.c` serve comparisons with the sketch. FIRST stays as a setting, the old DICE does not.
- DISTANCE: LIGHT, ROOM, ECHO and PACE replace it (6a).

## Open questions

- **Low home notes:** TIDE's lowest note and the endings' low home note (step -6) fall below E2 for some home notes (C to D sharp): 6c.
- **Left for 5g:** a new piece must not repeat the last piece's opening or ending (a new seed is taken).
- **12 BLOOM notes may be too much for one core:** only a real FM-1 can tell (7).
- **Never run on a real FM-1:** the packed memory layout. **Not heard:** KEYS and the counter-motif's choice.
- **Design chat, before 6c:** the buttons while a piece plays, before and after a piece, what SAVE holds, trigram codes.
- **The 8 dB rule** breaks now and then, by up to 1.4 dB: Ashveen said not to lower phrases.
- **Before any public release:** check `FM-1_76` is free, write the manual (`app/docs/MANUAL.md` is the template's), make the screenshot `app/fm1.toml` points to (`docs/img/screen-playing.png`).

## Traps for what comes next

- **The home note is not always "the last two notes".** In FLOOR the tune goes on after it, in GRAINS the grains play it first. `piece_home_at()` says when the first home note sounds; from then the stage lets home notes through (`surface()`). Seams (5f) must keep home hidden, in grains too (no veil towards it), and leave the ending's tail alone (32 to 45 s).
- **AFTERTHOUGHT:** nothing may fill its 17 to 19 s (no veil, thread or long comet).
- **EMBER's overtones outlive its tone.** "The quietest voice goes first" must look at the whole note.
- **SUITE** sets up a new tune, palette and phrases twice in the middle of a piece.
