/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: the panel and the screen. Five groups of four soft knobs, a button each; the same button
 * again turns to a group's second four, and back. The settings keep themselves: there is no save. Part of the unity build, after the platform. */
#include "dsp/engine.h"

#define SET_MAGIC 0x414D4241u            /* "AMBA" */
#define NP_FIRST ((uint32_t)F2_TYPE)     /* the knobs the first saves had */
typedef struct {
    uint32_t magic;
    uint8_t patch, group, edit, p[NP_FIRST], nplayed, played[4], glow, bpm, bt;
    int8_t octave;
    uint8_t f2[NP - NP_FIRST];           /* the knobs added since: at the end, so that an older save still loads */
} settings_t;
/* what the first saves held: up to octave, and what the compiler adds to fill a word */
#define SET_OLD ((__builtin_offsetof(settings_t, f2) + 3u) & ~3u)
static settings_t set;
static volatile uint8_t dirty;           /* not kept in flash yet */

#define NGROUP 5u
enum { G_TONE, G_SPACE, G_GENERATOR, G_MOOD, G_FILTER };
static const char *const KNOB[NP] = {"WHISTLE", "SCAN", "BREATH", "CUTOFF", "BINAURAL", "ECHO", "SPACE", "EXCITE",
                                     "PATTERN", "ACTIVITY", "LEAP", "HISTORY", "KEY", "MODE", "MYSTERY", "SIZE",
                                     "FLICKER", "MORPH", 0, "SWEEP", "TIME", "TYPE", "REVERB", "MOD",
                                     "STEP", "CHANCE", "LOOSE", "BASS", "OCTAVE", "PACE", 0, 0, "RESONANCE", "SHAPE",
                                     "SHAPE", "CUTOFF", "RESONANCE", "JOIN", "KNOBS"};
static const char *const THIRD[4] = {"SPREAD", "METAL", "FADES", "BREATHS"};
static const char *const GROUP[NGROUP] = {"TONE", "SPACE", "GENERATOR", "MOOD", "FILTER"};
static const char *const SEQ[NSEQ] = {"DRONE", "UP", "DOWN", "UP-DN", "UP-DN 2X", "WALK", "DRIFT", "RANDOM",
                                      "PENDULUM", "CASCADE", "TIDES", "CHIMES", "BELLS"};
static const char *const STEP_NAME[NSTEP] = {"16", "8", "4", "2", "1", "1/2", "1/3", "1/4"};
static const char *knob_name(uint32_t p)
{
    if (PATCH[eng.patch].heart > 0.0f && (p == P_WHISTLE || p == Q_FLICKER))
        return p == P_WHISTLE ? "HEART" : "PULSE";
    return p == Q_THIRD ? THIRD[own_third(&PATCH[eng.patch])] : KNOB[p];
}
static int idle(uint32_t p)              /* a knob that does nothing now: a dash, grayed out */
{
    if (p > F2_TYPE)                     /* the second filter, while it is off */
        return !eng.p[F2_TYPE];
    if (p == P_VEIL)                     /* a mode with nothing to hide, such as Chromatic */
        return MODE[eng.p[P_MODE] % NMODE].veils == 1u;
    if (p == Q_THIRD)                    /* SPREAD, where there is one oscillator a side and nothing to spread */
        return own_third(&PATCH[eng.patch]) == T_SPREAD && PATCH[eng.patch].single;
    return eng.p[P_PATTERN] == SQ_DRONE && p >= Q_STEP && p <= Q_BASS;
}
static uint16_t group_rgb(uint32_t g)
{
    return g == 0u ? RGB(120, 225, 240) : g == 1u ? RGB(190, 150, 255) : g == 2u ? RGB(255, 184, 90) : g == 3u ? RGB(255, 140, 165) : RGB(150, 235, 150);
}

static struct {
    uint32_t keys, btn, msg_until, drawn;
    char msg[32];
    uint8_t redraw, touched;
    uint8_t note[NKEYS];
    uint32_t touch_until, curve_until;   /* over another group: the filter's screen is up until then, 0: it is not */
    int8_t octave;
    uint8_t group, edit;                 /* the group under the knobs; its second page */
    uint8_t tonic;                       /* HOME: the keys choose the KEY */
    volatile uint8_t glow;               /* GLO: the keys show the scale alone, bright and still; else the notes, over a glowing scale */
    uint32_t lit, dim, root;             /* the keys' lights */
    uint32_t full, mid, low;             /* the buttons' */
    uint32_t mute;                       /* keys that chose something and make no sound */
    uint8_t hold, back, back_edit, used; /* the group button held, + 1; the group to go back to, its page; it was used */
    uint8_t again;                       /* the group was up already: let go, the button turns its page */
    uint8_t home_used, stopped;
    uint32_t hold_t, home_t, play_t, beat_t;   /* when: the holds, the last beat */
    uint32_t tap_t[5], ntap;             /* REC's taps, the newest first */
    uint32_t change_t, retry_t;          /* the last change; after a failed save */
    uint8_t save_bad, beats;
    uint32_t drawn_btn;
} ui;

static void cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}
static int is(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
static void changed(void) { dirty = 1; ui.redraw = 1; ui.change_t = plat_ms(); }
#include "bt.h"
#ifdef __PI32V2__
/* the Bluetooth encoder's multiply (app.h SBC_DSP_OPT): in a function of its own the product is finished before the next load */
__attribute__((noinline)) int32_t SBC_Multiply_32_16_Simplified(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 15); }
#endif

