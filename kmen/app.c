/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN: the controls and the screen. The idea: press PLAY and tekno runs; nothing on the panel can break it.
 *
 *   LIVE    white 1-8 a track on / off, white 9-16 its patterns, black keys: effects while held, the last one the drop
 *   STEPS   (SEQ) white 1-16 the track's steps, black 1-8 the track, then CLEAR, FILL, DICE
 *   ARP, MELODY, KEYS  (ARP) the white keys a scale: played, or arpeggiated in time; black 1-4 the part, 5-11 the harmony
 *   CARD    (ALGORITHM turned, from anywhere) one track at a time: PRESETS its sound, the four knobs shape it, the white keys
 *           play it, black 1-8 its ready patterns, then CLEAR, FILL, DICE; SEQ its steps, REC writes, HOME back
 *   FX      tapped: the effects' knobs, then their pads; held: the pads at once, over any page
 *   SAVE    sixteen slots on the white keys: an empty one saves, a full one loads, held it saves over
 *   REC     what the keys play is written down, in key and in time
 *   MENU    (SEL + HOME) the look and the habits */
#include "dsp.h"
#include "engine.h"
#include "melody.h"
#include "groove.h"
#include "evolve.h"
#include "letters.h"
#define FONT_XS KF_XS                      /* KMEN's own lettering; the platform keeps its fonts for its own pages */
#define FONT_B KF_B
#define FONT_L KF_L
#include "fast.h"
#include "viz.h"

#define MAGIC1 0x4B4D4E31u               /* "KMN1": version one's project, still read */
#define MAGIC 0x4B4D4E33u
#define SMAGIC 0x4B4D5333u
enum { M_LIVE, M_STEPS, M_MELODY, M_MENU, M_FXK, M_FXP, M_SLOTS, M_CARD, M_LOOP, M_TFX, M_HAND };      /* M_TFX: a track's own effects. M_HAND is never ui.mode: it is M_MELODY with ui.hand, the keys played by hand and not arpeggiated */
static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
static const char *const TNAME[NT] = {"KICK", "BASS", "HAT", "CLAP", "PERC", "ACID", "STAB", "DRONE"};
static const char *const TSHORT[NT] = {"KICK", "BASS", "HAT", "CLAP", "PERC", "ACID", "STAB", "DRON"};
static const char *const FXNAME[NFX] = {"KICK ROLL", "SNARE ROLL", "STUTTER", "LOW PASS", "HIGH PASS", "ECHO", "CRUSH",
                                        "TAPE STOP", "SIREN", "KICK KILL", "DROP", "STUTTER 1/8", "STUTTER 1/16", "STUTTER 1/32", "STUTTER TRIPLET",
                                        "GATE 1/8", "GATE 1/16", "GATE 1/32", "PHASER 1/32", "PHASER SLOW", "FLANGER", "COMB", "BITCRUSH",
                                        "DECIMATE", "RING MOD", "REVERSE", "SPINBACK"};
static const char *const PADTX[NFX][2] = {{"KICK", "ROLL"}, {"SNR", "ROLL"}, {"STUT", ""}, {"LOW", "PASS"}, {"HIGH", "PASS"}, {"ECHO", "OUT"}, {"CRSH", ""},
    {"TAPE", "STOP"}, {"SIREN", ""}, {"KICK", "KILL"}, {"DROP", ""}, {"STUT", "1/8"}, {"STUT", "1/16"}, {"STUT", "1/32"}, {"STUT", "1/16T"}, {"GATE", "1/8"},
    {"GATE", "1/16"}, {"GATE", "1/32"}, {"PHAS", "1/32"}, {"PHAS", "SLOW"}, {"FLNG", ""}, {"COMB", ""}, {"BITS", ""}, {"LOFI", ""}, {"RING", ""}, {"BACK", "WARD"},
    {"TAPE", "STOP"}};
static const uint8_t MTRK[4] = {T_BASS, T_ACID, T_STAB, T_DRONE};
static const char *const ROMAN[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
#define HOLD_MS 420u
#define MENU_MS 800u                     /* HOME held: long, so that nobody gets into the settings by mistake */

static struct {
    uint32_t keys, dead, btn, latch, down_t[NB], last_ms, msg_until, touched;
    uint32_t aud;                        /* the keys trying a sound on its page */
    uint32_t mel_keys;                   /* MELODY: the degrees held; .. latched with SEL */
    uint8_t mode, rec, sel, dirty, set_dirty, cursor, sel_used, fx_used, held_used, held_step, fill_n, full, mel_hold, menu, menu_top, fxrow, slot_key, slot_done;
    uint32_t slot_t;                     /* SLOTS: when the key went down */
    uint32_t dirty_t;                    /* the last change: the work keeps itself */
    uint8_t seq_used, drop_dn;           /* SEQ held: its table has been used, so letting go changes no page; the DROP key went down as DROP and is still down */
    uint16_t st_dn, st_used;             /* STEPS: the steps under the fingers; those that must not go out when let go */
    uint16_t acted;                      /* buttons whose hold has done its work */
    uint32_t knob_t;                     /* a knob turned lately: its card is bright */
    uint32_t mute_t;                     /* nothing plays: when the key now heard went down (0: none); held on, its track falls silent */
    uint8_t mute_k;
    uint8_t hand;                        /* M_MELODY is 0 the arpeggio's page (ARP), 1 the hands' (KEYS) */
    uint8_t arp_was, hand_was;           /* .. what each of them plays: pj.arp_mode holds only the one that sounds */
    uint8_t lp_snd;                      /* LOOPS: the knobs are 0 the melody, 1 its sound (SEL tapped) */
    uint8_t mel_last;                    /* the key that sounds: one let go goes back to one still held */
    uint16_t learnt;                     /* the first steps already taken, a bit each: their hints on LIVE are gone (HINT in pages.h) */
    uint8_t back;                        /* the page SEQ or ARP was pressed on: pressed again, they go back there (LIVE or the sound) */
    int8_t octs;                         /* OCT is down for a scene: which way */
    uint8_t dice_used, last_m;           /* a die is held and has been told what: letting go throws nothing more; the last melody thrown + 1 */
    uint8_t pick;                        /* the sound's page: what was turned last, 0 the track (ALGORITHM), 1 its sound (PRESETS) */
    uint8_t gs_b, gs_was;                /* the second eight of the drops: 8; which ran as this key came down */
    uint8_t home_new;                    /* this press of HOME has already done something: letting go does nothing more */
    uint8_t gh_rec, shelf;               /* the ghost listens to the pads; the SAVE page holds 1 the lit track's own sounds, 0 the projects */
    uint8_t rec_wait, rec_used;          /* REC is down on a page with knobs: tapped, it does what it always did, on release; a knob turned meanwhile was taught a movement (hand.h) */
    int8_t oct_mix;                      /* OCT is held and SELECT has been turned: which way the other scene lies */
    uint8_t krow;                        /* which four of the kick's own SEL and its FX page show: 0 DRIVE.., 1 BEND.., 2 its bands, 3 HEAD.., 4 WOBBLE.. */
    uint8_t crow;                        /* the sound's own page: which of its rows the knobs hold (crow_n); OCT turns them */
    uint8_t srow, frow;                  /* any other track: with SEL 0 its bands, 1 BITE.., 2 WOBBLE..; on its FX page 0 its effect, 1 BITE.., 2 WOBBLE.., 3 its bands */
    uint8_t bank, hbank, gs_len, gs_run, gs_seen;      /* the pads: 0 the effects, 1 the DROPS (hbank: while FX is held over another page); how many bars a drop takes (0: as long as held); the one that runs by itself */
    uint32_t beat_t;                     /* when the lit track's key last breathed */
    uint32_t gs_land, gs_t;              /* .. the bar it lands on; since when one is held */
    uint32_t thr_t, thr_m; uint8_t thr_d;      /* a die has been thrown: when, for which tracks, which of the four (0 none, + 1) */
    uint8_t knob_i, help;                /* SEL held: 0 what the keys do here, 1 what every button does */
    float brz;                           /* the sound's page: how far its inhabitant still has to come, and from which side */
    uint32_t brz_t;                      /* .. and when the last one came */
    char msg[32];
} ui;

/* ---- undo: the last eight changes, each with what it touched (all the tracks, or the one), its scene, its tempo and what the
 * player held then. A change to one track gives back that track's notes only: what is on or off since stays so */
#define NUNDO 8
#define ALL8 0xFFu
typedef struct { scene_t s; uint8_t held[NT], mask, scene, bpm; } undo_t;
static undo_t undo_buf[NUNDO], redo_buf[NUNDO];
static uint32_t undo_w, undo_n, redo_n;
static uint8_t sc_held[NSCENE][NT];      /* what the player held in the scenes that do not play */
static project_t tmp_pj;                 /* a project on its way: out to its place, in from it, or changing places with `before`; never two of these at once */
static project_t before;                 /* the work as it was before a slot was loaded: SAVE held brings it back, and again */
static uint8_t before_ok, before_slot, before_held[NSCENE][NT], before_ins[NT];
static int8_t before_km[4];
static uint8_t km_own;                  /* the player has set the kick moving (or still): a new groove leaves it so */
static uint8_t lp_was_ok;                 /* the last change was to a loop (loops.h): SAVE held brings that back first */
static void mix_end(void);
static uint8_t dr_ok, page_new;           /* the last change was a drift (drift.h): SAVE held takes that back first */
static int drift_back(void);
static uint8_t cl_did;
static void undo_mark(uint32_t mask)
{
    uint32_t t, w = undo_w++ % NUNDO;
    if (mask == ALL8) mix_end();
    if (mask != ALL8) flow_take(mask);
    undo_buf[w].s = ev.base;
    for (t = 0; t < NT; t++) undo_buf[w].held[t] = ev.held[t];
    undo_buf[w].mask = (uint8_t)mask;
    undo_buf[w].scene = pj.scene;
    undo_buf[w].bpm = pj.bpm;
    if (undo_n < NUNDO)
        undo_n++;
    redo_n = 0;
    lp_was_ok = 0;
    dr_ok = 0;
    ui.dirty = 1;
}

static void cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void num(char *d, int32_t v)
{
    char t[8];
    int n = 0;
    while (*d) d++;
    if (v < 0) { *d++ = '-'; v = -v; }
    do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7);
    while (n) *d++ = t[--n];
    *d = 0;
}
void app_say(const char *a, const char *b)
{
    uint32_t i = 0;
    while (a && *a && i < 30u) ui.msg[i++] = *a++;
    if (b && *b && i && i < 30u) ui.msg[i++] = ' ';
    while (b && *b && i < 31u) ui.msg[i++] = *b++;
    ui.msg[i] = 0;
    ui.msg_until = plat_ms() + 1100u;
    if (ann_on())
        ann_say(ui.msg, 0, ANN_NOW);
}
static void say_num(const char *a, int32_t v) { char t[8] = ""; num(t, v); app_say(a, t); }

static uint32_t groove_new(scene_t *s, uint32_t style)      /* never the same kick or bass twice running: a new groove is heard as one. Gives back which tracks keep their loop */
{
    uint32_t k0 = cur.t[T_KICK].snd, b0 = cur.t[T_BASS].snd, n = 12, loops = 0;
    do gen_scene(s, style); while (--n && (s->t[T_KICK].snd == k0 || s->t[T_BASS].snd == b0));
    for (n = 0; n < NT; n++) if (melodic(n) && ev.base.t[n].pat >= LP0) { s->t[n] = ev.base.t[n]; loops |= 1u << n; }      /* a loop is the player's: the new groove comes under it */
    return loops;
}
static void groove(uint32_t style, int again)      /* a new groove; with SEL, a new part for the one track; again: held on, one undo for both */
{
    static scene_t s;
    uint32_t loops = 0, i;
    rs ^= plat_ms() * 2654435761u;
    if (!rs) rs = 1;
    if (!again) undo_mark(ui.btn >> B_SEL & 1u ? 1u << ui.sel : ALL8);
    s = ev.base;
    if (ui.btn >> B_SEL & 1u) {
        gen_trk(&s.t[ui.sel], ui.sel, style);
        s.t[ui.sel].on = 1;
        give_soon(&s, 1u << ui.sel);
        ev.base.t[ui.sel] = s.t[ui.sel];
        ev.held[ui.sel] = 0;
        app_say(TNAME[ui.sel], STYLE[style]);
        ui.sel_used = 1;
        return;
    }
    if (style != ev.base.style || !playing)
        pj.bpm = STYLE_BPM[style];
    loops = groove_new(&s, style);
    if (!km_own && set.evolve == EV_OFF) for (i = 0; i < 4u; i++) kmod[i] = 0;      /* (nothing moves unless asked) */
    else if (!km_own) {                  /* the kick's own life, a kind to each style */
        static const int8_t KM[2 * NST][4] = {{30, 0, 0, 0}, {0, 0, 25, 0}, {25, 0, 45, 0}, {20, 0, 0, 0}, {40, 45, 35, 0}, {0, -35, 40, 0}, {-40, 0, 60, 60}, {30, -25, 0, 0}};
        uint32_t k;
        for (k = 0; k < 4u; k++) kmod[k] = (int8_t)(KM[style & 7u][k] * (int32_t)(60u + rnd(60)) / 100);
    }
    ev_theme(&s);
    for (i = 0; i < NT; i++) if (loops >> i & 1u) ev.held[i] = 1;
    give_soon(&s, ALL_TRACKS);
    {
        char m[40] = "";                 /* what came: its kick and its bass */
        cat(m, snd_name_of(T_KICK, s.t[T_KICK].snd));
        cat(m, "+");
        cat(m, snd_name_of(T_BASS, s.t[T_BASS].snd));
        app_say(m, "");
    }
}

#include "hand.h"
static int scene_born(uint32_t to, int flows)      /* an empty scene is given something: a copy of what plays, or, when it is to flow in, a groove never heard before, in the same style */
{
    uint32_t i;
    if (pj.sc[to].used) return 0;
    pj.sc[to] = ev.base;
    for (i = 0; i < NT; i++) sc_held[to][i] = ev.held[i];
    if (flows && playing) {              /* (the old one waits in its scene) */
        static scene_t s;
        uint32_t loops;
        rs ^= plat_ms() * 2654435761u;
        if (!rs) rs = 1;
        s = ev.base;
        loops = groove_new(&s, ev.base.style);
        pj.sc[to] = s;
        for (i = 0; i < NT; i++) sc_held[to][i] = (uint8_t)(loops >> i & 1u);
    }
    return 1;
}
static void mix_turn(int32_t d, int32_t e)      /* OCT (d: which way the other scene lies) held, SELECT turned by e */
{
    uint32_t i;
    char m[4] = "A>B", v[8] = "";
    if (!playing) { app_say("PRESS PLAY FIRST", ""); return; }
    if (!mix_.on) {
        if (e < 0) return;
        if (ev.drop || drop_st != DR_OFF) return;
        pj.lp[0].rsv[0] = 0;                 /* (the chain ends) */
        if (flow) {                          /* it has begun to flow already (OCT held): the hand takes over */
            pj.sc[pj.scene] = ev.base;
            for (i = 0; i < NT; i++) sc_held[pj.scene][i] = ev.held[i];
            mix_.from = flow_from; mix_.to = pj.scene;
            ev_theme(&pj.sc[mix_.from]);
            for (i = 0; i < NT; i++) ev.held[i] = sc_held[mix_.from][i];
            pj.scene = mix_.from;
            give_soon(&ev.base, ALL_TRACKS);
        } else {
            mix_.from = pj.scene; mix_.to = (uint8_t)((pj.scene + NSCENE + (uint32_t)d) % NSCENE);
            pj.sc[mix_.from] = ev.base;
            for (i = 0; i < NT; i++) sc_held[mix_.from][i] = ev.held[i];
            (void)scene_born(mix_.to, 1);
        }
        mix_.in = 0; mix_.x = 0; mix_.on = 1; mixing = 1;
    }
    mix_.x = clamp(mix_.x + 3 * e, 0, 100);
    ui.learnt |= 1024u;
    ui.dirty = 1;
    if (mix_.x == 100) ui.oct_mix = 2;       /* there: what the hand still turns starts nothing new until OCT is let go */
    if (mix_.x == 0 || mix_.x == 100) { mix_end(); return; }
    mix_put();
    m[0] = (char)('A' + mix_.from); m[2] = (char)('A' + mix_.to);
    num(v, mix_.x);
    app_say(m, v);
}
#define CHAIN pj.lp[0].rsv[0]            /* the chain of scenes: a bit each */
static const char *const FLNAME[3] = {"8 BARS", "4 BARS", "16 BARS"};      /* set.rsv[1]: how long a scene takes to flow in */
static const uint8_t FLROW[3] = {1, 0, 2};      /* in the menu: 4, 8, 16 */
static uint32_t flow_long(void)
{
    static const uint8_t L[3] = {8, 4, 16};
    uint32_t n = L[set.rsv[1] % 3u];
    return (CHAIN & (CHAIN - 1u)) && pj.set_ == 3u && n > 8u ? 8u : n;      /* (in a chain it has to be there by the middle) */
}
static void flow_lay(uint32_t m)         /* the tracks m go over one after another, each in its own time, all of them within the bars there are */
{
    static const uint8_t O[NT] = {T_PERC, T_HAT, T_CLAP, T_DRONE, T_STAB, T_ACID, T_BASS, T_KICK};
    uint32_t i, k = 0, n = 0, all = flow_long(), l, f;
    for (i = 0; i < NT; i++) n += m >> i & 1u;
    l = n < 2u ? all : all / 2u;             /* (they overlap: in no bar does much change at once) */
    f = plat_lock();
    for (i = 0; i < NT; i++) {
        uint32_t t = O[i];
        if (!(m >> t & 1u)) continue;
        melt[t] = ev.base.t[t];
        melt_at[t] = bar_live + 1u + (n > 1u ? k * (all - l) / (n - 1u) : 0u);
        melt_new[t] = 0;
        melt_len[t] = (uint8_t)l;
        k++;
    }
    flow = m; flow_on = 1; flow_from_bar = bar_live + 1u; flow_bars = all;
    plat_unlock(f);
}
static void scene_go(uint32_t to, int flows)
{
    char t[2] = "A";
    uint32_t i, from, born;
    int8_t pw = prog_want;
    mix_end();
    if (flow) for (i = 0; i < NT; i++) if (melt_len[i] && (int32_t)(bar_live - melt_at[i]) * 2 >= (int32_t)melt_len[i]) flow_take(1u << i);      /* another one before this was over: what is nearly there, is there */
    from = pj.scene; born = !pj.sc[to % NSCENE].used;
    pj.sc[from] = ev.base;
    for (i = 0; i < NT; i++) sc_held[from][i] = ev.held[i];
    pj.scene = (uint8_t)(to % NSCENE);
    (void)scene_born(pj.scene, flows);
    ev_theme(&pj.sc[pj.scene]);
    for (i = 0; i < NT; i++) ev.held[i] = sc_held[pj.scene][i];
    t[0] = (char)('A' + pj.scene);
    ui.dirty = 1;
    if (flows && playing) {              /* only what will be heard to change counts: the rest is there already */
        uint32_t m = pend & ALL8;
        for (i = 0; i < NT; i++) {
            const trk_t *a = &cur.t[i], *b = &ev.base.t[i];
            if (((a->on && !trk_empty(a)) || (b->on && !trk_empty(b))) && memcmp(a, b, sizeof *a)) m |= 1u << i;
        }
        if (m) {
            static scene_t s;
            s = ev.base;
            s.swing = flow_sw = cur.swing;       /* the swing leans over with the rest, the harmony stays to the end */
            give(&s, 0x80000000u | (~m & ALL8));
            prog_want = flow_prog = pw;
            flow_lay(m);
            flow_from = (uint8_t)from;
            ui.learnt |= 256u;
            app_say(born ? "NEW, FLOWS INTO" : "FLOWS INTO", t);
            return;
        }
    }
    give_soon(&ev.base, ALL_TRACKS);
    if (born) { char m[16] = "SCENE "; cat(m, t); cat(m, ": COPY"); app_say(m, ""); }
    else if (playing && !(ui.learnt & 256u)) { char m[4] = ""; cat(m, t); app_say(m, "AT ONCE. HOLD OCT: IT FLOWS"); }      /* (until it has been found once) */
    else app_say("SCENE", t);
}
static void scene_to(uint32_t to) { scene_go(to, 0); }
static void flow_pass(void)              /* what has come all the way is the track now; and when all of it has */
{
    uint32_t t, f, b = bar_live, n;
    if (!flow_on) return;
    if (!playing || b + 1u < flow_from_bar) { flow_on = 0; give_soon(&ev.base, ALL_TRACKS); prog_want = 0; return; }      /* stopped (or begun anew): all of it, at once */
    if (ui.mode == M_STEPS || ui.rec) flow_take(1u << ui.sel | 1u << arp_trk);      /* its steps are on the table */
    f = plat_lock();
    for (t = 0; t < NT; t++) if (melt_len[t] && (int32_t)(b - melt_at[t]) >= (int32_t)melt_len[t]) {
        cur.t[t] = melt[t];
        tpos[t] = melt_pos[t];
        melt_stop(1u << t);
        flow &= ~(1u << t);
    }
    n = b < flow_from_bar ? 0u : b - flow_from_bar;
    cur.swing = (uint8_t)((int32_t)flow_sw + ((int32_t)ev.base.swing - (int32_t)flow_sw) * (int32_t)(n < flow_bars ? n : flow_bars) / (int32_t)flow_bars);
    if (!flow) { flow_on = 0; cur.swing = ev.base.swing; if (prog_want == flow_prog) prog_want = 0; }
    plat_unlock(f);
}

/* THE CHAIN: scenes that follow one another by themselves, eight bars each, in the order of the alphabet. SEL + one scene held
 * + another tapped puts it in or takes it out; one scene alone, or OCT, ends the chain. A bit a scene, kept with the project. */
#define NCHN 5u
static const char *const CHNAME[NCHN] = {"8 BARS, CUT", "16 BARS, CUT", "32 BARS, CUT", "16 BARS, FLOWS", "32 BARS, FLOWS"};      /* pj.set_ */
static int chained(void) { return (CHAIN & (CHAIN - 1u)) != 0; }
static void chain_say(void)
{
    char m[24] = "";
    uint32_t i;
    for (i = 0; i < NSCENE; i++) if (CHAIN >> i & 1u) { char c[2] = {(char)('A' + i), 0}; if (m[0]) cat(m, ">"); cat(m, c); }
    app_say(chained() ? m : "CHAIN OFF", "");
}
static void chain_key(uint32_t a, uint32_t b)      /* a is held, b was tapped */
{
    uint32_t i;
    if (!pj.sc[b].used) {                /* an empty one: the scene that plays, to be changed */
        pj.sc[b] = ev.base;
        for (i = 0; i < NT; i++) sc_held[b][i] = ev.held[i];
    }
    CHAIN = (uint8_t)((CHAIN | 1u << a) ^ 1u << b);
    if (!chained()) CHAIN = 0;
    chain_say();
    ui.dirty = 1;
}
static void chain_pass(void)             /* the last beat of eight bars: the next one is asked for, and comes on the bar */
{
    static uint32_t done = 0xFFFFFFFFu;
    static const uint8_t L[NCHN] = {8, 16, 32, 16, 32};
    uint32_t i, b = bar_live, len = L[pj.set_ % NCHN];
    if (mix_.on) return;
    if (!playing || !chained()) { done = 0xFFFFFFFFu; return; }
    if ((b & (len - 1u)) != len - 1u || step_no < 13u || done == b || ev.drop || fx_on >> FX_DROP & 1u) return;      /* (never under a drop that is being built) */
    done = b;
    for (i = 1; i <= NSCENE; i++) if (CHAIN >> ((pj.scene + i) % NSCENE) & 1u) break;
    if ((pj.scene + i) % NSCENE != pj.scene) scene_go(pj.scene + i, pj.set_ % NCHN >= 3u);
}

static const uint8_t FX_REST[NFP] = {50, 0, 0, 0, 50, 50, 50, 60, 0, 0, 60, 80};      /* the effects of the whole as they begin */
static void project_new(void)
{
    uint32_t t, k;
    for (t = 0; t < sizeof pj; t++)
        ((uint8_t *)&pj)[t] = 0;
    pj.magic = MAGIC;
    for (t = 0; t < NT; t++)
        for (k = 0; k < 4u; k++)
            pj.kb[t][k] = 50;
    pj.bpm = 155;
    pj.inten = 35;
    pj.arp_mode = AR_UP;
    pj.arp_rate = 3;
    pj.arp_oct = 1;
    for (k = 0; k < NFP; k++) pj.fx[k] = FX_REST[k];
    for (t = 0; t < NT; t++) {           /* the first thing anybody hears */
        static const uint8_t SN[NT] = {1, 0, 0, 0, 1, 8, 5, 1}, PT[NT] = {1, 0, 0, 0, 0, 0, 1, 1};
        pat_load(&cur.t[t], t, PT[t]);
        cur.t[t].snd = SN[t];
        cur.t[t].on = (uint8_t)(t != T_ACID && t != T_DRONE);
    }
    cur.style = ST_TRIBE;
    cur.swing = 6;
    cur.used = 1;
    pj.sc[0] = cur;
}
static int scene_ok(scene_t *s)
{
    uint32_t t, i;
    if (s->style >= 2u * NST || s->swing > 30u)
        return 0;
    for (t = 0; t < NT && s->used; t++) {
        trk_t *k = &s->t[t];
        if (k->len < 1u || k->len > 16u || k->snd >= NSND)
            return 0;
        for (i = 0; i < 16u; i++)
            if (k->note[i] < NOTE_LO || k->note[i] > NOTE_HI)      /* (written by an older version: mended, the work is not thrown away) */
                k->note[i] = note_fit(k->note[i]);
    }
    return 1;
}
static int project_ok(void)
{
    uint32_t s, t, i;
    if (pj.magic != MAGIC) return 0;
    pj.bpm = (uint8_t)clamp(pj.bpm, 90, 240);      /* (a clock from outside may have been slower or faster than our own knob goes) */
    if ( pj.scene >= NSCENE || pj.inten > 100u || !pj.sc[pj.scene].used ||
        pj.arp_mode >= NAR || pj.arp_rate >= NARATE || pj.arp_oct > 2u)
        return 0;
    for (t = 0; t < NT; t++)
        for (i = 0; i < 4u; i++)
            if ((pj.kb[t][i] & 0x7Fu) > 100u)
                return 0;
    for (i = 0; i < NFP; i++)
        if (pj.fx[i] > 100u)
            return 0;
    for (s = 0; s < NSCENE; s++)
        if (!scene_ok(&pj.sc[s]))
            return 0;
    for (t = 0; t < NT; t++) {
        for (i = 0; i < 3u; i++) pj.mv[t][i] = (int8_t)clamp(pj.mv[t][i], -100, 100);
        pj.few[t] = (int8_t)clamp(pj.few[t], -50, 50);
        pj.wide[t] = (int8_t)clamp(pj.wide[t], -50, 50);
        if (pj.gl[t] > 100u) pj.gl[t] = 0;
    }
    if (pj.rep > NARATE) pj.rep = 0;
    if (pj.trip > 100u) pj.trip = 0;
    for (i = 0; i < 4u; i++) if (pj.kfx[i] > 100u) pj.kfx[i] = 0;
    for (t = 0; t < NT; t++) if (pj.less[t] > 100u) pj.less[t] = 0;
    for (t = 0; t < NT; t++) if (pj.mut[t] > 100u) pj.mut[t] = 0;
    for (t = 0; t < NT; t++) if (*life_(t) > 100u) *life_(t) = 0;
    pj.bend = (int8_t)clamp(pj.bend, -50, 50);
    for (i = 0; i < 3u; i++) if (pj.kfx2[i] > 100u) pj.kfx2[i] = 0;
    if (pj.set_ >= NCHN) pj.set_ = 0;
    for (s = 0; s < NLOOP; s++) {
        loop_t *l = &pj.lp[s];
        if (l->bars != 1u && l->bars != 2u) l->bars = 4;
        if (LATER(l) >= 16u * l->bars) LATER(l) = 0;
        for (i = 0; i < 64u; i++) l->note[i] = note_fit(l->note[i]);
    }
    return 1;
}
_Static_assert(sizeof(project_t) <= PLAT_STORE_MAX, "a project fits its place");
static int project_get(uint32_t obj, project_t *q)      /* one saved before there were loops is shorter: the rest is empty */
{
    int n = plat_store_load(obj, q, sizeof *q), i;
    if (n == (int)sizeof *q) { hands_in(q, 1); return 1; }
    if (n != (int)((const uint8_t *)q->lp - (const uint8_t *)q) && n != (int)((const uint8_t *)q->mv - (const uint8_t *)q) && n != (int)((const uint8_t *)q->mut - (const uint8_t *)q) && n != (int)((const uint8_t *)&q->bend - (const uint8_t *)q)) return 0;      /* (the last two: 4.2 to 4.4; 4.5 to 4.8) */
    hands_in(q, 0);
    for (i = n; i < (int)sizeof *q; i++) ((uint8_t *)q)[i] = 0;
    return 1;
}
static int project_v1(void)              /* version one: four scenes, the look at the end */
{
    static struct { uint32_t magic; scene_t sc[4]; uint8_t kb[NT][4], bpm, inten, scene, viz, full, rsv[3]; } o;
    uint32_t i, t;
    if (plat_store_load(OBJ_PROJECT, &o, sizeof o) != (int)sizeof o || o.magic != MAGIC1 || o.scene > 3u)
        return 0;
    project_new();
    for (i = 0; i < 4u; i++) pj.sc[i] = o.sc[i];
    for (t = 0; t < NT; t++) for (i = 0; i < 4u; i++) pj.kb[t][i] = o.kb[t][i];
    pj.bpm = o.bpm;
    pj.inten = o.inten;
    pj.scene = o.scene;
    return project_ok();
}

