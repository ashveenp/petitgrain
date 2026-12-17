# STYLE.md: PETITGRAIN, a generative piece for the M-VAVE FM-1

Version 1.5, 2026-12-17 (KOAN, SONATA and SUITE, cast as lines, as in the Yi King; the tune no longer comes back alone between the cards; the listener sees the lines: sections 7 and 8). Everything musical here has been heard and approved in a desktop sketch. What remains open is marked `[PROPOSAL]`. All earlier drafts are void. Since then the firmware has moved ahead of the sketch in a few places, listed at the end of `SPEC.md`.

**For Claude Code:** this file decides how the piece sounds and behaves. If a feature breaks a rule here, stop and ask Ashveen. Do not add musical rules of your own: propose them here first.

`NEROLI.md` holds measurements of Eno's recording, as background only.

`reference/` holds the desktop sketch that made the music Ashveen approved: `piece.py` decides what happens when, `synth.c` makes the sound. When this text and the sketch disagree, ask. Port the behaviour, not the lines.

Labels: `[HEARD]` Ashveen listened and decided, which outranks everything. `[SOURCE]` Eno or the liner notes. `[PROPOSAL]` ours, not yet judged.

## 1. What it is

A piece of about 3, 7.5 or 21 minutes (KOAN, SONATA, SUITE) for one sound and the grains of that sound. It states a short tune that stops one note before home. It goes elsewhere, lets the grains carry the music, meets a phrase it has never played, and finds the tune again. The last note arrives only at the end.

**It writes a new piece each time:** a new tune, new phrases grown from it, and a new path through them.

The person holding it is a listener. They choose a mood, a sound, where they sit, and how much air there is. If they like, they can leave a few notes for the piece to grow from. They are never asked to perform, and nothing they do is wrong.

The name works twice. *Petit grain*, little grain. And petitgrain is the oil from the leaves and twigs of the bitter orange, the tree whose blossom gives neroli.

## 2. What it keeps from Neroli, and what it drops

| Neroli | Here |
|---|---|
| One keyboard part, one very carefully made sound `[SOURCE]` | Kept |
| Only the harmonics that belong to the mode `[SOURCE]` | Kept |
| A root that is rarely played `[SOURCE]`, though the recording does not clearly bear this out (see `NEROLI.md`) | Our own idea now: played once, at the end |
| No pulse `[SOURCE]` | Kept |
| A melody split by register into loops that slide apart `[SOURCE]` | Dropped: it cut our tune to pieces. What remains is the far double (section 5) |
| About an hour, one recording heard three times | About 7.5 minutes, or 3, or 21. Nothing is repeated to fill the time |
| Phrygian only | The listener chooses a mode, and the piece stays in it `[HEARD]` |

Some thirty generative or ambient firmwares exist for the FM-1. What sets this one apart: a form with an ending, a mode built into the sound, a tune you can recognise, and grains that take over the tune.

## 3. The tune, and what grows from it

In steps of the scale: 1 is the root (home), 5 the fifth, 9 the 2 an octave up, -2 the 5 below the root. Times in seconds at STEP 1.0.

### Where the tune comes from

| TUNE | |
|---|---|
| DICE | The firmware writes one. The default |
| KEYS | The listener plays 3 to 8 notes, and the piece is built from them |
| FIRST | The tune of the first piece: 5 7 6 4 5, gaps 1.7, 0.8, 0.8, 2.0. Its other phrases are now grown like any other's |

### DICE: rules for a tune `[HEARD]`

