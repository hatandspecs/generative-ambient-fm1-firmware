/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: MOOD, the notes everything is drawn from. KEY, MODE, VEIL (which of the mode's notes are hidden) and SIZE
 * (how many of the rest are open, as on a handpan). The drone stands on four of the open notes; the generator plays any
 * of them. A patch's own chord replaces those four until MODE, VEIL or SIZE is turned. EDIT has the root's octave. */
#pragma once
#include "scales.h"
static const char *const KEYNAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

typedef struct { uint16_t set; uint8_t n, s[SIZE_MAX_]; } scale_t;   /* s: steps over the root, as SIZE opens them */
static struct {
    uint8_t key, mode, veil, size, oct;  /* as last built */
    scale_t sc;
    uint8_t played[4], nplayed;          /* a chord of its own (0: the scale's) */
    float settle;                        /* s until a turned knob takes hold */
} mood;

static int32_t mood_base(void) { return 12 * (mood.oct + 1) + mood.key % 12; }   /* C1 (24) .. B8; the drone's root */
static int32_t note_fold(int32_t n)      /* past C9 the notes come back an octave lower: a hearing's end, near enough */
{
    while (n > 120)
        n -= 12;
    return n;
}
/* the mode with its veil on, in the order SIZE opens it: the root, then up from the fifth to three octaves, then the
 * gap over the root */
static uint32_t veil_on(uint32_t mode, uint32_t veil)   /* a veil this mode does not offer waits, unused, for one that does */
{
    return veil < NVEIL && MODE[mode % NMODE].veils >> veil & 1u ? veil : 0u;
}
static void scale_make(uint32_t mode, uint32_t veil, scale_t *sc)
{
    const mode_t_ *m = &MODE[mode % NMODE];
    uint32_t i, first;
    veil = veil_on(mode, veil);
    sc->set = 0;
    for (i = 0; i < m->n; i++)
        if (!(VEIL[veil].hides >> m->deg[i] & 1u))
            sc->set |= (uint16_t)(1u << m->s[i]);
    for (first = sc->set >> 7 & 1u ? 7u : 6u; !(sc->set >> first % 12u & 1u); first++)
        ;
    sc->n = 1;
    sc->s[0] = 0;
    for (i = first; i <= 36u && sc->n < SIZE_MAX_; i++)
        if (sc->set >> i % 12u & 1u)
            sc->s[sc->n++] = (uint8_t)i;
    for (i = first - 1u; i > 0u && sc->n < SIZE_MAX_; i--)
        if (sc->set >> i & 1u)
            sc->s[sc->n++] = (uint8_t)i;
}
static uint32_t scale_open(const scale_t *sc, uint32_t size) { return size < sc->n ? size : sc->n; }   /* a sparse scale has fewer */
/* the veils MYSTERY steps through: those the mode offers, without the ones that change nothing at this SIZE */
static uint32_t veil_list(uint32_t mode, uint32_t size, uint8_t list[NVEIL])
{
    uint32_t v, i, k, n = 0;
    scale_t a, b;
    for (v = 0; v < NVEIL; v++) {
        if (veil_on(mode, v) != v)
            continue;
        scale_make(mode, v, &a);
        for (i = 0; i < n; i++) {
            scale_make(mode, list[i], &b);
            for (k = 0; k < scale_open(&a, size) && k < scale_open(&b, size) && a.s[k] == b.s[k]; k++)
                ;
            if (k == scale_open(&a, size) && k == scale_open(&b, size))
                break;                   /* sounds like an earlier one */
        }
        if (i == n)
            list[n++] = (uint8_t)v;
    }
    return n;
}
static uint32_t veil_place(const uint8_t *list, uint32_t n, uint32_t veil)   /* where a veil is on the list, or the last before it */
{
    uint32_t i = 0;
    while (i + 1u < n && list[i + 1u] <= veil)
        i++;
    return i;
}
static const char *scale_name(uint32_t mode, uint32_t veil)   /* the handpan name of these notes, or the mode's own */
{
    scale_t sc;
    uint32_t i;
    scale_make(mode, veil, &sc);
    for (i = 0; i < NKNOWN; i++)
        if (KNOWN[i].set == sc.set)
            return KNOWN[i].name;
    return MODE[mode % NMODE].name;
}
static int32_t drone_note(uint32_t i)    /* what generator voice i holds: the chord's note, or under a sequence the root */
{
    return eng.now == SQ_DRONE ? note_fold(eng.chord[i % eng.nchord] + (i >= eng.nchord ? 12 : 0)) : mood_base();
}
static void mood_build(float apart)      /* the four drone notes; the voices move there `apart` seconds after each other */
{
    const scale_t *sc = &mood.sc;
    uint32_t i, n = scale_open(sc, mood.size), last = n - 1u < 8u ? n - 1u : 8u, mid = (last * 5u + 4u) / 8u;
    for (i = 0; i < NLOOP; i++)
        eng.hold[i] = LP_NONE;           /* the drone's loop was in the old notes */
    if (mood.nplayed) {
        for (i = 0; i < mood.nplayed; i++)
            eng.chord[i] = mood.played[i];
        eng.nchord = mood.nplayed;
    } else {                             /* the root, the first note over it, the middle, the top of the ninth */
        const uint32_t at[4] = {0u, 1u, mid < 2u ? 2u : mid, last};
        for (i = 0; i < 4u; i++)
            eng.chord[i] = (uint8_t)note_fold(mood_base() + sc->s[at[i]]);
        eng.nchord = 4;
    }
    for (i = 0; i < NG; i++) {
        voice_t *v = &eng.vc[i];
        int32_t note = drone_note(i);
        if (eng.now != SQ_DRONE && (i || !eng.p[Q_BASS])) {   /* a sequence's voices: what they held dies away */
            v->next = -1;
            if (!v->key)
                v->st = V_OFF;
            continue;
        }
        if (v->key) {                    /* a key has it: it comes here afterwards */
            v->next = (int16_t)note;
            continue;
        }
        if (v->st == V_ON && v->next < 0 && fm_fabsf(v->to - (float)note) < 0.5f)
            continue;                    /* already there: it just stays */
        v->next = (int16_t)note;
        v->st = V_OFF;
        v->left = 0.15f + apart * (float)i;
    }
}
static void mood_take(void)              /* the knobs as they are now */
{
    mood.key = eng.p[P_KEY];
    mood.mode = eng.p[P_MODE];
    mood.veil = eng.p[P_VEIL];
    mood.size = eng.p[P_SIZE];
    mood.oct = eng.p[Q_OCT];
    scale_make(mood.mode, mood.veil, &mood.sc);
}
static void mood_tick(void)              /* every CTL samples */
{
    uint32_t i, n = eng.npost;
    if (eng.posted) {                    /* a chord from a patch or the settings: lowest first */
        for (i = 0; i < n; i++)
            mood.played[i] = eng.post[i];
        mood.nplayed = (uint8_t)n;
        eng.posted = 0;
        mood_take();
        mood.settle = 0.0f;
        mood_build(0.5f);
    }
    if (eng.p[P_KEY] == mood.key && eng.p[P_MODE] == mood.mode && eng.p[P_VEIL] == mood.veil && eng.p[P_SIZE] == mood.size
        && eng.p[Q_OCT] == mood.oct)
        return;
    if (mood.settle <= 0.0f)
        mood.settle = 0.35f;             /* wait for the hand to rest: not every scale passed on the way */
    else if ((mood.settle -= CTL_DT) <= 0.0f) {
        int32_t d = (int32_t)eng.p[P_KEY] - mood.key + 12 * ((int32_t)eng.p[Q_OCT] - mood.oct);
        if (eng.p[P_MODE] != mood.mode || eng.p[P_VEIL] != mood.veil || eng.p[P_SIZE] != mood.size)
            mood.nplayed = 0;            /* the scale takes over */
        for (i = 0; i < mood.nplayed; i++)
            mood.played[i] = (uint8_t)clamp(mood.played[i] + d, 12, 120);
        mood.settle = 0.0f;
        mood_take();
        mood_build(0.9f);
    }
}
