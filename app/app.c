/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The template app: every control on the screen as it arrives, by the name the app knows it by (plat.h B_*, EN_*,
 * the keys), and a few of them doing something: the keys play a voice and go out over USB-MIDI (MIDI in plays it
 * too), OCT- / OCT+ set the octave, PRESET the wave, MASTER the volume, SAVE stores the settings; the keys are
 * played with velocity and pressure (lib/touch.h), shown on them. One of each thing the platform offers, kept short. Part of the unity build (device/unity.c, host/plat_host.c), after the platform:
 * gfx.c and announce.c are in scope. */
#include "fastmath.h"
#include "synth.h"
#include "piece.h"

#define SET_MAGIC 0x54504C31u            /* "TPL1": the settings record; another magic loads defaults */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t sound;                       /* the row of the table of sounds (synth.h SND_*): 0 BLOOM, 1 POND. For testing: milestone 6 makes it a setting */
    uint8_t ble_off;                     /* Bluetooth switched off (REC held); 0, the default: on */
    int8_t distance;                     /* K1 DISTANCE, -50 .. +50 %: added to every phrase's own depth (and the keys' notes are struck at it) */
} settings_t;
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */

/* the controls by their names in plat.h, in its order */
static const char *const BTN_NAME[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                         "PLAY", "REC", "OCT-", "OCT+"};
static const char *const ENC_NAME[NE] = {"SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"};

/* ------------------------------------------------------------------ voice --- */
/* The sound is synth.c. A key (main loop) puts a strike in a small queue that the audio interrupt empties at the start
 * of each block; MIDI in is read in the audio interrupt and strikes at once. The notes ring out: a key's release does
 * nothing, as in the piece. */
typedef struct {
    int32_t note;
    uint8_t vel, sound;
    int8_t distance;
} strike_t;
#define STRIKE_Q 8u
static strike_t strike_q[STRIKE_Q];
static volatile uint32_t strike_head, strike_tail;   /* the main loop writes head, the audio interrupt tail */
static volatile int32_t voice_note = -1;     /* the last key or MIDI note, -1 after its release (shown, and for the tests) */

static void strike_now(int32_t note, uint32_t vel, uint32_t sound, int32_t distance)
{
    float v = (float)vel * (1.0f / 127.0f);
    float z = distance > 0 ? (float)distance * 0.01f : 0.0f;
    synth_strike(sound, note, v * v, z, 0.5f, 0u, 4u, 0xAD6u, 1.0f, 0.0f);   /* E Dorian (its seven notes are the tune), the middle, full ring, the sound's own arrival */
}
static volatile uint32_t samples_now;        /* the audio's clock: whole samples since power-on (wraps after 27 hours) */
static volatile uint32_t struck;             /* notes the piece has struck (the tests) */
static void strike_piece(const pev_t *e)     /* a note the piece decided, with DISTANCE added to its depth */
{
    int32_t d = set.distance;
    float z = e->depth + (float)d * 0.01f, v = e->vel;
    if (z < 0)
        z = 0;
    if (z > 0.97f)
        z = 0.97f;
    v *= fm_db2lin(-13.0f * (z - e->depth));   /* the stage's loudness follows the depth: 13 dB over its whole range */
    synth_strike(e->sound, e->note, v, z, e->pan, 0u, 4u, e->tune, e->ring, e->arrive);
    struck++;
}
static void note_on(int32_t note, uint32_t vel)      /* the main loop */
{
    uint32_t h = strike_head;
    voice_note = note;
    if ((h + 1u) % STRIKE_Q == strike_tail)
        return;                              /* full (never, at a player's speed) */
    strike_q[h].note = note;
    strike_q[h].vel = (uint8_t)vel;
    strike_q[h].sound = set.sound;
    strike_q[h].distance = set.distance;
    strike_head = (h + 1u) % STRIKE_Q;
}
static void note_off(int32_t note)
{
    if (voice_note == note)
        voice_note = -1;
}

