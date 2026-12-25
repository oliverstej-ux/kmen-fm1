/* SPDX-License-Identifier: MPL-2.0 */
/* THE TALE, the chapters between the sun and the seed, beats 217 to 322 of its own count (217 is 117 of tale.h, 322 is 122: t_clock). One story, one camera:
 *  217 the wheel of days leans over: it is a ship above the jungle, and its light goes down to the ground
 *  230 a tier of the pyramid with every blow      241 what crept out of the dust climbs it and with every tier becomes more of a man
 *  251 the one who came with the ship gives him the light; between them the door of the temple, and into its dark we go
 *  254 a mushroom shines in it: Terence McKenna holds it, eats it      268 into the glass of his spectacles
 *  271 the machine elves, who sing things into being      281 all of it winds up into one spiral
 *  285 which is the groove of a loudspeaker: back, until the whole wall stands there and those who dance before it
 *  293 one of them lays it on his tongue      301 the loudspeaker opens, he falls in, down its rings, smaller and smaller, until he is a light over the jungle: the seed
 * Contours and black; green only what is alive, and light only close round it */
#define PX 60.0f                                      /* the pyramid: under the ship, over the seed */
#define NTIER 9
static float t2k_(float at) { return tt_ - at; }
static void wl(float x0, float y0, float x1, float y1, int thick, uint16_t c) { pt_t a = TW(x0, y0), b = TW(x1, y1); tl_(a.x, a.y, b.x, b.y, thick, c); }
static void wdisc(float x, float y, float r, uint16_t c) { pt_t a = TW(x, y); disc(a.x, a.y, r * mz_, c); }
/* a shape out of small numbers, s times as large at (x, y), looking to the side m; fill below 0: only its line; line below 0: only filled */
static void wshape(const int8_t (*q)[2], uint32_t n, float x, float y, float s, float m, int32_t fill, int32_t line, int thick)
{
    pt_t p[20]; uint32_t i; for (i = 0; i < n && i < 20u; i++) p[i] = TW(x + m * s * (float)q[i][0], y + s * (float)q[i][1]);
    if (fill >= 0) poly(p, n, (uint16_t)fill);
    if (line >= 0) tline(p, n, thick, (uint16_t)line, 1);
}
static void wbone(pt_t a, pt_t b, float w, uint16_t c)      /* on the stage; the night round it, so that it lies before what is behind */
{
    if (fm_maxf(a.y, b.y) < tra_ - 4.0f || fm_minf(a.y, b.y) > trb_ + 4.0f || fm_maxf(a.x, b.x) < -4.0f || fm_minf(a.x, b.x) > 244.0f) return;
    if (w < 1.7f) { tl_(a.x, a.y, b.x, b.y, w > 0.9f, c); return; }
    bar_(a.x, a.y, b.x, b.y, w + 2.6f, T_BG); bar_(a.x, a.y, b.x, b.y, w, c);
    if (w > 3.4f) { disc(a.x, a.y, 0.62f * w, c); disc(b.x, b.y, 0.62f * w, c); }
}
/* ---- one who walks on bones, from the side, a hundred high; ape 1 still on all fours, 0 upright -------------------------------- */
typedef struct { float x, y, s, m, rot, ape, ph, go, hx, hy, hw, bx, by, bw, jaw, tilt, stag; uint8_t own; } hum_t;      /* stag: how much his skull has become the shaman's; (x, y) his feet; rot he turns round his middle; ph, go his steps; (hx, hy) and (bx, by) where his hands are, by hw and bw */
static hum_t hu_;
static float huc_, hud_;
static pt_t HQ_(float X, float Y) { float a = hu_.m * X, b = Y + 52.0f; return TW(hu_.x + hu_.s * (a * huc_ - b * hud_), hu_.y + hu_.s * (a * hud_ + b * huc_ - 52.0f)); }
static struct { float x, y, c, d; } hh_;              /* his head */
static pt_t HE_(float X, float Y) { return HQ_(hh_.x + X * hh_.c - Y * hh_.d, hh_.y + X * hh_.d + Y * hh_.c); }
static void hum_at(void)                              /* where his neck and his head are */
{
    float a = hu_.ape, hip = mixf(-50.0f, -27.0f, a) - 2.0f * hu_.go * fm_fabsf(fm_sin_turns(hu_.ph)), dy, dx = pol(0.75f + mixf(0.012f, 0.185f, a) + 0.012f * hu_.go, 36.0f, &dy);
    huc_ = fm_sin_turns(hu_.rot + 0.25f); hud_ = fm_sin_turns(hu_.rot);
    hh_.x = dx + mixf(4.0f, 9.0f, a); hh_.y = hip + dy - mixf(8.0f, 3.0f, a); hh_.c = fm_sin_turns(hu_.tilt + 0.25f); hh_.d = fm_sin_turns(hu_.tilt);
}
static void t_hum(void)
{
    static const int8_t MAN[12][2] = {{-11, -2}, {-11, -10}, {-5, -16}, {4, -16}, {9, -11}, {10, -6}, {13, 0}, {11, 2}, {11, 6}, {5, 6}, {0, 3}, {-7, 4}}, APE[12][2] = {{-11, -2}, {-10, -8}, {-5, -11}, {2, -11}, {8, -8}, {14, -5}, {22, 0}, {23, 3}, {18, 6}, {8, 6}, {1, 4}, {-7, 4}};
    float a = hu_.ape, hip = mixf(-50.0f, -27.0f, a), lean = mixf(0.012f, 0.185f, a) + 0.012f * hu_.go, dx, dy, nx, ny, w = hu_.s * mz_, sx, sy; uint32_t i, s; uint16_t far_ = tg_(0.42f); pt_t p[12];
    hum_at();
    hip -= 2.0f * hu_.go * fm_fabsf(fm_sin_turns(hu_.ph));
    dx = pol(0.75f + lean, 36.0f, &dy); nx = dx; ny = hip + dy; sx = nx - 0.16f * dx; sy = ny - 0.16f * dy;
    { pt_t o = HQ_(0, -50); if (o.y + 80.0f * w < tra_ || o.y - 90.0f * w > trb_ || o.x + 80.0f * w < 0.0f || o.x - 80.0f * w > 240.0f) return; }
    for (s = 0; s < 2u; s++) {                        /* what is farther first: a leg, an arm; then the body; then the nearer ones */
        uint16_t c = s ? T_FG : far_; float q = frac(hu_.ph + 0.5f * (float)s), fx = q < 0.5f ? 14.0f - 56.0f * q : -14.0f + 28.0f * msm(2.0f * q - 1.0f), fy = q < 0.5f ? 0.0f : 9.0f * fm_sin_turns(q - 0.5f), kx, ky, ex, ey, hx, hy, l1 = mixf(24.5f, 18.0f, a);
        fx = mixf(s ? 5.0f : -7.0f, fx, hu_.go); fy *= hu_.go;
        t_ik(0, hip, fx, -4.0f - fy, l1, l1, -1.0f, &kx, &ky);
        wbone(HQ_(0, hip), HQ_(kx, ky), 3.4f * w, c); wbone(HQ_(kx, ky), HQ_(fx, -4.0f - fy), 2.8f * w, c); wbone(HQ_(fx - 3, -1.5f - fy), HQ_(fx + 8, -0.5f - fy), 2.0f * w, c);
        hx = mixf(sx + 7 - 9.0f * fm_sin_turns(hu_.ph + 0.5f * (float)s + 0.25f) * hu_.go, sx + 9 + 6.0f * fm_sin_turns(hu_.ph + 0.5f * (float)s), a); hy = mixf(sy + 40, -2.0f, a);
        if (s) { hx = mixf(hx, hu_.hx, hu_.hw); hy = mixf(hy, hu_.hy, hu_.hw); } else { hx = mixf(hx, hu_.bx, hu_.bw); hy = mixf(hy, hu_.by, hu_.bw); }
        if (s) {
            pt_t was = HQ_(0, hip), g; float bx = 0, by = 0;
            for (i = 1; i <= 7u; i++) { float u = (float)i / 7.0f, b = -3.5f * fm_sin_turns(0.5f * u); g = HQ_(nx * u + b, mixf(hip, ny, u)); wbone(was, g, 2.6f * w, c); was = g; }      /* the spine, bent as a spine is */
            for (i = 0; i < 5u; i++) { static const uint8_t RW[5] = {9, 13, 14, 13, 10}; float u = 0.88f - 0.125f * (float)i, r = (float)RW[i], X = nx * u - 3.0f, Y = mixf(hip, ny, u); pt_t q0 = HQ_(X, Y), q1 = HQ_(X + 0.75f * r, Y + 1.5f), q2 = HQ_(X + r, Y + 6), q3 = HQ_(X + 0.7f * r, Y + 9.5f); (void)bx; (void)by; if (w > 0.9f) { wbone(q0, q1, 1.5f * w, c); wbone(q1, q2, 1.4f * w, c); wbone(q2, q3, 1.2f * w, c); } else { al(q0.x, q0.y, q2.x, q2.y, c); al(q2.x, q2.y, q3.x, q3.y, c); } }
            if (a > 0.03f) { pt_t v[15]; float X = -5, Y = hip, l = 5.2f * msm(1.6f * a); v[0] = HQ_(X, Y); for (i = 1; i < 15u; i++) { float u = (float)i / 14.0f, yy, xx = pol(0.40f + 0.12f * u + 1.15f * u * u * u + 0.03f * fm_sin_turns(0.25f * tc_ - 0.6f * u), l * (1.0f - 0.45f * u), &yy); X += xx; Y += yy; v[i] = HQ_(X, Y); } for (i = 1; i < 15u; i++) wbone(v[i - 1u], v[i], (2.4f - 0.09f * (float)i) * w, c); }      /* an ape's tail; it goes as he stands up */
            { pt_t v[5] = {HQ_(-7, hip - 4), HQ_(2, hip - 5), HQ_(6, hip), HQ_(1, hip + 5), HQ_(-5, hip + 4)}; poly(v, 5, c); }
            if (!hu_.own) {
            for (i = 0; i < 12u; i++) { static const int8_t STAG[12][2] = {{-9, 1}, {-9, -5}, {-3, -10}, {5, -9}, {12, -4}, {18, 0}, {25, 3}, {28, 7}, {24, 9}, {12, 6}, {3, 6}, {-5, 5}}; float X = mixf(MAN[i][0], APE[i][0], a), Y = mixf(MAN[i][1], APE[i][1], a); p[i] = HE_(mixf(X, STAG[i][0], hu_.stag), mixf(Y, STAG[i][1], hu_.stag)); }      /* the skull */
            wbone(HQ_(nx, ny), HE_(-4, 3), 2.6f * w, c);
            { pt_t v[14]; for (i = 0; i < 12u; i++) v[i] = P_(p[i].x, p[i].y); if (w > 0.8f) tline(v, 12, 1, T_BG, 1); }
            poly(p, 12, c);
            { pt_t e = HE_(mixf(5.0f, 6.0f, a), mixf(mixf(-6.0f, -5.0f, a), -3.0f, hu_.stag)), n = HE_(mixf(mixf(10.5f, 19.0f, a), 22.0f, hu_.stag), mixf(0.5f, 5.0f, hu_.stag)); toval(e.x, e.y, 3.4f * w, 3.6f * w, T_BG); if (hu_.stag > 0.3f) disc(e.x, e.y, 1.9f * w * hu_.stag, T_ACC); if (w > 0.9f) toval(n.x, n.y, 1.4f * w, 2.0f * w, T_BG); }
            { float j = 2.0f + 9.0f * hu_.jaw; pt_t v0 = HE_(-3, 4), v1 = HE_(-1, 9 + 0.4f * j), v2 = HE_(mixf(mixf(9.0f, 17.0f, a), 21.0f, hu_.stag), 9.0f + j), v3 = HE_(mixf(mixf(10.5f, 20.0f, a), 23.0f, hu_.stag), 7.5f + j); wbone(v0, v1, 2.0f * w, c); wbone(v1, v2, 2.0f * w, c); if (w > 0.9f) wbone(v2, v3, 1.6f * w, c); }
            } else wbone(HQ_(nx, ny), HE_(-5, 3), 3.2f * w, c);
        }
        t_ik(sx, sy, hx, hy, mixf(20.0f, 23.0f, a), mixf(21.0f, 24.0f, a), 1.0f, &ex, &ey);
        wbone(HQ_(sx, sy), HQ_(ex, ey), 2.6f * w, c); wbone(HQ_(ex, ey), HQ_(hx, hy), 2.2f * w, c);
        for (i = 0; i < 3u; i++) { float yy, xx = pol((s ? hu_.hw : hu_.bw) > 0.5f ? 0.93f + 0.05f * (float)i : 0.12f + 0.06f * (float)i, 7.5f, &yy); wbone(HQ_(hx, hy), HQ_(hx + xx, hy + yy), 1.1f * w, c); }
    }
}
static void t_antlers(float g)                        /* they grow as he comes to the top: he is the shaman */
{
    static const int8_t A[5][2] = {{-3, -9}, {-10, -18}, {-12, -29}, {-6, -39}, {2, -46}}, T[3][3] = {{1, 0, -24}, {2, -2, -36}, {3, -14, -47}}; uint32_t i, s; float w = hu_.s * mz_; if (g < 0.03f) return;
    for (s = 0; s < 2u; s++) {
        float o = s ? 0.0f : 6.0f; uint16_t c = s ? T_FG : tg_(0.45f); pt_t a = HE_(-3 + o, -9);
        for (i = 1; i < 5u; i++) {
            float k = fm_clampf(4.6f * g - (float)(i - 1u), 0.0f, 1.0f), n = fm_clampf(4.6f * g - (float)i, 0.0f, 1.0f); pt_t b = HE_(mixf(A[i - 1u][0], A[i][0], k) + o, mixf(A[i - 1u][1], A[i][1], k)); if (k <= 0.0f) break;
            wbone(a, b, (3.6f - 0.5f * (float)i) * w, c); if (i < 4u && n > 0.0f) wbone(b, HE_(mixf(A[i][0], T[i - 1u][1], n) + o, mixf(A[i][1], T[i - 1u][2], n)), 1.9f * w, c); a = b;
        }
    }
}
/* the one who came with the ship: tall, thin, a head too large, no mouth; from the side m, its hand held out */
static void t_star(float x, float y, float s, float m, float g)      /* g: how far the hand reaches */
{
    static const int8_t HD[12][2] = {{-9, -4}, {-15, -14}, {-14, -26}, {-5, -34}, {6, -34}, {14, -27}, {15, -16}, {11, -5}, {6, 3}, {2, 6}, {-2, 5}, {-6, 1}}, E1[6][2] = {{0, -13}, {5, -17}, {12, -17}, {14, -13}, {9, -8}, {4, -8}}; float w = s * mz_, k = 0.6f * a_k, ex, ey, hx, hy; uint32_t i, q; uint16_t far_ = tg_(0.42f);
#define SP(X, Y) TW(x + m * s * (X), y + s * (Y))
    for (q = 0; q < 2u; q++) { float X = q ? 4.0f : -4.0f; uint16_t c = q ? T_FG : far_; wbone(SP(0.5f * X, -62), SP(X - 1.5f, -32), 2.2f * w, c); wbone(SP(X - 1.5f, -32), SP(X, -2), 1.8f * w, c); wbone(SP(X - 2, 0), SP(X + 7, 0), 1.4f * w, c); }
    for (i = 0; i < 9u; i++) wbone(SP(0.4f * fm_sin_turns((float)i * 0.1f), -62 - 4.6f * (float)i), SP(0.4f, -66.6f - 4.6f * (float)i), 1.9f * w, T_FG);
    for (i = 0; i < 6u; i++) { float r = 8.0f - 0.8f * (float)i, Y = -97 + 5.0f * (float)i; wbone(SP(0, Y), SP(r, Y + 2), 1.1f * w, T_FG); wbone(SP(r, Y + 2), SP(0.7f * r, Y + 6), 1.0f * w, T_FG); wbone(SP(0, Y), SP(-0.6f * r, Y + 3), 0.9f * w, far_); }
    wshape(HD, 12, x, y - (106 + k) * s, 1.12f * s, m, T_FG, T_BG, 1); wshape(E1, 6, x - m * 5.5f * s, y - (104.5f + k) * s, 1.28f * s, m, T_BG, -1, 0);
    { pt_t g_ = SP(7.0f, -123.5f - k), n = SP(11, -103); disc(g_.x, g_.y, 1.7f * w, T_ACC); disc(n.x, n.y, 0.6f * w, T_BG); }
    hx = mixf(10, 37, g); hy = mixf(-50, -92 + 2.0f * k, g); t_ik(0, -97, hx, hy, 25, 26, 1.0f, &ex, &ey); wbone(SP(0, -97), SP(ex, ey), 1.8f * w, T_FG); wbone(SP(ex, ey), SP(hx, hy), 1.6f * w, T_FG);
    for (i = 0; i < 3u; i++) { float yy, xx = pol(0.95f + 0.05f * (float)i, 12, &yy); pt_t a = SP(hx, hy), b = SP(hx + 0.5f * xx, hy + 0.5f * yy), c = SP(hx + xx, hy + yy + 1.5f); wbone(a, b, 1.0f * w, T_FG); wbone(b, c, 0.9f * w, T_FG); }
    t_ik(0, -96, -11, -48, 25, 26, 1.0f, &ex, &ey); wbone(SP(0, -96), SP(ex, ey), 1.4f * w, far_); wbone(SP(ex, ey), SP(-11, -48), 1.3f * w, far_);
#undef SP
}
/* ---- the pyramid ------------------------------------------------------------------------------------------------------------------ */
#define TIW(I) (150.0f - 14.0f * (float)(I))           /* half the width of tier I, and where its top is */
#define TIY(I) (160.0f - 17.0f * (float)((I) + 1))
static float t_tier(uint32_t i) { return 230.0f + (float)i; }      /* the beat it lands on */
static void t_block(float x, float y, float w, float h, uint16_t c, int thick) { pt_t p[4] = {TW(x - w, y - h), TW(x + w, y - h), TW(x + w + 1.5f, y), TW(x - w - 1.5f, y)}; poly(p, 4, T_BG); tline(p, 4, thick, c, 1); }
static void t_pyramid(float ship)                      /* ship: how high the light comes from */
{
    uint32_t i, j; uint16_t d = tg_(0.32f);
    for (i = 0; i < NTIER + 2u; i++) {                /* the last two: the temple, and the comb on its roof */
        float at = i < NTIER ? t_tier(i) : i == NTIER ? 239.0f : 240.0f, u = fm_clampf((tt_ - at + 1.0f), 0.0f, 1.0f), hot = tb(at, 0.7f), y, w, h, f = u * u; uint16_t c = blend(T_FG, T_ACC, fm_minf(1.0f, hot + (u < 1.0f ? 1.0f : 0.0f)));
        if (tt_ < at - 1.0f) break;
        y = i < NTIER ? TIY(i) + 17.0f : i == NTIER ? 7.0f : -27.0f; w = i < NTIER ? TIW(i) : i == NTIER ? 27.0f : 19.0f; h = i < NTIER ? 17.0f : i == NTIER ? 34.0f : 17.0f;
        if (u < 1.0f) { w *= 0.15f + 0.85f * f; h *= 0.3f + 0.7f * f; y = mixf(ship + 14, y, f); }
        t_block(PX, y, w, h, c, mz_ > 0.8f);
        if (u < 1.0f) continue;
        if (i < NTIER) {
            uint32_t n = 6u - i / 2u; wl(PX - w + 3, y - 12, PX + w - 3, y - 12, 0, d);
            for (j = 0; j < 2u * n; j++) { float X = PX - w + 2.0f * w * ((float)j + 0.5f + 0.3f * (eh(i * 16u + j) - 0.5f)) / (float)(2u * n); if (fm_fabsf(X - PX) > 25.0f) wl(X, y - 12, X, y, 0, d); }      /* its stones */
        } else if (i == NTIER) {
            t_block(PX, 7, 7.5f, 24, T_FG, mz_ > 0.8f); wl(PX - 27, -21, PX + 27, -21, 0, d);
            for (j = 0; j < 2u; j++) { float m = j ? 1.0f : -1.0f; t_block(PX + m * 17, -1, 4, 12, d, 0); wdisc(PX + m * 17, -8, 1.4f, d); }
        } else for (j = 0; j < 5u; j++) { t_block(PX - 13 + 6.5f * (float)j, -30, 2, 10, d, 0); }
    }
    if (tt_ > 231.0f) {                               /* the stairs, as far as it stands */
        float top = tt_ >= 238.0f ? 7.0f : TIY((uint32_t)fm_clampf(tt_ - 230.0f, 0, 8)); pt_t p[4] = {TW(PX - 17, top), TW(PX + 17, top), TW(PX + 23, 160), TW(PX - 23, 160)}; poly(p, 4, T_BG); tline(p, 4, 0, T_FG, 1);
        for (i = 0; i < 26u; i++) { float y = 160.0f - 5.9f * (float)i, w = 23.0f - 6.0f * (160.0f - y) / 153.0f; if (y > top) wl(PX - w, y, PX + w, y, 0, tg_(0.45f)); }
    }
    for (i = 0; i < 36u; i++) { uint32_t n = 4200u + i, k = i % 9u; float s = i & 1u ? 1.0f : -1.0f; t_shard(t_tier(k), PX + s * TIW(k), TIY(k) + 15, s * (40.0f + 120.0f * eh(n)), -40.0f - 90.0f * eh(n + 40u), 0.5f, 0, i % 4u ? T_FG : T_ACC); }
}
/* ---- the ship: the wheel of days, seen from beneath ------------------------------------------------------------------------------- */
static struct { float x, y, z, q, beam; } sh_;         /* where, how large, how far it leans (1 not at all), how much light comes out of it */
static void t_ship(void)
{
    pt_t c = TW(sh_.x, sh_.y); float z = sh_.z * mz_, up = 1.0f - sh_.q, t = tt_; uint32_t i, j;
    if (up > 0.05f) {
        for (j = 0; j < 3u; j++) { pt_t p[13]; float r = (118.0f - 26.0f * (float)j) * z, h = (105.0f - 14.0f * (float)j) * z * up; for (i = 0; i < 13u; i++) { float a = 0.5f + (float)i / 24.0f; p[i] = P_(c.x + r * fm_sin_turns(a + 0.25f), c.y + h * fm_sin_turns(a) - 18.0f * z * up); } if (!j) poly(p, 13, T_BG); tline(p, 13, !j, j ? tg_(0.4f) : T_FG, 0); }      /* its dome */
        toval(c.x, c.y, 262.0f * z, 262.0f * z * sh_.q, T_BG);
    }
    twx_ = c.x; twy_ = c.y; twq_ = sh_.q; tt_ -= 100.0f; t_wheel(z); tt_ = t; twx_ = 120.0f; twy_ = 84.0f; twq_ = 1.0f;
    if (up > 0.3f) for (i = 0; i < 12u; i++) { float a = (float)i / 12.0f + 0.02f * tc_, X = c.x + 226.0f * z * fm_sin_turns(a + 0.25f), Y = c.y + 226.0f * z * sh_.q * fm_sin_turns(a); disc(X, Y, 1.2f + 1.6f * (((uint32_t)(int32_t)tc_ + i) % 3u == 0u ? a_k : 0.0f), T_ACC); }      /* its lamps go round */
    if (up > 0.3f) { toval(c.x, c.y, 60.0f * z, 60.0f * z * sh_.q, T_ACC); toval(c.x, c.y, 34.0f * z, 34.0f * z * sh_.q, blend(T_ACC, T_FG, 0.7f)); }
}
static void t_beam(void)                              /* what comes down from it: two edges, and rings that sink in it */
{
    float g = sh_.beam, y0 = sh_.y + 4.0f, y1 = mixf(y0, tt_ > 240.5f ? -44.0f : 160.0f, g), w0 = 17.0f, w1 = tt_ > 240.5f ? 40.0f : 52.0f; uint32_t i;
    if (g < 0.01f) return;
    for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f; wl(sh_.x + m * w0, y0, mixf(sh_.x + m * w0, PX + m * w1, g), y1, 0, ta_(0.8f)); wl(sh_.x + m * 0.55f * w0, y0, mixf(sh_.x + m * 0.55f * w0, PX + m * 0.55f * w1, g), y1, 0, ta_(0.3f)); }
    for (i = 0; i < 6u; i++) { float u = frac((float)i / 6.0f + 0.25f * tc_), w = mixf(w0, mixf(w0, w1, g), u); pt_t p = TW(mixf(sh_.x, PX, u * g), mixf(y0, y1, u)); tring(p.x, p.y, w * mz_, 0.16f * w * mz_, 16, 0, 0, ta_(0.75f - 0.4f * u)); }
    for (i = 0; i < 18u; i++) { float u = frac(eh(i + 4300u) + 0.31f * tc_ * (0.6f + eh(i + 4320u))), w = mixf(w0, mixf(w0, w1, g), u) * 1.7f * (eh(i + 4340u) - 0.5f); pt_t p = TW(sh_.x + w, mixf(y0, y1, u)); al(p.x, p.y, p.x, p.y + 3.0f, i % 3u ? T_ACC : T_FG); }
}
/* ---- Terence McKenna: curls, a full beard, large round glasses, a thin face; in his hand the mushroom. His face is at (0, 0), one unit one dot -------------- */
/* one line, wound up n times: 0 a spiral, 1 rings; g: how much of it is there; the wave that sounds is cut into it */
static void t_groove(float x, float y, float R, float even, float g, float jag, float turn, int thick, uint16_t c)
{
    const uint32_t N = 7, S = 34; uint32_t i, k, all = (uint32_t)((float)(N * S) * fm_clampf(g, 0.0f, 1.0f)), at = 0;
    while (at < all) {                                /* a path for each round: they lie in different strips */
        uint32_t n = all - at < S ? all - at : S, r_ = at / S; int16_t *q; if ((even > 0.98f && n < S) || !(q = tpath_(n + 1u, thick || (r_ == N - 1u), c))) break;
        for (i = 0; i <= n; i++) { float a = (float)i / (float)S, u = ((float)r_ + mixf(a, 1.0f, even)) / (float)N, r = R * u, yy, xx; k = (at + i) % (N * S); r += jag * R * 0.085f * u * ((k & 1u ? 1.0f : -1.0f) * eh(k + 5000u)) + 0.018f * R * u * awave(r_ & 3u, (i % S) * 64u / S); xx = pol(a + turn, r, &yy); tpt_(q, i, x + xx, y + yy); }
        at += S;
    }
}
static struct { float z, x, y, lift, eat, wide; } tq_;      /* the camera on him; the hand goes to his mouth; he chews; how wide his pupils are */
static void t_shroom(float x, float y, float s, float turn, int thick)      /* its foot at (x, y), sixty high at s 1; world */
{
    static const int8_t CAP[14][2] = {{-26, -33}, {-24, -42}, {-17, -51}, {-8, -57}, {0, -61}, {8, -57}, {17, -51}, {24, -42}, {26, -33}, {18, -29}, {8, -27}, {0, -26}, {-9, -27}, {-18, -29}}; pt_t p[14], q[9]; uint32_t i; float c = fm_sin_turns(turn + 0.25f), d = fm_sin_turns(turn);
#define SH(X, Y) TW(x + s * ((X) * c - (Y) * d), y + s * ((X) * d + (Y) * c))
    q[0] = SH(-4, 0); q[1] = SH(-3, -14); q[2] = SH(-4, -30); q[3] = SH(4, -30); q[4] = SH(3.4f, -14); q[5] = SH(5, 0); poly(q, 6, ta_(0.16f)); tline(q, 6, thick, T_ACC, 0);
    q[0] = SH(-8, -20); q[1] = SH(-3.5f, -17); q[2] = SH(0, -19); q[3] = SH(4, -16.5f); q[4] = SH(8, -20); tline(q, 5, 0, T_ACC, 0);      /* its skirt */
    for (i = 0; i < 14u; i++) p[i] = SH(CAP[i][0], CAP[i][1]);
    poly(p, 14, ta_(0.24f)); tline(p, 14, thick, T_ACC, 1);
    for (i = 0; i < 9u; i++) { float X = -20 + 5.0f * (float)i; pt_t a = SH(X, -32 + 0.006f * X * X), b = SH(0.25f * X, -27.5f); al(a.x, a.y, b.x, b.y, ta_(0.6f)); }      /* its gills */
    { pt_t a = SH(-22, -37), b = SH(-10, -41), e = SH(10, -41), f = SH(22, -37); q[0] = a; q[1] = b; q[2] = e; q[3] = f; tline(q, 4, 0, ta_(0.5f), 0); }

}
static void t_curl(float x, float y, float r, float a0, float dir, int thick, uint16_t c)      /* the end of a lock rolls up */
{
    uint32_t i, n = r * mz_ > 9.0f ? 13u : 9u; pt_t o = TW(x, y); int16_t *q; if (o.x + 1.5f * r * mz_ < 0.0f || o.x - 1.5f * r * mz_ > 240.0f || !(q = tpath_(n, thick, c))) return;
    for (i = 0; i < n; i++) { float u = (float)i / (float)(n - 1u), yy, xx = pol(a0 + dir * 1.10f * u, r * mz_ * (1.0f - 0.60f * u), &yy); tpt_(q, i, o.x + xx, o.y + yy); }
}
static void t_lock(pt_t a, pt_t b, pt_t c, float amp, float waves, float ph, int thick, uint16_t col)      /* a lock from a by b to c, in waves */
{
    enum { N = 14 }; uint32_t i; int16_t *q = tpath_(N + 1u, thick, col); if (!q) return;
    for (i = 0; i <= N; i++) { float u = (float)i / (float)N, v = 1.0f - u, x = v * v * a.x + 2 * u * v * b.x + u * u * c.x, y = v * v * a.y + 2 * u * v * b.y + u * u * c.y, dx = v * (b.x - a.x) + u * (c.x - b.x), dy = v * (b.y - a.y) + u * (c.y - b.y), l = 1.0f / fm_sqrtf(dx * dx + dy * dy + 0.01f), w = amp * fm_minf(1.0f, 4.0f * u) * fm_sin_turns(waves * u + ph); pt_t o = TW(x - dy * l * w, y + dx * l * w); tpt_(q, i, o.x, o.y); }
}
static void t_mouthful(float *x, float *y) { float b = tw(260.2f, 262.2f), o = tw(262.6f, 264.8f); *x = mixf(47.0f, 0.0f, tq_.lift) + 34.0f * o; *y = mixf(92.0f, 63.0f, tq_.lift) - 5.0f * fm_sin_turns(0.5f * tq_.lift) - 34.0f * b + 118.0f * o; }      /* where the foot of the mushroom is */
static void t_terence(void)
{
    static const int8_t FACE[13][2] = {{-27, -14}, {-26, -28}, {-20, -41}, {-10, -48}, {0, -50}, {10, -48}, {20, -41}, {26, -28}, {27, -14}, {25, 8}, {19, 26}, {-19, 26}, {-25, 8}};
    uint32_t i, j; float k = a_k, jaw = 1.5f * k * (1.0f - tq_.eat) + tq_.eat * (2.5f + 2.5f * fm_sin_turns(1.0f * tc_)) + 11.0f * tin(259.2f, 260.3f, 261.8f, 262.6f), sw = 0.004f * fm_sin_turns(0.0625f * tc_), mx, my; int fat = mz_ > 0.8f; uint16_t w = T_FG, g1 = tg_(0.55f), g2 = tg_(0.30f); int m;
    if (mz_ < 0.03f) return;
    /* the shoulders, a shirt open at the neck */
    for (m = -1; m <= 1; m += 2) { pt_t p[4] = {TW(m * 15.0f, 58), TW(m * 27.0f, 80), TW(m * 62.0f, 93), TW(m * 78.0f, 140)}, q[3] = {TW(m * 14.0f, 74), TW(m * 24.0f, 92), TW(m * 5.0f, 118)}; tline(p, 4, fat, w, 0); tline(q, 3, 0, g1, 0); }
    /* the hair: parted, and from the parting it falls in waves over his ears */
    for (m = -1; m <= 1; m += 2) for (i = 0; i < 8u; i++) {      /* from the outermost inwards; every lock runs beside the last one, so they never cross */
        float f = 1.0f - (float)i / 7.0f, d = 17.0f * f + 0.5f * k * f, e = 7.0f * eh(i + 30u + (m > 0 ? 9u : 0u)); pt_t p[15]; int out = !i; uint32_t n = 0;
        for (j = 0; j < 15u; j++) {                  /* round the skull, d away from it: from the parting to the ear, then down and a little out */
            float u = (float)j / 14.0f, a = 0.75f + (float)m * mixf(0.006f, 0.285f, fm_minf(1.0f, 1.35f * u)), over_ = fm_maxf(0.0f, 1.35f * u - 1.0f), q = d + (1.5f + 1.5f * f) * fm_sin_turns(3.6f * u + 0.10f * (float)i + sw + (m > 0 ? 0.4f : 0.0f)) * fm_minf(1.0f, 5.0f * u), yy, xx = pol(a, 1.0f, &yy);
            p[n++] = TW((26.5f + q) * xx - 3.0f * (1.0f - u) * (1.0f - f), -20.0f + (28.0f + 0.95f * q) * yy + (52.0f + e) * over_);
        }
        tline(p, n, fat && !(i & 1u), out || !(i & 1u) ? w : g1, 0);
    }
    wshape(FACE, 13, 0, 0, 1, 1, T_BG, -1, 0);
    { pt_t p[9]; for (i = 0; i < 9u; i++) p[i] = TW((float)FACE[i][0], (float)FACE[i][1]); (void)p; { pt_t l[3] = {TW(-27, -14), TW(-26, 4), TW(-22, 15)}, r[3] = {TW(27, -14), TW(26, 4), TW(22, 15)}; tline(l, 3, fat, w, 0); tline(r, 3, fat, w, 0); } }
    { pt_t p[7] = {TW(-26, -26), TW(-23, -36), TW(-15, -43), TW(-5, -46), TW(6, -43.5f), TW(17, -40), TW(25, -28)}; tline(p, 7, 0, w, 0); }      /* where it begins */
    for (i = 0; i < 2u; i++) { float X0 = 8.0f - 2.0f * (float)i, Y = -31.0f + 3.4f * (float)i - 1.2f * tq_.wide; pt_t p[3] = {TW(-X0, Y + 0.8f), TW(0, Y), TW(X0, Y + 0.8f)}; tline(p, 3, 0, g2, 0); }      /* what he thinks */
    /* the nose, long and narrow; the cheeks */
    { pt_t p[6] = {TW(-3.5f, -8), TW(-3.4f, 5), TW(-6.8f, 12), TW(-3.5f, 15), TW(0, 16.2f), TW(3.5f, 15)}, q[3] = {TW(3.5f, 15), TW(6.8f, 12), TW(4.6f, 8)}; tline(p, 6, fat, w, 0); tline(q, 3, fat, w, 0); wl(-3.2f, 13, -1.6f, 13.6f, 0, w); wl(3.2f, 13, 1.6f, 13.6f, 0, w); }
    for (m = -1; m <= 1; m += 2) { pt_t p[4] = {TW(m * 8.5f, 11), TW(m * 13.0f, 15), TW(m * 16.0f, 21), TW(m * 16.5f, 26)}, q[3] = {TW(m * 24.0f, 6), TW(m * 19.0f, 12), TW(m * 17.5f, 19)}; tline(p, 4, 0, g1, 0); tline(q, 3, 0, g2, 0); }
    /* the beard: full, down over the collar, combed in long waves, each lock with its own end */
    { pt_t p[33]; for (i = 0; i < 33u; i++) { float a = -0.02f + 0.54f * (float)i / 32.0f, c = fm_sin_turns(a + 0.25f), s = fm_sin_turns(a), r = 0.96f + 0.085f * fm_fabsf(fm_sin_turns(4.5f * (float)i / 32.0f)); p[i] = TW((33.0f - 3.0f * s) * c * r, 11 + (54.0f * s + jaw * s) * r); } poly(p, 24, T_BG); poly(&p[8], 24, T_BG); tline(p, 33, fat, w, 0); }
    for (i = 0; i < 17u; i++) {
        float a = 0.015f + 0.47f * (float)i / 16.0f, c = fm_sin_turns(a + 0.25f), s = fm_sin_turns(a), e = i & 1u ? 0.96f : 0.86f; int in_ = i & 1u;
        t_lock(P_(23.5f * c, 14 + 15.0f * s + 0.5f * jaw), P_(33.0f * c, 14 + 30.0f * s + jaw), P_((32.0f - 3.0f * s) * c * e + 2.0f * fm_sin_turns(0.04f * tc_ + 0.21f * (float)i) * s, 11 + (53.0f * s + jaw) * e), 1.7f, 2.0f, (i < 8u ? -0.07f : 0.07f) * (float)i, 0, in_ ? w : g1);
    }
    /* the moustache over the mouth, and the lip below it */
    { pt_t o = TW(0, 24 + 0.5f * jaw); toval(o.x, o.y, 8.5f * mz_, (1.6f + 0.55f * jaw) * mz_, T_BG); { pt_t l[5] = {TW(-9, 23.4f), TW(-5, 25.4f + 0.3f * jaw), TW(0, 26.2f + jaw), TW(5, 25.4f + 0.3f * jaw), TW(9, 23.4f)}; tline(l, 5, fat, w, 0); } }
    for (m = -1; m <= 1; m += 2) for (i = 0; i < 4u; i++) { float X = 2.0f + 4.0f * (float)i; pt_t p[4] = {TW(m * 0.6f * X, 17.6f), TW(m * (X + 1.5f), 19), TW(m * (X + 4.0f), 22.5f + 0.4f * (float)i), TW(m * (X + 4.5f), 28 + 0.8f * (float)i)}; tline(p, 4, fat, w, 0); }
    /* the eyes behind the glasses: heavy lids, lines beside them; the pupils grow till the glass is night */
    for (m = -1; m <= 1; m += 2) {
        float X = m * 17.5f, Y = -9.0f, R = 15.5f, o = 0.80f - 0.72f * (tb(256.5f, 0.12f) + tb(263, 0.12f) + tb(265, 0.3f)), in = tq_.wide; pt_t c = TW(X, Y), p[9]; if (o < 0.08f) o = 0.08f;
        toval(c.x, c.y, R * mz_, R * mz_, T_BG);
        if (in < 0.98f) {
            for (i = 0; i < 9u; i++) { float u = -1.0f + 0.25f * (float)i; p[i] = TW(X + 9.5f * u, Y + 1 - (5.2f * o) * (1.0f - u * u)); } tline(p, 9, fat, w, 0);
            for (i = 0; i < 9u; i++) { float u = -1.0f + 0.25f * (float)i; p[i] = TW(X + 9.5f * u, Y + 1 + (3.8f * o) * (1.0f - u * u)); } tline(p, 9, 0, w, 0);
            for (i = 0; i < 9u; i++) { float u = -1.0f + 0.25f * (float)i; p[i] = TW(X + 11.0f * u, Y - 2.5f - 5.0f * (1.0f - u * u)); } tline(p, 9, 0, g1, 0);
            { pt_t e = TW(X + 1.2f * fm_sin_turns(0.04f * tc_), Y + 0.6f); float r = 3.8f * mz_; if (o > 0.4f) { tring(e.x, e.y, r, r, 14, 0, 0, T_ACC); disc(e.x, e.y, 0.78f * r, ta_(0.55f)); disc(e.x, e.y, 0.42f * r, T_BG); } }
            for (i = 0; i < 2u; i++) wl(X + m * 10.5f, Y + 1 + 2.5f * (float)i, X + m * 13.5f, Y + 0 + 4.0f * (float)i, 0, g1);
        }
        if (in > 0.02f) disc(c.x, c.y, R * in * mz_, T_BG);
        if (in > 0.3f) t_groove(c.x, c.y, 0.92f * R * in * mz_, 0.0f, 1.0f, 0.0f, (float)m * 0.25f * tc_, 0, ta_(0.8f));
        if (in > 0.02f && in < 0.98f) tring(c.x, c.y, R * in * mz_, R * in * mz_, 20, 0, 1, T_ACC);
        tring(c.x, c.y, R * mz_, R * mz_, 26, 0, 1, w); tring(c.x, c.y, (R + 1.8f) * mz_, (R + 1.8f) * mz_, 26, 0, 0, w);
        wl(X + m * 17.0f, Y - 3, m * 30.0f, Y - 5, fat, w);
        { pt_t b[3] = {TW(X - 11, Y - 19 - 2.0f * in + (m > 0 ? 1.5f : 0.5f)), TW(X, Y - 21 - 2.0f * in), TW(X + 11, Y - 19 - 2.0f * in + (m > 0 ? 0.5f : 1.5f))}; tline(b, 3, 1, w, 0); for (i = 0; i < 5u; i++) wl(X - 9 + 4.0f * (float)i, Y - 18.5f - 2.0f * in, X - 7.5f + 4.0f * (float)i, Y - 22 - 2.0f * in, 0, w); }      /* the brows */
        { float a = 0.60f; wl(X + 11.0f * fm_sin_turns(a + 0.25f), Y + 11.0f * fm_sin_turns(a), X + 11.0f * fm_sin_turns(a + 0.09f + 0.25f), Y + 11.0f * fm_sin_turns(a + 0.09f), 0, tg_(0.7f)); }      /* the light on the glass */
    }
    { pt_t p[3] = {TW(-3, -11), TW(0, -13), TW(3, -11)}; tline(p, 3, 1, w, 0); }
    /* his hand, as the ray sees it, and what it holds */
    if (tt_ < 265.0f) {
        float gone = tw(262.3f, 262.4f); t_mouthful(&mx, &my);
        if (gone < 0.9f) { t_put(TO_ROWS, (int32_t)TW(0, 25.0f + 0.4f * jaw).y, 999, 0); t_shroom(mx, my, 0.62f, -0.02f * (1.0f - tq_.lift) * fm_sin_turns(0.0625f * tc_), fat); t_put(TO_ROWS, -999, 999, 0); }      /* what is above his lip is in his mouth */
        if (mz_ > 1.3f && gone < 0.1f) for (i = 0; i < 22u; i++) { float v = frac(eh(i + 5500u) + 0.09f * tc_ * (0.6f + eh(i + 5530u))), X = mx + 34.0f * (eh(i + 5560u) - 0.5f) + 7.0f * v * fm_sin_turns(0.8f * v + eh(i)), Y = my - 17 + 34 * v; pt_t p = TW(X, Y); disc(p.x, p.y, (0.25f + 0.35f * eh(i + 5590u)) * mz_ * (1.0f - v), i % 4u ? T_ACC : T_FG); }      /* its spores fall */
        for (i = 0; i < 4u; i++) {                    /* three fingers behind the stem and the thumb before it */
            static const int8_t FJ[4][8] = {{22, 27, 19, 11, 10, 1, 1, -4}, {25, 32, 23, 17, 13, 7, 2, 2}, {26, 38, 25, 24, 15, 14, 4, 8}, {12, 34, 4, 22, -3, 12, 0, 3}}; const int8_t *f = FJ[i];
            for (j = 0; j < 3u; j++) wbone(TW(mx + (float)f[2u * j], my + (float)f[2u * j + 1u]), TW(mx + (float)f[2u * j + 2u], my + (float)f[2u * j + 3u]), (3.4f - 0.5f * (float)j) * mz_, w);
        }
        wbone(TW(mx + 23, my + 30), TW(mx + 24, my + 44), 9.0f * mz_, w); wbone(TW(mx + 19, my + 48), TW(mx + 28, my + 110), 4.0f * mz_, w); wbone(TW(mx + 27, my + 47), TW(mx + 38, my + 110), 3.4f * mz_, w);
    }
}
static void t_terence_light(void)
{
    float mx, my, z = fm_minf(mz_, 3.0f); pt_t p; t_mouthful(&mx, &my); p = TW(mx, my - 24 * 0.62f);
    if (tt_ < 262.6f) t_lamp(p.x, p.y, 34 * z, 34 * z, (0.40f + 0.25f * a_k) * fm_minf(1.0f, 4.0f * mz_) * (1.0f - tw(260.4f, 262.4f)), T_ACC);
    if (tt_ > 264.5f) { int m; for (m = -1; m <= 1; m += 2) { p = TW(m * 17.5f, -9); t_lamp(p.x, p.y, 21 * z, 21 * z, (0.30f + 0.30f * a_k) * tw(265, 267), T_ACC); } }
}
static const tkey_t TK4[] = {{217, TO_AT, 60, -330, 1, 0}, {220.5f, TO_AT, 60, -322, 1.0f, 0.3f}, {229.6f, TO_AT, 60, 104, 1.0f, 0.4f}, {233.6f, TO_AT, 60, 84, 0.84f, 0.7f}, {238.8f, TO_AT, 60, 14, 0.62f, 0.2f}, {241.6f, TO_CLIMB, 12, -22, 1.9f, 0.6f}, {245.5f, TO_CLIMB, 12, -26, 2.2f, 0.5f}, {249, TO_CLIMB, 14, -30, 1.8f, 0.5f},
    {250.7f, TO_AT, 57, -37, 3.2f, 0.4f}, {251.7f, TO_AT, 57, -35, 3.6f, 0.3f}, {254.5f, TO_AT, 60, -6, 46, 1}},
    TK6[] = {{254, TO_AT, 0, 14, 1, 0.2f}, {256, TO_AT, 0, 14, 1.12f, 0.5f}, {260.6f, TO_AT, 0, 14, 1.75f, 0.4f}, {264, TO_AT, 0, 4, 1.6f, 0.4f}, {267.6f, TO_AT, 0, -4, 1.7f, 0.4f}};