static void set_defaults(void)
{
    uint32_t i;
    for (i = 0; i < sizeof set; i++)
        ((uint8_t *)&set)[i] = 0;
    set.magic = SMAGIC;
    set.motion = 1;
    set.bright = 4;
    set.glow = 2;                         /* the keys as bright as they go (the player, 1.12) */
    set.evolve = EV_OFF;                  /* nothing changes until somebody asks for it */
    set.rsv[0] = 2;
    set.idle = 1;                         /* the tale after 20 s (the player's word, 1.12; 60 before) */
    set.pict = VZ_TRIBE;                  /* over the tracks the one body they are, large the shaman who rises from his cauldron; the others are a turn away */
    set.rsv[2] = 1;
}
static void km_out(void)                 /* how the kick wanders: a bit in the top of each of the 32 knobs */
{
    uint32_t t, k, any = 0;
    for (k = 0; k < 4u; k++) {
        uint32_t v = 0;
        for (t = 0; t < NT; t++) { v |= (uint32_t)(pj.kb[t][k] >> 7) << t; pj.kb[t][k] &= 0x7Fu; }
        kmod[k] = (int8_t)(uint8_t)v;
        any |= v;
    }
    km_own = any != 0;
}
static void unpack(void)                 /* after a load: the held bits out again, the scale the project was played in */
{
    uint32_t s, t;
    for (s = 0; s < NSCENE; s++) {
        for (t = 0; t < NT; t++) sc_held[s][t] = (uint8_t)(t < 7u ? pj.sc[s].used >> (t + 1u) & 1u : pj.rsv[0] >> s & 1u);
        pj.sc[s].used = pj.sc[s].used ? 1 : 0;
    }
    for (t = 0; t < NT; t++) {
        uint32_t e = pj.sc[0].t[t].on >> 1;
        ins[t] = (uint8_t)(e < NIN ? e : 0u);
        pj.sc[0].t[t].on &= 1u;
    }
    if (pj.rsv[1] >= 1u && pj.rsv[1] <= NSCALE) set.scale = (uint8_t)(pj.rsv[1] - 1u);
}
static void theme_play(void)             /* the project's scene becomes what plays, with what the player held in it */
{
    uint32_t t;
    ev_theme(&pj.sc[pj.scene]);
    for (t = 0; t < NT; t++) ev.held[t] = sc_held[pj.scene][t];
}
void app_init(void)
{
    palette_set(4);
    if (plat_store_load(OBJ_SET, &set, sizeof set) != (int)sizeof set || set.magic != SMAGIC || set.theme >= NTHEME || set.pict >= NVZ ||
        set.motion > 2u || set.bright < 1u || set.bright > 4u || set.scale >= NSCALE || set.evolve >= NEV || set.slot > NSLOT || set.idle > 4u)
        set_defaults();
    if (!set.rsv[0]) { set.rsv[0] = 1; if (set.evolve == EV_LIVE) set.evolve = EV_OFF; }      /* up to 5.0 it evolved unless told not to, and nobody knew why the sounds changed */
    if (set.rsv[0] < 2u) { set.rsv[0] = 2; if (set.idle == 2) set.idle = 1; if (set.glow == 1) set.glow = 2; if (set.home == 1) set.home = 0; }      /* 1.12: whoever still has the old defaults gets the new ones, once */
    if (!set.rsv[2]) { set.rsv[2] = 1; if (set.pict == VZ_FIRE && !(LOOK_)) set.pict = VZ_TRIBE; }      /* 5.2: whoever never chose a picture gets the new ones, once; the shaman at his fire is still in the menu */
    if (!viz_kept(set.pict)) set.pict = VZ_TRIBE;      /* a picture that is no longer there */
    if ((!project_get(OBJ_PROJECT, &pj) || !project_ok()) && !project_v1())
        project_new();
    for (int i = 0; i < (int)NHAND; i++) hnd[i] = hd_in[i];
    for (int i = 0; i < 4; i++) kshp[i] = ks_in[i];
    for (int i = 0; i < 64; i++) nk[i >> 3][i & 7] = nk_in[i >> 3][i & 7];
    for (int i = 0; i < (int)NT * 4; i++) eq_[i / 4][i & 3] = eq_in[i / 4][i & 3];
    km_out();
    pj.fx[FP_FILTER] = 50;                               /* a new day starts with a clean sound: these are for playing, not for keeping */
    pj.fx[FP_PHASER] = pj.fx[FP_CRUSH] = pj.fx[FP_DRIVE] = pj.fx[FP_TARGET] = 0;
    unpack();
    cur = pj.sc[pj.scene];
    theme_play();
    bpm_now = (float)pj.bpm;
    plat_backlight(set.bright * 4u);
}
/* ---- the slots. The work under way keeps itself (OBJ_PROJECT, whenever it stands still); a slot is a copy with a name */
static struct { uint32_t magic; char name[16]; uint8_t face_t, face_i, used, rsv; } slot_hd[NSLOT];
static void slots_read(void)
{
    uint32_t i;
    for (i = 0; i < NSLOT; i++)
        if (plat_store_head(OBJ_SLOT0 + i, &slot_hd[i], sizeof slot_hd[i]) < 0 || slot_hd[i].magic != MAGIC || slot_hd[i].face_t >= NT ||
            slot_hd[i].face_i >= NSND) {
            slot_hd[i].used = 0;
            slot_hd[i].name[0] = 0;
        } else {
            slot_hd[i].name[15] = 0;
            slot_hd[i].used = 1;
        }
}
static void name_it(void)                /* a name nobody has to type: the style's mood and who leads the tribe */
{
    static const char *const MOOD[24] = {"TOXIC", "ASTRAL", "RUSTY", "HOLY", "FERAL", "LIQUID", "ANCIENT", "COSMIC", "BROKEN", "SECRET", "BURNING", "HOLLOW",
                                         "ELECTRIC", "MUDDY", "SILENT", "CROOKED", "GLOWING", "LOST", "WILD", "NEON", "BITTER", "DIVINE", "SMOKY", "RABID"};
    uint32_t i, t = cur.t[T_STAB].on ? T_STAB : cur.t[T_ACID].on ? T_ACID : cur.t[T_PERC].on ? T_PERC : T_KICK;
    rs ^= plat_ms() * 2654435761u;
    if (!rs) rs = 1;
    if (chance(35)) t = T_KICK;
    for (i = 0; i < sizeof pj.name; i++) pj.name[i] = 0;
    cat(pj.name, MOOD[rnd(24)]);
    cat(pj.name, " ");
    {                                    
        const char *k = snd_name_of(t, cur.t[t].snd);      /* a work is called after who leads it */
        uint32_t n = 0;
        while (pj.name[n]) n++;
        for (i = 0; k[i]; i++) ;
        if (n + i > sizeof pj.name - 1u) {     /* too long: its last word alone */
            while (i && k[i - 1u] != ' ') i--;
            k += i;
        }
        for (i = 0; k[i] && n < sizeof pj.name - 1u; i++) pj.name[n++] = k[i];
    }
    pj.face_t = (uint8_t)t;
    pj.face_i = cur.t[t].snd;
}
/* held tracks 1-7 of a scene in its "used" byte above bit 0, the eighth in rsv[0]; the scale + 1 in rsv[1] */
static const project_t *packed(void)
{
    project_t *const o_ = &tmp_pj;
#define out (*o_)
    uint32_t s, t;
    mix_end();
    pj.sc[pj.scene] = ev.base;
    for (t = 0; t < NT; t++) sc_held[pj.scene][t] = ev.held[t];
    out = pj;
    hands_out(&out);
    out.rsv[0] = 0;
    out.rsv[1] = (uint8_t)(set.scale + 1u);
    for (s = 0; s < NSCENE; s++) {
        if (!out.sc[s].used) continue;
        out.sc[s].used = 1;
        for (t = 0; t < 7u; t++) out.sc[s].used |= (uint8_t)((sc_held[s][t] != 0) << (t + 1u));
        out.rsv[0] |= (uint8_t)((sc_held[s][7] != 0) << s);
    }
    for (t = 0; t < NT; t++) for (s = 0; s < 4u; s++) out.kb[t][s] = (uint8_t)((out.kb[t][s] & 0x7Fu) | ((uint32_t)(uint8_t)kmod[s] >> t & 1u) << 7);
    for (t = 0; t < NT; t++) out.sc[0].t[t].on = (uint8_t)((out.sc[0].t[t].on & 1u) | ins[t] << 1);      /* each track's own effect: above its on / off in the first scene */
#undef out
    return o_;
}
static int work_save(void)               /* what is under way, as it is */
{
    int r = plat_store_save(OBJ_PROJECT, packed(), sizeof pj);
    if (!r && ui.set_dirty && (r = plat_store_save(OBJ_SET, &set, sizeof set)) == 0)
        ui.set_dirty = 0;
    if (!r)
        ui.dirty = 0;
    return r;
}
static void slot_save(uint32_t i)
{
    if (!slot_hd[i].used || !pj.name[0] || set.slot != i + 1u)
        name_it();
    pj.used = 1;
    if (plat_store_save(OBJ_SLOT0 + i, packed(), sizeof pj) == 0) {
        set.slot = (uint8_t)(i + 1u);
        ui.set_dirty = 1;
        work_save();
        slots_read();
        app_say("SAVED", pj.name);
    } else {
        app_say("SAVE FAILED", "");
    }
}
static void fx_rest(void);
static void slot_load(uint32_t i)
{
    project_t *const in = &tmp_pj;
    uint32_t f, s, t;
    if (!project_get(OBJ_SLOT0 + i, in))
        goto bad;
    mix_end();
    pj.sc[pj.scene] = ev.base;
    before = pj;
    before.rsv[1] = (uint8_t)(set.scale + 1u);
    for (t = 0; t < NT; t++) sc_held[pj.scene][t] = ev.held[t];
    f = plat_lock();
    pj = *in;
    if (!project_ok()) {
        pj = before;
        plat_unlock(f);
        goto bad;
    }
    for (t = 0; t < 4u; t++) before_km[t] = kmod[t];
    for (t = 0; t < NHAND; t++) { hd_was[t] = hnd[t]; hnd[t] = hd_in[t]; }
    for (t = 0; t < 4u; t++) { ks_was[t] = kshp[t]; kshp[t] = ks_in[t]; }
    for (t = 0; t < 64u; t++) { nk_was[t >> 3][t & 7u] = nk[t >> 3][t & 7u]; nk[t >> 3][t & 7u] = nk_in[t >> 3][t & 7u]; }
    for (t = 0; t < NT * 4u; t++) { eq_was[t / 4u][t & 3u] = eq_[t / 4u][t & 3u]; eq_[t / 4u][t & 3u] = eq_in[t / 4u][t & 3u]; }
    km_out();
    plat_unlock(f);
    for (s = 0; s < NSCENE; s++) for (t = 0; t < NT; t++) before_held[s][t] = sc_held[s][t];
    for (t = 0; t < NT; t++) before_ins[t] = ins[t];
    before_ok = 1; cl_did = 0;
    dr_ok = 0;
    before_slot = set.slot;
    undo_n = redo_n = 0;
    unpack();
    fx_rest();                           /* the sound comes in clean */
    theme_play();
    give_soon(&ev.base, ALL_TRACKS);
    set.slot = (uint8_t)(i + 1u);
    ui.set_dirty = ui.dirty = 1;
    app_say("LOADED", pj.name);
    return;
bad:
    app_say("CANNOT READ IT", "");
}
/* CLEAN START, the last line of the settings: everything as on the first day, sounds, grooves, scenes, effects; the settings stay, so do the saved projects.
 * The work is laid aside as when a slot is loaded: SAVE held, or the knob turned back, and it is there again */
static uint8_t cl_n, cl_did;             /* how far the knob has been turned; it is done and can be taken back */
static uint8_t af_;
static void clean_start(void)
{
    uint32_t s, t, f;
    mix_end();
    pj.sc[pj.scene] = ev.base;
    for (t = 0; t < NT; t++) sc_held[pj.scene][t] = ev.held[t];
    before = pj;
    before.rsv[1] = (uint8_t)(set.scale + 1u);
    f = plat_lock();
    for (t = 0; t < 4u; t++) { before_km[t] = kmod[t]; kmod[t] = 0; ks_was[t] = kshp[t]; kshp[t] = 0; }
    for (t = 0; t < NHAND; t++) { hd_was[t] = hnd[t]; hnd[t].at = 0; }
    for (t = 0; t < 64u; t++) { nk_was[t >> 3][t & 7u] = nk[t >> 3][t & 7u]; nk[t >> 3][t & 7u] = 0; }
    for (t = 0; t < NT * 4u; t++) { eq_was[t / 4u][t & 3u] = eq_[t / 4u][t & 3u]; eq_[t / 4u][t & 3u] = 0; }
    for (t = 0; t < NT; t++) { before_ins[t] = ins[t]; ins[t] = 0; }
    project_new();
    half_end = 0; bare_at = 0xFFFFFFFFu;
    plat_unlock(f);
    for (s = 0; s < NSCENE; s++) for (t = 0; t < NT; t++) { before_held[s][t] = sc_held[s][t]; sc_held[s][t] = 0; }
    before_ok = 1; before_slot = set.slot;
    dr_ok = lp_was_ok = 0; undo_n = redo_n = 0;
    km_own = 0; CHAIN = 0; af_ = 0; ui.gs_len = ui.gs_run = 0;
    fx_rest();
    theme_play();
    give_soon(&ev.base, ALL_TRACKS);
    set.slot = 0;                        /* a quick save must not go over the old work */
    ui.set_dirty = ui.dirty = 1;
    cl_did = 1;
    app_say("CLEAN START", "");
}
static void lp_undo(void);
static void as_is(undo_t *u, uint32_t mask, uint32_t scene)      /* how it stands now, so that one can come back to it */
{
    uint32_t t;
    u->s = scene == pj.scene ? ev.base : pj.sc[scene];
    for (t = 0; t < NT; t++) u->held[t] = scene == pj.scene ? ev.held[t] : sc_held[scene][t];
    u->mask = (uint8_t)mask;
    u->scene = (uint8_t)scene;
    u->bpm = pj.bpm;
}
static int undo_to(const undo_t *u)      /* 1: it is said that it was done; 0: it has been said already */
{
    uint32_t t;
    ui.dirty = 1;
    if (u->scene != pj.scene) { /* made in another scene: put right there, and what plays goes on */
        scene_t *s = &pj.sc[u->scene];
        char n[2] = "A";
        for (t = 0; t < NT; t++)
            if (u->mask >> t & 1u) {
                uint8_t on = s->t[t].on;
                s->t[t] = u->s.t[t];
                if (u->mask != ALL8) s->t[t].on = on;
                sc_held[u->scene][t] = u->held[t];
            }
        if (u->mask == ALL8) { s->style = u->s.style; s->swing = u->s.swing; s->id = u->s.id; }
        n[0] = (char)('A' + u->scene);
        app_say("UNDONE IN", n);
        return 0;
    }
    if (u->mask == ALL8) {
        ev_theme(&u->s);
        for (t = 0; t < NT; t++) ev.held[t] = u->held[t];
        pj.bpm = u->bpm;
        give_soon(&ev.base, ALL_TRACKS);
    } else {
        for (t = 0; t < NT; t++)
            if (u->mask >> t & 1u) {
                uint8_t on = cur.t[t].on;
                ev.base.t[t] = u->s.t[t];
                ev.base.t[t].on = on;
                ev.held[t] = u->held[t];
            }
        give_soon(&ev.base, u->mask);
    }
    return 1;
}
static void undo(void)
{
    uint32_t t, w, f;
    mix_end();
    if (drift_back()) return;
    if (lp_was_ok) { lp_undo(); app_say("LOOP: BACK", ""); return; }
    if (!undo_n && before_ok) {          /* a slot was loaded over the work: the work comes back; once more, and the slot does */
        uint32_t s, slot = set.slot;
        pj.sc[pj.scene] = ev.base;
        for (t = 0; t < NT; t++) sc_held[pj.scene][t] = ev.held[t];
        tmp_pj = pj;
        tmp_pj.rsv[1] = (uint8_t)(set.scale + 1u);
        f = plat_lock();
        pj = before;
        plat_unlock(f);
        before = tmp_pj;
        for (s = 0; s < NSCENE; s++) for (t = 0; t < NT; t++) { uint8_t h = before_held[s][t]; before_held[s][t] = sc_held[s][t]; sc_held[s][t] = h; }
        f = plat_lock();
        for (t = 0; t < NHAND; t++) { hand_t h = hd_was[t]; hd_was[t] = hnd[t]; hnd[t] = h; }
        for (t = 0; t < 4u; t++) { int8_t h = ks_was[t]; ks_was[t] = kshp[t]; kshp[t] = h; }
        for (t = 0; t < 64u; t++) { int8_t h = nk_was[t >> 3][t & 7u]; nk_was[t >> 3][t & 7u] = nk[t >> 3][t & 7u]; nk[t >> 3][t & 7u] = h; }
        for (t = 0; t < NT * 4u; t++) { int8_t h = eq_was[t / 4u][t & 3u]; eq_was[t / 4u][t & 3u] = eq_[t / 4u][t & 3u]; eq_[t / 4u][t & 3u] = h; }
        plat_unlock(f);
        for (t = 0; t < 4u; t++) { int8_t h = before_km[t]; before_km[t] = kmod[t]; kmod[t] = h; }
        for (t = 0; t < NT; t++) { uint8_t h = before_ins[t]; before_ins[t] = ins[t]; ins[t] = h; }
        if (pj.rsv[1] >= 1u && pj.rsv[1] <= NSCALE) set.scale = (uint8_t)(pj.rsv[1] - 1u);
        cl_did = 0;
        set.slot = before_slot;          /* and SAVE, SAVE goes where this work came from */
        before_slot = (uint8_t)slot;
        ui.dirty = ui.set_dirty = 1;
        theme_play();
        give_soon(&ev.base, ALL_TRACKS);
        app_say("BACK TO", pj.name[0] ? pj.name : "YOUR WORK");
        return;
    }
    if (!undo_n) {
        app_say("NOTHING TO UNDO", "");
        return;
    }
    undo_n--;
    w = --undo_w % NUNDO;
    if (redo_n == NUNDO) { for (t = 1; t < NUNDO; t++) redo_buf[t - 1u] = redo_buf[t]; redo_n--; }
    as_is(&redo_buf[redo_n++], undo_buf[w].mask, undo_buf[w].scene);
    if (undo_to(&undo_buf[w])) app_say("UNDO", "");
}
static void redo(void)                   /* SEL + SAVE: what SAVE held has taken back comes again */
{
    static undo_t r;
    mix_end();
    if (!redo_n) { app_say("NOTHING TO REDO", ""); return; }
    r = redo_buf[--redo_n];
    as_is(&undo_buf[undo_w++ % NUNDO], r.mask, r.scene);
    if (undo_n < NUNDO) undo_n++;
    if (undo_to(&r)) app_say("AGAIN", "");
}

/* ------------------------------------------------------------------ menu --- */
enum { MN_THEME, MN_PICT, MN_HOME, MN_IDLE, MN_MOTION, MN_EVOLVE, MN_SCALE, MN_SWING, MN_BRIGHT, MN_GLOW, MN_CLOCK, MN_CLKOUT, MN_CHAIN, MN_FLOW, MN_OUT, MN_CLEAN, NMENU, MN_LOOK };      /* (MN_LOOK: no longer a line of its own, KM_OLD_LOOKS) */
static const char *const MNAME[NMENU] = {"THEME", "PICTURE", "HOME SCREEN", "SCREENSAVER", "MOTION", "EVOLUTION", "SCALE", "SWING",
                                         "BRIGHTNESS", "KEY LIGHTS", "CLOCK", "CLOCK OUT", "CHAIN", "SCENE FLOWS", "OUTPUT", "CLEAN START"};
static const char *const HOMES[3] = {"TRACKS+KNOBS", "OLD BODY", "BIG PICTURE"};
static const uint16_t IDLE_S[5] = {0, 20, 60, 120, 300};      /* seconds without a touch until the large picture comes (up to 1.02 already after 10: too soon) */
static int32_t menu_range(uint32_t m)
{
    static const uint8_t N[NMENU] = {NTHEME, NVZ, 3, 5, 3, NEV, NSCALE, 31, 4, 3, 2, 2, NCHN, 3, 3, 5};
    return N[m];
}
static int32_t menu_get(uint32_t m)
{
    switch (m) {
    case MN_THEME: return set.theme; case MN_PICT: return set.pict; case MN_HOME: return set.home; case MN_IDLE: return set.idle;
    case MN_MOTION: return set.motion; case MN_EVOLVE: return set.evolve; case MN_SCALE: return set.scale; case MN_SWING: return cur.swing;
    case MN_BRIGHT: return set.bright - 1; case MN_GLOW: return set.glow; case MN_CLOCK: return set.clock; case MN_LOOK: return LOOK_; case MN_CHAIN: return pj.set_ % NCHN; case MN_FLOW: return FLROW[set.rsv[1] % 3u]; case MN_OUT: return (int32_t)out_mode(); case MN_CLEAN: return cl_n;
    default: return set.clkout;
    }
}
static void pict_turn(int32_t d) { set.pict = (uint8_t)viz_turn(set.pict, d); ui.set_dirty = 1; app_say(VIZ_NAME[set.pict], ""); }
static void menu_set(uint32_t m, int32_t v)
{
    int32_t n = menu_range(m);
    if (m == MN_CLEAN) {                 /* four clicks to the right, so that it is never by chance; to the left: back */
        if (v > cl_n) { cl_did = 0; if (++cl_n >= 4u) { cl_n = 0; clean_start(); } }
        else if (cl_n) cl_n--;
        else if (cl_did) { undo_n = 0; dr_ok = lp_was_ok = 0; undo(); }
        return;
    }
    if (m == MN_PICT) { set.pict = (uint8_t)viz_turn(set.pict, v > set.pict ? 1 : -1); ui.set_dirty = 1; return; }      /* in the player's order */
    v = m == MN_THEME || m == MN_PICT || m == MN_SCALE ? (v % n + n) % n : clamp(v, 0, n - 1);
    switch (m) {
    case MN_THEME: set.theme = (uint8_t)v; break; case MN_PICT: set.pict = (uint8_t)v; break; case MN_HOME: set.home = (uint8_t)v; break;
    case MN_IDLE: set.idle = (uint8_t)v; break; case MN_MOTION: set.motion = (uint8_t)v; break; case MN_EVOLVE: set.evolve = (uint8_t)v; break;
    case MN_SCALE: set.scale = (uint8_t)v; break; case MN_SWING: cur.swing = ev.base.swing = (uint8_t)v; ui.dirty = 1; break;
    case MN_BRIGHT: set.bright = (uint8_t)(v + 1); plat_backlight(set.bright * 4u); break;
    case MN_GLOW: set.glow = (uint8_t)v; break; case MN_CLOCK: set.clock = (uint8_t)v; break; case MN_LOOK: set.look = (uint8_t)v; break; case MN_CHAIN: pj.set_ = (uint8_t)v; ui.dirty = 1; break; case MN_FLOW: set.rsv[1] = FLROW[v % 3]; break; case MN_OUT: set.rsv[2] = (uint8_t)(1 | v << 1); break; default: set.clkout = (uint8_t)v; break;
    }
    ui.set_dirty = 1;
}
static void menu_text(uint32_t m, char *t)
{
    static const char *const MO[3] = {"CALM", "NORMAL", "INSANE"}, *const GL[3] = {"OFF", "LOW", "HIGH"};
    int32_t v = menu_get(m);
    t[0] = 0;
    switch (m) {
    case MN_THEME: cat(t, THEMES[v].name); break; case MN_PICT: cat(t, VIZ_NAME[v]); break; case MN_HOME: cat(t, HOMES[v]); break;
    case MN_IDLE: if (v) { cat(t, "AFTER "); num(t, IDLE_S[v]); cat(t, " S"); } else cat(t, "OFF"); break;
    case MN_MOTION: cat(t, MO[v]); break; case MN_EVOLVE: cat(t, EVNAME[v]); break; case MN_SCALE: cat(t, SCALES[v].name); break;
    case MN_SWING: num(t, v); cat(t, " %"); break; case MN_BRIGHT: num(t, 25 * (v + 1)); cat(t, " %"); break;
    case MN_GLOW: cat(t, GL[v]); break; case MN_CLOCK: cat(t, v ? "OWN ONLY" : "AUTO (MIDI IN)"); break; case MN_LOOK: cat(t, v == 0 ? "ANATOMY" : v == 1 ? "CARVED" : "WORLDS"); break; case MN_CHAIN: cat(t, CHNAME[v]); break; case MN_CLEAN: if (cl_n) { cat(t, "KEEP TURNING "); num(t, 4 - cl_n); } else cat(t, cl_did ? "DONE. LEFT: BACK" : "TURN RIGHT"); break; case MN_FLOW: cat(t, "OVER "); cat(t, FLNAME[FLROW[v % 3]]); break; case MN_OUT: cat(t, v == OUT_SPK ? "SPEAKER" : v == OUT_LINE ? "HEADPHONES, LINE" : plat_headphones() < 0 ? "AUTO" : out_spk() ? "AUTO: SPEAKER" : "AUTO: PLUGGED IN"); break; default: cat(t, v ? "ON (USB)" : "OFF"); break;
    }
}
static void menu_move(int32_t d)
{
    cl_n = 0;
    ui.menu = (uint8_t)((ui.menu + NMENU * 8 + d) % NMENU);
    if (ui.menu < ui.menu_top) ui.menu_top = ui.menu;
    if (ui.menu > ui.menu_top + 7u) ui.menu_top = (uint8_t)(ui.menu - 7u);
}
static void menu_leave(void)             /* the settings are kept by themselves, when nothing plays: a save holds the sound */
{
    if (ui.set_dirty && !playing && plat_store_save(OBJ_SET, &set, sizeof set) == 0)
        ui.set_dirty = 0;
}

/* ------------------------------------------------------------------ keys --- */
/* SEL + one track held + another tapped: the second is possessed by the first. It takes over its rhythm, strikes, slides and
 * length, and keeps its own sound and its own notes, one after another */
static void possess(uint32_t a, uint32_t b)
{
    static scene_t s;
    const trk_t *f = &cur.t[a];
    trk_t *k = &s.t[b];
    int8_t own_[16];
    uint32_t i, n = 0, j = 0;
    char m[24] = "";
    undo_mark(1u << b);
    *k = cur.t[b];
    for (i = 0; i < k->len; i++) if (k->vel[i]) own_[n++] = k->note[i];
    if (!n) own_[n++] = 0;
    k->len = f->len;
    for (i = 0; i < 16u; i++) {
        k->vel[i] = f->vel[i];
        k->note[i] = f->vel[i] ? own_[j++ % n] : 0;
    }
    k->on = 1;
    k->pat = 8;
    give_soon(&s, 1u << b);
    ev.base.t[b] = *k;
    ev.held[b] = 1;
    ui.sel = (uint8_t)b;
    ui.dirty = 1;
    cat(m, TNAME[a]); cat(m, " > "); cat(m, TNAME[b]);
    app_say(m, "");
}
static void trk_toggle(uint32_t w)       /* (of a track that has not flowed in yet, the old one falls silent and the new one stays so) */
{
    cur.t[w].on ^= 1u;
    /* (the lit name and the knobs stay where they are: tracks go out and in all the time while one plays) */
    if (pend >> w & 1u)
        nxt.t[w].on = cur.t[w].on;
    ev.base.t[w].on = cur.t[w].on;
    melt[w].on = cur.t[w].on;            /* (it may be just melting into another) */
    ev.held[w] = 1;
    app_say(TNAME[w], cur.t[w].on ? "ON" : "OFF");
    if (!playing && cur.t[w].on) live(w, 0);
    ui.dirty = 1;
}
static void mode_to(uint32_t m);
static void mel_sync(void);
/* The pages of a track are its tabs, in this order, and how many it has: a kick has no melody. They stand as squares beside its name */
static uint32_t tabs_of(uint32_t t) { return melodic(t) ? 6u : t == T_PERC ? 5u : 3u; }
static uint32_t tab_mode(uint32_t t, uint32_t i) { static const uint8_t M[5] = {M_CARD, M_STEPS, M_MELODY, M_LOOP, M_HAND}; return i + 1u >= tabs_of(t) ? (uint32_t)M_TFX : t == T_PERC && i == 3u ? (uint32_t)M_HAND : M[i]; }      /* its own effects are the last */
static uint32_t page_now(void) { return ui.mode == M_MELODY && ui.hand ? (uint32_t)M_HAND : ui.mode; }
static int32_t tab_now(void) { uint32_t i; for (i = 0; i < tabs_of(ui.sel); i++) if (tab_mode(ui.sel, i) == page_now()) return (int32_t)i; return -1; }
/* SEL + white 1-8, from anywhere: that track. From LIVE its sound opens; pressed again: its next tab. Another track: the same tab, if
 * it has one. The effects' page only takes note whose effects they are */