static volatile uint32_t midi_last, midi_last_port, midi_count;   /* the last message in (shown), and how many */
static void midi_in(void)                    /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if (st != 0xF8u && st != 0xFEu) {    /* (clock and active sensing would flood the screen) */
            midi_last = pkt;
            midi_last_port = (uint32_t)port;
            midi_count++;
        }
        if ((st & 0xF0u) == 0x90u && d2) {
            voice_note = (int32_t)d1;
            strike_now((int32_t)d1, d2, set.sound, set.distance);
        }
        else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u)
            note_off((int32_t)d1);
    }
}

static float syn_l[APP_BLOCK], syn_r[APP_BLOCK];
/* The piece was balanced with its loudest sample 18 dB under full scale (measured on 80 pieces: -18.1 dBFS at most), which turned the volume
 * knob all the way up and still sounded subdued. 4.0 is +12 dB: peaks at -6 dBFS, 6 dB left for what milestones 4 and 5 add. */
#define OUT_BOOST 4.0f
static float gain_now;                       /* glides to MASTER: no step at a block's edge */

static int32_t out24(float v)                /* never wraps round if something is ever too loud: it stops at full scale */
{
    return v > 8388607.0f ? 8388607 : v < -8388607.0f ? -8388607 : (int32_t)v;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 / 4096.0f * (OUT_BOOST * 8300000.0f);   /* MASTER, read once a block; 8.3e6 is 24-bit full scale */
    while (strike_tail != strike_head) {
        strike_t *s = &strike_q[strike_tail];
        strike_now(s->note, s->vel, s->sound, s->distance);
        strike_tail = (strike_tail + 1u) % STRIKE_Q;
    }
    midi_in();
    {
        pev_t e;
        while (piece_pop(samples_now + n, &e))
            strike_piece(&e);
    }
    {
        gev_t ge;
        while (piece_pop_grain(samples_now + n, &ge)) {
            syn_grain_t g = ge.g;
            g.wait = (int32_t)(ge.at - samples_now) > 0 ? ge.at - samples_now : 0;   /* a grain a little late starts now */
            synth_grain(&g);
        }
    }
    while (done < n) {
        uint32_t m = n - done < APP_BLOCK ? n - done : APP_BLOCK;
        synth_render(syn_l, syn_r, m);
        for (i = 0; i < m; i++) {
            gain_now += (gain - gain_now) * 0.004f;          /* ~5 ms: turning MASTER does not click */
            lr[2 * (done + i)] = out24(syn_l[i] * gain_now);
            lr[2 * (done + i) + 1] = out24(syn_r[i] * gain_now);
        }
        done += m;
    }
    samples_now += n;
}

void app_panic(void)
{
    voice_note = -1;
    piece_stop();
    synth_silence();
}

/* --------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    set.magic = SET_MAGIC;
    set.octave = 0;
    set.sound = SND_BLOOM;
    set.distance = 0;
    set.ble_off = 0;
}

static void settings_load(void)          /* the saved settings, or the defaults when there are none or they are wrong */
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.octave < -2 || set.octave > 2 || set.sound >= SND_N || set.ble_off > 1u || set.distance < -50 || set.distance > 50)
        settings_defaults();
}

void app_init(void)
{
    synth_init();
    settings_load();
}

/* --------------------------------------------------------------------- UI --- */
static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint32_t keys, btn;                  /* held at the last input */
    uint8_t vel[NKEYS], prs[NKEYS];      /* each key's last velocity, and its pressure while held */
    int32_t last_key;                    /* the key pressed last: its numbers in the header */
    uint8_t looking;                     /* Bluetooth MIDI devices: REC pressed, the scan's list up (lib/btdev) */
    uint32_t rec_t;                      /* REC went down (0: not held, or its hold already acted) */
    uint8_t only;                        /* ALGO, for listening until the form exists (milestone 5c): 0 every module in turn, 1 .. 6 one of them alone */
    uint8_t tune;                        /* K4 TUNE for testing: 0 FIRST, 1 DICE (milestone 6 makes the real setting, with KEYS) */
    int32_t step, rest;                  /* K2 STEP in hundredths (70 .. 220), K3 REST in seconds (2 .. 25): not saved yet (milestone 6) */
    int32_t turns[NE];                   /* detents since boot, per encoder */
    uint32_t turned_at[NE];              /* when each was last turned: it shows lit for a moment */
    uint8_t redraw;
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

