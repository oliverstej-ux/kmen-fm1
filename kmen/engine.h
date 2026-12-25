/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN's sequencer, arpeggiator, mix and held effects (the audio interrupt), and the state the screen shows. */
#define NOTE_LO (-21)                    /* what a step can hold */
#define NOTE_HI 35
typedef struct {
    uint8_t vel[16];                     /* 0 rest, 1 hit, 2 accent; bit 2: slide; bits 3-4: struck again so many times; bits 5-7: when (WHEN) */
    int8_t note[16];                     /* a degree of the scale: always in key */
    uint8_t len, snd, on, pat;           /* steps 1..16 (its own: tracks may drift), sound, playing, pattern (8: own) */
} trk_t;
typedef struct { trk_t t[NT]; uint8_t style, swing, used, id; } scene_t;   /* style: ST_* | 4 for its harder twin */
#define NSCENE 8
/* the FX page's knobs: 0..100 */
enum { FP_FILTER, FP_PHASER, FP_CRUSH, FP_DRIVE, FP_ECHO, FP_ETIME, FP_REVERB, FP_PUMP, FP_TARGET, FP_SHAPE, FP_RATE, FP_DEPTH, NFP };
/* a melody of up to four bars: steps as a track's, and how TONE and DIRT move under it, every two steps (four bits each, 0: nothing) */
#define NLOOP 8
#define LP0 16u                          /* trk_t.pat from here on: the track plays loop pat - LP0 */
typedef struct { uint8_t vel[64]; int8_t note[64]; uint8_t md[32], used, bars, base[2], moves, rsv[3]; } loop_t;
#define LATER(l) (l)->rsv[2]             /* how many steps later than it was written it comes in: another motif keeps the place */
typedef struct {
    uint32_t magic;
    char name[16];                       /* what the slots page shows (the head: read alone) */
    uint8_t face_t, face_i, used, rsv0;
    scene_t sc[NSCENE];
    uint8_t kb[NT][4];                   /* the four knobs, a set per track: 0..100, 50 as the sound was made */
    uint8_t bpm, inten, scene, arp_mode, arp_rate, arp_oct, rsv[2];
    uint8_t fx[NFP];
    loop_t lp[NLOOP];                    /* (since 3.5: an older project is as long as what stands before this) */
    int8_t mv[NT][3];                    /* (since 3.8) how far TONE, LENGTH and DIRT move by themselves from note to note */
    int8_t few[NT], wide[NT];            /* NOTES and LEAPS, -50..50: what of the melody is played, and how far it reaches; the notes themselves stay */
    uint8_t gl[NT], rep;                 /* (since 3.9) GLIDE of each melodic track, 0..100; how a key held by hand strikes again: 0 not, else ARRATE + 1 */
    uint8_t kfx[4];                      /* (since 4.2) the kick's own effects: DRIVE, RUMBLE, CLICK, ROOM, 0..100 */
    uint8_t less[NT];                    /* how much of a track's own effect is held back, 0..100: 0 all of it is heard */
    uint8_t trip;                        /* (since 4.3) TRIP, 0..100: how deep the whole set has sunk */
    uint8_t life_b, rsv2;                /* (since 1.06) LIFE: how much each sound goes its own way (life.h), 0..100: the drone's, and in life_a the other seven */
    uint8_t mut[NT];                     /* (since 4.5) MUTATE: how far a track's sound has grown away from itself, 0..100 */
    int8_t bend;                         /* (since 5.0) the kick's third row: BEND -50..50; BOUNCE, SCREAM, CHOP 0..100 */
    uint8_t kfx2[3];
    uint8_t set_;                        /* .. how the chain of scenes goes on: CHN_* */
    uint8_t life_a[7];                   /* (with this a project fills its place: what comes next has to find room elsewhere, as the hands do: app.c hands_out) */
} project_t;
static project_t pj;
static uint8_t *life_(uint32_t t) { return t < 7u ? &pj.life_a[t] : &pj.life_b; }
static volatile uint8_t ap_life[8];                  /* .. and how much of it the AUTOPILOT gives those the player has left still (evolve.h): in no project, gone with it */
static uint32_t life_now(uint32_t t) { uint32_t v = *life_(t); return v ? v : ap_life[t]; }
typedef struct {                         /* the menu: kept apart from the music */
    uint32_t magic;
    uint8_t theme, pict, home, idle, motion, bright, glow, scale, evolve, clock, clkout, slot, look, rsv[3];      /* look: the sounds are drawn 0 as anatomy, 1 as the carved beings, 2 as worlds of lines */
} settings_t;
static settings_t set;
#ifdef KM_OLD_LOOKS                       /* CARVED and WORLDS, the sounds as they were drawn up to 5.0: out since 1.07, their 40 KB went to the tale */
#define LOOK_ (set.look % 3u)
#else
#define LOOK_ 0u
#endif

static scene_t cur;                      /* what plays */
static scene_t nxt;                      /* what the next bar brings: the tracks in pend */
static volatile uint32_t pend;
static volatile uint8_t playing, want_play;
static volatile uint32_t bar_no, step_no;     /* since PLAY; step 0..15 */
static volatile uint8_t hits[NT];        /* counts up at each hit: the screen's pumping */
static volatile uint8_t landed;          /* counts the drops landed */
static uint8_t tpos[NT];                 /* each track's own step */
static uint8_t lpv[NT][2];               /* where a loop has moved the track's TONE and DIRT: 1..15, 0 not at all */
static volatile uint8_t lp_solo = 255, lp_solo_t;      /* a bar held on the LOOP page goes round alone, on that track */
static uint8_t tlap[NT];                 /* .. and how many times it has been round since PLAY */
/* THE FLOW, a track at a time: over melt_len bars from bar melt_at on, beat after beat of the old one gives way to the new one, sound and notes
 * together: first the last beat of the bar, then the second, the third, and the one only when it is all there. The old one grows softer, the new
 * one comes up from soft; the kick keeps its weight. A drone is too long for beats: it goes over in the middle. app.c scene_go lays it out */
static trk_t melt[NT];
static volatile uint32_t melt_at[NT];
static volatile uint8_t melt_len[NT], melt_new[NT];      /* melt_new: what sounds now is the new one's */
static uint8_t melt_pos[NT];
static volatile float veil_to[NT];       /* how far a track is drawn back (sink, below) */
static int melt_is(uint32_t t, uint32_t s)
{
    static const uint8_t RANK[4] = {3, 1, 2, 0};
    int32_t b = (int32_t)(bar_no - melt_at[t]), l = melt_len[t];
    if (!l || b < 0) return 0;
    if (b >= l) return 1;
    if (t == T_DRONE) return b >= (l + 1) / 2;
    b = (8 * (b + 1) + l + 1) / (2 * (l + 1));       /* how many of the bar's four beats are new: over four bars one, two, two, three */
    return RANK[s >> 2 & 3u] < (b < 1 ? 1 : b > 3 ? 3 : b);
}
static float melt_vel(uint32_t t)
{
    float p;
    if (!melt_len[t] || t == T_KICK || (int32_t)(bar_no - melt_at[t]) < 0) return 1.0f;
    p = ((float)(bar_no - melt_at[t]) + (float)step_no / 16.0f) / (float)melt_len[t];
    if (p > 1.0f) p = 1.0f;
    return melt_new[t] ? 0.6f + 0.4f * p : 1.0f - 0.4f * p;
}
static float bpm_now = 150.0f;           /* glides to pj.bpm */
static volatile int8_t prog, prog_want;  /* the harmony: every melodic part moved by so many degrees, from the next beat */

enum { FX_KROLL, FX_SROLL, FX_STUT, FX_LOW, FX_HIGH, FX_ECHO, FX_CRUSH, FX_TAPE, FX_SIREN, FX_KILL, FX_DROP, NFXB,
       /* and on the white keys of the FX pads: */
       FX_ST8 = NFXB, FX_ST16, FX_ST32, FX_STTR, FX_GT8, FX_GT16, FX_GT32, FX_PH32, FX_PHSL, FX_FLANG, FX_COMB, FX_BITS, FX_DECI, FX_RING,
       FX_REV, FX_TAPE2, NFX };
#define FX_STUTS (1u << FX_STUT | 1u << FX_ST8 | 1u << FX_ST16 | 1u << FX_ST32 | 1u << FX_STTR | 1u << FX_REV)
#define FX_PADS (0xFFFFu << NFXB | 1u << FX_STUT | 1u << FX_LOW | 1u << FX_HIGH | 1u << FX_ECHO | 1u << FX_CRUSH | 1u << FX_TAPE)
static volatile uint32_t fx_on;
static volatile uint32_t fill_fx;        /* effects the evolution holds over this bar's last beat */
static volatile uint8_t fill_gap;        /* .. and whether the kick and bass leave it empty */
enum { DR_OFF, DR_BUILD, DR_LAND };
static volatile uint8_t drop_st;
static uint32_t drop_steps;              /* since the build began */

typedef struct { const char *name; uint8_t n; int8_t s[7]; } scl_t;
#define NSCALE 8
static const scl_t SCALES[NSCALE] = {
    {"PHRYGIAN", 7, {0, 1, 3, 5, 7, 8, 10}}, {"MINOR", 7, {0, 2, 3, 5, 7, 8, 10}}, {"PSY (PHR.DOM)", 7, {0, 1, 4, 5, 7, 8, 10}},
    {"HARM. MINOR", 7, {0, 2, 3, 5, 7, 8, 11}}, {"DORIAN", 7, {0, 2, 3, 5, 7, 9, 10}}, {"MINOR PENTA", 5, {0, 3, 5, 7, 10}},
    {"HUNGARIAN", 7, {0, 2, 3, 6, 7, 8, 11}}, {"LOCRIAN", 7, {0, 1, 3, 5, 6, 8, 10}},
};
static int32_t deg_semis(int32_t d)
{
    const scl_t *c = &SCALES[set.scale % NSCALE];
    int32_t o = 0;
    while (d < 0) { d += c->n; o -= 12; }
    while (d >= c->n) { d -= c->n; o += 12; }
    return c->s[d] + o;
}
static int32_t key_semis(void) { return ((int32_t)pj.kb[T_KICK][3] - 50) * 6 / 50; }   /* the kick's TUNE is the key */
static int melodic(uint32_t t) { return t == T_BASS || t == T_ACID || t == T_STAB || t == T_DRONE; }

/* the modulator: one slow or fast hand on any one knob (FX page, third row) */
enum { MT_OFF, MT_FILTER, MT_PHASER, MT_CRUSH, MT_DRIVE, MT_ECHO, MT_REVERB, MT_KDIRT, MT_KLEN, MT_KPUNCH, MT_BASS, MT_ACID, MT_STAB, MT_DRONE, MT_HATLEN, NMT };
static const char *const MTNAME[NMT] = {"OFF", "FILTER", "PHASER", "CRUSH", "DRIVE", "ECHO", "REVERB", "KIK DIRT", "KIK LEN", "KIK PNCH",
                                        "BASS", "ACID", "STAB", "DRONE", "HAT LEN"};
