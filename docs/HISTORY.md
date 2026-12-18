# History

Every session's log, newest first, as written at the time. **Not needed to work:** the current state is in `PROGRESS.md`. Search here for a measurement, a reason, or Ashveen's exact words. "Next" and "waiting for Ashveen's ears" describe that day, not today.

---

## 2026-12-18, after listening to 5e: three fixes

Ashveen: mostly fine; BLOOM, HALO and EMBER sat at another level than POND and GLASS; FLOOR "gets very resonant for a long time when the low root note hits"; some louder notes poked up in CROWD, especially in BLOOM, HALO and EMBER. I measured each, then he said to apply all three.

**Level between sounds.** K-weighted, four 6-minute pieces each: SILT -33.1, GLASS -34.8, POND -35.2, DUSK -35.7, BLOOM -36.1, EMBER -36.7, HALO -37.1 dB (the sketch had the same gap). `SOUND_TRIM_DB` in `piece.c` (notes after the stage, grains when they leave for the audio): BLOOM +0.6, GLASS -0.7, SILT -2.4, EMBER +1.2, HALO +1.6, POND and DUSK 0. Now -35.2 to -35.7 for all seven.

**FLOOR.** Without grains the level falls 9 dB within 6 s of the low root; with them it stayed at the tune's level for 20 s. The sketch does the same, so it was the grains (mostly an octave under home, 2.9 s each) and not the note. The pedal is now 17 s (was 25) and 4 dB softer (k 1.5, was 2.4).

**CROWD.** The notes that poked were the late ones, 24 to 39 s, 7 to 10 dB over the median crowd note (EMBER +10.3, BLOOM +9.7, HALO +8.5, GLASS +8.4, POND +7.1). Coming closer made each about 5 dB louder, and the thinning crowd let them past the pond's level. They still come closer in depth, but their level no longer rises with it. Now +5.0 (POND) to +7.2 (EMBER). **Side effect:** the whole-phrase 8 dB measure of CROWD got worse in EMBER and HALO (10.3 dB, was 7.6 and 9.1): its closing tune, alone and close as in the sketch, is now louder against a quieter crowd. Not changed: for the ear.

All test files and `ending_check.c` pass. Memory free 40,136 B.

**Heard again:** Ashveen: "it does seem fixed", and called milestone 5e achieved. Next: 5f, the seams.

---

## 2026-12-18: 5e, the rest of the vocabulary

**Built.** The ways home are gone (WHOLE, BARE, FAR, SPARKS, TOGETHER, CHORDS: `way_pick`, `home_choose`'s way, `way_steps`, the `M_ONE` module, `piece_way()`, `piece_test_way()`, the odds test), and with them the "HOME WHOLE ..." items of ALGO. An ending is one thing, whole, and begins at once: `M_HOME` is a single step. ANSWER lost its comet. FLOOR now tells its answer first (5.5 s before the tune), its last note is 3 dB softer with a ring of 0.4, and 25 s of grains on home only (pedal let go) replace the comet. GATHERING ends with one gesture 8 s after home (gather, smear or flutter by dice) instead of a comet. GRAINS: the grains tell the tune A (a line, tail 8 s), find home as before, then stay on home for 27 s, rarer and rarer (a streamed generator, `hg_t`). New endings LAST (the tune, its second half, its last note, 7.2 s apart; home 5.2 s later; one smear 11 s after) and MEETING (the tune with the counter-motif, then the two voices come down and up to one note; a comet on the tune). EROSION: a lost note leaves a hole, no grains, no comets, as many tellings as notes (6 at most), 2 s after the last. New opening CROWD (`crowd_t`, notes fed one at a time like RAIN's, 40 s, then the tune alone after 2.4 s). New card CANOPY (60 tries for the widest chord with no semitone in any octave; notes with ring `RING_SOFT` keep their slow arrival in the stage). `tell_x` is `tell` with the last note's own level and ring.

**Renumbered by the change.** Modules are now 23 (CANOPY after RAIN, CROWD last); `M_HOME` is 23, the ALGO items start at 24 (eight endings). K1 has 9 entries (CROWD last), K2 17 (CANOPY last), K3 8 (LAST, MEETING after GRAINS). I kept the old order and added at the end, so the indexes of what existed did not move. `view_mod` numbers in `piece.txt` moved with them.

**Checks.** `piece.txt` (CROWD, CANOPY, LAST, MEETING added; about 5 minutes), all the other test files, `ending_check.c` (1,260 runs, 245 koans by hand: one home each, the ending asked for, the piece stopped by itself, no early home note, no note outside the mode, same seed same piece, home to the end of a koan 32 to 42 s). Loudness, 7 sounds sampled: every ending keeps the 8 dB rule (at most 7.2 dB). CANOPY 3.3 to 3.8 dB above the median note, about level with TUNE (the firmware's PAIR is 6 dB softer than the sketch's, so "2 dB under PAIR" in the sketch reads here as "level with the others"). **CROWD breaks the 8 dB rule in HALO (9.1 dB; BLOOM 6.8, EMBER 7.6) and fills all 12 voices:** about 50 of its roughly 80 notes find them taken (the quietest goes first). It is one dense phrase for the measure. Not changed: for the ear. Memory free 40,136 B (was 40,184 B).

---


## 2026-12-17 night and 2026-12-18: the pairs, two climbs, eight and eight, four knobs (design chat)

No firmware code was touched. Documents and sketch only, written after 5d was finished. Everything below was heard in the sketch before it was written, unless it says otherwise.

**The four knobs.** Ashveen on what a listener can do while a piece plays: "not much, except listen, which is the point". He named four places to intervene: the sound, the reverb, the echo, the rhythm. Heard: LIGHT up and down in all seven sounds, ROOM, ECHO and PACE up and down on one KOAN. "No setting sounds too much to me." He doubted ECHO up in longer pieces: two SONATAS, the maximum (0.8 fed back, twice as present) and a milder one (0.67, 1.5 times): the milder "sounds better". Measured: turning ECHO up does not make the level keep growing, but it shrinks the difference between quiet and loud moments from 16 dB to 10 (milder: 12). Eight values as a trigram with the 4th as default are his idea; that the 4th is Water in the order that turns one line at a time is luck, and he loves it.

**Two climbs.** Asked how lines and cards go together, he read the film his own way: up the lines once, then up again with the complements. The sketch did something looser (second visits in between, a third visit when time was left). His reading became the rule. Proposed and approved: an ordinary line may be skipped, by contrast, or the second climb would announce the ending; at least two come back.

**The clock left the path.** In words the rule also said: once past the normal length, an ordinary line comes back 0.4 times as often. Writing the sketch, this turned out to make PACE change the path, which a knob must never do. Without it, SONATAS last usually 6.9 minutes instead of 7.1, eight in ten between 5.4 and 8.3 instead of 5.9 and 8.4. So it was left out.

**The pairs.** His idea: as many yang cards as yin, and each card turning into one fixed complement. Eight pairs, agreed, and a sixteenth card to complete them, CANOPY. Its first version was 6 dB louder at its peak than the median card, 10 at worst, because the notes pile up; the low notes were not to blame, the rule that keeps the pond level already held them. Now, over 35 settings, 2 dB under PAIR on average (louder in 5), low end equal to DEEP. From the top down (its second visit) it is softer still: 14 settings, 2 dB under its first visit. Heard in a KOAN, after CLIMB, as a line that moves: "like a Mahlerian overture".

**The SUITE,** in C Phrygian and GLASS, 20:46, as a film with its three hexagrams side by side (his idea): liked. A KOAN and a SUITE "both work for me as pieces in their own right, they're beautiful and enjoyable".

**The home note is a secret.** He noticed that choosing it, or seeing it on the screen, would ruin it.

**Eight openings, eight endings.** He noticed that every piece closes with the same flutter of grains, and that the rules for beginnings and endings were overcomplicated: two draws for an ending (six ways home, six last notes), with conditions and a correction. Measured on 600 pieces: 80 % closed with the same 22 to 26 s of flutter. He asked for exactly eight of each. The way home went away as a separate draw (34 combinations of way and ending before, eight endings now, each with its own close). New: CROWD, LAST, MEETING, and an EROSION without grains. Four KOANS heard: "All four koans work for me." One fault: home hard to hear in FLOOR's long grains. Measured after the tune's last note: home was 10 to 50 % of what sounds. A third of the grains were on another note, and the last note's echoes covered the rest. Corrected: 70 to 90 % in that piece, over 90 % in most of six other settings. "Sounds fine." CROWD then RAIN: "sounds fine" too, so no rule against it.

