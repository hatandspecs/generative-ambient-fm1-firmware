/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: the patches, 48 of them.
 *
 * All are the author's own: 14 made on a Hydrasynth, their generative versions, and new drones and scenes. Resonance, LFO depths and rates, envelope times and oscillator levels are the Hydrasynth's own
 * numbers (depths over 128). A cutoff starts from 20 Hz * 2^(cutoff / 12.84). Waves are the nearest there are here.
 * Included by engine.h, after patch_t. */
#pragma once
#define PLAIN .lvl = {1.0f, 1.0f, 0.0f}
#define PAD(a) {a, 0.0f, 1.0f}           /* an oscillator's own envelope: attack, decay, the level it settles at */
#define PLUCK(d) {0.0f, d, 0.0f}
static const patch_t PATCH[] = {
    /* ---- Burning Chrome, Harm, AutoAmbient, Womb */
    {"CHROME 8", {68, 30, 24, 50, 0, 25, 60, 0, 0, 20, 0, 0, 0, 4, 0, 9},
     3, {W_SQUARE, W_SAW, W_VOX, 0}, 0.10f, 0.0f, 9.0f, 1150.0f, 0.15f,
     0.403f, 0.254f, 5.67f, 0.25f, 3.0f, 3.84f, 0, {36, 43, 50, 55}, 0.80f, 26.0f, PLAIN, .wander = 0.35f, .touch = 0.12f},     /* C2 G2 D3 G3 */
    {"CHROME 8-2", {50, 35, 12, 50, 0, 30, 55, 0, 0, 30, 19, 0, 2, 3, 0, 9},
     4, {W_TRI, W_SAW, W_PULSE25, W_PULSE12}, 0.05f, 7.0f, 7.0f, 880.0f, 0.35f,
     0.506f, 0.6625f, 0.06f, 0.80f, 2.5f, 6.65f, 0, {38, 45, 52, 53}, 0.80f, 26.0f, PLAIN, .wander = 0.40f, .touch = 0.20f},     /* D2 A2 E3 F3 */
    /* BurnChrome13: a ring modulator beside a sine an octave down, a restless cutoff */
    {"CHROME 13", {50, 30, 0, 50, 0, 25, 58, 0, 0, 25, 10, 0, 0, 4, 0, 9},
     3, {W_VOX, W_HARM1, W_HARM2, 0}, 0.05f, 0.0f, 6.0f, 750.0f, 0.35f,
     0.483f, 0.6625f, 0.06f, 0.35f, 0.608f, 3.32f, 0, {48, 55, 63, 0}, 0.49f, 17.0f,          /* C3 G3 Eb4 */
     .fm = 0.16f, .fm_ratio = 1.4983f, .fm_rise = 2.0f, .sub_semi = -12.0f, .lvl = {0.8f, 0.8f, 0.70f}, .wander = 0.55f, .touch = 0.12f},
    /* BurnChrome14: a hollow wave an octave down, over a quiet saw */
    {"CHROME 14", {50, 20, 0, 50, 0, 20, 45, 0, 0, 22, 0, 0, 9, 4, 0, 9},
     3, {W_HARM1, W_PULSE25, W_HARM2, 0}, 0.05f, 0.0f, 4.0f, 880.0f, 0.15f,
     0.442f, 0.266f, 0.11f, 0.30f, 0.96f, 2.43f, 0, {45, 52, 60, 0}, 0.81f, 20.0f,            /* A2 E3 C4, an octave down */
     .semi = -12.0f, .sub_semi = -12.0f, .sub_w = W_SAW, .lvl = {0.9f, 0.9f, 0.40f}, .wander = 0.40f, .touch = 0.12f},
    /* Chrome Drift: BurnChrome8 with both scans adrift and the noise breathing on a 34 s loop */
    {"CHROME DRIFT", {60, 35, 38, 50, 0, 25, 66, 0, 0, 12, 0, 0, 0, 4, 0, 9},
     4, {W_SQUARE, W_SAW, W_VOX, W_PULSE25}, 0.0f, 0.0f, 9.0f, 1000.0f, 0.30f,
     0.403f, 0.254f, 5.67f, 0.80f, 4.0f, 5.0f, 0, {36, 43, 50, 0}, 0.87f, 34.0f,              /* C2 G2 D3 */
     .sub_semi = -12.0f, .lvl = {0.95f, 0.56f, 0.45f}, .surf = 0.8f, .wander = 0.75f, .touch = 0.15f},
    /* Chrome Rain: BurnChrome8 2 as slow drops over two octaves */
    {"CHROME RAIN", {55, 35, 0, 50, 0, 42, 62, 0, 7, 25, 25, 25, 2, 3, 0, 12},
     4, {W_TRI, W_SAW, W_PULSE25, W_PULSE12}, 0.05f, 7.0f, 7.0f, 880.0f, 0.35f,
     0.506f, 0.6625f, 0.12f, 1.40f, 0.30f, 5.0f, 0, {38, 45, 52, 53}, 0.69f, 24.0f, PLAIN, .chance = 78, .wander = 0.45f, .touch = 0.08f},
    /* Chrome Orbit: BurnChrome13 going round, its ring modulator coming and going */
    {"CHROME ORBIT", {50, 30, 0, 50, 0, 35, 62, 0, 3, 10, 0, 0, 0, 4, 0, 9},
     3, {W_VOX, W_HARM1, W_HARM2, 0}, 0.05f, 0.0f, 6.0f, 780.0f, 0.35f,
     0.52f, 0.6625f, 0.10f, 0.50f, 0.61f, 4.5f, 0, {48, 55, 63, 0}, 0.54f, 50.0f,
     .fm = 0.22f, .fm_ratio = 1.4983f, .fm_rise = 3.0f, .sub_semi = -12.0f, .lvl = {0.8f, 0.8f, 0.60f}, .oct = 3, .step = 4, .chance = 90, .wander = 0.55f, .touch = 0.12f},
    /* Chrome Tide: BurnChrome14 rising and falling, steps dropping out */
    {"CHROME TIDE", {50, 20, 0, 50, 0, 50, 52, 0, 10, 12, 0, 0, 9, 4, 0, 11},
     3, {W_HARM1, W_PULSE25, W_HARM2, 0}, 0.05f, 0.0f, 4.0f, 950.0f, 0.20f,
     0.442f, 0.30f, 0.16f, 1.50f, 0.96f, 3.6f, 0, {45, 52, 60, 0}, 0.71f, 40.0f,
     .semi = -12.0f, .sub_semi = -12.0f, .sub_w = W_SAW, .lvl = {0.9f, 0.9f, 0.35f}, .oct = 3, .chance = 85, .wander = 0.50f, .touch = 0.12f},
    /* Harm 1: one sine an octave down, FM from a ring modulator that swells in, harmonics that wander, and the same
     * random LFO on the resonance, deeper than BurnChrome8's */
    {"HARM", {50, 25, 0, 50, 0, 45, 54, 0, 0, 15, 0, 0, 0, 1, 8, 9},
     3, {W_SINE, W_HARM1, W_HARM2, 0}, 0.05f, 0.0f, 2.0f, 1080.0f, 0.45f,
     0.503f, 0.603f, 0.57f, 0.0f, 0.704f, 2.17f, 5, {48, 55, 0, 0}, 0.75f, 52.0f, PLAIN,      /* C3 G3 */
     .semi = -12.0f, .fm = 0.30f, .fm_ratio = 1.33484f, .fm_rise = 1.09f, .single = 1, .wander = 0.45f, .touch = 0.10f},
    /* Harm Drift: slower, the FM drawn back on a 52 s loop, the whistles far apart */
    {"HARM DRIFT", {45, 35, 0, 50, 0, 40, 68, 0, 0, 10, 10, 0, 0, 1, 0, 9},
     3, {W_SINE, W_HARM1, W_HARM2, 0}, 0.10f, 7.0f, 2.0f, 1000.0f, 0.45f,
     0.503f, 0.603f, 0.20f, 0.90f, 3.0f, 6.0f, 5, {48, 55, 0, 0}, 0.85f, 52.0f, .lvl = {1.0f, 0.55f, 0.0f},
     .semi = -12.0f, .fm = 0.24f, .fm_ratio = 1.33484f, .fm_rise = 4.0f, .single = 1, .verb = 2, .wander = 0.80f, .touch = 0.20f},
    /* Harm Swells: single swells over three octaves */
    {"HARM SWELLS", {50, 25, 0, 50, 0, 45, 62, 0, 7, 0, 30, 20, 0, 1, 0, 16},
     3, {W_SINE, W_HARM1, W_HARM2, 0}, 0.05f, 0.0f, 2.0f, 1080.0f, 0.45f,
     0.503f, 0.603f, 0.57f, 0.0f, 1.60f, 4.0f, 5, {36, 43, 50, 57}, 0.60f, 60.0f, PLAIN,
     .semi = -12.0f, .fm = 0.30f, .fm_ratio = 1.33484f, .fm_rise = 1.6f, .single = 1, .step = 4, .chance = 85, .wander = 0.50f, .touch = 0.40f},
    /* AutoAmbient0: a scanned wave, a square a fourth up and a sine an octave down, each fading at random */
    {"AUTO AMB 0", {50, 10, 10, 50, 0, 72, 50, 0, 0, 88, 31, 0, 0, 1, 0, 9},
     4, {W_VOX, W_HARM2, W_PULSE25, W_SQUARE}, 0.10f, 5.0f, 11.0f, 1500.0f, 0.50f,
     0.655f, 0.275f, 0.06f, 0.6f, 0.608f, 3.32f, 3, {36, 43, 50, 0}, 0.60f, 26.0f,   /* C2 G2 D3 */
     .scan_s = 9.72f, .sub_semi = -12.0f, .lvl = {0.41f, 0.41f, 0.72f}, .fade = {0.59f, 0.15f, 0.32f},
     .fade_hz = {0.28f, 0.61f, 0.26f}, .wander = 0.30f, .touch = 0.10f},
    /* AutoAmbient1: a triangle, a quiet saw a fourth down and a sine two octaves down; the cutoff opens every 1.7 s */
    {"AUTO AMB 1", {50, 20, 0, 50, 0, 70, 57, 0, 0, 88, 31, 0, 2, 1, 0, 9},
     4, {W_TRI, W_HARM1, W_HARM2, W_SAW}, 0.05f, -5.0f, 6.0f, 2280.0f, 0.60f,
     0.62f, 0.12f, 0.10f, 2.0f, 0.30f, 1.00f, 6, {38, 45, 52, 0}, 0.52f, 1.664f,      /* D2 A2 E3 */
     .scan_s = 10.75f, .sub_semi = -24.0f, .lvl = {0.75f, 0.125f, 0.75f}, .fade = {0.75f, 0.75f, 0.75f},
     .fade_hz = {0.20f, 0.20f, 1.0f}, .wander = 0.30f, .touch = 0.06f},
    /* AutoAmb0 Drift: its own random notes, all of it slower */
    {"AMB 0 DRIFT", {50, 10, 14, 50, 0, 66, 64, 0, 6, 20, 30, 20, 0, 1, 0, 11},
     4, {W_VOX, W_HARM2, W_PULSE25, W_SQUARE}, 0.10f, 5.0f, 11.0f, 1400.0f, 0.50f,
     0.62f, 0.275f, 0.12f, 0.9f, 0.608f, 6.0f, 0, {48, 55, 62, 0}, 0.71f, 48.0f,
     .scan_s = 19.0f, .sub_semi = -12.0f, .lvl = {0.41f, 0.41f, 0.72f}, .fade = {0.59f, 0.15f, 0.32f},
     .fade_hz = {0.09f, 0.20f, 0.08f}, .oct = 3, .step = 4, .chance = 90, .verb = 2, .wander = 0.55f, .touch = 0.10f},
    /* AutoAmb1 Bloom: the cutoff opens over half a minute instead */
    {"AMB 1 BLOOM", {50, 20, 0, 50, 0, 60, 62, 0, 7, 30, 20, 25, 2, 1, 0, 11},
     4, {W_TRI, W_HARM1, W_HARM2, W_SAW}, 0.05f, -5.0f, 6.0f, 2000.0f, 0.60f,
     0.62f, 0.16f, 0.10f, 2.4f, 0.40f, 3.0f, 0, {50, 57, 64, 0}, 0.77f, 38.0f,
     .scan_s = 10.75f, .sub_semi = -24.0f, .lvl = {0.75f, 0.20f, 0.60f}, .fade = {0.75f, 0.75f, 0.75f},
     .fade_hz = {0.20f, 0.20f, 0.35f}, .oct = 3, .wander = 0.45f, .touch = 0.08f},
    /* Womb: two triangles a side apart, very dark, a breath every 10 s and a heart at 65 a minute */
    {"WOMB", {50, 0, 18, 50, 45, 0, 14, 0, 0, 0, 0, 0, 5, 1, 1, 9},
     3, {W_SINE, W_TRI, W_VOX, 0}, 0.50f, 0.0f, 2.0f, 260.0f, 0.50f,
     0.05f, 0.0f, 0.10f, 0.5f, 6.14f, 12.0f, 0, {41, 48, 53, 60}, 0.55f, 10.0f, PLAIN,   /* F2 C3 F3, and C4 */
     .single = 1, .heart = 0.26f, .wander = 0.15f, .touch = 0.40f},

    /* ---- the PluckPads and the other DN patches, then the first of the drones */
    /* PluckPad0: the first oscillator plucks, the second and a low triangle settle under it */
    {"PLUCKPAD 0", {25, 30, 0, 50, 0, 30, 52, 0, 7, 10, 15, 20, 0, 4, 0, 11},
     3, {W_TRI, W_SAW, W_PULSE25, 0}, 0.15f, 0.0f, 5.0f, 430.0f, 0.80f,
     0.52f, 0.25f, 0.20f, 0.0f, 0.02f, 3.32f, 0, {48, 55, 62, 64}, 1.17f, 26.0f,
     .sub_semi = -12.0f, .lvl = {1.0f, 0.72f, 0.40f}, .oe = {PLUCK(2.17f), PAD(0.54f), PAD(0.54f)}, .penv = 1.6f, .penv_s = 0.9f,
     .oct = 3, .step = 4, .single = 1, .wander = 0.20f, .touch = 0.01f},
    {"PLUCKPAD 1", {20, 30, 0, 50, 0, 38, 45, 0, 7, 8, 10, 20, 2, 3, 0, 11},
     3, {W_TRI, W_PULSE25, W_SAW, 0}, 0.15f, 0.0f, 6.0f, 620.0f, 0.80f,
     0.24f, 0.25f, 0.15f, 0.0f, 0.02f, 2.81f, 0, {50, 57, 64, 0}, 0.92f, 26.0f,
     .sub_semi = -12.0f, .sub_w = W_SAW, .lvl = {0.72f, 0.42f, 0.28f}, .oe = {PLUCK(2.04f), PAD(1.92f), PAD(1.92f)}, .penv = 1.2f, .penv_s = 0.7f,
     .oct = 3, .step = 4, .ftype = 1, .wander = 0.30f, .touch = 0.01f},
    {"PLUCKPAD 2", {30, 20, 0, 50, 0, 20, 62, 0, 3, 8, 0, 0, 0, 4, 0, 9},
     3, {W_PULSE12, W_HARM1, W_SQUARE, 0}, 0.05f, 0.0f, 6.0f, 480.0f, 0.90f,
     0.62f, 0.20f, 0.20f, 0.0f, 0.02f, 1.66f, 0, {36, 43, 51, 0}, 0.75f, 26.0f, .lvl = {1.0f, 0.57f, 0.0f},
     .oe = {PLUCK(1.02f), PAD(0.90f)}, .penv = 1.8f, .penv_s = 0.5f, .step = 4, .ftype = 1, .wander = 0.25f, .touch = 0.01f},
    /* PluckPad0 Rain, PluckPad1 Drift, PluckPad2 Bloom: slower and sparser, the tone and the pluck never twice the same */
    {"PLUCK RAIN", {30, 25, 0, 50, 0, 50, 66, 0, 11, 10, 25, 15, 0, 1, 1, 14},
     3, {W_TRI, W_SAW, W_PULSE25, 0}, 0.10f, 0.0f, 5.0f, 460.0f, 0.80f,
     0.52f, 0.30f, 0.12f, 0.9f, 0.02f, 5.0f, 0, {48, 55, 62, 64}, 1.28f, 26.0f,
     .sub_semi = -12.0f, .lvl = {1.0f, 0.55f, 0.35f}, .oe = {PLUCK(2.60f), PAD(1.20f), PAD(1.20f)}, .penv = 1.8f, .penv_s = 1.1f,
     .oct = 3, .chance = 80, .single = 1, .verb = 2, .wander = 0.55f, .touch = 0.01f},
    {"PLUCK DRIFT", {25, 40, 0, 50, 0, 45, 60, 0, 6, 4, 20, 20, 2, 3, 0, 14},
     4, {W_TRI, W_PULSE25, W_SAW, W_VOX}, 0.0f, 0.0f, 6.0f, 640.0f, 0.80f,
     0.24f, 0.30f, 0.15f, 0.8f, 0.02f, 4.5f, 0, {50, 57, 64, 0}, 0.89f, 48.0f,
     .sub_semi = -12.0f, .sub_w = W_SAW, .lvl = {0.72f, 0.42f, 0.24f}, .oe = {PLUCK(2.40f), PAD(2.80f), PAD(2.80f)}, .penv = 1.2f, .penv_s = 0.9f,
     .oct = 3, .step = 4, .chance = 85, .ftype = 1, .wander = 0.80f, .touch = 0.01f},
    {"PLUCK BLOOM", {40, 20, 0, 50, 0, 45, 68, 0, 9, 8, 0, 0, 0, 4, 0, 12},
     3, {W_PULSE12, W_HARM1, W_SQUARE, 0}, 0.05f, 0.0f, 6.0f, 480.0f, 0.90f,
     0.62f, 0.25f, 0.15f, 0.7f, 0.02f, 4.0f, 0, {48, 55, 63, 0}, 0.74f, 52.0f, .lvl = {1.0f, 0.57f, 0.0f},
     .oe = {PLUCK(1.30f), PAD(1.60f)}, .penv = 1.8f, .penv_s = 0.7f, .oct = 3, .chance = 80, .ftype = 1, .verb = 3, .wander = 0.45f, .touch = 0.01f},
    /* FM 1: a struck sine, its FM dying away over nine seconds */
    {"FM 1", {30, 15, 0, 50, 0, 40, 40, 0, 7, 20, 20, 20, 4, 4, 0, 12},
     3, {W_SINE, W_HARM1, W_HARM2, 0}, 0.0f, 0.0f, 2.0f, 1370.0f, 0.70f,
     0.40f, 0.25f, 0.30f, 0.0f, 0.01f, 1.20f, 0, {40, 47, 54, 57}, 0.76f, 26.0f, PLAIN,       /* E2 B2 F#3 A3 */
     .fm = 0.34f, .fm_ratio = 2.0098f, .fm_rise = 0.01f, .fm_fall = 4.0f, .oe = {{0.0f, 1.53f, 0.36f}, {0.0f, 1.53f, 0.36f}},
     .vib = 4.0f, .vib_hz = 5.2f, .single = 1, .ftype = 1, .wander = 0.15f, .touch = 0.005f},
    {"FM DRIFT", {35, 15, 0, 50, 0, 48, 60, 0, 11, 8, 25, 15, 4, 3, 0, 14},
     3, {W_SINE, W_HARM1, W_HARM2, 0}, 0.0f, 0.0f, 2.0f, 1300.0f, 0.70f,
     0.40f, 0.30f, 0.15f, 1.0f, 0.02f, 4.0f, 0, {40, 47, 54, 57}, 0.73f, 42.0f, PLAIN,
     .fm = 0.30f, .fm_ratio = 2.0098f, .fm_rise = 0.05f, .fm_fall = 7.0f, .oe = {{0.0f, 3.0f, 0.30f}, {0.0f, 3.0f, 0.30f}},
     .vib = 5.0f, .vib_hz = 3.4f, .chance = 85, .single = 1, .ftype = 1, .verb = 3, .wander = 0.60f, .touch = 0.01f},
    /* StepLFO Garden: a melody of its own, each note opening the filter */
    {"STEP GARDEN", {30, 25, 0, 50, 0, 50, 50, 0, 5, 40, 10, 60, 0, 1, 1, 12},
     3, {W_TRI, W_SAW, W_PULSE25, 0}, 0.15f, 0.0f, 5.0f, 520.0f, 0.90f,
     0.50f, 0.25f, 0.20f, 0.8f, 0.02f, 1.4f, 0, {48, 55, 60, 0}, 1.01f, 40.0f, PLAIN,
     .penv = 2.6f, .penv_s = 0.35f, .oe = {{0.0f, 1.8f, 0.45f}, {0.0f, 1.8f, 0.45f}}, .oct = 3, .wander = 0.35f, .touch = 0.01f},
    /* Anadon: a ring modulator over a square two octaves down, a short bright knock on every note */
    {"ANADON", {40, 25, 0, 50, 0, 40, 45, 0, 8, 35, 0, 0, 0, 4, 0, 7},
     3, {W_HARM1, W_VOX, W_PULSE12, 0}, 0.05f, 0.0f, 3.0f, 260.0f, 0.60f,
     0.486f, 0.25f, 0.37f, 0.5f, 0.02f, 1.5f, 0, {36, 43, 48, 0}, 0.54f, 36.0f,
     .fm = 0.20f, .fm_ratio = 0.7491f, .fm_rise = 0.05f, .sub_semi = -12.0f, .sub_w = W_SQUARE, .lvl = {0.60f, 0.60f, 0.55f},
     .penv = 2.8f, .penv_s = 0.45f, .single = 1, .ftype = 1, .wander = 0.30f, .touch = 0.01f},
    {"ANADON RAIN", {50, 25, 8, 50, 0, 50, 62, 0, 7, 15, 20, 20, 0, 4, 0, 9},
     3, {W_HARM1, W_VOX, W_PULSE12, 0}, 0.05f, -5.0f, 3.0f, 371.0f, 0.60f,
     0.66f, 0.25f, 0.47f, 0.9f, 0.04f, 3.0f, 0, {48, 55, 60, 0}, 0.44f, 50.0f,
     .fm = 0.16f, .fm_ratio = 0.7491f, .fm_rise = 0.4f, .sub_semi = -12.0f, .sub_w = W_SQUARE, .lvl = {0.58f, 0.36f, 0.42f},
     .fade = {0.40f, 0.40f, 0.35f}, .fade_hz = {0.37f, 0.38f, 0.33f}, .penv = 2.4f, .penv_s = 0.6f, .oct = 3, .chance = 85, .single = 1, .ftype = 1, .wander = 0.45f, .touch = 0.02f},
    /* Chaos 1: rough and wide, noise in it, the filter shutting on every note and opening again */
    {"CHAOS", {40, 40, 32, 50, 0, 55, 62, 0, 7, 0, 25, 15, 2, 4, 0, 11},
     3, {W_SAW, W_PULSE25, W_VOX, 0}, 0.10f, -5.0f, 12.0f, 900.0f, 0.60f,
     0.46f, 0.30f, 0.80f, 1.2f, 0.05f, 3.5f, 0, {38, 45, 48, 55}, 0.44f, 44.0f,
     .fm = 0.10f, .fm_ratio = 1.4142f, .fm_rise = 1.5f, .sub_semi = -12.0f, .lvl = {0.80f, 0.65f, 0.60f}, .penv = -2.0f, .penv_s = 0.30f, .surf = 0.6f,
     .step = 3, .ftype = 1, .wander = 0.70f, .touch = 0.03f},
    /* Klang1: two partials struck, a soft tone rising behind them */
    {"KLANG", {35, 20, 0, 50, 0, 38, 52, 0, 7, 15, 25, 20, 0, 1, 1, 14},
     3, {W_HARM1, W_SINE, W_HARM2, 0}, 0.10f, 12.0f, 3.0f, 780.0f, 0.80f,
     0.50f, 0.25f, 0.40f, 0.0f, 0.01f, 1.40f, 0, {48, 55, 62, 64}, 0.72f, 26.0f,
     .semi = -12.0f, .fm = 0.18f, .fm_ratio = 2.7565f, .fm_rise = 0.01f, .fm_fall = 1.6f, .sub_semi = -7.0f, .lvl = {1.0f, 0.55f, 0.50f},
     .oe = {PLUCK(1.28f), PAD(0.45f), PLUCK(3.32f)}, .penv = 2.4f, .penv_s = 0.61f, .oct = 3, .chance = 85, .single = 1, .ftype = 1, .wander = 0.25f, .touch = 0.01f},
    /* Tide: a breath of 27 s through a dark saw */
    {"TIDE", {30, 20, 6, 50, 0, 20, 58, 0, 0, 8, 0, 0, 2, 1, 0, 9},
     3, {W_SAW, W_PULSE25, W_VOX, 0}, 0.0f, 0.0f, 8.0f, 520.0f, 0.60f,
     0.22f, 0.30f, 0.10f, 1.9f, 4.09f, 9.0f, 0, {38, 45, 50, 57}, 1.70f, 27.0f,
     .sub_semi = -12.0f, .lvl = {0.90f, 0.70f, 0.18f}, .tide = 0.45f, .wander = 0.30f, .touch = 0.15f},
    /* Heartwood: low, close and wooden */
    {"HEARTWOOD", {15, 25, 4, 50, 0, 12, 42, 0, 0, 8, 0, 0, 7, 3, 0, 9},
     3, {W_SINE, W_HARM1, W_SAW, 0}, 0.20f, 0.0f, 5.0f, 360.0f, 0.70f,
     0.16f, 0.25f, 0.10f, 1.5f, 4.09f, 9.0f, 0, {43, 50, 55, 58}, 1.70f, 56.0f,                /* G2 D3 G3 Bb3 */
     .sub_semi = -12.0f, .lvl = {0.90f, 0.80f, 0.22f}, .trem = 0.18f, .trem_hz = 0.26f, .verb = 1, .wander = 0.35f, .touch = 0.12f},
    /* Glass Wind: thin and high, a fifth above itself */
    {"GLASS WIND", {25, 30, 10, 50, 0, 40, 70, 0, 6, 0, 30, 0, 4, 0, 0, 14},
     3, {W_SINE, W_HARM2, W_HARM1, 0}, 0.05f, 7.0f, 4.0f, 2600.0f, 0.40f,
     0.30f, 0.30f, 0.15f, 1.0f, 2.56f, 8.0f, 0, {52, 59, 64, 71}, 1.16f, 18.0f, .lvl = {0.90f, 0.55f, 0.0f},
     .fm = 0.08f, .fm_ratio = 3.0131f, .fm_rise = 5.0f, .step = 4, .single = 1, .verb = 4, .oct = 3, .wander = 0.60f, .touch = 0.10f},

    /* ---- drones and scenes from bank G */
    {"LANTERNS", {20, 10, 0, 50, 0, 45, 62, 0, 11, 10, 20, 10, 9, 1, 1, 14},
     3, {W_SINE, W_HARM1, W_HARM2, 0}, 0.0f, 0.0f, 2.0f, 2300.0f, 0.60f,
     0.20f, 0.20f, 0.20f, 1.0f, 0.01f, 3.0f, 0, {57, 64, 69, 73}, 1.70f, 48.0f, PLAIN,        /* A3 E4 A4 C#5 */
     .fm = 0.22f, .fm_ratio = 3.5065f, .fm_rise = 0.01f, .fm_fall = 1.1f, .oe = {PLUCK(3.6f), PLUCK(3.6f)}, .chance = 80, .single = 1, .ftype = 1, .oct = 3, .wander = 0.25f, .touch = 0.005f},
    {"EMBER", {30, 25, 0, 50, 0, 45, 48, 0, 5, 45, 10, 45, 4, 4, 0, 12},
     3, {W_SQUARE, W_PULSE25, W_SAW, 0}, 0.10f, 0.0f, 6.0f, 560.0f, 0.70f,
     0.36f, 0.30f, 0.25f, 0.9f, 0.01f, 1.28f, 0, {40, 47, 52, 55}, 1.67f, 32.0f, PLAIN,
     .penv = 1.6f, .penv_s = 0.40f, .oe = {{0.0f, 1.2f, 0.25f}, {0.0f, 1.2f, 0.25f}}, .wander = 0.35f, .touch = 0.01f},
    /* Cloud Chamber: mostly air, through a band */
    {"CLOUD", {25, 40, 78, 50, 0, 30, 74, 0, 0, 10, 15, 0, 5, 0, 0, 9},
     3, {W_TRI, W_VOX, W_HARM2, 0}, 0.10f, 0.0f, 6.0f, 700.0f, 0.60f,
     0.40f, 0.35f, 0.10f, 1.2f, 8.19f, 14.0f, 0, {41, 48, 55, 57}, 0.57f, 60.0f, .lvl = {0.45f, 0.45f, 0.0f},
     .ftype = 3, .surf = 0.7f, .single = 1, .verb = 2, .wander = 0.70f, .touch = 0.30f},
    {"CHOIR", {15, 72, 14, 50, 0, 25, 64, 0, 0, 10, 0, 0, 9, 3, 0, 9},
     3, {W_TRI, W_HARM1, W_VOX, 0}, 0.20f, 0.0f, 9.0f, 1500.0f, 0.40f,
     0.24f, 0.30f, 0.10f, 1.6f, 2.56f, 8.19f, 0, {45, 52, 57, 60}, 1.44f, 50.0f, .lvl = {0.90f, 0.70f, 0.0f},
     .vib = 7.0f, .vib_hz = 4.8f, .trem = 0.12f, .trem_hz = 0.11f, .verb = 3, .wander = 0.45f, .touch = 0.15f},
    /* the binaural ones: a pure pair, a few hertz apart */
    {"SOLAR WIND", {45, 30, 22, 50, 51, 15, 66, 0, 0, 8, 0, 0, 0, 4, 0, 9},
     3, {W_HARM1, W_HARM2, W_VOX, 0}, 0.10f, 0.0f, 3.0f, 760.0f, 0.60f,
     0.34f, 0.45f, 0.12f, 1.8f, 6.14f, 15.0f, 0, {36, 48, 55, 0}, 1.25f, 70.0f,
     .fm = 0.14f, .fm_ratio = 2.4142f, .fm_rise = 8.0f, .sub_semi = -12.0f, .lvl = {0.80f, 0.80f, 0.15f}, .surf = 0.8f, .single = 1, .verb = 2, .wander = 0.70f, .touch = 0.30f},
    {"DEEP WATER", {35, 15, 8, 50, 49, 30, 66, 0, 0, 8, 0, 0, 2, 4, 0, 9},
     3, {W_SINE, W_TRI, W_HARM1, 0}, 0.20f, 0.0f, 4.0f, 330.0f, 0.60f,
     0.42f, 0.45f, 0.08f, 1.0f, 5.12f, 12.0f, 0, {38, 45, 53, 0}, 0.92f, 58.0f, PLAIN,        /* D2 A2 F3 */
     .vib = 9.0f, .vib_hz = 0.07f, .single = 1, .verb = 5, .wander = 0.60f, .touch = 0.25f},
    {"SUMMER NIGHT", {15, 20, 26, 50, 58, 18, 48, 0, 0, 10, 0, 0, 9, 1, 0, 9},
     3, {W_TRI, W_HARM1, W_SINE, 0}, 0.0f, 0.0f, 3.0f, 1700.0f, 0.40f,
     0.20f, 0.30f, 0.30f, 0.9f, 4.09f, 10.0f, 0, {45, 52, 57, 61}, 1.09f, 50.0f, PLAIN,
     .surf = 0.5f, .single = 1, .verb = 3, .wander = 0.40f, .touch = 0.15f},
    {"LAVA FLOW", {40, 35, 30, 50, 37, 10, 52, 0, 0, 6, 0, 0, 0, 5, 0, 7},
     3, {W_SAW, W_SQUARE, W_PULSE25, 0}, 0.05f, 0.0f, 8.0f, 380.0f, 0.50f,
     0.36f, 0.40f, 0.10f, 1.5f, 8.19f, 15.0f, 0, {36, 43, 48, 0}, 1.70f, 74.0f,
     .sub_semi = -12.0f, .sub_w = W_SQUARE, .lvl = {0.80f, 0.80f, 0.10f}, .surf = 0.7f, .vib = 14.0f, .vib_hz = 0.03f, .single = 1, .verb = 5, .wander = 0.50f, .touch = 0.30f},
    /* Ionosphere: a receiver's band, with heterodynes */
    {"IONOSPHERE", {45, 40, 40, 50, 51, 25, 58, 0, 6, 10, 30, 0, 9, 4, 0, 12},
     3, {W_PULSE12, W_HARM2, W_SINE, 0}, 0.10f, 0.0f, 3.0f, 900.0f, 0.40f,
     0.45f, 0.35f, 0.45f, 0.8f, 4.09f, 9.0f, 0, {45, 52, 59, 0}, 0.28f, 30.0f, .lvl = {0.55f, 0.55f, 0.0f},
     .fade = {0.40f, 0.40f}, .fade_hz = {0.15f, 0.15f}, .step = 4, .ftype = 3, .surf = 0.5f, .single = 1, .wander = 0.60f, .touch = 0.15f},
    /* Healing Bowls: three partials of a struck bowl, the upper two dying first */
    {"BOWLS", {10, 5, 0, 50, 0, 15, 66, 0, 7, 0, 10, 10, 0, 1, 1, 9},
     3, {W_SINE, W_HARM1, W_HARM2, 0}, 0.0f, 17.13f, 2.0f, 3000.0f, 0.50f,
     0.05f, 0.15f, 0.10f, 0.0f, 0.02f, 8.0f, 0, {48, 55, 60, 64}, 1.70f, 40.0f,
     .sub_semi = 28.54f, .lvl = {1.0f, 0.30f, 0.12f}, .oe = {{0.0f, 14.0f, 0.0f}, {0.0f, 8.0f, 0.0f}, {0.0f, 3.5f, 0.0f}},
     .trem = 0.22f, .trem_hz = 0.70f, .step = 3, .chance = 80, .single = 1, .verb = 2, .oct = 3, .wander = 0.05f, .touch = 0.01f},
    /* Euphoria: every voice swells for a minute, each in its turn */
    {"EUPHORIA", {25, 40, 0, 50, 0, 30, 68, 0, 0, 12, 10, 0, 2, 1, 0, 11},
     3, {W_SAW, W_PULSE25, W_VOX, 0}, 0.05f, 0.0f, 14.0f, 1700.0f, 0.50f,
     0.24f, 0.25f, 0.15f, 3.0f, 3.07f, 8.19f, 0, {50, 57, 62, 66}, 1.63f, 46.0f, PLAIN,
     .tide = 0.60f, .verb = 4, .wander = 0.35f, .touch = 0.12f},
    {"GRIEF", {15, 62, 6, 50, 0, 25, 62, 0, 7, 0, 5, 20, 2, 3, 0, 9},
     3, {W_TRI, W_HARM1, W_VOX, 0}, 0.10f, 0.0f, 5.0f, 640.0f, 0.60f,
     0.18f, 0.25f, 0.10f, 1.8f, 2.4f, 7.0f, 0, {50, 57, 65, 72}, 1.37f, 76.0f,
     .sub_semi = -12.0f, .lvl = {0.90f, 0.70f, 0.18f}, .vib = 5.0f, .vib_hz = 4.8f, .trem = 0.15f, .trem_hz = 0.08f, .oct = 3, .step = 3, .verb = 1, .wander = 0.30f, .touch = 0.15f},
    {"AWESTRUCK", {40, 40, 6, 50, 0, 28, 82, 0, 0, 10, 20, 0, 0, 0, 0, 14},
     4, {W_SINE, W_HARM2, W_VOX, W_PULSE12}, 0.0f, 0.0f, 7.0f, 1400.0f, 0.50f,
     0.32f, 0.40f, 0.12f, 2.4f, 8.19f, 18.0f, 0, {36, 43, 50, 57}, 1.11f, 64.0f,
     .fm = 0.08f, .fm_ratio = 1.0040f, .fm_rise = 12.0f, .sub_semi = -12.0f, .lvl = {0.90f, 0.80f, 0.22f}, .scan_s = 41.0f, .tide = 0.35f, .single = 1, .verb = 2, .wander = 0.70f, .touch = 0.25f},
    {"LOVE", {10, 78, 5, 50, 0, 22, 56, 0, 0, 14, 0, 0, 5, 1, 0, 9},
     3, {W_SINE, W_TRI, W_VOX, 0}, 0.10f, 0.0f, 5.0f, 900.0f, 0.60f,
     0.14f, 0.25f, 0.15f, 1.0f, 3.07f, 9.21f, 0, {41, 48, 57, 64}, 1.70f, 26.0f,              /* F2 C3 A3 E4 */
     .sub_semi = -12.0f, .lvl = {0.85f, 0.75f, 0.18f}, .vib = 8.0f, .vib_hz = 5.0f, .tide = 0.25f, .verb = 1, .wander = 0.25f, .touch = 0.12f},
    /* Stress Release: surf at six breaths a minute, all the voices together */
    {"SURF", {10, 10, 46, 50, 0, 10, 56, 0, 0, 5, 0, 0, 5, 1, 1, 9},
     3, {W_SINE, W_TRI, W_HARM1, 0}, 0.20f, 0.0f, 3.0f, 620.0f, 0.50f,
     0.08f, 0.20f, 0.10f, 1.3f, 5.12f, 12.0f, 0, {41, 48, 53, 57}, 1.10f, 10.0f, PLAIN,
     .tide = 0.30f, .surf = 1.0f, .together = 1, .single = 1, .wander = 0.15f, .touch = 0.20f},
    /* Shame Release: hidden, then open, over a minute */
    {"OPENING", {20, 45, 8, 50, 20, 25, 72, 0, 0, 8, 10, 0, 4, 1, 0, 9},
     3, {W_TRI, W_HARM1, W_VOX, 0}, 0.10f, 0.0f, 10.0f, 1500.0f, 0.50f,
     0.18f, 0.35f, 0.20f, 3.2f, 4.09f, 10.0f, 0, {40, 47, 56, 0}, 1.70f, 66.0f, PLAIN,        /* E2 B2 G#3 */
     .tide = 0.35f, .together = 1, .verb = 3, .wander = 0.40f, .touch = 0.20f},
};
#define NPATCH (sizeof PATCH / sizeof PATCH[0])