static void step_text(char *t)               /* 1.45 */
{
    char u[8];
    int_text(ui.step / 100, t);
    text_cat(t, ".");
    int_text(ui.step % 100 / 10, u);
    text_cat(t, u);
    int_text(ui.step % 10, u);
    text_cat(t, u);
}

static void octave_text(char *t)
{
    t[0] = set.octave < 0 ? '-' : '+';
    t[1] = (char)('0' + (set.octave < 0 ? -set.octave : set.octave));
    t[2] = 0;
}

/* a screen reader that has just started listening (or asks) hears the whole screen */
static void speak(void)
{
    char t[96], o[4];
    if (ann_on() && ann_where()) {
        octave_text(o);
        t[0] = 0;
        text_cat(t, APP_NAME ". OCTAVE ");
        text_cat(t, o);
        text_cat(t, ". SOUND ");
        text_cat(t, synth_name(set.sound));
        if (midi_count) {                    /* the last MIDI message in, as the screen shows it */
            static const char *const PORT[NPORTS] = {"USB", "BLE", "TRS"};
            static const char HEX[] = "0123456789ABCDEF";
            uint32_t m = midi_last, b;
            char h[10];
            for (b = 0; b < 3u; b++) {
                uint32_t v = (m >> (8u + 8u * b)) & 0xFFu;
                h[3 * b] = HEX[v >> 4];
                h[3 * b + 1] = HEX[v & 15u];
                h[3 * b + 2] = b < 2u ? ' ' : 0;
            }
            text_cat(t, ". MIDI IN ");
            text_cat(t, midi_last_port < NPORTS ? PORT[midi_last_port] : "");
            text_cat(t, " ");
            text_cat(t, h);
        }
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

static void note_name(int32_t note, char *b)
{
    static const char *const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char o[12];
    b[0] = 0;
    text_cat(b, N[note % 12]);
    int_text(note / 12 - 1, o);
    text_cat(b, o);
}

static void octave_step(int32_t d)
{
    int32_t o = clamp(set.octave + d, -2, 2);
    char t[4];
    if (o == set.octave)
        return;
    voice_note = -1;                         /* a key held across the change would not find its note off */
    set.octave = (int8_t)o;
    set_dirty = 1;
    octave_text(t);
    app_say("OCTAVE", t);
}

int template_ble_off(void) { return set.ble_off; }

/* REC held a second: Bluetooth off or on (kept with the settings, so it stays so at the next power-on) */
static void ble_toggle(void)
{
    set.ble_off = (uint8_t)!set.ble_off;
    set_dirty = 1;
    plat_ble_enable(!set.ble_off);
    app_say("BLUETOOTH", set.ble_off ? "OFF" : "ON");
}

/* REC: a Bluetooth MIDI device (FM1B_BLE_CENTRAL, lib/btdev): look for devices, then connect to the one ALGORITHM
 * picks, then let it go */
static void ble_device_say(void)
{
    char name[21];
    if (btdev_found(btdev_pick(), name, 0))
        app_say("DEVICE", name);
    else
        app_say("BLE", "SCANNING");
}
static void ble_device_button(void)
{
    int ev;
    if (!btdev_busy() && !ui.looking) {
        ui.looking = 1;
        app_say("BLE", "SCANNING");
        return;
    }
    ev = btdev_save();
    ui.looking = 0;
    app_say(ev == BTDEV_CONNECTING ? btdev_word(ev) : "BLE", ev == BTDEV_CONNECTING ? btdev_name() : btdev_word(ev));
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    touch_poll();                            /* the sensed keys' presses, velocities and pressure */
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {            /* key 0 is F3 (MIDI 53) */
        uint32_t bit = 1u << k, v;
        int32_t note = 53 + (int32_t)k + 12 * set.octave;
        if ((keys & bit) && !(ui.keys & bit)) {
            v = touch_vel(k);
            ui.vel[k] = (uint8_t)v;
            ui.prs[k] = 0;
            ui.last_key = (int32_t)k;
            note_on(note, v);
            plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | v << 24, TO_USB | TO_BLE);   /* BLE: if built with it */
        } else if (!(keys & bit) && (ui.keys & bit)) {
            ui.prs[k] = 0;
            note_off(note);
            plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)note << 16, TO_USB | TO_BLE);
        } else if ((keys & bit) && touch_pressure(k) != ui.prs[k]) {   /* pressure: poly aftertouch */
            ui.prs[k] = touch_pressure(k);
            ui.redraw = 1;
            plat_midi_send(0x0Au | 0xA0u << 8 | (uint32_t)note << 16 | (uint32_t)ui.prs[k] << 24, TO_USB | TO_BLE);
        }
    }
    for (k = 0; k < NB; k++) {               /* a button pressed: its name, and what it does here */
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (k == B_OCTDN)
            octave_step(-1);
        else if (k == B_OCTUP)
            octave_step(1);
        else if (k == B_PLAY) {              /* PLAY: the piece begins, or stops (what rings is left to ring) */
            if (piece_playing()) {
                piece_stop();
                app_say("STOP", "");
            } else {
                piece_cfg_t c;
                c.sound = set.sound;
                c.mode = 0;                  /* Dorian, home note E: the choice of mode and the dice are milestone 3 and 6 */
                c.root = 4;
                c.src = ui.tune == 2 ? TUNE_DICE_OLD : ui.tune ? TUNE_DICE : TUNE_FIRST;
                c.keys = 0;
                c.seed = plat_ms() * 2654435761u | 1u;
                piece_only(ui.only);
                piece_start(&c, samples_now);
                app_say("PLAY", synth_name(set.sound));
            }
        } else if (k == B_REC && FM1B_BLE)
            ui.rec_t = plat_ms();                /* a press: on release (a hold switches Bluetooth) */
        else if (k == B_SAVE) {
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "");
            } else {
                app_say("SAVE", "FAILED");
            }
        } else {
            app_say("BUTTON", BTN_NAME[k]);
        }
    }
    if (FM1B_BLE && ui.rec_t) {             /* REC: held a second, Bluetooth on / off; a press, a device */
        if (btn >> B_REC & 1u) {
            if (plat_ms() - ui.rec_t >= 1000u) {
                ui.rec_t = 0;
                ble_toggle();
            }
        } else {
            ui.rec_t = 0;
            if (FM1B_BLE_CENTRAL && !set.ble_off)
                ble_device_button();
            else
                app_say("BUTTON", "REC");
        }
    }
    for (k = 0; k < NE; k++) {               /* an encoder turned: its count; PRESET also changes the wave */
        char t[12];
        if ((e = plat_enc((int)k)) == 0)
            continue;
        ui.turns[k] += e;
        ui.turned_at[k] = plat_ms();
        ui.redraw = 1;
        if (k == EN_ALGO && FM1B_BLE_CENTRAL && ui.looking) {
            btdev_choose(btdev_pick() + e);
            ble_device_say();
        } else if (k == EN_ALGO) {           /* MODULE, for listening: every module in turn, or one alone (acts when the module now playing ends) */
            ui.only = (uint8_t)clamp((int)ui.only + (e > 0 ? 1 : -1), 0, 6);
            piece_only(ui.only);
            app_say("MODULE", piece_only_name(ui.only));
        } else if (k == EN_PRESET) {
            set.sound = (uint8_t)((set.sound + 1u) % SND_N);
            set_dirty = 1;
            piece_set_sound(set.sound);
            app_say("SOUND", synth_name(set.sound));
        } else if (k == EN_K1) {             /* DISTANCE: moves the listener; added to every phrase's own depth */
            set.distance = (int8_t)clamp((int32_t)set.distance + 4 * e, -50, 50);
            set_dirty = 1;
            t[0] = 0;
            text_cat(t, set.distance > 0 ? "+" : "");
            int_text((int32_t)set.distance, t + (set.distance > 0 ? 1 : 0));
            text_cat(t, "%");
            app_say("DISTANCE", t);
        } else if (k == EN_K2) {             /* STEP: how close the notes of the tune are (acts at the next phrase) */
            ui.step = clamp(ui.step + 5 * e, 70, 220);
            step_text(t);
            app_say("STEP", t);
        } else if (k == EN_K3) {             /* REST: the silence between phrases, seconds (acts at the next silence) */
            ui.rest = clamp(ui.rest + e, 2, 25);
            int_text(ui.rest, t);
            text_cat(t, " S");
            app_say("REST", t);
        } else if (k == EN_K4) {             /* TUNE, for testing: FIRST, DICE (a new tune at every PLAY), or OLD (the first DICE, to compare by ear) */
            ui.tune = (uint8_t)clamp((int)ui.tune + (e > 0 ? 1 : -1), 0, 2);
            app_say("TUNE", ui.tune == 2 ? "OLD" : ui.tune ? "DICE" : "FIRST");
        } else {
            int_text(ui.turns[k], t);
            app_say(ENC_NAME[k], t);
        }
    }
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    plat_glow(1);                            /* the unlit buttons glow, readable in the dark */
    plat_leds(btn | (set_dirty ? 1u << B_SAVE : 0u) | (piece_playing() ? 1u << B_PLAY : 0u), keys);
}

