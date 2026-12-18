# Progress

The state of things now. Keep this file short (under 900 words). The full log of every session is in `HISTORY.md`.

**Now: 5e, the seams.** Plan first, then wait for Ashveen. 5d was heard ("many many koans, all fine"). Everything built so far is approved.

**From the design chat (2026-12-17):** KOAN, SONATA and SUITE replace MINIATURE, STANDARD and LONG; lines cast as in the Yi King decide the path and are the screen while a piece plays (`STYLE.md` 7, 8). Approved in the sketch, built in 5f, 5g and 6.

## Done and heard

| Milestone | What | Heard |
|---|---|---|
| 0, 1 | Setup. The note player, echo and room. BLOOM and POND | yes |
| 2, 2b | The tune on a stage. DUSK, GLASS (BRONZE too, then out) | yes |
| 3 | DICE (version 2), KEYS as a function, phrases, counter-motif | yes, except KEYS, which has no screen yet |
| 4 | Grains, wider stereo places | yes |
| 5a, 5b | 13 modules: TUNE, WANDER, ASK, DUST, DOUBLE, COUNTER, SEED, MIST, STILL, DEEP, CLIMB, STRANGER, PAIR | yes |
| 5c | TIDE, SHOAL, HAZE, RAIN | yes |
| 5h | SILT, EMBER, HALO as presets 4 to 6, SILT 4 dB louder | yes |
| 5d | EROSION, DUO, SEA, QUESTION; the six endings; the six ways home; a koan built by hand with K1, K2, K3 | yes: "many many koans, all fine" |
| - | BRONZE out. Presets 0 to 6, saved as their number. Grains cut from the chosen sound at PLAY | yes |

**The emulator** (https://ashveenp.github.io/petitgrain/emu/) lets Ashveen build a KOAN by hand (his idea, 2026-12-18): K1 the beginning (NONE, STATEMENT, FOG MIST, FOG HAZE, DUET, SEA, QUESTION, EROSION), K2 the card between (NONE and the 15 cards, all allowed), K3 the ending (six). They go round. PRESET picks the sound; STEP and REST are fixed (1.45, 12 s); ALGO and K4 do nothing. PLAY plays the koan once, and it stops by itself. While it plays only PLAY answers. The way home follows the beginning (WHOLE after a FOG, TOGETHER after a DUET, else BARE).

## Left in milestone 5

One part per session, in Ashveen's order. Details in `SPEC.md`, music in `STYLE.md` 7.

- **5e, the seams.**
- **5f, the lines and the hand:** KOAN, then SONATA, with a fast-forward and a printed path, checked on 400 pieces. STRANGER is never dealt when the tune has no held-back note.
- **5g, the SUITE.**

## Measured

- **Memory free:** 40,184 B with the packed layout (5d cost 128 B). The build keeps 8 KB spare besides.
- **Processor:** an estimate only: 59 % of one core at best for 12 low BLOOM notes, 99 % if the chip is slower. 10 grains add 10 %. Peaks unchanged.
- **Tests:** all pass (`basic`, `companion`, `synth`, `piece`, `grains`, `screens`, `preset_range`), and `app/tests/ending_check.c` (1,932 runs).
- **5d:** the 8 dB rule holds everywhere (at most 7.6 dB, BLOOM). SEA reaches the 12 voices and cuts the quietest in 0 to 8 strikes of its 104 s (SHOAL 65, RAIN 51 in 3 minutes).
- **Presets:** 0 BLOOM, 1 POND, 2 DUSK, 3 GLASS, 4 SILT, 5 EMBER, 6 HALO; the number is what is saved.

## Temporary, to be removed

- The test screen and the K1, K2, K3 choice of a koan (replaced in 5f and 6). `piece_only` and its list of endings and ways stay for `piece_check.c` and `ending_check.c`.
- Mode and home note are fixed at Dorian and E (milestone 6).
- `tune_dice_old` and `tune_first` in `piece.c` serve comparisons with the sketch. FIRST stays as a setting, the old DICE does not.

## Open questions

- **Low home notes:** TIDE's lowest note and the endings' low home note (step -6) fall below E2 for some home notes (C to D sharp): milestone 6.
- **Left for 5f:** after STATEMENT a KOAN's yin middle is a card (the koan by hand goes straight home); the ending is drawn from all six (the last line says yin or yang); a new piece must not repeat the last piece's opening or ending (a new seed is taken).
- **12 BLOOM notes may be too much for one core:** only a real FM-1 can tell (milestone 7).
- **Never run on a real FM-1:** the packed memory layout. **Not heard:** KEYS and the counter-motif's choice.
- **Listener's controls** and SAVE: design chat, before milestone 6.
- **The 8 dB rule** breaks now and then, by up to 1.4 dB: Ashveen said not to lower phrases.
- **Before any public release:** check `FM-1_76` is free, write the manual (`app/docs/MANUAL.md` is the template's), make the screenshot `app/fm1.toml` points to (`docs/img/screen-playing.png`).

## Traps for what comes next

- **The home note is not always "the last two notes".** In FLOOR the tune goes on after it, in GRAINS the grains play it first. `piece_home_at()` says when the first home note sounds; from then the stage lets home notes through (`surface()`). Seams (5e) must keep home hidden and leave the ending's 28 to 38 s tail alone.
- **AFTERTHOUGHT:** nothing may fill its 17 to 19 s (no veil, thread or long comet).
- **EMBER's overtones outlive its tone.** "The quietest voice goes first" must look at the whole note.
- **SUITE** sets up a new tune, palette and phrases twice in the middle of a piece.
