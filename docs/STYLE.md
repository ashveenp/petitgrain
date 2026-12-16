# STYLE.md: PETITGRAIN, a generative piece for the M-VAVE FM-1

Version 1.2, 2026-12-16 (adds GLASS and BRONZE, and three lengths). Everything musical here has been heard and approved in a desktop sketch. What remains open is marked `[PROPOSAL]`. All earlier drafts are void.

**For Claude Code:** this file decides how the piece sounds and behaves. If a feature breaks a rule here, stop and ask Ashveen. Do not add musical rules of your own: propose them here first.

`NEROLI.md` holds measurements of Eno's recording, as background only.

`reference/` holds the desktop sketch that made the music Ashveen approved: `piece.py` decides what happens when, `synth.c` makes the sound. When this text and the sketch disagree, ask. Port the behaviour, not the lines.

Labels: `[HEARD]` Ashveen listened and decided, which outranks everything. `[SOURCE]` Eno or the liner notes. `[PROPOSAL]` ours, not yet judged.

## 1. What it is

A piece of about 3, 10 or 54 minutes for one sound and the grains of that sound. It states a short tune that stops one note before home. It goes elsewhere, lets the grains carry the music, meets a phrase it has never played, and finds the tune again. The last note arrives only at the end.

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
| About an hour, one recording heard three times | About 10 minutes, or 3, or 54. Nothing is repeated to fill the time |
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

