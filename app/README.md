# Petitgrain, the app

| File | What |
| --- | --- |
| `piece.c`, `piece.h` | Decides the music: tunes, phrases, modules, openings and endings. No screen, no sound |
| `synth.c`, `synth.h` | Makes the sound: notes, grains, echo, room |
| `piece_cal.h`, `grain.h` | Measured tables, and what the two share |
| `app.c`, `app.h` | Screen, keys, knobs, saving, and the clock that feeds one to the other |
| `fm1.toml` | Build and site settings |
| `words.tsv` | The screen reader's words |
| `tests/` | Host tests (`.txt`) and checks that run on a computer (`.c`, `.py`; each says at its top how to run it) |
| `docs/MANUAL.md`, `site/`, `web/` | The manual and the site. Still the template's |

How to build and test: `CLAUDE.md`, at the root. Started from `base/template/`, whose `README.md` explains releases and the site.