enum { MS_SINE, MS_UP, MS_DOWN, MS_SQUARE, MS_RANDOM, MS_PAD, NMS };       /* PAD: rises while an effect key is held */
static const char *const MSNAME[NMS] = {"SINE", "RISE", "FALL", "SQUARE", "RANDOM", "FX KEY"};
#define NMR 9
static const char *const MRNAME[NMR] = {"1/32", "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
static const float MRSTEPS[NMR] = {0.5f, 1, 2, 4, 8, 16, 32, 64, 128};
static uint32_t opt(uint32_t i, uint32_t n) { return (uint32_t)pj.fx[i] * n / 101u; }     /* a knob as one of n choices */
static float fx_ph;                      /* sixteenths, 0..128 (eight bars): the effects, the modulator and the hands keep time by it */
static float mod_v;                      /* -1..1 times the depth */
static uint32_t mod_t(void) { return opt(FP_TARGET, NMT); }
static float hv_(uint32_t w);
static float fp(uint32_t i, uint32_t target)                              /* an FX knob with the modulator on it, 0..1 */
{
    return fm_clampf(((float)pj.fx[i] + (i < 8u ? hv_(32u + i) : 0.0f)) / 100.0f + (mod_t() == target ? 0.5f * mod_v : 0.0f), 0.0f, 1.0f);
}
static uint8_t moved(uint8_t k, uint32_t target)
{
    return mod_t() == target ? (uint8_t)fm_clampf((float)k + 50.0f * mod_v, 0.0f, 100.0f) : k;
}

/* THE HAND: a knob turned while REC is held goes on moving by itself as the hand moved it, round and round in time. Each hand holds
 * thirty-two places of one, two or four bars: how far from where the knob stands (the knob, turned, shifts all of it) */
#define NHAND 10u
#define NHT 40u                          /* what a hand can turn: t * 4 + k, then the first eight knobs of the effects */
typedef struct { uint8_t at, bars; int8_t d[32]; } hand_t;      /* at: which knob, + 1; 0: free */
static hand_t hnd[NHAND];
static volatile uint8_t hr_at[4];        /* being taught: which knobs (+ 1) ... */
static volatile int8_t hr_v[4];          /* .. and where the hand has them now */
static float hv[NHT];                    /* what the hands add to each knob at this moment, -100..100 */
static void hands_go(void)
{
    uint32_t i;
    for (i = 0; i < NHT; i++) hv[i] = 0.0f;
    if (!playing) return;
    for (i = 0; i < NHAND; i++) if (hnd[i].at) {
        float u = fx_ph / (16.0f * (float)hnd[i].bars), f;
        uint32_t k;
        u = (u - fm_floorf(u)) * 32.0f;
        k = (uint32_t)u & 31u;
        f = u - (float)k;
        hv[(hnd[i].at - 1u) % NHT] = (float)hnd[i].d[k] + (float)(hnd[i].d[(k + 1u) & 31u] - hnd[i].d[k]) * f;
    }
    for (i = 0; i < 4u; i++) if (hr_at[i]) hv[(hr_at[i] - 1u) % NHT] = (float)hr_v[i];
}
static float hv_(uint32_t w) { return hv[w]; }
static int handed(uint32_t w) { uint32_t i; for (i = 0; i < NHAND; i++) if (hnd[i].at == w + 1u) return 1; for (i = 0; i < 4u; i++) if (hr_at[i] == w + 1u) return 1; return 0; }

/* the kick wanders: how far each of its four knobs moves from hit to hit by itself, -100..100. To the right in a figure the
 * ear learns, to the left in another; both are at rest on the first beat of the phrase, so the player's own kick comes home */
static int8_t kshp[4];                   /* its fourth row: HEAD 0..24, FALL, GROWL, WEIGHT -50..50 (dsp.h kick_form); kept with a project behind the bands (hand.h) */
static volatile int8_t kmod[4];
/* EIGHT MORE KNOBS of every track, -50..50, 0: as the sound was made. The first four shape the sound (the kick has its own rows for that), the other four are the same
 * on all of them: WOBBLE a wave on its tone (to the right round, to the left it falls), SPEED how fast, in time; JUMP: some of its notes leap an octave up or down (the
 * kick: a fifth up, a fourth down); ROLL: some of its blows are struck again, to the left only at the bar's end. Kept with a project (hand.h) */
enum { NK_BITE, NK_SNAP, NK_SUB, NK_SWELL, NK_WOB, NK_SPEED, NK_JUMP, NK_ROLL };
static int8_t nk[NT][8];
#define NWS 9
static const float WSTEPS[NWS] = {32, 16, 8, 6, 4, 3, 2, 1.33333f, 1};
static uint32_t wspeed(uint32_t t) { return (uint32_t)(nk[t][NK_SPEED] + 50) * NWS / 101u; }
static float wob_at(uint32_t t)          /* -1..1 */
{
    float a = 0.02f * (float)nk[t][NK_WOB], u;
    if (a == 0.0f) return 0.0f;
    u = fx_ph / WSTEPS[wspeed(t)];
    u -= fm_floorf(u);
    return a > 0.0f ? a * fm_sin_turns(u + 0.25f) : a * (2.0f * u - 1.0f);
}
static int8_t note_fit(int32_t d);
static void play_as(uint32_t t, uint32_t s, uint32_t *v, int8_t *note)      /* JUMP and ROLL on a blow of the pattern at step s: the same steps in every bar, so it stays a figure. Those that weigh least go first */
{
    static const uint8_t R[2][16] = {{15, 11, 7, 3, 14, 9, 1, 5, 13, 10, 4, 2, 12, 8, 0, 6}, {15, 11, 7, 3, 5, 9, 1, 6, 10, 8, 4, 2, 0, 12, 13, 14}};
    const uint8_t *r = R[t == T_KICK || t == T_CLAP];
    int32_t j = nk[t][NK_JUMP], q = nk[t][NK_ROLL], a = j < 0 ? -j : j, b = q < 0 ? -q : q, oct = SCALES[set.scale % NSCALE].n;
    if (a && r[s & 15u] < (a * 16 + 49) / 50) *note = note_fit(*note + (t == T_KICK ? j > 0 ? oct == 5 ? 3 : 4 : oct == 5 ? -2 : -4 : j > 0 ? oct : -oct));
    if (b && !(*v >> 3 & 3u)) {
        if (q > 0 ? r[(s & 15u) ^ 8u] < (b * 16 + 49) / 50 : s >= 12u && ((bar_no & 1u) || b > 24)) *v |= (uint32_t)(q > 0 ? b > 30 ? 2 : 1 : 1 + b / 18) << 3;
    }
}
#include "life.h"
static uint32_t snd_now(uint32_t t) { return melt_len[t] && melt_new[t] ? melt[t].snd : cur.t[t].snd; }
static float kick_up;                    /* semitones the kick has climbed (the gestures below) */
static uint8_t kmv[4] = {50, 50, 50, 50};      /* where they are now: the screen */
static int32_t kick_at(uint32_t k)
{
    static const int8_t FIG[2][4][8] = {
        {{0, -60, 50, -30, 0, -60, 90, -80}, {0, -80, 30, -100, 0, -80, 60, 100}, {0, 10, 20, 35, 50, 65, 80, 100}, {0, 0, 0, 3, 0, 0, -2, 5}},
        {{0, 0, 0, -100, 0, 0, 0, 100}, {0, -30, -60, -90, 0, -30, -60, -100}, {0, 0, 0, 100, 0, 0, 60, 100}, {0, 0, 0, 0, 0, -2, -3, -5}}};
    int32_t d = kmod[k], a = d < 0 ? -d : d, f;
    uint32_t beat = (bar_no & 3u) * 4u + step_no / 4u;
    if (!d || !playing) return 0;
    f = FIG[d < 0][k][k == 2u ? beat / 2u : beat & 7u];      /* the dirt takes four bars to rise, the others two */
    if (k != 3u) return f * a * 45 / 10000;
    f *= a;                              /* semitones, rounded */
    return (f + (f < 0 ? -50 : 50)) / 100;
}
/* how the sound of a melodic track moves from note to note: to the right in one figure, to the left in another, as the kick's knobs do */
static uint8_t mvv[NT][3];               /* where they are now: the screen */
static int32_t move_at(uint32_t t, uint32_t k)
{
    static const int8_t THREE[3] = {0, 100, -60}, SHORT[3] = {0, -100, 70};
    int32_t d = pj.mv[t][k], f;
    uint32_t s = (bar_no & 3u) * 16u + step_no;
    if (!d || !playing) return 0;
    if (k == 0u) f = d > 0 ? (int32_t)(100.0f * fm_sin_turns((float)s / 64.0f)) : THREE[s % 3u];      /* the filter opens and shuts over four bars; .. in threes against the four */
    else if (k == 1u) f = d > 0 ? ((s & 3u) == 3u ? 100 : -20) : SHORT[s / 2u % 3u];                  /* the last of each beat long; .. short and long by turns */
    else f = d > 0 ? (int32_t)(s & 31u) * 100 / 31 : (s & 15u) >= 12u ? 100 : 0;                        /* it gathers over two bars; .. only at the bar's end */
    return f * (d < 0 ? -d : d) * 45 / 10000;
}
/* where knob k of track t really is at this moment: as the player left it, and all that moves it */
static float knob_at(uint32_t t, uint32_t k)
{
    float w = (float)pj.kb[t][k] + hv[t * 4u + k];
    if (k == 1u || k == 2u || (!k && syn_row(t) < 0)) w += 45.0f * lf[t][k];      /* its LIFE (a voice's TONE goes straight to the filter, phrase_mod) */
    uint32_t n = cur.t[t].pat - LP0;
    if (t == T_KICK) return fm_clampf(w + (k < 3u ? (float)kick_at(k) : 0.0f), 0.0f, 100.0f);
    if (melodic(t) && (k == 0u || k == 2u) && cur.t[t].pat >= LP0 && n < NLOOP && lpv[t][k / 2u])      /* the loop's own movement; the knob by hand shifts all of it */
        w += (float)((int32_t)(lpv[t][k / 2u] - 1u) * 100 / 14 - (int32_t)pj.lp[n].base[k / 2u]);
    if (k < 3u) w += (float)move_at(t, k);
    return fm_clampf(w, 0.0f, 100.0f);
}
/* what step s of a bar (or a pattern of len steps) comes to under NOTES and LEAPS. The notes have an order of weight: the
 * lightest go first and come back last; past the middle the holes are filled with what was played before them */
static void shaped(uint32_t t, const uint8_t *vel, const int8_t *note, uint32_t len, uint32_t s, uint32_t *v, int8_t *n)
{
    static const uint8_t WEIGHT[16] = {0, 15, 7, 4, 8, 12, 1, 10, 5, 13, 3, 6, 9, 11, 2, 14};
    int32_t few = pj.few[t], wide = pj.wide[t], c = 0, r = 0, x, oct = SCALES[set.scale % NSCALE].n;
    uint32_t i;
    *v = vel[s]; *n = note[s];
    if (!few && !wide) return;
    if (few) {
        uint32_t mine = WEIGHT[s & 15u] + (vel[s] && (vel[s] & 3u) != 2u ? 16u : 0u);
        int there = vel[s] != 0;
        for (i = 0; i < len; i++)
            if ((vel[i] != 0) == there) { c++; if (WEIGHT[i & 15u] + (there && (vel[i] & 3u) != 2u ? 16u : 0u) < mine) r++; }
        if (there) { x = (c * (50 + few) + 25) / 50; if (few < 0 && r >= (x > 0 ? x : 1)) { *v = 0; return; } }
        else if (few > 0 && (uint32_t)c < len && r < (c * few * 3 + 100) / 200) {
            for (i = 1; i < len; i++) if (vel[(s + len - i) % len]) break;
            *v = 1; *n = note[(s + len - i) % len];
        }
    }
    if (!*v || !wide) return;
    c = r = 0;
    for (i = 0; i < len; i++) if (vel[i]) { c++; r += note[i]; }
    x = c ? r / c : 0;
    x = (x >= 0 ? x / oct : -((oct - 1 - x) / oct)) * oct;      /* the root under it all */
    r = (*n - x) * (50 + wide) * 2;
    x += (r + (r < 0 ? -50 : 50)) / 100;
    while (x > NOTE_HI) x -= oct;
    while (x < NOTE_LO) x += oct;
    *n = (int8_t)x;
}
/* one hit of track t, from the sequencer, the arpeggiator or the keys (audio interrupt) */
static float duck;
static uint32_t half;                    /* 0 on the step, 1 between two */
/* what the melody page's track has sung, by the half steps of a bar: the screen draws it. sung_v: 0 nothing, else as trk_hit was asked */
#define BY_HAND 0x200u
#define BY_ANSWER 0x400u
static volatile uint16_t sung_v[32];
static volatile int8_t sung_d[32];
static volatile uint8_t sung_at, arp_trk = T_STAB;
/* .. and the last four bars of it, by whole steps, at the place a loop would play them: SEL + REC makes a loop of it afterwards */
#define EARLY 0x80u                      /* a finger was a moment before the step it meant: that step does not wipe it */
#define ITS_OWN 0x40u                    /* the track's old melody, not anything the player did */
static uint8_t mem_v[2][64];             /* the track's own; and what another one answered it (DUET) */
static int8_t mem_d[2][64];
static volatile uint8_t mem_any;         /* something the player did is in it, not only the track's own melody */
static void mem_clear(void) { uint32_t i; for (i = 0; i < 64u; i++) mem_v[0][i] = mem_v[1][i] = 0; mem_any = 0; }
static uint32_t mem_at(void) { return ((bar_no & 3u) * 16u + step_no) & 63u; }
#define GHOST 0x100u                     /* an unaccented hat or drum between the eighths: a third, softer level */
static int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static uint32_t zone5(uint32_t v) { return v < 4u ? 0u : 1u + (v - 4u) * 5u / 97u; }      /* a knob as nothing, or one of five ways */
static void trk_hit(uint32_t t, uint32_t v, int32_t deg)
{
    float vel = (v & 3u) == 2u ? 1.0f : v & GHOST ? 0.48f : 0.72f, hard = (float)pj.inten / 100.0f;
    const uint8_t *kb = pj.kb[t];
    int32_t s = deg_semis(deg + (melodic(t) ? prog : 0));
    uint32_t snd = snd_now(t);
    if (life_now(t) || lf_on[t]) {                      /* where its LIFE has it at this blow; and once more when it is gone, so that nothing of it stays (up to 1.09 a lane could) */
        float o[NLD]; uint32_t j;
        lf_on[t] = life_now(t) != 0;
        life_see(t, snd, 0.01f * (float)life_now(t), fx_ph, o);
        for (j = 0; j < NLD; j++) if (syn_row(t) < 0 || (j != LD_TONE && j != LD_BITE && j != LD_BEND && j != LD_GATE)) lf[t][j] = o[j];      /* (these glide, phrase_mod) */
    }
    if (lf[t][LD_LEAP] > 0.0f) s += t == T_KICK ? 7 : 12;
    vel *= melt_vel(t);
    if (t == T_KICK) {
        uint8_t kk_[4] = {moved((uint8_t)knob_at(t, 0), MT_KPUNCH), moved((uint8_t)knob_at(t, 1), MT_KLEN), moved((uint8_t)knob_at(t, 2), MT_KDIRT), kb[3]};
        uint32_t j;
        if (nk[t][NK_WOB]) kk_[2] = (uint8_t)fm_clampf((float)kk_[2] + 45.0f * wob_at(t), 0.0f, 100.0f);
        float hs = hv[3] * 0.24f;                      /* its TUNE by a hand: only the kick goes there, a whole semitone at a time; the key stays */
        for (j = 0; j < 3u; j++) kmv[j] = kk_[j];
        s += kick_at(3) + (int32_t)(hs + (hs < 0.0f ? -0.5f : 0.5f));
        kmv[3] = (uint8_t)clampi(50 + 8 * kick_at(3) + (int32_t)hv[3], 0, 100);
        kick_hit(snd, kk_, (float)(key_semis() + s) + kick_up, vel, hard);
        if ((kshp[0] | kshp[1] | kshp[2] | kshp[3]) || lf[t][LD_SNAP] != 0.0f || lf[t][LD_BITE] != 0.0f) kick_form(snd, kk_, (uint32_t)kshp[0], fm_clampf(0.02f * (float)kshp[1] + lf[t][LD_SNAP], -1.0f, 1.0f), fm_clampf(0.02f * (float)kshp[2] + lf[t][LD_BITE], -1.0f, 1.0f), 0.02f * (float)kshp[3]);
        kk.rum += 0.008f * (float)pj.kfx[1];           /* RUMBLE: it swells after every blow */
        if (pj.kfx[2]) { kk.tamp += 0.009f * (float)pj.kfx[2]; kk.namp += 0.006f * (float)pj.kfx[2]; if (kk.tinc < 2600.0f / SR) kk.tinc = 2600.0f / SR; }      /* CLICK */
        if (pj.bend || pj.kfx2[0] || pj.kfx2[1] || pj.kfx2[2] || lf[t][LD_BEND] != 0.0f) kick_tekk((float)pj.bend * 0.036f + 1.6f * lf[t][LD_BEND], zone5(pj.kfx2[0]), 0.01f * (float)pj.kfx2[1], zone5(pj.kfx2[2]));
        duck = 1.0f;
    } else if (t == T_HAT) {
        uint8_t kk_[4] = {(uint8_t)knob_at(t, 0), moved((uint8_t)knob_at(t, 1), MT_HATLEN), (uint8_t)knob_at(t, 2), (uint8_t)knob_at(t, 3)};
        if (nk[t][NK_WOB]) kk_[0] = (uint8_t)fm_clampf((float)kk_[0] + 45.0f * wob_at(t), 0.0f, 100.0f);
        hat_hit(snd, kk_, (float)s + 12.0f * lf[t][LD_BEND], vel, (v & 3u) == 2u);
        if ((nk[t][0] | nk[t][1] | nk[t][2] | nk[t][3]) || lf[t][LD_BITE] != 0.0f || lf[t][LD_SNAP] != 0.0f) hat_form(fm_clampf(0.02f * (float)nk[t][0] + lf[t][LD_BITE], -1.0f, 1.0f), fm_clampf(0.02f * (float)nk[t][1] + lf[t][LD_SNAP], -1.0f, 1.0f), 0.02f * (float)nk[t][2], 0.02f * (float)nk[t][3]);
    } else if (t == T_CLAP) {
        uint8_t kk_[4] = {(uint8_t)knob_at(t, 0), (uint8_t)knob_at(t, 1), (uint8_t)knob_at(t, 2), (uint8_t)knob_at(t, 3)};
        if (nk[t][NK_WOB]) kk_[0] = (uint8_t)fm_clampf((float)kk_[0] + 45.0f * wob_at(t), 0.0f, 100.0f);
        clap_hit(snd, kk_, (float)s + 12.0f * lf[t][LD_BEND], vel);
        if ((nk[t][0] | nk[t][1] | nk[t][2] | nk[t][3]) || lf[t][LD_BITE] != 0.0f || lf[t][LD_SNAP] != 0.0f) clap_form(fm_clampf(0.02f * (float)nk[t][0] + lf[t][LD_BITE], -1.0f, 1.0f), fm_clampf(0.02f * (float)nk[t][1] + lf[t][LD_SNAP], -1.0f, 1.0f), 0.02f * (float)nk[t][2], 0.02f * (float)nk[t][3]);
    } else {
        uint8_t kl[4];
        uint32_t j, row = (uint32_t)syn_row(t);
        for (j = 0; j < 4u; j++) kl[j] = (uint8_t)knob_at(t, j);
        for (j = 0; j < 3u; j++) mvv[t][j] = kl[j];
        live_t[row] = (float)kl[0]; live_d[row] = (float)kl[2];
        { float w = 0.02f * (float)nk[t][NK_SWELL]; nx[row].swell = w > 0.0f ? 0.004f + 0.16f * w * w : 0.0f; nx[row].knock = w < 0.0f ? -1.6f * w : 0.0f; }
        syn_hit((uint32_t)syn_row(t), snd, kl, (float)(key_semis() + s), vel, (v & 4u) != 0u, hard, melodic(t) ? pj.gl[t] : 0u);
    }
    if (t == arp_trk) { sung_v[sung_at & 31u] = (uint16_t)v; sung_d[sung_at & 31u] = (int8_t)deg;
        if (playing && (!half || (v & BY_HAND) || !mem_v[0][mem_at()])) { mem_v[0][mem_at()] = (uint8_t)((v & 7u) | (v & (BY_HAND | BY_ANSWER) ? 0u : ITS_OWN)); mem_d[0][mem_at()] = (int8_t)deg; }
        if (playing && (v & (BY_HAND | BY_ANSWER))) mem_any = 1;
    } else if ((v & BY_ANSWER) && playing) { mem_v[1][mem_at()] = (uint8_t)(v & 7u); mem_d[1][mem_at()] = (int8_t)deg; }
    hits[t]++;
}

/* hits asked for by the main loop (keys, previews), played by the interrupt */
#define LQ 16u
static volatile uint32_t lq[LQ], lq_w, lq_r;
static void live_(uint32_t t, int32_t deg, int slide)
{
    if (lq_w - lq_r < LQ) {
        lq[lq_w % LQ] = (uint32_t)(slide != 0) << 16 | (uint32_t)(deg + 64) << 8 | t;
        lq_w++;
    }
}
static void live(uint32_t t, int32_t deg) { live_(t, deg, 0); }

/* ---- the arpeggiator: the keys held on MELODY, in time */
enum { AR_KEYS, AR_UP, AR_DOWN, AR_BOUNCE, AR_RANDOM, AR_ROLL, AR_HYPNO, AR_ANSWER, AR_DUET, NAR };
static const char *const ARNAME[NAR] = {"KEYS", "UP", "DOWN", "BOUNCE", "RANDOM", "ROLL", "HYPNO", "ANSWER", "DUET"};
#define NARATE 11
#define NAREVEN 5u                       /* the first five run evenly; then those with a rhythm of their own, a bar long */
static const char *const ARRATE[NARATE] = {"1/4", "1/8", "1/8.", "1/16", "1/32", "OFFBEAT", "GALLOP", "RUN", "3+3+2", "BROKEN", "RUSH"};
static const uint8_t AR_HALVES[NARATE] = {8, 4, 6, 2, 1, 2, 2, 2, 2, 2, 1};      /* .. their finest step, in half steps */
/* a bar as 32 half steps, the first the lowest bit: between the kicks; it hits, waits and runs; only where the kick is not; threes against the
 * four; a broken clave; and one that hurries more with every beat */
static const uint32_t AR_BEAT[NARATE - NAREVEN] = {0x10101010u, 0x51515151u, 0x54545454u, 0x10411041u, 0x01101041u, 0xFF551111u};
static int ar_hits(uint32_t r, uint32_t c) { return r < NAREVEN ? c % AR_HALVES[r] == 0u : (int)(AR_BEAT[(r - NAREVEN) % (NARATE - NAREVEN)] >> (c & 31u) & 1u); }      /* rate r strikes at half step c */
static volatile uint32_t arp_keys;       /* bit d: degree d held (0..15) */
static volatile uint8_t arp_rec, arp_wrote;     /* arp_wrote: REC has put a note down */
static int8_t note_fit(int32_t d)        /* the same note, octaves nearer, if it lies outside what a step can hold */
{
    int32_t n = SCALES[set.scale % NSCALE].n;
    while (d > NOTE_HI) d -= n;
    while (d < NOTE_LO) d += n;
    return (int8_t)d;
}
static volatile int8_t arp_base;         /* degrees: MELODY's octave */
static uint32_t arp_n, arp_clk;
static int by_hand(void);
static int32_t arp_grip(uint32_t m, int32_t *d)      /* the keys held, from the lowest: how many. One key alone is enough for an arpeggio: its third and fifth come with it */
{
    int32_t n = 0, i, five = SCALES[set.scale % NSCALE].n == 5u;
    for (i = 0; i < 16; i++)
        if (m >> i & 1u)
            d[n++] = i;
    if (n == 1 && !by_hand()) { d[1] = d[0] + 2 - five; d[2] = d[0] + 4 - five; n = 3; }
    return n;
}
static int32_t arp_order(uint32_t at, int32_t span, uint32_t *acc)      /* which of span notes comes at-th: played and drawn from here */
{
    int32_t k = (int32_t)(at % (uint32_t)span);
    *acc = at % 4u == 0u;
    switch (pj.arp_mode) {
    case AR_DOWN: k = span - 1 - k; break;
    case AR_BOUNCE: {
        int32_t p = span > 1 ? 2 * span - 2 : 1;
        k = (int32_t)(at % (uint32_t)p);
        if (k >= span) k = p - k;
        break; }
    case AR_RANDOM: k = (int32_t)(((nz_state >> 9) ^ at * 7919u) % (uint32_t)span); break;
    case AR_ROLL: k = at % 4u == 3u ? (int32_t)((at / 4u) % (uint32_t)span) : 0; break;      /* a pedal, a note over it */
    case AR_HYPNO: k = (int32_t)((at % 3u + at / 12u) % (uint32_t)span); *acc = at % 3u == 0u; break;   /* threes over four */
    default: break;
    }
    return k;
}
/* played by hand: KEYS, ANSWER and DUET. REPEAT strikes the key held last again and again, in time */
static int by_hand(void) { return pj.arp_mode == AR_KEYS || pj.arp_mode >= AR_ANSWER; }
static int talks(void) { return pj.arp_mode >= AR_ANSWER; }
/* DUET: another sound answers, so it need not wait until the hand is still: each bar comes back from the other side */
static uint32_t partner(void) { return arp_trk == T_STAB || arp_trk == T_BASS ? T_ACID : T_STAB; }
static int arp_runs(void) { return arp_keys && (!by_hand() || pj.rep); }      /* it needs the clock, also while nothing plays */
static volatile int8_t hand_deg;         /* the key that sounds */
static uint32_t hand_since;              /* frames since a finger struck: a strike of the clock's own right after it would stumble */
static void arp_write(int32_t deg, uint32_t acc)      /* REC: on whole steps */
{
    trk_t *t = &cur.t[arp_trk];
    uint32_t at = (tpos[arp_trk] + t->len - 1u) % t->len;
    if (!arp_rec || !playing || (arp_clk & 1u)) return;
    t->vel[at] = acc ? 2 : 1;
    t->note[at] = note_fit(deg);
    arp_wrote = 1;
}
/* ANSWER: what the hand plays in one bar the machine answers in the next: its rhythm, the line turned over, and home at the end.
 * As soon as the hand plays again it is silent; a bar with nothing to answer, and the track goes back to its own melody */
static int8_t say_d[2][16];
static uint8_t say_v[2][16];
static uint32_t say_bar[2] = {0xFFFFFFFFu, 0xFFFFFFFFu};
static void hand_heard(int32_t deg)      /* a finger struck, on the step it meant */
{
    uint32_t x = bar_no & 1u, i;
    if (!talks() || !playing) return;
    if (say_bar[x] != bar_no) { for (i = 0; i < 16u; i++) say_v[x][i] = 0; say_bar[x] = bar_no; }
    say_v[x][step_no & 15u] = 2;
    say_d[x][step_no & 15u] = (int8_t)deg;
}
static int said(uint32_t bar) { return say_bar[bar & 1u] == bar; }
static int answer(uint32_t bar, uint32_t s, int32_t *deg)      /* what comes at step s of bar in reply to the bar before it: 0 nothing */
{
    uint32_t x = (bar - 1u) & 1u, i, k = 0, n = 0, how = bar >> 1 & 3u;
    int32_t oct = SCALES[set.scale % NSCALE].n, d[16], v, lo = 99, hi = -99;
    if (!bar || !said(bar - 1u) || (pj.arp_mode == AR_ANSWER && said(bar)) || !say_v[x][s]) return 0;
    for (i = 0; i < 16u; i++) if (say_v[x][i]) { if (i == s) k = n; d[n++] = say_d[x][i]; }
    for (i = 0; i < n; i++) { if (d[i] < lo) lo = d[i]; if (d[i] > hi) hi = d[i]; }
    v = how == 0u ? lo + hi - d[k] : how == 1u ? d[n - 1u - k] : how == 2u ? d[k] + 2 : lo + hi - d[n - 1u - k];      /* upside down; backwards; a third above; both */
    if (k + 1u == n) { v += oct / 2; v = (v >= 0 ? v / oct : -((oct - 1 - v) / oct)) * oct; }              /* the last one: the nearest home */
    *deg = v;
    return 1;
}
static int hand_busy(void)               /* the track is the hand's: its own steps wait */
{
    return arp_keys || (talks() && playing && (said(bar_no) || (bar_no && said(bar_no - 1u))));
}
static void arp_tick(void)
{
    int32_t d[16], n, k, deg;
    uint32_t m = arp_keys, acc;
    if (!m || by_hand()) {
        uint32_t h, r = (pj.rep - 1u) % NARATE;
        arp_n = 0;
        if (!m || !pj.rep) return;
        h = AR_HALVES[r];
        if (!ar_hits(r, arp_clk) || (float)hand_since < 0.45f * (float)h * SR * 7.5f / bpm_now) return;
        acc = arp_clk % 8u == (r == NAREVEN ? 4u : r == NAREVEN + 2u ? 2u : 0u);      /* (a rhythm without the beat leans on its own first) */
        trk_hit(arp_trk, (acc ? 2u : 1u) | BY_HAND, hand_deg);
        if (!(arp_clk & 1u)) hand_heard(hand_deg);
        arp_write(hand_deg, acc);
        return;
    }
    if (!ar_hits(pj.arp_rate % NARATE, arp_clk))
        return;
    n = arp_grip(m, d);
    k = arp_order(arp_n, n * (1 + pj.arp_oct), &acc);
    deg = d[k % n] + (k / n) * SCALES[set.scale % NSCALE].n + arp_base;
    arp_n++;
    trk_hit(arp_trk, (acc ? 2u : 1u) | BY_HAND, deg);
    arp_write(deg, acc);
}

static float tick_left;                  /* frames to the next half step */

static volatile uint32_t pend_soon;      /* of what waits, what was asked for by hand: it comes on the next beat, not the next bar */
static volatile uint32_t bar_live;       /* the bar that sounds (bar_no is already the next one half a step early) */
static void take_pending(uint32_t s, uint32_t which)
{
    uint32_t t, m = pend & which;
    if (!m) return;
    for (t = 0; t < NT; t++)
        if (m >> t & 1u) {
            cur.t[t] = nxt.t[t];
            tpos[t] = (uint8_t)(s % (cur.t[t].len ? cur.t[t].len : 1u));      /* it joins where the bar is */
        }
    if (m >> 31) {
        cur.style = nxt.style;
        cur.swing = nxt.swing;
        cur.used = 1;
        cur.id = nxt.id;
    }
    pend &= ~m;
    pend_soon &= ~m;
}
static uint8_t os_drop;                  /* the old drop has landed: it gets the new boom too */
static void land_now(void);
static void bar_start(void)
{
    take_pending(0, 0xFFFFFFFFu);
    if (drop_st == DR_LAND) {
        drop_st = DR_OFF;
        landed++;
        land_now();
        os_drop = 1;
        hat_hit(11, pj.kb[T_HAT], -5.0f, 1.0f, 1);
        hh.dec = dec_coef(0.55f);        /* the crash */
    }
    fill_fx = 0;
    fill_gap = 0;
}

/* THE GHOST: what was played on the pads while it listened, step by step over four bars; it plays them again, round and round.
 * Kept for this evening only: never with a project, and HOME twice sends it away with the other effects */
#define FX_ROLLS (1u << FX_KROLL | 1u << FX_SROLL | 1u << FX_SIREN | 1u << FX_KILL)      /* what plays or silences something: left on, it is a fault */
#define FX_LOOPS (FX_STUTS | 1u << FX_TAPE | 1u << FX_TAPE2)      /* what loops or stops the sound */
static uint32_t gh[64];
static volatile uint32_t gh_on, gh_any;  /* what it holds at this step; everything it knows */
static void gh_step(uint32_t s)
{
    static uint32_t run;
    uint32_t g = gh_any ? gh[((bar_no & 3u) * 16u + s) & 63u] : 0u;
    if (!(g & (FX_LOOPS | FX_ROLLS))) run = 0;
    else if (++run > 32u) g &= ~(FX_LOOPS | FX_ROLLS);      /* however it was taught: two bars, and the music goes on */
    gh_on = g;
}
static volatile uint32_t gs_fx;          /* what a gesture holds by itself */
static uint32_t fx_now(void) { return fx_on | gs_fx | (playing ? gh_on | (step_no >= 12u ? fill_fx : 0u) : 0u); }

static int ck_leads(void);
static float step_frames(void) { return SR * 60.0f / bpm_now / 4.0f; }
/* what a step can carry besides its note: struck two, three or four times within its length, and when it sounds at all */
#define NWHEN 8
static const char *const WHEN[NWHEN] = {"ALWAYS", "75 %", "50 %", "25 %", "1ST OF 2", "2ND OF 2", "1ST OF 4", "4TH OF 4"};
static uint32_t when_rs = 2463534242u;   /* dice of its own: the noise stands still in silence */
static int step_due(uint32_t v, uint32_t lap)
{
    uint32_t w = v >> 5 & 7u;
    if (!w) return 1;
    if (w < 4u) {
        when_rs ^= when_rs << 13; when_rs ^= when_rs >> 17; when_rs ^= when_rs << 5;
        return (when_rs >> 11 & 3u) >= w;
    }
    return w == 4u ? !(lap & 1u) : w == 5u ? (int)(lap & 1u) : w == 6u ? !(lap & 3u) : (lap & 3u) == 3u;
}
static struct { float left, gap; int8_t deg; uint8_t n; } rt[NT];      /* the strikes of a step still to come */
static void again_tick(void)
{
    uint32_t t;
    for (t = 0; t < NT; t++)
        if (rt[t].n && rt[t].left < 1.0f) {
            rt[t].n--;
            rt[t].left += rt[t].gap;
            if (cur.t[t].on && !(t == T_KICK && (fx_now() >> FX_KILL & 1u))) {
                trk_hit(t, 1u, rt[t].deg);
                if (t == T_KICK && kmv[1] <= 60u) kick_fit(rt[t].gap);
            }
        }
}
static int trk_empty(const trk_t *k)
{
    uint32_t i;
    for (i = 0; i < k->len; i++) if (k->vel[i]) return 0;
    return 1;
}
static uint16_t def_v[NT];               /* hits held back a few ms (the pull): how struck, which note, frames to go */
static int8_t def_d[NT];
static float def_n[NT];
/* steps from the kick at p to the next one, or to a bass note no nearer than two: the tail has that long */
static uint32_t kick_gap(uint32_t p)
{
    uint32_t g;
    const trk_t *k = melt_len[T_KICK] && melt_new[T_KICK] ? &melt[T_KICK] : &cur.t[T_KICK], *b = &cur.t[T_BASS];
    for (g = 1; g < 8u; g++) {
        if (k->vel[(p + g) % k->len]) return g;
        if (g >= 2u && b->on && b->pat < LP0 && b->vel[(tpos[T_BASS] + g) % b->len]) return g;
    }
    return g;
}
/* THE GESTURES, as the drop is one: held, the whole set winds up; let go, it lands on the next beat (or by itself, after so many bars, on the one). CLIMB: the
 * kick runs, ever faster and higher; COIL: the last beat goes round in ever shorter pieces; DIVE: all of it sinks in pitch; SINK: it drowns in its echoes;
 * HALF: half as fast, an octave lower; CHOKE: chopped, and shut into a telephone; HUSH: nothing but what still rings. The first, DROP, is the old one */
enum { GS_OFF, GS_DROP, GS_CLIMB, GS_COIL, GS_DIVE, GS_SINK, GS_HALF, GS_CHOKE, GS_HUSH,
       /* the second eight (1.12). FAKE: it lands in nothing, and only two beats later for good; FALL: the ground goes, a tone falls into the hole; GALLOP: the kick
        * rides; STACK: only the drums' edge, and the others climb on one after another; ROLL: the clap ever closer; SPIN: the record is pulled back; SIREN: over a thinned
        * set; TRIPLE: all of it goes round in threes */
       GS_FAKE, GS_FALL, GS_GALLOP, GS_STACK, GS_ROLL, GS_SPIN, GS_SIREN, GS_TRIPLE, NGS };
#define GS_QUIET (gs.on == GS_HUSH || gs.on == GS_FALL || (gs.on == GS_FAKE && gs.late))
static volatile uint8_t gs_want, gs_bars, gs_done;      /* which is held; how many bars it lasts (0: as long as it is held); counts up at each landing */
static struct { uint8_t on, was, land, late; float steps, u; } gs;
enum { OS_BOOM, OS_CRASH, OS_ZAP, OS_FALL };
static volatile uint8_t os_req;          /* single sounds asked for by a key, a bit each */
static struct { float ba, bp, bh, za, zp, zh, fa, fh; svf_t f; } os;
static void os_hit(uint32_t which, float g)
{
    if (which == OS_BOOM) { os.ba = 0.62f * g; os.bh = 2.0f; os.bp = 0.0f; }
    else if (which == OS_CRASH) { hat_hit(11, pj.kb[T_HAT], -5.0f, g, 1); hh.dec = dec_coef(0.55f); }
    else if (which == OS_ZAP) { os.za = 0.34f * g; os.zh = 6.0f; os.zp = 0.0f; }
    else { os.fa = 0.30f * g; os.fh = 1.0f; }
}
#include "radio.h"
static int32_t key7_(void) { return key_semis() - 5; }      /* (its home is G; a voice sings G1 and up) */
/* WHAT COMES AFTER: a drop that lands changes something, as a tekno set is played: the tempo holds, the kick and the bass are changed for others in the hole before
 * the one. What is to come waits here from the moment it winds up, and is there with the very step it lands on (app.c after_) */
static scene_t land_s;
static volatile uint32_t land_m;         /* which tracks change (bit 31: the swing and the style too) */
static volatile uint8_t land_n;          /* counts up when they have */
static volatile uint32_t half_end, bare_at = 0xFFFFFFFFu;      /* until this bar the beat is broken in half; since this bar it is bare */
static volatile uint8_t half_want, bare_want;
static void land_now(void)
{
    uint32_t t, m = land_m;
    if (m) {
        for (t = 0; t < NT; t++) if (m >> t & 1u) { cur.t[t] = land_s.t[t]; tpos[t] = (uint8_t)(step_no % (cur.t[t].len ? cur.t[t].len : 1u)); tlap[t] = 0; }
        if (m >> 31) { cur.style = land_s.style; cur.swing = land_s.swing; cur.id = land_s.id; }
        pend &= ~m; pend_soon &= ~m;
    }
    land_m = 0;
    if (half_want) half_end = bar_no + 4u;
    if (bare_want) bare_at = bar_no;
    half_want = bare_want = 0;
    if (vox_on()) vox_cut = 1;
    land_n++;
}
/* HALF: four bars of a broken beat, the kick on the one and late before the four, the clap alone on three. BARE: only kick and bass, and the others come back one after another */
static int after_is(uint32_t t, uint32_t s, uint32_t *v)      /* 0: this track is silent on this step */
{
    static const uint8_t BACK[NT] = {0, 0, 4, 8, 6, 8, 10, 12};
    if (bar_no < half_end) {
        if (t == T_KICK) *v = s == 0u ? 2u : s == 10u ? 2u : s == 7u && (bar_no & 1u) ? 1u : 0u;
        else if (t == T_CLAP) *v = s == 8u ? 2u : 0u;
        else if (t == T_BASS && (s == 0u || s == 10u)) *v = 0u;
    }
    if (bare_at != 0xFFFFFFFFu) { uint32_t b = bar_no - bare_at; if (b >= 12u) bare_at = 0xFFFFFFFFu; else if (b < BACK[t]) return 0; }
    return 1;
}
/* THE BREATH (1.13): just before it lands nothing is struck, only what still rings: two steps, a whole beat after four bars; let go by hand, from there to the beat.
 * AFTERWARDS a long one is answered: four bars later a second, softer crash closes the phrase */
static uint32_t gs_echo_bar; static uint8_t gs_echo;
static int gs_air(uint32_t s)
{
    if (!gs.on || gs.on == GS_HALF || (gs.on == GS_FAKE && !gs.late)) return 0;
    return gs.land || (gs.on != GS_FAKE && gs_bars && s >= (gs_bars >= 4u ? 12u : 14u) && gs.steps + (float)(16u - s) > 16.0f * (float)gs_bars - 10.0f);
}
static void gs_begin(void)               /* once a block */
{
    uint32_t w = gs_want;
    if (!playing || drop_st != DR_OFF) { gs.on = gs.land = gs.late = 0; gs_fx = 0; kick_up = 0.0f; gs.was = (uint8_t)w; return; }
    if (w > GS_DROP && w < NGS && w != gs.was) { gs.on = (uint8_t)w; gs.land = 0; gs.steps = gs.u = 0.0f; gs.late = 0; kick_up = 0.0f; if (w == GS_FALL) os_hit(OS_FALL, 1.0f); }
    gs_fx = gs.on == GS_SPIN ? gs.u < 0.4f ? (uint32_t)gs.steps & 2u ? 1u << FX_REV : 0u : 1u << FX_TAPE2      /* a scratch there and back, then the pull */
        : gs.on == GS_SIREN ? 1u << FX_SIREN | 1u << FX_HIGH | (gs.u > 0.8f ? 1u << FX_GT16 : 0u)
        : gs.on == GS_TRIPLE ? (gs.u > 0.8f ? 1u << FX_ST32 : 1u << FX_STTR) | (gs.u > 0.6f ? 1u << FX_HIGH : 0u) : 0u;
    if (!w && gs.on) gs.land = 1;
    gs.was = (uint8_t)w;
}
static int gs_step(uint32_t s)           /* on a step, before anything sounds: 1 if it lands here */
{
    uint32_t k = gs.on;
    if (k == GS_FAKE && gs.late) { if (++gs.late < 9u) return 0; gs.land = 1; }      /* the two beats in which they look at one another */
    else if (!k || !(gs.land ? !(s & 3u) : gs_bars && !s && gs.steps > 16.0f * (float)gs_bars - 10.0f)) return 0;
    else if (k == GS_FAKE) { gs.late = 1; gs.land = 0; os_hit(OS_ZAP, 0.6f); return 0; }
    if (gs.steps > 28.0f) { gs_echo = 1; gs_echo_bar = bar_no + 4u; }
    gs.on = gs.land = gs.late = 0; gs_fx = 0; kick_up = 0.0f;
    land_now();
    gs_done++;
    landed++;
    os_hit(OS_CRASH, k == GS_HALF ? 0.5f : 1.0f);
    if (k != GS_HALF) os_hit(OS_BOOM, 0.6f + 0.4f * gs.u);
    return 1;
}
static uint32_t gs_mute(void) { return gs_air(step_no) ? 0xFFu : gs.on == GS_CLIMB ? 1u << T_KICK | 1u << T_BASS | 1u << T_CLAP : gs.on == GS_SINK ? 1u << T_KICK | 1u << T_BASS : GS_QUIET ? 0xFFu : gs.on == GS_FAKE || gs.on == GS_GALLOP || gs.on == GS_SIREN ? 1u << T_KICK | 1u << T_BASS
    : gs.on == GS_ROLL ? 1u << T_CLAP | 1u << T_BASS : gs.on == GS_STACK ? 1u << T_KICK | 1u << T_BASS | (gs.u < 0.2f ? 1u << T_HAT : 0u) | (gs.u < 0.4f ? 1u << T_CLAP : 0u) | (gs.u < 0.6f ? 1u << T_ACID | 1u << T_STAB : 0u) | (gs.u < 0.8f ? 1u << T_DRONE : 0u) : 0u; }
/* TRIP: one hand on everything that is not the kick. The lines breathe in threes against the four, throw longer and longer
 * echoes, the tape under them bends, and from the middle on they hear voices: phantom notes an octave up, always in the same places, so that it stays a loop */
static float trip_v;                     /* where it is now, 0..1 */
static int8_t trip_n[NT];                /* the last real note of each */
static uint32_t phantom(uint32_t t, uint32_t p)      /* does an empty step sound? how it is struck, or 0 */
{
    uint32_t h = (p * 7u + t * 5u + (bar_no & 1u) * 3u) * 2654435761u >> 25;      /* 0..127 */
    return trip_v > 0.45f && (t == T_ACID || t == T_STAB) && (float)h < (trip_v - 0.40f) * 62.0f ? 1u : 0u;
}
static void step_tick(void)              /* every half step */
{
    uint32_t t, f, s = step_no, land_ = 0, quiet_;
    int building, busy = hand_busy();
    uint32_t other = pj.arp_mode == AR_DUET && bar_no && said(bar_no - 1u) ? partner() : NT;      /* it answers in this bar: its own steps wait too */
    sung_at = (uint8_t)((s & 15u) * 2u + half);
    sung_v[sung_at] = 0;
    if (!half) { mem_v[1][mem_at()] = 0; if (mem_v[0][mem_at()] & EARLY) mem_v[0][mem_at()] &= (uint8_t)~EARLY; else mem_v[0][mem_at()] = 0; }
    if (!half && s == 0) {
        bar_start();
        bar_live = bar_no;
    }
    else if (!half && pend_soon && (s & 3u) == 0)
        take_pending(s, pend_soon);
    if (!half) { gh_step(s); land_ = (uint32_t)gs_step(s); if (os_drop) { os_drop = 0; os_hit(OS_BOOM, 1.0f); }
        if (gs_echo && (bar_no > gs_echo_bar || !bar_no)) gs_echo = 0;
        else if (gs_echo && !s && bar_no == gs_echo_bar) { gs_echo = 0; if (!gs.on && drop_st == DR_OFF) os_hit(OS_CRASH, 0.45f); }
        if (gs.on == GS_FALL && !gs_air(s) && gs.u > 0.3f && ((s & (gs.u > 0.7f ? 7u : 15u)) == 0u || (s & (gs.u > 0.7f ? 7u : 15u)) == 3u)) os_hit(OS_BOOM, (s & 7u) ? 0.22f : 0.38f);      /* a heart at the bottom of the hole, and it beats faster */
        if (gs.on == GS_FAKE && gs.late == 5u) os_hit(OS_BOOM, 0.3f); }      /* half way through the silence: was that it? */
    quiet_ = gs_mute();
    f = fx_now();
    building = drop_st != DR_OFF;
    if (!half) {
        fx_ph = (float)((bar_no & 7u) * 16u + s);
        if ((s & 3u) == 0)
            prog = prog_want;
        for (t = 0; t < NT; t++) {
            const trk_t *k = &cur.t[t];
            uint32_t p = tpos[t], v;
            int8_t note;
            if (melt_len[t]) {                       /* it is giving way to another: whose beat is this; both go on counting */
                uint32_t q = !s && bar_no == melt_at[t] ? 0u : melt_pos[t], l = melt[t].len ? melt[t].len : 1u;
                melt_pos[t] = (uint8_t)((q + 1u) % l);
                melt_new[t] = (uint8_t)melt_is(t, s);
                if (t == T_DRONE) veil_to[t] = fm_maxf(0.0f, 1.0f - fm_fabsf((float)(int32_t)(bar_no - melt_at[t]) + (float)s / 16.0f - (float)((melt_len[t] + 1u) / 2u)) / 1.5f);      /* it sinks away before it changes, and comes up as the other */
                if (melt_new[t]) { k = &melt[t]; p = q; }
            }
            if (p >= k->len)
                p = 0;
            if (k->pat >= LP0 || !melodic(t)) { v = k->vel[p]; note = k->note[p]; }
            else { uint32_t v_; shaped(t, k->vel, k->note, k->len, p, &v_, &note); v = v_; }
            {
                uint32_t lap = tlap[t];
                tpos[t] = (uint8_t)(tpos[t] + 1u >= cur.t[t].len ? 0 : tpos[t] + 1u);
                if (!tpos[t]) tlap[t]++;
                if (melodic(t) && k->pat >= LP0) {      /* it plays a loop: where the bars since PLAY say */
                    const loop_t *l = &pj.lp[(k->pat - LP0) % NLOOP];
                    uint32_t bars = l->bars ? l->bars : 4u, at = ((lp_solo < 4u && lp_solo_t == t ? lp_solo : bar_no) % bars) * 16u + s;
                    v = 0;
                    if (l->used) { uint32_t v_; shaped(t, l->vel + (at & 48u), l->note + (at & 48u), 16, at & 15u, &v_, &note); v = v_; }
                    lap = bar_no / bars;
                    p = at & 15u;
                    if (!l->moves) lpv[t][0] = lpv[t][1] = 0;
                    else {
                        uint32_t m = l->md[(at & 63u) / 2u];
                        if (m & 15u) lpv[t][0] = (uint8_t)(m & 15u);
                        if (m >> 4) lpv[t][1] = (uint8_t)(m >> 4);
                    }
                }
                if (v > 31u && k->on && !step_due(v, lap)) v = 0;
            }
            if (v && (nk[t][NK_JUMP] | nk[t][NK_ROLL])) { uint32_t v_ = v; play_as(t, s, &v_, &note); v = v_; }
            if (v) trip_n[t] = note;
            else if (k->on && trip_v > 0.45f && phantom(t, p)) { v = 1u; note = note_fit((int32_t)trip_n[t] + SCALES[set.scale % NSCALE].n); }
            rt[t].n = 0;
            if (!k->on && syn_row(t) >= 0 && !(t == arp_trk && busy) && t != other)
                vc[syn_row(t)].ad = fm_minf(vc[syn_row(t)].ad, 0.9995f);   /* muted: a long tail goes too */
            if (land_ && t == T_KICK && !v) v = 2u;      /* it lands on a kick */
            if (land_ && t == T_HAT) continue;           /* (the crash is the hat's own voice) */
            if ((half_end > bar_no || bare_at != 0xFFFFFFFFu) && k->on) { uint32_t v_ = v; if (!after_is(t, s, &v_)) { if (syn_row(t) >= 0) vc[syn_row(t)].ad = fm_minf(vc[syn_row(t)].ad, 0.9995f); continue; } v = v_; }
            if (quiet_ >> t & 1u) { if (syn_row(t) >= 0) vc[syn_row(t)].ad = fm_minf(vc[syn_row(t)].ad, 0.9995f); continue; }
            if (!v || !k->on || (t == arp_trk && busy) || t == other)       /* (the keys play it now) */
                continue;
            if (building && (t == T_KICK || t == T_BASS || t == T_CLAP))
                continue;
            if (t == T_KICK && (f >> FX_KILL & 1u))
                continue;
            if (building && drop_st == DR_LAND && s >= 12u)
                continue;                /* the breath before the drop */
            if (fill_gap && s >= 12u && (t == T_KICK || t == T_BASS))
                continue;
            {
                float len = step_frames() * (ck_leads() ? 1.0f : s & 1u ? 1.0f - (float)cur.swing / 100.0f : 1.0f + (float)cur.swing / 100.0f), late = 0.0f;
                uint32_t n = v >> 3 & 3u;
                if (t == T_HAT || t == T_PERC) {
                    if ((p & 1u) && (v & 3u) == 1u) v |= GHOST;
                    /* the pull: over eight bars they lean back, a hair more each bar, and are on the beat again with the ninth */
                    if (set.evolve && !n) late = (float)(bar_no & 7u) / 7.0f * (t == T_HAT ? 0.012f : 0.006f) * SR;
                }
                if (late > 1.0f) {
                    def_v[t] = (uint16_t)v; def_d[t] = note; def_n[t] = late;
                } else {
                    trk_hit(t, v, note);
                    if (t == T_KICK && kmv[1] <= 60u) kick_fit(n ? len / (float)(n + 1u) : (float)kick_gap(p) * step_frames());
                }
                if (n) {
                    rt[t].n = (uint8_t)n;
                    rt[t].left = rt[t].gap = len / (float)(n + 1u);
                    rt[t].deg = note;
                }
            }
        }
        if (building) {
            uint32_t b = drop_steps / 16u, every = b == 0 ? 4u : b == 1 ? 2u : 1u;
            if (!(drop_st == DR_LAND && s >= 12u) && s % every == 0)
                clap_hit(1, pj.kb[T_CLAP], (float)(drop_steps > 48u ? 12u : drop_steps / 4u), 0.8f), hits[T_CLAP]++;
            drop_steps++;
        }
    }
    const int air_ = gs_air(s);
    if (gs.on == GS_CLIMB && !air_) {
        uint32_t h = gs.u < 0.25f ? 8u : gs.u < 0.5f ? 4u : gs.u < 0.8f ? 2u : 1u;
        kick_up = 14.0f * gs.u;
        if ((s * 2u + half) % h == 0u) { trk_hit(T_KICK, h <= 2u ? 1u : 2u, 0); kick_fit((float)h * 0.5f * step_frames()); }
    }
    if (gs.on == GS_GALLOP && !air_) {            /* da-dum, da-dum: and from two thirds on without a gap */
        uint32_t h = (s * 2u + half) & 7u;
        kick_up = 9.0f * gs.u;
        if (!(h & 3u) || (h & 3u) == 3u || (gs.u > 0.66f && !half)) { trk_hit(T_KICK, h & 3u ? 1u : 2u, 0); kick_fit(step_frames()); }
        if (gs.u > 0.5f && h == 4u) trk_hit(T_CLAP, 1u, (int32_t)(6.0f * gs.u));      /* (half way: a hand claps with it) */
    }
    if (gs.on == GS_SIREN && !air_ && gs.u > 0.4f && (s * 2u + half) % (gs.u > 0.75f ? 4u : 8u) == 0u) trk_hit(T_CLAP, 1u, (int32_t)(9.0f * gs.u));
    if (gs.on == GS_STACK && !air_ && gs.u > 0.8f && !half && (s & 1u)) trk_hit(T_CLAP, 1u, (int32_t)s / 2);      /* all are there: they stamp */
    if ((gs.on == GS_ROLL && !air_) || (gs.on == GS_FAKE && !gs.late)) {
        uint32_t h = gs.u < 0.3f ? 8u : gs.u < 0.5f ? 4u : gs.on == GS_ROLL && gs.u < 0.7f ? 3u : gs.u < 0.85f ? 2u : 1u;      /* (ROLL: a while in threes against the beat) */
        if ((s * 2u + half) % h == 0u) trk_hit(T_CLAP, h < 4u ? 1u : 2u, (int32_t)(9.0f * gs.u));
    }
    if (f >> FX_KROLL & 1u)
        if (!half || ((cur.style & 3u) == 2u && s % 4u == 3u))
            trk_hit(T_KICK, half ? 1u : 2u, 0);
    if ((f >> FX_SROLL & 1u) && (!half || s >= 8u))
        trk_hit(T_CLAP, half ? 1u : 2u, (int32_t)(s / 4u));
    if (cur.t[T_HAT].on && half && !building && (s & 7u) == 7u && !trk_empty(&cur.t[T_HAT]) && (nz_state >> 13) % 100u < (uint32_t)(pj.inten / 2u))
        trk_hit(T_HAT, 1u, 0);           /* a hat doubled now and then: it breathes */
    if (!half && talks() && (!arp_keys || other < NT) && !building) {
        int32_t d;
        if (answer(bar_no, s, &d)) trk_hit(other < NT ? other : arp_trk, 2u | BY_ANSWER, d);
    }
    arp_tick();
    arp_clk++;
    half ^= 1u;
    if (!half) {
        step_no = (s + 1u) & 15u;
        if (step_no == 0)
            bar_no++;
    }
}

/* ------------------------------------------------------------- effects --- */
#define ECHO_N 17000u
static int16_t echo_buf[ECHO_N] PLAT_POOL;
static uint32_t echo_w;
static float echo_lp, echo_hp, echo_d = 9000.0f, wow_ph, ms[SUB];
static svf_t pf_lo, pf_hi;
static float lo_hz = 16000.0f, hi_hz = 20.0f;
static uint32_t st_from, st_len, st_i;
static uint8_t st_was, tp_was, tp_spin;      /* tp_spin: the record is pulled back, not stopped */
static float st_wet, tp_wet, tp_pos, tp_rate, tp_to, cr_hold, cr_wet, si_ph, si_lfo, si_amp, rise, master_g, lim = 1.0f, ducks;
static uint32_t cr_n;
static int8_t scope[128];                /* the output, for the screen */
static int8_t tw_[256];                  /* .. and the wave of one track alone, an eighth of its frames, before the mix */
static volatile uint8_t tw_t, tw_w;
static uint32_t scope_n;

#define MB_N 1024u
static float mb[MB_N], ap[6], ap_fb, ph_wet, ph_ko, fl_wet, cm_wet, rm_wet, rm_ph, gt_g = 1.0f, de_hold, de_wet, comb_lp, flt_lo = 16000.0f, flt_hi = 20.0f;
static svf_t kf_lo, kf_hi;
static uint32_t mb_w, de_n, mod_seed;
static float mod_hold, mod_last, pad_rise;


/* the phrase: over sixteen bars the filters open and close by themselves, so a loop never stands still */
static void phrase_mod(void)
{
    static const uint8_t TR_[5] = {T_BASS, T_PERC, T_ACID, T_STAB, T_DRONE};
    uint32_t k;
    static const float D[4] = {0.0f, 0.5f, 1.0f, 1.25f};
    float d = D[set.evolve & 3u], u = ((float)(bar_no & 15u) + (float)step_no / 16.0f) / 16.0f;
    vc[2].mod = d * (1.5f * u * u + 0.55f * fm_sin_turns(u * 4.0f) - 0.55f);
    vc[3].mod = d * (0.7f * fm_sin_turns(u * 2.0f + 0.6f));
    vc[0].mod = d * (0.35f * fm_sin_turns(u + 0.75f));
    vc[4].mod = d * (0.9f * fm_sin_turns(u * 3.0f));
    vc[1].mod = 0.0f;                    /* (up to 1.02 it was never set back: under TRIP the percussion's filter ran away) */
    for (k = 0; k < 5u; k++) {           /* the player's own: heard at once, also under a tone that sounds */
        const int8_t *q = nk[TR_[k]];
        float *l = lf[TR_[k]], a = 0.01f * (float)life_now(TR_[k]);
        if (a > 0.0f || nx[k].bnd != 0.0f || l[LD_TONE] != 0.0f || l[LD_BITE] != 0.0f || l[LD_SNAP] != 0.0f || l[LD_DIRT] != 0.0f || l[LD_LEN] != 0.0f || nx[k].gate != 0.0f) {      /* LIFE: from where it is towards where its lanes are, in some 5 ms */
            float o[NLD]; uint32_t j;
            life_see(TR_[k], snd_now(TR_[k]), a, fx_ph, o);
            for (j = 0; j < NLD; j++) if (j != LD_LEAP) { l[j] += (o[j] - l[j]) * 0.14f; if (a <= 0.0f && fm_fabsf(l[j]) < 0.002f) l[j] = 0.0f; }
            nx[k].bnd = 12.0f * l[LD_BEND];
            nx[k].gate = fm_clampf(l[LD_GATE], 0.0f, 0.96f);
        }
        nx[k].res += (fm_clampf(0.02f * (float)q[NK_BITE] + l[LD_BITE], -1.0f, 1.0f) - nx[k].res) * 0.06f;
        nx[k].env += (0.07f * (float)q[NK_SNAP] + 3.0f * l[LD_SNAP] - nx[k].env) * 0.06f;
        nx[k].sub += (0.02f * (float)q[NK_SUB] - nx[k].sub) * 0.06f;
        if (!q[NK_SUB] && fm_fabsf(nx[k].sub) < 0.002f) nx[k].sub = 0.0f;
        if (!q[NK_BITE] && l[LD_BITE] == 0.0f && fm_fabsf(nx[k].res) < 0.002f) nx[k].res = 0.0f;
        if (!q[NK_SNAP] && l[LD_SNAP] == 0.0f && fm_fabsf(nx[k].env) < 0.002f) nx[k].env = 0.0f;
        if (q[NK_WOB]) vc[k].mod += 2.4f * wob_at(TR_[k]);
        vc[k].mod += 2.7f * l[LD_TONE];
    }
}

static float frac(float x) { return x - fm_floorf(x); }
/* two scenes on two decks (app.c mix_turn): the track that is just being changed for another draws a veil over itself, and takes it off again */
static float veil[NT], veil_was[NT];
static void sink(void)                   /* TRIP on the filters of the five voices */
{
    float to = (float)pj.trip * 0.01f, T;
    if (playing && set.evolve == 3u) {               /* the AUTOPILOT (EV_AUTO) takes the set in and out of it by itself: over thirty-two bars a slow wave, deepest just before the new page */
        float u = ((float)(bar_no & 31u) + (float)step_no / 16.0f) / 32.0f;
        to = fm_maxf(to, u < 0.25f ? 0.0f : 0.60f * (u - 0.25f) / 0.75f);
    }
    trip_v += (to - trip_v) * 0.008f;
    if (to == 0.0f && trip_v < 0.002f) trip_v = 0.0f;
    if ((T = trip_v) == 0.0f) return;
    vc[2].mod += T * (0.5f + 1.1f * fm_sin_turns(fx_ph / 64.0f) + 0.8f * fm_sin_turns(fx_ph / 3.0f));
    vc[3].mod += T * (0.4f + 1.0f * fm_sin_turns(fx_ph / 32.0f + 0.25f) + 0.5f * fm_sin_turns(fx_ph / 6.0f));
    vc[4].mod += T * 1.0f * fm_sin_turns(fx_ph / 32.0f);
    vc[1].mod += T * 0.7f * fm_sin_turns(fx_ph / 5.0f);
    vc[0].mod += T * 0.35f * fm_sin_turns(fx_ph / 24.0f);
}
static void modulate(uint32_t n, uint32_t f)
{
    float d = (float)pj.fx[FP_DEPTH] / 50.0f - 1.0f, u = frac(fx_ph / MRSTEPS[opt(FP_RATE, NMR)]), v = 0.0f;
    pad_rise = f & FX_PADS ? fm_minf(1.0f, pad_rise + (float)n / (SR * 1.2f)) : pad_rise * 0.98f;
    switch (opt(FP_SHAPE, NMS)) {
    case MS_SINE: v = fm_sin_turns(u); break;
    case MS_UP: v = 2.0f * u - 1.0f; break;
    case MS_DOWN: v = 1.0f - 2.0f * u; break;
    case MS_SQUARE: v = u < 0.5f ? 1.0f : -1.0f; break;
    case MS_RANDOM: if (u < mod_last) mod_hold = noise(); v = mod_hold; break;
    default: v = 2.0f * pad_rise; break;
    }
    mod_last = u;
    mod_v = v * d;
    vc[0].mod += mod_t() == MT_BASS ? 2.5f * mod_v : 0.0f;
    vc[2].mod += mod_t() == MT_ACID ? 2.5f * mod_v : 0.0f;
    vc[3].mod += mod_t() == MT_STAB ? 2.5f * mod_v : 0.0f;
    vc[4].mod += mod_t() == MT_DRONE ? 2.5f * mod_v : 0.0f;
}

/* the mix, 32 frames at a time in short loops that run from RAM (plat.h PLAT_RAM_CODE), out of the way of the flash's
 * cache; an effect that is off and has faded out costs nothing. The arithmetic keeps its order: the samples are the same */
static struct {
    float wow, se[5], sr[5], sc[5], d1a, d2a, d3a, fb, all, elev, rlev, si_tgt, wide, drv, phs, kout, a_ph, crs, cmb, g_ph, isf, gain;
    svfc_t lc, hc;
    uint32_t f, dl;
    int on_ph, on_fl, on_cm, on_rm, on_de, on_cr, use_hp, use_lp;
float gd; svfc_t gc; } mx;
static float vb[5][SUB], mk[SUB], mh[SUB], mc[SUB], mr[SUB], md[SUB], mo[SUB], msn[SUB], mrv[SUB];   /* voices; kick, hat, clap, riser, duck, the mix, sends */
#define RAM_LOOP static __attribute__((noinline)) PLAT_RAM_CODE void
#define G_KICK 0.98f
#define G_BASS 0.92f
#define G_HAT 0.80f
#define G_CLAP 0.85f
#define G_PERC 0.52f
#define G_ACID 0.60f
#define G_STAB 0.58f
#define G_DRONE 0.36f

RAM_LOOP mix_drums(uint32_t n)
{
    uint32_t i;
    kick_block(mk, n, G_KICK);
    hat_block(mh, n, G_HAT);
    clap_block(mc, n, G_CLAP);
    if (rise > 0.0005f)
        for (i = 0; i < n; i++) mr[i] = noise() * rise;      /* the riser: noise through the high-pass below */
}
/* ---- a track's own effect: one at a time, on that track alone, before the mix. A change fades through the dry sound */
enum { IN_OFF, IN_PHASE, IN_WAH, IN_CRUSH, IN_DRIVE, IN_RING, IN_GATE, IN_ECHO, IN_ROOM, NIN };
static const char *const INAME[NIN] = {"", "PHASER", "WAH", "BITS", "HEAT", "RING", "GATE", "ECHO", "ROOM"};
static volatile uint8_t ins[NT];         /* what the player chose for each */
static struct { float s[4], fb, ph, hold, g, wet; uint32_t n; uint8_t kind; svf_t f; svfc_t c; } in_[NT];
/* THREE BANDS and a level of each track (LOW, MID, HIGH, LEVEL, -50..50): all the way to the left a band is gone, as on a DJ's mixer; to the
 * right at most five decibels. In the middle the track goes by untouched, and costs nothing */
static int8_t eq_[NT][4];
static volatile int8_t ap_eq[NT][3];     /* .. and where the AUTOPILOT's hands have them meanwhile (evolve.h): the player's own stay as they are */
static struct { float l1, l2, h1, h2, g[3], on; } eqs[NT];
static float eq_gain(int32_t v) { float u = (float)(50 + v) * 0.02f; return v <= 0 ? u * u : 1.0f + 0.78f * (u - 1.0f); }
static __attribute__((noinline)) PLAT_RAM_CODE void eq_run(float *x, uint32_t n, float *s, const float *to)
{
    float l1 = s[0], l2 = s[1], h1 = s[2], h2 = s[3], a = s[4], b = s[5], c = s[6], da = (to[0] - a) * 0.004f, db = (to[1] - b) * 0.004f, dc = (to[2] - c) * 0.004f;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float v = x[i];
        l1 += 0.030f * (v - l1); l2 += 0.030f * (l1 - l2);      /* 210 Hz */
        h1 += 0.330f * (v - h1); h2 += 0.330f * (h1 - h2);      /* 2.8 kHz */
        a += da; b += db; c += dc;
        x[i] = a * l2 + b * (h2 - l2) + c * (v - h2);
    }
    s[0] = l1; s[1] = l2; s[2] = h1; s[3] = h2; s[4] = a; s[5] = b; s[6] = c;
}
static float *const TBUF[NT] = {mk, vb[0], mh, mc, vb[1], vb[2], vb[3], vb[4]};
static const float TG[NT] = {1.0f, G_BASS, 1.0f, 1.0f, G_PERC, G_ACID, G_STAB, G_DRONE};      /* (the drums' buffers have their level already) */
RAM_LOOP ins_run(uint32_t t, uint32_t n, float to, float a)      /* a: what this block's sweep has come to */
{
    float *b = TBUF[t], w = in_[t].wet, dw = (to - w) * 0.12f / (float)n;
    uint32_t i, k, kind = in_[t].kind;
    for (i = 0; i < n; i++, w += dw) {
        float x = b[i], y = x;
        if (kind == IN_PHASE) {
            y = x + 0.55f * in_[t].fb;
            for (k = 0; k < 4u; k++) { float z = a * y + in_[t].s[k]; in_[t].s[k] = y - a * z; y = z; }
            in_[t].fb = y = r_clamp(y, -4.0f, 4.0f);
            y = 0.75f * (x + y);
        } else if (kind == IN_WAH) {
            float lp, bp, hp;
            svf_run(&in_[t].f, &in_[t].c, x, &lp, &bp, &hp);
            y = 1.5f * bp + 0.25f * lp;
        } else if (kind == IN_CRUSH) {
            if (++in_[t].n >= 7u) { in_[t].n = 0; in_[t].hold = (float)(int32_t)(x * 14.0f + (x > 0.0f ? 0.5f : -0.5f)) * (1.0f / 14.0f); }
            y = in_[t].hold;
        } else if (kind == IN_DRIVE) {
            y = sat(x * 5.0f) * 0.34f;
        } else if (kind == IN_RING) {
            in_[t].ph += a;
            if (in_[t].ph >= 1.0f) in_[t].ph -= 1.0f;
            y = x * (0.35f + 1.1f * r_sin(in_[t].ph));
        } else {
            in_[t].g += (a - in_[t].g) * 0.012f;      /* the gate: about 2 ms, so it does not click */
            y = x * in_[t].g;
        }
        b[i] = x + (y - x) * w;
    }
    in_[t].wet = w;
}
RAM_LOOP ins_send(uint32_t t, uint32_t n, float e, float r)
{
    const float *b = TBUF[t];
    uint32_t i;
    for (i = 0; i < n; i++) { msn[i] += b[i] * e; mrv[i] += b[i] * r; }
}
/* the kick's DRIVE: pushed into a fold and a soft wall, evened out so that it gets harder, not louder */
RAM_LOOP kick_drive(uint32_t n, float g, float c, float w)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x = mk[i], y = sat(x * g + 0.12f) - 0.1194f;
        y = sat((y + 0.35f * w * (r_sin(y * 0.55f) - y)) * (1.0f + 1.6f * w));
        mk[i] = x + (y * c - x) * w;
    }
}
static float kick_room;
static void ins_all(uint32_t n)
{
    static float kd;
    uint32_t t;
    kd += (0.01f * (float)pj.kfx[0] - kd) * 0.05f;      /* (the knob, without steps) */
    kick_room += (0.01f * (float)pj.kfx[3] - kick_room) * 0.05f;
    if (kd > 0.004f) PLAT_FAR(kick_drive)(n, 1.0f + 14.0f * kd * kd + 3.0f * kd, 0.62f - 0.30f * kd, fm_minf(1.0f, 1.6f * kd));
    for (t = 0; t < NT; t++) {
        uint32_t want = ins[t], k = in_[t].kind;
        float a = 0.0f, bars = frac(fx_ph / 32.0f);
        if (want != k && in_[t].wet < 0.02f) {
            in_[t].kind = (uint8_t)(k = want);
            in_[t].wet = in_[t].fb = in_[t].hold = in_[t].s[0] = in_[t].s[1] = in_[t].s[2] = in_[t].s[3] = 0.0f;
            in_[t].f = (svf_t){0};
        }
        if (k == IN_OFF) continue;
        if (k >= IN_ECHO) { in_[t].wet += ((want == k ? 1.0f - 0.01f * (float)pj.less[t] : 0.0f) - in_[t].wet) * 0.12f; continue; }
        if (k == IN_PHASE) {
            float hz = 220.0f * fm_exp2f(3.6f * (0.5f + 0.5f * fm_sin_turns(bars))), g = fm_tanf(3.14159265f * hz / SR);
            a = (g - 1.0f) / (g + 1.0f);
        } else if (k == IN_WAH) in_[t].c = svf_set((t == T_HAT ? 3600.0f : t == T_KICK ? 70.0f : 260.0f) * fm_exp2f((t == T_HAT ? 1.6f : 3.4f) * (0.5f + 0.5f * fm_sin_turns(frac(fx_ph / 6.0f)))), 0.72f);     /* round in six sixteenths: it never meets the beat twice alike */
        else if (k == IN_RING) a = (190.0f + 110.0f * fm_sin_turns(bars)) / SR;
        else if (k == IN_GATE) a = !playing || frac(fx_ph) < 0.45f ? 1.0f : 0.0f;
        PLAT_FAR(ins_run)(t, n, want == k ? 1.0f - 0.01f * (float)pj.less[t] : 0.0f, a);
    }
}
/* MUTATE: what is above a track's low end is folded into itself and beaten by a tone, by another measure every bar, so it is never
 * the same beast for long; as loud as it was, and what lies low stays as it is: a kick stays a kick */
