/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: what turns the keys and the MOOD into notes. It is apart from the patch (the sound) and from the MOOD
 * (which notes there are). THE KEYS always play, over whatever else sounds. THE GENERATOR runs while PLAY is on: DRONE
 * holds the mood's chord, the others step through the open notes at the tapped tempo, over a held root.
 * All of it runs in the audio interrupt; the panel's keys come through a queue. */
#pragma once

/* ------------------------------------------------------------ the keys --- */
static int audible(const voice_t *v, uint32_t i) { return v->env > 0.0005f && (v->key || i >= NG || eng.run > 0.01f); }
/* not to be had for nothing: it sounds, or a key struck it so lately that it is still silent (the notes of one chord come in one block) */
static int taken(const voice_t *v, uint32_t i) { return audible(v, i) || (v->key && v->st == V_ON && v->age < 0.5f); }
static void key_start(uint32_t note, uint32_t vel)
{
    uint32_t i, best = 0, busy = 0;
    float score, low = 1e9f;
    voice_t *v;
    for (i = 0; i < NV; i++)
        busy += taken(&eng.vc[i], i) != 0;
    for (i = 0; i < NV; i++) {
        v = &eng.vc[i];
        if (v->key && taken(v, i) && (uint32_t)(v->to + 0.5f) == note)
            score = -1.0f;               /* the same note again */
        else if (!taken(v, i))
            score = busy >= eng.cap ? 1e8f : i >= NG ? 0.0f : 0.1f + 0.01f * (float)(NG - i);
        else if (v->key)                 /* one let go, the quietest; last of all one still held, the oldest */
            score = v->st != V_ON ? 0.2f + v->env : 1e4f - (float)(eng.clock - v->born);
        else                             /* the generator's, its root last */
            score = i ? 2.0f + v->env : 4.0f;
        if (score < low) {
            low = score;
            best = i;
        }
    }
    v = &eng.vc[best];
    if (!audible(v, best))
        v->env = 0.0f;
    v->vel_to = 0.45f + 0.55f * (float)vel / 127.0f;
    if (v->env < 0.02f) {                /* from silence: every sound starts at its beginning */
        v->vel = v->vel_to;
        v->rise = 0.0f;
        for (i = 0; i < 3u; i++)
            v->fade[i].v = v->fade[i].to = 0.0f;
        if (PATCH[eng.patch].heart <= 0.0f)
            v->loop = 0.0f;
    }
    v->to = v->note = (float)note;       /* no slide between keys */
    v->age = 0.0f;
    v->st = V_ON;
    v->key = 1;
    v->next = -1;
    v->born = ++eng.clock;
}
static void key_event(uint32_t note, uint32_t vel)   /* audio interrupt; vel 0: let go */
{
    uint32_t i;
    note &= 127u;
    if (vel) {
        if (eng.down[note] == 255u)
            return;
        eng.down[note]++;                /* (the panel and MIDI may hold the same note) */
        key_start(note, vel);
    } else if (eng.down[note] && !--eng.down[note])
        for (i = 0; i < NV; i++)
            if (eng.vc[i].key && eng.vc[i].st == V_ON && (uint32_t)(eng.vc[i].to + 0.5f) == note)
                eng.vc[i].st = V_OFF;
}
static void key_post(uint32_t note, uint32_t vel)    /* main loop: the panel's keys */
{
    uint8_t w = eng.kw;
    if ((uint8_t)(w - eng.kr) >= NKQ || (vel && (uint8_t)(w - eng.kr) >= NKQ - 8u))   /* (room kept for the releases) */
        return;
    eng.kq[w % NKQ] = (uint16_t)(note | vel << 8);
    __asm__ volatile("" ::: "memory");
    eng.kw = (uint8_t)(w + 1u);
}

