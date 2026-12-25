/* SPDX-License-Identifier: MPL-2.0 */
/* THE TALE, what the large picture tells when nobody touches the FM-1: forty bars, one camera, no cut, and round again.
 *    8 he walks through the jungle under the moon (up to 1.07 it began in his eye; the player wanted only him, walking)
 *   20 the liana, three blows of the knife      30 the coil flies      34 towards the fire      43 it falls into the cauldron, and we after it
 *   47 under the surface: what is in it dissolves and winds up      59 out again with the two snakes, up to their heads, back to the whole of it
 *   72 he drinks      78 the snakes slip out of the cauldron and chase one another round, until each has the other's tail in its mouth
 *   85 in their ring another world opens: the wheel of days, and in its hub the being; we go in through the ring      94 it dances
 *  107 back: the wheel is a sun, a seed, and the two snakes are still its rim      122 the seed falls through the crowns
 *  127 under the ground, among those who lie there      131 it sprouts, we climb with it to the top      147 a drop on its leaf: and in the drop he walks
 * Told in beats, held to the kick. World pixels: the ground is at 160, he is 100 high. Two worlds at once are never faded, one lies inside the other:
 * a clip (tclip_: a round window; the waterline: rows) keeps each in its own.
 * Black and white and contours, as the player wants it: light lies only close round what is green and alive, and nothing red anywhere (the player's word; up to 1.07 the fire was) (a first form with
 * mist, moonlight and a glowing sky was turned down: too many gradients).
 * The light is a net of 31 x 31 knots, 8 pixels apart, in which every lamp of the scene is summed up; t_paint lays it under everything */
#undef P_
#define P_ pt_
#define TL 152.0f                                     /* in the drop at its end the story is so many of its beats earlier: at 160 it is at 8, where it begins */
#define TOFF 36                                      /* the stage lies so many rows lower on the screen */
static float tjump_ = -1.0f;                          /* only the tests set it */
static float tt_, tms_, tg_at_;                      /* where the story is, beats; how long a beat is, ms; the same counted through all its chapters */
static float tc_, trate_ = 1.0f;                      /* the clock of all that sways and turns: beats, never bent; how fast the story goes just now, its beats to one of the music */
#define TALL 328.0f                                   /* how long all of it takes, beats of the music */
/* THE PACE: at which beat of the music the story is where, and how fast it goes there. Between two of them it glides. Whole beats of the story that are struck (a tier
 * lands, the knife) stand on whole beats of the music. Where the story jumps (117 to 217, 322 to 122: tale2.h) the same beat stands twice */
typedef struct { float g, t, v; } pace_t;
static const pace_t PACE[] = {{0, 8, 1}, {12, 20, 1}, {23, 31, 1}, {30, 43, 1}, {33, 46, 1}, {34, 47, 1}, {43, 60, 1}, {51, 72, 1}, {57, 78, 0.8f}, {68, 85, 0.8f}, {76, 91.5f, 1}, {88, 107, 1}, {98, 117, 1},
    {98, 217, 1}, {111, 230, 0.5f}, {117, 233, 0.5f}, {119, 234, 0.6f}, {121, 235, 0.8f}, {122, 236, 1}, {126, 240, 1}, {127, 241, 0.6f}, {129, 242, 0.5f}, {145, 250, 0.5f}, {147, 251, 0.3f}, {151, 252, 0.4f}, {156, 254.5f, 0.6f},
    {166, 260, 0.5f}, {174, 265, 0.7f}, {180, 271, 0.7f}, {212, 280, 0.4f}, {224, 285, 0.8f}, {233, 291.2f, 0.4f}, {244, 295.4f, 0.4f}, {254, 298.9f, 0.4f}, {259, 300.6f, 0.3f}, {265, 302.2f, 0.4f}, {273, 305.4f, 0.55f}, {288, 313, 0.6f}, {294, 322, 1},
    {294, 122, 1}, {301, 126.8f, 0.6f}, {309, 131, 1}, {318, 147, 1}, {328, 160, 1}};
