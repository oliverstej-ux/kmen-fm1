/* SPDX-License-Identifier: MPL-2.0 */
/* The evolution: tekno is a loop that never stands still. The player's groove is the theme (ev.base); over it, every
 * fourth bar ends in a fill, every eighth brings variations, every sixteenth another set of layers. Breaks and
 * drops are the player's; only the AUTOPILOT makes them by itself. What the player touched stays as they left it (ev.held). AUTOPILOT also makes new grooves. */
enum { EV_OFF, EV_SOFT, EV_LIVE, EV_AUTO, NEV };
static const char *const EVNAME[NEV] = {"OFF", "GENTLE", "LIVE", "AUTOPILOT"};
static struct {
    scene_t base;
    uint8_t held[NT];                    /* 1: the player set this one: neither its notes nor its on / off change */
    uint32_t last;                       /* the bar seen last */
    uint32_t land;                       /* a drop under way: the bar it is let go in */
    uint32_t born;                       /* the bar this theme began in: no break before it has been heard */
    uint32_t start;                      /* a drop to come: the bar it begins in (0: none) */
    uint8_t drop, plan, prog_user;       /* drop: the evolution holds the drop key */
} ev;

/* THE FLOW: OCT held, the next scene comes in over four, eight or sixteen bars, a track after another, the drums' top first and the kick last,
 * each melting into its new self (engine.h melt). The scene is the new one from the start (ev.base); in cur these tracks are still the old one's */
static uint32_t flow, flow_from_bar, flow_bars;      /* the tracks still to come; the bar it began in, and how many it takes */
static uint8_t flow_on, flow_sw;                      /* .. it is under way; the swing it began with */
static int8_t flow_prog;                             /* .. and the harmony: it stays until all is there */
static void melt_stop(uint32_t m) { uint32_t t; for (t = 0; t < NT; t++) if (m >> t & 1u) { if (melt_len[t]) veil_to[t] = 0.0f; melt_len[t] = melt_new[t] = 0; } }
static uint8_t mixing;                   /* two scenes on two decks (hand.h) */
static uint8_t flow_from;

static void give_(const scene_t *s, uint32_t mask, uint32_t soon)      /* tracks for the next bar; at once while nothing plays */
{
    uint32_t f = plat_lock(), t;
    for (t = 0; t < NT; t++)
        if (mask >> t & 1u)
            nxt.t[t] = s->t[t];
    flow &= ~mask;
    melt_stop(mask);
    if (mask >> 31) {
        nxt.style = s->style;
        nxt.swing = s->swing;
        nxt.id = s->id;
    }
    pend |= mask;
    pend_soon = (pend_soon & ~mask) | soon;
    if (!playing)
        bar_start();
    plat_unlock(f);
}
static void give(const scene_t *s, uint32_t mask) { give_(s, mask, 0); }
static void give_soon(const scene_t *s, uint32_t mask) { give_(s, mask, mask); }      /* by hand: on the next beat */
#define ALL_TRACKS (0x80000000u | ((1u << NT) - 1u))
static void ev_theme(const scene_t *s)   /* a new theme: nothing is held any more */
{
    uint32_t t, f = plat_lock();
    flow = 0;
    flow_on = 0;
    melt_stop(0xFFu);
    plat_unlock(f);
    ev.base = *s;
    for (t = 0; t < NT; t++)
        ev.held[t] = 0;
    ev.prog_user = 0;
    ev.last = ev.born = bar_live;
    ev.drop = 0;
    ev.start = 0;
    prog_want = 0;
}
static void flow_take(uint32_t m)        /* a track that has not come yet is touched: it comes now, and the hand changes the new one */
{
    uint32_t f, t;
    if (!(m &= flow)) return;
    f = plat_lock();
    for (t = 0; t < NT; t++) if (m >> t & 1u) { cur.t[t] = ev.base.t[t]; tpos[t] %= cur.t[t].len ? cur.t[t].len : 1u; }
    pend &= ~m;
    pend_soon &= ~m;
    flow &= ~m;
    melt_stop(m);
    plat_unlock(f);
}
/* before the player's hand changes a step of track t: what still waits for the beat is taken now, so the change lands on what
 * was chosen and is not swept away with the old notes; what only the evolution had in mind for it is dropped */
static trk_t *own(uint32_t t)
{
    uint32_t f, m = 1u << t;
    flow_take(m);
    f = plat_lock();
    if (pend & pend_soon & m) {
        cur.t[t] = nxt.t[t];
        tpos[t] %= cur.t[t].len ? cur.t[t].len : 1u;
    }
    pend &= ~m;
    pend_soon &= ~m;
    plat_unlock(f);
    return &cur.t[t];
}
static void ev_touch(uint32_t t)         /* the player changed track t (cur): it is part of the theme now */
{
    ev.base.t[t] = cur.t[t];
    ev.held[t] = 1;
}

