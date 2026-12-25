/* SPDX-License-Identifier: MPL-2.0 */
/* The loops: eight melodies of up to four bars, kept with the project. A melodic track plays one of them instead of its own
 * sixteen steps (trk_t.pat 16 + n); every loop runs with the bars since PLAY, so whichever is called comes in at the right
 * place. REC writes what is played, and how TONE and DIRT are turned while it runs. Main loop only; the interrupt reads. */
#define MOTIF(l) (l)->rsv[1]             /* 1..64: the loop is that motif, untouched; 0: anything else */
static loop_t lp_was;                    /* the loop as it was before the last change to it */
static uint8_t lp_was_i, lp_take;        /* .. which; this take has been kept already */
static uint8_t lp_rev;                   /* counts the changes: the window on STEPS looks again */
static uint8_t lp_bar;                   /* STEPS: the bar in the window */
static uint32_t lp_cur;                  /* REC while nothing plays: the step to be written */

static int lp_of(uint32_t t) { return melodic(t) && cur.t[t].pat >= LP0 ? (int)(cur.t[t].pat - LP0) & 7 : -1; }
static void lp_keep(uint32_t n) { lp_was = pj.lp[n]; lp_was_i = (uint8_t)n; lp_was_ok = 1; dr_ok = 0; ui.dirty = 1; }
static void lp_undo(void)
{
    loop_t x = pj.lp[lp_was_i];
    uint32_t f = plat_lock();
    pj.lp[lp_was_i] = lp_was;
    pj.lp[lp_was_i].rsv[0] = x.rsv[0];   /* (the chain of scenes lives here, and is no part of the loop) */
    plat_unlock(f);
    lp_take = 0;
    lp_was = x;
    lp_rev++;
    ui.dirty = 1;
}
static void lp_call(uint32_t n)          /* track ui.sel plays loop n from the next beat */
{
    static scene_t s;
    undo_mark(1u << ui.sel);
    s.t[ui.sel] = cur.t[ui.sel];
    s.t[ui.sel].pat = (uint8_t)(LP0 + n);
    s.t[ui.sel].on = 1;
    s.t[ui.sel].len = 16;
    give_soon(&s, 1u << ui.sel);
    ev.base.t[ui.sel] = s.t[ui.sel];
    ev.held[ui.sel] = 1;
    lp_cur = 0;
    lp_bar = 0;
    ui.dirty = 1;
}
/* the loop REC writes into: the one the track plays, or the first empty one, which it then plays at once */
static loop_t *lp_mine(void)
{
    int n = lp_of(ui.sel);
    loop_t *l;
    if (n < 0) {
        trk_t *k = own(ui.sel);
        for (n = 0; n < 7 && pj.lp[n].used; n++) {}
        k->pat = (uint8_t)(LP0 + n);
        k->on = 1;
        k->len = 16;
        ev_touch(ui.sel);
    }
    l = &pj.lp[n];
    if (!lp_take) { lp_keep((uint32_t)n); lp_take = 1; }
    if (!l->used) { l->used = 1; if (!l->bars) l->bars = 4; }
    MOTIF(l) = 0;                        /* (whatever comes now is the player's own) */
    return l;
}
static uint32_t lp_len(const loop_t *l) { return (l->bars ? l->bars : 4u) * 16u; }
static uint32_t lp_at(const loop_t *l) { return (bar_no * 16u + step_no) % lp_len(l); }      /* the step a finger means now: this one in its first half, the next in the second */
static void lp_note(int32_t deg, int slide)
{
    loop_t *l = lp_mine();
    uint32_t f = plat_lock(), at = playing ? lp_at(l) : lp_cur % lp_len(l);
    if (!playing || half) live_(ui.sel, deg, slide);
    l->vel[at] = slide ? 6 : (at & 3u) == 0 ? 2 : 1;
    l->note[at] = note_fit(deg);
    plat_unlock(f);
    if (!playing) lp_cur = (at + 1u) % lp_len(l);
    lp_rev++;
    ui.dirty = 1;
}
static void lp_rest(int back)            /* nothing plays: an empty step and on, or the last one taken back; while it runs: rubbed out under the finger */
{
    loop_t *l = lp_mine();
    uint32_t n = lp_len(l), at;
    if (playing) { l->vel[lp_at(l)] = 0; lp_rev++; return; }
    if (back) lp_cur = (lp_cur + n - 1u) % n;
    at = lp_cur % n;
    l->vel[at] = 0;
    if (!back) lp_cur = (at + 1u) % n;
    lp_rev++;
    ui.dirty = 1;
}
static void lp_knob(void)                /* REC, running: what TONE or DIRT is turned to goes down under the playhead, for as long as the hand is on it */
{
    loop_t *l = lp_mine();
    uint32_t k = ui.knob_i == 2u, at = lp_at(l) / 2u, v = 1u + pj.kb[ui.sel][k ? 2 : 0] * 14u / 100u;
    l->md[at] = (uint8_t)(k ? (l->md[at] & 15u) | v << 4 : (l->md[at] & 0xF0u) | v);
    l->base[k] = pj.kb[ui.sel][k ? 2 : 0];
    l->moves = 1;
    ui.dirty = 1;
}
static void lp_tool(uint32_t w)          /* 0 backward, 1 thin, 2 an octave up or back, 3 a new one from the dice */
{
    static const char *const N[4] = {"BACKWARD", "THIN OUT", "OCTAVE", "NEW MELODY"};
    loop_t *l, o;
    uint32_t i, n, f, any = 0, c = 0;
    int32_t oct = SCALES[set.scale % NSCALE].n, sum = 0;
    lp_take = 0;
    l = lp_mine();
    o = *l;
    n = lp_len(l);
    if (w == 0u)
        for (i = 0; i < n; i++) { o.vel[i] = l->vel[(n - i) % n]; o.note[i] = l->note[(n - i) % n]; }
    else if (w == 1u) {
        for (i = 0; i < n; i++) any |= (l->vel[i] & 3u) == 1u;
        for (i = 0; i < n; i++) if (l->vel[i] && (any ? (l->vel[i] & 3u) == 1u : (i & 15u) != 0) && (c++ & 1u) == 0) o.vel[i] = 0;
    } else if (w == 2u) {
        for (i = 0; i < n; i++) if (l->vel[i]) { sum += l->note[i]; c++; }
        for (i = 0; i < n; i++) o.note[i] = note_fit(l->note[i] + (c && sum / (int32_t)c >= oct ? -oct : oct));
    } else {                             /* a motif that suits what plays */
        rs ^= plat_ms() * 2654435761u;
        if (!rs) rs = 1;
        i = motif_for(ui.sel, cur.style, rnd(32));
        compose(i, o.vel, o.note, 4);
        o.bars = 4;
        LATER(&o) = 0;
        MOTIF(&o) = (uint8_t)(i + 1u);
    }
    o.used = 1;
    f = plat_lock();
    *l = o;
    plat_unlock(f);
    lp_rev++;
    lp_take = 0;
    app_say(N[w], "");
}
static void lp_turn(loop_t *l, uint32_t d)      /* all of it d steps later; what goes over the end comes in at the beginning */
{
    static loop_t o;
    uint32_t i, n = lp_len(l);
    o = *l;
    d %= n;
    for (i = 0; i < n; i++) { l->vel[(i + d) % n] = o.vel[i]; l->note[(i + d) % n] = o.note[i]; }
    if (!(d & 1u)) for (i = 0; i < n / 2u; i++) l->md[(i + d / 2u) % (n / 2u)] = o.md[i];      /* (the knobs move by twos) */
}
static void trk_tool(uint32_t w);
static void lp_shift(int32_t d)          /* LOOP, OCT tapped: the melody a step earlier or later under the same kick */
{
    static uint32_t last;
    int n = lp_of(ui.sel);
    uint32_t f, len, v;
    loop_t *l;
    if (n < 0) { trk_tool(d < 0 ? 1u : 2u); return; }      /* (it has no loop: its own steps) */
    l = &pj.lp[n];
    if (!l->used) return;
    if (!lp_was_ok || lp_was_i != n || lp_take != 2u || plat_ms() - last > 1500u) lp_keep((uint32_t)n);      /* a row of taps is one change */
    lp_take = 2;
    last = plat_ms();
    len = lp_len(l);
    f = plat_lock();
    lp_turn(l, d < 0 ? len - 1u : 1u);
    LATER(l) = (uint8_t)((LATER(l) + (d < 0 ? len - 1u : 1u)) % len);
    plat_unlock(f);
    lp_rev++;
    ui.dirty = 1;
    v = LATER(l);
    if (!v) app_say("AS WRITTEN", ""); else say_num(v > len / 2u ? "EARLIER" : "LATER", (int32_t)(v > len / 2u ? len - v : v));
}
/* the MOTIF knob: the loop becomes the next melody of the sixty-four, and the one before when it is turned back. A loop somebody
 * played is never written over: the first empty one takes it */
