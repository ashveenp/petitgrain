# Progress

## 2026-12-16, night: milestone 2b, GLASS and BRONZE

**Done, waiting for Ashveen's ears.** The firmware has five sounds: BLOOM, POND, DUSK, GLASS, BRONZE. PRESET cycles through all five, and PLAY tells the FIRST tune in any of them. The emulator is published.

**BLOOM, POND and DUSK did not change.** Proof: a fixed set of strikes (9 notes, 4 modes, 3 sounds, 30 s each, every output sample hashed) gave the same fingerprint (`263ae124`) before and after. The piece's own events (`piece_check`, 3 sounds, 3 seeds) are also identical to before.

**What was built.**
- `app/synth.c`: a sound may now carry a short list of waves instead of the old fields (`waves` in the sound's row). BLOOM, POND and DUSK have none, so they take the old path, untouched. GLASS has six lines (1, 2, 3, 7, 11, 14 times the note; 7, 11 and 14 tremble, a phase swing of 0.9 radian, 2.88 times a second, applied once per 32-sample step). BRONZE has five (the tone and four notes of the tune, 16, 24, 31 and 37 semitones up: the nearest note of the tune within 6 semitones, preferring one this strike lacks, never the home note except when the note struck is itself the home note). Values are the sketch's (`reference/synth.c`, `STYLE.md` 4). The rules live in the row, not in code branches: BRONZE 2.5 dB quieter, muffled below C4 (tone 0.1 dB, overtones 0.28 dB a semitone) and later (twice as late an octave and a quarter down), overtones weaker as notes rise; GLASS's octave weaker above A3; both dark (0.25 dB a semitone above A3) and both "quick" (a flag in the row, `synth_quick()`).
- `synth_strike` has a new input, `tune`: twelve bits, one pitch class each (bit 0 = C). Only BRONZE reads it. `piece.c` makes it from the tune's palette (the steps the tune uses, never a held-back one) and sends it with every note (`pev_t.tune`). The keys' test notes pass the seven notes of E Dorian.
- `piece.c`: "anything that is not POND is DUSK" is now `synth_quick(sound)`. POND and DUSK behave as before, GLASS and BRONZE go with POND.
- `piece_cal.h`: two new rows, measured by `synth_cal.c` (which now runs every sound).
- Tests: `synth.txt` (the PRESET cycle is five long, so BLOOM needs more presses; GLASS and BRONZE blocks added: waves, ring, level), `piece.txt` (PLAY in GLASS and BRONZE), `words.tsv` (GLASS, BRONZE). The computer tools `synth_play.c` (takes the tune's bits as an optional last argument), `synth_check.c` and `piece_check.c` follow the new signature. The template's own tests were not touched.

**Checks.** Host tests: basic 21, companion 12, synth 38, piece 35, 0 FAIL. Firmware builds. The same seed gives the same piece in both new sounds (5 seeds each). The loudness rule of `STYLE.md` 5 (no phrase peaks more than 8 dB over the median note) holds: GLASS worst 4.4 dB, BRONZE worst 6.1 dB (BLOOM 4.9, POND 6.9, DUSK 6.3). Median note level: GLASS -33.5 dB, BRONZE -37.7 dB (POND -34.0), so BRONZE sits about 3.5 dB under POND, as the sketch's own LUFS table says (-34.4 against -31.0).

**Compared with the sketch** (`first 1 0 4` and `first 1 0 5` MINIATURE, notes only, no grains, played through `synth.c`): whole piece -34.8 dB (sketch) and -35.1 (firmware) for GLASS, -38.3 and -38.8 for BRONZE; peaks -17.5 and -17.7, -21.4 and -22.6; the shape of the loudness over time correlates 0.95 for both. Single notes match within about 0.5 dB. Notes above A3 played through `synth_play` come out 1 to 3 dB quieter, because the sketch's note list already has the dark lowering in it and the synth applies it again (a test artefact: the firmware's piece applies it once). One stretch differs: in GLASS's last 30 s the firmware is 4 to 5 dB louder than the sketch. I chased it: it is two low notes an octave apart (E2 and E3) whose waves share one frequency exactly, and their level depends on the dice (random starting phases), in the sketch as much as here (ten different dice: the pair swings between -39 and -49 dB in the firmware, -39 and -45 in the sketch). It is not a fault, but it is something to hear: GLASS's home-note octaves can swell or hush from one piece to the next.

**Memory and processor.** Packed layout, free 54,164 B (was 55,844, so the new sounds took 1,680 B: eight bytes more in each of 192 wave slots). Sine waves at once in the sketch's GLASS piece: busiest 27, average 12.4; BRONZE 25 and 10.6 (BLOOM 66 and 27, POND 30 and 12 by the same count). 12 notes of GLASS are 72 waves at most, BRONZE 60, both under BLOOM's worst case (117). The tremble costs one sine call per trembling wave every 32 samples. As before, processor figures are lower bounds from instruction counts, not measurements.

**Not done on purpose.** The last note, STRANGER and held-back notes (milestones 3 and 5): `tune` is the palette now and must become "what is allowed to be heard" there. No change to BRONZE's level beyond the sketch's.

**Heard (Ashveen, 2026-12-16, night).** The emulator is live. GLASS and BRONZE "sound good". He gave no detail on the octave, the home-note swell or BRONZE's level, so those stay open unless he says more.

**For Ashveen to judge by ear (asked; the general answer is above):** GLASS, does the octave bloom late without poking on high notes? Does the home-note octave sometimes swell? BRONZE, is it a bell, are the low notes soft enough, and is it now near Neroli's level (the -2.5 dB step he has not heard yet)?

**Next:** milestone 3, the engine. Plan first, wait for the go-ahead.

---

## 2026-12-16, evening: two new sounds designed, not built yet

**No firmware code changed.** Ashveen and Claude designed two sounds in the desktop sketch, in a chat outside Claude Code. The guide, the plan and the sketch now contain them: `STYLE.md` section 4, `SPEC.md` milestone 2b, and sounds 4 (GLASS) and 5 (BRONZE) in `reference/`. The firmware still has three.

**Where they come from.** GLASS is a translation of Glide, one of four DX7 patches by Brian Eno printed in Keyboard magazine in 1987. The patch files are not in this repository and must not be added. BRONZE is ours. Tried and dropped: TAMBOURA (busy, up to 11 sine waves), REED, WELL, HUSK. Do not bring them back unasked.

**Heard (Ashveen).** GLASS is "quite distinct from POND" and deserves its place. BRONZE "does sound like a bell", the grains beside it are fine, but the strike was too harsh, low notes especially. Muffled, it "sounds better", but was still a bit loud: he wants it nearer the level of Neroli. It has been made quieter since. He has not judged that last step yet: ask him.

**Three lengths (Ashveen's decision).** MINIATURE about 3 minutes, STANDARD about 10, LONG 54. They replace "10 or 15". How the short and the long one are made is in `STYLE.md` section 7 and is a proposal until he has listened. They are built in milestone 5 and chosen in milestone 6. The only thing to mind before then: milestone 3 must be able to set up a new tune, palette and phrases in the middle of a piece, because LONG does it four times.

**Level.** Ashveen's Neroli file measures -32 LUFS (LUFS: loudness as the ear averages it). The sketch's own output, on one short piece in each sound: BLOOM -34.2, POND -31.0, DUSK -32.4, GLASS -31.3, BRONZE -34.4. So the engine already plays at Neroli's level: do not turn it up to make it "louder". The demos he heard before 18:00 were exported about 12 dB louder than that.

**Traps for whoever builds them.**
- `piece.c` treats every sound that is neither BLOOM nor POND as DUSK (`int pond = P.sound == SND_POND`). GLASS and BRONZE arrive quickly: there, they go with POND.
- `synth_strike` has no way to know the tune. BRONZE needs the pitch classes it uses, as data.
- `PIECE_CAL` has three rows. Measure two more.
- In the sketch, two strikes of one short BRONZE piece came out about 2 dB too loud and were lowered by hand. The firmware has nobody to do that: run the loudness check of `STYLE.md` section 5 on both sounds.
- Sine waves in a note: GLASS at most 6, usually 3 to 5. BRONZE at most 5. Both are cheaper than BLOOM.

**Next:** milestone 2b, then milestone 3. Plan first, wait for the go-ahead.

---

## 2026-12-16: milestone 2, the tune on a stage

**Done, waiting for Ashveen's ears.** PLAY tells the FIRST tune (5 7 6 4 5) over and over, in the chosen sound, from different places in the room, with silence between. DUSK is now the third sound. K1 DISTANCE, K2 STEP and K3 REST are the knobs of STYLE.md 8. PRESET still picks the sound.

**What was built.**
- `app/piece.c`, `piece.h`: no screen, no sound, no chip calls. It decides the tune's three phrases (A, A2 "another ending", C "broken off"; the palette is worked out the way the sketch does it), the sketch's three tellings in turn (near, from next door then here, an answer), the stage (loudness over the depth range, each note's arrival, a note after a silence arriving later and softer), the pond's level (a note is struck more softly when what still rings is loud), and the silence between phrases. It hands notes to the audio through a small queue, a few seconds ahead. Time is counted in whole samples.
- The room's favourite pitches: `app/piece_cal.h`, measured on this firmware's own room by `app/tests/synth_cal.c` (every pitch from MIDI 33 to 80, once in each sound, with a straight trend taken out). The table agrees with the sketch's only partly (correlation 0.5 to 0.7), as the text warned; the gap is the measuring method as much as the room.
- DUSK as a row of the sound table, no new code.
- `app/app.c`: PLAY starts and stops (what rings is left to ring); K1 is now DISTANCE (-50 to +50 %, added to every phrase's depth, at once; the keys' test notes use it too), K2 STEP 0.70 to 2.20 (default 1.45), K3 REST 2 to 25 s (default 12). STEP acts at the next phrase and REST at the next silence. STEP and REST are not saved yet (milestone 6 designs what is saved).

**Checked on a computer** (`app/tests/piece_check.c`, runs the piece into the sound for minutes): the same seed gives the same piece, always (15 runs, three sounds, five seeds, each rendered twice, fingerprints equal). The first telling's pitches and gaps match what the sketch writes (59 62 61 57 59, gaps 1.7 0.8 0.8 2.0 times STEP), its depths, arrival times and ring lengths too; its loudness differs by up to 0.8 dB where the pond's level cuts. The loudness rule of STYLE.md 5 (no phrase peaks more than 8 dB above the median note, flat) holds on five seeds and three sounds: the worst is 6.6 dB (POND), BLOOM 4.9 at most.

**Memory.** The packed layout holds: 419,292 of 475,136 B used, 55,844 B free (8 KB kept spare). The piece itself costs about 1.7 KB of it.

**Tests.** `app/tests/piece.txt` (new: knobs and their limits, PLAY in the three sounds, STOP). `synth.txt` changed for DISTANCE (`distance`, from the old test depth) and for three sounds in the PRESET cycle. Everything else unchanged: basic 21, companion 12, synth 22, piece 28, 0 FAIL.

**Not done on purpose.** No ending: the tellings repeat until PLAY is pressed again. No DICE or KEYS tune, no mode choice (Dorian, home note E, as the sketch's FIRST), no grains (milestone 4), no other phrases or small variations (milestone 3), no form (milestone 5). Every PLAY uses a new seed from the clock (the seed is not shown or saved yet).

**Heard (Ashveen, end of session).** Everything sounds nice. No note pokes. The different places of the phrases are audible. The test tune has no low notes, so the pile-up question is still open (it needs the bigger palettes of milestone 3). He did not touch K1, K2 or K3 yet, so those are unjudged.

**Idea from Ashveen, not built.** More stereo separation, so that phrases and grains come from more distinct places in the stereo field. This is a musical change, so it needs a proposal in words first. Natural moments: milestone 3 (phrases get places) or milestone 4 (grains get places). Check STYLE.md section 5 for what `pan` is meant to do before proposing, since the sketch already has a pan per phrase.

**Next:** milestone 3 (since then, 2b comes first: see above). Also still open: the 12-BLOOM worst case on the processor (decision is Ashveen's), and the packed layout has not run on a real FM-1.

---

## 2026-12-16: milestone 1, one note

**Done, waiting for Ashveen's ears.** The keys (and MIDI in) now play the note player: BLOOM and POND, the echo and the room. K1 moves the next notes from near to far, PRESET switches between the two sounds. Both are for testing only; milestone 6 replaces them.

**What was built.** `app/synth.c` and `synth.h`: up to 12 notes of up to 16 sine waves, made from a table of sounds (one row each; DUSK will be a third row, no new code), then the echo and the room. Slow things (arrival, ring, ripple) are worked out every 32 samples, only the sine waves for every sample. No doubles, no libm, time in whole numbers. `app/app.c` strikes notes through a small queue, so the keys and the audio never touch the same data at once.

**Sound compared with the sketch.** The sketch's own note lists (FIRST tune, seed 1, BLOOM and POND) were played through `synth.c` (`app/tests/synth_play.c`, on a computer): loudness of every 5 s stretch agrees within about 2 dB (4 to 5 dB at one near-silent stretch), and the loudest moment is -17.7 dBFS against -18.3 for BLOOM, -18.5 against -16.8 for POND. This says nothing about whether it *sounds* the same: that is the listening.

**Memory, measured by the build.**

| | Used | Free |
|---|---|---|
| Ordinary memory (98,304 B) | 80,584 B | **17,720 B** (the bare template left 70,332: the 12 notes take 12.6 KB, the room 35 KB, the rest tables and buffers) |
| Pool (344,064 B) | 333,564 B | 10,500 B. **The build insists on 8,192 B spare**, which SPEC.md did not know: usable pool was 262 KB, not 264 KB |

Reserved from now on, at full planned size: seven grain recordings 154,350 B, the echo 73,868 B (both in the pool, filled in milestone 4 and now), the room 66,584 B (three long lines in the pool, the rest in ordinary memory). The build refuses if the plan stops fitting.

**This is tighter than SPEC.md said.** What is left for the piece itself (notes, grains, the module being composed) is 17.7 KB of ordinary memory. Milestones 2 to 5 must fit in it. Three ways to get room, for Ashveen to choose (nothing done yet):

1. `ram_layout = "packed"` in `app/fm1.toml`, a setting the base offers. It joins ordinary memory and the pool into one 464 KB budget. Built here: **57,580 B free**, with 8 KB kept spare. Not tried on a real FM-1, and we do not install anything, so it stays a risk until a real device is allowed.
2. Shorter grain recordings (1.5 s instead of 2 s): frees 38 KB of pool, which lets the room move out of ordinary memory. Changes the grains, so by ear.
3. A smaller screen canvas (the LISTEN screen is nearly empty).

**Cost of the small memory (the tails).** Room in 16 bits and echo in 8 bits (mu-law), against the same code in floats, on whole sketch pieces: the difference stays about 90 dB under full scale (typical stretch), worst 5 s stretch -83 dBFS, and a POND note's output goes to exact digital silence within about 85 s (tested: no hiss or hum left). The first try, a plain 16-bit room, was 12 dB noisier (about -76 dBFS), which would have covered the tails; carrying each rounding leftover to the next write (noise shaping) and a better range fixed it. **Not yet judged by ear**: -90 dBFS is near the edge of hearing at normal levels, so listen for grain at the end of a long fade, on headphones.

**Room headroom.** The room's memory holds values to +-1. The sketch's own pieces peak at -17.5 dBFS and never reach it. Twelve notes struck at once at velocity 0.3 or more, far away, do (a counter, `room_clips`, tests for 0). The pond's level (milestone 2) keeps real pieces under it.

**Processor: an estimate, not a measurement** (no real chip here). Method: the compiled firmware code (`app/build/petitgrain.dis`), instructions counted per sample, at the chip's 360 MHz and one instruction a clock. That is a *lower bound* (the base's own codec table does the same), and the real chip will be slower by a factor I cannot know from here: 0.6 instructions a clock would multiply every figure by 1.7.

| What | Instructions per sample | Share of one core, lower bound |
|---|---|---|
| Echo, room, output (always on) | about 450 | 5.5 % |
| One sine wave | about 35 | 0.43 % |
| One BLOOM note (about 10 waves) | about 370 | 4.7 % |
| One POND note (4 waves) | about 160 | 2.0 % |

| Moment | Waves | Share, lower bound | If the chip does 0.6 a clock |
|---|---|---|---|
| Sketch's BLOOM piece, average | 39 | 24 % | 40 % |
| Sketch's BLOOM piece, busiest moment (12 notes) | 86 | 46 % | 77 % |
| Worst case, 12 low BLOOM notes | 117 | 59 % | 99 % |
| Sketch's POND piece, busiest moment | 39 | 25 % | 41 % |
| Worst case, 12 POND notes | 48 | 29 % | 49 % |

Grains (milestone 4) and the composing are not in these numbers. **12 notes of BLOOM at their busiest probably fit on one core with little to spare, and the worst case might not.** That decision is Ashveen's. Levers, none applied: a tighter sine loop (the compiler spills three values each sample; maybe a quarter fewer instructions), dropping BLOOM's quiet high waves sooner (a sound change, by ear), 10 voices instead of 12, the second core (marked beta in the base). The firmware's own load meter (`plat_cpu_pct`) only means something on a real FM-1; it is for milestone 7 if Ashveen decides on hardware.

**Changes to the template's tests, all following from replacing its sine voice** (SPEC.md milestone 1): `basic.txt`: `wave` is now `sound` (two lines), the spoken screen is `SOUND POND`, and `peak_db_min` went from -30 to -40, because a drop is quieter than the template's tone (-32 dBFS after 200 ms for POND at velocity 100). `companion.txt`: `wave` is now `sound`. The settings record keeps its layout and magic (`TPL1`) so the companion test's file still reads; milestone 6 designs the real one. New: `app/tests/synth.txt` (what rings and for how long, memory reserved, 13 notes at once, silence after the tail), and two computer-only tools, `synth_check.c` and `synth_play.c` (how to build them is in their headers).

**Keys.** They stay chromatic from F3, as in the template (so the template's tests still hold), not the seven steps of D Dorian I said in the plan. D Dorian decides which harmonics BLOOM keeps. Say if you would rather have the steps.

**Not done on purpose:** the pond's level, the room's favourite pitches, positions left to right, a note's arrival after silence (milestone 2); the far-away distance of the whole piece is fixed at 0.03 as in the sketch.

**Quiet sine waves are now dropped sooner (Ashveen's request, to be judged by ear).** A wave is dropped below -90 dBFS (was -120 dB): `DROP_BELOW` in `synth.c`. On the sketch's BLOOM piece the busiest moment goes from 86 to 66 sine waves and the average from 39 to 27 (POND: 39 to 30 busiest, 12 on average); time with all 12 notes sounding falls from 7.5 % to 0.6 %. Cost: against the old setting the output differs by -101 dBFS typically, and by -71 dBFS in the worst 5 s stretch (about 38 dB under the music there). Listen for a tail that ends a little early or loses its last shimmer; if so, say how much and I will move the number.

**Packed layout: switched on (Ashveen's decision, 2026-12-16).** `ram_layout = "packed"` in `app/fm1.toml`. Free after it: 57,580 B in one budget (was 17.7 KB of ordinary memory). To undo, delete that line. If it ever misbehaves on a real FM-1, this is the first suspect. It is one setting in `app/fm1.toml`. It is the same physical memory (one region of 475,136 B) with the walls between ordinary memory and pool taken out; the base's build checks the stacks and keeps 8 KB spare. It was contributed to the base by someone else and has not been run on a real FM-1 by us.

**Heard (Ashveen, 2026-12-16).** POND and BLOOM sound as they should. The ends of long fades sound perfect, so the -90 dBFS cut-off stays. K1 does not read as distance: it makes the attack sharper or rounder. That is what the sketch's depth does to one note on its own (it moves arrival speed, brightness, loudness and direct sound together); distance is only felt between phrases at different depths (STYLE.md 5). Ashveen likes it as a control on the character of the sound. Not acted on: a knob for character is a new musical idea, to be proposed in words first (milestone 6 decides the real controls).

**Next:** milestone 2. Plan first, wait for the go-ahead. Plan first, wait for the go-ahead.

---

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