static struct { float w, g, b, r, inc, tg, tb, tr, ph, lo, yl, m, e, mg; } mu[NT];
RAM_LOOP mut_run(uint32_t t, uint32_t n, float to)
{
    float *x = TBUF[t], w = mu[t].w, dw = (to - w) * 0.05f / (float)n, lo = mu[t].lo, ph = mu[t].ph, inc = mu[t].inc, r = mu[t].r, b = mu[t].b, k = mu[t].g * 0.22f / r_max(mu[t].e, 0.02f), c = r_sin(b),
          s = mu[t].mg * mu[t].e * 1.4f, eh = 0.0f, ey = 0.0f, yl = mu[t].yl, cut = t == T_KICK ? 0.05f : t == T_BASS ? 0.03f : 0.014f;      /* 350, 210, 100 Hz */
    uint32_t i;
    for (i = 0; i < n; i++) {
        float h, y;
        lo += (x[i] - lo) * cut;
        h = x[i] - lo;
        ph += inc;
        if (ph >= 1.0f) ph -= 1.0f;
        y = (r_sin(h * k + b) - c) * (1.0f - r + r * r_sin1(ph)) * s;
        yl += (y - yl) * cut;                        /* (nothing new down there) */
        y -= yl;
        eh += h * h; ey += y * y;
        w += dw;
        x[i] += (y - h) * w;
    }
    mu[t].w = w; mu[t].lo = r_flush(lo); mu[t].yl = r_flush(yl); mu[t].ph = ph;
    eh = eh / (float)n; ey = ey / (float)n;
    mu[t].m += (eh - mu[t].m) * 0.3f;                /* how loud it is, squared */
    if (ey > 1e-9f && eh > 1e-9f) { float q = eh / ey; mu[t].mg = r_clamp(mu[t].mg * (1.0f + 0.12f * (r_clamp(q, 0.25f, 4.0f) - 1.0f)), 0.2f, 3.0f); }
}
static void mut_all(uint32_t n)
{
    static uint32_t last, cnt, rs_ = 0x9E3779B9u;
    static const float RA[8] = {0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 1.0f, 2.76f};      /* over the key's G: in tune, but for a hair (dead on, it could stand still against the note and swallow half of it); and only when it has gone far, now and then a bell */
    uint32_t t;
    int turn = bar_live != last || (cnt += n) > 120000u;
    if (turn) { last = bar_live; cnt = 0; }
    for (t = 0; t < NT; t++) {
        float a = 0.01f * (float)pj.mut[t];
        if (a <= 0.0f && mu[t].w < 0.002f) { mu[t].w = 0.0f; continue; }
        if (mu[t].mg <= 0.0f) mu[t].mg = mu[t].g = mu[t].tg = 1.0f;
        if (turn || (a > 0.0f && mu[t].inc <= 0.0f)) {
            rs_ ^= rs_ << 13; rs_ ^= rs_ >> 17; rs_ ^= rs_ << 5;
            /* from bar to bar it goes on from where it was, a stretch at a time: another beast every few bars, not one beast after another */
            float g = 0.8f + a * (0.6f + 5.5f * (float)(rs_ & 255u) / 255.0f), b = 0.22f * a * (float)(rs_ >> 8 & 255u) / 255.0f, r = 0.75f * a * a * (float)(rs_ >> 16 & 255u) / 255.0f, by = 0.3f + 1.5f * a;
            mu[t].tg += fm_clampf(g - mu[t].tg, -by, by);
            mu[t].tb += fm_clampf(b - mu[t].tb, -0.08f, 0.08f);
            mu[t].tr += fm_clampf(r - mu[t].tr, -0.3f, 0.3f);
            mu[t].inc = fm_minf(midi_hz(43.06f + (float)key_semis()) * RA[(rs_ >> 24 & 7u) == 7u && a < 0.75f ? 1u : rs_ >> 24 & 7u] / SR, 0.45f);
        }
        mu[t].g += (mu[t].tg - mu[t].g) * 0.004f; mu[t].b += (mu[t].tb - mu[t].b) * 0.004f; mu[t].r += (mu[t].tr - mu[t].r) * 0.004f;      /* (a fifth of a second) */
        mu[t].e = fm_sqrtf(mu[t].m + 1e-9f);
        PLAT_FAR(mut_run)(t, n, fm_minf(1.0f, 1.6f * a));
    }
}
RAM_LOOP mix_duck(uint32_t n)
{
    float d = duck, s = ducks;
    uint32_t i;
    for (i = 0; i < n; i++) {
        d *= 0.99975f;                               /* about 90 ms */
        s += (d - s) * 0.02f;
        md[i] = s;
    }
    duck = d; ducks = s;
}
RAM_LOOP mix_sum(uint32_t n)             /* the dry mix (without bass and kick), and what goes to the echo and the room */
{
    const float *b0 = vb[0], *b1 = vb[1], *b2 = vb[2], *b3 = vb[3], *b4 = vb[4];
    float a, b, c, d, e;
    uint32_t i;
    a = mx.sc[3]; b = mx.sc[4] * 0.7f; c = mx.sc[0];
    UN2 for (i = 0; i < n; i++) ms[i] = b3[i] * a + b4[i] * b + b0[i] * c;
    chorus(ms, n);
    a = mx.d1a; b = mx.d2a;
    UN2 for (i = 0; i < n; i++) {                    /* the bass makes room for the kick; the rest a little */
        float w = ms[i], u = md[i];
        mo[i] = mh[i] + mc[i] + b1[i] * G_PERC + (b2[i] * G_ACID + b3[i] * G_STAB + w * 0.55f) * (1.0f - b * u) + b4[i] * G_DRONE * (1.0f - a * u);
        ms[i] = w * 0.33f;
    }
    a = mx.se[0]; b = mx.se[1]; c = mx.se[2]; d = mx.se[3]; e = mx.se[4];
    UN2 for (i = 0; i < n; i++) msn[i] = b0[i] * a + b1[i] * b + b2[i] * c + b3[i] * d + b4[i] * e;
    a = mx.all;
    if (a > 0.0f) for (i = 0; i < n; i++) msn[i] += mo[i] * a;
    b = mx.sr[1]; c = mx.sr[2]; d = mx.sr[3]; e = mx.sr[4];
    UN2 for (i = 0; i < n; i++) mrv[i] = b1[i] * b + b2[i] * c + b3[i] * d + b4[i] * e + mc[i] * 0.22f + mh[i] * 0.05f;
}
static float gs_g = 1.0f, gs_w, gs_ph;
static svf_t gs_h, gs_l;
static void gs_dry(uint32_t n)           /* SINK and HUSH: the dry sound goes, what it has sent to the echo and the room stays */
{
    float to = gs.on == GS_SINK ? 1.0f - 0.92f * fm_minf(1.0f, gs.u * 1.2f) : GS_QUIET ? 0.0f : 1.0f, g = gs_g, d;
    uint32_t i;
    to = g + (to - g) * (to > g ? 0.5f : 0.06f);
    if (gs.on != GS_SINK && !GS_QUIET && to > 0.999f) to = 1.0f;
    if (g == 1.0f && to == 1.0f) return;
    d = (to - g) / (float)n;
    for (i = 0; i < n; i++) { g += d; mo[i] *= g; ms[i] *= g; mk[i] *= g; vb[0][i] *= g; }
    gs_g = to;
}
static void gs_post(uint32_t n, float sf)      /* COIL, DIVE, HALF, CHOKE: on the whole mix, from the last 0.7 s of it */
{
    static uint8_t kind;
    static float ha, lo_;
    uint32_t i, on = gs.on == GS_COIL || gs.on == GS_DIVE || gs.on == GS_HALF || gs.on == GS_CHOKE, w = ring_w - n;
    float u = gs.u, wet = gs_w, to, dw, hz_h = 20.0f, hz_l = 16000.0f, lp, bp, hp, r = 1.0f;
    svfc_t ch, cl_;
    if (on && kind != gs.on) { if (wet < 0.02f) gs_h = gs_l = (svf_t){0}; kind = gs.on; gs_ph = 0.0f; ha = 20.0f; lo_ = 16000.0f; }
    if (!on && wet < 0.002f) { gs_w = 0.0f; kind = 0; return; }
    to = wet + ((on ? 1.0f : 0.0f) - wet) * (on ? 0.12f : 0.3f);
    dw = (to - wet) / (float)n;
    if (kind == GS_COIL) hz_h = 20.0f * fm_exp2f(6.4f * u * u);
    else if (kind == GS_DIVE) { r = fm_exp2f(-2.0f * u); hz_l = 16000.0f * fm_exp2f(-4.2f * u); }
    else if (kind == GS_CHOKE) { hz_h = 20.0f * fm_exp2f(4.8f * u); hz_l = 16000.0f * fm_exp2f(-3.4f * u); }
    ha += (hz_h - ha) * 0.1f; lo_ += (hz_l - lo_) * 0.1f;
    ch = svf_set(ha, 0.3f); cl_ = svf_set(lo_, 0.35f);
    for (i = 0; i < n; i++) {
        float x = mo[i], y = x;
        if (kind == GS_DIVE) {                       /* two readers behind the pen, falling back; each is silent while it jumps */
            const float W = 3000.0f;
            uint32_t j;
            y = 0.0f;
            gs_ph += (1.0f - r) / W;
            if (gs_ph >= 1.0f) gs_ph -= 1.0f;
            for (j = 0; j < 2u; j++) {
                float p = gs_ph + 0.5f * (float)j, d, q;
                uint32_t a;
                if (p >= 1.0f) p -= 1.0f;
                d = p * W + 1.0f; a = (uint32_t)d; q = d - (float)a;
                y += ((float)tape_ring[(w + i - a) & (RING_N - 1u)] * (1.0f - q) + (float)tape_ring[(w + i - a - 1u) & (RING_N - 1u)] * q) * (1.0f - r_abs(2.0f * p - 1.0f));
            }
            y *= 1.0f / 19200.0f;
        } else if (kind == GS_HALF) {                /* half a bar is heard for the length of a whole one, from its first beat */
            float L = 8.0f * sf, q = (fx_ph + (float)i / sf) * 0.125f, d, k;
            uint32_t a;
            q = (q - r_floor(q)) * L;
            d = r_min(q * 0.5f + 1.0f, (float)RING_N - 80.0f); a = (uint32_t)d; k = d - (float)a;
            y = ((float)tape_ring[(w + i - a) & (RING_N - 1u)] * (1.0f - k) + (float)tape_ring[(w + i - a - 1u) & (RING_N - 1u)] * k) * (1.0f / 19200.0f) * r_clamp(r_min(q, L - q) * (1.0f / 96.0f), 0.0f, 1.0f);
        }
        if (kind != GS_HALF) {
            svf_run(&gs_h, &ch, y, &lp, &bp, &hp);
            svf_run(&gs_l, &cl_, hp, &lp, &bp, &hp);
            y = lp * (1.0f + 0.35f * u);
        }
        wet += dw;
        mo[i] = x + (y - x) * wet;
    }
    gs_w = to;
}
static void os_early(uint32_t n)         /* ZAP and FALL: into the echo too */
{
    uint32_t i;
    if (os.za > 0.0005f) {
        float inc = 60.0f * fm_exp2f(os.zh) / SR, k;
        os.zh *= fm_expf(-(float)n / (0.085f * SR));
        k = fm_expf(-1.0f / (0.16f * SR));
        for (i = 0; i < n; i++) { float e; os.zp += inc; if (os.zp >= 1.0f) os.zp -= 1.0f; e = sat(1.8f * r_sin1(os.zp)) * os.za; mo[i] += e; msn[i] += 0.6f * e; os.za *= k; }
    }
    if (os.fa > 0.0005f) {
        float lp, bp, hp, g = os.fa * os.fh;
        svfc_t c = svf_set(180.0f * fm_exp2f(5.6f * os.fh), 0.5f);
        os.fh -= (float)n * mx.isf / 16.0f;
        if (os.fh <= 0.0f) os.fa = os.fh = 0.0f;
        for (i = 0; i < n; i++) { svf_run(&os.f, &c, noise() * g, &lp, &bp, &hp); mo[i] += bp; msn[i] += 0.3f * bp; }
    }
}
static void os_late(uint32_t n)          /* BOOM: under everything, and it steps aside for the kick */
{
    uint32_t i;
    float inc, k = fm_expf(-1.0f / (0.55f * SR));
    if (os.ba <= 0.0005f) return;
    inc = midi_hz(31.0f + (float)key_semis()) * fm_exp2f(os.bh) / SR;
    os.bh *= fm_expf(-(float)n / (0.045f * SR));
    for (i = 0; i < n; i++) { os.bp += inc; if (os.bp >= 1.0f) os.bp -= 1.0f; mo[i] += sat(1.5f * r_sin1(os.bp)) * os.ba * (1.0f - 0.75f * md[i]); os.ba *= k; }
}
RAM_LOOP mix_siren(uint32_t n)           /* a dub siren, into the echo */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        si_amp += (mx.si_tgt - si_amp) * 0.0015f;
        if (si_amp > 0.0005f) {
            float e;
            si_lfo += 3.1f / SR;
            if (si_lfo >= 1.0f)
                si_lfo -= 1.0f;
            si_ph += (520.0f + 420.0f * r_abs(2.0f * si_lfo - 1.0f)) / SR;
            if (si_ph >= 1.0f)
                si_ph -= 1.0f;
            e = (si_ph < 0.5f ? 1.0f : -1.0f) * si_amp;
            mo[i] += e * 0.6f;
            msn[i] += e * 0.7f;
        }
    }
}
static float me[SUB], mw[2][SUB], room_g = 1.0f;      /* the echo; the room, middle and sides, and whether there is time for one */
RAM_LOOP echo_run(uint32_t n)            /* three sixteenths, darker and thinner at each turn */
{
    float lp = echo_lp, hp = echo_hp, fb = mx.fb, d = echo_d, dd, e;
    uint32_t i, a, r, w = echo_w;
    wow_ph += 0.6f * (float)n / SR;
    if (wow_ph >= 1.0f) wow_ph -= 1.0f;
    dd = r_clamp(((float)mx.dl - 2.0f - mx.wow + mx.wow * r_sin(wow_ph) - d) / (float)n, -0.25f, 0.25f);
    for (i = 0; i < n; i++) {
        float x, y;
        d += dd;
        a = (uint32_t)d;
        r = w + ECHO_N - a;
        if (r >= ECHO_N) r -= ECHO_N;
        x = (float)echo_buf[r];
        y = (float)echo_buf[r ? r - 1u : ECHO_N - 1u];
        e = (x + (y - x) * (d - (float)a)) * (1.0f / 32767.0f);
        lp += (e - lp) * 0.34f;
        hp += (lp - hp) * 0.03f;
        me[i] = e = lp - hp;
        echo_buf[w] = (int16_t)(sat(msn[i] + e * fb) * 32000.0f);      /* (sat stays within 1) */
        if (++w >= ECHO_N) w = 0;
    }
    echo_lp = r_flush(lp); echo_hp = r_flush(hp); echo_w = w; echo_d = d;
}
RAM_LOOP mix_space(uint32_t n)           /* the echo; a little of it goes on into the room */
{
    float a = mx.d3a, b, c;
    uint32_t i;
    echo_run(n);
    UN4 for (i = 0; i < n; i++) mrv[i] += me[i] * 0.25f;
    room_g += ((strain ? 0.0f : 1.0f) - room_g) * 0.02f;
    if (room_g > 0.01f) reverb(mrv, mw[0], mw[1], n, 0.86f);
    else for (i = 0; i < n; i++) mw[0][i] = mw[1][i] = 0.0f;
    b = 0.85f * mx.elev; c = 0.9f * mx.rlev * room_g;
    UN2 for (i = 0; i < n; i++) {
        float g = 1.0f - a * md[i];
        ms[i] = (ms[i] + mw[1][i] * c) * g;
        mo[i] += (me[i] * b + mw[0][i] * c) * g;
    }
    a = G_BASS * mx.d1a;
    UN2 for (i = 0; i < n; i++) mo[i] += vb[0][i] * (G_BASS - a * md[i]) + mk[i];
    if (rise > 0.0005f)
        for (i = 0; i < n; i++)
            mo[i] += mr[i];
}
RAM_LOOP mix_filters(uint32_t n)         /* both always run, so one that is turned in starts warm */
{
    svf_t f = {pf_hi.a, pf_hi.b};
    svfc_t c = {mx.hc.g, mx.hc.k, mx.hc.d};
    float lp, bp, hp, drv = mx.drv;
    uint32_t i;
    int use = mx.use_hp;
    for (i = 0; i < n; i++) {
        svf_run(&f, &c, mo[i], &lp, &bp, &hp);
        if (use)
            mo[i] = hp;
    }
    pf_hi.a = f.a; pf_hi.b = f.b;
    f.a = pf_lo.a; f.b = pf_lo.b;
    c.g = mx.lc.g; c.k = mx.lc.k; c.d = mx.lc.d;
    use = mx.use_lp;
    for (i = 0; i < n; i++) {
        svf_run(&f, &c, mo[i], &lp, &bp, &hp);
        if (use)
            mo[i] = lp;
    }
    pf_lo.a = f.a; pf_lo.b = f.b;
    if (drv > 1.01f) {
        float g = 0.75f + 0.25f / drv;
        for (i = 0; i < n; i++)
            mo[i] = sat(mo[i] * drv) * g;
    }
}
RAM_LOOP fx_phaser(uint32_t n, float to)      /* six all-passes in a ring */
{
    float s0 = ap[0], s1 = ap[1], s2 = ap[2], s3 = ap[3], s4 = ap[4], s5 = ap[5], a = mx.a_ph, fb = ap_fb, w = ph_wet, ko = ph_ko, kt = mx.kout;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float kd = mk[i] * ko, x = mo[i] - kd, y, z;     /* (TRIP's phaser: the kick goes by, untouched) */
        w += (to - w) * 0.004f;
        ko += (kt - ko) * 0.004f;
        y = x + fb * 0.62f * w;
        z = a * y + s0; s0 = y - a * z;
        y = a * z + s1; s1 = z - a * y;
        z = a * y + s2; s2 = y - a * z;
        y = a * z + s3; s3 = z - a * y;
        z = a * y + s4; s4 = y - a * z;
        y = a * z + s5; s5 = z - a * y;
        fb = sat(y);
        mo[i] = x + (0.62f * (x + y) - x) * r_min(1.0f, w * 1.5f) + kd;
    }
    ap[0] = s0; ap[1] = s1; ap[2] = s2; ap[3] = s3; ap[4] = s4; ap[5] = s5; ap_fb = fb; ph_wet = w; ph_ko = ko;
}
RAM_LOOP fx_comb(uint32_t n)             /* flanger and a comb tuned to the key, from one short line */
{
    float ph = fx_ph, ft = mx.on_fl ? 1.0f : 0.0f, ct = mx.on_cm ? 1.0f : 0.0f;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float x = mo[i], e;
        fl_wet += (ft - fl_wet) * 0.004f;
        cm_wet += (ct - cm_wet) * 0.004f;
        if (fl_wet > 0.001f || cm_wet > 0.001f) {
            float t = ph / 32.0f, d = mx.on_cm || cm_wet > fl_wet ? mx.cmb : 30.0f + 210.0f * r_abs(2.0f * (t - r_floor(t)) - 1.0f);
            uint32_t a = (uint32_t)d;
            float fr = d - (float)a;
            e = mb[(mb_w - a) & (MB_N - 1u)] * (1.0f - fr) + mb[(mb_w - a - 1u) & (MB_N - 1u)] * fr;
            comb_lp += (e - comb_lp) * 0.5f;
            mb[mb_w & (MB_N - 1u)] = sat(x * (cm_wet > fl_wet ? 0.35f : 0.8f) + comb_lp * (cm_wet > fl_wet ? 0.93f : 0.72f));
            mo[i] = x + e * fl_wet * 0.7f + (e * 0.8f - x * 0.6f) * cm_wet;
        } else {
            mb[mb_w & (MB_N - 1u)] = 0.0f;
        }
        mb_w++;
        ph += mx.isf;
        if (ph >= 128.0f)
            ph -= 128.0f;
    }
}
RAM_LOOP fx_ring(uint32_t n)
{
    float t = mx.on_rm ? 1.0f : 0.0f, inc = (150.0f + 500.0f * pad_rise) / SR, w = rm_wet, ph = rm_ph;
    uint32_t i;
    for (i = 0; i < n; i++) {
        w += (t - w) * 0.004f;
        ph += inc;
        if (ph >= 1.0f)
            ph -= 1.0f;
        mo[i] += (mo[i] * r_sin(ph) * 1.4f - mo[i]) * w;
    }
    rm_wet = w; rm_ph = ph;
}
RAM_LOOP fx_crush(uint32_t n)            /* fewer samples, fewer levels; and the decimator */
{
    uint32_t i, f = mx.f, crn = (uint32_t)(mx.on_cr ? 7.0f : 1.0f + 13.0f * mx.crs), den = 20u + (uint32_t)(30.0f * pad_rise), cn = cr_n, dn = de_n;
    float crs = mx.crs, crt = mx.on_cr ? 1.0f : r_min(1.0f, crs * 6.0f), dt = mx.on_de ? 1.0f : 0.0f, ch = cr_hold, cw = cr_wet, dh = de_hold, dw = de_wet;
    float q = mx.on_cr ? f >> FX_BITS & 1u ? 4.0f : 12.0f : 3.0f + 60.0f * (1.0f - crs) * (1.0f - crs);
    for (i = 0; i < n; i++) {
        float x = mo[i];
        if (++cn >= crn) {
            cn = 0;
            ch = (float)(int32_t)(clip1(x * 1.2f) * q + (x > 0.0f ? 0.5f : -0.5f)) / q;
        }
        cw += (crt - cw) * 0.01f;
        if (cw > 0.001f)
            x += (ch * 0.85f - x) * cw;
        if (++dn >= den) {
            dn = 0;
            dh = x;
        }
        dw += (dt - dw) * 0.01f;
        mo[i] = x + (dh - x) * dw;
    }
    cr_n = cn; cr_hold = ch; cr_wet = cw; de_n = dn; de_hold = dh; de_wet = dw;
}
RAM_LOOP mix_fx(uint32_t n)              /* the colouring effects, while any of them is on or fading */
{
    float to = mx.on_ph ? r_max(mx.phs, mx.f & (1u << FX_PH32 | 1u << FX_PHSL) ? 0.9f : 0.0f) : 0.0f;
    uint32_t i;
    if (to > 0.0f || ph_wet > 0.001f) fx_phaser(n, to);
    else ph_wet = 0.0f;
    if (mx.on_fl || mx.on_cm || fl_wet > 0.001f || cm_wet > 0.001f) fx_comb(n);
    else {
        fl_wet = cm_wet = 0.0f;
        for (i = 0; i < n; i++) mb[mb_w++ & (MB_N - 1u)] = 0.0f;
    }
    if (mx.on_rm || rm_wet > 0.001f) fx_ring(n);
    else rm_wet = 0.0f;
    fx_crush(n);
}
RAM_LOOP mix_tape(uint32_t n)            /* stutter and tape stop play from the last 0.7 s */
{
    uint32_t i, f = mx.f;
    for (i = 0; i < n; i++) {
        float x = mo[i], e;
        if (!st_was && !tp_spin)
            tape_ring[ring_w++ & (RING_N - 1u)] = (int16_t)(clip1(x * 0.6f) * 32000.0f);
        st_wet += ((st_was ? 1.0f : 0.0f) - st_wet) * 0.02f;
        if (st_wet > 0.001f) {
            float g = 1.0f;
            uint32_t l = st_len ? st_len : 1u;
            if (st_i < 64u) g = (float)st_i / 64.0f;
            else if (l - st_i < 64u) g = (float)(l - st_i) / 64.0f;
            e = (float)tape_ring[(f >> FX_REV & 1u ? st_from - 1u - st_i : st_from - l + st_i) & (RING_N - 1u)] * (1.0f / 19200.0f) * g;
            if (++st_i >= l)
                st_i = 0;
            x += (e - x) * st_wet;
        }
        tp_wet += ((tp_was ? 1.0f : 0.0f) - tp_wet) * 0.02f;
        if (tp_wet > 0.001f) {
            uint32_t back = (uint32_t)tp_pos;
            if (tp_spin) {                             /* backwards, twice as fast, and it runs down */
                tp_to *= 1.0f - 1.0f / (0.32f * SR);
                tp_rate += (tp_to - tp_rate) * 0.0009f;
                tp_pos = r_min(tp_pos + tp_rate, (float)(RING_N - 4u));
            } else {
                tp_rate = r_max(0.0f, tp_rate - 1.0f / (0.65f * SR));
                tp_pos = r_min(tp_pos + (1.0f - tp_rate), (float)(RING_N - 4u));
            }
            e = (float)tape_ring[(ring_w - 1u - back) & (RING_N - 1u)] * (1.0f / 19200.0f) * r_min(1.0f, tp_rate * 4.0f);
            x += (e - x) * tp_wet;
        }
        mo[i] = x;
    }
}
RAM_LOOP mix_keep(uint32_t n)            /* no tape effect: the last 0.7 s are only kept */
{
    uint32_t i, w = ring_w;
    for (i = 0; i < n; i++)
        tape_ring[w++ & (RING_N - 1u)] = (int16_t)(clip1(mo[i] * 0.6f) * 32000.0f);
    ring_w = w;
}
static svf_t guard_s;
enum { OUT_AUTO, OUT_SPK, OUT_LINE };
static uint32_t out_mode(void) { return (uint32_t)(set.rsv[2] >> 1) % 3u; }      /* (bit 0: the pictures of 5.2 have been set) */
#ifdef __EMSCRIPTEN__
#define JACK_ 1                          /* the browser: whatever the computer has, no speaker of the FM-1's */
#else
#define JACK_ plat_headphones()
#endif
static int out_spk(void) { return out_mode() == OUT_SPK || (out_mode() == OUT_AUTO && JACK_ == 0); }      /* (nobody knows: as into a mixer) */
RAM_LOOP mix_out(int32_t *lr, uint32_t n)
{
    float ph = fx_ph, isf = mx.isf, gp = mx.g_ph, gt = gt_g, l = lim, mg = master_g, gain = mx.gain, gd = mx.gd;
    svf_t gs = guard_s; const svfc_t gc = mx.gc;
    uint32_t i, sn = scope_n;
    for (i = 0; i < n; i++) {
        float x, e, to = 1.0f;
        ph += isf;
        if (ph >= 128.0f)
            ph -= 128.0f;
        if (gp > 0.0f) {                             /* the gate chops last, so it cuts the echoes too */
            float t = ph / gp;
            if (t - r_floor(t) >= 0.5f)
                to = 0.0f;
        }
        gt += (to - gt) * 0.015f;
        x = mo[i] * gt;
        /* a limiter, then a soft ceiling */
        e = r_abs(x) * l;
        if (e > 0.95f)
            l += (0.95f / r_abs(x) - l) * 0.25f;
        else
            l += (1.0f - l) * 0.0003f;
        x = clip1(sat(x * l * 1.05f) * 1.08f);
        if ((++sn & 7u) == 0)
            scope[(sn >> 3) & 127u] = (int8_t)(x * 120.0f);
        mg += (gain - mg) * 0.004f;
        e = ms[i] * gt * l * mx.wide;
        if (gd > 0.0f) { float lo, ba, hi; svf_run(&gs, &gc, x, &lo, &ba, &hi); x += (hi - x) * gd; }
        lr[2 * i] = (int32_t)(clip1((x + e) * mg) * 8200000.0f);
        lr[2 * i + 1] = (int32_t)(clip1((x - e) * mg) * 8200000.0f);
    }
    fx_ph = ph; gt_g = gt; lim = l; master_g = mg; scope_n = sn; guard_s = gs;
}
/* an effect that is off fades for ever smaller; below this it is as good as nought: the first step of the next fade in
 * rounds to the same number either way */
