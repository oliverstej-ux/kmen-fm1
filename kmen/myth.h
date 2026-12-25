/* SPDX-License-Identifier: MPL-2.0 */
/* The hidden ones, in the X-ray's hand (shaman.h): found by who looks for them: large picture up, SEL held, the thirteenth white key three times; again: the next one.
 *   1 KUKULKAN   the feathered serpent of Yucatan: vertebrae, ribs, and a feather on every other one
 *   2 CAMAZOTZ   the bat of the House of Bats in Xibalba; what he carries off is the head of Hunahpu (Popol Vuh)
 *   3 THE TWINS  Hunahpu and Xbalanque play ball against the lords of death: the ball goes from hip to hip with the kick
 * (McKenna was the fourth; since 1.07 he has a chapter of the tale to himself)
 * All in screen pixels. White at rest, one green thing; a track moves its part */
#define P_ pt_
static void my_plume(float x, float y, float ux, float uy, float l, float w)      /* a shaft that way, a little bent, and its vane on both sides */
{
    float ex = x + ux * l, ey = y + uy * l, cx = x + ux * 0.55f * l - uy * 0.05f * l, cy = y + uy * 0.55f * l + ux * 0.05f * l, nx = -uy * w, ny = ux * w;
    mbo(x, y, cx, cy, 2.0f, 0, 0, B_HORN); mbo(cx, cy, ex, ey, 2.0f, 0, 0, B_HORN);
    if (w > 0.0f) MS(S_LINE, 2, M(mixf(x, ex, 0.2f), mixf(y, ey, 0.2f)), M(cx + nx, cy + ny), M(mixf(x, ex, 0.9f) + 0.7f * nx, mixf(y, ey, 0.9f) + 0.7f * ny), M(mixf(x, ex, 1.08f), mixf(y, ey, 1.08f)), M(mixf(x, ex, 0.9f) - 0.7f * nx, mixf(y, ey, 0.9f) - 0.7f * ny), M(cx - nx, cy - ny), M(mixf(x, ex, 0.2f), mixf(y, ey, 0.2f)))
}
static void my_feather(float x, float y, float a, float l, float w, int line) { float uy, ux = pol(a, 1.0f, &uy); my_plume(x, y, ux, uy, l, line ? w : 0.0f); }
static void my_kukulkan(void)
{
    static const uint8_t W[10][2] = {{24, 122}, {30, 172}, {84, 196}, {158, 194}, {208, 166}, {182, 132}, {122, 140}, {72, 128}, {58, 94}, {84, 66}};
    float px = 0, py = 0, k = mlv_[T_KICK], ba = mlv_[T_BASS], hx, hy, gape = 0.25f + 0.9f * fm_maxf(k * 0.6f, mlv_[T_ACID]); uint32_t i, j;
    m_tone(0, 1, k); m_tone(1, 1, ba); m_tone(2, 1, mlv_[T_HAT]); ml_[2] = blend(T_BG, T_FG, 0.55f + 0.45f * mlv_[T_HAT]);
    for (i = 0; i <= 32u; i++) {
        float q = 9.0f * (float)i / 32.0f, u = (float)i / 32.0f, t, t2, t3, x, y, dx, dy, l, r; const uint8_t *A, *B, *C, *D;
        j = (uint32_t)q; if (j > 8u) j = 8u; t = q - (float)j; t2 = t * t; t3 = t2 * t; A = W[j ? j - 1u : 0u]; B = W[j]; C = W[j + 1u]; D = W[j < 8u ? j + 2u : 9u];
        x = 0.5f * (2 * B[0] + (C[0] - A[0]) * t + (2 * A[0] - 5 * B[0] + 4 * C[0] - D[0]) * t2 + (3 * B[0] - A[0] - 3 * C[0] + D[0]) * t3);
        y = 0.5f * (2 * B[1] + (C[1] - A[1]) * t + (2 * A[1] - 5 * B[1] + 4 * C[1] - D[1]) * t2 + (3 * B[1] - A[1] - 3 * C[1] + D[1]) * t3) + (4.0f + 6.0f * ba) * fm_sin_turns(2.0f * u - 0.25f * (set.motion ? vz.bt : 0.0f)) * (1.0f - u) * u * 2.0f;
        if (i) {
            dx = x - px; dy = y - py; l = 1.0f / fm_maxf(0.5f, fm_sqrtf(dx * dx + dy * dy)); dx *= l; dy *= l; r = 3.0f + 11.0f * fm_sin_turns(0.40f * u + 0.03f);
            SEC(0); an.cb = i; mbo(px, py, x, y, 2.4f + 2.4f * fm_sin_turns(0.42f * u), r, r, 0);
            if (i > 3u) for (j = 0; j < 2u; j++) { float m = j ? 1.0f : -1.0f, bx = x - dx * r * 0.2f - dy * m * r * 0.62f, by = y - dy * r * 0.2f + dx * m * r * 0.62f; SEC(1); an.cb = 2u * i + j; mbo(bx, by, x, y, 1.9f, 0, 0, B_HORN | B_FREE); }
if (i > 3u && i < 27u && i % 2u == 0u) { float sw_ = 0.95f - 0.25f * mlv_[T_HAT], vx = -dy - dx * sw_, vy_ = dx - dy * sw_, q_l = 1.0f / fm_sqrtf(vx * vx + vy_ * vy_); SEC(2); an.cb = 2u * i; my_plume(x - dy * (r + 1), y + dx * (r + 1), vx * q_l, vy_ * q_l, 19, 3.2f); }      /* the plumes on his back */
        }
        px = x; py = y;
    }
    hx = px + 14; hy = py - 6;
    for (i = 0; i < 5u; i++) { SEC(2); my_feather(12 + 3 * (float)i + 6, 118 - 2 * (float)i, 0.66f + 0.045f * (float)i, 24, 3, 0); }      /* the tail's plumes */
    for (i = 0; i < 9u; i++) { float a = 0.46f + 0.052f * (float)i + 0.012f * mlv_[T_HAT] * ((float)i - 4.0f); SEC(3); mc_[3] = mc_[0]; ml_[3] = blend(T_BG, T_FG, 0.6f); my_feather(hx - 13, hy + 2, a, i & 1u ? 56 : 46, 5.5f, 1); }
    SEC(0); m_snake(hx, hy, 2.5f, 1, gape);
    SEC(4); m_tone(4, 1, 0); MC(1.8f, 1.4f, 0, 0, B_HORN, P_(hx + 26, hy + 9 + 6 * gape), P_(hx + 58, hy + 8 + 6 * gape), P_(hx + 72, hy + 3 + 5 * gape)) mbo(hx + 58, hy + 8 + 6 * gape, hx + 71, hy + 14 + 6 * gape, 1.4f, 0, 0, B_HORN);
    mcore(178, 163, 8 + 6 * k);                       /* what he has rolled himself round */
}
static void my_camazotz(void)
{
    float k = mlv_[T_KICK], f = 14.0f * mlv_[T_HAT] + 5.0f * k, sc = 6.0f * mlv_[T_ACID]; int m; uint32_t i;
    m_tone(0, 1, k); m_tone(1, 1, mlv_[T_HAT]); m_tone(2, 1, 0); ml_[1] = blend(T_BG, T_FG, 0.45f); ml_[2] = blend(T_BG, T_FG, 0.7f);
    for (m = -1; m <= 1; m += 2) {
        const float X = 120, wx = 58, wy = 84 - f; pt_t s = P_(X + m * 13, 104), e = P_(X + m * 40, 128 - 0.3f * f), w = P_(X + m * wx, wy), t1 = P_(X + m * 114, 72 - 1.4f * f), t2 = P_(X + m * 112, 138 - 0.9f * f), t3 = P_(X + m * 76, 178 - 0.4f * f), a = P_(X + m * 13, 186);
        pt_t c1 = P_(mixf(w.x, t1.x, 0.52f), mixf(w.y, t1.y, 0.5f) - 13), c2 = P_(mixf(w.x, t2.x, 0.55f) + m * 11, mixf(w.y, t2.y, 0.5f) - 4), c3 = P_(mixf(w.x, t3.x, 0.55f) + m * 8, mixf(w.y, t3.y, 0.5f));
        SEC(1);
        MS(S_LINE, 3, M(s.x, s.y - 4), M(X + m * 34, 98 - 0.6f * f), M(w.x, w.y - 3), M(c1.x, c1.y - 1), M(t1.x, t1.y), M(X + m * 101, 106 - 1.1f * f), M(t2.x, t2.y), M(X + m * 88, 150 - 0.6f * f), M(t3.x, t3.y), M(X + m * 44, 166 - 0.2f * f), M(a.x, a.y))      /* the skin of the wing, hung between the fingers */
        for (i = 0; i < 4u; i++) { float u = 0.2f + 0.2f * (float)i; mbo(e.x, e.y, mixf(t3.x, a.x, u), mixf(t3.y, a.y, u) - 5, 1.2f, 0, 0, B_VEIN); }
        mbo(s.x, s.y, e.x, e.y, 5.0f, 6, 4, 0); mbo(e.x, e.y, w.x, w.y, 3.8f, 4, 2.5f, 0);
        MC(3.0f, 1.4f, 0, 0, B_HORN, w, c1, t1) MC(3.0f, 1.4f, 0, 0, B_HORN, w, c2, t2) MC(3.0f, 1.4f, 0, 0, B_HORN, w, c3, t3)
        MC(3.6f, 1.0f, 0, 0, B_HORN, w, P_(w.x + m * 2, w.y - 12), P_(w.x - m * 5, w.y - 19))      /* the thumb, a claw */
        SEC(0);
        mbo(X + m * 5, 98, s.x + m * 2, s.y - 1, 3.0f, 4, 4, 0);
        for (i = 0; i < 6u; i++) { float y = 104 + 7.6f * (float)i, z = 19.0f - 0.6f * ((float)i - 2.0f) * ((float)i - 2.0f); MC(2.8f, 1.8f, 0, 0, B_HORN, P_(X + m * 3, y), P_(X + m * z * 0.8f, y - 1), P_(X + m * z, y + 6), P_(X + m * z * 0.6f, y + 11)) }
        MC(4.0f, 2.8f, 5, 2, 0, P_(X + m * 7, 162), P_(X + m * 20, 172), P_(X + m * 13, 188)) for (i = 0; i < 3u; i++) mbo(X + m * 13, 188, X + m * (8.0f + 5.0f * (float)i), 200 - (i == 2u ? 3 : 0), 2.0f, 0, 0, B_HORN);
        /* ears, and the skull */
        SEC(2); MS(S_LINE, 3, M(X + m * 9, 54), M(X + m * 16, 32), M(X + m * 32, 14 - 0.5f * f), M(X + m * 37, 38), M(X + m * 24, 62)) for (i = 0; i < 3u; i++) mbo(X + m * (18.0f + 3 * (float)i), 56 - 4.0f * (float)i, X + m * (28.0f + 1.5f * (float)i), 24 + 6 * (float)i, 1.2f, 0, 0, B_VEIN);
    }
    SEC(0);
    for (i = 0; i < 9u; i++) mbo(120, 96 + 7.6f * (float)i, 120, 101.5f + 7.6f * (float)i, 4.4f, 16, 14, 0);
    MS(S_BONE, 1, M(106, 158), M(120, 163), M(134, 158), M(130, 168), M(120, 172), M(110, 168))
    MS(S_BONE, 1, M(104, 54), M(112, 47), M(128, 47), M(136, 54), M(140, 64), M(135, 73), M(131, 84), M(127, 80), M(124, 88), M(120, 82), M(116, 88), M(113, 80), M(109, 84), M(105, 73), M(100, 64))
    MS(S_WHITE, 1, M(120, 34), M(125, 50), M(127, 66), M(120, 70), M(113, 66), M(115, 50))      /* the leaf on his nose is his knife */
    for (m = -1; m <= 1; m += 2) { MS(S_HOLE, 1, M(120 + m * 8, 62), M(120 + m * 16, 57), M(120 + m * 17, 64), M(120 + m * 11, 68)) MS(S_HOLE, 1, M(120 + m * 1.5f, 71), M(120 + m * 5, 72), M(120 + m * 4, 76)) MS(S_HOLE, 1, M(120 + m * 2, 40), M(120 + m * 2.6f, 60), M(120 + m * 1.2f, 60)) MC(3.0f, 2.4f, 0, 0, 0, P_(120 + m * 15, 74), P_(120 + m * 11, 90 + sc), P_(120 + m * 3, 96 + sc)) MC(3.0f, 0.8f, 0, 0, B_HORN, P_(120 + m * 8, 94 + sc), P_(120 + m * 8, 86 + sc)) }
    /* the head he took */
    SEC(3); m_tone(3, 1, 0); { float y = 212 + 2.0f * k; MS(S_WHITE, 2, M(108, y - 2), M(112, y - 11), M(120, y - 14), M(128, y - 11), M(132, y - 2), M(129, y + 7), M(125, y + 11), M(124, y + 18), M(116, y + 18), M(115, y + 11), M(111, y + 7)) for (m = -1; m <= 1; m += 2) MS(S_HOLE, 1, M(120 + m * 2.5f, y), M(120 + m * 8, y - 2), M(120 + m * 8, y + 4), M(120 + m * 4, y + 5)) MS(S_HOLE, 1, M(120, y + 5), M(122, y + 9), M(118, y + 9)) for (i = 0; i < 3u; i++) mbo(117 + 3 * (float)i, y + 19, 116.5f + 3.4f * (float)i, y + 25, 1.4f, 0, 0, B_VEIN); }
    mcore(123, 122, 7 + 6 * k);
}
static void my_player(uint32_t s, float X, float m, float low, uint32_t kind, float hit)      /* one of the two, looking to the side m; low: how deep he goes under the ball */
{
    uint32_t i; float y = 6.0f * low, lean = m * (7.0f + 5.0f * low), hx = X + lean + m * 3, hy = 52 + y, px_ = X - m * 2, py = 138 + y, nx = X + lean, ny = 82 + y;
    SEC(s); m_tone(s, 1, hit); m_tone(s + 1u, 1, hit); ml_[s + 1u] = blend(T_BG, T_FG, 0.6f);
    for (i = 0; i < 7u; i++) { float a = (float)i / 7.0f, b = a + 0.10f; mbo(mixf(nx, px_, a) - m * 5 * fm_sin_turns(0.5f * a), mixf(ny, py, a), mixf(nx, px_, b) - m * 5 * fm_sin_turns(0.5f * b), mixf(ny, py, b), 4.2f, 12, 11, 0); }
    for (i = 0; i < 5u; i++) { float a = 0.06f + 0.115f * (float)i, x = mixf(nx, px_, a) - m * 5 * fm_sin_turns(0.5f * a), Y = mixf(ny, py, a), z = 17.0f - 0.9f * ((float)i - 2.0f) * ((float)i - 2.0f); MC(2.6f, 1.6f, 0, 0, B_HORN, P_(x, Y), P_(x + m * z * 0.7f, Y - 1), P_(x + m * z, Y + 5), P_(x + m * z * 0.75f, Y + 9)) mbo(x, Y, x - m * 7, Y + 5, 1.4f, 0, 0, B_VEIN); }
    /* the yoke of the players, a stone round the hips */
    MS(S_WHITE, 2, M(px_ - m * 13, py - 5), M(px_ + m * 4, py - 9), M(px_ + m * 21, py - 7), M(px_ + m * 25, py + 1), M(px_ + m * 19, py + 6), M(px_ + m * 2, py + 7), M(px_ - m * 13, py + 5)) MS(S_HOLE, 1, M(px_ - m * 8, py - 1), M(px_ + m * 17, py - 2.4f), M(px_ + m * 17, py), M(px_ - m * 8, py + 1.4f))
    /* legs: one bent before him, one stretched behind */
    MC(5.0f, 3.6f, 7, 3, 0, P_(px_ + m * 6, py + 6), P_(px_ + m * 26, py + 32 - 0.3f * y), P_(px_ + m * 15, 216)) mbo(px_ + m * 14, 217, px_ + m * 28, 219, 3.2f, 0, 0, 0);
    MC(5.0f, 3.6f, 7, 3, 0, P_(px_ - m * 5, py + 6), P_(px_ - m * 11, py + 40 - 0.4f * y), P_(px_ - m * 33, 212)) mbo(px_ - m * 34, 213, px_ - m * 23, 219, 3.2f, 0, 0, 0);
    /* arms: out for balance */
    MC(3.6f, 2.6f, 5, 2, 0, P_(nx, ny + 4), P_(nx - m * 20, ny + 22), P_(nx - m * 39, ny + 10 - 5 * hit)) MC(3.6f, 2.6f, 5, 2, 0, P_(nx, ny + 4), P_(nx + m * 16, ny + 25), P_(nx + m * 33, ny + 12 - 5 * hit))
    for (i = 0; i < 4u; i++) { float z = -5.0f + 3.4f * (float)i; mbo(nx - m * 39, ny + 10 - 5 * hit, nx - m * 50, ny + 5 + z - 5 * hit, 1.6f, 0, 0, B_HORN); mbo(nx + m * 33, ny + 12 - 5 * hit, nx + m * 43, ny + 5 + z - 5 * hit, 1.6f, 0, 0, B_HORN); }
    /* the skull from the side */
    mbo(hx - m * 3, hy + 14, nx, ny, 3.4f, 0, 0, 0);
#undef H_
#define H_(A, B) M(hx + m * (A), hy + (B))
    MS(S_WHITE, 2, H_(-16, 0), H_(-13, -12), H_(-2, -18), H_(9, -14), H_(14, -4), H_(14, 4), H_(18, 9), H_(15, 12), H_(16, 16), H_(6, 16), H_(-2, 10), H_(-11, 10))
    MC(2.8f, 2.4f, 0, 0, 0, P_(hx - m * 2, hy + 11), P_(hx + m * 2, hy + 22), P_(hx + m * 14, hy + 21))
    MS(S_HOLE, 2, H_(5, -3), H_(11, -4), H_(12, 3), H_(6, 4)) MS(S_HOLE, 1, H_(13, 6), H_(16, 9), H_(13, 10))
    SEC(s + 1u);
    if (!kind) for (i = 0; i < 5u; i++) my_feather(hx - m * (4.0f + 1.5f * (float)i), hy - 15 + 1.4f * (float)i, m > 0 ? 0.72f - 0.052f * (float)i : 0.78f + 0.052f * (float)i, 30 - 2.0f * (float)i, 3.4f, 1);      /* Hunahpu, his plumes */
    else {                                            /* Xbalanque: a jaguar's ears, its spots on his skin */
        MS(S_WHITE, 1, H_(-10, -12), H_(-13, -26), H_(-3, -17)) MS(S_WHITE, 1, H_(1, -17), H_(3, -29), H_(9, -15));
        for (i = 0; i < 9u; i++) { static const int8_t SP[9][2] = {{-14, 96}, {-17, 108}, {-13, 120}, {15, 156}, {23, 168}, {-15, 164}, {-20, 180}, {10, 200}, {-26, 196}}; float x = X + m * (float)SP[i][0], Y = (float)SP[i][1] + 0.6f * y; MS(S_LINE, 1, M(x - 3, Y), M(x, Y - 3), M(x + 3, Y), M(x + 1, Y + 3), M(x - 2, Y + 2.5f)) }
    }
#undef H_
}
static float my_by, my_bx;
static void my_twins(void)
{
    float b = playing && set.motion ? vz.bt : 0.25f, u = b - fm_floorf(b), go = (uint32_t)b & 1u ? 1.0f - u : u, k = mlv_[T_KICK]; int right = ((uint32_t)b & 1u) != 0u;      /* a beat there, a beat back: it leaves a hip on the kick */
    my_player(0, 50, 1, right ? 0.0f : k, 0, right ? 0.3f : k); my_player(2, 190, -1, right ? k : 0.0f, 1, right ? k : 0.3f);
    my_bx = mixf(82, 158, go); my_by = 132 - 4.0f * 62.0f * u * (1.0f - u);
    mcore(my_bx, my_by, 9);
}
static void myth(int32_t w, int32_t h)
{
    int32_t was = vy, big = h > 130, off = big ? (myth_ == 1 ? 40 : 60) : 0; static float cx_, cy_, cr_; (void)w;
    mfirst_ = vy <= 0;
    if (mfirst_) m_listen();
    vy = was - off;
    if (mfirst_) m_new(big ? 1.0f : 0.5f, big ? 0.0f : 60.0f, big ? -(float)off : 0.0f);
    m_rings(120.0f, my_ + 120.0f * mz_, 1.12f, 0.94f, 14.0f, 230.0f, 0.30f);
    if (mfirst_) { if (myth_ == 1) my_kukulkan(); else if (myth_ == 2) my_camazotz(); else my_twins(); an_field(); cx_ = an.cx; cy_ = an.cy; cr_ = an.cr; }
    an.cx = cx_; an.cy = cy_; an.cr = cr_;
    mstep_ = 2; m_flesh(a_age[0] * 62.0f, 1.0f); mstep_ = 1; m_parts();
    if (big && myth_ == 3) { ROUND_(36u, 120, my_ + 34, 1.0f, 1.0f, 21.0f, T_FG) ROUND_(36u, 120, my_ + 34, 1.0f, 1.0f, 20.0f, T_FG) ROUND_(28u, 120, my_ + 34, 1.0f, 1.0f, 9.0f, T_MID) { uint32_t i; for (i = 0; i < 12u; i++) { float y, x = pol((float)i / 12.0f, 1.0f, &y); al(120 + 11 * x, my_ + 34 + 11 * y, 120 + 18 * x, my_ + 34 + 18 * y, T_LOW); } } al(4, my_ + 222, 236, my_ + 222, T_MID); }
    if (myth_ == 3) m_core_(an.cx, an.cy, an.cr, T_ACC); else an_core(T_ACC);
    vy = was;
}
#undef P_
