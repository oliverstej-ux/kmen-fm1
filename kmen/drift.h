/* SPDX-License-Identifier: MPL-2.0 */
/* A die held and a knob turned: chance bit by bit. Nothing new is thrown: what plays goes from where it was towards something thrown for this hold, as far as
 * the knob says, 0 to 100, and back; at 0 it is to the last dot what it was. One rule for the four dice. The die says whose: ENV all tracks, LFO those that
 * sing, EDIT the drums, GLO the lit one. The knob says what: SOUND (TONE, LENGTH, DIRT), MOVES (how these move by themselves; the head of LIVE names it),
 * EFFECT (each track's own), NOTES (step after step). TUNE stays: all of it stays in key. Let go, it stays as it is; SAVE held takes it all back at once */
typedef struct { trk_t trk[NT]; uint8_t kb[NT][4], kfx[4], ins[NT], less[NT], held[NT]; int8_t mv[NT][3], km[4]; } drift_t;
static drift_t dr_was, dr_to PLAT_POOL;          /* where it was, and where it goes */
static uint8_t dr_at[4], dr_used[4], dr_mask, dr_scene, dr_order[16];
static uint32_t dr_hold;                             /* which hold of a die it belongs to (when it went down) */
static uint32_t drift_whose(int d)
{
    uint32_t t, m = 0;
    if (d == DI_GROOVE) return ALL8;
    if (d == DI_SOUNDS) return 1u << ui.sel;
    for (t = 0; t < NT; t++) if (melodic(t) == (d == DI_MELODY)) m |= 1u << t;
    return m;
}
static uint32_t die_down(void) { uint32_t b; for (b = 0; b < NB; b++) if ((ui.btn >> b & 1u) && dice_btn(b) >= 0) return ui.down_t[b] | 1u; return 0; }
static int drifting(void) { return dr_hold && dr_hold == die_down(); }
static void drift_keep(drift_t *o)
{
    uint32_t t, k, f = plat_lock();
    for (t = 0; t < NT; t++) {
        o->trk[t] = cur.t[t]; o->ins[t] = ins[t]; o->less[t] = pj.less[t]; o->held[t] = ev.held[t];
        for (k = 0; k < 4u; k++) o->kb[t][k] = pj.kb[t][k];
        for (k = 0; k < 3u; k++) o->mv[t][k] = pj.mv[t][k];
    }
    for (k = 0; k < 4u; k++) { o->kfx[k] = pj.kfx[k]; o->km[k] = kmod[k]; }
    plat_unlock(f);
}
static void drift_begin(uint32_t m)
{
    uint32_t t, k;
    rs ^= plat_ms() * 2654435761u;
    for (t = 0; t < NT; t++) if (m >> t & 1u) (void)own(t);      /* what still waits for the beat comes now */
    drift_keep(&dr_was);
    dr_to = dr_was;
    for (t = 0; t < NT; t++) {
        for (k = 0; k < 3u; k++) {
            int32_t far = 22 + (int32_t)rnd(24);     /* never so near that nothing is heard, and never to the very end */
            dr_to.kb[t][k] = (uint8_t)clamp(dr_was.kb[t][k] + (dr_was.kb[t][k] > 60u || (dr_was.kb[t][k] >= 40u && chance(50)) ? -far : far), 8, 92);
            dr_to.mv[t][k] = (int8_t)(chance(65) ? (chance(50) ? 1 : -1) * (int32_t)(25u + rnd(45)) : 0);
        }
        if (!(dr_to.mv[t][0] | dr_to.mv[t][1] | dr_to.mv[t][2])) dr_to.mv[t][0] = 40;
        if (!ins[t]) dr_to.ins[t] = (uint8_t)(1u + rnd(NIN - 1));
        dr_to.less[t] = (uint8_t)(20u + rnd(35));    /* its own effect: from half of it up */
        if (dr_was.trk[t].pat < LP0) vary_trk(&dr_to.trk[t], t, cur.style, t == T_KICK || t == T_DRONE ? 3u : 12u);
    }
    for (k = 0; k < 4u; k++) { dr_to.kfx[k] = (uint8_t)clamp(dr_was.kfx[k] + (dr_was.kfx[k] > 50u ? -1 : 1) * (int32_t)(15u + rnd(35)), 0, 85); dr_to.km[k] = (int8_t)(k < 3u && chance(60) ? (chance(50) ? 1 : -1) * (int32_t)(20u + rnd(35)) : 0); dr_at[k] = dr_used[k] = 0; }
    dr_to.km[1] = dr_to.km[1] ? dr_to.km[1] : 30;
    for (k = 0; k < 16u; k++) dr_order[k] = (uint8_t)k;
    for (k = 15; k; k--) { uint32_t j = rnd((int32_t)k + 1); uint8_t h = dr_order[k]; dr_order[k] = dr_order[j]; dr_order[j] = h; }
    dr_mask = (uint8_t)m; dr_scene = pj.scene;
    lp_was_ok = 0;
}
static int32_t dr_mix(int32_t a, int32_t b, int32_t at) { int32_t d = (b - a) * at; return a + (d + (d < 0 ? -50 : 50)) / 100; }
static void drift_lay(uint32_t k, int32_t at)        /* what knob k is for, at 0..100 of the way */
{
    uint32_t t, j, f = plat_lock();
    for (t = 0; t < NT; t++) {
        if (!(dr_mask >> t & 1u)) continue;
        if (k == 0u) for (j = 0; j < 3u; j++) pj.kb[t][j] = (uint8_t)dr_mix(dr_was.kb[t][j], dr_to.kb[t][j], at);
        else if (k == 1u && t == T_KICK) { for (j = 0; j < 4u; j++) kmod[j] = (int8_t)dr_mix(dr_was.km[j], dr_to.km[j], at); km_own = 1; }
        else if (k == 1u) for (j = 0; j < 3u; j++) pj.mv[t][j] = (int8_t)dr_mix(dr_was.mv[t][j], dr_to.mv[t][j], at);
        else if (k == 2u && t == T_KICK) for (j = 0; j < 4u; j++) pj.kfx[j] = (uint8_t)dr_mix(dr_was.kfx[j], dr_to.kfx[j], at);
        else if (k == 2u) {
            ins[t] = at ? dr_to.ins[t] : dr_was.ins[t];
            pj.less[t] = at ? (uint8_t)dr_mix(dr_was.ins[t] ? dr_was.less[t] : 100, dr_to.less[t], at) : dr_was.less[t];
        } else if (k == 3u && dr_was.trk[t].pat < LP0) {      /* a loop is the player's: it stays */
            trk_t *q = &cur.t[t]; uint32_t any = 0;
            for (j = 0; j < 16u; j++) {
                uint32_t s = dr_order[j]; int new_ = (int32_t)(j * 100u) < at * 16;
                const trk_t *o = new_ ? &dr_to.trk[t] : &dr_was.trk[t];
                q->vel[s] = o->vel[s]; q->note[s] = o->note[s]; any |= new_ && (o->vel[s] != dr_was.trk[t].vel[s] || o->note[s] != dr_was.trk[t].note[s]);
            }
            q->pat = any ? 8 : dr_was.trk[t].pat;
            for (j = 0; j < 16u; j++) { ev.base.t[t].vel[j] = q->vel[j]; ev.base.t[t].note[j] = q->note[j]; }
            ev.base.t[t].pat = q->pat;
            ev.held[t] = any ? 1 : dr_was.held[t];
        }
    }
    plat_unlock(f);
}
static void drift(int d, uint32_t k, int32_t e)
{
    uint32_t h = die_down();
    if (dr_hold != h) { drift_begin(drift_whose(d)); dr_hold = h; page_new = 2; }
    dr_used[k] = 1;
    dr_at[k] = (uint8_t)clamp((int32_t)dr_at[k] + 2 * e, 0, 100);
    drift_lay(k, dr_at[k]);
    dr_ok = 1;
    ui.dice_used = 1;
    ui.learnt |= 64u;
    ui.dirty = 1;
    if (!playing) live(dr_mask >> ui.sel & 1u ? ui.sel : d == DI_MELODY ? T_ACID : T_KICK, 0);
}
/* On the pages of the effects (FX, and a track's own FX) a die tapped throws effects and no notes: ENV every track's, LFO those of the ones that sing, EDIT the drums', GLO the
 * lit track's; held with a white key 1 to 8: that track's. Nobody gets the one it had; the kick gets other knobs of its own. SAVE held: as it was */