/* ------------------------------------------------------- the sequences --- */
static const float STEP[NSTEP] = {16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f};   /* beats a note */
static uint32_t seq_notes(uint8_t up[37])    /* the open notes, low to high, steps over the root */
{
    const scale_t *sc = &mood.sc;
    uint8_t is[37] = {0};
    uint32_t i, n = 0, open = scale_open(sc, mood.size);
    for (i = 0; i < open; i++)
        is[sc->s[i]] = 1;
    for (i = 0; i < 37u; i++)
        if (is[i])
            up[n++] = (uint8_t)i;
    return n;
}
static float reach(void) { return 0.2f + 0.8f * eng.v[P_LEAP]; }   /* how far the drone and DRIFT go: with LEAP, all the way */
/* DRONE's ACTIVITY past the middle: notes grow shorter still, to 0.3 of their length, and past 80 the root moves as well */
static float note_life(void) { return 1.0f - 1.4f * fm_maxf(0.0f, eng.v[P_ACTIVITY] - 0.5f); }
static int root_moves(void) { return eng.p[P_ACTIVITY] > 80u; }
static float bass_level(void)            /* the held root: none, its usual level at 50, 4 dB more at 100 */
{
    const float b = eng.v[Q_BASS];
    return b <= 0.5f ? 2.0f * b : 1.0f + 1.2f * (b - 0.5f);
}
static void loop_clear(void)
{
    uint32_t i;
    for (i = 0; i < NLOOP; i++)
        eng.loop[i] = eng.hold[i] = LP_NONE;
    eng.loop_at = eng.hold_at = 0;
}
/* TIDES: up to seven notes, spread over the open ones, each coming back after its own number of steps */
static const uint8_t TIDE[7] = {7, 9, 11, 13, 16, 19, 23}, TIDE0[7] = {0, 3, 5, 8, 10, 12, 14};
static void pattern_clear(void)
{
    eng.pat.steps = 0;
    eng.pat.k = eng.pat.left = eng.pat.on = eng.pat.due = eng.pat.bells = 0;
}
static void pattern_step(void)           /* every step, played or not: the tides run on */
{
    uint32_t i;
    for (i = 0; i < 7u; i++)
        if (eng.pat.steps >= TIDE0[i] && (eng.pat.steps - TIDE0[i]) % TIDE[i] == 0u)
            eng.pat.due |= (uint8_t)(1u << i);
    eng.pat.steps++;
}
static int32_t bells(int32_t n)          /* change ringing, plain hunt: every bell once a row, neighbors changing places between rows */
{
    const uint32_t m = n < 6 ? 4u : 6u;
    uint8_t *row = eng.pat.row, b;
    uint32_t i;
    if (eng.pat.bells != m) {            /* rounds: from the highest down */
        for (i = 0; i < m; i++)
            row[i] = (uint8_t)i;
        eng.pat.bells = (uint8_t)m;
        eng.pat.k = eng.pat.left = eng.pat.on = 0;
    }
    if (eng.pat.left) {                  /* the ringers' breath, after every second row */
        eng.pat.left = 0;
        return -1;
    }
    b = row[eng.pat.k++];
    if (eng.pat.k == m) {
        for (i = eng.pat.on; i + 1u < m; i += 2u) {
            uint8_t x = row[i];
            row[i] = row[i + 1u];
            row[i + 1u] = x;
        }
        eng.pat.k = 0;
        eng.pat.left = eng.pat.on;
        eng.pat.on ^= 1u;
    }
    return (int32_t)((m - 1u - b) * (uint32_t)(n - 1) / (m - 1u));
}
/* WALK, DRIFT and RANDOM draw the next note by odds, and the knobs move the odds. LEAP: larger steps. HISTORY: how much
 * the choice hangs on the last steps, first by odds (the notes heard, and most of all what followed this note before),
 * from its middle up by repeating (loop_again). CHANCE, as the rests grow: the root and the 5, so that what is left still says where home is. */