/* -------------------------------------------------------------- audio --- */
#define CC_FIRST 16u                     /* CC 16..31: the sixteen knobs, 0..127 */
#define CC_EDIT 102u                     /* CC 102..117: their second pages */
static const uint8_t CC_FILTER[5][2] = {{85, Q_FTYPE}, {86, F2_TYPE}, {87, F2_CUT}, {89, F2_RESO}, {90, F2_JOIN}};
static uint8_t mheard[128];              /* the MIDI keys that are down */
static void midi_up(uint32_t d1)
{
    if (!mheard[d1])
        return;
    key_event(d1, 0);
    eng.prs[d1] = 0;
    mheard[d1] = 0;
}
static void midi_knob(uint32_t p, uint32_t v)
{
    uint8_t x = (uint8_t)((v * PMAX[p] + 63u) / 127u);
    if (p == P_VEIL) {                   /* spread over the veils there are */
        uint8_t list[NVEIL];
        x = list[v * veil_list(eng.p[P_MODE], eng.p[P_SIZE], list) / 128u];
    } else if (p == P_SIZE && x < SIZE_MIN)
        x = SIZE_MIN;
    else if (p == Q_OCT && !x)
        x = 1;
    eng.p[p] = x;
    dirty = 1;
    ui.redraw = 1;
    ui.change_t = plat_ms();
}
static void midi_in(void)
{
    uint32_t pkt, i;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xF0u, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        if (st == 0x90u && d2) {
            midi_up(d1);
            mheard[d1] = 1;
            key_event(d1, d2);
        } else if (st == 0x80u || st == 0x90u)
            midi_up(d1);
        else if (st == 0xA0u)
            eng.prs[d1] = (uint8_t)d2;
        else if (st == 0xB0u && (d1 == 120u || d1 == 123u)) {   /* all sound off, all notes off */
            for (i = 0; i < 128u; i++)
                midi_up(i);
        } else if (st == 0xD0u)
            for (i = 0; i < 128u; i++)
                eng.prs[i] = (uint8_t)d1;
        else if (st == 0xB0u && d1 >= CC_FIRST && d1 < CC_FIRST + 16u)
            midi_knob(d1 - CC_FIRST, d2);
        else if (st == 0xB0u && d1 >= CC_EDIT && d1 < CC_EDIT + 16u)
            midi_knob(d1 - CC_EDIT + 16u, d2);
        else if (st == 0xB0u && (d1 == 1u || d1 == 74u))   /* the mod wheel, or a cutoff knob */
            midi_knob(P_FILTER, d2);
        else if (st == 0xB0u && d1 == 71u)
            midi_knob(P_RESO, d2);
        else if (st == 0xB0u && d1 >= 85u && d1 <= 90u) {
            for (i = 0; i < 5u; i++)
                if (CC_FILTER[i][0] == d1)
                    midi_knob(CC_FILTER[i][1], d2);
        }
        else if (st == 0xC0u && d1 < NPATCH) {
            eng_patch(d1);
            dirty = 1;
            ui.change_t = plat_ms();
            ui.redraw = 1;
        }
    }
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float l[CTL], r[CTL], gain;
    float target = 0.0f;
    if (out_usb)                         /* (the render comes at full level then: MASTER is put on here) */
        master_q12 = plat_master() * plat_master() >> 12;
    if (!bt_silent())
        target = (float)master_q12 / 4096.0f * 8300000.0f;
    uint32_t i, k;
    midi_in();
    for (i = 0; i + CTL <= n; i += CTL) {
        eng_block(l, r);
        for (k = 0; k < CTL; k++) {
            gain += (target - gain) * 0.004f;
            lr[2u * (i + k)] = (int32_t)(l[k] * gain);
            lr[2u * (i + k) + 1u] = (int32_t)(r[k] * gain);
        }
    }
}
void app_panic(void) { eng.running = 0; eng.run = 0.0f; eng.quiet = 1; eng.hush = 1; }

/* ----------------------------------------------------------- settings --- */
#define BPM_MIN 20u
#define BPM_MAX 240u
static void settings_take(void)          /* the engine as it is now, into the record */
{
    uint32_t i;
    set.magic = SET_MAGIC;
    set.patch = eng.patch;
    set.group = ui.group;
    set.octave = ui.octave;
    set.edit = ui.edit;
    set.bpm = eng.bpm;
    set.glow = ui.glow;
    set.bt = bt.out;
    for (i = 0; i < NP; i++)
        *(i < NP_FIRST ? &set.p[i] : &set.f2[i - NP_FIRST]) = eng.p[i];
    set.nplayed = mood.nplayed;
    for (i = 0; i < 4u; i++)
        set.played[i] = mood.played[i];
}
static void keep(uint32_t now)           /* 3 s after the last change, hands off the keys: a save holds this loop, not the sound, 0.1 s */
{
    if (!dirty || ui.keys || now - ui.change_t < 3000u || (ui.save_bad && now - ui.retry_t < 30000u))
        return;
    dirty = 0;                           /* (first: a change during the save counts again) */
    settings_take();
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set)) {
        dirty = 1;
        if (!ui.save_bad)
            app_say("NOT KEPT", "");
        ui.save_bad = 1;
        ui.retry_t = now;
    } else
        ui.save_bad = 0;
}
static int settings_ok(void)
{
    uint32_t i;
    if (set.magic != SET_MAGIC || set.patch >= NPATCH || set.group >= NGROUP || set.octave < -3 || set.octave > 3
        || set.nplayed > 4u || set.glow > 1u || set.edit > 1u || set.bt >= NOUT
        || set.bpm < BPM_MIN || set.bpm > BPM_MAX || !set.p[Q_OCT]
        || set.p[P_SIZE] < SIZE_MIN)
        return 0;
    for (i = 0; i < NP; i++)
        if ((i < NP_FIRST ? set.p[i] : set.f2[i - NP_FIRST]) > PMAX[i])
            return 0;
    for (i = 0; i < 4u; i++)
        if (set.played[i] > 127u)          /* (any MIDI note may be held) */
            return 0;
    return 1;
}
static int settings_load(void)           /* an older save ends before f2: those stay as they start */
{
    uint32_t i;
    int n;
    n = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
    for (i = 0; i < NP - NP_FIRST && n != (int)sizeof set; i++)
        set.f2[i] = PDEF[NP_FIRST + i - 16u];
    return (n == (int)sizeof set || n == (int)SET_OLD) && settings_ok();
}
void app_init(void)
{
    uint32_t i;
    (void)plat_cpu2_set(1);              /* here or never; without it the first core does it all */
    eng_init();
    ui.glow = 0;
    if (settings_load()) {
        eng.patch = set.patch;
        ui.group = set.group;
        ui.octave = set.octave;
        ui.glow = set.glow;
        ui.edit = set.edit;
        eng.bpm = set.bpm;
        sound_to(set.bt);
        bt.boot = set.bt != OUT_SPEAKER;
        for (i = 0; i < NP; i++)
            eng.p[i] = i < NP_FIRST ? set.p[i] : set.f2[i - NP_FIRST];
        eng.posted = 0;
        eng.now = eng.p[P_PATTERN];
        eng.rooted = (uint8_t)root_on();
        mood.nplayed = set.nplayed;      /* the patch's own chord, if it still stands */
        for (i = 0; i < 4u; i++)
            mood.played[i] = set.played[i];
        mood_take();                     /* as saved: not a change to act on */
        mood_build(0.6f);
    }
}

