/* SPDX-License-Identifier: MPL-2.0 */
/* The tribe as one shaman, in the X-ray's hand (anatomy.h), and what the effects look like in the same world. Chosen by the player for 5.2.
 *   ONE BODY   who plays: every track is a part of him, and a blow lights its part
 *   CAULDRON   how strong it is: the more of them play, the farther he has risen out of it; without the kick he sinks to his eyes
 *   ANTLERS    the effects of the whole sound: one skull, and a tine for each knob, green where it grows
 *   CHESTS     the effects of one track: four chests, ribs alight up to the knob, a heart riding on them
 * Everything here is told in pixels, M(x, y); nothing moves unless a track or a knob moves it */
static int mahead_;                                  /* the body of the main picture, worked out while the panel takes the last one: 2 now, 1 it is there */
static float mp_[4];                                 /* the four knobs, 0..1 */
static uint32_t mtwo_, mkind_, mwait_;               /* which of them rest at half and go both ways; which face or which tine comes first; which wait: nothing hears them now */
static int mdraw_;                                   /* 0: the bodies are only worked out, while the panel still takes the last picture */
#define P_ pt_
enum { S_WHITE = 7, B_FREE = 64 };                   /* a white plate without flesh; a bone without the night round it: both cost less */
static float mnew_ = 1.0f;                            /* only the end of the intro turns this: how far the one body has become what it is over the tracks */
static int mfirst_;                                  /* the first strip of a picture: the net is worked out in it, once */
static float mz_ = 1.0f, mx_, my_;                    /* the drawing's scale, and where its corner stands on the stage */
static uint16_t mc_[24], ml_[24];                     /* what colour the bones and the lines of a part have now */
static float mon_[NT], mlv_[NT];                      /* how far a track is there, 0..1, slowly; its blow, falling */
static float mlean_;                                  /* only the intro leans him: how far to the side, a hundred above the rift */
static pt_t M(float x, float y) { return P_(120.0f + (mx_ + (x + mlean_ * (158.0f - y) * 0.01f) * mz_ - 120.0f) / 0.95f, (my_ + y * mz_ - 32.0f) / 0.86f + 6.0f); }
static void mbo(float x0, float y0, float x1, float y1, float w, float r0, float r1, uint32_t f) { pt_t a = M(x0, y0), b = M(x1, y1); bn(a.x, a.y, b.x, b.y, w * mz_, r0 * mz_, r1 * mz_, f); }
static void mch(const pt_t *p, uint32_t n, float w0, float w1, float r0, float r1, uint32_t f) { uint32_t i; for (i = 1; i < n; i++) { float a = (float)(i - 1u) / (float)(n - 1u), b = (float)i / (float)(n - 1u); mbo(p[i - 1u].x, p[i - 1u].y, p[i].x, p[i].y, mixf(w0, w1, a), mixf(r0, r1, a), mixf(r0, r1, b), f); } }
#define MC(W0, W1, R0, R1, F, ...) { const pt_t z_[] = {__VA_ARGS__}; mch(z_, sizeof z_ / sizeof z_[0], W0, W1, R0, R1, F); }
#define MS(KIND, N, ...) { const pt_t q_[] = {__VA_ARGS__}; shape(KIND, q_, sizeof q_ / sizeof q_[0], N); }
static void mcore(float x, float y, float r) { an.cx = mx_ + (x + mlean_ * (158.0f - y) * 0.01f) * mz_; an.cy = my_ + y * mz_; an.cr = r * mz_; }
static float msm(float x) { x = fm_clampf(x, 0.0f, 1.0f); return x * x * (3.0f - 2.0f * x); }
static void m_new(float z, float x, float y) { an.nb = an.ns = an.np = 0; an.thin = 1.0f; an.dirt = 0.0f; an_s0 = 0; an_x = 120.0f; an_y = 150.0f; an_z = 1.0f; mz_ = z; mx_ = x; my_ = y; SEC(0); }
static void m_tone(uint32_t s, float on, float hit) { float u = fm_minf(1.0f, 0.22f + 0.78f * on); (void)hit; mc_[s] = blend(T_BG, T_FG, u); ml_[s] = blend(T_BG, T_FG, 0.12f + 0.42f * on + 0.4f * hit * on); }
static int32_t mstep_ = 1;                           /* every how many of its layers are drawn */
static void m_flesh(float go, float u)                /* the flesh in its layers, u: how much of it is seen; go: how deep the blow has come */
{
    int32_t lv[10], n = 0, i; uint16_t col[10], f2 = blend(T_BG, T_FG, 0.25f * u);
    an_flesh(blend(T_BG, T_FG, 0.12f * u));
    for (i = 1; i < 8; i += mstep_) { lv[n] = -18 * i; if (lv[n] < -126) break; col[n++] = f2; }
    if (go < 25.0f) { lv[n] = -(int32_t)(go * GU); col[n++] = go < 14.0f ? T_FG : T_MID; }
    lv[n] = 0; col[n++] = blend(T_BG, T_FG, 0.45f * u);
    an_rings(lv, col, (uint32_t)n);
}
static int m_off(const abone_t *b) { float a = (float)vy - b->w - 2.0f, z = (float)(vy + (int32_t)cv_h) + b->w + 2.0f; return (b->y0 < a && b->y1 < a) || (b->y0 > z && b->y1 > z); }      /* not in this strip */
static int m_offs(const ashape_t *s) { float a = 999, z = -999; uint32_t i; for (i = 0; i < s->n; i++) { a = fm_minf(a, an.p[s->at + i].y); z = fm_maxf(z, an.p[s->at + i].y); } return z < (float)vy - 6.0f || a > (float)(vy + (int32_t)cv_h) + 6.0f; }
static void m_parts(void)                             /* bones and shapes, each part in its own tone */
{
    uint32_t i, j;
#define SC_(K) ((K) >> 6 < 24u ? (K) >> 6 : 23u)
    for (i = 0; i < an.nb; i++) if (an.b[i].f & (B_VEIN | B_FAR) && !m_off(&an.b[i])) an_bone(&an.b[i], ml_[SC_(an.b[i].key)], 0.0f);
    for (i = 0; i < an.ns; i++) { const ashape_t *s = &an.s[i]; if (s->kind == S_BONE || s->kind >= S_HOLE || m_offs(s)) continue; if (s->kind == S_LINE || s->kind == S_BODY) an_line(s, ml_[SC_(s->key)], 0.0f); else if (s->kind == S_ORGAN) an_line(s, ml_[SC_(s->key)], 1.0f + 4.0f * a_e); }
    for (j = 0; j < 2u; j++) {                        /* (B_SPUR: in front of the rest) */
        for (i = 0; i < an.nb; i++) if (!(an.b[i].f & (B_FAR | B_VEIN | B_FLESH)) && !m_off(&an.b[i]) && !(an.b[i].f & B_SPUR) == !j && !(an.b[i].f & B_FREE)) an_bone(&an.b[i], T_BG, 1.4f);
        for (i = 0; i < an.nb; i++) if (!(an.b[i].f & (B_FAR | B_VEIN | B_FLESH)) && !m_off(&an.b[i]) && !(an.b[i].f & B_SPUR) == !j) { uint16_t c = mc_[SC_(an.b[i].key)]; an_bone(&an.b[i], c, 0.0f); if (an.b[i].f & B_HORN && an.b[i].w > 4.0f) disc(an.b[i].x0 + 0.5f, an.b[i].y0 + 0.5f, 0.5f * an.b[i].w, c); }
    }
    for (i = 0; i < an.ns; i++) if ((an.s[i].kind == S_BONE || an.s[i].kind == S_WHITE) && !m_offs(&an.s[i])) poly(&an.p[an.s[i].at], an.s[i].n, mc_[SC_(an.s[i].key)]);
    for (i = 0; i < an.ns; i++) if ((an.s[i].kind == S_HOLE || an.s[i].kind == S_EYE) && !m_offs(&an.s[i])) poly(&an.p[an.s[i].at], an.s[i].n, T_BG);
}
/* the stag's skull from the front, long as a real one: its brow at (x, y), s its size (1: 34 wide, 52 high), jaw how far it is open */
static void m_free(uint32_t from) { for (; from < an.nb; from++) an.b[from].f |= B_FREE; }
static void m_skull_(uint32_t kind, float x, float y, float s, float jaw)
{
    int m;
#undef K_
#define K_(X, Y) M(x + (X) * s, y + (Y) * s)
    MS(kind, 1, K_(-9, -5), K_(0, -7), K_(9, -5), K_(14, 2), K_(17, 10), K_(13, 18), K_(8, 26), K_(7, 38), K_(4, 45), K_(-4, 45), K_(-7, 38), K_(-8, 26), K_(-13, 18), K_(-17, 10), K_(-14, 2))
    for (m = -1; m <= 1; m += 2) { MS(S_HOLE, 1, K_(m * 6, 11), K_(m * 13, 7), K_(m * 13, 13), K_(m * 8, 17)) MS(S_HOLE, 1, K_(m * 1.2f, 29), K_(m * 4, 33), K_(m * 2.6f, 40), K_(m * 1.2f, 39)) }
    if (jaw >= 0.0f) for (m = -1; m <= 1; m += 2) { pt_t a = P_(x + m * 11 * s, y + 21 * s), b = P_(x + m * 9 * s, y + (38 + 6 * jaw) * s), c = P_(x + m * 3 * s, y + (49 + 9 * jaw) * s); mbo(a.x, a.y, b.x, b.y, 1.9f, 0, 0, 0); mbo(b.x, b.y, c.x, c.y, 2.2f, 0, 0, 0); }
#undef K_
}
static void m_skull(float x, float y, float s, float jaw) { m_skull_(S_BONE, x, y, s, jaw); }
/* a snake's skull from the side, looking to the side m; a hand of bones, w thick */
static void m_snake(float x, float y, float s, float m, float gape)
{
#undef K_
#define K_(X, Y) M(x + m * (X) * s, y + (Y) * s)
#undef J_
#define J_(X, Y) P_(x + m * (X) * s, y + (Y) * s)
    MC(2.6f * s, 2.0f * s, 0, 0, B_SPUR, J_(-9, 2), J_(-8, 7 + 2 * gape), J_(6, 6 + 7 * gape), J_(17, 4 + 11 * gape))
    MC(2.8f * s, 0.8f, 0, 0, B_HORN | B_SPUR, J_(17, 0), J_(17, 5), J_(14, 9))
    MS(S_BONE, 1, K_(-11, 0), K_(-9, -6), K_(-2, -9), K_(5, -8), K_(12, -5), K_(20, -4), K_(23, -1), K_(21, 2), K_(8, 1), K_(0, 3), K_(-9, 4))
    MS(S_HOLE, 1, K_(2, -5), K_(8, -4), K_(8, -1), K_(3, -1))
#undef J_
#undef K_
}
/* one antler from (x, y) to the side m; g: how far it has grown, 0..1: the beam first, then a tine after a tine */
static void m_antler(float x, float y, float m, float s, float g)
{
    static const int8_t BM[6][2] = {{0, 0}, {15, -7}, {29, -13}, {39, -25}, {43, -38}, {41, -50}};
    static const int8_t TN[5][5] = {{0, 4, -5, 13, 5}, {1, 17, -18, 13, -29}, {2, 32, -24, 29, -38}, {3, 49, -29, 57, -40}, {4, 51, -43, 56, -53}};
    uint32_t i, n0 = an.nb; float at = g * 5.0f, px = x, py = y;
#undef A_
#define A_(X, Y) P_(x + m * (X) * s, y + (Y) * s)
    for (i = 1; i < 6u; i++) { float u = fm_clampf(at * 1.25f - (float)(i - 1u), 0.0f, 1.0f); pt_t b = A_(mixf(BM[i - 1u][0], BM[i][0], u), mixf(BM[i - 1u][1], BM[i][1], u)); if (u <= 0.02f) break; mbo(px, py, b.x, b.y, 4.6f - 0.62f * (float)(i - 1u), 0, 0, B_HORN); px = b.x; py = b.y; }
    for (i = 0; i < 5u; i++) { float u = msm(at - 0.75f * (float)i - 0.5f), ox = BM[TN[i][0]][0], oy = BM[TN[i][0]][1]; pt_t a = A_(ox, oy), b = A_(mixf(ox, TN[i][1], fm_minf(1.0f, 2 * u)), mixf(oy, TN[i][2], fm_minf(1.0f, 2 * u))), c = A_(mixf(TN[i][1], TN[i][3], over(2 * u - 1)), mixf(TN[i][2], TN[i][4], over(2 * u - 1))); if (u < 0.05f) continue; mbo(a.x, a.y, b.x, b.y, 3.0f, 0, 0, B_HORN); if (u > 0.5f) mbo(b.x, b.y, c.x, c.y, 2.2f, 0, 0, B_HORN); }
    m_free(n0);
#undef A_
}
static void m_core_(float x, float y, float r, uint16_t c) { float e = a_e; an.cx = x; an.cy = y; an.cr = r; a_e = 0.12f; an_core(c); a_e = e; }      /* a small one keeps its shape, whatever the wave */
static void m_rings(float x, float y, float sx, float sy, float r0, float reach, float a)      /* rings of the last kicks, on the stage where vy stands */
{
    uint32_t b;
    if (mon_[T_KICK] < 0.05f || !set.motion) return;
    for (b = 0; b < 5u; b++) { float R = r0 + 210.0f * a_age[b], f = 1.0f - R / reach; if (f <= 0.0f || a_age[b] > 5.0f) continue; ROUND_(48u, x, y, sx, sy, R + (3.0f + 0.08f * R) * awave(b, q_), blend(T_BG, T_FG, a * (0.10f + 0.90f * f))) }
}
/* who plays: slowly there and gone (mon_), and its blow (mlv_). Once a picture */
static float mdt_;                                   /* how long the last picture took, in ms */
static void m_listen(void)
{
    static uint32_t was; uint32_t now = plat_ms(), t;
    mdt_ = (float)(now - was > 60u ? 60u : now - was); was = now;
    hear(T_KICK, cur.t[T_KICK].snd);
    for (t = 0; t < NT; t++) {
        mon_[t] = fm_clampf(mon_[t] + mdt_ * (cur.t[t].on ? t == T_KICK ? 0.0100f : 0.0028f : -0.0020f), 0.0f, 1.0f);
        mlv_[t] = set.motion ? vz.lv[t] * mon_[t] : 0.0f;
    }
}
/* ---- the body as it was up to 1.11, still to be had: menu HOME SCREEN, OLD BODY (the player's wish) */
/* ---- one body ------------------------------------------------------------------------------------------------------ */
static void m_body(float hop)                          /* 240 x 240, his middle 120; the parts 0 back and skull, 1 antlers, 2 ribs, 3 hands, 4 the snake, 5 the wings, 6 the throat, 7 the mushrooms */
{
    int m; uint32_t i, j; float k = mlv_[T_KICK], w = 0.0f;
    float br = 1.0f + 0.16f * mlv_[T_PERC], fl = mlv_[T_HAT], shut = mlv_[T_CLAP], ba = mlv_[T_BASS], st = mlv_[T_STAB];
    m_tone(0, mon_[T_KICK], k); m_tone(1, mon_[T_DRONE], mlv_[T_DRONE]); m_tone(2, mon_[T_PERC], mlv_[T_PERC]); m_tone(3, mon_[T_CLAP], shut); m_tone(4, mon_[T_BASS], ba); m_tone(5, mon_[T_HAT], fl); m_tone(6, mon_[T_ACID], mlv_[T_ACID]); m_tone(7, mon_[T_STAB], st);
    { static const uint8_t OF[8] = {T_KICK, T_DRONE, T_PERC, T_CLAP, T_BASS, T_HAT, T_ACID, T_STAB}; for (i = 0; i < 8u; i++) { float v_ = 0.22f + mon_[OF[i]] * (0.48f + 0.30f * fm_minf(1.0f, 1.5f * mlv_[OF[i]])); if (mnew_ < 1.0f) { if (i == 4u || i == 5u || i == 7u) { v_ *= mnew_; ml_[i] = blend(T_BG, ml_[i], mnew_); } else v_ = mixf(1.0f, v_, mnew_); } mc_[i] = blend(T_BG, T_FG, v_); } }      /* whoever is struck flares */
    (void)w;
    /* flesh */
    SEC(0); mbo(120, 112 + hop, 120, 150 + hop, 0, 27, 24, B_FLESH); mbo(120, 150 + hop, 120, 182, 0, 20, 21, B_FLESH);
    /* the wings, behind him: the moth */
    SEC(5);
    for (m = -1; m <= 1; m += 2) {
        float f = (1.0f - 0.16f * fl) * mixf(0.35f, 1.0f, mnew_), d = 16.0f * fl;
#undef W_
#define W_(X, Y) M(120 + m * (X) * f, (Y) - d * (X) * 0.011f + hop)
        MS(S_LINE, 3, W_(20, 112), W_(48, 126), W_(78, 146), W_(90, 160), W_(82, 170), W_(62, 172), W_(40, 164), W_(24, 150))
        for (i = 0; i < 4u; i++) { static const uint8_t V[4][2] = {{84, 158}, {78, 169}, {60, 170}, {42, 163}}; pt_t a = P_(120 + m * 22 * f, 122 + hop), b = P_(120 + m * V[i][0] * f, V[i][1] - d * V[i][0] * 0.011f + hop); mbo(a.x, a.y, b.x, b.y, 1.2f, 0, 0, B_VEIN); }
#undef W_
    }
    /* back, pelvis, thighs, skull */
    SEC(0);
    for (i = 0; i < 12u; i++) { float y = 92 + 8.6f * (float)i; mbo(120, y + hop, 120, y + 6.4f + hop, i < 2u ? 4.0f : 5.0f, 0, 0, 0); }
    MS(S_WHITE, 1, M(94, 186), M(103, 186), M(113, 194), M(120, 196), M(127, 194), M(137, 186), M(146, 186), M(145, 197), M(137, 206), M(127, 208), M(120, 214), M(113, 208), M(103, 206), M(95, 197))
    MS(S_HOLE, 1, M(109, 200), M(115, 202), M(112, 206)) MS(S_HOLE, 1, M(131, 200), M(125, 202), M(128, 206))
    mbo(101, 204, 90, 262, 6, 0, 0, B_FREE); mbo(139, 204, 150, 262, 6, 0, 0, B_FREE);
    m_skull(120, 38 + hop, 1.0f, mlv_[T_ACID]);
    SEC(1); for (m = -1; m <= 1; m += 2) m_antler(120 + m * 9, 35 + hop, (float)m, mixf(0.92f, 0.63f, mnew_) + 0.03f * mlv_[T_DRONE], 1.0f);
    /* the ribs: the spider holds him; they open at a blow */
    SEC(2);
    for (i = 0; i < 12u; i++) { static const uint8_t RW[6] = {20, 26, 29, 30, 28, 22}; float mm = i & 1u ? 1.0f : -1.0f, y = 101 + 8.6f * (float)(i / 2u) + hop, z = (float)RW[i / 2u] * br; MC(3.2f, 2.0f, 0, 0, B_HORN, P_(120 + mm * 3, y), P_(120 + mm * z * 0.75f, y - 2), P_(120 + mm * z, y + 6), P_(120 + mm * z * 0.72f, y + 13)) }
    /* arms and hands */
    SEC(3);
    for (m = -1; m <= 1; m += 2) {
        float ex = 120 + m * mixf(62.8f, 66.0f, mnew_), ey = mixf(131.0f, 132.0f, mnew_) + 2 * k + hop, hx = 120 + m * 88, hy = 88 - 3 * k;
        MC(3.2f, 2.6f, 5, 5, 0, P_(120 + m * 6, 98 + hop), P_(120 + m * 32, 96 + hop)) mbo(120 + m * 32, 97 + hop, ex, ey, 4.0f, 8, 6, 0); mbo(ex, ey, hx - m * 2, hy + 4, 3.2f, 6, 3, 0); mbo(ex - m * 3, ey - 4, hx - m * 6, hy + 5, 1.8f * mnew_, 0, 0, 0);
        { pt_t c = M(hx, hy); bone_hand(c.x, c.y, 0.75f + m * 0.02f, 38 * mz_, 0.25f + 1.5f * shut, (float)-m, 0, 1.0f, 4); { uint32_t e; for (e = an.nb - 19u; e < an.nb; e++) an.b[e].f |= B_FREE | B_HORN; } }
    }
    /* the snake round his back */
    SEC(4);
    if (mnew_ > 0.3f) { float sn = msm(1.6f * mnew_ - 0.45f), px = 0, py = 0; for (i = 0; i <= 30u; i++) { float u = (float)i / 30.0f, a = 2.0f * u + 0.02f, A = (7 + 14 * msm(u * 2.5f)) * (1.0f + 0.35f * ba), X = 120 + A * fm_sin_turns(a), Y = 206 - 54 * u + hop * u; int back = fm_sin_turns(a + 0.25f) < 0.0f; if (i > 27u) { X = mixf(X, 154, (float)(i - 27u) / 3.0f); back = 0; } if (i) mbo(px, py, X, Y, (2.0f + 4.4f * msm(u * 2.0f)) * sn, 0, 0, back ? (uint32_t)(B_HORN | B_FAR) : (uint32_t)(B_HORN | B_SPUR)); px = X; py = Y; }
      m_snake(px + 7, py - 1, 0.95f * sn, 1, 0.15f + 0.85f * ba); }
    /* mushrooms on his shoulders */
    SEC(7);
    { float sh_ = mon_[T_STAB] * mnew_;
    for (m = -1; m <= 1 && sh_ > 0.02f; m += 2) for (j = 0; j < 3u; j++) {      /* pointed caps, on thin stems */
        static const float AT[3][4] = {{29, 96, 25, 0.92f}, {40, 104, 19, 0.72f}, {48, 112, 13, 0.55f}};
        float X = 120 + m * AT[j][0], b = AT[j][1] + hop, q = AT[j][3] * (0.4f + 0.6f * sh_), t = b - AT[j][2] * sh_ * (1.0f + 0.14f * st), X1 = X + m * (3.0f + 2.0f * (float)j), r = 8.5f * q * (1.0f + 0.35f * st);
        mbo(X, b, X + m, 0.5f * (b + t), 1.9f, 0, 0, 0); mbo(X + m, 0.5f * (b + t), X1, t, 1.9f, 0, 0, 0);
        MS(S_WHITE, 2, M(X1 - r, t + 4 * q), M(X1 - 0.95f * r, t - 3 * q), M(X1 - 0.5f * r, t - 9 * q), M(X1, t - 14 * q), M(X1 + 0.5f * r, t - 9 * q), M(X1 + 0.95f * r, t - 3 * q), M(X1 + r, t + 4 * q), M(X1 + 0.5f * r, t + q), M(X1, t + 2 * q), M(X1 - 0.5f * r, t + q))
    }
    }
    mcore(126, 124 + hop, 7.0f + 6.0f * k);
}
/* he dances: a kick to one side, a kick to the other, his hips against his shoulders; slow and wide over the bar while the kick rests in it. Once a picture */
static float mleap_;                                 /* a gesture (engine.h) presses him down, where it lands he leaps: how far his body is from its place, up below nothing */
static void m_dance(float much)
{
    static float g, up, upv, tw; static uint8_t seen; uint32_t on = drop_st != DR_OFF ? (uint32_t)GS_DROP : gs.on;
    static float x, v; float dt = 0.001f * fm_minf(50.0f, mdt_), to = playing && set.motion ? (hits[T_KICK] & 1u ? 1.0f : -1.0f) * mon_[T_KICK] : 0.0f;
    v += ((to - x) * 150.0f - 20.0f * v) * dt; x += v * dt;
    g += ((on ? drop_st != DR_OFF ? fm_minf(1.0f, (float)drop_steps / 64.0f) : gs.u : 0.0f) - g) * fm_minf(1.0f, dt * (on ? 5.0f : 14.0f));
    if (landed != seen) { seen = landed; if (playing && set.motion) upv = -260.0f; }
    upv += (-up * 240.0f - 12.0f * upv) * dt; up += upv * dt;
    tw += dt * (2.0f + 9.0f * g * g); if (tw > 64.0f) tw -= 64.0f;
    mleap_ = set.motion ? fm_clampf(up, -13.0f, 5.0f) + g * (on == GS_CLIMB || on == GS_SINK ? -6.0f : 5.0f) : 0.0f;
    mlean_ = much * x + (set.motion ? g * (on == GS_COIL || on == GS_HALF ? 9.0f * fm_sin_turns(tw * 0.3f) : 3.0f * fm_sin_turns(tw)) : 0.0f);
}
static void t_replay(void);
static void the_dancer(int32_t w, int32_t h, int32_t ahead); static int dbusy(void);      /* (dancer.h) */
#define OLD_BODY (set.home == 1)
static uint8_t lb_;
static void old_body(int32_t w, int32_t h)
{
    int32_t was = vy, big = h > 130, off = big ? 42 : 0; float hop = -3.0f * mlv_[T_KICK]; static float cx_, cy_, cr_;
    (void)w;
    if (mfirst_) m_new(big ? 1.0f : 0.56f, big ? 0.0f : 52.8f, big ? -42.0f : 0.0f);
    vy = was - off;
    if (big && !mfirst_ && lb_) { t_replay(); vy = was; return; }
    if (mahead_ != 2 && !big) m_rings(120.0f, my_ + 124.0f * mz_, 1.12f, 0.94f, 14.0f, 230.0f, 0.36f);
    if (mfirst_) {
        m_dance(9.0f); hop += mleap_; m_body(hop); mlean_ = 0.0f; an_field(); cx_ = an.cx; cy_ = an.cy; cr_ = an.cr;
        if (big) {                                   /* large: worked out once, into the list, and the strips only draw it (tale.h) */
            uint32_t h_ = cv_h; int32_t v_ = vy;
            vy = -off; cv_h = 240; tra_ = -(float)off; trb_ = 240.0f - (float)off; tl_n_ = 0; trec_ = 1;
            m_rings(120.0f, my_ + 124.0f * mz_, 1.12f, 0.94f, 14.0f, 230.0f, 0.36f);
            { int16_t *q = tput(TO_FLESH, 3); if (q) { q[0] = (int16_t)(mon_[T_KICK] > 0.5f ? fm_minf(990.0f, a_age[0] * 620.0f) : 990.0f); q[1] = (int16_t)(100.0f * (0.55f + 0.45f * mon_[T_KICK])); q[2] = 2; } }
            m_parts(); an_core(mon_[T_KICK] > 0.5f ? T_ACC : ml_[0]);
            trec_ = 0; cv_h = h_; vy = v_; lb_ = 1;
        }
        if (mahead_ == 2) { mahead_ = 1; vy = was; return; }
        if (big) { t_replay(); vy = was; return; }
    }
    an.cx = cx_; an.cy = cy_; an.cr = cr_;
    mstep_ = 2; m_flesh(mon_[T_KICK] > 0.5f ? a_age[0] * 62.0f : 99.0f, 0.55f + 0.45f * mon_[T_KICK]); mstep_ = 1; m_parts();
    an_core(mon_[T_KICK] > 0.5f ? T_ACC : ml_[0]);
    vy = was;
}
static void one_body(int32_t w, int32_t h) { if (OLD_BODY) { old_body(w, h); return; } if (mahead_ == 2) { the_dancer(w, h, 1); mahead_ = 1; return; } the_dancer(w, h, 0); }      /* since 1.12 the one body is the dancer (dancer.h) */
/* ---- out of the cauldron --------------------------------------------------------------------------------------------- */
static float mup_ = -9.0f, mopen_, mgrow_ = 1.0f;      /* only the intro turns these: where he is (else as they play), how far the rift has opened, how far his antlers have grown */
/* .. and the climb (draw_intro): the camera, his jaw, how far the hands have let go of the edge, how far the cracks run, and each hand: where its wrist is, which way it is turned, how it closes, is it in front of the edge */
static struct { float z, jaw, go, crack, push; struct { float x, y, turn, curl; int front; } h[2]; } mi_;
/* an arm of two bones, 46 and 50 long, from the shoulder to a wrist that stays where it holds: the elbow has to go where it can. side 1: up and out, -1: down; between them it passes smoothly */
static void m_arm(float m, float d, float hx, float hy, float side)
{
    float sx = 32, sy = 97 + d, X = hx - sx, Y = hy - sy, l = fm_sqrtf(X * X + Y * Y + 1.0f), a = l > 96.0f ? 0.48f * l : (l * l - 384.0f) / (2.0f * l), q = 2116.0f - a * a, b, ex, ey;      /* (farther than it reaches, deep in the water still: it is stretched) */
    b = side * fm_sqrtf(0.5f * (q + fm_sqrtf(q * q + 40000.0f)));      /* rounded off, or the elbow would snap as the arm goes straight */
    ex = sx + (a * X + b * Y) / l; ey = sy + (a * Y - b * X) / l;
    MC(3.2f, 2.6f, 5, 5, 0, P_(120 + m * 6, 98 + d), P_(120 + m * 32, 96 + d)) mbo(120 + m * sx, sy, 120 + m * ex, ey, 4.0f, 8, 6, 0); mbo(120 + m * ex, ey, 120 + m * (hx - 2), hy + 4, 3.2f, 6, 3, 0);
}
/* the rift: the line of the heart torn open, a way into somewhere else. Its edge at point i of RF: below side 1, above -1; it opens from the middle to the ends.
 * s: the same edge deeper in, 1 the edge itself, 0 the point far away where all of them run together */