Version 2 (2026-12-16), approved by Ashveen after hearing many openings ("the wider dice is good", 2026-12-16). Ashveen heard the first DICE (the sketch's `tune()`) and found that every tune had the same structure: mostly steps, a narrow range, a start on the 5 half the time, four gap lengths. Measured on 5,000 tunes: 65 % of intervals were one step, 64 % spanned 3 or 4 steps from top to bottom, 53 % started on the 5, 57 % ended on their longest gap. The first DICE survives in the code only, for comparisons with the sketch.

What every tune keeps:
- 4 to 7 notes, between the 2 and the 10. Never the root. Two notes in a row are never the same (derived phrases drop a repeated note).
- **It uses three or four different steps of the mode, never more**, so that at least two are left unheard.
- Its highest note comes only once. It ends on 2, 3, 4, 5 or 6, never on its highest note.
- At most two leaps (a third or more), none wider than a sixth. After a leap of a fourth or more, the line turns back or moves by step.
- The longest gap is at least 1.8 times the shortest, and the last gap is not short (1.2 s or more).

The dice first pick one of six shapes, each equally likely:
- **Arch**: today's tune. Starts on the 3, 4, 5, 7 or 2, mostly steps up and down.
- **Fall**: starts high (7, 9 or 10), mostly steps down with one leap, ends on the 2, 3 or 4.
- **Leap and fill**: a leap of a fourth, fifth or sixth (mostly up, from a low start; sometimes down, from a high one), then steps back across the gap.
- **Question and answer**: two groups of 2 or 3 notes with a long pause between them. The second group moves the other way and settles.
- **Wave**: up, down, up, down, with 3 or 4 changes of direction.
- **Climb**: a rising line that turns back only for its last note or two.

**Register `[HEARD]` (Ashveen's request, 2026-12-16; "openings sound good").** One DICE tune in three is put an octave lower, 7 steps down, when its lowest note stays at or above E2 (MIDI 40, 82 Hz; the FM-1's speaker gives only harmonics below that); in practice about a quarter of pieces. Only the tune and its two cousins go down (A, A2 and C, the tellings): B, D, E, F, H, N and the counter-motif keep the places they were written for. D (A an octave down) and the counter-motif stay as they were grown from the unlowered tune, so D now plays about where the lowered tune sits and the counter-motif lies an octave above it. FIRST, OLD and KEYS are not lowered. Reasons it is not free: low notes pile up (the tune an octave down was heard as too loud, section 5), and the rule of 8 dB breaks more often (above).

The range depends on the shape: from top to bottom, at least 3 steps (arch), 4 (fall, leap and fill, question and answer, wave) or 5 (climb), and at most 7. The first note can fall anywhere from the 2 to the 10.

Gaps come from seven lengths: 0.6, 0.8, 1.0, 1.2, 1.5, 1.9 and 2.4 s, in one of five styles: even-ish with one long gap, long and short alternating (ending long), speeding up (ending on a long gap), slowing down, and one long breath among short gaps (always the pause in a question and answer). Each shape has its own choice of styles.

Measured on 5,000 tunes (`app/tests/dice_stats.c`, `app/tests/engine_check.py`): no first note above 19 %; 43 to 44 % span 5 steps or more (old: 4 %); no shape above 18 %; the commonest gap pattern is 0.3 to 0.7 % of tunes (old: 2.1 %); the commonest interval pattern is 3.8 % (old: 1.7 %, the shapes are narrower than the old rolls were wide). Intervals: 55 % single steps (old: 65 %).

### KEYS: a tune from the listener `[HEARD as a wish, PROPOSAL as made]`

1. Before the piece, they play up to 8 notes. They are heard plainly, in the chosen sound. Playing again replaces them.
2. **The firmware looks for the home note they did not play.** With the mode already chosen, it tries all 12 roots and keeps one whose scale contains every note played but whose root is not among them. That is the note the piece will withhold until the end.
3. In 3 snippets out of 4 such a note exists (tested on 16,000 random snippets in major keys). Otherwise it takes the best fit and moves as little as possible: a note outside the mode goes down to the next one inside, and a root goes up one step.
4. Their rhythm is kept in proportion, slowed so that the middle gap is 1.2 s, with every gap held between 0.6 and 2.6 s.
5. After that, the piece is the firmware's business. It never waits for them, corrects them or comments.

Fewer than 3 notes: use the dice.

### The palette

Drafts up to 0.9 used all six notes of the mode (the root aside) in every single piece. Nothing was held back, so every piece had the same colour. Ashveen's idea of notes "in the mode but never heard" showed the fault. `[HEARD]`

- **Every phrase uses only the steps the tune uses.** A derived note outside them moves to the nearest one inside. If that repeats the note before, it is dropped.
- The steps left over are **held back**. They are first heard in STRANGER, if the piece has that module, or else on the way to the last note.
- After STRANGER, all phrases may use them.
- A KEYS tune may use every step. Then nothing is held back and STRANGER is not dealt. If it has fewer than three different steps, borrow the nearest ones.
- Drops, tails and second voices obey the same rule.

### The other phrases

All derived from the tune (A), then passed through the palette, so each piece has its own:

| Phrase | How it is made | Character |
|---|---|---|
| A2 | A with another ending, the next palette note down | an answer |
| COUNTER | a second voice of 4 or 5 notes, written against A (see below) | a counter-motif |
| B | A two steps higher | lifted |
| C | during the piece: A without its last note. At the very end: the first two notes of A, then 3, 2 | **broken off**, then **the way home** |
| D | A an octave down, slower, at most 5 notes | a low walk |
| E | A backwards, moved up so that its top is the 12 | a high arc |
| F | the widest leap of A, made at least a sixth | a call |
| H | from the 12 down to the 2 by the sizes of A's own steps, then a low -2, in A's rhythm | the long way down |
| N | a low -2, then A's notes in rising order and a little beyond | the rising phrase. **Kept for the second half, and some pieces never play it** |

**The counter-motif** `[HEARD as a wish, PROPOSAL as made]`. It sounds in the tune's longest gaps and after its end. It stays entirely above or entirely below the tune. Among all the lines the palette allows, take the best by points: for moving when the tune goes the other way, for standing a third, fourth, fifth or sixth from the tune's sounding note, for range and for different notes. Against: steps next to the tune's note, and leaps over five steps.

If a derived note lands on the root, it moves one step. **No root is heard before the end of the piece.**

Drops are single low notes (-2, -3, -5, -7 or -9), left to ring under other things or alone.

### What makes a tune noticeable

Short, repeated and fairly close. `[HEARD]` A tune of 27 notes 3 s apart could not be noticed at all. But used 30 times in a piece it became gimmicky. `[HEARD]` So the tune is told at the opening, and after that only heard inside the cards that transform it, until the last line (section 7).

Each note strays by about 0.02 s. There is no beat underneath.

### Small variations

Each return changes at most one thing, always from the original, so changes never pile up:

- **cut:** the last note is missing
- **late:** the first note is missing
- **bend:** the last note moves one step
- **lean:** one gap is stretched by 70 %
- **shift:** the whole phrase moves one step
- **none**

If a change would land on the root, it goes to the neighbouring step instead.

### Modes

Dorian, Lydian, Phrygian, Mixolydian. Chosen before the piece starts. **Never changed or mixed during a piece:** tried, and it was confusing and broke the mood. `[HEARD]`

## 4. The sounds

The listener chooses one sound before the piece, and it stays for the whole piece. There are seven, and the catalogue stops there unless Ashveen reopens it: a longer list is browsed, not chosen.

| Name | In words | Status |
|---|---|---|
| BLOOM | Brighter. Arrives slowly, then opens. Each step of the scale has its own colour | Approved `[HEARD]` |
| POND | Dark. Arrives quickly, hardly more than a tone and its octave, deep ripples. Modelled on measurements of Neroli | Approved, "really great" `[HEARD]` |
| DUSK | Dark like POND, but it opens slowly and keeps a colour for each step | Approved `[HEARD]` |
| GLASS | A pure tone whose octave arrives about a second late, nearly as strong, under a faint shimmer. After Glide, one of four DX7 patches Eno published in 1987 | Approved, "quite distinct from POND" `[HEARD]` |
| SILT | The overtones arrive first, the highest one ahead, and settle downwards onto the note, which comes last and stays | Approved, "really stood out" `[HEARD]`. In the firmware since 5h |
| EMBER | The note dies early. Its overtones keep glowing, the octave arriving a second late | Approved, the same `[HEARD]`. In the firmware since 5h |
| HALO | The note and three octaves above it, together from start to end | Approved, the same `[HEARD]`. In the firmware since 5h |

BRONZE, a bell whose overtones were notes of the tune, left the catalogue on 2026-12-17 by Ashveen's decision: "Its overtones jar, and it clashes with the other sounds." It is still in the sketch. The presets are numbered 0 to 6 in the order of the list (BLOOM, POND, DUSK, GLASS, SILT, EMBER, HALO), and the number is what is saved (Ashveen, 2026-12-17: no separate saved numbers). A saved number that is not in the list loads as BLOOM and the other saved settings are kept. Change the order by changing the list. BRONZE's decisions marked `[HEARD]` are void with it; what it taught stays (see "Kept from BRONZE" below).

### What every sound shares

- Added sine waves, up to 16 harmonics a note. Nothing else makes the sound.
- It rings like a drop in a still, deep pond: about 26 s to die around E3, longer when lower. Notes inside a phrase ring about half as long.
- Pitch never moves. The one exception is the faint trembling of GLASS's three highest overtones.
- Room: long and dark, about 8.5 s. Echo: one repeat at 6.7 s, dark, fading into the room.
- **The grains are cut from the sound the piece is played in** (section 6). `[HEARD]` Ashveen, 2026-12-17, after comparing both: this replaces the plain recordings, the same for every sound, that the grains were first approved with (alongside BLOOM, heard alongside POND).

### A sound is a recipe, not code

**Write one note player and feed it a table.** A new sound must be a new row, never a new branch in the code. Each row holds:

| Field | BLOOM | POND | DUSK |
|---|---|---|---|
| Strength of harmonics 1, 2, 3... | about 1/k, 7 and up 4 dB lower | 1, 0.10, 0.011, none, none, none, 0.005 | 1, 0.12, 0.085, 0.05, 0.05, 0.04, 0.045, then 0.02 falling to 0.006 |
| Highest harmonic | 5 kHz | the 7th | 1.5 kHz |
| Keep only harmonics of the mode | yes | no, one recipe for all notes | yes |
| Arrival of the tone | 0.5 to 1.25 s | 0.02 to 0.08 s | 0.15 to 0.4 s |
| Arrival of the harmonics | one after another, up to 3 s | with the tone | one after another, 1.3 s to 3.6 s |
| One harmonic lifted by dice per strike | 7 dB | no, small random differences | 7 dB |
| Ripple | gentle, up to 42 %, slows as the note dies | deep, 10 to 13 dB, every 2 to 3 s | deep, as POND |
| Ripple left and right | nearly together | apart | apart |

The exact values are in `reference/synth.c` and `reference/piece.py`. In POND and DUSK the ripple comes from a second, slightly detuned copy of each harmonic (0.3 to 0.5 Hz away), which fades in after the strike.

- **No abrupt arrival.** Loud attacks distract. `[HEARD]` A quick arrival is acceptable only when the sound is dark. Whatever the sound, a note after a silence arrives later and softer, and the last root arrives slowest of all.
- Dark sounds need their high notes lowered by 0.25 dB a semitone above A3.

### GLASS: one row for each sine wave

GLASS, and SILT, EMBER and HALO after it, do not fit the table above, because their sine waves differ from one another in more ways. Give each wave its own line. This widens the table, it does not add a branch for each sound. They use the deep ripple of POND, and are dark sounds for the rule on high notes below.

**GLASS**

| Wave, as a multiple of the note | Strength | Arrival | Ring, against the tone's | Trembles |
|---|---|---|---|---|
| 1 | 1 | as POND | 1 | no |
| 2 | 0.62 | 0.7 s | 1 | no |
| 3 | 0.012 | 0.9 s | 0.8 | no |
| 7 | 0.085 | 0.9 s | 1 | yes |
| 11 | 0.06 | 1 s | 0.9 | yes |
| 14 | 0.02 | 1.3 s | 0.8 | yes |

- "Trembles": the phase of the wave swings by 0.9 radian, 2.88 times a second.
- The octave gets weaker on notes above A3, by half for each 14 semitones. Otherwise it pokes.
- Harmonics foreign to the mode are left out, as in BLOOM. In practice most notes keep three to five waves.

### Kept from BRONZE

What BRONZE needed, and SILT, EMBER and HALO use, stays in the table as settings of a row:

- **The level of the whole note.** A row can lower its whole note by some dB, the grains not included. BRONZE was 2.5 dB down; SILT, EMBER and HALO have their own values.
- **Quieter low notes.** BRONZE's low notes came out "too harsh" and measured 6 to 11 dB louder than POND's at the strike. Below C4, for each semitone: the tone is a little quieter and the overtones more so, by amounts each row sets. SILT, EMBER and HALO use 0.05 dB and 0.20 dB.
- **The weaker octave in the high notes.** Overtones more than about an octave and a fifth up get weaker as notes get higher (the rule below).

Gone with BRONZE: overtones that are notes of the tune, the twelve bits `piece.c` handed to the sound, and the option that makes everything arrive later in the low notes.

**All of these:** an overtone above 0.05 that would land on the home note is left out, except when the note struck is itself the home note. Otherwise the ending is given away from the start. Overtones more than about an octave and a fifth up get weaker as notes get higher, by half for each 14 semitones above D3.

### SILT, EMBER and HALO

Found by making all 108 combinations of four choices (what rings above the note, how it arrives, what dies first, how it moves), dropping the failures by measurement, and letting Ashveen hear eight of the rest in whole pieces. He chose the only three of the eight that ripple. So: **every sound ripples.** Sounds that trembled or stayed still were weak or disliked. `[HEARD]`

All three use POND's deep ripple, on every wave, and are dark, quick sounds wherever the rules ask. None trembles.

| SILT: wave | Strength | Arrival | Ring |
|---|---|---|---|
| 1 | 1 | 1.64 s | 1 |
| 2 | 0.34 | 1.32 s | 0.42 |
| 3 | 0.30 | 1 s | 0.42 |
| 4 | 0.20 | 0.68 s | 0.42 |
| 5 | 0.17 | 0.36 s | 0.42 |
| 7 | 0.11 | 0.04 s | 0.42 |

| EMBER: wave | Strength | Arrival | Ring |
|---|---|---|---|
| 1 | 1 | 0.05 s | 0.3 |
| 2 | 0.734 | 1 s | 1.4 |
| 3 | 0.243 | 0.06 s | 1.4 |
| 4 | 0.162 | 0.06 s | 1.4 |
| 5 | 0.138 | 0.06 s | 1.4 |
| 7 | 0.089 | 0.06 s | 1.4 |

| HALO: wave | Strength | Arrival | Ring |
|---|---|---|---|
| 1 | 1 | 0.05 s | 1 |
| 2 | 0.46 | 0.06 s | 1 |
| 4 | 0.17 | 0.06 s | 1 |
| 8 | 0.05 | 0.06 s | 1 |

- Arrivals are never quicker than the note's own arrival, which depends on its place.
- Level of the whole note, so that they sit beside the others: SILT 8 dB up (the sketch's 4 dB left it about 4 dB quieter than the others in the firmware, and Ashveen heard it so, 2026-12-17: median note now -33.5 dB, the others -32 to -34.5), EMBER 2.5 dB up, HALO 1.5 dB down.
- Below C4, for each semitone: the tone is 0.05 dB quieter, the overtones 0.2 dB quieter.
- The octave gets weaker above A3, as in GLASS. The rules marked "Both" above hold for these three too: nothing foreign to the mode, no overtone that gives the home note away, fewer overtones on high notes.

**Tried and dropped** `[HEARD]`, do not bring back unasked: TAMBOURA, REED, WELL, HUSK, anything that trembles as a whole, anything perfectly still, and a page where the listener builds a sound from four knobs (too few of the combinations were both good and different).

### Adding a sound later

1. Write it as a row. Render one phrase, one drop and one grain answer, beside the existing sounds.
2. Ashveen listens. Change one field at a time.
3. Then render the whole piece, and check the loudness rule in section 5.

## 5. The stage

What makes the succession of notes interesting is the sense of space. `[HEARD]`

**Each phrase has one place**, and keeps it. Depth runs from 0 (in front of you) to 1 (next door) and moves four things together: loudness (13 dB over the whole range), direct sound (from all to none), brightness, and speed of arrival. Each place also has a position from left to right. Within a phrase, notes step back very slightly (0.03 each).

Neighbouring phrases should be clearly apart: 0.08, then 0.62, then 0.3, then 0.85.

**Left and right.** `[HEARD]` The sketch's places hugged the middle (0.30 to 0.70), so a repeat or an answer sounded further away, not elsewhere. The firmware pushes them to twice their distance from the middle (0.10 to 0.90 at most) and never puts a phrase within 0.3 of the one before it (mirror place, else 0.3 away on the other side). Ashveen, 2026-12-16: "stereo placement sounds great for both the tunes and grains, adds a lot of interestingness". `PAN_SPREAD` and `PAN_APART` in `piece.c`. The grain lines keep the sketch's places.

**Loudness of low phrases.** The tune an octave down, at 7:00, was too loud in both sounds. `[HEARD]` Cause: low, close and long notes pile up, and the A-weighted measure hardly sees them. Pieces that write themselves need rules for this, not repairs:

- **The pond has a level.** Before each note, estimate how loud everything still ringing is. If there is little room left, strike more softly, by up to 9 dB. Low notes count two and a half to four times.
- **The room has favourites.** In the sketch, some pitches come out up to 7 dB louder because the reverb resonates on them. Measure every pitch once, in each sound, on the final reverb, and store a correction. The sketch's own table is useless elsewhere.
- The tune an octave down is also played 8 dB lower.
- Checked on five different pieces: no phrase peaks more than 8 dB above the median note, measured flat.
- **Output level.** `[HEARD]` The piece was balanced with its loudest sample 18 dB under full scale, and with MASTER all the way up it still sounded subdued (Ashveen, 2026-12-16). The firmware now raises the whole output by 12 dB (`OUT_BOOST` in `app.c`): loudest sample about -6 dBFS (measured -18.1 at most on 80 pieces), median note about -22 dBFS. That leaves 6 dB for what grains and the end of the piece add; the output stops at full scale instead of wrapping round. The balance between phrases is untouched.
- **The rule is occasionally broken, and Ashveen has said not to lower phrases for it** (2026-12-16): about 1 piece in 60 in POND, and about 1 in 5 of the pieces whose tune starts an octave lower (up to 9.4 dB), because the lowered tune lowers the median note and so every other phrase stands higher above it.

**The far double.** In the middle of the piece, some phrases are followed by themselves from far away: two copies, the first a lag behind (depth 0.75, other side, 6 % slower) and the second twice that lag behind (depth 0.93, 12 % slower). The lag begins at 1.6 s and grows by 2.4 s each time, up to 8.5 s. This is what is left of Eno's sliding loops. `[HEARD]` in the sketch's DOUBLE module; Ashveen chose these numbers over the earlier proposal (1.4 s, then 1.7 s more, one copy) on 2026-12-16.

## 6. The grains

**Nothing is heard that the piece has not already played.** Grains are cut from recordings of the piece's own notes in the sound it is played in, one per step of the mode, made when PLAY is pressed.

Between melody and rustle there is a continuous path, and grains travel along it. Clean grains were only "a variation of the sound used". Pure rustle contributed nothing. `[HEARD]` So each melody note gets a small event of its own:

| Gesture | What happens |
|---|---|
| Gather | 20 shards rush in from both sides and become the note |
| Shatter | The note, then 18 fragments flying outwards, rarer and rarer |
| Bounce | A dozen repeats, closer and closer, like a ball settling |
| Flutter | A trembling that speeds up, slows down and crosses the room |
| Smear | 9 long overlapping grains, up to 14 cents out of tune |
| Rustle | 22 slivers of 10 to 28 ms, so short that pitch becomes breath |

- **Approved as they are: "behaving perfectly".** `[HEARD]` Do not change the gestures or the tails: when, how many, how long, how loud, where.
- **The recordings come from the chosen sound** `[HEARD]` (Ashveen, 2026-12-17: he compared this with the plain note and prefers it; the old line, "the recordings use the shorter, plain note, without ripples", no longer holds). When PLAY is pressed, the piece's sound plays each of the seven steps of its mode, in its mode and home note, and each is recorded: 1.9 s, in the octave from MIDI 58 to 69, the last 50 ms faded out, as before. The recording starts at the strike, except for sounds that open slowly (BLOOM and DUSK), which skip their first second. No ripple in the recordings. GLASS keeps its trembling. A sound changed during a piece (the test screen) is heard in the notes at once and in the grains from the next PLAY. Each grain is still levelled by the loudness of the slice it reads, so the grains' loudness does not depend on the sound's own level.
- Never the same gesture twice in a row. Except in bounce and smear, a plainer grain underneath keeps the pitch audible.
- **Damped.** The first version was too restless in its attacks. `[HEARD]` A struck grain now opens over a third of its length, on a curve. Only smear grains are out of tune. All others move by octaves only.
- **The comet tail.** After a phrase, sparks of 40 to 130 ms, one and mostly two octaves up, drift from side to side. They drop fast to the edge of hearing, then stay there for 8 to 26 s and get rarer instead of quieter. `[HEARD]` Aim for 20 to 30 dB under the notes.
- At most 9 grains sounded at once in the demo.

Grains do four jobs: finish a phrase the notes have dropped, answer one from the other side, play the tune alone, and leave tails in the silences.

## 7. The form

Two earlier tries failed by ear. One fixed road made pieces "the same in different outfits" (0.8). Fourteen modules with weighted dice still "tend to sound a bit similar" (0.9). `[HEARD]` Measured, those fourteen were about four gestures: none was fast, none sustained, none struck notes together, and every piece visited most of them. So: fewer modules per piece, and modules that differ in kind. `[HEARD]`

### The modules

HOME is in every piece. TUNE and SEED only open one. The other fifteen are cards. Four more modules exist only for openings: see "The openings".

| Module | What happens | Second visit | How full | Where | Made of |
|---|---|---|---|---|---|
| TUNE | The tune, its answer, the tune from further off, then broken off | none: it is only an opening now | 1 | middle | notes |
| SEED | The tune assembles itself: two notes, then more, then all | | 1 | middle | notes |
| MIST | Four low drops, with sparks | other drops | 0 | low | both |
| STILL | One drop, one long tail, almost nothing | another drop | 0 | low | both |
| DEEP | A drop, then the tune an octave down, very slow | the low walk | 0 | low | notes |
| STRANGER | The held-back notes, one by one, alone and close. After each, the start of the tune answers from far away. Then they sound together | the tune takes one in, as its last note | 0 | middle | notes |
| WANDER | Three derived phrases from three places, one answered by grains | others | 1 | everywhere | both |
| ASK | Three phrases broken off by the notes and finished by the grains | others | 1 | middle | both |
| CLIMB | The rising phrase, then again, its second half an octave higher | never | 1 | high | notes |
| PAIR | The tune in slow pairs of notes, struck together. Then backwards, from far | wider pairs | 1 | middle | chords |
| COUNTER | The counter-motif twice alone, then together with the tune | together twice, the second time further off | 2 | middle | notes |
| DOUBLE | Two phrases, each followed by two ever more distant copies. The lag grows | longer lags | 2 | middle | notes |
| DUST | Two phrases carried by grains alone | others | 2 | high | grains |
| TIDE | Two low notes rock to and fro for 40 s, coming and going. The tune floats over them | the high arc instead | 2 | low | notes |
| SHOAL | Six phrases enter one after another and cross | same, other timing | 3 | everywhere | both |
| HAZE | Grains drawn out until they touch: a slow cloud on two or three notes, the only thing that lasts. One fragment inside it | a whole phrase inside it | 3 | middle | grains |
| RAIN | The tune, fast, light and high, thickening to about 4 notes a second, then thinning into sparks | other notes | 3 | high | notes |

All approved, and two pieces made from different hands "sound quite different". `[HEARD]`

PAIR was the loudest module in the firmware's full mix, and is now 6 dB softer there: "on par with the rest". `[HEARD]`

TIDE sways but keeps no beat: each swing strays by up to 7 %.

**HOME** is two draws, one after the other. First the way there: WHOLE (tune and answer), BARE (nothing more), FAR (from next door), SPARKS (grains play the tune), TOGETHER (tune and counter-motif at once, likeliest if COUNTER was played), CHORDS (PAIR once more, if it was played). Then the ending, one of six: see "The last note".

### Three forms, and the lines

Ashveen's design, 2026-12-17. He heard one of each: they "sound like proper pieces, they have a structure, they work on their own, and they are interesting to listen to". `[HEARD]` This replaces the three lengths (MINIATURE, STANDARD, LONG), the hand of six cards and the five chapters.

| Form | Cast | Minutes, usually | From, to |
|---|---|---|---|
| **KOAN** | a trigram: opening, middle, ending | 2.6 | 1.5 to 4.2 |
| **SONATA** (the default) | a hexagram: opening, four middle cards, ending | 7.4 | 6 to 9.1 |
| **SUITE** | three hexagrams, one for each movement | 21.5 | 18.5 to 23.5 |

**A line is a card.** As in the Yi King, the form is cast as lines, yin or yang, read from the bottom up. The order of the lines is the order of the piece. Yin is bare, yang is full. The line says which kind of card comes, and the dice choose which one. An opening and an ending are cards too, with a fixed seat: always first, always last.

| Line | Yin | Yang |
|---|---|---|
| First (bottom): the opening | QUESTION, FOG from MIST, STATEMENT. In a KOAN also EROSION | DUET, SEA, FOG from HAZE |
| Middle: a card | fullness 0 or 1: MIST, STILL, DEEP, STRANGER, WANDER, ASK, CLIMB, PAIR | fullness 2 or 3: COUNTER, DOUBLE, DUST, TIDE, SHOAL, HAZE, RAIN |
| Last (top): the ending | home comes out of silence: ARRIVAL, ANSWER, AFTERTHOUGHT | home comes while things still sound: FLOOR, GATHERING, GRAINS |

**Every moment belongs to a line.** The first line tells the tune. The middle lines transform it: slower, in pairs, broken off, in grains, far away. The last line may find it again. In between, **the tune by itself never comes back.** `[HEARD]` It used to, two or three times in a SONATA, as a leftover from the old form ("the tune is missed, then found"). Ashveen: "That doesn't please me a lot." Then, of the same SONATA without it, nearly five minutes of it without the plain tune: "I think this is the right decision. The stretch without the plain tune wasn't dull or weird at all."

**The odds are those of the yarrow stalks:** in 16 throws, 5 young yang, 7 young yin, 3 old yang, 1 old yin. So yin and yang are equally likely, but yang turns into yin three times as often as the reverse. An old line **moves**: it is on its way to its opposite.

**Moving lines.** When the card of a moving middle line comes back, it comes back as a card of the opposite kind, not yet in the piece, and never again as itself. On average one card in a SONATA does this. A moving first or last line only counts for the next hexagram (see SUITE).

**The lines have their own dice**, apart from the other decisions of the form.

**Never shown as an oracle:** no names of hexagrams, no texts. The listener sees the lines (section 8) and does not cast them.

### The openings

| Opening | The idea | Made of |
|---|---|---|
| STATEMENT | The tune is told, plainly | TUNE, its four tellings |
| FOG | No tune at first. It condenses | MIST or HAZE, then SEED |
| DUET | The second voice starts alone. The tune joins it | COUNTER, DUO |
| SEA | Two low notes never stop rocking. Everything else floats over them | SEA |
| QUESTION | The notes never finish the tune. The grains do it for them | QUESTION |
| EROSION | The tune comes back six times, and its notes turn to grains, until one is left | EROSION |

Four modules exist only for these. They are not cards and are never dealt:

- **EROSION.** Draw the order in which the notes will go. Six tellings, the first with all the notes, the last with one. A lost note is replaced by one gesture of grains at its place and time, from the other side. Each telling is a little further off (0.14, then 0.06 more each time). **In a KOAN only:** in a longer piece "the grains arrive quite early and spoil some of the surprise." `[HEARD]`
- **DUO.** Two rounds: the high arc with the counter-motif in front, then the tune in front with the counter-motif behind.
- **SEA.** TIDE's two low notes for 104 s, coming and going. Over them: the tune at 13 s, the high arc in grains at 40 s, the phrase B far off at 63 s, the tune's answer close at 84 s.
- **QUESTION.** Four phrases broken off by the notes: the tune two notes from its end, the tune after one note, the high arc one note from its end, the tune half way. Grains finish them, beginning with a gather, except the second, which nobody answers for 9 s. Then the other way round: the grains begin and the notes finish.

In a SONATA or a SUITE:

- A card the opening has used is not dealt again: no COUNTER after DUET, no TIDE after SEA, no MIST or HAZE after the FOG made from it.
- The opening is enough to present the tune, whatever it is. FOG ends on it whole. QUESTION leaves it unfinished, and that is how it stays until the last line.
- To judge contrast, DUO counts as fullness 2, middle, notes. SEA as 2, low, notes. QUESTION as 1, middle, both.

### KOAN

The first miniatures always opened with the four tellings of TUNE, a third of the piece, and so "sound the same in structure". `[HEARD]` Now each is built on **one idea**, and "feels more like an individual koan". `[HEARD]` Hence the name. The middle line must not bury that idea:

- **Yang:** one card, then home.
- **Yin:** nothing. The opening goes straight home. After STATEMENT, yin is a yin card instead, because something has to happen to a tune told plainly.

The card is chosen by contrast with the opening (see below), never STRANGER, CLIMB or SHOAL, nor a card the opening used. The way home is WHOLE after FOG, TOGETHER after DUET, BARE otherwise.

### SONATA

**Each piece is dealt four cards, one for each middle line, and is made of those, plus the tune and an opening.** What it lacks is its character.

A hand must have at least one of each:

- bare: MIST, STILL, DEEP, STRANGER (at most three)
- full: SHOAL, RAIN, HAZE, TIDE, DOUBLE (at most three)
- grainy: DUST, HAZE, ASK
- growing: COUNTER, STRANGER, CLIMB, WANDER, PAIR

- **If the four middle lines are all yin or all yang, cast the hexagram again:** such a hand has nothing full, or nothing bare.
- Among the hands that fit, those whose neighbours contrast are likelier. HAZE is both full and grainy, so the rules would deal it too often: a hand that holds it counts half.
- CLIMB can only be the third or the fourth card, STRANGER never the first, and never if the tune holds no note back.
- If no hand fits the lines (rare: DUET has used up COUNTER), take another opening of the same kind.

The length of the silences is also drawn once per piece: 25 % shorter, normal (twice as likely) or 25 % longer.

**From one module to the next:**

1. **The four cards enter in the order of their lines.** Between them come second visits, and nothing else.
2. **Contrast first.** Compare the last three columns of the table of modules. Weight 0.1 if none differs, 0.4 if one, 1 if two, 2 if all three. Half as much again if fullness jumps by two.
3. **Natural followers** count 2.5 times: MIST to SEED. WANDER to ASK or DOUBLE. ASK to DUST. DOUBLE to SHOAL or STILL. SHOAL to STILL, MIST or DEEP. DUST to DEEP. DEEP to CLIMB or RAIN. CLIMB to STILL. STILL to STRANGER or COUNTER. STRANGER to HAZE or CLIMB. PAIR to RAIN. HAZE to STRANGER or PAIR. RAIN to STILL, DEEP or PAIR. TIDE to RAIN.
4. **The next line's card** counts three times, and more if it is getting late. CLIMB waits until 40 % of the length.
5. **A second visit** is possible once a later card has been heard. It is rare while cards still wait, and it is always different: other notes, or another card if the line moves. CLIMB never returns.
6. Never the same module twice within two steps.
7. When nothing else is left, the card heard least comes a third time (about one SONATA in four). If that would break rule 6, the piece goes home.
8. **The way home** starts when time is up. The aim is 7 minutes in all. (At 8, the cards wear out: two SONATAS in three need a third visit.)
9. Inside a module that chooses phrases, take the one heard longest ago.

### SUITE

The same tune tires the ear after about eight minutes. `[HEARD]` So a SUITE is three movements of about seven minutes, each with a tune of its own.

1. **Only the first hexagram is cast.** Its moving lines turn, all six counted, and that is the second hexagram. Which of its lines are old is thrown again (old yang 3 times in 8, old yin once in 8), and those that move make the third. If any of the three has four middle lines of one kind, cast the first again.
2. **Every tune comes from the first.** The first and last movements have the original. The one between takes one of these: the counter-motif, the tune backwards, the tune higher, the tune turned over.
3. **Each movement is dealt a new hand,** with one card of the hand before at most (two if it cannot be helped), its own held-back notes and its own silences. Never the same opening for two movements running. Inside a movement, every rule of the SONATA applies.
4. **A real silence before each new movement.** Nothing else announces it. The last line of the hexagram that ends sets it: yin 19 to 22 s after the last note begins, yang 8 to 10 s.
5. **The mode, the sound and the home note never change.** The home note is played once, at the very end.
6. The middle movement may use a note the first one held back. A movement only keeps its own secrets.

### The same for all three

- When a new piece is rolled, take another seed if it would give the same opening or the same ending as the piece before.
- Same seed, same lines, same piece.
- Checked on 1,150 pieces (`reference/check.py`): no early home note, no note outside the mode, every card played and in the order of its line, 400 different paths in 400 SONATAS, no card in more than 54 % of them, the tune never alone between two cards.

### Blurring the seams

"I tend to hear the end of each module and the beginning of a new one." `[HEARD]` Measured: every seam had a hole of about 16 s between notes, and the sound changed more there than at 93 % of all other moments. Each module finished its sentence before the next one spoke. So:

1. **No waiting.** The next module starts 2 to 5 s after the last note begins, while it still rings. The long silences (REST) are now inside modules, never between them.
2. **Clouds lie underneath.** RAIN, TIDE and HAZE fade in and out by themselves. They start 8 to 11 s early, and the next module starts 10 to 19 s before they end.
3. **The newcomer walks in.** For its first 13 s, a module is further away than it should be, and comes to its place.
4. **Grains arrive first.** Six times in ten, the first two or three notes of the new module are heard in grains, far off, 7 s before it.
5. **A thread.** Three notes of the old module come back inside the new one, at about 6, 13 and 21 s, each further off.
6. **A veil.** About 20 s of long, faint grains across the seam, turning from the old module's last note to the new one's first. Like a held pedal. Not around HAZE, which does this already.
7. **Sometimes, a real silence.** At most one seam in five, never two close together, so that silence stays an event.

After this, over six pieces: holes of 6 s, and seams that rank at 78 %, where a random moment ranks at about 70 %. "I can't spot the seams." `[HEARD]`

The form has its own random generator. Go through modules in a fixed order when rolling, or the same seed will not give the same piece. The sketch made that mistake once.

Keep the modules in one table (fullness, place, matter, followers) and one short function. Adding a module means adding a row and a way to play it. **A new module must differ in kind from the others**, not only in which notes it plays.

**Minimal and intentional.** The vocabulary is closed for version 1 (Ashveen reopened it once, on 2026-12-17, for the openings and the endings). Tried and cut, do not bring back: mixing modes within a piece, transposing everything a tone ("it sticks out too much and jars the whole thing"), random grain dust, loops split by register. `[HEARD]`

### The last note

Two things never change: **the home note is hidden until the end, and it is never loud.** It once measured 9 dB above a typical note, and was "a bit too loud". `[HEARD]` It is now a little quieter than the notes before it (about 4 dB, A-weighted). The arrival comes from the waiting, not the weight.

**How the listener finds out they are home varies.** With one ending, "they do all sound the same". `[HEARD]` There are six, all approved: "the five endings sound great!!!", and the first one is the old one. `[HEARD]`

| Ending | What happens | The home note |
|---|---|---|
| ARRIVAL | The closing phrase stops one step short. A breath of 4 s | low, and an octave above it half a second later, swelling over two seconds |
| ANSWER | The tune once more, and this time it takes its last step | the one nearest to the tune's last note, 1.9 steps after it, close. Seven seconds later, the octave below, further off |
| FLOOR | The tune, a third slower. Home swells up underneath, on the tune's middle note, before the tune has finished | low, over 4 s, then its octave. The tune ends on top of it |
| AFTERTHOUGHT | The closing phrase, a short tail, then 17 to 19 s with nothing new. It seems over | one note, high and half way back, then the octave below, further still |
| GATHERING | The different notes of the tune come back one by one, highest first, 3 to 4 s apart, and all stay | middle, then low. It completes them |
| GRAINS | The closing phrase, 3 s, then grains find the home note by themselves, far and sparse, then nearer and closer together, for 7.5 s | middle, then low, as the grains reach it |

- Drawn in all three forms: the last line says which three are possible (yin ARRIVAL, ANSWER, AFTERTHOUGHT; yang FLOOR, GATHERING, GRAINS), the form's dice choose one.
- Each leaves 28 to 38 s of tail after the last note.
- In GRAINS, the grains are the only thing in the whole piece allowed to play the home note before the sound does, and only in those seconds.
- **The way there** is drawn separately: WHOLE, BARE, FAR, SPARKS, TOGETHER, CHORDS (in a KOAN the opening decides it). The old name for SPARKS was GRAINS. After ANSWER or FLOOR is drawn, WHOLE becomes BARE, because those two tell the tune themselves.
- **The tune usually comes back here, but not always, and never in a way one can count on.** Do not make a rule of it: Ashveen saw at once that it would telegraph the ending. In 600 SONATAS it returns whole in plain notes in 69 %, in grains in 12 %, in chords in 7 %, note by note in 2 %, and only by its beginning in 10 %. 34 combinations of way and ending, the commonest in 7 %.
- The exact times, depths and strengths are in `reference/piece.py`, after `reveal==`.

## 8. What the listener chooses

**Before the piece**

| Setting | Values |
|---|---|
| TUNE | DICE, KEYS, FIRST |
| MODE | DORIAN, LYDIAN, PHRYGIAN, MIXOLYDIAN |
| FORM | KOAN (about 3 minutes), SONATA (about 7.5, the default), SUITE (about 21). See section 7 `[HEARD]` |
| SOUND | BLOOM, POND, DUSK, GLASS, SILT, EMBER, HALO |
| AFTER | REST (silence), AGAIN (same tune, new dice), ANOTHER (new tune, same mode and sound) |

**During the piece**

| Knob | Name | Effect |
|---|---|---|
| K1 | DISTANCE | Moves the listener. Added to every phrase's own depth |
| K2 | STEP | How close the notes of the tune are: 0.7 to 2.2, default 1.45 |
| K3 | REST | Silence between one phrase and the next: 2 to 25 s, default 12 |
| K4 | GRAIN | From tails only to a gesture on every answer |

- STEP and REST take effect at the next phrase. Nothing already sounding jumps.
- When REST is long, tails get longer to live in it.
- STEP and REST stretch or tighten the modules. The piece then visits fewer or more of them.
- The lines are shown while the piece plays (below). The names of the cards are not. At the end, the screen may show the path it took.
- DICE takes a new seed for every piece. The seed and settings are kept until the next piece starts, so SAVE can keep a piece the listener loved. Same tune, seed and settings: same piece, always.
- The home note changes from piece to piece, between C3 and B3. KEYS decides it as above, DICE rolls it.

**The lines on the screen** `[HEARD]` (seen, in a film of a SONATA: "truly great. The glow is great, the way the lines turn is great!"). While a piece plays, its lines are the screen, and nothing else is.

- They draw themselves one by one, from the bottom up, each when its card begins. So the listener never knows what is coming.
- The line being played glows in amber, with the swell of the sound itself. Never a regular beat: that would be a pulse, and there is none (section 9). A second visit lights its line again.
- When a card comes back as its opposite, its line turns, slowly, while it glows.
- After the home note the amber lets go, and the whole figure stays, at rest.
- `[PROPOSAL]` In a SUITE, the lines that move turn in the silence between two movements, and the new figure draws itself over the old one's place.

The measures are in `SPEC.md`, "Screens".

**To be discussed with Ashveen before milestone 6:** what the listener can do before a piece, while it plays and after it ends; the knobs; what SAVE holds. He likes the idea of entering a piece as trigrams (`SPEC.md`, "Screens"). With AFTER = ANOTHER, the moving lines of one piece could cast the next. `[PROPOSAL]`

**Also undecided:** the *lean*, where pressing one key makes that pitch glow inside the other notes. Demonstrated, never judged. Leave it out until Ashveen says otherwise.

## 9. Rules

1. One sound and its own grains.
2. No pulse, tempo or clock sync.
3. One mode and one sound per piece.
4. No root before the end, and the end is never loud.
5. Never fill a silence because it is long. A tail may live in it.
6. No abrupt attack, from notes or grains.
7. An effect may change where you are, or bring back what was played. It may never add anything.
8. The tune must stay recognisable, and rare enough to be missed.

## 10. Traps on this machine

- **Memory is the hard part** (the budget is in `SPEC.md`). The sketch uses far more. Pieces use up to 15 grain pitches, too many to store one by one. Grains already move by octaves, so store **one recording per step of the mode (7)** and reach the other octaves by speed. At a quarter of the sample rate and 8 bits (mu-law): 7 recordings of 2 s (151 KB), the echo (72 KB), the room (65 KB), so about 288 KB. The sketch keeps one recording per pitch. The seven were checked by ear in milestone 4. `[HEARD]`
- **Preparing the grains** takes time (about 0.5 s on the chip, a lower bound). Render the pitches while the start page is shown. Milestone 4 makes them when PLAY is pressed: seven notes of the chosen sound (milestone 4 had a plain note; the sound itself from 2026-12-17), each in the octave from MIDI 58 to 69, the last 50 ms faded out; other octaves by speed. About 2 % of grains (pitch 70 and above, long and fast) read past the end of their recording and go silent there.
- **Processing load** is estimated, not measured (see `SPEC.md`). Notes cost the most: drop harmonics once they cannot be heard. Grains are cheap.
- **The tails are very quiet.** Any hiss, rounding or grain in the output will cover them. Test this early.
- **Clocks.** A `float` counting samples stops being exact after about 6 minutes. Count in whole numbers.
- **Small speaker.** The lowest drop, B1, is 62 Hz: the FM-1's own speaker will only give its harmonics. Judge low notes on headphones. The final E2 is doubled an octave above.
- **Long notes need voices.** Usually about 12 ring at once, up to 19 where modules overlap. Plan for 12, and take the quietest when they run out. RAIN uses very short notes for this reason. POND and DUSK need two sines per harmonic, but use far fewer harmonics.
- **No doubles.** The build rejects them.
- **Separate random generators** for each kind of musical decision, and one for everything else (see `SPEC.md`).

## 11. How to know it works

Put the decisions (what, when, where) in a C file with no screen or audio calls, so a whole piece can be checked in a second.

- [ ] Same tune, seed and settings give an identical list of notes and grains
- [ ] 200 seeds in a row give 200 different pieces, with no tune heard twice in the last 20
- [ ] No root before the end, in every mode, for 200 seeds and 200 random KEYS snippets
- [ ] KEYS survives anything: one note, eight times the same note, all twelve notes, very fast, very slow
- [ ] No low phrase (below G3) is more than 4 dB above the median note, measured flat
- [ ] Adding a sound changes a table and nothing else
- [ ] The same seed gives the same notes and grains in every sound
- [ ] The last note is no louder than the median note (A-weighted)
- [ ] A, A2, B and C are at most half of all phrases
- [ ] No note outside the chosen mode
- [ ] 200 SONATA seeds give at least 195 different paths, and no card appears in more than 60 % of them
- [ ] The opening, the cards and the ending are of the kind their lines ask for, and the cards enter in the order of the lines
- [ ] A card whose line moves never comes back as itself, and one whose line does not move never comes back as another
- [ ] No piece plays a card outside its hand and its moving lines, repeats a module within two steps of the same movement, or plays the tune alone between two cards
- [ ] In a SUITE, the second and third hexagrams follow from the one before
- [ ] No held-back note is heard before STRANGER or HOME
- [ ] In every ending, in all seven sounds, the home note is first heard where section 7 puts it, and is no louder than the median note
- [ ] Never the same opening or the same ending in two pieces running
- [ ] No seam leaves more than 12 s between notes, unless it is a chosen silence or grains are playing
- [ ] No phrase changed in more than one way
- [ ] No gesture used twice in a row within a phrase
- [ ] In BLOOM, no note rises faster than 8 dB in 80 ms (A-weighted)
- [ ] Length at default STEP and REST: KOAN 1.5 to 4.5 minutes, SONATA 5.5 to 10, SUITE 18 to 25
- [ ] True silence after the last tail

By ear, and these outrank the list above:

- [ ] Can you hum the tune after one minute?
- [ ] Did you drift off? At which minute?
- [ ] Did the last note feel like an arrival?
- [ ] Did anything poke you? Note the time.

Log every phrase with its time, change, place and grain job. "At 4:08 the note was too sudden" can be fixed.

## 12. Order of work

See the milestones in `SPEC.md`. Each ends with Ashveen listening in the emulator. Nothing is installed on hardware.

## Sources

- Eno on Neroli, *Mojo*, 1998: http://music.hyperreal.org/artists/brian_eno/interviews/mojo98a.html
- Neroli liner notes: http://music.hyperreal.org/artists/brian_eno/neroli-txt.html
- fm1-base: https://github.com/charlesvestal/fm1-base