static void t_terence_cam(float into)                  /* into: how near the door is; beyond it the room is as large as the picture */
{
    float a = tw(251.2f, 252.4f), z = fm_minf(1.0f, 0.082f * into) * a, l = tw(267.6f, 271.0f);
    { pt_t c = P_(0, 14); float g = 3.7f * l * l, f; if (tt_ >= 254.0f) z = t_cam(TK6, sizeof TK6 / sizeof TK6[0], &c);
      f = l < 0.001f ? 0.0f : (1.0f - 1.0f / fm_exp2f(g)) / (1.0f - 1.0f / fm_exp2f(3.7f)); tq_.z = z * fm_exp2f(g); tq_.x = mixf(c.x, -17.5f, f); tq_.y = mixf(c.y, -9.0f, f); }
    tq_.lift = tw(256.4f, 260.2f); tq_.eat = tin(262.4f, 263, 265.4f, 266.4f); tq_.wide = tw(264.8f, 267);
}
/* ---- the climber ------------------------------------------------------------------------------------------------------------------- */
static float tax_, tay_;                              /* where in the picture he sits: in the door */
static struct { float z, x, y; } tc1_;                 /* the camera outside, while the one in the temple works too */
static struct { float x, y, u; } cl_;                  /* where he stands, and how far he has come, 0..1 */
static void t_climb(void)
{
    float b = fm_clampf(tt_ - 241.0f, 0.0f, 9.0f), k = fm_floorf(b), f = msm((b - k) * 1.35f), i = k + f, x0 = k < 1.0f ? PX - 176.0f : PX - TIW(k - 1.0f) + 5.0f, x1 = PX - TIW(k) + (k > 7.5f ? 12.0f : 5.0f);
    cl_.u = i / 9.0f; if (k >= 9.0f) { x0 = x1 = PX - TIW(8.0f) + 12.0f; f = 0.0f; }
    cl_.x = tclx_ = mixf(x0, x1, f) - 6.0f * tw(249.6f, 250.6f); cl_.y = tcly_ = 160.0f - 17.0f * i - 9.0f * f * (1.0f - f) * 4.0f * (k < 9.0f ? 1.0f : 0.0f);
}
static void t_climber(void)
{
    float r = tw(250.2f, 251.0f);
    if (tt_ < 236.0f) return;
    hu_ = (hum_t){.x = tt_ < 241.0f ? mixf(-190.0f, PX - 176.0f, tw(236, 241)) : cl_.x, .y = cl_.y, .s = 0.52f, .m = 1.0f, .ape = 1.0f - msm(1.25f * cl_.u), .ph = tt_ < 241.0f ? 0.5f * tc_ : 0.5f * tc_, .go = tt_ < 241.0f ? 1.0f : 0.75f * (1.0f - tw(249.4f, 250.2f)), .hx = 52, .hy = -84, .hw = r, .bx = 47, .by = -76, .bw = 0.8f * r, .jaw = 0.3f * a_k, .tilt = -0.04f * r, .stag = msm((cl_.u - 0.60f) * 3.6f)};
    if (tt_ < 241.0f) hu_.y = 160.0f;
    t_hum(); t_antlers(s5((cl_.u - 0.66f) * 3.0f) * (1.0f + 0.10f * tb(251, 0.8f)));
    if (tt_ > 250.4f) { float g = tw(250.4f, 251.0f); pt_t p = TW(PX - 2.5f, -40.0f); uint32_t i; disc(p.x, p.y, (2.0f + 1.6f * a_k) * g * mz_, T_ACC); disc(p.x, p.y, 1.0f * g * mz_, T_FG); for (i = 0; i < 8u; i++) { float y, x = pol((float)i * 0.125f + 0.01f * tc_, (5.0f + 6.0f * a_k) * mz_ * g, &y), y2, x2 = pol((float)i * 0.125f + 0.01f * tc_, (8.0f + 12.0f * a_k) * mz_ * g, &y2); tl_(p.x + x, p.y + y, p.x + x2, p.y + y2, 0, T_ACC); } }      /* what is handed over */
}
static void t_first_light(void)
{
    pt_t p; float z = fm_minf(mz_, 3.0f);
    t_dark(0);
    p = TW(sh_.x, sh_.y); { float k = fm_maxf(60.0f * sh_.z * mz_, 24.0f); t_lamp(p.x, p.y, mixf(k, 100.0f * sh_.z * mz_, 1.0f - sh_.q), mixf(k, 34.0f * sh_.z * mz_ + 8.0f, 1.0f - sh_.q), 0.36f + 0.34f * a_k, T_ACC); }
    if (tt_ > 250.4f && mz_ < 9.0f) { p = TW(PX - 2.5f, -40); t_lamp(p.x, p.y, 17 * z, 17 * z, (0.45f + 0.35f * a_k) * tw(250.4f, 251.2f), T_ACC); }
    if (tt_ > 251.2f) { t_look(tq_.z, tq_.x, tq_.y, tax_, tay_); t_terence_light(); }
}
static void t_first_make(void)
{
    pt_t at; float z;
    tj_ = tw(213, 221); t_climb(); tq_.z = 0.0f;
    sh_.q = 1.0f - 0.76f * tw(217.3f, 221); sh_.x = PX + 10.0f * fm_sin_turns(0.03125f * (tt_ - 221.0f)) * tw(221, 224); sh_.y = mixf(-330.0f, -118.0f, tw(221, 230)) + 3.0f * fm_sin_turns(0.0625f * tc_) * tw(221, 224); sh_.z = 0.30f; sh_.beam = tw(222, 230);
    { float g = tw(251.5f, 254.0f); sh_.y -= 260.0f * g * g; }
    z = t_cam(TK4, sizeof TK4 / sizeof TK4[0], &at); t_look(z, at.x, at.y, 120, 84);
    t_terence_cam(z);
    { uint32_t i; float s = 0; for (i = 0; i < 11u; i++) s += (i < 9u ? 2.6f : 3.4f) * tb(230.0f + (float)i, 0.14f); s += 4.0f * tb(251, 0.16f); mx_ += s * fm_sin_turns(tc_ * 5.3f); my_ += s * fm_sin_turns(tc_ * 4.1f + 0.3f); }
    { float t = tt_; tt_ -= 100.0f; tbz_ = 0.30f * (1.0f - tw(117.4f, 120.2f)); t_being(); tt_ = t; t_look(z, at.x, at.y, 120, 84); }
    tc1_.z = mz_; tc1_.x = mx_; tc1_.y = my_; { pt_t d = TW(PX, -6); float f = tw(252.6f, 253.9f); tax_ = mixf(d.x, 120, f); tay_ = mixf(d.y, 84, f); } t_first_light();
}
static void t_first(void)
{
    float t = tt_;
    mz_ = tz_ = tc1_.z; mx_ = tc1_.x; my_ = tc1_.y; tcx_ = (120.0f - mx_) / mz_; tcy_ = (84.0f - my_) / mz_;
    if (mz_ < 26.0f) {
        t_jungle_back(0);
        if (tt_ < 220.5f) { tt_ -= 100.0f; t_dream(1.0f - tw(117.0f, 120.0f), 1.0f); tt_ = t; }
        if (tt_ > 229.0f) t_pyramid(sh_.y);
        t_beam(); t_ship();
        if (tbr_ > 0.0f && tt_ < 220.5f) t_heart();
        if (tt_ > 246.0f) t_star(PX + 27.0f - 3.0f * tw(249, 250.4f), 7.0f, 0.50f * tw(246, 248.5f), -1.0f, tw(249, 250.8f));
        t_climber(); t_flies(tj_);
        if (mz_ < 2.6f) t_layer(1.0f, 34, 0, 0.34f * tj_ * fm_clampf(2.6f - mz_, 0.0f, 1.0f), 3000, 2);
    }
    if (tt_ > 251.2f) {                               /* he sits in the door; the light round what he holds lies over the dark of it */
        float mx, my; pt_t o; t_look(tq_.z, tq_.x, tq_.y, tax_, tay_); t_mouthful(&mx, &my); o = TW(mx, my - 24 * 0.62f);
        if (mz_ > 0.05f) { t_put(TO_WINDOW, (int32_t)(o.x * 8.0f), (int32_t)(o.y * 8.0f), (int32_t)(31.0f * mz_ * 8.0f)); t_put(TO_LIGHT, 0, 0, 0); t_put(TO_OPEN, 0, 0, 0); }
        t_terence();
    }
}
/* ---- the spiral, in pixels of the stage: bands that wind out of the deep. A spiral that turns is a spiral that comes nearer: it never ends -------------------- */
static float t_twist(void) { return 1.35f * fm_sin_turns(0.0208f * tc_ + 0.1f) ; }      /* it winds up, unwinds, and winds the other way */
static void t_whirl(float x, float y, float R, uint32_t arms, float twist, float turn, float a)      /* twist: turns from the middle to R, to either side; a: how much of it there is */
{
    enum { N = 19 }; uint32_t i, k; float half_ = 0.23f / (float)arms, far_ = fm_minf(1.0f, 0.08f + 2.8f * a);
    if (a < 0.004f) return;                            /* (they grow out of its middle and go back into it: far_, how far they reach) */
    for (k = 0; k < arms; k++) {
        pt_t p[N + 1], q[N + 1]; uint32_t kind = k % 3u; uint16_t c = kind == 1u ? T_FG : T_ACC; int16_t *l;
        for (i = 0; i <= N; i++) { float u = far_ * (float)i / (float)N, r = R * fm_exp2f(-6.0f * (1.0f - u)), b = (float)k / (float)arms + turn + twist * u + 0.022f * fm_sin_turns(1.7f * u - 0.25f * tc_) * u, w = half_ * (1.0f + 0.14f * a_k * u) * a, yy, xx = pol(b - w, r, &yy); p[i] = P_(x + xx, y + yy); xx = pol(b + w, r, &yy); q[i] = P_(x + xx, y + yy); }
        { static const uint8_t PART[4] = {6, 10, 14, N}; uint32_t j; uint16_t f = kind == 1u ? tg_(0.16f) : ta_(kind ? 0.30f : 0.17f);      /* its body in three pieces, not in thirteen: the same, for a third of the edges */
          for (j = 0; j < 3u; j++) { pt_t e[12]; uint32_t n = 0; for (i = PART[j]; i <= PART[j + 1u]; i++) e[n++] = p[i]; for (i = PART[j + 1u] + 1u; i-- > PART[j]; ) e[n++] = q[i]; poly(e, n, f); } }
        if ((l = tpath_(N + 1u, 1, c))) for (i = 0; i <= N; i++) tpt_(l, i, p[i].x, p[i].y);
        if ((l = tpath_(N + 1u, 0, c))) for (i = 0; i <= N; i++) tpt_(l, i, q[i].x, q[i].y);
    }
}
/* what drifts by out there: rings of six and of five and their tails, as chemists draw them; 0 tryptamine, 1 the frame of mescaline, 2 the four rings of the ergot */
static void t_formula(float x, float y, float r, float turn, uint32_t kind, uint16_t c)
{
    uint32_t i, k; float d = 0.866f * r; pt_t p[8]; if (r < 1.6f) { disc(x, y, 0.8f, c); return; }
    for (k = 0; k < (kind == 1u ? 1u : kind == 0u ? 2u : 4u); k++) {
        static const int8_t RX[4] = {0, 2, 1, -1}, RY[4] = {0, 0, -1, -1}; float a, ox = d * (float)RX[k], oy = 1.5f * r * (float)RY[k], X, Y, yy; uint32_t n = k == 1u ? 5u : 6u; float R = n == 5u ? 0.86f * r : r;
        if (n == 5u) ox -= 0.16f * r;
        X = x + pol(turn, ox, &yy); Y = y + yy; X += pol(turn + 0.25f, oy, &yy); Y += yy;
        for (i = 0; i < n; i++) { a = turn + (n == 5u ? 0.10f : 0.25f) + (float)i / (float)n; p[i].x = X + pol(a, R, &yy); p[i].y = Y + yy; }
        tline(p, n, 0, c, 1);
        if (k == 0u) for (i = 0; i < 6u; i += 2u) al(mixf(X, p[i].x, 0.74f), mixf(Y, p[i].y, 0.74f), mixf(X, p[(i + 1u) % 6u].x, 0.74f), mixf(Y, p[(i + 1u) % 6u].y, 0.74f), c);
    }
    if (kind != 2u) { float yy, X = x + pol(turn, kind == 1u ? r : 2.45f * r, &yy), Y = y + yy; p[0] = P_(X, Y); for (i = 1; i < 4u; i++) { X += pol(turn + (i & 1u ? -0.09f : 0.09f), r, &yy); Y += yy; p[i] = P_(X, Y); } tline(p, 4, 0, c, 0); disc(X, Y, 0.28f * r + 0.5f, T_ACC); }
}
static void t_stream(float x, float y, float R, float twist, float turn, uint32_t n, float a)      /* sparks and formulas that ride out on it */
{
    uint32_t i; if (a < 0.05f) return;
    for (i = 0; i < n; i++) { float v = frac(eh(i + 5400u) + 0.07f * tc_ * (0.7f + 0.6f * eh(i + 5430u))), r = R * fm_exp2f(-6.0f * (1.0f - v)), b = eh(i + 5460u) + turn + twist * v, yy, xx = pol(b, r, &yy), s = a * (0.5f + 2.6f * v * v); if (i % 7u == 3u && v > 0.40f) { t_formula(x + xx, y + yy, 9.0f * v * v * a, b + 0.03f * tc_, i % 3u, T_FG); } else disc(x + xx, y + yy, s, i % 3u ? T_ACC : T_FG); }
}
/* ---- THOSE WHO WENT THERE BEFORE, in the glass of his spectacles: each trip meets five of the ten, in another order (tcast_). Drawn as he is: contours, every lock
 * and wrinkle; the middle of the face is (0, 0), one unit one dot. What is one's own lies in strokes of small numbers: flags, how many points, then x, y;
 * 1 the same on the other side too, 2 thick, 4 closed, 8 green, 16 grey, 32 filled with night first, 64 filled white ------------------------------------------- */