/* another sound, or another track: it slides in from the side the knob is turned to. While one leafs through them quickly each just stands there */
static void comes(int32_t e)
{
    uint32_t now = plat_ms();
    ui.brz = now - ui.brz_t > 300u ? (e > 0 ? 1.0f : -1.0f) : 0.0f;
    ui.brz_t = now;
}
static void go_track(uint32_t w)
{
    uint32_t a, same = ui.sel == w;
    int32_t tab = tab_now();
    ui.sel_used = 1;
    ui.learnt |= 32u;
    for (a = 0; a < 8u; a++) if (a != w && (ui.keys >> WK[a] & 1u)) { possess(a, w); return; }
    ui.sel = (uint8_t)w;
    ui.cursor = 0;
    ui.crow = 0;
    ui.aud = 0;
    ui.pick = 0;
    ui.brz = 0.0f;                       /* (the page opens by itself: that is enough) */
    if (ui.mode == M_FXK) { app_say(TNAME[w], ""); return; }
    ui.rec = arp_rec = 0;
    if (tab < 0) tab = 0;
    else if (same) tab = (tab + 1) % (int32_t)tabs_of(w);
    else if (ui.mode == M_TFX) tab = (int32_t)tabs_of(w) - 1;
    else if (tab + 1 >= (int32_t)tabs_of(w)) tab = 0;
    if (page_now() != tab_mode(w, (uint32_t)tab)) mode_to(tab_mode(w, (uint32_t)tab));
    else if (ui.mode == M_MELODY) mel_sync();
    else if (ui.mode == M_LOOP) midi_trk = ui.sel;
    if (same && tab) return;      /* (it is heard when it is first called) */
    if (!playing) live(w, 0);
}
static void live_key(uint32_t w)         /* white key w on LIVE */
{
    static scene_t s;
    if (ui.btn >> B_SEL & 1u) {          /* SEL: 1-8 the track's page, 9-16 the scenes A-H */
        ui.sel_used = 1;
        if (w < 8u) go_track(w);
        else {
            uint32_t a;
            for (a = 8; a < 16u; a++) if (a != w && (ui.keys >> WK[a] & 1u)) { chain_key(a - 8u, w - 8u); return; }
            CHAIN = 0;
            scene_to(w - 8u);
        }
        return;
    }
    ui.learnt |= w < 8u ? 1u : 2u;
    if (w < 8u && !playing && cur.t[w].on) {      /* nothing plays: a key lets its track be heard, and never silences it unseen */
        ui.sel = (uint8_t)w;
        live(w, 0);
        app_say(TNAME[w], "");
        ui.mute_t = plat_ms() | 1u;
        ui.mute_k = (uint8_t)w;
        return;
    }
    if (w < 8u) {
        trk_toggle(w);
        return;
    }
    undo_mark(1u << ui.sel);
    s.t[ui.sel] = cur.t[ui.sel];
    pat_load(&s.t[ui.sel], ui.sel, w - 8u);
    s.t[ui.sel].on = 1;
    give_soon(&s, 1u << ui.sel);
    ev.base.t[ui.sel] = s.t[ui.sel];
    ev.held[ui.sel] = 1;
    say_num(TNAME[ui.sel], (int32_t)w - 7);
    if (!playing) live(ui.sel, 0);
}

static void write_note(uint32_t tr, int32_t deg)      /* REC: the nearest step, or the cursor's */
{
    trk_t *k = own(tr);
    uint32_t at, f;
    if (!ui.held_used) {                 /* one undo for the whole take */
        undo_mark(1u << tr);
        ui.held_used = 1;
    }
    if (playing) {
        f = plat_lock();
        at = (tpos[tr] + k->len - 1u) % k->len;
        if (!half)
            at = tpos[tr] % k->len;      /* the second half of a step: it was meant for the next */
        if (half || ui.mode == M_MELODY)
            live(tr, deg);               /* heard at once; or by the step itself, a moment later (not on MELODY: there the held keys silence the steps) */
        k->vel[at] = 2;
        k->note[at] = note_fit(deg);
        plat_unlock(f);
    } else {
        live(tr, deg);
        k->vel[ui.cursor % k->len] = 2;
        k->note[ui.cursor % k->len] = note_fit(deg);
        ui.cursor = (uint8_t)((ui.cursor + 1u) % k->len);
    }
    k->on = 1;
    k->pat = 8;
    ev_touch(tr);
    ui.dirty = 1;
}

static void steps_black(uint32_t b)      /* black key b on STEPS */
{
    trk_t *k = &cur.t[ui.sel];
    uint8_t was, snd;
    if (b < 8u) {
        ui.sel = (uint8_t)b;
        ui.cursor = 0;
        app_say(TNAME[b], "");
        return;
    }
    undo_mark(1u << ui.sel);
    k = own(ui.sel);
    was = k->pat;
    snd = k->snd;
    if (b == 8u) {
        clear_trk(k);
        app_say("CLEAR", TNAME[ui.sel]);
    } else if (b == 9u) {
        static const char *const N[5] = {"BEATS", "OFFBEATS", "EIGHTHS", "GALLOP", "ALL"};
        fill_trk(k, ui.fill_n);
        app_say("FILL", N[ui.fill_n]);
        ui.fill_n = (uint8_t)((ui.fill_n + 1u) % 5u);
    } else {
        gen_trk(k, ui.sel, cur.style);
        app_say("RANDOM", "HOLD SAVE: BACK");
    }
    if (was >= LP0 && melodic(ui.sel)) { k->pat = was; k->snd = snd; k->len = 16; }      /* a bar of a loop: the loop stays */
    k->on = 1;
    ev_touch(ui.sel);
}

#include "loops.h"
/* the arpeggio belongs to the track it was gripped on: off the MELODY page nothing moves it elsewhere */
static void mel_sync(void) { arp_keys = ui.mel_keys; if (ui.mode == M_MELODY) { if (arp_trk != ui.sel) { arp_trk = ui.sel; mem_clear(); } midi_trk = ui.sel; } }
/* two pages, one engine: ARP plays only arpeggios, KEYS only what the hands do, and each remembers its own. An arpeggio left on with SEL
 * goes on under the page of the keys until a key is struck there: leafing through the pages changes nothing that sounds */
static void hand_see(void)
{
    if (by_hand()) ui.hand_was = pj.arp_mode; else ui.arp_was = pj.arp_mode;
    if (ui.mode != M_MELODY) return;
    if (!ui.hand && by_hand()) pj.arp_mode = ui.arp_was ? ui.arp_was : (uint8_t)AR_UP;
    else if (ui.hand && !by_hand() && !ui.mel_keys) pj.arp_mode = ui.hand_was;
}
static uint32_t keys_white(void) { uint32_t i, m = 0; for (i = 0; i < 16u; i++) m |= (ui.keys >> WK[i] & 1u) << i; return m; }
static void mel_white(uint32_t w, int down)
{
    if (down) {
        if (ui.hand && !by_hand()) { ui.mel_hold = 0; ui.mel_keys = 0; }      /* the hand takes over from the arpeggio left on */
        hand_see();
        if (ui.mel_hold && !(ui.keys & 0x7FFFFFFu)) ui.mel_keys = 0;   /* held: a new grip replaces the last */
        ui.mel_keys |= 1u << w;
        if (by_hand()) {
            hand_deg = (int8_t)((int32_t)w + arp_base);
            mel_sync();
            if (ui.rec) write_note(ui.sel, (int32_t)w + arp_base);
            else live_(ui.sel, (int32_t)w + arp_base, ui.sel != T_PERC && (keys_white() & ~(1u << w)));      /* over a key still down: it slides there */
            ui.mel_last = (uint8_t)w;
        } else if (ui.rec && !ui.held_used) {
            undo_mark(1u << ui.sel);
            (void)own(ui.sel);
            ui.held_used = 1;
        }
    } else if (!ui.mel_hold) {
        ui.mel_keys &= ~(1u << w);
        if (by_hand() && w == ui.mel_last && ui.mel_keys && ui.sel != T_PERC) {      /* a trill: back to the highest still held */
            for (ui.mel_last = 15; !(ui.mel_keys >> ui.mel_last & 1u); ui.mel_last--) {}
            hand_deg = (int8_t)((int32_t)ui.mel_last + arp_base);
            if (!ui.rec && !pj.rep) live_(ui.sel, hand_deg, 1);      /* (REPEAT: its next strike) */
        }
    }
    mel_sync();
}
static void mel_black(uint32_t b)
{
    if (b < 4u) {
        ui.sel = MTRK[b];
        app_say(TNAME[ui.sel], "");
        if (ui.mode == M_LOOP) midi_trk = ui.sel; else mel_sync();
    } else {                             /* the harmony: the whole band moves, on the next beat */
        prog_want = (int8_t)(b - 4u);
        ev.prog_user = (uint8_t)(b > 4u);
        app_say("HARMONY", ROMAN[b - 4u]);
        if (!playing) prog = prog_want;
    }
}

static int drops_on(void);
static int pads_on(void) { return ui.mode == M_FXP || (ui.btn >> B_FX & 1u); }
static uint32_t drops_two(void) { return (ui.btn >> B_SEL & 1u) || (ui.mode == M_FXP ? ui.bank : ui.hbank) == 2u ? 8u : 0u; }      /* the second eight: a page of their own (up to 1.12 only under SEL, and nobody found them) */
static int drops_on(void) { return ui.mode == M_FXP ? ui.bank : (ui.btn >> B_FX & 1u) && ui.hbank; }      /* the pads show the drops */
static int32_t pad_of(uint32_t key)      /* the effect a key holds on the pads */
{
    uint32_t i;
    for (i = 0; i < 11u; i++) if (BK[i] == key) return (int32_t)i;
    for (i = 0; i < 16u; i++) if (WK[i] == key) return (int32_t)(NFXB + i);
    return -1;
}
#define TAP_MS 260u
/* OCT held on the melody pages: the whole tone of the track rides an octave up or down, and comes back when it is let go. Worked
 * out anew at every pass from what is held, so nothing can stay bent */
static void bend_pass(uint32_t now)
{
    static uint32_t told;
    int32_t r = syn_row(ui.sel), d = 0, i;
    if ((ui.mode == M_MELODY || ui.mode == M_LOOP) && melodic(ui.sel) && !(ui.btn >> B_SEL & 1u)) {
        if ((ui.btn >> B_OCTUP & 1u) && now - ui.down_t[B_OCTUP] > 90u) d += 12;
        if ((ui.btn >> B_OCTDN & 1u) && now - ui.down_t[B_OCTDN] > 90u) d -= 12;
    }
    for (i = 0; i < 5; i++) bend_to[i] = (int8_t)(i == r ? d : 0);
    if (!d) told = 0;
    else {
        ui.touched = now;
        if (!told && now - ui.down_t[d > 0 ? B_OCTUP : B_OCTDN] >= TAP_MS) { told = 1; app_say(d > 0 ? "BENDS UP" : "BENDS DOWN", ""); }
    }
}
static void mode_to(uint32_t m);
static void start_empty(void);
/* ---- SEQ held: the chosen track's own table. White 1-8 turn its pattern over, 9-16 give it an effect of its own (again: off),
 * black 1-8 choose another track, then CLEAR, DICE, and the whole sheet empty */
static const char *const TOOL[8][2] = {{"BACK", "WARD"}, {"SLIDE", "<"}, {"SLIDE", ">"}, {"TWICE", "FAST"}, {"HALF", "FAST"}, {"THIN", "OUT"}, {"ROLL", "ONE"}, {"MAY", "BE"}};
static int trk_table(void) { return ui.btn >> B_SEQ & 1u; }
static int dice_held(void);
static void dice(int d, int32_t w);
static void tool_on(uint32_t w, uint8_t *vel, int8_t *note, uint32_t l)      /* .. on these steps, l of them */
{
    static struct { uint8_t vel[64]; int8_t note[64]; } o;
    uint32_t i, n = 0, any = 0;
    for (i = 0; i < l; i++) { o.vel[i] = vel[i]; o.note[i] = note[i]; }
    for (i = 0; i < l && w <= 4u; i++) {
        uint32_t from = w == 0u ? (l - i) % l : w == 1u ? (i + 1u) % l : w == 2u ? (i + l - 1u) % l : w == 3u ? 2u * i % l : i / 2u;
        vel[i] = w == 4u && (i & 1u) ? 0 : o.vel[from];      /* backward: the first step stays the first */
        note[i] = o.note[from];
    }
    if (w == 5u) {                       /* every other of the soft ones goes; when none is left, of all but the first */
        for (i = 0; i < l; i++) any |= (vel[i] & 3u) == 1u;
        for (i = 0; i < l; i++) if (vel[i] && (any ? (vel[i] & 3u) == 1u : i != 0u) && (n++ & 1u) == 0) vel[i] = 0;
    } else if (w == 6u) {                /* one step, by chance, is struck two to four times */
        for (i = 0; i < l; i++) n += vel[i] != 0;
        if (n) for (n = (uint32_t)rnd((int32_t)n), i = 0; i < l; i++) if (vel[i] && n-- == 0) { vel[i] = (uint8_t)((vel[i] & 0xE7u) | (1u + (uint32_t)rnd(3)) << 3); break; }
    } else if (w == 7u) {                /* the soft ones sound every other time, by chance; again: always */
        for (i = 0; i < l; i++) any |= vel[i] >> 5;
        for (i = 0; i < l; i++) if (any) vel[i] &= 0x1Fu; else if ((vel[i] & 3u) == 1u) vel[i] |= 2u << 5;
    }
}
static void trk_tool(uint32_t w)
{
    int lp = ui.mode == M_STEPS ? -1 : lp_of(ui.sel);      /* (STEPS shows one bar of a loop: there only that bar) */
    if (lp >= 0 && pj.lp[lp].used) {
        loop_t *q = &pj.lp[lp];
        lp_keep((uint32_t)lp);
        tool_on(w, q->vel, q->note, lp_len(q));
        MOTIF(q) = 0;
        lp_rev++;
    } else {
        trk_t *k;
        undo_mark(1u << ui.sel);
        k = own(ui.sel);
        tool_on(w, k->vel, k->note, k->len);
        if (k->pat < LP0) k->pat = 8;
        ev_touch(ui.sel);
    }
    ui.dirty = 1;
    { char m[16] = ""; cat(m, TOOL[w][0]); if (w != 0u && w != 7u) cat(m, " "); cat(m, TOOL[w][1]); app_say(m, ""); }
}
static void trk_ins(uint32_t e)                    /* an effect of the track's own; the one that is on: off */
{
    ins[ui.sel] = ins[ui.sel] == e ? IN_OFF : (uint8_t)e;
    ui.dirty = 1;
    app_say(INAME[e], ins[ui.sel] ? "ON" : "OFF");
    if (!playing) live(ui.sel, 0);
}
static void after_plan(void);
static void vox_say(void);
static uint8_t af_, af_vox, af_scene, af_busy, af_seen, af_bpm; static uint32_t vox_last;      /* what comes after a landing (AF_*); a voice before each; the scene it goes to + 1; it is laid out, for which landing; the tempo it began at */
enum { AF_SAME, AF_KICK, AF_BASS, AF_DRUMS, AF_ALL, AF_SCENE, AF_HALF, AF_BARE, AF_PUSH, NAF };
static const char *const AFN[NAF] = {"AS IT WAS", "A NEW KICK", "A NEW BASS", "NEW DRUMS", "A NEW GROOVE", "THE NEXT SCENE", "HALF THE BEAT", "KICK AND BASS", "FASTER"};
static void trk_key(uint32_t key)
{
    uint32_t i;
    ui.seq_used = 1;
    for (i = 0; i < 16u; i++)
        if (WK[i] == key) {
            if (i < 8u) { trk_tool(i); return; }
            trk_ins(i - 7u);
            return;
        }
    for (i = 0; i < 11u; i++)
        if (BK[i] == key) {
            if (i < 8u) {
                ui.sel = (uint8_t)i;
                ui.cursor = 0;
                if (ui.mode == M_MELODY) { if (melodic(i) || i == T_PERC) mel_sync(); else mode_to(M_STEPS); }
                if (ui.mode == M_LOOP && !melodic(i)) mode_to(M_STEPS);
                app_say(TNAME[i], "");
            } else if (i == 10u) start_empty();
            else steps_black(i == 8u ? 8u : 10u);
            return;
        }
}
#include "shelf.h"
static uint32_t slot_ms(uint32_t i) { return ui.shelf ? 900u : slot_hd[i].used && set.slot != i + 1u ? 1500u : 700u; }     /* held this long: saved there; longer over somebody else's */
static void key_down(uint32_t key)
{
    uint32_t i;
    if (trk_table()) { trk_key(key); return; }
    if (ui.full && ui.mode == M_LIVE && (ui.btn >> B_SEL & 1u) && !pads_on() && key == WK[12]) {      /* the hidden ones (myth.h) */
        static const char *const N[4] = {"", "KUKULKAN", "CAMAZOTZ", "HERO TWINS"}; static uint32_t hold; static uint8_t n;
        if (hold != ui.down_t[B_SEL]) { hold = ui.down_t[B_SEL]; n = 0; }
        ui.sel_used = 1;
        if (++n >= 3u) { n = 2; myth_ = (myth_ + 1) & 3; if (myth_) app_say(N[myth_], ""); ui.dirty = 1; }
        return;
    }
    if (ui.mode == M_TFX && dice_held() < 0 && !pads_on() && !(ui.btn & (1u << B_SAVE | 1u << B_SEL))) {      /* white 1-8: the effect, again: off; black 1-8: its patterns */
        for (i = 0; i < 8u; i++) if (WK[i] == key) { ui.seq_used = 1; trk_ins(i + 1u); }
        for (i = 0; i < 8u; i++) if (BK[i] == key) live_key(8u + i);
        return;
    }
    if (dice_held() >= 0) {
        for (i = 0; i < 8u; i++) if (WK[i] == key) { ui.dice_used = 1; dice(dice_held(), (int32_t)i); }
        return;
    }
    if (key == BK[10] && (pads_on() || ui.mode == M_LIVE || ui.mode == M_FXK)) ui.drop_dn = 1;
    if (ui.btn >> B_SAVE & 1u)               /* SAVE + a white key: that slot, at once */
        for (i = 0; i < 16u; i++)
            if (WK[i] == key) {
                if (ui.mode != M_SLOTS || ui.shelf) mode_to(M_SLOTS);
                ui.acted |= 1u << B_SAVE;
                ui.slot_key = (uint8_t)i;
                ui.slot_t = plat_ms();
                ui.slot_done = 0;
                return;
            }
    if (drops_on()) for (i = 0; i < 10u; i++) if (BK[i] == key) {      /* the black ones: what it lands in; the radio */
        ui.fx_used = 1;
        if (i < 9u) { af_ = (uint8_t)i; app_say("AFTER:", AFN[i]); }
        else if (ui.btn >> B_SEL & 1u) { af_vox ^= 1u; ui.sel_used = 1; app_say("VOICE BEFORE A DROP", af_vox ? "ON" : "OFF"); }
        else vox_say();
        return;
    }
    if (drops_on()) for (i = 0; i < 16u; i++) if (WK[i] == key) {      /* 1-8 a drop, 9-12 a single sound, 13-16 how long a drop takes */
        static const uint8_t L[4] = {0, 1, 2, 4};
        static const char *const N[4] = {"WHEN YOU LET GO", "IN ONE BAR", "IN TWO BARS", "IN FOUR BARS"};
        ui.fx_used = 1; ui.gs_was = ui.gs_run;
        if (i >= 12u) { ui.gs_len = L[i - 12u]; app_say("LANDS", N[i - 12u]); }
        else if (i >= 8u) os_req |= (uint8_t)(1u << (i - 8u));
        else if (!playing) app_say("PRESS PLAY FIRST", "");
        else if (ui.gs_run) ui.gs_run = 0; else ui.gs_b = (uint8_t)drops_two();      /* (SEL held: the second eight) it runs by itself: any of the eight lets it go now */
        if (i < 8u && ui.btn >> B_SEL & 1u) ui.sel_used = 1;
        if (i < 8u && playing && ui.gs_len && !ui.gs_was) { ui.gs_run = (uint8_t)(i + 1u + ui.gs_b); ui.gs_seen = gs_done; ui.gs_land = bar_live + ui.gs_len + (step_no >= 8u); }
        return;
    }
    if (pads_on()) {                         /* every key an effect; with SEL it stays until pressed again */
        int32_t e = pad_of(key);
        ui.fx_used = 1;
        if ((FX_STUTS | FX_ROLLS | 1u << FX_TAPE | 1u << FX_TAPE2 | 1u << FX_DROP) >> e & 1u) {      /* those that loop, roll or stop the sound live only under a finger */
            if (ui.btn >> B_SEL & 1u) { ui.sel_used = 1; app_say("HOLD THIS ONE", ""); }
        } else if (ui.latch >> e & 1u) {         /* on already: any press lets it go */
            ui.latch &= ~(1u << e);
            ui.sel_used = 1;
            app_say(FXNAME[e], "OFF");
        } else if (ui.btn >> B_SEL & 1u) {
            ui.latch ^= 1u << e;
            ui.sel_used = 1;
            app_say(FXNAME[e], ui.latch >> e & 1u ? "STAYS" : "OFF");
        }
        return;
    }
    for (i = 0; i < 11u; i++)
        if (BK[i] == key) {
            if (ui.mode == M_STEPS || (ui.mode == M_CARD && i >= 8u)) steps_black(i);
            else if (ui.mode == M_CARD) live_key(8u + i);
            else if (ui.mode == M_LOOP) lp_black(i);
            else if (ui.mode == M_MELODY) mel_black(i);
            else if (ui.mode == M_LIVE || ui.mode == M_FXK) app_say(FXNAME[i], "");
            return;
        }
    for (i = 0; i < 16u; i++)
        if (WK[i] == key) {
            if ((ui.btn >> B_SEL & 1u) && ui.mode != M_SLOTS && (i < 8u || ui.mode == M_CARD || ui.mode == M_TFX)) {
                live_key(i);
            } else if (ui.mode == M_MENU) {
                if (i < NMENU) { ui.menu = (uint8_t)i; menu_move(0); }
            } else if (ui.mode == M_SLOTS && ui.shelf && i >= 8u) {      /* the other eight try the sound */
                live(ui.sel, (int32_t)i - 8);
            } else if (ui.mode == M_SLOTS) {       /* decided on release, or when held long enough */
                ui.slot_key = (uint8_t)i;
                ui.slot_t = plat_ms();
                ui.slot_done = 0;
            } else if (ui.mode == M_LOOP) {
                lp_white(i);
            } else if (ui.mode == M_MELODY) {
                mel_white(i, 1);
            } else if (ui.mode == M_STEPS && ui.rec) {
                write_note(ui.sel, ui.sel == T_KICK || ui.sel == T_HAT || ui.sel == T_CLAP ? 0 : (int32_t)i);
            } else if (ui.mode == M_STEPS) {
                (void)own(ui.sel);
                ui.held_step = (uint8_t)i;     /* on release: a step held for its note is not switched off */
                ui.held_used = 0;
                ui.st_dn |= (uint16_t)(1u << i);
                ui.st_used &= (uint16_t)~(1u << i);
                if (i < cur.t[ui.sel].len && !cur.t[ui.sel].vel[i]) {
                    undo_mark(1u << ui.sel);
                    ui.st_used |= (uint16_t)(1u << i);
                    cur.t[ui.sel].vel[i] = (uint8_t)((i & 3u) == 0 || (i & 3u) == 2u ? 2 : 1);
                    cur.t[ui.sel].on = 1;
                    if (cur.t[ui.sel].pat < LP0) cur.t[ui.sel].pat = 8;
                    ev_touch(ui.sel);
                    ui.held_used = 1;
                }
            } else if (ui.mode == M_CARD) {      /* the sound's page: the keys try it */
                live_(ui.sel, (int32_t)i, syn_row(ui.sel) >= 0 && ui.sel != T_PERC && ui.aud);
                ui.aud |= 1u << i;
            } else if (ui.mode == M_LIVE || ui.mode == M_FXK) {
                live_key(i);
            }
            return;
        }
}
static void key_up(uint32_t key)
{
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (WK[i] == key) ui.aud &= ~(1u << i);
    if (ui.mode == M_SLOTS && ui.slot_key < NSLOT && WK[ui.slot_key] == key) {
        if (!ui.slot_done && ui.shelf) {
            if (shelf_.s[ui.sel][ui.slot_key & 7u].used) shelf_take(ui.slot_key & 7u); else shelf_save(ui.slot_key & 7u);
        } else if (!ui.slot_done) {
            if (slot_hd[ui.slot_key].used) slot_load(ui.slot_key);
            else slot_save(ui.slot_key);
        }
        ui.slot_key = 255;
    }
    if (ui.mode == M_MELODY || ui.mel_keys)
        for (i = 0; i < 16u; i++)
            if (WK[i] == key && (ui.mel_keys >> i & 1u))
                mel_white(i, 0);
    if (ui.mode != M_STEPS || ui.rec) return;
    for (i = 0; i < 16u; i++)                /* each finger its own step */
        if (WK[i] == key && (ui.st_dn >> i & 1u)) {
            ui.st_dn &= (uint16_t)~(1u << i);
            if (ui.held_step == i && ui.held_used) ui.st_used |= (uint16_t)(1u << i);
            if (!(ui.st_used >> i & 1u) && i < cur.t[ui.sel].len) {
                undo_mark(1u << ui.sel);
                own(ui.sel)->vel[i] = 0;
                if (cur.t[ui.sel].pat < LP0) cur.t[ui.sel].pat = 8;
                ev_touch(ui.sel);
            }
            if (ui.held_step == i) { ui.held_step = 255; ui.knob_t = 0; }      /* the knobs are the track's again: none of them is hot */
        }
}

static void mode_to(uint32_t m)
{
    uint32_t hand = m == M_HAND;
    if (hand) m = M_MELODY;
    if (ui.mode == M_MENU && m != M_MENU) menu_leave();
    if (ui.mode == M_MELODY && m != M_MELODY && !ui.mel_hold) { ui.mel_keys = 0; mel_sync(); }
    ui.mode = (uint8_t)m;
    ui.hand = (uint8_t)hand;
    ui.crow = 0;
    if (m != M_FXP) ui.gh_rec = 0; else ui.bank = 0;
    ui.held_step = 255;
    ui.st_dn = 0;
    ui.slot_key = 255;
    ui.full = 0;
    if (m == M_SLOTS) { slots_read(); ui.shelf = 0; }
    ui.latch &= ~(1u << FX_DROP);
    if (m == M_LOOP) { if (!melodic(ui.sel)) ui.sel = T_STAB; midi_trk = ui.sel; }
    if (m == M_MELODY) {
        if (ui.mel_hold && ui.mel_keys) ui.sel = arp_trk;      /* back to the track that is held */
        if (!melodic(ui.sel) && ui.sel != T_PERC) ui.sel = T_STAB;
        ui.learnt |= 4u;
        hand_see();
        mel_sync();
    }
}