/* ----------------------------------------------------------------- UI --- */
static void num(char *d, uint32_t v)
{
    char t[8];
    uint32_t n = 0;
    while (*d)
        d++;
    do
        t[n++] = (char)('0' + v % 10u);
    while ((v /= 10u) && n < 7u);
    while (n)
        *d++ = t[--n];
    *d = 0;
}
static void mood_title(char *t)          /* as handpans are named: key, scale, how many notes. "D Kurd 9" */
{
    scale_t sc;
    scale_make(eng.p[P_MODE], eng.p[P_VEIL], &sc);
    t[0] = 0;
    cat(t, KEYNAME[eng.p[P_KEY] % 12u]);
    cat(t, " ");
    cat(t, scale_name(eng.p[P_MODE], eng.p[P_VEIL]));
    cat(t, " ");
    num(t, scale_open(&sc, eng.p[P_SIZE]));
}
void app_say(const char *a, const char *b)
{
    ui.msg[0] = 0;
    if (a && a[0])
        cat(ui.msg, a);
    if (b && b[0]) {
        cat(ui.msg, " ");
        cat(ui.msg, b);
    }
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on())
        ann_say(ui.msg, 0, ANN_NOW);
}
static void value_text(uint32_t k, char *t)
{
    t[0] = 0;
    if (k == P_BINAURAL) {               /* the beat itself */
        uint32_t x = (uint32_t)eng.p[k] * eng.p[k] / 100u;   /* 10 b^2 Hz, in tenths */
        if (!x) {
            cat(t, "OFF");
            return;
        }
        num(t, x / 10u);
        cat(t, ".");
        num(t, x % 10u);
        cat(t, " HZ");
    } else if (!PMAX[k])
        ;
    else if (idle(k))
        cat(t, "-");
    else if (k == Q_TIME) {
        uint8_t list[NTIME];
        const uint32_t n = time_list(list);
        cat(t, TIME[list[time_place(list, n)]]);
    }
    else if (k == P_PATTERN)
        cat(t, SEQ[eng.p[k] % NSEQ]);
    else if (k == Q_ECHO)
        cat(t, ECHO[eng.p[k] % NECHO].name);
    else if (k == Q_VERB)
        cat(t, VERB[eng.p[k] % NVERB].name);
    else if (k == Q_STEP)
        cat(t, STEP_NAME[eng.p[k] % NSTEP]);
    else if (k == Q_FTYPE)
        cat(t, FTYPE[eng.p[k] % NFTYPE]);
    else if (k == F2_TYPE)
        cat(t, eng.p[k] ? FTYPE[(eng.p[k] - 1u) % NFTYPE] : "OFF");
    else if (k == F2_JOIN)
        cat(t, eng.p[k] ? "PARALLEL" : "SERIES");
    else if (k == F_KNOBS)
        cat(t, eng.p[k] ? "FILTER 2" : "FILTER 1");
    else if (k == Q_OCT) {               /* the root itself, "D2" */
        cat(t, KEYNAME[eng.p[P_KEY] % 12u]);
        num(t, eng.p[k]);
    } else if (k == P_KEY)
        cat(t, KEYNAME[eng.p[k] % 12u]);
    else if (k == P_MODE)
        cat(t, MODE[eng.p[k] % NMODE].brief);
    else if (k == P_VEIL)
        cat(t, VEIL[veil_on(eng.p[P_MODE], eng.p[k])].name);   /* the hidden degrees */
    else if (k == P_SIZE) {
        scale_t sc;
        scale_make(eng.p[P_MODE], eng.p[P_VEIL], &sc);
        num(t, scale_open(&sc, eng.p[k]));
    }
    else
        num(t, eng.p[k]);
}

/* ------------------------------------------------------------- lights --- */
/* docs/panel-map.md: full is on, chosen or sounding, glow is there to be used, off does nothing */
#define HOLD_MS 400u                     /* a group button down longer than this borrows the group */
static const uint8_t GROUP_BTN[NGROUP] = {B_ENV, B_FX, B_LFO, B_SEL, B_EDIT};
_Static_assert(B_SEL == B_FX + 1 && B_ENV == B_FX + 2 && B_LFO == B_FX + 3 && B_EDIT == B_FX + 4, "the bars on the screen follow the buttons");
static void lamp(uint32_t b, uint32_t level)   /* 0 off, 1 glow, 2 mid, 3 full */
{
    uint32_t bit = 1u << b;
    if (level == 3u)
        ui.full |= bit;
    else if (level == 2u)
        ui.mid |= bit;
    else if (level)
        ui.low |= bit;
}
static void lamp_octave(uint32_t b, int32_t n)   /* as the factory firmware: 1 a slow blink, 2 a fast one, 3 steady */
{
    uint32_t half = n == 1 ? 600u : 200u;
    lamp(b, n <= 0 ? 1u : n >= 3 ? 3u : plat_ms() / half % 2u ? 1u : 3u);
}
static int heard(uint32_t i) { return eng.vc[i].st == V_ON && (eng.vc[i].key || (i < NG && eng.running)); }
static int32_t key_note(uint32_t k) { return 41 + (int32_t)k + 12 * ui.octave; }   /* F2 .. G4 */
static void lights(uint32_t btn, uint32_t keys)
{
    uint32_t k, i, now = plat_ms(), b, d, full, low;
    scale_t sc;
    ui.full = ui.mid = ui.low = 0;
    for (k = 0; k < NGROUP; k++)
        lamp(GROUP_BTN[k], k == ui.group ? 3u : 1u);
    lamp(B_GLO, ui.glow ? 3u : 1u);
    lamp(B_HOME, ui.tonic || btn >> B_HOME & 1u ? 3u : 1u);
    if (eng.beats != ui.beats) {         /* REC beats like a heart */
        ui.beats = eng.beats;
        ui.beat_t = now;
    }
    const int still = ui.glow && !(ui.ntap && now - ui.tap_t[0] < 4000u);   /* GLO: nothing moves, but for the tempo while it is tapped */
    lamp(B_REC, still ? 1u : now - ui.beat_t < 90u ? 3u : now - ui.beat_t < 180u ? 2u : 1u);
    lamp(B_SAVE, bt_lamp(now));
    lamp(B_PLAY, eng.running ? 3u : 1u);
    lamp_octave(B_OCTDN, ui.glow && ui.octave < 0 ? 3 : -ui.octave);
    lamp_octave(B_OCTUP, ui.glow && ui.octave > 0 ? 3 : ui.octave);

    ui.lit = keys & ~ui.mute;
    ui.dim = ui.root = 0;
    scale_make(eng.p[P_MODE], eng.p[P_VEIL], &sc);
    for (k = 0; k < NKEYS; k++) {
        int32_t note = key_note(k);
        uint32_t step = (uint32_t)(note + 12 - eng.p[P_KEY]) % 12u;
        if (ui.hold == 4u || ui.tonic) {   /* the keys choose the KEY; it alone is lit */
            ui.lit &= ~(1u << k);
            if (!step)
                ui.lit |= 1u << k;
        } else if (ui.glow) {   /* the scale alone, whatever is played */
            ui.lit = sc.set >> step & 1u ? ui.lit | 1u << k : ui.lit & ~(1u << k);
        } else {
            for (i = 0; i < NV; i++)
                if (heard(i) && (int32_t)(eng.vc[i].to + 0.5f) == note)
                    ui.lit |= 1u << k;
            if (sc.set >> step & 1u)
                *(step ? &ui.dim : &ui.root) |= 1u << k;
        }
    }
    ui.dim &= ~ui.lit;
    ui.root &= ~ui.lit;
    b = 1u << B_PLAY;                    /* PLAY's light is the green one */
    d = ui.low | ui.mid;                 /* (mid sits on the glow) */
    full = (ui.full & ~b) | (ui.full & b ? LED_PLAY_GREEN : 0u);
    low = (d & ~b) | (d & b ? LED_PLAY_GREEN : 0u);
    plat_lights(full, ui.lit, low, ui.dim | ui.root, 2);
    plat_lights_mid(ui.mid, ui.root);
}

