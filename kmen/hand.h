/* SPDX-License-Identifier: MPL-2.0 */
/* The player's side of the hands (engine.h: hand_t) and of the two decks. Main loop only. */
static struct { uint8_t at; int32_t v, base; uint32_t start, last; int8_t b[128]; } hte[4];      /* being taught: which knob + 1, how far it is from where it stood, since when; by half steps, the last four bars */
static hand_t hd_in[NHAND], hd_was[NHAND], hd_aside[NHAND];      /* from a project just read; of the work before a slot was loaded; of the sounds made as new */
static uint32_t half_steps(void) { uint32_t f = plat_lock(), p = bar_no * 32u + step_no * 2u + half; plat_unlock(f); return p ? p - 1u : 0u; }
static const char *hand_name(uint32_t w)
{
    static const char *const F[8] = {"FILTER", "PHASER", "CRUSH", "DRIVE", "ECHO", "TIME", "REVERB", "PUMP"}, *const N[4] = {"TONE", "LENGTH", "DIRT", "TUNE"};
    return w >= 32u ? F[w & 7u] : w == 0u ? "PUNCH" : N[w & 3u];
}
static void hand_turn(uint32_t w, int32_t e, int32_t base)      /* REC held and a knob turned: w which (NHT), base where it stands */
{
    uint32_t i, k = 4;
    ui.rec_used = 1;
    if (!playing) { app_say("PRESS PLAY FIRST", ""); return; }
    for (i = 0; i < 4u; i++) if (hte[i].at == w + 1u) k = i;
    if (k == 4u) {
        for (k = 0; k < 4u && hte[k].at; k++) {}
        if (k == 4u) return;
        hte[k].v = 0; hte[k].base = base;
        hte[k].start = hte[k].last = half_steps();
        hte[k].b[hte[k].last & 127u] = 0;
        hte[k].at = (uint8_t)(w + 1u);
    }
    hte[k].v = clamp(hte[k].v + 2 * e, -base, 100 - base);
    hr_v[k] = (int8_t)hte[k].v;
    hr_at[k] = hte[k].at;
    app_say(hand_name(w), "FOLLOWS YOU");
}
static void hand_pass(void)              /* once a pass: where the hand is now goes down under the time */
{
    uint32_t k, p = half_steps();
    for (k = 0; k < 4u; k++) if (hte[k].at) {
        if (!playing || p < hte[k].last) { hte[k].at = 0; hr_at[k] = 0; continue; }
        if (p - hte[k].last > 127u) hte[k].last = p - 127u;
        while (hte[k].last < p) hte[k].b[++hte[k].last & 127u] = (int8_t)hte[k].v;
    }
}
static void hand_off(uint32_t w)
{
    uint32_t i, f = plat_lock();
    for (i = 0; i < NHAND; i++) if (hnd[i].at == w + 1u) hnd[i].at = 0;
    plat_unlock(f);
}
static void hands_let_go(void)           /* REC let go: what each knob has done goes round from now on, in as many bars as it took: one, two or four */
{
    uint32_t k, i, j, n, bars, p, f, any;
    for (k = 0; k < 4u; k++) if (hte[k].at) {
        static int8_t a[128];
        static hand_t h;
        p = hte[k].last;
        n = p - hte[k].start + 1u;
        bars = n <= 42u ? 1u : n <= 84u ? 2u : 4u;      /* (a hand lets go a little late) */
        n = bars * 32u;
        for (i = 0; i < n; i++) a[i] = (int8_t)hte[k].v;      /* where it was left it stays, until its turn comes again */
        for (i = p - hte[k].start >= n ? p - n + 1u : hte[k].start; i <= p; i++) a[i % n] = hte[k].b[i & 127u];
        h.at = hte[k].at; h.bars = (uint8_t)bars;
        for (any = i = 0; i < 32u; i++) {
            int32_t q = 0;
            for (j = 0; j < bars; j++) q += a[i * bars + j];
            h.d[i] = (int8_t)(q / (int32_t)bars);
            any |= h.d[i] > 1 || h.d[i] < -1;
        }
        hand_off(h.at - 1u);
        f = plat_lock();
        hr_at[k] = 0; hte[k].at = 0;
        if (any) {
            for (i = 0; i < NHAND && hnd[i].at; i++) {}
            if (i == NHAND) { for (i = 1; i < NHAND; i++) hnd[i - 1u] = hnd[i]; i = NHAND - 1u; }      /* no hand is free: the oldest lets go */
            hnd[i] = h;
        }
        plat_unlock(f);
        if (any) { char m[12] = ""; num(m, (int32_t)bars); cat(m, bars > 1u ? " BARS" : " BAR"); app_say(h.at == 1u ? "PUNCH DANCES" : h.at > 32u ? "FX DANCES" : (const char *[]){"TONE DANCES", "LENGTH DANCES", "DIRT DANCES", "TUNE DANCES"}[(h.at - 1u) & 3u], m); }
        else app_say(hand_name(h.at - 1u), "STILL");
        ui.learnt |= 512u;
        ui.dirty = 1;
    }
}
static int hands_of(uint32_t t) { uint32_t i, n = 0; for (i = 0; i < NHAND; i++) n += hnd[i].at && (hnd[i].at - 1u) / 4u == t; return (int)n; }      /* (t 8, 9: the effects) */
static void hands_rest(uint32_t t)       /* those of a track are taken off and laid aside */
{
    uint32_t i, j, f = plat_lock();
    for (i = 0; i < NHAND; i++) if (hd_aside[i].at && (hd_aside[i].at - 1u) / 4u == t) hd_aside[i].at = 0;
    for (i = 0; i < NHAND; i++) if (hnd[i].at && (hnd[i].at - 1u) / 4u == t) {
        for (j = 0; j < NHAND - 1u && hd_aside[j].at; j++) {}
        hd_aside[j] = hnd[i];
        hnd[i].at = 0;
    }
    plat_unlock(f);
}
static void hands_again(uint32_t t)
{
    uint32_t i, j, f = plat_lock();
    for (i = 0; i < NHAND; i++) if (hd_aside[i].at && (hd_aside[i].at - 1u) / 4u == t) {
        for (j = 0; j < NHAND && hnd[j].at; j++) {}
        if (j < NHAND) hnd[j] = hd_aside[i];
        hd_aside[i].at = 0;
    }
    plat_unlock(f);
}
/* A project has no room left where it is kept (3840 bytes). But a note needs six bits of its eight: the hands lie in the two that are over,
 * those of the scenes first, then those of the loops */