static void start_empty(void)            /* a clean sheet: the sounds stay, every step goes; nothing is added unasked */
{
    static scene_t s;
    uint32_t t;
    undo_mark(ALL8);
    s = ev.base;
    for (t = 0; t < NT; t++) {
        s.t[t].snd = cur.t[t].snd;
        clear_trk(&s.t[t]);
        s.t[t].on = 1;
    }
    ev_theme(&s);
    for (t = 0; t < NT; t++) ev.held[t] = 1;
    {                                    /* at once, not on the bar: it is a new start */
        uint32_t f = plat_lock();
        pend = pend_soon = 0;
        for (t = 0; t < NT; t++) cur.t[t] = s.t[t];
        plat_unlock(f);
    }
    mode_to(M_STEPS);
    app_say("VOID: BUILD IT", "");
}
/* anything that colours the whole sound: a pad left on, or one of the FX page's knobs away from rest */
static void ghost_off(void)
{
    uint32_t i, f = plat_lock();
    for (i = 0; i < 64u; i++) gh[i] = 0;
    gh_any = gh_on = 0;
    plat_unlock(f);
}
static void ghost_pass(uint32_t held, uint32_t keys)      /* once a pass, while it listens: the pads held go down under the playhead; begun on the nearest step, whole steps */
{
    static uint32_t was, from[NFX];
    uint32_t e, f, at, now_;
    if (!ui.gh_rec) { was = held; return; }
    if (!playing) { was = held; return; }
    f = plat_lock();
    at = bar_no * 16u + step_no;         /* the nearest step (half a step early it is the next one already) */
    now_ = at - (half ? 0u : 1u);        /* the one that sounds */
    plat_unlock(f);
    held &= keys & ~(1u << FX_DROP);
    for (e = 0; e < NFX; e++) {
        if (!(held >> e & 1u)) continue;
        if (!(was >> e & 1u)) { from[e] = at; gh[at & 63u] |= 1u << e; }
        else if ((int32_t)(now_ - from[e]) >= 0 && now_ - from[e] < 64u) gh[now_ & 63u] |= 1u << e;
        gh_any |= 1u << e;
        ui.touched = plat_ms();
    }
    was = held;
}
static int fx_colour(void) { return ui.latch || gh_any || hands_of(8) || hands_of(9) || pj.fx[FP_FILTER] != 50u || pj.fx[FP_PHASER] || pj.fx[FP_CRUSH] || pj.fx[FP_DRIVE] || pj.trip || opt(FP_TARGET, NMT); }
static void fx_rest(void)
{
    ui.latch = 0;
    ghost_off();
    ui.gh_rec = 0;
    { uint32_t w; for (w = 32; w < NHT; w++) hand_off(w); }
    pj.trip = 0;
    pj.fx[FP_FILTER] = 50;
    pj.fx[FP_PHASER] = pj.fx[FP_CRUSH] = pj.fx[FP_DRIVE] = pj.fx[FP_TARGET] = 0;
    ui.dirty = 1;
}
/* THE FOUR DICE: what do you want to be new? ENV the whole groove, LFO the melody, EDIT the drums, GLO the sounds; the rest plays on. Tapped, it is
 * thrown, and comes on the beat. Held, the first eight white keys say which: a style, a kind of melody, the drums of a style, one track's sound.
 * SEL + ENV: a new part for the chosen track alone */
enum { DI_GROOVE, DI_MELODY, DI_DRUMS, DI_SOUNDS };
static int dice_btn(uint32_t b) { return b == B_ENV ? DI_GROOVE : b == B_LFO ? DI_MELODY : b == B_EDIT ? DI_DRUMS : b == B_GLO ? DI_SOUNDS : -1; }
static int dice_held(void) { uint32_t b; for (b = 0; b < NB; b++) if ((ui.btn >> b & 1u) && dice_btn(b) >= 0) return dice_btn(b); return -1; }
static void new_melody(int32_t kind)               /* kind -1: one that suits the style */
{
    static scene_t s;
    uint32_t t = ui.sel, m, i, n = 8;
    trk_t *k;
    char w[24] = "";
    if (t != T_ACID && t != T_STAB) t = cur.t[T_STAB].on ? T_STAB : cur.t[T_ACID].on ? T_ACID : T_STAB;      /* the chosen one, if it sings; else who leads */
    if (cur.t[t].pat >= LP0) {                     /* it plays a loop: the melody goes into that one, or into an empty one */
        uint32_t was = ui.sel;
        int l = cur.t[t].pat - LP0;
        ui.sel = (uint8_t)t;
        m = kind >= 0 ? (uint32_t)kind * 8u + rnd(8) : motif_for(t, cur.style, rnd(32));
        lp_motif((int32_t)m + 1 - (pj.lp[l].used && MOTIF(&pj.lp[l]) ? (int32_t)MOTIF(&pj.lp[l]) : 0));
        ui.sel = (uint8_t)was;
    } else {
        undo_mark(1u << t);
        s.t[t] = cur.t[t];
        k = &s.t[t];
        do m = kind >= 0 ? (uint32_t)kind * 8u + rnd(8) : motif_for(t, cur.style, rnd(32)); while (ui.last_m == m + 1u && --n);      /* never the same twice running */
        ui.last_m = (uint8_t)(m + 1u);
        clear_trk(k);
        compose(m, k->vel, k->note, 1);
        if (t == T_STAB) for (i = 0; i < 16u; i++) k->vel[i] &= 3u;
        k->len = 16; k->on = 1; k->pat = 8;
        give_soon(&s, 1u << t);
        ev.base.t[t] = *k;
        ev.held[t] = 1;                            /* it was asked for: the evolution leaves it */
        if (!playing) for (i = 0; i < 16u; i++) if (k->vel[i]) { live(t, k->note[i]); break; }
    }
    cat(w, TNAME[t]); cat(w, ": "); cat(w, KIND[m / 8u & 7u]);
    app_say(w, "");
    ui.dirty = 1;
}
/* chance that is heard: of several throws the one farthest from what plays (a new beat that is the old one but for a single hit is taken for a button that does nothing) */
static uint32_t trk_far(const trk_t *a, const trk_t *b)
{
    uint32_t i, n = a->len != b->len;
    for (i = 0; i < 16u; i++) n += (a->vel[i] != 0) != (b->vel[i] != 0) || (a->vel[i] && a->note[i] != b->note[i]);
    return n;
}
static void gen_far(trk_t *k, uint32_t t, uint32_t style)
{
    trk_t a = *k, best = *k;
    uint32_t i, n, m = 0, enough = t == T_KICK ? 2u : t == T_DRONE ? 1u : 4u;
    for (i = 0; i < 7u; i++) {
        *k = a;
        gen_trk(k, t, style);
        n = trk_far(&cur.t[t], k) + 1u;
        if (n > m) { m = n; best = *k; }
        if (n > enough) break;
    }
    *k = best;
}
static void new_drums(uint32_t style)
{
    static const uint8_t D[4] = {T_KICK, T_HAT, T_CLAP, T_PERC};
    static scene_t s;
    uint32_t i, m = 0;
    for (i = 0; i < 4u; i++) m |= 1u << D[i];
    undo_mark(m);
    s = ev.base;
    for (i = 0; i < 4u; i++) {
        uint8_t on = cur.t[D[i]].on, snd = cur.t[D[i]].snd;
        gen_far(&s.t[D[i]], D[i], style);
        s.t[D[i]].on = on; s.t[D[i]].snd = snd;    /* (the sounds have a die of their own) */
        ev.base.t[D[i]] = s.t[D[i]];
        ev.held[D[i]] = 0;
    }
    give_soon(&s, m);
    app_say("DRUMS:", STYLE[style & 7u]);
    ui.dirty = 1;
}
static void new_sounds(uint32_t mask)              /* the notes stay */
{
    uint32_t t, last = 0, f;
    undo_mark(mask);
    for (t = 0; t < NT; t++) {
        uint32_t n = 12, w = cur.t[t].snd, v = w;
        if (!(mask >> t & 1u)) continue;
        if (mask == ALL8) while (--n && v == w) v = pick(SOUNDS[cur.style & 7u][t]);      /* all of them: such as suit the style; one alone: any */
        else while (v == w) v = rnd(NSND);
        f = plat_lock();
        cur.t[t].snd = ev.base.t[t].snd = (uint8_t)v;
        if (pend >> t & 1u) nxt.t[t].snd = (uint8_t)v;
        plat_unlock(f);
        last = t;
    }
    if (mask == ALL8) app_say("NEW SOUNDS", ""); else { ui.sel = (uint8_t)last; app_say(TNAME[last], snd_name_of(last, cur.t[last].snd)); }
    if (!playing) live(last, 0);
    ui.dirty = 1;
}
/* SEL + LFO, SEL + EDIT: not a new one, the same a little otherwise; pressed again it goes on from there, step by step away from where it began */
static void mutate(uint32_t mask)
{
    static scene_t s;
    uint32_t t, i, done = 0;
    for (t = 0; t < NT; t++) if ((mask >> t & 1u) && melodic(t) && lp_of(t) >= 0 && pj.lp[lp_of(t)].used) {      /* a loop: three of its notes lean, one of its steps comes or goes */
        loop_t *l;
        uint32_t f, n = lp_len(&pj.lp[lp_of(t)]), g, any = 0;
        lp_keep((uint32_t)lp_of(t));
        l = &pj.lp[lp_of(t)];
        f = plat_lock();
        for (i = 0; i < 60u && any < 3u; i++) if (l->vel[g = rnd(n)]) { l->note[g] = note_fit(l->note[g] + (chance(50) ? 1 : -1) * (int32_t)(1u + rnd(2))); any++; }
        g = rnd(n);
        if (g & 3u) { if (l->vel[g]) l->vel[g] = 0; else { l->vel[g] = 1; l->note[g] = l->note[(g + n - 1u) % n]; } }
        MOTIF(l) = 0;
        plat_unlock(f);
        lp_rev++;
        app_say(TNAME[t], "MUTATES");
        ui.dirty = 1;
        return;
    }
    undo_mark(mask);
    s = ev.base;
    for (t = 0; t < NT; t++) if (mask >> t & 1u) {
        s.t[t] = pend >> t & 1u ? nxt.t[t] : cur.t[t];
        vary_trk(&s.t[t], t, cur.style, t == T_KICK || t == T_CLAP ? 1u : melodic(t) ? 3u : 2u);
        if (s.t[t].pat < LP0) s.t[t].pat = 8;
        ev.base.t[t] = s.t[t];
        ev.held[t] = 1;
        done = t;
    }
    give_soon(&s, mask);
    app_say(mask & (mask - 1u) ? "DRUMS" : TNAME[done], mask & (mask - 1u) ? "MUTATE" : "MUTATES");
    if (!playing) live(done, 0);
    ui.dirty = 1;
}
#include "drift.h"
static const char *const GSN[16] = {"DROP", "THE KICK CLIMBS", "IT COILS UP", "IT DIVES", "IT DROWNS", "HALF SPEED", "IT CHOKES", "HUSH",
                                    "FAKE DROP", "THE FALL", "GALLOP", "THEY GATHER", "CLAP ROLL", "SPIN BACK", "SIREN", "IN THREES"};
/* A DROP AND WHAT IT LANDS IN. Laid out the moment it winds up, so that nothing is worked out on the one; SAVE held takes it back */
static void vox_say(void) { uint32_t i; do i = rnd(NVOX); while (i + 1u == vox_last); vox_last = i + 1u; vox_want = (uint8_t)(i + 1u); app_say(VOX[i].says, ""); ui.msg_until += 1600u; }
static uint8_t af_laid;                  /* what was laid out when it wound up: chosen anew on the way, a landing is the next drop's (up to 1.07 ALL, chosen while it wound up, landed in an empty groove) */
static void after_plan(void)
{
    uint32_t t, m = 0, st = cur.style & 7u, loops;
    af_laid = AF_SAME; af_scene = 0;
    if (af_ == AF_SAME || flow || mixing || (af_ == AF_PUSH && (ev.drop || ev_gest))) return;
    af_laid = af_;
    rs ^= plat_ms() * 2654435761u; if (!rs) rs = 1;
    af_bpm = pj.bpm; af_scene = 0;
    land_s = ev.base;
    if (af_ == AF_KICK || af_ == AF_BASS || af_ == AF_DRUMS) {
        m = af_ == AF_KICK ? 1u << T_KICK : af_ == AF_BASS ? 1u << T_BASS : 1u << T_HAT | 1u << T_CLAP | 1u << T_PERC;
        undo_mark(m);
        for (t = 0; t < NT; t++) if (m >> t & 1u) {
            uint8_t snd = cur.t[t].snd; uint32_t n = 9;
            land_s.t[t] = cur.t[t];
            gen_far(&land_s.t[t], t, st);
            if (af_ != AF_DRUMS) { while (--n && land_s.t[t].snd == snd) land_s.t[t].snd = pick(SOUNDS[st][t]); land_s.t[t].on = 1; }      /* another kick is another kick: its sound changes too */
            else { land_s.t[t].snd = snd; land_s.t[t].on = cur.t[t].on; }
        }
    } else if (af_ == AF_ALL) {
        undo_mark(ALL8);
        loops = groove_new(&land_s, st);
        for (t = 0; t < NT; t++) if (loops >> t & 1u) land_s.t[t] = cur.t[t];
        m = ALL_TRACKS;
    } else if (af_ == AF_SCENE) {
        uint32_t to = (pj.scene + 1u) % NSCENE;
        pj.sc[pj.scene] = ev.base;
        for (t = 0; t < NT; t++) sc_held[pj.scene][t] = ev.held[t];
        (void)scene_born(to, 1);
        land_s = pj.sc[to]; af_scene = (uint8_t)(to + 1u);
        m = ALL_TRACKS;
    } else if (af_ == AF_HALF) half_want = 1;
    else if (af_ == AF_BARE) bare_want = 1;
    else if (af_ == AF_PUSH) undo_mark(ALL8);
    land_m = m;
}
static void after_done(void)             /* it has landed: what sounds is now what the project holds */
{
    uint32_t t;
    if (af_scene) {
        ev_theme(&pj.sc[af_scene - 1u]); pj.scene = (uint8_t)(af_scene - 1u); af_scene = 0;
        for (t = 0; t < NT; t++) ev.held[t] = sc_held[pj.scene][t];
    } else if (af_laid == AF_ALL) ev_theme(&land_s);
    else if (af_laid == AF_KICK || af_laid == AF_BASS || af_laid == AF_DRUMS) for (t = 0; t < NT; t++) if (memcmp(&ev.base.t[t], &land_s.t[t], sizeof(trk_t))) { ev.base.t[t] = land_s.t[t]; ev.held[t] = 1; }
    if (af_laid != AF_SAME) app_say(af_laid == AF_KICK ? snd_name_of(T_KICK, cur.t[T_KICK].snd) : af_laid == AF_BASS ? snd_name_of(T_BASS, cur.t[T_BASS].snd) : AFN[af_laid], "");
    ui.dirty = 1;
}
static void after_pass(int up)           /* once a pass; up: something winds up */
{
    static uint8_t was;
    if (up && !was) { af_seen = land_n; af_busy = 1; if (!(land_m | half_want | bare_want)) after_plan(); if (af_vox && !vox_on()) vox_say(); }
    if (af_busy && up && af_laid == AF_PUSH && !ck_leads()) pj.bpm = (uint8_t)clamp((int32_t)af_bpm + (int32_t)(6.0f * (drop_st != DR_OFF ? fm_minf(1.0f, (float)drop_steps / 64.0f) : gs.u) + 0.5f), 120, 200);      /* a set gets faster by a hair at a time */
    if (af_busy && land_n != af_seen) { af_busy = 0; after_done(); }
    else if (af_busy && !up && drop_st == DR_OFF && !gs.on) { af_busy = 0; land_m = 0; half_want = bare_want = 0; af_scene = 0; }      /* it was called off */
    was = (uint8_t)up;
}
static trk_t thr_was[NT] PLAT_POOL;                /* how it was before the throw: the screen shows what is new */
static void dice_(int d, int32_t w);
static void dice(int d, int32_t w)                 /* w: the white key, or -1 when only tapped */
{
    uint32_t t, m = 0, i;
    if (fx_page()) { fx_throw(d, w); return; }
    for (t = 0; t < NT; t++) thr_was[t] = *seen_trk(t);
    dice_(d, w);
    for (t = 0; t < NT; t++) {
        const trk_t *k = pend >> t & 1u ? &nxt.t[t] : &cur.t[t];
        for (i = 0; i < 16u; i++) if (k->vel[i] != thr_was[t].vel[i] || k->note[i] != thr_was[t].note[i]) { m |= 1u << t; break; }
        if (k->snd != thr_was[t].snd || k->pat >= LP0) m |= k->snd != thr_was[t].snd ? 1u << t : 0u;
    }
    ui.thr_m = m; ui.thr_d = (uint8_t)(d + 1); ui.thr_t = plat_ms() | 1u;
}
static void dice_(int d, int32_t w)
{
    uint32_t st = w >= 0 ? (uint32_t)w : cur.style & 7u;
    ui.learnt |= 64u;
    if (w < 0 && (ui.btn >> B_SEL & 1u) && (d == DI_MELODY || d == DI_DRUMS)) { ui.sel_used = 1; mutate(d == DI_DRUMS ? 1u << T_KICK | 1u << T_HAT | 1u << T_CLAP | 1u << T_PERC : 1u << (melodic(ui.sel) ? ui.sel : cur.t[T_ACID].on ? T_ACID : T_STAB)); return; }
    if (d == DI_GROOVE) groove(st, 0);
    else if (d == DI_MELODY) new_melody(w);
    else if (d == DI_DRUMS) new_drums(st);
    else new_sounds(w >= 0 ? 1u << w : ui.btn >> B_SEL & 1u ? 1u << ui.sel : ALL8);
}

/* SEL + REC on ARP: what the track has just sung, the last four bars, stays as a loop: the first empty one, and it plays on at
 * once from the same place. Nobody has to know beforehand that it will be worth keeping */
static void keep_it(void)
{
    static loop_t o[2];
    uint32_t n, i, k, any[2] = {0, 0}, to[2] = {NLOOP, NLOOP}, t[2] = {ui.sel, partner()}, f, full = 0, bars = 4;
    if (!melodic(ui.sel)) { app_say("NOT THIS TRACK", ""); return; }
    f = plat_lock();
    for (k = 0; k < 2u; k++) {
        for (i = 0; i < sizeof o[k]; i++) ((uint8_t *)&o[k])[i] = 0;
        for (i = 0; i < 64u; i++) {
            o[k].vel[i] = mem_any && (mem_v[k][i] & ITS_OWN) ? 0 : mem_v[k][i] & 7u;      /* what the player did; nothing done, and it is what was heard */
            if (o[k].vel[i]) full |= 1u << (i >> 4);
            o[k].note[i] = o[k].vel[i] ? note_fit(mem_d[k][i]) : 0; any[k] |= o[k].vel[i]; }
    }
    plat_unlock(f);
    if (full && !(full & (full - 1u))) bars = 1;      /* a short exchange is a short loop, not four bars with a hole: one bar, or two that follow one another */
    else if (full == 3u || full == 6u || full == 12u || full == 9u) bars = 2;
    for (k = 0; k < 2u && bars < 4u; k++)
        for (i = 0; i < 64u; i++) if (o[k].vel[i]) { uint32_t w = i % (bars * 16u); if (w != i) { o[k].vel[w] = o[k].vel[i]; o[k].note[w] = o[k].note[i]; o[k].vel[i] = 0; } }
    if (!any[0]) { app_say("PLAY SOMETHING", ""); return; }
    for (n = k = 0; n < NLOOP && k < 2u; n++) if (!pj.lp[n].used) { to[k++] = n; if (!any[1]) break; }
    if (to[0] == NLOOP) { app_say("NO EMPTY LOOP", ""); return; }
    undo_mark(1u << t[0] | (to[1] < NLOOP ? 1u << t[1] : 0u));      /* (taken back, the tracks have their old melodies; the loop stays, nothing is lost) */
    ui.mel_hold = 0;
    ui.mel_keys = 0;
    mel_sync();
    for (k = 0; k < 2u && to[k] < NLOOP; k++) {      /* a duet: two loops, each on its own track */
        trk_t *q;
        o[k].used = 1; o[k].bars = (uint8_t)bars;
        o[k].rsv[0] = pj.lp[to[k]].rsv[0];           /* (the chain of scenes lives there) */
        f = plat_lock();
        say_bar[0] = say_bar[1] = 0xFFFFFFFFu;
        pj.lp[to[k]] = o[k];
        q = own(t[k]); q->pat = (uint8_t)(LP0 + to[k]); q->on = 1; q->len = 16;
        plat_unlock(f);
        ev_touch(t[k]);
    }
    mem_clear();
    lp_rev++;
    ui.rec = arp_rec = 0;
    ui.lp_snd = 0;
    ui.dirty = 1;
    mode_to(M_LOOP);                     /* there it is, to be seen and shaped */
    { char m[8] = ""; num(m, (int32_t)to[0] + 1); if (to[1] < NLOOP) { cat(m, "+"); num(m, (int32_t)to[1] + 1); } app_say("KEPT: LOOP", m); }
}
/* SEL tapped on a sound's page: its knobs as it was made; tapped again: as the player had them. The kick's TUNE is the key of
 * everything, so that stays */
typedef struct { uint8_t any, ins, less, kfx[4], kfx2[3]; int8_t bend; } tfx_t;      /* a track's effects, laid aside (up to 1.12 AS NEW left them on, and the kick never came back) */
static tfx_t tf_was[NT];
static int tfx_any(uint32_t t)
{
    uint32_t k, n = ins[t] || pj.less[t];
    if (t == T_KICK) { for (k = 0; k < 4u; k++) n |= pj.kfx[k]; for (k = 0; k < 3u; k++) n |= pj.kfx2[k]; n |= pj.bend != 0; }
    return n != 0;
}
static void tfx_set(uint32_t t, const tfx_t *q)
{
    uint32_t k, f = plat_lock();
    ins[t] = q->ins; pj.less[t] = q->less;
    if (t == T_KICK) { for (k = 0; k < 4u; k++) pj.kfx[k] = q->kfx[k]; for (k = 0; k < 3u; k++) pj.kfx2[k] = q->kfx2[k]; pj.bend = q->bend; }
    plat_unlock(f);
}
static void tfx_off(uint32_t t)
{
    static const tfx_t none;
    uint32_t k;
    tfx_t *q = &tf_was[t];
    q->any = 1; q->ins = ins[t]; q->less = pj.less[t]; q->bend = pj.bend;
    for (k = 0; k < 4u; k++) q->kfx[k] = pj.kfx[k];
    for (k = 0; k < 3u; k++) q->kfx2[k] = pj.kfx2[k];
    tfx_set(t, &none);
}
/* SEL tapped on a page of effects: these effects are off; tapped again: as they were. The same sign as on the sound's page */
static void fx_as_new(void)
{
    uint32_t t = ui.sel;
    if (tfx_any(t)) { tfx_off(t); app_say("EFFECTS OFF", ""); }
    else if (tf_was[t].any) { tfx_set(t, &tf_was[t]); tf_was[t].any = 0; app_say("YOURS AGAIN", ""); }
    else { app_say("NO EFFECT ON IT", ""); return; }
    ui.dirty = 1;
    if (!playing || !cur.t[t].on) live(t, 0);
}
static int all_fx_any(void) { uint32_t k; if (fx_colour()) return 1; for (k = 0; k < NFP; k++) if (pj.fx[k] != FX_REST[k]) return 1; return 0; }
static void all_fx_new(void)             /* .. and those of the whole */
{
    static uint8_t fx_[NFP], trip_, have;
    static uint32_t latch_;
    uint32_t k;
    if (all_fx_any()) {
        for (k = 0; k < NFP; k++) fx_[k] = pj.fx[k];
        trip_ = pj.trip; latch_ = ui.latch; have = 1;
        hands_rest(8); hands_rest(9);
        fx_rest();
        for (k = 0; k < NFP; k++) pj.fx[k] = FX_REST[k];
        app_say("EFFECTS OFF", "");
    } else if (have) {
        for (k = 0; k < NFP; k++) pj.fx[k] = fx_[k];
        pj.trip = trip_; ui.latch = latch_; have = 0;
        hands_again(8); hands_again(9);
        app_say("YOURS AGAIN", "");
    } else { app_say("NO EFFECT ON", ""); return; }
    ui.dirty = 1;
}
static void as_new(void)
{
    static uint8_t kb_[NT][4], gl_[NT], mu_[NT], li_[NT];
    static int8_t mv_[NT][4];
    static uint8_t have;
    uint32_t t = ui.sel, k, n = t == T_KICK ? 3u : 4u, touched_ = pj.gl[t] != 0 || pj.mut[t] != 0 || *life_(t) != 0 || hands_of(t) || tfx_any(t);
    static int8_t eq0[NT][4], ks0[4], nk0[NT][8];
    for (k = 0; k < n; k++) touched_ |= pj.kb[t][k] != 50u;
    for (k = 0; k < 4u; k++) touched_ |= eq_[t][k] != 0 || (t == T_KICK && kshp[k] != 0);
    for (k = 0; k < 8u; k++) touched_ |= nk[t][k] != 0;
    for (k = 0; k < 4u; k++) touched_ |= t == T_KICK ? kmod[k] != 0 : k < 3u && pj.mv[t][k] != 0;
    if (touched_) {
        for (k = 0; k < 4u; k++) { kb_[t][k] = pj.kb[t][k]; mv_[t][k] = t == T_KICK ? kmod[k] : k < 3u ? pj.mv[t][k] : 0; }
        gl_[t] = pj.gl[t]; mu_[t] = pj.mut[t]; pj.mut[t] = 0; li_[t] = *life_(t); *life_(t) = 0;
        have |= (uint8_t)(1u << t);
        for (k = 0; k < n; k++) pj.kb[t][k] = 50;
        for (k = 0; k < 4u; k++) if (t == T_KICK) kmod[k] = 0; else if (k < 3u) pj.mv[t][k] = 0;
        pj.gl[t] = 0;
        for (k = 0; k < 4u; k++) { eq0[t][k] = eq_[t][k]; eq_[t][k] = 0; if (t == T_KICK) { ks0[k] = kshp[k]; kshp[k] = 0; } }
        for (k = 0; k < 8u; k++) { nk0[t][k] = nk[t][k]; nk[t][k] = 0; }
        hands_rest(t);
        tf_was[t].any = 0;
        if (tfx_any(t)) tfx_off(t);
        app_say("AS NEW", "");
    } else if (have >> t & 1u) {
        for (k = 0; k < n; k++) pj.kb[t][k] = kb_[t][k];
        for (k = 0; k < 4u; k++) if (t == T_KICK) kmod[k] = mv_[t][k]; else if (k < 3u) pj.mv[t][k] = mv_[t][k];
        pj.gl[t] = gl_[t]; pj.mut[t] = mu_[t]; *life_(t) = li_[t];
        for (k = 0; k < 4u; k++) { eq_[t][k] = eq0[t][k]; if (t == T_KICK) kshp[k] = ks0[k]; }
        for (k = 0; k < 8u; k++) nk[t][k] = nk0[t][k];
        hands_again(t);
        if (tf_was[t].any) { tfx_set(t, &tf_was[t]); tf_was[t].any = 0; }
        app_say("YOURS AGAIN", "");
    } else { app_say("IT IS AS NEW", ""); return; }
    if (t == T_KICK) km_own = 1;
    ui.dirty = 1;
    if (!playing || !cur.t[t].on) live(t, 0);
}
static int kick_more(void);
static int more_knobs(void);
static void calm_see(void);
static void calm(void);
static void back_from(void) { if (ui.mode == M_CARD || ui.mode == M_TFX) ui.back = M_CARD; else if (ui.mode != M_STEPS && ui.mode != M_MELODY && ui.mode != M_LOOP) ui.back = M_LIVE; }
static void rec_tap(void)
{
    if (ui.mode == M_FXP || ui.mode == M_FXK) {      /* on the effects: the ghost listens, or plays what it has heard; held: it is gone */
        if (ui.mode == M_FXK) mode_to(M_FXP);
        ui.gh_rec ^= 1u;
        app_say(ui.gh_rec ? playing ? "GHOST LISTENS" : "PLAY, THEN PADS" : gh_any ? "GHOST PLAYS" : "NO GHOST", "");
        return;
    }
    ui.rec ^= 1u;
    ui.held_used = 0;
    ui.cursor = 0;
    if (ui.rec && ui.mode != M_MELODY && ui.mode != M_LOOP) mode_to(M_STEPS);
    arp_rec = ui.mode == M_MELODY ? ui.rec : 0;
    lp_take = 0;
    lp_cur = 0;
    app_say(ui.rec ? "PLAY THE KEYS" : "REC OFF", "");
}
/* what moves by itself just now: how many things, and the name of the i-th (into s, if there is one) */
static uint32_t mover(uint32_t i, char *s)
{
    uint32_t n = 0, t, k;
#define MOVER(IF, ...) if (IF) { if (s && n == i) { __VA_ARGS__; } n++; }
    MOVER(set.evolve == EV_AUTO, cat(s, "AUTOPILOT"))
    MOVER(set.evolve == EV_SOFT || set.evolve == EV_LIVE, cat(s, "EVOLVING"))
    MOVER(pj.trip, cat(s, "TRIP "); num(s, pj.trip))
    for (t = 0; t < NT; t++) {
        uint32_t m = hands_of(t) != 0;
        for (k = 0; k < 4u; k++) m |= t == T_KICK ? kmod[k] != 0 : k < 3u && pj.mv[t][k] != 0;
        MOVER(pj.mut[t], cat(s, TNAME[t]); cat(s, " MUTATES"))
        MOVER(life_now(t), cat(s, TNAME[t]); cat(s, " "); cat(s, life_name(t, cur.t[t].snd)))
        MOVER(m, cat(s, TNAME[t]); cat(s, " MOVES"))
        MOVER(nk[t][NK_WOB], cat(s, TNAME[t]); cat(s, " WOBBLES"))
    }
    MOVER(mod_t() != MT_OFF, cat(s, MTNAME[mod_t()]); cat(s, " MOVES"))
    MOVER(hands_of(8) || hands_of(9), cat(s, "FX DANCE"))
    MOVER(gh_any, cat(s, "GHOST"))
    MOVER(ui.latch, cat(s, "FX HELD"))
#undef MOVER
    return n;
}
/* the rows of knobs on a sound's page, OCT after OCT: its first four, then for the kick DRIVE.., BEND.., HEAD.., its bands, WOBBLE..; for the others BITE.., WOBBLE.., their bands */
static uint32_t crow_n(void) { return ui.sel == T_KICK ? 6u : 4u; }
static const uint8_t CROW_K[6] = {0, 0, 1, 3, 2, 4};      /* .. as ui.krow */
static uint8_t krow_by(int32_t d) { static const uint8_t O[5] = {0, 1, 2, 4, 3}; return O[(O[ui.krow % 5u] + 5 + d) % 5]; }      /* (HEAD stays one step to the left) */
static void button_down(uint32_t b)
{
    ui.down_t[b] = plat_ms();
    ui.acted &= (uint16_t)~(1u << b);
    switch (b) {
    case B_PLAY: if (!playing) { rs ^= plat_ms() * 2654435761u; if (!rs) rs = 1; want_play = 1; ui.acted |= 1u << B_PLAY; } break;
    case B_HOME:
        ui.home_new = 0;
        if (ui.mode == M_MENU) ui.acted |= 1u << B_HOME;      /* (out of the settings, and not in again) */
        if (ui.btn >> B_SEL & 1u) {          /* SEL + HOME: all that moves by itself stands still; again: it goes on */
            ui.sel_used = 1; ui.acted |= 1u << B_HOME; ui.rec = 0; arp_rec = 0;
            calm_see(); calm();
            break;
        }
        if (ui.mode == M_LIVE && fx_colour()) {      /* HOME on LIVE: first of all the sound comes clean, whatever was left on */
            ui.full = 0;                     /* (on release: held, HOME leads to the settings, and the sound stays) */
            break;
        }
        ui.latch = 0;
        if (ui.mode == M_LIVE && !ui.full && !(ui.learnt & 2048u)) app_say("HOLD HOME: MENU", "");      /* (until that has been found) */
        mode_to(M_LIVE); ui.rec = 0; arp_rec = 0; ui.home_new = 1; break;      /* tapped always the main page, from everywhere; held long the settings */
    case B_SEQ: ui.seq_used = 0; break;       /* tapped: the steps, on release; held: the track's table */
    case B_ARP: if (tab_now() < 2) back_from(); mode_to(ui.mode == M_LOOP ? M_HAND : ui.mode != M_MELODY ? M_MELODY : ui.hand ? ui.back : ui.sel == T_PERC ? M_HAND : M_LOOP); ui.rec = 0; arp_rec = 0; break;      /* the arpeggio: one key is enough; again: a ready melody, turned with knob 1; again: the keys by hand; again: home */
    case B_REC:
        if ((ui.btn >> B_SEL & 1u) && ui.mode == M_MELODY) { ui.sel_used = 1; keep_it(); break; }
        ui.rec_used = 0;
        if (ui.mode == M_LIVE || ui.mode == M_CARD || ui.mode == M_FXK) { ui.rec_wait = 1; break; }      /* a knob may be turned under it (hand.h); if not, this comes on release */
        rec_tap();
        break;
    case B_FX: ui.fx_used = 0; break;
    case B_SEL: ui.sel_used = 0; ui.help = 0; break;
    case B_OCTDN: case B_OCTUP: {
        int32_t d = b == B_OCTUP ? 1 : -1;
        if (pads_on() && !(ui.btn >> B_SEL & 1u)) {      /* the pads: over to the drops, and back */
            { uint8_t *q = ui.mode == M_FXP ? &ui.bank : &ui.hbank; *q = (uint8_t)((*q + 3 + d) % 3); }
            ui.fx_used = 1; page_new = 2;
        } else if (kick_more() && (ui.sel_used || plat_ms() - ui.down_t[B_SEL] < 600u)) {      /* the kick's other four */
            ui.krow = krow_by(d); ui.sel_used = 1; ui.knob_t = 0;
        } else if (more_knobs() && (ui.sel_used || plat_ms() - ui.down_t[B_SEL] < 600u)) {      /* any other's */
            ui.srow = (uint8_t)((ui.srow + 3 + d) % 3); ui.sel_used = 1; ui.knob_t = 0;
        } else if (ui.mode == M_TFX && !(ui.btn >> B_SEL & 1u)) {
            if (ui.sel == T_KICK) ui.krow = krow_by(d); else ui.frow = (uint8_t)((ui.frow + 4 + d) % 4);
            ui.knob_t = 0;
        } else if (ui.mode == M_CARD && !(ui.btn >> B_SEL & 1u)) {
            ui.crow = (uint8_t)((ui.crow + crow_n() + (uint32_t)d) % crow_n());
            ui.knob_t = 0;
        } else if (ui.btn >> B_SEL & 1u) {
            ui.help ^= 1u;
        } else if (ui.mode == M_MENU) {
            menu_set(ui.menu, menu_get(ui.menu) + d);
        } else if (ui.mode == M_FXK) {
            ui.fxrow = (uint8_t)((ui.fxrow + 3 + d) % 3);
        } else if (ui.mode == M_STEPS && lp_of(ui.sel) >= 0) {      /* a loop: its next bar */
            uint32_t n = pj.lp[lp_of(ui.sel)].bars ? pj.lp[lp_of(ui.sel)].bars : 4u;
            lp_bar = (uint8_t)((lp_bar + n + (uint32_t)d) % n);
            say_num("BAR", lp_bar + 1);
        } else if (ui.mode == M_STEPS) { /* the track's own length: 12 or 14 against 16 drifts, and hypnotises */
            trk_t *k = own(ui.sel);
            int32_t l = clamp(k->len + d, 1, 16);
            k->len = (uint8_t)l;
            ev_touch(ui.sel);
            ui.dirty = 1;
            say_num("LENGTH", l);
        } else if (ui.mode == M_MELODY || ui.mode == M_LOOP) {      /* held, the tone bends (bend_pass); tapped, the keys move an octave, on release */
        } else {
            ui.oct_mix = 0;
            ui.octs = (int8_t)d;         /* on release: the next scene at once; held: it flows in */
        }
        break; }
    default: if (dice_btn(b) >= 0) { ui.dice_used = 0; ui.msg_until = 0; if (ui.mode == M_MENU) mode_to(M_LIVE); } break;      /* thrown on release: held, the keys say what */
    }
}
/* ALL STILL: SEL + HOME (up to 1.02 HOME held), and whatever moves by itself stands: the evolution and the autopilot, every hand, the knobs that wander, MUTATE, TRIP,
 * MOVES, the ghost, effects left on. Held again, it all goes on. What the sound is meanwhile stays */