static int32_t seq_odds(uint32_t mode, int32_t at, const uint8_t *up, int32_t n)
{
    const float leap = eng.v[P_LEAP], home = 3.0f * (1.0f - eng.v[Q_CHANCE]), held = fm_minf(1.0f, 2.0f * eng.v[P_HISTORY]), past = 5.0f * held * held;
    const float far = mode == SQ_DRIFT ? fm_exp2f(-1.0f / (0.5f + 3.5f * reach())) : leap;
    float w[37], mem[37] = {0}, sum = 0.0f, u;
    int32_t i, k, d, was = -1;
    if (at < 0 && mode != SQ_RANDOM) {   /* from the root an octave up, or just under it */
        for (i = 0, k = 0; i < n; i++)
            if (up[i] <= 12u)
                k = i;
        return k;
    }
    for (k = 1; k < (int32_t)NLOOP; k++) {   /* the steps before this one, the oldest first */
        const int32_t x = eng.loop[(eng.slot + (uint32_t)k) % NLOOP];
        if (x < 0)
            continue;
        i = clamp(x & 255, 0, n - 1);
        mem[i] = fm_maxf(mem[i], was == at && i != at ? 5.0f : 1.0f);   /* (heard or not, never how often: or one note takes over) */
        was = i;
    }
    for (i = 0; i < n; i++) {
        d = at < 0 ? 0 : i > at ? i - at : at - i;
        if (mode == SQ_WALK)             /* the same, one up, one down, a third each; at an end the step off it stays */
            w[i] = d > 1 ? far > 0.001f ? fm_powf(far, (float)(d - 1)) : 0.0f : !d && (i == 0 || i == n - 1) ? 2.0f : 1.0f;
        else if (mode == SQ_DRIFT)       /* any other note, the nearer the likelier */
            w[i] = d ? fm_powf(far, (float)d) : 0.0f;
        else                             /* any note; with LEAP the farther the likelier */
            w[i] = at < 0 ? 1.0f : 1.0f - leap + leap * 2.0f * (float)d / (float)(n - 1);
        if (up[i] % 12u == 0u || up[i] % 12u == 7u)
            w[i] *= 1.0f + home;
        w[i] *= 1.0f + past * mem[i];
        sum += w[i];
    }
    u = rnd01() * sum;
    for (i = 0; i < n; i++)
        if (w[i] > 0.0f && (u -= w[i]) <= 0.0f)
            return i;
    return clamp(at, 0, n - 1);          /* (rounding) */
}
static int32_t seq_next(uint32_t mode, int32_t at, const uint8_t *up, int32_t n)   /* the next place, 0 .. n - 1; -1: a rest */
{
    int32_t i;
    if (at >= n)
        at = n - 1;
    switch (mode) {
    case SQ_UP: return at + 1 >= n ? 0 : at + 1;
    case SQ_DOWN: return at <= 0 ? n - 1 : at - 1;
    case SQ_UPDOWN:                      /* 1 2 3 4 3 2 */
        if (at < 0 || (eng.dir < 0 && at == 0))
            eng.dir = 1;
        else if (eng.dir > 0 && at == n - 1)
            eng.dir = -1;
        return at + eng.dir;
    case SQ_UPDOWN2:                     /* 1 2 3 4 4 3 2 1 */
        if (at < 0)
            eng.dir = 1;
        else if (at + eng.dir < 0 || at + eng.dir >= n) {
            eng.dir = (int8_t)-eng.dir;
            return at;
        }
        return at + eng.dir;
    case SQ_WALK: case SQ_DRIFT: case SQ_RANDOM: return seq_odds(mode, at, up, n);
    case SQ_PENDULUM:                    /* 1 9 2 8 3 7 4 6 5 */
        i = eng.pat.k % n;
        eng.pat.k = (uint8_t)((i + 1) % n);
        return i & 1 ? n - 1 - i / 2 : i / 2;
    case SQ_CASCADE:                     /* 3 to 6 notes falling from the upper half, then 2 to 5 rests */
        if (eng.pat.left) {
            eng.pat.left--;
            return -1;
        }
        if (!eng.pat.k || at <= 0) {
            eng.pat.k = (uint8_t)(3u + dice() % 4u);
            at = n - (int32_t)(dice() % (uint32_t)(n / 2));
        }
        if (!--eng.pat.k || at <= 1)
            eng.pat.k = 0, eng.pat.left = (uint8_t)(2u + dice() % 4u);
        return at - 1;
    case SQ_TIDES: {
        const int32_t m = n < 7 ? n : 7;
        for (i = 0; i < m; i++)
            if (eng.pat.due >> i & 1u) {
                eng.pat.due &= (uint8_t)~(1u << i);
                return i * (n - 1) / (m - 1);
            }
        eng.pat.due = 0;
        return -1;
    }
    case SQ_CHIMES:                      /* a gust of 4 to 12 steps, a lull of 6 to 17; the upper two thirds, never the same twice */
        if (!eng.pat.left) {
            eng.pat.on ^= 1u;
            eng.pat.left = (uint8_t)(eng.pat.on ? 4u + dice() % 9u : 6u + dice() % 12u);
        }
        eng.pat.left--;
        if (rnd01() > (eng.pat.on ? 0.75f : 0.06f))
            return -1;
        i = n / 3 + (int32_t)(dice() % (uint32_t)(n - n / 3));
        return i != at ? i : i + 1 < n ? i + 1 : i - 1;
    case SQ_BELLS: return bells(n);
    default: return 0;
    }
}
static int root_on(void) { return eng.p[Q_BASS] > 0u; }
static void seq_play(float step_s)       /* the next note, on the voice least missed */
{
    const patch_t *pt = &PATCH[eng.patch];
    uint8_t up[37];
    uint32_t i, best = NG, n = seq_notes(up);
    int32_t note, oct = 0;
    float score, low = 1e9f;
    voice_t *v;
    for (i = root_on() ? 1u : 0u; i < NG; i++) {
        v = &eng.vc[i];
        if (v->key)
            continue;
        score = v->st == V_ON ? 1e6f - (float)(eng.clock - v->born) : v->env;
        if (score < low) {
            low = score;
            best = i;
        }
    }
    if (eng.cue >= 0) {                  /* a step of the loop: the same place, in whatever scale there is now */
        eng.at = (int16_t)clamp(eng.cue & 255, 0, (int32_t)n - 1);
        oct = (eng.cue >> 8) - 1;
    } else {
        const int32_t next = seq_next(eng.now, eng.at, up, (int32_t)n);
        if (next < 0)
            return;                      /* the pattern rests */
        eng.at = (int16_t)next;
        if (eng.p[P_LEAP] && !(eng.now >= SQ_WALK && eng.now <= SQ_RANDOM) && rnd01() < eng.v[P_LEAP]) {   /* LEAP: a note skipped (where there is an order), or an octave off */
            if (eng.now < SQ_WALK && dice() >> 16 & 1u)
                eng.at = (int16_t)seq_next(eng.now, eng.at, up, (int32_t)n);
            else
                oct = up[eng.at] < 12u || dice() >> 16 & 1u ? 1 : -1;
        }
        eng.loop[eng.slot] = (int16_t)(eng.at | (oct + 1) << 8);
    }
    note = note_fold(mood_base() + up[eng.at] + 12 * oct);
    eng.moved++;
#ifdef PLAT_HOST
    if (getenv("FM1_TRACE"))
        printf("  seq %u at %d of %u note %d step %u octave %d %s rests %u\n", eng.now, eng.at, n, (int)note, eng.slot, (int)oct, eng.cue >= 0 ? "again" : "new", eng.rested - 1u);
    eng.rested = 0;
#endif
    if (best == NG)
        return;                          /* the keys have them all */
    v = &eng.vc[best];
    v->to = v->note = (float)note;
    v->vel_to = 1.0f - 0.5f * eng.v[Q_LOOSE] * rnd01();
    v->age = 0.0f;
    if (v->env < 0.02f) {
        v->rise = 0.0f;
        v->vel = v->vel_to;
    }
    v->st = V_ON;
    v->next = -1;
    v->born = ++eng.clock;
    v->att = fm_minf(pt->attack, pt->touch + 0.25f * step_s);
    v->left = fm_maxf(0.08f, step_s * mix(2.5f, 0.2f, eng.v[P_ACTIVITY]));   /* ACTIVITY: long and joined, to short */
}
static float loop_again(void)            /* how likely a step is to repeat the one eight before */
{
    const float l = eng.v[P_HISTORY];
    return eng.now >= SQ_WALK && eng.now <= SQ_RANDOM ? 2.0f * l - 1.0f : l;   /* (these three: only from the middle up) */
}
static void clock_tick(void)             /* the beat, always; the sequence while PLAY is on */
{
    const float beat = (float)eng.bpm / 60.0f, step = STEP[eng.p[Q_STEP] % NSTEP];
    int32_t b;
    if (eng.tap) {                       /* a tap is a beat: the nearest one moves to it */
        eng.tap = 0;
        eng.pos = (float)(int32_t)(eng.pos + 0.5f);
    } else
        eng.pos += CTL_DT * beat;
    if (eng.pos >= 48.0f) {
        eng.pos -= 48.0f;
        eng.last_step = -1;
        eng.last_beat = -1;
    }
    b = (int32_t)eng.pos;
    if (b != eng.last_beat) {
        eng.last_beat = b;
        eng.beats++;
    }
    if (!eng.running || eng.now == SQ_DRONE) {
        eng.wait = -1.0f;
        eng.last_step = -2;              /* (the first note comes at once) */
        return;
    }
    b = (int32_t)(eng.pos / step + 0.0001f);
    if (b != eng.last_step) {
        eng.last_step = b;
        pattern_step();
        eng.rested++;
        eng.slot = eng.loop_at;
        eng.loop_at = (uint8_t)((eng.loop_at + 1u) % NLOOP);
        eng.cue = eng.loop[eng.slot];
        if (eng.cue == LP_NONE || !eng.p[P_HISTORY] || rnd01() >= loop_again() + 0.004f) {   /* a new step: a note or, by CHANCE, a rest */
            eng.cue = rnd01() < eng.v[Q_CHANCE] + 0.004f ? LP_NONE : LP_REST;
            eng.loop[eng.slot] = LP_REST;
        }
        if (eng.cue != LP_REST)
            eng.wait = 0.4f * eng.v[Q_LOOSE] * rnd01() * step / beat;
    }
    if (eng.wait >= 0.0f && (eng.wait -= CTL_DT) < 0.0f) {
        eng.wait = -1.0f;
        seq_play(step / beat);
    }
}