static void mood_say(void)
{
    char t[32];
    mood_title(t);
    app_say(t, "");
}
static void patch_to(uint32_t n)
{
    eng_patch(n);
    changed();
    app_say(PATCH[eng.patch].name, "");
}
static void scene_to(uint32_t n)         /* HOME held: the patch with the SPACE, GENERATOR and MOOD it was built with */
{
    eng_scene(n);
    changed();
    app_say(PATCH[eng.patch].name, "SCENE");
}
static void tap_tempo(uint32_t now)      /* the mean of up to four gaps; a pause, or a gap unlike the others, starts over */
{
    uint32_t i, gap = now - ui.tap_t[0], ms;
    char t[8] = "";
    if (ui.ntap && (gap > 60000u / BPM_MIN + 200u || (ui.ntap > 1u && (gap * 10u > (ui.tap_t[0] - ui.tap_t[1]) * 16u
                                                                       || gap * 16u < (ui.tap_t[0] - ui.tap_t[1]) * 10u))))
        ui.ntap = ui.ntap > 1u && gap <= 60000u / BPM_MIN + 200u ? 1u : 0u;   /* (a new speed: this gap is its first) */
    for (i = 4; i; i--)
        ui.tap_t[i] = ui.tap_t[i - 1u];
    ui.tap_t[0] = now;
    if (ui.ntap < 5u)
        ui.ntap++;
    if (ui.ntap > 1u) {
        ms = (now - ui.tap_t[ui.ntap - 1u]) / (ui.ntap - 1u);
        eng.bpm = (uint8_t)clamp((int32_t)((60000u + ms / 2u) / (ms ? ms : 1u)), BPM_MIN, BPM_MAX);
        changed();
    }
    eng.tap = 1;
    ui.beat_t = now;
    num(t, eng.bpm);
    cat(t, " BPM");
    app_say(ui.ntap > 1u ? "TEMPO" : "TAP", t);
}
#define CURVE_MS 4000u                   /* the filter's screen stays this long after the last turn */
static uint32_t knobs_at(void) { return eng.p[F2_TYPE] && eng.p[F_KNOBS]; }   /* the filter the large knobs turn, 0 or 1: with the second off, the first */
static int curve_up(void) { return ui.curve_until || (ui.group == G_FILTER && !bt.page); }
static void filter_open(void)
{
    if (ui.group != G_FILTER)            /* (that has it anyway, with its knobs) */
        ui.curve_until = plat_ms() + CURVE_MS;
    ui.redraw = 1;
}
static void filter_close(void)
{
    if (!ui.curve_until)
        return;
    ui.curve_until = 0;
    ui.redraw = 1;
}
static void knob_turn(uint32_t p, int32_t e)
{
    if (p > F2_TYPE && idle(p) && !(ui.btn >> B_HOME & 1u))   /* the second filter is off: nothing changes unseen */
        return;
    if (ui.btn >> B_HOME & 1u) {         /* HOME held: back to the patch's own */
        ui.home_used = 1;
        eng.p[p] = patch_p(p);
    } else if (p == P_SIZE) {            /* from what is really open, so every click counts */
        scale_t sc;
        scale_make(eng.p[P_MODE], eng.p[P_VEIL], &sc);
        eng.p[p] = (uint8_t)clamp((int32_t)scale_open(&sc, eng.p[p]) + e, SIZE_MIN, sc.n);
    } else if (p == P_VEIL) {            /* round and round the real scales */
        uint8_t list[NVEIL];
        int32_t n = (int32_t)veil_list(eng.p[P_MODE], eng.p[P_SIZE], list);
        int32_t at = (int32_t)veil_place(list, (uint32_t)n, veil_on(eng.p[P_MODE], eng.p[P_VEIL]));
        eng.p[p] = list[((at + e) % n + n) % n];
    } else if (p == Q_TIME) {            /* only the ones that differ at this tempo */
        uint8_t list[NTIME];
        const uint32_t n = time_list(list);
        eng.p[p] = list[clamp((int32_t)time_place(list, n) + e, 0, (int32_t)n - 1)];
    } else
        eng.p[p] = (uint8_t)(p == P_KEY ? ((int32_t)eng.p[p] + e % 12 + 12) % 12 : clamp((int32_t)eng.p[p] + e, p == Q_OCT, PMAX[p]));
    if (p == P_FILTER || p >= P_RESO)
        filter_open();
    else
        filter_close();                  /* another knob: its own page */
    if (p >= P_KEY && p <= P_SIZE)
        mood_say();
    if (p == P_PATTERN)
        app_say(SEQ[eng.p[p]], "");
    if (p == Q_TIME) {                   /* what it comes to, in ms */
        char t[12] = "";
        num(t, (uint32_t)(echo_time() * 1000.0f + 0.5f));
        cat(t, " MS");
        app_say("ECHO", t);
    }
    changed();
}
static void key_down(uint32_t k)
{
    ui.note[k] = (uint8_t)key_note(k);
    if (ui.hold == 4u || ui.tonic) {     /* HOME on, or SEL held: a choice, not a note */
        ui.mute |= 1u << k;
        ui.used = 1;
        eng.p[P_KEY] = ui.note[k] % 12u;
        changed();
        if (!ui.tonic)
            mood_say();                  /* (with HOME on, the title says it) */
        return;
    }
    ui.mute &= ~(1u << k);
    key_post(ui.note[k], touch_vel(k) ? touch_vel(k) : 100u);
}
static void buttons(uint32_t btn)
{
    uint32_t down = btn & ~ui.btn, up = ui.btn & ~btn, g, now = plat_ms();
    for (g = 0; g < NGROUP; g++) {       /* a tap goes to the group; held, it is only borrowed */
        if (down >> GROUP_BTN[g] & 1u) {
            const int shown = bt.page || ui.curve_until;   /* something over the group: the button only brings it back */
            bt_close();
            filter_close();
            if (!ui.hold)
                ui.back = ui.group, ui.back_edit = ui.edit;
            ui.again = !ui.hold && ui.group == g && !shown;
            ui.hold = (uint8_t)(g + 1u);
            ui.hold_t = now;
            ui.used = 0;
            ui.group = (uint8_t)g;
            if (ui.edit && ui.back != g) {   /* a group opens on its first page */
                ui.edit = 0;
                changed();
            }
            ui.touch_until = 0;
            app_say(GROUP[g], "");
        }
        if ((up >> GROUP_BTN[g] & 1u) && ui.hold == g + 1u) {
            if (ui.used || now - ui.hold_t >= HOLD_MS) {
                ui.group = ui.back;
                ui.edit = ui.back_edit;
            } else if (ui.again) {       /* pressed again: the other page */
                ui.edit ^= 1u;
                ui.touch_until = 0;
                changed();
            }
            ui.redraw = 1;
            ui.hold = 0;
        }
    }
    if (down >> B_HOME & 1u) {           /* (acts when let go: held, it resets knobs) */
        ui.home_used = ui.hold != 0;
        ui.home_t = now;
    }
    if ((up >> B_HOME & 1u) && !ui.home_used && !ui.hold && now - ui.home_t < HOLD_MS) {
        ui.tonic ^= 1u;
        ui.redraw = 1;
        if (ui.tonic)
            ui.msg_until = 0;            /* the title says it from now on */
        else
            app_say("KEYS PLAY", "");
    }
    if (down >> B_PLAY & 1u) {
        eng.running ^= 1u;
        ui.play_t = now;
        ui.stopped = 0;
        app_say(eng.running ? "PLAY" : "STOP", "");
    } else if ((btn >> B_PLAY & 1u) && !ui.stopped && now - ui.play_t >= 1000u) {   /* held: silence, the tails too */
        ui.stopped = 1;
        eng.running = 0;
        eng.quiet = 1;
        eng.hush = 1;
        app_say("SILENCE", "");
    }
    if (down >> B_REC & 1u)
        tap_tempo(now);
    if (down >> B_SAVE & 1u) {           /* where the sound goes: open the list, then choose; with HOME held, forget */
        filter_close();
        if (!bt.page)
            bt_open(now);
        else {
            const int home = btn >> B_HOME & 1u;
            ui.home_used |= (uint8_t)home;
            bt_choose(now, home);
        }
    }
    if (down >> B_GLO & 1u) {
        ui.glow ^= 1u;
        changed();
        app_say("KEYS SHOW", ui.glow ? "SCALE" : "NOTES");
    }
    if (down & (1u << B_OCTDN | 1u << B_OCTUP)) {
        int32_t was = ui.octave;
        if ((btn >> B_OCTDN & 1u) && (btn >> B_OCTUP & 1u))
            ui.octave = 0;               /* both: where it starts */
        else
            ui.octave = (int8_t)clamp(was + (down >> B_OCTUP & 1u ? 1 : -1), -3, 3);
        if (ui.octave != was)
            changed();
    }
}
static uint32_t page(uint32_t k)         /* what soft knob k turns */
{
    static const uint8_t F[2][4] = {{Q_FTYPE, P_FILTER, P_RESO, F_KNOBS}, {F2_TYPE, F2_CUT, F2_RESO, F2_JOIN}};
    const uint32_t p = ui.group * 4u + k;
    if (ui.group == G_FILTER)
        return F[ui.edit][k];
    if (p == P_FILTER)                   /* the cutoff has a large knob: SWEEP comes forward, and leaves its place on the second page empty */
        return ui.edit ? Q_BLANK2 : Q_SWEEP;
    return p + (ui.edit ? 16u : 0u);
}
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    touch_poll();
    keys = touch_keys();
    buttons(btn);
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit)) {
            key_down(k);
        } else if (ui.mute & bit) {
            if (!(keys & bit))
                ui.mute &= ~bit;
        } else if (!(keys & bit) && (ui.keys & bit)) {
            key_post(ui.note[k], 0);
        }
    }
    ui.btn = btn;
    for (k = 0; k < 2u; k++)             /* the filter, whichever group is up: SELECT the resonance, Cutoff (printed ALGORITHM) the cutoff */
        if ((e = plat_enc(k ? EN_ALGO : EN_SELECT)) != 0 && !k && bt.page) {   /* the list is up: SELECT goes along it */
            bt.sel = (uint8_t)clamp((int32_t)bt.sel + (e > 0 ? 1 : -1), 0, (int32_t)bt_rows() - 1);
            bt.page_t = plat_ms();
            ui.redraw = 1;
        } else if (e) {                  /* the filter KNOBS gives them */
            const uint32_t two = knobs_at(), p = two ? (k ? F2_CUT : F2_RESO) : k ? P_FILTER : P_RESO;
            char t[20] = "";
            knob_turn(p, e);
            cat(t, KNOB[p]);
            cat(t, " ");
            num(t, eng.p[p]);
            app_say(!eng.p[F2_TYPE] ? "" : two ? "FILTER 2" : "FILTER 1", t);
        }
    for (k = 0; k < 4u; k++)
        if ((e = plat_enc(EN_K1 + (int)k)) != 0 && !bt.page) {   /* (what they turn is not on the screen while the list is) */
            if (PMAX[page(k)])
                knob_turn(page(k), page(k) == Q_FTYPE || page(k) == F2_TYPE || page(k) == F2_JOIN || page(k) == F_KNOBS ? (e > 0 ? 1 : -1) : e);   /* (few to choose from: one a turn) */
            ui.used = 1;                 /* (a group button held: borrowed) */
            ui.touched = (uint8_t)k;
            ui.touch_until = plat_ms() + 900u;
        }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        filter_close();
        const uint32_t n = (uint32_t)((int32_t)eng.patch + e % (int32_t)NPATCH + (int32_t)NPATCH);   /* round and round */
        if (btn >> B_HOME & 1u) {
            ui.home_used = 1;
            scene_to(n);
        } else
            patch_to(n);
    }
    if (keys != ui.keys || btn != ui.drawn_btn)
        ui.redraw = 1;
    ui.drawn_btn = btn;
    ui.keys = keys;
    lights(btn, keys);
}
void app_input_only(void) { input(); }