**KOAN.** Its middle line is now always a card. The exceptions (nothing for yin, but a card after STATEMENT; never STRANGER, CLIMB or SHOAL) are gone: every card was allowed in the koans he made by hand, and they were "all fine".

**The sketch.** Rebuilt on these rules. BRONZE is out of it, so a sound's number is now the firmware's preset plus one; the seven others give the same sound as before (compared sample by sample, differences below one part in a million million). It has the four knobs, identical to the demos he heard. The approved KOANS come out with the same notes, the ending's a few hundredths of a second away. `check.py` now checks every rule from the path alone, and also listens for the home note in the grains: 1,150 pieces, no fault, fingerprint `98a89e8afb3ecdb8d23e049634c5915a`. It was tested by breaking nine rules on purpose: it noticed all nine.

**The plan.** A new part, 5e, before the seams: the new openings, card and endings, and what leaves. The later parts move down one letter: 5f the seams, 5g the lines, which lose their clock, 5h the SUITE (the old 5h, the three sounds, was already done). **Entries below this one use the old letters.** Milestone 6 is cut in three; its last part waits for decisions still to be made in the design chat.

GATHERING's new close was heard last, in a KOAN with QUESTION and DEEP: "sounds fine".

Not heard yet: the knobs' values between the 1st, the 4th and the 8th.

---

## 2026-12-18: a koan by hand (test build)

Ashveen: testing 5d through the list on the ALGO knob was hard. His proposal, accepted with five defaults: K1 cycles the beginnings, K2 the cards between (with NONE), K3 the endings, PRESET still the sound, ALGO unused, nothing answers while a piece plays except PLAY. My additions: NONE also as a beginning (to hear a card alone); the way home follows the beginning (KOAN rule); STEP and REST fixed at 1.45 and 12 s; the knobs go round; a new seed at each PLAY; the piece plays once and stops by itself after the ending's tail (`piece_koan()`, `P.ended`). DISTANCE has no knob (the keys are struck at the middle depth). While a piece plays, keys, buttons and knobs are read and thrown away. MIDI in still plays (not a knob or button). The screen shows SOUND, BEGINNING, MIDDLE, ENDING, the part that sounds lit, and the steps of its module under them.

**Heard (Ashveen, end of session):** "I've listened to many many koans, and they are all fine." 5d is approved; the session ended there, pushed to `main`.

Tests: `piece.txt` was rewritten for it (knobs round, the lock, each beginning, each card and each ending alone, a whole koan; it takes about 5 minutes to run). `grains.txt` uses QUESTION and DUST. `synth.txt` lost its DISTANCE lines (K1 no longer sets it; the peak bound did not change). `ending_check.c` runs 154 koans by hand: one home each, the ending asked for, the way the rule gives, the piece stopped by itself, no early home note, no note outside the mode. All seven test files pass, the firmware builds (40,184 B free).

---

## 2026-12-17, night: 5d, the openings and the endings (heard: approved)

Ashveen said "Go, both parts": the four opening modules and the endings in one session. `git pull` found nothing new (the branch already held the two design commits). The submodule `base/` was not checked out in the fresh machine: `scripts/cloud_setup.sh` fetched it.

**Part 1, four modules** (ported from `piece.py`, each heard alone as items 18 to 21 of the ALGO list). EROSION: six tellings, notes leave in an order drawn once, each lost note is one gesture of grains from the other side (one line of grains per telling: the same gesture cannot come twice in a row there, the sketch could). DUO: two rounds, the counter-motif starting 0.9 s after the other voice. SEA: the rocking is fed one note at a time (36 notes decided at once would have filled the 64 waiting places), the four phrases are four steps that start 13, 40, 63 and 84 s after it. QUESTION: four broken phrases and the one nobody answers (its next step starts 9 s after the break), then the other way round.

**Part 2, the endings and the ways home.** All six endings and six ways ported, `way_pick` with the sketch's weights. They sit in the module machine as one pseudo-module, HOME (the way's steps, then the ending as one step), so 5f can call them. The stage learned the sketch's HOME_AT rule (`surface()`: a home note at or after the first home note is cut at 0.9 instead of 0.12), and `piece_home_at()` says when that is. A temporary list on the ALGO knob after the 21 modules: 22 to 27 an ending after one telling, 28 to 32 a way home then a drawn ending (never the same twice running), 33 to 39 an opening and home (KOAN: way WHOLE after a FOG, TOGETHER after a DUET, BARE otherwise). `P.played` records the modules begun, for the way's odds. Differences from the sketch, all small: the ending's dice come from `P.F` (choice), `P.R` (note times) and `P.G` (grains); the phrases take the firmware's places (spread, not too close to the last).

**Checks.** All seven test files pass (piece.txt learned the new list: ALGO 40 now ends at 39, KOAN EROSION). New `app/tests/ending_check.c`: 1,932 runs (12 seeds, 7 sounds, all modes, 23 items): no home-note pitch before the ending's first, no note outside the mode, same seed same piece, no ending twice in a row, WHOLE never before ANSWER or FLOOR, ways asked only when their modules were played, 20,000 throws within 0.004 of the sketch's odds. `piece_check.c` now prints the way and ending of each HOME and counts early home notes. Loudness (all sounds): every module and ending keeps the 8 dB rule, the worst 7.6 dB (BLOOM, KOAN SEA). Note counts in a first visit equal the sketch's: EROSION 16, SEA 49, QUESTION 13 (DUO 20 against 18: another counter-motif). SEA touches the 12 voices (up to 8 cuts of the quietest in 104 s, against 65 for SHOAL and 51 for RAIN). Firmware builds, memory free 40,184 B (128 B less).

**Not heard.** Next: Ashveen listens (the emulator), then 5e.

---

## 2026-12-17, evening: the tune leaves the gaps between cards, the lines become the screen (design chat)

No firmware code was touched.

**The tune between cards.** While discussing what the screen should show when the module TUNE comes back, a moment that had no line, it turned out that Ashveen did not know the tune came back alone between the cards: "That doesn't please me a lot. Isn't there a more elegant way of doing things?" It was a rule of the old form ("missed, then found"), carried over without a question. It is gone: the opening tells the tune, the cards transform it, the last line may find it again. A proposed rule that the last line must always bring it back whole was dropped the same minute: Ashveen saw that it would bring back the "telegraphed" ending. The endings do not change.

**Heard and seen (Ashveen):** the SONATA approved in the afternoon (4 6 5 4 2, POND, Lydian, D, lines 7 9 8 8 9 7, same cards and ending) without the lone tune, 7:51, in a film with its lines on the screen. The plain tune is absent from 1:12 to 6:02. "Wow wow wow. [...] truly great. The glow is great, the way the lines turn is great! I think this is the right decision. The stretch without the plain tune wasn't dull or weird at all." The film's measures are in `SPEC.md`, "Screens".

**Length.** Without the lone tune, and at the same aim of 8 minutes, 63 % of SONATAS need some card a third time, against 22 % before. At 7.5, 46 %. At 7, 27 %: chosen. Ashveen knew of the lengths, 7.5 and 21 minutes, when he gave the go-ahead.

**The sketch:** TUNE is only an opening, the aim is 7 minutes for each hexagram, and a movement that has nothing left to play goes home (1 SONATA in 400 used to repeat a card too soon). Apart from that last point it gives the same 200 pieces, every note and grain, as the version behind the film at the same aim. 1,150 pieces: no error, no early home note, no foreign note. SONATA 6 to 9.1 minutes, usually 7.4. SUITE 18.5 to 23.5, usually 21.5.

**Also decided:** the listener does not cast the lines. **Discussed, open:** a piece entered as eight trigrams, knobs with eight positions shown as trigrams while they turn (one line changes at each click: 000 001 011 010 110 100 101 111), what SAVE keeps (knob moves made during a piece are not kept). Next in the design chat: what the listener can do before, during and after a piece.

---

## 2026-12-17, afternoon: KOAN, SONATA and SUITE designed, not built yet (design chat)

No firmware code was touched. The seven test files pass on the firmware as Code left it (490dfae).

**Where it comes from.** Ashveen proposed trigrams and hexagrams, "like in Yi-King", for the piece's chance decisions. A first idea, six lines as six oppositions (low or high, long or short silences, steps or leaps), was dropped in discussion: it fought with the hand and with the contrast rule, and resembled the temperaments of draft 0.9. What stayed: a line is a card. Ashveen then asked for openings and endings to count as cards with a fixed seat, for the same principle in all three forms (a trigram, a hexagram, three hexagrams), accepted about 8 minutes instead of 10 for the middle form, and chose the names. Not chosen: HAIKU, SONNET, OPUS (his joke: they are Claude's models), ODE, forms of Chinese poetry. The parts of a SUITE are movements, not chapters.