typedef struct { uint8_t evolve, trip, target, mut[NT], life[NT], any; int8_t wob[NT], km[4], mv[NT][3]; hand_t h[NHAND]; } calm_t;
static calm_t calm_now, calm_;
static void calm_see(void)
{
    uint32_t t, k;
    calm_now.any = mover(0, 0) != 0;
    calm_now.evolve = set.evolve; calm_now.trip = pj.trip; calm_now.target = pj.fx[FP_TARGET];
    for (k = 0; k < 4u; k++) calm_now.km[k] = kmod[k];
    for (t = 0; t < NT; t++) { calm_now.mut[t] = pj.mut[t]; calm_now.life[t] = *life_(t); calm_now.wob[t] = nk[t][NK_WOB]; for (k = 0; k < 3u; k++) calm_now.mv[t][k] = pj.mv[t][k]; }
    for (k = 0; k < NHAND; k++) calm_now.h[k] = hnd[k];
}
static void calm(void)
{
    static const calm_t none;
    const calm_t *q = &none;
    uint32_t t, k, f;
    if (calm_now.any) calm_ = calm_now;
    else if (calm_.any) q = &calm_;
    else { app_say("NOTHING MOVES", ""); return; }
    f = plat_lock();
    set.evolve = q->evolve; pj.trip = q->trip; pj.fx[FP_TARGET] = q->target;
    for (k = 0; k < 4u; k++) kmod[k] = q->km[k];
    for (t = 0; t < NT; t++) { pj.mut[t] = q->mut[t]; *life_(t) = q->life[t]; nk[t][NK_WOB] = q->wob[t]; for (k = 0; k < 3u; k++) pj.mv[t][k] = q->mv[t][k]; }
    for (k = 0; k < NHAND; k++) hnd[k] = q->h[k];
    plat_unlock(f);
    km_own = 1;
    if (q == &none) { ui.latch = 0; ghost_off(); ui.gh_rec = 0; ev.drop = 0; ev_gest = 0; ui.gs_run = 0; ev.start = 0; prog_want = 0; }
    else calm_.any = 0;
    ui.set_dirty = ui.dirty = 1;
    mode_to(M_LIVE);
    app_say(q == &none ? "ALL STILL" : "IT MOVES AGAIN", "");
}
static void oct_scene(int flows)
{
    int32_t d = ui.octs;
    ui.octs = 0;
    if (!d) return;
    if (mix_.on) { if (flows) ui.oct_mix = (int8_t)d; else mix_end(); return; }      /* half way between two: tapped, over to the nearer; held, SELECT goes on from there */
    CHAIN = 0;
    scene_go((uint32_t)((int32_t)pj.scene + NSCENE + d), flows);
}
static void button_hold(uint32_t b)      /* held long enough: the second meaning, once */
{
    if (dice_btn(b) >= 0) ui.dice_used = 1;      /* (held: only the table) */
    else if (b == B_OCTDN || b == B_OCTUP) { if (ui.octs) ui.oct_mix = ui.octs; oct_scene(1); }
    else if (b == B_SAVE) undo();
    else if (b == B_HOME) { ui.learnt |= 2048u; mode_to(M_MENU); ui.rec = 0; arp_rec = 0; }
    else if (b == B_REC && ui.mode == M_FXP) { ghost_off(); ui.gh_rec = 0; app_say("GHOST GONE", ""); }
    else if (b == B_SEQ) ui.seq_used = 1;
    else if (b == B_PLAY) {
        static uint8_t was_;             /* off again: as it was before */
        if (set.evolve == EV_AUTO) set.evolve = was_; else { was_ = set.evolve; set.evolve = EV_AUTO; undo_mark(ALL8); rs ^= plat_ms() * 2654435761u; if (!rs) rs = 1; }      /* (its dice are thrown anew: up to 1.12 it played the same set after each start) */
        ui.set_dirty = 1;
        app_say("AUTOPILOT", set.evolve == EV_AUTO ? "ON" : "OFF");
    }
}
static void button_up(uint32_t b)
{
    int done = ui.acted >> b & 1u;
    if (b == B_HOME && !done && ui.mel_hold) { ui.mel_hold = 0; ui.mel_keys = 0; mel_sync(); }      /* (held, on the way to the settings, an arpeggio left on goes on) */
    if (b == B_HOME && !done && !ui.home_new && ui.mode == M_LIVE && fx_colour()) { fx_rest(); app_say("EFFECTS OFF", ""); }
    if (b == B_REC && ui.rec_wait) { ui.rec_wait = 0; hands_let_go(); if (!ui.rec_used) rec_tap(); }
    if (b == B_OCTDN || b == B_OCTUP) { oct_scene(0); ui.oct_mix = 0; }
    if ((b == B_OCTDN || b == B_OCTUP) && (ui.mode == M_MELODY || ui.mode == M_LOOP) && !(ui.btn >> B_SEL & 1u) && plat_ms() - ui.down_t[b] < TAP_MS) {
        int32_t n = SCALES[set.scale].n;
        if (ui.mode == M_LOOP && !ui.rec) lp_shift(b == B_OCTUP ? 1 : -1);
        else {
        arp_base = (int8_t)clamp(arp_base + (b == B_OCTUP ? n : -n), -2 * n, 2 * n);
        say_num("OCTAVE", arp_base / n);
        }
    }
    if (dice_btn(b) >= 0 && !ui.dice_used && !done) dice(dice_btn(b), -1);
    if (b == B_PLAY && !done) want_play = 0;
    if (b == B_SEQ && !ui.seq_used) { if (ui.mode != M_STEPS) back_from(); mode_to(ui.mode == M_STEPS ? ui.back : M_STEPS); ui.rec = 0; arp_rec = 0; }
    if (b == B_SAVE && !done && (ui.btn >> B_SEL & 1u)) { ui.sel_used = 1; redo(); }
    else if (b == B_SAVE && !done) {              /* once: the slots; again: into the slot it came from, or the first free one */
        if (ui.mode == M_CARD || ui.mode == M_TFX) {      /* on the page of a sound: the sounds; again: the projects */
            mode_to(M_SLOTS);
            shelf_read();
            ui.shelf = 1;
        } else if (ui.mode != M_SLOTS || ui.shelf) {
            mode_to(M_SLOTS);
        } else {
            uint32_t i = set.slot ? set.slot - 1u : 0u;
            if (!set.slot) while (i < NSLOT - 1u && slot_hd[i].used) i++;
            slot_save(i);
        }
    }
    if (b == B_SEL && !ui.sel_used && ui.mode == M_MELODY && plat_ms() - ui.down_t[b] < HOLD_MS) {
        ui.mel_hold ^= 1u;               /* the notes stay when the hand leaves */
        if (!ui.mel_hold) { ui.mel_keys = 0; mel_sync(); }
        app_say("HOLD", ui.mel_hold ? "ON" : "OFF");
    }
    if (b == B_SEL && !ui.sel_used && ui.mode == M_LOOP && plat_ms() - ui.down_t[b] < HOLD_MS) {
        ui.lp_snd ^= 1u;
        ui.knob_t = 0;
        app_say(ui.lp_snd ? "KNOBS: SOUND" : "KNOBS: MELODY", "");
    }
    if (b == B_SEL && !ui.sel_used && ui.mode == M_CARD && plat_ms() - ui.down_t[b] < HOLD_MS) as_new();
    if (b == B_SEL && !ui.sel_used && !done && !(ui.btn >> B_FX & 1u) && plat_ms() - ui.down_t[b] < HOLD_MS) { if (ui.mode == M_TFX) fx_as_new(); else if (ui.mode == M_FXK) all_fx_new(); }
    if (b == B_FX && !ui.fx_used && !done && !(ui.btn >> B_SEL & 1u) && ui.mode != M_TFX && tab_now() >= 0) {      /* on a page of a track: first the track's own effects, then those of the whole */
        ui.rec = arp_rec = 0;
        mode_to(M_TFX);
    } else if (b == B_FX && !ui.fx_used && !done) {
        if (ui.btn >> B_SEL & 1u) {          /* SEL + FX: the picture whole, then the next one */
            ui.sel_used = 1;
            if (!ui.full) ui.full = 1;
            else pict_turn(1);
        } else {
            if (ui.mode == M_FXP && ui.bank < 2u) { ui.bank++; page_new = 2; }      /* the knobs, the pads, the drops */
            else mode_to(ui.mode == M_FXK ? M_FXP : ui.mode == M_FXP ? M_LIVE : M_FXK);
        }
    }
}

static const char *const KMNAME[4] = {"PUNCH MOVES", "LENGTH MOVES", "DIRT MOVES", "TUNE MOVES"};
static int sounding(void) { return ui.mode == M_CARD; }       /* the sound's page is up: the knobs are its own */
static uint32_t knob_trk(void) { return ui.sel; }      /* one rule: the knobs are the lit track's */
static int more_knobs(void) { return (ui.btn >> B_SEL & 1u) && (ui.mode == M_LIVE || sounding() || ui.mode == M_LOOP || ui.mode == M_MELODY || (ui.mode == M_STEPS && ui.held_step >= 16u)) && !pads_on(); }      /* SEL held: four more knobs of the lit track: its bands and its level (the kick has its own eight before them, OCT turns) */
static int kick_more(void) { return more_knobs() && ui.sel == T_KICK; }
static const char *knob_name(uint32_t t, uint32_t k)
{
    static const char *const N[4] = {"TONE", "LENGTH", "DIRT", "TUNE"};
    return t == T_KICK && k == 0 ? "PUNCH" : N[k];
}

static uint8_t hand_nth(int32_t i) { return (uint8_t)(i ? AR_ANSWER + i - 1 : AR_KEYS); }      /* the three ways to play by hand */
static int32_t hand_at(void) { uint32_t m = by_hand() ? pj.arp_mode : ui.hand_was; return m >= AR_ANSWER ? (int32_t)(m - AR_ANSWER) + 1 : 0; }
static void glide_turn(int32_t e)
{
    if (!melodic(ui.sel)) return;
    pj.gl[ui.sel] = (uint8_t)clamp(pj.gl[ui.sel] + 2 * e, 0, 100);
    if (ui.mode == M_MELODY && !(ui.btn >> B_SEL & 1u)) return;      /* (its own knob: the value stands there) */
    if (pj.gl[ui.sel]) say_num("GLIDE", pj.gl[ui.sel]); else app_say("GLIDE", "OFF");
}
static void nk_turn(uint32_t t, uint32_t k, int32_t e) { nk[t][k] = (int8_t)clamp(nk[t][k] + 2 * e, -50, 50); }
static void kick_own(uint32_t k, int32_t e)      /* the kick's own eight, four at a time */
{
    if (ui.krow == 4u) nk_turn(T_KICK, NK_WOB + k, e);
    else if (ui.krow == 3u) kshp[k] = (int8_t)(k ? clamp(kshp[k] + 2 * e, -50, 50) : clamp(kshp[0] + e, 0, NSND));
    else if (ui.krow == 2u) eq_[T_KICK][k] = (int8_t)clamp(eq_[T_KICK][k] + 2 * e, -50, 50);
    else if (!ui.krow) pj.kfx[k] = (uint8_t)clamp(pj.kfx[k] + 2 * e, 0, 100);
    else if (!k) pj.bend = (int8_t)clamp(pj.bend + e, -50, 50);
    else pj.kfx2[k - 1u] = (uint8_t)clamp(pj.kfx2[k - 1u] + (k == 2u ? 2 : 4) * e, 0, 100);
}
static void encoders(void)
{
    uint32_t k;
    int32_t e;
    if ((e = plat_enc(EN_SELECT)) != 0) {
        ui.touched = plat_ms();
        if (ui.mode == M_MENU) {
            menu_move(e);
        } else if (ui.btn >> B_SEL & 1u) {   /* SEL + SELECT: TRIP */
            pj.trip = (uint8_t)clamp(pj.trip + 4 * e, 0, 100);
            ui.learnt |= 128u;
            ui.sel_used = 1;
            ui.dirty = 1;
            if (pj.trip) say_num("TRIP", pj.trip); else app_say("TRIP", "OFF");
        } else if ((ui.btn & (1u << B_OCTUP | 1u << B_OCTDN)) && (ui.octs || ui.oct_mix)) {      /* OCT held + SELECT: the next scene by hand */
            if (!ui.oct_mix) ui.oct_mix = ui.octs;
            ui.octs = 0;
            if (ui.oct_mix != 2) mix_turn(ui.oct_mix, e);
        } else if (sounding() || ui.mode == M_TFX) {      /* on a sound's own pages: how much it goes its own way (life.h) */
            uint8_t *v = life_(ui.sel);
            *v = (uint8_t)clamp(*v + 4 * e, 0, 100);
            ui.dirty = 1;
            if (*v) say_num(life_name(ui.sel, cur.t[ui.sel].snd), *v); else app_say("IT STANDS STILL", "");
            if (!playing || !cur.t[ui.sel].on) live(ui.sel, 0);
        } else {
            pj.bpm = (uint8_t)clamp(pj.bpm + e, 120, 220);
            ui.dirty = 1;
            say_num("BPM", pj.bpm);
        }
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        ui.touched = plat_ms();
        if (ui.mode == M_MENU) {
            menu_set(ui.menu, menu_get(ui.menu) + e);
        } else {
            if (ui.btn >> B_SEL & 1u) {      /* SEL + ALGORITHM: how hard the whole thing hits */
                pj.inten = (uint8_t)clamp(pj.inten + 4 * e, 0, 100);
                ui.sel_used = 1;
                ui.dirty = 1;
                say_num("POWER", pj.inten);
            } else {                         /* the next track: its card, or its steps, or its melody */
                int32_t d = e > 0 ? 1 : -1, n = clamp(e * d, 1, 7);      /* (the clicks of a quick turn come together: each counts) */
                ui.aud = 0;
                ui.crow = 0;
                ui.pick = 0;
                while (n--) do ui.sel = (uint8_t)((ui.sel + NT + d) % NT); while ((ui.mode == M_MELODY && !melodic(ui.sel) && ui.sel != T_PERC) || (ui.mode == M_LOOP && !melodic(ui.sel)));
                ui.cursor = 0;
                comes(d);
                ui.learnt |= 32u;
                if (ui.mode == M_MELODY) mel_sync();
                else if (ui.mode == M_LIVE && !pads_on()) ui.full = 0;      /* along the row of names; PRESETS goes in to its sound */
                else if (ui.mode != M_STEPS && ui.mode != M_LOOP && ui.mode != M_TFX && !(ui.mode == M_SLOTS && ui.shelf)) mode_to(M_CARD);
            }
        }
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        ui.touched = plat_ms();
        if (ui.mode == M_MENU) {
            menu_set(ui.menu, menu_get(ui.menu) + e);
        } else if (ui.btn >> B_SEL & 1u) {        /* SEL + PRESETS: MUTATE, of the lit track */
            pj.mut[ui.sel] = (uint8_t)clamp(pj.mut[ui.sel] + 4 * e, 0, 100);
            ui.sel_used = 1;
            ui.dirty = 1;
            ui.learnt |= 4096u;
            if (pj.mut[ui.sel]) say_num("MUTATE", pj.mut[ui.sel]); else app_say("MUTATE", "OFF");
            if (!playing) live(ui.sel, 0);
        } else {
            trk_t *t = &cur.t[ui.sel];
            t->snd = (uint8_t)((uint32_t)(t->snd + 64 * NSND + e) % NSND);
            if (pend >> ui.sel & 1u)
                nxt.t[ui.sel].snd = t->snd;
            ev.base.t[ui.sel].snd = t->snd;
            ev.held[ui.sel] = 1;
            ui.dirty = 1;
            ui.pick = 1;
            comes(e);
            if (ui.mode == M_LIVE || ui.mode == M_FXK) mode_to(M_CARD);       /* the sound's own page, with who lives in it */
            if (ann_on())
                ann_say(snd_name_of(ui.sel, t->snd), 0, ANN_NOW);
            if (!playing || !t->on)
                live(ui.sel, 0);                       /* hear it */
        }
    }
    for (k = 0; k < 4u; k++) {
        if ((e = plat_enc((int)(EN_K1 + k))) == 0)
            continue;
        ui.touched = plat_ms();
        if (dice_held() >= 0) { ui.knob_t = plat_ms() | 1u; ui.knob_i = (uint8_t)k; drift(dice_held(), k, e); continue; }      /* a die held: chance bit by bit */
        if (ui.mode == M_MENU) {
            menu_set(ui.menu, menu_get(ui.menu) + e);
            continue;
        }
        if (ui.mode == M_STEPS && !ui.rec) ui.st_used |= ui.st_dn;      /* any knob: the steps were held for it, not to be put out */
        ui.knob_t = plat_ms() | 1u;
        ui.knob_i = (uint8_t)k;
        vz.turn = fm_minf(1.0f, vz.turn + 0.045f * fm_fabsf((float)e));     /* the wheels light up as the sound is turned */
        if ((ui.btn >> B_REC & 1u) && ui.rec_wait && !(sounding() && ui.crow) && !(ui.btn >> B_SEL & 1u) && !pads_on() && (ui.mode != M_FXK || (4u * ui.fxrow + k < 8u && 4u * ui.fxrow + k != FP_ETIME))) {      /* REC held: the knob is taught to move */
            if (ui.mode == M_FXK) hand_turn(32u + 4u * ui.fxrow + k, e, pj.fx[4u * ui.fxrow + k]);
            else hand_turn(ui.sel * 4u + k, e, pj.kb[ui.sel][k]);
            continue;
        }
        if (kick_more()) {                   /* SEL + a knob of the kick: its second row */
            kick_own(k, e);
            ui.sel_used = 1;
            if (!playing) live(T_KICK, 0);
        } else if (more_knobs()) {           /* .. of any other: LOW, MID, HIGH, LEVEL */
            if (ui.srow) nk_turn(ui.sel, 4u * (ui.srow - 1u) + k, e);
            else eq_[ui.sel][k] = (int8_t)clamp(eq_[ui.sel][k] + 2 * e, -50, 50);
            ui.sel_used = 1;
            if (!playing || !cur.t[ui.sel].on) live(ui.sel, 0);
        } else if ((ui.btn >> B_SEL & 1u) && ui.sel == T_KICK && ui.mode == M_TFX && !pads_on()) {      /* .. on the page of that row: how far the first one wanders by itself */
            int32_t v = clamp(kmod[k] + 5 * e, -100, 100);
            char m[8] = "";
            kmod[k] = (int8_t)v;
            km_own = 1;
            ui.sel_used = 1;
            if (v > 0) cat(m, "+");
            num(m, v);
            app_say(KMNAME[k], v ? m : "STILL");
        } else if ((ui.btn >> B_SEL & 1u) && k < 3u && ui.sel != T_KICK && ui.mode == M_TFX && !pads_on()) {      /* .. of a melodic sound: the same */
            int32_t v = clamp(pj.mv[ui.sel][k] + 5 * e, -100, 100);
            char m[8] = "";
            pj.mv[ui.sel][k] = (int8_t)v;
            ui.sel_used = 1;
            if (v > 0) cat(m, "+");
            num(m, v);
            app_say(k ? KMNAME[k] : "TONE MOVES", v ? m : "STILL");
        } else if ((ui.btn >> B_SEL & 1u) && k == 3u && melodic(ui.sel) && ui.mode == M_TFX && !pads_on()) {      /* .. and how it gets from note to note */
            ui.sel_used = 1;
            glide_turn(e);
        } else if (ui.mode == M_LOOP && !ui.rec && !ui.lp_snd && k < 3u) {      /* the melody itself: another one, its notes, its leaps */
            if (k == 0u) lp_motif(e);
            else {
                int8_t *v = k == 1u ? &pj.few[ui.sel] : &pj.wide[ui.sel];
                *v = (int8_t)clamp(*v + 2 * e, -50, 50);
                lp_rev++;
            }
        } else if (ui.mode == M_LOOP && !ui.rec && !ui.lp_snd) {
            pj.kb[ui.sel][0] = (uint8_t)clamp(pj.kb[ui.sel][0] + 2 * e, 0, 100);
            if (!playing) live(ui.sel, 0);
        } else if (sounding() && ui.crow) {  /* its page, one of its other rows */
            if (ui.sel == T_KICK) { uint8_t w = ui.krow; ui.krow = CROW_K[ui.crow % 6u]; kick_own(k, e); ui.krow = w; }
            else if (ui.crow == 3u) eq_[ui.sel][k] = (int8_t)clamp(eq_[ui.sel][k] + 2 * e, -50, 50);
            else nk_turn(ui.sel, 4u * (ui.crow - 1u) + k, e);
            if (!playing || !cur.t[ui.sel].on) live(ui.sel, 0);
        } else if (sounding()) {
            uint8_t *v = &pj.kb[ui.sel][k];
            *v = (uint8_t)clamp(*v + 2 * e, 0, 100);
            if (!playing || !cur.t[ui.sel].on) live(ui.sel, 0);
        } else if (ui.mode == M_TFX && !pads_on() && ui.sel == T_KICK) {
            kick_own(k, e);
            if (!playing) live(T_KICK, 0);
        } else if (ui.mode == M_TFX && !pads_on()) {
            if (ui.frow == 3u) eq_[ui.sel][k] = (int8_t)clamp(eq_[ui.sel][k] + 2 * e, -50, 50);
            else if (ui.frow) nk_turn(ui.sel, 4u * (ui.frow - 1u) + k, e);
            else if (k == 0u) ins[ui.sel] = (uint8_t)clamp(ins[ui.sel] + (e > 0 ? 1 : -1), 0, NIN - 1);
            else if (k == 1u) pj.less[ui.sel] = (uint8_t)clamp(pj.less[ui.sel] - 2 * e, 0, 100);
            else { uint8_t *v = &pj.kb[ui.sel][k == 2u ? 2u : 0u]; *v = (uint8_t)clamp(*v + 2 * e, 0, 100); }
            if (!playing) live(ui.sel, 0);
        } else if (ui.mode == M_FXK || pads_on()) {
            uint32_t i = (ui.mode == M_FXK ? 4u * ui.fxrow : 0u) + k;
            static const uint8_t STEP[NFP] = {2, 2, 2, 2, 2, 20, 2, 2, 7, 17, 12, 2};
            pj.fx[i] = (uint8_t)clamp(pj.fx[i] + STEP[i] * e, 0, 100);
            ui.fx_used = 1;
        } else if (ui.mode == M_MELODY) {
            if (k == 0 && ui.hand) {         /* alone, answered, or a duet (an arpeggio still left on gives way) */
                if (!by_hand()) { ui.mel_hold = 0; ui.mel_keys = 0; mel_sync(); hand_see(); }
                pj.arp_mode = hand_nth(clamp(hand_at() + e, 0, 2));
            } else if (k == 0) pj.arp_mode = (uint8_t)clamp(pj.arp_mode + e, AR_UP, AR_HYPNO);
            else if (k == 1 && ui.hand) pj.rep = (uint8_t)clamp(pj.rep + e, 0, NARATE);
            else if (k == 1) pj.arp_rate = (uint8_t)clamp(pj.arp_rate + e, 0, NARATE - 1);
            else if (k == 2 && ui.hand) glide_turn(e);
            else if (k == 2) pj.arp_oct = (uint8_t)clamp(pj.arp_oct + e, 0, 2);
            else pj.kb[ui.sel][0] = (uint8_t)clamp(pj.kb[ui.sel][0] + 2 * e, 0, 100);
        } else if (ui.mode == M_STEPS && !ui.rec && ui.held_step < 16u && k == 3u) {   /* a step held + TUNE: its note */
            trk_t *t = &cur.t[ui.sel];
            t->note[ui.held_step] = (int8_t)clamp(t->note[ui.held_step] + e, NOTE_LO, NOTE_HI);
            if (t->pat < LP0) t->pat = 8;
            ui.held_used = 1;
            ev_touch(ui.sel);
            say_num("NOTE", t->note[ui.held_step] + 1);
            if (!playing) live(ui.sel, t->note[ui.held_step]);
        } else if (ui.mode == M_STEPS && !ui.rec && ui.held_step < 16u && k == 0u) {   /* + TONE: soft, hard, slide */
            static const uint8_t V[3] = {1, 2, 6};
            static const char *const N[3] = {"SOFT", "HARD", "SLIDE"};
            uint8_t *v = &cur.t[ui.sel].vel[ui.held_step];
            int32_t i = clamp(((*v & 7u) == 1u ? 0 : (*v & 7u) == 2u ? 1 : 2) + (e > 0 ? 1 : -1), 0, 2);
            *v = (uint8_t)((*v & 0xF8u) | V[i]);
            if (cur.t[ui.sel].pat < LP0) cur.t[ui.sel].pat = 8;
            ui.held_used = 1;
            ev_touch(ui.sel);
            app_say("STEP", N[i]);
        } else if (ui.mode == M_STEPS && !ui.rec && ui.held_step < 16u) {      /* + LENGTH: struck again; + DIRT: when it sounds */
            uint8_t *v = &cur.t[ui.sel].vel[ui.held_step];
            if (k == 1u) *v = (uint8_t)((*v & 0xE7u) | (uint32_t)clamp((*v >> 3 & 3) + e, 0, 3) << 3);
            else *v = (uint8_t)((*v & 0x1Fu) | (uint32_t)clamp((*v >> 5) + e, 0, NWHEN - 1) << 5);
            if (cur.t[ui.sel].pat < LP0) cur.t[ui.sel].pat = 8;
            ui.held_used = 1;
            ev_touch(ui.sel);
            if (k == 1u) say_num("STRIKES", (*v >> 3 & 3) + 1);
            else app_say("PLAYS", WHEN[*v >> 5]);
        } else {
            uint8_t *v = &pj.kb[knob_trk()][k];
            *v = (uint8_t)clamp(*v + 2 * e, 0, 100);
            if (!playing) live(knob_trk(), 0);
        }
        ui.dirty = 1;
    }
}

