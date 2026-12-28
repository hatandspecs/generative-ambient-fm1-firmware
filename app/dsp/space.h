/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: the echo and the reverb, at half the rate (22.05 kHz). Written for this firmware.
 *
 * ECHO: two int16 lines, one a side, their time swung by two slow sines, a low-pass and a soft clip in the loop. How
 * much of each makes it TAPE, DIGITAL (none) or ANALOG (dark, warm). The repeats cross from side to side, less as the split rises.
 * REVERB: two banks of four delay lines, left and right, each mixed by a 4 x 4 Hadamard matrix; the banks are then
 * turned into each other by a rotation, which keeps the energy whatever its angle. At full split the angle is 0 and
 * nothing crosses, so each ear's tail holds only its own tone. Two lines a side are swung slowly. The kinds of reverb
 * are this one with other lengths, damping and swing; SHIMMER and ABYSS feed it its own tail an octave up or down. */
#pragma once
#define ECHO_N 33280u                    /* 1.5 s at 22.05 kHz */
#define FXN (CTL / 2u)
static int16_t ec_buf[2][ECHO_N] ENG_POOL;
#define RV_SPARE 168u                    /* room for the swing */
#define RV_LEN 21600u
static float rv_buf[RV_LEN] ENG_POOL;
static const uint16_t RV_N[2][4] = {{1801, 2339, 2749, 3187}, {1951, 2237, 2887, 3049}};   /* primes, 82 .. 145 ms */
#define RV_MOD 14.0f                     /* the swing with MOD at 50, samples, times the kind's own */
#define RV_MOST 150.0f                   /* and at 100, whatever the kind; under RV_SPARE */
#define AP_N 256u
#define PRE_N 2048u                      /* the pre-delay, 93 ms, and the pitch shifter's memory */
static int16_t pre_buf[2][PRE_N] ENG_POOL, sh_buf[2][PRE_N] ENG_POOL;
#define SH_W 1536.0f                     /* the shifter's window, samples */
typedef struct { const char *name; float len, t60, damp, swing, speed, pre, bend, feed; } verb_t;   /* bend: the shifter's ratio less 1 */
static const verb_t VERB[NVERB] = {
    {"HALL", 1.0f, 1.0f, 0.42f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    {"CHAMBER", 0.42f, 0.30f, 0.25f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f},
    {"VAST", 1.0f, 1.6f, 0.55f, 1.3f, 0.8f, 1700.0f, 0.0f, 0.0f},
    {"LUSH", 0.95f, 1.0f, 0.35f, 2.6f, 1.8f, 300.0f, 0.0f, 0.0f},
    {"SHIMMER", 1.0f, 1.1f, 0.30f, 1.0f, 1.0f, 600.0f, 1.0f, 0.9f},
    {"ABYSS", 1.0f, 1.3f, 0.55f, 1.2f, 0.7f, 600.0f, -0.5f, 0.9f},
};
typedef struct { const char *name; float lp, hp, wow, drive; } echo_t;
static const echo_t ECHO[NECHO] = {
    {"TAPE", 0.55f, 0.012f, 1.0f, 1.0f},
    {"DIGITAL", 0.97f, 0.004f, 0.0f, 0.0f},
    {"ANALOG", 0.27f, 0.020f, 0.35f, 1.7f},
};
/* the echo's time: 1.1 s, whatever the tempo, or a note length, halved until it fits the line */
static const char *const TIME[NTIME] = {"1.1 S", "1/16", "1/8T", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2"};
static const float TIME_BEATS[NTIME] = {0.0f, 0.25f, 1.0f / 3.0f, 0.5f, 2.0f / 3.0f, 0.75f, 1.0f, 1.5f, 2.0f};
static float time_of(uint32_t k)         /* s */
{
    float t = TIME_BEATS[k] * 60.0f / (float)eng.bpm;
    if (!k)
        return 1.1f;
    while (t > 1.45f)
        t *= 0.5f;
    return t;
}
/* the settings that differ at this tempo: a slow one, halved, is the same as a shorter one */
static uint32_t time_list(uint8_t list[NTIME])
{
    uint32_t k, i, n = 0;
    for (k = 0; k < NTIME; k++) {
        for (i = 1; i < n && fm_fabsf(time_of(list[i]) - time_of(k)) > 0.0005f; i++)
            ;
        if (!k || i >= n)
            list[n++] = (uint8_t)k;
    }
    return n;
}
static uint32_t time_place(const uint8_t *list, uint32_t n)   /* where the one chosen is, or the one it is the same as */
{
    const uint32_t k = eng.p[Q_TIME] % NTIME;
    uint32_t i;
    for (i = 1; k && i < n; i++)
        if (fm_fabsf(time_of(list[i]) - time_of(k)) <= 0.0005f)
            return i;
    return 0;
}
static float echo_time(void) { return time_of(eng.p[Q_TIME] % NTIME); }
static const uint8_t AP_D[2][2] = {{113, 241}, {131, 223}};

static struct {
    uint32_t ew;                         /* the echo's write */
    float et, et2, exf, eph1, eph2, elp[2], ehp[2];
    float *rl[2][4];                     /* the reverb's lines, their writes, low-passes, gains */
    uint32_t rw[2][4], cap[4][2];
    float rlp[2][4], rg[2][4], rph[2];
    float ap[2][2][AP_N];
    uint32_t apw;
    float dlp[2][2], hp[2], up[2];       /* the way down to half the rate, a low cut, the way up */
    uint32_t kind, prew;                 /* the reverb there is; the pre-delay's write */
    float duck, shp, shlp[2], shhp[2][2], feed;      /* it ducks while the kind changes; the shifter */
} sp;

static void space_init(void)
{
    uint32_t c, i, at = 0;
    for (c = 0; c < 2u; c++)
        for (i = 0; i < 4u; i++) {
            sp.rl[c][i] = rv_buf + at;
            sp.cap[i][c] = RV_N[c][i] + RV_SPARE;
            at += RV_N[c][i] + RV_SPARE;
        }
    sp.et = 1.0f * 22050.0f;
    sp.duck = 1.0f;
}
static inline float ec_read(const int16_t *b, float d)
{
    float p = (float)sp.ew - d, f;
    uint32_t i, j;
    if (p < 0.0f)
        p += (float)ECHO_N;
    i = (uint32_t)p;
    f = p - (float)i;
    if (i >= ECHO_N)
        i -= ECHO_N;
    j = i + 1u == ECHO_N ? 0u : i + 1u;
    return ((float)b[i] + ((float)b[j] - (float)b[i]) * f) * (1.0f / 16000.0f);
}
static inline float rv_read(uint32_t c, uint32_t i, float d)
{
    uint32_t cap = sp.cap[i][c], k, j;
    float p = (float)sp.rw[c][i] - d, f;
    if (p < 0.0f)
        p += (float)cap;
    k = (uint32_t)p;
    f = p - (float)k;
    if (k >= cap)
        k -= cap;
    j = k + 1u == cap ? 0u : k + 1u;
    return sp.rl[c][i][k] + (sp.rl[c][i][j] - sp.rl[c][i][k]) * f;
}

static inline float clean(float x)       /* as it is up to full scale, then bent: a digital line never wraps */
{
    float a = fm_fabsf(x);
    return a <= 1.0f ? x : (x > 0.0f ? 1.0f : -1.0f) * (1.0f + 0.9f * soft((a - 1.0f) * 1.1f));
}
static inline float pre_read(const int16_t *b, uint32_t w, float d)
{
    uint32_t i = (uint32_t)d;
    float f = d - (float)i, x = (float)b[(w - i) & (PRE_N - 1u)], y = (float)b[(w - i - 1u) & (PRE_N - 1u)];
    return (x + (y - x) * f) * (1.0f / 16000.0f);
}
static void space_run(float *l, float *r)   /* CTL frames, dry in, dry + wet out */
{
    const echo_t *ek = &ECHO[eng.p[Q_ECHO] % NECHO];
    const verb_t *vk;
    float echo = eng.v[P_ECHO], space = eng.v[P_SPACE], wan = 0.35f;
    float efb = 0.25f + 0.68f * echo, emix = echo * 0.9f, cross = 0.8f * (1.0f - eng.split);
    float dry = 1.0f - 0.75f * fm_maxf(0.0f, space - 0.5f) * 2.0f, wet = space * 0.85f;   /* the top of SPACE: nearly all wet */
    float t60;
    float th = 0.7f * (1.0f - eng.split), cs = fm_cosf(th), sn = fm_sinf(th);
    float damp, wow, etarget, sw[2], duck0, dduck, bend, win, swing, more;
    uint32_t c, i, n;
    duck0 = sp.duck;                     /* another kind: down, change, up again */
    if (sp.kind != eng.p[Q_VERB] % NVERB) {
        sp.duck -= sp.duck * 0.03f;
        if (sp.duck < 0.002f)
            sp.kind = eng.p[Q_VERB] % NVERB;
    } else
        sp.duck += (1.0f - sp.duck) * 0.015f;
    dduck = (sp.duck - duck0) / (float)FXN;
    vk = &VERB[sp.kind];
    damp = vk->damp;
    bend = vk->bend;
    t60 = vk->t60 * 1.5f * fm_exp2f(5.0f * space);     /* HALL: 1.5 .. 48 s; 12 s at 60 */
    /* the longer the tail, the more of itself it is fed: the feed shrinks with the energy a pass loses, so the loop stays under 1 */
    sp.feed += (vk->feed * fm_sqrtf(1.0f - fm_exp2f(-2.26f * vk->len / t60)) - sp.feed) * 0.02f;
    for (c = 0; c < 2u; c++)
        for (i = 0; i < 4u; i++)
            sp.rg[c][i] = fm_exp2f(-9.965784f * (float)RV_N[c][i] * vk->len / (t60 * 22050.0f)) * 0.5f;   /* (0.5: Hadamard's) */
    sp.eph1 += (float)FXN / 22050.0f * 0.37f;
    sp.eph2 += (float)FXN / 22050.0f * 1.9f;
    if (sp.eph1 >= 1.0f) sp.eph1 -= 1.0f;
    if (sp.eph2 >= 1.0f) sp.eph2 -= 1.0f;
    wow = (fm_sinf(6.2831853f * sp.eph1) * 26.0f + fm_sinf(6.2831853f * sp.eph2) * 5.0f) * (0.25f + 1.2f * wan) * ek->wow;
    etarget = fm_minf(echo_time() * 22050.0f + wow, (float)ECHO_N - 8.0f);
    if (ek->wow <= 0.0f && sp.exf <= 0.0f && fm_fabsf(etarget - sp.et) > 40.0f) {   /* digital: it jumps, crossfaded */
        sp.et2 = etarget;
        sp.exf = 0.0001f;
    }
    sp.rph[0] += (float)FXN / 22050.0f * 0.23f * vk->speed;
    sp.rph[1] += (float)FXN / 22050.0f * 0.41f * vk->speed;
    swing = RV_MOD * vk->swing * fm_minf(1.0f, 2.0f * eng.v[Q_MOD]);   /* MOD: still at 0, the kind's own at 50, then seasick */
    more = fm_maxf(0.0f, 2.0f * eng.v[Q_MOD] - 1.0f);
    swing += (RV_MOST - swing) * more * more;
    for (c = 0; c < 2u; c++) {
        if (sp.rph[c] >= 1.0f) sp.rph[c] -= 1.0f;
        sw[c] = swing * fm_sinf(6.2831853f * sp.rph[c]);
    }
    {
        static float swp[2];             /* the swings ramp across the block */
        float dsw[2] = {(sw[0] - swp[0]) / (float)FXN, (sw[1] - swp[1]) / (float)FXN};
        for (n = 0; n < FXN; n++) {
            float in[2], e[2], x[2], y[2][4], out[2], w[2];
            float *ch[2] = {l + 2u * n, r + 2u * n};
            swp[0] += dsw[0];
            swp[1] += dsw[1];
            duck0 += dduck;
            if (sp.exf > 0.0f) {
                if ((sp.exf += 1.0f / 1500.0f) >= 1.0f) {
                    sp.et = sp.et2;
                    sp.exf = 0.0f;
                }
            } else
                sp.et += fm_clampf((etarget - sp.et) * 0.002f, -0.25f, 0.25f);   /* a tape's bend, never a click */
            for (c = 0; c < 2u; c++) {   /* down: two one-poles, every other sample */
                sp.dlp[c][0] += (ch[c][0] - sp.dlp[c][0]) * 0.62f;
                sp.dlp[c][1] += (sp.dlp[c][0] - sp.dlp[c][1]) * 0.62f;
                sp.dlp[c][0] += (ch[c][1] - sp.dlp[c][0]) * 0.62f;
                sp.dlp[c][1] += (sp.dlp[c][0] - sp.dlp[c][1]) * 0.62f;
                in[c] = sp.dlp[c][1];
                e[c] = ec_read(ec_buf[c], sp.et);
                if (sp.exf > 0.0f)
                    e[c] += (ec_read(ec_buf[c], sp.et2) - e[c]) * sp.exf;
            }
            for (c = 0; c < 2u; c++) {   /* the echo's loop */
                float fb = e[c] * (1.0f - cross) + e[c ^ 1u] * cross, v;
                sp.elp[c] += (fb - sp.elp[c]) * ek->lp;
                sp.ehp[c] += (sp.elp[c] - sp.ehp[c]) * ek->hp;    /* tape: ~42 Hz low cut */
                v = in[c] * 0.8f + (sp.elp[c] - sp.ehp[c]) * efb;
                v = ek->drive <= 0.0f ? clean(v) : ek->drive > 1.0f ? soft(v * 1.7f) * (1.0f / 1.7f) : soft(v);
                ec_buf[c][sp.ew] = (int16_t)(v * 16000.0f);
            }
            sp.ew = sp.ew + 1u == ECHO_N ? 0u : sp.ew + 1u;
            for (c = 0; c < 2u; c++) {   /* into the reverb: the dry and its echoes, a low cut, two diffusers */
                float v = in[c] * 0.6f + e[c] * emix * 0.6f;
                sp.hp[c] += (v - sp.hp[c]) * 0.016f;             /* ~55 Hz */
                v -= sp.hp[c];
                pre_buf[c][sp.prew & (PRE_N - 1u)] = (int16_t)(fm_clampf(v, -2.0f, 2.0f) * 16000.0f);
                if (vk->pre > 0.0f)
                    v = pre_read(pre_buf[c], sp.prew, vk->pre);
                if (sp.feed > 0.0005f) { /* two heads half a window apart, one always faded in */
                    float h = sp.shp < 0.5f ? sp.shp + 0.5f : sp.shp - 0.5f;
                    win = 1.0f - fm_fabsf(2.0f * sp.shp - 1.0f);
                    v += sp.feed * soft(pre_read(sh_buf[c], sp.prew - 1u, 1.0f + sp.shp * SH_W) * win
                                        + pre_read(sh_buf[c], sp.prew - 1u, 1.0f + h * SH_W) * (1.0f - win));
                }
                for (i = 0; i < 2u; i++) {
                    float d = sp.ap[c][i][(sp.apw - AP_D[c][i]) & (AP_N - 1u)], t = v - 0.6f * d;
                    sp.ap[c][i][sp.apw & (AP_N - 1u)] = t;
                    v = d + 0.6f * t;
                }
                x[c] = v;
            }
            sp.apw++;
            sp.shp -= bend / SH_W;
            sp.shp = sp.shp < 0.0f ? sp.shp + 1.0f : sp.shp >= 1.0f ? sp.shp - 1.0f : sp.shp;
            for (c = 0; c < 2u; c++) {
                float a[4], p, q, u, z;
                for (i = 0; i < 4u; i++) {
                    float d = (float)RV_N[c][i] * vk->len, o;
                    o = rv_read(c, i, i == 1u ? d + swp[0] : i == 2u ? d - swp[1] : d);
                    sp.rlp[c][i] += (o - sp.rlp[c][i]) * (1.0f - damp * (1.0f - 0.35f * space));
                    a[i] = sp.rlp[c][i] * sp.rg[c][i];
                }
                p = a[0] + a[1]; q = a[0] - a[1]; u = a[2] + a[3]; z = a[2] - a[3];
                y[c][0] = p + u; y[c][1] = q + z; y[c][2] = p - u; y[c][3] = q - z;
                out[c] = 0.7f * (sp.rlp[c][0] - sp.rlp[c][1] + sp.rlp[c][2] - sp.rlp[c][3]);
                sp.shlp[c] += (out[c] - sp.shlp[c]) * 0.5f;      /* (an octave up must not fold back) */
                sp.shhp[c][0] += (sp.shlp[c] - sp.shhp[c][0]) * 0.014f;    /* two low cuts at ~50 Hz: a shifter leaves DC where it is, and it would grow */
                p = sp.shlp[c] - sp.shhp[c][0];
                sp.shhp[c][1] += (p - sp.shhp[c][1]) * 0.014f;
                p -= sp.shhp[c][1];
                sh_buf[c][sp.prew & (PRE_N - 1u)] = (int16_t)(fm_clampf(p, -2.0f, 2.0f) * 16000.0f);
            }
            sp.prew++;
            for (i = 0; i < 4u; i++) {   /* the banks turned into each other */
                float a = y[0][i], b = y[1][i];
                y[0][i] = a * cs - b * sn;
                y[1][i] = a * sn + b * cs;
            }
            for (c = 0; c < 2u; c++) {
                for (i = 0; i < 4u; i++) {
                    sp.rl[c][i][sp.rw[c][i]] = fm_flush(y[c][i] + x[c] * 0.32f);
                    sp.rw[c][i] = sp.rw[c][i] + 1u == sp.cap[i][c] ? 0u : sp.rw[c][i] + 1u;
                }
                w[c] = out[c] * wet * duck0 + e[c] * emix;
                ch[c][0] = ch[c][0] * dry + 0.5f * (w[c] + sp.up[c]);   /* up: a straight line between two */
                ch[c][1] = ch[c][1] * dry + w[c];
                sp.up[c] = w[c];
            }
        }
        swp[0] = sw[0];
        swp[1] = sw[1];
    }
}
/* the tails emptied, 4 KB a call (54 calls, 40 ms): the interrupt never has them all to do. 1 when done */
static int space_wipe(uint32_t *at)
{
    const uint32_t ne = ECHO_N * 2u, step = 2048u;
    uint32_t i, c, k;
    if (*at < ne) {
        for (i = *at; i < *at + step && i < ne; i++)
            ec_buf[i / ECHO_N][i % ECHO_N] = 0;
        *at = i;
        return 0;
    }
    for (i = *at - ne; i < *at - ne + step / 2u && i < RV_LEN; i++)
        rv_buf[i] = 0.0f;
    *at = ne + i;
    if (i < RV_LEN)
        return 0;
    for (c = 0; c < 2u; c++) {
        for (k = 0; k < PRE_N; k++)
            pre_buf[c][k] = sh_buf[c][k] = 0;
        sp.shlp[c] = sp.shhp[c][0] = sp.shhp[c][1] = 0.0f;
        sp.elp[c] = sp.ehp[c] = sp.hp[c] = sp.up[c] = sp.dlp[c][0] = sp.dlp[c][1] = 0.0f;
        for (i = 0; i < 4u; i++)
            sp.rlp[c][i] = 0.0f;
        for (i = 0; i < 2u; i++)
            for (k = 0; k < AP_N; k++)
                sp.ap[c][i][k] = 0.0f;
    }
    *at = 0;
    return 1;
}