static void disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t y, x = r;
    for (y = 0; y <= r; y++) {
        while (x > 0 && x * x + y * y > r * r)
            x--;
        cv_rect(cx - x, cy - y, 2 * x + 1, 1, c);
        cv_rect(cx - x, cy + y, 2 * x + 1, 1, c);
    }
}
static uint16_t shade(uint32_t r, uint32_t g, uint32_t b, float a)
{
    a = fm_clampf(a, 0.0f, 1.0f);
    return RGB((uint32_t)((float)r * a), (uint32_t)((float)g * a), (uint32_t)((float)b * a));
}
static void draw_head(void)
{
    char t[24] = "KEYS SET KEY: ";
    const char *say = PATCH[eng.patch].name;
    uint32_t g;
    int32_t x;
    if (plat_ms() < ui.msg_until)
        say = ui.msg;
    else if (bt.page)
        say = "TURN RESONANCE, PRESS OUTPUT";
    else if (ui.tonic) {                 /* HOME is on: said for as long as it is, since the keys make no sound */
        cat(t, KEYNAME[eng.p[P_KEY] % 12u]);
        say = t;
    } else if (ui.curve_until)
        say = "FILTER";
    cv_begin(240, 30, C_BLACK);
    x = cv_text(8, 7, &FONT_B, say, C_WHITE);
    for (g = 0; g < NGROUP && x < 156; g++)   /* the groups in the order of their buttons, the one under the knobs lit */
        cv_rect(158 + (int32_t)(GROUP_BTN[g] - B_FX) * 16, 12, 12, 6, g == ui.group && !ui.curve_until ? group_rgb(g) : C_LINE);
    cv_blit(0, 0);
}
#define MAP_TOP (41 + (int32_t)NKEYS - 1 + 36)   /* G7: the highest key, three octaves up. The map ends there */
static int32_t across(float note) { return clamp(10 + (int32_t)((note - 24.0f) * 218.0f / (float)(MAP_TOP - 24)), 10, 228); }   /* from C1 */
/* A row for each voice, the generator's four over the keys' two. Across is pitch, low to high, with a line at every
 * octave of the root. The dot is as big and bright as the note is loud: blue from the generator, white from a key.
 * The amber ring and its line are the filter's resonance, so they flicker with the whistle. */