/* The start, on the keys: a pulse runs along them with the line on the screen, they gather to the middle as it rolls up, at each blow a wave
 * goes from the middle to both ends, and while the name comes they fall into place one after another. (1.01: each hand on the edge sends its wave over
 * its half, and as he climbs the light grows from the middle to both ends) */
#ifndef KM_INTRO_OLD                                      /* out of the cauldron, in half the time */
#define IN_ROLL 130u                                 /* the blow has run along the line, and it opens .. */
#define IN_GRAB 700u                                 /* .. one hand gets hold of its edge .. */
#define IN_HIT1 820u                                 /* .. and the other. He heaves himself up, sags back, and heaves again */
#define IN_SKIN 960u                                 /* his skull comes over it */
#define IN_HIT2 1800u                                /* the blow: he lets go, his hands open, the antlers drive out, sparks */
#define IN_WORD 1690u                                /* the name shows under it; it lights up at the blow */
#define IN_LAND 3060u                                /* he goes to his place over the tracks, and the page opens round him .. */
#define INTRO_MS 3630u
#define IN_DARK 3440u                                /* .. or, where another picture stands there, it goes dark as far as the page begins */
#define IN_GLOW IN_HIT2                              /* the keys glow from here on: until then only what climbs with him is lit */
static float s5(float x) { x = fm_clampf(x, 0.0f, 1.0f); return x * x * x * (x * (6.0f * x - 15.0f) + 10.0f); }      /* starts and stops without a jerk */
static float went(float t, float from, float ms) { return s5((t - from) / ms); }
/* how far he has climbed out at t: 1 his place, below 0 still on the other side */
static float climb(float t)
{
    return -0.52f + 0.18f * went(t, 440, 420) + 0.72f * went(t, 830, 430) - 0.07f * went(t, 1215, 140) + 0.72f * went(t, 1325, 440) - 0.03f * went(t, 1760, 420)
         + 0.012f * went(t, 2100, 400) * fm_sin_turns((t - 2100.0f) / 1700.0f);      /* and he breathes */
}
static float blow(float t, float at, float fall) { return t < at ? 0.0f : s5((t - at) / 45.0f) * fm_expf(-(t - at) / fall); }      /* a blow comes on in three pictures, never in one */
#else
#define IN_ROLL 520u                                 /* ms: the line begins to roll up .. */
#define IN_BACK 900u                                 /* .. the camera to draw back */
#define IN_HIT1 1560u                                /* the first blow, and the second */
#define IN_HIT2 2020u
#define IN_WORD 1700u                                /* the name begins */
#define INTRO_MS 3500u
#define IN_GLOW IN_HIT1
#endif
static uint32_t intro_t;                             /* when it began; 0: over */
static void intro_lights(void)
{
    uint32_t t = plat_ms() - intro_t, k, on = 0, mid = 0, dim = 0, bt = 0, bd = 0;
    float at = t < IN_ROLL ? 27.0f * (float)t / (float)IN_ROLL : 99.0f, gather = t >= IN_ROLL && t < IN_HIT1 ? 14.0f * (1.0f - (float)(t - IN_ROLL) / (float)(IN_HIT1 - IN_ROLL)) : 99.0f,
#ifndef KM_INTRO_OLD
          top = t > IN_HIT1 && t < IN_HIT2 ? 13.6f * fm_clampf((climb((float)t) + 0.34f) / 1.34f, 0.0f, 1.0f) : -9.0f, w0 = t >= IN_GRAB ? 0.040f * (float)(t - IN_GRAB) : -9.0f,
#endif
          w1 = t >= IN_HIT1 ? 0.040f * (float)(t - IN_HIT1) : -9.0f, w2 = t >= IN_HIT2 ? 0.040f * (float)(t - IN_HIT2) : -9.0f, q = t > IN_WORD ? (float)(t - IN_WORD) / 900.0f : 0.0f;
    for (k = 0; k < NKEYS; k++) {
        float d = fm_fabsf((float)k - 13.0f), a = (float)k - at, b;
        int lit = 0, m = 0;
        if (a > -1.6f && a <= 0.6f) lit = 1; else if (a > -5.0f && a < 0.0f) m = 1;
        if (gather < 90.0f) { if (fm_fabsf(d - gather) < 0.8f) lit = 1; else if (d > gather && d < gather + 4.0f) m = 1; if (d < 1.0f && (t / 130u & 1u)) lit = 1; }
#ifndef KM_INTRO_OLD
        b = k > 13u ? -9.0f : w0 - d; if (b >= 0.0f && b < 2.2f) lit = 1; else if (b >= 0.0f && b < 6.0f) m = 1;      /* a hand on its half of the keys .. */
        b = k < 13u ? -9.0f : w1 - d; if (b >= 0.0f && b < 2.2f) lit = 1; else if (b >= 0.0f && b < 6.0f) m = 1;      /* .. then the other */
        if (d <= top - 1.0f) m = 1; else if (d <= top) lit = 1;      /* and the light climbs with him, from the middle to both ends */
#else
        b = w1 - d; if (b >= 0.0f && b < 2.2f) lit = 1; else if (b >= 0.0f && b < 6.0f) m = 1;
#endif
        b = w2 - d; if (b >= 0.0f && b < 3.2f) lit = 1; else if (b >= 0.0f && b < 8.0f) m = 1;
        if (t > IN_HIT2 + 420u && eh(k * 7u + 5u) < q - 0.55f) m = 1;
        on |= (uint32_t)lit << k; mid |= (uint32_t)(m && !lit) << k; dim |= 1u << k;
    }
    for (k = 0; k < NB; k++) {                        /* the buttons answer the blows, row after row */
        float d = 2.0f + 0.9f * (float)k;
        if ((w1 - d >= 0.0f && w1 - d < 2.4f) || (w2 - d >= 0.0f && w2 - d < 3.4f)) bt |= 1u << k;
        if (t > IN_WORD) bd |= 1u << k;
    }
    if (t - IN_HIT2 < 260u) bt |= LED_PLAY_GREEN;
    plat_lights(bt, on, set.glow ? bd : 0u, set.glow && t > IN_GLOW ? dim : 0u, set.glow ? set.glow : 1);
    plat_lights_mid(0, mid);
}
static void after_pass(int up);
static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), k, up, fx, lk = 0, dk = 0, mk = 0, lb = 0, down, now = plat_ms();
    down = btn & ~ui.btn;
    up = ui.btn & ~btn;
    if (down || (keys & ~ui.keys)) ui.thr_t = 0;      /* what the die has thrown was on the screen: on with it */
    if (down || up || keys != ui.keys) {
        if (ui.full && (down & ~(1u << B_FX | 1u << B_SEL | 1u << B_PLAY))) ui.full = 0;
        ui.touched = now;
    }
    ui.btn = btn;
    for (k = 0; k < NB; k++) {
        if (down >> k & 1u) button_down(k);
        if (up >> k & 1u) button_up(k);
        if ((btn >> k & 1u) && !(ui.acted >> k & 1u) && now - ui.down_t[k] >= (k == B_HOME ? MENU_MS : HOLD_MS)) {
            ui.acted |= (uint16_t)(1u << k);
            button_hold(k);
        }
    }
    if ((btn >> B_HOME & 1u) && !(ui.acted >> B_HOME & 1u) && now - ui.down_t[B_HOME] > 380u && plat_ms() >= ui.msg_until) app_say("HOLD ON: MENU", "");
    encoders();                              /* before the keys: a step let go in the same pass keeps its turn */
    for (k = 0; k < NKEYS; k++) {
        if ((keys & ~ui.keys) >> k & 1u) key_down(k);
        if ((ui.keys & ~keys) >> k & 1u) key_up(k);
    }
    ui.keys = keys;
    midi_rec = (uint8_t)(ui.rec && (ui.mode == M_LOOP || ui.mode == M_STEPS || ui.mode == M_MELODY));
    while (mq_r != mq_w) {                   /* a keyboard outside, while REC is on */
        int32_t d = mq[mq_r & 15u];
        int sl = mq_sl[mq_r++ & 15u];
        ui.touched = now;
        if (!ui.rec) live(ui.sel, d);
        else if (ui.mode == M_LOOP) lp_note(d, sl);
        else write_note(ui.sel, ui.sel == T_KICK || ui.sel == T_HAT || ui.sel == T_CLAP ? 0 : note_fit(d));
    }
    lp_pass(now);
    bend_pass(now);
    hand_see();
    hand_pass();
    if (mix_.on && !playing) mix_end();
    chain_pass();
    flow_pass();
    {                                        /* stopped: silence, whatever was left on (a held stutter would hum on for ever) */
        static uint8_t was;
        if (was && !playing) {
            ui.latch = 0;
            ui.mel_hold = 0;
            ui.mel_keys = ui.aud = 0;
            mel_sync();
        }
        was = playing;
    }
    if (arp_wrote) {                         /* what REC took from the arpeggio is the player's own, at once */
        arp_wrote = 0;
        cur.t[arp_trk].on = 1;
        cur.t[arp_trk].pat = 8;
        ev_touch(arp_trk);
        ui.dirty = 1;
    }
    fx = ui.latch;
    ui.dead &= keys;                         /* FX or HOME pressed: what the keys held till then is over, also a key whose release got lost */
    if (down & (1u << B_FX | 1u << B_HOME)) ui.dead = keys;
    if (trk_table() || dice_held() >= 0) {   /* the keys are the table's */
    } else if (pads_on()) {
        for (k = 0; k < NKEYS; k++)
            if (((keys & ~ui.dead) >> k & 1u) && !(drops_on() && pad_of(k) != FX_DROP)) fx |= 1u << pad_of(k);
    } else if (ui.mode == M_LIVE || ui.mode == M_FXK) {
        for (k = 0; k < 11u; k++)
            if ((keys & ~ui.dead) >> BK[k] & 1u) fx |= 1u << k;
    }
    if (ui.mode == M_SLOTS && ui.slot_key < NSLOT && !ui.slot_done && now - ui.slot_t > slot_ms(ui.slot_key)) {
        ui.slot_done = 1;                    /* held: saved here, whatever was in it */
        if (ui.shelf) shelf_save(ui.slot_key & 7u); else slot_save(ui.slot_key);
    }
    if (ui.mute_t) {                         /* a track heard while nothing plays: held on, it is switched off */
        if (playing || (ui.mode != M_LIVE && ui.mode != M_FXK) || !(keys >> WK[ui.mute_k] & 1u)) ui.mute_t = 0;
        else if (now - ui.mute_t > HOLD_MS) { ui.mute_t = 0; if (cur.t[ui.mute_k].on) trk_toggle(ui.mute_k); }
    }
    if (ui.dirty | ui.set_dirty) {           /* the work keeps itself, once nothing moves and nothing plays */
        if (!playing && !keys && !btn && now - ui.touched > 2500u && now - ui.dirty_t > 5000u) {
            ui.dirty_t = now;
            work_save();
        }
    }
    {                                        /* whatever a key holds ends by itself: what loops, rolls or stops the sound after four bars, a colour after sixteen. A key
                                              * that never comes up (a mouse that lost its release) cannot leave an effect behind; one left on with SEL stays */
        static uint32_t since[NFX], was, gone;      /* each by its own clock; gone: let go, till its key has been up */
        uint32_t l = fx & ~ui.latch & ~(1u << FX_DROP), fresh = l & ~was, bar = 240000u / pj.bpm;
        gone &= l;
        for (k = 0; k < NFX; k++) {
            uint32_t b = 1u << k, loud = b & (FX_LOOPS | FX_ROLLS);
            if (!(l & b)) continue;
            if (fresh & b) since[k] = now;
            if (gone & b) continue;
            if (now - since[k] > (loud ? 4u : 16u) * bar) { gone |= b; app_say("LET GO", ""); }
            else if (loud && (fresh & ~b) && now - since[k] > bar) gone |= b;      /* another one is struck: a roll as old as a bar gives way */
        }
        was = l;
        fx &= ~gone;
    }
    {                                        /* what the fingers hold (not what was left on: that sounds anyway) */
        uint32_t h = 0;
        if (ui.gh_rec) for (k = 0; k < NKEYS; k++) if (keys >> k & 1u) h |= 1u << pad_of(k);
        ghost_pass(h & ~FX_ROLLS, fx);          /* (a roll, a siren, a silence it does not learn: played again by itself each is a fault) */
    }
    {                                        /* the drops: which one is held, or runs by itself */
        static uint32_t was;
        uint32_t w = 0;
        if (drops_on() && !ui.gs_len && dice_held() < 0 && !trk_table()) for (k = 0; k < 8u; k++) if ((keys & ~ui.dead) >> WK[k] & 1u) w = was == k + 1u + ui.gs_b || !w ? k + 1u + ui.gs_b : w;
        if (w != was) ui.gs_t = now;
        if (w && now - ui.gs_t > 8u * 240000u / pj.bpm) w = 0;      /* (a key that never comes up) */
        else was = w;
        if (ui.gs_run) {
            if (!playing || ui.gs_seen != gs_done || (ui.gs_run == GS_DROP && (int32_t)(bar_live - ui.gs_land) >= -1 && step_no >= 8u)) ui.gs_run = 0;
            else w = ui.gs_run;
        }
        if (w && playing) ui.touched = now;
        if (ev_gest && (!playing || set.evolve != EV_AUTO || gs_done != ev_gseen || w)) ev_gest = 0;      /* (the player's own comes first) */
        gs_bars = ui.gs_run ? ui.gs_len : ev_gest ? ev_gbars : 0;
        if (ev_gest) w = ev_gest;
        gs_want = playing ? (uint8_t)w : 0;
        if (w == GS_DROP && playing) fx |= 1u << FX_DROP;
        after_pass(playing && ((fx >> FX_DROP & 1u) || ui.drop_dn || ev.drop || gs_want));
    }
    if (!(keys >> BK[10] & 1u)) ui.drop_dn = 0;
    if (ui.drop_dn) ui.learnt |= 8u;
    if (ui.drop_dn) fx |= 1u << FX_DROP;     /* held on over any page: get the next project ready under the build */
    if (ev.drop) fx |= 1u << FX_DROP;
    fx_on = fx;
    {
        int r = syn_row(ui.sel);
        sus = (uint8_t)(r >= 0 && (ui.aud || (ui.mode == M_MELODY && by_hand() && ui.mel_keys && !pj.rep)) ? r + 1 : 0);
        vz.held = (uint8_t)(ui.aud || (keys && ui.mode != M_STEPS && ui.mode != M_SLOTS) || (ui.mode == M_MELODY && ui.mel_keys));
    }
    /* the lights are the map: what is on is lit, what can be pressed glows */
    if (dice_held() >= 0) {
        int d = dice_held();
        for (k = 0; k < 8u; k++) { dk |= 1u << WK[k]; if (fx_page()) mk |= (uint32_t)(k == 0u || ins[k]) << WK[k]; else if (d == DI_GROOVE || d == DI_DRUMS) lk |= (uint32_t)((cur.style & 7u) == k) << WK[k]; else if (d == DI_SOUNDS) mk |= (uint32_t)cur.t[k].on << WK[k]; }
    } else if (trk_table()) {
        for (k = 0; k < 16u; k++) dk |= 1u << WK[k];
        for (k = 0; k < 11u; k++) dk |= 1u << BK[k];
        lk |= 1u << BK[ui.sel];
        if (ins[ui.sel]) lk |= 1u << WK[7u + ins[ui.sel]];
    } else if (drops_on()) {
        for (k = 0; k < NKEYS; k++) { int32_t e = pad_of(k); dk |= 1u << k; if (e < 9) lk |= (uint32_t)(af_ == e) << k; else if (e == 9) lk |= (uint32_t)(af_vox || vox_on()) << k; else if (e == 10) lk |= (fx_now() >> e & 1u) << k; }
        for (k = 0; k < 8u; k++) { uint32_t q_ = k + 1u + drops_two(); mk |= 1u << WK[k]; lk |= (uint32_t)((gs_want == q_ || (q_ > 1u && gs.on == q_) || (q_ == 1u && drop_st != DR_OFF))) << WK[k]; }
        for (k = 0; k < 4u; k++) lk |= (uint32_t)(ui.gs_len == (k == 3u ? 4u : k)) << WK[12u + k];
    } else if (pads_on()) {
        for (k = 0; k < NKEYS; k++) { lk |= (fx >> pad_of(k) & 1u) << k; mk |= (fx_now() >> pad_of(k) & 1u) << k; dk |= 1u << k; }
    } else if (ui.mode == M_TFX) {
        for (k = 0; k < 8u; k++) { dk |= 1u << WK[k] | 1u << BK[k]; lk |= (uint32_t)(ins[ui.sel] == k + 1u) << WK[k] | (uint32_t)(cur.t[ui.sel].pat == k) << BK[k]; }
    } else if (ui.mode == M_CARD) {
        for (k = 0; k < 16u; k++) { lk |= (ui.aud >> k & 1u) << WK[k]; if (k % SCALES[set.scale].n == 0) mk |= 1u << WK[k]; }
        for (k = 0; k < 8u; k++) lk |= (uint32_t)(cur.t[ui.sel].pat == k) << BK[k];
        dk = 0x7FFFFFFu;
    } else if (ui.mode == M_SLOTS && ui.shelf) {
        for (k = 0; k < 8u; k++) { if (shelf_.s[ui.sel][k].used) mk |= 1u << WK[k]; if (shelf_at[ui.sel] == k + 1u) lk |= 1u << WK[k]; dk |= 1u << WK[k] | 1u << WK[k + 8u]; }
    } else if (ui.mode == M_SLOTS) {
        for (k = 0; k < NSLOT; k++) { if (slot_hd[k].used) mk |= 1u << WK[k]; if (set.slot == k + 1u) lk |= 1u << WK[k]; dk |= 1u << WK[k]; }
    } else if (ui.mode == M_LIVE || ui.mode == M_FXK) {
        for (k = 0; k < 8u; k++) {
            /* lit: it plays; dark: it does not. That stands still while they play (every key used to go dark at every blow of its track: a flicker nobody could read);
             * only the lit track breathes with its blows, three times a second at most, and never goes dark */
            if (k == ui.sel && playing && set.motion && vz.lv[k] > 0.75f && now - ui.beat_t > 330u) ui.beat_t = now;
            if (cur.t[k].on) { if (k == ui.sel && playing && now - ui.beat_t < 70u) mk |= 1u << WK[k]; else lk |= 1u << WK[k]; }
            if (btn >> B_SEL & 1u) lk |= (uint32_t)(pj.scene == k) << WK[8u + k], mk |= (uint32_t)pj.sc[k].used << WK[8u + k];
            else lk |= (uint32_t)(cur.t[ui.sel].pat == k) << WK[8u + k];
        }
        for (k = 0; k < 11u; k++) { lk |= (fx >> k & 1u) << BK[k]; mk |= ((fx_now() & fill_fx) >> k & 1u) << BK[k]; }      /* what the player holds; what the machine throws in, half as bright */
        dk = 0x7FFFFFFu;
    } else if (ui.mode == M_STEPS) {
        const trk_t *t = &cur.t[ui.sel];
        uint32_t at = playing ? (tpos[ui.sel] + t->len - 1u) % t->len : ui.rec ? ui.cursor : 99u;
        for (k = 0; k < t->len; k++) {
            if (k == at) mk |= 1u << WK[k]; else lk |= (uint32_t)(t->vel[k] != 0) << WK[k];      /* lit: a blow; where it plays just now it is half as bright, and nothing goes dark or flashes (up to 1.07 the light ran turned over: twenty changes a second) */
            if ((k & 3u) == 0) mk |= 1u << WK[k];
        }
        lk |= 1u << BK[ui.sel];
        for (k = 0; k < 11u; k++) dk |= 1u << BK[k];
    } else if (ui.mode == M_LOOP) {
        int n = lp_of(ui.sel);
        for (k = 0; k < 16u; k++) {
            if (ui.rec) { if (k % SCALES[set.scale].n == 0) mk |= 1u << WK[k]; }
            else if (k < 8u) { lk |= (uint32_t)(n == (int)k) << WK[k]; mk |= (uint32_t)(pj.lp[k].used != 0) << WK[k]; }
            else lk |= (keys >> WK[k] & 1u) << WK[k];
            dk |= 1u << WK[k];
        }
        for (k = 0; k < 11u; k++) { if (!ui.rec) lk |= (uint32_t)(k < 4u ? MTRK[k] == ui.sel : prog_want == (int32_t)k - 4) << BK[k]; if (!ui.rec || k < 7u) dk |= 1u << BK[k]; }
    } else if (ui.mode == M_MELODY) {
        for (k = 0; k < 16u; k++) {
            lk |= (ui.mel_keys >> k & 1u) << WK[k];
            if (k % SCALES[set.scale].n == 0) mk |= 1u << WK[k];      /* the root */
            dk |= 1u << WK[k];
        }
        for (k = 0; k < 4u; k++) { lk |= (uint32_t)(MTRK[k] == ui.sel) << BK[k]; mk |= 1u << BK[k]; }
        for (k = 4; k < 11u; k++) { lk |= (uint32_t)(prog_want == (int32_t)k - 4) << BK[k]; dk |= 1u << BK[k]; }
    } else {
        for (k = 0; k < NMENU; k++) { lk |= (uint32_t)(ui.menu == k) << WK[k]; dk |= 1u << WK[k]; }
    }
    if ((btn >> B_SEL & 1u) && !trk_table() && !pads_on() && (ui.mode == M_CARD || ui.mode == M_TFX || ui.mode == M_STEPS || ui.mode == M_MELODY || ui.mode == M_LOOP))      /* SEL: the first eight are the tracks */
        for (k = 0; k < 8u; k++) { lk = (lk & ~(1u << WK[k])) | (uint32_t)(ui.sel == k) << WK[k]; mk &= ~(1u << WK[k]); dk |= 1u << WK[k]; }
    lb |= (uint32_t)playing << B_PLAY | (uint32_t)(ui.rec || ui.gh_rec) << B_REC | (uint32_t)(ui.mode == M_STEPS) << B_SEQ |
          (uint32_t)(ui.mode == M_LIVE) << B_HOME | (uint32_t)(ui.mode == M_MELODY || ui.mode == M_LOOP) << B_ARP | (uint32_t)(ui.mode == M_SLOTS) << B_SAVE |
          (uint32_t)(fx_colour() || ui.mode == M_FXK || ui.mode == M_FXP || ui.mode == M_TFX) << B_FX | (uint32_t)(ui.mode == M_MELODY && ui.mel_hold) << B_SEL;
    if (playing && (step_no & 3u) == 0) lb |= LED_PLAY_GREEN;
    if (intro_t && !btn && !ui.keys) { intro_lights(); return; }
    plat_lights(lb | btn, lk, set.glow ? (1u << NB) - 1u : 0u, set.glow ? dk : 0u, set.glow ? set.glow : 1);
    plat_lights_mid(0, mk);
}
static uint8_t owed_;                    /* a picture was refused because it came too soon: it is drawn as soon as it may, not a whole 16 ms later */
static void picture(void);
void app_input_only(void) { input(); if (owed_) picture(); }

/* ---------------------------------------------------------------- screen --- */
/* ---- moving: a new page comes up softly out of the ground, in a sixth of a second; values run to where they go */
#define TR_MS 160u
static uint8_t mlanded_;                              /* the intro went to its end */
static struct { uint32_t t; uint8_t page, on, land; } tr;      /* land: it opens round the shaman, who stands there already */
static uint8_t rift_;                    /* 1: the page tears open and the tale stands behind it; 2: it closes over the tale again */
#define TR_LEN (rift_ ? rift_ == 1u ? 900u : 300u : tr.land ? 420u : TR_MS)
static float ease(float u) { u = 1.0f - fm_clampf(u, 0.0f, 1.0f); return 1.0f - u * u * u; }
static float an_v[40];
static float glide(uint32_t id, float to)      /* a value on its way */
{
    float d = to - an_v[id];
    an_v[id] = set.motion == 0 || fm_fabsf(d) < 0.5f ? to : an_v[id] + d * 0.38f;
    return an_v[id];
}
static uint8_t page_new = 2;             /* the page has just changed or is opening: all of it is sent */
static __attribute__((noinline)) void dimmed(uint32_t a, uint32_t from)      /* the canvas from this row on between night and itself, a of 32: all three colours at once, green above, red and blue below */
{
    uint32_t k, m = 0x07E0F81Fu, g = (T_BG | (uint32_t)T_BG << 16) & m, c;
    for (k = from * cv_w; k < cv_w * cv_h; k++) {
        c = swap16(cv_px[k]);
        c = (c | c << 16) & m;
        c = ((c * a + g * (32u - a)) >> 5) & m;
        cv_px[k] = swap16((uint16_t)(c | c >> 16));
    }
}
/* THE RIFT, as the intro has it, upright: where the page is torn the tale shows, and only that is sent; the panel keeps the rest of the page by itself. It never narrows
 * while it opens nor widens while it closes, so nothing stale is left behind */