#define NPACE (sizeof PACE / sizeof PACE[0])
static float t_here(float g)
{
    uint32_t i; float h, u, u2, u3;
    for (i = 1; i + 1u < NPACE && g >= PACE[i].g; i++) {}
    if (PACE[i].g <= PACE[i - 1u].g) i++;
    { const pace_t *a = &PACE[i - 1u], *b = &PACE[i]; h = b->g - a->g; u = fm_clampf((g - a->g) / h, 0.0f, 1.0f); u2 = u * u; u3 = u2 * u;
      trate_ = fm_maxf(0.15f, ((6 * u2 - 6 * u) * (a->t - b->t)) / h + (3 * u2 - 4 * u + 1) * a->v + (3 * u2 - 2 * u) * b->v);
      return (2 * u3 - 3 * u2 + 1) * a->t + (u3 - 2 * u2 + u) * h * a->v + (3 * u2 - 2 * u3) * b->t + (u3 - u2) * h * b->v; }
}
static float t_when(float t)                          /* the other way round, for the tests */
{
    float g; for (g = 0.0f; g < TALL; g += 0.02f) { float v = t_here(g); if (v >= t && v < t + 0.2f) return g; }
    return 0.0f;
}
static float tcx_, tcy_, tz_;                        /* the camera: what it looks at, how near */
static uint16_t tg_(float a) { return blend(T_BG, T_FG, a); }
static uint16_t ta_(float a) { return blend(T_BG, T_ACC, a); }
static uint16_t td_(uint32_t n) { return T_BG == 0 && T_FG == 0xFFFFu ? (uint16_t)(n << 11 | n << 6 | n) : tg_((float)n * 0.033f); }      /* the darkest greys, and no green in them */
static float tw(float a, float b) { return msm((tt_ - a) / (b - a)); }      /* 0 before a, 1 after b, without a jerk */
static float tin(float a, float b, float c, float d) { return tw(a, b) * (1.0f - tw(c, d)); }
static float tb(float at, float fall) { float u = (tt_ - at) / trate_; return u < 0.0f || u > 9.0f * fall ? 0.0f : fm_expf(-u / fall); }      /* a blow at a beat */
static void t_clock(void)                            /* once a picture */
{
    static uint32_t was; uint32_t now = plat_ms(), d = now - was; float e; was = now;
    tms_ = 60000.0f / fm_maxf(60.0f, bpm_now);
    if (d > 500u) { tg_at_ = playing ? frac(fx_ph * 0.0625f) * 4.0f : 0.0f; d = 0; }      /* it begins with its beginning, on the bar that plays */
    tg_at_ += (float)d / tms_ * (set.motion ? 1.0f : 0.0f);
    if (playing) { e = frac(fx_ph * 0.25f - tg_at_); if (e > 0.5f) e -= 1.0f; tg_at_ += e * fm_minf(1.0f, 0.004f * (float)d); }
    if (tjump_ >= 0.0f) { tg_at_ = t_when(tjump_); tjump_ = -1.0f; }
    if (tg_at_ >= TALL) tg_at_ -= TALL; else if (tg_at_ < 0.0f) tg_at_ = 0.0f;
    tt_ = t_here(tg_at_); tc_ = tg_at_;
}
/* ---- the light ------------------------------------------------------------------------------------------------------------ */
#define LN 31
static struct { int16_t c[LN * LN][3]; } tl2_[2] PLAT_POOL;
static int16_t (*lg_)[3] = tl2_[0].c;
static uint8_t tlx_[2][LN][2];                       /* from which knot to which there is light in a row of it: elsewhere nothing is painted */
static void t_dark(uint32_t which)                    /* night, before the lamps are lit */
{
    uint32_t i; int16_t r = (int16_t)((T_BG >> 11) * 32), g = (int16_t)((T_BG >> 5 & 63) * 32), b = (int16_t)((T_BG & 31) * 32);
    lg_ = tl2_[which].c; for (i = 0; i < LN * LN; i++) { lg_[i][0] = r; lg_[i][1] = g; lg_[i][2] = b; }
    for (i = 0; i < LN; i++) { tlx_[which][i][0] = LN; tlx_[which][i][1] = 0; }
}
static void t_lamp(float x, float y, float rx, float ry, float a, uint16_t c)      /* at (x, y) of the stage, a: 0..1 at its middle; it is gone at rx, ry */
{
    int32_t i, j, i0, i1, j0, j1, cr, cg, cb; float qx = 8.0f / rx, qy = 8.0f / ry;
    y += (float)TOFF;
    if (a < 0.01f || rx < 1.0f || x + rx < 0.0f || x - rx > 240.0f || y + ry < 0.0f || y - ry > 240.0f) return;
    if (rx < 14.0f) { a *= rx / 14.0f; rx = 14.0f; qx = 8.0f / rx; } if (ry < 14.0f) { a *= ry / 14.0f; ry = 14.0f; qy = 8.0f / ry; }      /* the net is no finer */
    i0 = clamp((int32_t)((x - rx) * 0.125f), 0, LN - 1); i1 = clamp((int32_t)((x + rx) * 0.125f) + 1, 0, LN - 1); j0 = clamp((int32_t)((y - ry) * 0.125f), 0, LN - 1); j1 = clamp((int32_t)((y + ry) * 0.125f) + 1, 0, LN - 1);
    a *= 256.0f; cr = ((c >> 11) - (T_BG >> 11)) * 32; cg = ((c >> 5 & 63) - (T_BG >> 5 & 63)) * 32; cb = ((c & 31) - (T_BG & 31)) * 32;
    for (j = j0; j <= j1; j++) {
        uint8_t *e = tlx_[lg_ == tl2_[1].c][j]; float dy = ((float)j - y * 0.125f) * qy, w0 = 1.0f - dy * dy, dx = ((float)i0 - x * 0.125f) * qx; int16_t *p = lg_[j * LN + i0];
        if (w0 <= 0.0f) continue;
        if (i0 < e[0]) e[0] = (uint8_t)i0; if (i1 > e[1]) e[1] = (uint8_t)i1;
        for (i = i0; i <= i1; i++, dx += qx, p += 3) { float w = w0 - dx * dx; int32_t k; if (w <= 0.0f) continue; k = (int32_t)(w * w * a); p[0] = (int16_t)(p[0] + (cr * k >> 8)); p[1] = (int16_t)(p[1] + (cg * k >> 8)); p[2] = (int16_t)(p[2] + (cb * k >> 8)); }
    }
}
static uint16_t t_on(float x, float y, uint16_t c, float a)      /* c, a of it, over the light that is there: a line that fades must not turn black before a glow */
{
    int32_t i = clamp((int32_t)(x * 0.125f + 0.5f), 0, LN - 1), j = clamp((int32_t)((y + (float)TOFF) * 0.125f + 0.5f), 0, LN - 1); const int16_t *p = lg_[j * LN + i];
#define CH_(V, M) (uint32_t)((V) < 0 ? 0 : (V) > (M) ? (M) : (V))
    return blend((uint16_t)(CH_(p[0] >> 5, 31) << 11 | CH_(p[1] >> 5, 63) << 5 | CH_(p[2] >> 5, 31)), c, a);
#undef CH_
}
/* the window through which the second world is seen: a round one; what is drawn while tclip_ is on stays in it */
static void t_window(float x, float y, float r)       /* .. on the stage, for the strip at vy */
{
    int32_t i;
    for (i = 0; i < 120; i++) { float d = (float)(i + vy) + 0.5f - y, w = r * r - d * d; if (w > 0.0f) { w = fm_sqrtf(w); tcl_[i][0] = (int16_t)fm_maxf(0.0f, x - w); tcl_[i][1] = (int16_t)fm_clampf(x + w, -1.0f, 239.0f); } else { tcl_[i][0] = 1; tcl_[i][1] = 0; } }
}
static void t_put(uint32_t op, int32_t a, int32_t b, int32_t c) { int16_t *q = tput(op, 3); if (q) { q[0] = (int16_t)a; q[1] = (int16_t)b; q[2] = (int16_t)c; } }
static void t_paint(uint32_t which, int32_t y0, int32_t y1)      /* the light of a world under all that will stand in it, the rows y0 to y1 of the strip */
{
    static const uint8_t BY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    const int16_t (*g)[3] = (const int16_t (*)[3])tl2_[which].c; int32_t y, k, i, top = vy + TOFF; uint32_t none = (uint32_t)(T_BG >> 11) << 27 | (uint32_t)(T_BG >> 5 & 63) << 16 | (uint32_t)(T_BG & 31) << 5, night = (uint32_t)swap16(T_BG) << 16 | swap16(T_BG);
    for (y = y0; y < y1; y++) {
        int32_t Y = y + top, j = Y >> 3, f = Y & 7, a = 0, b = LN - 2, ca = 999, cb = 0; const int16_t *p, *q; uint32_t d[4], v, w; int32_t r0, g0, b0;
        if (Y < 0 || j >= LN - 1) continue;
        if (!tclip_) {                                /* two rows are the same: it is light, not a drawing */
            const uint8_t *e = tlx_[which][j]; int32_t e0 = e[0] < e[2] ? e[0] : e[2], e1 = e[1] > e[3] ? e[1] : e[3];
            if (e0 > e1) continue;
            a = e0 ? e0 - 1 : 0; if (e1 < b) b = e1;
            if ((Y & 1) && y > y0) { ROUND4 for (i = 4 * a; i < 4 * b + 4; i++) ((px2_t *)(void *)&cv_px[y * 240])[i] = ((const px2_t *)(const void *)&cv_px[(y - 1) * 240])[i]; continue; }
        }
        if (tclip_) { if (tcl_[y][1] < tcl_[y][0]) continue; a = tcl_[y][0] >> 3; b = tcl_[y][1] >> 3;
            if ((Y & 1) && y > y0) {                  /* .. there too, as far as both rows are whole */
                int32_t l = tcl_[y][0] > tcl_[y - 1][0] ? tcl_[y][0] : tcl_[y - 1][0], h = tcl_[y][1] < tcl_[y - 1][1] ? tcl_[y][1] : tcl_[y - 1][1];
                l = (l + 7) >> 3; h = ((h + 1) >> 3) - 1;
                if (h > l + 1) { px2_t *o = (px2_t *)(void *)&cv_px[y * 240]; const px2_t *z = o - 120; ca = l; cb = h; ROUND4 for (i = 4 * l; i < 4 * h + 4; i++) o[i] = z[i]; }
            } }
        p = g[j * LN + a]; q = p + 3 * LN;
        for (i = 0; i < 4; i++) { uint32_t e = 2u * BY[Y >> 1 & 3][i]; d[i] = e << 22 | e << 11 | e; }
#define NODE(R, G, B) R = p[0] + ((q[0] - p[0]) * f >> 3); G = p[1] + ((q[1] - p[1]) * f >> 3); B = p[2] + ((q[2] - p[2]) * f >> 3); if ((uint32_t)R > 991u) R = R < 0 ? 0 : 991; if ((uint32_t)G > 2015u) G = G < 0 ? 0 : 2015; if ((uint32_t)B > 991u) B = B < 0 ? 0 : 991;
        NODE(r0, g0, b0)
        v = (uint32_t)r0 << 22 | (uint32_t)g0 << 11 | (uint32_t)b0;
        for (k = a; k <= b; k++) {
            int32_t r1, g1, b1; uint32_t st;
            if (k == ca) { k = cb; p = g[j * LN + cb + 1]; q = p + 3 * LN; NODE(r0, g0, b0) v = (uint32_t)r0 << 22 | (uint32_t)g0 << 11 | (uint32_t)b0; continue; }
            p += 3; q += 3; NODE(r1, g1, b1)
            w = (uint32_t)r1 << 22 | (uint32_t)g1 << 11 | (uint32_t)b1;
            if (v != none || w != none || tclip_) {
                uint16_t *o = &cv_px[y * 240 + 8 * k];
                st = (uint32_t)((r1 - r0) >> 2) * (1u << 22) + (uint32_t)((g1 - g0) >> 2) * (1u << 11) + (uint32_t)((b1 - b0) >> 2);
                if (v == none && w == none && 8 * k >= tcl_[y][0] && 8 * k + 7 <= tcl_[y][1]) { px2_t *z = (px2_t *)(void *)o; z[0] = night; z[1] = night; z[2] = night; z[3] = night; }      /* (only behind a window: elsewhere it is not looked at) */
                else if (tclip_ && (8 * k < tcl_[y][0] || 8 * k + 7 > tcl_[y][1])) { for (i = 0; i < 8; i++) { uint32_t z = v + (uint32_t)(i >> 1) * st + d[i >> 1]; if (8 * k + i >= tcl_[y][0] && 8 * k + i <= tcl_[y][1]) o[i] = swap16((uint16_t)((z >> 16 & 0xF800u) | (z >> 11 & 0x7E0u) | (z >> 5 & 31u))); } }
                else ROUND4 for (i = 0; i < 4; i++, v += st, o += 2) { uint32_t z = v + d[i], c = (z >> 16 & 0xF800u) | (z >> 11 & 0x7E0u) | (z >> 5 & 31u); c = (c >> 8 | c << 8) & 0xFFFFu; *(px2_t *)(void *)o = c << 16 | c; }
            }
            v = w; r0 = r1; g0 = g1; b0 = b1;
        }
#undef NODE
    }
}
/* ---- the camera ------------------------------------------------------------------------------------------------------------ */
static void t_look(float z, float x, float y, float sx, float sy)      /* z times as large, the world's (x, y) at (sx, sy) of the stage */
{
    mz_ = tz_ = z; mx_ = sx - x * z; my_ = sy - y * z; tcx_ = x + (120.0f - sx) / z; tcy_ = y + (84.0f - sy) / z;
}
static pt_t TW(float x, float y) { return P_(mx_ + x * mz_, my_ + y * mz_); }
static void tl_(float x0, float y0, float x1, float y1, int thick, uint16_t c) { tthick_ = thick != 0; al(x0, y0, x1, y1, c); tthick_ = 0; }
/* a line through many points, as one thing in the list: thick 1 two dots wide */
static int16_t *tpath_(uint32_t n, int thick, uint16_t c) { int16_t *q = tput(TO_PATH, 4u + 2u * n); if (q) { q[0] = (int16_t)c; q[1] = (int16_t)thick; q[2] = 999; q[3] = -999; } return q; }
static void tpt_(int16_t *q, uint32_t i, float x, float y) { int16_t Y = (int16_t)fm_clampf(y, -300.0f, 540.0f); q[4u + 2u * i] = (int16_t)fm_clampf(x, -300.0f, 540.0f); q[5u + 2u * i] = Y; if (Y < q[2]) q[2] = Y; if (Y > q[3]) q[3] = Y; }
static void tline(const pt_t *p, uint32_t n, int thick, uint16_t c, int closed)
{
    float a = 999, b = -999, x0 = 999, x1 = -999; uint32_t i; int16_t *q;
    for (i = 0; i < n; i++) { a = fm_minf(a, p[i].y); b = fm_maxf(b, p[i].y); x0 = fm_minf(x0, p[i].x); x1 = fm_maxf(x1, p[i].x); }
    if (b < tra_ || a > trb_ || x1 < 0.0f || x0 > 240.0f || !(q = tpath_(n + (closed != 0), thick, c))) return;
    for (i = 0; i < n + (closed != 0); i++) tpt_(q, i, p[i % n].x, p[i % n].y);
}
static void tring(float x, float y, float rx, float ry, uint32_t n, float turn, int thick, uint16_t c)
{
    uint32_t i; int16_t *q;
    if (x + rx < 0.0f || x - rx > 240.0f || y + ry < tra_ || y - ry > trb_) return;
    if (rx < 7.0f && n > 9u) n = 9;
    if (!(q = tpath_(n + 1u, thick, c))) return;
    for (i = 0; i <= n; i++) { float a = (float)i / (float)n + turn; tpt_(q, i, x + rx * fm_sin_turns(a + 0.25f), y + ry * fm_sin_turns(a)); }
}
static void toval(float x, float y, float rx, float ry, uint16_t c) { pt_t p[16]; uint32_t i; for (i = 0; i < 16u; i++) p[i] = P_(x + rx * fm_sin_turns((float)i / 16.0f + 0.25f), y + ry * fm_sin_turns((float)i / 16.0f)); poly(p, 16, c); }
/* a splinter: thrown at a beat, it falls and goes out (as in the intro) */
static void t_shard(float at, float x, float y, float vx, float vy_, float life, int thick, uint16_t c)
{
    float u = 0.001f * tms_ * (tt_ - at) / trate_, w = fm_maxf(0.0f, u - 0.035f), k = 1.0f - u / life; pt_t a, b;
    if (u <= 0.0f || k <= 0.0f) return;
    a = TW(x + vx * w, y + (vy_ + 260.0f * w) * w); b = TW(x + vx * u, y + (vy_ + 260.0f * u) * u);
    tl_(a.x, a.y, b.x, b.y, thick, t_on(b.x, b.y, c, fm_minf(1.0f, 2.0f * k)));
}
/* ---- the jungle: depths that pass each at its own speed; whatever is farther has more mist in it ----------------------------- */
#define TPX 443.0f                                   /* where the cauldron stands */
#define TPY 126.0f
#define TVX 60.0f                                    /* where the liana of this round grows */
static void t_leaf(float x, float y, float a, float l, uint16_t c, int32_t full)      /* a long leaf from (x, y), its rib in it; full: what it is filled with, or -1 */
{
    float dy, dx = pol(a, l, &dy), ny, nx = pol(a + 0.25f, 0.17f * l, &ny); pt_t p[6] = {{x, y}, {x + 0.35f * dx + nx, y + 0.35f * dy + ny}, {x + 0.75f * dx + 0.6f * nx, y + 0.75f * dy + 0.6f * ny}, {x + dx, y + dy}, {x + 0.70f * dx - 0.7f * nx, y + 0.70f * dy - 0.7f * ny}, {x + 0.3f * dx - nx, y + 0.3f * dy - ny}};
    if (fm_maxf(y, y + dy) + 0.2f * l < (float)vy || fm_minf(y, y + dy) - 0.2f * l > (float)(vy + (int32_t)cv_h)) return;
    if (full >= 0) poly(p, 6, (uint16_t)full);
    tline(p, 6, 0, c, 1);
    if (l > 9.0f) al(x, y, x + 0.85f * dx, y + 0.85f * dy, c);
}
static float t_vx(float x, float sway, float y) { return x + sway * (y + 60.0f) * (1.0f / 220.0f) * fm_sin_turns(0.09f * tc_ + 0.0031f * y + 0.013f * x); }
static void t_liana(float x, float y0, float y1, float sway, uint16_t c, uint16_t c2)      /* two strands round each other, from y0 down to y1 (world) */
{
    float px = 0, py = 0, qx = 0, y, step = mz_ > 2.0f ? 3.5f : 7.0f; int32_t i = 0;
    if (y1 <= y0 || mx_ + (x - 20.0f) * mz_ > 240.0f || mx_ + (x + 20.0f) * mz_ < 0.0f) return;
    y0 = fm_maxf(y0, step * fm_floorf(((float)vy - my_) / mz_ / step - 1.0f)); y1 = fm_minf(y1, ((float)(vy + (int32_t)cv_h) - my_) / mz_ + step);      /* only what is seen; the knots stay where they are */
    for (y = y0; y < y1 + step; y += step, i++) {
        float Y = fm_minf(y, y1), X = t_vx(x, sway, Y), r = 2.6f * fm_sin_turns(Y * 0.028f); pt_t a = TW(X + r, Y), b = TW(X - r, Y);
        if (i) { if (mz_ > 1.1f) { float w = 2.7f * mz_, m0 = 0.5f * (px + qx), m1 = 0.5f * (a.x + b.x); quad(m0 - w, py, m0 + w, py, m1 + w, a.y, m1 - w, a.y, blend(T_BG, c2, 0.42f)); } tl_(px, py, a.x, a.y, 1, c); al(qx, py, b.x, b.y, c2); }
        px = a.x; py = a.y; qx = b.x;
    }
}
static void t_layer(float par, float step, uint32_t haze, float edge, uint32_t seed, int kind)      /* things at every step of the world, seen at par of the camera's speed; haze: the mist before them (td_), edge: how their edge shines */
{
    int old = tt_ > 216.0f && tt_ < 256.0f;          /* the pyramid stands in another, older forest: tree ferns with scars on their trunks, shoots still rolled up */
    float z = 1.0f + (mz_ - 1.0f) * par, ox = 120.0f - tcx_ * par * z, gy = 84.0f + (160.0f - tcy_) * z; int32_t i, a, b; uint32_t j; uint16_t fill = td_(haze), c = tg_(edge), c2 = tg_(0.55f * edge);
    if (z > 5.0f || (kind != 1 && gy < (float)vy - 4.0f)) return;
    a = (int32_t)fm_floorf((-50.0f * z - ox) / (step * z)); b = (int32_t)fm_floorf((240.0f + 50.0f * z - ox) / (step * z)) + 1;
    for (i = a; i <= b; i++) {
        uint32_t n = seed + (uint32_t)(i + 64) * 7u; float x = ox + ((float)i + 0.7f * (eh(n) - 0.5f)) * step * z, w = (3.0f + 6.0f * eh(n + 1u)) * z, s = fm_sin_turns(0.06f * tc_ + eh(n + 2u));
        if (kind <= 1) {                             /* trunks with roots like walls; the nearer ones carry leaves; high up their crowns */
            float top = 84.0f + (-205.0f - 40.0f * eh(n + 4u) - tcy_) * z, y0 = fm_maxf(top, -40.0f);
            if (kind) w *= 1.25f;
            if (old && y0 < (float)(vy + (int32_t)cv_h) && gy > -40.0f) {
                w *= 0.62f;
                if (x + 3 * w > 0.0f && x - 3 * w < 240.0f) {
                    float y = gy - 9.0f * z; pt_t t[4] = {{x - w, y0}, {x + w, y0}, {x + 1.5f * w, gy}, {x - 1.5f * w, gy}};
                    if (kind) poly(t, 4, fill);
                    al(t[0].x, t[0].y, t[3].x, t[3].y, c); al(t[1].x, t[1].y, t[2].x, t[2].y, c);
                    if (y > 240.0f) y -= 13.0f * z * fm_floorf((y - 240.0f) / (13.0f * z));
                    for (; y > y0 && y > -40.0f; y -= (kind ? 13.0f : 21.0f) * z) { al(x - 1.1f * w, y, x, y + 3.0f * z, c2); al(x, y + 3.0f * z, x + 1.1f * w, y, c2); }
                }
            } else if (y0 < (float)(vy + (int32_t)cv_h) && gy > -40.0f) {
                pt_t t[8] = {{x - w, y0}, {x + w, y0}, {x + 0.9f * w, gy - 34 * z}, {x + 2.8f * w, gy}, {x + 0.8f * w, gy - 7 * z}, {x - 0.6f * w, gy}, {x - 1.0f * w, gy - 9 * z}, {x - 2.9f * w, gy}};
                if (x + 3 * w > 0.0f && x - 3 * w < 240.0f) {
                    if (kind) poly(t, 8, fill);
                    for (j = 1; j < 8u; j++) al(t[j].x, t[j].y, t[(j + 1u) % 8u].x, t[(j + 1u) % 8u].y, c);
                    if (kind) for (j = 0; j < 2u; j++) al(x - 0.3f * w + 0.5f * w * (float)j, y0, x - 0.25f * w + 0.45f * w * (float)j, gy - (30 + 20 * eh(n + j)) * z, c2);
                }
                if (kind) for (j = 0; j < 4u; j++) t_leaf(x + (j & 1u ? w : -w), gy - (52 + 26 * (float)j) * z, (j & 1u ? 0.06f : 0.44f) + 0.02f * s, (20 + 12 * eh(n + 9u + j)) * z, c, fill);
                else { float px = x + w, py = -36.0f, X1 = x + step * z, h = 84.0f + (30.0f - tcy_) * z; if (top < -36.0f) for (j = 1; j <= 5u; j++) { float u = (float)j / 5.0f, X = mixf(x + w, X1, u), Y = h - 110.0f * z + (60.0f + 40.0f * eh(n + 3u)) * z * 4.0f * u * (1.0f - u) * (1.0f + 0.05f * s); if (j > 1u) al(px, py, X, Y, c2); px = X; py = Y; } }
            }
            if (top > -70.0f * z && top < 240.0f + 60.0f * z) for (j = 0; j < 8u; j++) t_leaf(x, top + 4 * z, 0.5f + 0.0715f * (float)j + 0.012f * s, (46 + 30 * eh(n + 20u + j)) * z, c, fill);      /* the crown */
        } else if (kind == 2) {                      /* ferns on the ground */
            if (old && gy < 330.0f) { if (i % 3 == 0) for (j = 0; j < 2u; j++) {      /* shoots, rolled up at their ends */
                float h = (20 + 22 * eh(n + j)) * z, m = j ? 1.0f : -1.0f, X = x + 9.0f * z * m, r = 0.30f * h; pt_t p[14]; uint32_t k; p[0] = P_(X, gy); p[1] = P_(X + 0.10f * h * m, gy - 0.5f * h);
                for (k = 0; k < 12u; k++) { float u = (float)k / 11.0f, yy, xx = pol(m > 0 ? 0.5f + 1.35f * u : 0.0f - 1.35f * u, r * (1.0f - 0.82f * u), &yy); p[k + 2u] = P_(X + 0.14f * h * m + r * m + xx + 1.5f * z * s, gy - h + yy); }
                tline(p, 14, 0, c, 0); } }
            else if (gy < 330.0f) for (j = 0; j < 5u; j++) { float A = 0.60f + 0.075f * (float)j + 0.012f * s, l = (13 + 13 * eh(n + j)) * z, dy, dx = pol(A, l, &dy), ey, ex = pol(A + (j < 2u ? -0.09f : j > 2u ? 0.09f : 0.0f), 0.6f * l, &ey); al(x, gy, x + dx, gy + dy, c); al(x + dx, gy + dy, x + dx + ex, gy + dy + ey, c); }
        } else { float Y = 84.0f + (216.0f - tcy_ * 0.6f - 33.0f) * z; if (Y < 300.0f) for (j = 0; j < 3u; j++) t_leaf(x + 14.0f * ((float)j - 1.0f), Y - (j == 1u ? 0.0f : 6.0f), 0.75f + 0.11f * ((float)j - 1.0f) + 0.015f * s, (40 + 26 * eh(n + j)) * z, c, fill); }      /* close before the camera: black, only their edge shines */
    }
}
static pt_t t_moon(void) { float z = 1.0f + (mz_ - 1.0f) * 0.12f; return P_(120.0f + (105.0f - tcx_ * 0.10f) * z, 84.0f + (-22.0f - (tcy_ - 84.0f) * 0.14f) * z); }
static void t_sky(float a)
{
    uint32_t i; pt_t m = t_moon(); float dy = -0.10f * (tcy_ - 84.0f);
    if (a < 0.02f || tz_ > 6.0f) return;
    for (i = 0; i < 44u; i++) { float x = 240.0f * eh(i + 1200u), y = 250.0f * eh(i + 1260u) - 60.0f + dy, b = a * (0.30f + 0.70f * eh(i + 1300u)) * (0.75f + 0.25f * fm_sin_turns(0.5f * tc_ + eh(i))); y -= y > 214.0f ? 250.0f : 0.0f; al(x, y, x + (i % 9u == 0u ? 1.0f : 0.0f), y, tg_(b)); if (i % 9u == 0u) al(x, y + 1, x + 1, y + 1, tg_(b)); }
    { float r = 25.0f * (1.0f + (mz_ - 1.0f) * 0.12f); uint16_t c = tg_(0.80f * a), d = tg_(0.34f * a);
      if (m.y < -40.0f - r) return;
      disc(m.x, m.y, r, T_BG); tring(m.x, m.y, r, r, 36, 0, 1, c); tring(m.x, m.y, r - 3, r - 3, 32, 0, 0, d); tring(m.x - 8, m.y - 6, 7, 6, 12, 0, 0, d); tring(m.x + 7, m.y + 3, 8, 6, 12, 0, 0, d); tring(m.x - 3, m.y + 13, 5, 3, 9, 0, 0, d); tring(m.x + 9, m.y - 12, 3, 3, 8, 0, 0, d); }
}
static void t_earth(float a)                          /* the ground, and what lies under it */
{
    float gy = TW(0, 160.5f).y; uint32_t i, j; int32_t k, k0;
    if (gy > (float)(vy + (int32_t)cv_h)) return;
    if (gy > (float)vy) tl_(0, gy, 239, gy, 0, tg_(0.75f * a)); if (gy > (float)vy) al(0, gy + 1, 239, gy + 1, tg_(0.35f * a));
    k0 = (int32_t)fm_floorf(tcx_ / 16.0f); for (i = 0; i < 26u; i++) { float x = 16.0f * (float)(k0 + (int32_t)i - 13), y = 164 + 26 * eh((uint32_t)(int32_t)(x + 9000.0f)); pt_t p = TW(x, y), q = TW(x + 3 + 6 * eh((uint32_t)(int32_t)(x + 5000.0f)), y); al(p.x, p.y, q.x, q.y, tg_(0.3f * a)); }
    if (TW(0, 190).y > 240.0f) return;
    for (j = 0; j < 5u; j++) { float px = 0, py = 0, Y0 = 196.0f + 27.0f * (float)j; for (k = 0; k <= 12; k++) { float X = tcx_ + (float)(k - 6) * 22.0f / mz_, Y = Y0 + 5.0f * fm_sin_turns(0.0061f * X + 0.3f * (float)j) + 3.0f * fm_sin_turns(0.017f * X); pt_t p = TW(X, Y); if (k) al(px, py, p.x, p.y, t_on(p.x, p.y, T_FG, 0.20f * a)); px = p.x; py = p.y; } }      /* its layers */
    for (i = 0; i < 26u; i++) { pt_t p = TW(TVX - 130 + 260 * eh(i + 3700u), 186 + 130 * eh(i + 3740u)); float r = (2.0f + 5.0f * eh(i + 3780u)) * mz_; if (p.x > -20 && p.x < 260) tring(p.x, p.y, r * 1.3f, r, 7, eh(i), 0, t_on(p.x, p.y, T_FG, 0.26f * a)); }      /* stones */
    {                                                 /* those who lie here: a skull, a spine with its ribs, a shell older than all of it */
        static const int8_t HD[13][2] = {{-9, -4}, {-6, -11}, {1, -13}, {8, -10}, {10, -3}, {8, 3}, {5, 5}, {5, 11}, {-1, 12}, {-4, 9}, {-7, 8}, {-6, 3}, {-9, 0}};
        pt_t q[13]; uint16_t c = tg_(0.82f * a), d = tg_(0.4f * a); float x = TVX - 46, y = 214;
        for (i = 0; i < 13u; i++) q[i] = TW(x + 1.25f * (float)HD[i][0], y + 1.25f * (float)HD[i][1]);
        poly(q, 13, c); { pt_t e = TW(x - 4, y - 1), f = TW(x + 5, y - 2), g = TW(x, y + 6); toval(e.x, e.y, 3.8f * mz_, 4.2f * mz_, T_BG); toval(f.x, f.y, 3.4f * mz_, 4.0f * mz_, T_BG); tri3(g.x, g.y - 4 * mz_, g.x - 2 * mz_, g.y, g.x + 2 * mz_, g.y, T_BG); }
        for (i = 0; i < 9u; i++) { float u = (float)i, X = x - 22 + 5.5f * u, Y = y + 26 + 6 * fm_sin_turns(0.06f * u); pt_t p = TW(X, Y), r = TW(X - 3, Y + 11), s = TW(X + 2, Y + 17); disc(p.x, p.y, 2.2f * mz_, c); if (i > 1u && i < 8u) { bar_(p.x, p.y, r.x, r.y, 1.6f * mz_, d); bar_(r.x, r.y, s.x, s.y, 1.3f * mz_, d); } }
        { float px = 0, py = 0; pt_t o = TW(TVX + 50, 236); for (i = 0; i <= 40u; i++) { float u = (float)i / 40.0f, R = 17.0f * mz_ * u * u, yy, xx = pol(2.6f * u, R, &yy); if (i) { tl_(px, py, o.x + xx, o.y + yy, 1, c); if (i > 14u && !(i & 1u)) al(o.x + 0.62f * xx, o.y + 0.62f * yy, o.x + xx, o.y + yy, d); } px = o.x + xx; py = o.y + yy; } }
    }
}
static void t_flies(float a)                          /* what glows in the dark and is alive */
{
    uint32_t i; if (a < 0.03f || mz_ > 4.0f) return;
    for (i = 0; i < 22u; i++) { float x = 170.0f * ((float)i - 3.0f) * 0.32f + 26.0f * fm_sin_turns(0.031f * tc_ + eh(i + 40u)), y = 60 + 88 * eh(i + 80u) + 10 * fm_sin_turns(0.047f * tc_ + eh(i + 60u)), g = fm_sin_turns(0.11f * tc_ + eh(i + 20u)); pt_t p = TW(x, y); if (g < 0.1f || p.x < 0 || p.x > 239) continue; if (g > 0.6f) { al(p.x - 1, p.y, p.x + 2, p.y, t_on(p.x, p.y, T_ACC, a * 0.4f * g)); al(p.x, p.y - 1, p.x, p.y + 2, t_on(p.x, p.y, T_ACC, a * 0.4f * g)); } al(p.x, p.y, p.x + 1, p.y, t_on(p.x, p.y, T_ACC, a * g)); }
}
/* ---- the shaman from the side -------------------------------------------------------------------------------------------- */
static void t_ik(float ax, float ay, float bx, float by, float l1, float l2, float side, float *mx, float *my)
{
    float X = bx - ax, Y = by - ay, l = fm_sqrtf(X * X + Y * Y + 0.01f), a, b;
    a = l >= l1 + l2 ? l * l1 / (l1 + l2) : (l1 * l1 - l2 * l2 + l * l) / (2.0f * l);
    b = l1 * l1 - a * a; b = b > 0.0f ? side * fm_sqrtf(b) : 0.0f;
    *mx = ax + (a * X - b * Y) / l; *my = ay + (a * Y + b * X) / l;
}
static struct { float x, go, ph, bob, chop, up, carry, stir, drink, sip, lean, hipy, nx, ny, X0, Y0, c, d, ex, ey, hx, hy, bx, by, mx, my, sx, sy; uint32_t sk; } tf_;      /* where he stands and what he does; his skull (its middle and how it is turned), eye, front hand, back one, mouth, shoulder */
static const int8_t TSK[11][2] = {{-9, 1}, {-9, -5}, {-3, -10}, {5, -9}, {12, -4}, {25, 3}, {28, 7}, {24, 9}, {12, 6}, {3, 6}, {-5, 5}};
static pt_t SK_(float X, float Y) { return P_(tf_.X0 + X * tf_.c - Y * tf_.d, tf_.Y0 + X * tf_.d + Y * tf_.c); }
static const float TCUT[3] = {24, 26, 28};
static float t_go(float t, float a, float b) { float v = t - a, n; if (v <= 0.0f) return 0.0f; n = v < 1.0f ? 0.5f * v * v : v - 0.5f; v = t - (b - 2.0f); if (v > 0.0f) n -= v < 2.0f ? 0.25f * v * v : v - 1.0f; return n; }      /* how many beats' way he has walked, from a to b: he sets off and stops without a jerk */
static float t_x(void) { return 254.0f + 28.0f * (t_go(tt_ + 20.0f, 0, 41) - 39.5f) + 15.1f * t_go(tt_, 31, 42.4f); }      /* (he was under way before the story began: the drop has seen him) */
static float t_chop(void)                             /* 0 the knife is raised, 1 it has struck; it swings back between the blows */
{
    uint32_t i; float v = 0.0f;
    for (i = 0; i < 3u; i++) { float u = tt_ - TCUT[i]; if (u > -0.20f && u < 1.2f) v = u < 0.0f ? 1.0f - pw(-u / 0.20f, 2.0f) : 1.0f - msm((u - 0.25f) / 0.75f); }
    return v;
}
static void t_pose(void)                              /* once a picture, before the camera: it follows him */
{
    float x = tf_.x = t_x(), go = tf_.go = fm_minf(1.0f, tt_ < 25.0f ? 1.0f - tw(18.6f, 20.4f) : tw(31.0f, 32.0f) * (1.0f - tw(40.9f, 42.4f))), a = 0.25f * tc_, tilt;
    tf_.ph = x / 56.0f; tf_.bob = 2.2f * go * fm_fabsf(fm_sin_turns(tf_.ph)) - 1.2f * (1.0f - go) * a_k;
    tf_.chop = t_chop(); tf_.up = tin(20.6f, 22.6f, 29, 30.2f); tf_.carry = tin(29.2f, 31, 43.0f, 44.0f); tf_.stir = tin(55, 57, 70.4f, 71.6f); tf_.drink = tin(71, 73, 84, 86); tf_.sip = tin(74.5f, 77, 84, 86);
    tf_.lean = 5.0f * go + 9.0f * tf_.chop * tf_.up + 7.0f * tin(43.2f, 44.4f, 45.5f, 47) + 4.0f * tf_.stir + 2.0f * tf_.stir * fm_sin_turns(a) - 9.0f * tf_.sip;
    tf_.hipy = 114.0f - tf_.bob + 5.0f * tf_.chop * tf_.up;
    tilt = 0.03f * go - 0.13f * tf_.sip + 0.02f * fm_sin_turns(0.125f * tc_) + 0.05f * tf_.chop * tf_.up;
    tf_.c = fm_sin_turns(tilt + 0.25f); tf_.d = fm_sin_turns(tilt);
    tf_.nx = x + 3.0f + tf_.lean; tf_.ny = tf_.hipy - 37.0f; tf_.X0 = tf_.nx + 5; tf_.Y0 = tf_.ny - 10; tf_.sx = tf_.nx - 1.0f; tf_.sy = tf_.ny + 7.0f;
    { pt_t e = SK_(4.6f, -2.8f), m = SK_(22, 10 + 0.5f + 5.0f * tf_.sip + 2.0f * a_k * (1.0f - go)); tf_.ex = e.x; tf_.ey = e.y; tf_.mx = m.x - 2; tf_.my = m.y - 3; }
    /* where his hands are: walking they swing; the knife; the coil on his shoulder; the staff; the bowl */
    {
        float sw = fm_sin_turns(tf_.ph + 0.25f), hx = tf_.nx + 8 + 9 * sw * go, hy = tf_.ny + 41 - 3 * go, bx = tf_.nx - 2 - 9 * sw * go, by = tf_.ny + 42, c1 = fm_sin_turns(a), c2 = fm_sin_turns(a + 0.25f), th = tin(43.2f, 44.0f, 44.8f, 46.4f), q = tw(73, 75.6f), ch = tf_.chop;
        { float v = 4.0f * ch * (1.0f - ch); hx = mixf(hx, mixf(x - 6, x + 41, ch) + 10 * v, tf_.up); hy = mixf(hy, mixf(64, 97, ch) - 15 * v - 3 * a_k * (1.0f - ch), tf_.up); }
        bx = mixf(bx, x + 26, tf_.up * 0.9f); by = mixf(by, 92, tf_.up * 0.9f);
        hx = mixf(hx, tf_.sx + 15, tf_.carry); hy = mixf(hy, tf_.sy + 2, tf_.carry);
        hx = mixf(hx, x + 40, th); hy = mixf(hy, 70, th); bx = mixf(bx, x + 36, th); by = mixf(by, 78, th);
        hx = mixf(hx, x + 33 + 9 * c1, tf_.stir); hy = mixf(hy, 86 + 3 * c2, tf_.stir); bx = mixf(bx, x + 27 + 8 * c1, tf_.stir); by = mixf(by, 98 + 3 * c2, tf_.stir);
        hx = mixf(hx, mixf(x + 40, tf_.mx + 3, q), tf_.drink); hy = mixf(hy, mixf(122, tf_.my + 5, q), tf_.drink); bx = mixf(bx, mixf(x + 24, tf_.mx - 4, q), tf_.drink); by = mixf(by, mixf(112, tf_.my + 9, q), tf_.drink);
        tf_.hx = hx; tf_.hy = hy; tf_.bx = bx; tf_.by = by;
    }
}
static void t_shaman(void)                            /* into an, by M(): the parts 0 body and skull, 1 antlers, 2 ribs, 3 legs, 4 arms, 5 what he holds */
{
    float x = tf_.x, go = tf_.go, hipy = tf_.hipy, nx = tf_.nx, ny = tf_.ny, shx_ = tf_.sx, shy_ = tf_.sy, up = tf_.up, chop = tf_.chop, stir = tf_.stir, drink = tf_.drink, sip = tf_.sip, hx = tf_.hx, hy = tf_.hy, bx = tf_.bx, by = tf_.by, ex, ey; uint32_t i, j, n0; int s;
    /* flesh, spine */
    SEC(0); mbo(x, hipy - 2, 0.5f * (x + nx) - 1, 0.5f * (hipy + ny), 0, 10, 12, B_FLESH); mbo(0.5f * (x + nx) - 1, 0.5f * (hipy + ny), nx, ny + 5, 0, 12, 9, B_FLESH);
    for (i = 0; i < 9u; i++) { float u = (float)i / 9.0f, v = u + 0.07f, b0 = -4.0f * fm_sin_turns(0.5f * u), b1 = -4.0f * fm_sin_turns(0.5f * v); mbo(mixf(x, nx, u) + b0, mixf(hipy, ny, u), mixf(x, nx, v) + b1, mixf(hipy, ny, v), 3.4f, 0, 0, 0); }
    MS(S_WHITE, 1, M(x - 8, hipy - 5), M(x + 2, hipy - 4), M(x + 7, hipy + 1), M(x + 2, hipy + 7), M(x - 5, hipy + 5))
    /* the skull of a stag from the side, on its neck: a part of its own, near by it is only its outline */
    SEC(6);
    {
        pt_t q[11];
#define SM_(X, Y) M(SK_(X, Y).x, SK_(X, Y).y)
        SEC(7); mbo(nx, ny, tf_.X0 - 4, tf_.Y0 + 3, 3.0f, 6, 6, 0); SEC(6);
        for (i = 0; i < 11u; i++) q[i] = SM_(TSK[i][0], TSK[i][1]);
        tf_.sk = an.ns; shape(S_BONE, q, 11, mz_ > 2.6f ? 2 : 1);
        MS(S_HOLE, 2, SM_(1.4f, -5), SM_(5, -6.4f), SM_(8.4f, -3.6f), SM_(6.6f, 0), SM_(2.4f, 0.2f)) MS(S_HOLE, 1, SM_(20, 3), SM_(24, 5), SM_(21, 6))
        SEC(7);
        { float g = 0.5f + 5.0f * sip + 2.0f * a_k * (1.0f - go); pt_t a = SK_(-3, 6), b = SK_(6, 9 + 0.5f * g), e = SK_(22, 10 + g); mbo(a.x, a.y, b.x, b.y, 2.0f, 0, 0, 0); mbo(b.x, b.y, e.x, e.y, 2.0f, 0, 0, 0); }
        SEC(1); n0 = an.nb;
        for (s = 0; s < 2; s++) {                    /* two antlers, the far one behind */
            static const int8_t A[5][2] = {{-3, -9}, {-10, -18}, {-12, -29}, {-6, -39}, {2, -46}}, T[3][3] = {{1, 0, -24}, {2, -2, -36}, {3, -14, -47}}; float k = s ? 0.95f : 0.87f, o = s ? 0.0f : 5.0f; pt_t a = SK_(-3 + o, -9), b;
            for (i = 1; i < 5u; i++) { b = SK_(-3 + o + (A[i][0] + 3) * k, -9 + (A[i][1] + 9) * k); mbo(a.x, a.y, b.x, b.y, 3.2f - 0.45f * (float)i, 0, 0, s ? B_HORN : B_VEIN); if (i < 4u) { pt_t e = SK_(-3 + o + (T[i - 1u][1] + 3) * k, -9 + (T[i - 1u][2] + 9) * k); mbo(b.x, b.y, e.x, e.y, 1.9f, 0, 0, s ? B_HORN : B_VEIN); } a = b; }
        }
        m_free(n0);
#undef SM_
    }
    /* ribs, from the side: hoops that hang from the spine */
    SEC(2);
    for (i = 0; i < 6u; i++) { static const uint8_t W[6] = {9, 13, 15, 15, 13, 9}; float u = 0.86f - 0.105f * (float)i, X = mixf(x, nx, u) - 4.0f * fm_sin_turns(0.5f * u), Y = mixf(hipy, ny, u), w = (float)W[i] * (1.0f + 0.10f * a_k); MC(2.0f, 1.5f, 0, 0, B_HORN, P_(X, Y), P_(X + 0.7f * w, Y + 1), P_(X + w, Y + 6), P_(X + 0.7f * w, Y + 9)) }
    /* legs: the foot that stands stays where it is, the other swings past it */
    SEC(3);
    for (s = 0; s < 2; s++) {
        float p = frac(tf_.ph + 0.5f * (float)s), fx = p < 0.5f ? 14.0f - 56.0f * p : -14.0f + 28.0f * msm(2.0f * p - 1.0f), fy = p < 0.5f ? 0.0f : 9.0f * fm_sin_turns(p - 0.5f), kx, ky; uint32_t f = s ? 0u : (uint32_t)B_FAR;
        fx = mixf(s ? 10.0f + 3.0f * chop * up : -9.0f, fx, go); fy *= go;
        t_ik(x, hipy + 2, x + fx, 156 - fy, 23, 24, -1.0f, &kx, &ky);
        mbo(x + (s ? 1 : -1), hipy + 2, kx, ky, s ? 3.8f : 2.4f, 6, 4.5f, f); mbo(kx, ky, x + fx, 156 - fy, s ? 3.2f : 2.0f, 4.5f, 2.5f, f); mbo(x + fx - 3, 157 - fy, x + fx + 8, 159 - fy * (p < 0.75f ? 0.7f : 1.0f), s ? 2.6f : 1.8f, 2, 2, f);
    }
    SEC(4);
    t_ik(shx_ - 2, shy_, bx, by, 21, 22, 1.0f, &ex, &ey); mbo(shx_ - 2, shy_, ex, ey, 2.0f, 4, 3, B_FAR); mbo(ex, ey, bx, by, 1.8f, 3, 2, B_FAR);
    t_ik(shx_, shy_, hx, hy, 21, 22, 1.0f, &ex, &ey); mbo(shx_, shy_, ex, ey, 3.4f, 5, 4, B_SPUR); mbo(ex, ey, hx, hy, 2.8f, 4, 2.5f, B_SPUR);
    for (j = 0; j < 2u; j++) for (i = 0; i < 4u; i++) { float X = j ? hx : bx, Y = j ? hy : by, A = 0.05f + 0.07f * ((float)i - 1.5f) + mixf(0.20f, 0.05f, fm_minf(1.0f, up + stir + drink)), dy, dx = pol(A, 7.0f - 0.8f * fm_fabsf((float)i - 1.5f), &dy); mbo(X, Y, X + dx, Y + dy, 1.4f, 0, 0, j ? B_SPUR | B_FREE : B_FAR); }
    SEC(5);
    if (tt_ > 18.0f && tt_ < 31.0f && up > 0.02f) {  /* a knife of bone, curved */
        float A = mixf(0.62f, 1.06f, chop), dy, dx = pol(A, 26.0f * up, &dy), ny2, nx2 = pol(A + 0.25f, 4.0f, &ny2);
        MS(S_WHITE, 3, M(hx - 0.15f * dx, hy - 0.15f * dy), M(hx + 0.35f * dx + nx2, hy + 0.35f * dy + ny2), M(hx + dx, hy + dy), M(hx + 0.45f * dx - 0.2f * nx2, hy + 0.45f * dy - 0.2f * ny2))
    }
    if (stir > 0.02f) { float c1 = fm_sin_turns(0.25f * tc_), c2 = fm_sin_turns(0.25f * tc_ + 0.25f); mbo(hx - 3, hy - 9 * stir, mixf(hx, TPX + 15 * c1, stir), mixf(hy, 132 + 2 * c2, stir), 2.6f, 0, 0, B_FREE); }
    if (drink > 0.05f) { float r = 8.5f * drink, d = -5.0f * sip; MS(S_WHITE, 1, M(hx - r, hy - 4 + d * 0.2f), M(hx + r, hy - 4 - d * 0.6f), M(hx + 0.6f * r, hy + 3), M(hx - 0.5f * r, hy + 4)) }
    /* threads and feathers from his hips */
    for (i = 0; i < 4u; i++) { float X = x - 6 + 4 * (float)i, l = 13 + 5 * eh(i + 1400u), d = -5 * go + 3 * fm_sin_turns(0.5f * tc_ + 0.2f * (float)i) * (0.4f + go); mbo(X, hipy + 4, X + 0.5f * d, hipy + 4 + 0.5f * l, 1.1f, 0, 0, B_VEIN); mbo(X + 0.5f * d, hipy + 4 + 0.5f * l, X + d, hipy + 4 + l, 1.1f, 0, 0, B_VEIN); }
    mcore(nx + 3.0f, ny + 19, 3.0f + 1.4f * a_k);
}
/* his eye, r wide on the stage */
static void t_eye(float x, float y, float r)
{
    float in, look = 0.06f * r * fm_sin_turns(0.06f * tc_), k = a_k;
    if (r < 1.0f) return;
    if (r < 7.0f) { disc(x, y, r, T_ACC); disc(x, y, 0.45f * r, T_BG); return; }
    disc(x, y, r, T_BG); x += look; in = r * (0.52f + 0.05f * k);
    tring(x, y, 0.9f * r, 0.9f * r, 20, 0, 0, T_ACC); toval(x, y, in, in, T_ACC); toval(x, y, 0.5f * in, 0.5f * in, T_BG);
    quad(x - 0.56f * r, y - 0.52f * r, x - 0.42f * r, y - 0.64f * r, x - 0.34f * r, y - 0.58f * r, x - 0.48f * r, y - 0.45f * r, T_FG);      /* the light on it */
}
/* ---- the cauldron and what comes of it --------------------------------------------------------------------------------------- */
static float tbrew_, tsnk_;                          /* how alive the brew is; how high the snakes have risen */
static void t_coil(float x, float y, float r, float turn, uint16_t c)      /* the liana, rolled up */
{
    uint32_t k, i; pt_t m = TW(x, y); if (m.x + 2 * r * mz_ < 0.0f || m.x - 2 * r * mz_ > 240.0f) return;
    toval(m.x, m.y, (r + 1.5f) * mz_, (0.72f * r + 1.5f) * mz_, T_BG);
    for (k = 0; k < 3u; k++) { float px = 0, py = 0, qx = 0, qy = 0; for (i = 0; i <= 26u; i++) { float a = (float)i / 26.0f + turn, R = r - 2.6f * (float)k + 0.3f * fm_sin_turns(5.0f * a), w = R - 1.3f; pt_t p = TW(x + R * fm_sin_turns(a + 0.25f) + (float)k, y + 0.72f * R * fm_sin_turns(a)), q = TW(x + w * fm_sin_turns(a + 0.25f) + (float)k, y + 0.72f * w * fm_sin_turns(a)); if (i) { tl_(px, py, p.x, p.y, 1, c); if (mz_ > 1.3f) al(qx, qy, q.x, q.y, tg_(0.45f)); } px = p.x; py = p.y; qx = q.x; qy = q.y; } }
}
static void t_fire(float a)
{
    uint32_t i, j; static const float W[2] = {1.0f, 0.52f}; pt_t o = TW(TPX, 161);
    if (o.y - 60.0f * mz_ > (float)(vy + (int32_t)cv_h) || o.y < (float)vy) return;
    for (j = 0; j < 2u; j++) for (i = 0; i < 9u; i++) {      /* tongue in tongue: an edge that glows, and in it a white one */
        float u = (float)i - 4.0f, h = (25 - 0.9f * u * u + 12 * eh(i + 1500u)) * (0.72f + 0.28f * fm_sin_turns(1.3f * tc_ + eh(i + 1510u)) + 0.35f * a_k) * (1.0f - 0.42f * (float)j), w = 7.5f * W[j], x = TPX + 10.5f * u, s = 3.0f * fm_sin_turns(0.9f * tc_ + 0.3f * u);
        pt_t p[6] = {TW(x - w, 162), TW(x - 0.8f * w, 162 - 0.4f * h), TW(x + 0.6f * s, 162 - 0.75f * h), TW(x + s, 162 - h), TW(x + 0.9f * w, 162 - 0.45f * h), TW(x + w, 162)};
        if (h > 2.0f) { if (!j) poly(p, 6, ta_(0.16f * a)); tline(p, 6, !j, j ? tg_(0.9f * a) : ta_(0.8f * a), 0); }
    }
    for (i = 0; i < 18u; i++) { float v = frac(0.21f * tc_ * (0.7f + 0.6f * eh(i + 1580u)) + eh(i + 1590u)), x = TPX + 110.0f * (eh(i + 1600u) - 0.5f) + 12 * fm_sin_turns(1.3f * v + eh(i)); pt_t p = TW(x, 158 - 130 * v), q = TW(x + 1.5f * fm_sin_turns(3.0f * v), 155 - 130 * v); al(p.x, p.y, q.x, q.y, t_on(p.x, p.y, v < 0.25f ? T_FG : T_ACC, a * (1.0f - v) * 1.3f)); }      /* sparks */
}
static void t_pot(float a)                            /* the cauldron over its fire, stones round it; what boils in it is alive */
{
    const float X = TPX, Y = TPY; uint32_t i, j; pt_t b[14], c = TW(X, Y); uint16_t w = tg_(a);
    if (c.x < -70.0f * mz_ || c.x > 240.0f + 70.0f * mz_) return;
    t_fire(a);
    for (i = 0; i < 14u; i++) { float s = 0.5f * (float)i / 13.0f, cc = fm_sin_turns(s + 0.25f), ss = fm_sin_turns(s); b[i] = TW(X + (37 + 5 * ss) * cc, Y + 24 * fm_sqrtf(ss)); }
    poly(b, 14, T_BG); for (i = 1; i < 14u; i++) tl_(b[i - 1u].x, b[i - 1u].y, b[i].x, b[i].y, 1, w);
    for (j = 1; j < 3u; j++) for (i = 1; i < 14u; i++) { float f = 1.0f - 0.17f * (float)j; pt_t m = TW(X, Y + 2); al(m.x + (b[i - 1u].x - m.x) * f, m.y + (b[i - 1u].y - m.y) * f, m.x + (b[i].x - m.x) * f, m.y + (b[i].y - m.y) * f, tg_(0.2f * a)); }
    toval(c.x, c.y, 38 * mz_, 5.5f * mz_, T_BG);
    if (tbrew_ > 0.02f) for (j = 0; j < 3u; j++) { float f = 1.0f - 0.28f * (float)j; toval(c.x, c.y, 36 * f * mz_, 4.8f * f * mz_, blend(T_BG, j == 2u ? blend(T_ACC, T_FG, 0.35f) : T_ACC, a * tbrew_ * (0.34f + 0.30f * (float)j + 0.15f * a_k))); }
    tring(c.x, c.y, 38 * mz_, 5.5f * mz_, 28, 0, 1, w);
    if (tbrew_ > 0.02f) {
        for (j = 0; j < 2u; j++) { float r = frac(0.25f * tc_ + 0.5f * (float)j); tring(c.x, c.y, 34 * r * mz_, 4.6f * r * mz_, 20, 0, 0, blend(T_ACC, T_BG, 0.75f * r)); }
        for (i = 0; i < 11u; i++) { float v = frac(0.35f * tc_ + eh(i + 1520u)), x = X + 60.0f * (eh(i + 1530u) - 0.5f); pt_t p = TW(x + 2 * fm_sin_turns(v), Y - 28 * v); disc(p.x, p.y, (0.8f + 1.8f * eh(i + 1540u)) * (1.0f - v) * mz_ + 0.3f, i % 3u ? T_ACC : T_FG); }
    }
    for (i = 0; i < 7u; i++) { float x = X - 57 + 19.0f * (float)i; pt_t p[6]; for (j = 0; j < 6u; j++) { float s = (float)j / 6.0f; p[j] = TW(x + (6.5f + 2 * eh(i * 6u + j)) * fm_sin_turns(s + 0.25f), 162 + 5.0f * fm_sin_turns(s)); } poly(p, 6, td_(6)); tline(p, 6, 0, tg_(0.45f * a), 1); }      /* stones */
}
static float t_snx(float u, float m) { float e = over(u - 0.80f) * 5.0f; return mixf(TPX + m * (4 + 20 * fm_sin_turns(0.5f * fm_minf(1.0f, u))) * fm_sin_turns(1.4f * u * tsnk_ - 0.125f * tc_ + 0.1f), TPX + m * (10.0f + 5.0f * fm_sin_turns(0.0625f * tc_)), e * e * (3.0f - 2.0f * e)); }
static float t_sny(float u) { return 124 - 178 * u * tsnk_; }
static void t_shead(float x, float y, float s, float m, float hc_, float hs_, float gape)      /* a snake's head, looking along (hc_, hs_), its jaw to the side m: bone, seen through */
{
#undef K_
#define K_(X, Y) P_(x + ((X) * hc_ - m * (Y) * hs_) * s, y + ((X) * hs_ + m * (Y) * hc_) * s)
    static const int8_t H[11][2] = {{-11, 0}, {-9, -6}, {-2, -9}, {5, -8}, {12, -5}, {20, -4}, {23, -1}, {21, 2}, {8, 1}, {0, 3}, {-9, 4}}; pt_t p[11], e; uint32_t i;
    if (s < 0.12f) return;
    { pt_t j[6] = {K_(-9, 2), K_(-8, 7 + 2 * gape), K_(6, 6 + 7 * gape), K_(17, 4 + 11 * gape), K_(6, 3 + 6 * gape), K_(-5, 4)}; poly(j, 6, ta_(0.35f)); if (s > 0.5f) tline(j, 6, 1, T_ACC, 1); }
    for (i = 0; i < 11u; i++) p[i] = K_((float)H[i][0], (float)H[i][1]);
    poly(p, 11, s > 0.8f ? ta_(0.22f) : T_ACC); if (s > 0.5f) tline(p, 11, 1, T_ACC, 1);
    if (s > 0.8f) { pt_t f[3] = {K_(17, 0), K_(16.4f, 8), K_(14.5f, 1)}, g[3] = {K_(12, 1), K_(11.4f, 6), K_(10, 1)}; poly(f, 3, T_FG); poly(g, 3, T_FG); for (i = 0; i < 3u; i++) { pt_t a = K_(-8 + 4 * (float)i, 1), b = K_(-6 + 4 * (float)i, -6); al(a.x, a.y, b.x, b.y, ta_(0.5f)); } }
    e = K_(5, -3.4f); disc(e.x, e.y, 2.3f * s + 0.4f, T_BG); disc(e.x, e.y, 1.3f * s, T_FG);
    { pt_t a = K_(12, 4 + 2 * gape), b = K_(27, 5 + 2 * gape), c = K_(32, 2 + 2 * gape), d = K_(32, 8 + 2 * gape); float l = fm_clampf(1.4f * gape - 0.3f, 0.0f, 1.0f); tl_(a.x, a.y, mixf(a.x, b.x, l), mixf(a.y, b.y, l), s > 0.8f, T_FG); if (l > 0.6f) { al(b.x, b.y, c.x, c.y, T_FG); al(b.x, b.y, d.x, d.y, T_FG); } }
}
/* The two snakes run along one way: up out of the pot, winding round one another, and at its top (L of the way) into a ring that touches it there, clockwise. While they
 * are the shaman's they stand in the pot; then they slide on, the one half a ring before the other, until each has the other's tail in its mouth: the ring is closed, and
 * goes on turning. RX, RY, RR: the ring, in the world; tsl_ how far they have slid (0 to 1), tsr_ how far the closed ring has turned */