void app_input_only(void) { input(); }

static void cell(int32_t x, int32_t y, int32_t w, const char *s, int on)   /* a labelled box, lit when on */
{
    cv_rect(x, y, w, 18, on ? C_HI : C_LINE);
    cv_text(x + (w - text_w(&FONT_XS, s)) / 2, y + 2, &FONT_XS, s, on ? C_BLACK : C_GRAY);
}

static void key_cell(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t k, uint16_t off)
{
    int32_t v, p;
    cv_rect(x, y, w, h, off);
    if (!(ui.keys >> k & 1u))
        return;
    v = (ui.vel[k] * h + 126) / 127;
    p = (ui.prs[k] * h + 126) / 127;
    cv_rect(x, y + h - v, w, v, C_HI);
    if (p)
        cv_rect(x + 2, y + h - p, w - 4, p, C_WHITE);
}

static void draw(void)
{
    char t[24];
    int32_t note = voice_note;
    uint32_t i, now = plat_ms(), pct = plat_master() * 100u / 4096u;
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    /* the header: the name and the note, or a message for a moment */
    cv_begin(240, 32, C_BLACK);
    if (now < ui.msg_until) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], C_HI);
    } else {
        int32_t x = cv_text(10, 6, &FONT_B, APP_NAME, C_WHITE);
        if (FM1B_BLE)                        /* Bluetooth: grey while it waits, lit while a computer is connected */
            x = cv_text(x + 8, 10, &FONT_XS, "BLE", plat_ble_connected() ? C_HI : C_DIM);
        if (FM1B_BLE_CENTRAL)                /* a Bluetooth MIDI device: lit while connected */
            cv_text(x + 6, 10, &FONT_XS, "DEV", plat_ble_device() == BLE_DEV_READY ? C_HI : C_DIM);
        if (note >= 0) {                     /* the note, and the last key's velocity and pressure */
            int32_t x;
            note_name(note, t);
            x = 230 - text_w(&FONT_B, t);
            cv_text(x, 6, &FONT_B, t, C_HI);
            if (ui.keys >> ui.last_key & 1u) {
                char n[24] = "V ";
                int_text(ui.vel[ui.last_key], t);
                text_cat(n, t);
                text_cat(n, "  P ");
                int_text(ui.prs[ui.last_key], t);
                text_cat(n, t);
                cv_text(x - 12 - text_w(&FONT_XS, n), 10, &FONT_XS, n, C_GRAY);
            }
        }
    }
    cv_blit(0, 0);
    /* the buttons, 4 to a row, lit while held; the encoders and their counts, lit for a moment after a turn */
    cv_begin(240, 144, C_BLACK);
    for (i = 0; i < NB; i++)
        cell(4 + (int32_t)(i % 4u) * 58, (int32_t)(i / 4u) * 21, 56, BTN_NAME[i], (ui.btn >> i) & 1u);
    for (i = 0; i < NE; i++) {
        int32_t x = 4 + (int32_t)(i % 4u) * 58, y = 88 + (int32_t)(i / 4u) * 28;
        int lit = ui.turned_at[i] && now - ui.turned_at[i] < 300u;
        cv_text(x, y, &FONT_XS, ENC_NAME[i], lit ? C_HI : C_GRAY);
        int_text(ui.turns[i], t);
        cv_text(x, y + 13, &FONT_XS, t, lit ? C_WHITE : C_DIM);
    }
    cv_blit(0, 36);
    /* the keys, black above white: a held key fills to its velocity (amber), its pressure over that (white) */
    cv_begin(240, 60, C_BLACK);
    for (i = 0; i < 16u; i++)
        key_cell(4 + (int32_t)i * 14, 14, 13, 14, WK[i], C_DIM);
    for (i = 0; i < 11u; i++) {
        static const uint8_t AT[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};   /* the white key each one follows */
        key_cell(4 + (int32_t)AT[i] * 14 + 8, 0, 11, 12, BK[i], C_LINE);
    }
    octave_text(t);
    cv_text(4, 36, &FONT_XS, "OCT", C_GRAY);
    cv_text(30, 36, &FONT_XS, t, C_HI);
    cv_text(64, 36, &FONT_XS, "SOUND", C_GRAY);
    cv_text(100, 36, &FONT_XS, synth_name(set.sound), C_HI);
    cv_text(140, 36, &FONT_XS, "DIST", C_GRAY);
    int_text((int32_t)set.distance, t);
    cv_text(164, 36, &FONT_XS, t, C_HI);
    cv_text(130, 48, &FONT_XS, "STEP", C_GRAY);
    step_text(t);
    cv_text(154, 48, &FONT_XS, t, C_HI);
    cv_text(190, 48, &FONT_XS, "REST", C_GRAY);
    int_text(ui.rest, t);
    cv_text(214, 48, &FONT_XS, t, C_HI);
    cv_text(4, 48, &FONT_XS, "MOD", C_GRAY);
    cv_text(24, 48, &FONT_XS, piece_only_name(ui.only), C_HI);
    cv_text(64, 48, &FONT_XS, "TUNE", C_GRAY);
    cv_text(90, 48, &FONT_XS, ui.tune == 2 ? "OLD" : ui.tune ? "DICE" : "FIRST", C_HI);
    if (midi_count) {                        /* the last MIDI message in, and where from */
        static const char *const PORT[NPORTS] = {"USB", "BLE", "TRS"};
        static const char HEX[] = "0123456789ABCDEF";
        uint32_t m = midi_last, b;
        char h[12];
        for (b = 0; b < 3u; b++) {
            uint32_t v = (m >> (8u + 8u * b)) & 0xFFu;
            h[3 * b] = HEX[v >> 4];
            h[3 * b + 1] = HEX[v & 15u];
            h[3 * b + 2] = b < 2u ? ' ' : 0;
        }
        cv_text(4, 48, &FONT_XS, "MIDI IN", C_GRAY);
        cv_text(52, 48, &FONT_XS, midi_last_port < NPORTS ? PORT[midi_last_port] : "", C_HI);
        cv_text(82, 48, &FONT_XS, h, C_WHITE);
    }
    cv_text(178, 36, &FONT_XS, "VOL", C_GRAY);
    int_text((int32_t)pct, t);
    text_cat(t, "%");
    cv_text(204, 36, &FONT_XS, t, C_HI);
    cv_blit(0, 180);
}