static int still(float *wet, int on)
{
    if (!on && *wet < 1e-20f)
        *wet = 0.0f;
    return on || *wet != 0.0f;
}

static float wide_to(uint32_t f) { return mx.use_hp || mx.use_lp || (gs.on == GS_COIL || gs.on == GS_DIVE || gs.on == GS_HALF || gs.on == GS_CHOKE || (f & ~(1u << FX_ECHO | 1u << FX_KROLL | 1u << FX_SROLL | 1u << FX_SIREN))) ? 0.0f : 1.0f; }
static void render_sub(int32_t *lr, uint32_t n, float gain)
{
    uint32_t i, k, f = fx_now(), dl;
    static const float ET[5] = {1.0f, 2.0f, 3.0f, 2.6667f, 4.0f};      /* 1/16, 1/8, 3/16, 1/4 triplet, 1/4 */
    float build, lot, hit_, pump, flt, phs, sf = step_frames();
    float stl;
    int coil = gs.on == GS_COIL, stut;
    {                                                  /* silence costs nothing: once all has rung out, none of this runs */
        static uint32_t quiet;
        int busy = vox_want || playing || arp_keys || kk.amp > 0.0005f || kk.rum > 0.0005f || hh.amp > 0.0005f || cl.amp > 0.0005f || cl.ta > 0.0005f || f || si_amp > 0.0005f || rise > 0.0005f || os.ba > 0.0005f || os.za > 0.0005f || os.fa > 0.0005f || vox_on();
        for (k = 0; k < 5u; k++) busy |= vc[k].amp > 0.0005f;
        quiet = busy ? 0u : quiet < 1000000u ? quiet + n : quiet;
        if (quiet > 4u * (uint32_t)SR) {
            for (i = 0; i < n; i++) lr[2 * i] = lr[2 * i + 1] = 0;
            for (i = 0; i < 128u; i++) scope[i] = 0;
            return;
        }
    }
    step_fr = sf; beat_ = fx_ph;
    if (gs.on) { gs.steps += (float)n / sf; gs.u = fm_minf(1.0f, gs.steps / (gs_bars ? 16.0f * (float)gs_bars : 32.0f)); }
    hands_go();
    phrase_mod();
    modulate(n, f);
    sink();
    for (k = 0; k < 5u; k++) {
        static const uint8_t TR[5] = {T_BASS, T_PERC, T_ACID, T_STAB, T_DRONE};
        uint32_t t = TR[k];
        if (vc[k].amp > 0.0005f) {                     /* TONE and DIRT under a tone that sounds */
            live_t[k] += (knob_at(t, 0) - live_t[k]) * 0.06f;
            live_d[k] += (knob_at(t, 2) - live_d[k]) * 0.06f;
        }
    }
    for (k = 0; k < NT; k++) { float to = veil_to[k]; veil_was[k] = veil[k]; veil[k] += (to - veil[k]) * 0.01f; if (to == 0.0f && veil[k] < 0.002f) veil[k] = 0.0f; if (syn_row(k) >= 0) vc[syn_row(k)].mod -= 2.4f * veil[k]; }
    mx.f = f;
    {   /* THE LAST STEP, by MASTER g (0..1, the pot squared). Up to 5.1 it went to the very ceiling of the converter (0 dBFS at -9 dB on average): the little amplifier behind it
         * cannot, and with MASTER at its end it was only noise. Now the last part of the way grows less and less: at the end 3 dB under the ceiling into headphones and
         * mixers, 6 dB into the speaker; at half, where it always sounded well, it is as it was (0.6 and 1.2 dB). And the speaker is spared the lowest octave, the more the
         * louder it is: it cannot sound it, it only rattles on it. The jack's switch says which (menu OUTPUT) */
        float g = gain * (1.0f / 8200000.0f); int spk = out_spk();
        mx.gd += ((spk ? 1.0f : 0.0f) - mx.gd) * 0.03f; if (mx.gd < 0.001f) mx.gd = 0.0f;
        mx.gain = g * (1.0f - (0.3f + 0.2f * mx.gd) * g);
        mx.gc = svf_set(45.0f + 125.0f * g, 0.3f);
    }
    mx.isf = 1.0f / sf;
    mx.elev = fp(FP_ECHO, MT_ECHO) * 2.0f;
    mx.rlev = fp(FP_REVERB, MT_REVERB) * 2.0f;
    if (trip_v > 0.0f) { mx.elev = fm_minf(2.0f, mx.elev + 0.6f * trip_v); mx.rlev = fm_minf(2.0f, mx.rlev + 0.35f * trip_v); }
    mx.wow = 24.0f + 100.0f * trip_v;
    mx.drv = 1.0f + 5.0f * fp(FP_DRIVE, MT_DRIVE) * fp(FP_DRIVE, MT_DRIVE);
    flt = fp(FP_FILTER, MT_FILTER);
    mx.phs = phs = fm_maxf(fp(FP_PHASER, MT_PHASER), 0.75f * (trip_v - 0.4f));
    mx.crs = fp(FP_CRUSH, MT_CRUSH);
    pump = (float)pj.fx[FP_PUMP] / 100.0f;
    mx.d1a = fm_minf(1.35f * pump, 0.96f);             /* how far the kick pushes the bass, the rest, the rooms */
    mx.d2a = fm_minf(0.80f * pump, 0.96f);
    mx.d3a = fm_minf(0.7f * pump, 0.9f);
    mx.fb = f >> FX_ECHO & 1u ? 0.80f : 0.30f + 0.14f * mx.elev + (mx.elev > 1.0f ? 0.24f * (mx.elev - 1.0f) : 0.0f);
    if (mx.fb < 0.78f) mx.fb = fm_minf(0.78f, mx.fb + 0.24f * trip_v);
    mx.all = f >> FX_ECHO & 1u ? 0.6f : 0.0f;
    if (gs.on == GS_SINK) { mx.all = fm_maxf(mx.all, 0.15f + 0.4f * gs.u); mx.fb = fm_maxf(mx.fb, 0.62f + 0.18f * gs.u); mx.elev = fm_maxf(mx.elev, 1.2f); mx.rlev = fm_minf(2.0f, mx.rlev + 1.5f * gs.u); }
    if (GS_QUIET) { mx.fb = 0.76f; mx.elev = fm_maxf(mx.elev, 1.1f); if (gs_g > 0.3f) mx.all = 0.6f; }
    dl = (uint32_t)(sf * ET[opt(FP_ETIME, 5)]);
    if (dl >= ECHO_N)
        dl = ECHO_N - 1u;
    mx.dl = dl;
    mx.on_ph = phs > 0.01f || (f & (1u << FX_PH32 | 1u << FX_PHSL));
    mx.on_fl = (int)(f >> FX_FLANG & 1u);
    mx.on_cm = (int)(f >> FX_COMB & 1u);
    mx.on_rm = (int)(f >> FX_RING & 1u);
    mx.on_de = (int)(f >> FX_DECI & 1u);
    mx.on_cr = (f & (1u << FX_CRUSH | 1u << FX_BITS)) != 0u;
    mx.a_ph = 0.0f;
    if (mx.on_ph) {                                       /* the phaser's sweep: a 1/32, half a bar, or two bars on the knob */
        float u = frac(fx_ph / (f >> FX_PH32 & 1u ? 0.5f : f >> FX_PHSL & 1u ? 8.0f : 32.0f));
        float hz = 180.0f * fm_exp2f(4.6f * (1.0f - fm_fabsf(2.0f * u - 1.0f))), g = fm_tanf(3.14159265f * fm_minf(hz, 9000.0f) / SR);
        mx.a_ph = (g - 1.0f) / (g + 1.0f);
    }
    mx.cmb = fm_clampf(SR / midi_hz(43.0f + (float)key_semis()), 8.0f, 1000.0f);
    mx.g_ph = f >> FX_GT8 & 1u ? 2.0f : f >> FX_GT16 & 1u ? 1.0f : f >> FX_GT32 & 1u ? 0.5f : gs.on == GS_CHOKE ? gs.u < 0.35f ? 2.0f : gs.u < 0.75f ? 1.0f : 0.5f : 0.0f;
    stut = (f & FX_STUTS) || coil;
    stl = f >> FX_ST8 & 1u ? 2.0f : f >> FX_ST32 & 1u ? 0.5f : f >> FX_STTR & 1u ? 0.6667f : f >> FX_REV & 1u ? 4.0f : f & FX_STUTS || !coil ? 1.0f : gs.u < 0.3f ? 4.0f : gs.u < 0.55f ? 2.0f : gs.u < 0.75f ? 1.0f : gs.u < 0.9f ? 0.5f : 0.25f;
    flt_lo += ((flt < 0.48f ? 60.0f * fm_exp2f(flt / 0.48f * 8.0f) : 16000.0f) - flt_lo) * 0.2f;
    flt_hi += ((flt > 0.52f ? 20.0f * fm_exp2f((flt - 0.52f) / 0.48f * 7.0f) : 20.0f) - flt_hi) * 0.2f;
    for (k = 0; k < 5u; k++) {
        static const float GV[5] = {0.92f, 0.52f, 0.60f, 0.58f, 0.36f};
        const syn_t *p = vc[k].p;
        if (strain > 1u && (k == 1u || k == 4u)) vc[k].ad = fm_minf(vc[k].ad, 0.997f);
        (void)syn_run(&vc[k], vb[k], n);
        mx.se[k] = p ? (p->echo + trip_v * (k == 2u || k == 3u ? 0.38f : k ? 0.14f : 0.0f)) * GV[k] : 0.0f;
        mx.sr[k] = p ? p->rev * GV[k] : 0.0f;
        mx.sc[k] = p ? p->cho : 0.0f;
    }
    build = drop_st != DR_OFF ? fm_minf((float)drop_steps / 64.0f, 1.0f) : 0.0f;
    if (drop_st == DR_LAND && step_no >= 12u)
        rise += (0.0f - rise) * 0.05f;
    else
        rise += ((drop_st != DR_OFF ? 0.05f + 0.16f * build : 0.0f) - rise) * 0.02f;
    lot = f >> FX_LOW & 1u ? 260.0f : 16000.0f;
    hit_ = f >> FX_HIGH & 1u ? 1400.0f : drop_st != DR_OFF ? 90.0f + 700.0f * build : 20.0f;
    lo_hz *= fm_powf(lot / lo_hz, lot < lo_hz ? 0.006f : 0.05f);
    hi_hz *= fm_powf(hit_ / hi_hz, hit_ > hi_hz ? 0.008f : 0.12f);
    mx.lc = svf_set(lo_hz < flt_lo ? lo_hz : flt_lo, 0.45f);
    mx.hc = svf_set(hi_hz > flt_hi ? hi_hz : flt_hi, 0.25f);
    if (stut && !st_was) {                   /* the last moment, again and again (or backwards) */
        st_from = ring_w;
        st_i = 0;
    }
    if (stut) {
        st_len = (uint32_t)(sf * stl);
        if (st_len > RING_N - 64u) st_len = RING_N - 64u;
        if (st_i >= st_len) st_i = 0;
    }
    st_was = (uint8_t)stut;
    if ((f & (1u << FX_TAPE | 1u << FX_TAPE2)) && !tp_was) {
        tp_pos = 0.0f;
        tp_spin = (uint8_t)(f >> FX_TAPE2 & 1u);
        tp_rate = tp_spin ? 0.0f : 1.0f;
        tp_to = 2.2f;
    }
    tp_was = (uint8_t)((f & (1u << FX_TAPE | 1u << FX_TAPE2)) != 0u);
    if (!tp_was && tp_wet < 0.002f) tp_spin = 0;
    mx.use_hp = hi_hz > 24.0f || flt_hi > 24.0f;
    mx.use_lp = lo_hz < 15000.0f || flt_lo < 15000.0f;
    mx.kout = trip_v > 0.4f && !mx.use_hp && !mx.use_lp && !(f & (1u << FX_PH32 | 1u << FX_PHSL)) && fp(FP_PHASER, MT_PHASER) < phs ? 1.0f : 0.0f;
    mx.wide += (wide_to(f) - mx.wide) * 0.02f;
    mx.si_tgt = f >> FX_SIREN & 1u ? 0.22f : 0.0f;
    PLAT_FAR(mix_drums)(n);
    for (k = 0; k < NT; k++) if (veil[k] > 0.0f || veil_was[k] > 0.0f) { float a = 1.0f - 0.8f * veil_was[k], b = 1.0f - 0.8f * veil[k]; PLAT_FAR(chop_it)(TBUF[k], a, (b - a) / (float)n, n); }
    for (k = 0; k < NT; k++) {
        const int8_t *q = eq_[k];
        int flat = !(q[0] | q[1] | q[2] | q[3] | ap_eq[k][0] | ap_eq[k][1] | ap_eq[k][2]);
        float to[3], z = eq_gain(q[3]);
        if (flat && eqs[k].on == 0.0f) continue;
        if (eqs[k].on == 0.0f) { eqs[k].l1 = eqs[k].l2 = eqs[k].h1 = eqs[k].h2 = 0.0f; eqs[k].g[0] = eqs[k].g[1] = eqs[k].g[2] = 1.0f; }
        for (i = 0; i < 3u; i++) to[i] = z * eq_gain(clampi(q[i] + ap_eq[k][i], -50, 50));
        eqs[k].on = flat && fm_fabsf(eqs[k].g[0] - 1.0f) + fm_fabsf(eqs[k].g[1] - 1.0f) + fm_fabsf(eqs[k].g[2] - 1.0f) < 0.002f ? 0.0f : 1.0f;
        PLAT_FAR(eq_run)(TBUF[k], n, &eqs[k].l1, to);
    }
    ins_all(n);
    mut_all(n);
    for (k = 0; k < NT; k++) {                         /* whatever the knobs, the mutation and the effect have made of it: within bounds (dsp.h) */
        int r = syn_row(k);
        if (r >= 0 ? vc[r].amp < 0.0005f && in_[k].kind == IN_OFF : k == T_KICK ? kk.amp < 0.0005f && kk.rum < 0.0005f : k == T_HAT ? hh.amp < 0.0005f : cl.amp < 0.0005f && cl.ta < 0.0005f) continue;
        leash(k, melt_len[k] && melt_new[k] ? melt[k].snd : cur.t[k].snd, TBUF[k], n, eq_gain(eq_[k][3]), eq_gain(eq_[k][2]));
    }
    { const float *b = TBUF[tw_t & 7u]; float g = 150.0f * TG[tw_t & 7u]; for (i = 0; i < n; i += 8u) tw_[tw_w++] = (int8_t)fm_clampf(b[i] * g, -127.0f, 127.0f); }
    PLAT_FAR(mix_duck)(n);
    PLAT_FAR(mix_sum)(n);
    os_early(n);
    if (vx_loud > 0.003f) {                             /* while it speaks the music makes room, only where the words lie (300 to 3500 Hz) and only as long as a word lasts; kick and bass stay. Up to 1.11 all of it was
                                                        * turned down to a sixth, and the set fell into a hole */
        static svf_t s1, s2, s3; static float dk; const svfc_t c = bw_(1050.0f, 1.55f * 1050.0f); float to = 0.86f * vx_loud, d = (to - dk) / (float)n, lo, bp, hi;
        for (i = 0; i < n; i++) { dk += d; svf_run(&s1, &c, mo[i], &lo, &bp, &hi); mo[i] = (mo[i] - dk * 1.55f * bp) * (1.0f - 0.22f * dk); svf_run(&s2, &c, ms[i], &lo, &bp, &hi); ms[i] -= dk * 1.55f * bp; svf_run(&s3, &c, msn[i], &lo, &bp, &hi); msn[i] -= dk * 1.55f * bp; }
        dk = to;
        if (!vox_on()) vx_loud *= 0.97f;
    } else vx_loud = 0.0f;
    vox_run(mo, msn, n);
    if (kick_room > 0.004f) PLAT_FAR(ins_send)(T_KICK, n, 0.0f, 1.1f * kick_room);
    for (k = 0; k < NT; k++)
        if (in_[k].kind >= IN_ECHO) PLAT_FAR(ins_send)(k, n, in_[k].kind == IN_ECHO ? 0.55f * TG[k] * in_[k].wet : 0.0f, in_[k].kind == IN_ROOM ? 0.55f * TG[k] * in_[k].wet : 0.0f);
    if (still(&si_amp, mx.si_tgt > 0.0f))
        PLAT_FAR(mix_siren)(n);
    gs_dry(n);
    PLAT_FAR(mix_space)(n);
    PLAT_FAR(mix_filters)(n);
    k = (uint32_t)still(&ph_wet, mx.on_ph);
    k |= (uint32_t)still(&fl_wet, mx.on_fl);
    k |= (uint32_t)still(&cm_wet, mx.on_cm);
    k |= (uint32_t)still(&rm_wet, mx.on_rm);
    k |= (uint32_t)still(&de_wet, mx.on_de);
    k |= (uint32_t)still(&cr_wet, mx.on_cr || mx.crs > 0.0f);
    if (k) {
        PLAT_FAR(mix_fx)(n);
    } else {                                           /* off: only what they would start from is kept */
        uint32_t den = 20u + (uint32_t)(30.0f * pad_rise);
        float x = mo[n - 1u];
        cr_n = 0;
        cr_hold = (float)(int32_t)(clip1(x * 1.2f) * 63.0f + (x > 0.0f ? 0.5f : -0.5f)) / 63.0f;
        for (i = de_n + 1u >= den ? 0u : den - 1u - de_n, de_n += n; i < n; i += den) {
            de_hold = mo[i];
            de_n = n - 1u - i;
        }
    }
    k = (uint32_t)still(&st_wet, st_was);
    k |= (uint32_t)still(&tp_wet, tp_was);
    if (k)
        PLAT_FAR(mix_tape)(n);
    else
        PLAT_FAR(mix_keep)(n);
    gs_post(n, sf);
    os_late(n);
    PLAT_FAR(mix_out)(lr, n);
}