static void draw_voices(void)
{
    uint32_t i;
    int32_t x, n;
    char t[12] = "";
    cv_begin(240, 108, C_BLACK);
    for (n = 12 + eng.p[P_KEY] % 12; n <= MAP_TOP; n += 12)
        if (n >= 24) {
            char o[4] = "";
            cv_rect(across((float)n), 16, 1, 82, C_LINE);
            num(o, (uint32_t)n / 12u - 1u);
            cv_text(across((float)n) - 2, 97, &FONT_T, o, C_GRAY);
        }
    x = cv_text(8, 0, &FONT_XS, SEQ[eng.p[P_PATTERN]], eng.running ? C_WHITE : C_GRAY);   /* what the generator plays */
    num(t, eng.bpm);
    cat(t, " BPM");
    cv_text(x + 10, 0, &FONT_XS, t, C_GRAY);
    if (bt.out)                          /* where the sound goes, when not to the speaker; gray while it is not there */
        cv_text(182, 0, &FONT_XS, bt.out == OUT_USB ? "USB" : "BT", out_there() ? RGB(110, 170, 255) : C_GRAY);
    if (ui.octave) {                     /* the keys' octave */
        t[0] = ui.octave < 0 ? '-' : '+';
        t[1] = 0;
        num(t, (uint32_t)(ui.octave < 0 ? -ui.octave : ui.octave));
        cv_text(214, 0, &FONT_XS, t, C_WHITE);
    }
    for (i = 0; i < NV; i++) {
        const voice_t *v = &eng.vc[i];
        float a = v->env * (v->key ? 1.0f : eng.run), w = fm_clampf((v->reso - 0.45f) * 2.2f, 0.0f, 1.0f);
        int32_t y = 25 + (int32_t)i * 13;
        if (a < 0.02f || (i >= NG && !v->key))
            continue;
        x = across(v->note);
        if (w > 0.02f) {
            int32_t len = (int32_t)(w * 60.0f);
            cv_rect(x - len, y, 2 * len + 1, 1, shade(255, 236, 200, a * w));
            disc(x, y, 3 + (int32_t)(w * 8.0f), shade(120, 70, 34, a * w));
        }
        disc(x, y, 1 + (int32_t)(a * 5.0f), v->key ? shade(255, 255, 255, 0.25f + 0.75f * a) : shade(110, 215, 235, 0.25f + 0.75f * a));
    }
    cv_blit(0, 32);
}
/* the filter as FILTER and RESONANCE set it: how much of each frequency it lets through, 30 Hz to 16 kHz and +38 to -41
 * dB, a pixel each: room for a peak just short of howling */
