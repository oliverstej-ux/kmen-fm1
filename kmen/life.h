/* SPDX-License-Identifier: MPL-2.0 */
/* LIFE: every sound has a movement of its own, with a name, and one knob says how much of it: SELECT on the sound's page. At 0 it is to the last sample the
 * sound as it stands; up to 100 it goes its way, always in time and always the same way round, so that it stays a figure and not an accident. A way is up to
 * three lanes: what is moved, in what form, over how many sixteenths, how far. Another sound, another way; how much stays with the track. (engine.h, dsp.h) */
enum { LD_TONE, LD_LEN, LD_DIRT, LD_BITE, LD_SNAP, LD_BEND, LD_GATE, LD_LEAP, NLD };      /* the kick: BITE is GROWL, SNAP is FALL, BEND where its tail goes */
enum { LF_SIN, LF_HUMP, LF_UP, LF_SAW, LF_SQR, LF_DICE, LF_THREE, LF_331, LF_GAL, LF_HEART, LF_LAST, LF_FIG, LF_END };      /* SIN, UP, SQR, DICE, LAST and THREE begin at nothing: the first blow of a phrase is the player's own */
typedef struct { uint8_t to, form; float len; int8_t by; } lane_t;
typedef struct { const char *name; lane_t l[3]; } way_t;
enum { W_BREATHES, W_BOILS, W_GALLOPS, W_SWALLOWS, W_GASPS, W_SHIVERS, W_CHEWS, W_CRAWLS, W_BARKS, W_CHOPS, W_SPLITS, W_SINKS, W_SCREAMS, W_STAGGERS, W_SPITS, W_THROBS, W_DRIPS, W_SWARMS, W_YAWNS, W_LIMPS,
       W_RATTLES, W_OPENS, W_CLIMBS, W_FLICKERS, W_RUSTS, W_CHATTERS, W_SWOOPS, W_DRAGS,
       W_STOMPS, W_GROWLS, W_HOWLS, W_CHOKES, W_BLEEDS, W_SNAPS, W_DIVES, W_LEAPS, W_STUMBLES, W_BUCKS, W_RAGES, NWAY };