**Heard (Ashveen),** one of each, all on the tune 4 6 5 4 2, POND with its own grains, Lydian, home on D: "The three pieces sound like proper pieces, they have a structure, they work on their own, and they are interesting to listen to. I'm impressed."

- KOAN, 2:41, lines 7 7 9: DUET, RAIN, GATHERING.
- SONATA, 8:54, lines 7 9 8 8 9 7: FOG from HAZE; RAIN, STILL, PAIR, DUST; GRAINS. RAIN came back as STRANGER, DUST as DEEP.
- SUITE, 23:44, lines 7 8 8 9 7 8, then 7 6 8 8 7 8, then 9 7 8 8 7 8. One note at 20:24 (second note of a broken phrase in ASK) stood 19.5 dB above the median moment, where approved demos stay within 12 to 17. Not remarked on, and not changed.

**Why four middle cards and not six.** With the opening and the ending counted, a SONATA still has six lines. Four cards at ten minutes wear out (half the pieces needed some card a third time), at eight and a half no more than before (about one in five). A moving line brings its opposite in, so a piece has about five different middle cards.

**The sketch (`reference/`) was brought up to date.**

- `piece.py`: the new forms. The old ones (hand of six, weighted path, MINIATURE, STANDARD, LONG) are gone, git has them. First rebuilt so that it gave the three approved demos and 147 other pieces exactly, every note and grain. Then four changes, not heard: a hand that holds HAZE counts half (it was in 65 % of SONATAS, now 54 %), another opening when the lines allow no hand (2 SONATAS in 400), no opening that starts with a module just heard, and the old hand's throw of the dice removed. So the same seed no longer gives the three demos. To hear their form again, give the lines by hand.
- `synth.c`: grains cut from the chosen sound, SILT 8 dB up, both as in the firmware. Notes alone are identical in all eight sounds, bit for bit, before SILT's level was raised.
- New: `check.py` (1,150 pieces without sound) and `demo.py` (one demo at the level Ashveen listens at).

**Measured on 1,150 pieces:** no error, no early home note, no note outside the mode, every card played, in the order of the lines. KOAN 1.5 to 4.2 minutes, usually 2.6. SONATA 7.3 to 11.4, usually 8.6, 400 different paths in 400. SUITE 23.2 to 26.8, usually 24.7. At most 494 notes and 2,756 grains in a SONATA, 820 and 6,830 in a SUITE.

**Documents:** `STYLE.md` 1.4 (section 7 rewritten from "The hand" to "Three lengths"; sections 1, 2, 8 and 11 follow), `SPEC.md` 1.2 (5d, 5f, 5g, settings, the list of differences), `CLAUDE.md`, `README.md`, `PROGRESS.md`. The setting LENGTH is now called FORM. A comment at the top of `piece.c` still says "LONG does it four times": for Code to change when it next works there.

---

## 2026-12-17, three changes before 5d: SILT, EMBER and HALO in; grains from the chosen sound; BRONZE out

**Heard (Ashveen, on 5c):** "Everything sounds great to my ears." So TIDE, SHOAL, HAZE and RAIN are `[HEARD]`, SHOAL's early-ending notes and RAIN's level in BLOOM included. Nothing was trimmed.

**Decided (Ashveen):** (1) SILT, EMBER and HALO become presets now, not "later" (they were designed in the sketch, not built: this was 5h). (2) The grains are cut from the chosen sound. (3) BRONZE leaves the catalogue. Each change has its own commit.

### Change 1: SILT, EMBER, HALO

- Three rows in the table of sounds (`synth.c`), from STYLE.md 4: deep ripple on every wave, quick, 0.25 dB a semitone off high notes, octave weaker above A3, low notes 0.05 dB (tone) and 0.2 dB (overtones) a semitone quieter below C4, level +4 / +2.5 / -1.5 dB, arrival never quicker than the note's own. No new branch in the code: the fields were there for GLASS and BRONZE. `SND_SILT`, `SND_EMBER`, `SND_HALO` come after BRONZE (rows 5, 6, 7). PRESET cycles all eight. `words.tsv` has the three names.
- Calibration (`piece_cal.h`, from `synth_cal.c`): three rows added; the five old rows came out identical.
- **The five older sounds did not change:** notes-only audio hashed for BLOOM, POND, DUSK and GLASS, 2 seeds, 24 minutes each (all 17 modules in turn), before and after: identical.
- **Whole pieces** (24 minutes in turn, 3 seeds each): the 8 dB rule holds for all three (at most +7.3 dB). 12 notes at most. Median note level: SILT -37.6 dB, EMBER -33.5, HALO -34.2 (POND -32.4, GLASS -32.0, DUSK -33.4, BLOOM -34.8). SILT is the quietest sound in the catalogue: its tone arrives 1.64 s late and its overtones ring 0.42 as long. Ported as given.
- Tests: the PRESET cycle in `piece.txt` and `synth.txt` now has eight stops (it wrapped after five); each new sound has a telling in `piece.txt` and a struck note in `synth.txt`.

### Change 2: the grains are cut from the chosen sound

Replaces two [HEARD] statements by Ashveen's own decision (STYLE.md 4, "The grains are the same for every sound", and 6, "Those recordings use the shorter, plain note, without ripples"): he compared both and prefers this one.