/* the layers a section plays: kick 1, bass 2, hat 4, clap 8, perc 16, acid 32, stab 64, drone 128 */
static const uint8_t PLANS[8] = {0x57, 0x3F, 0x7F, 0xD7, 0xB7, 0xFF, 0x6F, 0x97};

/* the AUTOPILOT at the mixing desk, a bar at a time over a page of thirty-two: the hats and the drums come in dull and open up; while the melody
 * speaks, the drone steps aside; and the last bar before a turn goes without its lows, so that they land on the one. What the player holds is left alone */
static void ap_desk(uint32_t b, int on)
{
    uint32_t t, k, p = b & 31u;
    for (t = 0; t < NT; t++) for (k = 0; k < 3u; k++) {
        int32_t v = 0;
        if (on && !ev.held[t] && drop_st == DR_OFF) {
            if (k == 2u && (t == T_HAT || t == T_PERC) && p < 8u && b >= 32u) v = -28 + 4 * (int32_t)p;
            if (k == 1u && t == T_DRONE && p >= 8u && p < 24u) v = -16;
            if (k == 0u && (t == T_KICK || t == T_BASS) && (p == 31u || p == 15u)) v = t == T_BASS ? -50 : -34;
        }
        ap_eq[t][k] = (int8_t)v;
    }
}
/* .. and it lets one, two or three of the sounds live their own way (life.h), for eight bars or more, coming and going by a little a bar. Only those that stand
 * still: what the player has set is theirs, as is a track under their hand; never the kick, which carries the set. Switched off, all of it is gone at once */
