/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN's sound: a layered kick run at twice the sample rate, a hat, a clap, five mono synth voices (saws, supersaw,
 * FM, a ladder or a state-variable filter), and 128 sounds. Single-precision float, mono (so is the FM-1's output). */
#include "fastmath.h"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"      /* a field left out of a sound is 0 */
#define SR 44100.0f
#define SUB 32u                          /* coefficients are worked out once per 32 frames */

enum { T_KICK, T_BASS, T_HAT, T_CLAP, T_PERC, T_ACID, T_STAB, T_DRONE, NT };
#define NSND 24                          /* (16 up to 4.8; the new ones stand behind them: a project keeps its numbers) */
/* what the mix has just played, the last 0.74 s (engine.h writes it): the tape effects read it, and the sounds that eat it (GRN) */
#define RING_N 32768u
static int16_t tape_ring[RING_N] PLAT_POOL;
static uint32_t ring_w;
static float beat_, step_fr = 4267.0f;   /* where the music is, in sixteenths (0..128), and how many frames one lasts: what sways in time */
#ifdef KM_CAL
static const float LEVEL[NT][NSND];
#define LEV(t, s) 1.0f
#else
#include "levels.h"                      /* tools: cal.c measures every sound and writes its gain */
#define LEV(t, s) LEVEL[t][s]
#endif
#include "dirt.h"                        /* tools: cal_dirt.c: how much louder a sound's DIRT makes it, all the way to the right */

/* AI: always inline. The sample loops run from RAM (plat.h PLAT_RAM_CODE) and may call nothing in the flash */
#define AI static inline __attribute__((always_inline))
#ifndef PLAT_RAM_CODE
#define PLAT_RAM_CODE
#define PLAT_FAR(fn) (&(fn))
#endif
AI float r_abs(float x) { fm_bits_t b; b.f = x; b.u &= 0x7FFFFFFFu; return b.f; }
AI float r_min(float a, float b) { return a < b ? a : b; }
AI float r_max(float a, float b) { return a > b ? a : b; }
AI float r_clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
AI uint32_t r_maxu(uint32_t a, uint32_t b) { return a > b ? a : b; }
AI uint32_t r_minu(uint32_t a, uint32_t b) { return a < b ? a : b; }
AI float r_flush(float x) { return r_abs(x) < 1e-20f ? 0.0f : x; }
AI float r_floor(float x) { int32_t i = (int32_t)x; float f = (float)i; return f > x ? f - 1.0f : f; }
AI float r_exp2(float x)                 /* fastmath.h's fm_exp2f, the same samples */
{
    fm_bits_t b;
    float fl, f, p;
    int32_t n;
    if (x < -126.0f)
        return 0.0f;
    if (x > 127.0f)
        x = 127.0f;
    fl = r_floor(x + 0.5f);
    n = (int32_t)fl;
    f = x - fl;
    if (n < -126)
        return 0.0f;
    p = 1.534580891e-04f;
    p = p * f + 1.339993158e-03f;
    p = p * f + 9.618488972e-03f;
    p = p * f + 5.550328776e-02f;
    p = p * f + 2.402264689e-01f;
    p = p * f + 6.931472057e-01f;
    p = p * f + 1.0f;
    b.f = p;
    b.i += n << 23;
    return b.f;
}
AI float r_sinpi(float x)
{
    float x2 = x * x, p;
    p = 1.345176048e-10f;
    p = p * x2 - 2.467706523e-08f;
    p = p * x2 + 2.752946668e-06f;
    p = p * x2 - 1.984015614e-04f;
    p = p * x2 + 8.333310417e-03f;
    p = p * x2 - 1.666666459e-01f;
    p = p * x2 + 9.999999946e-01f;
    return p * x;
}
AI float r_sin(float ph)                 /* sine of so many turns (over -4096), to within 6e-7: a quarter of the round, folded out */
{
    float x = ph - ((float)(int32_t)(ph + 4096.5f) - 4096.0f), q;
    if (x > 0.25f) x = 0.5f - x;
    if (x < -0.25f) x = -0.5f - x;
    q = x * x;
    return x * (6.28316404f + q * (-41.3371424f + q * (81.3407689f - q * 70.9934333f)));
}
AI float r_powi(float c, uint32_t n) { float r = 1.0f; for (; n; n >>= 1, c *= c) if (n & 1u) r *= c; return r; }

AI float sat(float x)                    /* a cheap tanh */
{
    float q;
    x = r_clamp(x, -3.0f, 3.0f);
    q = x * x;
    return x * (27.0f + q) / (27.0f + 9.0f * q);
}
AI float r_sin1(float ph)                /* the same, of -0.75 <= ph <= 1.25 */
{
    float x = ph, q;
    if (x > 0.25f) x = 0.5f - x;
    if (x < -0.25f) x = -0.5f - x;
    q = x * x;
    return x * (6.28316404f + q * (-41.3371424f + q * (81.3407689f - q * 70.9934333f)));
}
/* unrolled: a jump back costs the FM-1 as much as four additions */
#define UN2 _Pragma("clang loop unroll_count(2)")
#define UN4 _Pragma("clang loop unroll_count(4)")
AI float clip1(float x) { return r_clamp(x, -1.0f, 1.0f); }
static float dec_coef(float sec) { return fm_expf(-1.0f / (SR * (sec < 0.0005f ? 0.0005f : sec))); }
static float midi_hz(float m) { return 440.0f * fm_exp2f((m - 69.0f) / 12.0f); }
static uint32_t nz_state = 0x1234567u;
AI float noise(void)
{
    nz_state = nz_state * 1664525u + 1013904223u;
    return (float)(int32_t)nz_state * 4.6566129e-10f;
}

/* a state-variable filter (trapezoidal), stable at any setting */
typedef struct { float a, b; } svf_t;
typedef struct { float g, k, d; } svfc_t;
static svfc_t svf_at(float hz, float res, float sr)
{
    svfc_t c;
    hz = fm_clampf(hz, 20.0f, 16000.0f);
    c.g = fm_tanf(3.14159265f * hz / sr);
    c.k = 2.0f - 1.93f * fm_clampf(res, 0.0f, 1.0f);
    c.d = 1.0f / (1.0f + c.g * (c.g + c.k));
    return c;
}
static svfc_t svf_set(float hz, float res) { return svf_at(hz, res, SR); }
AI void svf_run(svf_t *s, const svfc_t *c, float x, float *lp, float *bp, float *hp)
{
    float h = (x - (c->g + c->k) * s->a - s->b) * c->d, v = c->g * h, u, w;
    u = v + s->a;
    s->a = u + v;
    w = c->g * u;
    *lp = w + s->b;
    s->b = *lp + w;
    *bp = u;
    *hp = h;
}
/* A new blow starts its wave from nought. If the last one still sounds, that is a cut, and a cut is heard as a click: so what the wave stood at is let down
 * softly under the new one, over three milliseconds. The blow itself is as it was */
typedef struct { float last, from; uint32_t left; } seam_t;
#define SEAM_N 128u
static __attribute__((noinline)) PLAT_RAM_CODE void seam_run(seam_t *s, float *x, uint32_t n)
{
    uint32_t i, l = s->left;
    for (i = 0; i < n && l; i++, l--) { float u = (float)l * (1.0f / (float)SEAM_N); x[i] += s->from * u * u * (3.0f - 2.0f * u); }
    s->left = l;
}
static void seam_cut(seam_t *s) { s->from = s->last; s->left = r_abs(s->last) > 0.002f ? SEAM_N : 0u; }
static float knob_mul(uint32_t k, float span) { return fm_exp2f(((float)k - 50.0f) / 50.0f * span); }   /* 50: x1 */
static const uint8_t TRK[5] = {T_BASS, T_PERC, T_ACID, T_STAB, T_DRONE};      /* the track of each voice */
/* DIRT turned to the right makes a sound rougher, not louder: what its own drive adds is taken off again (up to the middle nothing is) */
static float even_(uint32_t t, uint32_t snd, float dirt) { return dirt > 50.0f ? fm_exp2f(-(float)LOUDER[t][snd % NSND] * (1.0f / 24.0f) * (dirt - 50.0f) * 0.02f) : 1.0f; }
static float knob_mulf(float k, float span) { return fm_exp2f((k - 50.0f) * 0.02f * span); }

/* ------------------------------------------------------------------ kick --- */
/* sine with a falling pitch -> drive -> a bump in the middle -> (fold) -> clip -> low-pass, plus a clean sub under it
 * and a short knock over it. Distortion makes overtones; at 88.2 kHz far fewer of them fold back as harsh hiss. */
typedef struct {
    const char *name;
    float sweep, tau, hold, dec;         /* octaves the pitch falls, how fast (s); full level for, then away in (s) */
    float dr1, bias, mid, midg, dr2, lp; /* drive, asymmetry, the bump (Hz, gain), second drive, Hz */
    float sub, tok, tokhz, fold;         /* clean sub, knock (level, Hz), wavefolder 0..1 */
    float b2, msw, q, rum, nz;           /* a second, slow fall (octaves); the bump rides on the pitch (octaves), its sharpness;
                                          * a rumble that swells after the hit; noise in the body */
    uint8_t cr;                          /* crushed: a new sample only every cr */
    float fm, fmr;                       /* another sine bends the body: how deep, how many times as high; it calms down as the pitch settles: metal, wood, a bell */
    float gate, dbl;                     /* the tail chopped (Hz); it falls a second time (ms after the first): it bounces */
    float cs;                            /* a sine of its own under a bent body, which has no low end left */
    float self;                          /* it bends itself: a saw grows out of the sine, and its tail with it */
    float dip;                           /* it holds its breath after the hit and swells again: the bass that comes backwards */
    float bnd;                           /* where its tail goes in the end, octaves */
    float bnc, bgap;                     /* it falls so many times more, bgap sixteenths apart */
    float pipe, pfb;                     /* a pipe so long (ms) round it, and how much it rings (below 0: a closed one, hollow) */
    const char *kind;
} kick_t;
static const kick_t KICKS[NSND] = {      /* sixteen characters, meant to be told apart in one hit */
    {"GRAVE DRUM",   1.7f, 0.024f, 0.120f, 0.170f,  0.7f, 0.00f,  120, 0.0f, 1.0f,  1500, 0.55f, 0.10f,  700, 0,     0, 0, 0.3f, 0, 0, 1, .kind = "WARM"},
    {"BONE TRIBE",   2.0f, 0.016f, 0.060f, 0.050f,  1.6f, 0.15f,  260, 1.6f, 1.3f,  3400, 0.60f, 0.70f,  620, 0,     0, 0, 0.8f, 0, 0, 1, .fm = 1.1f, .fmr = 1.52f, .pipe = 4.4f, .pfb = -0.68f, .kind = "WOOD"},
    {"DEAD DANCE",  2.4f, 0.042f, 0.150f, 0.040f,  3.0f, 0.05f,  400, 0.6f, 1.4f,  5000, 0.20f, 0.10f, 1500, 0,     0.3f, 1.5f, 0.6f, 0, 0, 1, .dbl = 88, .kind = "FALLS TWICE"},
    {"BLACK MASS",  1.9f, 0.050f, 0.020f, 0.036f,  1.9f, 0.05f,  420, 0.8f, 1.2f,  3200, 0.40f, 0.20f, 1100, 0,     1.3f, 0.8f, 0.8f, 1.20f, 0, 1, .kind = "RUMBLE"},
    {"IRON GOAT", 4.2f, 0.022f, 0.100f, 0.024f,  9.0f, 0.05f,  340, 2.2f, 3.4f,  6000, 0.35f, 1.00f, 3200, 0,     0, 0, 0.75f, 0, 0, 1, .kind = "HARD"},
    {"GRAVE DIRT",    4.4f, 0.060f, 0.120f, 0.070f,  4.0f, 0.30f, 2200, 3.0f, 2.0f, 15000, 0.00f, 0.20f, 1500, 0.70f,     0.8f, 0, 0.7f, 0, 0.35f, 72, .kind = "CRUSHED"},
    {"BANSHEE",    4.8f, 0.050f, 0.150f, 0.035f,  6.0f, 0.00f,  700, 6.0f, 1.8f, 12000, 0.45f, 0.20f, 5000, 0,     0.6f, 2.6f, 0.96f, 0, 0, 1, .kind = "WHISTLE"},
    {"THE CRYPT",  2.6f, 0.030f, 0.150f, 0.110f, 14.0f, 0.55f,  150, 2.4f, 2.4f,   520, 0.55f, 0.50f,  380, 0,     0, 0, 0.6f, 0.45f, 0, 1, .kind = "DARK"},
    {"THIRD EYE",     6.2f, 0.007f, 0.055f, 0.03f,  2.0f, 0.00f, 2600, 0.6f, 1.1f, 14000, 0.6f, 1.10f, 6500, 0,     0, 0, 0.5f, 0, 0, 1, .kind = "CLICK"},
    {"GOA GHOST",     7.0f, 0.032f, 0.11f, 0.04f,  1.2f, 0.00f, 1500, 0.8f, 1.1f, 13000, 0.75f, 0.15f, 2700, 0,     0, 2.2f, 0.80f, 0, 0, 1, .kind = "LASER"},
    {"GOAT GABBER",  3.4f, 0.060f, 0.260f, 0.050f, 34.0f, 0.12f,  420, 2.6f, 9.0f, 14000, 0.05f, 0.40f, 2600, 0,     0.7f, 0, 0.5f, 0, 0, 1, .kind = "SQUARE"},
    {"CROW PRIEST",  5.4f, 0.034f, 0.200f, 0.030f, 30.0f, 0.60f, 3600, 5.0f, 5.0f, 15000, 0.00f, 0.80f, 5200, 0.90f, 0, -0.8f, 0.9f, 0, 1.10f, 9, .gate = 27, .kind = "NOISE"},
    {"SNAKE OIL",  3.0f, 0.020f, 0.150f, 0.090f,  4.0f, 0.20f,  300, 5.0f, 1.5f,  9000, 0.35f, 0.25f, 1900, 0.20f, 0, 3.6f, 0.96f, 0, 0, 1, .kind = "TALKS"},
    {"HOLLOW LOG",  1.2f, 0.040f, 0.140f, 0.040f,  1.0f, 0.00f,   90, 0.2f, 1.2f,  2200, 0.90f, 1.60f, 5200, 0,     0, 0, 0.4f, 0, 0, 1, .pipe = 2.9f, .pfb = 0.80f, .kind = "PIPE"},
    {"HEART ATTACK",  3.0f, 0.020f, 0.230f, 0.030f,  5.0f, 0.10f,  620, 7.0f, 2.2f,  4200, 0.85f, 0.25f, 3300, 0,     1.6f, -1.6f, 0.95f, 0, 0, 1, .gate = 21, .kind = "CHOPPED"},
    {"TOXIC SAINT",   3.8f, 0.026f, 0.170f, 0.030f,  4.5f, 0.10f, 2600, 1.0f, 2.0f, 13000, 0.00f, 0.60f, 7000, 0,    -0.4f, 0, 0.6f, 0, 0, 1, .fm = 1.8f, .fmr = 6.13f, .cs = 1.0f, .kind = "METAL"},
    {"BONE SAW",      3.2f, 0.030f, 0.210f, 0.040f,  2.6f, 0.05f,  900, 2.2f, 2.6f, 12000, 0.30f, 0.45f, 3600, 0,     0.5f, 0.6f, 0.80f, 0, 0, 1, .self = 0.17f, .kind = "SAW"},
    {"SKELETON RUN",  3.0f, 0.016f, 0.050f, 0.030f,  5.0f, 0.10f,  520, 2.0f, 2.2f,  7000, 0.45f, 0.50f, 2400, 0,     0, 0.6f, 0.75f, 0, 0, 1, .bnc = 3, .bgap = 1.0f, .kind = "RUNS"},
    {"EXORCIST",      4.4f, 0.014f, 0.190f, 0.030f,  5.0f, 0.10f, 1100, 3.4f, 2.0f, 11000, 0.15f, 0.40f, 3000, 0,     0, 0.4f, 0.90f, 0, 0, 1, .self = 0.06f, .bnd = 1.7f, .kind = "RISES"},
    {"BLACK LUNG",    3.6f, 0.018f, 0.330f, 0.060f,  3.4f, 0.12f,  300, 1.8f, 1.6f,  2600, 0.70f, 0.60f, 1800, 0,     0, 0, 0.6f, 0, 0, 1, .dip = 0.94f, .kind = "BACKWARDS"},
    {"ANVIL CHILD",   2.2f, 0.012f, 0.110f, 0.100f,  1.3f, 0.00f, 1900, 0.8f, 1.2f, 12000, 0.50f, 0.90f, 4300, 0,     0, 0, 0.7f, 0, 0, 1, .fm = 2.6f, .fmr = 9.37f, .cs = 0.9f, .pipe = 1.7f, .pfb = 0.55f, .kind = "ANVIL"},
    {"PALE HORSE",    2.7f, 0.040f, 0.012f, 0.050f,  2.6f, 0.05f,  260, 1.5f, 1.1f, 15000, 0.10f, 1.10f, 1700, 0,     0, 0, 0.5f, 0, 0.22f, 1, .bnc = 1, .bgap = 1.5f, .kind = "GALLOPS"},
    {"LAST BREATH",   3.4f, 0.024f, 0.060f, 0.200f,  2.0f, 0.00f, 3000, 4.0f, 1.3f, 13000, 0.60f, 0.20f, 2600, 0,     0.6f, -2.4f, 0.90f, 0.25f, 0.85f, 1, .kind = "HISSES"},
    {"WORLD EATER",   5.2f, 0.046f, 0.300f, 0.060f, 22.0f, 0.25f,  520, 6.0f, 6.0f, 13000, 0.10f, 0.70f, 3800, 0.35f, 1.0f, 2.2f, 0.93f, 0, 0.10f, 1, .self = 0.12f, .gate = 13.5f, .cs = 0, .kind = "MONSTER"},
};
#define PIPE_N 512u
static float pipe_[PIPE_N];
static struct {
    float ph, tph, tinc, tamp, tdec, namp, e, ec, e2, e2c, hold, amp, adec, f0, sweep, b2, g1, bias, g2, midg, fold, sub, lp1, lp2, lpc,
        hpx, hpy, vel, atk, y1, y2, sbias, midhz, msw, q, rum, rat, rph, nz, held, dtau, fm, fmr, mph, gate, gph, pfb, cs, self, dip, bend, bg, bdec, hpc;
    uint32_t n, cr, crn, dbl, pipe, bn, bgap, bleft;
    svf_t mid;
    svfc_t midc;
    seam_t sm;
} kk;

static void kick_bounces(uint32_t n, float gap)      /* the tail falls again: n times, so many sixteenths apart; each has only its gap to live */
{
    float f;
    if (!n || gap <= 0.0f) return;
    f = fm_maxf(gap * step_fr, 400.0f);
    kk.bn = n; kk.bgap = kk.bleft = (uint32_t)f;
    kk.bg = 0.92f;
    kk.bdec = dec_coef(0.20f * f / SR);
    kk.hold = fm_minf(kk.hold, 0.45f * f);
    kk.adec = fm_minf(kk.adec, kk.bdec);
}
/* the kick's third row (engine.h): BEND where its tail goes, octaves; BOUNCE; SCREAM; CHOP, all by hand on any of the sounds */
static void kick_tekk(float bend, uint32_t bounce, float scream, uint32_t chop)
{
    static const float BG[5] = {2.0f, 1.0f, 1.0f, 0.6667f, 0.5f}, CH[5] = {1.0f, 0.6667f, 0.5f, 0.3333f, 0.25f};
    static const uint8_t BN[5] = {1, 2, 3, 4, 7};
    kk.bend += bend;
    if (bounce) kick_bounces(BN[(bounce - 1u) % 5u], BG[(bounce - 1u) % 5u]);
    if (scream > 0.0f) {
        kk.self += 0.19f * scream;
        kk.g1 *= 1.0f + 2.0f * scream;
        kk.midg += (6.5f - kk.midg) * scream;
        kk.midhz += (820.0f - kk.midhz) * scream;
        kk.msw += (1.9f - kk.msw) * scream;
        kk.q += (0.95f - kk.q) * scream;
        kk.lpc = fm_maxf(kk.lpc, 0.42f * scream);
    }
    if (chop) kk.gate = 1.0f / (CH[(chop - 1u) % 5u] * step_fr);
}
static void kick_hit(uint32_t snd, const uint8_t *kb, float semis, float vel, float hard)
{
    const kick_t *p = &KICKS[snd % NSND];
    float len = knob_mul(kb[1], 1.25f), dirt = knob_mul(kb[2], 3.2f) * (1.0f + hard * 1.6f), punch = knob_mul(kb[0], 0.8f);
    seam_cut(&kk.sm);
    kk.f0 = midi_hz(31.0f + semis) / (2.0f * SR);
    kk.sweep = p->sweep * punch;
    kk.ec = dec_coef(p->tau * 2.0f);
    kk.e = 1.0f;
    kk.ph = kk.tph = 0.0f;
    kk.hold = p->hold * len * SR;
    kk.adec = dec_coef(p->dec * len);
    kk.dtau = p->dec * len * SR;
    kk.amp = 1.0f;
    kk.atk = 0.0f;
    kk.tamp = p->tok * punch * punch * 0.5f;
    kk.namp = p->tok * punch * punch * 0.25f;
    kk.tinc = p->tokhz / SR;
    kk.tdec = dec_coef(0.0045f);
    kk.g1 = p->dr1 * dirt;
    kk.bias = p->bias;
    kk.sbias = sat(p->bias);
    kk.midg = p->midg * fm_minf(dirt, 2.5f);
    kk.midhz = p->mid;
    kk.msw = p->msw;
    kk.q = p->q;
    kk.b2 = p->b2;
    kk.e2 = 1.0f;
    kk.e2c = dec_coef(0.10f);
    kk.rum = p->rum * fm_minf(len, 1.4f);
    kk.rat = 0.0f;
    kk.nz = p->nz * fm_minf(dirt, 1.6f);
    kk.cr = p->cr;
    kk.fm = p->fm * fm_minf(punch, 1.5f);
    kk.fmr = p->fmr;
    kk.mph = kk.gph = 0.0f;
    kk.gate = p->gate / SR;
    kk.dbl = (uint32_t)(p->dbl * 44.1f);
    kk.pipe = (uint32_t)(p->pipe * 44.1f);
    kk.pfb = p->pfb;
    kk.n = 0;
    kk.midc = svf_at(p->mid * fm_exp2f(p->msw), p->q, 2.0f * SR);
    kk.g2 = fm_maxf(1.0f, p->dr2 * fm_sqrtf(dirt));
    kk.fold = p->fold * fm_minf(dirt, 1.5f);
    kk.sub = p->sub;
    kk.cs = p->cs;
    kk.lpc = 1.0f - fm_expf(-6.2831853f * fm_minf(p->lp * fm_sqrtf(fm_maxf(dirt, 0.3f)), 15000.0f) / (2.0f * SR));
    kk.vel = vel * LEV(T_KICK, snd % NSND) * even_(T_KICK, snd, (float)kb[2]);
    kk.self = p->self * fm_minf(dirt, 1.5f);
    kk.dip = p->dip;
    kk.hpc = 0.9975f;
    kk.bend = p->bnd;
    kk.bn = 0;
    kick_bounces((uint32_t)p->bnc, p->bgap);
}

/* the kick's fourth row (engine.h kshp): HEAD, the blow of another of the kicks (1..24; 0 its own) on this one's body; FALL, how long its pitch takes to come
 * down; GROWL, how high its body growls; WEIGHT, how much clean low end lies under it, to the left less and less. -1..1, 0 as it was made */
static void kick_form(uint32_t snd, const uint8_t *kb, uint32_t head, float fall, float growl, float weight)
{
    const kick_t *p = &KICKS[snd % NSND], *h = head ? &KICKS[(head - 1u) % NSND] : p;
    float tau = h->tau * fm_exp2f(1.7f * fall);
    if (h != p) {
        float punch = knob_mul(kb[0], 0.8f);
        kk.sweep = h->sweep * punch;
        kk.b2 = h->b2;
        kk.tamp = h->tok * punch * punch * 0.5f; kk.namp = kk.tamp * 0.5f; kk.tinc = h->tokhz / SR;
        kk.fm = h->fm * fm_minf(punch, 1.5f); kk.fmr = h->fmr;
        if (h->fm > 0.0f && p->fm <= 0.0f) kk.cs = fm_maxf(kk.cs, 0.6f);      /* (a bent body has no low end of its own) */
        kk.dbl = (uint32_t)(h->dbl * 44.1f);
    }
    kk.ec = dec_coef(tau * 2.0f);
    if (fall > 0.0f) kk.b2 += 0.5f * fall;
    if (growl != 0.0f) {
        float a = fm_fabsf(growl);
        kk.midhz *= fm_powf((growl > 0.0f ? 2400.0f : 140.0f) / kk.midhz, a);      /* from its own to a cellar's or a saw's */
        kk.midg += fm_maxf(0.0f, 3.2f - kk.midg) * a;      /* (one that hardly growls learns to) */
        kk.q = fm_maxf(kk.q, 0.55f + 0.2f * a);
        kk.lpc = fm_minf(0.6f, kk.lpc * (1.0f + fm_maxf(0.0f, growl)));
        kk.midc = svf_at(kk.midhz * fm_exp2f(kk.msw), kk.q, 2.0f * SR);
    }
    if (weight > 0.0f) { if (kk.fm > 0.0f || kk.self > 0.0f) kk.cs += 0.55f * weight; else kk.sub += 0.55f * weight; kk.vel *= 1.0f - 0.22f * weight; }
    else if (weight < 0.0f) { kk.sub *= 1.0f + weight; kk.cs *= 1.0f + weight; kk.rum *= 1.0f + weight; kk.hpc = 0.9975f + 0.0135f * weight; }      /* .. and the drive's own low end goes too: from 110 Hz down */
}
static void kick_fit(float frames)       /* the tail ends (-20 dB) before the next kick or bass note */
{
    float want = kk.hold + 2.3f * kk.dtau, k = frames / want;
    if (kk.bn) return;                   /* (its falls have their own time) */
    if (k >= 1.0f) return;
    k = fm_maxf(k, 0.35f);
    kk.hold *= k;
    kk.adec = dec_coef(kk.dtau * k / SR);
    kk.rum *= k;
}
static __attribute__((noinline)) PLAT_RAM_CODE void kick_mid(void)     /* svf_at, from RAM */
{
    float hz = r_clamp(kk.midhz * r_exp2(kk.msw * kk.e2), 20.0f, 16000.0f), x = 3.14159265f * hz / (2.0f * SR);
    kk.midc.g = r_sinpi(x) / r_sinpi((1.57079637f - x) - 4.37113883e-8f);
    kk.midc.k = 2.0f - 1.93f * r_clamp(kk.q, 0.0f, 1.0f);
    kk.midc.d = 1.0f / (1.0f + kk.midc.g * (kk.midc.g + kk.midc.k));
}
/* up to SUB frames at a time, in short loops with few enough values to stay in registers (the FM-1 pays for every load) */
#define RAM_FN static __attribute__((noinline)) PLAT_RAM_CODE
#define DRUM_BLOCKS 1
static float ds_[2u * SUB], dx_[2u * SUB], dc_[2u * SUB];      /* the drum under way: the kick at twice the rate; its clean sine */
RAM_FN void kick_body(uint32_t n)         /* the falling sine into ds_: its pitch worked out every 8 frames, a straight line between */
{
    float bend = kk.bend, ph = kk.ph, mph = kk.mph, e = kk.e, e2 = kk.e2 * kk.e2c, inc = r_min(kk.f0 * r_exp2(kk.sweep * e + kk.b2 * e2 + bend * (1.0f - e2)), 0.49f), *o = ds_, *oc = dc_;      /* (never a whole round a step: r_sin1 takes one) */
    uint32_t j, m;
    for (; n; n -= m) {
        float to, d, k, e_;
        d = kk.sweep * e;
        m = d > 1.5f ? 2u : d > 0.4f ? 4u : 8u;          /* (oftener while it falls fast) */
        if (m > n) m = n;
        k = 0.5f / (float)m;
        e_ = e * r_powi(kk.ec, 2u * m);
        if (kk.fm > 0.0f) {
            float w = kk.f0 * kk.fmr, a = w * r_exp2(kk.sweep * e * kk.ec * 0.5f), da = (w * r_exp2(kk.sweep * e_ * kk.ec * 0.5f) - a) * k, dep = kk.fm * (0.15f + 0.85f * e2) * 0.4f;
            e2 *= r_powi(kk.e2c, m);
            to = r_min(kk.f0 * r_exp2(kk.sweep * e_ + kk.b2 * e2 + bend * (1.0f - e2)), 0.49f);
            d = (to - inc) * k;
            for (j = 0; j < 2u * m; j++) {
                ph += inc;
                if (ph >= 1.0f) ph -= 1.0f;
                mph += a;
                if (mph >= 1.0f) mph -= 1.0f;
                *o++ = r_sin(ph + r_sin1(mph) * dep);
                *oc++ = r_sin1(ph);
                inc += d; a += da;
            }
        } else {
            e2 *= r_powi(kk.e2c, m);
            to = r_min(kk.f0 * r_exp2(kk.sweep * e_ + kk.b2 * e2 + bend * (1.0f - e2)), 0.49f);
            d = (to - inc) * k;
            if (kk.self > 0.0f) {                    /* the sine leans into a saw: more the lower it is */
                float z = kk.self;
                for (j = 0; j < 2u * m; j++) {
                    float x;
                    ph += inc;
                    if (ph >= 1.0f) ph -= 1.0f;
                    x = r_sin1(ph);
                    *o++ = r_sin1(ph + z * x);
                    *oc++ = x;
                    inc += d;
                }
            } else UN2 for (j = 0; j < 2u * m; j++) {
                ph += inc;
                if (ph >= 1.0f) ph -= 1.0f;
                *o++ = r_sin1(ph);
                inc += d;
            }
        }
        inc = to;
        e = e_;
    }
    kk.ph = ph; kk.mph = mph; kk.e = e; kk.e2 = r_flush(e2 / kk.e2c);
}
RAM_FN void kick_shape(uint32_t n)        /* ds_ driven, with its bump, folded: into dx_ */
{
    float g1 = kk.g1, bias = kk.bias, sb = kk.sbias, mg = kk.midg, nz = kk.nz * g1 * 0.4f, lp, bp, hp;
    svf_t f = {kk.mid.a, kk.mid.b};
    svfc_t c = {kk.midc.g, kk.midc.k, kk.midc.d};
    uint32_t i;
    if (nz > 0.0f)
        for (i = 0; i < 2u * n; i++) dx_[i] = sat(ds_[i] * g1 + bias + noise() * nz) - sb;
    else
        UN2 for (i = 0; i < 2u * n; i++) dx_[i] = sat(ds_[i] * g1 + bias) - sb;
    UN2 for (i = 0; i < 2u * n; i++) {
        float x = dx_[i];
        svf_run(&f, &c, x, &lp, &bp, &hp);
        dx_[i] = x + bp * mg;
    }
    kk.mid.a = f.a; kk.mid.b = f.b;
    if (kk.fold > 0.0f) {
        g1 = r_min(kk.fold, 0.9f);
        for (i = 0; i < 2u * n; i++) { float x = dx_[i]; dx_[i] = x + (r_sin(x * 0.75f) - x) * g1; }
    }
}
RAM_FN void kick_down(float *y, uint32_t n)      /* clipped, dulled, the clean sub under it, and down to 44.1 kHz through a short low-pass */
{
    float g = kk.g2 * 0.7f, l1 = kk.lp1, l2 = kk.lp2, c = kk.lpc, sub = kk.sub, y1 = kk.y1, y2 = kk.y2;
    uint32_t i;
    if (kk.cr > 1u) {                                    /* crushed */
        uint32_t k = kk.crn, cr = 2u * kk.cr;
        float h = kk.held;
        for (i = 0; i < 2u * n; i++) {
            l1 += (clip1(dx_[i] * g) - l1) * c;
            l2 += (l1 - l2) * c;
            if (++k >= cr) { k = 0; h = l2; }
            dx_[i] = h + ds_[i] * sub;
        }
        kk.crn = k; kk.held = h;
    } else
        UN2 for (i = 0; i < 2u * n; i++) {
            l1 += (clip1(dx_[i] * g) - l1) * c;
            l2 += (l1 - l2) * c;
            dx_[i] = l2 + ds_[i] * sub;
        }
    kk.lp1 = r_flush(l1); kk.lp2 = r_flush(l2);
    if (kk.cs > 0.0f && (kk.fm > 0.0f || kk.self > 0.0f)) { sub = kk.cs; UN4 for (i = 0; i < 2u * n; i++) dx_[i] += dc_[i] * sub; }
    UN2 for (i = 0; i < n; i++) {
        float a = dx_[2u * i], b = dx_[2u * i + 1u];
        y[i] = 0.125f * (b + 3.0f * (a + y1) + y2);
        y2 = a; y1 = b;
    }
    kk.y1 = y1; kk.y2 = y2;
}
RAM_FN void kick_tail(float *y, uint32_t n, float g)     /* the knock, the pipe, the gate, the envelope, the rumble */
{
    uint32_t i, k0 = kk.n - n;
    float s, x1 = kk.hpx, y1 = kk.hpy, hc = kk.hpc;
    if (kk.tamp > 0.0005f) {                             /* the knock */
        float ph = kk.tph, inc = r_min(kk.tinc, 0.49f), a = kk.tamp, na = kk.namp, d = kk.tdec;
        for (i = 0; i < n; i++) {
            ph += inc;
            if (ph >= 1.0f) ph -= 1.0f;
            y[i] += r_sin1(ph) * a + noise() * na;
            a *= d; na *= d;
        }
        kk.tph = ph; kk.tamp = a; kk.namp = na;
    }
    UN4 for (i = 0; i < n; i++) {                        /* no DC from the asymmetry */
        s = y[i];
        y1 = s - x1 + hc * y1;
        x1 = s;
        y[i] = y1;
    }
    kk.hpx = x1; kk.hpy = r_flush(y1);
    if (kk.pipe) {
        uint32_t p = kk.pipe;
        float fb = kk.pfb;
        for (i = 0; i < n; i++) {
            uint32_t k = k0 + 1u + i;
            float o = k <= p ? 0.0f : pipe_[(k - p) & (PIPE_N - 1u)];      /* (what the last hit left there stays silent) */
            y[i] = s = 0.8f * y[i] + fb * o;
            pipe_[k & (PIPE_N - 1u)] = r_flush(sat(s));
        }
    }
    if (kk.gate > 0.0f && k0 >= 2600u) {                 /* the tail is chopped, softly at the edges */
        float ph = kk.gph, inc = kk.gate;
        for (i = 0; i < n; i++) {
            ph += inc;
            if (ph >= 1.0f) ph -= 1.0f;
            y[i] *= r_clamp(0.55f + 2.2f * r_sin1(ph + 0.12f), 0.04f, 1.0f);
        }
        kk.gph = ph;
    }
    {
        float h = kk.hold, a = kk.amp, d = kk.adec;
        if (h >= (float)n) h -= (float)n;                /* (still whole: 1) */
        else for (i = 0; i < n; i++) {
            if (h > 0.0f) h -= 1.0f;
            else a *= d;
            y[i] *= a;
        }
        kk.hold = h; kk.amp = a;
    }
    if (kk.dip > 0.0f && k0 + n > 1400u) {               /* the breath held, and out again */
        for (i = 0; i < n; i++) {
            float t = (float)(k0 + i) - 1400.0f;
            if (t > 0.0f) y[i] *= 1.0f - kk.dip * r_min(1.0f, t * (1.0f / 700.0f)) * r_max(0.0f, 1.0f - r_max(0.0f, t - 700.0f) * (1.0f / 9000.0f));
        }
    }
    if (kk.rum > 0.0005f) {                              /* the rumble: it swells once the hit is over */
        float rat = kk.rat, ph = kk.rph, inc = r_min(kk.f0 * 2.0f, 0.49f), r = kk.rum * 1.3f, d = kk.n > 9000u ? 0.9993f : 1.0f;
        for (i = 0; i < n; i++) {
            rat += (1.0f - rat) * 0.00035f;
            ph += inc;
            if (ph >= 1.0f) ph -= 1.0f;
            y[i] += sat((r_sin1(ph) + 0.35f * noise() * (1.0f - rat)) * 2.4f) * r * rat * rat;
            r *= d;
        }
        kk.rat = rat; kk.rph = ph; kk.rum = r * (1.0f / 1.3f);
    }
    g *= kk.vel;
    x1 = kk.atk;
    UN4 for (i = 0; i < n; i++) {
        x1 += (1.0f - x1) * 0.03f;
        y[i] *= g * x1;
    }
    kk.atk = x1;
}
RAM_FN void kick_block(float *y, uint32_t n, float g)    /* n <= SUB */
{
    uint32_t i;
    for (i = 0; i < n; i++) y[i] = 0.0f;
    if (kk.bn) {                                         /* and down once more */
        if (kk.bleft > n) kk.bleft -= n;
        else {
            kk.bleft += kk.bgap - r_minu(n, kk.bleft + kk.bgap - 1u);
            kk.bn--;
            kk.e = 0.80f; kk.e2 = 1.0f; kk.amp = kk.bg; kk.bg *= 0.90f; kk.hold = 0.45f * (float)kk.bgap; kk.adec = kk.bdec;
            kk.tamp = r_max(kk.tamp, 0.12f); kk.atk = 0.3f;
        }
    }
    if (kk.amp < 0.0005f && kk.rum < 0.0005f && !kk.bn)
        return;
    if (kk.dbl && kk.n < kk.dbl && kk.n + n >= kk.dbl) { kk.e = 0.8f; kk.tamp = 0.25f; }      /* it falls once more */
    if (kk.amp >= 0.0005f) {
        if (kk.msw != 0.0f)                              /* the bump rides on the pitch: it speaks */
            kick_mid();
        kick_body(n);
        kick_shape(n);
        kick_down(y, n);
    }
    kk.n += n;
    kick_tail(y, n, g);
    if (kk.sm.left) seam_run(&kk.sm, y, n);
    kk.sm.last = y[n - 1u];
}

/* ------------------------------------------------------------- hat, clap --- */
static float bite_(float r, float q) { return q > 0.0f ? r + fm_maxf(0.0f, 0.95f - r) * q : r * (1.0f + q); }
typedef struct {
    const char *name;
    float metal, nz, hz, dec, odec, pitch, ring;
    uint8_t band;
    float atk, swp, crush, trem;         /* it breathes in (s); the filter runs so many octaves as it dies; its noise only so many times a second; it flutters (Hz) */
    float dbl;                           /* struck again so many ms later, softer: ti-tick */
    uint8_t loop;                        /* its noise is only so many values, round and round: it buzzes at a pitch, as an old game */
    const char *kind;
    float bell, bhz, bup;                /* two clean high tones that ring in it (how loud, Hz); struck again they are bup times as high */
    uint8_t rep;                         /* struck again not once but so many times, closer and closer */
} hat_t;
static const hat_t HATS[NSND] = {
    {"BONE TICK",    1.4f, 0.0f, 3900, 0.007f, 0.07f, 0.80f, 1.2f, 1, .swp = -1.6f, .kind = "SHORT"},
    {"DEATH MOTH",    0.9f, 0.6f, 6400, 0.080f, 0.24f, 1.00f, 0, 0, .kind = "OPEN"},
    {"ECLIPSE",    1.2f, 0.05f, 3000, 0.140f, 0.35f, 1.60f, 0.0f, 0, .kind = "METAL"},
    {"RATTLER",  0.0f, 1.0f, 5200, 0.030f, 0.07f, 1.00f, 0, 1, .atk = 0.014f, .kind = "SAND"},
    {"WITCH FIRE",  0.0f, 1.2f, 9500, 0.110f, 0.30f, 1.20f, 0, 0, .swp = -1.3f, .trem = 46, .kind = "FLUTTER"},
    {"TIN WIDOW",     0.5f, 0.0f, 3900, 0.130f, 0.32f, 1.90f, 2.4f, 1, .kind = "BELL"},
    {"HOLY WATER",   0.0f, 1.4f, 700, 0.110f, 0.26f, 1.00f, 0, 1, .atk = 0.018f, .swp = 4.0f, .kind = "RISES"},
    {"RUSTY NAIL",    1.4f, 0.3f, 1700, 0.050f, 0.20f, 0.45f, 0.9f, 0, .kind = "LOW METAL"},
    {"NIGHT BUG", 1.2f, 0.0f, 3300, 0.050f, 0.12f, 1.45f, 2.6f, 1, .swp = 1.2f, .trem = 33, .dbl = 74, .kind = "INSECT"},
    {"TWITCH", 0.0f, 1.0f, 12000, 0.012f, 0.08f, 1.30f, 0, 0, .dbl = 52, .kind = "TWICE"},
    {"HISS",   0.0f, 1.3f, 8200, 0.110f, 0.30f, 1.00f, 0, 1, .atk = 0.022f, .swp = -2.0f, .kind = "WHISPER"},
    {"BLACK SUN",  1.1f, 0.6f, 4600, 0.200f, 0.50f, 0.92f, 0.3f, 0, .kind = "LONG"},
    {"LUNA MOTH",    0.0f, 1.0f, 3300, 0.045f, 0.13f, 1.00f, 0, 1, .loop = 31, .kind = "BUZZ"},
    {"BONE ALTAR",  0.0f, 1.5f, 900, 0.026f, 0.10f, 0.80f, 0, 0, .crush = 3400, .kind = "STONES"},
    {"VOODOO PIN",  0.0f, 1.0f, 4600, 0.0014f, 0.02f, 1.00f, 0, 1, .kind = "PRICK"},
    {"STINGER",    0.0f, 1.4f, 2300, 0.060f, 0.20f, 0.70f, 0, 1, .crush = 11000, .loop = 24, .kind = "OLD GAME"},
    {"SILVER TOOTH", 0.0f, 0.0f, 3000, 0.170f, 0.45f, 1.00f, 0, 1, .bell = 1.0f, .bhz = 5210, .kind = "TRIANGLE"},
    {"PALE RIDER",   0.7f, 0.10f, 5200, 0.300f, 0.60f, 1.25f, 0.5f, 0, .bell = 0.30f, .bhz = 3340, .kind = "RIDE"},
    {"DEAD LEAVES",  0.0f, 1.2f, 2600, 0.009f, 0.02f, 1.00f, 0, 1, .dbl = 26, .rep = 5, .kind = "RUSTLES"},
    {"UNDEAD",       0.5f, 0.9f, 5200, 0.012f, 0.03f, 1.00f, 0, 0, .atk = 0.075f, .kind = "BACKWARDS"},
    {"CHATTERER",    0.2f, 0.0f, 2100, 0.011f, 0.02f, 0.70f, 3.2f, 1, .dbl = 41, .rep = 4, .kind = "TEETH"},
    {"NO SIGNAL",    0.0f, 1.3f, 3800, 0.075f, 0.22f, 1.00f, 0, 1, .crush = 5200, .trem = 58, .loop = 5, .kind = "RADIO"},
    {"DEAD COIN",    0.0f, 0.0f, 3000, 0.090f, 0.24f, 1.00f, 0, 1, .dbl = 58, .bell = 1.0f, .bhz = 2630, .bup = 1.335f, .kind = "COIN"},
    {"DRY ICE",      0.0f, 1.3f, 12500, 0.260f, 0.50f, 1.00f, 0, 1, .swp = -3.4f, .kind = "FALLS"},
};
static struct { uint32_t ph[6], inc[6]; float amp, dec, metal, nz, g, ring, out, atk, atkc, hz, res, swp, cr, crc, held, tr, trc; uint32_t n, dbl, loop, ln, ls, rep, gap; float rv; float bell, b1, b2, bi1, bi2, bup; uint8_t band; svf_t f, f2; svfc_t c; } hh;
static void hat_hit(uint32_t snd, const uint8_t *kb, float semis, float vel, int open)
{
    static const float R[6] = {205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f};
    const hat_t *p = &HATS[snd % NSND];
    float pt = p->pitch * fm_exp2f(semis / 12.0f + ((float)kb[3] - 50.0f) / 50.0f);
    uint32_t i;
    for (i = 0; i < 6u; i++)
        hh.inc[i] = (uint32_t)(fm_minf(R[i] * 1.6f * pt / SR, 0.45f) * 4294967296.0f);      /* a round is all 32 bits */
    hh.dec = dec_coef((open ? p->odec : p->dec) * knob_mul(kb[1], 1.6f));
    hh.metal = p->metal * 0.22f;
    hh.nz = p->nz * 0.8f;
    hh.ring = p->ring;
    hh.band = p->band;
    hh.hz = p->hz * knob_mul(kb[0], 0.8f);
    hh.res = p->band ? p->swp != 0.0f ? 0.8f : 0.55f : 0.25f;
    hh.swp = p->swp;
    hh.c = svf_set(hh.hz, hh.res);
    hh.n = 0;
    hh.atk = p->atk > 0.0f ? 0.0f : 1.0f;
    hh.atkc = p->atk > 0.0f ? 1.0f - dec_coef(p->atk) : 0.0f;
    hh.rv = p->atk > 0.05f ? 1.0f / (p->atk * knob_mul(kb[1], 1.0f) * SR) : 0.0f;      /* backwards: it swells as long as LENGTH says, and is cut */
    hh.cr = 1.0f; hh.crc = p->crush > 0.0f ? p->crush * fm_exp2f(((float)kb[3] - 50.0f) / 50.0f) / SR : 1.0f;
    hh.tr = 0.0f; hh.trc = p->trem / SR;
    hh.dbl = (uint32_t)(p->dbl * 44.1f); hh.loop = p->loop; hh.ln = 0; hh.ls = 0x5EEDu;
    hh.rep = p->rep ? p->rep : 1u; hh.gap = hh.dbl; hh.bell = p->bell; hh.bup = p->bup > 0.0f ? p->bup : 1.0f; hh.b1 = hh.b2 = 0.0f;
    hh.bi1 = fm_minf(p->bhz * pt / SR, 0.45f); hh.bi2 = fm_minf(p->bhz * pt * 1.593f / SR, 0.45f);
    hh.g = 1.2f * knob_mul(kb[2], 1.6f);
    hh.out = vel * LEV(T_HAT, snd % NSND) * even_(T_HAT, snd, (float)kb[2]);
    hh.amp = 1.0f;
}
/* the four that shape it (engine.h nk), -1..1: how sharp; how the filter runs; how much metal; it swells, or is cut short */
static float fm_logf_(float x) { float u = x - 1.0f; return r_min(u - 0.5f * u * u, -1e-6f); }      /* (of a decay's factor, always just under 1) */
static void hat_form(float bite, float swp, float metal, float swell)
{
    hh.res = bite_(hh.res, bite);
    if (bite > 0.0f) hh.out *= 1.0f - 0.3f * bite;
    hh.swp += 3.0f * swp;
    if (metal > 0.0f) { hh.metal += 0.26f * metal; hh.ring += 1.1f * metal; hh.nz *= 1.0f - 0.7f * metal; }
    else { hh.metal *= 1.0f + metal; hh.ring *= 1.0f + metal; hh.bell *= 1.0f + metal; hh.nz += (0.9f - r_min(hh.nz, 0.9f)) * -metal; }
    if (swell > 0.0f) { hh.atk = 0.0f; hh.rv = 0.0f; swell = 0.004f + 0.05f * swell * swell; hh.atkc = 1.0f - dec_coef(swell); hh.dec = dec_coef(1.8f * swell - 1.0f / (SR * fm_logf_(hh.dec))); }
    else if (swell < 0.0f) hh.dec = fm_powf(hh.dec, 1.0f - 5.0f * swell);
    hh.c = svf_set(hh.hz, hh.res);
}
RAM_FN void hat_noise(uint32_t n)         /* into dx_ */
{
    uint32_t i;
    float cr = hh.cr, c = hh.crc, h = hh.held, g = hh.nz;
    if (c >= 1.0f && !hh.loop) {
        for (i = 0; i < n; i++) dx_[i] = noise() * g;
        return;
    }
    for (i = 0; i < n; i++) {
        cr += c;
        if (cr >= 1.0f) {
            cr -= 1.0f;
            if (hh.loop) {                                /* the same few values again */
                if (hh.ln++ >= hh.loop) { hh.ln = 1; hh.ls = 0x5EEDu; }
                hh.ls = hh.ls * 1664525u + 1013904223u;
                h = (float)(int32_t)hh.ls * 4.6566129e-10f;
            } else h = noise();
        }
        dx_[i] = h * g;
    }
    hh.cr = cr; hh.held = h;
}
RAM_FN void hat_metal(uint32_t n)         /* six squares, and two of them multiplied: clang */
{
    uint32_t i, a = hh.ph[0], b = hh.ph[1], c = hh.ph[2], d = hh.ph[3], e = hh.ph[4], f = hh.ph[5];
    float t[14];
    for (i = 0; i < 7u; i++) {
        t[2u * i] = hh.metal * (6.0f - 2.0f * (float)i) + hh.ring * 0.5f;
        t[2u * i + 1u] = hh.metal * (6.0f - 2.0f * (float)i) - hh.ring * 0.5f;
    }
    for (i = 0; i < n; i++) {
        a += hh.inc[0]; b += hh.inc[1]; c += hh.inc[2]; d += hh.inc[3]; e += hh.inc[4]; f += hh.inc[5];
        dx_[i] += t[2u * ((a >> 31) + (b >> 31) + (c >> 31) + (d >> 31) + (e >> 31) + (f >> 31)) + ((a ^ f) >> 31)];
    }
    hh.ph[0] = a; hh.ph[1] = b; hh.ph[2] = c; hh.ph[3] = d; hh.ph[4] = e; hh.ph[5] = f;
}
RAM_FN void hat_part(float *y, uint32_t n, float g)
{
    svf_t f = {hh.f.a, hh.f.b}, f2 = {hh.f2.a, hh.f2.b};
    float lp, bp, hp, amp = hh.amp, dec = hh.dec, atk = hh.atk, ac = hh.atkc;
    uint32_t i;
    svfc_t c;
    if (hh.swp != 0.0f) {                                 /* (svf_set, from RAM) */
        float w = 3.14159265f * r_clamp(hh.hz * r_exp2(hh.swp * (1.0f - amp)), 200.0f, 15000.0f) / SR;
        hh.c.g = r_sinpi(w) / r_sinpi(1.57079637f - w);
        hh.c.d = 1.0f / (1.0f + hh.c.g * (hh.c.g + hh.c.k));
    }
    c.g = hh.c.g; c.k = hh.c.k; c.d = hh.c.d;
    if (hh.nz > 0.0f) hat_noise(n);
    else for (i = 0; i < n; i++) dx_[i] = 0.0f;
    if (hh.metal > 0.0f || hh.ring > 0.0f) hat_metal(n);
    UN2 for (i = 0; i < n; i++) {
        svf_run(&f, &c, dx_[i], &lp, &bp, &hp);
        dx_[i] = hp;
    }
    if (hh.band)
        UN2 for (i = 0; i < n; i++) { svf_run(&f2, &c, dx_[i], &lp, &bp, &hp); dx_[i] = bp; }
    else
        UN2 for (i = 0; i < n; i++) { svf_run(&f2, &c, dx_[i], &lp, &bp, &hp); dx_[i] = hp; }
    if (hh.bell > 0.0f) {
        float b1 = hh.b1, b2 = hh.b2, i1 = hh.bi1, i2 = hh.bi2, l = hh.bell * 0.5f;
        for (i = 0; i < n; i++) {
            b1 += i1; if (b1 >= 1.0f) b1 -= 1.0f;
            b2 += i2; if (b2 >= 1.0f) b2 -= 1.0f;
            dx_[i] += (r_sin1(b1) + 0.7f * r_sin1(b2)) * l;
        }
        hh.b1 = b1; hh.b2 = b2;
    }
    hh.f.a = r_flush(f.a); hh.f.b = r_flush(f.b); hh.f2.a = r_flush(f2.a); hh.f2.b = r_flush(f2.b);
    g *= hh.out;
    lp = hh.g;
    if (hh.rv > 0.0f && atk < 1.0f)
        for (i = 0; i < n; i++) {
            atk += hh.rv;
            if (atk >= 1.0f) { atk = 1.0f; amp *= dec; }
            y[i] = sat(dx_[i] * lp) * amp * g * atk * atk * atk;
        }
    else for (i = 0; i < n; i++) {
        y[i] = sat(dx_[i] * lp) * amp * g * atk;
        amp *= dec;
        atk += (1.0f - atk) * ac;
    }
    hh.amp = amp; hh.atk = atk;
    if (hh.trc > 0.0f) {
        float tr = hh.tr, tc = hh.trc;
        for (i = 0; i < n; i++) {
            tr += tc;
            if (tr >= 1.0f) tr -= 1.0f;
            if (tr > 0.5f) y[i] *= 0.12f;
        }
        hh.tr = tr;
    }
}
RAM_FN void hat_block(float *y, uint32_t n, float g)
{
    uint32_t i, m = n;
    for (i = 0; i < n; i++) y[i] = 0.0f;
    if (hh.amp < 0.0005f && !hh.dbl) return;
    if (hh.dbl) {                                         /* struck again */
        if (hh.dbl > n) hh.dbl -= n;
        else {
            m = hh.dbl - 1u;
            hh.gap = hh.gap * 7u / 8u;
            hh.dbl = --hh.rep ? r_maxu(hh.gap, SUB + 1u) : 0u;
            if (m) hat_part(y, m, g);
            hh.amp = 0.75f;
            hh.bi1 = r_min(hh.bi1 * hh.bup, 0.45f); hh.bi2 = r_min(hh.bi2 * hh.bup, 0.45f);
            y += m;
            m = n - m;
        }
    }
    hat_part(y, m, g);
}

typedef struct { const char *name; float hz, res, dec, tone, tl, tdec, drv; uint8_t bursts; float tsw, gap; float t2, l2; uint8_t knk; float kup; const char *kind; float vox, fsw, hold, atk; } clap_t;      /* tsw: the tone falls so much (0: 0.8); gap: between the hands, ms (0: 10);
                                          * t2, l2: a second tone, so many times as high, and how loud: wood; knk: its tone is knocked so many times more, gap apart, each kup times as high;
                                          * vox: a throat in place of the noise (0..1), at its tone; fsw: the filter runs so many octaves while it dies; hold: it stays whole so long, then shut (s); atk: it swells first (s) */
static const clap_t CLAPS[NSND] = {
    {"COLD HANDS",    1300, 0.55f, 0.090f,   0, 0.0f, 0.05f, 1.6f, 3, .kind = "HANDS"},
    {"SKIN DRUM",   2400, 0.15f, 0.110f, 190, 0.8f, 0.07f, 1.1f, 0, .kind = "DRUM"},
    {"KNOCK KNOCK",     3200, 0.60f, 0.004f, 455, 0.7f, 0.014f, 1.5f, 0, .tsw = 0.05f, .t2 = 3.66f, .l2 = 0.9f, .kind = "WOOD"},
    {"MOON CULT",    2900, 0.55f, 0.130f, 185, 0.45f, 0.05f, 1.3f, 3, .kind = "HANDS+DRUM"},
    {"NECK SNAP",   7600, 0.10f, 0.030f, 230, 0.7f, 0.022f, 3.4f, 0, .tsw = 2.6f, .kind = "SHOT"},
    {"CATACOMB",    1100, 0.40f, 0.260f,   0, 0.0f, 0.05f, 1.4f, 4, .kind = "ROOM"},
    {"ASHES",    3400, 0.10f, 0.150f, 0, 0.0f, 0.02f, 0.8f, 1, .kind = "NOISE"},
    {"TAIL EATER",    2000, 0.75f, 0.090f, 900, 0.7f, 0.040f, 1.1f, 2, .tsw = 4.0f, .gap = 26, .kind = "FALLS"},
    {"ANCESTOR",  2600, 0.20f, 0.120f, 240, 1.0f, 0.05f, 4.0f, 0, .kind = "HARD"},
    {"BONE ORACLE",     1500, 0.70f, 0.006f, 980, 0.9f, 0.012f, 1.7f, 0, .tsw = 0.5f, .gap = 24, .t2 = 2.41f, .l2 = 0.5f, .knk = 4, .kup = 0.80f, .kind = "RATTLE"},
    {"EGO DEATH", 7800, 0.10f, 0.035f, 900, 1.0f, 0.045f, 2.6f, 0, .tsw = 4.0f, .kind = "SHARP"},
    {"FLAYED",     900, 0.50f, 0.060f, 160, 0.4f, 0.04f, 2.2f, 1, .kind = "SKIN"},
    {"HELL GATE", 1900, 0.85f, 0.140f, 517, 0.7f, 0.12f, 2.6f, 0, .kind = "METAL"},
    {"THE BARON",  600, 0.30f, 0.340f, 110, 0.8f, 0.14f, 3.0f, 2, .kind = "LOW"},
    {"SCARAB",     6500, 0.80f, 0.030f, 1900, 0.6f, 0.050f, 1.2f, 4, .tsw = 0.3f, .gap = 21, .kind = "INSECT"},
    {"SUPERNOVA",    1400, 0.35f, 0.220f, 150, 1.0f, 0.10f, 7.0f, 1, .kind = "BLAST"},
    {"EMPTY HALL",   2900, 0.10f, 0.010f, 0, 0.0f, 0.05f, 2.4f, 0, .hold = 0.190f, .kind = "SHUTS"},
    {"TRIBE SHOUT",   900, 0.90f, 0.070f, 210, 0.0f, 0.10f, 3.0f, 0, .tsw = 0.5f, .vox = 0.9f, .fsw = 0.9f, .hold = 0.030f, .kind = "SHOUT"},
    {"GLASS EYE",    6500, 0.50f, 0.008f, 2790, 0.7f, 0.110f, 1.0f, 0, .tsw = 0.01f, .t2 = 1.512f, .l2 = 0.6f, .kind = "GLASS"},
    {"DRY TWIG",     4200, 0.60f, 0.003f, 1310, 0.9f, 0.008f, 1.6f, 0, .tsw = 0.1f, .gap = 68, .t2 = 1.47f, .l2 = 0.8f, .knk = 1, .kup = 1.26f, .kind = "STICKS"},
    {"GUNPOWDER",    7000, 0.35f, 0.190f, 70, 0.9f, 0.09f, 3.6f, 0, .tsw = 3.0f, .fsw = -4.6f, .kind = "EXPLODES"},
    {"WET ROPE",     1200, 0.80f, 0.045f, 0, 0.0f, 0.05f, 2.4f, 0, .fsw = 3.4f, .atk = 0.030f, .kind = "WHIP"},
    {"IRON CHAINS",  5200, 0.93f, 0.030f, 2310, 0.35f, 0.020f, 1.6f, 6, .tsw = 0.05f, .gap = 23, .t2 = 1.73f, .l2 = 0.3f, .kind = "CHAINS"},
    {"RISEN",        1500, 0.45f, 0.016f, 0, 0.0f, 0.03f, 2.0f, 0, .atk = 0.110f, .kind = "BACKWARDS"},
};
static struct { float amp, dec, tph, tf, ta, td, tl, g, out, tsw, t2, l2, tph2, kup; int32_t burst_t, gap, knk_t; uint32_t bursts, knk; svf_t f; svfc_t c; float vox, vph, fsw, hz, res, atk, atkc; int32_t hold; } cl;
static void clap_hit(uint32_t snd, const uint8_t *kb, float semis, float vel)
{
    const clap_t *p = &CLAPS[snd % NSND];
    float pt = fm_exp2f(semis / 12.0f + ((float)kb[3] - 50.0f) / 50.0f);
    cl.c = svf_set(p->hz * knob_mul(kb[0], 0.9f) * pt, p->res);
    cl.dec = dec_coef(p->dec * knob_mul(kb[1], 1.6f));
    cl.tf = p->tone * pt / SR;
    cl.ta = 1.0f;
    cl.td = dec_coef(p->tdec);
    cl.tl = p->tl;
    cl.g = p->drv * knob_mul(kb[2], 1.8f);
    cl.out = vel * LEV(T_CLAP, snd % NSND) * even_(T_CLAP, snd, (float)kb[2]);
    cl.amp = 1.0f;
    cl.bursts = p->bursts;
    cl.gap = p->gap > 0.0f ? (int32_t)(p->gap * 44.1f) : 420;
    cl.burst_t = cl.gap;
    cl.tsw = p->tsw > 0.0f ? p->tsw : 0.8f;
    cl.t2 = p->t2; cl.l2 = p->l2; cl.tph2 = 0.0f;
    cl.knk = p->knk; cl.kup = p->kup; cl.knk_t = cl.gap;
    cl.vox = p->vox; cl.vph = 0.0f; cl.fsw = p->fsw; cl.res = p->res; cl.hz = p->hz * knob_mul(kb[0], 0.9f) * pt;
    cl.hold = (int32_t)(p->hold * knob_mul(kb[1], 1.0f) * SR);
    cl.atk = p->atk > 0.0f ? 0.0f : 1.0f; cl.atkc = p->atk > 0.0f ? 1.0f / (p->atk * knob_mul(kb[1], 1.0f) * SR) : 0.0f;
}
static void clap_form(float bite, float swp, float body, float swell)
{
    cl.res = bite_(cl.res, bite);
    cl.fsw += 3.0f * swp;
    if (body > 0.0f) { if (cl.tf <= 0.0f) { cl.tf = 185.0f / SR; cl.td = dec_coef(0.06f); } cl.tl += (1.0f - r_min(cl.tl, 1.0f)) * body; }
    else { cl.tl *= 1.0f + body; cl.l2 *= 1.0f + body; }
    if (swell > 0.0f) { cl.atk = 0.0f; cl.atkc = 1.0f / ((0.006f + 0.18f * swell * swell) * SR); cl.bursts = 0; }
    else if (swell < 0.0f) { cl.dec = fm_powf(cl.dec, 1.0f - 5.0f * swell); cl.hold = (int32_t)((float)cl.hold * (1.0f + swell)); }
    cl.c = svf_set(cl.hz, cl.res);
}
AI float blep(float ph, float inc)     /* a saw's or square's step, rounded over one sample each side */
{
    if (ph < inc) {
        ph /= inc;
        return ph + ph - ph * ph - 1.0f;
    }
    if (ph > 1.0f - inc) {
        ph = (ph - 1.0f) / inc;
        return ph * ph + ph + ph + 1.0f;
    }
    return 0.0f;
}
/* .. a saw meets its step only as it wraps, a pulse also at its width d: everywhere else one comparison is enough */
AI float saw_at(float *ph, float inc)
{
    float p = *ph + inc, x;
    if (p <= 1.0f - inc) { *ph = p; return p + p - 1.0f; }
    if (p >= 1.0f) p -= 1.0f;
    *ph = p;
    x = blep(p, inc);
    return p + p - 1.0f - x;
}
RAM_FN void clap_noise(float *y, uint32_t n)     /* a clap is several hands: the noise starts again, 10 ms apart */
{
    float amp = cl.amp, dec = cl.dec, lp, bp, hp;
    svf_t f = {cl.f.a, cl.f.b};
    svfc_t c;
    uint32_t i;
    if (cl.fsw != 0.0f) {                                 /* (svf_set, from RAM) */
        float w = 3.14159265f * r_clamp(cl.hz * r_exp2(cl.fsw * (cl.atk < 1.0f ? cl.atk : 1.0f - amp)), 80.0f, 15000.0f) / SR;
        cl.c.g = r_sinpi(w) / r_sinpi(1.57079637f - w);
        cl.c.d = 1.0f / (1.0f + cl.c.g * (cl.c.g + cl.c.k));
    }
    c.g = cl.c.g; c.k = cl.c.k; c.d = cl.c.d;
    if (cl.vox > 0.0f) {                                  /* a throat: a saw at its tone, falling as the shout ends */
        float ph = cl.vph, inc = r_min(cl.tf * (1.0f + cl.tsw * amp), 0.4f), q = cl.vox;
        for (i = 0; i < n; i++) {
            float x = saw_at(&ph, inc);
            svf_run(&f, &c, noise() * (1.0f - q) + x * q, &lp, &bp, &hp);
            dx_[i] = bp * 1.6f + lp * 0.2f;
        }
        cl.vph = ph;
    } else UN2 for (i = 0; i < n; i++) {
        svf_run(&f, &c, noise(), &lp, &bp, &hp);
        dx_[i] = bp * 1.3f + hp * 0.25f;
    }
    cl.f.a = f.a; cl.f.b = f.b;
    if (cl.atk < 1.0f) {                                  /* it comes from nothing, straight up, and is cut */
        float a = cl.atk;
        for (i = 0; i < n; i++) { a += cl.atkc; if (a >= 1.0f) { a = 1.0f; amp *= dec; } y[i] = dx_[i] * amp * a * a; }
        cl.atk = a;
    } else if (cl.hold > 0 && !cl.bursts) {               /* whole, until the door shuts */
        cl.hold -= (int32_t)n;
        for (i = 0; i < n; i++) y[i] = dx_[i] * amp;
    } else if (cl.bursts || cl.knk) {
        int32_t t = cl.burst_t, kt = cl.knk_t;
        uint32_t knk = cl.knk;
        for (i = 0; i < n; i++) {
            if (cl.bursts) {
                amp *= 0.992f;
                if (--t <= 0) { t = cl.gap; cl.bursts--; amp = 1.0f; }
            } else amp *= dec;
            y[i] = dx_[i] * amp;
            if (knk && --kt <= 0) { knk--; kt = cl.gap * 4 / 5; amp = 0.6f; }      /* (its tone: clap_tone, which keeps the count) */
        }
        cl.burst_t = t;
    } else
        for (i = 0; i < n; i++) { amp *= dec; y[i] = dx_[i] * amp; }
    cl.amp = amp;
}
RAM_FN void clap_tone(float *y, uint32_t n)
{
    float ph = cl.tph, p2 = cl.tph2, ta = cl.ta, td = cl.td, tf = cl.tf, sw = cl.tsw, tl = cl.tl, l2 = cl.t2 > 0.0f ? cl.l2 : 0.0f, i2 = r_min(tf * cl.t2, 0.49f), x;
    uint32_t i;
    for (i = 0; i < n; i++) {
        ph += r_min(tf * (1.0f + ta * sw), 0.49f);
        if (ph >= 1.0f) ph -= 1.0f;
        x = r_sin1(ph) * tl;
        if (l2 > 0.0f) {
            p2 += i2;
            if (p2 >= 1.0f) p2 -= 1.0f;
            x += r_sin1(p2) * l2;
        }
        y[i] += x * ta;
        ta *= td;
        if (cl.knk && --cl.knk_t <= 0) {                  /* falling bones: the knocks come closer and go lower */
            cl.gap = cl.gap * 4 / 5;
            cl.knk_t = cl.gap;
            cl.knk--;
            ta = 0.85f;
            tf *= cl.kup;
            i2 = r_min(tf * cl.t2, 0.49f);
        }
    }
    cl.tph = ph; cl.tph2 = p2; cl.ta = ta; cl.tf = tf;
}
RAM_FN void clap_block(float *y, uint32_t n, float g)
{
    uint32_t i;
    for (i = 0; i < n; i++) y[i] = 0.0f;
    if (cl.amp < 0.0005f && cl.ta < 0.0005f && !cl.knk) return;
    if (cl.amp >= 0.0005f || cl.bursts || cl.knk) clap_noise(y, n);
    if (cl.ta >= 0.0005f || cl.knk) clap_tone(y, n);
    g *= cl.out;
    for (i = 0; i < n; i++) y[i] = sat(y[i] * cl.g) * g;
}

/* ---------------------------------------------------------------- voices --- */
enum { SAW, SQR, SIN, TRI, PUL, SUP,     /* PUL a thin pulse; SUP five saws apart (oscillator 1 only) */
       WIN, FLD, TAB, BYT, STR, TUB, FBK, MOD, GRN, PWM };        /* oscillator 1 only, each a way of its own to make a tone: WIN a sine that rings rx times in every round and dies in it
                                          * (a sweep no filter makes); FLD a sine folded into itself, rx deep; TAB digital waves, from number rx to its neighbours; BYT a formula
                                          * instead of a wave, number rx; STR a string, TUB a
                                          * tube (odd overtones): noise going round in a line as long as the note, for rx seconds; FBK a sine that bends itself, rx deep: from
                                          * pure through a saw to a scream; MOD struck things: five tones that ring and die each at its own speed, number rx of MODS;
                                          * GRN it plays what the mix sounded like rx sixteenths ago, rxl sixteenths of it round and round, backwards if rxe < 0;
                                          * PWM a pulse rx wide, whose width the envelope (rxe) and the LFO (rxl) move */
#define SIN1 99u                         /* (osc: SIN with nothing bending it) */
enum { LP, LAD, BP, HP, VOW };           /* filters: state-variable low-pass, a driven 4-pole ladder, band, high; VOW a mouth: three formants, from vowel vo1 to vo2 */
typedef struct {
    uint8_t w1, w2, w3, flt;
    float s2, s3, l2, l3;                /* oscillators 2 and 3: semitones from the note, levels */
    float fmr, fma, nz;                  /* FM: ratio, index (falls with the filter's envelope); noise */
    float cut, res, fenv, fdec, adec;    /* Hz, 0..1, octaves, s, s */
    float swp, swt, drv, lfr, lfd;       /* pitch sweep (octaves, s), drive, filter LFO (Hz, octaves) */
    float atk, vib, det;                 /* attack (s), vibrato (semitones), SUP's spread (semitones) */
    float echo, rev, cho, base;          /* sends; the MIDI note of degree 0 */
    float rx, rxe, rxl;                  /* WIN, FLD: how much, how far the envelope moves it (octaves), how far the LFO */
    float ring, fold, vo1, vo2;          /* oscillator 2 times 1, not beside it (0..1); the whole folded (0..1); vowels 0 A 1 E 2 I 3 O 4 U */
    float lfs, chp;                      /* the LFO goes round once in so many sixteenths, with the beat (0: lfr, free); it is chopped, once in so many sixteenths */
} syn_t;                                 /* a field left out is 0, or its usual value (syn_def) */
#include "syns_z.h"                      /* the 120 sounds, packed: written in tools/syns_src.h, made by tools/gen_syns.py. Laid out whole they took 17 KB, two thirds of it nothing */
static void syn_get(syn_t *p, uint32_t row, uint32_t snd)      /* one of them laid out again */
{
    const uint8_t *q = &SYN_Z[SYN_AT[row * NSND + snd]]; uint32_t *w = (uint32_t *)(void *)&p->s2, i, m = 0;
    p->w1 = q[0]; p->w2 = q[1]; p->w3 = q[2]; p->flt = q[3]; q += 4;
    for (i = 0; i < SYN_NF; i++) {
        if (!(i & 7u)) m = *q++;
        if (m & 1u) { uint32_t k = *q++; if (k >= 0xF0u) k = (k - 0xF0u) << 8 | *q++; w[i] = SYN_W[k]; } else w[i] = 0;
        m >>= 1;
    }
}
/* what kind of tone it is, in a word: read from how it is made, so it cannot be wrong */
static const char *syn_kind(uint32_t row, uint32_t i)
{
    static const char *const W[16] = {"SAW", "SQUARE", "PURE", "SOFT", "THIN", "FAT", "SWEEP", "FOLDED", "DIGITAL", "BYTES", "STRING", "TUBE", "SCREAM", "STRUCK", "EATS THE MIX", "HOLLOW"};
    static syn_t u; const syn_t *p = &u; const char *k = SYN_KIND[row * NSND + i % NSND];      /* (what it is called beside its name, where the words here would not say it) */
    if (k) return k;
    syn_get(&u, row, i % NSND);
    if (p->flt == VOW) return "MOUTH";
    if (p->w1 >= SUP) return W[p->w1];
    if (p->ring > 0.0f) return "RING";
    if (p->fold > 0.0f) return "FOLDED";
    if (p->nz > 0.5f) return "NOISE";
    if (p->fma > 1.0f) return "METAL";
    if (p->flt == LAD) return "ACID";
    if (p->flt == BP) return "HOLLOW";
    return p->l3 > 0.0f && p->w1 == SAW ? "CHORD" : W[p->w1];
}
static int syn_row(uint32_t t) { return t == T_BASS ? 0 : t == T_PERC ? 1 : t == T_ACID ? 2 : t == T_STAB ? 3 : t == T_DRONE ? 4 : -1; }

typedef struct {
    const syn_t *p; uint8_t sid;         /* the sound it plays, and which */
    float p1, p2, p3, pm, sp[4], note, tgt;
    float fe, fed, amp, ad, sw, swd, atk, atkc, lfo, vibp, vel, drv, cutm, last;
    float l1, l2, l3, l4;                /* the ladder */
    float mod;                           /* octaves on the filter, from the phrase (engine.h) */
    float i1, i2, i3, im, acc;
    float rw, sl, ex, dcx, dcy;          /* WIN, FLD: where the ring is; the string: its damping, what still plucks it; no DC */
    uint32_t sw_;                        /* .. and where in its line it is */
    svf_t f2, f3;                        /* the mouth has three */
    float gl, bend, held;                /* how fast it glides (0: the usual slide); how far it is bent; how long a key has held it, s */
    svf_t f;
    svfc_t c;
    float velk; uint8_t snd_;            /* its level before DIRT is evened out (even_) */
    float cutk, drvk;                    /* TONE and DIRT are heard while it sounds: what the blow itself gave to both (live_) */
    float ma[5], gg;                     /* MOD: how loud each of its tones still is; the chop */
    seam_t sm;
} voice_t;
static float live_t[5] = {-1, -1, -1, -1, -1}, live_d[5];      /* TONE and DIRT of each voice as they are this very moment, 0..100 (engine.h); below 0: as they were at the blow */
static voice_t vc[5];
/* .. and what the player adds to each of them by hand (engine.h nk): res how sharp, -1..1; env octaves on the filter's blow; sub -1 no lows .. 1 a sine an octave under
 * it; swell s before it is whole; knock octaves its pitch falls at the blow */
static struct { float res, env, sub, swell, knock, ph, hp, g, lv, bnd, gate, gg; } nx[5];      /* (bnd semitones, gate how far it is shut: LIFE, life.h) */
static volatile uint8_t strain;          /* the chip cannot keep up (engine.h, spare_time): 1 no room, 2 PERC and DRONE rest too */
#define STR_N 2048u
static float str_buf[5][STR_N] PLAT_POOL;
static float tab_[8][33];                /* the waves of TAB */
static uint8_t tab_ok;
static volatile uint8_t sus;             /* row + 1 of the voice a held key sustains */
static volatile int8_t bend_to[5];       /* semitones a finger bends each voice to: OCT held on the melody pages */
static volatile float bend_wheel[5];     /* .. and the wheel of a keyboard outside, two semitones either way */

static const int8_t TUNES[9] = {-24, -17, -12, -5, 0, 7, 12, 19, 24};   /* a synth's TUNE: octaves and fifths only */
static int32_t tune_of(uint32_t k) { return TUNES[(k * 8u + 50u) / 100u > 8u ? 8u : (k * 8u + 50u) / 100u]; }

/* eight digital waves from the overtones they have, thirty-two steps each, worked out once; TAB moves between neighbours */
static void tabs_make(void)
{
    static const int8_t H[8][10] = {     /* pairs: which overtone, how loud (100: full) */
        {1, 60, 3, 70, 8, 60, 9, 45, 0, 0}, {1, 90, 7, 70, 11, 55, 0, 0, 0, 0}, {2, 60, 5, 90, 6, 80, 12, 40, 0, 0}, {1, 100, 4, 60, 10, -70, 15, 50, 0, 0},
        {1, 50, 2, 80, 13, 60, 14, -60, 0, 0}, {3, 80, 4, 80, 5, -80, 1, 30, 0, 0}, {1, 80, 6, 50, 7, 50, 8, 50, 15, -40}, {2, 70, 9, 70, 10, 70, 3, 40, 0, 0}};
    uint32_t k, i, j;
    for (k = 0; k < 8u; k++) {
        float m = 0.01f, *t = tab_[k];
        for (i = 0; i < 32u; i++) {
            float q = 0.0f;
            for (j = 0; j < 10u && H[k][j]; j += 2u) q += (float)H[k][j + 1u] * fm_sin_turns((float)((i * (uint32_t)H[k][j]) & 31u) / 32.0f);
            t[i] = q;
            m = fm_maxf(m, fm_fabsf(q));
        }
        for (i = 0; i < 32u; i++) t[i] /= m;
        t[32] = t[0];
    }
    tab_ok = 1;
}
/* things one can strike: how many times as high each of the five tones is, how loud, and how much of the sound's length it lasts */
typedef struct { float r[5], a[5], d[5]; } kmode_t;
#define NMOD 7u
static const kmode_t MODS[NMOD] = {
    {{1.0f, 3.93f, 9.24f, 13.1f, 2.01f}, {1.0f, 0.42f, 0.20f, 0.10f, 0.06f}, {1.0f, 0.30f, 0.12f, 0.06f, 0.5f}},          /* 0 a wooden bar */
    {{1.0f, 1.006f, 2.71f, 5.15f, 8.10f}, {0.8f, 0.6f, 0.55f, 0.35f, 0.15f}, {1.0f, 0.95f, 0.6f, 0.35f, 0.2f}},           /* 1 a bowl: two that beat against each other */
    {{1.0f, 1.483f, 2.24f, 3.32f, 4.87f}, {0.9f, 1.0f, 0.4f, 0.35f, 0.25f}, {1.0f, 0.8f, 0.35f, 0.25f, 0.15f}},           /* 2 a cow's bell */
    {{1.0f, 2.32f, 4.25f, 6.63f, 9.38f}, {0.7f, 0.6f, 0.5f, 0.4f, 0.25f}, {1.0f, 0.7f, 0.5f, 0.35f, 0.25f}},              /* 3 glass */
    {{1.0f, 6.27f, 2.0f, 17.55f, 3.01f}, {1.0f, 0.30f, 0.18f, 0.08f, 0.05f}, {1.0f, 0.16f, 0.5f, 0.05f, 0.3f}},           /* 4 an iron tongue under a thumb */
    {{0.5f, 1.0f, 1.19f, 1.5f, 2.74f}, {0.6f, 0.8f, 0.7f, 0.4f, 0.4f}, {1.2f, 1.0f, 0.7f, 0.5f, 0.3f}},                   /* 5 a church bell, its minor third in it */
    {{1.0f, 1.59f, 2.14f, 2.65f, 3.50f}, {1.0f, 0.75f, 0.55f, 0.45f, 0.35f}, {1.0f, 0.5f, 0.4f, 0.3f, 0.25f}}};           /* 6 an oil drum, a stretched skin */
static syn_t syn_now[5];                 /* the sound each voice plays */
static void syn_hit(uint32_t row, uint32_t snd, const uint8_t *kb, float semis, float vel, int slide, float hard, uint32_t glide)
{
    voice_t *v = &vc[row];
    const syn_t *p = &syn_now[row];
    int other = !v->p || v->sid != snd % NSND;               /* another sound slides in under the same note: what the last one kept for its own way of making a tone means nothing here */
    if (strain > 1u && (row == 1u || row == 4u)) return;
    if (other) syn_get(&syn_now[row], row, snd % NSND);
    v->p = p; v->sid = (uint8_t)(snd % NSND);
    if (other) { v->rw = -1.0f; v->sl = v->ex = 0.0f; }      /* (rw below nothing: start where it is to be) */
    v->tgt = (p->base > 0.0f ? p->base : 43.0f) + semis + (float)tune_of(kb[3]);
    while (v->tgt > (kb[3] > 50u ? 94.0f : 100.0f)) v->tgt -= 12.0f;      /* TUNE to the right, or an arpeggio over all its octaves: up to where it whistles, not beyond; the same note, an octave lower */
    v->gl = glide ? 32.0f / (SR * 0.012f * fm_exp2f((float)glide * 0.055f)) : 0.0f;      /* 12 ms to half a second */
    if (!slide || v->amp < 0.01f) {
        if (!glide || v->note <= 0.0f) v->note = v->tgt;      /* (gliding: from wherever the last note was) */
        if (v->amp < 0.01f || row <= 1u || p->atk > 0.0f || nx[row].swell > 0.0f) {   /* bass and drums start alike each time: a steady punch */
            v->p1 = v->p2 = v->p3 = v->pm = 0.0f;
            v->atk = 0.0f;
            seam_cut(&v->sm);
        } else {
            v->atk *= 0.5f;
        }
        v->sw = 1.0f;
        v->fe = 1.0f;
    }
    float held_ = v->amp * v->vel;
    v->amp = 1.0f;
    v->atkc = p->atk + nx[row].swell > 0.0f ? 1.0f - dec_coef(p->atk + nx[row].swell) : 0.02f;
    v->fed = dec_coef((p->fdec > 0.0f ? p->fdec : 0.1f) * knob_mul(kb[1], 1.2f));
    v->ad = dec_coef((p->adec > 0.0f ? p->adec : 0.1f) * knob_mul(kb[1], 1.8f) * (slide ? 1.8f : 1.0f));
    if (nx[row].swell > 0.0f) {          /* it dies only once it has come */
        v->fed = dec_coef((p->fdec > 0.0f ? p->fdec : 0.1f) * knob_mul(kb[1], 1.2f) + 0.8f * nx[row].swell);
        v->ad = dec_coef((p->adec > 0.0f ? p->adec : 0.1f) * knob_mul(kb[1], 1.8f) * (slide ? 1.8f : 1.0f) + 1.6f * nx[row].swell);
    }
    v->swd = dec_coef(p->swt > 0.0f ? p->swt : 0.01f);
    v->cutk = (1.0f + hard * 0.8f) * (vel > 0.9f ? 1.5f : 1.0f);
    v->cutm = knob_mul(kb[0], 2.6f) * v->cutk;
    v->drvk = (p->drv > 0.0f ? p->drv : 1.5f) * (1.0f + hard * 0.7f);
    v->drv = knob_mul(kb[2], 2.6f) * v->drvk;
    v->velk = vel * LEV(TRK[row], snd % NSND); v->snd_ = (uint8_t)(snd % NSND);
    v->vel = v->velk * even_(TRK[row], snd, (float)kb[2]);
    if (p->w1 == STR || p->w1 == TUB) v->ex = 1.0f;      /* plucked: one round of noise */
    if (p->w1 == BYT) v->sw_ = 0, v->sl = 0.0f;
    if (p->w1 == FBK && !slide) v->sl = v->ex = 0.0f;
    if (p->w1 == MOD && (!slide || other)) {
        const kmode_t *m = &MODS[(uint32_t)p->rx % NMOD];
        float w = fm_clampf(fm_sqrtf(v->cutm), 0.35f, 2.2f), u = 1.0f;
        uint32_t i;
        for (i = 0; i < 5u; i++, u *= w) v->ma[i] = m->a[i] * (i ? u : 1.0f);      /* TONE: how hard the stick is */
        v->ex = 1.0f;
    }
    if (p->w1 == GRN) {                                  /* from here on; it reads behind the pen, never beyond it */
        float b = fm_minf(fm_maxf(p->rx, 1.0f) * step_fr, (float)RING_N - 9000.0f);
        v->sw_ = ring_w - (uint32_t)b;
        v->sl = 0.0f;
    }
    if (!tab_ok) tabs_make();
    if (slide && held_ > 0.01f * v->vel) {
        v->atk *= fm_minf(held_ / v->vel, 1.0f);
        v->atkc = 0.0015f;
    }
    if (row == 2u && vel > 0.9f) {
        { float a = fm_exp2f(0.6f * v->acc); v->cutm *= a; v->cutk *= a; }
        v->fed = dec_coef((p->fdec > 0.0f ? p->fdec : 0.1f) * 0.8f * knob_mul(kb[1], 1.2f));
        v->acc += 1.0f;
    }
}

AI float pul_at(float *ph, float inc, float d)
{
    float p = *ph + inc, x, q;
    if (p >= 1.0f) p -= 1.0f;
    *ph = p;
    q = p - d;
    x = (q < 0.0f ? 1.0f : -1.0f) + (1.0f - 2.0f * d);
    if (p < inc || p > 1.0f - inc) x += blep(p, inc);
    if (q > -inc && q < inc) x -= blep(q < 0.0f ? q + 1.0f : q, inc);
    return x;
}
AI float osc(uint32_t w, float *ph, float inc, float fm)
{
    float p;
    if (w == SAW || w == SUP) return saw_at(ph, inc);
    if (w == SQR || w == PUL) return pul_at(ph, inc, w == PUL ? 0.22f : 0.5f);
    p = *ph + inc;
    if (p >= 1.0f) p -= 1.0f;
    *ph = p;
    if (w == SIN) return r_sin(p + fm);
    if (w == SIN1) return r_sin1(p);
    return 4.0f * r_abs(p - 0.5f) - 1.0f;
}

/* a voice, 32 frames at a time in short loops, each with few enough values to stay in registers; they run from RAM */
static float vx_[SUB], vf_[SUB];         /* the voice under way; its FM */
#define OSC_LOOP(W, FM, PUT) for (i = 0; i < n; i++) { float o = osc(W, &p, inc, FM); PUT; } break
static __attribute__((noinline)) PLAT_RAM_CODE void osc_add(uint32_t w, float *ph, float inc, int fm, float lev, uint32_t n)    /* lev 0: the first one */
{
    float p = *ph;
    uint32_t i;
    if (lev <= 0.0f) {                               /* the first one is written, not added to nothing: a pass over the block less */
        switch (w) {
        case SIN: if (fm) { OSC_LOOP(SIN, vf_[i], vx_[i] = o); } UN2 OSC_LOOP(SIN1, 0.0f, vx_[i] = o);
        case TRI: UN2 OSC_LOOP(TRI, 0.0f, vx_[i] = o);
        case SQR: OSC_LOOP(SQR, 0.0f, vx_[i] = o);
        case PUL: OSC_LOOP(PUL, 0.0f, vx_[i] = o);
        default: UN2 OSC_LOOP(SAW, 0.0f, vx_[i] = o);
        }
        *ph = p;
        return;
    }
    switch (w) {
    case SIN: if (fm) { OSC_LOOP(SIN, vf_[i], vx_[i] += o * lev); } UN2 OSC_LOOP(SIN1, 0.0f, vx_[i] += o * lev);
    case TRI: UN2 OSC_LOOP(TRI, 0.0f, vx_[i] += o * lev);
    case SQR: OSC_LOOP(SQR, 0.0f, vx_[i] += o * lev);
    case PUL: OSC_LOOP(PUL, 0.0f, vx_[i] += o * lev);
    default: UN2 OSC_LOOP(SAW, 0.0f, vx_[i] += o * lev);
    }
    *ph = p;
}
static __attribute__((noinline)) PLAT_RAM_CODE void fm_make(voice_t *v, float fma, uint32_t n)
{
    float p = v->pm, inc = v->im, fe = v->fe, fed = v->fed;
    uint32_t i;
    for (i = 0; i < n; i++) {
        vf_[i] = osc(SIN1, &p, inc, 0.0f) * fma * 0.16f * fe;
        fe *= fed;
    }
    v->pm = p;
}
static __attribute__((noinline)) PLAT_RAM_CODE void win_make(float *ph, float inc, float r, float dr, uint32_t n)
{
    float p = *ph;
    uint32_t i;
    for (i = 0; i < n; i++) {
        p += inc;
        if (p >= 1.0f) p -= 1.0f;
        vx_[i] = (1.0f - p) * r_sin(p * r) * 1.5f;
        r += dr;
    }
    *ph = p;
}
static __attribute__((noinline)) PLAT_RAM_CODE void fld_make(float *ph, float inc, float r, float dr, uint32_t n)
{
    float p = *ph;
    uint32_t i;
    for (i = 0; i < n; i++) {
        p += inc;
        if (p >= 1.0f) p -= 1.0f;
        vx_[i] = r_sin(r * (r_sin1(p) + 0.35f));      /* (a little to one side: the even overtones too) */
        r += dr;
    }
    *ph = p;
}
static __attribute__((noinline)) PLAT_RAM_CODE void tab_run(float *ph, float inc, const float *t, float m, float dm, uint32_t n)      /* m: how far to the next table */
{
    float p = *ph, f, a, b;
    uint32_t i, k;
    for (i = 0; i < n; i++) {
        p += inc;
        if (p >= 1.0f) p -= 1.0f;
        f = p * 32.0f;
        k = (uint32_t)f & 31u;
        f -= (float)k;
        a = t[k] + (t[k + 1u] - t[k]) * f;
        b = t[k + 33u] + (t[k + 34u] - t[k + 33u]) * f;
        vx_[i] = a + (b - a) * m;
        m += dm;
    }
    *ph = p;
}
/* time itself as the wave: 256 counts to a round of the note, and a formula that makes a byte of them */
static __attribute__((noinline)) PLAT_RAM_CODE void byt_run(voice_t *v, float inc, uint32_t w, uint32_t n)
{
    uint32_t i, k, t = v->sw_, y;
    float f = v->sl;
    for (i = 0; i < n; i++) {
        f += inc * 256.0f;
        k = (uint32_t)f;
        f -= (float)k;
        t += k;
        switch (w) {
        case 0: y = (t ^ t >> 6) * (1u + (t >> 11 & 3u)); break;
        case 1: y = (t * 3u & t >> 5) + (t & 128u); break;
        case 2: y = t * (t >> 9 & 5u) ^ t >> 3; break;
        case 3: y = (t | t >> 7) * (1u + (t >> 10 & 1u)) ^ (t & 96u); break;
        case 4: y = (t & t >> 8) * 7u ^ t; break;
        default: y = (t * 5u & t >> 6) | (t * 2u & t >> 9); break;
        }
        vx_[i] = (float)(int32_t)(y & 255u) * (1.0f / 128.0f) - 1.0f;
    }
    v->sw_ = t; v->sl = f;
}
static __attribute__((noinline)) PLAT_RAM_CODE void fbk_run(voice_t *v, float inc, float r, float dr, uint32_t n)      /* it hears itself, evened over two samples so that it does not whistle */
{
    float p = v->p1, a = v->sl, b = v->ex;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float y;
        p += inc;
        if (p >= 1.0f) p -= 1.0f;
        y = r_sin(p + r * (a + b));
        b = a; a = y;
        vx_[i] = y;
        r += dr;
    }
    v->p1 = p; v->sl = a; v->ex = b;
}
static __attribute__((noinline)) PLAT_RAM_CODE void mod_add(float *ph, float inc, float a, float da, uint32_t n)      /* one of the tones of a struck thing */
{
    float p = *ph;
    uint32_t i;
    UN2 for (i = 0; i < n; i++) {
        p += inc;
        if (p >= 1.0f) p -= 1.0f;
        vx_[i] += r_sin1(p) * a;
        a += da;
    }
    *ph = p;
}
static __attribute__((noinline)) PLAT_RAM_CODE void grn_run(voice_t *v, float rate, float len, int back, uint32_t n)      /* a piece of the tape, round and round, its edges softened */
{
    float f = v->sl;
    uint32_t i, at = v->sw_;
    for (i = 0; i < n; i++) {
        float g = r_min(1.0f, r_min(f, len - f) * (1.0f / 96.0f)), q = back ? len - f : f, x, y;
        uint32_t k = (uint32_t)q;
        q -= (float)k;
        x = (float)tape_ring[(at + k) & (RING_N - 1u)];
        y = (float)tape_ring[(at + k + 1u) & (RING_N - 1u)];
        vx_[i] = (x + (y - x) * q) * (1.0f / 19200.0f) * r_max(g, 0.0f);
        f += rate;
        if (f >= len) f -= len;
    }
    v->sl = f;
}
static __attribute__((noinline)) PLAT_RAM_CODE void pwm_run(float *ph, float inc, float d, float dd, uint32_t n)
{
    float p = *ph;
    uint32_t i;
    for (i = 0; i < n; i++) { vx_[i] = pul_at(&p, inc, d); d += dd; }
    *ph = p;
}
static __attribute__((noinline)) PLAT_RAM_CODE void chop_it(float *x, float g, float dg, uint32_t n)
{
    uint32_t i;
    UN2 for (i = 0; i < n; i++) { x[i] *= g; g += dg; }
}
/* a line as long as the note; what comes out goes in again, a little duller. fb below nothing: a tube, half as long */
static __attribute__((noinline)) PLAT_RAM_CODE void str_run(voice_t *v, float *b, float d, float fb, float damp, float air, float pluck, uint32_t n)
{
    float lp = v->sl, ex = v->ex, fr;
    uint32_t i, w = v->sw_, k = (uint32_t)d;
    fr = d - (float)k;
    for (i = 0; i < n; i++) {
        float y = b[(w - k) & (STR_N - 1u)] * (1.0f - fr) + b[(w - k - 1u) & (STR_N - 1u)] * fr;
        lp += (y - lp) * damp;
        y = lp * fb + noise() * (ex > 0.0f ? 0.9f : air);
        b[w & (STR_N - 1u)] = r_flush(sat(y));
        w++;
        ex -= pluck;
        vx_[i] = lp * 1.6f;
    }
    v->sl = lp; v->ex = ex > 0.0f ? ex : 0.0f; v->sw_ = w;
}
static __attribute__((noinline)) PLAT_RAM_CODE void ring_it(uint32_t w, float *ph, float inc, float d, uint32_t n)
{
    float p = *ph;
    uint32_t i;
    for (i = 0; i < n; i++) vx_[i] *= 1.0f - d + 1.4f * d * osc(w, &p, inc, 0.0f);
    *ph = p;
}
static __attribute__((noinline)) PLAT_RAM_CODE void fold_it(float d, float g, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) vx_[i] += (r_sin(vx_[i] * g) - vx_[i]) * d;
}
static __attribute__((noinline)) PLAT_RAM_CODE void mouth(voice_t *v, const svfc_t *c, uint32_t n)
{
    svf_t a = {v->f.a, v->f.b}, b = {v->f2.a, v->f2.b}, d = {v->f3.a, v->f3.b};
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x = sat(vx_[i] * 0.6f), l, h, y1, y2, y3;
        svf_run(&a, &c[0], x, &l, &y1, &h);
        svf_run(&b, &c[1], x, &l, &y2, &h);
        svf_run(&d, &c[2], x, &l, &y3, &h);
        vx_[i] = y1 * 0.55f + y2 * 0.42f + y3 * 0.22f;
    }
    v->f.a = a.a; v->f.b = a.b; v->f2.a = b.a; v->f2.b = b.b; v->f3.a = d.a; v->f3.b = d.b;
}
static __attribute__((noinline)) PLAT_RAM_CODE void no_dc(voice_t *v, uint32_t n)
{
    float x1 = v->dcx, y1 = v->dcy;
    uint32_t i;
    for (i = 0; i < n; i++) { float x = vx_[i]; y1 = x - x1 + 0.9965f * y1; x1 = x; vx_[i] = y1; }
    v->dcx = x1; v->dcy = r_flush(y1);
}
static __attribute__((noinline)) PLAT_RAM_CODE void nz_add(float nz, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        vx_[i] += noise() * nz;
}
static __attribute__((noinline)) PLAT_RAM_CODE void scale_x(float g, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        vx_[i] *= g;
}
static __attribute__((noinline)) PLAT_RAM_CODE void ladder(voice_t *v, float g, float fb, uint32_t n)      /* twice a sample: the resonance stays smooth and in tune */
{
    float l1 = v->l1, l2 = v->l2, l3 = v->l3, l4 = v->l4, c = 1.0f + 0.35f * fb;
    uint32_t i;
    c *= 0.3f;
    for (i = 0; i < n; i++) {
        float x = vx_[i] * c, y;
        l1 += g * (sat(x - fb * l4) - l1);
        l2 += g * (l1 - l2);
        l3 += g * (l2 - l3);
        l4 += g * (l3 - l4);
        y = 0.5f * l4;
        l1 += g * (sat(x - fb * l4) - l1);
        l2 += g * (l1 - l2);
        l3 += g * (l2 - l3);
        l4 += g * (l3 - l4);
        vx_[i] = 2.0f * y + l4;
    }
    v->l1 = l1; v->l2 = l2; v->l3 = l3; v->l4 = l4;
}
static __attribute__((noinline)) PLAT_RAM_CODE void state_var(voice_t *v, uint32_t flt, uint32_t n)
{
    svf_t f = {v->f.a, v->f.b};
    svfc_t c = {v->c.g, v->c.k, v->c.d};
    float lp, bp, hp;
    uint32_t i;
    if (flt == BP) for (i = 0; i < n; i++) { svf_run(&f, &c, sat(vx_[i] * 0.5f), &lp, &bp, &hp); vx_[i] = bp; }
    else if (flt == HP) for (i = 0; i < n; i++) { svf_run(&f, &c, sat(vx_[i] * 0.5f), &lp, &bp, &hp); vx_[i] = hp; }
    else UN2 for (i = 0; i < n; i++) { svf_run(&f, &c, sat(vx_[i] * 0.5f), &lp, &bp, &hp); vx_[i] = lp; }
    v->f.a = f.a; v->f.b = f.b;
}
static __attribute__((noinline)) PLAT_RAM_CODE void drive_env(voice_t *v, float *out, int hold, uint32_t n)
{
    float last = v->last, atk = v->atk, amp = v->amp, drv = v->drv, atkc = v->atkc, vel = 0.5f * v->vel, ad = v->ad, y;
    uint32_t i;
    if (hold && amp < 0.6f) ad = 1.0f;                    /* (a held note stays) */
    UN2 for (i = 0; i < n; i++) {
        y = vx_[i] * drv;
        atk += (1.0f - atk) * atkc;
        out[i] = (sat(y) + sat(0.5f * (y + last))) * (amp * atk * vel);      /* the drive, evened out between two samples; and how loud it is */
        last = y;
        amp *= ad;
    }
    v->last = last; v->atk = atk; v->amp = amp;
    v->fe *= r_powi(v->fed, n);
    v->sw *= r_powi(v->swd, n);
}
/* SUB: to the right a clean sine an octave under the note, made as loud as the sound itself; to the left what lies low goes, up to 500 Hz */
static void sub_add(uint32_t me, voice_t *v, float *out, uint32_t n)
{
    float to = nx[me].sub, g = nx[me].g, dg = (to - g) / (float)n, ph = nx[me].ph, hp = nx[me].hp, inc = v->i1 * 0.5f, e = 0.0f, a = nx[me].lv, da;
    uint32_t i;
    if (g == 0.0f) a = 0.0f;
    for (i = 0; i < n; i++) e += out[i] * out[i];
    e = 1.5f * fm_sqrtf(e / (float)n);               /* it follows the sound: a quiet one gets a quiet floor */
    da = (e - a) * (e > a ? 0.16f : 0.035f);
    nx[me].lv = r_flush(a + da);
    da /= (float)n;
    for (i = 0; i < n; i++) {
        g += dg;
        ph += inc;
        if (ph >= 1.0f) ph -= 1.0f;
        hp += (out[i] - hp) * 0.07f;
        if (g > 0.0f) out[i] = out[i] * (1.0f - 0.25f * g) + r_sin1(ph) * a * g;
        else out[i] += hp * g;
        a += da;
    }
    nx[me].g = r_abs(to) < 0.001f ? 0.0f : to; nx[me].ph = ph; nx[me].hp = r_flush(hp);
}
static int syn_run(voice_t *v, float *out, uint32_t n)   /* n <= SUB frames into out (not added); 0: silent */
{
    static const float SPREAD[4] = {-1.0f, -0.45f, 0.52f, 1.0f};
    const syn_t *p = v->p;
    uint32_t i, k;
    int fm;
    float hz, cut, k_, g = 0.0f, fb = 0.0f, si[4] = {0};
    svfc_t vw[3];
    int hold = sus && v == &vc[sus - 1u];
    uint32_t me_ = (uint32_t)(v - vc);
    float res_ = p ? p->res : 0.0f, q_ = nx[me_].res;
    if (q_ > 0.0f) res_ += fm_maxf(0.0f, 0.95f - res_) * q_; else res_ *= 1.0f + q_;
    {                                    /* OCT held: slowly there, quickly back */
        float far_ = (float)bend_to[v - vc], w = bend_wheel[v - vc], to = far_ + w;
        v->bend += (to - v->bend) * (far_ != 0.0f ? 0.0036f : w != 0.0f ? 0.08f : 0.014f);
        if (to == 0.0f && fm_fabsf(v->bend) < 0.004f) v->bend = 0.0f;
    }
    v->held = hold ? fm_minf(v->held + (float)n / SR, 2.0f) : 0.0f;
    if (!p || v->amp < 0.0005f) {
        for (i = 0; i < n; i++)
            out[i] = 0.0f;
        return 0;
    }
    v->note += (v->tgt - v->note) * (v->gl > 0.0f ? v->gl : v == &vc[2] ? 0.033f : 0.06f);      /* a slide: 36 ms, the acid's 65; or as GLIDE says */
    v->acc *= 1.0f - (float)n / (0.25f * SR);        /* accents close together push each other up; it leaks away */
    v->vibp += 5.3f * (float)n / SR;
    if (v->vibp >= 1.0f)
        v->vibp -= 1.0f;
    k_ = v->held > 0.35f ? fm_minf((v->held - 0.35f) * 1.4f, 1.0f) : 0.0f;      /* a key held on: the tone wakes, trembles and opens */
    hz = midi_hz(v->note + v->bend + nx[me_].bnd + 12.0f * (p->swp + nx[me_].knock) * v->sw + (p->vib + 0.2f * k_) * fm_sin_turns(v->vibp)) / SR;
    v->i1 = fm_minf(hz, 0.45f);
    v->i2 = fm_minf(hz * fm_exp2f(p->s2 / 12.0f), 0.45f);
    v->i3 = fm_minf(hz * fm_exp2f(p->s3 / 12.0f), 0.45f);
    v->im = fm_minf(hz * (p->fmr > 0.0f ? p->fmr : 1.0f), 0.45f);
    if (p->w1 == SUP)
        for (k = 0; k < 4u; k++)
            si[k] = fm_minf(hz * fm_exp2f(p->det * SPREAD[k] / 12.0f), 0.45f);
    if (p->lfs > 0.0f) { float u = beat_ / p->lfs + 0.25f; v->lfo = u - fm_floorf(u); }      /* with the beat: open on it */
    else {
        v->lfo += p->lfr * (float)n / SR;
        if (v->lfo >= 1.0f)
            v->lfo -= 1.0f;
    }
    if (live_t[v - vc] >= 0.0f) {                        /* a knob turned under a tone that sounds is heard at once */
        v->cutm = v->cutk * knob_mulf(live_t[v - vc], 2.6f);
        v->drv = v->drvk * knob_mulf(live_d[v - vc], 2.6f);
        v->vel = v->velk * even_(TRK[v - vc], v->snd_, live_d[v - vc]);
    }
    cut = p->cut * v->cutm * fm_exp2f(v->mod + 0.8f * k_ + (p->fenv + nx[me_].env) * v->fe + p->lfd * fm_sin_turns(v->lfo));
    if (p->flt == LAD) {
        g = 1.0f - fm_expf(-6.2831853f * fm_clampf(cut, 25.0f, 15000.0f) / (2.0f * SR));
        fb = res_ * 4.0f;
    } else if (p->flt == VOW) {              /* A E I O U: three resonances each, in octaves over 100 Hz */
        static const float FM_[5][3] = {{3.0f, 3.52f, 4.86f}, {2.0f, 4.0f, 4.75f}, {1.58f, 4.40f, 4.95f}, {2.17f, 3.0f, 4.82f}, {1.70f, 2.81f, 4.66f}};
        float u = fm_clampf(p->vo2 + (p->vo1 - p->vo2) * v->fe + p->lfd * fm_sin_turns(v->lfo), 0.0f, 3.999f), f, sh = fm_exp2f(0.35f * v->mod) * fm_sqrtf(fm_sqrtf(v->cutm));
        k = (uint32_t)u;
        f = u - (float)k;
        for (i = 0; i < 3u; i++) vw[i] = svf_set(100.0f * sh * fm_exp2f(FM_[k][i] + (FM_[k + 1u][i] - FM_[k][i]) * f), p->res > 0.0f ? fm_maxf(res_, 0.5f) : 0.9f);
    } else {
        v->c = svf_set(cut, res_);
    }
    fm = p->fma > 0.0f;
    if (fm)
        PLAT_FAR(fm_make)(v, p->fma, n);
    if (p->w1 >= WIN) {
        uint32_t row = (uint32_t)(v - vc);
        float to = (p->rx > 0.0f ? p->rx : 1.0f) * fm_exp2f(0.5f * v->mod + p->rxe * v->fe + p->rxl * fm_sin_turns(v->lfo)) * fm_sqrtf(v->cutm);
        if (p->w1 == WIN) {
            to = fm_clampf(to, 0.5f, 0.4f / v->i1);
            if (v->fe > 0.999f || v->rw < 0.0f) v->rw = to;
            PLAT_FAR(win_make)(&v->p1, v->i1, v->rw, (to - v->rw) / (float)n, n);
            v->rw = to;
        } else if (p->w1 == FLD) {
            to = fm_clampf(to, 0.05f, 2.6f);
            if (v->fe > 0.999f || v->rw < 0.0f) v->rw = to;
            PLAT_FAR(fld_make)(&v->p1, v->i1, v->rw, (to - v->rw) / (float)n, n);
            v->rw = to;
        } else if (p->w1 == TAB) {
            to = fm_clampf(p->rx + p->rxe * v->fe + p->rxl * fm_sin_turns(v->lfo) + 0.5f * v->mod, 0.0f, 6.99f);
            if (v->fe > 0.999f || v->rw < 0.0f) v->rw = to;
            k = (uint32_t)v->rw;
            PLAT_FAR(tab_run)(&v->p1, v->i1, tab_[k], v->rw - (float)k, (fm_clampf(to, (float)k, (float)k + 1.0f) - v->rw) / (float)n, n);
            v->rw = to;
        } else if (p->w1 == BYT) PLAT_FAR(byt_run)(v, v->i1, (uint32_t)p->rx, n);
        else if (p->w1 == FBK) {
            to = fm_clampf(0.16f * to, 0.0f, 0.42f) * fm_clampf(1.0f - 5.0f * (v->i1 - 0.02f), 0.2f, 1.0f);      /* (a high one bends less: no whistling beyond the ear) */
            if (v->fe > 0.999f || v->rw < 0.0f) v->rw = to;
            PLAT_FAR(fbk_run)(v, v->i1, v->rw, (to - v->rw) / (float)n, n);
            v->rw = to;
        } else if (p->w1 == PWM) {
            to = fm_clampf(p->rx + p->rxe * v->fe + p->rxl * fm_sin_turns(v->lfo), 0.04f, 0.96f);
            if (v->fe > 0.999f || v->rw < 0.0f) v->rw = to;
            PLAT_FAR(pwm_run)(&v->p1, v->i1, v->rw, (to - v->rw) / (float)n, n);
            v->rw = to;
        } else if (p->w1 == MOD) {
            const kmode_t *m = &MODS[(uint32_t)p->rx % NMOD];
            float *ph[5] = {&v->p1, &v->sp[0], &v->sp[1], &v->sp[2], &v->sp[3]};
            float t0 = (float)n / (SR * p->rxe);         /* rxe: how long the lowest rings, s; LENGTH as everywhere */
            for (i = 0; i < n; i++) vx_[i] = 0.0f;
            for (k = 0; k < 5u; k++) {
                float a = v->ma[k], b, ik = v->i1 * m->r[k];
                if (a < 0.0004f || ik > 0.42f) continue;
                b = a * (1.0f - fm_minf(t0 / m->d[k], 0.9f));
                PLAT_FAR(mod_add)(ph[k], ik, a, (b - a) / (float)n, n);
                v->ma[k] = b;
            }
        } else if (p->w1 == GRN) {
            float len = fm_clampf((p->rxl > 0.0f ? p->rxl : 1.0f) * step_fr, 400.0f, 9000.0f), rate = fm_clampf(v->i1 * SR / midi_hz(p->base > 0.0f ? p->base : 43.0f), 0.25f, 4.0f);
            if (v->sl >= len) v->sl = 0.0f;
            if (ring_w - v->sw_ > RING_N - 1200u) v->sw_ = ring_w - (uint32_t)fm_minf(fm_maxf(p->rx, 1.0f) * step_fr, (float)RING_N - 9000.0f);      /* the tape has been written over: on to what is newer */
            PLAT_FAR(grn_run)(v, rate, len, p->rxe < 0.0f, n);
        }
        else {                               /* TONE: how bright it is struck; LENGTH: how long it rings (the envelope and the line) */
            float damp = fm_clampf(0.42f * fm_sqrtf(v->cutm), 0.08f, 0.95f), d = (p->w1 == TUB ? 0.5f : 1.0f) / v->i1 - (1.0f - damp) / damp;
            d = fm_clampf(d, 4.0f, (float)STR_N - 4.0f);
            PLAT_FAR(str_run)(v, str_buf[row], d, (p->w1 == TUB ? -1.0f : 1.0f) * fm_expf(-6.9f * d / (SR * p->rx)), damp, p->nz, 1.0f / d, n);
        }
        PLAT_FAR(no_dc)(v, n);
    } else PLAT_FAR(osc_add)(p->w1 == SUP ? (uint32_t)SAW : p->w1, &v->p1, v->i1, fm, 0.0f, n);
    if (p->w1 == SUP) {
        for (k = 0; k < 4u; k++)
            PLAT_FAR(osc_add)(SAW, &v->sp[k], si[k], 0, 1.0f, n);
        PLAT_FAR(scale_x)(0.45f, n);
    }
    if (p->ring > 0.0f)
        PLAT_FAR(ring_it)(p->w2, &v->p2, v->i2, p->ring, n);
    else if (p->l2 > 0.0f)
        PLAT_FAR(osc_add)(p->w2, &v->p2, v->i2, fm, p->l2, n);
    if (p->l3 > 0.0f)
        PLAT_FAR(osc_add)(p->w3, &v->p3, v->i3, fm, p->l3, n);
    if (p->fold > 0.0f)
        PLAT_FAR(fold_it)(p->fold, 0.35f * fm_minf(v->drv, 4.0f), n);
    if (p->nz > 0.0f && p->w1 != STR && p->w1 != TUB)
        PLAT_FAR(nz_add)(p->nz, n);
    if (p->flt == VOW)
        PLAT_FAR(mouth)(v, vw, n);
    else if (p->flt == LAD)
        PLAT_FAR(ladder)(v, g, fb, n);
    else
        PLAT_FAR(state_var)(v, p->flt, n);
    PLAT_FAR(drive_env)(v, out, hold, n);
    if (nx[me_].sub != 0.0f || nx[me_].g != 0.0f) sub_add(me_, v, out, n);
    if (p->chp > 0.0f) {                                 /* chopped in time: open for a little more than half of each round */
        float u = beat_ / p->chp, to;
        u -= fm_floorf(u);
        to = v->gg + ((u < 0.56f ? 1.0f : 0.04f) - v->gg) * 0.35f;
        PLAT_FAR(chop_it)(out, v->gg, (to - v->gg) / (float)n, n);
        v->gg = to;
    }
    if (nx[me_].gate > 0.0f || nx[me_].gg > 0.0f) {       /* its LIFE shuts it */
        PLAT_FAR(chop_it)(out, 1.0f - nx[me_].gg, (nx[me_].gg - nx[me_].gate) / (float)n, n);
        nx[me_].gg = nx[me_].gate;
    }
    if (v->sm.left) PLAT_FAR(seam_run)(&v->sm, out, n);
    v->sm.last = out[n - 1u];
    return 1;
}