static int fx_page(void) { return (ui.mode == M_TFX || ui.mode == M_FXK) && !drops_on(); }
static void fx_throw(int d, int32_t w)
{
    uint32_t t, k, m = w >= 0 ? 1u << w : ui.btn >> B_SEL & 1u ? 1u << ui.sel : drift_whose(d), i;
    drift_begin(m);
    for (t = 0; t < NT; t++) if (t != T_KICK && (m >> t & 1u) && !(d == DI_GROOVE && w < 0 && chance(25))) {      /* (all at once: a few stay dry, or it all swims) */
        i = 1u + rnd(NIN - 2); if (i >= dr_was.ins[t]) i += dr_was.ins[t] != 0; dr_to.ins[t] = (uint8_t)clamp((int32_t)i, 1, NIN - 1);
    } else if (t != T_KICK && (m >> t & 1u)) dr_to.ins[t] = 0;
    drift_lay(2, 100);
    for (k = 0; k < 4u; k++) dr_at[k] = 0; dr_used[2] = 1; dr_hold = 0; dr_ok = 1;
    ui.thr_m = m; ui.thr_d = 5; ui.thr_t = plat_ms() | 1u; page_new = 2;
    ui.learnt |= 64u; ui.dirty = 1;
}
static int drift_back(void)                          /* SAVE held: as it was before the last hold */
{
    uint32_t k;
    if (!dr_ok) return 0;
    dr_ok = 0; dr_hold = 0;
    if (dr_scene != pj.scene) return 0;
    for (k = 0; k < 4u; k++) if (dr_used[k]) drift_lay(k, 0);
    app_say("AS IT WAS", "");
    ui.dirty = 1;
    return 1;
}