static void ap_lives(uint32_t b, int on)
{
    static uint8_t to[NT]; static uint32_t was = ~0u; uint32_t t;
    if (!on) { for (t = 0; t < NT; t++) ap_life[t] = to[t] = 0; was = ~0u; return; }
    if (b / 8u != was) {                               /* a new turn: who, and how much */
        uint32_t h = (b / 8u + 1u) * 2654435761u ^ rs, n; was = b / 8u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
        n = b < 8u ? 0u : 1u + h % 3u;                 /* (first it is heard as it is) */
        for (t = 0; t < NT; t++) if (h >> (8u + t) & 1u) to[t] = 0;      /* every other one stays for another turn */
        for (t = 0; t < NT; t++) n -= n && to[t];
        for (t = 0; n && t < 12u; t++) { uint32_t k; h = h * 1664525u + 1013904223u; k = 1u + (h >> 24) % (NT - 1u); if (!to[k] && cur.t[k].on && !ev.held[k] && !*life_(k)) { to[k] = (uint8_t)(32u + (h >> 16 & 31u)); n--; } }
    }
    for (t = 1; t < NT; t++) {
        int32_t v = ap_life[t], g = ev.held[t] || *life_(t) ? 0 : to[t];
        ap_life[t] = (uint8_t)(v < g ? (v + 12 < g ? v + 12 : g) : v - 12 > g ? v - 12 : g);
    }
}
static uint8_t ev_gest, ev_gbars, ev_gseen;      /* the AUTOPILOT's own gesture instead of a drop (engine.h GS_*): which, how many bars, until the next landing */
static void ev_bar(void)                 /* once a bar, from the main loop: what the next one brings */
{
    static scene_t s;
    uint32_t b = bar_live, n = b + 1u, t, lv = set.evolve, style, hand = 1;
    if (!playing || lv == EV_OFF) {
        ev.drop = 0;
        ev.start = 0;
        ev.last = b;
        ap_desk(b, 0); ap_lives(b, 0);
        return;
    }
    if (b == ev.last)
        return;
    ap_desk(b, lv == EV_AUTO); ap_lives(b, lv == EV_AUTO);
    if (b < ev.last) { ev.born = b; ev.drop = 0; ev.start = 0; }      /* (PLAY again: the bars count from the top) */
    for (t = 0; t < NT; t++) hand &= ev.held[t];      /* all of it built by hand: no breaks and no harmony but the player's */
    ev.last = b;
    style = ev.base.style;
    if (ev.drop && b >= ev.land)
        ev.drop = 0;                         /* let go: it lands on the next bar */
    if (ev.start && b >= ev.start) {
        ev.start = 0;
        if (lv == EV_AUTO && chance(55)) {   /* not always the same: the kick climbs, the beat coils up, all of it drowns or dives */
            static const uint8_t G[8] = {GS_CLIMB, GS_COIL, GS_SINK, GS_DIVE, GS_FAKE, GS_GALLOP, GS_STACK, GS_ROLL};
            static const char *const N[8] = {"KICK CLIMBS", "COILS UP", "DROWNS", "DIVES", "FAKE DROP", "GALLOP", "THEY GATHER", "CLAP ROLL"};
            uint32_t g = rnd(8);
            ev_gest = G[g]; ev_gbars = (uint8_t)(ev.land > b + 2u ? 4u : 2u); ev_gseen = gs_done;
            app_say("AUTOPILOT:", N[g]);
            if (chance(40)) vox_want = (uint8_t)(1u + rnd(NVOX));      /* now and then somebody speaks out of the hole */
        } else if (lv == EV_AUTO) { ev.drop = 1; app_say("AUTOPILOT: DROP", ""); }
    }
    if (fx_on >> FX_DROP & 1u && !ev.drop)
        return;                              /* the player builds a drop: hands off */
    /* the end of four bars: something happens on the last beat */
    if (lv == EV_AUTO && n % 16u == 12u && !hand && !flow && !mixing && !ev.drop && n - ev.born >= 10u && (n % 32u == 28u ? chance(80) : chance(25))) {
        ev.start = n + 2u * rnd(2); ev.land = n + 3u;
    }
    if (n % 4u == 0u && !ev.drop && !ev_gest && !ev.start && !hand) {
        static const uint8_t F[8] = {FX_SROLL, FX_ECHO, FX_HIGH, FX_LOW, FX_ECHO, FX_SROLL, FX_STUT, FX_TAPE};      /* (never the kick's roll: it sounds as if a finger's had stuck) */
        uint32_t big = n % 16u == 0u, r = rnd(big && lv == EV_AUTO ? 8 : 6);      /* (what sounds like a fault, stutter and tape, only on the autopilot's big turns) */
        if (lv >= EV_LIVE || big || chance(50)) {
            fill_gap = (uint8_t)(chance(big ? 70 : 35));
            fill_fx = 1u << F[r] | (big ? 1u << FX_ECHO : 0u);
        }
    }
    if (flow || mixing) return;              /* a scene is flowing in: nothing else moves meanwhile */
    s = cur;
    if (pend)
        for (t = 0; t < NT; t++)
            if (pend >> t & 1u) s.t[t] = nxt.t[t];
    if (n % 16u == 0u) {                     /* a new section */
        uint32_t mask = 0, plan;
        if (lv == EV_AUTO && n % 32u == 0u) {    /* the autopilot turns the page: the same style, or its twin */
            uint32_t st = chance(25) ? style ^ 4u : style;
            uint8_t kept[NT];
            gen_scene(&s, st);
            for (t = 0; t < NT; t++) { kept[t] = ev.held[t] || (melodic(t) && ev.base.t[t].pat >= LP0); if (kept[t]) s.t[t] = ev.base.t[t]; }
            if (st != style) pj.bpm = (uint8_t)((pj.bpm * 3u + STYLE_BPM[st] + 2u) / 4u);
            ev_theme(&s);
            for (t = 0; t < NT; t++) ev.held[t] = kept[t];
            ev.last = b;
            give(&s, 0x80000000u);
        }
        do plan = rnd(8); while (plan == ev.plan);
        ev.plan = (uint8_t)plan;
        for (t = 0; t < NT; t++) {
            if (ev.held[t]) continue;
            s.t[t] = ev.base.t[t];           /* home to the theme, then a step away from it */
            vary_trk(&s.t[t], t, style, lv == EV_SOFT ? 1u : 2u + rnd(2));
            s.t[t].on = (uint8_t)(PLANS[plan] >> t & 1u);
            if ((t == T_ACID || t == T_STAB || t == T_PERC || t == T_DRONE) && chance(lv == EV_SOFT ? 15 : 45))
                s.t[t].snd = pick(SOUNDS[style & 7u][t]);
            mask |= 1u << t;
        }
        give(&s, mask);
        if (!ev.prog_user && !hand) {
            static const int8_t P[6] = {0, 0, 5, 3, 1, 0};
            prog_want = lv == EV_SOFT ? 0 : P[rnd(6)];
        }
    } else if (n % 8u == 0u) {               /* halfway: the same section, told differently */
        uint32_t mask = 0;
        for (t = 0; t < NT; t++) {
            if (ev.held[t] || !chance(lv == EV_SOFT ? 40 : 75)) continue;
            vary_trk(&s.t[t], t, style, 1u + rnd(3));
            mask |= 1u << t;
        }
        t = T_CLAP + rnd(NT - T_CLAP);       /* and a layer comes or goes */
        if (lv != EV_SOFT && !ev.held[t]) { s.t[t].on ^= 1u; mask |= 1u << t; }
        if (!s.t[T_ACID].on && !s.t[T_STAB].on && !ev.held[T_STAB]) { s.t[T_STAB].on = 1; mask |= 1u << T_STAB; }
        give(&s, mask);
        if (!ev.prog_user && !hand && lv != EV_SOFT)
            prog_want = (int8_t)(chance(50) ? 0 : chance(50) ? 5 : 3);
    } else if (n % 4u == 0u && lv != EV_SOFT) {
        static const uint8_t W[4] = {T_HAT, T_PERC, T_ACID, T_STAB};
        t = W[rnd(4)];
        if (!ev.held[t]) { vary_trk(&s.t[t], t, style, 2); give(&s, 1u << t); }
        if (!ev.held[T_KICK] && chance(50)) { vary_trk(&s.t[T_KICK], T_KICK, style, 1); give(&s, 1u << T_KICK); }
    }
}
static uint32_t ev_plan(void) { return ev.plan; }