/* ------------------------------------------------------------ the leash --- */
/* Four knobs, a drive, a mutation and an effect of its own can together make a sound many times as loud, or as sharp, as it was made. So every track is
 * heard once more at its very end: how loud it is, and how much of it lies over 1.5 kHz, where an ear is soon tired. Up to what a sound does with its knobs
 * at rest, and well beyond, nothing is touched, to the last bit; what goes further than its place in wild.h (tools/cal_wild.c) still grows, a decibel for
 * every eight. The blow itself is let through: it takes some 8 ms to take hold */
#ifndef KM_WILD
#include "wild.h"
#endif
static struct { float l0, l1, l2, eh, ea, gh, ga, th, ta; uint8_t snd; } ls_[NT];
RAM_FN void leash_hear(uint32_t t, const float *x, uint32_t n)      /* nothing to do: only listened to, every other sample */
{
    float l0 = ls_[t].l0, l1 = ls_[t].l1, l2 = ls_[t].l2, d = 0.0f, e = 0.0f;
    uint32_t i;
    UN2 for (i = 0; i < n; i += 2u) {
        float v = x[i], h, b;
        l0 += (v - l0) * 0.0340f;                        /* (its lowest octaves an ear hardly counts) */
        l1 += (v - l1) * 0.36f; h = v - l1;
        l2 += (h - l2) * 0.36f; b = h - l2;
        d += b * b; b = v - l0; e += b * b;
    }
    d *= 2.0f / (float)n; e = e * 2.0f / (float)n + 1.5f * d;      /* (.. and what lies high it counts for more) */
    ls_[t].l0 = r_flush(l0); ls_[t].l1 = r_flush(l1); ls_[t].l2 = r_flush(l2);
    ls_[t].eh += (d - ls_[t].eh) * (d > ls_[t].eh ? 0.14f : 0.008f);
    ls_[t].ea += (e - ls_[t].ea) * (e > ls_[t].ea ? 0.14f : 0.008f);
}
RAM_FN void leash_hold(uint32_t t, float *x, uint32_t n, float gh, float ga)      /* gh: what lies high; ga: all of it */
{
    float l0 = ls_[t].l0, l1 = ls_[t].l1, l2 = ls_[t].l2, d = 0.0f, e = 0.0f, a = ls_[t].ga, c = 1.0f - ls_[t].gh, da = (ga - a) / (float)n, dc = (1.0f - gh - c) / (float)n;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float v = x[i], h, b;
        l0 += (v - l0) * 0.0171f;
        l1 += (v - l1) * 0.2f; h = v - l1;
        l2 += (h - l2) * 0.2f; b = h - l2;
        d += b * b; b = v - l0; e += b * b;
        a += da; c += dc;
        x[i] = (v - c * h) * a;
    }
    d /= (float)n; e = e / (float)n + 1.5f * d;
    ls_[t].l0 = r_flush(l0); ls_[t].l1 = r_flush(l1); ls_[t].l2 = r_flush(l2); ls_[t].ga = ga; ls_[t].gh = gh;
    ls_[t].eh += (d - ls_[t].eh) * (d > ls_[t].eh ? 0.14f : 0.008f);
    ls_[t].ea += (e - ls_[t].ea) * (e > ls_[t].ea ? 0.14f : 0.008f);
}
/* track t playing sound snd; more, bright: what the player's own LEVEL and HIGH add (1: nothing), that much more it may do */
static void leash(uint32_t t, uint32_t snd, float *x, uint32_t n, float more, float bright)
{
    float ga = 1.0f, gh = 1.0f, th, ta;
    if (ls_[t].snd != snd + 1u) {
        ls_[t].snd = (uint8_t)(snd + 1u);
        ls_[t].th = fm_exp2f(-(float)WILD_H[t][snd % NSND] * (0.5f / 3.0103f)); ls_[t].ta = fm_exp2f(-(float)WILD_A[t][snd % NSND] * (0.5f / 3.0103f));
        if (ls_[t].ga == 0.0f) ls_[t].ga = ls_[t].gh = 1.0f;
    }
    more = fm_maxf(more, 1.0f); more *= more; bright = fm_maxf(bright, 1.0f); bright *= bright;
    ta = ls_[t].ta * more; th = ls_[t].th * more * bright;
    if (ls_[t].ea > ta) ga = fm_powf(ta / ls_[t].ea, 0.44f);
    if (ls_[t].eh * ga * ga > th) gh = fm_powf(th / (ls_[t].eh * ga * ga), 0.44f);
    if (ga == 1.0f && ls_[t].ga > 0.9995f) ls_[t].ga = 1.0f;
    if (gh == 1.0f && ls_[t].gh > 0.9995f) ls_[t].gh = 1.0f;
    ga = ls_[t].ga + (ga - ls_[t].ga) * 0.25f; gh = ls_[t].gh + (gh - ls_[t].gh) * 0.25f;
    if (ga == 1.0f && gh == 1.0f) PLAT_FAR(leash_hear)(t, x, n); else PLAT_FAR(leash_hold)(t, x, n, gh, ga);
}