static void lp_motif(int32_t e)
{
    static uint32_t last;
    int n = lp_of(ui.sel), m, keep;
    loop_t *l, o;
    uint32_t f, now = plat_ms();
    if (n >= 0 && pj.lp[n].used && !MOTIF(&pj.lp[n])) {
        for (n = 0; n < 8 && pj.lp[n].used; n++) {}
        if (n == 8) { app_say("NO EMPTY LOOP", ""); return; }
        lp_call((uint32_t)n);
        { trk_t *k = own(ui.sel); k->pat = (uint8_t)(LP0 + n); k->on = 1; k->len = 16; ev_touch(ui.sel); }
    } else if (n < 0) {
        for (n = 0; n < 8 && pj.lp[n].used; n++) {}
        if (n == 8) { app_say("NO EMPTY LOOP", ""); return; }
    }
    if (now - last > 1500u) lp_take = 0;
    last = now;
    m = lp_of(ui.sel) >= 0 && MOTIF(&pj.lp[n]) ? clamp((int32_t)MOTIF(&pj.lp[n]) + e, 1, NMOTIF) : clamp(e > 0 ? e : (int32_t)NMOTIF + 1 + e, 1, NMOTIF);
    keep = lp_of(ui.sel) >= 0 && MOTIF(&pj.lp[n]);      /* the melody before it was a motif too: the new one comes in at the same place */
    l = lp_mine();
    o = *l;
    if (!keep) LATER(&o) = 0;
    compose((uint32_t)m - 1u, o.vel, o.note, 4);
    for (f = 0; f < 32u; f++) o.md[f] = 0;
    o.moves = 0; o.bars = 4; o.used = 1; MOTIF(&o) = (uint8_t)m;
    if (LATER(&o)) lp_turn(&o, LATER(&o));
    f = plat_lock();
    *l = o;
    plat_unlock(f);
    lp_rev++;
    if (!playing) { for (f = 0; f < 15u && !o.vel[f]; f++) {} live(ui.sel, o.note[f]); }
}
/* the keys on the LOOP page */
static void lp_white(uint32_t w)
{
    if (ui.rec) {
        uint32_t i, held = 0;
        for (i = 0; i < 16u; i++) held |= i != w && (ui.keys >> WK[i] & 1u);
        lp_note((int32_t)w + arp_base, held != 0);      /* the last key still down: it slides from there */
    } else if (w < 8u) {
        char t[2] = {(char)('1' + w), 0};
        lp_call(w);
        app_say(pj.lp[w].used ? "LOOP" : "EMPTY LOOP", t);
    } else if (w >= 12u) lp_tool(w - 12u);
}
static void mel_black(uint32_t b);
static void lp_black(uint32_t b)
{
    loop_t *l;
    if (!ui.rec) { lp_cur = 0; lp_bar = 0; mel_black(b); return; }
    if (b < 2u) { lp_rest(b == 1u); return; }
    if (b > 6u) return;
    l = lp_mine();
    if (b == 2u) {
        uint32_t i;
        for (i = 0; i < 64u; i++) l->vel[i] = 0;
        for (i = 0; i < 32u; i++) l->md[i] = 0;
        l->moves = 0;
        lp_cur = 0;
        app_say("WIPED", "");
    } else if (b == 3u) {
        uint32_t i;
        for (i = 0; i < 32u; i++) l->md[i] = 0;
        l->moves = 0;
        app_say("KNOBS STILL", "");
    } else {
        l->bars = (uint8_t)(1u << (b - 4u));
        lp_cur %= lp_len(l);
        app_say(b == 4u ? "1 BAR" : b == 5u ? "2 BARS" : "4 BARS", "");
    }
    lp_rev++;
    ui.dirty = 1;
}
/* once a pass. On STEPS a loop is seen through a window of sixteen steps: the track's own, which nobody plays meanwhile, hold a
 * copy of one bar, and what the fingers change there goes into the loop */
