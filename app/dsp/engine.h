/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: the sound engine. Six voices, four of them the generator's, each a pair of wavescan oscillator stacks (left and right)
 * into a pair of resonant ladder filters; a random LFO on the resonance makes the whistles. Then a second filter, one for all voices, when it is wanted, an echo and a
 * modulated reverb, both of which keep left and right apart as Binaural is turned up, so the beat survives in the
 * tails. A slow generator starts, holds and moves the notes.
 *
 * Float only, no libm (fastmath.h). Included once by app.c. The audio interrupt runs eng_render; the UI writes
 * eng.p[] (single bytes) and posts a patch's chord through eng_chord. */
#pragma once
#include "fastmath.h"

#ifdef PLAT_HOST
#define ENG_POOL
#else
#define ENG_POOL __attribute__((section(".pool")))
#endif

#define SR 44100.0f
#define NV 6u                            /* voices */
#define NG 4u                            /* the first four are the generator's; the keys take the others first */
#define NSTACK 3u                        /* detuned copies a side */
#define CTL 32u                          /* samples between control updates */
#define CTL_DT ((float)CTL / SR)

/* the sixteen soft knobs, four groups of four */
enum { P_WHISTLE, P_SCAN, P_BREATH, P_FILTER,          /* A: the patch */
       P_BINAURAL, P_ECHO, P_SPACE, P_EXCITE,        /* B: the space */
       P_PATTERN, P_ACTIVITY, P_LEAP, P_HISTORY,        /* C: the generator */
       P_KEY, P_MODE, P_VEIL, P_SIZE,                /* D: the mood (mood.h) */
       /* the same groups' second pages. A's third is the patch's own: SPREAD, METAL, FADES or BREATHS */
       Q_FLICKER, Q_MORPH, Q_THIRD, Q_SWEEP,
       Q_TIME, Q_ECHO, Q_VERB, Q_MOD,
       Q_STEP, Q_CHANCE, Q_LOOSE, Q_BASS,
       Q_OCT, Q_PACE, Q_BLANK2, Q_BLANK3,
       P_RESO, Q_FTYPE,                              /* the first filter's resonance and kind; P_FILTER is its cutoff */
       F2_TYPE, F2_CUT, F2_RESO, F2_JOIN,            /* the second filter: off or its kind, cutoff, resonance, after the first or beside it */
       F_KNOBS, NP };                                /* which filter the large knobs turn; no sound of its own */
/* PATTERN: what the generator plays (player.h) */
enum { SQ_DRONE, SQ_UP, SQ_DOWN, SQ_UPDOWN, SQ_UPDOWN2, SQ_WALK, SQ_DRIFT, SQ_RANDOM, SQ_PENDULUM, SQ_CASCADE, SQ_TIDES,
       SQ_CHIMES, SQ_BELLS, NSEQ };
#define NSTEP 8u
#define NTIME 9u
#define NECHO 3u
#define NVERB 6u
/* the filters: each a mix of the ladder's input and its four stages' outputs, one feedback for all */
#define NFTYPE 6u
static const char *const FTYPE[NFTYPE] = {"LP 24", "LP 12", "BP 24", "BP 12", "HP 24", "HP 12"};
static const float FTAP[NFTYPE][5] = {{0, 0, 0, 0, 1}, {0, 0, 1, 0, 0}, {0, 0, 4, -8, 4}, {0, 2, -2, 0, 0}, {1, -4, 6, -4, 1}, {1, -2, 1, 0, 0}};
static const uint8_t PMAX[NP] = {100, 100, 100, 100, 100, 100, 100, 100, NSEQ - 1, 100, 100, 100, 11, 22, 13, 37,
                                 100, 100, 100, 100, NTIME - 1, NECHO - 1, NVERB - 1, 100, NSTEP - 1, 100, 100, 100, 8, 100, 0, 0, 100, NFTYPE - 1, NFTYPE, 100, 100, 1, 1};
static const uint8_t PDEF[NP - 16] = {50, 50, 50, 50, 0, 0, 0, 50, 4, 100, 0, 50, 2, 50, 0, 0, 50, 0, 0, 50, 0, 0, 0};   /* 50: the patch's own amount */

#define NLOOP 8u                         /* the notes HISTORY remembers */
#define LP_NONE (-1)                     /* a step not there yet; a rest; else its place | (octave + 1) << 8 */
#define LP_REST (-2)
#define NKQ 32u                          /* key presses waiting for the audio interrupt */

/* ------------------------------------------------------------ patches --- */
enum { W_TRI, W_SAW, W_SQUARE, W_PULSE25, W_PULSE12, W_VOX, W_SINE, W_HARM1, W_HARM2, NWAVE };
typedef struct {
    const char *name;
    uint8_t p[16];                       /* the first four: the patch's. The rest are its scene (eng_scene): the SPACE, GENERATOR and MOOD it was built with */
    uint8_t nscan, scan[4];              /* the waves WaveScan moves through */
    float scan0;                         /* the scan's start, 0..1 */
    float osc2_semi;                     /* the second oscillator's interval */
    float stack_c;                       /* the stack's spread, cents */
    float cutoff, keytrack;              /* Hz at C4; octaves an octave */
    float reso, whis, whis_hz;           /* resonance, the random LFO's depth on it (0..1 of the dial), its rate */
    float env_depth;                     /* a slow loop on the cutoff, octaves (Env 3 on BurnChrome8 2) */
    float attack, release;               /* s */
    uint8_t time;                        /* the scene's echo TIME */
    uint8_t own[4];                      /* the scene's own chord, until MODE, VEIL or SIZE is turned (0: no more notes) */
    float gain;
    float loop_s;                        /* the cutoff loop's period (26 s: BurnChrome8 2's Env 3) */
    float semi;                          /* the oscillators' interval from the note */
    float fm, fm_ratio, fm_rise;         /* FM by a ring modulator: depth in cycles, its second sine's ratio, s to swell */
    float scan_s;                        /* the wave scan's own loop (0: none) */
    float sub_semi;                      /* the third oscillator, a sine */
    float lvl[3], fade[3], fade_hz[3];   /* the oscillators' levels, and random LFOs on each */
    uint8_t single;                      /* one oscillator a side, not a stack of three: cheaper too */
    float heart;                         /* a heartbeat's level; the first knob then sets it */
    float wander;                        /* how far its sound drifts, 0..1 */
    float touch;                         /* s: the attack of the keys, where the patch's own would lag the hand */
    /* the rest: 0 is none, or as it is without */
    float oe[3][3];                      /* the oscillators' own envelopes: attack and decay in s, the level it settles at */
    float penv, penv_s;                  /* the cutoff's start over (under 0: below) its place, octaves; s to get there */
    float fm_fall;                       /* s: the FM dies away after a note's start */
    float trem, trem_hz, vib, vib_hz;    /* slow waves on the level (0..1) and the pitch (cents) */
    float tide, surf;                    /* how far the cutoff's loop moves the level, and the noise */
    uint8_t together;                    /* one loop for all voices, as a breath */
    uint8_t sub_w;                       /* the third oscillator's wave (0: a sine) */
    uint8_t ftype;                       /* the kind of filter */
    uint8_t verb, step, chance, oct;     /* the scene's REVERB, STEP + 1, CHANCE, OCTAVE */
} patch_t;
#include "patches.h"