/* ------------------------------------------------------------ the rooms --- */
/* reverb: four delay lines feeding each other (Householder), dark; chorus: one short moving tap */
#define RV_N 8460u
static float rv_buf[RV_N] PLAT_POOL;
static const uint16_t RV_AT[4] = {0, 1499, 3372, 5659}, RV_LEN[4] = {1499, 1873, 2287, 2801};
static uint32_t rv_i[4];
static float rv_lp[4], rv_hp;
static float rd_[4][SUB], rw_[SUB];      /* what comes out of the four lines; what goes back into all of them */
RAM_FN void reverb(const float *in, float *mid, float *side, uint32_t n, float decay)     /* the lines are far longer than SUB, so each is read ahead */
{
    uint32_t i, k, m;
    float hp = rv_hp, h = 0.5f * decay;
    for (k = 0; k < 4u; k++) {
        const float *b = rv_buf + RV_AT[k];
        float *o = rd_[k], lp = rv_lp[k];
        uint32_t at = rv_i[k], left = n;
        while (left) {
            m = RV_LEN[k] - at;
            if (m > left) m = left;
            UN4 for (i = 0; i < m; i++) { lp += (b[at + i] - lp) * 0.42f; o[i] = lp; }
            o += m; left -= m; at += m;
            if (at >= RV_LEN[k]) at = 0;
        }
        rv_lp[k] = lp;
    }
    UN2 for (i = 0; i < n; i++) {
        float a = rd_[0][i], b = rd_[1][i], c = rd_[2][i], d = rd_[3][i], x = in[i];
        hp += (x - hp) * 0.03f;                          /* no bass in the room */
        rw_[i] = (x - hp) * 0.5f - (a + b + c + d) * h + 1e-18f;      /* (never quite nothing: no denormals) */
        x = a - d; a = b - c;
        mid[i] = (x - a) * 0.8f;
        side[i] = (x + a) * 0.8f;
    }
    rv_hp = hp;
    for (k = 0; k < 4u; k++) {
        float *b = rv_buf + RV_AT[k];
        const float *o = rd_[k], *w = rw_;
        uint32_t at = rv_i[k], left = n;
        while (left) {
            m = RV_LEN[k] - at;
            if (m > left) m = left;
            UN4 for (i = 0; i < m; i++) b[at + i] = o[i] * decay + w[i];
            o += m; w += m; left -= m; at += m;
            if (at >= RV_LEN[k]) at = 0;
        }
        rv_i[k] = at;
    }
}
static float ch_buf[1024], ch_ph;
static uint32_t ch_w;
RAM_FN void chorus(float *x, uint32_t n)          /* in place */
{
    float ph = ch_ph, d0 = 420.0f + 160.0f * (4.0f * r_abs(ph - 0.5f) - 1.0f), d;
    uint32_t i, w = ch_w;
    ph += 0.6f / SR * (float)n;
    if (ph >= 1.0f) ph -= 1.0f;
    ch_ph = ph;
    d = (420.0f + 160.0f * (4.0f * r_abs(ph - 0.5f) - 1.0f) - d0) / (float)n;
    for (i = 0; i < n; i++) {
        uint32_t a;
        float f, y;
        ch_buf[w & 1023u] = x[i];
        d0 += d;
        a = (uint32_t)d0;
        f = d0 - (float)a;
        y = ch_buf[(w - a) & 1023u];
        x[i] = y + (ch_buf[(w - a - 1u) & 1023u] - y) * f;
        w++;
    }
    ch_w = w;
}
static const char *snd_kind(uint32_t t, uint32_t s)      /* in a word, what it is like */
{
    s %= NSND;
    return t == T_KICK ? KICKS[s].kind : t == T_HAT ? HATS[s].kind : t == T_CLAP ? CLAPS[s].kind : syn_kind((uint32_t)syn_row(t), s);
}
static const char *snd_name_of(uint32_t t, uint32_t s)
{
    s %= NSND;
    return t == T_KICK ? KICKS[s].name : t == T_HAT ? HATS[s].name : t == T_CLAP ? CLAPS[s].name : SYN_NAME[(uint32_t)syn_row(t) * NSND + s];
}