static int32_t rift_at(int32_t y, float e)             /* half its width in this row; e 0 shut, 1 past both edges */
{
    float d = fm_fabsf((float)y - 118.0f) / 122.0f, j = 7.0f + 4.5f * fm_sin_turns(0.0137f * (float)y + 0.2f) + 2.5f * fm_sin_turns(0.061f * (float)y);
    return (int32_t)(200.0f * e - 74.0f * d * (1.0f - e) * (1.0f - e) + (j + (float)((uint32_t)(y / 6) * 2654435761u >> 29)) * fm_minf(1.0f, 5.0f * e));
}
static void rift_blit(uint32_t y, float u)
{
    float e = rift_ == 1u ? u * u * (3.0f - 2.0f * u) * (0.35f + 0.65f * u) : 1.0f - u * (2.0f - u); int32_t r, k; const uint16_t c = swap16(T_FG), g = swap16(T_ACC);
    for (r = 0; r < (int32_t)cv_h; r += 2) {
        int32_t w = rift_at((int32_t)y + r, e), l = 120 - w, z = 119 + w, n = r + 1 < (int32_t)cv_h ? 2 : 1; uint16_t *p = &cv_px[r * 240];
        if (rift_ == 1u) {
            if (w <= 0) continue;
            for (k = 0; k < n; k++) { if (l >= 0) { p[k * 240 + l] = c; if (w > 3) { p[k * 240 + l + 1] = c; if (((int32_t)y + r) % 22 < 8) p[k * 240 + l + 2] = g; } } if (z < 240) { p[k * 240 + z] = c; if (w > 3) { p[k * 240 + z - 1] = c; if (((int32_t)y + r) % 26 < 8) p[k * 240 + z - 2] = g; } } }
            if (l < 0) l = 0; if (z > 239) z = 239;
            w = z - l + 1; if (n == 2 && w < 240) for (k = 0; k < w; k++) p[l + w + k < 480 ? l + w + k : 479] = p[240 + l + k];      /* two rows, one after the other */
            lcd_blit((uint32_t)l, y + (uint32_t)r, (uint32_t)w, (uint32_t)n, p + l);
        } else {
            if (w <= 0) { lcd_blit(0, y + (uint32_t)r, 240, (uint32_t)n, p); continue; }
            if (l <= 0) continue;
            for (k = 0; k < n; k++) { p[k * 240 + l - 1] = p[k * 240 + z + 1] = c; if (l > 1) p[k * 240 + l - 2] = p[k * 240 + z + 2] = c; }
            { static uint16_t two[2][240]; static uint8_t t_; uint16_t *q = two[t_ ^= 1u]; for (k = 0; k < l; k++) { q[k] = p[240 - l + k]; if (n == 2) q[l + k] = p[480 - l + k]; } if (n == 2) for (k = 0; k < l; k++) p[l + k] = p[240 + k];
              lcd_blit(0, y + (uint32_t)r, (uint32_t)l, (uint32_t)n, p); lcd_blit((uint32_t)(240 - l), y + (uint32_t)r, (uint32_t)l, (uint32_t)n, q); }
        }
    }
}
static void page_blit(uint32_t y)
{
    float u = (float)(plat_ms() - tr.t) / (float)TR_LEN;
    if (!tr.on || u >= 1.0f || cv_w != 240u) {
        /* the panel takes 21 ms for a whole screen: only the rows that have changed are sent (now and then all, whatever happened to the panel) */
        static uint32_t sent[240];
        static uint8_t old_[4];
        uint32_t k, r, n = cv_h, a = 999, b = 0, o = !y ? 0u : y < 25u ? 3u : 1u + (y > 100u), all = page_new || ++old_[o] >= 60u;
        if (all) old_[o] = 0;
        if (y + n <= 240u) {
            for (r = 0; r < n; r++) {
                const px2_t *q = (const px2_t *)(const void *)&cv_px[r * 240u];
                uint32_t sum = 2166136261u;
                _Pragma("clang loop unroll_count(8)") for (k = 0; k < 120u; k++) sum = (sum ^ q[k]) * 16777619u;
                if (sum != sent[y + r]) { sent[y + r] = sum; if (a == 999u) a = r; b = r; }
            }
            if (!all) { if (a != 999u) lcd_blit(0, y + a, 240u, b - a + 1u, cv_px + a * 240u); return; }
        }
        lcd_blit(0, y, cv_w, cv_h, cv_px);
        return;
    }
    page_new = 2;
    if (rift_) { rift_blit(y, u); return; }
    if (!tr.land) dimmed(9u + (uint32_t)(23.0f * ease(u)), 0); else if (y != 22u) dimmed((uint32_t)(32.0f * u * (2.0f - u)), 0);
    lcd_blit(0, y, cv_w, cv_h, cv_px);
}
enum { PG_SLOTS, PG_LIVE, PG_STEPS, PG_MELODY, PG_FXK, PG_FXP, PG_MENU, PG_SOUND, PG_HELP, PG_BIG, PG_INTRO, PG_TRK, PG_LOOP, PG_DICE, PG_TFX, PG_THROW };
static uint8_t saver_was_;               /* the picture that leaves is the tale of the screensaver */
static void page_is(uint32_t p)
{
    if (page_new) page_new--;
    if (tr.on && plat_ms() - tr.t >= TR_LEN) tr.on = tr.land = rift_ = 0;      /* it is open (up to 5.1 this stayed on, and every page was drawn whole each time) */
    if (p == tr.page && saver_ == saver_was_) return;
    rift_ = saver_ && !saver_was_ ? 1u : saver_was_ && !saver_ ? 2u : 0u; saver_was_ = saver_;
    page_new = 2;
    tr.on = set.motion != 0;
    tr.land = tr.page == PG_INTRO && p == PG_LIVE && tr.land == 2u && mlanded_;
    tr.page = (uint8_t)p;
    tr.t = plat_ms();
}


static void center(int32_t x, int32_t w, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x + (w - text_w(f, s)) / 2, y, f, s, c);
}
static void skull_(float x, float y)                 /* the dancer's own head, still */
{
    static const int8_t SK[] = {0, -17, 8, -16, 13, -10, 13, -2, 9, 3, 8, 9, 5, 14, 0, 15}, SO[] = {2, -3, 6, -6, 10, -4, 8, 1, 4, 2}, NO[] = {0, 2, 2, 7, 0, 7};
    int32_t i;
    mpoly(SK, 8, x, y, 1.0f, 0.0f, T_FG);
    side_poly(SO, 5, x, y, 1.0f, 0.0f, 1.0f, T_BG); side_poly(SO, 5, x, y, 1.0f, 0.0f, -1.0f, T_BG);
    mpoly(NO, 3, x, y, 1.0f, 0.0f, T_BG);
    for (i = 0; i < 4; i++) cv_rect((int32_t)x - 5 + i * 3, (int32_t)y + 10 - vy, 1, 5, T_BG);
}
#include "pages.h"
#include "cast.h"
#include "alive.h"
#include "anatomy.h"
#include "shaman.h"
#include "myth.h"
#include "tale.h"
#include "dancer.h"

/* The stage: who lives in the sound, free, on the ground of its own sixteen steps (tall ones are struck hard, the lit one sounds).
 * Everything here is told by the sound: each track moves in its own way when it is struck, and leans to the step that struck it;
 * LENGTH is how big it is, TUNE how high, DIRT tears it, TONE is the light on it: fog on the left, rays on the right. Switched off, it sleeps */
static float st_x;
static void ground(uint32_t t);
static void stage(uint32_t t, uint32_t i)
{
    float lv = cur.t[t].on || ui.aud || !playing ? vz.lv[t] : 0.0f, x = 120.0f + st_x, y = 165.0f, z = 0.490f, m = set.motion ? 1.0f : 0.0f;
    float tone = an_v[28] - 50.0f, len = an_v[29] - 50.0f, dirt = an_v[30] - 50.0f, tune = an_v[31] - 50.0f;
    int32_t j, asleep = playing && !cur.t[t].on && !ui.aud;
    z *= 1.0f + len * 0.0024f;
    kT = tone * 0.02f; kL = len * 0.02f; kD = dirt * 0.02f;
    kF += (((ins[t] || (playing && fx_now()) || fx_colour()) ? 1.0f : 0.0f) - kF) * 0.15f;
    grown += (fm_clampf(0.6f * kF + 0.7f * over(kT) + 0.8f * vz.hold + da.drop + trip_v, 0.0f, 1.0f) - grown) * 0.02f;
    y -= tune > 0.0f ? tune * 0.16f : 0.0f;
    switch (t) {
    case T_KICK: y += 3.0f * lv * m; break;      /* it stamps, and the ground gives */
    case T_HAT: x += 3.0f * m * lv * (float)((int32_t)(vz.t * 40.0f) % 3 - 1); break;      /* it shivers */
    case T_DRONE: y -= m * (6.0f + 4.0f * fm_sin_turns(vz.t * 0.25f)); break;      /* it floats */
    case T_STAB: y -= 7.0f * lv * m; break;                                 /* it leaps */
    default: break;
    }
    if (tone > 4.0f && !asleep)                       /* the light behind it */
        for (j = 0; j < 20; j++) {
            float a = ((float)j + 0.5f) / 20.0f, sn = fm_sin_turns(a), co = fm_sin_turns(a + 0.25f), r = j & 1 ? 72.0f : 79.0f, l = tone * (0.30f + 0.40f * lv);
            if (co < 0.75f) bar_(120.0f + r * sn, 98.0f + r * co * 0.8f, 120.0f + (r + l) * sn, 98.0f + (r + l) * co * 0.8f, 1.6f, j & 1 ? T_LOW : T_MID);
        }
    cast_dance(t, i, t == T_PERC ? 120.0f : x, y, z, asleep ? 0.0f : fm_minf(1.0f, lv), ui.aud ? 1.0f : 0.0f);
    if (t == T_ACID || t == T_DRONE) {                /* the liquid ones never set; while one leafs through them they stand */
        float calm = fm_clampf((float)(plat_ms() - ui.brz_t - 250u) / 500.0f, 0.0f, 1.0f);
        if (plat_ms() - ui.brz_t > 250u) wavy(10, 229, 30, 164, m * calm * (t == T_ACID ? 6.0f * lv : 2.0f + 3.0f * lv), vz.t * (t == T_DRONE ? 0.3f : 1.3f));
    }
    if (ui.brz != 0.0f) aside(10, 229, 30, 164, (int32_t)(20.0f * ui.brz));
    if (dirt > 20.0f) rip(58, 182, 42, 162, (dirt - 20.0f) * 0.22f);
    paint(paint_as >= 0 ? (uint32_t)paint_as : ui.aud && vz.hold > 0.6f ? (uint32_t)P_MIRROR : HAND_OF[CAST[t][i][0]], lv);      /* a key held on: he who looks sees it in the mirrors */
    if (CAST[t][i][0] == F_MOL) (void)tx(6, 149, &FONT_XS, MOL[CAST[t][i][1]].name, T_MID);      /* what it is */
    if (tone < -4.0f || asleep)                       /* fog: every so many rows of it are gone */
        for (j = 30; j < 164; j += asleep ? 3 : clamp(12 + (int32_t)(tone * 0.18f), 3, 12)) rc(0, j, 240, 1, T_BG);
    if (asleep) txr(232, 150, &FONT_XS, "IT IS OFF", T_MID);
}
static void ground(uint32_t t)
{
    const trk_t *q = seen_trk(t);
    float lv = cur.t[t].on ? vz.lv[t] : 0.0f, m = set.motion ? 1.0f : 0.0f;
    int32_t j, at = playing ? seen_at(t, q) : -1, g = 167 + (t == T_KICK ? (int32_t)(3.0f * lv * m) : 0);
    for (j = 0; j < 16; j++) {                        /* the ground */
        int32_t sx = 21 + j * 12 + (j / 4) * 6, v = j < q->len ? q->vel[j] : 0, on = j == at && cur.t[t].on, h = v ? (v & 3) == 2 ? 6 : 3 : 1;
        if (j >= q->len) continue;
        if (v) {                                      /* a stone of the ring at the fire: a large one is struck hard */
            float z = h > 3 ? 5.0f : 3.4f, X = (float)sx + 5.0f, Y = (float)g + 5.0f - (on ? 2.0f : 0.0f);
            quad(X - z, Y, X - z * 0.5f, Y - z * 1.25f, X + z * 0.6f, Y - z * 1.15f, X + z, Y, on ? T_ACC : !cur.t[t].on ? T_LOW : (v & 3) == 2 ? T_FG : T_MID);
        } else rc(sx + 4, g + 4, 2, 1, on ? T_FG : T_LOW);
        if (on && v) st_x += (((float)sx - 115.0f) * 0.22f * m - st_x) * 0.12f;
    }
}
/* The sound's page. Above, the track with its number, which ALGORITHM turns; below, its sound between its neighbours, which PRESETS
 * turns. The one turned last is green, the other white: it is plain which of the two is under the hand. Between them who lives in it */
static void draw_sound(void)
{
    uint32_t t = ui.sel, i = cur.t[t].snd, k, look = LOOK_;
    int32_t yn = look ? 174 : 219, yk = look ? 200 : 177;      /* on the plate the knobs stand right under the creature they are led to, and its name is the caption */
    uint16_t ct = ui.pick ? T_FG : T_ACC, cs = ui.pick ? T_ACC : T_FG;
    int32_t x;
    char no[8] = "";
    int s, n;
    static uint32_t turn_;
    turn_++;
    ui.brz = fm_fabsf(ui.brz) < 0.04f || !set.motion ? 0.0f : ui.brz * 0.66f;      /* the next one slides in, short and straight */
    for (k = 0; k < 4u; k++) if (playing && handed(t * 4u + k)) an_v[28 + k] = fm_clampf((float)pj.kb[t][k] + hv[t * 4u + k], 0.0f, 100.0f); else (void)glide(28 + k, (float)pj.kb[t][k]);      /* taught to dance, it moves the body as the hand did */
    { static uint32_t was; uint32_t now = plat_ms(), d = now - was; was = now; alive_step(t, i, 0.001f * (float)(d > 60u ? 60u : d)); }
    num(no, (int32_t)i + 1); cat(no, "/"); num(no, NSND);
    for (n = 0; n < 3; n++) {                        /* the stage last: while it goes out to the panel (12 ms) nothing waits for it */
        static const uint8_t Y0[4] = {0, 28, 164, 240};
        s = n == 2 ? 1 : 2 * n;
        if (n < 2 && !page_new && !tr.on && (turn_ & 1u) == (uint32_t)n) continue;      /* the head and the foot by turns: that is thirty times a second still */
        if (s == 1 && !look) anatomy(t, i, fm_clampf(0.02f * (an_v[28] - 50.0f) + lf[t][LD_TONE], -1.0f, 1.0f), fm_clampf(0.02f * (an_v[29] - 50.0f) + lf[t][LD_LEN], -1.0f, 1.0f), fm_clampf(0.02f * (an_v[30] - 50.0f) + lf[t][LD_DIRT], -1.0f, 1.0f), 0.02f * (an_v[31] - 50.0f), 0.01f * (float)pj.mut[t]);
        cv_begin(240, (uint32_t)(Y0[s + 1] - Y0[s]), T_BG);      /* the stage in one piece: it is painted from itself */
        vy = Y0[s];
        if (s == 1) {
            float tone = 0.02f * (an_v[28] - 50.0f), len = 0.02f * (an_v[29] - 50.0f), dirt = 0.02f * (an_v[30] - 50.0f), tune = 0.02f * (an_v[31] - 50.0f), mu = 0.01f * (float)pj.mut[t];
            int asleep = playing && !cur.t[t].on && !ui.aud;
            if (look == 1u) stage(t, i); else if (look == 2u) alive(t, 97.0f, tone, len, dirt, tune, asleep); else an_draw(asleep, 1);
            if (look == 2u && ui.brz != 0.0f) aside(0, 239, 30, 164, (int32_t)(40.0f * ui.brz));
            if (pj.mut[t]) torn(PTOP, PTOP + PH, look ? mu : 0.35f * mu);
        } else if (s == 2) {
            ground(t);
        }
        rc(0, 0, 240, 30, T_BG);
        {                                            /* what else there is to do here, a line at a time */
            static const char *const H[4] = {"HOLD REC + KNOB: IT DANCES", "ALGORITHM: TRACK", "SEL + PRESETS: MUTATE", "OCT: MORE KNOBS"};
            char lh[28] = "SELECT: IT "; cat(lh, life_name(t, i));
            char rw[20] = "KNOBS "; num(rw, ui.crow + 1); cat(rw, " OF "); num(rw, (int32_t)crow_n()); cat(rw, "   OCT");
            track_title(t, 0, ui.crow && !(ui.btn >> B_SEL & 1u) ? rw : (ui.btn >> B_REC & 1u) && ui.rec_wait ? "TURN A KNOB, THEN LET GO" : kick_more() ? "OCT: ANOTHER FOUR" : hands_of(t) && (plat_ms() / 3000u & 1u) ? "TAP SEL: IT STANDS STILL" : mutated(t) && (plat_ms() / 3000u & 1u) ? "TAP SEL: AS BORN" : plat_ms() / 3000u % 3u == 0u && !*life_(t) ? lh : H[plat_ms() / 3000u & 1u ? 3u : plat_ms() / 6000u % 3u], ct);
        }
        x = tx(5, yn, &FONT_B, snd_name_of(t, i), cs);  /* its sound: the name, what it is like, which of the sixteen */
        x = tx(x + 7, yn + 3, &FONT_XS, snd_kind(t, i), T_FG);
        x = 236 - text_w(&FONT_XS, no) - x;
        txr(236, yn + 3, &FONT_XS, no, cs);
        if (x > text_w(&FONT_XS, "PRESETS") + 12) txr(231 - text_w(&FONT_XS, no), yn + 3, &FONT_XS, "PRESETS", T_MID);
        knobs(yk);
        page_blit(Y0[s]);
    }
    vy = 0;
}

static void intro_wave(uint32_t t, float hit)        /* no sound yet: what beats in him is made here */
{
    uint32_t n;
    if (a_t != T_KICK) alive_step(T_KICK, 15, 0.0f);
    ah_n++;                                          /* no sound yet: the wave is made here, and dies away */
    for (n = 0; n < AW; n++) ah_[ah_n % AH][n] = (int8_t)(110.0f * (0.25f + 0.75f * hit) * (0.6f * fm_sin_turns((float)n * 0.047f + (float)t * 0.0019f) + 0.4f * fm_sin_turns((float)n * 0.125f - (float)t * 0.0031f)));
    a_k = hit; a_e = 0.35f + 0.6f * hit;
    for (n = 0; n < 6u; n++) a_age[n] = 9.0f;
#ifndef KM_INTRO_OLD
    { static const uint16_t AT[4] = {IN_HIT2, IN_SKIN, IN_HIT1, IN_GRAB}; for (n = 0; n < 4u; n++) if (t > AT[n]) a_age[n] = 0.001f * (float)(t - AT[n]); }      /* each keeps its place */
#else
    if (t > IN_HIT1) a_age[t > IN_HIT2 ? 1 : 0] = 0.001f * (float)(t - IN_HIT1);
    if (t > IN_HIT2) a_age[0] = 0.001f * (float)(t - IN_HIT2);
#endif
}
#ifndef KM_INTRO_OLD
/* What flies about him. Nothing of it is remembered: each piece knows from its number when it is born and how it goes, so where it is follows from the time alone */
static void fleck(float x0, float y0, float x1, float y1, int thick, uint16_t c) { al(x0, y0, x1, y1, c); if (thick) { al(x0 + 1, y0, x1 + 1, y1, c); al(x0, y0 + 1, x1, y1 + 1, c); } }
static void wisps(float t)                           /* behind him: long wisps out of the rift, and a few embers in them */
{
    uint32_t i, j; float all = went(t, 420, 420) * (1.0f - 0.6f * went(t, 1900, 700)) * (1.0f - went(t, (float)IN_LAND, 420));
    for (i = 0; i < 14u; i++) {
        float L = 1000.0f + 700.0f * eh(i * 3u + 1u), v = (t + 1700.0f * eh(i * 3u + 2u)) / L, n = fm_floorf(v), x, h, a, px = 0, py = 0; uint32_t id = i * 5u + 60u + 31u * (uint32_t)n; int ember = i >= 9u;
        v -= n; a = all * fm_minf(1.0f, 5.0f * v) * (1.0f - v);      /* it comes, and thins out */
        if (t - v * L < 330.0f || a < 0.03f) continue;               /* (born before it was open) */
        x = 120.0f + (eh(id) - 0.5f) * 184.0f; h = 158.0f - 150.0f * v;
        for (j = 0; j < (ember ? 2u : 8u); j++) { float yy = h + (ember ? 4.0f : 6.0f) * (float)j, xx = x + (5.0f + 10.0f * v) * fm_sin_turns(0.011f * yy + eh(id + 1u) + 0.00023f * t); if (yy > 158.0f) break; if (j) fleck(px, py, xx, yy, ember || (j > 1u && j < 6u), blend(T_BG, ember ? T_ACC : T_FG, ember ? fm_minf(1.0f, 1.8f * a) : (j > 1u && j < 6u ? 0.38f : 0.24f) * a)); px = xx; py = yy; }
    }
}
static void shard(float t, float at, float x, float y, float vx, float vy_, int thick)      /* a splinter of the torn line: thrown at t = at, it falls and goes out */
{
    float u = 0.001f * (t - at), w = fm_maxf(0.0f, u - 0.030f), k = 1.0f - u / 0.62f;
    if (u <= 0.0f || k <= 0.0f) return;
    fleck(x + vx * w, y + (vy_ + 430.0f * w) * w, x + vx * u, y + (vy_ + 430.0f * u) * u, thick, blend(T_BG, T_FG, fm_minf(0.95f, 2.0f * k)));
}
static void splinters(float t)
{
    uint32_t i, j;
    for (i = 0; i < 12u; i++) { uint32_t n = 340u + i; float s = ((float)i + eh(n)) / 6.0f - 1.0f; shard(t, (float)IN_ROLL + 90.0f * fm_fabsf(s), 120.0f + 96.0f * s, 157.0f, 70.0f * s, -70.0f - 150.0f * eh(n + 26u) * (1.2f - fm_fabsf(s)), 1); }      /* the line tears */
    for (j = 0; j < 2u; j++) for (i = 0; i < 8u; i++) {              /* a hand breaks out of it, and comes down on its edge */
        uint32_t n = 200u + 40u * j + i; float m = j ? 1.0f : -1.0f, g = (float)(j ? IN_HIT1 : IN_GRAB); int up = i < 3u;
        shard(t, g - (up ? 160.0f : 6.0f) + 26.0f * eh(n), 120.0f + m * (up ? 74.0f : 88.0f) + 10.0f * (eh(n + 9u) - 0.5f), 160.0f, (eh(n + 18u) - 0.5f + 0.25f * m) * (up ? 60.0f : 150.0f), -(up ? 100.0f : 130.0f) - 130.0f * eh(n + 27u), i != 4u);
    }
    for (i = 0; i < 14u; i++) { uint32_t n = 300u + i; float s = ((float)i + eh(n)) / 7.0f - 1.0f; shard(t, (float)IN_SKIN + 50.0f * eh(n + 13u), 120.0f + 34.0f * s, 160.0f, 210.0f * s, -190.0f - 190.0f * eh(n + 26u) * (1.2f - fm_fabsf(s)), 1); }      /* his skull breaks through */
    for (i = 0; i < 24u; i++) {                      /* and crumbs of the other side fall off him as long as he climbs */
        uint32_t n = 400u + i; float at = i < 10u ? 1050.0f + 21.0f * (float)i : 1370.0f + 27.0f * (float)(i - 10u), up = climb(at), s = (eh(n) - 0.5f) * 2.0f, y = 158.0f - mi_.z * (158.0f - mixf(150.0f, 54.0f, up) - (i % 3u ? 62.0f + 26.0f * eh(n + 29u) : 44.0f));
        if (y < 156.0f) shard(t, at, 120.0f + s * (i % 3u ? 46.0f : 7.0f) * mi_.z, y, 14.0f * s, 0.0f, i % 3u != 1u);
    }
}
static void burst(float t)                          /* out of his heart at the blow: fast, then the air holds them, and they sink and go out */
{
    uint32_t i; float u = 0.001f * (t - (float)IN_HIT2);
    if (u <= 0.0f) return;
    for (i = 0; i < 34u; i++) {
        uint32_t n = 500u + i; float a = ((float)i + 0.8f * eh(n)) / 34.0f, v = 230.0f + 560.0f * eh(n + 40u), life = 0.40f + 0.75f * eh(n + 80u), w = fm_maxf(0.0f, u - 0.022f), c = fm_sin_turns(a + 0.25f), s = fm_sin_turns(a), r = v * (1.0f - fm_expf(-4.6f * u)) / 4.6f, q = v * (1.0f - fm_expf(-4.6f * w)) / 4.6f, k = 1.0f - u / life, y = 138.0f + s * r + 34.0f * u * u, y0 = 138.0f + s * q + 34.0f * w * w;
        if (k <= 0.0f || r < 12.0f) continue;
        fleck(124.0f + c * q, y0, 124.0f + c * r, y, i % 3u != 0u, blend(T_BG, i % 4u == 1u ? T_FG : T_ACC, fm_minf(1.0f, 1.7f * k)));
    }
    for (i = 0; i < 9u; i++) {                       /* embers: they stay longest, over his hands and antlers, and come slowly down */
        uint32_t n = 700u + i; float b = u - 0.10f - 0.05f * (float)i, k = fm_minf(1.0f, 4.0f * b) * (1.0f - 0.58f * b), x = 14.0f + 26.5f * (float)i + 8.0f * eh(n) + 5.0f * fm_sin_turns(0.4f * u + eh(n + 9u)), y = 12.0f + 112.0f * eh(n + 18u) + 26.0f * b;
        if (b > 0.0f && k > 0.0f && y < 172.0f) fleck(x, y, x, y + 1.0f, 1, blend(T_BG, i % 3u ? T_ACC : T_FG, 0.85f * k));
    }
}
static int lands(void) { return ui.mode == M_LIVE && !ui.full && set.home != 2 && IS_TRIBE(viz_now(1)) && !RISEN(viz_now(1), 114) && !(LOOK_); }      /* the page that comes has him over the tracks */
/* (0: only the light runs along the line, and it tears. 1: something under it pushes it up first; it still read as a curve from a hospital. With 1 IN_ROLL wants 280) */
#ifndef KM_WAVE
#define KM_WAVE 0.0f
#endif
static void draw_intro(void)
{   /* the screen has woken with a flat line (app_splash). One blow of the heart runs along it; the line tears and behind it lies some other place. The camera goes
     * nearer. A hand breaks out and takes hold of the edge, then the other, and they tear it wider; twice he heaves himself up, leaning to one side and to the
     * other, while the camera draws back; at the blow he lets go, his hands open, the antlers drive out of his skull and sparks out of his heart. The name shows
     * under the rift, at the blow it takes fire, and the green light stays. Then the page of the tracks, where he is the one body (the same with a cauldron: moodboard/verze_5.2/intro_kotel) */
    uint32_t ms = plat_ms() - intro_t, i;
    float t = (float)ms, hit = blow(t, (float)IN_HIT2, 240.0f), h1 = 0.30f * (blow(t, (float)IN_GRAB, 110.0f) + blow(t, (float)IN_HIT1, 130.0f)), after = t - (float)IN_HIT2,
          q = 0.30f * went(t, (float)IN_WORD, 110) + 0.70f * went(t, (float)IN_HIT2 - 10.0f, 90), glow = 0.012f + 0.988f * went(t, (float)IN_HIT2 - 10.0f, 200) * (0.55f + 0.45f * fm_expf(-fm_maxf(0.0f, after - 120.0f) / 300.0f));
    float land = lands() ? went(t, (float)IN_LAND, (float)(INTRO_MS - IN_LAND) + 25.0f) : 0.0f, name = lands() ? 1.0f - went(t, (float)IN_LAND, 300) : 1.0f;
    int32_t s;
    intro_wave(ms, fm_maxf(hit, h1));
    for (i = 0; i < NT; i++) { mon_[i] = 1.0f; mlv_[i] = 0.0f; }
    mlv_[T_KICK] = fm_maxf(hit, h1);
    mup_ = climb(t); mopen_ = 0.52f * went(t, (float)IN_ROLL - 10.0f, 430) + 0.22f * went(t, (float)IN_GRAB - 20.0f, 170) + 0.26f * went(t, (float)IN_HIT1 - 20.0f, 170) + 0.012f * fm_sin_turns(t / 1300.0f) * went(t, 1000, 300);      /* the hands tear it wider */
    mi_.crack = 0.3f * went(t, (float)IN_GRAB - 10.0f, 120) + 0.25f * went(t, (float)IN_HIT1 - 10.0f, 120) + 0.45f * went(t, (float)IN_HIT2 - 10.0f, 160);
    mgrow_ = 0.12f + 0.88f * went(t, (float)IN_HIT2, 420);
    mi_.z = 1.0f + 0.25f * (went(t, 300, 620) - went(t, 1240, 470));
    mlean_ = 13.0f * (went(t, 850, 270) - 2.0f * went(t, 1270, 330) + went(t, 1600, 260));
    mi_.jaw = 0.9f * went(t, 960, 140) * (1.0f - 0.8f * went(t, 1160, 200)) + 0.5f * went(t, 1400, 150) * (1.0f - went(t, 1600, 160)) + 0.6f * hit;
    mi_.go = went(t, (float)IN_HIT2 - 10.0f, 330); mi_.push = KM_WAVE * (1.0f - went(t, 290, 330));      /* the skin tears where it was pushed up */
    for (i = 0; i < 2u; i++) {                       /* a wrist: up out of the rift, over, down on its edge; and off it again */
        float g = (float)(i ? IN_HIT1 : IN_GRAB), over_ = went(t, g - 115.0f, 130);
        mi_.h[i].x = 58.0f + 12.0f * went(t, g - 200.0f, 200) + 18.0f * mi_.go;
        mi_.h[i].y = 214.0f - 90.0f * went(t, g - 270.0f, 190) + 31.0f * went(t, g - 85.0f, 90) - 2.5f * blow(t, g + 10.0f, 60.0f);
        mi_.h[i].turn = 0.40f * over_ * (1.0f - mi_.go) + 0.02f;
        mi_.h[i].curl = 0.10f - 0.95f * went(t, g - 40.0f, 90) * (1.0f - mi_.go) + 0.15f * mi_.go;
        mi_.h[i].front = t > g - 85.0f && mi_.go < 0.98f;
    }
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        mfirst_ = !s;
        if (ms < IN_ROLL) {
            /* what lies under the line pushes at it, twice, the second time harder; it gives like a skin and rings like a string, and wakes from there to both ends */
            float x0 = 16, y0 = 158, wide = 112.0f * went(t, 0, 130), p1 = KM_WAVE * blow(t, 45, 55.0f), p2 = KM_WAVE * went(t, 112, 130), ring = KM_WAVE * 3.2f * blow(t, 60, 70.0f) * (1.0f - went(t, 150, 100)) * fm_sin_turns(t / 62.0f);
            for (i = 0; i <= 52u; i++) {
                float x = 16.0f + 4.0f * (float)i, d = x - 120.0f, l = fm_fabsf(d), u = (float)i / 52.0f, k = (d + 9.0f) / 17.0f,
                      y = 158.0f - 9.0f * p1 * fm_expf(-k * k) - p2 * pushed(d) + ring * fm_sin_turns(1.5f * u);
                if (i) { uint16_t c = l > wide ? T_LOW : (l > wide - 16.0f && wide < 111.0f) || p2 * pushed(d) > 18.0f ? T_ACC : T_FG; al(x0, y0, x, y, c); al(x0, y0 + 1, x, y + 1, c); }
                x0 = x; y0 = y;
            }
        } else {
            cv_y1 = s ? 38 : 120;                    /* (above row 158) */
            for (i = 0; i < 3u && after > 0.0f; i++) {      /* the blow goes out of it through the whole night */
                float w = 0.001f * (after - 85.0f * (float)i), R = 16.0f + 330.0f * w, f = 1.0f - R / 236.0f;
                if (w > 0.0f && f > 0.0f) ROUND_(48u, 120.0f, 156.0f, 1.12f, 0.94f, R + 0.05f * R * awave(i, q_), blend(T_BG, T_FG, 0.55f * f * fm_minf(1.0f, 14.0f * w)))
            }
            cv_y1 = 120;
            wisps(t);
            if (land > 0.0f) m_land(land); else rising(240, 240);
        }
        if (s && ms > IN_WORD && name > 0.004f) {                     /* the letters: first like cut into the night, at the blow alight */
            uint16_t in = swap16(blend(T_FG, T_ACC, fm_minf(1.0f, 2.2f * glow))), let = swap16(blend(T_BG, swap16(in), q));
            cv_rect(0, 56, 240, 64, T_BG);           /* (what is not night from row 176 on would be a letter) */
            vy = 0;
            cv_y0 = 56;
            name_cut(120, 68, 20, 3.0f, 0.0f);
            cv_y0 = 0;
            vy = 120;
            word_glow(38, 56, 120, 0, 240, glow, (5.0f + 11.0f * went(t, (float)IN_HIT2 - 20.0f, 260)) * (0.2f + 0.8f * name));      /* (as it goes out its light draws in first) */
            if (q < 0.99f) for (i = 56u * 240u; i < 120u * 240u; i++) if (cv_px[i] == in) cv_px[i] = let;
            if (ms > IN_HIT2 + 280u) center(0, 240, 108, &FONT_XS, KM_VER, blend(T_BG, T_FG, fm_minf(1.0f, (after - 280.0f) / 250.0f)));
            if (name < 1.0f) dimmed((uint32_t)(32.0f * name), 56);
        }
        if (ms >= IN_ROLL) { if (land <= 0.0f) m_grip(); splinters(t); burst(t); }
        if (ms > IN_DARK && !lands()) dimmed(32u - (uint32_t)(23.0f * msm((t - (float)IN_DARK) / (float)(INTRO_MS - IN_DARK))), 0);
        vy = 0;
        page_blit((uint32_t)(120 * s));
    }
    mup_ = -9.0f; mgrow_ = 1.0f; mlean_ = 0.0f;
    tr.land = lands() ? 2 : 0;
}
#else
static void draw_intro(void)
{   /* a heart's line runs over the night, rolls itself up and closes into a green core; the camera draws back: it beats in the shaman, seen through.
     * The second blow drives antlers out of him and two more arms. The name runs together out of waves */
    uint32_t t = plat_ms() - intro_t, n, i;
    float e = fm_clampf(((float)t - (float)IN_BACK) / 660.0f, 0.0f, 1.0f), h1 = t > IN_HIT1 ? fm_expf(-(float)(t - IN_HIT1) / 200.0f) : 0.0f, h2 = t > IN_HIT2 ? fm_expf(-(float)(t - IN_HIT2) / 260.0f) : 0.0f, hit = fm_maxf(h1, h2),
          q = fm_clampf(((float)t - (float)IN_WORD) / 900.0f, 0.0f, 1.0f), roll = fm_clampf(((float)t - (float)IN_ROLL) / 380.0f, 0.0f, 1.0f), g = fm_clampf(((float)t - (float)IN_HIT2) / 420.0f, 0.0f, 1.0f);
    int32_t s;
    e = e * e * (3.0f - 2.0f * e); roll = roll * roll * (3.0f - 2.0f * roll); g = 1.0f - (1.0f - g) * (1.0f - g);
    intro_wave(t, hit);
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        if (t < IN_BACK) {                           /* the line, and how it closes */
            float R = 34.0f + 26.0f * (1.0f - roll), head = fm_minf(1.0f, (float)t / (float)IN_ROLL), x0 = 0, y0 = 0;
            for (i = 0; i <= 96u; i++) {
                float u = (float)i / 96.0f, p = (u - 0.5f) * 9.0f, beat = 46.0f * fm_expf(-14.0f * (p + 0.28f) * (p + 0.28f)) - 30.0f * fm_expf(-16.0f * (p - 0.30f) * (p - 0.30f)) + 9.0f * fm_expf(-3.0f * (p - 1.9f) * (p - 1.9f)) + 1.6f * fm_sin_turns(7.0f * u + 0.002f * (float)t),
                      lx = 240.0f * u, ly = 90.0f - beat, cx = 120.0f + R * fm_sin_turns(u - 0.5f), cy = 90.0f + R * fm_sin_turns(u - 0.25f), x, y;
                if (u > head) break;
                x = mixf(lx, cx, roll); y = mixf(ly, cy, roll);
                if (i) { uint16_t c = roll > 0.45f || head - u < 0.09f ? T_ACC : head - u < 0.35f ? T_FG : T_MID; al(x0, y0, x, y, c); al(x0, y0 + 1, x, y + 1, c); }
                x0 = x; y0 = y;
            }
            if (head < 1.0f) disc(x0, y0, 3.4f, T_ACC);
            if (roll > 0.5f) disc(120.0f, 90.0f, 26.0f * (roll - 0.5f), T_ACC);
        } else {
            if (t > IN_HIT1) rings_out(120.0f, 90.0f, 250.0f);
            if (!s) {                                /* (the second strip draws the same body) */
                an_x = 120.0f; an_y = 74.0f; an_s0 = 0; an.thin = 1.0f; an.dirt = 0.0f;
                an_z = 0.96f * fm_exp2f(3.6f * (1.0f - e));      /* twelve times as near, to its own size, round what beats in him */
                for (n = g < 1.0f ? 0u : 1u; n < (g > 0.0f ? 2u : 1u); n++) {
                    an.nb = an.ns = an.np = 0; a_seed = 15;
                    SEC(0);
                    c_kick(n ? 15u : 1u, 0.0f, 0.0f, 0.0f, hit, 0.0f);
                    if (g > 0.0f && g < 1.0f) an_copy(&OLD_[n], &an);
                }
                if (g > 0.0f && g < 1.0f) an_between(&OLD_[0], &OLD_[1], g);
                an_field();
            }
            an_draw(0, 0);
        }
        if (s && q > 0.0f) {
            cv_rect(24, 60, 192, 60, T_BG);
            vy = 0;
            name_cut(120, 66, 18, 3.0f, 0.0f);
            vy = 120;
            word_waves(60, 120, 8, 232, q, 0.0011f * (float)t);
        }
        vy = 0;
        page_blit((uint32_t)(120 * s));
    }
}
#endif