/* -------------------------------------------------------------- tools --- */
static uint32_t rng_s = 0x1D2C3B4Au;
static inline uint32_t dice(void) { rng_s ^= rng_s << 13; rng_s ^= rng_s >> 17; rng_s ^= rng_s << 5; return rng_s; }
static inline float rnd01(void) { return (float)(dice() >> 8) * (1.0f / 16777216.0f); }
static inline float rnd11(void) { return 2.0f * rnd01() - 1.0f; }
static inline float hiss(uint32_t *s)     /* noise from a stream of its own: the voices run on both cores at once */
{
    *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5;
    return (float)(*s >> 8) * (2.0f / 16777216.0f) - 1.0f;
}
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float soft(float x)        /* tanh, near enough, bounded at 1 */
{
    x = fm_clampf(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

/* a random LFO: new targets at uneven times, reached over part of the step */
typedef struct { float v, to, left, slew; } rlfo_t;
static inline void rlfo_tick(rlfo_t *l, float hz, float glide)
{
    l->left -= CTL_DT * hz;
    if (l->left <= 0.0f) {
        l->to = rnd11();
        l->left = 0.5f + rnd01();        /* 0.5 .. 1.5 of a period: no pulse to follow */
    }
    l->slew = fm_minf(1.0f, CTL_DT * hz * 3.0f / glide);
    l->v += (l->to - l->v) * l->slew;
}

/* ------------------------------------------------------------- tables --- */
#define TBL 256u
#define NMIP 7u                          /* an octave each: 100 harmonics down to 1 */
static int16_t wt[NWAVE][NMIP][TBL + 1u] ENG_POOL;
static float wave_harm(uint32_t w, uint32_t h, float *cosine)   /* harmonic h's sine part, and its cosine part */
{
    float f = (float)h, a;
    *cosine = 0.0f;
    switch (w) {
    case W_TRI: return h & 1u ? (h & 2u ? -1.0f : 1.0f) / (f * f) : 0.0f;
    case W_SAW: return 0.6f / f;
    case W_SQUARE: return h & 1u ? 0.8f / f : 0.0f;
    case W_PULSE25: *cosine = 0.9f * fm_sinf(3.14159265f * f * 0.25f) / f; return 0.0f;
    case W_PULSE12: *cosine = 1.1f * fm_sinf(3.14159265f * f * 0.125f) / f; return 0.0f;
    case W_SINE: return h == 1u ? 1.0f : 0.0f;
    case W_HARM1: return h == 1u ? 0.7f : h == 2u ? 0.35f : h == 3u ? 0.45f : h == 5u ? 0.2f : 0.0f;   /* low harmonics stand out ... */
    case W_HARM2: return h == 1u ? 0.5f : h == 5u ? 0.35f : h == 6u ? 0.4f : h == 7u ? 0.35f : h == 9u ? 0.2f : 0.0f;   /* ... then higher */
    default:                             /* VOX: a voice-like spectrum, three humps over a soft slope */
        a = 0.5f / f;
        a += 0.45f * fm_expf(-0.18f * (f - 5.0f) * (f - 5.0f));
        a += 0.25f * fm_expf(-0.10f * (f - 11.0f) * (f - 11.0f));
        a += 0.10f * fm_expf(-0.05f * (f - 24.0f) * (f - 24.0f));
        return h % 3u == 2u ? -a * 0.6f : a * 0.6f;
    }
}
static void tables_init(void)
{
    static float sn[TBL];
    uint32_t w, m, h, i;
    for (i = 0; i < TBL; i++)
        sn[i] = fm_sinf(6.2831853f * (float)i / (float)TBL);
    for (w = 0; w < NWAVE; w++)
        for (m = 0; m < NMIP; m++) {
            static float acc[TBL];
            uint32_t top = 100u >> m;
            for (i = 0; i < TBL; i++)
                acc[i] = 0.0f;
            for (h = 1; h <= top; h++) {
                float c, s = wave_harm(w, h, &c);
                if (s == 0.0f && c == 0.0f)
                    continue;
                for (i = 0; i < TBL; i++)
                    acc[i] += s * sn[(h * i) % TBL] + c * sn[(h * i + TBL / 4u) % TBL];
            }
            for (i = 0; i < TBL; i++)
                wt[w][m][i] = (int16_t)(fm_clampf(acc[i], -1.9f, 1.9f) * 16000.0f);
            wt[w][m][TBL] = wt[w][m][0];
        }
}
static inline float tread(const int16_t *t, uint32_t ph)
{
    uint32_t i = ph >> 24;
    float f = (float)(ph & 0xFFFFFFu) * (1.0f / 16777216.0f);
    return ((float)t[i] + ((float)t[i + 1u] - (float)t[i]) * f) * (1.0f / 16000.0f);
}

/* ------------------------------------------------------------- voices --- */
enum { V_REST, V_ON, V_OFF };
typedef struct {
    uint32_t ph[2][NSTACK], inc[2][NSTACK];   /* [left, right] */
    const int16_t *wa[2], *wb[2];
    float xf, dxf;                       /* the crossfade between the scan's two waves */
    float s[2][4], g, dg, k, dk;         /* the ladders; the cutoff's gain and the resonance, ramped */
    float amp, damp, env, noise, dnoise;
    float note, to;                      /* MIDI note, sliding */
    float left;                          /* s until the next step of its life */
    float vel, vel_to;                   /* how hard the key was struck, 0.45 .. 1 (1: not a key) */
    float att;                           /* s: a sequence's note's attack */
    uint32_t born;                       /* its turn among the notes started */
    uint8_t key;                         /* a key's, until it has faded */
    rlfo_t whis, scan, pitch, breath, cut, fade[3];
    uint32_t mph[2], minc[2], sph[2], sinc[2];    /* the FM's second sine; the third oscillator */
    float lev[3], dlev[3], fm, dfm, rise;
    float scanp;                         /* the scan loop's phase */
    float loop;                          /* the cutoff loop's phase */
    float age, again;                    /* s since the note was struck; when a drone strikes it again */
    float trem, vib;                     /* the slow waves' phases */
    const int16_t *ws;                   /* the third oscillator's wave */
    float reso;                          /* 0..1, for the screen */
    uint8_t st, idx;
    uint32_t rng;                        /* its noise */
    int16_t next;                        /* a note waiting for the fade, -1 none */
} voice_t;

static struct {
    volatile uint8_t p[NP];              /* the knobs, 0..PMAX */
    float v[NP];                         /* the same, 0..1, gliding */
    volatile uint8_t patch, running;
    volatile uint8_t prs[128];           /* pressure by note, for the whistles' rate */
    volatile uint8_t post[4], npost, posted;   /* a chord from a patch or the settings */
    volatile uint8_t quiet, bpm, tap;    /* let every key go; the tempo; REC was tapped */
    volatile uint8_t cap;                /* how many voices may sound: fewer when the processor is short of time */
    volatile uint16_t kq[NKQ];           /* the panel's keys: note | velocity << 8 */
    volatile uint8_t kw, kr;
    uint8_t now, was, rooted, down[128]; /* the sequence at work; PLAY and BASS as they were; the keys held, by note */
    int16_t at;                          /* the sequence's place among the open notes, -1 before the first */
    int8_t dir;
    int16_t loop[NLOOP], hold[NLOOP];    /* HISTORY: the last steps of a sequence (LP_*), the last notes of the drone */
    uint8_t loop_at, hold_at, slot;
    struct { uint32_t steps; uint8_t k, left, on, due, bells, row[6]; } pat;    /* a pattern's own state */
    int16_t cue;                         /* the step under way */
    float wan;                           /* the patch's drift, gliding */
    float pos, wait;                     /* beats, 0 .. 48; s until a late note */
    int32_t last_beat, last_step;
    uint32_t clock, rested;              /* (rested: steps since the last note, for the tests) */
    volatile uint8_t moved, beats, hush; /* the sequence's notes so far, the beats, for the lights; silence everything, tails too */
    uint32_t wiped;
    float out;                           /* the way out: down for a hush */
    uint8_t chord[4], nchord;
    voice_t vc[NV];
    float heart, heart_left, hph;        /* the heartbeat: its envelope, s to the next, its phase */
    float gain;                          /* the patch's, gliding */
    float run, split, beat;              /* the fade of PLAY; 0..1 left/right separation; Hz */
    float peak;
    float rest;                          /* reso_rest, once for all voices */
    float ftap[5];                       /* FTAP, gliding from one filter to the next */
    struct {                             /* the second filter, one for the sum of the voices: nothing moves it but the knobs */
        uint8_t on;
        float tap[5], g[2], k[2];        /* the cutoff's gain and the feedback, at the block's start and its end */
        float one[2], two[2], after[2];  /* how much of each filter is heard; how much of the first goes into the second */
        float s[2][4], lev[2];           /* its own state, left and right; how loud the voices are together */
    } f2;
} eng;

/* the filter's feedback for a resonance of 0..1: a strong ring by 0.6, whistling on its own from about 0.8 */
static inline float reso_k(float r) { return 4.4f * fm_powf(fm_clampf(r, 0.000001f, 1.0f), 0.42f); }

#include "mood.h"
#include "player.h"

static int clashes(uint32_t me, int32_t n)   /* another of the generator's voices is on it, or right beside it */
{
    uint32_t i;
    if (me && !root_moves() && n == eng.chord[0])
        return 1;                        /* the root is the lowest voice's, even while a key has borrowed it */
    for (i = 0; i < NG; i++)
        if (i != me && eng.vc[i].st == V_ON && !eng.vc[i].key && fm_fabsf(eng.vc[i].to - (float)n) < 1.5f)
            return 1;
    return 0;
}
static float pick_note(uint32_t me)      /* the drone's next note: the chord's, or with LEAP any open note; HISTORY brings the last ones back */
{
    const scale_t *sc = &mood.sc;
    uint32_t t, open = scale_open(sc, mood.size);
    const int again = eng.p[P_HISTORY] && rnd01() < eng.v[P_HISTORY] + 0.004f;
    int32_t n = eng.chord[0];
    for (t = 0; again && t < NLOOP; t++) {
        n = eng.hold[eng.hold_at];
        if (n < 0)
            break;                       /* (not eight of them yet) */
        eng.hold_at = (uint8_t)((eng.hold_at + 1u) % NLOOP);
        if (!clashes(me, n))
            return (float)n;
    }
    for (t = 0; t < 8u; t++) {
        n = eng.chord[dice() % eng.nchord];
        if (rnd01() < reach() * 1.2f)
            n = note_fold(mood_base() + sc->s[1u + dice() % (open - 1u)]);
        if (!clashes(me, n))
            break;
    }
    if (!again || eng.hold[eng.hold_at] < 0) {
        eng.hold[eng.hold_at] = (int16_t)n;
        eng.hold_at = (uint8_t)((eng.hold_at + 1u) % NLOOP);
    }
    return (float)n;
}
static void voice_start(voice_t *v, float note)
{
    v->to = note;
    if (v->env < 0.01f)
        v->note = note;                  /* a silent voice does not slide in */
    v->st = V_ON;
    v->next = -1;
    v->vel_to = 1.0f;
    v->age = 0.0f;
    v->left = 8.0f + 16.0f * rnd01();
}
static void eng_chord(const uint8_t *n, uint32_t count)
{
    uint32_t i;
    if (!count)
        return;
    eng.posted = 0;                      /* a later note of the same chord replaces the post */
    for (i = 0; i < count && i < 4u; i++)
        eng.post[i] = n[i];
    eng.npost = (uint8_t)i;
    eng.posted = 1;
}
static uint8_t patch_p(uint32_t i)       /* where a knob was when the patch was built */
{
    const patch_t *pt = &PATCH[eng.patch];
    switch (i) {
    case Q_TIME: return pt->time;
    case Q_VERB: return pt->verb;
    case Q_FTYPE: return pt->ftype;
    case Q_STEP: return pt->step ? pt->step - 1u : PDEF[i - 16u];
    case Q_CHANCE: return pt->chance ? pt->chance : PDEF[i - 16u];
    case Q_OCT: return pt->oct ? pt->oct : PDEF[i - 16u];
    default: return i < 16u ? pt->p[i] : PDEF[i - 16u];
    }
}
static int is_sound(uint32_t i) { return i <= P_FILTER || (i >= Q_FLICKER && i <= Q_SWEEP) || (i >= P_RESO && i <= F2_JOIN); }
static void eng_patch(uint32_t n)        /* another sound, and nothing else: SPACE, GENERATOR, MOOD and the notes stay */
{
    uint32_t i;
    eng.patch = (uint8_t)(n % NPATCH);
    for (i = 0; i < NP; i++)
        if (is_sound(i))
            eng.p[i] = patch_p(i);
}
static void eng_scene(uint32_t n)        /* the patch with all it was built with, its chord too */
{
    uint32_t i;
    eng_patch(n);
    for (i = 0; i < NP; i++)
        if (i != F_KNOBS)                /* (the hand's, not the scene's) */
            eng.p[i] = PMAX[i] ? patch_p(i) : 0u;
    for (i = 0; i < 4u && PATCH[eng.patch].own[i]; i++)
        ;
    eng_chord(PATCH[eng.patch].own, i);   /* (its KEY is among its knobs) */
}

enum { T_SPREAD, T_METAL, T_FADES, T_BREATHS };
static inline uint32_t own_third(const patch_t *pt)    /* the third macro of a patch: what it has the most of */
{
    return pt->fm > 0.0f ? T_METAL : pt->heart > 0.0f ? T_BREATHS : pt->fade[0] > 0.0f ? T_FADES : T_SPREAD;
}
/* the ladder's feedback at rest. RESONANCE at 50 leaves the patch's own, and below takes it away with its whistle: at 0
 * there is none, whatever else asks for it. Above, the peak grows by as many dB with every step, whatever the patch
 * began with (its height goes as 1 / (4 - k)), and from 95 to 100 the filter begins to howl by itself */
#define K_HOWL 5.2f                      /* alone it howls from 4; under a drone, which fills the ladder's soft limit, it is heard from about 5 */
#define K_TOP 6.2f                       /* as far as a whistle goes: as loud as the drone and louder */
static float reso_rest(void)
{
    const patch_t *pt = &PATCH[eng.patch];
    const float x = eng.v[P_RESO], u = 2.0f * x - 1.0f;
    const float r = pt->reso + (pt->heart > 0.0f ? 0.0f : (eng.v[P_WHISTLE] - 0.5f) * 0.25f) + eng.v[P_EXCITE] * 0.22f;
    float k, d;
    if (u <= 0.0f)
        return reso_k(r * 2.0f * x);
    k = reso_k(r);
    d = 4.0f - k;
    if (d > 0.05f)
        k = 4.0f - d * fm_powf(0.05f / d, fm_minf(u / 0.9f, 1.0f));
    if (u > 0.9f)
        k += fm_maxf(K_HOWL - k, 0.0f) * (u - 0.9f) * 10.0f;
    return k;
}
/* and with the whistle's swing, w of the resonance's whole range. Downward it is the resonance less that much; upward it
 * pushes the feedback itself past howling, or the drone would drown every whistle */
static float reso_swing(float k, float w)
{
    w *= fm_minf(2.0f * eng.v[P_RESO], 1.0f);
    if (w > 0.0f)
        return k + fm_maxf(K_TOP - k, 0.0f) * soft(w * 3.5f);
    return w < 0.0f ? reso_k(fm_powf(fm_minf(k, 4.4f) / 4.4f, 1.0f / 0.42f) + w) : k;
}
static float sweep_depth(void)           /* octaves. SWEEP: none, the patch's own, then more even where it has none */
{
    const float own = PATCH[eng.patch].env_depth, s = 2.0f * eng.v[Q_SWEEP];
    return own * fm_minf(s, 1.0f) + fm_maxf(0.0f, s - 1.0f) * (own + 1.5f);
}
/* a voice's cutoff in Hz, down octaves into the sweep and off octaves by its drift */
static float cutoff_at(float note, float down, float off)
{
    const patch_t *pt = &PATCH[eng.patch];
    return fm_clampf(pt->cutoff * fm_exp2f(pt->keytrack * (note - 60.0f) / 12.0f - down + off + eng.v[P_EXCITE] * 0.35f
                                           + (eng.v[P_FILTER] - 0.5f) * 7.0f), 45.0f, 12000.0f);   /* FILTER: 3.5 octaves either way */
}
/* the filter the knobs set, for the screen: g and k as voice_run has them, the drift and the whistle at rest, half
 * way through the sweep, at the middle of the chord */
static void filter_rest(float *g, float *k)
{
    float n = 0.0f;
    uint32_t i, c = eng.nchord ? eng.nchord : 1u;
    for (i = 0; i < c; i++)
        n += (float)eng.chord[i];
    *g = fm_tanf(3.14159265f * cutoff_at(n / (float)c, 0.5f * sweep_depth(), 0.0f) / SR);
    *k = reso_rest();
}
/* the second filter. Nothing in a patch moves it, so its cutoff is a plain frequency, 45 Hz to 12 kHz, and its resonance
 * goes from none to a howl, as many dB with every step as the first's above 50 */
static float cutoff2(void) { return 45.0f * fm_exp2f(eng.v[F2_CUT] * 8.0589f); }
static float reso2(void)
{
    const float x = eng.v[F2_RESO], k = 4.0f - 4.0f * fm_powf(0.0125f, fm_minf(x / 0.9f, 1.0f));
    return x > 0.9f ? k + (K_HOWL - k) * (x - 0.9f) * 10.0f : k;
}
static float glide(float v, float to) { return fm_fabsf(to - v) < 1e-4f ? to : v + (to - v) * 0.05f; }   /* ~15 ms; and there: ever smaller numbers are slow ones */
#define BESIDE 0.7f                      /* each filter's share, side by side */
static void f2_tick(void)                /* before the voices: they read it */
{
    const uint32_t kind = eng.p[F2_TYPE];
    const int beside = eng.p[F2_JOIN] != 0;
    uint32_t i;
    for (i = 0; i < 5u && kind; i++)     /* (turned off, it fades as it was; from off, it is the new kind at once) */
        eng.f2.tap[i] = eng.f2.on ? glide(eng.f2.tap[i], FTAP[(kind - 1u) % NFTYPE][i]) : FTAP[(kind - 1u) % NFTYPE][i];
    if (!eng.f2.on && kind)
        eng.f2.after[1] = beside ? 0.0f : 1.0f;
    eng.f2.g[0] = eng.f2.g[1];
    eng.f2.k[0] = eng.f2.k[1];
    eng.f2.one[0] = eng.f2.one[1];
    eng.f2.two[0] = eng.f2.two[1];
    eng.f2.after[0] = eng.f2.after[1];
    eng.f2.g[1] = fm_tanf(3.14159265f * cutoff2() / SR);
    eng.f2.k[1] = reso2();
    eng.f2.one[1] = glide(eng.f2.one[0], !kind ? 1.0f : beside ? BESIDE : 0.0f);
    eng.f2.two[1] = glide(eng.f2.two[0], !kind ? 0.0f : beside ? BESIDE : 1.0f);
    eng.f2.after[1] = glide(eng.f2.after[0], beside ? 0.0f : 1.0f);
    eng.f2.on = kind || eng.f2.two[0] > 0.0f || eng.f2.two[1] > 0.0f || eng.f2.one[0] < 1.0f;
}
static void filter_set(uint32_t two, float *g, float *k)   /* either, for the screen */
{
    if (!two) {
        filter_rest(g, k);
        return;
    }
    *g = fm_tanf(3.14159265f * cutoff2() / SR);
    *k = reso2();
}
#define F_TOP 20000.0f                   /* no oscillator goes higher: a partial of the highest keys would run past the phase's range */
/* an oscillator's own envelope t s after the note was struck; none of its own: 1 */
static float osc_env(const float e[3], float t)
{
    if (e[0] <= 0.0f && e[1] <= 0.0f)
        return 1.0f;
    if (t < e[0])
        return t / e[0];
    return e[1] > 0.0f ? e[2] + (1.0f - e[2]) * fm_expf(-3.0f * (t - e[0]) / e[1]) : 1.0f;
}
static float dies(const patch_t *pt)     /* s: a patch of which nothing is left once a note has rung; 0: it goes on */
{
    float t = 0.0f;
    uint32_t s;
    for (s = 0; s < 3u; s++)
        if (pt->lvl[s] > 0.0f) {
            if (pt->oe[s][1] <= 0.0f || pt->oe[s][2] > 0.0f)
                return 0.0f;
            t = fm_maxf(t, pt->oe[s][1]);
        }
    return t;
}
static inline float turn(float *ph, float hz)   /* a slow sine, -1 .. 1 */
{
    *ph += CTL_DT * hz;
    if (*ph >= 1.0f)
        *ph -= 1.0f;
    return fm_sinf(6.2831853f * *ph);
}
static void voice_control(voice_t *v, uint32_t me)
{
    const patch_t *pt = &PATCH[eng.patch];
    float ex = eng.v[P_EXCITE], act = eng.v[P_ACTIVITY], wan = eng.wan;
    float rate = fm_exp2f((eng.v[Q_PACE] - 0.5f) * 5.0f);            /* PACE: 1/5.7 .. 5.7 x */
    float k, hz, cut, scan, goal, gap, prs, e2, swell, shut, bend;
    const float third = 2.0f * eng.v[Q_THIRD];     /* 0 .. 2, the patch's own at 1 */
    uint32_t c, s, m;
    int32_t np = (int32_t)(v->to + 0.5f);
    const int keys = v->key, seq = !keys && eng.now != SQ_DRONE;
    const int ground = !me && (!root_moves() || seq);   /* the lowest voice stays */
    const int step = seq && (me || !eng.rooted);  /* a sequence's note: seq_play starts it */
    const float life = note_life();

    if (me >= NG && !keys)
        return;                          /* a key voice nobody has played */
    /* the life of a note. ACTIVITY at 0: the chord holds for ever, a drone */
    if (step) {
        if (v->st == V_ON && (v->left -= CTL_DT) <= 0.0f)
            v->st = V_OFF;
    } else if (!keys && (v->st != V_ON || (act > 0.02f && !ground)))
        v->left -= CTL_DT * (v->st == V_ON ? rate * (0.3f + 2.2f * act) / life : 1.0f);
    if (!keys && !step && v->left <= 0.0f) {
        if (v->next >= 0 && v->env < 0.25f)
            voice_start(v, (float)v->next);
        else if (v->next >= 0)
            v->left = 0.05f;             /* (still fading) */
        else if (v->st == V_ON) {
            v->st = V_OFF;
            gap = mix(9.0f, 0.4f, act) * life / rate;
            v->left = pt->release * 0.6f + gap * (0.4f + 1.2f * rnd01());
        } else
        {
            voice_start(v, ground ? (float)drone_note(0) : pick_note(me));
#ifdef PLAT_HOST
            if (!ground && getenv("FM1_TRACE"))
                printf("  drone note %d\n", (int)v->to);
#endif
        }
    }
    v->age += CTL_DT;
    if (!keys && !step && v->age >= v->again) {   /* a drone of struck notes strikes them again, each in its own time */
        const float t = dies(pt);
        if (v->again > 0.0f && t > 0.0f)
            v->age = 0.0f;
        v->again = t > 0.0f ? t * (0.7f + 0.9f * rnd01()) / fm_clampf(rate, 0.5f, 2.0f) : 0.0f;
    }
    swell = act > 0.02f && !ground ? fm_minf(pt->attack, 16.0f * life / (rate * (0.3f + 2.2f * act))) : pt->attack;   /* within a note's mean life, or a busy drone never gets loud */
    goal = v->st == V_ON ? 1.0f : 0.0f;
    e2 = CTL_DT * 2.5f / (goal > 0.5f ? (keys ? pt->touch : step ? v->att : swell) : keys ? fm_minf(pt->release, me < NG && eng.running ? 0.8f : 4.0f) : v->next >= 0 ? 0.5f
                          : step ? fm_minf(pt->release, 6.0f - 5.0f * act) : pt->release);
    v->env += (goal - v->env) * fm_minf(e2, 1.0f);
    v->vel += (v->vel_to - v->vel) * 0.02f;
    v->damp = (v->env * v->env * (me || keys ? 0.85f : seq && !step ? bass_level() : 1.0f) * v->vel
               * (keys ? 1.0f : eng.run) - v->amp) / (float)CTL;   /* PLAY fades the generator, never the keys */

    /* the whistle: a random LFO on the resonance, each voice its own. Pressure and EXCITE speed it up */
    prs = np >= 0 && np < 128 ? (float)eng.prs[np] / 127.0f : 0.0f;
    hz = pt->whis_hz * fm_exp2f(prs * 4.0f + ex * 1.5f + (eng.v[Q_FLICKER] - 0.5f) * 6.0f) * mix(1.0f, rate, 0.5f);   /* FLICKER: 1/8 .. 8 x */
    rlfo_tick(&v->whis, hz, 1.0f);
    k = reso_swing(eng.rest, v->whis.v * pt->whis * eng.v[P_WHISTLE] * 2.0f);
    v->reso = 0.45f + 0.16f * (k - 3.4f);    /* (for the map's ring: from a strong peak to a full whistle) */
    v->dk = (k - v->k) / (float)CTL;

    /* cutoff: key tracking, a slow loop, its own drift */
    v->loop += CTL_DT * rate / pt->loop_s * (pt->heart > 0.0f ? fm_exp2f((eng.v[Q_THIRD] - 0.5f) * 4.0f) : 1.0f);   /* BREATHS */
    if (v->loop >= 1.0f)
        v->loop -= 1.0f;
    if ((pt->heart > 0.0f || pt->together) && me)
        v->loop = eng.vc[0].loop;        /* one breath, not four */
    rlfo_tick(&v->cut, 0.07f * rate, 1.5f);
    shut = 0.5f - 0.5f * fm_cosf(6.2831853f * v->loop);
    cut = cutoff_at(v->note, sweep_depth() * shut, v->cut.v * wan * 0.7f
                    + (pt->penv_s > 0.0f ? pt->penv * v->vel * fm_expf(-3.0f * v->age / pt->penv_s) : 0.0f));
    {
        float g = fm_tanf(3.14159265f * cut / SR);
        v->dg = (g - v->g) / (float)CTL;
    }

    /* pitch: a slide, a slow drift, the stack, and the beat in Hz between the sides (constant at any pitch) */
    v->note += (v->to - v->note) * fm_minf(1.0f, CTL_DT * 3.0f);
    rlfo_tick(&v->pitch, 0.11f * rate, 1.5f);
    bend = v->pitch.v * (0.03f + 0.10f * wan) + (pt->vib > 0.0f ? 0.01f * pt->vib * turn(&v->vib, pt->vib_hz) : 0.0f);
    for (c = 0; c < 2u; c++) {
        float osc2 = c ? pt->osc2_semi * (1.0f - eng.split) : 0.0f;   /* split: both ears on the same note */
        float f = 440.0f * fm_exp2f((v->note + pt->semi + osc2 + bend - 69.0f) / 12.0f);
        for (s = 0; s < NSTACK; s++) {
            float cents = ((float)s - 1.0f) * pt->stack_c * (own_third(pt) == T_SPREAD ? third * third : 1.0f) * (1.0f + 1.6f * ex) * (1.0f - 0.85f * eng.v[P_BINAURAL])
                          + (c ? 1.7f : -1.7f) * (1.0f - eng.split);
            float fs = f * (1.0f + cents * 0.00057779f) + (c ? 0.5f : -0.5f) * eng.beat;
            v->inc[c][s] = (uint32_t)(fm_clampf(fs, 1.0f, F_TOP) * (4294967296.0f / SR));
        }
        v->minc[c] = (uint32_t)fm_minf((float)v->inc[c][1] * pt->fm_ratio, F_TOP * (4294967296.0f / SR));   /* (no 64-bit multiply near the wave reads: bsp/docs/CPU.md) */
        f = 440.0f * fm_exp2f((v->note + pt->sub_semi - 69.0f) / 12.0f) + (c ? 0.5f : -0.5f) * eng.beat;
        v->sinc[c] = (uint32_t)(fm_clampf(f, 1.0f, F_TOP) * (4294967296.0f / SR));
    }

    /* the oscillators' levels, each on its own random LFO; fully split, both ears keep the same level */
    const float fades = own_third(pt) == T_FADES ? third : 1.0f;
    float lev[3];
    for (s = 0; s < 3u; s++) {
        rlfo_tick(&v->fade[s], pt->fade_hz[s] * rate, 1.0f);
        cut = fm_maxf(0.0f, pt->lvl[s] + pt->fade[s] * fades * v->fade[s].v);
        lev[s] = cut * osc_env(pt->oe[s], v->age);
    }
    {
        const float apart = fm_clampf((eng.split - 0.25f) / 0.75f, 0.0f, 1.0f), slow = pt->oe[0][1] > 0.0f || pt->oe[1][1] > 0.0f || pt->oe[2][1] > 0.0f ? 0.2f : 1.0f;
        const float all = (1.0f - pt->tide * shut * fm_minf(2.0f * eng.v[Q_SWEEP], 1.3f))
                          * (pt->trem > 0.0f ? 1.0f - pt->trem * (0.5f + 0.5f * turn(&v->trem, pt->trem_hz)) : 1.0f);
        if (440.0f * fm_exp2f((v->note + pt->sub_semi - 69.0f) / 12.0f) > 0.9f * F_TOP)
            lev[2] = 0.0f;               /* a partial past hearing */
        if (440.0f * fm_exp2f((v->note + pt->semi + pt->osc2_semi - 69.0f) / 12.0f) > 0.9f * F_TOP)
            lev[1] = 0.0f;
        const float both = pt->oe[0][1] > 0.0f && pt->oe[1][1] <= 0.0f ? 0.5f * (lev[0] + lev[1]) : lev[0];   /* (a pluck and its pad: some of each) */
        lev[0] = mix(lev[0], both, apart);
        lev[1] = mix(lev[1], both, apart);
        for (s = 0; s < 3u; s++)         /* (a struck note over a ringing one: in 3 ms, not at once) */
            v->dlev[s] = (lev[s] * all - v->lev[s]) * slow / (float)CTL;
    }
    /* the FM swells in with the note, and the loop draws it back */
    if (pt->fm > 0.0f)
        v->rise = fm_clampf(v->rise + CTL_DT / (goal > 0.5f ? pt->fm_rise : -2.3f), 0.0f, 1.0f);
    cut = fm_minf(0.49f, pt->fm * (own_third(pt) == T_METAL ? third : 1.0f) * v->rise * (1.0f + ex) * (1.0f - 0.6f * shut)
                    * (pt->fm_fall > 0.0f ? 0.12f + 0.88f * fm_expf(-3.0f * v->age / pt->fm_fall) : 1.0f));
    v->dfm = (cut - v->fm) / (float)CTL;

    /* WaveScan: SCAN sets the place, the patch and EXCITE how far it drifts */
    rlfo_tick(&v->scan, 0.05f * rate * (1.0f + 2.0f * ex), 1.5f);
    scan = pt->scan0 + (eng.v[P_SCAN]) * 0.9f + v->scan.v * (0.10f + 0.45f * wan + 0.3f * ex) * 2.0f * eng.v[Q_MORPH];
    if (pt->scan_s > 0.0f) {             /* up and down through the waves */
        v->scanp += CTL_DT * rate / pt->scan_s;
        if (v->scanp >= 1.0f)
            v->scanp -= 1.0f;
        scan += 1.4f * eng.v[Q_MORPH] * (1.0f - fm_fabsf(2.0f * v->scanp - 1.0f));
    }
    scan = fm_clampf(scan, 0.0f, 0.9999f) * (float)(pt->nscan - 1u);
    {
        uint32_t a = (uint32_t)scan;
        float f = 440.0f * fm_exp2f((v->note + pt->semi + fm_maxf(pt->osc2_semi, 0.0f) - 69.0f) / 12.0f), x = scan - (float)a;
        for (m = 0; m < NMIP - 1u && (float)(100u >> m) * f > 19000.0f; m++)
            ;
        for (c = 0; c < 2u; c++) {
            const int16_t *na = wt[pt->scan[a]][m], *nb = wt[pt->scan[a + 1u]][m];
            if (na != v->wa[c]) {        /* a new pair starts where the old one ended */
                v->xf = na == v->wb[c] ? 0.0f : nb == v->wa[c] ? 1.0f : x;
            }
            v->wa[c] = na;
            v->wb[c] = nb;
        }
        v->dxf = (x - v->xf) / (float)CTL;
        for (f = 440.0f * fm_exp2f((v->note + pt->sub_semi - 69.0f) / 12.0f), m = 0; m < NMIP - 1u && (float)(100u >> m) * f > 19000.0f; m++)
            ;
        v->ws = wt[pt->sub_w ? pt->sub_w : W_SINE][m];
    }

    /* breath: noise, swelling slowly */
    rlfo_tick(&v->breath, 0.09f * rate, 1.5f);
    v->dnoise = (eng.v[P_BREATH] * (0.35f + 0.35f * v->breath.v) * 0.9f * mix(1.0f, 1.7f * (1.0f - shut), pt->surf) - v->noise) / (float)CTL;
}

static int voice_still(const voice_t *v) /* nothing to compute */
{
    return (v->env < 0.0005f && v->st != V_ON) || (!v->key && eng.run < 0.0005f && v->amp < 0.0005f);
}
/* one copy of an oscillator, through both waves of the pair at once: the phase and the place between two points are the same */
static void copy_run(const int16_t *na, const int16_t *nb, uint32_t *phase, uint32_t inc, const uint32_t *bend, float *a, float *b)
{
    uint32_t i, ph = *phase;
    for (i = 0; i < CTL; i++) {
        uint32_t p, at;
        float f, x, y;
        ph += inc;
        p = ph + bend[i];
        at = p >> 24;
        f = (float)(p & 0xFFFFFFu) * (1.0f / 16777216.0f);
        x = (float)na[at];
        y = (float)nb[at];
        a[i] += x + ((float)na[at + 1u] - x) * f;
        b[i] += y + ((float)nb[at + 1u] - y) * f;
    }
    *phase = ph;
}
/* a four-pole ladder, zero-delay feedback, soft inside the loop. Its cutoff and feedback glide across the block: G and the
 * divisor are worked out at both ends and run straight between, so a sample costs one division and not three */
static void ladder_run(const float *tap, float *z, const float *in, float *out, float g0, float g1, float k0, float k1, float amp, float damp)
{
    const float t0 = tap[0], t1 = tap[1], t2 = tap[2], t3 = tap[3], t4 = tap[4];
    const float h = 1.0f / (float)CTL;
    float G = g0 / (1.0f + g0), G1 = g1 / (1.0f + g1), k = k0, D = 1.0f / (1.0f + k0 * G * G * G * G);
    const float dG = (G1 - G) * h, dk = (k1 - k0) * h, dD = (1.0f / (1.0f + k1 * G1 * G1 * G1 * G1) - D) * h;
    float a = z[0], b = z[1], c = z[2], d = z[3];
    uint32_t i;
    for (i = 0; i < CTL; i++) {
        float x, y, e;
        G += dG; k += dk; D += dD; amp += damp;
        x = soft((in[i] * (0.55f + 0.18f * k) - k * (1.0f - G) * (d + G * (c + G * (b + G * a)))) * D);
        y = x * t0;
        e = (x - a) * G; x = e + a; a = x + e; y += x * t1;
        e = (x - b) * G; x = e + b; b = x + e; y += x * t2;
        e = (x - c) * G; x = e + c; c = x + e; y += x * t3;
        e = (x - d) * G; x = e + d; d = x + e; y += x * t4;
        out[i] += y * amp;
    }
    z[0] = a; z[1] = b; z[2] = c; z[3] = d;
}
/* the second filter: one for the sum of the voices, x what they send through the first and dry what they send past it. It
 * works at the level of a single voice, whatever sounds, and gets the voices' own level back at the end: so it drives as it
 * would in each voice, and a filter that howls stops with the last note */
#define MAKEUP 1.8f                      /* what a ladder at rest takes away: the second gets it back */
static float dry_l[CTL], dry_r[CTL], side_dl[CTL], side_dr[CTL];     /* filled only while something goes past the first */
static int f2_dry(void) { return eng.f2.on && (eng.f2.after[0] < 1.0f || eng.f2.after[1] < 1.0f); }
static void f2_level(void)               /* after voice_control: the voices' powers add up, as notes that differ do */
{
    float p = 0.0f;
    uint32_t i;
    for (i = 0; i < NV; i++) {
        const voice_t *v = &eng.vc[i];
        const float a = v->amp + v->damp * (float)CTL;
        if (!voice_still(v))
            p += a * a;
    }
    eng.f2.lev[0] = eng.f2.lev[1];
    eng.f2.lev[1] = fm_sqrtf(p) * eng.gain;
}
static void f2_run(uint32_t c, const float *dry, float *x)
{
    const float h = 1.0f / (float)CTL, da = (eng.f2.one[1] - eng.f2.one[0]) * h, db = (eng.f2.two[1] - eng.f2.two[0]) * h,
                ds = (eng.f2.after[1] - eng.f2.after[0]) * h, dv = (eng.f2.lev[1] - eng.f2.lev[0]) * h;
    float y[CTL], z[CTL], a = eng.f2.one[0], b = eng.f2.two[0], s = eng.f2.after[0], v = eng.f2.lev[0];
    uint32_t i;
    if (eng.f2.lev[0] <= 0.0f && eng.f2.lev[1] <= 0.0f) {      /* no voice: nothing to filter, and nothing left to ring */
        for (i = 0; i < 4u; i++)
            eng.f2.s[c][i] = 0.0f;
        return;
    }
    for (i = 0; i < CTL; i++) {
        s += ds; v += dv;
        y[i] = (x[i] * MAKEUP * s + dry[i] * (1.0f - s)) / fm_maxf(v, 1e-4f);
        z[i] = 0.0f;
    }
    ladder_run(eng.f2.tap, eng.f2.s[c], y, z, eng.f2.g[0], eng.f2.g[1], eng.f2.k[0], eng.f2.k[1], eng.f2.lev[0], dv);
    for (i = 0; i < CTL; i++) {
        a += da; b += db;
        x[i] = x[i] * a + z[i] * b;
    }
}
/* one voice, CTL samples, added into l and r, and into dl and dr before its filter while the second one wants that. On
 * either core: it writes its own voice and these, nothing else. In
 * short loops over a block, each with what it needs in registers: the voices are most of the render */
static void voice_run(voice_t *v, float *l, float *r, float *dl, float *dr)
{
    static const uint32_t straight[CTL];
    const patch_t *pt = &PATCH[eng.patch];
    const int16_t *sine = wt[W_SINE][0], *ws = v->ws ? v->ws : sine;
    const int fm = pt->fm > 0.0f || v->fm > 0.0005f, sub = pt->lvl[2] > 0.0f || v->lev[2] > 0.0005f;
    const int hissing = v->noise > 0.0f || v->dnoise > 0.0f;
    const float side = 0.5f + 0.5f * eng.split, other = 1.0f - side, gain = eng.gain, n = (float)CTL;
    const uint32_t s0 = pt->single ? 1u : 0u, s1 = pt->single ? 2u : NSTACK;   /* the middle one alone */
    const float each = (pt->single ? 0.52f : 0.30f) * (1.0f / 16000.0f);
    float o[2][CTL], a[CTL], b[CTL];
    uint32_t bend[CTL], i, c, s;
    if (voice_still(v)) {
        v->amp = 0.0f;
        return;
    }
    for (c = 0; c < 2u; c++) {
        float xf = v->xf, lev = v->lev[c];
        const float dxf = v->dxf, dlev = v->dlev[c];
        if (fm) {                        /* two sines multiplied, bending the phase */
            uint32_t p = v->ph[c][1], m = v->mph[c];
            const uint32_t pinc = v->inc[c][1], minc = v->minc[c];
            float depth = v->fm;
            const float ddepth = v->dfm;
            for (i = 0; i < CTL; i++) {
                depth += ddepth;
                m += minc;
                bend[i] = (uint32_t)(int32_t)(tread(sine, p) * tread(sine, m) * depth * 4294967040.0f);
                p += pinc;
            }
            v->mph[c] = m;
        }
        for (i = 0; i < CTL; i++)
            a[i] = b[i] = 0.0f;
        for (s = s0; s < s1; s++)
            copy_run(v->wa[c], v->wb[c], &v->ph[c][s], v->inc[c][s], fm ? bend : straight, a, b);
        for (i = 0; i < CTL; i++) {
            xf += dxf;
            lev += dlev;
            o[c][i] = (a[i] + (b[i] - a[i]) * xf) * each * lev;
        }
        if (hissing) {
            float x = v->noise;
            uint32_t rng = v->rng;
            for (i = 0; i < CTL; i++) {
                x += v->dnoise;
                o[c][i] += hiss(&rng) * x;
            }
            v->rng = rng;
        }
        if (sub) {
            float x = v->lev[2] * 0.75f;
            const float dx = v->dlev[2] * 0.75f;
            uint32_t p = v->sph[c];
            const uint32_t inc = v->sinc[c];
            for (i = 0; i < CTL; i++) {
                x += dx;
                o[c][i] += tread(ws, p += inc) * x;
            }
            v->sph[c] = p;
        }
    }
    for (i = 0; i < CTL; i++) {
        const float x = o[0][i], y = o[1][i];
        o[0][i] = x * side + y * other;
        o[1][i] = y * side + x * other;
    }
    if (f2_dry()) {
        float amp = v->amp * gain;
        const float damp = v->damp * gain;
        for (i = 0; i < CTL; i++) {
            amp += damp;
            dl[i] += o[0][i] * amp;
            dr[i] += o[1][i] * amp;
        }
    }
    for (c = 0; c < 2u; c++)
        ladder_run(eng.ftap, v->s[c], o[c], c ? r : l, v->g, v->g + v->dg * n, v->k, v->k + v->dk * n, v->amp * gain, v->damp * gain);
    v->g += v->dg * n; v->k += v->dk * n; v->amp += v->damp * n; v->xf += v->dxf * n; v->noise += v->dnoise * n; v->fm += v->dfm * n;
    for (s = 0; s < 3u; s++)
        v->lev[s] += v->dlev[s] * n;
}
/* the voices that sound, more than half of them on the second core, into a buffer of its own: the first has the echo and the
 * reverb to do too, which cost it about two voices (measured on an FM-1 2026-12-28: 28% of its time with no voice). When that core is off or drops the
 * job the first does it all. Only voice_run goes there: voice_control draws from the one dice and looks at the others */
static float side_l[CTL], side_r[CTL];
static void side_job(uint32_t mask)
{
    uint32_t i;
    for (i = 0; i < CTL; i++)
        side_l[i] = side_r[i] = side_dl[i] = side_dr[i] = 0.0f;
    for (i = 0; i < NV; i++)
        if (mask >> i & 1u)
            voice_run(&eng.vc[i], side_l, side_r, side_dl, side_dr);
}
/* start: hands the second core its voices and runs the first's, into l and r. finish: waits, and adds the second's */
static uint32_t voices_start(float *l, float *r, int *on)
{
    uint32_t i, n = 0, there = 0;
    for (i = 0; i < CTL; i++)
        dry_l[i] = dry_r[i] = 0.0f;
    for (i = 0; i < NV; i++)
        n += !voice_still(&eng.vc[i]);
    n = n ? (n + 2u) / 2u : 0u;          /* 1 2 2 3 3 4 of 1 to 6 */
    for (i = NV; i-- && n;)
        if (!voice_still(&eng.vc[i])) {
            there |= 1u << i;
            n--;
        }
    *on = there && plat_cpu2_on() && plat_cpu2_run(side_job, there);
    for (i = 0; i < NV; i++)
        if (!(there >> i & 1u))
            voice_run(&eng.vc[i], l, r, dry_l, dry_r);
    return there;
}
static void voices_finish(uint32_t there, int on, float *l, float *r)
{
    uint32_t i;
    if (!there)
        return;
    if (!on || plat_cpu2_wait() != 0)
        side_job(there);
    for (i = 0; i < CTL; i++) {
        l[i] += side_l[i];
        r[i] += side_r[i];
        dry_l[i] += side_dl[i];
        dry_r[i] += side_dr[i];
    }
}
#include "space.h"

/* --------------------------------------------------------------- render --- */
/* a heart: a low sine at the chord's root, C2 to B2 (65 to 123 Hz: below, headphones lose it), the same in both ears, with a little blood flow on each beat */
static void heart_run(float *l, float *r)
{
    static float env, flow, speed;
    static rlfo_t vary;
    const patch_t *pt = &PATCH[eng.patch];
    float want = pt->heart * eng.v[P_WHISTLE] * 2.0f * eng.run, inc, n = (float)(eng.chord[0] % 12u);
    uint32_t i;
    if (want < 0.001f && env < 0.0005f) {
        eng.heart = env = 0.0f;
        return;
    }
    rlfo_tick(&vary, 0.02f, 1.5f);       /* the rate is never quite steady */
    speed = fm_exp2f(eng.v[Q_PACE] - 0.5f + (eng.v[Q_FLICKER] - 0.5f) * 2.0f) * (1.0f + 0.05f * vary.v);   /* PACE: 46 .. 93 a minute; PULSE as much again */
    eng.heart_left -= CTL_DT * speed;
    if (eng.heart_left <= 0.0f)
        eng.heart_left += 0.916f;        /* 20 + 896 ms */
    /* up in 20 ms, then down through the rest of the beat */
    {
        float t = 0.916f - eng.heart_left, to = t < 0.02f ? t / 0.02f : fm_expf(-(t - 0.02f) * 6.0f);
        float d = (to * want - env) / (float)CTL;
        inc = 440.0f * fm_exp2f((n + 36.0f - 69.0f) / 12.0f) / SR;
        for (i = 0; i < CTL; i++) {
            float x;
            env += d;
            eng.hph += inc;
            if (eng.hph >= 1.0f)
                eng.hph -= 1.0f;
            flow += (rnd11() - flow) * 0.03f;
            x = env * (fm_sinf(6.2831853f * eng.hph) + flow * 1.2f * eng.v[P_BREATH]);
            l[i] += x;
            r[i] += x;
        }
    }
    eng.heart = env;
}
static void eng_init(void)
{
    uint32_t i, c, s;
    tables_init();
    space_init();
    for (i = 0; i < NV; i++) {
        voice_t *v = &eng.vc[i];
        v->next = -1;
        v->vel = v->vel_to = 1.0f;
        v->idx = (uint8_t)i;
        v->rng = dice() | 1u;
        v->loop = 0.27f * (float)i;
        v->scanp = 0.31f * (float)i - (i > 3u ? 1.0f : 0.0f);
        v->lev[0] = v->lev[1] = 1.0f;
        v->whis.v = v->whis.to = -0.3f;
        for (c = 0; c < 2u; c++)
            for (s = 0; s < NSTACK; s++)
                v->ph[c][s] = dice();
        v->sph[0] = v->sph[1] = dice();
        for (s = 0; s < NSTACK; s++)     /* both ears start together: the beat is all that parts them */
            v->ph[1][s] = v->ph[0][s];
    }
    eng.nchord = 4;
    eng.at = -1;
    loop_clear();
    eng.dir = 1;
    eng.wait = -1.0f;
    eng.out = 1.0f;
    eng.bpm = 60;
    eng.cap = NV;
    eng.rooted = 1;
    eng.ftap[4] = eng.f2.one[1] = 1.0f;
    eng_scene(0);
    eng.gain = PATCH[0].gain;
    eng.wan = PATCH[0].wander;
    for (i = 0; i < NP; i++)
        eng.v[i] = (float)eng.p[i] * 0.01f;
    mood_take();
}

/* CTL frames, about -1 .. 1. The echo and the reverb work on the voices of the block before (0.7 ms late), so that they
 * run on the first core while the second is at its voices. Between voices_start and voices_finish nothing that voice_run
 * reads or writes may change: eng.run, eng.split, eng.gain, eng.ftap, eng.f2, the voices handed over */
static void eng_block(float *l, float *r)
{
    static float mix_l[CTL], mix_r[CTL];
    float new_l[CTL], new_r[CTL];
    uint32_t i, there;
    int on, wiping;
    float b, g0;
    for (i = 0; i < CTL; i++) {
        l[i] = mix_l[i];
        r[i] = mix_r[i];
        new_l[i] = new_r[i] = 0.0f;
    }
    for (i = 0; i < NP; i++)
        eng.v[i] += ((float)eng.p[i] * 0.01f - eng.v[i]) * 0.006f;   /* ~120 ms */
    b = eng.v[P_BINAURAL];
    eng.split = 0.25f + 0.75f * fm_minf(1.0f, b / 0.25f);            /* apart by a quarter turn ... */
    if (b >= 0.249f)
        eng.split = 1.0f;
    eng.beat = 10.0f * b * b;                                        /* ... then 0.6 Hz up to 10 */
    eng.wan += (PATCH[eng.patch].wander - eng.wan) * 0.006f;
    eng.gain += (PATCH[eng.patch].gain - eng.gain) * 0.01f;
    for (i = 0; i < 5u; i++)
        eng.ftap[i] = glide(eng.ftap[i], FTAP[eng.p[Q_FTYPE] % NFTYPE][i]);
    player_tick();
    mood_tick();
    eng.rest = reso_rest();
    f2_tick();
    for (i = 0; i < NV; i++)
        voice_control(&eng.vc[i], i);
    f2_level();
    there = voices_start(new_l, new_r, &on);
    wiping = eng.hush && eng.out < 0.001f;
    if (wiping) {                        /* silent: empty the tails a piece at a time, then open again */
        if (space_wipe(&eng.wiped))
            eng.hush = 0;
        for (i = 0; i < CTL; i++)
            l[i] = r[i] = 0.0f;
    } else
        space_run(l, r);
    voices_finish(there, on, new_l, new_r);
    if (eng.f2.on) {
        f2_run(0, dry_l, new_l);
        f2_run(1, dry_r, new_r);
    }
    heart_run(new_l, new_r);             /* past both filters */
    for (i = 0; i < CTL; i++) {
        mix_l[i] = wiping ? 0.0f : new_l[i];
        mix_r[i] = wiping ? 0.0f : new_r[i];
    }
    /* PLAY fades the voices, before the echo and the reverb: the tails ring out */
    eng.run += ((eng.running ? 1.0f : 0.0f) - eng.run) * 0.0016f;    /* ~0.5 s */
    if (wiping) {
        eng.run = 0.0f;
        for (i = 0; i < NV; i++)
            if (eng.vc[i].key && eng.vc[i].st != V_ON)
                eng.vc[i].env = 0.0f;
    }
    g0 = eng.out;
    eng.out += ((eng.hush ? 0.0f : 1.0f) - eng.out) * 0.12f;         /* ~40 ms to silence */
    for (i = 0; i < CTL; i++) {
        float g = g0 + (eng.out - g0) * (float)i / (float)CTL;
        l[i] = soft(l[i]) * g;
        r[i] = soft(r[i]) * g;
        eng.peak = fm_maxf(eng.peak * 0.9998f, fm_maxf(fm_fabsf(l[i]), fm_fabsf(r[i])));
    }
}
