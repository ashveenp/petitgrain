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
    uint8_t sound;                       /* the sound's saved number (SOUND_ID below), not its row in the table: 0 BLOOM, 1 POND. For testing: milestone 6 makes it a setting */
    uint8_t ble_off;                     /* Bluetooth switched off (REC held); 0, the default: on */
    int8_t distance;                     /* K1 DISTANCE, -50 .. +50 %: added to every phrase's own depth (and the keys' notes are struck at it) */
} settings_t;
static settings_t set;

/* A sound is saved by a number that never changes, so that a setting saved before a sound left the catalogue still means what it did. 4 was BRONZE, which
 * left on 2026-12-17: no sound has that number now, and a setting that holds it loads as BLOOM. The rows of the table (synth.h SND_*) are in this order. */
static const uint8_t SOUND_ID[SND_N] = {0, 1, 2, 3, 5, 6, 7};
static int sound_row(uint8_t id)
{
    uint32_t i;
    for (i = 0; i < SND_N; i++)
        if (SOUND_ID[i] == id)
            return (int)i;
    return -1;
}
static uint32_t srow(void) { int r = sound_row(set.sound); return r < 0 ? 0u : (uint32_t)r; }   /* the row of the sound now chosen */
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
    synth_strike(sound, note, v * v, z, 0.5f, 0u, 4u, 1.0f, 0.0f);   /* E Dorian, the middle, full ring, the sound's own arrival */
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
    synth_strike(e->sound, e->note, v, z, e->pan, 0u, 4u, e->ring, e->arrive);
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
    strike_q[h].sound = (uint8_t)srow();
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
            strike_now((int32_t)d1, d2, srow(), set.distance);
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
        || set.octave < -2 || set.octave > 2 || set.ble_off > 1u || set.distance < -50 || set.distance > 50)
        settings_defaults();
    else if (sound_row(set.sound) < 0)
        set.sound = SOUND_ID[SND_BLOOM];     /* a sound that is gone (BRONZE): the rest of the settings are kept */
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
    uint8_t only_new;                    /* ALGO turned, the piece not yet told */
    uint32_t only_at;
    uint8_t only;                        /* ALGO, for listening until the form exists (milestone 5f): 0 every module in turn, 1 .. 17 one of them alone */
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
        text_cat(t, synth_name(srow()));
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
                c.sound = (uint8_t)srow();
                c.mode = 0;                  /* Dorian, home note E: the choice of mode and the dice are milestone 3 and 6 */
                c.root = 4;
                c.src = TUNE_DICE;               /* the tune is always the dice's while listening to the modules */
                c.keys = 0;
                c.seed = plat_ms() * 2654435761u | 1u;
                piece_only(ui.only);
                piece_start(&c, samples_now);
                app_say("PLAY", synth_name(srow()));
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
        } else if (k == EN_ALGO) {           /* MODULE, for listening: every module in turn, or one alone (acts at the next gap) */
            ui.only = (uint8_t)clamp((int)ui.only + (e > 0 ? 1 : -1), 0, (int)piece_module_count());
            ui.only_at = plat_ms();          /* the piece is told when the knob has rested for a moment, not at each detent of a quick turn */
            ui.only_new = 1;
            app_say("MODULE", piece_only_name(ui.only));
        } else if (k == EN_PRESET) {
            set.sound = SOUND_ID[(srow() + 1u) % SND_N];
            set_dirty = 1;
            piece_set_sound(srow());
            app_say("SOUND", synth_name(srow()));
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

/* ---- the screen: temporary scaffolding for listening (milestone 6 replaces it). Only what matters while listening: the SOUND and the MODULE
 * the knobs have chosen, and where the piece stands in the module's cycle (a block for each step of this visit, the one sounding lit, the next one
 * waiting blinks; the visit's number and the phrase's name under them; in ALL, the module list with the current one lit). */
static void ordinal(uint32_t n, char *b)
{
    int_text((int32_t)n, b);
    text_cat(b, n % 100u >= 11u && n % 100u <= 13u ? "TH" : n % 10u == 1u ? "ST" : n % 10u == 2u ? "ND" : n % 10u == 3u ? "RD" : "TH");
}

static void frame_box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* an outline, 2 px */
{
    cv_rect(x, y, w, 2, c);
    cv_rect(x, y + h - 2, w, 2, c);
    cv_rect(x, y, 2, h, c);
    cv_rect(x + w - 2, y, 2, h, c);
}

static uint32_t blink_on(void) { return (plat_ms() / 350u) & 1u; }

static void draw(void)
{
    char t[24];
    uint32_t now = plat_ms(), i, nm = piece_module_count();
    piece_view_t v;
    int have = piece_view(samples_now, &v);
    /* the header: the name, or a message for a moment (K1 .. K3 and the others flash their value here) */
    cv_begin(240, 32, C_BLACK);
    if (now < ui.msg_until) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], C_HI);
    } else {
        cv_text(10, 6, &FONT_B, APP_NAME, C_WHITE);
    }
    cv_blit(0, 0);
    /* SOUND and MODULE, big; under them the cycle */
    cv_begin(240, 144, C_BLACK);
    cv_text(10, 0, &FONT_XS, "SOUND", C_GRAY);
    cv_text(10, 11, &FONT_L, synth_name(srow()), C_HI);
    cv_text(10, 52, &FONT_XS, "MODULE", C_GRAY);
    {
        const char *m = piece_only_name(ui.only);
        const felucca_font_t *f = &FONT_L;
        if (text_w(f, m) > 220)              /* a name that does not fit at the biggest is shrunk, not abbreviated */
            f = &FONT_M;
        cv_text(10, f == &FONT_L ? 63 : 67, f, m, C_HI);
    }
    if (have) {
        int32_t n = v.n, bw = (232 - 6 * (n - 1)) / n, x0, x;
        if (bw > 52)
            bw = 52;
        x0 = (240 - (n * bw + 6 * (n - 1))) / 2;
        for (i = 0; i < v.n; i++) {
            x = x0 + (int32_t)i * (bw + 6);
            if (i == v.k && v.sounding)
                cv_rect(x, 104, bw, 22, C_HI);
            else if (i == v.k)
                (blink_on() ? cv_rect(x, 104, bw, 22, C_GRAY) : frame_box(x, 104, bw, 22, C_GRAY));
            else if (i < v.k)
                cv_rect(x, 104, bw, 22, C_DIM);
            else
                frame_box(x, 104, bw, 22, C_LINE);
        }
        ordinal(v.visit, t);
        i = (uint32_t)cv_text(10, 128, &FONT_B, t, C_WHITE);
        cv_text((int32_t)i + 10, 129, &FONT_S, v.name, v.sounding ? C_WHITE : C_GRAY);
    }
    cv_blit(0, 36);
    /* in ALL, the modules in turn, the current one lit */
    cv_begin(240, 60, C_BLACK);
    if (!ui.only) {
        int32_t x = 10, y = 2;
        for (i = 0; i < nm; i++) {
            const char *n = piece_module_title(i);
            int32_t w = text_w(&FONT_XS, n);
            if (x + w > 232) {
                x = 10;
                y += 14;
            }
            cv_text(x, y, &FONT_XS, n, have && v.mod == i ? C_HI : C_DIM);
            x += w + 9;
        }
    }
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
    if (ui.only_new && now - ui.only_at >= 600u) {
        ui.only_new = 0;
        piece_only(ui.only);
    }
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
    {                                        /* the cycle on the screen moves by itself: a step sounds, the next one waits (blinking) */
        static uint32_t last_view;
        piece_view_t vw;
        uint32_t sig = piece_view(samples_now, &vw) ? 1u + vw.mod + 16u * vw.k + 256u * vw.visit + 65536u * vw.sounding + (vw.sounding ? 0u : (now / 350u & 1u) << 20) : 0u;
        if (sig != last_view) {
            last_view = sig;
            ui.redraw = 1;
        }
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
    piece_view_t vw;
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
    else if (!strcmp(what, "view_mod"))      /* the test screen's cycle: the module shown (-1: nothing), its visit, the step lit or waiting, how many steps, 1 if sounding */
        *got = piece_view(samples_now, &vw) ? vw.mod : -1;
    else if (!strcmp(what, "view_visit"))
        *got = piece_view(samples_now, &vw) ? vw.visit : -1;
    else if (!strcmp(what, "view_k"))
        *got = piece_view(samples_now, &vw) ? vw.k : -1;
    else if (!strcmp(what, "view_n"))
        *got = piece_view(samples_now, &vw) ? vw.n : -1;
    else if (!strcmp(what, "view_sounding"))
        *got = piece_view(samples_now, &vw) ? vw.sounding : -1;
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