/* -------------------------------------------------------------- change --- */
static void player_tick(void)            /* every CTL samples, before the mood */
{
    uint32_t i;
    if (eng.quiet) {                     /* every key let go */
        for (i = 0; i < 128u; i++)
            eng.down[i] = 0;
        for (i = 0; i < NV; i++)
            if (eng.vc[i].key)
                eng.vc[i].st = V_OFF;
        eng.quiet = 0;
    }
    if (eng.running && !eng.was) {       /* PLAY: from the beginning */
        eng.at = -1;
        eng.loop_at = 0;
        pattern_clear();
        eng.dir = 1;
        eng.pos = 0.0f;                  /* on the beat */
        eng.last_beat = -1;
    }
    eng.was = eng.running;
    if (eng.p[P_PATTERN] != eng.now || root_on() != eng.rooted) {
        const int kind = (eng.p[P_PATTERN] == SQ_DRONE) != (eng.now == SQ_DRONE);
        if (eng.p[P_PATTERN] != eng.now) {
            loop_clear();                /* another pattern: a phrase of its own */
            pattern_clear();
        }
        eng.now = eng.p[P_PATTERN];
        eng.rooted = (uint8_t)root_on();
        if (kind || eng.now != SQ_DRONE)
            mood_build(0.5f);
    }
    while (eng.kr != eng.kw) {
        uint16_t e = eng.kq[eng.kr % NKQ];
        eng.kr = (uint8_t)(eng.kr + 1u);
        key_event(e & 127u, e >> 8);
    }
    for (i = 0; i < NG; i++) {           /* a voice the keys borrowed goes back to the generator once it has faded */
        voice_t *v = &eng.vc[i];
        if (v->key && v->st != V_ON && v->env < 0.004f) {
            v->key = 0;
            v->st = V_OFF;
            v->env = 0.0f;
            v->left = 0.3f + 0.7f * rnd01();
            if (v->next < 0 && (eng.now == SQ_DRONE || (!i && root_on())))
                v->next = (int16_t)drone_note(i);
        }
    }
    clock_tick();
}