#define RF 18u
static float medge_[2][RF + 1u];                     /* how far it stands open at each point, above and below: worked out once a picture, all the smaller ones ask for it too */
static float pushed(float d) { d = (d - 4.0f) / 26.0f; return 17.0f * fm_expf(-d * d) + 11.0f * fm_expf(-6.0f * d * d); }      /* how what is under it lifts the line of the intro, d dots from its middle */
static void m_torn(void)
{
    uint32_t i, n;
    for (n = 0; n < 2u; n++) for (i = 0; i <= RF; i++) {
        float side = n ? 1.0f : -1.0f, u = 2.0f * (float)i / (float)RF - 1.0f, o = msm(1.9f * mopen_ - 0.7f * fm_fabsf(u));
        medge_[n][i] = side * (pw(1.0f - u * u, 0.62f) * ((i & 1u ? 1.0f : 0.80f) + 0.30f * (eh(i + (side > 0.0f ? 940u : 900u)) - 0.5f)) * o * (side > 0.0f ? 13.5f : 33.0f) + (i && i < RF ? (side > 0.0f ? 3.0f : 6.0f) * mlv_[T_KICK] * mopen_ * awave(0, i * 7u) : 0.0f));
        if (!n && mi_.push > 0.0f) medge_[0][i] = fm_minf(medge_[0][i], -mi_.push * pushed(104.0f * u));
    }
}
static pt_t m_edge(uint32_t i, float side, float s) { return P_(120.0f + 104.0f * (2.0f * (float)i / (float)RF - 1.0f) * mz_ * s, my_ + (146.0f + 12.0f * s + medge_[side > 0.0f][i] * s) * mz_); }
static void m_edges(float side, float s, uint16_t c) { uint32_t i; pt_t a = m_edge(0, side, s), b; for (i = 1; i <= RF; i++, a = b) { b = m_edge(i, side, s); al(a.x, a.y, b.x, b.y, c); } }
static float mdeep_ = 180.0f;                         /* as far down as something may show under the edge that has to be covered */
static void m_rift(int near)
{
    uint32_t i, j; float ph;
    if (!near && mfirst_) m_torn();
    if (!near) {                                     /* behind him: the edge, and in it the same edge again and again, smaller and darker, coming towards us; and cracks that run up into the night */
        ph = 0.00060f * (float)plat_ms(); j = (uint32_t)ph; ph -= (float)j;
        for (i = 0; i < 5u; i++) { float v = ((float)i + ph) / 5.0f, s = v * (0.35f + 0.65f * v), l = msm(2.2f * mopen_ - 0.3f) * fm_minf(1.0f, 3.0f * v) * (1.0f - v * v * v * v); int live = (i + 25u - j % 5u) % 5u == 1u; if (l < 0.04f) continue; { uint16_t c = blend(T_BG, live ? T_ACC : T_FG, fm_minf(0.85f, l * (live ? 0.72f : 0.36f) + 0.35f * mlv_[T_KICK] * v)); m_edges(1, s, c); m_edges(-1, s, c); } }
        for (i = 0; i < 6u; i++) {
            static const uint8_t AT[6] = {3, 5, 7, 11, 13, 15}; pt_t a = m_edge(AT[i], -1, 1); float g = fm_clampf(4.0f * mi_.crack - 0.25f * (float)(i * 5u % 6u), 0.0f, 3.0f), l = 7.0f + 8.0f * eh(i + 960u);
            for (j = 0; j < 3u && g > 0.0f; j++, g -= 1.0f) { float v = fm_minf(1.0f, g), x = a.x + mz_ * l * v * (1.5f * (2.0f * (float)AT[i] / (float)RF - 1.0f) + (j & 1u ? -0.5f : 0.5f)), y = a.y - mz_ * l * v * (0.75f + 0.4f * eh(i * 3u + j + 970u)); al(a.x, a.y, x, y, blend(T_BG, T_FG, 0.85f - 0.25f * (float)j)); if (!j) al(a.x + 1, a.y, x + 1, y, T_FG); a = P_(x, y); }
        }
        m_edges(-1, 1, T_FG); vy--; m_edges(-1, 1, T_FG); vy++;      /* two dots thick, as the line was */
        return;
    }
    /* before him: under its lower edge there is the night again, he is still behind it */
    { int32_t end = clamp((int32_t)(my_ + mdeep_ * mz_) + 1 - vy, 0, (int32_t)cv_h), x, y; pt_t a = m_edge(0, 1, 1), b;
      for (x = 0; x < 240; x++) if ((float)x < a.x || (float)x > 240.0f - a.x) for (y = clamp((int32_t)a.y + 1 - vy, 0, end); y < end; y++) cv_px[y * 240 + x] = swap16(T_BG);
      for (i = 1; i <= RF; i++, a = b) { b = m_edge(i, 1, 1); for (x = clamp((int32_t)fm_maxf(a.x, 0.0f), 0, 240); x < 240 && (float)x <= b.x; x++) for (y = clamp((int32_t)(a.y + (b.y - a.y) * ((float)x - a.x) / (b.x - a.x)) + 1 - vy, 0, end); y < end; y++) cv_px[y * 240 + x] = swap16(T_BG); } }
    m_edges(1, 1, T_FG); vy--; m_edges(1, 1, T_FG); vy++;
}
/* the hands that hold on lie in front of its edge */
static void m_grip(void)
{
    uint32_t i, p, c; int32_t was = vy;
    vy -= 50;
    for (p = 0; p < 2u; p++) for (i = 0; i < an.nb; i++) { c = (an.b[i].key >> 6) - 8u; if (c < 2u && mi_.h[c].front && !m_off(&an.b[i])) an_bone(&an.b[i], p ? T_FG : T_BG, p ? 0.0f : 1.4f); }
    vy = was;
}
static void rising(int32_t w, int32_t h)
{
    static float up, cx_, cy_, cr_;
    int32_t was = vy, big = h > 130, off = big ? 50 : 0, y0 = cv_y0, y1 = cv_y1; uint32_t i, pass; float n = 0, to, k = mlv_[T_KICK], y, sy = 158, hop = -4.0f * k; int m, climbs = mup_ > -5.0f;
    (void)w;
    for (i = 1; i < NT; i++) n += mon_[i];
    to = mon_[T_KICK] < 0.5f ? 0.0f : 0.14f + 0.86f * fm_minf(1.0f, n / 5.0f);
    if (climbs) up = mup_;
    else if (mfirst_) up += (to - up) * fm_minf(1.0f, mdt_ * (to > up ? 0.0033f : 0.0011f));
    y = mixf(150, 54, up) + hop;
    vy = was - off;
    if (mfirst_) { if (climbs) m_new(mi_.z, 120.0f * (1.0f - mi_.z), -50.0f + 158.0f * (1.0f - mi_.z)); else m_new(big ? 1.0f : 0.68f, big ? 0.0f : 38.4f, big ? -50.0f : 0.0f); }
    for (i = 0; i < 4u; i++) m_tone(i, 1, 0);
    if (mfirst_ && !climbs) m_dance(6.0f);
    if (mfirst_) { float sz = 1.0f, d = y - 38;
      SEC(0); mbo(120, 118 + d, 120, 156 + d, 0, 27, 24, B_FLESH); if (d < 30) { float f = climbs ? msm((30 - d) / 14.0f) : 1.0f; mbo(120, 156 + d, 120, 186, 0, 20 * f, 14 * f, B_FLESH); }
      for (i = 0; i < 13u && 92 + 8.6f * (float)i + d < 208.0f; i++) mbo(120, 92 + 8.6f * (float)i + d, 120, 98.4f + 8.6f * (float)i + d, 5.0f, 0, 0, 0);
      m_skull(120, y, sz, climbs ? mi_.jaw : 0.6f * k); SEC(1); for (m = -1; m <= 1; m += 2) m_antler(120 + m * 9, y - 3, (float)m, 0.92f, mgrow_);
      SEC(2); for (i = 0; i < 12u; i++) { static const uint8_t RW[6] = {20, 26, 29, 30, 28, 22}; float mm = i & 1u ? 1.0f : -1.0f, Y = 101 + 8.6f * (float)(i / 2u) + d, z = (float)RW[i / 2u]; MC(3.2f, 2.0f, 0, 0, B_HORN, P_(120 + mm * 3, Y), P_(120 + mm * z * 0.75f, Y - 2), P_(120 + mm * z, Y + 6), P_(120 + mm * z * 0.72f, Y + 13)) }
      if (climbs) for (i = 0; i < 2u; i++) { float hy = mixf(mi_.h[i].y, 88 + d, mi_.go); uint32_t e = an.nb; pt_t c; m = i ? 1 : -1;
        SEC(3); an.cb = 8u * i; m_arm((float)m, d, mi_.h[i].x, hy, 1.0f - 2.0f * mi_.go);
        SEC(8u + i); c = M(120 + m * mi_.h[i].x, hy); bone_hand(c.x, c.y, 0.75f + m * mi_.h[i].turn, (36 + 2 * mi_.go) * mz_, mi_.h[i].curl, (float)-m, 0, 1.0f, 4); for (; e < an.nb; e++) if (an.b[e].key >> 6 >= 8u) an.b[e].f |= B_FREE | B_HORN; }
      else { SEC(3); for (m = -1; m <= 1; m += 2) { float a = msm((up - 0.35f) * 1.8f), ex = 120 + m * mixf(58, 66, a), ey = mixf(132 + d, 128 + d, a), hx = 120 + m * mixf(74, 90, a), hy = mixf(152, 84 + d, a);
        MC(3.2f, 2.6f, 5, 5, 0, P_(120 + m * 6, 98 + d), P_(120 + m * 32, 96 + d)) mbo(120 + m * 32, 97 + d, ex, ey, 4.0f, 8, 6, 0); mbo(ex, ey, hx - m * 2, hy + 4, 3.2f, 6, 3, 0);
        { pt_t c = M(hx, hy); bone_hand(c.x, c.y, 0.75f + m * 0.02f, 36 * mz_, 0.25f + 1.6f * mlv_[T_CLAP], (float)-m, 0, 1.0f, 4); { uint32_t e; for (e = an.nb - 19u; e < an.nb; e++) an.b[e].f |= B_FREE | B_HORN; } } } }
      mcore(126, 124 + d, 7.0f + 6.0f * k); cx_ = an.cx; cy_ = an.cy; cr_ = an.cr; an_field(); if (!climbs) mlean_ = 0.0f; if (mahead_ == 2) { mahead_ = 1; vy = was; return; } }
    an.cx = cx_; an.cy = cy_; an.cr = cr_;
    if (climbs) {                                    /* the intro: no cauldron, he comes out of the rift */
        int32_t cut = clamp((int32_t)(my_ + 180.0f * mz_) - vy, 0, (int32_t)cv_h); uint32_t hh = cv_h;
        mc_[8] = mc_[9] = T_FG;
        m_rift(0);
        cv_y1 = cut; cv_h = (uint32_t)cut;
        if (cut > 0) { mstep_ = 2; m_flesh(99.0f, 1.0f); mstep_ = 1; m_parts(); an_core(T_ACC); }
        cv_y1 = y1; cv_h = hh;
        m_rift(1);
        vy = was;
        return;
    }
    for (pass = 0; pass < 2u; pass++) {      /* over the liquid, and under it: seen through, but dim */
        int32_t cut = clamp((int32_t)(my_ + sy * mz_) - vy, 0, (int32_t)cv_h);
        int32_t oy = cv_oy, vv = vy; uint32_t hh = cv_h;
        if (!pass) { cv_y1 = cut; cv_h = (uint32_t)cut; } else { cv_y0 = cut; cv_oy += cut; vy += cut; cv_h -= (uint32_t)cut; for (i = 0; i < 4u; i++) { mc_[i] = blend(T_BG, T_FG, 0.26f); ml_[i] = blend(T_BG, T_FG, 0.16f); } }
        if (cv_y1 > cv_y0) { m_flesh(99.0f, pass ? 0.5f : 1.0f); m_parts(); an_core(mon_[T_KICK] < 0.5f ? T_LOW : pass ? blend(T_BG, T_ACC, 0.8f) : T_ACC); }
        cv_y0 = y0; cv_y1 = y1; cv_oy = oy; vy = vv; cv_h = hh;
    }
    { float cx = 120, Y = my_ + sy * mz_, rx = 104 * mz_, ry = 13 * mz_;
      m_rings(cx, Y, 1.0f, 0.12f, 34.0f * mz_, rx, 0.9f);
      ROUND_(56u, cx, Y, 1.0f, ry / rx, rx, T_FG)
      for (i = 0; i < 4u; i++) { float q = (float)i, x0 = 0, yy0 = 0; uint32_t j; for (j = 0; j <= 28u; j++) { float a = 0.5f * (float)j / 28.0f, c = fm_sin_turns(a + 0.25f), s = fm_sin_turns(a), X = cx + (rx + 7 * mz_ * fm_sin_turns(a) - 7 * q * mz_) * c, Yy = Y + (4 + 62 * mz_ - 7 * q * mz_) * fm_sqrtf(fm_sqrtf(s > 0 ? s * s * s : 0)); if (j) al(x0, yy0, X, Yy, blend(T_BG, T_FG, i ? 0.22f : 1.0f)); x0 = X; yy0 = Yy; } }
      for (m = -1; m <= 1; m += 2) { pt_t t_[4] = {{cx + m * 62 * mz_, Y + 58 * mz_}, {cx + m * 76 * mz_, Y + 50 * mz_}, {cx + m * 86 * mz_, Y + 80 * mz_}, {cx + m * 82 * mz_, Y + 80 * mz_}}; poly(t_, 4, T_FG); } }
    vy = was;
}
/* the end of the intro: the rift closes behind him, and he goes, growing smaller, to where he stands over the tracks (draw_live: the picture begins at row 22), and becomes
 * the one body on the way. e 0: as the climb left him; 1: to the dot as one_body draws him there */