static const way_t WAYS[NWAY] = {
    /* those that sing */
    [W_BREATHES]  = {"BREATHES",  {{LD_TONE, LF_SIN, 32, 60}, {LD_SNAP, LF_HUMP, 32, 35}, {LD_LEN, LF_HUMP, 32, 40}}},
    [W_BOILS]     = {"BOILS",     {{LD_TONE, LF_DICE, 1, 65}, {LD_BITE, LF_HUMP, 16, 60}, {LD_DIRT, LF_DICE, 2, 25}}},
    [W_GALLOPS]   = {"GALLOPS",   {{LD_TONE, LF_GAL, 4, 75}, {LD_LEN, LF_GAL, 4, 35}, {LD_SNAP, LF_GAL, 4, 30}}},
    [W_SWALLOWS]  = {"SWALLOWS",  {{LD_TONE, LF_SAW, 4, -75}, {LD_BITE, LF_HUMP, 4, 40}}},
    [W_GASPS]     = {"GASPS",     {{LD_GATE, LF_SAW, 4, -85}, {LD_TONE, LF_SAW, 4, 45}}},
    [W_SHIVERS]   = {"SHIVERS",   {{LD_BEND, LF_SIN, 0.6667f, 4}, {LD_TONE, LF_SIN, 1.3333f, 45}, {LD_BITE, LF_HUMP, 32, 45}}},
    [W_CHEWS]     = {"CHEWS",     {{LD_TONE, LF_SIN, 3, 70}, {LD_BITE, LF_SIN, 6, 50}}},
    [W_CRAWLS]    = {"CRAWLS",    {{LD_TONE, LF_SAW, 64, 85}, {LD_DIRT, LF_HUMP, 64, 40}, {LD_LEN, LF_SAW, 64, 30}}},
    [W_BARKS]     = {"BARKS",     {{LD_SNAP, LF_331, 16, 85}, {LD_LEN, LF_331, 16, -65}, {LD_DIRT, LF_331, 16, 60}}},
    [W_CHOPS]     = {"CHOPS",     {{LD_GATE, LF_SQR, 1, 100}, {LD_TONE, LF_SIN, 64, 55}}},
    [W_SPLITS]    = {"SPLITS",    {{LD_LEAP, LF_FIG, 0, 100}, {LD_LEN, LF_FIG, 0, -45}, {LD_TONE, LF_SIN, 32, 30}}},
    [W_SINKS]     = {"SINKS",     {{LD_BEND, LF_LAST, 16, -100}, {LD_TONE, LF_LAST, 16, -40}, {LD_LEN, LF_LAST, 16, 60}}},
    [W_SCREAMS]   = {"SCREAMS",   {{LD_BITE, LF_HUMP, 32, 95}, {LD_DIRT, LF_HUMP, 32, 55}, {LD_TONE, LF_HUMP, 32, 55}}},
    [W_STAGGERS]  = {"STAGGERS",  {{LD_TONE, LF_THREE, 1, 65}, {LD_LEN, LF_THREE, 1, -60}}},
    [W_SPITS]     = {"SPITS",     {{LD_DIRT, LF_DICE, 1, 70}, {LD_SNAP, LF_DICE, 1, 65}, {LD_LEN, LF_DICE, 2, 40}}},
    [W_THROBS]    = {"THROBS",    {{LD_TONE, LF_HEART, 8, 80}, {LD_GATE, LF_HEART, 8, -40}}},
    [W_DRIPS]     = {"DRIPS",     {{LD_LEAP, LF_FIG, 2, 100}, {LD_LEN, LF_SQR, 2, -70}, {LD_SNAP, LF_DICE, 1, 40}}},
    [W_SWARMS]    = {"SWARMS",    {{LD_BEND, LF_DICE, 0.5f, 5}, {LD_TONE, LF_SIN, 5, 55}, {LD_BITE, LF_SIN, 32, 40}}},
    [W_YAWNS]     = {"YAWNS",     {{LD_TONE, LF_HUMP, 16, 80}, {LD_BEND, LF_HUMP, 16, 6}, {LD_LEN, LF_HUMP, 16, 45}}},
    [W_LIMPS]     = {"LIMPS",     {{LD_TONE, LF_SAW, 5, 65}, {LD_LEN, LF_THREE, 2, 55}}},
    /* the hats and claps */
    [W_RATTLES]   = {"RATTLES",   {{LD_LEN, LF_DICE, 1, 80}, {LD_TONE, LF_DICE, 1, 45}}},
    [W_OPENS]     = {"OPENS",     {{LD_LEN, LF_UP, 16, 100}, {LD_TONE, LF_UP, 16, 75}, {LD_BITE, LF_UP, 16, 50}}},
    [W_CLIMBS]    = {"CLIMBS",    {{LD_BEND, LF_UP, 32, 80}, {LD_TONE, LF_UP, 32, 40}}},
    [W_FLICKERS]  = {"FLICKERS",  {{LD_TONE, LF_SQR, 2, 80}, {LD_SNAP, LF_SQR, 4, 70}}},
    [W_RUSTS]     = {"RUSTS",     {{LD_DIRT, LF_HUMP, 32, 90}, {LD_BITE, LF_DICE, 2, 60}}},
    [W_CHATTERS]  = {"CHATTERS",  {{LD_LEN, LF_FIG, 1, -90}, {LD_BITE, LF_FIG, 1, 80}, {LD_TONE, LF_FIG, 1, 40}}},
    [W_SWOOPS]    = {"SWOOPS",    {{LD_SNAP, LF_SIN, 16, 95}, {LD_LEN, LF_HUMP, 16, 55}}},
    [W_DRAGS]     = {"DRAGS",     {{LD_LEN, LF_END, 16, 100}, {LD_BEND, LF_END, 16, -60}}},
    /* the kicks: the first of every phrase is as the player made it */
    [W_STOMPS]    = {"STOMPS",    {{LD_LEN, LF_SQR, 8, -85}, {LD_TONE, LF_SQR, 8, 40}}},
    [W_GROWLS]    = {"GROWLS",    {{LD_BITE, LF_UP, 32, 100}, {LD_DIRT, LF_UP, 32, 50}}},
    [W_HOWLS]     = {"HOWLS",     {{LD_BEND, LF_END, 32, 70}, {LD_BITE, LF_END, 32, 50}}},
    [W_CHOKES]    = {"CHOKES",    {{LD_LEN, LF_UP, 16, -100}}},
    [W_BLEEDS]    = {"BLEEDS",    {{LD_DIRT, LF_UP, 64, 90}, {LD_LEN, LF_UP, 64, 25}}},
    [W_SNAPS]     = {"SNAPS",     {{LD_TONE, LF_FIG, 3, 95}, {LD_SNAP, LF_FIG, 3, -60}}},
    [W_DIVES]     = {"DIVES",     {{LD_SNAP, LF_SIN, 16, 95}, {LD_BEND, LF_SIN, 32, -45}}},
    [W_LEAPS]     = {"LEAPS",     {{LD_LEAP, LF_FIG, 3, 100}, {LD_LEN, LF_FIG, 3, -45}}},
    [W_STUMBLES]  = {"STUMBLES",  {{LD_LEN, LF_THREE, 4, -65}, {LD_TONE, LF_THREE, 4, 60}}},
    [W_BUCKS]     = {"BUCKS",     {{LD_BEND, LF_SQR, 8, 40}, {LD_SNAP, LF_SQR, 8, 60}}},
    [W_RAGES]     = {"RAGES",     {{LD_DIRT, LF_END, 32, 90}, {LD_TONE, LF_END, 32, 70}, {LD_LEN, LF_END, 32, -40}}},
};
/* which sound goes which way, and how fast: H half as fast, D twice, M the other way round (its TONE and SNAP) */
#define LW_H 64u
#define LW_D 128u
#define LW_M 192u
static const uint8_t WAY_OF[NT][NSND] = {
    {W_STOMPS, W_SNAPS, W_BUCKS, W_BLEEDS, W_RAGES, W_GROWLS, W_HOWLS, W_CHOKES, W_LEAPS, W_DIVES, W_RAGES | LW_D, W_BLEEDS | LW_D,
     W_GROWLS | LW_D, W_LEAPS | LW_H, W_STUMBLES, W_STUMBLES | LW_M, W_GROWLS | LW_H, W_STOMPS | LW_H, W_HOWLS | LW_D, W_CHOKES | LW_H, W_SNAPS | LW_M, W_DIVES | LW_H, W_BLEEDS | LW_H, W_RAGES | LW_H},
    {W_BREATHES, W_CRAWLS, W_SINKS, W_BOILS, W_SPLITS, W_THROBS, W_CHEWS, W_YAWNS, W_SWALLOWS, W_SPITS, W_STAGGERS, W_SHIVERS,
     W_SCREAMS, W_GALLOPS, W_LIMPS, W_DRIPS, W_BARKS, W_GASPS, W_CRAWLS | LW_D, W_CHEWS | LW_H, W_YAWNS | LW_D, W_SHIVERS | LW_H, W_THROBS | LW_H, W_SCREAMS | LW_D},
    {W_RATTLES, W_OPENS, W_CLIMBS, W_RUSTS, W_SWOOPS, W_CHATTERS, W_DRAGS, W_FLICKERS, W_GALLOPS, W_CLIMBS | LW_D, W_RATTLES | LW_H, W_DRAGS | LW_H,
     W_SWOOPS | LW_D, W_SPITS, W_FLICKERS | LW_H, W_RUSTS | LW_D, W_DRAGS | LW_D, W_GALLOPS | LW_M, W_OPENS | LW_H, W_CHATTERS | LW_M, W_STAGGERS, W_SPITS | LW_H, W_CLIMBS | LW_H, W_BREATHES | LW_D},
    {W_CHATTERS, W_DRAGS, W_CLIMBS, W_BREATHES, W_RATTLES, W_OPENS, W_RUSTS, W_SWOOPS, W_BREATHES | LW_D, W_FLICKERS, W_STAGGERS, W_SPITS,
     W_DRAGS | LW_H, W_CLIMBS | LW_D, W_RATTLES | LW_H, W_RUSTS | LW_D, W_OPENS | LW_H, W_SWOOPS | LW_D, W_SPITS | LW_H, W_FLICKERS | LW_H, W_RUSTS | LW_H, W_SWOOPS | LW_M, W_LIMPS, W_BREATHES | LW_M},
    {W_STAGGERS, W_DRIPS, W_SPLITS, W_SPITS, W_BARKS, W_SINKS, W_DRIPS | LW_H, W_YAWNS, W_SWALLOWS, W_LEAPS, W_SINKS | LW_D, W_LIMPS,
     W_SPITS | LW_H, W_SWARMS, W_BREATHES, W_THROBS, W_SHIVERS, W_SINKS | LW_H, W_SPLITS | LW_H, W_BARKS | LW_M, W_BOILS | LW_H, W_CHEWS | LW_H, W_SCREAMS, W_SHIVERS | LW_H},
    {W_CRAWLS, W_SPITS, W_SCREAMS, W_DRIPS, W_BREATHES, W_SWALLOWS, W_BARKS, W_SHIVERS, W_SPLITS, W_THROBS, W_GALLOPS, W_CHOPS,
     W_SINKS, W_BOILS, W_LIMPS, W_YAWNS, W_SCREAMS | LW_D, W_CHEWS, W_STAGGERS, W_CRAWLS | LW_D, W_SWARMS, W_BREATHES | LW_D, W_YAWNS | LW_D, W_BOILS | LW_H},
    {W_THROBS, W_CRAWLS, W_SWARMS, W_CHOPS, W_SINKS, W_SHIVERS, W_YAWNS, W_SPLITS, W_BARKS, W_BREATHES, W_GASPS, W_SHIVERS | LW_H,
     W_GALLOPS, W_SPLITS | LW_H, W_SCREAMS, W_BOILS, W_CHEWS, W_SCREAMS | LW_D, W_SWALLOWS, W_CHOPS | LW_H, W_SPITS, W_LIMPS, W_YAWNS | LW_H, W_GASPS | LW_H},
    {W_CRAWLS, W_SINKS, W_BREATHES, W_SWARMS, W_YAWNS, W_SCREAMS, W_CHEWS | LW_H, W_CRAWLS | LW_D, W_BREATHES | LW_H, W_SHIVERS, W_THROBS, W_SWARMS | LW_H,
     W_BOILS, W_CHOPS, W_SHIVERS | LW_H, W_BOILS | LW_H, W_SWALLOWS, W_SCREAMS | LW_H, W_GALLOPS, W_THROBS | LW_H, W_YAWNS | LW_H, W_CHOPS | LW_H, W_GASPS, W_BARKS},
};
static uint8_t lf_on[NT];                /* the last blow had some of it */
static float lf[NT][NLD];                /* where the lanes have each track at this moment, -1..1 */
static float lf_at(const lane_t *l, float ph, float sp)      /* ph: sixteenths, sp how much faster */
{
    static const int8_t THREE[3] = {0, 100, -70};
    static const uint8_t FIG[4][16] = {{0, 0, 55, 0, 0, 90, 0, 0, 0, 0, 70, 0, 0, 100, 0, 80}, {0, 80, 40, 90, 0, 60, 100, 30, 0, 90, 40, 70, 0, 100, 60, 95},
                                       {0, 0, 0, 100, 0, 0, 70, 0, 0, 90, 0, 0, 60, 0, 0, 80}, {0, 60, 0, 70, 90, 0, 60, 80, 50, 70, 0, 60, 100, 60, 80, 100}};
    float u, k;
    if (l->form == LF_FIG) { uint32_t s = (uint32_t)(ph * (sp < 1.0f ? 0.5f : 1.0f) + 0.02f); return 0.01f * (float)FIG[(uint32_t)l->len & 3u][s & 15u]; }
    if (l->form == LF_331) { u = ph * (sp < 1.0f ? 0.5f : 1.0f); u = u * 0.0625f; u = (u - fm_floorf(u)) * 16.0f; k = u < 3 ? 0 : u < 6 ? 3 : u < 8 ? 6 : u < 11 ? 8 : u < 14 ? 11 : 14; return fm_maxf(0.0f, 1.0f - 0.5f * (u - k)); }
    u = ph * sp / l->len;
    k = fm_floorf(u + 0.004f);           /* (a blow a hair before its step belongs to it) */
    u = fm_maxf(0.0f, u - k);
    switch (l->form) {
    case LF_SIN: return fm_sin_turns(u);
    case LF_HUMP: return 0.5f - 0.5f * fm_sin_turns(u + 0.25f);
    case LF_UP: return u;
    case LF_SAW: return 2.0f * u - 1.0f;
    case LF_SQR: return u < 0.496f ? 0.0f : 1.0f;
    case LF_DICE: { uint32_t s = (uint32_t)k, n = (uint32_t)(32.0f * sp / l->len); s %= n ? n : 1u; if (!s) return 0.0f; s = (s * 2654435761u) ^ (s * 40503u << 7); s ^= s >> 15; s *= 2246822519u; return (float)(int32_t)(s ^ s >> 13) * 4.6566e-10f; }      /* the same throws every two bars: a riff */
    case LF_THREE: return 0.01f * (float)THREE[(uint32_t)k % 3u];
    case LF_GAL: u *= 4.0f; return u < 1.0f ? 1.0f - 1.3f * u : u < 2.0f ? -0.5f : u < 3.0f ? 0.6f - 0.8f * (u - 2.0f) : 0.9f - 0.8f * (u - 3.0f);
    case LF_HEART: u *= l->len; return u < 1.5f ? 1.0f - u : u < 3.5f ? 0.7f - 0.6f * (u - 1.5f) : -0.5f;
    case LF_LAST: return u < 0.75f ? 0.0f : 4.0f * (u - 0.75f);
    case LF_END: return u < 0.746f ? 0.0f : 0.55f + 1.8f * (u - 0.746f);      /* (for blows: the first of them already hears it) */
    default: return 0.0f;
    }
}
static uint32_t life_way(uint32_t t, uint32_t snd) { return WAY_OF[t][snd % NSND] & 63u; }
static const char *life_name(uint32_t t, uint32_t snd) { return WAYS[life_way(t, snd)].name; }
static void life_see(uint32_t t, uint32_t snd, float a, float ph, float *o)      /* a 0..1; o[NLD], -1..1 */
{
    uint32_t i, w = WAY_OF[t][snd % NSND], v = w >> 6;
    const way_t *q = &WAYS[w & 63u];
    for (i = 0; i < NLD; i++) o[i] = 0.0f;
    if (a <= 0.0f) return;
    for (i = 0; i < 3u; i++) if (q->l[i].by) {
        float x = lf_at(&q->l[i], ph, v == 1u ? 0.5f : v == 2u ? 2.0f : 1.0f) * 0.01f * (float)q->l[i].by;
        uint32_t d = q->l[i].to;
        if (v == 3u && (d == LD_TONE || d == LD_SNAP)) x = -x;
        o[d] += d == LD_LEAP ? (x * a > 0.0f && x >= 1.02f - a ? 1.0f : 0.0f) : x * a;      /* a leap is whole or not at all: the further the knob, the more of them */
    }
}
