/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN's working pages: its own lettering, plain blocks for keys, vessels for the effects, candles for notes and loops, bones for values, a skeleton for the buttons. No boxes round words.
 * Every page is drawn twice, a half at a time; vy says which, and the helpers here take whole-screen coordinates. */
#define T_LOW low_()                                  /* what is off: between dim and middle */
static uint16_t low_(void) { return (uint16_t)(((T_DIM & 0xF7DEu) >> 1) + ((T_MID & 0xF7DEu) >> 1)); }
static int32_t tx(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { return cv_text(x, y - vy, f, s, c); }
static void txc(int32_t x, int32_t w, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { (void)tx(x + (w - text_w(f, s)) / 2, y, f, s, c); }
static void txr(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { (void)tx(x - text_w(f, s), y, f, s, c); }
static void rc(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { cv_rect(x, y - vy, w, h, c); }
static void bead(int32_t x, int32_t y, int32_t r, uint16_t c) { int32_t j; for (j = -r; j <= r; j++) { int32_t w = r - (j < 0 ? -j : j); rc(x - w, y + j, 2 * w + 1, 1, c); } }
static void tri3(float ax, float ay, float bx, float by, float cx, float cy, uint16_t c) { pt_t p[3] = {{ax, ay}, {bx, by}, {cx, cy}}; poly(p, 3, c); }
static uint16_t shade(uint16_t c) { return (uint16_t)(((c & 0xF7DEu) >> 1) + ((c & 0xC718u) >> 3)); }      /* the side away from the light */
/* a shape: across -16..16, up from the foot 0..32 */
typedef struct { uint8_t n; int8_t v[30]; } shp_t;
static const shp_t VESSEL[4] = {                      /* the effects' knobs: what they are turned to is poured in */
    {14, {-6,0, -9,7, -15,12, -16,21, -11,27, -6,28, -8,32, 8,32, 6,28, 11,27, 16,21, 15,12, 9,7, 6,0}},              /* a skull */
    {14, {-9,0, -15,6, -16,14, -12,22, -16,32, -10,29, -7,26, 7,26, 10,29, 16,32, 12,22, 16,14, 15,6, 9,0}},          /* a pot with horns */
    {14, {-5,0, -9,5, -12,13, -11,21, -16,26, -9,28, -7,32, 7,32, 9,28, 16,26, 11,21, 12,13, 9,5, 5,0}},              /* an urn that screams */
    {14, {-9,0, -14,4, -9,10, -16,17, -10,24, -14,32, 9,32, 13,26, 7,21, 16,14, 10,8, 14,3, 8,0, 0,0}}};              /* a gut */
/* what of a shape lies above (s -1) or below (s 1) the line through (xm, y), tilted */
static uint32_t cut_(const pt_t *p, uint32_t n, pt_t *o, float y, float tilt, float xm, float s)
{
    uint32_t i, j = n - 1u, m = 0;
    for (i = 0; i < n; j = i++) {
        float a = s * (p[j].y - y - tilt * (p[j].x - xm)), b = s * (p[i].y - y - tilt * (p[i].x - xm));
        if ((a >= 0.0f) != (b >= 0.0f) && m < 23u) { float u = a / (a - b); o[m].x = p[j].x + (p[i].x - p[j].x) * u; o[m++].y = p[j].y + (p[i].y - p[j].y) * u; }
        if (b >= 0.0f && m < 23u) o[m++] = p[i];
    }
    return m;
}
static float slosh;                      /* how the surface of what fills it lies */
/* a shape on (x, y), w wide (less than nothing: the other way round), h high; of it only from v0 to v1, 0 the foot, 1 the top */
static void put(const shp_t *q, float x, float y, float w, float h, float v0, float v1, uint16_t c)
{
    pt_t p[16], a[24], b[24];
    uint32_t i, n = q->n;
    for (i = 0; i < n; i++) { p[i].x = x + (float)q->v[2u * i] * w * 0.03125f; p[i].y = y - (float)q->v[2u * i + 1u] * h * 0.03125f; }
    if (v0 <= 0.0f && v1 >= 1.0f) { poly(p, n, c); return; }
    if (v1 - v0 < 0.01f) return;
    n = cut_(p, n, a, y - h * v0, v0 > 0.0f ? slosh : 0.0f, x, 1.0f - 2.0f * (v0 >= 0.0f));
    if (n > 2u) n = cut_(a, n, b, y - h * v1, v1 < 1.0f ? slosh : 0.0f, x, 1.0f);
    if (n > 2u) poly(b, n, c);
}
static void flame(float x, float y, float r, uint16_t c)      /* on a wick at (x, y), about 2 r high; the kick blows into it */
{
    float w = r * (0.28f * fm_sin_turns(vz.t * 1.7f + x * 0.137f) + 0.2f * fm_sin_turns(vz.t * 2.9f + x * 0.31f)), h = r * (1.0f + (playing ? 0.35f * vz.lv[T_KICK] : 0.0f));
    pt_t p[7] = {{x - r * 0.35f, y}, {x - r * 0.55f, y - h * 0.6f}, {x - r * 0.25f + w * 0.5f, y - h * 1.2f}, {x + w, y - h * 2.0f}, {x + r * 0.3f + w * 0.4f, y - h * 1.1f}, {x + r * 0.55f, y - h * 0.5f}, {x + r * 0.35f, y}};
    poly(p, 7, c);
}
static void candle(uint32_t i, float x, float y, float w, float h, uint16_t c, uint16_t lit)      /* on (x, y); lit: the colour of its flame, or the ground */
{
    float k = w * 0.5f, t = y - h, d = (float)(i * 5u % 3u);
    pt_t p[7] = {{x - k, y}, {x - k, t + 2.0f}, {x - k * 0.4f, t}, {x + k * 0.2f, t + 1.5f}, {x + k * 0.7f, t + 0.5f * d}, {x + k, t + 2.0f}, {x + k, y}};
    poly(p, 7, c);
    rc((int32_t)(x + k) - (w > 20.0f ? 4 : 3), (int32_t)t + 3, w > 20.0f ? 4 : 3, (int32_t)h - 3, shade(c));
    rc((int32_t)(x - k) + 2, (int32_t)t + 3, w > 20.0f ? 2 : 1, (int32_t)(h * 0.2f + 2.0f * d), shade(c));      /* wax that has run down */
    rc((int32_t)x, (int32_t)t - 3, 1, 4, T_MID);
    if (lit != T_BG) flame(x + 0.5f, t - 2.0f, w > 20.0f ? 5.0f : 4.0f, lit);
}
static void femur(int32_t x, int32_t y, int32_t l, uint16_t c)      /* lying, from x, l long, y its middle */
{
    int32_t i;
    if (l < 5) l = 5;
    rc(x + 2, y - 1, l - 4, 3, c);
    for (i = 0; i < 2; i++) { int32_t e = i ? x + l - 4 : x; rc(e, y - 3, 4, 3, c); rc(e, y + 1, 4, 3, c); rc(e + 1, y - 4, 2, 9, c); rc(i ? e + 3 : e, y, 1, 1, T_BG); rc(e + 1, y - 4, 2, 1, c); }
}
enum { MO_IS, MO_ON, MO_RED, MO_DIM };                /* how a key stands */
/* a value that is poured, not set: it runs after the knob, a little past it, and comes to rest */
static float an_s[40];
static float pour(uint32_t id, float to)
{
    float d = to - an_v[id];
    if (set.motion == 0 || (fm_fabsf(d) < 0.12f && fm_fabsf(an_s[id]) < 0.12f)) { an_s[id] = 0.0f; return an_v[id] = to; }
    an_s[id] = (an_s[id] + d * 0.13f) * 0.70f;
    an_v[id] += an_s[id];
    return an_v[id];
}
/* what just happened stands where the page's name does, for a moment: large if it fits */
static int msg_on(void) { return plat_ms() < ui.msg_until; }
static int32_t title(const char *name, const char *a, const char *b, uint16_t c)      /* the name large, two small lines beside it; the x after them is free */
{
    int32_t x;
    if (msg_on()) return tx(4, text_w(&FONT_L, ui.msg) <= 150 ? 0 : 5, text_w(&FONT_L, ui.msg) <= 150 ? &FONT_L : text_w(&FONT_B, ui.msg) <= 200 ? &FONT_B : &FONT_XS, ui.msg, T_ACC);
    x = tx(4, 0, &FONT_L, name, c) + 6;
    (void)tx(x, 3, &FONT_XS, a, T_FG);
    (void)tx(x, 15, &FONT_XS, b, T_MID);
    return x;
}
/* The pages of a track begin alike: its number, small, as on the white keys, and its name; then its tabs, a square each, the one
 * you are on lit, with its name; under them what to do here. tab 0: the name of the tab itself */
static void block(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t is, uint16_t idle, const felucca_font_t *f, const char *t);
static int32_t squares(int32_t x, int32_t y, uint32_t n, uint32_t on)      /* so many pages, this one: the same sign wherever there are more */
{
    uint32_t i;
    for (i = 0; i < n; i++, x += 10) { if (i == on) rc(x, y, 8, 8, T_ACC); else rc(x, y, 8, 8, T_LOW); }
    return x;
}
static void track_title(uint32_t t, const char *tab, const char *b, uint16_t c)
{
    static const char *const TAB_N[M_HAND + 1] = {[M_CARD] = "SOUND", [M_STEPS] = "STEPS", [M_MELODY] = "ARP", [M_LOOP] = "MELODY", [M_TFX] = "FX", [M_HAND] = "KEYS"};
    char d[2] = {(char)('1' + t), 0};
    int32_t x, k = tab_now();
    if (msg_on()) { (void)title("", "", "", c); return; }
    (void)tx(4, 1, &FONT_B, d, T_MID);
    x = tx(15, 0, &FONT_L, TNAME[t], c) + 6;
    if (trk_table()) { if (tab) (void)tx(x, 3, &FONT_XS, tab, T_FG); }
    else if (k >= 0) {
        const char *n = tab ? tab : TAB_N[page_now()];
        int32_t a = squares(x, 5, tabs_of(t), (uint32_t)k) + 4;
        if (!(ui.mode == M_CARD && a + text_w(&FONT_XS, n) + 8 + text_w(&FONT_XS, life_name(t, cur.t[t].snd)) + (life_now(t) ? 22 : 0) > 236)) (void)tx(a, 3, &FONT_XS, n, T_FG);      /* (no room for both: the squares say it) */
    }
    if (b) (void)tx(x, 15, &FONT_XS, b, T_MID);
    if ((ui.mode == M_CARD || ui.mode == M_TFX) && !trk_table()) {      /* the way it lives, and how much (life.h): grey, it stands still */
        uint32_t v = life_now(t);
        char n[6] = "";
        x = 236;
        if (v) { num(n, (int32_t)v); txr(x, 3, &FONT_XS, n, T_ACC); x -= text_w(&FONT_XS, n) + 4; }
        txr(x, 3, &FONT_XS, life_name(t, cur.t[t].snd), v ? T_FG : T_MID);
    }
}
static void banner(int32_t y, const char *s)         /* over the large picture: the words alone, on a strip of night */
{
    const felucca_font_t *f = text_w(&FONT_L, s) <= 224 ? &FONT_L : &FONT_B;
    int32_t w = text_w(f, s) + 16;
    rc((240 - w) / 2, y, w, 31, T_BG);
    txc(0, 240, y + (f == &FONT_L ? 0 : 7), f, s, T_ACC);
}
/* a knob: its name, its value, a bone as long as the value; turned, its value stands large and the others step back */
static int knob_hot(void) { return ui.knob_t && plat_ms() - ui.knob_t < 900u ? (int)ui.knob_i : -1; }
static void card(int32_t k, int32_t y, const char *n, const char *v, int32_t bar)
{
    int32_t x = 5 + k * 59, h = knob_hot();
    float g = fm_clampf(pour((uint32_t)k, (float)bar), 0.0f, 100.0f);
    if (h == k) {
        const felucca_font_t *f = text_w(&FONT_L, v) <= 56 ? &FONT_L : text_w(&FONT_B, v) <= 58 ? &FONT_B : &FONT_XS;
        (void)tx(x, y, &FONT_XS, n, T_ACC);
        (void)tx(x - 1, y + (f == &FONT_L ? 10 : 14), f, v, T_ACC);
        return;
    }
    (void)tx(x, y, &FONT_XS, n, T_MID);
    (void)tx(x, y + 12, text_w(&FONT_B, v) <= 56 ? &FONT_B : &FONT_XS, v, h < 0 ? T_FG : T_MID);
    rc(x, y + 34, 50, 1, T_DIM);
    femur(x, y + 34, 5 + (int32_t)(0.45f * g + 0.5f), h < 0 ? T_FG : T_MID);
}
/* the kick's own eight: the four that colour it, and the four that make it tekk */
static const char *const KOWN[5][4] = {{"DRIVE", "RUMBLE", "CLICK", "ROOM"}, {"BEND", "BOUNCE", "SCREAM", "CHOP"}, {"LOW", "MID", "HIGH", "LEVEL"}, {"HEAD", "FALL", "GROWL", "WEIGHT"}, {"WOBBLE", "SPEED", "JUMP", "ROLL"}};
static void signed_(char *s, int32_t v) { s[0] = 0; if (v > 0) cat(s, "+"); num(s, v); }
/* the eight more of every track (engine.h nk) */
static const char *nk_name(uint32_t t, uint32_t k)
{
    static const char *const N[4] = {"BITE", "SNAP", "SUB", "SWELL"};
    return k >= 4u ? KOWN[4][k - 4u] : k == 1u && (t == T_HAT || t == T_CLAP) ? "SWEEP" : k == 2u && t == T_HAT ? "METAL" : k == 2u && t == T_CLAP ? "BODY" : N[k];
}
static void nk_text(uint32_t t, uint32_t k, char *s)
{
    static const char *const W[NWS] = {"2 BARS", "1 BAR", "1/2", "3/8", "1/4", "3/16", "1/8", "1/12", "1/16"};
    int32_t v = nk[t][k];
    if (k == NK_SPEED) cat(s, W[wspeed(t)]); else if (!v && k > 3u) cat(s, "OFF"); else { if (v > 0) cat(s, "+"); num(s, v); }
}
static uint32_t frow_nk(void) { return ui.sel != T_KICK && (ui.frow == 1u || ui.frow == 2u) ? 4u * ui.frow - 3u : 0u; }      /* the FX page of a track: which of them the knobs hold, + 1; 0 none */
static int32_t kick_val(uint32_t k) { return ui.krow == 4u ? 50 + nk[T_KICK][4u + k] : ui.krow == 3u ? k ? 50 + kshp[k] : kshp[0] * 100 / NSND : ui.krow == 2u ? 50 + eq_[T_KICK][k] : !ui.krow ? pj.kfx[k] : k ? pj.kfx2[k - 1u] : 50 + pj.bend; }
static void eq_text(uint32_t t, uint32_t k, char *s) { int32_t v = eq_[t][k]; if (v == -50) cat(s, "OFF"); else { if (v > 0) cat(s, "+"); num(s, v); } }
static void kick_text(uint32_t k, char *s)
{
    static const char *const BO[6] = {"OFF", "ONCE", "2X", "3X", "4X", "7X"}, *const CH[6] = {"OFF", "1/16", "1/24", "1/32", "1/48", "1/64"};
    s[0] = 0;
    if (ui.krow == 4u) nk_text(T_KICK, 4u + k, s);
    else if (ui.krow == 3u) { if (k) signed_(s, kshp[k]); else cat(s, kshp[0] == 3 ? "TWICE" : kshp[0] ? KICKS[(kshp[0] - 1) % NSND].kind : "OWN"); }      /* whose blow: in a word, as beside the sounds' names */
    else if (ui.krow == 2u) eq_text(T_KICK, k, s);
    else if (!ui.krow || k == 2u) num(s, kick_val(k));
    else if (!k) { if (pj.bend > 0) cat(s, "+"); num(s, pj.bend); }
    else cat(s, k == 1u ? BO[zone5(pj.kfx2[0])] : CH[zone5(pj.kfx2[2])]);
}
static void knobs(int32_t y)
{
    uint32_t t = knob_trk(), k;
    if (sounding() && ui.crow && !(ui.btn >> B_SEL & 1u)) {      /* another row of this sound (OCT) */
        uint8_t w = ui.krow;
        ui.krow = CROW_K[ui.crow % 6u];
        for (k = 0; k < 4u; k++) {
            char s[12] = "";
            uint32_t i = 4u * (ui.crow - 1u) + k;
            if (t == T_KICK) { kick_text(k, s); card((int32_t)k, y, KOWN[ui.krow % 5u][k], s, kick_val(k)); }
            else if (ui.crow == 3u) { eq_text(t, k, s); card((int32_t)k, y, KOWN[2][k], s, 50 + eq_[t][k]); }
            else { nk_text(t, i, s); card((int32_t)k, y, nk_name(t, i), s, 50 + nk[t][i & 7u]); }
        }
        ui.krow = w;
        return;
    }
    if (kick_more()) {
        for (k = 0; k < 4u; k++) { char s[12]; kick_text(k, s); card((int32_t)k, y, KOWN[ui.krow % 5u][k], s, kick_val(k)); }
        return;
    }
    if (more_knobs() && ui.srow) {
        for (k = 0; k < 4u; k++) { char s[8] = ""; uint32_t i = 4u * (ui.srow - 1u) + k; nk_text(t, i, s); card((int32_t)k, y, nk_name(t, i), s, 50 + nk[t][i]); }
        return;
    }
    if (more_knobs()) {
        for (k = 0; k < 4u; k++) { char s[8] = ""; eq_text(t, k, s); card((int32_t)k, y, KOWN[2][k], s, 50 + eq_[t][k]); }
        return;
    }
    for (k = 0; k < 4u; k++) {
        int32_t v = pj.kb[t][k];
        char s[8] = "";
        num(s, k != 3u ? v : t == T_KICK ? key_semis() : t == T_HAT || t == T_CLAP ? (v - 50) * 12 / 50 : tune_of((uint32_t)v));
        card((int32_t)k, y, knob_name(t, k), s, v);
        if (handed(t * 4u + k)) bead(5 + (int32_t)k * 59 + (int32_t)(0.45f * (k < 3u ? knob_at(t, k) : fm_clampf((float)v + hv[t * 4u + k], 0.0f, 100.0f))), y + 34, 4, T_ACC);      /* it dances */
        else if (k < 3u && *life_(t) && fm_fabsf(lf[t][k]) > 0.01f && knob_hot() != (int)k) bead(5 + (int32_t)k * 59 + (int32_t)(0.45f * fm_clampf((float)v + 45.0f * lf[t][k], 0.0f, 100.0f)), y + 34, 3, T_ACC);      /* .. as its LIFE has it */
        else if (t != T_KICK && k < 3u && pj.mv[t][k] && knob_hot() != (int)k) bead(5 + (int32_t)k * 59 + clamp(playing ? (int32_t)knob_at(t, k) : v, 0, 100) * 45 / 100, y + 34, 3, T_ACC);
        if (t == T_KICK && kmod[k] && knob_hot() != (int)k) bead(5 + (int32_t)k * 59 + clamp(playing ? kmv[k] : v, 0, 100) * 45 / 100, y + 34, 3, T_ACC);      /* it moves by itself: where it is now */
    }
}
/* SEL held and a knob turned, on a melodic sound: the four are how it moves by itself and how it glides */
static int moving_knobs(void) { return (ui.btn >> B_SEL & 1u) && ui.sel_used && melodic(ui.sel) && ui.knob_t && (int32_t)(ui.knob_t - ui.down_t[B_SEL]) >= 0; }
static const char *const MVN[4] = {"TONE", "LENGTH", "DIRT", "GLIDE"};
static int32_t move_is(uint32_t t, uint32_t k, char *s)      /* .. how much of it, as a word and 0..100 */
{
    int32_t v = k < 3u ? pj.mv[t][k] : pj.gl[t];
    if (!v) cat(s, k < 3u ? "STILL" : "OFF"); else { if (k < 3u && v > 0) cat(s, "+"); num(s, v); }
    return k < 3u ? 50 + v / 2 : v;
}
/* the first steps, one at a time in the head of LIVE, four bars each; whoever has taken one does not see it again */
static const char *const HINT[11] = {"WHITE 1-8: ON/OFF", "9-16: PATTERNS", "ARP: HOLD A KEY", "BLACK 11: DROP", "HOLD SEL: HELP", "ALGORITHM: NEXT TRACK", "ENV: NEW GROOVE", "SEL + SELECT: TRIP", "HOLD OCT+: SCENE FLOWS", "REC + KNOB: IT DANCES", "OCT + SELECT: MIX SCENES"};
static const char *hint(void)
{
    uint32_t i, k = bar_live / 4u, n = 0;
    for (i = 0; i < 11u; i++) n += !(ui.learnt >> i & 1u);
    if (!n) return "";
    if (!(ui.learnt & 32u) && !(k & 1u)) return HINT[5];      /* how to get along the row of names: before all else */
    for (k %= n, i = 0; i < 11u; i++) if (!(ui.learnt >> i & 1u) && k-- == 0) return HINT[i];
    return "";
}
static uint32_t mover(uint32_t i, char *s);
static void header(void)
{
    char t[8] = "", sc[2] = {(char)('A' + pj.scene), 0};
    int32_t x;
    uint32_t mv_n = mover(0, 0);
    if (msg_on()) (void)tx(5, text_w(&FONT_B, ui.msg) <= 190 ? 2 : 4, text_w(&FONT_B, ui.msg) <= 190 ? &FONT_B : &FONT_XS, ui.msg, T_ACC);
    else {
        x = tx(5, 2, &FONT_B, STYLE[cur.style & 7u], T_FG);
        if (mix_.on) {                               /* two decks: how far over it is */
            char a[2] = {(char)('A' + mix_.from), 0}, b[2] = {(char)('A' + mix_.to), 0};
            x = tx(x + 6, 2, &FONT_B, a, mix_.x < 50 ? T_ACC : T_MID) + 4;
            rc(x, 10, 40, 1, T_MID); rc(x + mix_.x * 36 / 100, 5, 4, 11, T_ACC);
            x = tx(x + 45, 2, &FONT_B, b, mix_.x < 50 ? T_MID : T_ACC);
        } else if (playing && flow) { char fr[3] = {(char)('A' + flow_from), '>', 0}; x = tx(tx(x + 6, 2, &FONT_B, fr, T_MID), 2, &FONT_B, sc, T_ACC); if (flow_on) { fr[0] = 0; num(fr, clamp((int32_t)(flow_from_bar + flow_bars - bar_live), 1, 16)); x = tx(x + 5, 5, &FONT_XS, fr, T_MID); } }      /* one scene flows into another: .. and in how many bars it is there */
        else if (!playing || !chained()) x = tx(x + 6, 2, &FONT_B, sc, T_MID);
        else {                                       /* the chain: the scene that plays is lit */
            uint32_t i;
            for (x += 6, i = 0; i < NSCENE; i++) if (CHAIN >> i & 1u) { sc[0] = (char)('A' + i); x = tx(x, 2, &FONT_B, sc, i == pj.scene ? T_ACC : T_MID) + 1; }
        }
        if (!playing) txc(0, 240, 2, &FONT_B, "PRESS PLAY", T_ACC);
        else if (strain) (void)tx(x + 10, 5, &FONT_XS, "CHIP FULL", T_AC2);
        else if (plat_battery() == 0) (void)tx(x + 10, 5, &FONT_XS, "BATTERY LOW", T_AC2);
        else if (mv_n) {                             /* whatever moves by itself says so, one after another, and how to stop it all */
            uint32_t i = plat_ms() / 1500u % (mv_n + 1u);
            char m[28] = "";
            if (i < mv_n) (void)mover(i, m); else cat(m, "SEL + HOME: STOP");
            (void)tx(x + 10, 5, &FONT_XS, m, i < mv_n ? T_ACC : T_MID);
        }
        else if (fx_colour()) (void)tx(x + 10, 5, &FONT_XS, "FX ON", T_AC2);
        else if (mix_.on) txr(200, 5, &FONT_XS, "OCT + SELECT", T_MID);
        else if (!chained()) (void)tx(x + 10 + text_w(&FONT_XS, hint()) > 204 ? 204 - text_w(&FONT_XS, hint()) : x + 10, 5, &FONT_XS, hint(), T_MID);
    }
    num(t, pj.bpm);
    txr(236, 2, &FONT_B, t, ck_leads() ? T_AC2 : T_FG);
    if (playing) rc(0, 20, 240 * (int32_t)((bar_no & 15u) * 16u + step_no) / 256, 1, T_MID);      /* how far the sixteen bars have come */
}

static void wavy(int32_t x0, int32_t x1, int32_t y0, int32_t y1, float a, float ph);
static void torn(int32_t y0, int32_t y1, float a);
/* TRIP on the picture: it sways, slowly, the deeper the wider; the rows from y0 to y1 */
static void sinking(int32_t y0, int32_t y1) { if (trip_v > 0.02f && set.motion) wavy(0, 239, y0, y1, 11.0f * trip_v, vz.t * 0.17f); }
static void draw_big(void)                    /* the picture over the whole screen */
{
    int s;
    pict_ahead(240, 240, 0);
    for (s = 0; s < 3; s++) {
        kv_next(T_BG);
        vy = 80 * s;
        viz(240, 240);
        sinking(0, 239);
        if (viz_now(0) == VZ_TALE) {}                /* (nothing is written over a story) */
        else if (msg_on() && s == 2) banner(204, ui.msg);
        else if (s == 2 && !playing) banner(204, "PRESS PLAY");
        page_blit((uint32_t)(80 * s));
    }
    vy = 0;
}

static void the_dancer(int32_t w, int32_t h, int32_t ahead); static int dbusy(void);
/* THE BEING GROWS: hands off for a while, or a drop under way: the tracks sink down to the edge and the knobs under it, and the picture takes their room (46 rows).
 * Whatever is touched brings the knobs back */
static int one_now(void) { uint32_t p = viz_now(1); return IS_TRIBE(p) && !RISEN(p, 114); }
static float lgrow_;
static int32_t live_grown(void)
{
    static uint32_t was; uint32_t now = plat_ms(), d = now - was; float to, q; was = now;
    if (d > 300u || page_new || tr.on || set.home == 1 || !one_now()) { lgrow_ = 0.0f; return 0; }
    to = playing && (now - ui.touched > 4000u || dbusy()) && !(ui.knob_t && now - ui.knob_t < 1500u) ? 1.0f : 0.0f;
    if (!set.motion) lgrow_ = to; else lgrow_ = fm_clampf(lgrow_ + (to > lgrow_ ? 0.0022f : -0.0060f) * (float)d, 0.0f, 1.0f);
    q = lgrow_; q = q * q * (3.0f - 2.0f * q);
    return (int32_t)(46.0f * q + 0.5f);
}
/* while nothing plays there is room beside the one who waits: the first four things to do, in their order */
static void quick(void)
{
    static const char *const Q[4][3] = {{"PLAY", "STARTS THE", "GROOVE"}, {"WHITE 1-8", "TRACKS IN", "AND OUT"}, {"4 KNOBS", "SHAPE THE", "LIT TRACK"}, {"BLACK 11", "HOLD, LET GO:", "DROP"}}; uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t y = 14 + 50 * (int32_t)(i & 1u); char n[2] = {(char)('1' + i), 0};
        if (i < 2u) { int32_t x = tx(5, y, &FONT_XS, n, T_ACC) + 4; (void)tx(x, y, &FONT_XS, Q[i][0], T_FG); (void)tx(x, y + 12, &FONT_XS, Q[i][1], T_MID); (void)tx(x, y + 23, &FONT_XS, Q[i][2], T_MID); }
        else { int32_t x = 163; (void)tx(x, y, &FONT_XS, n, T_ACC); x += 10; (void)tx(x, y, &FONT_XS, Q[i][0], T_FG); (void)tx(x, y + 12, &FONT_XS, Q[i][1], T_MID); (void)tx(x, y + 23, &FONT_XS, Q[i][2], T_MID); }
    }
}
static void draw_live(void)
{
    int32_t i;                                       /* (up to 1.11 HOME SCREEN had a TRIBE too, the eight sounds as small creatures instead of the knobs: 40 KB for a page few used) */
    int hot = ui.knob_t && plat_ms() - ui.knob_t < 1500u;
    static uint32_t turn_; static int32_t gwas;
    const int32_t G = live_grown();
    int all = page_new || tr.on || G != gwas;
    gwas = G;
    if (G) the_dancer(240, 114 + G, 1); else pict_ahead(240, 114, 0);                         /* (meanwhile the panel still takes the last picture) */
    turn_++;
    if (all || (turn_ & 1u)) {
        cv_begin(240, 22, T_BG);
        vy = 0;
        header();
        page_blit(0);
    }
    if (all || !(turn_ & 1u)) {                      /* the tracks thirty times a second: the time goes to the picture */
    cv_begin(240, (uint32_t)(104 - G), T_BG);
    vy = 136;
    for (i = 0; i < NT; i++) {                       /* the tracks */
        const trk_t *t = seen_trk((uint32_t)i);
        int sel = ui.sel == i;
        {                                            /* each track its sixteen steps, four by four, as beads; the one that sounds is lit */
            int32_t j, at = seen_at((uint32_t)i, t), x = 3 + i * 30;
            for (j = 0; j < t->len; j++) {
                int32_t cx = x + 3 + (j & 3) * 6, cy = 142 + (j >> 2) * 7, v = t->vel[j];
                if (v) bead(cx, cy, (j == at && t->on) || (v & 3) == 2 ? 3 : 2, !t->on ? T_DIM : j == at ? T_ACC : (v & 3) == 2 ? T_FG : T_MID);
            }
            if (pj.mut[i]) txc(x - 3 + (int32_t)(sr_(5u)) - 2, 30, 169, &FONT_XS, TNAME[i], T_AC2);      /* it mutates: its name will not keep still */
            txc(x - 3, 30, 169, &FONT_XS, TNAME[i], sel ? T_ACC : t->on ? T_FG : T_LOW);
            if (pend >> i & 1u) { int32_t l = 26 - (int32_t)(step_no & 3u) * 7; rc(x + 12 - l / 2, 183, l, 2, T_FG); }      /* something new is coming: on the beat, when the line is gone */
        }
    }
    {                                                /* the knobs are the lit track's: they hang from its name, and the line runs there as it is turned to */
        static float at;
        int32_t x;
        at = set.motion ? at + ((float)ui.sel - at) * 0.4f : (float)ui.sel;
        if (fm_fabsf(at - (float)ui.sel) < 0.03f) at = (float)ui.sel;
        x = 14 + (int32_t)(at * 30.0f);
        { rc(x - 1, 183, 3, 5, hot ? T_ACC : T_MID); rc(4, 188, 232, 1, hot ? T_ACC : T_MID); }
        knobs(193);
    }
    page_blit((uint32_t)(136 + G));
    }
    if (G) {                                         /* in two strips, the canvas is not as high */
        int32_t k;
        for (k = 0; k < 2; k++) { kv_next(T_BG); if (k) { cv_h = (uint32_t)(34 + G); cv_y1 = 34 + G; } vy = 80 * k; the_dancer(240, 114 + G, 0); sinking(0, (int32_t)cv_h); page_blit((uint32_t)(22 + 80 * k)); }
        vy = 0; return;
    }
    cv_begin(240, 114, T_BG);                        /* the picture last: while it goes out nothing waits for it */
    vy = 0;
    viz(240, 114);
    if (!playing && one_now() && set.home != 1) quick();
    sinking(0, 114);
    page_blit(22);
    vy = 0;
}

static int32_t col(int32_t i) { return 40 + i * 12 + (i / 4) * 3; }      /* where step i stands, on both parts of the page */
static void draw_steps(void)
{
    const trk_t *k = &cur.t[ui.sel];
    int32_t i, t, s, at = playing ? seen_at(ui.sel, k) : ui.rec ? ui.cursor : -1;
    int lp = lp_of(ui.sel);
    char b[48] = "";
    if (lp >= 0) {                                   /* a loop, one bar of it at a time */
        if (playing && bar_live % (pj.lp[lp].bars ? pj.lp[lp].bars : 4u) != lp_bar) at = -1;
        cat(b, "LOOP "); num(b, lp + 1); cat(b, ", BAR "); num(b, lp_bar + 1); cat(b, " (OCT)");
    } else if (k->len == 16u) cat(b, "TAP A STEP, HOLD: SHAPE IT"); else { num(b, k->len); cat(b, " STEPS (OCT: MORE, LESS)"); }
    if (ins[ui.sel]) { cat(b, "  "); cat(b, INAME[ins[ui.sel]]); }
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        if (at >= 0) rc(col(at) - 6, 34, 12, 164, T_DIM);
        track_title(ui.sel, 0, b, T_ACC);
        if (ui.rec) txr(236, 2, &FONT_B, "REC", T_AC2);
        for (i = 0; i < k->len; i++) {               /* the chosen track: blades hanging from their note, the hard ones long */
            int32_t v = k->vel[i], x = col(i), held = i == ui.held_step;
            if ((i & 3) == 0) rc(x - 8, 36, 1, 51, T_DIM);
            rc(x - 3, 86, 6, 1, (i & 3) == 0 ? T_MID : T_DIM);
            if (v) {
                int32_t h = (v & 3) == 2 ? 22 : 13, y = 82 - clamp(k->note[i], 0, 9) * 26 / 9, n = (v >> 3 & 3) + 1, j;
                uint16_t c = held || i == at ? T_ACC : (v & 3) == 2 ? T_FG : T_MID, g = i == at ? T_DIM : T_BG;
                pt_t p[5] = {{(float)x - 5.0f, (float)(y - h)}, {(float)x + 5.0f, (float)(y - h) + 3.0f}, {(float)x + 3.0f, (float)y}, {(float)x - 1.0f, (float)y + 4.0f}, {(float)x - 4.0f, (float)y}};
                poly(p, 5, c);
                for (j = 1; j < n; j++) rc(x - 5 + j * 10 / n, y - h, 1, h + 5, g);      /* struck again: split into so many */
                if (v >> 5) for (j = 3; j < h + 3; j += 4) rc(x - 5, y - h + j, 11, 2, g);      /* not always: striped */
                if ((v & 4) && i < 15) tri3((float)x + 3.0f, (float)(y - h) + 5.0f, (float)col(i + 1) - 3.0f, (float)(y - h) + 8.0f, (float)x + 3.0f, (float)(y - h) + 11.0f, c);
            }
        }
        for (t = 0; t < NT; t++) {                   /* every track: the whole bar at a glance */
            const trk_t *q = seen_trk((uint32_t)t);
            int32_t y = 97 + t * 13, a = seen_at((uint32_t)t, q), sel = ui.sel == t;
            (void)tx(3, y - 6, &FONT_XS, TNAME[t], sel ? T_ACC : q->on ? T_FG : T_LOW);
            for (i = 0; i < q->len; i++) {
                int32_t v = q->vel[i], x = col(i) - 1;
                if (v) {
                    bead(x, y, (v & 3) == 2 ? 4 : 3, !q->on && !sel ? T_LOW : i == a ? T_ACC : (v & 3) == 2 ? T_FG : T_MID);
                    if (v >> 5) bead(x, y, 1, T_BG);
                    if (v & 24) rc(x + 4, y, 3, 1, T_FG);
                } else if ((i & 3) == 0) rc(x, y, 1, 1, T_MID);
            }
        }
        if (s) {
            if (!ui.rec && ui.held_step < k->len) {  /* a step under a finger: the knobs are its own */
                uint32_t v = k->vel[ui.held_step];
                card(0, 200, "HIT", (v & 4u) ? "SLIDE" : (v & 3u) == 2u ? "HARD" : "SOFT", (v & 4u) ? 100 : (v & 3u) == 2u ? 50 : 0);
                b[0] = 0; num(b, (int32_t)(v >> 3 & 3u) + 1); cat(b, "x");
                card(1, 200, "STRIKES", b, (int32_t)(v >> 3 & 3u) * 100 / 3);
                card(2, 200, "PLAYS", WHEN[v >> 5], (int32_t)(v >> 5) * 100 / (NWHEN - 1));
                b[0] = 0; num(b, k->note[ui.held_step] + 1);
                card(3, 200, "NOTE", b, clamp((k->note[ui.held_step] + 7) * 100 / 28, 0, 100));
            } else knobs(200);
        }
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}

static const char *const FPNAME[NFP] = {"FILTER", "PHASER", "CRUSH", "DRIVE", "ECHO", "TIME", "REVERB", "PUMP", "MOVES", "SHAPE", "SPEED", "DEPTH"};
static void fp_text(uint32_t i, char *s)
{
    static const char *const ET_[5] = {"1/16", "1/8", "3/16", "1/4T", "1/4"};
    int32_t v = pj.fx[i];
    s[0] = 0;
    if (i == FP_FILTER) { if (v == 50) cat(s, "OPEN"); else { cat(s, v < 50 ? "LOW " : "HI "); num(s, v < 50 ? 100 - 2 * v : 2 * v - 100); } }
    else if (i == FP_ETIME) cat(s, ET_[opt(i, 5)]);
    else if (i == FP_TARGET) cat(s, MTNAME[opt(i, NMT)]);
    else if (i == FP_SHAPE) cat(s, MSNAME[opt(i, NMS)]);
    else if (i == FP_RATE) cat(s, MRNAME[opt(i, NMR)]);
    else if (i == FP_DEPTH) num(s, 2 * v - 100);
    else num(s, v);
}
static void slid(uint16_t *p, int32_t x0, int32_t x1, int32_t d)      /* pixels x0..x1 of a row, d to the right */
{
    int32_t x;
    if (d > 0) { ROUND4 for (x = x1; x >= x0 + d; x--) p[x] = p[x - d]; for (; x >= x0; x--) p[x] = T_BG; }
    else if (d < 0) { ROUND4 for (x = x0; x <= x1 + d; x++) p[x] = p[x - d]; for (; x <= x1; x++) p[x] = T_BG; }
}
/* rows of the picture run aside in a wave */
static void wavy(int32_t x0, int32_t x1, int32_t y0, int32_t y1, float a, float ph)
{
    int32_t y;
    for (y = y0 - vy < 0 ? 0 : y0 - vy; y < (int32_t)cv_h && y < y1 - vy; y++) {
        int32_t d = (int32_t)(a * fm_sin_turns((float)(y + vy) * 0.021f + ph));
        uint16_t *p = &cv_px[y * (int32_t)cv_w];
        slid(p, x0, x1, d);
    }
}
/* MUTATE on a picture: cut across, and the pieces no longer meet; cut anew twice a beat */
static void torn(int32_t y0, int32_t y1, float a)
{
    int32_t y, b = set.motion ? (int32_t)(vz.bt * 2.0f) : 0;
    for (y = y0 - vy < 0 ? 0 : y0 - vy; y < (int32_t)cv_h && y < y1 - vy; y++) {
        uint32_t h = (uint32_t)((y + vy) / 7 + b * 41 + 5) * 2654435761u;
        if ((float)(h >> 24) < 40.0f + 170.0f * a) slid(&cv_px[y * (int32_t)cv_w], 0, 239, (int32_t)((float)((int32_t)(h >> 16 & 31u) - 15) * (0.25f + 1.5f * a)));
    }
}
/* the picture aside by d, as it stands */
static void aside(int32_t x0, int32_t x1, int32_t y0, int32_t y1, int32_t d)
{
    int32_t y;
    for (y = y0 - vy < 0 ? 0 : y0 - vy; y < (int32_t)cv_h && y < y1 - vy; y++) {
        uint16_t *p = &cv_px[y * (int32_t)cv_w];
        slid(p, x0, x1, d);
    }
}
/* One vessel of the effects, its foot at (x, foot). What the knob gives is poured in (p 0..1), and wakes it: the skull's eyes burn, the pot's
 * eye opens, the urn screams, the gut winds; the fuller, the more it boils and writhes. two: it rests half full, there is a line for it */
static void vessel(int32_t k, float x, float foot, float p, uint16_t c, int hot, int on, int two)
{
    float top = foot - 3.0f - 74.0f * p, wake = two ? fm_fabsf(p - 0.5f) * 2.0f : p, u;
    uint32_t q;
    int32_t m;
    put(&VESSEL[k], x, foot, 46.0f, 84.0f, 0.0f, 1.0f, hot ? T_ACC : T_MID);
    put(&VESSEL[k], x, foot - 2.0f, 41.0f, 82.0f, 0.0f, 1.0f, T_BG);
    put(&VESSEL[k], x, foot - 3.0f, 38.0f, 80.0f, 0.0f, 1.0f, T_DIM);
    slosh = fm_clampf(slosh + 0.10f * wake * fm_sin_turns(vz.t * 0.9f + 0.2f * (float)k), -0.35f, 0.35f);
    put(&VESSEL[k], x, foot - 3.0f, 38.0f, 80.0f, 0.0f, 74.0f / 80.0f * p, c);
    slosh = 0.0f;
    for (q = 0; q < 3u; q++) {                        /* it boils */
        u = vz.bt * (0.4f + 0.5f * wake + 0.13f * (float)q) + 0.37f * (float)(q + (uint32_t)k);
        u -= fm_floorf(u);
        if (p > 0.12f && foot - 6.0f - u * 74.0f * p > top + 4.0f) disc(x + (float)q * 7.0f - 7.0f, foot - 6.0f - u * 74.0f * p, 1.0f + 1.4f * u, T_BG);
    }
    switch (k) {
    case 0: for (m = -1; m <= 1; m += 2) { float X = x + (float)m * 8.5f, Y = foot - 47.0f; quad(X - 6.0f, Y - (float)m * 2.0f - 1.0f, X + 6.0f, Y + (float)m * 2.0f - 1.0f, X + 4.5f, Y + 8.0f, X - 4.5f, Y + 8.0f, T_BG); if (wake > 0.04f) disc(X, Y + 2.5f, 1.2f + 2.6f * wake, T_ACC); }
        tri3(x - 3.0f, foot - 31.0f, x + 3.0f, foot - 31.0f, x, foot - 38.0f, T_BG); for (m = -2; m <= 2; m++) rc((int32_t)x + m * 4, (int32_t)foot - 20, 1, 9 + (int32_t)(3.0f * wake), T_BG); break;
    case 1: { float h = 2.0f + 9.0f * wake, Y = foot - 34.0f; quad(x - 15.0f, Y, x, Y - h, x + 15.0f, Y, x, Y + h, T_BG); if (wake > 0.04f) { disc(x, Y, 1.5f + 4.0f * wake, T_ACC); disc(x, Y, 0.6f + 1.6f * wake, T_BG); } break; }
    case 2: for (m = -1; m <= 1; m += 2) bar_(x + (float)m * 3.0f, foot - 48.0f, x + (float)m * 9.0f, foot - 53.0f - 2.0f * wake, 3.0f, T_BG);
        { pt_t o[10]; float h = 2.5f + 13.0f * wake; for (q = 0; q < 10u; q++) { o[q].x = x + (3.5f + 2.5f * wake) * fm_sin_turns((float)q / 10.0f); o[q].y = foot - 29.0f + h * fm_sin_turns((float)q / 10.0f + 0.25f); } poly(o, 10, T_BG); if (wake > 0.1f) disc(x, foot - 29.0f + h * 0.55f, 2.6f * wake + 0.6f, T_ACC); } break;
    default: { float px = x, py = foot - 38.0f; for (q = 1; q <= 14u; q++) { float a = (float)q * 0.13f - vz.t * 0.5f * wake, r = (0.75f + 0.25f * wake) * (float)q, X = x + r * fm_sin_turns(a), Y = foot - 38.0f + 1.15f * r * fm_sin_turns(a + 0.25f); bar_(px, py, X, Y, 2.2f, wake > 0.04f && q < 5u ? T_ACC : T_BG); px = X; py = Y; } break; }
    }
    if (on) for (q = 0; q < 2u; q++) bar_(x + (float)q * 6.0f - 3.0f, foot - 84.0f, x + (float)q * 6.0f - 3.0f + 4.0f * fm_sin_turns(vz.bt * 0.6f + 0.4f * (float)q + 0.21f * (float)k), foot - 86.0f - 2.0f * p - 2.0f * da.k, 1.6f, q ? T_MID : T_ACC);
    if (two) rc((int32_t)x - 24, (int32_t)foot - 40, 5, 1, T_FG);
    if (wake > 0.05f && set.motion) wavy((int32_t)x - 28, (int32_t)x + 28, (int32_t)foot - 90, (int32_t)foot + 1, wake * (1.6f + 2.4f * da.k), vz.t * 0.8f + 0.25f * (float)k);      /* and writhes */
}
/* The effects in bones (shaman.h): their strip, 92 rows from y on, goes out every picture. The rest is words and hardly ever changes: what stands
 * over the strip, the four names and values right under it (36 rows), and what is below them are drawn again only when their key is another one, or
 * after eight pictures, whatever the key has missed. part(y, h) draws rows y to y + h of the page */
static float mp_[4]; static uint32_t mtwo_, mkind_, mwait_;
static void vessels_new(int antlers, int fresh, int draw);
#define BONES 92
static uint32_t pkey_[3];
static void pkey(uint32_t i, uint32_t v) { pkey_[i] = (pkey_[i] ^ v) * 16777619u; }
static void in_bones(int antlers, int32_t y, void (*part)(int32_t y, int32_t h))
{
    static uint32_t turn_, had[3];
    int all = page_new || tr.on;
    uint32_t i;
    const char *m;
    if (msg_on()) for (m = ui.msg; *m; m++) pkey(0, (uint8_t)*m);
    vessels_new(antlers, all, 0);
    turn_++;
    for (i = 0; i < 3u; i++) if (all || pkey_[i] != had[i] || (turn_ & 7u) == 2u * i) { had[i] = pkey_[i]; if (!i) part(0, y); else if (i == 1u) part(y + BONES, 36); else part(y + BONES + 36, 240 - y - BONES - 36); }
    cv_begin(240, BONES, T_BG);
    vy = 30;
    vessels_new(antlers, 0, 1);
    page_blit((uint32_t)y);
    vy = 0;
}
/* A TRACK'S OWN EFFECTS: only this track changes, the name above says which. The kick has four made for it; the others one of eight, and how much.
 * The eight are the white keys, on every track */
static void tfx_part(int32_t y, int32_t h_)
{
    static const char *const TN[4] = {"EFFECT", "AMOUNT", "DIRT", "TONE"}, *const W[8] = {"PHAS", "WAH", "BITS", "HEAT", "RING", "GATE", "ECHO", "ROOM"};
    uint32_t t = ui.sel, e = ins[t];
    int32_t k, h = knob_hot();
    int own_ = t != T_KICK && (frow_nk() || ui.frow == 3u);      /* its other rows, as the kick has them */
    int mv_ = t != T_KICK && moving_knobs();           /* SEL held and a knob turned: the four are how the sound moves by itself */
    char v[12];
    cv_begin(240, (uint32_t)h_, T_BG);
    vy = y;
    track_title(t, 0, tfx_any(t) && (plat_ms() / 3000u & 1u) ? "TAP SEL: EFFECTS OFF" : t == T_KICK ? "OCT: ANOTHER FOUR. FX: ALL" : moving_knobs() ? "IT MOVES BY ITSELF" : "OCT: MORE KNOBS. FX: ALL", T_ACC);
    for (k = 0; k < 4; k++) {
        int wait_ = t != T_KICK && !own_ && k == 1 && !e;
        v[0] = 0;
        if (mv_) (void)move_is(t, (uint32_t)k, v), wait_ = 0;
        else if (own_) { if (frow_nk()) nk_text(t, frow_nk() - 1u + (uint32_t)k, v); else eq_text(t, (uint32_t)k, v); }
        else if (t == T_KICK) kick_text((uint32_t)k, v); else if (k == 0) cat(v, e ? INAME[e] : "OFF"); else num(v, k == 1 ? 100 - pj.less[t] : pj.kb[t][k == 2 ? 2 : 0]);
        if (LOOK_) vessel(k, 30.0f + 60.0f * (float)k, 122.0f, mp_[k], h == k ? T_ACC : T_FG, h == k, t == T_KICK ? ui.krow == 3u ? kshp[k] != 0 : ui.krow == 2u ? eq_[t][k] != 0 : ui.krow && !k ? pj.bend != 0 : kick_val((uint32_t)k) > 4 : mv_ ? k < 3 ? pj.mv[t][k] != 0 : pj.gl[t] != 0 : k < 2 && e != 0u, mtwo_ >> k & 1u);
        txc(60 * k, 60, 127, &FONT_XS, mv_ ? MVN[k] : t == T_KICK ? KOWN[ui.krow % 5u][k] : own_ ? frow_nk() ? nk_name(t, frow_nk() - 1u + (uint32_t)k) : KOWN[2][k] : TN[k], h == k ? T_ACC : T_FG);
        txc(60 * k, 60, 140, text_w(&FONT_B, v) <= 58 ? &FONT_B : &FONT_XS, v, h == k ? T_ACC : wait_ ? T_MID : T_FG);
    }
    txc(0, 240, 166, &FONT_XS, t == T_KICK ? "WHITE 1-8: ONE MORE EFFECT ON IT" : "WHITE 1-8: ITS EFFECT, AGAIN: OFF", T_MID);
    for (k = 0; k < 8; k++) block(4 + 29 * k, 186, 27, 42, e == (uint32_t)k + 1u ? MO_ON : MO_IS, T_FG, &FONT_XS, W[k]);
    page_blit((uint32_t)y);
    vy = 0;
}
static void draw_tfx(void)
{
    uint32_t t = ui.sel, e = ins[t], k;
    int mv_ = t != T_KICK && moving_knobs();
    float to_[4];
    char v[12];
    for (k = 0; k < 4u; k++) {
        float p = t == T_KICK ? (float)kick_val(k) : frow_nk() ? 50.0f + (float)nk[t][frow_nk() - 1u + k] : ui.frow == 3u ? 50.0f + (float)eq_[t][k] : k == 0 ? (float)(e * 100u / (NIN - 1u)) : k == 1 ? (e ? 100.0f - (float)pj.less[t] : 0.0f) : (float)pj.kb[t][k == 2 ? 2 : 0];
        v[0] = 0;
        if (mv_) p = (float)move_is(t, k, v);
        to_[k] = p;
        mp_[k] = fm_clampf(pour(8u + k, p), 0.0f, 100.0f) * 0.01f;
    }
    mtwo_ = t != T_KICK && !mv_ && ui.frow ? 15u : t == T_KICK ? ui.krow == 3u ? 14u : ui.krow == 2u || ui.krow == 4u ? 15u : ui.krow ? 1u : 0u : mv_ ? 7u : 12u;      /* these rest at half */
    mkind_ = t == T_KICK ? ui.krow & 3u : mv_ ? 3u : ui.frow & 3u;                                    /* another four knobs, other faces first */
    mwait_ = t != T_KICK && !mv_ && !ui.frow && !e ? 2u : 0u;
    if (LOOK_) { tfx_part(0, 120); tfx_part(120, 120); return; }
    pkey_[0] = pkey_[1] = pkey_[2] = t;
    pkey(0, (uint32_t)moving_knobs()); pkey(0, (uint32_t)tab_now()); pkey(0, tfx_any(t) ? 1u + (plat_ms() / 3000u & 1u) : 0u);
    pkey(1, (uint32_t)(knob_hot() + 1)); pkey(1, (uint32_t)mv_ * 64u + ui.krow * 8u + ui.frow); pkey(1, e); pkey(1, pj.less[t]);
    for (k = 0; k < 4u; k++) pkey(1, (uint32_t)(int32_t)to_[k]);
    pkey(2, e);
    in_bones(0, 30, tfx_part);
}
static void fx_title(uint32_t tab, const char *a, const char *b)      /* the effects have two pages, as the tracks have theirs */
{
    int32_t x;
    if (msg_on()) { (void)title("", "", "", T_ACC); return; }
    x = tx(4, 0, &FONT_L, "FX", T_ACC) + 6;
    (void)tx(squares(x, 5, 4, tab) + 4, 3, &FONT_XS, a ? a : tab == 3u ? "MORE DROPS" : tab == 2u ? "DROPS" : tab ? "PADS" : "KNOBS", T_FG);
    (void)tx(x, 15, &FONT_XS, b, T_MID);
}
/* The effects under the knobs: three rows that keep their places. The one the knobs hold is open, its four as vessels; the others are
 * closed to a line, and on the line stands the button that opens them */
static int32_t fxk_y(uint32_t r) { return 30 + 41 * (int32_t)r + (r > ui.fxrow ? 87 : 0); }      /* where a row begins: the open one is 128 high, the closed ones 41 */
static void fxk_part(int32_t y_, int32_t h_)
{
    int32_t k, r, h = knob_hot(), y;
    char v[12];
    cv_begin(240, (uint32_t)h_, T_BG);
    vy = y_;
    fx_title(0, "KNOBS: THE WHOLE SOUND", ui.fxrow == 2u && !opt(FP_TARGET, NMT) ? "KNOB 1: WHAT MOVES" : all_fx_any() && (plat_ms() / 3000u & 1u) ? "TAP SEL: EFFECTS OFF" : "OCT: ANOTHER ROW");
    if (!msg_on()) {
        if (fx_colour()) { txr(236, 3, &FONT_XS, "FX ON", T_AC2); txr(236, 15, &FONT_XS, "TAP SEL: OFF", T_MID); }
        else txr(236, 15, &FONT_XS, "FX: PADS", T_MID);
    }
    for (r = 0; r < 3; r++) {
        int open = r == ui.fxrow;
        y = fxk_y((uint32_t)r);
        if (!open) {
            const char *to = ((uint32_t)r + 3u - ui.fxrow) % 3u == 1u ? "OCT +" : "OCT -";
            rc(0, y + 7, 240, 1, T_LOW);
            rc(100, y, 40, 14, T_BG);
            txc(100, 40, y + 1, &FONT_XS, to, T_ACC);
        }
        for (k = 0; k < 4; k++) {
            uint32_t i = 4u * (uint32_t)r + (uint32_t)k;
            int two = i == FP_FILTER || i == FP_DEPTH;      /* these rest half full: there is a line for it */
            int idle = i > FP_TARGET && !opt(FP_TARGET, NMT);      /* nothing is chosen to move: these three wait */
            fp_text(i, v);
            if (i < 8u && handed(32u + i)) bead(60 * k + 53, open ? y + 97 : y + 20, 3, T_ACC);
            if (!open) {
                txc(60 * k, 60, y + 15, &FONT_XS, FPNAME[i], T_MID);
                txc(60 * k, 60, y + 27, &FONT_XS, v, idle ? T_LOW : T_FG);
                continue;
            }
            if (LOOK_) {
                slosh = fm_clampf(an_s[8u + i] * 0.06f, -0.3f, 0.3f);
                vessel(k, 30.0f + 60.0f * (float)k, (float)y + 90.0f, mp_[k], h == k ? T_ACC : idle ? T_LOW : two && pj.fx[i] == 50u ? T_MID : T_FG, h == k, mp_[k] > 0.08f && !idle && !(two && pj.fx[i] == 50u), two);
            }
            txc(60 * k, 60, y + 92, &FONT_XS, FPNAME[i], h == k ? T_ACC : T_FG);
            txc(60 * k, 60, y + 105, text_w(&FONT_B, v) <= 60 ? &FONT_B : &FONT_XS, v, h == k ? T_ACC : idle ? T_MID : T_FG);
        }
        if (open && opt(FP_TARGET, NMT)) bead(120 + (int32_t)(100.0f * mod_v), y + 125, 3, T_AC2);      /* the hand that moves */
    }
    page_blit((uint32_t)y_);
    vy = 0;
}
static void draw_fxk(void)
{
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        uint32_t i = 4u * ui.fxrow + k;
        if (i < 8u && handed(32u + i)) an_v[8u + i] = fm_clampf((float)pj.fx[i] + hv[32u + i], 0.0f, 100.0f); else (void)pour(8u + i, (float)pj.fx[i]);
        mp_[k] = 0.01f * fm_clampf(an_v[8u + i], 0.0f, 100.0f);
    }
    mtwo_ = ui.fxrow == 0u ? 1u : ui.fxrow == 2u ? 8u : 0u;      /* FILTER and DEPTH rest at half */
    mkind_ = ui.fxrow;
    mwait_ = ui.fxrow == 2u && !opt(FP_TARGET, NMT) ? 14u : 0u;
    if (LOOK_) { fxk_part(0, 120); fxk_part(120, 120); return; }
    pkey_[0] = pkey_[1] = pkey_[2] = ui.fxrow;
    pkey(0, (fx_colour() != 0) + 2u * (all_fx_any() ? 1u + (plat_ms() / 3000u & 1u) : 0u)); pkey(0, opt(FP_TARGET, NMT));
    for (k = 0; k < NFP; k++) { uint32_t r = k / 4u, q = r < ui.fxrow ? 0u : r == ui.fxrow ? 1u : 2u; pkey(q, (uint32_t)pj.fx[k] * 2u + (k < 8u && handed(32u + k))); }
    pkey(1, (uint32_t)(knob_hot() + 1)); pkey(1, opt(FP_TARGET, NMT) ? (uint32_t)(int32_t)(100.0f * mod_v) : 999u);
    pkey(2, opt(FP_TARGET, NMT));
    in_bones(1, fxk_y(ui.fxrow), fxk_part);
}

/* The keys: plain blocks, two rows of the keyboard, the lower keys above. One word a key, nothing in its way. */
typedef struct { const char *w[16], *b[11]; uint8_t ws[16], bs[11]; const felucca_font_t *low; } keys_t;
static void block(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t is, uint16_t idle, const felucca_font_t *f, const char *t)
{
    uint16_t c = is == MO_ON ? T_ACC : is == MO_RED ? T_AC2 : is == MO_DIM ? T_DIM : idle;
    if (is == MO_ON) { y += 2; h -= 2; }              /* pressed in */
    rc(x, y, w, h, c);
    rc(x, y + h - 3, w, 3, shade(c));
    txc(x, w + 1, y + (h - 3 - (f == &FONT_XS ? 13 : 17)) / 2, f, t, is == MO_DIM ? T_MID : is == MO_RED ? T_FG : T_BG);
}
static void keyboard(const keys_t *m)
{
    static const uint8_t AT[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};     /* the white key each black one follows */
    uint32_t i;
    for (i = 0; i < 16u; i++) block(4 + 29 * (int32_t)(i & 7u), i < 8u ? 73 : 177, 27, 42, m->ws[i], T_FG, i < 8u || !m->low ? &FONT_XS : m->low, m->w[i]);
    for (i = 0; i < 11u; i++) if (m->b[i][0]) block(AT[i] == 7u ? 208 : 19 + 29 * (int32_t)(AT[i] & 7u), AT[i] < 8u ? 38 : 142, 27, 31, m->bs[i], T_MID, &FONT_XS, m->b[i]);
}
static const char *const FXB_[11] = {"KICK", "ROLL", "STUT", "LOW", "HIGH", "ECHO", "GRIT", "TAPE", "WAIL", "KILL", "DROP"};
static void draw_drops(void)              /* .. the third page: what winds the whole set up and lets it fall */
{
    static const char *const W[16] = {"DROP", "KICK", "COIL", "DIVE", "SINK", "HALF", "CHOK", "HUSH", "BOOM", "CRSH", "ZAP", "FALL", "HAND", "1BAR", "2BAR", "4BAR"}, *const W2[8] = {"FAKE", "FALL", "GALP", "STAK", "ROLL", "SPIN", "WAIL", "3TIM"}; const uint32_t two = drops_two() || (drop_st == DR_OFF && gs.on > 8u) ? 8u : 0u;
    uint32_t i, on = drop_st != DR_OFF ? 1u : gs.on;
    float u = drop_st != DR_OFF ? fm_minf(1.0f, (float)drop_steps / (ui.gs_run ? 16.0f * (float)ui.gs_len : 64.0f)) : gs.u;
    int32_t s, w;
    keys_t m = {{0}, {0}, {0}, {0}, 0};
    for (i = 0; i < 16u; i++) { m.w[i] = two && i < 8u ? W2[i] : W[i]; m.ws[i] = i < 8u ? on == i + 1u + two ? MO_ON : MO_IS : i < 12u ? MO_IS : ui.gs_len == (i == 15u ? 4u : i - 12u) ? MO_ON : MO_DIM; }
    { static const char *const AF[11] = {"SAME", "KICK", "BASS", "DRUM", "ALL", "SCNE", "HALF", "BARE", "+BPM", "VOX", "DROP"};      /* what it lands in */
      for (i = 0; i < 11u; i++) { m.b[i] = AF[i]; m.bs[i] = i < 9u ? af_ == i ? MO_ON : MO_DIM : i == 9u ? af_vox || vox_on() ? MO_ON : MO_IS : MO_RED; } }
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        if (on && !msg_on()) {                    /* what winds up, how far, and what lets it go */
            const char *n = GSN[(on - 1u) & 15u];
            (void)tx(4, text_w(&FONT_L, n) <= 232 ? 0 : 6, text_w(&FONT_L, n) <= 232 ? &FONT_L : &FONT_B, n, T_ACC);
        } else {
            fx_title(two ? 3 : 2, 0, ui.gs_len ? "TAP 1-8: IT LANDS BY ITSELF" : "HOLD 1-8, LET GO: IT LANDS");
            if (!msg_on()) txr(236, 3, &FONT_XS, af_vox ? "VOICE" : two ? "OCT -: DROPS" : "OCT +: 8 MORE", T_MID);
        }
        w = (int32_t)(232.0f * u);
        rc(4, 31, 232, 1, T_LOW);
        if (on) rc(4, 29, w, 5, gs.land || drop_st == DR_LAND ? T_AC2 : T_ACC);
        keyboard(&m);
        txc(4, 113, 222, &FONT_XS, "ONE SOUND", T_MID); txc(120, 113, 222, &FONT_XS, "IT LANDS AFTER", T_MID);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
static void draw_pads(void)               /* every key an effect */
{
    static const char *const W[16] = {"8", "16", "32", "16T", "8", "16", "32", "FAST", "SLOW", "JET", "COMB", "BITS", "LOFI", "RING", "BACK", "SPIN"};
    if (drops_on()) { draw_drops(); return; }
    uint32_t f = fx_now(), i, top = NFX, at = (bar_live & 3u) * 16u + ((step_no + 15u + half) & 15u);
    int32_t s;
    keys_t m = {{0}, {0}, {0}, {0}, 0};
    for (i = 0; i < 16u; i++) { m.w[i] = W[i]; m.ws[i] = f >> (NFXB + i) & 1u ? MO_ON : MO_IS; if (fx_on >> (NFXB + i) & 1u) top = NFXB + i; }
    for (i = 0; i < 11u; i++) { m.b[i] = FXB_[i]; m.bs[i] = f >> i & 1u ? MO_ON : i == FX_DROP ? MO_RED : MO_IS; if (fx_on >> i & 1u) top = i; }
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        if (top < NFX && !msg_on()) (void)tx(4, text_w(&FONT_L, FXNAME[top]) <= 232 ? 0 : 6, text_w(&FONT_L, FXNAME[top]) <= 232 ? &FONT_L : &FONT_B, FXNAME[top], T_ACC);      /* what is held, by its whole name */
        else {
            fx_title(1, ui.gh_rec ? "THE GHOST LISTENS" : gh_any ? "THE GHOST PLAYS" : 0, ui.gh_rec ? "REC: LET IT PLAY" : gh_any ? "REC: TEACH IT MORE" : "OCT: DROPS");
            if (!msg_on() && ui.gh_rec) txr(236, 2, &FONT_B, "REC", T_AC2);
            else if (!msg_on()) { txr(236, 3, &FONT_XS, gh_any ? "" : "REC: GHOST", T_MID); txr(236, 15, &FONT_XS, gh_any ? "HOLD REC: GONE" : "WITH SEL IT STAYS", T_MID); }
        }
        if (ui.gh_rec || gh_any)                      /* its four bars: what it knows, and where it is */
            for (i = 0; i < 64u; i++) {
                int32_t x = 5 + (int32_t)i * 7 / 2 + (int32_t)(i >> 4) * 2;
                if (gh[i]) rc(x, 30, 3, 5, playing && i == at ? T_ACC : T_FG);
                else rc(x, 32, (i & 3u) ? 1 : 2, 1, playing && i == at ? T_ACC : T_MID);
                if (playing && i == at) rc(x, 29, 3, 7, T_ACC);
            }
        keyboard(&m);
        txc(4, 116, 120, &FONT_XS, "STUTTER", T_MID); txc(120, 87, 120, &FONT_XS, "GATE", T_MID); txc(200, 40, 120, &FONT_XS, "PHASER", T_MID);      /* what the keys above share */
        txc(0, 40, 223, &FONT_XS, "PHASER", T_MID);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
static void draw_keys(void)               /* SEL held: the keys of the page you are on */
{
    static const char *const DG[16] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"}, *const AB[8] = {"A", "B", "C", "D", "E", "F", "G", "H"}, *const AC[8] = {"A>", "B>", "C>", "D>", "E>", "F>", "G>", "H>"};
    static const char *const DO[3] = {"WIPE", "FILL", "DICE"};
    uint32_t i, p = ui.mode == M_STEPS ? 1u : ui.mode == M_MELODY || (ui.mode == M_LOOP && ui.rec) ? 2u : ui.mode == M_LOOP ? 3u : 0u, n = SCALES[set.scale % NSCALE].n;
    int32_t s;
    keys_t m = {{0}, {0}, {0}, {0}, &FONT_B};
    for (i = 0; i < 16u; i++) {
        if (i < 8u) { m.w[i] = TSHORT[i]; m.ws[i] = ui.sel == i ? MO_ON : MO_IS; }
        else if (p == 0u) { m.w[i] = i < 8u ? TSHORT[i] : chained() && CHAIN >> (i - 8u) & 1u ? AC[i - 8u] : AB[i - 8u]; m.ws[i] = i < 8u ? ui.sel == i ? MO_ON : MO_IS : pj.scene == i - 8u ? MO_ON : pj.sc[i - 8u].used ? MO_IS : MO_DIM; }
        else if (p == 1u) { m.w[i] = DG[i]; m.ws[i] = cur.t[ui.sel].vel[i] ? MO_IS : MO_DIM; }
        else if (p == 3u) { static const char *const L2[8] = {"I", "II", "III", "IV", "BACK", "THIN", "OCT", "DICE"}; m.low = 0; m.w[i] = i < 8u ? DG[i] : L2[i - 8u]; m.ws[i] = i >= 8u ? MO_IS : lp_of(ui.sel) == (int)i ? MO_ON : pj.lp[i].used ? MO_IS : MO_DIM; }
        else { m.w[i] = DG[i % n]; m.ws[i] = ui.mel_keys >> i & 1u ? MO_ON : i % n ? MO_DIM : MO_IS; }
    }
    for (i = 0; i < 11u; i++) {
        if (ui.mode == M_CARD) { m.b[i] = i < 8u ? DG[i] : DO[i - 8u]; m.bs[i] = i < 8u && cur.t[ui.sel].pat == i ? MO_ON : MO_IS; }
        else if (p == 0u) { m.b[i] = FXB_[i]; m.bs[i] = i == FX_DROP ? MO_RED : MO_IS; }
        else if (p == 1u) { m.b[i] = i < 8u ? TSHORT[i] : DO[i - 8u]; m.bs[i] = ui.sel == i ? MO_ON : MO_IS; }
        else if (ui.mode == M_LOOP && ui.rec) { static const char *const R[11] = {"REST", "BACK", "WIPE", "STIL", "1BAR", "2BAR", "4BAR", "", "", "", ""}; m.b[i] = R[i]; m.bs[i] = MO_IS; }
        else { m.b[i] = i < 4u ? TSHORT[MTRK[i]] : ROMAN[i - 4u]; m.bs[i] = (i < 4u ? ui.sel == MTRK[i] : (uint32_t)prog_want == i - 4u) ? MO_ON : MO_IS; }
    }
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        (void)title("SEL", p == 0u ? ui.mode == M_CARD ? "1-8: TRACK, AGAIN: NEXT TAB" : "1-8: TRACK  SELECT: TRIP  HOME: STOP" : p == 1u ? "HOLD A STEP: THE KNOBS ARE ITS OWN" : ui.mode == M_LOOP ? ui.rec ? "WHITE: NOTES, BLACK: TOOLS" : "KNOBS: LOW, MID, HIGH, LEVEL" : "TAP: THEY STAY   KNOBS: LOW TO LEVEL",
                    p == 0u ? ui.mode == M_CARD ? "9-16: SCENE   BLACK: PATTERNS" : "HOLD A SCENE, TAP: CHAIN   OCT: MORE" : p == 1u ? "OCT ALONE: LENGTH   OCT: MORE" : "BLACK: PART, HARMONY   OCT: MORE", T_ACC);
        keyboard(&m);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
static void draw_trk(void)                /* SEQ held: the track's table */
{
    static const char *const W[16] = {"BACK", "<", ">", "2X", "1/2", "THIN", "ROLL", "50%", "PHAS", "WAH", "BITS", "HEAT", "RING", "GATE", "ECHO", "ROOM"}, *const B[3] = {"WIPE", "DICE", "VOID"};
    uint32_t i;
    int32_t s;
    keys_t m = {{0}, {0}, {0}, {0}, 0};
    for (i = 0; i < 16u; i++) { m.w[i] = W[i]; m.ws[i] = i >= 8u && ins[ui.sel] == i - 7u ? MO_ON : MO_IS; }
    for (i = 0; i < 11u; i++) { m.b[i] = i < 8u ? TSHORT[i] : B[i - 8u]; m.bs[i] = ui.sel == i ? MO_ON : i == 10u ? MO_RED : MO_IS; }
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        track_title(ui.sel, "ABOVE: TURN ITS PATTERN OVER", "BELOW: ITS OWN EFFECT", T_ACC);
        keyboard(&m);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}

/* ENV, LFO, EDIT or GLO held: what the first eight white keys would throw. The numbers are the keys, the lit one is what plays */
/* .. and once a knob has been turned: how far each of the four has gone from where it was */
static void drift_part(int32_t y, int32_t h_)
{
    static const char *const N[4] = {"ALL OF IT", "MELODY", "DRUMS", ""}, *const L[4] = {"SOUND", "MOVES", "EFFECT", "NOTES"};
    int32_t k, h = knob_hot(), d = dice_held();
    char v[8];
    cv_begin(240, (uint32_t)h_, T_BG);
    vy = y;
    if (d < 0) d = 0;
    (void)title(d == DI_SOUNDS ? TNAME[ui.sel] : N[d], "CHANCE, BIT BY BIT", "BACK TO 0: AS IT WAS", T_ACC);
    for (k = 0; k < 4; k++) {
        v[0] = 0; num(v, dr_at[k]);
        if (LOOK_) vessel(k, 30.0f + 60.0f * (float)k, 122.0f, mp_[k], h == k ? T_ACC : T_FG, h == k, dr_at[k] != 0, 0);
        txc(60 * k, 60, 127, &FONT_XS, L[k], h == k ? T_ACC : T_FG);
        txc(60 * k, 60, 141, &FONT_B, v, h == k ? T_ACC : T_FG);
    }
    for (k = 0; k < 8; k++) block(4 + 29 * k, 186, 27, 42, dr_mask >> k & 1u ? MO_ON : MO_IS, T_FG, &FONT_XS, TSHORT[k]);      /* whose */
    page_blit((uint32_t)y);
    vy = 0;
}
static void draw_drift(void)
{
    uint32_t k;
    for (k = 0; k < 4u; k++) mp_[k] = fm_clampf(pour(8u + k, (float)dr_at[k]), 0.0f, 100.0f) * 0.01f;
    mtwo_ = mwait_ = 0; mkind_ = 1;
    if (LOOK_) { drift_part(0, 120); drift_part(120, 120); return; }
    pkey_[0] = pkey_[1] = pkey_[2] = dr_mask;
    pkey(1, (uint32_t)(knob_hot() + 1));
    for (k = 0; k < 4u; k++) pkey(1, dr_at[k]);
    in_bones(0, 30, drift_part);
}
static void draw_dice(void)
{
    static const char *const N[4] = {"GROOVE", "MELODY", "DRUMS", "SOUNDS"}, *const A[4] = {"TAP: ALL OF IT NEW", "TAP: A NEW ONE", "TAP: NEW DRUMS", "TAP: ALL SOUNDS NEW"},
        *const B[4] = {"OR KEY 1-8: A STYLE", "OR KEY 1-8: WHAT KIND", "OR KEY 1-8: WHOSE", "OR KEY 1-8: ONE TRACK"},
        *const E[4] = {"TAP: ALL TRACKS", "TAP: THOSE THAT SING", "TAP: THE DRUMS", "TAP: THIS TRACK"};
    int32_t s, i, d = dice_held(), fx = fx_page();
    if (drifting()) { draw_drift(); return; }
    if (d < 0) d = 0;
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        (void)title(fx ? "EFFECTS" : N[d], fx ? E[d] : A[d], fx ? B[3] : B[d], T_ACC);
        for (i = 0; i < 8; i++) {
            char no[2] = {(char)('1' + i), 0};
            int32_t x = 8 + 118 * (i >> 2), y = 36 + 36 * (i & 3), on = fx ? 0 : d == DI_GROOVE || d == DI_DRUMS ? (cur.style & 7u) == (uint32_t)i : d == DI_MELODY ? ui.last_m && (ui.last_m - 1u) / 8u == (uint32_t)i : 0;
            (void)tx(x, y + 2, &FONT_XS, no, T_MID);
            (void)tx(x + 13, y, &FONT_B, fx ? TNAME[i] : d == DI_MELODY ? KIND[i] : d == DI_SOUNDS ? TNAME[i] : STYLE[i], on ? T_ACC : d == DI_SOUNDS && !cur.t[i].on ? T_MID : T_FG);
            if (fx) (void)tx(x + 13, y + 18, &FONT_XS, i == T_KICK ? "ITS OWN KNOBS" : ins[i] ? INAME[ins[i]] : "NONE", T_MID);
            else if (d == DI_SOUNDS) (void)tx(x + 13, y + 18, &FONT_XS, snd_name_of((uint32_t)i, cur.t[i].snd), T_MID);
            else if (d == DI_GROOVE) { char b[12] = ""; num(b, STYLE_BPM[i]); cat(b, " BPM"); (void)tx(x + 13, y + 18, &FONT_XS, b, T_MID); }
        }
        for (i = 0; i < 4; i++) {                    /* the four of them, as they lie on the panel: this one is held */
            static const char *const P[4] = {"ENV", "LFO", "EDIT", "GLO"}, *const Q[4] = {"ALL", "MELODY", "DRUMS", "SOUNDS"}, *const Z[4] = {"ALL", "MELODY", "DRUMS", "THIS"};
            rc(4 + 59 * i, 182, 55, 28, i == d ? T_ACC : T_DIM);
            txc(4 + 59 * i, 55, 183, &FONT_XS, P[i], i == d ? T_BG : T_MID); txc(4 + 59 * i, 55, 195, &FONT_XS, fx ? Z[i] : Q[i], i == d ? T_BG : T_FG);
        }
        txc(0, 240, 213, &FONT_XS, "OR TURN A KNOB: BIT BY BIT", T_FG);
        txc(0, 240, 226, &FONT_XS, fx ? "HOLD SAVE: AS IT WAS" : d == DI_GROOVE ? "WITH SEL: THE CHOSEN TRACK ONLY" : d == DI_SOUNDS ? "WITH SEL: THE CHOSEN SOUND ONLY" : "WITH SEL: THE SAME, A LITTLE OTHERWISE", T_MID);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
/* a die has been thrown: what is new. A track a line; green a blow that was not there, grey one that stays, a dot where one has gone; new sounds by name */
static void draw_throw(void)
{
    static const char *const N[5] = {"NEW GROOVE", "NEW MELODY", "NEW DRUMS", "NEW SOUNDS", "NEW EFFECTS"};
    int32_t s, i, j, d = ui.thr_d ? ui.thr_d - 1 : 0;
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        (void)tx(4, 0, &FONT_L, N[d], T_ACC);
        for (i = 0; i < NT; i++) {
            const trk_t *a = &thr_was[i], *k = pend >> i & 1u ? &nxt.t[i] : &cur.t[i];
            int32_t y = 40 + i * 21, new_ = ui.thr_m >> i & 1u;
            (void)tx(4, y - 6, &FONT_XS, TNAME[i], new_ ? T_ACC : k->on ? T_FG : T_LOW);
            if (d == 4) { (void)tx(56, y - 9, &FONT_B, i == T_KICK ? new_ ? "KNOBS TURNED" : "AS IT WAS" : ins[i] ? INAME[ins[i]] : "NONE", new_ ? T_ACC : T_LOW); if (i != T_KICK && ins[i]) { char b[8] = ""; num(b, 100 - pj.less[i]); txr(232, y - 6, &FONT_XS, b, new_ ? T_FG : T_LOW); } continue; }
            if (d == DI_SOUNDS) { (void)tx(56, y - 9, &FONT_B, snd_name_of((uint32_t)i, k->snd), new_ ? T_ACC : T_LOW); continue; }
            for (j = 0; j < 16; j++) {
                int32_t x = 52 + j * 11 + (j >> 2) * 3, v = j < k->len ? k->vel[j] : 0, o = j < a->len ? a->vel[j] : 0;
                if (v) bead(x, y, (v & 3) == 2 ? 4 : 3, !k->on ? T_LOW : !o || k->note[j] != a->note[j] ? T_ACC : new_ ? T_FG : T_MID);
                else if (o) bead(x, y, 1, T_AC2);
                else if (!(j & 3)) rc(x, y, 1, 1, T_MID);
            }
        }
        txc(0, 240, 205, &FONT_XS, "HOLD SAVE: BACK TO THE OLD ONE", T_FG);
        txc(0, 240, 221, &FONT_XS, "PRESS AGAIN: ANOTHER    HOLD: CHOOSE", T_MID);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
/* every button, as the panel has them: the ribs of a skeleton, the upper row to the left, the lower to the right */
static void draw_body(void)
{
    static const int8_t H[7][4] = {{6, -13, 16, -30}, {16, -30, 15, -48}, {16, -30, 32, -38}, {32, -38, 36, -54}, {32, -38, 46, -39}, {11, -21, 4, -36}, {24, -34, 25, -49}};
    static const char *const RB[12][3] = {
        {"FX", "EFFECTS", "PADS"}, {"SEL", "HELP", ""}, {"ENV", "GROOVE", "STYLE"}, {"LFO", "MELODY", "ITS KIND"}, {"EDIT", "DRUMS", "STYLE"}, {"GLO", "SOUNDS", "ONE TRACK"},
        {"HOME", "MAIN", "MENU"}, {"SAVE", "SLOTS", "UNDO"}, {"ARP", "2X: MELO", "3X: KEYS"}, {"SEQ", "STEPS", "ITS TRACK"}, {"PLAY", "PLAY", "AUTOPILOT"}, {"REC", "WRITE", ""}};
    static const int8_t RIB[13][2] = {{4, 16}, {13, 18}, {20, 24}, {27, 29}, {44, 30}, {80, 31}, {115, 32}, {80, 32}, {44, 33}, {24, 33}, {15, 27}, {10, 23}, {4, 22}};
    int32_t s, i, j;
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        for (i = 0; i < 14; i++) {
            const int8_t *q = H[i / 2];
            float m = i & 1 ? 1.25f : -1.25f;
            bar_(120.0f + m * (float)q[0], 40.0f + 0.72f * (float)q[1], 120.0f + m * (float)q[2], 40.0f + 0.72f * (float)q[3], i < 6 ? 3.4f : 2.4f, T_FG);
        }
        skull_(120.0f, 40.0f);
        (void)tx(4, 2, &FONT_XS, "PRESS", T_FG);
        tri3(4, 18, 9, 18, 6, 26, T_MID);
        (void)tx(12, 15, &FONT_XS, "HOLD", T_MID);
        txr(236, 2, &FONT_XS, "OCT", T_MID); txr(214, 2, &FONT_XS, "SCENE", T_FG);
        txr(236, 15, &FONT_XS, "FLOWS IN", T_MID); tri3(186, 18, 191, 18, 188, 26, T_MID);
        rc(119, 52, 3, 168, T_FG);
        for (i = 0; i < 12; i++) {
            int32_t y = 36 + (i % 6) * 33, right = i >= 6, on = i == 10 ? playing : 0, w, deep = on && i < 6 && (cur.style & 4u);
            uint16_t c = on ? T_ACC : T_FG;
            pt_t p[13];
            for (j = 0; j < 13; j++) { p[j].x = 120.5f + (right ? 1.0f : -1.0f) * (float)RIB[j][0]; p[j].y = (float)(y + RIB[j][1]); }
            poly(p, 13, c);
            if (!right) bead(120, y + 19, 6, T_FG);
            w = text_w(&FONT_XS, RB[i][2]);
            if (right) { txr(236, y + 3, &FONT_XS, RB[i][0], T_MID); txr(206, y, &FONT_B, RB[i][1], c); txr(206, y + 15, &FONT_XS, RB[i][2], T_MID); if (RB[i][2][0]) tri3(198.0f - (float)w, (float)y + 18.0f, 203.0f - (float)w, (float)y + 18.0f, 200.0f - (float)w, (float)y + 25.0f, T_MID); }
            else { (void)tx(4, y + 3, &FONT_XS, RB[i][0], T_MID); (void)tx(31, y, &FONT_B, RB[i][1], deep ? T_FG : c); (void)tx(39, y + 15, &FONT_XS, RB[i][2], deep ? T_ACC : T_MID); if (RB[i][2][0]) tri3(31, (float)y + 18.0f, 36, (float)y + 18.0f, 33, (float)y + 25.0f, deep ? T_ACC : T_MID); }
        }
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
static void draw_help(void)
{
    if (!ui.help && (ui.mode == M_LIVE || ui.mode == M_FXK || ui.mode == M_STEPS || ui.mode == M_MELODY || ui.mode == M_LOOP)) draw_keys();
    else draw_body();
}

/* the battery, its right end at x: three blocks and a tip, red when the last one goes; on a computer's cable only a word. How wide it is; 0: not read */
static int32_t battery(int32_t x, int32_t y)
{
    int32_t i, l = plat_battery();
    if (l < 0) return 0;
    if (l > 3) { txr(x, y + 1, &FONT_XS, "USB", T_MID); return text_w(&FONT_XS, "USB") + 8; }
    for (i = 0; i < 3; i++) rc(x - 24 + i * 7, y, 6, 12, i < l ? l == 1 ? T_AC2 : T_FG : i || l || plat_ms() / 400u & 1u ? T_DIM : T_AC2);      /* (empty: it blinks) */
    rc(x - 3, y + 3, 2, 6, l > 2 ? T_FG : T_DIM);
    return 32;
}
static void draw_menu(void)               /* a drum of lines: the one between the blades is yours */
{
    int32_t s, i;
    char v[24];
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        for (i = -3; i <= 3; i++) {
            uint32_t m = (ui.menu + NMENU + (uint32_t)i) % NMENU;
            int32_t y = i < 0 ? 86 + 26 * i : 136 + 26 * i;
            uint16_t c = i == -1 || i == 1 ? T_MID : T_LOW;
            if (!i) continue;
            menu_text(m, v);
            (void)tx(10, y, &FONT_B, MNAME[m], c);
            txr(222, y, &FONT_B, v, c);
        }
        menu_text(ui.menu, v);
        tri3(0, 87, 228, 89, 0, 91, T_ACC); tri3(228, 150, 0, 152, 228, 154, T_ACC);
        (void)tx(10, 93, &FONT_B, MNAME[ui.menu], T_MID);
        (void)tx(9, text_w(&FONT_L, v) <= 214 ? 113 : 120, text_w(&FONT_L, v) <= 214 ? &FONT_L : &FONT_B, v, T_FG);
        {                                            /* the battery, the version, how busy the chip is */
            int32_t x = 222, end = 10 + text_w(&FONT_B, MNAME[ui.menu]) + 8;
            char t[16] = "CHIP ";
            x -= battery(x, 95);
            txr(x, 96, &FONT_XS, "KMEN " KM_VER " / " KM_BUILD, T_LOW);
            x -= text_w(&FONT_XS, "KMEN " KM_VER " / " KM_BUILD) + 8;
            num(t, (int32_t)plat_cpu_pct()); cat(t, "%");
            if (x - text_w(&FONT_XS, t) >= end) txr(x, 96, &FONT_XS, t, strain || plat_cpu_pct() > 90u ? T_AC2 : T_LOW);
        }
        {                                            /* how it is worked: as much of it as the word leaves room for */
            const char *how = "SELECT: WHICH   KNOB: CHANGE";
            int32_t end = 9 + text_w(text_w(&FONT_L, v) <= 214 ? &FONT_L : &FONT_B, v) + 8;
            if (222 - text_w(&FONT_XS, how) < end) how = "KNOB: CHANGE";
            if (222 - text_w(&FONT_XS, how) >= end) txr(222, 131, &FONT_XS, how, T_MID);
        }
        for (i = 0; i < (int32_t)NMENU; i++) bead(234, 26 + i * 15, ui.menu == i ? 3 : 1, ui.menu == i ? T_ACC : T_MID);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}

/* the lit track's own sounds: eight places, each with the sound's name and its four knobs as bones */
static void draw_shelf(void)
{
    int32_t i, k, s;
    uint32_t t = ui.sel, held = ui.slot_key < 8u && !ui.slot_done ? plat_ms() - ui.slot_t : 0;
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        track_title(t, 0, "YOUR SOUNDS. SAVE: PROJECTS", T_ACC);
        for (i = 0; i < 8; i++) {
            const own_t *o = &shelf_.s[t][i];
            int32_t x = (i % 2) * 120, y = 34 + (i / 2) * 46, here = shelf_at[t] == i + 1;
            char n[2] = {(char)('1' + i), 0};
            uint16_t c = here ? T_ACC : T_FG;
            (void)tx(x + 5, y, &FONT_B, n, o->used ? c : T_LOW);
            if (o->used) {
                (void)tx(x + 20, text_w(&FONT_B, snd_name_of(t, o->snd)) <= 98 ? y : y + 3, text_w(&FONT_B, snd_name_of(t, o->snd)) <= 98 ? &FONT_B : &FONT_XS, snd_name_of(t, o->snd), c);
                for (k = 0; k < 4; k++) femur(x + 20 + k * 24, y + 22, 4 + o->kb[k] * 16 / 100, here ? T_ACC : T_MID);
            } else (void)tx(x + 20, y + 3, &FONT_XS, "FREE", T_LOW);
            if (ui.slot_key == i && held > 120u) tri3((float)x + 5.0f, (float)y + 30.0f, (float)x + 5.0f + 106.0f * fm_minf(1.0f, (float)held / (float)slot_ms((uint32_t)i)), (float)y + 33.0f, (float)x + 5.0f, (float)y + 36.0f, T_AC2);
        }
        txc(0, 240, 224, &FONT_XS, "TAP: TAKE IT    FREE: KEEP IT    HOLD: OVER IT", T_MID);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
static void draw_slots(void)
{
    if (ui.shelf) { draw_shelf(); return; }
    {
    int32_t i, s;
    uint32_t held = ui.slot_key < NSLOT && !ui.slot_done ? plat_ms() - ui.slot_t : 0;
    char n[4];
    int any = 0;
    for (i = 0; i < NSLOT; i++) any |= slot_hd[i].used;
    for (s = 0; s < 2; s++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        {
            const char *t = msg_on() ? ui.msg : pj.name[0] ? pj.name : "NOT SAVED YET";
            int big = text_w(&FONT_L, t) <= 190;
            (void)tx(4, big ? 0 : 7, big ? &FONT_L : &FONT_B, t, msg_on() ? T_ACC : T_FG);
            if (!msg_on()) { txr(236, 3, &FONT_XS, "SAVE AGAIN:", T_MID); txr(236, 15, &FONT_XS, "QUICK SAVE", T_MID); }
        }
        for (i = 0; i < NSLOT; i++) {                /* what each is called; an empty one only its number */
            int32_t x = (i % 4) * 60, y = 33 + (i / 4) * 47, here = set.slot == i + 1, u = slot_hd[i].used;
            n[0] = 0;
            num(n, i + 1);
            if (u) {
                char w[2][16] = {"", ""};             /* its name, a word a line */
                const char *q = slot_hd[i].name;
                uint32_t a = 0, b = 0;
                for (; *q; q++) if (*q == ' ' && !a) { a = 1; b = 0; } else if (b < 15u) { w[a][b++] = *q; w[a][b] = 0; }
                (void)tx(x + 4, y - 3, &FONT_B, n, here ? T_ACC : T_FG);
                (void)tx(x + 4, y + 14, &FONT_XS, w[0], here ? T_ACC : T_FG);
                (void)tx(x + 4, y + 26, &FONT_XS, w[1], here ? T_ACC : T_MID);
                if (here) tri3((float)x + 4.0f, (float)y + 41.0f, (float)x + 56.0f, (float)y + 43.0f, (float)x + 4.0f, (float)y + 45.0f, T_ACC);
            } else txc(x, 60, y + 14, &FONT_B, n, T_LOW);
            if (ui.slot_key == i && held > 120u)     /* a red thorn grows: saved here when it is whole */
                tri3((float)x + 4.0f, (float)y + 40.0f, (float)x + 4.0f + 52.0f * fm_minf(1.0f, (float)held / (float)slot_ms((uint32_t)i)), (float)y + 43.0f, (float)x + 4.0f, (float)y + 46.0f, T_AC2);
        }
        txc(0, 240, 224, &FONT_XS, any ? "TAP: PLAY IT     EMPTY: SAVE     HOLD: SAVE OVER" : "TAP A NUMBER: THE WORK IS SAVED THERE", T_MID);
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
    }
}

/* THE GRID, the same on ARP and on LOOPS: a row is a key, numbered as the keys are, 1 the home note on its bright line; a column
 * is a step, the beats divided, the kicks marked above. Bright: struck hard, grey: soft, green: what sounds now. */
enum { GX = 14, GY = 45, GH = 96 };
typedef struct { int32_t lo, hi, k, top, wd; uint32_t show; } grid_t;      /* its lowest and highest row, a row's height, where it begins, a step's width, how many steps */
static void grid_fit(grid_t *g, int32_t lo, int32_t hi, uint32_t show)
{
    g->lo = lo; g->hi = hi; g->show = show;
    g->wd = show > 16u ? 7 : 14;
    g->k = GH / (hi - lo + 1);                        /* whole pixels, from the foot */
    g->top = GY + GH - g->k * (hi - lo + 1);
}
static int32_t grid_y(const grid_t *g, int32_t d) { return GY + GH - g->k * (d - g->lo + 1); }      /* the top of its row */
static void grid_draw(const grid_t *g, int32_t bar, uint32_t bars, int32_t lit)      /* bar: the first one seen; lit: the one that sounds, or -1 */
{
    int32_t sc = SCALES[set.scale].n, d, y, q;
    uint32_t i;
    char c[2] = "";
    for (d = g->lo; d <= g->hi; d++) {                /* the rows */
        y = grid_y(g, d); q = ((d % sc) + sc) % sc;
        if (q == 0) rc(GX, y, 226, g->k - 1, T_DIM);
        else rc(GX, y + g->k - 1, 226, 1, blend(T_BG, T_DIM, 0.75f));
        if (q == 0 || (g->k >= 6 && !(q & 1) && q + 1 < sc)) { c[0] = (char)('1' + q); txc(0, GX, y + g->k / 2 - 7, &FONT_XS, c, q ? T_LOW : T_FG); }
    }
    for (i = 0; i <= g->show; i += 4u) {              /* the beats, the bars */
        int32_t x = GX + (int32_t)i * g->wd;
        rc(x, i & 15u ? g->top : g->top - 13, 1, i & 15u ? GH + GY - g->top : GH + GY - g->top + 13, i & 15u ? T_LOW : T_MID);
        if ((i & 15u) == 0 && i < g->show && bar >= 0 && (uint32_t)bar + i / 16u < bars) { c[0] = (char)('1' + (uint32_t)bar + i / 16u); (void)tx(x + 8, g->top - 14, &FONT_XS, c, lit == bar + (int32_t)(i / 16u) ? T_ACC : T_MID); }
    }
    {                                                 /* where the kick strikes: a melody lives between */
        const trk_t *k = seen_trk(T_KICK);
        for (i = 0; i < g->show; i++) if (k->on && k->vel[i % k->len]) bead(GX + (int32_t)i * g->wd + g->wd / 2, g->top - 4, 2, T_MID);
    }
}
static void grid_tail(const grid_t *g, int32_t x, int32_t y, int32_t w) { if (w > 0) rc(x, y + g->k / 2 - 1, w, 1 + (g->k > 6), T_LOW); }      /* it rings on until the next one, two steps at most */
static int32_t grid_bent(const grid_t *g, int32_t y)      /* the note that sounds rides with the bend */
{
    if (syn_row(ui.sel) < 0) return y;                /* (the track has just changed to a drum) */
    y -= (int32_t)(vc[syn_row(ui.sel)].bend * (float)(SCALES[set.scale % NSCALE].n * g->k) / 12.0f);
    return clamp(y, g->top, GY + GH - g->k);
}
static void grid_now(const grid_t *g, int32_t x, int32_t w) { rc(x, g->top, w, GY + GH - g->top, T_LOW); }

/* ARP: the bar that sounds, as it is played: up to the bright column what has been sung (sung_v: by the arpeggio, by hand, by the
 * answer or by the track itself), after it what comes. Nothing held and the knobs of the arpeggio turned: what a grip of three
 * would do, in grey. Gives back the key that sounds, or -1. */
typedef struct { uint16_t v[32]; int8_t d[32]; uint8_t spec[32]; int32_t now; int ghost; } sang_t;      /* by half steps; spec: here the dice will fall */
static void sing(sang_t *g)
{
    int32_t d[16], n = arp_grip(ui.mel_keys, d), oct = SCALES[set.scale % NSCALE].n, span, p, clk, at, c = 0;
    uint32_t f, bar, a_, acc;
    int runs, moving;
    f = plat_lock();                                  /* one moment of the interrupt's */
    for (p = 0; p < 32; p++) { g->v[p] = sung_v[p]; g->d[p] = sung_d[p]; }
    at = sung_at; clk = (int32_t)arp_clk; a_ = arp_n; bar = bar_live;
    plat_unlock(f);
    runs = n && !by_hand();
    moving = playing || arp_runs();
    g->now = moving || ui.mel_keys ? at : -1;
    g->ghost = 0;
    for (p = 0; p < 32; p++) g->spec[p] = 0;
    if (!n && !by_hand() && ui.knob_t && ui.knob_i < 3u && plat_ms() - ui.knob_t < 1800u) {      /* the preview */
        n = arp_grip(1u, d); runs = 1; g->ghost = 1; g->now = -1; at = -1; clk = 0; a_ = 0;
    }
    span = n * (1 + pj.arp_oct);
    for (p = moving || g->ghost ? at + 1 : 0; p < 32; p++) {
        if (moving || g->ghost) g->v[p] = 0;
        if (runs) {
            int32_t q = g->ghost ? p : clk - 1 + (p - at), k;      /* by its own clock */
            if (q < 0 || !ar_hits(pj.arp_rate % NARATE, (uint32_t)q)) continue;
            k = (int32_t)a_ + c++;
            if (pj.arp_mode == AR_RANDOM) { g->spec[p] = 1; continue; }
            k = arp_order((uint32_t)k, span, &acc);
            g->v[p] = acc ? 2 : 1;
            g->d[p] = (int8_t)(d[k % n] + k / n * oct + arp_base);
        } else if (p & 1) continue;
        else if (playing && talks() && hand_busy()) {
            int32_t e;
            f = plat_lock();
            if (pj.arp_mode == AR_ANSWER && !ui.mel_keys && answer(bar, (uint32_t)p / 2u, &e)) { g->v[p] = 2u | BY_ANSWER; g->d[p] = (int8_t)e; }
            plat_unlock(f);
        } else if (moving ? !ui.mel_keys : !g->v[p]) { /* its own melody */
            const trk_t *t = seen_trk(ui.sel);
            int32_t s = p / 2;
            if (playing) { int32_t w = seen_at(ui.sel, t); s = lp_of(ui.sel) >= 0 ? s : ((w + s - at / 2) % t->len + t->len) % t->len; }
            else if (s >= t->len) continue;
            if (t->on && t->vel[s]) { g->v[p] = t->vel[s] & 7u; g->d[p] = t->note[s]; }
        }
    }
}
static int32_t draw_notes(void)
{
    static sang_t g;
    static int32_t lo_, hi_, was = -1;
    static grid_t r;
    int32_t i, j, lo = arp_base - 1, hi = arp_base + 11, oct = SCALES[set.scale % NSCALE].n, d[16], n = arp_grip(ui.mel_keys, d), key = -1, h = by_hand() ? 2 : AR_HALVES[pj.arp_rate % NARATE];
    if (vy == 0) {
        sing(&g);
        if (n) hi = arp_base + d[n - 1] + (by_hand() ? 1 : pj.arp_oct * oct);
        else if (g.ghost) hi = arp_base + 4 + pj.arp_oct * oct;
        if (hi < arp_base + 11) hi = arp_base + 11;
        for (i = 0; i < 32; i++) if (g.v[i]) { if (g.d[i] < lo) lo = g.d[i]; if (g.d[i] > hi) hi = g.d[i]; }
        j = (int32_t)ui.sel | (int32_t)pj.arp_mode << 4 | (arp_base + 32) << 8 | (int32_t)pj.arp_oct << 16;
        if (j != was) { was = j; lo_ = lo; hi_ = hi; }      /* it only grows, so the rows stay where the eye left them */
        if (lo < lo_) lo_ = lo;
        if (hi > hi_) hi_ = hi;
        if (hi_ - lo_ > 31) hi_ = lo_ + 31;
        grid_fit(&r, lo_, hi_, 16);
    }
    grid_draw(&r, 0, 0, -1);
    for (i = 0; i < n; i++) rc(GX + 1, grid_y(&r, d[i] + arp_base) + (r.k - 1) / 2, 225, 1, T_LOW);      /* the keys held: a string along each row */
    if (g.now >= 0 && talks() && playing && bar_live && said(bar_live - 1u) && !said(bar_live))      /* what it was asked, while it answers */
        for (i = 0; i < 16; i++) if (say_v[(bar_live - 1u) & 1u][i]) rc(GX + 5 + i * 14, grid_y(&r, clamp(say_d[(bar_live - 1u) & 1u][i], r.lo, r.hi)) + r.k / 2 - 1, 5, 2, T_MID);
    if (g.now >= 0) grid_now(&r, GX + 1 + g.now / 2 * 14, 13);
    if (pj.arp_mode == AR_DUET && playing && g.now >= 0)      /* the other voice, red, under the hand's */
        for (i = 0; i < 16; i++) {
            int32_t e, y;
            if (!answer(bar_live, (uint32_t)i, &e)) continue;
            y = grid_y(&r, clamp(e, r.lo, r.hi));
            grid_tail(&r, GX + 14 + i * 14, y, 14);
            rc(GX + 1 + i * 14, y, 13, r.k - 1, i == g.now / 2 ? T_ACC : T_AC2);
        }
    for (i = 0; i < 32; i++) {
        int32_t x = GX + 1 + i * 7, y, w = clamp(h, 1, 2) * 7 - 1, now_;
        uint16_t c;
        if (g.spec[i]) { for (j = 0; j < n * (1 + pj.arp_oct); j++) rc(x + w / 2 - 1, grid_y(&r, d[j % n] + j / n * oct + arp_base) + r.k / 2 - 1, 2, 2, T_MID); continue; }
        if (!g.v[i]) continue;
        now_ = g.now >= 0 && (i == g.now || (h > 1 && i == g.now - 1));
        if ((i & 1) || g.v[(i + 1) & 31]) w = 6;
        y = grid_y(&r, clamp(g.d[i], r.lo, r.hi));
        c = g.ghost ? T_MID : now_ ? T_ACC : g.v[i] & BY_ANSWER ? T_AC2 : (g.v[i] & 3u) == 2u ? T_FG : T_MID;
        if (h == 2 && !(i & 1)) { for (j = 1; j < 5 && i + j < 32 && !g.v[i + j] && !g.spec[i + j]; j++) {} grid_tail(&r, x + w, y, (j - 2) * 7); }
        rc(x, now_ ? grid_bent(&r, y) : y, w, r.k - 1, c);
        if (now_) for (j = 0; j < 16; j++) if (n && (ui.mel_keys >> j & 1u) && (g.d[i] - arp_base - j) % oct == 0 && g.d[i] - arp_base >= j) { key = j; break; }
    }
    if (n && by_hand() && !pj.rep && g.now >= 0) {    /* a key held on: its tone goes on from where it was struck */
        int32_t y = grid_y(&r, clamp(hand_deg, r.lo, r.hi)), a = g.now;
        while (a > 0 && !(g.v[a] && g.d[a] == hand_deg)) a--;
        rc(GX + 1 + a * 7, y + r.k / 2 - 1, (g.now - a) * 7, 2, T_FG);
        rc(GX + 1 + g.now / 2 * 14, grid_bent(&r, y), 13, r.k - 1, T_ACC);
    }
    return key;
}
static void draw_melody(void)
{
    uint32_t t = ui.sel, i, n = SCALES[set.scale].n;
    int32_t h, key, q;
    int other = plat_ms() / 3000u & 1u && t != T_PERC;
    char s[12] = "";
    for (h = 0; h < 2; h++) {
        cv_begin(240, 120, T_BG);
        vy = 120 * h;
        key = draw_notes();
        track_title(t, 0, !ui.hand ? ui.mel_hold && ui.mel_keys ? "TAP SEL: IT STOPS" : ui.mel_keys ? "TAP SEL: IT STAYS" : other ? "ARP AGAIN: MELODY" : "ONE KEY, OR MORE"
                    : !by_hand() ? "PLAY: THE ARP GIVES WAY" : ui.mel_keys ? talks() && !playing ? "PRESS PLAY: IT ANSWERS" : "HOLD OCT: IT BENDS"
                    : pj.arp_mode == AR_KEYS ? "PLAY THE KEYS" : pj.arp_mode == AR_DUET ? partner() == T_ACID ? "PLAY: THE ACID ANSWERS" : "PLAY: THE STAB ANSWERS" : "PLAY A BAR, LET IT ANSWER", T_ACC);
        if (!ui.mel_keys && !ui.rec && !(ui.knob_t && plat_ms() - ui.knob_t < 1800u) && (!ui.hand || !mem_any)) {      /* the one thing to do, large; a knob turned shows what it does instead */
            const char *w = !ui.hand ? "HOLD A KEY" : talks() && !playing ? "PRESS PLAY" : "PLAY A KEY";
            rc(28, GY + GH / 2 - 21, 184, 40, T_BG);
            txc(0, 240, GY + GH / 2 - 17, &FONT_L, w, T_ACC);
        }
        if ((prog_want || prog) && !msg_on()) txr(236, 2, &FONT_XS, ROMAN[(uint32_t)prog_want % 7u], prog == prog_want ? T_FG : T_ACC);
        if (ui.rec) txr(236, 31, &FONT_XS, "REC", T_AC2); else if (mem_any && melodic(t)) txr(236, 31, &FONT_XS, "SEL + REC: KEEP IT", ui.mel_hold ? T_ACC : T_MID); else if (ui.mel_hold) txr(236, 31, &FONT_XS, "HOLD", T_ACC);
        for (i = 0; i < 16u; i++) {                  /* the keys: roots stand out, what sounds is lit */
            int held = ui.mel_keys >> i & 1u, now_ = key == (int32_t)i || (held && by_hand()), root = i % n == 0;
            float x = 7.5f + 15.0f * (float)i;
            candle(i, x, 187.0f, 13.0f, root ? 34.0f : 27.0f, held || now_ ? T_FG : root ? T_MID : T_DIM, now_ ? T_ACC : held ? T_FG : T_BG);      /* held: lit */
            s[0] = 0;
            num(s, (int32_t)(i % n) + 1);
            txc((int32_t)x - 7, 14, 171, &FONT_XS, s, held || now_ || root ? T_BG : T_FG);
        }
        rc(0, 187, 240, 1, T_MID);
        if (h && more_knobs()) knobs(196);
        else if (h) {
            if (ui.hand) {                           /* played by hand: how a held key strikes again, how one note goes to the next */
                card(0, 196, "PLAY", hand_at() ? ARNAME[hand_nth(hand_at())] : "ALONE", hand_at() * 50);
                card(1, 196, "REPEAT", pj.rep ? ARRATE[pj.rep - 1u] : "OFF", pj.rep * 100 / NARATE);
                q = melodic(t) ? pj.gl[t] : 0; s[0] = 0; if (q) num(s, q); else cat(s, "OFF");
                card(2, 196, "GLIDE", s, q);
            } else {
                q = clamp(pj.arp_mode, AR_UP, AR_HYPNO);
                card(0, 196, "ORDER", ARNAME[q], (q - AR_UP) * 100 / (AR_HYPNO - AR_UP));
                card(1, 196, "SPEED", ARRATE[pj.arp_rate], pj.arp_rate * 100 / (NARATE - 1));
                s[0] = 0; num(s, pj.arp_oct + 1); cat(s, " OCT");
                card(2, 196, "RANGE", s, pj.arp_oct * 50);
            }
            q = pj.kb[t][0]; s[0] = 0; num(s, q);
            card(3, 196, "TONE", s, q);
        }
        page_blit((uint32_t)(120 * h));
    }
    vy = 0;
}

/* the loops, on the same grid, two bars at a time, the two that sound. What NOTES leaves out stays as a speck, so it can be seen what will come
 * back; turned into another melody the notes move over. Below the notes, as a dark hill, how TONE moves. */
static void draw_loop(void)
{
    static uint8_t ev_[64];
    static int8_t en_[64];
    static float hy_[64];                /* where each star is now: 0 low, 1 high */
    int n = lp_of(ui.sel);
    const loop_t *l = &pj.lp[n < 0 ? 0 : n];
    uint32_t i, bars = n < 0 ? 1u : l->bars ? l->bars : 4u, sc = SCALES[set.scale].n, at, t = ui.sel, w;
    int32_t s, lo = 99, hi = -99, now = -1, k, wd;
    grid_t gr;
    uint32_t half2, show = bars > 1u ? 32u : 16u;
    char b[32] = "", c[2] = "", v_[12];
    for (i = 0; i < bars * 16u; i++) {                /* (a track without a loop: its own steps) */
        const uint8_t *q = n < 0 ? cur.t[t].vel : l->vel + (i & 48u);
        const int8_t *m = n < 0 ? cur.t[t].note : l->note + (i & 48u);
        w = 0;
        if (n < 0 ? i < cur.t[t].len : l->used) shaped(t, q, m, n < 0 ? cur.t[t].len : 16u, i & 15u, &w, &en_[i]);
        ev_[i] = (uint8_t)w;
        if (w) { if (en_[i] < lo) lo = en_[i]; if (en_[i] > hi) hi = en_[i]; }
    }
    if (lo > -1) lo = -1;                             /* always the same measure, so that LEAPS can be seen; wider only if it must be */
    if (hi < lo + 11) hi = lo + 11;
    if (hi - lo > 23) lo = hi - 23;
    for (i = 0; i < 64u; i++) {
        float to = (float)(clamp(ev_[i] ? en_[i] : l->note[i], lo, hi) - lo) / (float)(hi - lo);
        hy_[i] += (to - hy_[i]) * (set.motion ? 0.28f : 1.0f);
    }
    at = (step_no + 15u + half) & 15u;
    if (n < 0) now = playing ? seen_at(t, &cur.t[t]) : -1;
    else if (playing) now = (int32_t)((lp_solo < 4u && lp_solo_t == t ? lp_solo : bar_live) % bars * 16u + at);
    else if (ui.rec) now = (int32_t)(lp_cur % (bars * 16u));
    half2 = now >= 32 ? 32u : 0u;
    grid_fit(&gr, lo, hi, show);
    k = gr.k; wd = gr.wd;
    if (n >= 0) { cat(b, "LOOP "); num(b, n + 1); if (bars != 4u) { cat(b, ", "); num(b, (int32_t)bars); cat(b, bars == 1u ? " BAR" : " BARS"); } }
    for (s = 0; s < 2; s++) {
        int32_t px = 0, py = 0;
        cv_begin(240, 120, T_BG);
        vy = 120 * s;
        track_title(t, b[0] ? b : 0, ui.rec ? playing ? "PLAY, TURN TONE AND DIRT" : "KEY BY KEY, BLACK 1: REST" : n >= 0 && !l->used ? "TURN KNOB 1, OR REC" : n < 0 ? "KNOB 1: ANOTHER MELODY" : more_knobs() && ui.sel_used ? "THE BANDS OF THIS TRACK" : plat_ms() / 3000u & 1u ? "OCT: EARLIER, LATER" : ui.lp_snd ? "TAP SEL: SHAPE THE MELODY" : "TAP SEL: SHAPE THE SOUND", T_ACC);
        if (ui.rec) txr(236, 2, &FONT_B, "REC", T_AC2);
        grid_draw(&gr, (int32_t)half2 / 16, bars, now >= 0 ? now / 16 : -1);
        for (i = half2; i < half2 + show && i < bars * 16u; i++) {
            int32_t x = GX + 1 + (int32_t)(i & 31u) * wd, h, W = wd - 1;
            uint32_t m = l->md[i / 2u] & 15u, v = ev_[i];
            if ((int32_t)i == now) grid_now(&gr, x, W);
            if (n >= 0 && l->used && l->moves && m) rc(x - 1, GY + GH + 1, W + 1, 1 + (int32_t)m / 3, T_MID);
            h = GY + GH - k - (int32_t)(hy_[i] * (float)(k * (hi - lo)) + 0.5f);      /* the top of its row */
            if (n >= 0 && l->used && !v && l->vel[i]) { rc(x + 2, h + k / 2 - 1, 2, 2, T_MID); continue; }
            if (!v) continue;
            if (px && (v & 4u)) bar_((float)px, (float)(py + k / 2), (float)x, (float)(h + k / 2), 3.0f, (int32_t)i == now ? T_ACC : T_MID);      /* it slides here from the last */
            for (w = 1; w < 3u && i + w < half2 + show && i + w < bars * 16u && !ev_[i + w]; w++) {}
            grid_tail(&gr, x + W, h, (int32_t)(w - 1u) * wd);
            rc(x, (int32_t)i == now ? grid_bent(&gr, h) : h, W, k - 1, (int32_t)i == now ? T_ACC : (v & 3u) == 1u ? T_MID : T_FG);
            if (v >> 5) rc(x + 2, h, 2, k - 1, T_BG);
            px = x + W; py = h;
        }
        if (n < 0 && !ui.rec) {      /* nothing chosen yet: the one thing to do, large */
            rc(28, GY + GH / 2 - 21, 184, 40, T_BG);
            txc(0, 240, GY + GH / 2 - 17, &FONT_L, "TURN KNOB 1", T_ACC);
        }
        if (ui.rec) {                                 /* the keys are notes */
            for (i = 0; i < 16u; i++) {
                float x = 7.5f + 15.0f * (float)i;
                int root = i % sc == 0, held = ui.keys >> WK[i] & 1u;
                candle(i, x, 187.0f, 13.0f, root ? 34.0f : 27.0f, held ? T_FG : root ? T_MID : T_DIM, held ? T_ACC : T_BG);
                c[0] = (char)('1' + i % sc);
                txc((int32_t)x - 7, 14, 171, &FONT_XS, c, held || root ? T_BG : T_FG);
            }
        } else for (i = 0; i < 8u; i++) {             /* .. or the eight loops: which is there, which plays, which comes on the beat */
            float x = 15.0f + 30.0f * (float)i;
            int comes = (pend >> ui.sel & 1u) && nxt.t[ui.sel].pat == LP0 + i;
            int there = pj.lp[i].used || n == (int)i;      /* an empty one is burnt down */
            candle(i, x, 187.0f, 26.0f, there ? 31.0f : 21.0f, there ? T_FG : T_DIM, n == (int)i ? T_ACC : comes ? T_FG : T_BG);
            c[0] = (char)('1' + i);
            txc((int32_t)x - 15, 28, 168, &FONT_B, c, there ? T_BG : T_MID);
        }
        rc(0, 187, 240, 1, T_MID);
        if (s && (ui.rec || ui.lp_snd || (ui.btn >> B_SEL & 1u))) knobs(196);
        else if (s) {                                 /* the melody under the knobs */
            v_[0] = 0; if (n >= 0 && l->used && MOTIF(l)) { cat(v_, KIND[(MOTIF(l) - 1u) / 8u & 7u]); cat(v_, " "); num(v_, (int32_t)((MOTIF(l) - 1u) & 7u) + 1); } else cat(v_, n >= 0 && l->used ? "YOURS" : "NONE");
            card(0, 196, "MELODY", v_, n >= 0 && l->used ? (int32_t)MOTIF(l) * 100 / (int32_t)NMOTIF : 0);
            k = pj.few[t]; signed_(v_, k); card(1, 196, "NOTES", v_, 50 + k);
            k = pj.wide[t]; signed_(v_, k); card(2, 196, "LEAPS", v_, 50 + k);
            v_[0] = 0; num(v_, pj.kb[t][0]); card(3, 196, "TONE", v_, pj.kb[t][0]);
        }
        page_blit((uint32_t)(120 * s));
    }
    vy = 0;
}