static int8_t *note_at(project_t *q, uint32_t i) { return i < 1024u ? &q->sc[i >> 7].t[i >> 4 & 7u].note[i & 15u] : &q->lp[(i - 1024u) >> 6].note[i & 63u]; }
static int8_t ks_in[4], ks_was[4];           /* the kick's fourth row (engine.h kshp), likewise; since 1.02, nothing there before: nothing is its own kick */
static int8_t nk_in[NT][8], nk_was[NT][8];   /* the eight more knobs (engine.h nk), since 1.03: seven bits each above a track's on / off in the scenes B to H, the last eight behind the kick's row */
static int8_t eq_in[NT][4], eq_was[NT][4];      /* the bands (engine.h eq_): of a project just read; of the work before a slot was loaded */
_Static_assert((sizeof hnd + sizeof eq_ + sizeof kshp + 8u) * 4u <= 1536u && NSCENE == 8 && NT == 8 && NLOOP == 8, "the hands fit into the notes");
static void hands_out(project_t *q)      /* into a copy that is about to be saved */
{
    uint32_t i;
    for (i = 0; i < 1536u; i++) {
        int8_t *n = note_at(q, i);
        uint32_t j = i >> 2, b = (j < sizeof hnd ? ((const uint8_t *)hnd)[j] : j < sizeof hnd + sizeof eq_ ? ((const uint8_t *)eq_)[j - sizeof hnd] : j < sizeof hnd + sizeof eq_ + sizeof kshp ? ((const uint8_t *)kshp)[j - sizeof hnd - sizeof eq_] : j < sizeof hnd + sizeof eq_ + sizeof kshp + 8u ? (uint8_t)nk[7][j - sizeof hnd - sizeof eq_ - sizeof kshp] : 0u) >> (2u * (i & 3u)) & 3u;      /* (then the bands, since 5.1: 5.0 left nothing there, and nothing is the middle) */
        *n = (int8_t)(uint8_t)((uint32_t)(note_fit(*n) - NOTE_LO) | b << 6);
    }
    for (i = 0; i < 56u; i++) { uint8_t *o = &q->sc[1u + (i >> 3)].t[i & 7u].on; *o = (uint8_t)((*o & 1u) | (uint32_t)(uint8_t)nk[i >> 3][i & 7u] << 1); }
}
static int ks_see(int8_t *k)             /* nothing strange */
{
    uint32_t i, bad = k[0] < 0 || k[0] > (int8_t)NSND;
    for (i = 1; i < 4u; i++) bad |= k[i] < -50 || k[i] > 50;
    if (bad) for (i = 0; i < 4u; i++) k[i] = 0;
    return bad != 0u;
}
static void hands_in(project_t *q, int there)      /* out of one just read; there: it has any (since 5.0) */
{
    uint32_t i;
    for (i = 0; i < sizeof hd_in; i++) ((uint8_t *)hd_in)[i] = 0;
    for (i = 0; i < sizeof eq_in; i++) ((uint8_t *)eq_in)[i] = 0;
    for (i = 0; i < 4u; i++) ks_in[i] = 0;
    for (i = 0; i < 64u; i++) nk_in[i >> 3][i & 7u] = 0;
    if (!there) return;
    for (i = 0; i < 56u; i++) { uint8_t *o = &q->sc[1u + (i >> 3)].t[i & 7u].on; nk_in[i >> 3][i & 7u] = (int8_t)((int8_t)*o >> 1); *o &= 1u; }
    for (i = 0; i < 1536u; i++) {
        int8_t *n = note_at(q, i);
        uint32_t v = (uint8_t)*n;
        *n = (int8_t)((int32_t)(v & 63u) + NOTE_LO);
        if (i < sizeof hd_in * 4u) ((uint8_t *)hd_in)[i >> 2] |= (uint8_t)(v >> 6 << (2u * (i & 3u)));
        else if (i < (sizeof hd_in + sizeof eq_in) * 4u) ((uint8_t *)eq_in)[(i >> 2) - sizeof hd_in] |= (uint8_t)(v >> 6 << (2u * (i & 3u)));
        else if (i < (sizeof hd_in + sizeof eq_in + sizeof ks_in) * 4u) ((uint8_t *)ks_in)[(i >> 2) - sizeof hd_in - sizeof eq_in] |= (uint8_t)(v >> 6 << (2u * (i & 3u)));
        else if (i < (sizeof hd_in + sizeof eq_in + sizeof ks_in + 8u) * 4u) ((uint8_t *)nk_in[7])[(i >> 2) - sizeof hd_in - sizeof eq_in - sizeof ks_in] |= (uint8_t)(v >> 6 << (2u * (i & 3u)));
    }
    for (i = 0; i < 64u; i++) if (nk_in[i >> 3][i & 7u] < -50 || nk_in[i >> 3][i & 7u] > 50) nk_in[i >> 3][i & 7u] = 0;
    ks_see(ks_in);
    for (i = 0; i < NHAND; i++) if (hd_in[i].at > NHT || (hd_in[i].bars != 1u && hd_in[i].bars != 2u && hd_in[i].bars != 4u)) hd_in[i].at = 0;
    for (i = 0; i < sizeof eq_in; i++) if (((int8_t *)eq_in)[i] < -50 || ((int8_t *)eq_in)[i] > 50) ((int8_t *)eq_in)[i] = 0;
}