static void lp_pass(uint32_t now)
{
    static uint8_t w_t = 255, w_n, w_bar, w_rev;
    static uint32_t rubbed;
    int n = lp_of(ui.sel);
    uint32_t i, solo = 255;
    if (ui.mode == M_LOOP && !ui.rec)
        for (i = 0; i < 4u; i++) if (ui.keys >> WK[8u + i] & 1u) { solo = i; ui.touched = now; }
    lp_solo = (uint8_t)solo;
    lp_solo_t = ui.sel;
    if (ui.mode == M_LOOP && ui.rec && playing) {
        if (ui.knob_t && now - ui.knob_t < 450u && (ui.knob_i == 0u || ui.knob_i == 2u)) lp_knob();
        if ((ui.keys >> BK[0] & 1u) && step_no != rubbed) { rubbed = step_no; lp_rest(0); }
    }
    if (n < 0 || ui.mode != M_STEPS) { w_t = 255; return; }
    {
        loop_t *l = &pj.lp[n];
        trk_t *k = &cur.t[ui.sel];
        uint32_t o, f;
        lp_bar %= (uint8_t)(l->bars ? l->bars : 4u);
        o = lp_bar * 16u;
        if (w_t != ui.sel || w_n != n || w_bar != lp_bar || w_rev != lp_rev) {
            for (i = 0; i < 16u; i++) { k->vel[i] = l->used ? l->vel[o + i] : 0; k->note[i] = l->note[o + i]; }
            k->len = 16;
            w_t = ui.sel; w_n = (uint8_t)n; w_bar = lp_bar; w_rev = lp_rev;
            return;
        }
        for (i = 0; i < 16u; i++) if (k->vel[i] != l->vel[o + i] || (k->vel[i] && k->note[i] != l->note[o + i])) break;
        if (i == 16u) return;
        lp_keep((uint32_t)n);
        f = plat_lock();
        for (i = 0; i < 16u; i++) { l->vel[o + i] = k->vel[i]; l->note[o + i] = k->note[i]; }
        l->used = 1;
        MOTIF(l) = 0;
        if (!l->bars) l->bars = 4;
        plat_unlock(f);
    }
}
/* what track t shows of itself: its steps, or the bar of its loop that sounds */
static const trk_t *seen_trk(uint32_t t)
{
    static trk_t v[NT];
    int n = lp_of(t);
    uint32_t i, o;
    if (ui.mode == M_STEPS && t == ui.sel) return &cur.t[t];
    if (n < 0) {
        if (!melodic(t) || !(pj.few[t] | pj.wide[t])) return &cur.t[t];
        v[t] = cur.t[t];
        for (i = 0; i < v[t].len; i++) { uint32_t w; shaped(t, cur.t[t].vel, cur.t[t].note, v[t].len, i, &w, &v[t].note[i]); v[t].vel[i] = (uint8_t)w; }
        return &v[t];
    }
    v[t] = cur.t[t];
    o = (playing ? bar_live % (pj.lp[n].bars ? pj.lp[n].bars : 4u) : 0u) * 16u;
    v[t].len = 16;
    for (i = 0; i < 16u; i++) { uint32_t w = 0; if (pj.lp[n].used) shaped(t, pj.lp[n].vel + o, pj.lp[n].note + o, 16, i, &w, &v[t].note[i]); v[t].vel[i] = (uint8_t)w; }
    return &v[t];
}
static int32_t seen_at(uint32_t t, const trk_t *k) { return !playing ? -1 : lp_of(t) >= 0 ? (int32_t)((step_no + 15u + half) & 15u) : (int32_t)((tpos[t] + k->len - 1u) % k->len); }