#define SL_ 178.0f
#define RR_ 60.0f
#define RX_ (TPX + RR_)
#define RY_ (124.0f - SL_)
#define SN_ 40u
static float tsl_, tsr_; static uint8_t tshut_;      /* .. and the ring is closed: the other world is in it */
static pt_t t_sat(float w, float m)                   /* the place w along the way */
{
    float a, k, o, side = m * (10.0f + 5.0f * fm_sin_turns(0.0625f * tc_)), off = msm(1.8f * tsl_ - 0.8f);      /* side by side they come up; as the ring closes they run in one line */
    if (w <= SL_) { float u = w * (1.0f / SL_), e = over(u - 0.80f) * 5.0f; return P_(t_snx(u, m) - side * off * e * e * (3.0f - 2.0f * e), t_sny(u)); }
    a = 0.5f + (w - SL_) * (1.0f / (6.2831853f * RR_)); k = (w - SL_) * (1.0f / 90.0f); o = k < 1.0f ? -side * (1.0f - msm(k)) * (1.0f - off) : 0.0f;
    return P_(RX_ + (RR_ + o) * fm_sin_turns(a + 0.25f), RY_ + (RR_ + o) * fm_sin_turns(a));
}
static float t_sway(float u, uint32_t i)              /* how far along is the place u (0 tail, 1 head) of snake i */
{
    float l = mixf(SL_, 3.14159f * RR_ - 5.0f, tsl_); return u * l + tsl_ * (i ? SL_ : SL_ + 3.14159f * RR_) + 2.0f * 3.14159f * RR_ * tsr_;
}
static void t_snakes(void)
{
    uint32_t j, q; float all = tbrew_, thin = fm_minf(1.0f, 2.0f * tsnk_) * mz_, lo = (float)vy - 8.0f, hi = (float)(vy + (int32_t)cv_h) + 8.0f; pt_t p[2][SN_ + 1u]; int fine = mz_ > 1.2f;
    if (tsnk_ < 0.03f || all < 0.02f) return;
    for (q = 0; q < 2u; q++) for (j = 0; j <= SN_; j++) { pt_t w = t_sat(t_sway((float)j / (float)SN_, q), q ? 1.0f : -1.0f); p[q][j] = TW(w.x, w.y); }
    for (j = 0; j < SN_; j++) for (q = 0; q < 2u; q++) {      /* winding round one another: whichever is behind first */
        float u = (float)j / (float)SN_, v = (float)(j + 1u) / (float)SN_; int back = fm_sin_turns(1.4f * u * tsnk_ - 0.125f * tc_ + 0.35f) > 0.0f; uint32_t n = (q == 0u) == back ? 1u : 0u, far_ = !q && tsl_ < 0.02f; const pt_t *P = p[n];
        float s = far_ ? 0.55f : 1.0f, w0, w1, x0, y0, x1, y1, l; uint16_t c = ta_(all * s * (0.45f + 0.55f * u)); pt_t a = P[j], b = P[j + 1u], z = P[j ? j - 1u : 0u], e = P[j + 2u <= SN_ ? j + 2u : SN_];
        if ((a.y < lo && b.y < lo) || (a.y > hi && b.y > hi) || (a.x < -9.0f && b.x < -9.0f) || (a.x > 249.0f && b.x > 249.0f)) continue;
        w0 = (1.2f + 2.2f * fm_sin_turns(0.42f * u + 0.06f)) * thin; w1 = (1.2f + 2.2f * fm_sin_turns(0.42f * v + 0.06f)) * thin;
        x0 = b.x - z.x; y0 = b.y - z.y; l = w0 / fm_maxf(0.01f, fm_sqrtf(x0 * x0 + y0 * y0)); x0 *= l; y0 *= l; x1 = e.x - a.x; y1 = e.y - a.y; l = w1 / fm_maxf(0.01f, fm_sqrtf(x1 * x1 + y1 * y1)); x1 *= l; y1 *= l;
        quad(a.x + y0, a.y - x0, a.x - y0, a.y + x0, b.x - y1, b.y + x1, b.x + y1, b.y - x1, fine ? ta_(all * 0.20f * s) : c);
        if (fine && tshut_) {                /* the ring is closed: its two edges in pieces of five, that takes a quarter of the room in the list */
            if (j % 5u == 0u) for (l = -1.0f; l < 2.0f; l += 2.0f) { pt_t o[6]; uint32_t i; for (i = 0; i < 6u; i++) { pt_t f = P[j + i], g = P[j + i ? j + i - 1u : 0u], h = P[j + i < SN_ ? j + i + 1u : SN_]; float X = h.x - g.x, Y = h.y - g.y, W = l * (1.2f + 2.2f * fm_sin_turns(0.42f * (float)(j + i) / (float)SN_ + 0.06f)) * thin / fm_maxf(0.01f, fm_sqrtf(X * X + Y * Y)); o[i] = P_(f.x + Y * W, f.y - X * W); } tline(o, 6, 1, c, 0); }
            tl_(a.x + y0, a.y - x0, b.x, b.y, 0, ta_(0.55f)); al(b.x, b.y, a.x - y0, a.y + x0, ta_(0.55f));
        } else if (fine) { tl_(a.x + y0, a.y - x0, b.x + y1, b.y - x1, 1, c); tl_(a.x - y0, a.y + x0, b.x - y1, b.y + x1, 1, c); tl_(a.x + y0, a.y - x0, b.x, b.y, 0, ta_(all * 0.55f * s)); al(b.x, b.y, a.x - y0, a.y + x0, ta_(all * 0.55f * s)); }
    }
    for (q = 0; q < 2u; q++) {                        /* the heads: they look to both sides; running they look ahead; at the end each closes its mouth on a tail */
        float m = q ? 1.0f : -1.0f, k = msm(3.5f * tsl_), c, d, l; pt_t a = p[q][SN_ - 2u], b = p[q][SN_]; c = b.x - a.x; d = b.y - a.y; l = 1.0f / fm_maxf(0.01f, fm_sqrtf(c * c + d * d)); c = mixf(m * 0.80f, c * l, k); d = mixf(-0.60f, d * l, k); l = 1.0f / fm_maxf(0.01f, fm_sqrtf(c * c + d * d)); c *= l; d *= l;
        if (b.y > lo - 30 * mz_ && b.y < hi + 30 * mz_) t_shead(b.x, b.y - 2 * mz_ * (1.0f - k), 0.62f * mz_ * fm_minf(1.0f, 1.6f * tsnk_), m, c, d, mixf(0.25f + 0.75f * a_k, tin(83.2f, 84.4f, 84.7f, 85.1f) * 0.9f + 0.08f, k));
    }
}
static void t_steam(void)                             /* it rises from the pot and becomes two snakes */
{
    uint32_t i, j; float all = tbrew_; pt_t o = TW(TPX, 124);
    if (all < 0.02f || o.x < -60.0f * mz_ || o.x > 240.0f + 60.0f * mz_) return;
    for (i = 0; i < 7u; i++) { float px = 0, py = 0, x0 = TPX + 9.0f * ((float)i - 3.0f), sp = eh(i + 1600u); for (j = 0; j < 12u; j++) { float u = (float)j / 11.0f, y = 124 - 150 * u, x = x0 + (4 + 24 * u) * fm_sin_turns(0.9f * u + sp - 0.16f * tc_); pt_t p = TW(x, y); if (j) al(px, py, p.x, p.y, t_on(p.x, p.y, T_FG, all * 0.42f * (1.0f - u))); px = p.x; py = p.y; } }
    if (tsl_ <= 0.0f) t_snakes();
}
/* ---- under the surface ------------------------------------------------------------------------------------------------------- */
static pt_t t_hel(float u, float m, float w)         /* a place on one of the two strands, u from below upwards */
{
    return P_(120 + m * w * fm_sin_turns(1.1f * u - 0.125f * tc_), 212 - 262 * u);
}
static void t_under(void)                             /* beats 46 to 61, told in pixels of the stage: the coil sinks and unwinds, what was in it stands there alone, and its atoms move apart onto two strands: the snakes */
{
    uint32_t i, j; float t = tt_ - 46.0f, go = (tt_ - 55.0f) * (1.0f / 3.2f), w = 62.0f - 28.0f * tw(56.5f, 60); const uint32_t n = sizeof DMT_B / 2u, na = sizeof DMT_P / 2u; pt_t at[24];
    for (i = 0; i < 9u; i++) {                       /* a few bubbles, at the sides: the middle stays free */
        float d = eh(i + 3300u), v = frac(eh(i + 3340u) + (0.035f + 0.03f * d) * t + 0.10f * tw(57, 61.5f)), x = 120 + (i & 1u ? 1.0f : -1.0f) * (70 + 44 * eh(i + 3380u)) + 5 * fm_sin_turns(1.5f * v + d), y = 214 - 268 * v, r = 2.5f + 6.0f * d;
        tring(x, y, r, r, 16, 0, 0, t_on(x, y, T_ACC, 0.55f + 0.4f * d)); if (r > 4.0f) al(x - 0.6f * r, y - 0.2f * r, x - 0.3f * r, y - 0.6f * r, T_FG);
    }
    { float open = s5((tt_ - 47.6f) / 4.6f), off = s5((tt_ - 49.8f) / 3.0f), px = 0, py = 0; uint32_t from = (uint32_t)(90.0f * off); if (off < 0.99f && tt_ < 54.0f) for (i = from; i <= 90u; i++) { float u = (float)i / 90.0f, a = 2.6f * u * (1.0f - 0.45f * open) + 0.06f * tc_, R = mixf(20.0f + 13.0f * u, 118.0f * u, open), yy, xx = pol(a, R, &yy); xx += 120; yy = 84 - 30 * (1.0f - tw(46, 49)) + 0.86f * yy; if (i > from) tl_(px, py, xx, yy, 1, blend(T_FG, T_ACC, open)); px = xx; py = yy; } }      /* it comes undone from its middle outwards, and its end runs out of the picture */
    { float g_ = s5((tt_ - 50.4f) / 3.4f), turn = 0.10f * fm_sin_turns(0.03f * tc_), c = fm_sin_turns(turn + 0.25f), sn = fm_sin_turns(turn), z = 1.18f + 0.04f * a_k;
        if (g_ <= 0.0f) return;
        for (i = 0; i < na && i < 24u; i++) {
            float X = (float)DMT_P[2u * i] - 24, Y = (float)DMT_P[2u * i + 1u] + 14, k = s5(1.5f * go - 0.5f * (float)i / (float)na); pt_t h = t_hel(0.14f + 0.72f * (float)i / (float)(na - 1u), i & 1u ? 1.0f : -1.0f, w); at[i] = P_(mixf(120 + z * (X * c - Y * sn), h.x, k), mixf(84 + z * (X * sn + Y * c), h.y, k));
        }
        if (go > 0.0f) {                              /* the strands grow out of the middle, up and down; whichever is behind is darker and thinner */
            float len = 0.5f * s5(1.15f * go - 0.10f);
            for (j = 0; j < 2u; j++) { pt_t p = {0, 0}; for (i = 0; i <= 44u && len > 0.01f; i++) { float u = (float)i / 44.0f, v = 0.5f + len * (2.0f * u - 1.0f), m = j ? 1.0f : -1.0f; pt_t q = t_hel(v, m, w); int front = m * fm_sin_turns(1.1f * v - 0.125f * tc_ + 0.25f) > 0.0f; if (i) tl_(p.x, p.y, q.x, q.y, front, front ? T_ACC : ta_(0.5f)); p = q; } }
            for (i = 0; i < 9u; i++) { float v = 0.06f + 0.11f * (float)i; pt_t a = t_hel(v, 1, w), b = t_hel(v, -1, w); float k = s5((len - fm_fabsf(v - 0.5f)) * 9.0f), x = 0.5f * (a.x + b.x); if (k > 0.02f) al(x + (a.x - x) * k, a.y, x + (b.x - x) * k, a.y, ta_(0.35f)); }
        }
        for (i = 0; i < n; i++) {                     /* bond by bond it is there; bond by bond it lets go */
            uint32_t A = DMT_B[2u * i], B = DMT_B[2u * i + 1u] & 63u; float g = fm_clampf(g_ * ((float)n + 3.0f) - (float)i, 0.0f, 1.0f) * (1.0f - s5(2.4f * go - 0.7f * (float)i / (float)n)); pt_t a = at[A], b = at[B], e = P_(mixf(a.x, b.x, g), mixf(a.y, b.y, g)); if (g <= 0.01f) continue;
            tl_(a.x, a.y, e.x, e.y, 1, T_FG); if (DMT_B[2u * i + 1u] & 64u) { float dx = 0.12f * (e.y - a.y), dy = -0.12f * (e.x - a.x); al(a.x + dx, a.y + dy, e.x + dx, e.y + dy, T_FG); }
        }
        for (i = 0; i < na && i < 24u; i++) { float r = (3.2f + 1.2f * a_k) * s5(g_ * ((float)na + 2.0f) * 0.5f - 0.45f * (float)i) * (1.0f - 0.35f * tw(57, 59)); if (r > 0.5f) disc(at[i].x, at[i].y, r, T_ACC); }
    }
}
/* the waterline, y of the stage, in waves */
static void t_water(float y) { uint32_t i, k; for (k = 0; k < 3u; k++) { float px = 0, py = 0; for (i = 0; i <= 24u; i++) { float x = 10.0f * (float)i, Y = y + 2.0f * (float)k + (2.0f + 1.5f * (float)k) * fm_sin_turns(0.011f * x + 0.4f * tc_ + 0.2f * (float)k); if (i) { tl_(px, py, x, Y, 0, k ? ta_(0.8f - 0.25f * (float)k) : T_FG); if (!k) al(px, py + 1, x, Y + 1, T_ACC); } px = x; py = Y; } } }
static void t_core(float x, float y, float r)        /* a heart as large as the picture: it glows from within, and its rings are the wave */
{
    uint32_t i, n; float R = 1.35f * r;
    toval(x, y, R, R, ta_(0.20f)); toval(x, y, 0.80f * R, 0.80f * R, ta_(0.32f)); toval(x, y, 0.58f * R, 0.58f * R, ta_(0.50f)); toval(x, y, (0.36f + 0.05f * a_k) * R, (0.36f + 0.05f * a_k) * R, T_ACC); toval(x, y, (0.18f + 0.06f * a_k) * R, (0.18f + 0.06f * a_k) * R, blend(T_ACC, T_FG, 0.75f));
    for (n = 0; n < 3u; n++) { float z = R * (1.0f - 0.21f * (float)n), px = 0, py = 0; for (i = 0; i <= 32u; i++) { float a = (float)(i & 31u) / 32.0f, q = z * (1.0f + 0.10f * awave(n, (i & 31u) * 2u)), X = x + q * fm_sin_turns(a), Y = y + q * fm_sin_turns(a + 0.25f); if (i) tl_(px, py, X, Y, r > 14.0f, T_ACC); px = X; py = Y; } }
}
/* ---- the other side ------------------------------------------------------------------------------------------------------------ */
static void t_dream(float a, float in)                 /* stars within stars that come towards him; in 1: they are drawn back in */
{
    uint32_t i, j; float f = 0.125f * tc_ * (1.0f - 2.0f * in);
    if (a < 0.02f) return;
    for (i = 0; i < 6u && in < 0.98f; i++) {
        float v = frac(((float)i + f) / 6.0f + 8.0f), r = 9.0f * fm_exp2f(4.6f * v), px = 0, py = 0, b = a * (1.0f - in) * fm_minf(1.0f, 4.0f * v) * (1.0f - v * v), tn = (i & 1u ? 0.012f : -0.012f) * tt_; const uint32_t n = 24;
        for (j = 0; j <= n; j++) { float s = (float)j / (float)n + tn, R = r * (j & 1u ? 0.80f - 0.08f * a_k : 1.0f + 0.05f * a_k), y, x = pol(s, R, &y); x += 120; y = 84 + 0.96f * y; if (j) al(px, py, x, y, t_on(x, y, (i + (uint32_t)(int32_t)fm_floorf(0.25f * tc_)) % 6u == 0u ? T_ACC : T_FG, 0.45f * b)); px = x; py = y; }
    }
    for (i = 0; i < 32u; i++) { float v = frac(eh(i + 1700u) + 0.11f * tc_ * (1.0f - 2.0f * in) * (0.6f + eh(i + 1750u)) + 64.0f), r = 14 + 170 * v * v, r2 = r + 1.5f + 9 * v * v * (1.0f - in), s = eh(i + 1800u) + 0.05f * v * fm_sin_turns(0.01f * tc_), y0, x0 = pol(s, r, &y0), y1, x1 = pol(s, r2, &y1); tl_(120 + x0, 84 + y0, 120 + x1, 84 + y1, v > 0.6f, t_on(120 + x0, 84 + y0, i % 5u ? T_FG : T_ACC, a * fm_minf(0.9f, 2.0f * v))); }
}
/* the wheel of days: twenty faces in a ring, numbers of dots and bars, the rays; and the feathered snake that carries it. z: its size, 1: the hub is 125 wide */
static float twx_ = 120.0f, twy_ = 84.0f, twq_ = 1.0f;      /* where its hub is, and how far it leans (1: it does not) */
static void t_wheel(float z)
{
    uint32_t i, j; const float X = twx_, Y = twy_; float t1 = 0.0035f * tc_, t2 = -0.005f * tc_; uint16_t w = T_FG, d = tg_(0.45f);
    if (z > 1.75f) return;
#define OFF_(A, R, D) (Y + (R) * z * twq_ * fm_sin_turns(A) + (D) * z < (float)vy || Y + (R) * z * twq_ * fm_sin_turns(A) - (D) * z > (float)(vy + (int32_t)cv_h))
#define PO(A, R) P_(X + (R) * z * fm_sin_turns((A) + 0.25f), Y + (R) * z * twq_ * fm_sin_turns(A))
    tring(X, Y, 122 * z, 122 * z * twq_, 48, 0, 1, w); if (z > 0.1f) { tring(X, Y, 127 * z, 127 * z * twq_, 48, 0, 0, d); tring(X, Y, 168 * z, 168 * z * twq_, 60, 0, 1, w); tring(X, Y, 194 * z, 194 * z * twq_, 60, 0, 0, w); }
    for (i = 0; i < 20u && z > 0.1f; i++) {
        float a = (float)i / 20.0f + t1; pt_t p, q; if (OFF_(a + 0.025f, 147, 34)) continue; p = PO(a, 129); q = PO(a, 166); int hit = playing && (uint32_t)(int32_t)tc_ % 20u == i;
        tl_(p.x, p.y, q.x, q.y, 0, w);
        if (z > 0.2f) {                               /* a face: a brow, eyes, a mouth, each its own way */
            float m = a + 0.025f; uint32_t kind = (i * 7u) % 5u, q_; uint16_t on = hit ? T_ACC : w;
#define BX(DA, R0, R1, C, FULL) { pt_t f_[8] = {PO(m - (DA), (R0) + 3), PO(m - 0.7f * (DA), (R0)), PO(m + 0.7f * (DA), (R0)), PO(m + (DA), (R0) + 3), PO(m + (DA), (R1) - 3), PO(m + 0.7f * (DA), (R1)), PO(m - 0.7f * (DA), (R1)), PO(m - (DA), (R1) - 3)}; if (FULL) poly(f_, 8, C); else tline(f_, 8, 0, C, 1); }
#define LN_(A0, R0, A1, R1, C) { pt_t u_ = PO(m + (A0), R0), v_ = PO(m + (A1), R1); tl_(u_.x, u_.y, v_.x, v_.y, z > 0.5f, C); }
            BX(0.0190f, 134, 161, on, 0) if (z > 0.5f) BX(0.0175f, 135.5f, 159.5f, on, 0)
            if (kind == 0u) { BX(0.0115f, 140, 155, on, 0) BX(0.0060f, 144, 151, on, 1) }      /* a house in a house */
            else if (kind == 1u) { for (q_ = 0; q_ < 3u; q_++) LN_(-0.012f, 141 + 6.5f * (float)q_, 0.012f, 141 + 6.5f * (float)q_, on) LN_(0, 141, 0, 154, on) }
            else if (kind == 2u) { LN_(-0.012f, 140, 0.012f, 155, on) LN_(0.012f, 140, -0.012f, 155, on) BX(0.0045f, 145, 150, on, 1) }
            else if (kind == 3u) { LN_(-0.011f, 140, -0.011f, 155, on) LN_(-0.011f, 155, 0.011f, 155, on) LN_(0.011f, 155, 0.011f, 144, on) LN_(0.011f, 144, -0.003f, 144, on) LN_(-0.003f, 144, -0.003f, 150, on) }      /* a step that turns in on itself */
            else { for (q_ = 0; q_ < 4u; q_++) LN_(-0.012f + 0.008f * (float)q_, 140, -0.012f + 0.008f * (float)q_, q_ & 1u ? 149.0f : 155.0f, on) }
#undef LN_
#undef BX
        }
    }
    for (i = 0; i < 26u && z > 0.16f; i++) { uint32_t n = 1u + i % 13u; float a = (float)i / 26.0f + t2; if (OFF_(a, 180, 18)) continue; for (j = 0; j < n / 5u; j++) { pt_t p = PO(a - 0.010f, 174 + 5 * (float)j), q = PO(a + 0.010f, 174 + 5 * (float)j); tl_(p.x, p.y, q.x, q.y, 1, w); } for (j = 0; j < n % 5u; j++) { pt_t p = PO(a + 0.0075f * ((float)j - 0.5f * (float)(n % 5u - 1u)), 188); disc(p.x, p.y, 1.8f * z + 0.4f, w); } }
    for (i = 0; i < 16u; i++) { float a = (float)i / 16.0f + t1; if (OFF_(a, 214, 44)) continue; pt_t p[3] = {PO(a - 0.022f, 196), PO(a, i & 1u ? 222.0f + 10 * a_k : 240.0f + 14 * a_k), PO(a + 0.022f, 196)}; poly(p, 3, i & 1u ? w : td_(5)); if (!(i & 1u)) tline(p, 3, 0, T_ACC, 1); }
    if (z < 0.75f && tt_ > 100.0f) for (i = 0; i < 52u; i++) {        /* the two snakes round all of it, each with the other's tail in its mouth, their feathers in the wind of its flight */
        float u = (float)i / 52.0f, e_ = (float)(i % 26u) / 26.0f, a = (i < 26u ? 0.0f : 0.5f) + 0.485f * e_ - 0.011f * tc_, b = a + 0.485f / 26.0f, r = 262 + 7 * fm_sin_turns(6 * u + 0.2f * tc_), r1 = 262 + 7 * fm_sin_turns(6 * (u + 1.0f / 52.0f) + 0.2f * tc_), wd = 9.0f * fm_minf(1.0f, 5.0f * e_ + 0.15f), y0 = 1.0f; if (OFF_(a, 262, 46)) continue; pt_t p = PO(a, r - wd), q = PO(a, r + wd), s = PO(b, r1 + wd), v = PO(b, r1 - wd), f = PO(a - 0.018f, r + wd + 13 * y0), g = PO(a - 0.018f, r - wd - 9);
        quad(p.x, p.y, q.x, q.y, s.x, s.y, v.x, v.y, i & 1u ? ta_(0.75f) : ta_(0.45f)); if (z > 0.14f) { al(q.x, q.y, f.x, f.y, T_ACC); al(p.x, p.y, g.x, g.y, T_ACC); }
        if (i % 26u == 25u && z > 0.1f) { pt_t o = PO(b + 0.01f, r1), n = PO(b + 0.045f, r1 + 6), k = PO(b + 0.05f, r1 - 10), e = PO(b + 0.012f, r1 + 5); quad(s.x, s.y, n.x, n.y, o.x, o.y, v.x, v.y, T_ACC); tri3(v.x, v.y, k.x, k.y, o.x, o.y, T_ACC); disc(e.x, e.y, 3.2f * z, T_BG); }
    }
#undef PO
#undef OFF_
}
/* ---- where everything is at this beat ------------------------------------------------------------------------------------------ */
static struct { float x, y, r, turn; int on; } tk_;   /* the coil */
static struct { float sx, sy, ty, tx, dx, dy, dr; int seed; } tv_;      /* the seed; the tip of what grows of it; the drop on its last leaf */
static void t_things(void)
{
    float f, a, X = tf_.sx + 6, Y = tf_.sy + 6;
    tk_.on = tt_ > 28.4f && tt_ < 46.1f; tk_.r = 11; tk_.turn = 0.05f * tc_;
    if (tt_ < 31.2f) { f = tw(28.6f, 31.0f); tk_.x = mixf(290, X, f); tk_.y = mixf(128, Y, f) - 52.0f * 4.0f * f * (1.0f - f); tk_.r = mixf(19, 11, f); tk_.turn -= 2.0f * (1.0f - f) * (1.0f - f); }
    else {
        a = tw(43.2f, 44.1f); X = mixf(X, tf_.hx, a); Y = mixf(Y, tf_.hy - 4, a);
        f = fm_clampf((tt_ - 44.4f) / 1.6f, 0.0f, 1.0f); tk_.x = mixf(X, TPX, f); tk_.y = mixf(Y, TPY + 2, f) - 66.0f * 4.0f * 0.5f * f * (1.0f - f); tk_.turn += 1.4f * f;
    }
    tbrew_ = tt_ < 118.0f ? tw(45.8f, 50) : 0.0f; tsnk_ = tw(56, 70);
    { float u = fm_clampf((tt_ - 77.6f) / 7.4f, 0.0f, 1.0f), v = fm_maxf(0.0f, tt_ - 83.4f); tsl_ = tt_ < 100.0f ? 0.35f * u * u + 0.65f * msm(u) : 0.0f; if (u >= 1.0f && tt_ < 100.0f) tsl_ = 1.0f; tsr_ = 0.018f * (v < 2.0f ? 0.25f * v * v : v - 1.0f); }
    /* the end of the round */
    { float u = fm_clampf((tt_ - 122.4f) / 3.6f, 0.0f, 1.0f), v = fm_clampf((tt_ - 126.0f) / 3.0f, 0.0f, 1.0f); v = 1.0f - v; tv_.sx = TVX; tv_.sy = tt_ < 126.0f ? mixf(-330, 160, u * u) : 160 + 102.0f * (1.0f - v * v * v); tv_.seed = tt_ > 118.0f && tt_ < 134.0f; }
    { float u = fm_clampf((tt_ - 130.6f) / 15.6f, 0.0f, 1.0f); tv_.ty = tt_ < 120.0f ? -262.0f : 262.0f - 524.0f * mixf(u, msm(u), 0.75f); tv_.tx = t_vx(TVX, 5, tv_.ty); }
    { float g = tw(144.5f, 148.5f), dy, dx = pol(0.055f + 0.006f * fm_sin_turns(0.11f * tc_), 40.0f, &dy); tv_.dr = 5.0f * tw(146.5f, 150.0f); tv_.dx = tv_.tx + dx * g; tv_.dy = tv_.ty + dy * g + 0.8f * tv_.dr; }
}
enum { TO_AT, TO_EYE, TO_MAN, TO_CUT, TO_COIL, TO_SNAKE, TO_MOUTH, TO_SEED, TO_TIP, TO_DROP, TO_CLIMB, TO_HEAD, TO_TRIP, TO_RING };
static float tclx_, tcly_, thx_, thy_, ttx_, tty_;                /* he who climbs the pyramid; the head of him who dances (tale2.h) */
typedef struct { float t; uint8_t to; int16_t dx, dy; float z, flow; } tkey_t;      /* at this beat the camera looks at that, so near; flow: does it go on (1) or rest there (0) */
static pt_t t_to(const tkey_t *k)
{
    float x = 0, y = 0;
    switch (k->to) {
    case TO_EYE: x = tf_.ex; y = tf_.ey; break; case TO_MAN: x = tf_.x; break; case TO_CUT: x = 292; y = 97; break; case TO_COIL: x = tk_.x; y = tk_.y; break;
    case TO_SNAKE: x = TPX; y = t_sny(1.0f); break; case TO_MOUTH: x = tf_.mx; y = tf_.my; break; case TO_SEED: x = tv_.sx; y = tv_.sy; break; case TO_TIP: x = tv_.tx; y = tv_.ty; break; case TO_DROP: x = tv_.dx; y = tv_.dy; break;
    case TO_RING: x = RX_; y = RY_; break; case TO_CLIMB: x = tclx_; y = tcly_; break; case TO_HEAD: x = thx_; y = thy_; break; case TO_TRIP: x = ttx_; y = tty_; break;
    default: break;
    }
    return P_(x + (float)k->dx, y + (float)k->dy);
}
static const tkey_t TK1[] = {{8, TO_MAN, 14, 82, 1.36f, 0.4f}, {17.6f, TO_MAN, 26, 84, 0.94f, 0.6f}, {21, TO_MAN, 24, 88, 1.15f, 0.8f}, {24, TO_CUT, -12, -10, 1.9f, 0.3f}, {28.3f, TO_CUT, -12, -8, 2.15f, 0.2f}, {30, TO_COIL, 0, 0, 2.1f, 0.8f},
    {35, TO_MAN, 20, 84, 1.0f, 0.6f}, {40, TO_AT, 383, 66, 0.80f, 0.4f}, {43.6f, TO_AT, 425, 88, 1.10f, 0.8f}, {45.2f, TO_COIL, 0, 4, 1.8f, 1}, {47.8f, TO_AT, 443, 126, 5.0f, 1},
    {58, TO_AT, 443, 122, 3.6f, 0.5f}, {60.6f, TO_AT, 443, 96, 2.0f, 0.8f}, {64, TO_SNAKE, 0, 4, 2.3f, 0.8f}, {67.2f, TO_SNAKE, 0, 6, 2.5f, 0.3f}, {71.6f, TO_AT, 425, 58, 0.86f, 0.3f}, {75, TO_MAN, 24, 74, 1.42f, 0.5f}, {77.4f, TO_MAN, 30, 64, 1.30f, 0.6f}, {83.6f, TO_RING, 0, 0, 1.36f, 0.4f}, {86.4f, TO_RING, 0, 0, 1.62f, 0.7f}, {91.5f, TO_RING, 0, 0, 4.45f, 0.25f}},
    TK2[] = {{110, TO_AT, 60, -330, 1, 0}, {122.2f, TO_SEED, 0, 0, 1, 0}, {126, TO_SEED, 0, -26, 1.15f, 1}, {129.5f, TO_SEED, 0, -8, 2.0f, 0.2f}, {131.6f, TO_SEED, 0, -12, 2.2f, 0.5f}, {135, TO_TIP, 0, 10, 1.7f, 1}, {144.5f, TO_TIP, 8, 10, 1.2f, 0.7f}, {149, TO_DROP, 0, 0, 1.8f, 0.8f}, {159.2f, TO_DROP, 0, 0, 36, 0.3f}, {160, TO_DROP, 0, 0, 36, 0}},
    TK3[] = {{91.5f, TO_AT, 0, 0, 1.019f, 0.2f}, {106, TO_AT, 0, 0, 1.0f, 0.1f}, {114, TO_AT, 0, 0, 0.42f, 0.35f}, {117, TO_AT, 0, 0, 0.30f, 0.8f}, {122.2f, TO_AT, 0, 0, 0.008f, 0.4f}};