static void old_land(float e)
{
    static float cx_, cy_, cr_; float z = mixf(1.0f, 0.56f, e), y = mixf(mixf(150, 54, mup_) - 38.0f, 22.0f, e), zr = 1.0f - msm(1.25f * e), yr = mixf(158.0f, 136.0f, e); int32_t was = vy;
    mnew_ = e; mstep_ = 2;
    if (mfirst_) { m_new(z, 120.0f * (1.0f - z), y); m_body(0.0f); vy = 0; an_field(); vy = was; cx_ = an.cx; cy_ = an.cy; cr_ = an.cr; }
    an.cx = cx_; an.cy = cy_; an.cr = cr_;
    mz_ = fm_maxf(0.02f, zr); my_ = yr - 158.0f * mz_; mdeep_ = 158.0f + 110.0f / mz_;
    if (zr > 0.02f) m_rift(0);
    m_flesh(99.0f, 1.0f); m_parts(); an_core(T_ACC);
    if (zr > 0.02f) m_rift(1); else { int32_t r = clamp((int32_t)yr - vy, 0, (int32_t)cv_h); if (r < (int32_t)cv_h) cv_rect(0, r, 240, (int32_t)cv_h - r, T_BG); }
    mz_ = z; my_ = y; mdeep_ = 180.0f; mnew_ = 1.0f; mstep_ = 1;
}
static void m_land(float e);                          /* (dancer.h) */
/* the main picture in its two forms: small over the tracks, large over the whole screen; the second strip draws the same body */
static void tribe(int32_t w, int32_t h, int risen)
{
    mfirst_ = vy <= 0 && mahead_ != 1;
    if (mfirst_) m_listen();
    if (risen) rising(w, h); else one_body(w, h);
    if (mahead_ == 1 && !mfirst_) mahead_ = 0;
}
static void tribe_ahead(int32_t w, int32_t h, int32_t top, int risen) { int32_t was = vy; vy = top; mahead_ = 2; tribe(w, h, risen); if (mahead_ == 2) mahead_ = 0; vy = was; }
/* ---- the effects ----------------------------------------------------------------------------------------------------- */
static void m_chests(void)                             /* chests under a beast's skull: ribs come alight up to the knob, the heart rides on top */
{
    static const uint8_t HW[7] = {11, 17, 20, 22, 22, 19, 11};
    uint32_t k, i; int m; static pt_t c[4]; static float r[4]; float kk_ = set.motion ? vz.lv[T_KICK] : 0.0f;
    const float CH_ = 51.0f, B = 119.0f;
    for (k = 0; k < 4u && mfirst_; k++) {
        float X = 30.0f + 60.0f * (float)k, p = mp_[k], lv = p * CH_, on = msm(p * 20.0f), top = B - lv, lo_ = 0.0f, hi_ = lv; pt_t q[16]; uint32_t n = 0;
#define HF_(U) (mixf(HW[(uint32_t)((U) * 5.99f)], HW[(uint32_t)((U) * 5.99f) + 1u], (U) * 5.99f - (float)(uint32_t)((U) * 5.99f)))
        if ((mtwo_ >> k & 1u)) { lo_ = fm_minf(lv, 0.5f * CH_); hi_ = fm_maxf(lv, 0.5f * CH_); on = msm(fm_fabsf(p - 0.5f) * 16.0f); }      /* this one rests at half: what is lit lies between the half and the knob */
        SEC(3u * k); m_tone(3u * k, mwait_ >> k & 1u ? 0.25f : 1.0f, 0); m_tone(3u * k + 1u, 0.0f, 0); ml_[3u * k + 1u] = blend(T_BG, T_FG, 0.26f); m_tone(3u * k + 2u, mwait_ >> k & 1u ? 0.12f : 0.30f + 0.70f * on, 0);
        if (hi_ - lo_ > 1.0f) {                       /* what is in it */
            for (i = 0; i <= 5u; i++) { float u = mixf(lo_, hi_, (float)i / 5.0f) / CH_; q[n++] = M(X - HF_(u), B - CH_ * u); }
            for (i = 0; i <= 5u; i++) { float u = mixf(hi_, lo_, (float)i / 5.0f) / CH_; q[n++] = M(X + HF_(u), B - CH_ * u); }
            shape(S_BODY, q, n, 1);
        }
        SEC(3u * k + 1u); for (m = -1; m <= 1; m += 2) { pt_t g[7]; for (i = 0; i < 7u; i++) g[i] = M(X + m * (HW[i] + 1.0f), B - CH_ * (float)i / 6.0f); shape(S_LINE, g, 7, 2); }
        for (i = 0; i < 6u; i++) {
            float h = 6.5f + 7.8f * (float)i, y = B - h, l = fm_minf(fm_clampf((hi_ - h + 3.5f) / 7.8f, 0.0f, 1.0f), (mtwo_ >> k & 1u) ? fm_clampf((h - lo_ + 3.5f) / 7.8f, 0.0f, 1.0f) : 1.0f), z = HF_(h / CH_) - 4.0f;
            SEC(3u * k + (l > 0.02f ? 0u : 1u)); mbo(X, y + 2.5f, X, y - 3.0f, 4.0f, 0, 0, 0);
            for (m = -1; m <= 1; m += 2) { SEC(3u * k + 1u); if (l < 0.98f) { mbo(X + m * 2, y, X + m * z * 0.8f, y - 2, 1.2f, 0, 0, B_VEIN); mbo(X + m * z * 0.8f, y - 2, X + m * z, y + 4, 1.2f, 0, 0, B_VEIN); }
                SEC(3u * k); if (l > 0.02f) { float a = fm_minf(1.0f, l * 1.6f), b = over(l * 1.6f - 0.6f) / 0.999f; mbo(X + m * 2, y, X + m * mixf(2, z * 0.8f, a), y - 2 * a, 3.6f, 0, 0, B_HORN); if (b > 0.05f) mbo(X + m * z * 0.8f, y - 2, X + m * mixf(z * 0.8f, z, b), mixf(y - 2, y + 4, b), 2.8f, 0, 0, B_HORN); } }
        }
        SEC(3u * k + 2u);
        i = (k + mkind_) & 3u;                         /* whose face */
        if (i == 0u) { m_skull_(S_WHITE, X, 47, 0.42f, -1); for (m = -1; m <= 1; m += 2) m_antler(X + m * 4, 46, (float)m, 0.29f, 1); }
        else if (i == 1u) { MS(S_WHITE, 2, M(X - 13, 56), M(X - 14, 48), M(X - 7, 42), M(X + 2, 42), M(X + 9, 47), M(X + 18, 52), M(X + 25, 61), M(X + 14, 57), M(X + 5, 58), M(X - 5, 61)) MS(S_HOLE, 1, M(X - 3, 48), M(X + 4, 48), M(X + 4, 53), M(X - 2, 54)) MS(S_HOLE, 1, M(X + 12, 51), M(X + 16, 53), M(X + 12, 54)) }
        else if (i == 2u) { MS(S_WHITE, 1, M(X - 10, 45), M(X, 42), M(X + 10, 45), M(X + 11, 52), M(X + 5, 58), M(X + 4, 66), M(X - 4, 66), M(X - 5, 58), M(X - 11, 52)) for (m = -1; m <= 1; m += 2) { MS(S_HOLE, 1, M(X + m * 2.5f, 53), M(X + m * 8, 50), M(X + m * 7, 55)) MC(5.5f, 1, 0, 0, B_HORN, P_(X + m * 9, 46), P_(X + m * 17, 47), P_(X + m * 23, 42), P_(X + m * 23, 34)) } }
        else { MS(S_WHITE, 1, M(X - 8, 42), M(X, 39), M(X + 8, 42), M(X + 9, 50), M(X + 5, 58), M(X + 3, 66), M(X - 3, 66), M(X - 5, 58), M(X - 9, 50)) for (m = -1; m <= 1; m += 2) { MS(S_HOLE, 1, M(X + m * 2.5f, 50), M(X + m * 7, 48), M(X + m * 6, 53)) MC(6.0f, 1.2f, 0, 0, B_HORN, P_(X + m * 6, 42), P_(X + m * 13, 36), P_(X + m * 22, 39), P_(X + m * 24, 48), P_(X + m * 18, 54), P_(X + m * 13, 50)) } }
        c[k] = pt_(X, my_ + top); { float e = !(mtwo_ >> k & 1u) ? p : fm_fabsf(2.0f * p - 1.0f); r[k] = (2.4f + 2.4f * e) * (!(mtwo_ >> k & 1u) ? on : 1.0f); }
    }
    if (mfirst_) an_field();
    if (!mdraw_) return;
    m_flesh(99.0f, 1.0f); m_parts();
    for (k = 0; k < 4u; k++) {
        float X = 60.0f * (float)k, y = my_ + B - 0.5f * CH_, q = r[k] * (1.0f + 0.35f * kk_ * mp_[k]);
        if (q > 0.6f) m_core_(c[k].x, fm_minf(c[k].y, my_ + B - 1.6f * q), q, !(mtwo_ >> k & 1u) || fm_fabsf(mp_[k] - 0.5f) > 0.02f ? mwait_ >> k & 1u ? T_LOW : T_ACC : T_MID);
        if (mtwo_ >> k & 1u) { al(X + 2, y, X + 6, y, T_MID); al(X + 54, y, X + 58, y, T_MID); }      /* its half */
    }
}
static pt_t m_tine(uint32_t k, float u, float H, float g)      /* the way a tine grows: u along it, H how high (down: under nothing) */
{
    uint32_t q = (k + mkind_) & 3u;                  /* straight, twisted, a fork, a crown */
    float X = 30.0f + 60.0f * (float)k, b = (mtwo_ >> k & 1u) ? 74.0f : k == 3u ? 88.0f : 86.0f, s = q == 0u ? -5.0f * fm_sin_turns(0.5f * u * g) : q == 1u ? 6.5f * fm_sin_turns(1.5f * u * g) : q == 2u ? -5.0f * fm_sin_turns(0.42f * u * g) : 5.0f * fm_sin_turns(0.5f * u * g);
    return P_(X + s, b - H * u);
}
static void m_antlers(void)                             /* one skull, a tine of its antlers for each knob, in its velvet; where it grows it lives */
{
    uint32_t k, i, n_; int m; static pt_t c[4]; static float g[4]; float kk_ = set.motion ? vz.lv[T_KICK] : 0.0f; uint16_t gh = blend(T_BG, T_FG, 0.24f);
    m_tone(0, 1, 0); for (k = 0; k < 4u; k++) m_tone(1u + k, mwait_ >> k & 1u ? 0.15f : 1.0f, 0);
    if (mfirst_) {
    SEC(0); m_skull(120, 75, 0.94f, -1);
    MC(9, 9, 7, 7, B_HORN, P_(113, 77), P_(103, 83), P_(90, 87)) MC(9, 9, 7, 7, B_HORN, P_(127, 77), P_(137, 83), P_(150, 87))
    MC(9, 6, 7, 6, B_HORN, P_(90, 87), P_(74, 91), P_(56, 89), P_(41, (mtwo_ & 1u) ? 83 : 90), P_(30, (mtwo_ & 1u) ? 74 : 86)) MC(9, 6, 7, 6, B_HORN, P_(150, 87), P_(166, 93), P_(184, 96), P_(199, mtwo_ & 8u ? 84 : 94), P_(210, mtwo_ & 8u ? 74 : 88))
    for (k = 0; k < 4u; k++) {
        float p = mp_[k], H = (mtwo_ >> k & 1u) ? (p - 0.5f) * 80.0f : p * 53.0f; pt_t a = m_tine(k, 0, H, 1), b; m = k & 1u ? 1 : -1;
        g[k] = (mtwo_ >> k & 1u) ? fm_fabsf(p - 0.5f) * 2.0f : p;
        SEC(1u + k);
        n_ = ((k + mkind_) & 3u) == 1u ? 8u : 6u;      /* the twisted one needs more pieces */
        for (i = 1; i <= n_ && g[k] > 0.03f; i++) {
            float u = (float)i / (float)n_, w = (9.0f - 5.5f * u) * fm_minf(1.0f, 0.6f + g[k]);
            b = m_tine(k, u, H, g[k]); mbo(a.x, a.y, b.x, b.y, w, 8 - 3 * u, 8 - 3 * u, B_HORN);
            if (((k + mkind_) & 3u) == 2u && i == 2u) { float q = msm(g[k] * 1.6f - 0.3f); if (q > 0.05f) MC(5.5f, 2.4f, 5, 4, B_HORN, P_(b.x, b.y), P_(b.x + 11 * q, b.y - 9 * q), P_(b.x + 14 * q, b.y - 26 * q)) }
            if (((k + mkind_) & 3u) == 3u && i == 3u) { float q = msm(g[k] * 1.7f - 0.35f); if (q > 0.05f) { MC(5.5f, 2.2f, 5, 4, B_HORN, P_(b.x, b.y), P_(b.x + 12 * q, b.y - 6 * q), P_(b.x + 17 * q, b.y - 20 * q)) MC(5.5f, 2.2f, 5, 4, B_HORN, P_(b.x, b.y), P_(b.x - 11 * q, b.y - 7 * q), P_(b.x - 15 * q, b.y - 21 * q)) } }
            a = b;
        }
        c[k] = a;
    }
    an_field(); }
    if (!mdraw_) return;
    for (k = 0; k < 4u; k++) for (m = !(mtwo_ >> k & 1u) ? 1 : -1; m <= 1; m += 2) {      /* how far it can grow */
        pt_t a = m_tine(k, 0, 0, 1), b; float H = !(mtwo_ >> k & 1u) ? 53.0f : 40.0f * (float)m;
        for (i = 1; i <= 12u; i++) { b = m_tine(k, (float)i / 12.0f, H, 1); if (i & 1u) al(a.x, my_ + a.y, b.x, my_ + b.y, gh); a = b; }
        al(a.x - 5, my_ + a.y, a.x + 5, my_ + a.y, gh);
    }
    m_flesh(99.0f, 1.0f); m_parts();
    for (k = 0; k < 4u; k++) if (g[k] > 0.03f) m_core_(c[k].x, my_ + c[k].y, 2.6f + 1.6f * g[k] + 1.5f * kk_ * g[k], mwait_ >> k & 1u ? T_LOW : T_ACC);
}
/* four knobs in one strip of the screen, rows 30 to 122 of the stage (vy is 30 as it is drawn). First the bodies (draw 0), before the page waits
 * for the panel, and anew only when a knob has moved; then what they look like (draw 1) */
static void vessels_new(int antlers, int fresh, int draw)
{
    static float was[4]; static uint32_t of;
    uint32_t k, key = 1u + (uint32_t)antlers + 2u * mtwo_ + 32u * mkind_ + 128u * mwait_;
    mdraw_ = draw;
    mfirst_ = 0;
    if (!draw) {
        mfirst_ = fresh || key != of;
        for (k = 0; k < 4u; k++) if (fm_fabsf(was[k] - mp_[k]) > 0.001f) mfirst_ = 1;
        if (mfirst_) { of = key; for (k = 0; k < 4u; k++) was[k] = mp_[k]; m_new(1.0f, 0.0f, 0.0f); }
        hear(T_KICK, cur.t[T_KICK].snd);
        if (!mfirst_) return;
    }
    if (antlers) m_antlers(); else m_chests();
}
#undef P_
