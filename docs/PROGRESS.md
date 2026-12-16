# Progress

## 2026-12-16: milestone 0, setup

**Done.** The repository exists, with the base pinned, the app named, and the music documented. No Petitgrain sound yet: the app is still
the base's template, a plain test synth called PETITGRAIN.

**What works** (all run on the day, in Claude's cloud workspace):

| Check | Result |
|---|---|
| Firmware builds | yes, 88,560 bytes, identity `FM-1_7600`. Never installed on anything |
| Host simulator tests | `basic` 21 ok, `companion` 12 ok, `screens` draws its pictures. 0 FAIL |
| Browser emulator | builds, opens, shows the screen, no script errors |
| The sketch in `reference/` | compiles and makes a whole piece |

**Measured.** The bare template already uses 73,816 bytes of the 344,064-byte pool (about 69 KB of that is the screen's canvas) and 27,972
of the 98,304 bytes of ordinary memory. So the sketch's plan of 288 KB of sound buffers does not fit in the pool alone. See the budgets in
`SPEC.md`. Not measured: how many notes the processor can play at once. That is part of milestone 1.

**Changes made to the template on purpose:** its name, no Bluetooth, and the matching lines in `app/tests/basic.txt`. These are the same
changes as in Pirogue.

**Identity.** `FM-1_76`. Pirogue is 73, Quartic is 74, and 75 is used by other people's firmwares. 76 was not seen in the firmwares we looked
at, which is not a full list: check again before any public release.

**Next:** milestone 1, one note. Plan first, wait for Ashveen's go-ahead.