/* ---------------------------------------------------------------- MIDI --- */
/* a clock from outside (menu CLOCK: AUTO) leads: three of its ticks are a half step. Notes in play the chosen track. */
static uint32_t ck_quiet = 0xFFFFFFu, ck_n, ck_due, ck_span, ck_cnt, ck_pos;
static uint8_t ck_go, ck_on;             /* PLAY may start now (else it waits for the clock's next beat); go on from where it stopped */
static volatile uint8_t midi_trk = T_STAB;
/* REC: the notes of a keyboard outside go to the main loop, which writes them down and lets them sound as those of the panel */
static volatile uint8_t midi_rec, mq_w;
static uint8_t mq_r;
static volatile int8_t mq[16];
static volatile uint8_t mq_sl[16];       /* the last key was still down: it slides */
static uint32_t midi_dn[4];
static float co_left;
static int ck_leads(void) { return set.clock == 0 && ck_quiet < 22050u; }
static int32_t note_deg(int32_t n)       /* a MIDI note as a degree over G2 + the key: the nearest one below */
{
    int32_t d = -14;
    n -= 55 + key_semis();
    while (d < 28 && deg_semis(d + 1) <= n)
        d++;
    return d;
}
static void pitch_wheel(float to)              /* the pitch wheel, on the track the keyboard plays */
{
    int32_t i, r = syn_row(midi_trk);
    for (i = 0; i < 5; i++) bend_wheel[i] = i == r && melodic(midi_trk) ? to : 0.0f;
}
static void midi_in(uint32_t n)
{
    uint32_t pkt;
    int port;
    if (ck_quiet < 0xFFFFFFu)
        ck_quiet += n;
    ck_span += n;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if (st == 0xF8u && set.clock == 0) {
            if (ck_quiet > 22050u)
                ck_n = ck_cnt = ck_span = 0;
            ck_quiet = 0;
            if (want_play && !playing && ck_n % 24u == 0)
                ck_go = 1;                             /* the beat PLAY was waiting for */
            if (ck_n++ % 3u == 0)
                ck_due = (playing || ck_go) && ck_due < 4u ? ck_due + 1u : 0u;      /* nothing piles up while it stands */
            if (++ck_cnt >= 24u) {                     /* a beat's worth: the tempo, for the echo and the screen */
                float bpm = 60.0f * SR / (float)(ck_span ? ck_span : 1u);
                if (bpm > 100.0f && bpm < 230.0f)
                    pj.bpm = (uint8_t)(bpm + 0.5f), bpm_now = bpm;
                ck_cnt = ck_span = 0;
            }
        } else if (st == 0xFAu && set.clock == 0) {
            want_play = 1;
            playing = 0;                               /* from the top */
            ck_n = ck_due = ck_cnt = ck_span = 0;
            ck_quiet = 0;
            ck_go = 1;
            ck_on = 0;
        } else if (st == 0xFBu && set.clock == 0) {    /* CONTINUE: on from where it stopped */
            if (!playing) {
                want_play = ck_go = ck_on = 1;
                ck_n = ck_pos;
                ck_due = 0;
                ck_quiet = 0;
            }
        } else if (st == 0xFCu && set.clock == 0) {
            if (playing) ck_pos = ck_n;
            want_play = 0;
        } else if ((st & 0xF0u) == 0x90u && d2) {
            if (midi_rec) {
                mq[mq_w & 15u] = (int8_t)note_deg((int32_t)d1);
                mq_sl[mq_w & 15u] = (uint8_t)((midi_dn[0] | midi_dn[1] | midi_dn[2] | midi_dn[3]) != 0);
                mq_w++;
            } else trk_hit(midi_trk, d2 > 90u ? 2u : 1u, note_deg((int32_t)d1));
            midi_dn[d1 >> 5] |= 1u << (d1 & 31u);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            midi_dn[d1 >> 5] &= ~(1u << (d1 & 31u));
        } else if ((st & 0xF0u) == 0xB0u && d1 >= 120u) {      /* all sound off, all notes off */
            midi_dn[0] = midi_dn[1] = midi_dn[2] = midi_dn[3] = 0;
            pitch_wheel(0.0f);
        } else if ((st & 0xF0u) == 0xE0u) {
            pitch_wheel(((float)(d2 << 7 | d1) - 8192.0f) / 4096.0f);
        }
    }
}