/* the first thing on the screen as it wakes, while the rest gets ready (a second about): night, and in it the line on which the intro begins */
void app_splash(void)
{
    lcd_fill(0, 0, 240, 240, 0);
#ifndef KM_INTRO_OLD
    lcd_fill(16, 158, 209, 2, RGB(70, 70, 70));
#endif
}

void app_ui_init(void)
{
    ui.held_step = 255;
    ui.last_ms = ui.touched = plat_ms();
    intro_t = plat_ms() | 1u;
    tr.page = PG_INTRO;
    lcd_fill(0, 0, 240, 240, THEMES[set.theme].c[0]);
}

/* fm1-base asks for a picture every 16 ms and no oftener: one that takes 20 was refused at its next turn, waited for another, and came 28 times a
 * second instead of 43. So whoever is refused is owed one, and gets it between the turns (app_input_only) */
static void picture(void)
{
    static uint32_t held_sel;
    uint32_t now = plat_ms(), d = now - ui.last_ms;
    static uint32_t ended;
    owed_ = d < 14u || (now - ended < (vz.big ? 1u : 3u) && !(tr.on && now - tr.t < TR_LEN) && !intro_t);      /* 60 pictures a second where the machine can, and after each one some time for the keys. Counted from its real end: up to 1.07 from what one takes on average, and after each quicker one it stood waiting */
    if (owed_) return;
    ui.last_ms = now;
    {                                                /* the battery comes to its last third: said once */
        static int8_t was = 3;
        int b = plat_battery();
        if (b >= 0 && b < 4) { if (b == 1 && was > 1) app_say("BATTERY", "1 OF 3"); was = (int8_t)b; }
    }
    viz_step((float)(d > 100u ? 100u : d) / 1000.0f);
    held_sel = ui.btn >> B_SEL & 1u ? (held_sel ? held_sel : now | 1u) : 0;
    {
        static void (*const DRAW[])(void) = {draw_slots, draw_live, draw_steps, draw_melody, draw_fxk, draw_pads, draw_menu, draw_sound, draw_help, draw_big, draw_intro, draw_trk, draw_loop, draw_dice, draw_tfx, draw_throw};
        static const uint8_t PAGE[10] = {PG_LIVE, PG_STEPS, PG_MELODY, PG_MENU, PG_FXK, PG_FXP, PG_SLOTS, PG_SOUND, PG_LOOP, PG_TFX};      /* by M_* */
        uint32_t p = PAGE[ui.mode];
        if (dice_held() >= 0 && !intro_t) {          /* a die is held: what it can be told */
            uint32_t b_;
            for (b_ = 0; b_ < NB; b_++) if ((ui.btn >> b_ & 1u) && dice_btn(b_) >= 0 && (ui.dice_used || now - ui.down_t[b_] > 220u)) p = PG_DICE;
        }
        if (ui.thr_t && now - ui.thr_t > 2600u) ui.thr_t = 0;
        if (p == PG_DICE) {} else if (ui.thr_t && !ui.full && (p == PG_LIVE || p == PG_FXK || p == PG_TFX || p == PG_SOUND)) p = PG_THROW;
        else if (trk_table() && (ui.seq_used || now - ui.down_t[B_SEQ] > 220u)) p = PG_TRK;
        else if (held_sel && now - held_sel > 600u && !ui.sel_used && !(p == PG_FXP && drops_on())) { p = PG_HELP; ui.learnt |= 16u; }
        else if ((ui.btn >> B_FX & 1u) && (ui.fx_used || now - ui.down_t[B_FX] > 220u)) p = PG_FXP;
        else if (p == PG_LIVE && (ui.full || set.home == 2)) p = PG_BIG;
        else if (set.idle && now - ui.touched > IDLE_S[set.idle] * 1000u && !ui.rec && !ui.keys && !ui.btn && p != PG_SLOTS) p = PG_BIG;      /* the tale comes from every page and with nothing playing too (up to 1.11 only from the main page while it played: on the unit nobody ever saw it) */
        if (intro_t) {
            mlanded_ = now - intro_t > INTRO_MS;
            if (now - intro_t > INTRO_MS || ui.keys || ui.btn || playing || !set.motion) intro_t = 0;      /* any key: get on with it */
            else p = PG_INTRO;
        }
        saver_ = p == PG_BIG && !ui.full && set.home != 2;
        vz.big = p == PG_BIG; if (!ui.full) myth_ = 0;
        page_is(p);
#ifdef KM_PROF
        { struct timespec a_, b_; static double mx[16], su[16]; static int nn[16], tot; clock_gettime(CLOCK_MONOTONIC, &a_);
        DRAW[p]();
        clock_gettime(CLOCK_MONOTONIC, &b_); { double ms = (b_.tv_sec - a_.tv_sec) * 1e3 + (b_.tv_nsec - a_.tv_nsec) / 1e6; int q = p == PG_LIVE ? 11 + (int)dimension_now() : (int)p; su[q] += ms; nn[q]++; if (ms > mx[q]) mx[q] = ms; if (++tot % 400 == 0) { int i_; for (i_ = 0; i_ < 16; i_++) if (nn[i_]) fprintf(stderr, "page %d avg %.2f max %.2f ms (%d)\n", i_, su[i_] / nn[i_], mx[i_], nn[i_]); fprintf(stderr, "--\n"); } } }
#else
        DRAW[p]();
#endif
        ended = plat_ms();
        vz.cost += ((float)(ended - now) - vz.cost) * 0.06f;      /* what a picture costs here, ms */
    }
}

void app_frame(void)
{
    input();
    ev_bar();
    ann_tick(plat_ms());
    picture();
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strncmp(what, "tale", 4)) { if (what[4]) tjump_ = (float)atoi(what + 4) * 0.1f; *got = (int)tt_; return 1; }
    if (!strncmp(what, "probe", 5)) {    /* probeT.SS.LLL (for measuring): track T alone, sound SS, LIFE LLL, in a plain figure */
        uint32_t t = (uint32_t)(what[5] - '0') & 7u, q, i, sn = (uint32_t)atoi(what + 7) % NSND; const char *l = strchr(what + 7, '.');
        for (q = 0; q < NT; q++) { cur.t[q].on = ev.base.t[q].on = (uint8_t)(q == t); *life_(q) = 0; }
        for (i = 0; i < 16u; i++) { cur.t[t].vel[i] = (uint8_t)(t == T_KICK || t == T_DRONE ? (i & (t == T_DRONE ? 15u : 3u)) == 0 : t == T_CLAP ? (i & 1u) == 0 : 1u + ((i & 3u) == 2u)); cur.t[t].note[i] = 0; }
        cur.t[t].len = 16; cur.t[t].pat = 8; cur.t[t].snd = (uint8_t)sn; ev.base.t[t] = cur.t[t]; *life_(t) = l ? (uint8_t)atoi(l + 1) : 0; *got = 0; return 1; }
    if (!strncmp(what, "way", 3)) { dn_way1_ = (uint8_t)(what[3] ? atoi(what + 3) + 1 : 0); *got = 0; return 1; }      /* (for photographs: every creature dances in this way) */
    if (!strncmp(what, "cast", 4)) { tcast1_ = (uint8_t)atoi(what + 4); *got = 0; return 1; }      /* (for photographs: only that one of the seven) */
    if (!strncmp(what, "aplife", 6)) { uint32_t n = 0; if (what[6]) *got = ap_life[(uint32_t)(what[6] - '0') & 7u]; else { for (uint32_t t = 0; t < NT; t++) n += ap_life[t] != 0; *got = (int)n; } return 1; }      /* one track's; how many tracks */
    if (!strncmp(what, "life", 4)) { *got = *life_((uint32_t)(what[4] - '0') & 7u); return 1; }
    if (!strncmp(what, "lf", 2) && what[3] == '.') { *got = (int)(100.0f * lf[(what[2] - '0') & 7][atoi(what + 4) & 7]); return 1; }
    if (!strncmp(what, "figure", 6)) { dfix_ = (uint8_t)atoi(what + 6); *got = 0; return 1; }      /* (for photographs: 1 to 10, only that figure; 0 as it comes) */
    if (!strcmp(what, "listlost")) { *got = (int)tl_lost_; return 1; }
    if (!strcmp(what, "list")) { *got = (int)tl_n_; return 1; }      /* taleN: the story at beat N / 10 (for photographs) */
    if (!strncmp(what, "nk", 2)) { *got = nk[(what[2] - '0') & 7][atoi(what + 4) & 7]; return 1; }
    if (!strcmp(what, "gest")) { *got = gs.on; return 1; }
    if (!strcmp(what, "gdone")) { *got = gs_done; return 1; }
    if (!strcmp(what, "crow")) { *got = ui.crow; return 1; }
    if (!strcmp(what, "after")) { *got = af_; return 1; }
    if (!strncmp(what, "voxsay", 6)) { vox_want = (uint8_t)(atoi(what + 6) + 1); *got = 0; return 1; }      /* (for tests: line N) */
    if (!strncmp(what, "voxwho", 6)) { vw_test = (uint8_t)(atoi(what + 6)); *got = 0; return 1; }      /* (for tests: 1 to 5 who speaks) */
    if (!strcmp(what, "vox")) { *got = vox_on(); return 1; }
    if (!strcmp(what, "halfbars")) { *got = half_end > bar_no ? (int)(half_end - bar_no) : 0; return 1; }
    if (!strcmp(what, "bare")) { *got = bare_at != 0xFFFFFFFFu; return 1; }
    if (!strcmp(what, "kicksnd")) { *got = cur.t[T_KICK].snd == ev.base.t[T_KICK].snd ? cur.t[T_KICK].snd : -1; return 1; }
    if (!strcmp(what, "bank")) { *got = ui.bank; return 1; }
    if (!strcmp(what, "frow")) { *got = ui.frow; return 1; }
    if (!strcmp(what, "srow")) { *got = ui.srow; return 1; }
    if (!strcmp(what, "thrown")) { *got = ui.thr_t ? (int)ui.thr_m : -1; return 1; }
    if (!strcmp(what, "onkeys")) { *got = ui.mode == M_MELODY && ui.hand; return 1; }
    if (!strcmp(what, "outspk")) { *got = out_spk(); return 1; }
    if (!strcmp(what, "drsame")) { static drift_t n_; uint32_t i_, d_ = 0; drift_keep(&n_); for (i_ = 0; i_ < sizeof n_; i_++) d_ |= (uint32_t)(((uint8_t *)&n_)[i_] ^ ((uint8_t *)&dr_was)[i_]); *got = !d_; return 1; }      /* all a drift can touch is as it was before the last one */
    if (!strncmp(what, "drat", 4)) { *got = dr_at[atoi(what + 4) & 3]; return 1; }
    if (!strcmp(what, "hands")) { int i_; *got = 0; for (i_ = 0; i_ < (int)NHAND; i_++) *got += hnd[i_].at != 0; }
    else if (!strncmp(what, "hv", 2)) *got = (int)hv[atoi(what + 2) % NHT];
    else if (!strncmp(what, "hbars", 5)) *got = hnd[atoi(what + 5) % NHAND].bars;
    else if (!strcmp(what, "mix")) *got = mix_.on ? mix_.x : -1;
    else if (!strcmp(what, "mixin")) *got = mix_.in;
    else if (!strcmp(what, "kbend")) *got = pj.bend;
    else if (!strncmp(what, "kshp", 4)) *got = kshp[atoi(what + 4) & 3];
    else if (!strncmp(what, "kbx", 3)) *got = pj.kfx2[atoi(what + 3) % 3];
    else if (!strncmp(what, "setev", 5)) { set.evolve = (uint8_t)(atoi(what + 5) % NEV); *got = 0; }      /* (for tests: it evolved by itself up to 5.0) */
    else if (!strncmp(what, "shelf", 5)) *got = what[5] ? shelf_.s[ui.sel][(what[5] - '0') & 7].used : ui.shelf;
    else if (!strncmp(what, "ap", 2) && what[2] >= '0' && what[2] <= '7') *got = ap_eq[what[2] - '0'][atoi(what + 4) % 3];
    else if (!strcmp(what, "movers")) *got = (int)mover(0, 0);
    else if (!strncmp(what, "eq", 2)) *got = eq_[(what[2] - '0') & 7][atoi(what + 4) & 3];
    else if (!strcmp(what, "krow")) *got = ui.krow;
    else if (!strcmp(what, "myth")) *got = myth_;
    else if (!strcmp(what, "playing")) *got = playing;
    else if (!strcmp(what, "bar")) *got = (int)bar_no;
    else if (!strcmp(what, "bpm")) *got = pj.bpm;
    else if (!strcmp(what, "style")) *got = cur.style;
    else if (!strncmp(what, "motif", 5)) *got = MOTIF(&pj.lp[(what[5] - '0') & 7]);
    else if (!strncmp(what, "few", 3)) *got = pj.few[atoi(what + 3) % NT];
    else if (!strncmp(what, "wide", 4)) *got = pj.wide[atoi(what + 4) % NT];
    else if (!strncmp(what, "mv", 2)) *got = pj.mv[(what[2] - '0') & 7][atoi(what + 4) % 3];
    else if (!strncmp(what, "seen", 4)) *got = seen_trk(ui.sel)->vel[atoi(what + 4) & 15];
    else if (!strncmp(what, "snote", 5)) *got = seen_trk(ui.sel)->note[atoi(what + 5) & 15];
    else if (!strcmp(what, "ghost")) *got = (int)gh_any;
    else if (!strcmp(what, "ghnow")) *got = playing ? (int)gh_on : 0;
    else if (!strcmp(what, "ghrec")) *got = ui.gh_rec;
    else if (!strncmp(what, "gl", 2) && what[2] >= '0' && what[2] <= '7') *got = pj.gl[what[2] - '0'];
    else if (!strncmp(what, "kb", 2)) *got = pj.kb[(what[2] - '0') & 7][atoi(what + 4) & 3];
    else if (!strcmp(what, "learnt")) *got = ui.learnt;
    else if (!strcmp(what, "memany")) *got = mem_any;
    else if (!strcmp(what, "rep")) *got = pj.rep;
    else if (!strcmp(what, "arpmode")) *got = pj.arp_mode;
    else if (!strcmp(what, "arprate")) *got = pj.arp_rate;
    else if (!strncmp(what, "later", 5)) *got = LATER(&pj.lp[(what[5] - '0') & 7]);
    else if (!strcmp(what, "arpbase")) *got = arp_base;
    else if (!strcmp(what, "handdeg")) *got = hand_deg;
    else if (!strncmp(what, "bend", 4)) *got = (int)(10.0f * vc[(what[4] - '0') % 5].bend);      /* tenths of a semitone */
    else if (!strncmp(what, "sung", 4)) *got = sung_v[atoi(what + 4) & 31] ? sung_d[atoi(what + 4) & 31] : -99;
    else if (!strcmp(what, "answers")) { int i_; *got = 0; for (i_ = 0; i_ < 32; i_++) *got += (sung_v[i_] & BY_ANSWER) != 0u; }
    else if (!strcmp(what, "chain")) *got = CHAIN;
    else if (!strcmp(what, "scene")) *got = pj.scene;
    else if (!strcmp(what, "flow")) *got = (int)flow;
    else if (!strcmp(what, "flowbars")) *got = flow_on ? (int)flow_bars : 0;
    else if (!strncmp(what, "melt", 4)) *got = melt_len[(what[4] - '0') & 7];
    else if (!strcmp(what, "swing")) *got = cur.swing;
    else if (!strcmp(what, "mode")) *got = ui.mode;
    else if (!strcmp(what, "rec")) *got = ui.rec;
    else if (!strcmp(what, "sel")) *got = ui.sel;
    else if (!strcmp(what, "drop")) *got = drop_st;
    else if (!strcmp(what, "landed")) *got = landed;
    else if (!strcmp(what, "pend")) *got = pend != 0;
    else if (!strcmp(what, "dirty")) *got = ui.dirty;
    else if (!strcmp(what, "evolve")) *got = set.evolve;
    else if (!strcmp(what, "theme")) *got = set.theme;
    else if (!strcmp(what, "pict")) *got = set.pict;
    else if (!strcmp(what, "prog")) *got = prog;
    else if (!strcmp(what, "arpkeys")) *got = (int)arp_keys;
    else if (!strcmp(what, "slot")) *got = set.slot;
    else if (!strcmp(what, "fx")) *got = (int)fx_now();
    else if (!strcmp(what, "rolls")) *got = (int)(fx_on & (FX_ROLLS | FX_LOOPS));
    else if (!strcmp(what, "hand")) *got = (int)fx_on;               /* the effects under a hand (fx: with the evolution's fill) */
    else if (!strncmp(what, "hand", 4)) { paint_as = atoi(what + 4) - 1; *got = 0; }      /* (for the sheets of drawings) */
    else if (!strncmp(what, "mut", 3)) *got = pj.mut[(what[3] - '0') & 7];
    else if (!strncmp(what, "kfx", 3)) *got = pj.kfx[(what[3] - '0') & 3];
    else if (!strcmp(what, "insel")) *got = ins[ui.sel];
    else if (!strcmp(what, "rolls")) *got = (fx_on & FX_ROLLS) != 0u;
    else if (!strcmp(what, "loops")) *got = (fx_on & FX_LOOPS) != 0u;
    else if (!strcmp(what, "step")) *got = (int)step_no;
    else if (!strcmp(what, "trip")) *got = pj.trip;
    else if (!strcmp(what, "colour")) *got = fx_colour() != 0;
    else if (!strcmp(what, "latch")) *got = (int)ui.latch;
    else if (!strncmp(what, "lpbars", 6)) *got = pj.lp[(what[6] - '0') & 7].bars;
    else if (!strncmp(what, "lpvel", 5)) *got = pj.lp[(what[5] - '0') & 7].vel[atoi(what + 7) & 63];
    else if (!strncmp(what, "lpnote", 6)) *got = pj.lp[(what[6] - '0') & 7].note[atoi(what + 8) & 63];
    else if (!strncmp(what, "lpmd", 4)) *got = pj.lp[(what[4] - '0') & 7].md[atoi(what + 6) & 31];
    else if (!strncmp(what, "lpv", 3)) *got = lpv[(what[3] - '0') & 7][0];
    else if (!strncmp(what, "kmod", 4)) *got = kmod[atoi(what + 4) & 3];
    else if (!strncmp(what, "kmv", 3)) *got = kmv[atoi(what + 3) & 3];
    else if (!strncmp(what, "ins", 3)) *got = ins[atoi(what + 3) % NT];
    else if (!strncmp(what, "fp", 2)) *got = pj.fx[atoi(what + 2) % NFP];
    else if (!strcmp(what, "projsize")) *got = (int)sizeof pj;
    else if (!strncmp(what, "on", 2)) *got = cur.t[atoi(what + 2) % NT].on;
    else if (!strncmp(what, "pat", 3)) *got = cur.t[atoi(what + 3) % NT].pat;
    else if (!strncmp(what, "len", 3)) *got = cur.t[atoi(what + 3) % NT].len;
    else if (!strncmp(what, "snd", 3)) *got = cur.t[atoi(what + 3) % NT].snd;
    else if (!strncmp(what, "hits", 4)) *got = hits[atoi(what + 4) % NT];
    else if (!strncmp(what, "vel", 3)) *got = cur.t[ui.sel].vel[atoi(what + 3) % 16];
    else if (!strncmp(what, "note", 4)) *got = cur.t[ui.sel].note[atoi(what + 4) % 16];
    else if (!strncmp(what, "knob", 4)) *got = pj.kb[T_KICK][atoi(what + 4) % 4];
    else return 0;
    return 1;
}
#endif
#undef FONT_XS
#undef FONT_B
#undef FONT_L