#define CURVE_N 112u
static float curve_t[CURVE_N];           /* tan(pi f / SR) for each column */
static uint32_t curve_col(float g)       /* the column nearest a cutoff */
{
    uint32_t i = 0;
    while (i + 1u < CURVE_N && curve_t[i + 1u] <= g)
        i++;
    return i + 1u < CURVE_N && curve_t[i + 1u] - g < g - curve_t[i] ? i + 1u : i;
}
/* w: the frequency over the cutoff. |a (t0 (1 + jw)^4 + t1 (1 + jw)^3 + .. + t4) / ((1 + jw)^4 + k)|: voice_run's ladder and taps */
static int32_t curve_y(const float *tap, float w, float k)
{
    const float a = 0.55f + 0.18f * k;
    float nr = tap[0], ni = 0.0f, dr = 1.0f, di = 0.0f, t;
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        t = nr - ni * w + tap[i + 1u];
        ni += nr * w;
        nr = t;
        t = dr - di * w;
        di += dr * w;
        dr = t;
    }
    dr += fm_minf(k, 3.98f);             /* (past 4 it howls by itself: as high as it goes) */
    t = 3.0103f * fm_log2f(a * a * fm_maxf(nr * nr + ni * ni, 1e-12f) / fm_maxf(dr * dr + di * di, 1e-9f));
    return clamp(16 + (int32_t)(38.0f - t), 16, 95);
}
static void curve_line(uint32_t two, uint16_t c)   /* one filter's response */
{
    const float *tap = FTAP[(two ? eng.p[F2_TYPE] - 1u : eng.p[Q_FTYPE]) % NFTYPE];
    float g, k;
    uint32_t i, at;
    int32_t x, y, was = 0;
    filter_set(two, &g, &k);
    at = curve_col(g);
    for (i = 0; i < CURVE_N; i++) {
        x = 8 + 2 * (int32_t)i;
        y = curve_y(tap, i == at ? 1.0f : curve_t[i] / g, k);   /* (the peak itself: it can be narrower than a column) */
        if (i && (y < 95 || was < 95))   /* (nothing along the bottom, where it lets nothing through) */
            cv_line(x - 2, was, x, y, c), cv_line(x - 2, was + 1, x, y + 1, c), cv_line(x - 1, was, x + 1, y, c);   /* (as thick where it is steep) */
        was = y;
    }
}
/* the page's filter in the Filter group, elsewhere the one the large knobs turn; the other in gray behind it */
static uint32_t curve_of(void) { return ui.group == G_FILTER ? ui.edit : knobs_at(); }
static void draw_curve(void)
{
    static const struct { uint16_t hz; char say[4]; } MARK[3] = {{100, "100"}, {1000, "1K"}, {10000, "10K"}};
    const uint32_t two = curve_of(), on = eng.p[F2_TYPE];
    float g, k;
    uint32_t i;
    int32_t x;
    char t[12] = "";
    if (curve_t[0] <= 0.0f)
        for (i = 0; i < CURVE_N; i++)
            curve_t[i] = fm_tanf(3.14159265f * 30.0f * fm_exp2f(9.0589f * (float)i / (float)(CURVE_N - 1u)) / SR);
    cv_begin(240, 108, C_BLACK);
    for (i = 0; i < 3u; i++) {
        x = 8 + 2 * (int32_t)curve_col(fm_tanf(3.14159265f * (float)MARK[i].hz / SR));
        cv_rect(x, 16, 1, 79, C_LINE);
        cv_text(x - 4, 97, &FONT_T, MARK[i].say, C_GRAY);
    }
    if (two || on)
        curve_line(!two, C_GRAY);
    if (!two || on)
        curve_line(two, group_rgb(G_FILTER));
    x = cv_text(8, 0, &FONT_XS, two ? "FILTER 2" : "FILTER 1", group_rgb(G_FILTER));
    if (two && !on) {
        cv_text(x + 8, 0, &FONT_XS, "OFF: TURN KNOB 1", C_GRAY);
    } else {
        x = cv_text(x + 8, 0, &FONT_XS, FTYPE[(two ? on - 1u : eng.p[Q_FTYPE]) % NFTYPE], C_GRAY);
        filter_set(two, &g, &k);
        num(t, (uint32_t)(30.0f * fm_exp2f(9.0589f * (float)curve_col(g) / (float)(CURVE_N - 1u)) / 10.0f + 0.5f) * 10u);
        cat(t, " HZ");
        cv_text(x + 8, 0, &FONT_XS, t, C_WHITE);
    }
    cv_blit(0, 32);
}
/* the open notes, low to high, lit while a voice is on one; the veiled ones stay as gray specks */
static void draw_scale(uint16_t c)
{
    scale_t full, open, *sc = &open;
    uint32_t i, v, n, top = 0;
    scale_make(eng.p[P_MODE], eng.p[P_VEIL], &open);
    scale_make(eng.p[P_MODE], 0, &full);
    n = scale_open(&open, eng.p[P_SIZE]);
    for (i = 0; i < n; i++)
        top = open.s[i] > top ? open.s[i] : top;
    for (i = 7; i < top; i++)
        if ((full.set & ~open.set) >> i % 12u & 1u)
            disc(12 + (int32_t)i * 6, 88, 1, C_GRAY);
    for (i = 0; i < n; i++) {
        int on = 0;
        for (v = 0; v < NV; v++)
            on |= heard(v) && (int32_t)(eng.vc[v].to + 0.5f) == note_fold(mood_base() + sc->s[i]);
        disc(12 + sc->s[i] * 6, 88, on ? 4 : 2, on ? C_WHITE : c);
    }
}
/* under the filter's curve, over another group: the two large knobs, and the notes. Nothing of the group's own knobs */
static void draw_filter(void)
{
    const uint32_t two = knobs_at(), p[2] = {two ? F2_CUT : P_FILTER, two ? F2_RESO : P_RESO};
    const uint16_t c = group_rgb(G_FILTER);
    uint32_t i;
    char t[8];
    cv_begin(240, 96, C_BLACK);
    for (i = 0; i < 2u; i++) {
        const int32_t x = 8 + (int32_t)i * 116;
        cv_text(x, 28, &FONT_XS, KNOB[p[i]], C_GRAY);
        cv_rect(x, 48, 108, 7, C_LINE);
        cv_rect(x, 48, 108 * eng.p[p[i]] / 100, 7, c);
        value_text(p[i], t);
        cv_text(x, 62, &FONT_S, t, c);
    }
    draw_scale(group_rgb(G_MOOD));
    cv_blit(0, 142);
}
static void draw_knobs(void)
{
    uint32_t k, now = plat_ms();
    uint16_t c = group_rgb(ui.group);
    char t[16];
    cv_begin(240, 96, C_BLACK);
    {
        int32_t x = cv_text(8, 4, &FONT_XS, GROUP[ui.group], c);
        if (ui.edit)
            x = cv_text(x + 4, 4, &FONT_XS, "PAGE 2", C_WHITE);
        if (ui.group == G_MOOD) {   /* the scale by its whole name */
            char name[32];
            mood_title(name);
            cv_text(x + (ui.edit ? 7 : 12), 2, &FONT_B, name, C_WHITE);   /* ("C# Lydian Augmented 22" just fits) */
        }
    }
    for (k = 0; k < 4u; k++) {
        uint32_t p = page(k);
        static const uint8_t FX[4] = {8, 64, 118, 184};   /* (room for RESONANCE) */
        const int32_t x = ui.group == G_FILTER ? FX[k] : 8 + (int32_t)k * 58, w = ui.group == G_FILTER ? 48 : 50;
        int lit = now < ui.touch_until && ui.touched == k;
        if (!PMAX[p])
            continue;                    /* nothing on this one */
        cv_text(x, 28, &FONT_XS, knob_name(p), idle(p) ? C_LINE : lit ? C_WHITE : C_GRAY);
        cv_rect(x, 48, w, 7, C_LINE);
        if (p == P_VEIL) {
            uint8_t list[NVEIL];
            uint32_t n = veil_list(eng.p[P_MODE], eng.p[P_SIZE], list);
            uint32_t at = veil_place(list, n, veil_on(eng.p[P_MODE], eng.p[p]));
            cv_rect(x, 48, n > 1u ? w * (int32_t)at / (int32_t)(n - 1u) : 0, 7, lit ? C_WHITE : c);
        } else if (p == Q_TIME) {
            uint8_t list[NTIME];
            const uint32_t n = time_list(list);
            cv_rect(x, 48, w * (int32_t)time_place(list, n) / (int32_t)(n - 1u), 7, lit ? C_WHITE : c);
        } else if (!idle(p))
            cv_rect(x, 48, w * eng.p[p] / PMAX[p], 7, lit ? C_WHITE : c);
        value_text(p, t);
        cv_text(x, 62, p == P_MODE || p == P_PATTERN || (p >= Q_TIME && p <= Q_VERB) || p == Q_FTYPE || p == F2_TYPE || p >= F2_JOIN ? &FONT_XS : &FONT_S, t, idle(p) ? C_LINE : lit ? C_WHITE : c);
    }
    if (ui.group == G_MOOD || ui.group == G_FILTER)
        draw_scale(group_rgb(G_MOOD));
    cv_blit(0, 142);
}
void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = 1;
}
void app_frame(void)
{
    uint32_t now = plat_ms();
    input();
    bt_tick(now);
    keep(now);
    plat_usb_play_gain(bt_silent() ? 0 : 4096);   /* (a computer's sound neither) */
#ifndef PLAT_HOST
    {                                    /* short of time: fewer voices at once, and back when it eases */
        static uint32_t at;
        if (now - at >= 200u) {
            uint32_t load = plat_cpu_pct();
            at = now;
            if (load > 88u && eng.cap > NG)
                eng.cap--;
            else if (load < 60u && eng.cap < NV)
                eng.cap++;
        }
    }
#endif
    if (ui.curve_until && now >= ui.curve_until)
        filter_close();
    ann_tick(now);
    if ((ui.msg_until && now >= ui.msg_until) || (ui.touch_until && now >= ui.touch_until)) {
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        if (now >= ui.touch_until)
            ui.touch_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw_head();
        if (bt.page)
            bt_draw();
        else if (ui.curve_until)
            draw_filter();
        else
            draw_knobs();
    }
    if (now - ui.drawn >= 66u) {         /* the lights, 15 times a second */
        ui.drawn = now;
        if (ui.curve_until && !bt.page)
            draw_filter();               /* (its notes) */
        else if ((ui.group == G_MOOD || ui.group == G_FILTER) && !bt.page)
            draw_knobs();
        if (curve_up())
            draw_curve();
        else
            draw_voices();
    }
}

/* ------------------------------------------------------------- tests --- */
/* what the tests ask, by name: 1 and its value, 0 no such thing. The simulator's "expect", and over USB below */
static int app_ask(const char *what, int *got);
static int app_tail(const char *what, const char *head)   /* "p12" after "p": 12; -1 when it is not that */
{
    int n = 0;
    while (*head)
        if (*what++ != *head++)
            return -1;
    if (!*what)
        return -1;
    for (; *what; what++) {
        if (*what < '0' || *what > '9' || n > 999)
            return -1;
        n = n * 10 + (*what - '0');
    }
    return n;
}
static void app_defaults(void)           /* as an FM-1 with nothing saved starts; the save itself stays */
{
    eng.running = 0;
    eng.quiet = 1;
    eng.hush = 1;
    eng.bpm = 60;
    ui.octave = 0;
    ui.glow = 0;
    ui.edit = ui.tonic = 0;
    filter_close();
    ui.ntap = 0;
    ui.group = 0;
    ui.hold = 0;
    bt_close();
    bt_speaker(OUT_SPEAKER);
    eng_scene(0);
    eng.p[F_KNOBS] = 0;
    dirty = 0;
    ui.redraw = 1;
}
/* over USB (tools/hw_test.py): F0 7D 41 4D op .. F7. 1 name: asks, the answer 2 "name=value" ("?": no such thing);
 * 3: the defaults, answered 3; 4: restart. It reads and starts over; it never saves */