- `synth_grains_prepare(sound, mode, root)`: the seven recordings are the sound's own row, struck at each step of the mode, 1.9 s, octave from MIDI 58, last 50 ms faded, from the strike. A new field in the sound's row, `rec_skip`, says how much to leave out first (1 s for BLOOM and DUSK, 0 otherwise): no branch on a name. The voice's ripple is switched off after the strike (the waves of GLASS keep their trembling, which is not the ripple). The filters run through the skipped second so the recording does not start from rest. PLAIN is gone: its row, `SND_PLAIN`, the `plain` field and its slower fall for the harmonics.
- At PLAY, `piece_start` passes the piece's sound. A sound changed on the test screen during a piece changes the notes at once (as before) and the grains at the next PLAY.
- **Notes unchanged:** notes-only audio hashed for BLOOM, POND, DUSK and GLASS, 2 seeds, 24 minutes, the same as before this change.
- **Gestures, tails, places, loudness unchanged:** the grain events (time, recording, pitch, length, gain, places) have the same count and fingerprint, old against new, for all eight sounds (12 minutes, 2 seeds). The heard loudness of the grains (HAZE and DUST alone, six minutes) changes by 0.6 dB at most in the four older sounds: each grain is levelled by the slice it reads.
- **Recordings:** none clips (peak -3.4 dB at most, SILT's first 0.2 s is 23 dB under the rest, because its overtones come before its tone; EMBER's recordings are 3 to 4 dB louder at the start, HALO's flat). Made in 5 to 9 ms on this computer (BLOOM 21 ms, DUSK 11 ms; the old plain note took 13 ms), so BLOOM costs about 1.6 times what it did at PLAY, the others less. Only the chip can say how long that is (STYLE.md 10 says about 0.5 s as a lower bound for the old one).
- Memory: free 40,184 B, the same (the recordings have the same size).
- `grain_check.c` and `grain_gest.c` take the sound from `GR_SOUND` (default 0).
- **Waiting for Ashveen's ears:** every sound, and HAZE in particular in each (he has only heard HAZE in BRONZE, POND and EMBER, in the sketch). What to expect: in SILT the grains begin as overtones and the tone swells in late; in EMBER and GLASS the octave comes up inside the grain; in BLOOM and DUSK the grains are the opened note.

### Change 3: BRONZE out

Ashveen's reason: "Its overtones jar, and it clashes with the other sounds." Seven sounds remain.

- Removed from `synth.c`: the BRONZE row and its wave table, the overtones that are notes of the tune, the `tune` argument of `synth_strike` and everything that carried it (`piece.c`, `piece.h`, `app.c`, the test tools), and the option that made low notes arrive later. Kept, because SILT, EMBER and HALO use them: the level of the whole note, the quieter low notes, the weaker octave in the high notes.
- Rows are now BLOOM 0, POND 1, DUSK 2, GLASS 3, SILT 4, EMBER 5, HALO 6. A saved setting holds a number that never changes (`SOUND_ID` in `app.c`: 0, 1, 2, 3, 5, 6, 7). Number 4 is nobody's, and a setting that holds it loads as BLOOM with the octave, distance and the rest kept. New test `retired_sound.txt` sends such a setting through the companion services and checks that.
- Tests: the BRONZE blocks in `synth.txt` and `piece.txt` went (the PRESET cycle is seven stops, the telling counts follow). `words.tsv` lost its BRONZE line.
- **Notes unchanged, bit for bit:** notes-only audio for all seven sounds against the build before this change (BLOOM, POND, DUSK, GLASS against the first baseline, 2 seeds, 24 minutes; SILT, EMBER, HALO against the build before, 1 seed). The grain events (count and fingerprint, 12 minutes) are the same for all seven.
- **Calibration:** `synth_cal` run again without BRONZE gave SILT, EMBER and HALO rows that differ by up to 1.1 dB from the rows measured with it (the tool carries random state from one row to the next: noise, not a change in the sounds). I kept the old rows so that nothing Ashveen has not yet heard shifts by a hair. BLOOM, POND, DUSK and GLASS rows are identical either way.
- Memory: free 40,312 B (it was 40,184 B): the BRONZE row and its code are gone.
- One snag on the way: `srow()` was used in `app.c` before its definition, so the host simulator did not compile and the tests ran on the old binary for a moment. Moved the definitions up, rebuilt, and ran everything again.
- Left alone: `reference/` (the sketch keeps BRONZE as its sound 5), `base/`.
- **Asked of Ashveen:** listen to all seven sounds, and to HAZE in each (his words: he has heard this "only in BRONZE, POND and EMBER, and never in HAZE"; BRONZE is gone).

### Change 4: SILT louder, plain preset numbers (after Ashveen heard the build)

**Heard (Ashveen):** "EMBER and HALO sound good. SILT is noticeably quieter." And: why are presets saved through a separate number table, "can't we just have 7 presets"?

- **SILT:** median note level over 24 minutes, 2 seeds: SILT -37.4 dB against BLOOM -34.5, POND -32.5, DUSK -33.3, GLASS -31.9, EMBER -33.6, HALO -34.2 (mean of the six -33.3). The whole-note level went from +4 to +8 dB. After: SILT -33.6, -33.1, -33.8 (3 seeds); loudest phrase 5.7 to 6.6 dB over the median (rule 8); peak sample -16 dBFS. The grains are levelled by themselves, so they did not move. Other sounds untouched.
- **Presets:** `SOUND_ID`, `sound_row` and `srow` are gone from `app.c`. The setting holds the row (0 to 6); a number not in the list loads as BLOOM and the rest of the settings stay (`preset_range.txt` replaces `retired_sound.txt`, with 9 as the number). Tests that expect sound 5, 6, 7 now expect 4, 5, 6. No saved setting from the earlier numbering is carried: nothing has ever been installed on a device.
- The order is the list order in `synth.h` (BLOOM, POND, DUSK, GLASS, SILT, EMBER, HALO); Ashveen's example order was POND, DUSK, BLOOM, GLASS, SILT, EMBER, HALO, offered as "say", and was not applied: asked back.
- Host tests all pass; firmware free memory 40,312 B.

### Heard (Ashveen, after the SILT and preset changes)

All seven sounds, HAZE in each and many more modules: "Everything sounds great, as far as I can tell." A module having a different feel in each sound, and now with each sound's grains, is "a big bonus". Nothing is too loud or too quiet. Some modules are quieter in some sounds (RAIN comes to mind): by design, not a bug. So SILT's +8 dB, the grains from the chosen sound, the seven presets and BRONZE's removal are `[HEARD]`. Nothing to change; do not level modules across sounds.

---

## 2026-12-17, 5c: TIDE, SHOAL, HAZE and RAIN

**Built.** The last four of the fifteen cards, each heard alone through the MODULE knob (now 17 stops: TUNE .. PAIR, then TIDE 14, SHOAL 15, HAZE 16, RAIN 17). Ported from `reference/piece.py`, numbers as the sketch has them. Nothing musical added.

- **TIDE.** 14 strikes of two low notes (a, and a third or so above), 2.75 s apart give or take 7 %, ring 0.45, near at first, far in the middle, near again. The tune (visit 1, 3 ..) or the E phrase, "the high arc" (visit 2, 4 ..), from 13 s. One step.
- **SHOAL.** Six steps, one per phrase (A, E, D, A2, B, H), 4.2 s apart, each with its own shift of up to 0.6 s drawn when the module starts (the step system's `gap`). Grains tell the E phrase from 14 s. Putting the six phrases in one step would have filled the list of waiting notes (64).
- **HAZE.** A cloud of grains for 34 s, 0.22 to 0.42 s apart, 1.45 or 2.9 s long, up to 7 cents out, on two or three steps of 3 to 8. Made one grain at a time just ahead of its sound (like the comet), so it takes no room. Three notes of the tune from 15 s (visit 2: a whole A2 phrase).
- **RAIN.** 20 to 26 s of drops, rate 0.7 rising to 4.1 a second and back, made one note at a time just ahead of its sound and sent through the stage like any note. A comet at the end. The sketch's RAIN does not depend on the visit: "other notes" comes from the dice.
- Comments corrected (top of the modules in `piece.c`, `only` in `app.c`, `piece.h`, `piece_check.c`). `piece.txt`: the clamp test follows the new count (17), and each new module has a "heard alone" test. No other test changed.

**Measured** (`piece_check`, DICE tune, Dorian, E; 8 minutes alone, over and over).

| | notes at once | grains at once | strikes that found all 12 voices taken |
|---|---|---|---|
| TIDE | 12 | 0 | 1 |
| SHOAL | 12 | 8 | 112 (up to 153) |
| HAZE | 5 | 10 (never cut short) | 0 |
| RAIN | 12 | 6 | 256 |
| PAIR, for comparison | 12 | 0 | 78 |

- **HAZE does not reach 16 grains** (10 at most, over 192 runs in every mode and home note), so the "smallest change" Ashveen allowed was not needed. Nothing was thinned.
- **Is a stolen note audible?** Rendered each module with 12 and with 24 voices and compared (60 runs: 3 modules, 5 sounds, 4 seeds). PAIR, which Ashveen accepted: the difference is about 59 dB under the music overall, 36 to 42 dB in its worst second. RAIN: 58 overall, 33 to 44 worst (about the same). TIDE: nothing. **SHOAL: 42 overall, and in some seeds (4 above all) 28 to 32 overall and 19 to 21 dB in the worst second**: a note ends early where the music is full. This is what the "quietest goes" rule does when six phrases are all loud. It needs Ashveen's ears.
- **8 dB rule, alone:** at most +4.9 dB for each. **In the full mix** (all 17 in turn, 24 minutes, 5 sounds, 3 seeds): 13 of 15 ok. Two BLOOM runs reach +8.5 and +8.6 dB, both in RAIN (the known "up to 1.4 dB" pattern, by 0.5 dB). RAIN in BLOOM is the loudest module by about 5 dB in its louder seconds (1 s p90 -31.0 dB against -35 to -37 for the others); in BRONZE it is average (-38.8). The same kind of outlier as PAIR before its trim. **Not changed**: waiting for Ashveen's ears. A trim like `PAIR_TRIM_DB` is one line.
- **HAZE loudness:** at its loudest the cloud is about level with the median note (+1 dB), mostly 4 dB under it.
- **Memory:** free 40,184 B (was 40,296): 112 B. **Grains read past their recording:** SHOAL's 18 per 6 minutes come from the old gestures (WANDER 6, ASK 12, DUST 21 do the same), not from the new code.
- **Repeatable:** same piece twice for every module and mode. **The 13 older modules are bit for bit what they were** (notes and grains fingerprints, two seeds each, against the previous commit).
- **Processor:** only the estimate stands. The new peaks are 12 notes at once (as PAIR) and 10 grains; nothing is worse than before.
- **TIDE's lowest note** is step -5, MIDI 38 + root: 42 with the root fixed at E, but below the E2 floor (40) for home notes C and C sharp. Note for milestone 6, when the home note becomes free.

**Waiting for Ashveen's ears.** SHOAL (does a note end too soon?), RAIN in BLOOM (too loud?), HAZE (is it a cloud, and does the fragment arrive inside it?), TIDE (a tide, without a beat?).

---

## 2026-12-17, night: shapes, endings and three sounds designed, not built yet

**No firmware code changed.** Designed in the desktop sketch, in a chat outside Claude Code, and written into `STYLE.md` (sections 4 and 7), `SPEC.md` (5d and 5h) and `reference/`.

**Heard (Ashveen).**
- **Miniatures** all "sound the same in structure". Now six shapes, each built on one idea: STATEMENT, FOG, EROSION, DUET, SEA, QUESTION. "All these shapes sound great". FOG, DUET, SEA and QUESTION also open longer pieces, so that they do not always begin with four tellings of the tune. EROSION stays in miniatures: its grains come early and "spoil some of the surprise".
- **Endings** "do all sound the same". Now six: ARRIVAL (the old one), ANSWER, FLOOR, AFTERTHOUGHT, GATHERING, GRAINS. "The five endings sound great!!! The miniatures feel more like individual koans now."
- **Sounds:** out of eight new ones he kept the three that ripple, now SILT, EMBER and HALO. The names are "fine by me for now": he will rename sounds and modules once a version works.

**Checked in the sketch.** 600 miniatures, 400 standard pieces and 120 long ones, all shapes, endings and modes: no errors, no home note before the ending, nothing outside the mode. Sounds 1 to 5 are bit for bit what they were.

**Traps for whoever builds them.**
- The home note is no longer "the last two notes". In FLOOR the tune goes on after it, and in GRAINS the grains play it first. Any rule that says "except the last notes" (the pond's level, the arrival after a silence, the check for early home notes) must ask instead: is this the home note, and has the ending begun? The sketch keeps that moment in `HOME_AT`.
- A home note with an arrival of 3 s or more (FLOOR) keeps it in every sound.
- In AFTERTHOUGHT, nothing may fill the 17 to 19 s: no veil, no thread, no comet beyond the short one.
- SEA holds two low notes for 104 s. Watch the 8 dB rule and the voices.
- EMBER's overtones outlive the tone, so "the quietest voice goes first" must look at the whole note, not at the tone alone.
- SILT's tone takes 1.64 s to arrive. In fast modules (RAIN, with notes of about 2 s) listen whether anything is left of the tune.

---

## 2026-12-17: PAIR was too loud (Ashveen heard 5b)

**Heard (Ashveen, on 5b):** "everything sounds great". So SEED, MIST, STILL, DEEP, CLIMB, STRANGER and PAIR are `[HEARD]`, with one exception: PAIR is noticeably louder than the other modules.

**Measured first, and he was right.** In a full mix (30 minutes, 8 seeds, stereo power, so that a note panned hard to one side counts as much as one in the middle) PAIR had the highest mean level of the 13 modules: -37.6 dB, against -39.8 for TUNE and about -41 for WANDER, CLIMB and DEEP. It is the steadiest, with hardly a gap, so it does not sound like a few loud moments but like a level that stays up. (The old check adds the two sides before measuring, which makes wide notes look 3 dB quieter: that is why PAIR passed it alone.)

**Done:** both notes of every pair are 6 dB softer than the sketch has them (`PAIR_TRIM_DB` in `piece.c`; 3 dB moved the mean only 1 dB, because the pond's level answers a softer note by letting the next one in louder). Now PAIR's mean is -40.0 dB, equal to TUNE's, and its loud moments (90th and 99th percentile) are within 0.2 dB of TUNE's. The sound and the notes of PAIR are otherwise unchanged. Same seed, same piece (8 of 8). The 8 dB rule over the median note in the full mix, 8 seeds, 30 minutes: 5.6 to 8.7 dB (8.7 in one seed, an ASK phrase again: the median note is a little lower now, as before I lowered nothing for the rule).

`piece_check` has two new switches for this kind of check: `PC_STEREO=1` (measure both sides' power) and `PC_RMS=file` (write the 100 ms levels, to compare modules in the full mix). It also prints the loud-moment percentiles.

**For Ashveen to judge by ear:** PAIR again, alone and in ALL. Is it now level with the modules around it? If it is now too soft, say by how much: it is one number.

---

## 2026-12-17: milestone 5b, the seven other modules, and the test screen

**Heard (Ashveen, on 5a):** "all the modules sound great". So TUNE, WANDER, ASK, DUST, DOUBLE and COUNTER are `[HEARD]`.

**Done, waiting for Ashveen's ears.** SEED, MIST, STILL, DEEP, CLIMB, STRANGER and PAIR are modules now, ported from the sketch's `SEED_` ... `PAIR_`. The ALGO knob has 13 positions (ALL, then TUNE, WANDER, ASK, DUST, DOUBLE, COUNTER, SEED, MIST, STILL, DEEP, CLIMB, STRANGER, PAIR); ALL goes through them in that fixed order until the form (5c) exists.

**Part 1, the test screen (temporary, in `app.c`, milestone 6 replaces it).**
- The screen shows SOUND and MODULE (the knobs' choices) in the biggest bold font (L). "COUNTER" and "STRANGER" fit at that size, so nothing is shrunk (the code would shrink only the line that does not fit). The key diagram, OCT, DIST, STEP, REST, TUNE and MIDI-in are gone from the screen. K1, K2 and K3 still work and still flash their value in the header.
- Under them, the module's cycle: a row of blocks, one per step of the current visit, the visit's number ("1ST", "2ND") and the name of the phrase in small letters. The sounding step is amber; steps already played are dim; the next one blinks while it waits out its silence. The piece decides a step as the one before ends but its notes sound later, so each step keeps the time its first note really sounds (`piece_view`), and the block lights then. In ALL, the module list is shown under it with the current module lit.
- DICE only: K4 is unused; PLAY always uses `TUNE_DICE`. `tune_first` and `tune_dice_old` stay in `piece.c` for the sketch comparisons. The K4 lines of `piece.txt` are replaced.
- Turning MODULE while playing switches at the next gap: what rings is left to ring and the new module's first step begins about 2 s on. If the step now waiting its silence has not sent any note to the audio yet (more than 2 s to go), it is taken back (its notes, grains and tails) and the new module is decided at once; otherwise the step that is about to sound plays and the new module follows it. The piece is told only when the knob has rested for 0.6 s, so a quick turn over several detents does not start the modules in between.

**Part 2, the modules** (each is steps in `module_step()`, with the modules' own dice `P.M`).
- SEED: the tune's first 2 notes, then more, then all (3 or 4 steps, the sketch's set of lengths), a tail after each.
- MIST: four low drops, each with three high sparks; the next drop 7 to 10.5 s after the last one began (the last one 3 s more). The second visit draws other drops.
- STILL: one drop 3 s in, a 19 s tail, the next module 30 to 38 s after it began.
- DEEP: a drop, then 7 s later the tune an octave down, very slow, soft; second visit: the phrase D, low and slow.
- CLIMB: the rising phrase N, grains on its last three notes, then again with its second half an octave higher.
- STRANGER: the held-back notes (three at most, in the dice's order), each alone and close with a tail, then 10.5 s later the start of the tune from far; then all of them together. After that, the later phrases B, D, E, H and N are made again from the sketch's raw phrases with the held-back notes in the palette (WANDER, the sparks and PAIR use that palette too); the second visit has the tune take one in as its last note.
- PAIR: each note of the tune with a note under it, struck together (the second a hair late, 40 to 140 ms), slowly; then backwards from far; the second visit begins with the wide pairs.
- New in the engine: a step can ask for the next one to start a set time after it began (`gap`), as the sketch does for MIST, STILL and STRANGER's loop; such a step is decided 4 s before its notes.
- Heard alone, over and over, the modules with two kinds of visit (DEEP, STRANGER, PAIR) take turns: first, second, first, ...

**Things I had to decide (tell me if you disagree).**
1. DEEP's "tune an octave down" is an octave under the tune as first made. When the piece's tune was already put an octave down (one DICE tune in three, `STYLE.md` 3), DEEP plays it as it is, not two octaves down, which would be below the speaker's reach.
2. STRANGER when the tune uses every step of the mode (no held-back note): it is silent and passes at once. The form (5c) must never deal it then (the sketch's "reserve").
3. PAIR and the pan rule: `PAN_APART` has no clear meaning for two notes struck together. I kept the sketch's design (one note left of the middle, the other right, 0.28 apart) with the approved stretch (twice the distance from the middle), so the pair stands about 0.22 and 0.78. Each pair's two notes are placed together; the second telling (backwards) has the same places as the first; after PAIR the next phrase is placed against the middle. **Proposal if it sounds too wide or too samey:** move the backwards telling's centre away from the first by 0.3 (as the rule does for phrases), or narrow the pair. Not done.
4. MIST, STILL and DEEP's drops reach down to MIDI 35 (B1 in E Dorian), the sketch's range, below the E2 floor used for the tunes. On the FM-1's own speaker the lowest ones may be only their harmonics. Not changed.

**Measured** (piece_check, 12 minutes each, 5 sounds, 3 seeds, DICE, every module alone; and the full mix, 30 minutes, 5 sounds, 3 seeds, all 13 in turn).
- **Same tune, seed and settings, the same piece:** 150 of 150 runs.
- **The 8 dB rule, each module alone** (loudest phrase over that module's own median note; judge the full mix): SEED 8.1, MIST 8.3, STILL 5.2, DEEP 7.5, CLIMB 5.0, STRANGER 8.8, PAIR 9.4. Alone, a module is compared with its own median note, so these say little.
- **Full mix: the loudest phrase is 3.9 to 8.6 dB over the median; two runs break the rule: 8.6 dB (BLOOM seed 1) and 8.1 dB (DUSK seed 2).** Both are an ASK phrase, one of the modules you approved. The new quiet drops lower the median note, so every other phrase stands a little higher above it. As you said before, I did not lower anything for the rule.
- **Notes at once:** PAIR alone fills all 12 voices (the most the sound allows); 92 to 199 strikes in 12 minutes find all 12 taken and the quietest voice is reused. I measured the voice reused: 52 to 86 dB under the new note (median 71 dB), so nothing audible is cut. In the full mix 12 voices too, 52 strikes at most in 30 minutes.
- **Grains:** at most 10 at once in the full mix (16 allowed), 0 cut short.
- **Memory:** free **40,296 B** (was 40,600 B; the test screen and the seven modules together cost 304 B). Not measured: processor (PAIR needs no more voices than the 12 the plan already counts; the grains are the same).
- All host tests pass (basic, companion, synth, piece, grains). `piece.txt` has a block for each new module alone and one for the screen's cycle and the module switching. `piece_check` prints the most notes sounding at once and the strikes that found all 12 taken; its 8th argument is the module, 1 to 13.

**For Ashveen to judge by ear:** the emulator (https://ashveenp.github.io/petitgrain/emu/). Switch on, turn ALGO (MODULE) to a module, press PLAY. Watch the blocks light as the notes come. Try turning MODULE while it plays: it should change within a few seconds, leaving what rings. Listen to each new module alone, then ALL.
1. SEED: does the tune assemble itself, 2 notes, more, all? 
2. MIST: four low drops with sparks over them, are they far apart enough to feel like drops, not a tune? STILL: almost nothing, one drop and a long tail, does it sit at the edge of hearing?
3. DEEP: the tune an octave down, very slow: still the same tune, or too slow to recognise? Too low for the FM-1's speaker?
4. CLIMB: the rising phrase, grains on its end, then again with its second half higher.
5. STRANGER: the held-back notes alone and close, each answered from far, then together. After it (in ALL) do the later phrases sound as if they have taken in the new notes? Do they sound strange or wrong with the tune?
6. PAIR: pairs struck together, slowly, then backwards from far: too wide on headphones? Too thick low down?
If something is off, tell me which module, about when, and what you hear: I will measure first.

---

## 2026-12-16: milestone 5a, the first six modules

**Done, waiting for Ashveen's ears.** TUNE, WANDER, ASK, DUST, DOUBLE and COUNTER are modules now, ported from the sketch's `compose()`. The fixed list of scaffolding steps (`STEPS`) is gone.

**What was built.**
- `piece.c`: a module is a few steps (`module_step`), each a call the sketch makes, worked out one at a time just ahead of its notes. The building blocks stay (`K_TELL`, `K_CT_ALONE`, `K_TOGETHER`, `K_DOUBLE`, `K_GRAINS`, `K_BROKEN`); `K_VARY` became `K_WANDER`, and `K_COMET` (a step of its own) is gone: the tails now come where the sketch puts them.
- Ported as the sketch has it: TUNE (visit 1: four tellings; visit 2: from next door, then here; visit 3: the answer, then broken off), WANDER (three derived phrases from the sketch's six places in turn, the second answered by grains from the other side, the others by a tail), ASK (three phrases broken off and finished by a gather), DUST (two phrases by grains alone, the first only gather, flutter and smear), DOUBLE (two phrases with two copies each, the lag growing), COUNTER (alone twice, then with the tune; second visit together twice, the second further off).
- **Differences from the scaffolding it replaces, all toward the sketch:** the tails the sketch gives TUNE (after the last telling, 3 s before the next phrase), COUNTER (5 s before) and DOUBLE (1 s after) were missing and are in. The breath after a telling (5 s) now follows only TUNE, as in the sketch (the scaffolding also gave it to DOUBLE).
- The modules have their own dice (`P.M`: the starting place in WANDER's six, DUST's two phrases). The notes, the tune and the grains' gestures are untouched.
- **Temporary, for listening (goes in milestone 6):** the ALGO knob picks MODULE: ALL (the six in turn) or one alone, over and over; it is shown on the screen ("MOD"). It takes effect at the next PLAY or when the module now playing ends.
- Tests: `piece.txt` (a round of the six modules, the ALGO knob), `piece_check` has an 8th argument (the module) and prints when each module was decided. All host tests pass.

**Measured** (12 min, 8 seeds, all five sounds, every module in turn): the 8 dB rule holds in every one (loudest phrase 2.7 to 7.9 dB above the median note, 7.9 in BLOOM seed 1: the closest). Same seed, same piece. At most 9 grains at once in the six together, 11 in DUST alone (16 allowed), none cut short. Free memory **40,600 B** (was 40,712). Not measured: processor (nothing new that costs more than the grains of milestone 4).

**One thing to know.** Played *alone*, WANDER and DOUBLE come out TOO LOUD by the same check in some seeds (8.3 to 10.1 dB; also in BLOOM and BRONZE), because the check compares with that module's own median note and these two are mostly far, quiet notes with a few near ones. In a whole piece the rule holds as above. The DOUBLE and WANDER levels are the sketch's. If it sounds wrong by ear, say so: I will measure first.

**For Ashveen to judge by ear:** use ALGO to hear each of the six alone (turn it, then PLAY; or turn it during play and wait for the module to end). Does each sound like its sketch counterpart? WANDER: do the three places feel different, and does the second phrase's answer in grains come from the other side? ASK: does the gather finish each phrase well? DUST: two phrases only in grains, does the first (only gather, flutter, smear) sound calmer than the second? DOUBLE: do the copies get further away each time? COUNTER: does the second visit sound different from the first? Do the new tails after TUNE and DOUBLE sit at the edge of hearing?

---

## 2026-12-16, night: milestone 4 follow-up (Ashveen's first listening)

**Heard (Ashveen).** The grains "sound great", the stereo separation is very distinct, nothing poked out, hissed or crackled, the six gestures are convincing (the flutter may be a bit shorter than remembered: left as it is, it is the sketch's 1.8 s, and the gestures stay as they are for now). So the grains and their recordings are `[HEARD]`.

**Done, `[HEARD]` and approved (his option 2: "stereo placement sounds great for both the tunes and grains, adds a lot of interestingness").** Phrases now stand further apart left to right. The sketch's places (0.30 to 0.70) are pushed out to twice their distance from the middle (0.10 to 0.90 at most), and a phrase never stands within 0.3 of the one before it: if it would, it takes the mirror place, and if that is no closer, the place 0.3 away on the other side. No dice, so the notes are untouched (same notes, only the pan differs). The far double keeps its design (one side, the other, the middle) stretched the same way; the counter-motif is stretched. The grain lines keep the sketch's places (their gestures already travel across the room). `PAN_SPREAD` and `PAN_APART` in `piece.c` are the two numbers.

**Scaffolding rebuilt.** The grains now come in about a minute in (after the first four tellings) and run for eleven steps instead of four: grains alone (A, E, B, H, A2), a phrase broken and finished by a gather (E, A, B), and notes with a tail (B, H, A2), all the sketch's own calls. Then the rest of the old list as before. Measured, one piece of 12 minutes: 1,849 grains, at most 9 at once, 0 cut short, peak unchanged (notes loudest), the 8 dB rule held. Host tests all pass (basic 21, companion 12, synth 38, piece 51, grains 13); free memory 40,712 B.

**For Ashveen to judge by ear:** does a repeat or an answer now come from somewhere else (left, right), not only from further away? Is any phrase too far to one side on headphones or on the FM-1's own speaker? Do the grain steps come in at about a minute, and is there enough of them?

---

## 2026-12-16, night: milestone 4, the grains

**Done, waiting for Ashveen's ears.** The six gestures (gather, shatter, bounce, flutter, smear, rustle) and the comet tails are in, ported from the sketch without changing them. The emulator is published.

**What was built.**
- `synth.c`: seven recordings, one for each step of the mode, of the plain note (a new hidden row of the table of sounds, `PLAIN`: BLOOM's harmonics, all arriving together, no ripple, the sketch's slower fall). They are made when PLAY is pressed (the mode and the home note are known by then) at 44,100 Hz as the sketch does, through the same three filters, every fourth sample, in mu-law: the same 154,350 bytes reserved since milestone 1. Each is the note of its step between MIDI 58 and 69; every other pitch is reached by reading faster or slower, by octaves. The last 50 ms of each fades out, so a grain read past what was recorded does not end in a click. The recordings have their own dice, so the notes do not depend on them.
- `synth.c`: the grain player. 16 grains at once at most. Each grain's level is evened out when it starts (.11 over the root mean square of the slice it reads, as the sketch does), then it is windowed (the three shapes), panned (it may travel from one side to the other) and sent to the dry sound and to the echo and room (.62, .62, .30, the sketch's numbers).
- `piece.c`: the gestures and the comet, with their own dice (`P.G`) that change nothing in the notes. A gesture is worked out when its note comes within about 3 s, a comet one grain at a time, each from its own generator, so the same tune, seed and settings give the same grains whatever the main loop's timing.
- `app.c`: passes due grains to the sound, with their start inside the audio block to the sample.
- **Scaffolding** (milestone 5 deletes it): after the first eight tellings PLAY now goes through four grain steps, each a call the sketch makes: the tune A told by grains alone with a tail (GRAINS), the phrase E broken half way and finished by grains starting with a gather, the phrase B in notes with a tail one and a half seconds after it, and E again by grains, gather, flutter and smear only, with a tail. Then the old list as before.
- Tests: `tests/grains.txt` (13 checks), `tests/grain_gest.c`, `tests/grain_check.py` (gesture by gesture against the sketch), `tests/grain_check.c` (recordings). `piece_check` now plays grains too.

**Measured.**
- **Nothing old changed.** Notes before the first grain step are identical to before (fingerprints equal, 3 seeds, 3 tune sources, 1.5 min). BLOOM, POND, DUSK, GLASS and BRONZE are bit for bit as before (5 sounds, 2 min, same samples). Host tests: basic 21, companion 12, synth 38, piece 51, grains 13, 0 FAIL.
- **Recordings against the sketch's own** (E4, 0.1 s steps): level and fall within 1 dB. The sketch's recordings also differ from each other by up to 6 dB in a band: a harmonic is lifted at random, as in ours.
- **Each gesture against the sketch's**, same pitch, 12 gestures each, through the sketch's own synth and ours: same grain counts (23, 21, 12, 29, 9, 25), loudness within 0.7 dB, peak within 0.6 dB. Comet tail 12 s: 54.1 grains (sketch) and 54.2 (ours) on 200, loudness equal. **The recordings do shape the sound**: per octave band, ours minus the sketch's, mean error 2 to 3 dB over pitches 43 to 78 (up to 6 dB at the lowest pitch above 3 kHz and at the very top). That is the part to listen to.
- **80 pieces, 5 sounds, 12 minutes, DICE:** 477 to 945 grains each; at most **10 at once** (sketch 9, plan 11), 0 cut short; **peak never rose** (largest rise with grains: 0.00 dB, the notes stay the loudest thing; loudest sample -17.1 dBFS before the +12 dB boost, so about -5 dBFS in the firmware: the 6 dB left for the grains was not needed here, milestone 5 puts more of them in); the 8 dB rule held in all 80 pieces (7.5 dB at most).
- **How loud, in a section of grains:** 23 to 28 dB under the notes (rms over 5 s), the target of STYLE.md 6 (20 to 30 dB).
- **Memory:** free **40,728 B** (was 51,568: 10.8 KB for the grain list, the waiting list, the queue, the grain voice and the code). The 8 KB the build keeps spare is still kept. Milestones 5 and 6 have 40 KB.
- **Recordings take about 0.5 s on the real chip, lower bound** (7 notes of about 8 sine waves for 1.9 s, 35 instructions per wave and sample at 360 MHz); 0.9 s if the chip does 0.6 an instruction a clock. It happens when PLAY is pressed (the screen is not yet drawing anything during it: milestone 6 puts it behind the start page).
- **Processor, grains:** a grain costs about 3 times a sine wave per sample on the host (7.4 ns against 2.5 ns), so about 100 instructions per sample. Lower bound: 6 grains at once 6 % of one core, 10 at once 10 %, 16 at once 16 %. On top of the notes (46 % busiest, 59 % worst case) this stays under the whole core in the lower bound and needs the second core, or fewer harmonics, if the chip is slower than that. Not measurable here.
- **Reading past the end of a recording:** 1.7 % of grains in those pieces (pitch 70 and above with a long, fast grain: a smear at E5). The 50 ms fade makes it silent, not a click. It is the cost of seven recordings against forty.

**For Ashveen to judge by ear:** the emulator (https://ashveenp.github.io/petitgrain/emu/), K4 on FIRST or DICE, any sound, PLAY and wait about four minutes (the grain steps come after the eight tellings). Listen for:
1. Are the six gestures as good as in the sketch? In order of appearance: the grains alone (A), then E broken and finished by a gather, then B in notes with a tail, then E by gather, flutter and smear.
2. Do they sound like the same sound as the notes (the recordings are of the plain note, in every sound)? Do the high ones (above E5) or the low ones (below E3) sound thinner or duller than the sketch? That is what the seven recordings could change.
3. Are the tails at the threshold of hearing: there when you listen for them, never poking?
4. Does anything click, hiss or sparkle?
If something is off: tell me which gesture and about how high or low it was, and I will measure it.

---

## 2026-12-16, night: louder output and tunes an octave lower

**Done, waiting for Ashveen's ears.** Ashveen heard the wider DICE ("way better"), said not to lower phrases that break the 8 dB rule, found the volume low even with MASTER at 100 %, and asked for tunes that can start an octave lower.

**Volume: +12 dB.** The piece was balanced with its loudest sample at -18.1 dBFS at most (80 pieces, 5 sounds, DICE and FIRST, 12 minutes), so even MASTER at full left 18 dB unused. `OUT_BOOST` in `app.c` multiplies the output by 4 (+12 dB): loudest sample about -6 dBFS, median note about -22 dBFS. I kept 6 dB spare because the grains and the end of the piece (milestones 4 and 5) will add to the peaks. The output now stops at full scale (it would have wrapped round before). The balance between phrases, sounds and the notes played on the keys is untouched; the keys are 12 dB louder too. One test followed from this: `synth.txt` line 46, the far note's `peak_db_max`, went from -24 to -12 (it measured -29 before and -17 now). If it is still not loud enough, say how much: the number is one constant.

**Tunes an octave lower.** One DICE tune in three is put 7 steps (an octave) down, if its lowest note stays at or above E2 (MIDI 40, 82 Hz); about a quarter of pieces in practice (502 of 2,000). Only A, A2 and C (the tune's tellings) go down; B, D, E, F, H, N and the counter-motif keep their places. FIRST, OLD and KEYS are unchanged (same fingerprints as before). K4 DICE does it; there is no setting yet, milestone 6 decides. **Is there a reason not to? Yes, two, and I did it anyway with a floor.** (1) `STYLE.md` 5 records that the tune an octave down was heard as too loud, because low notes pile up; the pond's level and the dice-free rules soften that, but I did not add an extra cut. (2) The 8 dB rule breaks more often in lowered pieces: 4 of 19 (worst 9.4 dB, mean peak 6.6 dB over the median against 4.3 for the others), because lowering the tune lowers the median note, so every other phrase stands higher above it. Making the lowered tune softer made it worse, and making it 6 dB louder fixed the rule, which is the opposite of what you heard; so I changed nothing here and you said not to lower phrases for the rule. If you hear it pile up, say so and I will pick between a cut, a smaller chance, or a higher floor.

**Checks.** Host tests all pass (basic 21, companion 12, synth 38, piece 51), firmware builds (free 51,568 B), FIRST and OLD pieces give the same fingerprints as before, BLOOM/POND/DUSK synth untouched.

**Heard (Ashveen, 2026-12-16, night).** The volume is right with +12 dB, and the low openings sound good, so both stay as built (the 8 dB rule, broken more often by lowered pieces, is not acted on, as he said).

**For Ashveen to judge by ear:** the emulator, K4 on DICE, many PLAYs. About one in four should open low. Is the volume right with MASTER where you like it (and not too loud on the keys)? Do the low openings sound good, or do they muddy? Does the low tune plus its high cousins (B, E, H) still feel like one piece?

---

## 2026-12-16, night: wider DICE (milestone 3, follow-up)

**Done, waiting for Ashveen's ears.** Ashveen heard milestone 3 and noticed that every DICE tune had the same structure. Measured on 5,000 tunes, he was right (65 % of intervals one step, 64 % of tunes only 3 or 4 steps from top to bottom, 53 % starting on the 5, 57 % ending on their longest gap). After he chose "both" (more shapes and a bigger range), DICE now picks one of six shapes: arch (the old tune), fall, leap and fill, question and answer, wave, climb, with a wider range, a free first note and gaps from seven lengths in five rhythm styles. The rules are in `STYLE.md` 3 (DICE version 2, `[PROPOSAL]` until ten openings have been heard). The desktop sketch is untouched.

**K4 now has three positions** (all temporary, milestone 6 removes them): FIRST, DICE (the new one) and OLD (the first DICE, to compare by ear). The screen and the message say OLD.

**Measured, 5,000 tunes each** (`app/tests/dice_stats.c`, and `engine_check.py` checks the rules and the spread on every run):
- First note: no note above 19 % (old: the 5 on 52 %).
- Range from top to bottom of 5 steps or more: 43 % (old: 4 %).
- Shapes: 16 to 17 % each. Notes: 4 on 35 %, 5 on 40 %, 6 on 20 %, 7 on 6 %.
- Intervals: 55 % single steps (old 65 %), 25 % thirds, 15 % fourths, 6 % fifths or sixths.
- The commonest gap pattern is 0.3 to 0.7 % of tunes (old 2.1 %). The commonest interval pattern is 3.8 % (old 1.7 %): the leap-and-fill and climb shapes are narrow under the rule of 3 or 4 steps heard, so some intervals repeat more than before. If it still sounds samey, that is where to look.
- It never fell back to FIRST. 3,000 old-DICE tunes still agree with the sketch's rules and spread (kept as OLD).

**Nothing old changed.** `synth.c` is untouched, so BLOOM, POND and DUSK are as before (fingerprint `263ae124` from milestone 2b). FIRST and KEYS are untouched. Host tests: basic 21, companion 12, synth 38, piece 51, 0 FAIL. Firmware builds, free memory 51,584 B (same as before).

**Loudness: one thing to know.** The rule (no phrase more than 8 dB over the median note) is broken now and then in POND, by about 1 piece in 60 at 6 minutes: 8.1 dB with the new DICE and 8.3 dB with the old, so this is not caused by the wider tunes. Earlier I wrote that milestone 3 never broke it; that was true for the 30 runs I tried and not for more. Two worse cases came out of a bigger search: POND seed 6 (9.0 dB: a tune 7 9 7 6 whose phrase B comes out as four equal high notes, as in the sketch) and seed 11 (8.2 dB: a phrase that reaches high steps). Tunes with a one-note phrase are now rarer (0.4 % of tunes, old DICE 5 %). I did not change the loudness, since how to even out high notes is a musical choice; see the question below.

**For Ashveen to judge by ear:** the emulator, K4 on DICE, press PLAY ten times. Do the openings now differ in shape (falling, leaping, question and answer, wavy, climbing)? Is any too wide to sing, or too odd? Then turn K4 to OLD and press PLAY a few times to compare. Does the new DICE keep the quality of the old one (a memorable little tune), or has it lost it?

**Question:** should a phrase that is louder than the rule allows be lowered by the firmware (as a person did by hand in the sketch), and if so by how much? It would affect about 1 piece in 60 in POND only.

---

## 2026-12-16, night: milestone 3, the engine

**Done, waiting for Ashveen's ears.** `piece.c` now makes a tune from the dice, from played keys (as a function, no screen yet), or takes FIRST, and grows everything from it as the sketch does: the palette and the held-back steps, the nine phrases (A, A2, B, C, D, E, F, H, N), the counter-motif, the small variations and the far double. PLAY tells the tune as before (three tellings) and then, as **scaffolding**, visits each other phrase once with a small change, the counter-motif alone twice and with the tune, and the far double on two phrases; then it goes round again with new changes. Milestone 5 (the form) deletes that list. **K4 is a temporary test switch**: turn it up for DICE (a new tune at every PLAY), down for FIRST. Milestone 6 makes the real setting (with KEYS).

**What was built** (all in `app/piece.c`, `piece.h`):
- A tune and a phrase are plain data (up to 8 and 12 notes). `tune_first`, `tune_dice`, `tune_keys` make tunes, `piece_grow` makes the palette, phrases and counter-motif from any tune, `piece_vary` and `piece_narrow` are the sketch's `vary` and `narrow`. They take no state, so a new tune can be set up in the middle of a piece, which LONG needs four times.
- DICE tries the sketch's rules up to 20,000 times, then falls back to FIRST (it never did, in 3,000 rolls). KEYS needs 3 notes; fewer than 3 goes to the dice.
- The counter-motif tries every line the sketch tries (up to 16,807) and keeps the best by points plus a little dice. On the host, one tune and all its phrases take under 0.02 ms.
- Notes now wait in a short list, ordered by time, and are given their final loudness, the pond's level and their arrival (as the sketch does on its sorted list) when they come due, 2 s before they sound. The counter-motif plays between the notes of the tune and a far double comes back while its phrase is still going, so notes of different phrases interleave: the old way (decide a whole phrase at once) would have set their levels in the wrong order. For the old telling the order is the same, so nothing changed there.
- The far double is the sketch's (your choice): two copies, a lag and twice a lag behind (depth 0.75 and 0.93, 6 % and 12 % slower), the lag from 1.6 s up by 2.4 s each time to at most 8.5 s. `STYLE.md` now says so (it said 1.4 s and 1.7 s, a proposal).
- `tune` for BRONZE is the palette of whatever tune is playing.

**Checked on a computer.**
- **Nothing old changed.** The 38 notes of FIRST's three tellings are identical to before, note for note (time, pitch, loudness, depth, arrival, ring). BLOOM, POND and DUSK sound output fingerprint `263ae124`, as before. Host tests: basic 21, companion 12, synth 38, piece 46, 0 FAIL.
- **Same as the sketch** (`app/tests/engine_check.py`, with `engine_check.c`): 668 tunes (FIRST, edge cases, 160 rolled by the sketch, in all four modes and random home notes). Palette, held-back steps, all nine phrases and the counter-motif agree exactly (times within 0.015 s: the two round differently at ties). Where the 3rd and 4th longest gaps of a tune are equal, which gap the counter-motif answers is decided by rounding noise, in the sketch too: 244 such cases are accepted if the firmware's times are right for any way of choosing. 300 played-key lists: home note, steps and times agree exactly.
- **DICE** (3,000 tunes): every rule of the sketch's `tune()` holds. The tunes look the same as the sketch's: 5.18 notes (sketch 5.20), range 3.34 (3.34), last gap 1.56 s (1.57 s). The roll cannot match the sketch's tune for tune, since Python and the chip have different dice.
- **Loudness** (12 minutes, FIRST and DICE, 3 seeds, 5 sounds): no phrase peaks more than 8 dB over the median note. The worst is 7.6 dB (DUSK, FIRST, seed 2), then BLOOM 7.4 dB. Both are under the rule but nearer to it than before; they come from the scaffolding phrases (the counter-motif together with the tune adds up). Nothing was lost between deciding and playing (40 seeds, 20 minutes: the gap is only what is still to come).
- **Memory:** packed layout, free 51,584 B (was 54,164): 2.6 KB for the engine (the nine phrases, the list of waiting notes).

**Not done on purpose.** Modules, their order and the hand (milestone 5). Held-back steps are never heard (STRANGER and the last note are milestone 5). The tune's `tune` bits will need to follow what is allowed to be heard then. No screen for KEYS (milestone 6). The mode and the home note are still fixed at Dorian and E for FIRST and DICE.

**For Ashveen to judge by ear:** at least ten openings. Press PLAY with K4 on DICE, ten times, and say which tunes are dull and why (flat, too fast, too similar to each other, a leap that feels wrong). Then listen on to the other phrases: do B, D, E, F, H and N all feel like relatives of the tune? Is the counter-motif a second voice or a nuisance? Does the far double read as "far away" and not as an echo?

**Next:** milestone 4, the grains. Plan first, wait for the go-ahead.

---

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