static float t_cam(const tkey_t *k, uint32_t n, pt_t *at)      /* how near; and what is in the middle. Near and far are steps of the logarithm, and what is looked at moves by 1 / z: so a point that both ends share stands still on the screen all the way */
{
    uint32_t i; float u, u2, u3, e, m0, m1, z, w; pt_t a, b;
    for (i = 1; i + 1u < n && tt_ > k[i].t; i++) {}
    u = fm_clampf((tt_ - k[i - 1u].t) / (k[i].t - k[i - 1u].t), 0.0f, 1.0f); m0 = k[i - 1u].flow; m1 = k[i].flow; u2 = u * u; u3 = u2 * u;
    e = (u3 - 2 * u2 + u) * m0 + (3 * u2 - 2 * u3) + (u3 - u2) * m1;
    z = k[i - 1u].z * fm_exp2f(e * fm_log2f(k[i].z / k[i - 1u].z)); w = 1.0f / k[i].z - 1.0f / k[i - 1u].z; w = fm_fabsf(w) < 0.04f ? e : mixf(e, (1.0f / z - 1.0f / k[i - 1u].z) / w, fm_clampf(8.0f * fm_fabsf(w) - 0.32f, 0.0f, 1.0f));
    a = t_to(&k[i - 1u]); b = t_to(&k[i]); *at = P_(mixf(a.x, b.x, w), mixf(a.y, b.y, w));
    return z;
}
static void t_shake(void)                             /* it is shaken by each blow */
{
    static const float H[5] = {24, 26, 28, 46, 126}, A[5] = {2.4f, 2.6f, 4.0f, 3.0f, 6.0f}; uint32_t i; float s = 0; for (i = 0; i < 5u; i++) s += A[i] * tb(H[i], 0.16f);
    mx_ += s * fm_sin_turns(tc_ * 5.3f); my_ += s * fm_sin_turns(tc_ * 4.1f + 0.3f);
}
/* ---- the worlds, each with its light ------------------------------------------------------------------------------------------- */
enum { W_J, W_UNDER, W_OTHER, W_NONE };
static struct { uint8_t a, b, how; float line, wx, wy, wr, z[2], x[2], y[2]; } ts_;      /* the world we are in; the one that opens in it; how: 1 a round window, 2 b lies under the waterline, 3 over it; the cameras of both */
static float tj_;                                     /* how much of the jungle there is */
static void t_jungle_light(uint32_t which)
{
    float fl = 0.86f + 0.14f * fm_sin_turns(0.73f * tc_) * fm_sin_turns(1.31f * tc_) + 0.12f * a_k, z = fm_minf(mz_, 3.0f); pt_t p = TW(TPX, 156);
    t_dark(which);
    if (tt_ > 30.0f && tt_ < 92.0f) t_lamp(p.x, p.y, 66 * z, 24 * z, 0.24f * fl, T_ACC);
    if (tbrew_ > 0.02f) { p = TW(TPX, 122); t_lamp(p.x, p.y, 52 * z, 24 * z, (0.42f + 0.22f * a_k) * tbrew_, T_ACC); if (tsnk_ > 0.05f) { uint32_t i; for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f; { pt_t h = t_sat(t_sway(1.0f, i), m); float k = 1.0f - tsl_; p = TW(h.x + 6 * m * k, h.y - 4 * k); } t_lamp(p.x, p.y, 25 * z, 25 * z, (0.34f + 0.16f * a_k) * tsnk_, T_ACC); } } }
    { float s = tin(24, 24.2f, 29.5f, 33); if (s > 0.02f) { p = TW(292, 97); t_lamp(p.x, p.y, 19 * z, 19 * z, s * (0.25f + 0.5f * (tb(24, 0.4f) + tb(26, 0.4f) + tb(28, 0.5f))), T_ACC); } }
    if (tt_ > 118.0f) {
        if (tv_.seed) { p = TW(tv_.sx, tv_.sy); t_lamp(p.x, p.y, 26 * z, 26 * z, (0.50f + 0.25f * a_k) * tw(119, 121) * (1.0f - tw(130, 133)), T_ACC); }
        if (tt_ > 130.0f) { p = TW(tv_.tx, tv_.ty); t_lamp(p.x, p.y, 27 * z, 27 * z, (0.42f + 0.25f * a_k) * tw(130, 132) * (1.0f - 0.6f * tw(147, 152)), T_ACC); }
    } else if (mz_ > 1.5f && tt_ < 78.0f) { p = TW(tf_.ex, tf_.ey); t_lamp(p.x, p.y, 4.6f * fm_minf(mz_, 30.0f), 4.6f * fm_minf(mz_, 30.0f), 0.62f * fm_clampf(mz_ - 1.5f, 0.0f, 1.0f) * (1.0f + 0.3f * a_k), T_ACC); }
    if (tt_ > 74.0f && tt_ < 84.0f) { p = TW(tf_.mx, tf_.my); t_lamp(p.x, p.y, 15 * z, 15 * z, 0.6f * tin(75, 76.5f, 78, 80), T_ACC); }
}
static void t_colours(void)
{
    uint32_t i;
    for (i = 0; i < 24u; i++) { mc_[i] = T_FG; ml_[i] = tg_(0.42f); }
}
static void t_jungle_back(uint32_t which)
{
    uint32_t i; float j = tj_;
    (void)which;
    { int32_t g = (int32_t)TW(0, 160).y; t_put(TO_ROWS, -999, g < 999 ? g : 999, 1); t_sky(j); t_put(TO_ROWS, -999, 999, 1); }
    if (tt_ > 222.0f && tt_ < 256.0f && mz_ < 5.0f) {      /* far behind, two mountains of fire that sleep */
        static const int16_t V[2][6][2] = {{{-150, 160}, {-52, 66}, {-38, 58}, {-30, 62}, {-18, 57}, {24, 160}}, {{116, 160}, {148, 92}, {158, 88}, {168, 91}, {176, 90}, {290, 160}}}; pt_t p[6]; uint32_t k; float z = 1.0f + (mz_ - 1.0f) * 0.2f;
        for (i = 2; i-- > 0u; ) { for (k = 0; k < 6u; k++) p[k] = P_(120.0f + ((float)V[i][k][0] - 0.2f * (tcx_ - 60.0f)) * z - 60.0f, 84.0f + ((float)V[i][k][1] - tcy_) * z); poly(p, 6, T_BG); tline(p, 6, 0, tg_(0.36f * tw(222, 226)), 0); }
    }
    if (mz_ < 5.0f && j > 0.02f) {
        t_layer(0.35f, 92, 0, 0.17f * j, 2000, 0); t_layer(0.65f, 118, 0, 0.40f * j, 2600, 1);
        t_earth(j);
        for (i = 0; i < 5u; i++) { static const int16_t A[5][2] = {{150, 70}, {204, 96}, {350, 60}, {560, 104}, {620, 78}}; t_liana(A[i][0], -230, A[i][1], 9, tg_(0.55f * j), tg_(0.28f * j)); }
    }
}
static void t_vine(int grown)                          /* what grew of the seed */
{
    float a = tj_, y0 = grown ? -262.0f : tv_.ty; uint32_t i; const float s = 5;
    if (!grown && tt_ < 130.6f) return;
    t_liana(TVX, y0, grown ? 160 : 262, s, blend(T_BG, grown ? T_FG : blend(T_FG, T_ACC, 0.35f), a), ta_(0.6f * a));
    for (i = 0; i < 15u; i++) { float y = 128.0f - 27.0f * (float)i, o = fm_clampf((y - y0) / 34.0f, 0.0f, 1.0f); pt_t p = TW(t_vx(TVX, s, y) + (i & 1u ? 3 : -3), y); if (o > 0.05f && p.x > -60.0f && p.x < 300.0f) t_leaf(p.x, p.y, (i & 1u ? 0.94f : 0.56f) + 0.02f * fm_sin_turns(0.1f * tc_), 19 * o * mz_, ta_(a), (int32_t)ta_(0.14f * a)); }
    if (!grown) {
        if (tt_ > 129.5f) for (i = 0; i < 7u; i++) {      /* roots: down from the seed, each its own way */
            float g = tw(130.0f + 0.3f * (float)i, 134.5f), A = 0.12f + 0.045f * (float)i, X = TVX, Y = 262; uint32_t k; pt_t p = TW(X, Y), q; for (k = 0; k < 6u; k++) { float l = 11.0f * g * (1.0f - 0.1f * (float)k), dy; X += pol(A + 0.05f * fm_sin_turns(eh(i * 7u + k)), l, &dy); Y += dy; q = TW(X, Y); tl_(p.x, p.y, q.x, q.y, k < 3u, blend(T_BG, blend(T_FG, T_ACC, 0.5f), a * (1.0f - 0.1f * (float)k))); p = q; } }
        if (tt_ > 144.5f) { float g = tw(144.5f, 148.5f), dy, dx = pol(0.055f + 0.006f * fm_sin_turns(0.11f * tc_), 40.0f * g, &dy); pt_t p = TW(tv_.tx, tv_.ty); (void)dx; t_leaf(p.x, p.y, 0.42f, 26 * g * mz_, T_ACC, (int32_t)ta_(0.14f)); if (mz_ < 16.0f) t_leaf(p.x, p.y, 0.055f + 0.006f * fm_sin_turns(0.11f * tc_), 40 * g * mz_, T_ACC, (int32_t)ta_(0.14f)); }
    }
}
static void t_man(int flesh)
{
    pt_t e;
    if (flesh && mz_ < 3.4f) { t_put(TO_FLESH, mz_ < 1.6f ? (int32_t)fm_minf(990.0f, a_age[0] * 620.0f) : 990, (int32_t)(100.0f * tw(8.2f, 11)), 4); }
    m_parts();
    e = TW(tf_.ex, tf_.ey); t_eye(e.x, e.y, mz_ < 2.0f ? 1.5f * mz_ : mixf(1.5f, 3.0f, msm((mz_ - 2.0f) / 6.0f)) * mz_);
    if (mz_ < 6.0f) an_core(T_ACC);
}
static void t_jungle(uint32_t which)
{
    uint32_t i;
    t_jungle_back(which);
    if (tj_ < 0.02f) return;
    if (ts_.a == W_J && ts_.b == W_OTHER) { t_flies(tj_); return; }      /* through the ring: only the trees are still there */
    if (tt_ < 100.0f) {                               /* the whole of the ritual */
        t_vine(1);
        if (tt_ < 47.0f || mz_ < 2.0f) { float lx = 292.0f, jolt = 5 * tb(24, 0.3f) + 6 * tb(26, 0.3f) + 9 * tb(28, 0.5f); int cut = tt_ >= 28.0f; lx += jolt * fm_sin_turns(1.7f * tc_);
          t_liana(lx, -230, cut ? 95 : 158, 4 + jolt, T_FG, tg_(0.6f));
          if (tt_ >= 24.0f && !cut) { pt_t a = TW(t_vx(lx, 4 + jolt, 97) - 4, 95), b = TW(t_vx(lx, 4 + jolt, 97) + (tt_ < 26.0f ? -0.5f : 2.0f), 99); bar_(a.x, a.y, b.x, b.y, 2.2f * mz_, T_BG); bar_(a.x, a.y + 1.6f * mz_, b.x, b.y + 1.6f * mz_, 0.9f * mz_, T_ACC); }      /* the notch: deeper with each blow, green in it */
          if (cut) { pt_t a = TW(t_vx(lx, 4 + jolt, 95), 96); float g = 1.0f - tw(33, 36); toval(a.x, a.y, 3.2f * mz_, 1.6f * mz_, ta_(g)); for (i = 0; i < 3u; i++) { float v = frac(0.5f * tc_ + 0.33f * (float)i); pt_t d = TW(t_vx(lx, 4, 95) + (float)i - 1, 97 + 30 * v * v); disc(d.x, d.y, 1.1f * mz_, ta_(g * (1.0f - v))); } } }
        if (tt_ > 30.0f) { t_steam(); t_pot(1.0f); }
        if (tk_.on && tt_ < 31.2f) t_coil(tk_.x, tk_.y, tk_.r, tk_.turn, T_FG);
        t_man(!which);
        if (tsl_ > 0.0f) t_snakes();      /* out of the pot they are before him */
        if (tk_.on && tt_ >= 31.2f) t_coil(tk_.x, tk_.y, tk_.r, tk_.turn, T_FG);
        if (tt_ > 74.0f) { float v = tin(75, 76, 77.5f, 79); for (i = 0; i < 6u; i++) { float u = frac(0.5f * tc_ + (float)i / 6.0f); pt_t p = TW(mixf(tf_.hx - 5, tf_.mx - 3, u), mixf(tf_.hy - 5, tf_.my + 1, u)); disc(p.x, p.y, 1.8f * mz_ * (1.0f - 0.4f * u), ta_(v)); } }      /* what he drinks shines */
        for (i = 0; i < 36u; i++) { uint32_t n = 2200u + i; float s = eh(n) - 0.35f; t_shard(TCUT[i % 3u], 292, 97, 190.0f * s, -60.0f - 150.0f * eh(n + 40u), 0.55f + 0.3f * eh(n + 80u), i & 1, i % 3u ? T_FG : T_ACC); }
        for (i = 0; i < 26u; i++) { uint32_t n = 2400u + i; float s = eh(n) - 0.5f; t_shard(46.0f, TPX + 40 * s, 126, 150.0f * s, -100.0f - 130.0f * eh(n + 40u), 0.8f, 1, i % 3u == 1u ? T_FG : T_ACC); }
    } else {
        t_vine(0);
        if (tv_.seed) { pt_t p = TW(tv_.sx, tv_.sy); float v = tin(122.4f, 125.5f, 126, 126.6f); if (v > 0.02f) for (i = 0; i < 3u; i++) tl_(p.x - 2 + 2 * (float)i, p.y - (40 - 9 * (float)(i & 1u)) * v * mz_, p.x - 1 + (float)i, p.y, i == 1u, t_on(p.x, p.y - 30, T_ACC, 0.7f * v)); toval(p.x, p.y, (2.6f + 0.9f * a_k) * fm_minf(mz_, 2.5f), (3.4f + 0.9f * a_k) * fm_minf(mz_, 2.5f), T_ACC); disc(p.x, p.y - 0.8f * mz_, 1.0f * mz_, T_FG); }
        for (i = 0; i < 22u; i++) { uint32_t n = 2800u + i; float s = eh(n) - 0.5f; t_shard(126.0f, TVX, 159, 190.0f * s, -90.0f - 130.0f * eh(n + 40u), 0.7f, 1, i & 1u ? T_ACC : T_FG); }
        if (tt_ >= 126.0f && tt_ < 128.0f) { float u = (tt_ - 126.0f) * 0.5f; pt_t p = TW(TVX, 160); tring(p.x, p.y, 110 * u * mz_, 10 * u * mz_, 28, 0, 1, ta_(1.0f - u)); }
    }
    t_flies(tj_);
    if (mz_ < 5.0f) { if (mz_ < 2.6f) t_layer(1.0f, 34, 0, 0.34f * tj_ * fm_clampf(2.6f - mz_, 0.0f, 1.0f), 3000, 2); if (mz_ < 1.7f && (tt_ < 36.0f || tt_ > 136.0f)) t_layer(1.55f, 300, 0, 0.42f * tj_, 3300, 3); }      /* close before the camera */
}
static float tbz_, tbx_, tby_, tbr_;                  /* the being: how large, its heart */
static float dbeing(float z, float x, float y, int draw);      /* (dancer.h) */
static void t_being(void) { tbx_ = 120; tby_ = 84; tbr_ = tbz_ < 0.06f ? 0.0f : dbeing(tbz_, 120, 84, 0); }      /* its body, worked out: since 1.12 the dancer */
static void t_heart(void) { (void)dbeing(tbz_, tbx_, tby_, 1); }
static void t_other_side(void)                         /* beats 85 to 122 */
{
    t_dream(tw(85.5f, 89) * (1.0f - tw(118, 121)), tw(108, 113));
    if (tt_ < 112.0f) m_rings(120, 84, 1.1f, 0.95f, 10.0f, 230.0f, 0.4f * (1.0f - tw(106, 112)));
    t_wheel(tbz_);
    if (tbr_ > 0.0f) {
        t_heart();
    }
}
#include "tale2.h"
/* ---- which of them now, and from where ----------------------------------------------------------------------------------------- */
static uint8_t tready_;
static void t_body(void) { an.nb = an.ns = an.np = 0; an.thin = 1.0f; an.dirt = 0.0f; an_s0 = 0; an_x = 120.0f; an_y = 150.0f; an_z = 1.0f; t_shaman(); }
static void t_keep(uint32_t i) { ts_.z[i] = mz_; ts_.x[i] = mx_; ts_.y[i] = my_; }
static void t_use(uint32_t i) { mz_ = tz_ = ts_.z[i]; mx_ = ts_.x[i]; my_ = ts_.y[i]; tcx_ = (120.0f - mx_) / mz_; tcy_ = (84.0f - my_) / mz_; }
static void t_lights(uint32_t w, uint32_t which)      /* of the worlds told in pixels */
{
    t_dark(which);
    if (w == W_UNDER) { t_lamp(120, 88, 92, 92, (0.20f + 0.14f * a_k) * tw(47, 52), T_ACC); }
    else if (w == W_OTHER) { float r = fm_maxf(2.3f * tbr_, 24.0f); t_lamp(tbx_, tby_, r, r, 0.36f + 0.34f * a_k, T_ACC); }
}
static void t_make(void)                              /* once a picture: where everything is, the body, the light. It is done while the panel still takes the last picture */
{
    pt_t at; float z;
    t_clock(); m_listen();
    if (tt_ > 200.0f) { t2_make(); tready_ = 1; return; }
    ts_.a = tt_ < 47.0f ? W_J : tt_ < 59.6f ? W_UNDER : tt_ < 91.5f ? W_J : tt_ < 122.0f ? W_OTHER : W_J; ts_.b = W_NONE; ts_.how = 0; tj_ = 1.0f; tshut_ = tt_ > 84.9f && tt_ < 91.5f;
    if (tt_ >= 45.9f && tt_ < 47.8f) { ts_.a = W_J; ts_.b = W_UNDER; ts_.how = 2; ts_.line = mixf(212, -46, tw(45.7f, 47.8f)); }
    else if (tt_ >= 58.4f && tt_ < 60.6f) { ts_.a = W_J; ts_.b = W_UNDER; ts_.how = 2; ts_.line = mixf(-46, 212, tw(58.2f, 60.6f)); }
    t_pose(); t_things();
    if (ts_.a == W_J) {
        if (tt_ < 100.0f) z = t_cam(TK1, sizeof TK1 / sizeof TK1[0], &at); else z = t_cam(TK2, sizeof TK2 / sizeof TK2[0], &at);
        t_look(z, at.x, at.y, 120, 84); t_shake(); t_keep(0); t_colours();
        if (tshut_) {             /* the ring is closed: in it is the wheel, as large as fits its rim */
            pt_t m = TW(RX_, RY_); ts_.b = W_OTHER; ts_.how = 1; ts_.wx = m.x; ts_.wy = m.y; ts_.wr = 57.6f * mz_ * msm((tt_ - 84.9f) / 2.6f); tj_ = 1.0f - tw(84.9f, 86.8f);
            tbz_ = 0.229f * mz_; t_being(); t_lights(W_OTHER, 1); t_use(0);
        } else if (tt_ < 100.0f) { t_body(); if (mz_ < 3.4f) an_field(); }
        t_jungle_light(0);
        if (tt_ > 146.5f && tv_.dr * mz_ > 1.0f) {      /* in the drop: he, who comes this way */
            pt_t d = TW(tv_.dx, tv_.dy); float t = tt_; ts_.b = W_J; ts_.how = 1; ts_.wx = d.x; ts_.wy = d.y; ts_.wr = tv_.dr * mz_;
            { float tc = tc_; tc_ -= TALL; tt_ -= TL; t_pose(); z = t_cam(TK1, sizeof TK1 / sizeof TK1[0], &at); t_look(z * mixf(0.35f, 1.0f, fm_minf(1.0f, ts_.wr / 172.0f)), at.x, at.y, d.x, d.y); t_keep(1); t_colours(); t_body(); t_jungle_light(1); tt_ = t; tc_ = tc; }      /* his jungle, seen through the drop: it comes nearer more slowly than the drop does */
        }
    } else if (ts_.a == W_OTHER) {
        tbz_ = t_cam(TK3, sizeof TK3 / sizeof TK3[0], &at); t_being();
        if (tt_ > 112.0f) { tj_ = tw(113, 121); ts_.b = W_J; ts_.how = 4; z = t_cam(TK2, sizeof TK2 / sizeof TK2[0], &at); t_look(z, at.x, at.y, 120, 84); t_keep(1); t_jungle_light(0); t_lamp(tbx_, tby_, fm_maxf(2.3f * tbr_, 24.0f), fm_maxf(2.3f * tbr_, 24.0f), 0.36f + 0.34f * a_k, T_ACC); }
        else t_lights(W_OTHER, 0);
    } else t_lights(ts_.a, 0);
    if (ts_.how == 2) t_lights(W_UNDER, 1);
    tready_ = 1;
}
static void t_world(uint32_t w, uint32_t which)
{
    lg_ = tl2_[which].c;
    if (w == W_UNDER) t_under(); else if (w == W_OTHER) t_other_side(); else if (which) { float t = tt_, c = tc_; tt_ -= TL; tc_ -= TALL; t_jungle(1); tt_ = t; tc_ = c; } else t_jungle(which);
}
/* the whole picture into the list, in the order it is painted; as if the strip were the whole screen */
static void t_record(void)
{
    int32_t was = vy; uint32_t h = cv_h;
    vy = -TOFF; cv_h = 240; mfirst_ = 0; tra_ = -(float)TOFF; trb_ = 240.0f - (float)TOFF; trec_ = 1; tclip_ = 0; tl_n_ = 0;
    if (tt_ > 200.0f) t2_record();
    else if (ts_.how == 2) {                          /* the lens goes under, or comes up again */
        int32_t l = (int32_t)ts_.line;
        t_put(TO_ROWS, l, 999, 0); t_put(TO_LIGHT, 1, 0, 0); lg_ = tl2_[1].c; t_under();
        t_put(TO_ROWS, -999, l, 0); t_put(TO_LIGHT, 0, 0, 0); lg_ = tl2_[0].c; t_use(0); t_jungle(0);
        t_put(TO_ROWS, -999, 999, 0); t_water(ts_.line);
    } else if (ts_.how == 4) { t_put(TO_LIGHT, 0, 0, 0); t_use(1); lg_ = tl2_[0].c; t_jungle_back(0); t_other_side(); }
    else {
        int whole = ts_.how == 1 && ts_.wr > 172.0f;
        if (!whole) { t_put(TO_LIGHT, 0, 0, 0); if (ts_.a == W_J) t_use(0); t_world(ts_.a, 0); }
        if (ts_.how == 1) {
            float r = ts_.wr;
            if (!whole) { t_put(TO_WINDOW, (int32_t)(ts_.wx * 8.0f), (int32_t)(ts_.wy * 8.0f), (int32_t)(r * 8.0f)); disc(ts_.wx, ts_.wy, r, T_BG); }
            t_put(TO_LIGHT, 1, 0, 0); if (ts_.b == W_J) t_use(1); t_world(ts_.b, 1);
            if (!whole && ts_.b == W_OTHER) { t_put(TO_OPEN, 0, 0, 0); if (r < 57.0f * mz_) tring(ts_.wx, ts_.wy, r, r, 48, 0, 1, T_ACC); t_use(0); t_snakes(); }      /* the two snakes are its frame */
            else if (!whole) { t_put(TO_OPEN, 0, 0, 0); tring(ts_.wx, ts_.wy, r, r, 40, 0, 1, ts_.b == W_J ? T_FG : T_ACC); tring(ts_.wx, ts_.wy, r + 2, r + 2, 40, 0, 0, ta_(0.6f)); if (ts_.b == W_J && r > 5.0f) { pt_t g_[6]; uint32_t i; for (i = 0; i < 6u; i++) { float yy, xx = pol(0.555f + 0.026f * (float)i, 0.82f * r, &yy); g_[i] = P_(ts_.wx + xx, ts_.wy + yy); } tline(g_, 6, 1, T_FG, 0); } }
        }
    }
    trec_ = 0; vy = was; cv_h = h;
}
/* the pieces of a line through many points that lie in the strip; the same dots as cv_line's, each piece looked at once */
static void t_paths(const int16_t *q, uint32_t n, int32_t lo, int32_t hi)
{
    const int16_t *e = q + n; uint16_t c = (uint16_t)q[0]; int32_t thick = q[1], x0, a, x1, b;
    for (q += 4, x1 = q[0], b = q[1], q += 2; q + 1 < e; q += 2) {
        x0 = x1; a = b; x1 = q[0]; b = q[1];
        if (a < lo ? b < lo : a >= hi && b >= hi) continue;
        if (x0 < 0 ? x1 < 0 : x0 > 239 && x1 > 239) continue;
        if (tclip_) { al_clip(x0, a - lo, x1, b - lo, c); if (thick) al_clip(x0 + 1, a - lo, x1 + 1, b - lo, c); }
        else { cv_line(x0, a - lo, x1, b - lo, c); if (thick) cv_line(x0 + 1, a - lo, x1 + 1, b - lo, c); }
    }
}
/* what of it lies in the strip */
static void t_replay(void)
{
    static int16_t kept[120][2]; uint32_t at = 0, i, n; int32_t lo = vy, hi = vy + (int32_t)cv_h, r0 = 0, r1 = (int32_t)cv_h; pt_t p[24]; int outer = 0;
    while (at < tl_n_) {
        const int16_t *q = &tlist_[at + 1u]; uint32_t op = (uint32_t)(uint16_t)tlist_[at]; n = op >> 4; op &= 15u; at += n + 1u;
        switch (op) {
        case TO_LINE: case TO_THICK: if ((q[2] < lo && q[4] < lo) || (q[2] >= hi && q[4] >= hi)) break; if (tclip_) al_clip(q[1], q[2] - lo, q[3], q[4] - lo, (uint16_t)q[0]); else cv_line(q[1], q[2] - lo, q[3], q[4] - lo, (uint16_t)q[0]); if (op == TO_THICK) { if (tclip_) al_clip(q[1] + 1, q[2] - lo, q[3] + 1, q[4] - lo, (uint16_t)q[0]); else cv_line(q[1] + 1, q[2] - lo, q[3] + 1, q[4] - lo, (uint16_t)q[0]); } break;
        case TO_PATH: if (q[3] >= lo && q[2] < hi) t_paths(q, n, lo, hi); break;
        case TO_POLY: if (q[2] < lo || q[1] >= hi) break; n = (n - 3u) / 2u; for (i = 0; i < n; i++) p[i] = P_((float)q[3u + 2u * i] * 0.0625f, (float)q[4u + 2u * i] * 0.0625f); poly(p, n, (uint16_t)q[0]); break;
        case TO_DISC: disc((float)q[1] * 0.0625f, (float)q[2] * 0.0625f, (float)q[3] * 0.0625f, (uint16_t)q[0]); break;
        case TO_FLESH: mstep_ = q[2]; m_flesh((float)q[0] * 0.1f, (float)q[1] * 0.01f); mstep_ = 1; break;
        case TO_WINDOW: t_window((float)q[0] * 0.125f, (float)q[1] * 0.125f, (float)q[2] * 0.125f); tclip_ = 1; outer = 1; break;
        case TO_INNER: if (outer) for (i = 0; i < cv_h; i++) { kept[i][0] = tcl_[i][0]; kept[i][1] = tcl_[i][1]; }
            t_window((float)q[0] * 0.125f, (float)q[1] * 0.125f, (float)q[2]); tclip_ = 1;
            if (outer) for (i = 0; i < cv_h; i++) { if (kept[i][0] > tcl_[i][0]) tcl_[i][0] = kept[i][0]; if (kept[i][1] < tcl_[i][1]) tcl_[i][1] = kept[i][1]; } break;
        case TO_OPEN: if (q[0] && outer) { for (i = 0; i < cv_h; i++) { tcl_[i][0] = kept[i][0]; tcl_[i][1] = kept[i][1]; } } else tclip_ = 0; if (!q[0]) outer = 0; break;
        case TO_ROWS: { int32_t a = clamp(q[0] - lo, 0, (int32_t)cv_h), b = clamp(q[1] - lo, 0, (int32_t)cv_h); if (!q[2]) { r0 = a; r1 = b; } cv_y0 = r0; cv_y1 = q[2] && b < r1 ? b : r1; } break;      /* (one inside the other) */
        case TO_BOX: for (i = 0; i < cv_h; i++) { tcl_[i][0] = q[0] < 0 ? 0 : q[0]; tcl_[i][1] = q[1] > 239 ? 239 : q[1]; if (q[1] < 0) { tcl_[i][0] = 1; tcl_[i][1] = 0; } } tclip_ = 1; break;      /* between two columns */
        case TO_LIGHT: if (q[1]) vy -= TOFF; t_paint((uint32_t)q[0], cv_y0, cv_y1); if (q[1]) vy += TOFF; break;
        default: break;
        }
    }
    tclip_ = 0;
}
static void tale_ahead(void) { t_make(); t_record(); }
static void tale(int32_t w, int32_t h)
{
    int32_t was = vy, y0 = cv_y0, y1 = cv_y1;
    (void)w; (void)h;
    if (vy <= 0 && !tready_) tale_ahead();
    tready_ = 0;
    vy = was - TOFF; t_replay();
    cv_y0 = y0; cv_y1 = y1; vy = was;
}
/* ---- THE EYE, the large picture ---------------------------------------------------------------------------------------------------
 * contours in contours: the skin round it answers each kick, a ring after a ring; the iris is a tunnel, ring in ring, that runs inwards for ever (its rings are
 * places of one flow that comes round: there is no beginning to be seen), each the wave that sounds; every two bars another shape, changed behind closed lids */