Version 2 (2026-12-16), approved by Ashveen after hearing many openings ("the wider dice is good", 2026-12-16). Ashveen heard the first DICE (the sketch's `tune()`) and found that every tune had the same structure: mostly steps, a narrow range, a start on the 5 half the time, four gap lengths. Measured on 5,000 tunes: 65 % of intervals were one step, 64 % spanned 3 or 4 steps from top to bottom, 53 % started on the 5, 57 % ended on their longest gap. The first DICE is kept in the firmware as OLD (K4, third position) to compare by ear, until milestone 6.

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

Short, repeated and fairly close. `[HEARD]` A tune of 27 notes 3 s apart could not be noticed at all. But used 30 times in a piece it became gimmicky. `[HEARD]` So the tune is told once in full, and then only visited. The form keeps count (section 7).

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

The listener chooses one sound before the piece, and it stays for the whole piece. There are five, and the catalogue stops there unless Ashveen reopens it: a longer list is browsed, not chosen.

| Name | In words | Status |
|---|---|---|
| BLOOM | Brighter. Arrives slowly, then opens. Each step of the scale has its own colour | Approved `[HEARD]` |
| POND | Dark. Arrives quickly, hardly more than a tone and its octave, deep ripples. Modelled on measurements of Neroli | Approved, "really great" `[HEARD]` |
| DUSK | Dark like POND, but it opens slowly and keeps a colour for each step | Approved `[HEARD]` |
| GLASS | A pure tone whose octave arrives about a second late, nearly as strong, under a faint shimmer. After Glide, one of four DX7 patches Eno published in 1987 | Approved, "quite distinct from POND" `[HEARD]` |
| BRONZE | A bell cast for the piece: its overtones are notes of the tune, so each strike faintly holds the whole melody | Kept, "it does sound like a bell" `[HEARD]`. The muffled strike "sounds better" `[HEARD]`. Then made quieter, "more in the levels of original Neroli territory": that last step is `[PROPOSAL]` until Ashveen has heard it |

### What every sound shares

- Added sine waves, up to 16 harmonics a note. Nothing else makes the sound.
- It rings like a drop in a still, deep pond: about 26 s to die around E3, longer when lower. Notes inside a phrase ring about half as long.
- Pitch never moves.
- Room: long and dark, about 8.5 s. Echo: one repeat at 6.7 s, dark, fading into the room.
- The grains are the same for every sound, cut from their own plain recordings. They were approved alongside BLOOM, heard alongside POND, and are "fine" beside BRONZE `[HEARD]`.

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

### GLASS and BRONZE: one row for each sine wave

These two do not fit the table above, because their sine waves differ from one another in more ways. Give each wave its own line. This widens the table, it does not add a branch for each sound. Both use the deep ripple of POND, and are dark sounds for the rule on high notes below.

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

**BRONZE**

| Wave | Strength | Arrival | Ring, against the tone's |
|---|---|---|---|
| the note | 1 | POND's plus 0.12 s | 1 |
| a note of the tune, about 16 semitones up | 0.23 | 0.25 s | 0.75 |
| another, about 24 up | 0.17 | 0.23 s | 0.6 |
| another, about 31 up | 0.12 | 0.21 s | 0.5 |
| another, about 37 up | 0.07 | 0.20 s | 0.4 |

- "About": the nearest note of the tune, at most 6 semitones away, preferring one this strike does not have yet. Equal temperament, not harmonics. That is what makes it a bell.
- The overtones die before the tone does.
- **Quieter than the other sounds:** the whole note, as given in this table, is then lowered by 2.5 dB. The grains are not lowered. After its strike, a note falls by about 6 dB in a second and a half, as Neroli's do.
- **Low notes are muffled.** They came out "too harsh". `[HEARD]` They measured 6 to 11 dB louder than POND's at the strike. Below C4, for each semitone: the tone is 0.1 dB quieter, the overtones 0.28 dB quieter, and everything arrives later (twice as late an octave and a quarter down).
- Only notes the tune uses, never the held-back ones, even after STRANGER. The notes held back must stay unheard.
- The last note is also a bell made of the tune, so the whole tune rings inside the home note. Keep this.
- The sound must not know what a tune is. `piece.c` hands it twelve bits, one for each pitch class the tune uses.

**Both:** an overtone above 0.05 that would land on the home note is left out, except when the note struck is itself the home note. Otherwise the ending is given away from the start. Overtones more than about an octave and a fifth up get weaker as notes get higher, by half for each 14 semitones above D3.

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

**Nothing is heard that the piece has not already played.** Grains are cut from clean recordings of the piece's own notes, one per pitch, made before it starts.

Between melody and rustle there is a continuous path, and grains travel along it. Clean grains were only "a variation of the sound used". Pure rustle contributed nothing. `[HEARD]` So each melody note gets a small event of its own:

| Gesture | What happens |
|---|---|
| Gather | 20 shards rush in from both sides and become the note |
| Shatter | The note, then 18 fragments flying outwards, rarer and rarer |
| Bounce | A dozen repeats, closer and closer, like a ball settling |
| Flutter | A trembling that speeds up, slows down and crosses the room |
| Smear | 9 long overlapping grains, up to 14 cents out of tune |
| Rustle | 22 slivers of 10 to 28 ms, so short that pitch becomes breath |

- **Approved as they are: "behaving perfectly".** `[HEARD]` Do not change the gestures, the tails or the recordings they are cut from. Those recordings use the shorter, plain note, without ripples.
- Never the same gesture twice in a row. Except in bounce and smear, a plainer grain underneath keeps the pitch audible.
- **Damped.** The first version was too restless in its attacks. `[HEARD]` A struck grain now opens over a third of its length, on a curve. Only smear grains are out of tune. All others move by octaves only.
- **The comet tail.** After a phrase, sparks of 40 to 130 ms, one and mostly two octaves up, drift from side to side. They drop fast to the edge of hearing, then stay there for 8 to 26 s and get rarer instead of quieter. `[HEARD]` Aim for 20 to 30 dB under the notes.
- At most 9 grains sounded at once in the demo.

Grains do four jobs: finish a phrase the notes have dropped, answer one from the other side, play the tune alone, and leave tails in the silences.

## 7. The form

Two earlier tries failed by ear. One fixed road made pieces "the same in different outfits" (0.8). Fourteen modules with weighted dice still "tend to sound a bit similar" (0.9). `[HEARD]` Measured, those fourteen were about four gestures: none was fast, none sustained, none struck notes together, and every piece visited most of them. So: fewer modules per piece, and modules that differ in kind. `[PROPOSAL]`

### The modules

TUNE and HOME are in every piece. SEED may open one. The other fifteen are cards.

| Module | What happens | Second visit | How full | Where | Made of |
|---|---|---|---|---|---|
| TUNE | The tune, its answer, the tune from further off, then broken off | from next door, then here. Third: the answer, then broken off | 1 | middle | notes |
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

TIDE sways but keeps no beat: each swing strays by up to 7 %.

**HOME** has six endings, each closing with the way home and the root: WHOLE (tune and answer), BARE (nothing more), FAR (from next door), GRAINS (grains play the tune), TOGETHER (tune and counter-motif at once, likeliest if COUNTER was played), CHORDS (PAIR once more, if it was played).

### The hand

**Each piece is dealt six of the fifteen cards, and is made of those, plus the tune.** What it lacks is its character. This replaces the temperaments and the closed doors of 0.9.

A hand must have at least one of each:

- bare: MIST, STILL, DEEP, STRANGER (at most three)
- full: SHOAL, RAIN, HAZE, TIDE, DOUBLE (at most three)
- grainy: DUST, HAZE, ASK
- growing: COUNTER, STRANGER, CLIMB, WANDER, PAIR

The length of the silences is also drawn once per piece: 25 % shorter, normal (twice as likely) or 25 % longer.

### From one module to the next

1. **Open** with TUNE (4), SEED (3), or MIST, HAZE, TIDE or DEEP (2.5 each) if it is in the hand.
2. **The tune is told by the third module at the latest.** Before it, only modules that do not depend on knowing it.
3. **Contrast first.** Compare the last three columns of the table. Weight 0.1 if none differs, 0.4 if one, 1 if two, 2 if all three. Half as much again if fullness jumps by two.
4. **Natural followers** count 2.5 times: SEED, COUNTER, TIDE, STILL and DUST to TUNE. MIST to SEED or TUNE. WANDER to ASK or DOUBLE. ASK to DUST. DOUBLE to SHOAL or STILL. SHOAL to STILL, MIST or DEEP. DUST to DEEP. DEEP to CLIMB or RAIN. CLIMB to STILL. STILL to STRANGER or COUNTER. STRANGER to HAZE or CLIMB. PAIR to RAIN. HAZE to STRANGER or PAIR. RAIN to STILL, DEEP or PAIR. TIDE to RAIN.
5. **The tune is missed, then found:** weight 0.1 just after it, 1 after two other modules, 4 after four. Three visits at most.
6. Cards: two visits at most, the second three times less likely and always different. Never the same module twice within two steps.
7. CLIMB waits for the second half. STRANGER seldom comes in the first third.
8. Past 60 % of the length, cards not yet played count 2.5 times, so the whole hand gets heard.
9. **The way home** starts when time is up, never straight after TUNE.
10. Inside a module that chooses phrases, take the one heard longest ago.

### Three lengths

Everything above describes STANDARD. The two others are `[PROPOSAL]` until Ashveen has listened. The sketch makes all three.

**MINIATURE, about 3 minutes.** The bare minimum: TUNE, one module carried by grains (ASK, DUST or HAZE), a second card only if there is time (before 1:58) and only if it differs from the first in at least two of the three columns, then HOME with its barest ending. Never STRANGER, CLIMB, SHOAL or SEED. 400 pieces: 2 to 3.8 minutes, usually 2.8.

There are only 34 such forms. Variety comes from the tune, the mode and the sound.

**LONG, 54 minutes.** Not a STANDARD piece stretched: the same tune tires the ear after about eight minutes. `[HEARD]` It is five chapters of about eleven minutes in one piece:

1. **Each chapter has its own tune, and every one comes from the first.** Chapters 1 and 5 have the original. The three between are drawn from: the counter-motif, the tune backwards, the tune higher, the tune turned over.
2. **Each chapter is dealt a new hand**, with at most two cards of the hand before, its own held-back notes and its own silences. Inside a chapter, every rule above applies as if it were a piece.
3. **A real silence before each new chapter.** Nothing else announces it.
4. **The mode, the sound and the home note never change.** The home note is played once, at the very end, after 53 minutes.
5. In BRONZE, the bell is cast once, from the first tune.
6. The middle chapters may use a note that an earlier one held back. A chapter only keeps its own secrets.

120 pieces: 52 to 56 minutes, about 24 notes a minute, up to 14,000 grains, no early home note.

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

Checked on 400 STANDARD pieces: 8 to 12.7 minutes, usually 10. On an earlier 400, slightly longer: 10 to 20 modules, the tune told within 2 min 15, no held-back note heard early, the home note never before the end, and no card in much more than half of the pieces.

Keep the modules in one table (fullness, place, matter, followers) and one short function. Adding a module means adding a row and a way to play it. **A new module must differ in kind from the others**, not only in which notes it plays.

**Minimal and intentional.** The vocabulary is closed for version 1. Tried and cut, do not bring back: mixing modes within a piece, transposing everything a tone ("it sticks out too much and jars the whole thing"), random grain dust, loops split by register. `[HEARD]`

### The last note

It felt like an arrival, but it was too loud and jarring. `[HEARD]` It measured 9 dB above a typical note. The root now swells in over two seconds, a little **quieter** than the notes before it (about 4 dB, A-weighted), and waits about 4 s after the 2. The arrival comes from the waiting, not the weight.

## 8. What the listener chooses

**Before the piece**

| Setting | Values |
|---|---|
| TUNE | DICE, KEYS, FIRST |
| MODE | DORIAN, LYDIAN, PHRYGIAN, MIXOLYDIAN |
| LENGTH | MINIATURE (about 3 minutes), STANDARD (about 10, the default), LONG (54). See section 7 `[HEARD as a wish]` |
| SOUND | BLOOM, POND, DUSK, GLASS, BRONZE |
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
- The hand is never shown while the piece plays. At the end, the screen may show the path it took.
- DICE takes a new seed for every piece. The seed and settings are kept until the next piece starts, so SAVE can keep a piece the listener loved. Same tune, seed and settings: same piece, always.
- The home note changes from piece to piece, between C3 and B3. KEYS decides it as above, DICE rolls it.

**Undecided:** the *lean*, where pressing one key makes that pitch glow inside the other notes. Demonstrated, never judged. Leave it out until Ashveen says otherwise.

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

- **Memory is the hard part.** The pool is 336 KB, of which about 264 KB is really free (measured, see `SPEC.md`). The sketch uses far more. Pieces use up to 15 grain pitches, too many to store one by one. Grains already move by octaves, so store **one recording per step of the mode (7)** and reach the other octaves by speed. At a quarter of the sample rate and 8 bits (mu-law): 7 recordings of 2 s (151 KB), the echo (72 KB), the room (65 KB), so about 288 KB, which has to be split between the pool and ordinary memory. The sketch keeps one recording per pitch, so this version must be checked by ear.
- **Preparing the grains** takes time (about 0.5 s on the chip, a lower bound). Render the pitches while the start page is shown. Milestone 4 makes them when PLAY is pressed: seven plain notes, each in the octave from MIDI 58 to 69, the last 50 ms faded out; other octaves by speed. About 2 % of grains (pitch 70 and above, long and fast) read past the end of their recording and go silent there.
- **Processing load** is unmeasured on the real chip. Notes cost the most: drop harmonics once they cannot be heard. Grains are cheap.
- **The tails are very quiet.** Any hiss, rounding or grain in the output will cover them. Test this early.
- **Clocks.** A `float` counting samples stops being exact after about 6 minutes. Count in whole numbers.
- **Small speaker.** The lowest drop, B1, is 62 Hz: the FM-1's own speaker will only give its harmonics. Judge low notes on headphones. The final E2 is doubled an octave above.
- **Long notes need voices.** Usually about 12 ring at once, up to 19 where modules overlap. Plan for 12, and take the quietest when they run out. RAIN uses very short notes for this reason. POND and DUSK need two sines per harmonic, but use far fewer harmonics.
- **No doubles.** The build rejects them.
- **Two random generators:** one for musical decisions, one for everything else.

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
- [ ] 200 seeds give at least 195 different forms, and no card appears in more than 60 % of them
- [ ] No piece plays a card outside its hand, repeats a module within two steps, or tells the tune after the third module
- [ ] No held-back note is heard before STRANGER or HOME
- [ ] No seam leaves more than 12 s between notes, unless it is a chosen silence or grains are playing
- [ ] No phrase changed in more than one way
- [ ] No gesture used twice in a row within a phrase
- [ ] In BLOOM, no note rises faster than 8 dB in 80 ms (A-weighted)
- [ ] Length within 1 minute of the setting at default STEP and REST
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