static uint8_t tcast_[5] = {0, 2, 5, 6, 3}, tcast1_;      /* tcast1_: only the tests ask for one of them, + 1 */
static void t_strokes(const int8_t *q, float x, float y, float s)
{
    while (*q != 127) {
        uint32_t f = (uint32_t)(uint8_t)q[0], n = (uint32_t)q[1], i; int m; pt_t p[16]; uint16_t c = f & 8u ? T_ACC : f & 16u ? tg_(0.5f) : T_FG; q += 2;
        for (m = 1; m >= (f & 1u ? -1 : 1); m -= 2) { for (i = 0; i < n; i++) p[i] = P_(x + (float)m * s * (float)q[2u * i], y + s * (float)q[2u * i + 1u]); if (f & 96u) poly(p, n, f & 64u ? T_FG : T_BG); tline(p, n, (f & 2u) != 0u && s > 0.9f, c, (f & 4u) != 0u); }
        q += 2u * n;
    }
}
static void t_bike(float x, float y, float s, float turn, uint16_t c)      /* the way home of the 19th of April */
{
    int m; uint32_t i;
    for (m = -1; m <= 1; m += 2) { tring(x + m * 9 * s, y, 5.5f * s, 5.5f * s, 14, 0, s > 1.4f, c); if (s > 0.8f) for (i = 0; i < 3u; i++) { float b, a = pol(turn + (float)i / 6.0f, 5.5f * s, &b); al(x + m * 9 * s - a, y - b, x + m * 9 * s + a, y + b, c); } }
    { static const int8_t FR[8][2] = {{-9, 0}, {-3, -8}, {6, -8}, {0, 0}, {-9, 0}, {0, 0}, {-3, -8}, {-4, -11}}, FK[4][2] = {{9, 0}, {6, -8}, {5, -12}, {9, -13}}; pt_t p[8]; for (i = 0; i < 8u; i++) p[i] = P_(x + s * FR[i][0], y + s * FR[i][1]); tline(p, 8, s > 1.4f, c, 0); for (i = 0; i < 4u; i++) p[i] = P_(x + s * FK[i][0], y + s * FK[i][1]); tline(p, 4, s > 1.4f, c, 0); al(x - 7 * s, y - 11 * s, x - 1 * s, y - 11 * s, c); }
}
static void t_cast(void)                              /* while they are not there it is drawn who comes next */
{
    static uint32_t rs2 = 0x51ED27u; uint32_t i; uint8_t d[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    rs2 ^= plat_ms() * 2654435761u; if (!rs2) rs2 = 1;
    for (i = 0; i < 5u; i++) { uint32_t j; uint8_t h; rs2 ^= rs2 << 13; rs2 ^= rs2 >> 17; rs2 ^= rs2 << 5; j = i + (rs2 >> 8) % (10u - i); h = d[i]; d[i] = d[j]; d[j] = h; tcast_[i] = tcast1_ ? (uint8_t)(tcast1_ - 1u) : d[i]; }
}
static const int8_t BU_HOFMANN[] = {39, 6, 26,-6, 32,-12, 36,-6, 34,4, 30,11, 26,9,  17, 4, 29,-6, 32,-5, 31,2, 28,5,
      38, 16, 0,48, 10,46, 18,38, 24,24, 27,6, 27,-16, 23,-34, 13,-46, 0,-50, -13,-46, -23,-34, -27,-16, -27,6, -24,24, -18,38, -10,46,
      17, 4, -18,-33, -8,-35, 6,-34, 17,-32,  17, 3, -15,-28, 0,-30, 14,-28,  17, 3, 9,-39, 14,-36, 19,-37,
      7, 8, 5,-15, 24,-15, 26,-11, 25,-2, 21,2, 10,2, 5,-2, 4,-9,  0, 3, -5,-11, 0,-13, 5,-11,  3, 3, 26,-11, 29,-12, 32,-10,
      17, 4, 8,13, 14,18, 17,25, 16,33,  17, 4, 21,8, 20,18, 22,26, 19,35,  17, 3, 9,6, 14,8, 20,6,  17, 3, 10,9, 14,10, 19,9,  17, 3, 22,12, 23,18, 24,17,
      2, 6, -13,25, -7,27, 0,27, 7,27, 13,24, 15,22,  16, 3, -7,31, 0,32, 7,31,  17, 3, 4,41, 7,40, 10,37,
      3, 5, 14,47, 17,58, 40,68, 62,78, 74,110,  3, 4, 8,54, 16,64, 12,80, 4,104,  44, 6, 0,58, 5,62, 3,68, 0,70, -3,68, -5,62,  44, 5, 0,70, 6,92, 0,104, -6,92, -3,72, 127},
    BU_DALAI[] = {39, 6, 28,-7, 34,-13, 37,-6, 35,6, 31,13, 27,9,  17, 4, 31,-6, 34,-4, 32,4, 30,7,
      38, 16, 0,47, 12,45, 22,36, 28,20, 29,2, 28,-20, 23,-35, 13,-44, 0,-47, -13,-44, -23,-35, -28,-20, -29,2, -28,20, -22,36, -12,45,
      17, 5, 27,-18, 22,-26, 24,-32, 16,-36, 8,-35,  16, 3, -8,-35, 0,-33, 8,-35,  17, 3, 4,-28, 10,-29, 16,-27,  17, 3, 4,-23, 10,-24, 15,-23,
      7, 8, 4,-14, 9,-17, 22,-17, 27,-13, 26,-3, 21,3, 9,3, 4,-4,  5, 8, 5,-13, 9,-16, 22,-16, 26,-13, 25,-3, 20,2, 10,2, 5,-4,  2, 3, -4,-10, 0,-12, 4,-10,  3, 2, 27,-11, 33,-12,
      17, 5, 8,11, 15,14, 21,21, 22,30, 18,37,  17, 4, 22,8, 25,16, 26,24, 23,33,  17, 3, 24,-1, 28,1, 30,0,
      2, 7, -17,20, -12,26, -5,28, 0,29, 5,28, 12,26, 17,20,  1, 3, 15,18, 18,19, 19,22,  0, 5, -12,26, -5,25, 0,25, 5,25, 12,26,  16, 3, -8,34, 0,36, 8,34,  16, 3, -5,41, 0,42, 5,41,
      3, 5, 15,45, 19,58, 44,67, 64,80, 74,110,  46, 9, -20,58, -8,64, 14,82, 34,108, 40,124, -84,124, -76,100, -62,76, -40,65,  8, 4, -30,64, -6,76, 14,98, 22,120,  8, 4, -42,68, -20,82, -4,102, 2,120,  8, 4, -54,74, -36,90, -24,108, -20,120,  0, 3, 30,72, 38,90, 42,110, 127},
    BU_LEARY[] = {39, 6, 25,-6, 31,-12, 35,-6, 33,4, 29,10, 25,8,
      38, 16, 0,50, 9,48, 19,39, 24,24, 26,4, 26,-16, 23,-30, 13,-38, 0,-40, -13,-38, -23,-30, -26,-16, -26,4, -24,24, -19,39, -9,48,
      17, 3, -12,-31, 0,-33, 12,-31,  17, 5, 7,11, 14,15, 20,23, 20,31, 16,37,  17, 4, 22,8, 22,18, 24,24, 21,32,
      17, 3, 24,-7, 29,-11, 31,-10,  17, 3, 24,-4, 30,-5, 32,-3,  17, 3, 23,-1, 28,2, 31,3,
      102, 12, -17,20, -9,22, 0,23, 9,22, 17,20, 14,28, 8,34, 0,36, -8,34, -14,28, -16,24, -17,20,  17, 4, 3,43, 6,44, 9,43, 11,40,
      14, 6, -30,-30, -16,-35, 0,-37, 16,-35, 30,-30, 31,-24,  14, 5, 31,-24, 16,-30, 0,-32, -16,-30, -30,-25,
      3, 5, 14,48, 17,60, 40,68, 62,78, 74,110,  3, 3, 10,56, 22,72, 30,110,  9, 7, 16,58, 17,68, 15,78, 11,88, 5,96, 1,100, 0,100, 127},
    BU_SHULGIN[] = {38, 14, 0,40, 16,36, 25,24, 28,4, 27,-16, 22,-32, 12,-41, 0,-43, -12,-41, -22,-32, -27,-16, -28,4, -25,24, -16,36,
      17, 4, -14,-33, -5,-35, 5,-34, 14,-32,  17, 3, -11,-28, 0,-29, 11,-28,  17, 4, 8,10, 15,14, 20,20, 21,26,  17, 3, 9,5, 14,8, 21,5,  17, 3, 11,8, 15,10, 20,8,  17, 3, 24,-6, 27,-8, 28,-12,
      3, 5, 18,58, 24,66, 46,72, 66,82, 76,110,
      12, 6, 40,-52, 49,-57, 49,-67, 40,-72, 31,-67, 31,-57,  8, 4, 31,-57, 22,-52, 14,-57, 5,-52,  8, 2, 49,-57, 58,-52,  8, 2, 49,-67, 58,-72,  8, 2, 40,-72, 40,-80,  8, 2, 34,-65, 34,-59,  8, 2, 40,-55, 46,-59, 127},
    BU_SABINA[] = {38, 16, 0,46, 12,43, 21,34, 27,18, 30,0, 28,-20, 22,-34, 11,-41, 0,-42, -11,-41, -22,-34, -28,-20, -30,0, -27,18, -21,34, -12,43,
      17, 4, -14,-31, -5,-33, 5,-32, 14,-31,  17, 3, -12,-27, 0,-28, 12,-27,  17, 3, -9,-23, 0,-24, 9,-23,
      3, 4, 29,2, 22,9, 14,11, 9,9,  17, 5, 8,13, 14,18, 18,26, 16,34, 13,38,  17, 4, 12,14, 19,19, 22,27, 19,34,  17, 3, 23,10, 25,16, 23,24,
      17, 3, 7,3, 13,6, 21,3,  17, 3, 8,6, 14,9, 21,7,  17, 3, 23,-7, 27,-10, 29,-9,  17, 3, 24,-4, 28,-4, 30,-2,
      2, 5, -12,29, -5,27, 0,28, 5,27, 12,29,  17, 2, 4,30, 5,34,  17, 2, 8,30, 10,34,  16, 3, -7,34, 0,35, 7,34,  17, 2, 3,22, 4,26,  17, 2, 7,22, 9,26,
      3, 4, 13,44, 15,56, 40,66, 66,110,  3, 5, 16,56, 14,70, 0,76, 0,76, 0,76,  13, 4, 8,84, 14,78, 20,84, 14,90,  13, 4, 26,84, 32,78, 38,84, 32,90,  12, 4, -6,88, 0,82, 6,88, 0,94, 127},
    BU_SHIVA[] = {39, 6, 25,-4, 31,-9, 33,-1, 32,10, 28,14, 25,10,  15, 8, 31,14, 35,17, 36,23, 32,27, 28,25, 26,20, 27,16, 30,14,
      38, 16, 0,46, 8,44, 17,36, 23,22, 26,4, 25,-16, 21,-31, 11,-39, 0,-41, -11,-39, -21,-31, -25,-16, -26,4, -23,22, -17,36, -8,44,
      1, 3, 6,-31, 12,-31, 19,-29,  1, 3, 6,-27, 13,-27, 21,-25,  1, 3, 6,-23, 14,-23, 22,-21,
      46, 8, 0,-36, 4,-31, 5,-26, 4,-21, 0,-16, -4,-21, -5,-26, -4,-31,
      7, 6, 0,24, 4,22, 11,26, 6,30, 0,31, 0,27,  0, 5, -11,26, -4,26, 0,27, 4,26, 11,26,
      3, 4, 11,44, 14,58, 44,66, 72,110,  16, 3, -4,37, 0,38, 4,37, 127},
    BU_JESUS[] = {38, 14, 0,44, 14,38, 22,26, 26,6, 25,-16, 21,-32, 12,-41, 0,-43, -12,-41, -21,-32, -25,-16, -26,6, -22,26, -14,38,
      17, 3, -8,-33, 0,-34, 8,-33,  17, 4, 8,11, 13,16, 17,22, 17,27,  17, 3, 9,4, 14,7, 20,4,  17, 3, 22,6, 20,14, 22,20,
      3, 4, 14,60, 40,70, 60,82, 70,110,  1, 5, 16,62, 10,76, 0,84, 0,84, 0,84,  17, 3, 34,72, 28,92, 32,110, 127};
static const int8_t BU_GANESHA[] = {39, 13, 24,-30, 38,-40, 56,-40, 70,-28, 75,-8, 70,12, 60,22, 58,32, 48,28, 42,34, 34,24, 28,20, 25,8,  17, 6, 30,-24, 44,-32, 58,-26, 64,-8, 58,10, 46,18,  17, 4, 32,-14, 44,-20, 52,-10, 48,4,  17, 3, 34,2, 42,4, 44,12,
      38, 14, 0,-46, 12,-50, 24,-42, 29,-26, 27,-4, 25,12, 17,24, -17,24, -25,12, -27,-4, -29,-26, -24,-42, -12,-50, -5,-48,
      17, 3, 4,-42, 10,-44, 18,-38,  17, 3, 9,-22, 14,-24, 20,-22,  17, 3, 10,2, 15,4, 21,2,
      102, 7, -11,20, -18,24, -27,34, -34,36, -28,29, -21,19, -14,14,  102, 5, 11,20, 18,24, 22,27, 23,20, 14,14,
      46, 5, -26,-44, 26,-44, 23,-56, 0,-60, -23,-56,  46, 5, -19,-59, 19,-59, 15,-72, 0,-76, -15,-72,  46, 5, -11,-75, 11,-75, 6,-88, 0,-98, -6,-88,  12, 4, 0,-56, 4,-51, 0,-46, -4,-51,  9, 2, 13,-54, 13,-48,  9, 2, 8,-70, 8,-64,  8, 3, 0,-73, 0,-66, 0,-63,
      8, 7, 0,-40, 3,-34, 0,-28, -3,-34, 0,-40, 0,-44, 0,-24,  1, 4, 24,24, 36,48, 62,66, 78,110,  9, 5, 26,34, 22,60, 12,78, 0,84, 0,84,  9, 4, 24,46, 18,66, 8,76, 0,79, 127};
static void bu_trunk(void)                            /* it hangs from between his eyes and curls round a sweet */
{
    pt_t l[15], r[15], q[15]; uint32_t i, k; static const int8_t C[8][3] = {{0, -10, 9}, {0, 8, 10}, {1, 26, 9}, {3, 44, 8}, {-2, 60, 7}, {-16, 68, 6}, {-29, 62, 5}, {-28, 51, 4}};
    for (i = 0; i < 15u; i++) { float t = (float)i * 0.5f, f; k = i / 2u; if (k > 6u) k = 6; f = t - (float)k; { uint32_t a = k ? k - 1u : 0u, b = k + 1u, c = k + 2u > 7u ? 7u : k + 2u; float x[3]; for (uint32_t d = 0; d < 3u; d++) { float p0 = C[a][d], p1 = C[k][d], p2 = C[b][d], p3 = C[c][d]; x[d] = p1 + 0.5f * f * (p2 - p0 + f * (2 * p0 - 5 * p1 + 4 * p2 - p3 + f * (3 * (p1 - p2) + p3 - p0))); } q[i] = P_(x[0] + 1.6f * fm_sin_turns(0.0625f * tc_) * t * 0.14f, x[1]); l[i].x = x[2]; } }
    for (i = 0; i < 15u; i++) { pt_t a = q[i ? i - 1u : 0u], b = q[i < 14u ? i + 1u : 14u]; float dx = b.x - a.x, dy = b.y - a.y, n = l[i].x / fm_sqrtf(dx * dx + dy * dy + 0.01f); l[i] = P_(q[i].x - dy * n, q[i].y + dx * n); r[i] = P_(q[i].x + dy * n, q[i].y - dx * n); }
    for (i = 0; i < 15u; i++) { l[i] = TW(l[i].x, l[i].y); r[i] = TW(r[i].x, r[i].y); }
    for (i = 0; i < 14u; i++) quad(l[i].x, l[i].y, l[i + 1u].x, l[i + 1u].y, r[i + 1u].x, r[i + 1u].y, r[i].x, r[i].y, T_BG);
    tline(l, 15, mz_ > 0.8f, T_FG, 0); tline(r, 15, mz_ > 0.8f, T_FG, 0); al(l[14].x, l[14].y, r[14].x, r[14].y, T_FG);
    for (i = 1; i < 14u; i++) al(mixf(l[i].x, r[i].x, 0.12f), mixf(l[i].y, r[i].y, 0.12f), mixf(l[i].x, r[i].x, 0.88f), mixf(l[i].y, r[i].y, 0.88f), tg_(i & 1u ? 0.55f : 0.35f));
    { pt_t p[4] = {TW(-35, 47), TW(-27, 33), TW(-19, 47), TW(-27, 51)}; poly(p, 4, ta_(0.3f)); tline(p, 4, mz_ > 0.8f, T_ACC, 1); }
}
static const int8_t BU_BUDDHA[] = {39, 8, 27,-14, 33,-16, 35,-6, 33,10, 35,26, 32,36, 28,34, 27,14,  17, 4, 31,-10, 32,4, 31,18, 32,30,
      38, 10, 0,-74, 11,-70, 15,-60, 12,-50, 0,-47, -12,-50, -15,-60, -11,-70, -6,-73, -3,-74,  38, 12, 0,-54, 16,-50, 27,-38, 31,-22, 29,-12, 20,-22, 0,-28, -20,-22, -29,-12, -31,-22, -27,-38, -16,-50,
      38, 14, 0,46, 11,43, 21,34, 27,18, 28,-6, 24,-19, 12,-26, 0,-28, -12,-26, -24,-19, -28,-6, -27,18, -21,34, -11,43,
      7, 6, 0,22, 4,20, 12,24, 7,29, 0,31, 0,25,  0, 5, -13,23, -5,25, 0,26, 5,25, 13,23,  17, 3, 14,20, 16,23, 15,26,  16, 3, -5,37, 0,38, 5,37,
      17, 4, 7,50, 0,51, 0,51, 0,51,  17, 4, 11,55, 0,57, 0,57, 0,57,  3, 5, 14,44, 17,58, 44,68, 64,82, 72,110,
      2, 6, 32,63, 14,80, -8,96, -32,106, -56,112, -70,114,  0, 5, 36,66, 18,86, -6,104, -30,114, -50,120,  16, 5, 42,68, 26,92, 4,112, -14,122, -20,124,  16, 4, 50,72, 38,96, 24,114, 16,124, 127},
    BU_PLAINS[] = {46, 7, 5,-44, 0,-64, 2,-90, 9,-104, 15,-88, 15,-62, 11,-44,  12, 2, 9,-102, 8,-46,  46, 7, 12,-42, 16,-62, 28,-84, 39,-92, 38,-76, 29,-56, 19,-40,  12, 2, 38,-90, 16,-43,  16, 3, 1,-80, 8,-74, 14,-80,  16, 3, 24,-78, 30,-72, 38,-76,
      38, 16, 0,48, 12,46, 21,36, 25,20, 29,4, 26,-16, 22,-31, 12,-39, 0,-41, -12,-39, -22,-31, -26,-16, -29,4, -25,20, -21,36, -12,46,
      17, 4, -14,-32, -5,-34, 5,-33, 14,-32,  17, 3, -12,-28, 0,-29, 12,-28,  17, 3, -10,-24, 0,-25, 10,-24,  1, 2, 2,-19, 2,-12,
      3, 5, 28,5, 21,10, 15,13, 13,18, 14,24,  17, 5, 9,14, 13,20, 16,28, 14,36, 11,42,  17, 4, 19,16, 21,24, 20,32, 17,38,  17, 3, 24,12, 24,20, 22,28,  17, 3, 7,4, 14,7, 21,3,  17, 3, 9,8, 14,10, 20,8,  17, 3, 23,-7, 27,-9, 28,-13,  17, 3, 24,-4, 28,-3, 30,-6,
      2, 5, -13,29, -6,27, 0,28, 6,27, 13,29,  16, 3, -8,34, 0,35, 8,34,  17, 2, 3,38, 4,43,
      42, 4, 26,-17, 30,-15, 24,0, 22,-2,  3, 4, 14,46, 18,60, 44,68, 74,110,
      5, 4, 3,58, 20,56, 20,61, 3,63,  5, 4, 3,66, 24,64, 24,69, 3,71,  5, 4, 3,74, 26,72, 26,77, 3,79,  12, 4, 0,82, 5,88, 0,94, -5,88, 127};
static const int8_t *const BUST[10] = {BU_HOFMANN, BU_DALAI, BU_LEARY, BU_SHULGIN, BU_SABINA, BU_SHIVA, BU_JESUS, BU_GANESHA, BU_BUDDHA, BU_PLAINS};
static void bu_hair(uint32_t n, float D, float low, float amp, float waves, float len, float part, uint32_t all)      /* n locks a side, D dots deep, from the parting round the skull and down; all: every one of them white */
{
    uint32_t i, j; int m; { pt_t c = TW(0, -14), a = TW(-25.5f - D, -14), b = TW(25.5f + D, -14 + 0.92f * len); toval(c.x, c.y, (26 + D) * mz_, (28 + D) * mz_, T_BG); quad(a.x, a.y, b.x, a.y, b.x, b.y, a.x, b.y, T_BG); }
    for (m = -1; m <= 1; m += 2) for (i = 0; i < n; i++) {
        float f = 1.0f - (float)i / (float)(n - 1u), d = D * f + 0.5f * a_k * f, e = 9.0f * eh(i + 30u + (m > 0 ? 9u : 0u)); pt_t p[17];
        for (j = 0; j < 17u; j++) { float u = (float)j / 16.0f, a = 0.75f + (float)m * mixf(0.006f, 0.27f, fm_minf(1.0f, low * u)), o = fm_maxf(0.0f, low * u - 1.0f) / (low - 0.999f), q = d + amp * (0.6f + 0.4f * f) * fm_sin_turns(waves * u + 0.10f * (float)i + (m > 0 ? 0.4f : 0.0f) + 0.03f * tc_) * fm_minf(1.0f, 5.0f * u), yy, xx = pol(a, 1.0f, &yy);
            p[j] = TW((26.0f + q) * xx + part * (1.0f - u) * (1.0f - u), -14.0f + (28.0f + q) * yy + (len + (len > 5.0f ? e : 0.0f)) * o + (0.0f) * f); }
        tline(p, 17, mz_ > 0.8f && !(i & 1u), !i || all || !(i & 1u) ? T_FG : tg_(0.55f), 0);
    }
}
static void bu_beard(float wide, float len, uint32_t n, float amp, float fork)      /* from ear to ear, combed down */
{
    uint32_t i; pt_t p[33];
    for (i = 0; i < 33u; i++) { float a = -0.02f + 0.54f * (float)i / 32.0f, c = fm_sin_turns(a + 0.25f), s = fm_sin_turns(a), r = 0.95f + 0.09f * fm_fabsf(fm_sin_turns(4.5f * (float)i / 32.0f)); p[i] = TW((wide - 3.0f * s) * c * r, 10 + (len * s - fork * fm_maxf(0.0f, 1.0f - 6.0f * fm_fabsf(c)) + 1.5f * a_k * s) * r); }
    poly(p, 24, T_BG); poly(&p[8], 24, T_BG); tline(p, 33, mz_ > 0.8f, T_FG, 0);
    for (i = 0; i < n; i++) { float a = 0.015f + 0.47f * (float)i / (float)(n - 1u), c = fm_sin_turns(a + 0.25f), s = fm_sin_turns(a), e = i & 1u ? 0.95f : 0.82f; t_lock(P_(0.72f * wide * c, 13 + 0.30f * len * s), P_(wide * c, 13 + 0.55f * len * s), P_((wide - 3.0f * s) * c * e, 10 + (len * s - fork * fm_maxf(0.0f, 1.0f - 6.0f * fm_fabsf(c))) * e), amp, 2.0f, (c > 0.0f ? -0.07f : 0.07f) * (float)i + 0.04f * tc_, 0, i & 1u ? T_FG : tg_(0.55f)); }
    { pt_t o = TW(0, 24); int m; toval(o.x, o.y, 8.5f * mz_, 2.2f * mz_, T_BG); { pt_t l[5] = {TW(-9, 23), TW(-4, 25.5f), TW(0, 26.3f), TW(4, 25.5f), TW(9, 23)}; tline(l, 5, mz_ > 0.8f, T_FG, 0); } for (m = -1; m <= 1; m += 2) for (i = 0; i < 4u; i++) { float X = 2.0f + 4.0f * (float)i; pt_t q[4] = {TW(m * 0.6f * X, 17.6f), TW(m * (X + 1.5f), 19), TW(m * (X + 4.0f), 22.5f + 0.4f * (float)i), TW(m * (X + 4.5f), 28 + 0.8f * (float)i)}; tline(q, 4, mz_ > 0.8f, T_FG, 0); } }
}
static void bu_eyes(float op, float brow, float tilt, float wink)      /* op how far they are open; brow how bushy; tilt its outer end up */
{
    int m; uint32_t i; float trip = 1.0f + 0.35f * a_k;
    for (m = -1; m <= 1; m += 2) {
        float X = m * 14.5f, Y = -8.0f, o = m > 0 ? op * (1.0f - 0.92f * wink) : op; pt_t p[9]; uint16_t w = T_FG;
        for (i = 0; i < 9u; i++) { float u = -1.0f + 0.25f * (float)i; p[i] = TW(X + 8.8f * u, Y + 1 - 5.4f * o * (1.0f - u * u)); } tline(p, 9, mz_ > 0.6f, w, 0);
        for (i = 0; i < 9u; i++) { float u = -1.0f + 0.25f * (float)i; p[i] = TW(X + 8.8f * u, Y + 1 + 3.8f * o * (1.0f - u * u)); } tline(p, 9, 0, w, 0);
        for (i = 0; i < 9u; i++) { float u = -1.0f + 0.25f * (float)i; p[i] = TW(X + 10.2f * u, Y - 2.8f - 4.8f * (1.0f - u * u)); } tline(p, 9, 0, tg_(0.55f), 0);
        if (o > 0.25f) { pt_t e = TW(X + 1.2f * fm_sin_turns(0.04f * tc_), Y + 0.8f); float r = 3.9f * mz_; tring(e.x, e.y, r, fm_minf(r, 5.0f * o * mz_), 14, 0, 0, T_ACC); toval(e.x, e.y, 0.78f * r, fm_minf(0.78f * r, 4.0f * o * mz_), ta_(0.55f)); disc(e.x, e.y, 0.36f * r * trip * fm_minf(1.0f, 1.5f * o), T_BG); disc(e.x - 0.3f * r, e.y - 0.3f * r, 0.13f * r, T_FG); }
        for (i = 0; i < 2u + (uint32_t)(4.0f * brow); i++) { float u = (float)i / (1.0f + 4.0f * brow), x0 = X + m * (-9.0f + 18.0f * u), y0 = Y - 9.0f - 3.0f * fm_sin_turns(0.5f * u) - tilt * u; wl(x0, y0 + 1.5f, x0 + m * 4.0f, y0 - 1.0f - 2.6f * brow, brow > 0.8f && mz_ > 0.8f, w); }
        { pt_t b[4]; for (i = 0; i < 4u; i++) { float u = (float)i / 3.0f; b[i] = TW(X + m * (-9.5f + 20.0f * u), Y - 8.5f - 3.0f * fm_sin_turns(0.5f * u) - tilt * u); } tline(b, 4, 1, w, 0); }
    }
}
static void bu_nose(float long_, float wide)
{
    pt_t p[6] = {TW(-3.5f, -8), TW(-3.2f, long_ - 9), TW(-wide, long_ - 3.5f), TW(-0.55f * wide, long_ - 0.5f), TW(0, long_ + 0.8f), TW(0.55f * wide, long_ - 0.5f)}, q[3] = {TW(0.55f * wide, long_ - 0.5f), TW(wide, long_ - 3.5f), TW(0.7f * wide, long_ - 7)};
    tline(p, 6, mz_ > 0.8f, T_FG, 0); tline(q, 3, mz_ > 0.8f, T_FG, 0); wl(-0.5f * wide, long_ - 2, -0.2f * wide, long_ - 1.6f, 0, T_FG); wl(0.5f * wide, long_ - 2, 0.2f * wide, long_ - 1.6f, 0, T_FG); wl(3.2f, -6, 3.4f, 1, 0, tg_(0.35f));
}
static void t_bust(uint32_t who)                      /* where the camera is */
{
    uint32_t i, j; int m; pt_t o = TW(0, 0); float z = mz_; who %= 10u;
    if (z < 0.02f) return;
    { pt_t b[8] = {TW(-13, 40), TW(13, 40), TW(18, 60), TW(64, 78), TW(78, 140), TW(-78, 140), TW(-64, 78), TW(-18, 60)}; poly(b, 8, T_BG); }      /* the night behind his shoulders */
    if (who == 6u) { pt_t c = TW(0, -18); toval(c.x, c.y, 56 * z, 56 * z, T_BG); tring(c.x, c.y, 55 * z, 55 * z, 36, 0, 1, T_ACC); tring(c.x, c.y, 51 * z, 51 * z, 36, 0, 0, ta_(0.6f)); for (i = 0; i < 24u; i++) { float b, a = pol((float)i / 24.0f + 0.004f * tc_, 1.0f, &b), l = (i & 1u ? 64.0f : 72.0f) + 6.0f * a_k; tl_(c.x + 59 * z * a, c.y + 59 * z * b, c.x + l * z * a, c.y + l * z * b, !(i & 1u), T_ACC); } bu_hair(8, 15, 1.9f, 1.9f, 3.0f, 72, 0, 0); }
    else if (who == 5u) {                             /* long locks, and piled up on the head the rest, the moon in it */
        bu_hair(7, 13, 2.0f, 1.6f, 4.2f, 76, 0, 0);
        for (i = 0; i < 4u; i++) { pt_t p[13]; float r = 21.0f - 4.0f * (float)i, Y = -52.0f - 9.0f * (float)i; for (j = 0; j < 13u; j++) { float a = 0.5f + 0.5f * (float)j / 12.0f, yy, xx = pol(a, 1.0f, &yy); p[j] = TW(r * xx, Y + (0.75f * r + 1.2f * fm_sin_turns(1.5f * (float)j / 4.0f)) * yy); } poly(p, 13, T_BG); tline(p, 13, z > 0.7f, T_FG, 0); for (j = 1; j < 6u; j++) { float X = r * (-0.8f + 0.27f * (float)j); wl(X, Y - 0.6f * fm_sqrtf(fm_maxf(0.0f, r * r - X * X)), 0.8f * X, Y, 0, tg_(0.5f)); } }
        { pt_t p[14]; for (j = 0; j < 7u; j++) { float yy, xx = pol(0.02f + 0.085f * (float)j, 11.0f, &yy); p[j] = TW(23 + xx, -72 + yy); xx = pol(0.53f - 0.085f * (float)j, 8.6f, &yy); p[7u + j] = TW(23 + xx, -75.5f + yy); } poly(p, 14, T_FG); }
    } else if (who == 3u) bu_hair(9, 21, 1.45f, 2.6f, 3.6f, 20, 0, 0);
    else if (who == 4u || who == 9u) {
        bu_hair(8, 8, 1.5f, 0.3f, 1.0f, 30, 0, 1);
        for (m = -1; m <= 1; m += 2) for (j = 0; j < 10u; j++) { float Y = 28 + 8.5f * (float)j, X = m * (33 + 0.3f * (float)j); pt_t p[4] = {TW(X - 5, Y), TW(X, Y + 5), TW(X + 5, Y), TW(X, Y + 9)}; poly(p, 4, T_BG); tline(p, 4, z > 0.8f, T_FG, 1); wl(X - 2.5f, Y + 1, X, Y + 6, 0, tg_(0.55f)); wl(X + 2.5f, Y + 1, X, Y + 6, 0, tg_(0.55f)); }      /* her braids */
    } else if (who == 2u) bu_hair(9, 11, 1.25f, 1.2f, 1.6f, 12, -9, 0);
    else if (who == 1u) {}                            /* his head is shorn */
    else if (!who) for (m = -1; m <= 1; m += 2) for (i = 0; i < 7u; i++) t_lock(P_(m * 20.0f, -42.0f + 5.0f * (float)i), P_(m * (32.0f + 0.7f * (float)i), -36.0f + 5.0f * (float)i), P_(m * (34.0f - 0.3f * (float)i), -14.0f + 3.5f * (float)i), 0.9f, 1.4f, 0.1f * (float)i, 0, i & 1u ? tg_(0.55f) : T_FG);      /* what he has left of his hair */
    t_strokes(BUST[who], o.x, o.y, z);
    if (who == 2u) { for (i = 0; i < 8u; i++) { float X = -9 + 4.4f * (float)i; t_lock(P_(-12, -46), P_(X, -55), P_(X + 12, -39 + 0.5f * (float)i), 0.8f, 1.2f, 0.08f * (float)i, 0, i & 1u ? tg_(0.55f) : T_FG); }
        for (i = 0; i < 7u; i++) { float X = -13.5f + 4.5f * (float)i; wl(X, 20.5f, 0.93f * X, 31.5f, 0, T_BG); } wl(-15, 27, 15, 27, 0, T_BG);
        for (i = 0; i < 6u; i++) { float b, a = pol((float)i / 6.0f + 0.01f * tc_, 7.0f, &b); pt_t q = TW(33 + a, -22 + b); toval(q.x, q.y, 4.2f * z, 4.2f * z, T_BG); tring(q.x, q.y, 4.2f * z, 4.2f * z, 11, 0, z > 0.8f, T_ACC); } wdisc(33, -22, 3.4f, T_FG); }      /* the grin; the flower behind his ear */
    if (who == 3u) bu_beard(34, 62, 19, 1.9f, 0); else if (who == 6u) bu_beard(27, 46, 15, 1.5f, 11);
    if (who != 7u) bu_nose(who == 4u ? 15.0f : who == 5u || who == 8u ? 14.0f : who == 9u ? 19.0f : 17.0f, who == 4u ? 8.6f : who == 1u || who == 9u ? 8.0f : 6.6f);
    { static const uint8_t OP[10] = {62, 66, 84, 66, 50, 34, 78, 58, 14, 48}, BR[10] = {60, 45, 70, 125, 30, 40, 60, 25, 0, 70}; static const int8_t TI[10] = {0, 1, 3, -1, -2, 4, -1, 2, 2, -3}; float wk = who == 6u ? tin(0, 0.3f, 1.1f, 1.5f) * 0.0f + (frac(0.125f * tc_) < 0.16f ? 1.0f : 0.0f) : 0.0f; bu_eyes(0.01f * OP[who], 0.01f * BR[who], TI[who], wk); }
    if (who == 7u) bu_trunk();
    if (who == 8u) {                                  /* his hair in little curls, the light on his brow */
        for (j = 0; j < 5u; j++) for (i = 0; i < 9u + j; i++) { float a = mixf(0.555f, 0.945f, ((float)i + 0.5f) / (9.0f + (float)j)), yy, xx = pol(a, 1.0f, &yy); t_curl((13.0f + 3.9f * (float)j) * 1.0f * xx + 4.0f * xx, -20.0f + (9.0f + 5.2f * (float)j) * yy, 2.1f, eh(i + 9u * j), 1.0f, 0, j & 1u ? tg_(0.7f) : T_FG); }
        for (j = 0; j < 3u; j++) for (i = 0; i < 4u; i++) t_curl(-8.0f + 5.4f * (float)i, -67.0f + 6.0f * (float)j, 2.1f, eh(i + j), 1.0f, 0, T_FG);
        { pt_t q = TW(0, -19); disc(q.x, q.y, (2.2f + 1.4f * a_k) * z, T_ACC); for (i = 0; i < 12u; i++) { float yy, xx = pol((float)i / 12.0f, 1.0f, &yy); al(q.x + 4 * z * xx, q.y + 4 * z * yy, q.x + (6 + 4 * a_k) * z * xx, q.y + (6 + 4 * a_k) * z * yy, ta_(0.7f)); } }
    }
    if (who == 9u) {                                  /* the pipe; its smoke winds itself up */
        pt_t s[22]; pt_t q[4] = {TW(12, 29), TW(48, 38), TW(48, 41), TW(12, 32)}, h[4] = {TW(46, 24), TW(56, 24), TW(54, 43), TW(47, 43)}; poly(q, 4, T_BG); tline(q, 4, z > 0.8f, T_FG, 1); poly(h, 4, T_BG); tline(h, 4, z > 0.8f, T_FG, 1); { pt_t e = TW(51, 24); toval(e.x, e.y, 4.2f * z, 1.5f * z, T_ACC); }
        for (j = 0; j < 2u; j++) { for (i = 0; i < 22u; i++) { float u = (float)i / 21.0f, r = u < 0.55f ? 0.0f : 1.0f, v = r > 0.0f ? (u - 0.55f) / 0.45f : 0.0f, yy, xx = pol(0.25f + 1.6f * v, 15.0f * (1.0f - 0.85f * v), &yy); s[i] = u < 0.55f ? TW(51 + 5.0f * fm_sin_turns(1.4f * u - 0.0625f * tc_ + 0.12f * (float)j) * u * 2.0f, 21 - 95 * u) : TW(56 + 14 * (float)j + xx, -46 - 13 * (float)j + yy - 0.0f); } tline(s, 12, 0, j ? tg_(0.5f) : T_FG, 0); tline(&s[12], 10, 0, j ? tg_(0.5f) : T_FG, 0); }
    }
    if (who == 5u) {                                  /* the third eye sees; the snake has laid itself round his neck */
        pt_t e = TW(0, -26); pt_t s[18]; toval(e.x, e.y, 3.2f * z * (1 + 0.4f * a_k), 5.0f * z * (1 + 0.3f * a_k), T_ACC); toval(e.x, e.y, 1.2f * z, 3.0f * z, T_BG);
        for (j = 0; j < 2u; j++) { for (i = 0; i < 18u; i++) { float u = (float)i / 17.0f, yy, xx = pol(0.02f + 0.46f * u, 1.0f, &yy); s[i] = TW((26 + 5.0f * (float)j) * xx, 54 + (13 + 6.0f * (float)j) * yy + 1.3f * fm_sin_turns(3 * u + 0.1f * tc_)); } tline(s, 18, 1, T_ACC, 0); }
        for (i = 0; i < 14u; i++) { float u = ((float)i + 0.5f) / 14.0f, yy, xx = pol(0.02f + 0.46f * u, 1.0f, &yy); wl(26 * xx, 54 + 13 * yy, 31 * xx, 54 + 19 * yy, 0, ta_(0.6f)); }
        { pt_t h = TW(37, 46); t_shead(h.x, h.y, 0.62f * z, 1.0f, 0.80f, -0.60f, a_k); }
    }
    if (who == 0u) { float b, a = pol(0.75f + 0.045f * tc_, 1.0f, &b); t_bike(o.x + 78 * z * a, o.y + 66 * z * b, 1.05f * z, 0.25f * tc_, T_ACC); }      /* and round him goes the bicycle */
    if (who == 4u) for (m = -1; m <= 1; m += 2) t_shroom(m * 58.0f, 66, 0.62f, 0.03f * fm_sin_turns(0.125f * tc_ + (m > 0 ? 0.3f : 0.0f)), z > 0.8f);
}
#define T5A 269.4f                                    /* when the first of them comes, and how long the story stays with each: half of it he stands before us */
#define T5B 2.1f
static float tex_ = 120.0f, tey_ = 84.0f;            /* the middle of the whirl: at first it is the glass of his spectacles */
static void t_elves(void)                              /* beats 268 to 285: they go round together in the whirl, one after another comes to the front */
{
    int32_t i, k; float wind = tw(280, 284.6f), a = tw(268.2f, 270) * (1.0f - tw(280.4f, 282.5f)), X = tex_, Y = tey_, p = (tt_ - T5A) / T5B, s = fm_floorf(p); s = s - 1.0f + s5((p - s) * 2.0f) + 0.05f * fm_sin_turns(0.03125f * tc_); if (tt_ > 279.7f) s = 4.0f + 1.7f * s5((tt_ - 279.7f) / 2.2f);
    t_whirl(X, Y, 178, 6, t_twist(), -0.016f * tc_ * 1.0f, a); t_stream(X, Y, 178, t_twist(), 0.03f * tc_, 40, a);
    for (k = 3; k >= 0; k--) for (i = 0; i < 5; i++) {  /* whoever is farthest first. They come out of the middle on the right, pass before us and go back into it on the left */
        float d = (float)i - s, e = fm_fabsf(d), c, w, z, in; if ((int32_t)(e * 2.0f) != k || e >= 1.55f) continue;
        c = 0.5f + 0.5f * fm_sin_turns(0.19f * d + 0.25f); in = 1.0f - s5((e - 1.0f) / 0.55f); w = c * c; z = (0.20f + 0.90f * w) * in * (1.0f + 0.03f * a_k); if (z < 0.05f) continue;
        t_look(z, 0, 6.0f, X + 100.0f * fm_sin_turns(0.19f * d) * in, Y - 30.0f * (1.0f - c) * in); t_bust(tcast_[i]);
        { pt_t q[4] = {TW(-72, 122), TW(72, 122), TW(80, 122 + 330 * in), TW(-80, 122 + 330 * in)}; poly(q, 4, T_BG); tl_(q[0].x, q[0].y, q[3].x, q[3].y, 0, T_FG); tl_(q[1].x, q[1].y, q[2].x, q[2].y, 0, T_FG); }      /* the drawing of each ends at his breast: further down it is night */
    }
    t_look(1, 0, 0, 120, 84);
    if (tt_ > 280.0f) t_groove(120, 84, 151.0f * mixf(0.5f, 1.0f, wind), 0.0f, 1.05f * tw(280, 284.4f), 1.0f - tw(281.5f, 285), 0.25f * (tt_ - 285.0f), 0, T_ACC);
}
/* ---- the wall of loudspeakers, and they who dance before it. The middle one is at (0, 0), 58 wide; the ground at 195 -------------------------------------- */
#define DGY 195.0f
static float t_trip(void);
static float tdim_;                         /* how bright the wall is; the head of the one we follow */
static void t_cone(float x, float y, float r, float wide, uint16_t c, uint32_t near_)      /* one membrane: its rings are pushed out by the blow */
{
    pt_t o = TW(x, y); float R = r * mz_, e = 1.0f + 0.09f * wide * a_k; uint32_t n = R > 40.0f ? 30u : R > 16.0f ? 18u : 11u, i;
    if (o.x + R < 0.0f || o.x - R > 240.0f || o.y + R < tra_ || o.y - R > trb_) return;
    tring(o.x, o.y, R, R, n, 0, R > 14.0f, c); if (near_ > 1u) tring(o.x, o.y, 0.90f * R, 0.90f * R, n, 0, 0, c);
    if (near_ > 1u) tring(o.x, o.y, 0.60f * R * e, 0.60f * R * e, n, 0, 0, c); tring(o.x, o.y, 0.30f * R * e, 0.30f * R * e, n > 18u ? 18u : n, 0, R > 14.0f, c);
    if (t_trip() > 0.02f && R > 9.0f && ((int32_t)fm_floorf(x * 0.0154f + 0.5f) & 1)) { float g = t_trip(); disc(o.x, o.y, 0.86f * R, T_BG); t_whirl(o.x, o.y, 0.86f * R, 3, 1.3f * (0.6f + 0.4f * fm_sin_turns(0.03f * tc_)), -0.05f * tc_, g); return; }
    { float g = t_trip(), op = g * fm_clampf(1.6f * fm_sin_turns(0.0625f * tc_ + 0.013f * (x + y)) + 0.9f, 0.0f, 1.0f); if (g > 0.02f && R > 9.0f) { pt_t u[17]; uint32_t k; for (k = 0; k < 17u; k++) { float a = (float)k / 16.0f, s = fm_sin_turns(a); u[k] = P_(o.x + 0.84f * R * fm_sin_turns(a + 0.25f), o.y + 0.60f * op * R * s * fm_fabsf(s)); } disc(o.x, o.y, 0.86f * R, T_BG); poly(u, 16, T_BG); tline(u, 17, R > 14.0f, T_FG, 0); if (op > 0.25f) { float X = o.x + 0.22f * R * fm_sin_turns(0.05f * tc_), q = 0.34f * R * op; tring(X, o.y, q, q, 16, 0, 0, T_ACC); disc(X, o.y, 0.5f * q * (1.0f + 0.5f * a_k), T_ACC); } } }
    if (R > 26.0f) for (i = 0; i < 8u; i++) { float yy, xx = pol((float)i * 0.125f + 0.06f, 1.12f * R, &yy); disc(o.x + xx, o.y + yy, 0.022f * R + 0.5f, c); }
}
static void t_wall(void)
{
    int32_t i, j; uint32_t k; uint16_t c = tg_(tdim_), d = tg_(0.45f * tdim_); float even = tw(288.8f, 290.4f);
    for (j = -1; j <= 1; j++) for (i = -3; i <= 3; i++) {
        float x = 130.0f * (float)i, y = 130.0f * (float)j; pt_t p[4] = {TW(x - 63, y - 63), TW(x + 63, y - 63), TW(x + 63, y + 63), TW(x - 63, y + 63)};
        if (p[1].x < 0.0f || p[0].x > 240.0f || p[2].y < tra_ || p[0].y > trb_) continue;
        tline(p, 4, mz_ > 0.9f, c, 1);
        if (j == -1) { for (k = 0; k < 4u; k++) t_cone(x + (k & 1u ? 30.0f : -30.0f), y + (k & 2u ? 30.0f : -30.0f), 25, 0.6f, c, 1); }
        else if (i || j) t_cone(x, y, 54, 1.0f, c, 2);
    }
    for (i = -5; i <= 5; i++) { float x = 87.0f * (float)i; pt_t p[4] = {TW(x - 40, -240), TW(x + 40, -240), TW(x + 40, -200), TW(x - 40, -200)}, q[4] = {TW(x - 13, -226), TW(x + 13, -226), TW(x + 13, -214), TW(x - 13, -214)}; if (p[1].x < 0.0f || p[0].x > 240.0f || p[2].y < tra_) continue; tline(p, 4, 0, c, 1); tline(q, 4, 0, c, 1); for (k = 0; k < 4u; k++) al(p[k].x, p[k].y, q[k].x, q[k].y, d); }      /* the horns on top */
    {                                                 /* the one in the middle is the gate: it was the spiral, and it is green */
        pt_t o = TW(0, 0); float R = 58.0f * mz_, e = 1.0f + 0.07f * a_k; uint32_t n; (void)n;
        if (even < 0.98f) t_groove(o.x, o.y, R, even, 1.0f, 0.0f, 0.25f * (tt_ - 285.0f) * (1.0f - even), 0, T_ACC);
        else { tring(o.x, o.y, R, R, 34, 0, 1, T_ACC); tring(o.x, o.y, 0.86f * R, 0.86f * R, 34, 0, 0, T_ACC); for (k = 1; k < 5u; k++) tring(o.x, o.y, R * e * 0.1429f * (float)k, R * e * 0.1429f * (float)k, 26, 0, k == 2u, ta_(1.0f - 0.11f * (float)k)); }
    }
    { pt_t g = TW(0, DGY); if (g.y < trb_) { for (k = 0; k < 1u; k++) quad(0, g.y, 240, g.y, 240, 260, 0, 260, T_BG); tl_(0, g.y, 239, g.y, 0, T_FG); al(0, g.y + 2, 239, g.y + 2, tg_(0.35f)); } }
}
static void t_tube(pt_t a, pt_t b, float w)            /* an arm in its sleeve: a contour */
{
    if (fm_maxf(a.y, b.y) < tra_ - w || fm_minf(a.y, b.y) > trb_ + w) return;
    bar_(a.x, a.y, b.x, b.y, w + 2.0f, T_FG); disc(b.x, b.y, 0.5f * w + 1.0f, T_FG); disc(a.x, a.y, 0.5f * w + 1.0f, T_FG); bar_(a.x, a.y, b.x, b.y, w, T_BG); disc(b.x, b.y, 0.5f * w, T_BG); disc(a.x, a.y, 0.5f * w, T_BG);
}
static const int8_t CR_HOOD[] = {38, 11, 0,-26, 9,-23, 15,-14, 16,-2, 13,8, 6,12, -6,12, -13,8, -16,-2, -15,-14, -9,-23,  16, 4, 0,-26, 1,-14, 0,-2, 0,12,  17, 3, 9,-20, 11,-6, 8,8, 127},
    CR_CAP[] = {38, 10, 0,-22, 9,-20, 13,-12, 13,0, 9,9, 0,12, -9,9, -13,0, -13,-12, -9,-20,  2, 3, -13,-7, 0,-4, 13,-7,  0, 4, -4,-5, -3,-9, 3,-9, 4,-5,  16, 2, 0,-22, 0,-9,  17, 3, 5,2, 6,6, 4,10, 127},
    CR_BUN[] = {38, 8, 0,-36, 6,-34, 8,-28, 5,-22, -5,-22, -8,-28, -6,-34, -3,-36,  38, 10, 0,-23, 9,-20, 13,-11, 13,0, 9,9, 0,12, -9,9, -13,0, -13,-11, -9,-20,  17, 3, 3,-22, 7,-8, 7,8,  16, 3, 0,-22, 1,-8, 0,10,  12, 4, -4,-24, 4,-24, 4,-21, -4,-21, 127},
    CR_LONG[] = {38, 12, 0,-23, 10,-20, 15,-10, 16,6, 17,24, 12,34, 4,31, -4,35, -13,32, -17,22, -16,4, -14,-12,  17, 4, 4,-21, 9,-6, 8,12, 10,30,  16, 4, 0,-22, 1,-4, -1,14, 1,31, 127},
    CR_CREST[] = {38, 10, 0,-21, 9,-18, 13,-10, 13,0, 9,9, 0,12, -9,9, -13,0, -13,-10, -9,-18,  46, 9, -4,8, -5,-18, -9,-32, -3,-27, 0,-38, 3,-27, 8,-33, 5,-18, 4,8,  17, 3, 9,-12, 10,-2, 8,6, 127};
static void t_crowd(void)                             /* seen from behind: hoods, caps, somebody's crest; their arms in the air; in the middle there is room for him */
{
    static const int16_t AT[7] = {-222, -156, -90, 92, 156, 220, 284}; static const int8_t *const HD[5] = {CR_HOOD, CR_CAP, CR_BUN, CR_LONG, CR_CREST}; uint32_t i, j;
    for (i = 0; i < 7u; i++) {
        float s = 1.25f + 0.25f * eh(i + 5300u), near_ = fm_minf(1.0f, 0.8f / mz_), hop = 8.0f * near_ * a_k * (0.5f + 0.5f * eh(i + 5310u)), x = (float)AT[i] + 3.0f * fm_sin_turns(0.25f * tc_ + eh(i)), y = 250.0f - 74.0f * s * (0.92f + 0.10f * eh(i + 5320u)) - hop, w = s * mz_, g = t_trip(); pt_t o = TW(x, y);
        if (o.x + 60.0f * w < 0.0f || o.x - 60.0f * w > 240.0f || o.y - 60.0f * w > trb_) continue;
        for (j = 0; j < 2u; j++) { float m = j ? 1.0f : -1.0f, up = (i * 2u + j) % 5u == 1u ? 1.0f : 0.0f, l = up * (0.7f + 0.3f * fm_sin_turns(0.5f * tc_ + eh(i + 5340u)) + 0.3f * near_ * a_k), ex, ey, hx = x + m * (33 - 4 * l) * s, hy = y + (34 - 66 * l) * s; t_ik(x + m * 21 * s, y + 23 * s, hx, hy, 24 * s, 25 * s, m, &ex, &ey); t_tube(TW(x + m * 21 * s, y + 23 * s), TW(ex, ey), 9.0f * w); t_tube(TW(ex, ey), TW(hx, hy), 7.0f * w);
            { pt_t h = TW(hx, hy - 5 * s); disc(h.x, h.y, 5.4f * w + 0.8f, T_FG); disc(h.x, h.y, 5.4f * w - 0.4f, T_BG); if (up > 0.5f) t_tube(TW(hx + 2 * s, hy - 8 * s), TW(hx + 3 * s, hy - 18 * s), 2.6f * w); } }
        { pt_t p[8] = {TW(x - 9 * s, y + 9 * s), TW(x + 9 * s, y + 9 * s), TW(x + 24 * s, y + 17 * s), TW(x + 28 * s, y + 34 * s), TW(x + 26 * s, y + 90 * s), TW(x - 26 * s, y + 90 * s), TW(x - 28 * s, y + 34 * s), TW(x - 24 * s, y + 17 * s)}; poly(p, 8, T_BG); tline(p, 8, 0, T_FG, 1); }
        if (i == 3u) { static const int8_t N23[] = {8, 6, -12,2, -9,-1, -5,1, -6,5, -12,11, -4,11,  8, 7, 3,1, 7,-1, 11,2, 6,5, 11,8, 7,12, 2,10, 127}; t_strokes(N23, TW(x, y + 42 * s).x, TW(x, y + 42 * s).y, 1.3f * w); }      /* the number of the free parties */
        if (g > 0.03f) t_shroom(x, y - 18 * s, 0.42f * s * g, 0.03f * fm_sin_turns(0.125f * tc_ + eh(i)), w > 1.0f);
        t_strokes(HD[i % 5u], o.x, o.y, w);
    }
}
static float t_trip(void) { return tw(298.3f, 299.8f); }      /* how far it has taken hold */
/* ---- the one we follow: from the front, a hood, a fringe, a ring in his nose. The same at the party and where he becomes the shaman (up to 1.09 he was seen from
 * the side at the party, and wore headphones: nobody does, before a wall like that) ------------- */
static const int8_t BU_GUEST[] = {38, 15, 0,-62, 20,-58, 36,-42, 43,-18, 42,8, 34,32, 24,50, 0,56, -24,50, -34,32, -42,8, -43,-18, -36,-42, -20,-58, -8,-61,
      38, 14, 0,46, 9,43, 18,33, 24,16, 25,-6, 24,-24, 18,-36, 0,-42, -18,-36, -24,-24, -25,-6, -24,16, -18,33, -9,43,
      1, 4, 0,-50, 16,-46, 27,-30, 30,-6,  1, 4, 30,-6, 28,18, 20,38, 0,51,  17, 4, 38,-34, 40,-14, 38,8, 31,28,
      8, 4, 5,15, 7,18, 5,20, 3,18,  17, 3, 9,2, 14,4, 19,2,
      3, 5, 24,50, 32,62, 60,76, 74,96, 80,124,  9, 4, 10,56, 11,72, 9,84, 11,90,  17, 4, 20,54, 14,70, 0,78, 0,78, 127},
      GU_LIPS[] = {0, 6, -10,26, -5,24, 0,25, 5,24, 10,26, 0,27,  4, 6, -10,26, 0,27, 10,26, 5,31, 0,32, -5,31,  16, 2, -3,37, 3,37, 127};
static void t_guest(float open, float out, float wide)      /* where the camera is; his mouth, his tongue, his eyes */
{
    float z = mz_; uint32_t i; pt_t o = TW(0, 0);
    t_strokes(BU_GUEST, o.x, o.y, z);
    if (z > 0.3f) for (i = 0; i < 9u; i++) { float X = -17 + 4.2f * (float)i; t_lock(P_(-4 + 0.3f * X, -41), P_(1.1f * X, -40), P_(1.15f * X + 3, -25 - 0.012f * X * X), 1.0f, 1.3f, 0.1f * (float)i, i & 1u && z > 0.8f, i & 1u ? T_FG : tg_(0.55f)); }
    if (z > 0.3f) { bu_eyes(1.0f + 0.35f * wide, 0.6f, 1, 0); bu_nose(15, 6); } else { wl(-19, -8, -9, -8, 0, T_FG); wl(9, -8, 19, -8, 0, T_FG); }
    if (open < 0.03f) { t_strokes(GU_LIPS, o.x, o.y, z); return; }
    {   /* the mouth: his lips part, and out of it, over the chin, the tongue */
        pt_t l[16], h[16], t[11], c[3]; float H = 8.0f * open, y = 27.0f + 0.35f * H;
        for (i = 0; i < 16u; i++) { float b, a = pol((float)i / 16.0f, 1.0f, &b); l[i] = TW((11.5f - 1.0f * open) * a, y + (H + 3.4f) * b - (b < 0.0f ? 1.2f * fm_fabsf(fm_sin_turns((float)i / 8.0f)) : 0.0f)); h[i] = TW((9.0f - 0.5f * open) * a, y + H * b); }
        poly(l, 16, T_BG); tline(l, 16, z > 0.8f, T_FG, 1); tline(h, 16, 0, T_FG, 1);
        { pt_t q[4] = {TW(-6.5f, y - 0.62f * H), TW(-6, y - 0.36f * H), TW(6, y - 0.36f * H), TW(6.5f, y - 0.62f * H)}; tline(q, 4, 0, tg_(0.7f), 0); for (i = 0; i < 3u; i++) wl(-3.0f + 3.0f * (float)i, y - 0.72f * H, -3.0f + 3.0f * (float)i, y - 0.36f * H, 0, tg_(0.45f)); }      /* his upper teeth */
        if (out > 0.02f) {
            static const int8_t TN[11][2] = {{-6, 0}, {-8, 8}, {-9, 15}, {-8, 21}, {-5, 25}, {0, 26}, {5, 25}, {8, 21}, {9, 15}, {8, 8}, {6, 0}};
            for (i = 0; i < 11u; i++) t[i] = TW((float)TN[i][0] * (0.75f + 0.25f * out), y + (float)TN[i][1] * out);
            poly(t, 11, T_BG); tline(t, 11, z > 0.8f, T_FG, 0); c[0] = TW(0, y + 1); c[1] = TW(0.5f, y + 9 * out); c[2] = TW(0, y + 17 * out); tline(c, 3, 0, tg_(0.55f), 0);
        }
    }
}
#define HS_ 0.46f
#define HPX 0.0f                                     /* in the middle, under the green one; one unit HS_ of the wall's */
#define HPY 118.0f
static struct { float hx, hy, open, out, wide, nod, gone, whirl; } he_;      /* his hand, his mouth, his tongue, his pupil; he nods to the kick */
#define DOX 58.0f                                     /* the way in is the sun, in the numbers of the picture */
#define DOY (-52.0f)
#define DOORX (5.95f * HS_ * 0.01f * DOX)
#define DOORY (5.95f * HS_ * 0.01f * DOY)
static float tpx_, tpy_;                              /* the paper's middle; ttx_, tty_ go from there to the sun */
static float ttrip_a_;                                /* how much the paper itself has begun to move */
static pt_t HX_(float X, float Y) { return TW(HPX + HS_ * X, HPY + he_.nod + HS_ * Y); }
static void t_hero_pose(void)
{
    float in = tw(296.9f, 297.9f), off = tw(298.3f, 299.6f); he_.nod = 3.0f * a_k * (1.0f - tw(293.5f, 295.0f)) * fm_minf(1.0f, 1.0f / mz_);
    he_.out = tw(296.6f, 297.4f); he_.open = 0.9f * tw(296.4f, 297.2f); he_.wide = 0.35f * tw(298.2f, 299.4f); ttrip_a_ = tw(298.3f, 299.6f);      /* once only: up to 1.08 the camera went to the paper, back to him and to the paper again */
    he_.hx = mixf(mixf(58, 1, in), 74, off); he_.hy = mixf(mixf(44, 51, in), 170, off) - 5.0f * fm_sin_turns(0.5f * in) + 0.6f * fm_sin_turns(0.0625f * tc_);
    thx_ = HPX; thy_ = HPY; { float on = tw(297.8f, 298.2f); ttx_ = HPX + HS_ * mixf(he_.hx - 1.0f, 0, on); tty_ = HPY + he_.nod + HS_ * mixf(he_.hy - 9, 42, on); tpx_ = ttx_; tpy_ = tty_; he_.gone = s5((tt_ - 300.9f) / 1.5f); he_.whirl = fm_clampf((tt_ - 302.0f) / 3.2f, 0.0f, 1.0f); on = tw(301.4f, 303.4f); ttx_ += DOORX * on; tty_ += DOORY * on; } 
}
static pt_t sw_at(float X, float Y, float x, float y, float v, float w)      /* a place of the picture; w: how far it has been wound up into the sun: what is near it goes first */
{
    float dx = X - DOX, dy = Y - DOY, d = fm_sqrtf(dx * dx + dy * dy), u = 1.0f - s5(1.55f * w - 0.0029f * fm_minf(d, 180.0f)), t = msm(w) * 0.9f * fm_expf(-0.013f * d) + 0.55f * (1.0f - u), c = fm_sin_turns(t + 0.25f), s = fm_sin_turns(t), g = u * (1.0f + fm_minf(0.05f, 1.5f / (d + 1.0f)) * fm_sin_turns(0.03f * d - 0.125f * tc_) * fm_minf(1.0f, 4.0f * ttrip_a_) * ttrip_a_);
    return P_(x + v * (DOX + g * (dx * c - dy * s)), y + v * (DOY + g * (dx * s + dy * c)));
}
static void t_deep(float x, float y, float a);
static void t_paper(float x, float y, float r, float a)      /* the trip, r from the middle to an edge; a: it wakes */
{
    pt_t p[25]; uint32_t i, k; if (r < 1.0f) return;
    for (k = a > 0.05f && r > 12.0f ? 7u : 0u; ; k--) {  /* its own edge, again and again, each softer than the last */
        float v = k ? ((float)k - 1.0f + frac(0.25f * tc_)) / 7.0f : 0.0f, z = r * (1.0f + 2.4f * v * v * a + 0.05f * a_k * a), t = 0.02f + 0.20f * v * a * fm_sin_turns(0.03f * tc_);
        for (i = 0; i < 24u; i++) { float q = (float)i / 24.0f, c = fm_sin_turns(q + 0.25f), s = fm_sin_turns(q), l = 1.0f / fm_maxf(fm_fabsf(c), fm_fabsf(s)), yy, xx; l = mixf(l, 1.12f, 0.75f * v * a) * z * (1.0f + (0.02f + 0.12f * a * v) * fm_sin_turns(4.0f * q + 0.12f * tc_) + (i & 1u ? -0.018f : 0.018f)); xx = pol(q + t, l, &yy); p[i] = he_.whirl > 0.0f ? sw_at(100.0f * xx / r, 100.0f * yy / r, x, y, 0.01f * r, he_.whirl) : P_(x + xx, y + yy); }
        if (!k) break; tline(p, 24, v < 0.35f, k & 1u ? ta_(1.0f - v) : tg_(1.0f - v), 1);
    }
    if (he_.whirl > 0.0f) {                           /* the sun runs out behind the picture and its frame; they are wound up into it */
        float V = 0.01f * r, w = he_.whirl;
        if (w < 0.7f) poly(p, 24, T_BG);
        disc(x + V * DOX, y + V * DOY, 270.0f * s5(1.7f * w - 0.1f), T_BG);
        t_deep(x + V * DOX, y + V * DOY, tw(302.4f, 305.2f)); if (w > 0.96f) return;
    } else { poly(p, 24, r > 9.0f ? ta_(0.22f) : T_ACC); if (r > 9.0f) tline(p, 24, 1, T_ACC, 1); } if (r < 4.0f) return;
    if (r > 10.0f) {                                  /* what is printed on it, in numbers to a hundred from the middle to an edge: the mountain and the sun, and he who rides home between them, the 19th of April 1943 */
        static const int8_t PEAK[] = {-84, 30, -66, 8, -56, 14, -40, -8, -22, -34, -14, -32, 6, -66, 14, -60, 24, -44, 34, -26, 48, -4, 60, -18, 66, -12, 84, 16}, SNOW[] = {-22, -34, -15, -26, -10, -31, -4, -20, 3, -29, 9, -14, 16, -27, 22, -17, 28, -26, 34, -26}, ROAD[] = {-84, 74, -40, 68, 0, 72, 40, 66, 84, 70}, HILL[] = {-84, 48, -50, 38, -20, 46, 14, 36, 50, 44, 84, 34},
            YEAR[] = {8, 3, -26,76, -22,73, -22,85,  8, 7, -6,77, -11,79, -14,76, -10,73, -6,75, -7,81, -11,85,  8, 4, 7,85, 7,73, 0,81, 10,81,  8, 7, 15,74, 21,73, 23,76, 18,79, 23,82, 20,85, 14,84, 127},
            RIDER[] = {38, 13, -24,2, -14,-8, 2,-9, 18,-5, 30,-7, 38,0, 34,8, 20,10, 4,14, -10,19, -20,17, -26,12, -27,6,  38, 6, -20,4, -40,9, -56,-12, -50,-16, -38,-1, -22,-6,  38, 6, -56,-12, -61,-15, -70,-22, -66,-25, -55,-20, -50,-16,  16, 4, -16,-6, -14,4, -18,12, -14,18,  16, 3, 16,-4, 12,3, 14,9,
                38, 15, 31,-4, 27,-12, 26,-23, 31,-31, 39,-33, 46,-30, 48,-25, 56,-23, 56,-20, 49,-18, 50,-14, 47,-9, 41,-6, 38,-2, 34,-1,  0, 4, 30,-29, 24,-27, 27,-24, 22,-22,  0, 4, 28,-21, 22,-17, 27,-15, 23,-12,  0, 5, 40,-25, 43,-27, 46,-25, 43,-22, 40,-25,  0, 2, 40,-25, 32,-23,  0, 3, 42,-13, 46,-13, 48,-15,
                38, 8, 20,2, 40,9, 52,2, 50,-8, 45,-9, 44,-2, 38,1, 24,-5, 127};
        const float v = 0.01f * r, w = he_.whirl; const int8_t *const LN_[4] = {PEAK, SNOW, HILL, ROAD}; static const uint8_t LC[4] = {14, 10, 6, 5}; uint32_t h; float ph = 0.25f * tc_, go = he_.gone;
#define SW_(X, Y) sw_at((X), (Y), x, y, v, w)
        if (w <= 0.0f) { float d = 0.86f * r; quad(x - d, y - d, x + d, y - d, x + d, y + d, x - d, y + d, T_BG); tl_(x - d, y - d, x + d, y - d, 0, T_ACC); tl_(x - d, y + d, x + d, y + d, 0, T_ACC); tl_(x - d, y - d, x - d, y + d, 0, T_ACC); tl_(x + d, y - d, x + d, y + d, 0, T_ACC); }
        {                                             /* the sun: its face winds itself up from the middle, its rays grow long and bend */
            pt_t o = SW_(DOX, DOY); float q = 13.0f * v, f = s5(4.0f * w), out = s5(2.6f * w - 0.65f);
            for (i = 0; i < 14u; i++) { pt_t e[5]; for (h = 0; h < 5u; h++) { float yy, xx = pol((float)i / 14.0f + 0.004f * tc_ + 0.022f * fm_sin_turns(0.33f * (float)h - 0.125f * tc_) + 0.07f * f * (float)h, (14.5f + (2.85f + 9.0f * f) * (float)h + (i & 1u ? 0.0f : 0.9f * a_k * (float)h)) * (1.0f - out), &yy); e[h] = P_(o.x + v * xx, o.y + v * yy); } tline(e, 5, r > 40.0f, T_ACC, 0); }
            if (f < 1.0f) { disc(o.x, o.y, q * (1.0f - f), ta_(0.35f)); tring(o.x, o.y, q, q, 18, 0, 0, T_ACC); }
            if (f > 0.0f && out < 1.0f) t_groove(o.x, o.y, q * (1.0f - out), 0, f, 0, 0.25f * f - 0.02f * tc_, 0, T_ACC);
        }
        if (w > 0.0f) {                               /* the frame, before the sun: a band that grows thin as it is wound up */
            pt_t in[24]; float thin = s5(2.2f * w - 0.7f);
            for (i = 0; i < 24u; i++) { float m = 86.0f * ((float)(i % 6u) / 3.0f - 1.0f); float X = i / 6u & 1u ? -m : 86.0f, Y = i / 6u & 1u ? 86.0f : m; if (i > 11u) { X = -X; Y = -Y; } h = (i + 21u) % 24u; in[i] = SW_(X, Y); in[i].x = mixf(in[i].x, p[h].x, thin); in[i].y = mixf(in[i].y, p[h].y, thin); }
            for (i = 0; i < 24u && thin < 1.0f; i++) { pt_t e[4] = {p[(i + 21u) % 24u], p[(i + 22u) % 24u], in[(i + 1u) % 24u], in[i]}; poly(e, 4, ta_(0.22f)); }
            tline(p, 24, 1, T_ACC, 1); tline(in, 24, 0, T_ACC, 1);
        }
        for (i = 0; i < 40u; i++) {                   /* beads run round in its frame */
            float u = frac((float)i / 40.0f + (0.004f + 0.006f * a) * tc_) * 4.0f, f = u - fm_floorf(u), X, Y, d; k = (uint32_t)u & 3u; f = 2 * f - 1; X = k == 0u ? f : k == 1u ? 1 : k == 2u ? -f : -1; Y = k == 0u ? -1 : k == 1u ? f : k == 2u ? 1 : -f; { pt_t o = SW_(93.0f * X, 93.0f * Y); X = o.x; Y = o.y; } d = (i & 1u ? 0.030f : 0.018f) * r * (1.0f - w); if (i & 1u && w < 0.1f) quad(X - d, Y, X, Y - d, X + d, Y, X, Y + d, T_ACC); else disc(X, Y, d, i & 1u ? T_ACC : T_FG); }
        for (k = 0; k < 4u; k++) {                    /* the land; where the whirl has taken it, its lines wind up */
            const int8_t *q = LN_[k]; pt_t e[14 * 4]; uint32_t n = 0; for (i = 0; i + 1u < LC[k]; i++) { uint32_t s = w > 0.01f ? 4u : 1u; for (h = 0; h < s; h++) { float f = (float)h / (float)s; e[n++] = SW_(mixf(q[2u * i], q[2u * i + 2u], f), mixf(q[2u * i + 1u], q[2u * i + 3u], f)); } } e[n++] = SW_(q[2u * i], q[2u * i + 1u]); tline(e, n, k == 0u && r > 30.0f, k == 0u || k == 3u ? T_FG : k == 1u ? T_FG : ta_(0.8f), 0);
        }
        if (w < 0.98f) for (i = 0; i < 9u; i++) { float X = -72 + 18.0f * (float)i, Y = 54 + 5 * eh(i + 6000u); pt_t p0 = SW_(X, Y), p1 = SW_(X - 2, Y - 5), p2 = SW_(X + 3, Y - 4); al(p0.x, p0.y, p1.x, p1.y, ta_(0.6f)); al(p0.x, p0.y, p2.x, p2.y, ta_(0.6f)); }      /* grass */
        { pt_t o = SW_(-2, 79); if (r > 20.0f && o.y < 240.0f && w < 0.45f) t_strokes(YEAR, o.x + 2 * v, o.y - 79 * v, v); }
        if (go < 0.99f) {                             /* he rides; and then he rides out of the picture, behind its edge */
            float X = x + 185.0f * v * go, Y = y + (2.0f - 0.8f * fm_fabsf(fm_sin_turns(ph))) * v, bx = X - 4 * v, by = y + 46 * v; int m; if (go > 0.0f) t_put(TO_BOX, (int32_t)(x - 0.86f * r), (int32_t)(x + 0.86f * r), 0);
            for (m = 0; m < 2; m++) { float kx, ky, yy, xx = pol(ph + 0.5f * (float)m + 0.0f, 7.5f, &yy); uint16_t c = m ? T_FG : tg_(0.5f); if (m) { t_bike(bx, by, 3.0f * v, ph, T_FG); t_groove(bx + 27 * v, by, 15 * v, 0, 1, 0, ph, 0, ta_(0.8f)); t_groove(bx - 27 * v, by, 15 * v, 0, 1, 0, ph, 0, ta_(0.8f)); }
                t_ik(-6, 14, -4 + xx, 44 + yy, 19, 19, -1.0f, &kx, &ky); t_tube(P_(X - 6 * v, Y + 13 * v), P_(X + kx * v, Y + ky * v), 9 * v); t_tube(P_(X + kx * v, Y + ky * v), P_(X + (-4 + xx) * v, Y + (43 + yy) * v), 6.5f * v); wbone(P_(X + (-5 + xx) * v, Y + (46 + yy) * v), P_(X + (5 + xx) * v, Y + (47 + yy) * v), 4 * v, c); }
            t_strokes(RIDER, X, Y, v); if (go > 0.0f) t_put(TO_OPEN, 0, 0, 0);
        }
#undef SW_
    } else {                                          /* from afar: the mountain, two wheels */
        pt_t h[4] = {P_(x - 0.8f * r, y + 0.1f * r), P_(x + 0.1f * r, y - 0.7f * r), P_(x + 0.8f * r, y + 0.1f * r), P_(x - 0.8f * r, y + 0.1f * r)}; quad(x - 0.84f * r, y - 0.84f * r, x + 0.84f * r, y - 0.84f * r, x + 0.84f * r, y + 0.84f * r, x - 0.84f * r, y + 0.84f * r, T_BG); if (r > 3.0f) { tline(h, 3, 0, T_FG, 0); tring(x - 0.35f * r, y + 0.48f * r, 0.24f * r, 0.24f * r, 9, 0, 0, T_ACC); tring(x + 0.35f * r, y + 0.48f * r, 0.24f * r, 0.24f * r, 9, 0, 0, T_ACC); }
    }
}
static void t_hero(void)
{
    static const int8_t HAND[] = {38, 9, 8,30, 30,20, 38,30, 40,46, 38,62, 44,124, 4,124, 10,64, 4,46,  38, 9, 14,14, 24,11, 34,17, 38,28, 34,34, 26,30, 20,24, 14,24, 10,18,  38, 10, -1,3, 3,-3, 8,-2, 11,7, 22,14, 28,25, 22,31, 14,27, 5,17, 0,9,  38, 10, -2,4, -7,3, -10,9, -6,20, 2,32, 10,40, 18,36, 12,26, 3,16, 1,8,  16, 3, 3,-1, 6,0, 7,4,  16, 3, -7,6, -6,11, -3,12,  16, 3, 13,11, 11,15, 9,16,  16, 3, 27,16, 25,20, 22,21,  16, 3, 33,24, 30,27, 26,27,  16, 4, 12,44, 18,50, 27,50, 33,44,  6, 4, 8,60, 40,58, 42,68, 7,70,  16, 2, 14,61, 13,69,  16, 2, 22,60, 22,69,  16, 2, 31,59, 32,68, 127};
    pt_t o = HX_(0, 0), t = HX_(he_.hx, he_.hy), c = TW(tpx_, tpy_); float s = HS_ * mz_, z = mz_, x = mx_, y = my_, g = ttrip_a_ * fm_clampf(0.5f * (s - 1.0f), 0.0f, 1.0f);
    if (s < 0.05f) return;
    if (g > 0.01f && s < 9.0f) t_whirl(c.x, c.y, 205, 6, t_twist(), -0.02f * tc_, g);      /* what he took: it opens behind him, out of the paper */
    if (s < 30.0f) {
        { pt_t a = HX_(-79, 122), b = HX_(79, 122), d = HX_(90, 520), e = HX_(-90, 520); quad(a.x, a.y, b.x, b.y, d.x, d.y, e.x, e.y, T_BG); tl_(a.x, a.y, e.x, e.y, s > 0.7f, T_FG); tl_(b.x, b.y, d.x, d.y, s > 0.7f, T_FG); { pt_t n[8] = {HX_(-24, 50), HX_(24, 50), HX_(60, 76), HX_(80, 124), HX_(80, 130), HX_(-80, 130), HX_(-80, 124), HX_(-60, 76)}; poly(n, 8, T_BG); } }      /* his coat goes on down to the ground */
        mz_ = s; mx_ = o.x; my_ = o.y; t_guest(he_.open, he_.out, he_.wide); mz_ = z; mx_ = x; my_ = y;
    }
    if (tt_ < 300.0f) { pt_t w = HX_(he_.hx + 24, he_.hy + 112), e = HX_(mixf(he_.hx, 80, 0.5f) + 44, 300), b = HX_(66, 118); if (s < 0.9f) { t_tube(b, e, 40.0f * s); t_tube(e, w, 36.0f * s); } t_strokes(HAND, t.x, t.y, s); }      /* his arm: from the coat to the hand */
    t_paper(c.x, c.y, 7.0f * s * (1.0f - 0.15f * tw(297.8f, 298.2f)), ttrip_a_);      /* the trip: between his fingers, then on his tongue; what is printed on it is the door */
    if (g > 0.03f && s < 11.0f) t_stream(c.x, c.y, 210, t_twist(), 0.03f * tc_, 40, g);
}
static const tkey_t TK5[] = {{285, TO_AT, 0, 0, 2.60f, 0.6f}, {290.2f, TO_AT, 0, 22, 0.52f, 0.2f}, {291.2f, TO_AT, 0, 24, 0.55f, 0.4f}, {295.4f, TO_HEAD, 0, 5, 2.5f, 0.5f}, {298.2f, TO_HEAD, 0, 9, 3.3f, 0.4f}, {300.6f, TO_TRIP, 0, 0, 23.5f, 0.4f}, {302.2f, TO_TRIP, 0, 0, 28.2f, 0.3f}, {305.4f, TO_TRIP, 0, 0, 120, 1}};
/* ---- down the rings --------------------------------------------------------------------------------------------------------------- */
static void t_comes(uint32_t k, float x, float y, float s)      /* the finds: whoever looks closely */
{
    switch (k) {
    case 0: t_bike(x, y, 1.1f * s, 0.25f * tc_, T_FG); break;
    case 1: tring(x, y, 17 * s, 4.5f * s, 20, 0, s > 0.8f, T_FG); tring(x, y - 3 * s, 7 * s, 6 * s, 14, 0, 0, T_ACC); { uint32_t i; for (i = 0; i < 3u; i++) disc(x + (float)((int32_t)i - 1) * 9 * s, y + 1.5f * s, 0.9f * s + 0.4f, T_ACC); } break;      /* the ship again */
    case 2: { float z = mz_, X = mx_, Y = my_; t_look(1, x, y, x, y); t_shroom(x, y + 14 * s, 0.5f * s, 0.05f * tc_, s > 0.8f); mz_ = tz_ = z; mx_ = X; my_ = Y; } break;
    default: break;
    }
}
static float tturn_(void) { return s5((tt_ - 307.7f) / 2.3f); }      /* 0 he is a man, 1 he is the shaman */
static void t_becomes(void)
{
    float in = s5((tt_ - 305.7f) / 1.3f), out = s5((tt_ - 310.3f) / 2.2f), z = 0.92f * fm_exp2f(-5.5f * (1.0f - in) - 5.5f * out) * (1.0f + 0.03f * a_k), g = s5((tt_ - 306.8f) / 1.5f), u = tturn_(), line; uint32_t i; int m;
    if (tt_ < 305.8f || out > 0.97f) return;
    t_look(z, 0, mixf(-4, 0, out), 120, 84); line = TW(0, mixf(-125, 135, u)).y;
    if (u < 0.99f) {                                  /* the man, below the edge */
        t_put(TO_ROWS, u > 0.0f ? (int32_t)line : -999, 999, 0);
        { pt_t b[8] = {TW(-13, 40), TW(13, 40), TW(30, 58), TW(62, 76), TW(80, 140), TW(-80, 140), TW(-62, 76), TW(-30, 58)}; poly(b, 8, T_BG); }
        t_guest(0, 0, 0);
    }
    if (g > 0.02f) {                                  /* the antlers come first; then the edge runs down, and above it he is bone */
        float sz = mz_, sx = mx_, sy = my_, f = mz_; (void)f; m_new(sz, sx, sy); for (i = 0; i < 24u; i++) { mc_[i] = T_FG; ml_[i] = tg_(0.42f); }
        SEC(1); for (m = -1; m <= 1; m += 2) m_antler(m * 11.0f, -46, (float)m, 0.92f, g);
        t_put(TO_ROWS, -999, 999, 0); m_parts();
        if (u > 0.01f) {
            t_put(TO_ROWS, -999, u < 0.99f ? (int32_t)line : 999, 0);
            m_new(sz, sx, sy); SEC(2);
            for (i = 0; i < 11u; i++) mbo(0, 50 + 9.0f * (float)i, 0, 57 + 9.0f * (float)i, 5.0f, 0, 0, 0);      /* only bones: the whirl goes on between them */
            for (m = -1; m <= 1; m += 2) { mbo(0, 62, m * 48.0f, 66, 3.4f, 0, 0, 0); mbo(m * 48.0f, 66, m * 62.0f, 116, 4.4f, 0, 0, 0); mbo(m * 62.0f, 119, m * 50.0f, 166, 3.6f, 0, 0, 0); mbo(m * 3.0f, 150, m * 25.0f, 141, 5.0f, 0, 0, 0); for (i = 0; i < 5u; i++) { float Y = 74 + 12.0f * (float)i, w = i < 4u ? 26 + 4.0f * (float)i : 30.0f; MC(2.8f, 2.0f, 0, 0, B_HORN, P_(0, Y), P_(m * 0.7f * w, Y + 1), P_(m * w, Y + 9), P_(m * 0.6f * w, Y + 17)) } }
            SEC(1); for (m = -1; m <= 1; m += 2) m_antler(m * 11.0f, -46, (float)m, 0.92f, g);
            SEC(3); m_skull(0, -40, 1.72f, 0.3f + 0.7f * a_k); mcore(0, 92, 6.0f + 2.5f * a_k); m_parts(); if (z > 0.2f) t_core(an.cx, an.cy, an.cr); else disc(an.cx, an.cy, fm_maxf(1.0f, an.cr), T_ACC);
            for (m = -1; m <= 1; m += 2) { pt_t e = TW(m * 16.5f, -20); t_eye(e.x, e.y, 5.2f * z); }
        }
    }
    t_put(TO_ROWS, -999, 999, 0);
    if (u > 0.0f && u < 1.0f) { float px = 0, py = 0; for (i = 0; i <= 20u; i++) { float X = 120 + (-88.0f + 8.8f * (float)i) * z, Y = line + 1.6f * fm_sin_turns(0.17f * (float)i + 0.5f * tc_); if (i) tl_(px, py, X, Y, 1, T_ACC); px = X; py = Y; } }      /* its edge is green: it is alive */
    t_look(1, 0, 0, 120, 84);
}
static void t_deep(float x, float y, float a)         /* the spirals; a: how far they have come out of the sun */
{
    uint32_t i; float w = t_twist() * 1.2f, n = tt_ - 300.0f; if (a < 0.004f) return;
    t_whirl(x, y, 190, 8, w, -0.022f * tc_ - 0.0016f * n * n, a);
    { uint32_t k; float R = 178 * a, r = 0.017f * tc_; for (k = 0; k < 4u; k++) { int16_t *q = tpath_(41, k == 0u, k & 1u ? T_FG : T_ACC); if (q) for (i = 0; i <= 40u; i++) { float u = (float)i / 40.0f, z = R * fm_exp2f(-5.5f * (1.0f - u)), yy, xx = pol(0.25f * (float)k + r - 1.6f * w * u, z, &yy); tpt_(q, i, x + xx, y + yy); } } }      /* four more wind against them */
    t_stream(x, y, 190, w, 0.03f * tc_, 64, a);
}
static void t_fall(void)
{
    uint32_t i; t_deep(120, 84, 1.0f);
    if (tt_ > 303.5f && tt_ < 314.5f) for (i = 0; i < 3u; i++) {      /* one after another they come up out of the deep and pass us: his bicycle, the ship, a mushroom (nothing that smiles: the player found it childish) */
        float v = (tt_ - 304.6f - 2.3f * (float)i) / 3.2f, r, yy, xx; if (v <= 0.02f || v >= 1.0f) continue;
        r = 18.0f + 165.0f * v * v; xx = pol(0.13f + 0.38f * (float)i + 0.30f * v, r, &yy); t_comes(i, 120 + xx, 84 + yy, 0.35f + 2.5f * v);
    }
    t_becomes();
}
/* ---- where everything of these chapters is, and what is drawn of it: t_make and t_record ---------------------------------------------- */
static struct { uint8_t w, in; float x, y, r; } t2_;      /* the world we are in, the one that opens in it, and through what */
enum { X_FIRST, X_TERENCE, X_ELVES, X_WALL, X_FALL, X_NIGHT, X_NONE };
static void t2_make(void)
{
    pt_t at; float z;
    t2_.w = tt_ < 254.0f ? X_FIRST : tt_ < 271.0f ? X_TERENCE : tt_ < 285.0f ? X_ELVES : tt_ < 305.4f ? X_WALL : X_FALL; t2_.in = X_NONE; tbrew_ = 0.0f; if (tt_ < 266.0f || tt_ > 290.0f) t_cast();
    if (t2_.w == X_FIRST) t_first_make();
    else if (t2_.w == X_TERENCE) {
        t_terence_cam(46.0f); t_look(tq_.z, tq_.x, tq_.y, 120, 84); t_dark(0); t_terence_light();
        if (tt_ > 268.0f) { pt_t c = TW(-17.5f, -9); t2_.in = X_ELVES; t2_.x = tex_ = c.x; t2_.y = tey_ = c.y; t2_.r = 15.0f * mz_ * tw(268, 269); t_dark(1); t_lamp(120, 84, 60, 60, 0.34f + 0.30f * a_k, T_ACC); }
    } else if (t2_.w == X_ELVES) { tex_ = 120.0f; tey_ = 84.0f; t_dark(0); { float w = tw(280, 284); t_lamp(120, 84, 60, 60, (0.34f + 0.30f * a_k) * (1.0f - w), T_ACC); } }
    else if (t2_.w == X_WALL) {
        t_hero_pose(); z = t_cam(TK5, sizeof TK5 / sizeof TK5[0], &at); t_look(z, at.x, at.y, 120, 84);
        tdim_ = 1.0f - 0.68f * tw(292.8f, 294.0f);
        t_dark(0); { pt_t o = TW(0, 0); float r = 58.0f * fm_minf(mz_, 3.0f); t_lamp(o.x, o.y, 0.95f * r, 0.95f * r, (0.12f + 0.40f * a_k) * tw(285, 288), T_ACC); }
        { pt_t h = TW(ttx_, tty_); float r = fm_clampf(16.0f * HS_ * mz_, 14.0f, 110.0f); t_lamp(h.x, h.y, r, r, (0.30f + 0.25f * a_k) * tin(290, 292, 303, 305), T_ACC); }
if (tt_ > 303.4f) { t_lamp(120, 84, 40, 40, 0.5f * tw(303.4f, 305.2f), T_ACC); }
    } else {
        t_look(1, 0, 0, 120, 84);
        t_dark(0); t_lamp(120, 84, 40, 40, 0.5f, T_ACC);
        if (tt_ > 312.0f) {                           /* at its end is the night over the jungle, and he is a light in it */
            float u = (tt_ - 312.0f) / 7.0f, t = tt_; t2_.in = X_NIGHT; t2_.x = 120; t2_.y = 84; t2_.r = 200.0f * u * u * u;
            tt_ -= 200.0f; tj_ = 1.0f; tbrew_ = 0.0f; t_things(); t_cam(TK2, sizeof TK2 / sizeof TK2[0], &at); t_look(1, 60, -330, 120, 84); t_jungle_light(1); { float a = 0.75f * tw(112, 116) * (1.0f - tw(119, 121)); t_lamp(120, 84, 26, 26, a * (0.7f + 0.33f * a_k), T_ACC); } tt_ = t;
        }
    }
}
static void t2_world(uint32_t w, uint32_t which)
{
    lg_ = tl2_[which].c;
    if (w == X_FIRST) t_first(); else if (w == X_TERENCE) t_terence(); else if (w == X_ELVES) t_elves(); else if (w == X_FALL) t_fall();
    else if (w == X_NIGHT) { float t = tt_; tt_ -= 200.0f; t_look(1, 60, -330, 120, 84); t_jungle(which); tt_ = t; t_look(1, 0, 0, 120, 84); }
    else { if (mz_ < 24.0f) t_wall(); if (mz_ < 9.0f) t_crowd(); if (tt_ > 287.5f) t_hero(); }
}
static void t2_record(void)
{
    int whole = t2_.in != X_NONE && t2_.r > 172.0f; float z = mz_, x = mx_, y = my_;
    if (!whole) { t_put(TO_LIGHT, 0, 0, 0); t2_world(t2_.w, 0); }
    if (t2_.in != X_NONE && t2_.r > 0.8f) {
        if (!whole && t2_.in == X_ELVES) t_whirl(t2_.x, t2_.y, 178, 6, t_twist(), -0.016f * tc_, 0.9f * tw(268.4f, 270.4f));      /* its arms reach out of the glass and over his face */
        if (!whole) { t_put(TO_WINDOW, (int32_t)(t2_.x * 8.0f), (int32_t)(t2_.y * 8.0f), (int32_t)(t2_.r * 8.0f)); disc(t2_.x, t2_.y, t2_.r, T_BG); }
        t_put(TO_LIGHT, 1, 0, 0); t2_world(t2_.in, 1);
        if (!whole) { t_put(TO_OPEN, 0, 0, 0); if (t2_.in != X_ELVES) tring(t2_.x, t2_.y, t2_.r, t2_.r, 40, 0, 1, T_ACC); if (t2_.in != X_ELVES) tring(t2_.x, t2_.y, t2_.r + 2, t2_.r + 2, 40, 0, 0, ta_(0.6f)); }
    }
    mz_ = tz_ = z; mx_ = x; my_ = y;
    if (tt_ > 311.0f && tt_ < 319.0f) { float a = tw(311, 316); disc(120, 84, (2.8f + 0.9f * a_k) * a, T_ACC); disc(120, 83.4f, 1.0f * a, T_FG); }
}
