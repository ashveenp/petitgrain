# Progress

The state of things now. Keep this file short (under 900 words). The full log of every session is in `HISTORY.md`.

**Now: 5e is built and was heard; three fixes wait for his ears again.** Next, in a new session: 5f, the seams (plan first, then wait).

**The design moved after 5d** (2026-12-18, `STYLE.md` 7 and 8): yin and yang pairs, two climbs of the lines that never look at the clock, the knobs LIGHT, ROOM, ECHO and PACE. 5e built the vocabulary; the rest comes in 5g and 6.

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
| 5e | CANOPY, CROWD, LAST, MEETING; EROSION with holes and no grains; FLOOR, GATHERING and GRAINS as the sketch has them; the six ways home deleted | yes, then three fixes (see below): **not heard again** |

**The emulator** (https://ashveenp.github.io/petitgrain/emu/) lets Ashveen build a KOAN by hand: K1 the beginning (8 and NONE), K2 the card between (16 and NONE), K3 the ending (8), all in the sketch's vocabulary. PRESET picks the sound; STEP and REST are fixed (1.45, 12 s); ALGO and K4 do nothing. PLAY plays the koan once, and it stops by itself. While it plays only PLAY answers.

## Left in milestone 5

One part per session (details in `SPEC.md`): **5f** the seams, **5g** the lines (KOAN, then SONATA), **5h** the SUITE. Then 6a, 6b, 6c.

## Measured

- **Memory free:** 40,136 B with the packed layout (5e cost 48 B). The build keeps 8 KB spare besides.
- **Processor:** an estimate only: 59 % of one core at best for 12 low BLOOM notes, 99 % if the chip is slower. 10 grains add 10 %.
- **Tests:** all pass (`basic`, `companion`, `synth`, `piece`, `grains`, `screens`, `preset_range`), and `app/tests/ending_check.c` (1,260 runs, 245 koans by hand; home to the end of a koan 32 to 42 s).
- **5e:** the 8 dB rule holds in all eight endings (at most 7.2 dB) and in CANOPY (3.8). **CROWD does not:** 7.2 dB BLOOM, 10.3 EMBER and HALO (its closing tune against a quiet crowd). It fills the 12 voices. The ear decides.
- **After listening (2026-12-18):** the seven sounds are now all within -35.2 to -35.7 dB K-weighted (`SOUND_TRIM_DB`; before, -33.1 to -37.1). FLOOR's grain pedal is 17 s and 4 dB softer. CROWD's late notes no longer get louder as they come closer.
- **Presets:** 0 BLOOM ... 6 HALO in that order (POND, DUSK, GLASS, SILT, EMBER), saved as the number.

## Temporary, to be removed

- The test screen and the K1, K2, K3 choice of a koan: useful until the lines are cast (5g), gone at the latest in 6c. `piece_only` and its lists stay for `piece_check.c` and `ending_check.c`.
- Mode and home note are fixed at Dorian and E (6c). DISTANCE: LIGHT, ROOM, ECHO and PACE replace it (6a).
- `tune_dice_old` and `tune_first` in `piece.c` serve comparisons with the sketch (the old DICE goes).

## Open questions

- **Low home notes:** TIDE's lowest note and the endings' low home note (step -6) fall below E2 for some home notes (C to D sharp): 6c.
- **Left for 5g:** a new piece must not repeat the last piece's opening or ending (a new seed is taken).
- **Only a real FM-1 can tell** if 12 BLOOM notes are too much for one core, and the packed memory layout was never run on one. **Not heard:** KEYS, the counter-motif's choice.
- **Design chat, before 6c:** the buttons while a piece plays, before and after a piece, what SAVE holds, trigram codes. **The 8 dB rule** breaks now and then, by up to 1.4 dB: Ashveen said not to lower phrases.
- **Before any public release:** check `FM-1_76` is free, write the manual (`app/docs/MANUAL.md` is the template's), make the screenshot `app/fm1.toml` names.

## Traps for what comes next

- **The home note is not always "the last two notes".** In FLOOR the tune goes on after it, in GRAINS grains play it first. `piece_home_at()` says when the first home note sounds; from then the stage lets home notes through (`surface()`). Seams (5f) must keep home hidden, in grains too (no veil towards it), and leave the ending's tail alone (32 to 45 s).
- **AFTERTHOUGHT:** nothing may fill its 17 to 19 s. **EMBER's overtones outlive its tone:** "the quietest voice goes first" must look at the whole note.
- **SUITE** sets up a new tune, palette and phrases twice in the middle of a piece.