/* TWO DECKS: OCT held and SELECT turned, the next scene comes in by hand, a track after another, the drums' top first, the bass and the kick
 * last; turned back, it goes again. The track that is on the edge draws a veil over itself and takes it off as the other one */
static struct { uint8_t on, from, to, in; int32_t x; } mix_;      /* x 0..100; in: the tracks that are the new scene's already */
static const uint8_t DECK[NT] = {T_PERC, T_HAT, T_CLAP, T_DRONE, T_STAB, T_ACID, T_BASS, T_KICK};
static void mix_put(void)                /* the tracks as x says */
{
    uint32_t i, m = 0;
    for (i = 0; i < NT; i++) {
        uint32_t t = DECK[i], is = mix_.in >> t & 1u, want = mix_.x * 2 >= (int32_t)(2u * i + 1u) * 100 / 8, a = is ? mix_.to : mix_.from, b = is ? mix_.from : mix_.to;
        float v = 1.0f - fm_fabsf((float)mix_.x - 12.5f * ((float)i + 0.5f)) / 6.25f;
        int same = !memcmp(&pj.sc[mix_.from].t[t], &pj.sc[mix_.to].t[t], sizeof(trk_t));
        veil_to[t] = v > 0.0f && t != T_KICK && !same && mix_.on ? v : 0.0f;
        if (is == want) continue;
        pj.sc[a].t[t] = ev.base.t[t]; sc_held[a][t] = ev.held[t];      /* what was done to it meanwhile stays with its scene */
        ev.base.t[t] = pj.sc[b].t[t]; ev.held[t] = sc_held[b][t];
        mix_.in ^= (uint8_t)(1u << t);
        m |= 1u << t;
    }
    if (m) give_soon(&ev.base, m);
}
static void mix_end(void)                /* over to the nearer one */
{
    uint32_t t, to;
    char n[2] = "A";
    if (!mix_.on) return;
    mix_.x = mix_.x >= 50 ? 100 : 0;
    mix_.on = 0;
    mix_put();
    to = mix_.x ? mix_.to : mix_.from;
    pj.scene = (uint8_t)to;
    ev.base.style = pj.sc[to].style; ev.base.swing = pj.sc[to].swing; ev.base.id = pj.sc[to].id; ev.base.used = 1;
    pj.sc[to] = ev.base;
    for (t = 0; t < NT; t++) { sc_held[to][t] = ev.held[t]; veil_to[t] = 0.0f; }
    give_soon(&ev.base, 0x80000000u);
    ev.born = ev.last = bar_live;
    mixing = 0;
    n[0] = (char)('A' + to);
    app_say("SCENE", n);
    ui.dirty = 1;
}
