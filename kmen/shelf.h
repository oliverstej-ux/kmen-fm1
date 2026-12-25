/* SPDX-License-Identifier: MPL-2.0 */
/* THE SHELF: a sound as the player made it, kept for good and for every project: eight places a track. All that makes the sound: which one it is,
 * its knobs, bands, its own movement, GLIDE, MUTATE, its effect, the kick's own rows. Not what it plays. Main loop only */
#define SHELF_MAGIC1 0x31464853u         /* "SHF1", up to 1.02: a place was 33 bytes long */
#define SHELF_MAGIC2 0x32464853u         /* "SHF2", 1.03 to 1.05: 41 bytes */
#define SHELF_MAGIC 0x33464853u          /* "SHF3" */
typedef struct { uint8_t used, snd, kb[4], gl, mut, ins, less, kfx[4], kfx2[3]; int8_t bend, eq[4], mv[3], km[4], ks[4], nk[8]; uint8_t life; } own_t;      /* (ks: the kick's fourth row; 1.01 left nothing there) */
_Static_assert(sizeof(own_t) == 42u, "as it lies in the flash");
static struct { uint32_t magic; own_t s[NT][8]; } shelf_;
_Static_assert(sizeof shelf_ <= PLAT_STORE_MAX, "the shelf fits its place");
static own_t shelf_was;                  /* the sound that was there before the last one was taken */
static uint8_t shelf_at[NT];             /* which was taken last, + 1 */
static void shelf_read(void)
{
    uint32_t t, i, k;
    int got = plat_store_load(OBJ_SHELF, &shelf_, sizeof shelf_);
    if ((got == (int)(4u + 33u * NT * 8u) && shelf_.magic == SHELF_MAGIC1) || (got == (int)(4u + 41u * NT * 8u) && shelf_.magic == SHELF_MAGIC2)) {
        uint8_t *b = (uint8_t *)shelf_.s;    /* each place grows by what is new, from the last one back */
        uint32_t w = shelf_.magic == SHELF_MAGIC1 ? 33u : 41u;
        for (i = NT * 8u; i-- > 0;) {
            for (k = w; k-- > 0;) b[sizeof(own_t) * i + k] = b[w * i + k];
            for (k = w; k < sizeof(own_t); k++) b[sizeof(own_t) * i + k] = 0;
        }
        shelf_.magic = SHELF_MAGIC;
    } else if (got != (int)sizeof shelf_ || shelf_.magic != SHELF_MAGIC) {
        for (i = 0; i < sizeof shelf_; i++) ((uint8_t *)&shelf_)[i] = 0;
        shelf_.magic = SHELF_MAGIC;
    }
    for (t = 0; t < NT; t++) for (i = 0; i < 8u; i++) {      /* nothing strange out of the flash */
        own_t *o = &shelf_.s[t][i];
        int bad = o->used != 1u || o->snd >= NSND || o->gl > 100u || o->mut > 100u || o->life > 100u || o->ins >= NIN || o->less > 100u || o->bend < -50 || o->bend > 50;
        for (k = 0; k < 4u; k++) bad |= o->kb[k] > 100u || o->kfx[k] > 100u || o->eq[k] < -50 || o->eq[k] > 50 || o->km[k] < -100 || o->km[k] > 100;
        for (k = 0; k < 8u; k++) bad |= o->nk[k] < -50 || o->nk[k] > 50;
        for (k = 0; k < 3u; k++) bad |= o->kfx2[k] > 100u || o->mv[k] < -100 || o->mv[k] > 100;
        if (t == T_KICK) (void)ks_see(o->ks);
        if (bad) o->used = 0;
    }
}
static void shelf_see(own_t *o, uint32_t t)      /* the sound of track t as it is */
{
    uint32_t k;
    for (k = 0; k < sizeof *o; k++) ((uint8_t *)o)[k] = 0;
    o->used = 1; o->snd = cur.t[t].snd; o->gl = pj.gl[t]; o->mut = pj.mut[t]; o->life = *life_(t); o->ins = ins[t]; o->less = pj.less[t];
    for (k = 0; k < 4u; k++) { o->kb[k] = pj.kb[t][k]; o->eq[k] = eq_[t][k]; }
    for (k = 0; k < 3u; k++) o->mv[k] = pj.mv[t][k];
    for (k = 0; k < 8u; k++) o->nk[k] = nk[t][k];
    if (t != T_KICK) return;
    for (k = 0; k < 4u; k++) { o->kfx[k] = pj.kfx[k]; o->km[k] = kmod[k]; o->ks[k] = kshp[k]; }
    for (k = 0; k < 3u; k++) o->kfx2[k] = pj.kfx2[k];
    o->bend = pj.bend;
}
static void shelf_put(const own_t *o, uint32_t t)      /* .. and as it is to be */
{
    uint32_t k, f = plat_lock();
    cur.t[t].snd = o->snd;
    if (pend >> t & 1u) nxt.t[t].snd = o->snd;
    ev.base.t[t].snd = o->snd;
    ev.held[t] = 1;
    pj.gl[t] = o->gl; pj.mut[t] = o->mut; *life_(t) = o->life; ins[t] = o->ins; pj.less[t] = o->less;
    for (k = 0; k < 4u; k++) { if (t != T_KICK || k != 3u) pj.kb[t][k] = o->kb[k]; eq_[t][k] = o->eq[k]; }      /* (the kick's TUNE is the key of the whole: it stays) */
    for (k = 0; k < 3u; k++) pj.mv[t][k] = o->mv[k];
    for (k = 0; k < 8u; k++) nk[t][k] = o->nk[k];
    if (t == T_KICK) {
        for (k = 0; k < 4u; k++) { pj.kfx[k] = o->kfx[k]; kmod[k] = o->km[k]; kshp[k] = o->ks[k]; }
        for (k = 0; k < 3u; k++) pj.kfx2[k] = o->kfx2[k];
        pj.bend = o->bend;
        km_own = 1;
    }
    plat_unlock(f);
    ui.dirty = 1;
}
static void shelf_save(uint32_t i)
{
    uint32_t t = ui.sel;
    shelf_see(&shelf_.s[t][i], t);
    if (plat_store_save(OBJ_SHELF, &shelf_, sizeof shelf_) == 0) { shelf_at[t] = (uint8_t)(i + 1u); app_say("SOUND KEPT", ""); }
    else { shelf_read(); app_say("SAVE FAILED", ""); }
}
static void shelf_take(uint32_t i)       /* tapped again: the one from before is back */
{
    uint32_t t = ui.sel;
    own_t now_;
    shelf_see(&now_, t);
    if (shelf_at[t] == i + 1u && shelf_was.used) { shelf_put(&shelf_was, t); shelf_at[t] = 0; app_say("THE ONE BEFORE", ""); shelf_was = now_; }
    else { shelf_was = now_; shelf_put(&shelf_.s[t][i], t); shelf_at[t] = (uint8_t)(i + 1u); app_say(snd_name_of(t, cur.t[t].snd), ""); }
    hands_rest(t);
    if (!playing || !cur.t[t].on) live(t, 0);
}