/* A block that takes longer than it lasts is a gap in the sound, and if every one does, the main loop never runs and the
 * watchdog starts the FM-1 again. So the time is watched: three blocks in a row over 92 % of theirs and something is let
 * go (strain, dsp.h); three seconds under 66 % and it comes back. Not on the host, whose clock is another's. */
static void spare_time(uint32_t took, uint32_t n)
{
    static uint32_t hot, cool;
    uint32_t whole = n * 544u;                         /* of the 24 MHz clock */
    if (took * 100u > whole * 92u) {
        cool = 0;
        if (++hot >= 3u) { hot = 0; if (strain < 2u) strain++; }
    } else {
        hot = 0;
        if (took * 100u >= whole * 66u) cool = 0;
        else if ((cool += n) > 3u * 44100u) { cool = 0; if (strain) strain--; }
    }
}
static void render_(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
#ifdef PLAT_HOST
    (void)spare_time;
    render_(lr, n, master_q12);
#else
    uint32_t t = plat_ticks24();
    render_(lr, n, master_q12);
    spare_time(plat_ticks24() - t, n);
#endif
}
static void render_(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t done = 0;
    float gain = (float)master_q12 / 4096.0f * 8200000.0f;
    midi_in(n);
    step_fr = step_frames();
    if (want_play && !playing && !ck_leads())
        ck_go = 1;
    if (want_play != playing && (!want_play || ck_go)) {
        uint32_t t;
        playing = want_play;
        ck_go = 0;
        if (playing && ck_on) {
            ck_on = 0;
        } else if (playing) {
            step_no = bar_no = bar_live = 0;
            half = 0;
            drop_st = DR_OFF;
            fx_on &= ~(1u << FX_DROP);
            arp_clk = 0;
            tick_left = 0.0f;
            co_left = 0.0f;
            for (t = 0; t < NT; t++)
                tpos[t] = tlap[t] = 0;
            say_bar[0] = say_bar[1] = 0xFFFFFFFFu;
            half_end = 0; bare_at = 0xFFFFFFFFu;
            mem_clear();
        } else {
            vox_cut = (uint8_t)vox_on(); half_want = bare_want = 0; land_m = 0;
            pitch_wheel(0.0f);
            drop_st = DR_OFF;
            for (t = 0; t < 5u; t++)
                vc[t].ad = fm_minf(vc[t].ad, 0.9996f);
            for (t = 0; t < NT; t++)
                def_n[t] = 0.0f;
        }
        if (set.clkout)
            plat_midi_send(0x0Fu | (playing ? 0xFAu : 0xFCu) << 8, TO_USB);
    }
    bpm_now += ((float)pj.bpm - bpm_now) * 0.006f;     /* a new tempo in about a second */
    /* the drop key: held, it builds; let go, it lands on the next bar */
    if (playing && (fx_on >> FX_DROP & 1u)) {
        if (drop_st == DR_OFF)
            drop_steps = 0;
        drop_st = DR_BUILD;
    } else if (drop_st == DR_BUILD) {
        drop_st = DR_LAND;
    }
    gs_begin();
    if (os_req) { uint32_t q_ = os_req, i_; os_req = 0; for (i_ = 0; i_ < 4u; i_++) if (q_ >> i_ & 1u) os_hit(i_, 1.0f); }
    while (lq_r != lq_w) {
        uint32_t h = lq[lq_r % LQ];
        lq_r++;
        {
            uint32_t t = h & 0xFFu, hand = t == arp_trk && arp_keys && by_hand();
            int32_t d = (int32_t)(h >> 8 & 0xFFu) - 64;
            if (!playing && !arp_runs() && t == arp_trk) { sung_at = (uint8_t)((sung_at + 2u) & 30u); sung_v[(sung_at + 2u) & 30u] = 0; }      /* no time passes: one note after another */
            if (!playing && !arp_clk && arp_runs()) sung_at = 0;
            if (hand) { hand_since = 0; hand_heard(d); }
            trk_hit(t, (h >> 16 & 1u ? 6u : 2u) | (hand ? BY_HAND : 0u), d);
            if (hand && playing && !half) mem_v[0][mem_at()] |= EARLY;
        }
    }
    while (done < n) {
        uint32_t m = n - done > SUB ? SUB : n - done, own_clock = 0;
        if (playing && ck_leads()) {                   /* somebody else's clock */
            while (ck_due) {
                ck_due--;
                step_tick();
            }
            tick_left = step_frames() * 0.5f;          /* (if it stops, ours goes on from here) */
        } else if (playing || arp_runs()) {
            if (tick_left < 1.0f) {
                float hs = step_frames() * 0.5f, sw = (float)cur.swing / 100.0f;
                if (playing) {
                    tick_left += hs * (step_no & 1u ? 1.0f - sw : 1.0f + sw);
                    step_tick();
                } else {
                    tick_left += hs;
                    sung_at = (uint8_t)(arp_clk & 31u);
                    if (arp_clk || hand_since > 1000u) sung_v[sung_at] = 0;      /* (the first strike is the finger's) */
                    arp_tick();
                    arp_clk++;
                }
            }
            if ((float)m > tick_left)
                m = tick_left < 1.0f ? 1u : (uint32_t)tick_left;
            own_clock = 1;
        } else {
            tick_left = 0.0f;
            arp_clk = 0;
        }
        if (playing) {
            uint32_t t;
            again_tick();
            for (t = 0; t < NT; t++) if (rt[t].n && (float)m > rt[t].left) m = rt[t].left < 1.0f ? 1u : (uint32_t)rt[t].left;
            for (t = 0; t < NT; t++) if (rt[t].n) rt[t].left -= (float)m;
        }
        if (own_clock) tick_left -= (float)m;
        if (hand_since < 0x1000000u) hand_since += m;
        if (playing && set.clkout && !ck_leads()) {    /* our clock out: 24 to the beat, straight */
            if (co_left < 1.0f) {
                co_left += step_frames() / 6.0f;
                plat_midi_send(0x0Fu | 0xF8u << 8, TO_USB);
            }
            co_left -= (float)m;
        }
        { uint32_t t; for (t = 0; t < NT; t++) if (def_n[t] > 0.0f && (def_n[t] -= (float)m) <= 0.0f) trk_hit(t, def_v[t], def_d[t]); }
        render_sub(lr + 2 * done, m, gain);
        done += m;
    }
}

void app_panic(void)
{
    uint32_t i;
    want_play = playing = 0;
    fx_on = 0;
    drop_st = DR_OFF;
    kk.amp = hh.amp = cl.amp = cl.ta = 0.0f;
    for (i = 0; i < 5u; i++)
        vc[i].amp = 0.0f;
}
