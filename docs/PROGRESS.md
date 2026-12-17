# Progress

The state of things now. Keep this file short (under 900 words). The full log of every session is in `HISTORY.md`.

**Now:** three changes before 5d (Ashveen's order, 2026-12-17): SILT, EMBER and HALO in (done); grains cut from the chosen sound (done, not yet heard); BRONZE out (done, 2026-12-17). SILT louder, plain preset numbers, grains from the chosen sound: all heard, "everything sounds great". Then **5d.** Plan first, wait for the go-ahead.

## Done and heard

| Milestone | What | Heard |
|---|---|---|
| 0, 1 | Setup. The note player, echo and room. BLOOM and POND | yes |
| 2, 2b | The tune on a stage. DUSK, GLASS (BRONZE too, then out) | yes |
| 3 | DICE (version 2), KEYS as a function, phrases, counter-motif | yes, except KEYS, which has no screen yet |
| 4 | Grains, wider stereo places | yes |
| 5a, 5b | 13 modules: TUNE, WANDER, ASK, DUST, DOUBLE, COUNTER, SEED, MIST, STILL, DEEP, CLIMB, STRANGER, PAIR | yes |
| 5c | TIDE, SHOAL, HAZE, RAIN | yes: "everything sounds great" |
| 5h | SILT, EMBER, HALO as presets 4 to 6 (done early, 2026-12-17), SILT 4 dB louder | yes |
| - | BRONZE out (Ashveen, 2026-12-17). Presets 0 to 6, saved as their number | n/a |
| - | Grains cut from the chosen sound, made at PLAY (Ashveen's change, 2026-12-17) | yes: every sound, HAZE in each. A module feeling different in each sound is wanted |

The emulator plays those 17 in turn, or one alone: https://ashveenp.github.io/petitgrain/emu/

## Left in milestone 5

One part per session, in Ashveen's order. Details in `SPEC.md`, music in `STYLE.md` 7.

- **5d, openings and endings:** the modules EROSION, DUO, SEA and QUESTION, then the ways home and the six endings. Until the hand exists, the piece needs a simple way to say which modules were played.
- **5e, the seams.**
- **5f, the hand and the dice,** with a fast-forward and a printed path, checked on 400 pieces. STRANGER is never dealt when the tune has no held-back note.
- **5g, the three lengths:** STANDARD, MINIATURE, LONG.

Openings and endings were designed and approved in the sketch on 2026-12-17. The firmware does not have them yet.

## Measured

- **Memory free:** 40,312 B, with the packed layout, after BRONZE left (40,184 B after 5c). The build keeps 8 KB spare besides.
- **Processor:** an estimate only, at best 59 % of one core for 12 low BLOOM notes, 99 % if the chip is slower than hoped. 10 grains at once add 10 %. After 5c the peaks are the same: 12 notes (SHOAL, RAIN, TIDE as PAIR), 10 grains (HAZE).
- **Tests:** all pass (`basic`, `companion`, `synth`, `piece`, `grains`, `screens`, `preset_range`).
- **Presets:** 0 BLOOM, 1 POND, 2 DUSK, 3 GLASS, 4 SILT, 5 EMBER, 6 HALO; the number is what is saved. SILT, EMBER, HALO keep their first `piece_cal.h` rows (measuring again moves them 1 dB: noise).

## Temporary, to be removed

- The test screen and the MODULE list on the ALGO knob (milestone 6). PRESET picks the sound.
- Mode and home note are fixed at Dorian and E (milestone 6).
- `tune_dice_old` and `tune_first` in `piece.c` serve comparisons with the sketch. FIRST stays as a setting, the old DICE does not.

## Open questions

- **5c was heard** ("everything sounds great"). Left as they are: SHOAL's early-ending notes, RAIN about 5 dB louder in BLOOM. A module quieter or louder in some sounds is by design.
- **TIDE's lowest note** is below E2 for home notes C and C sharp. Milestone 6.
- **12 BLOOM notes may be too much for one core.** Only a real FM-1 can tell. Ashveen decides, milestone 7.
- **The packed memory layout** has never run on a real FM-1: suspect it first.
- **Not heard yet:** KEYS and the counter-motif's choice are proposals. LONG, a 54-minute demo, is not judged.
- **SILT in RAIN:** its tone takes 1.64 s to arrive and RAIN's notes are short. SILT is now level with the others (+8 dB, median note -33.5 dB).
- **The 8 dB rule** is broken now and then, by up to 1.4 dB. Ashveen said not to lower phrases for it.
- **Before any public release:** check `FM-1_76` is free, write the manual (`app/docs/MANUAL.md` is the template's), make the screenshot `app/fm1.toml` points to (`docs/img/screen-playing.png`).

## Traps for what comes next

- **The home note is not always "the last two notes".** In FLOOR the tune goes on after it, in GRAINS the grains play it first. Rules that spare the ending must ask: is this the home note, and has the ending begun? (The sketch's `HOME_AT`.) An arrival of 3 s or more (FLOOR) is kept in every sound.
- **AFTERTHOUGHT:** nothing may fill its 17 to 19 s. No veil, no thread, no comet beyond the short one.
- **SEA** holds two low notes for 104 s: watch the voices and the 8 dB rule.
- **EMBER's overtones outlive its tone.** "The quietest voice goes first" must look at the whole note.
- **LONG** sets up a new tune, palette and phrases four times in the middle of a piece.
- A new seed must not give the same shape or the same ending as the piece before.