static void ey_almond(float cx, float cy, float w, float h, int side, int thick, uint16_t c)      /* side: 1 above, -1 below */
{
    pt_t p[EL + 1u]; uint32_t i; for (i = 0; i <= EL; i++) { float u = -1.0f + 2.0f * (float)i / (float)EL; p[i] = P_(cx + u * w, cy - (float)side * h * lid_f(u, 0.08f * (float)side)); }
    tline(p, EL + 1u, thick, c, 0);
}
static void ey_iris(float x, float y, float gx, float gy, float R, uint32_t mode, float flow, uint32_t n)
{
    uint32_t i, j; const uint32_t N = 9; float ph = flow - fm_floorf(flow); int32_t turn = (int32_t)fm_floorf(flow); pt_t p[24], was[24];
    disc(x, y, R, T_BG);
    for (i = 0; i <= N; i++) {
        float s = ((float)i + ph - 1.0f) / (float)N, r, b, cx, cy, sx = 1.0f, lob = mode == EY_THREE ? 3.0f : mode == EY_SPIRAL ? 5.0f : 2.0f, am = mode == EY_THREE ? 0.20f : mode == EY_SPIRAL ? 0.09f : 0.03f, tw_ = (mode == EY_SPIRAL ? 0.75f : 0.18f) * s + 0.02f * ey.rot; uint16_t c; int green = (((int32_t)i - turn) % 3 + 3) % 3 == 0;
        if (s < 0.0f) { s = 0.0f; }
        r = 0.97f * R * fm_exp2f(-3.0f * s); b = fm_clampf(5.0f * (1.0f - s), 0.0f, 1.0f) * (0.42f + 0.58f * (1.0f - s)); cx = x + gx * s; cy = y + gy * s;
        if (mode == EY_SLIT) sx = 1.0f - 0.80f * s;
        for (j = 0; j < n; j++) { float a = (float)j / (float)n + tw_, q = r * (1.0f + am * fm_minf(1.0f, 4.0f * s) * fm_sin_turns(lob * a + 0.10f * ey.rot) + (0.06f + 0.10f * ey.pup) * s * awave(i, j * 64u / n)); p[j] = P_(cx + sx * q * fm_sin_turns(a + 0.25f), cy + q * fm_sin_turns(a)); }
        c = green ? ta_(b) : tg_(0.85f * b);
        if (i) for (j = i & 1u; j < n; j += 2u) al(was[j].x, was[j].y, p[j].x, p[j].y, green ? ta_(0.42f * b) : tg_(0.26f * b));      /* the fibres from ring to ring */
        tline(p, n, green && R > 30.0f, c, 1);
        for (j = 0; j < n; j++) was[j] = p[j];
    }
    { float r = R * (0.07f + 0.09f * ey.pup), X = x + gx, Y = y + gy; if (mode == EY_SLIT) toval(X, Y, 0.45f * r, 2.6f * r, T_ACC); else toval(X, Y, r, r, T_ACC); toval(X, Y, 0.4f * r, (mode == EY_SLIT ? 1.2f : 0.4f) * r, T_FG); }
}
static void ey_fangs(float cx, float cy, float w, float h, float m, uint32_t n, float len, float bite)      /* they grow out of the lid: hollow, seen through */
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float u = (((float)i + 0.5f) / (float)n * 2.0f - 1.0f) * 0.84f, bw = w * 0.84f / (float)n, d = bw / w, y = lid_f(u, 0.08f * m), l = (i & 1u ? 0.56f : 1.0f) * len * (0.45f + 0.55f * y) + bite * (0.4f + 0.6f * y), tx = cx + u * w - u * bw * 1.5f, ty = cy - m * h * y + m * l;
        float xa = cx + (u - d) * w, ya = cy - m * h * lid_f(u - d, 0.08f * m), xb = cx + (u + d) * w, yb = cy - m * h * lid_f(u + d, 0.08f * m), hx_ = 0.5f * (xa + xb) + (tx - 0.5f * (xa + xb)) * 0.42f, hy_ = 0.5f * (ya + yb) + (ty - 0.5f * (ya + yb)) * 0.42f;
        pt_t q[5] = {{xa, ya}, {hx_ - bw * 0.36f, hy_}, {tx, ty}, {hx_ + bw * 0.36f, hy_}, {xb, yb}};
        poly(q, 5, T_BG); tline(q, 5, 1, T_FG, 0); al(0.5f * (xa + xb), 0.5f * (ya + yb), mixf(0.5f * (xa + xb), tx, 0.72f), mixf(0.5f * (ya + yb), ty, 0.72f), tg_(0.35f));
    }
}
static void ey_draw(float cx, float cy, float w, float h, float R, float flow, int alone_, int large)
{
    float k = ey.pup, hh = fm_maxf(1.0f, h * ey.open * (1.0f + 0.05f * k)), gx = ey.gx * w * 0.24f, gy = ey.gy * hh * 0.16f; uint32_t i, j; int m;
    if (!alone_) { lens(cx, cy, w, hh, T_BG); gx *= 0.4f; gy *= 0.3f; }
    for (j = 1; j < 4u; j++) for (m = -1; m <= 1; m += 2) ey_almond(cx, cy, w * (1.0f - 0.035f * (float)j), hh * (1.0f - 0.10f * (float)j), m, 0, tg_(0.30f - 0.07f * (float)j));      /* the white of it, in layers */
    for (i = 0; i < 6u; i++) { float q = i & 1u ? 1.0f : -1.0f, x = cx + q * w * 0.95f, y = cy; for (j = 0; j < 4u; j++) { float nx = x - q * w * (0.10f - 0.012f * (float)j), ny = y + hh * (((float)(i / 2u) - 1.0f) * 0.08f + 0.16f * (eh(i * 7u + j) - 0.5f)); tl_(x, y, nx, ny, j < 2u, k > 0.35f ? T_AC2 : tg_(0.28f)); x = nx; y = ny; } }      /* veins: red for as long as the kick lasts */
    ey_iris(cx + gx, cy + gy, 0.55f * gx, 0.9f * gy, R, ey.mode, flow, large ? 24u : 18u);
    { float len = fm_minf(0.34f * h, 0.8f * hh), bite = fm_minf(0.20f * h * k, 0.4f * hh); ey_fangs(cx, cy, w, hh, 1.0f, 9, len, bite); ey_fangs(cx, cy, w, hh, -1.0f, 8, len * 0.72f, bite * 0.8f); }
    if (alone_) for (m = -1; m <= 1; m += 2) {        /* what stands out over the lids is cut off; then the skin round it */
        pt_t q[EL + 3u]; for (i = 0; i <= EL; i++) { float u = -1.0f + 2.0f * (float)i / (float)EL; q[i] = P_(cx + u * w, cy - (float)m * hh * lid_f(u, 0.08f * (float)m)); }
        q[EL + 1u] = P_(cx + w, cy - (float)m * 2.6f * h); q[EL + 2u] = P_(cx - w, cy - (float)m * 2.6f * h); poly(q, EL + 3u, T_BG);
        for (j = 1; j < 6u; j++) { float f = 0.0f, d = (float)j * (large ? 11.0f : 7.0f), at; for (i = 0; i < 3u; i++) { at = a_age[i] * 150.0f - d; if (at > -9.0f && at < 9.0f && playing) f = fm_maxf(f, (1.0f - fm_fabsf(at) / 9.0f) * (1.0f - 0.13f * (float)j)); } ey_almond(cx, cy, w + 0.35f * d, fm_maxf(hh, 0.55f * h) + d, m, 0, tg_(0.05f + 0.26f / (float)j + 0.6f * f)); }
    }
    for (m = -1; m <= 1; m += 2) { ey_almond(cx, cy, w, hh, m, 1, T_FG); ey_almond(cx, cy - (float)m, w, hh, m, 1, T_FG); }
}
static void the_eye(int32_t w, int32_t h)
{
    static float flow; static uint32_t was;
    if (vy <= 0) {
        float cx = (float)w * 0.5f, cy = (float)h * 0.5f, m = ey.many; int large = h > 130; float eh_ = large ? 82.0f : 46.0f, r = large ? 54.0f : 36.0f; uint32_t now = plat_ms(), d = now - was, hh = cv_h; int32_t v0 = vy; was = now;
        hear(T_KICK, cur.t[T_KICK].snd);
        flow -= 0.001f * (float)(d > 60u ? 60u : d) * (set.motion ? (playing ? 0.55f : 0.20f) + 3.4f * ey.pup : 0.0f); if (flow < 0.0f) flow += 3.0f;      /* inwards; a blow draws us in */
        t_dark(0); t_lamp(cx + ey.gx * 27.0f, cy + ey.gy * 12.0f - (float)TOFF, 1.25f * r, 1.25f * r, (0.22f + 0.30f * ey.pup) * ey.open * (1.0f - m), T_ACC);
        vy = 0; cv_h = (uint32_t)h; tra_ = 0.0f; trb_ = (float)h; tl_n_ = 0; trec_ = 1;
        t_put(TO_LIGHT, 0, 1, 0);
        if (m > 0.03f) {
            int32_t rows = large ? 5 : 3, i, j, n = 0; float dy = (float)h / (float)rows;
            for (j = 0; j < rows; j++) for (i = 0; i < 3 + (j & 1); i++, n++) { float o = fm_clampf(m * 2.4f - 1.3f * eh((uint32_t)n + 3u), 0.0f, 1.0f); eye_small((j & 1 ? 0.0f : 40.0f) + 80.0f * (float)i, ((float)j + 0.5f) * dy, 36.0f, dy * 0.40f, o, (uint32_t)n); }
            if (m < 0.80f) { float s = 1.0f - 0.62f * fm_minf(1.0f, m * 1.3f); ey_draw(cx, cy, 114.0f * s, eh_ * s, r * s, flow, 0, large); }
        } else ey_draw(cx, cy, 114.0f, eh_, r, flow, 1, large);
        trec_ = 0; cv_h = hh; vy = v0;
    }
    t_replay();
}