void app_ui_init(void)
{
    ui.step = 145;
    ui.rest = 12;
    touch_on(1);                             /* velocity and pressure: the keys' readings on */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t last_pct, lit_until, last_ble, last_midi;
    uint32_t i, now = plat_ms(), pct = plat_master() * 100u / 4096u;
    input();
    speak();
    piece_knobs((float)ui.step * 0.01f, (float)ui.rest);
    piece_run(samples_now);
    for (i = 0; i < NE; i++)                 /* an encoder's light goes out */
        if (ui.turned_at[i] && now - ui.turned_at[i] < 400u && now > lit_until)
            lit_until = ui.turned_at[i] + 300u;
    if (lit_until && now >= lit_until) {
        lit_until = 0;
        ui.redraw = 1;
    }
    if (FM1B_BLE_CENTRAL) {                  /* looking: a device found is named at once (REC connects to it) */
        static int found;
        int n = ui.looking ? btdev_count() : 0, ev;
        btdev_page(ui.looking && !set.ble_off);
        if (n > found && btdev_pick() < n)
            ble_device_say();
        found = n;
        while ((ev = btdev_event()) != BTDEV_NONE)   /* a device connected, given up or lost */
            if (ev == BTDEV_CONNECTED || ev == BTDEV_NO_ANSWER || ev == BTDEV_LOST)
                app_say("DEVICE", btdev_word(ev));
    }
    if (midi_count != last_midi) {
        last_midi = midi_count;
        ui.redraw = 1;
    }
    if (pct != last_pct || (uint32_t)(plat_ble_connected() | plat_ble_device() << 1) != last_ble ||
        (ui.msg_until && now >= ui.msg_until)) {
        last_pct = pct;
        last_ble = (uint32_t)(plat_ble_connected() | plat_ble_device() << 1);
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw();
    }
}