int app_sysex(const uint8_t *p, uint32_t n)
{
    uint8_t out[40] = {0xF0, 0x7D, 0x41, 0x4D, 2};
    char name[16], t[12];
    uint32_t i, k = 5, v;
    int got = 0;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x41u || p[2] != 0x4Du)
        return 0;
    if (p[3] == 1u && n > 4u && n - 4u < sizeof name) {
        for (i = 0; i < n - 4u; i++)
            out[k++] = (uint8_t)(name[i] = (char)p[4u + i]);
        name[i] = 0;
        out[k++] = '=';
        if (!app_ask(name, &got))
            out[k++] = '?';
        else {
            if (got < 0)
                out[k++] = '-';
            v = got < 0 ? 0u - (uint32_t)got : (uint32_t)got;
            i = 0;
            do
                t[i++] = (char)('0' + v % 10u);
            while (v /= 10u);
            while (i)
                out[k++] = (uint8_t)t[--i];
        }
    } else if (p[3] == 3u) {
        app_defaults();
        out[4] = 3;
    } else if (p[3] == 4u)
        plat_restart();
    else
        return 1;
    out[k++] = 0xF7;
    plat_sysex_send(out, k);
    return 1;
}
#ifdef PLAT_HOST
int app_expect(const char *what, int *got) { return app_ask(what, got); }
#endif
_Static_assert(NMODE == 23u && NVEIL == 14u && SIZE_MAX_ == 37u, "PMAX[P_MODE] and PMAX[P_VEIL] are one less, PMAX[P_SIZE] the same");
static int app_ask(const char *what, int *got)
{
    int n;
    if (is(what, "group"))
        *got = ui.group;
    else if (is(what, "patch"))
        *got = eng.patch;
    else if (is(what, "running"))
        *got = eng.running;
    else if (is(what, "dirty"))
        *got = dirty;
    else if (is(what, "nchord"))
        *got = eng.nchord;
    else if ((n = app_tail(what, "chord")) >= 0)
        *got = eng.chord[n & 3];
    else if (is(what, "played"))
        *got = mood.nplayed;
    else if (is(what, "seq"))
        *got = eng.p[P_PATTERN];
    else if (is(what, "edit"))
        *got = ui.edit;
    else if (is(what, "tonic"))
        *got = ui.tonic;
    else if (is(what, "bpm"))
        *got = eng.bpm;
    else if (is(what, "place"))          /* the sequence's, among the open notes */
        *got = eng.at;
    else if (is(what, "keyed")) {        /* voices the keys hold */
        uint32_t i;
        for (*got = 0, i = 0; i < NV; i++)
            *got += eng.vc[i].key && eng.vc[i].st == V_ON;
    }
    else if ((n = app_tail(what, "idle")) >= 0 && n < (int)NP)   /* a knob that shows a dash */
        *got = idle((uint32_t)n);
    else if (is(what, "glow"))
        *got = ui.glow;
    else if (is(what, "octave"))
        *got = ui.octave;
    else if (is(what, "moved"))
        *got = eng.moved;
    else if ((n = app_tail(what, "lamp")) >= 0 && n < (int)NB) {   /* a button's light: 0 off, 1 glow, 2 mid, 3 full */
        uint32_t b = 1u << n;
        *got = ui.full & b ? 3 : ui.mid & b ? 2 : ui.low & b ? 1 : 0;
    }
    else if (is(what, "lit"))
        *got = (int)ui.lit;
    else if (is(what, "scale"))     /* the scale's keys, the root's too, but for those lit */
        *got = (int)(ui.dim | ui.root);
    else if (is(what, "bton"))           /* a Bluetooth device is chosen; it streams; the speaker held silent; the list */
        *got = bt.want;
    else if (is(what, "out"))
        *got = bt.out;
    else if (is(what, "btup"))
        *got = bt.up;
    else if (is(what, "silent"))
        *got = bt_silent();
    else if (is(what, "btlist"))
        *got = bt.page ? (int)bt_rows() : 0;
    else if (is(what, "btsel"))
        *got = bt.sel;
    else if (is(what, "root"))
        *got = (int)ui.root;
    else if (is(what, "sounding") || app_tail(what, "has") >= 0) {   /* voices on; on this note */
        uint32_t i;
        n = app_tail(what, "has");
        for (*got = 0, i = 0; i < NV; i++)
            *got += heard(i) && (n < 0 || (int)(eng.vc[i].to + 0.5f) == n);
    }
    else if (is(what, "keysdown"))       /* notes thought to be held */
        for (*got = 0, n = 0; n < 128; n++)
            *got += eng.down[n];
    else if (is(what, "peak"))           /* the loudest lately, in thousandths of full scale */
        *got = eng.peak >= 0.0f && eng.peak < 100.0f ? (int)(eng.peak * 1000.0f) : -1;
    else if (is(what, "cpu"))            /* % of the time there is */
        *got = (int)plat_cpu_pct();
    else if (is(what, "curve"))          /* the filter's curve is on the screen */
        *got = curve_up();
    else if (is(what, "filter"))         /* the filter on the screen, or under the large knobs: 1, 2 */
        *got = (int)curve_of() + 1;
    else if (is(what, "cutoff2"))
        *got = (int)(cutoff2() + 0.5f);
    else if (is(what, "ring2"))
        *got = (int)(reso2() * 100.0f + 0.5f);
    else if (is(what, "two"))            /* the second filter runs */
        *got = eng.f2.on;
    else if (is(what, "cutoff")) {       /* Hz, as the knobs set it */
        float g, k;
        filter_rest(&g, &k);
        *got = (int)(g * SR / 3.14159265f);   /* (tan is near enough straight below 4 kHz) */
    }
    else if (is(what, "ring")) {         /* the filter's k in hundredths, as the knobs set it: from 400 it howls */
        float g, k;
        filter_rest(&g, &k);
        *got = (int)(k * 100.0f + 0.5f);
    }
    else if (is(what, "cores"))          /* 2: the second core takes part; else 1 */
        *got = plat_cpu2_on() ? 2 : 1;
    else if (is(what, "corewhy"))        /* why it does not (docs/SECOND-CORE.md: plat_cpu2_gave_up), 0 it does */
        *got = plat_cpu2_gave_up();
    else if (is(what, "xruns"))          /* blocks that came late since the start */
        *got = (int)plat_xruns();
    else if ((n = app_tail(what, "p")) >= 0 && n < (int)NP)
        *got = eng.p[n];
    else
        return 0;
    return 1;
}
