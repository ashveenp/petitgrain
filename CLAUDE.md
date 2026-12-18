# Petitgrain: instructions for every session

## What this is

Petitgrain is firmware for the M-VAVE FM-1 synthesizer: a generative ambient piece, made for listening. Each time, it grows a
new piece, a KOAN, a SONATA or a SUITE (about 3, 7 or 20 minutes), from one short tune, in one sound and the grains of that sound.

The music is already designed and was approved by ear in a desktop sketch. **The job is to make the FM-1 play it, not to redesign it.**

Sibling projects on the same base: Pirogue (a groovebox) and Quartic (an improvising quartet), both at github.com/ashveenp.

## What to read

At the start of a session: `git pull` (the guide is sometimes changed outside Claude Code), then `docs/PROGRESS.md` (the state, short), then the current milestone in `docs/SPEC.md`, then only the sections of
`docs/STYLE.md` that the milestone names. STYLE.md is long: do not read all of it each time.

- `docs/STYLE.md` decides how the piece sounds and behaves. It outranks `SPEC.md` on anything musical.
- `docs/HISTORY.md` is the full log of past sessions. Long: never read it through, search it.
- `docs/NEROLI.md` is background. Not needed to build.
- `reference/` is the sketch: `piece.py` decides what happens when, `synth.c` makes the sound. Port the behaviour, not the lines.

## Layout

- `base/`: fm1-base (github.com/charlesvestal/fm1-base), a git submodule pinned to one commit (146c05c). Its own submodule is `base/bsp`.
- `app/`: Petitgrain itself (started from `base/template/`): `app.c`, `app.h`, `fm1.toml`, `words.tsv`, `tests/`, `docs/`.
- `docs/`: `STYLE.md` (the music), `SPEC.md` (the plan), `PROGRESS.md` (the state), `HISTORY.md` (the log), `NEROLI.md` (background).
- `reference/`: the desktop sketch. Its header says how to run it. `check.py` composes many pieces and checks every rule of the form. `demo.py` is for the design chat.
- `scripts/`: `cloud_setup.sh` (installs the tools on a fresh machine), `publish_emulator.sh`.
- `LICENSE` (GPL-3.0), `LICENSING.md` (third-party and ported code).

## Build and test

Run from the repository root. `source ~/.petitgrain_env` first in a fresh shell (it sets `JIELI_TOOLCHAIN`, `AC79_SDK` and
Emscripten; `~/.quartic_env` and `~/.pirogue_env` are the same file). If the tools are missing, run `bash scripts/cloud_setup.sh`.

```bash
python3 base/tools/build.py app                # firmware: app/build/petitgrain.fwsc (never installed by us)
python3 base/tools/build.py app --host         # host simulator: app/build/host/petitgrain_host
for t in app/tests/*.txt; do app/build/host/petitgrain_host $t app/build/host; done   # host tests; any "FAIL" line is a failure
python3 base/tools/build.py app --web          # browser emulator: app/build/emu/
./scripts/publish_emulator.sh                  # builds the emulator and pushes it to the gh-pages branch
```

The emulator is at https://ashveenp.github.io/petitgrain/emu/. Publish it at the end of every milestone.

## Rules

- **Do not add musical ideas.** No new module, effect, sound or rule unless Ashveen asks. Propose it in words first. Minimal and intentional.
- Anything marked `[HEARD]` in STYLE.md was decided by ear. Changing it needs Ashveen's agreement.
- If the chip cannot do something STYLE.md asks for, stop, say so in plain words, and offer choices. Do not quietly simplify.
- Same tune, seed and settings give the same piece, always. Musical decisions have their own random generators, and modules are gone through in a fixed order.
- Licence is GPL-3.0-only. Ported code keeps its original headers and is listed in `LICENSING.md`.
- Never edit files in `base/`. Update the submodule only when Ashveen asks.
- Never install anything on hardware. Development and checks happen in the host simulator and the browser emulator only.
- One milestone, or one part of milestones 5 and 6, per session (see `docs/SPEC.md`). Start it with a plan and wait for Ashveen's go-ahead before writing code.
- Save only on SAVE, never on knob turns.
- Never show or speak the home note: it is the secret of the piece.
- `app/tests/basic.txt` was adapted from the template (name, no Bluetooth), the same way as Pirogue's.
- Do not edit the template's tests or code to make something pass without asking, unless the change follows directly from a decision in SPEC.md or STYLE.md.
- Commit on `main` or the session's branch as Ashveen directs; push; do not open a pull request unless asked.
- At the end of a session: put the detailed log at the top of `docs/HISTORY.md`, then bring `docs/PROGRESS.md` up to date by changing it, not by adding to it. It must stay under 900 words.
- All names of sounds and modules are provisional. Keep each shown or spoken name in one table, and never compare names in the code.

## Who decides what

Ashveen decides. He designs the music with Claude in a separate chat (claude.ai), which writes what he approved into `STYLE.md`, `SPEC.md` and the sketch.
Planning and programming are yours: where a document seems to dictate how to code something, treat that as a suggestion.

## Working with Ashveen

Ashveen is a beginner at programming and git. Explain in plain language and define each technical word the first time. Ask before
anything that is hard to undo. Describe sound changes in musical terms (darker, softer, further away), not only in numbers.
Ashveen judges by ear, and is usually right about what is wrong: measure before explaining it away.
At the end of every milestone, publish the emulator and ask Ashveen to listen to it, saying what to try and what to listen for.

## Saving quota

Do not read all of `base/`. Read only the files the task needs (start from `base/template/README.md` and
`base/README.md`'s tables; use search). Keep sessions short and focused on one milestone.