/* ------------------------------------------------------------ companion --- */
/* the computer's side (fm1.toml companion = true: docs/COMPANION.md): the saved settings are a file a page can
 * download and send back (app.h APP_FILE_OBJS); the platform checks a file whole before it saves it */
int app_file_busy(void) { return 0; }   /* (nothing plays on its own here: a file may come at any time) */
void app_file_changed(uint32_t obj)      /* the computer replaced the settings: use them */
{
    if (obj != OBJ_SETTINGS)
        return;
    settings_load();
    set_dirty = 0;
    ui.redraw = 1;
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "sound"))
        *got = set.sound;
    else if (!strcmp(what, "distance"))
        *got = set.distance;
    else if (!strcmp(what, "playing"))
        *got = piece_playing();
    else if (!strcmp(what, "struck"))        /* notes the piece has struck */
        *got = (int)struck;
    else if (!strcmp(what, "phrases"))
        *got = (int)piece_phrases();
    else if (!strcmp(what, "modules"))       /* modules begun */
        *got = (int)piece_modules();
    else if (!strcmp(what, "only"))          /* the module asked for alone (0: all in turn) */
        *got = ui.only;
    else if (!strcmp(what, "step"))
        *got = ui.step;
    else if (!strcmp(what, "rest"))
        *got = ui.rest;
    else if (!strcmp(what, "tune"))          /* 0 FIRST, 1 DICE, 2 OLD */
        *got = ui.tune;
    else if (!strcmp(what, "tune_notes"))    /* how many notes the piece's tune has */
        *got = (int)piece_tune()->n;
    else if (!strcmp(what, "tune_d0"))       /* its first step */
        *got = piece_tune()->d[0];
    else if (!strcmp(what, "pool"))          /* what synth.c reserves: the pool, ordinary memory, the grain recordings (bytes) */
        *got = (int)synth_pool_bytes();
    else if (!strcmp(what, "reserved_ram"))
        *got = (int)synth_ram_bytes();
    else if (!strcmp(what, "grain_bytes"))
        *got = (int)synth_grain_bytes();
    else if (!strcmp(what, "grains"))        /* grains the sound has started since the last PLAY */
        *got = (int)synth_grains_played();
    else if (!strcmp(what, "grain_peak"))    /* the most that sounded at once */
        *got = (int)synth_grains_peak();
    else if (!strcmp(what, "grain_dropped")) /* grains cut short because 16 were already sounding */
        *got = (int)synth_grains_dropped();
    else if (!strcmp(what, "grains_on"))
        *got = (int)synth_grains_on();
    else if (!strcmp(what, "voices"))
        *got = (int)synth_voices_on();
    else if (!strcmp(what, "harmonics"))
        *got = (int)synth_harmonics_on();
    else if (!strcmp(what, "room_clips"))
        *got = (int)synth_room_clips();
    else if (!strcmp(what, "note"))
        *got = voice_note;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "vel"))           /* the last key's velocity and pressure */
        *got = ui.vel[ui.last_key];
    else if (!strcmp(what, "prs"))
        *got = ui.prs[ui.last_key];
    else if (!strncmp(what, "turns", 5))    /* turnsN: encoder N's count (plat.h EN_*) */
        *got = ui.turns[atoi(what + 5) % NE];
    else
        return 0;
    return 1;
}
#endif
