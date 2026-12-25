/* SPDX-License-Identifier: MPL-2.0 */
/* THE DANCER, KMEN's one being (1.12, after the player's moodboard: moodboard/bytost/): the stag's skeleton out of the tale, conjured by what plays.
 *   kick stamps (without it no foot leaves the ground), clap claps before the chest, hat turns the head, bass sways hips and trunk, the lead waves the arms by its
 *   pitch, the voice (drone, radio) opens the jaw, stab spreads the fingers, perc rattles the bones on its shoulders; each lays a pattern behind it.
 *   LOW PASS: the body goes dark, eyes and heart shine. HIGH PASS: only its outline. STUTTER: a wave through the body. ECHO: outlines of poses gone by.
 *   REVERB: its outline spreads. DRIVE: thorns. TAPE: it sinks to the floor. FLANGER: two ghosts beside it. CRUSH: large pixels.
 *   While a drop winds up the bones come loose and lay themselves into a figure with the wheel of days round it, another set for each drop; as it lands they fly,
 *   strike the floor and come together again, and two shadows dance with it.
 * All of it once a picture into the list (viz.h); the strips only draw that. Pixels of the moodboard: the floor at 226, its middle 120, 236 high */
#define P_ pt_
#define DFL 226.0f
#define DAIR 9.0f                                      /* so much air under its feet; over its antlers as much, even when it leaps (the player: it must not be pressed to the edges) */
#define DROOM(H) (((H) - 2.0f * DAIR) / 244.0f)
#define ONCE_ __attribute__((noinline))                  /* said once: copied into every place it is used it took 20 KB */
ONCE_ static float dsn(float a) { return fm_sin_turns(a * 0.1591549f); }
ONCE_ static float dcs(float a) { return fm_sin_turns(a * 0.1591549f + 0.25f); }
static float dfr(float a) { return a - fm_floorf(a); }
static float dlim(float v, float a, float b) { return fm_clampf(v, a, b); }
enum { DP_ST, DP_SK, DP_PEL, DP_R, DP_V = DP_R + 12, DP_TH = DP_V + 4, DP_SH = DP_TH + 2, DP_UA = DP_SH + 2, DP_FA = DP_UA + 2, DP_HA = DP_FA + 2, DP_FT = DP_HA + 2, NDP = DP_FT + 2 };      /* right and left after one another */
typedef struct { float x, y, r, s, l; } dpart_t;        /* a bone: where, turned, how large; half its length */
static dpart_t dp_[NDP];                               /* as it is drawn now */
static struct { float x, y, r, vx, vy, vr; } df_[NDP];  /* .. and as it flies */
static struct { float x, v; } dsp_[12];                /* springs */
enum { Q_HX, Q_HY, Q_TX, Q_TY, Q_TR, Q_SX, Q_SR, Q_JAW, Q_AR, Q_AL, Q_CR, Q_CL };
static struct {
    float on[NT], since[NT], e, b, dt, k, k2, cl, lead, jaw, lo, hi, z, fy, yq, wob, wph, tone, u, luft;      /* z: how large; fy: where the floor is; u: beats since the phase began */
    float lp, hp, stut, echo, rev, crush, drive, tape, flan, trip; uint8_t seen[NT], ph, set, land, side, fresh; uint32_t was;
} dn_;
#define DSTR 26u
static struct { float x, y, px, py; } dh_[DSTR][4];     /* hair and shreds: points with weight */
static int16_t dhist_[6][NDP][3]; static uint32_t dhw_; static float dht_;      /* poses gone by, eighths of a dot */
static uint8_t dtale_;                                 /* drawn into the tale's own picture: no light, no patterns of its own */
/* ---- drawing ------------------------------------------------------------------------------------------------------------- */
static struct { float x, y, c, s; } dq_;
static float dox_;                                     /* a copy stands so far beside it */
ONCE_ static pt_t DS(float x, float y)                       /* the world on the screen */
{
    float Y = dn_.fy + (y - DFL) * dn_.z * dn_.yq, X = 120.0f + dox_ + (x - 120.0f) * dn_.z * (1.0f + 0.3f * (1.0f - dn_.yq));
    if (dn_.wob > 0.05f) X += dn_.wob * dn_.z * (fm_sin_turns(0.035f * y - dn_.wph) + 0.5f * fm_sin_turns(0.083f * y + 1.7f * dn_.wph));
    return P_(X, Y);
}
ONCE_ static void dat(const dpart_t *p) { dq_.x = p->x; dq_.y = p->y; dq_.c = dcs(p->r) * p->s; dq_.s = dsn(p->r) * p->s; }
ONCE_ static pt_t DL(float x, float y) { return DS(dq_.x + x * dq_.c - y * dq_.s, dq_.y + x * dq_.s + y * dq_.c); }
ONCE_ static uint16_t dcol(uint32_t i) { static const float A[4] = {0.0f, 1.0f, 0.82f, 0.50f}; return i == 4u ? T_ACC : blend(T_BG, T_FG, A[i] * dn_.tone); }      /* 0 night 1 white 2 light 3 middle 4 green */
/* a drawing as a row of numbers: what, colour, how many, the points; what: 0 a plate, 1 a line, 2 a thick line, + 4: and its mirror; 9 the end. y + jaw where bit 3 is set */
ONCE_ static void dfig(const int8_t *f, float s, float jaw)
{
    pt_t p[16]; int m, op; uint32_t i, n;
    for (; (op = f[0]) != 99; f += 3 + 2 * f[2]) {
        n = (uint32_t)f[2];
        for (m = 1; m >= (op & 4 ? -1 : 1); m -= 2) {
            for (i = 0; i < n; i++) p[i] = DL((float)(f[3 + 2 * i] * m) * s, ((float)f[4 + 2 * i] + (op & 8 ? jaw : 0.0f)) * s);
            if (op & 3) tline(p, n, (op & 3) == 2, dcol((uint32_t)f[1]), 0); else poly(p, n, dcol((uint32_t)f[1]));
        }
    }
}
ONCE_ static void dbar(float x0, float y0, float x1, float y1, float w, uint16_t c) { pt_t a = DL(x0, y0), b = DL(x1, y1); bar_(a.x, a.y, b.x, b.y, fm_maxf(1.0f, w * dn_.z), c); }
ONCE_ static void dthorn(float x0, float y0, float x1, float y1, float w, uint16_t c)      /* a point at its end */
{
    float dx = x1 - x0, dy = y1 - y0, l = fm_sqrtf(dx * dx + dy * dy) + 0.01f; pt_t q[3]; w = 0.5f * fm_maxf(w, 1.3f / dn_.z) / l;
    q[0] = DL(x0 - dy * w, y0 + dx * w); q[1] = DL(x1, y1); q[2] = DL(x0 + dy * w, y0 - dx * w); poly(q, 3, c);
}
static const int8_t DANT[5][2] = {{7, -24}, {19, -29}, {31, -38}, {38, -50}, {40, -63}}, DTIN[7][3] = {{1, 15, -43}, {1, 24, -48}, {2, 27, -58}, {2, 45, -41}, {3, 32, -64}, {3, 49, -56}, {0, 12, -36}};
static void dantlers(uint16_t c, float g)              /* g: so much wider */
{
    int m; uint32_t i;
    for (m = -1; m <= 1; m += 2) {
        for (i = 0; i < 4u; i++) dbar(m * DANT[i][0], DANT[i][1], m * DANT[i + 1u][0], DANT[i + 1u][1], 5.4f - 0.9f * (float)i + g, c);
        for (i = 0; i < 7u; i++) { const int8_t *a = DANT[DTIN[i][0]]; if (g > 0.0f) dbar(m * a[0], a[1], m * DTIN[i][1], DTIN[i][2], 1.0f + g, c); else dthorn(m * a[0], a[1], m * DTIN[i][1], DTIN[i][2], 3.4f, c); }
    }
}
static void dskull(void)
{
    static const int8_t A[] = {
        /* jaw */ 12, 1, 7, 0, 25, 5, 21, 9, 9, 11, 10, 9, 24, 5, 31, 0, 32,
        /* skull */ 4, 1, 12, 0, -28, 8, -28, 14, -23, 17, -14, 18, -9, 14, -4, 15, 1, 11, 7, 9, 19, 6, 25, 0, 26, 0, -28,
        /* sockets, nose */ 4, 0, 5, 4, -10, 13, -16, 14, -9, 8, -3, 5, -5, 4, 0, 4, 1, 4, 4, 7, 4, 17, 1, 20, 99},
      B[] = {/* cheek, teeth, cracks */ 5, 0, 2, 7, 3, 7, 17, 5, 0, 2, 1, 21, 1, 27, 5, 0, 2, 4, 21, 4, 26, 13, 0, 2, 2, 23, 2, 28, 5, 3, 3, 15, 1, 11, 7, 10, 14, 5, 3, 2, 5, -27, 6, -20, 1, 3, 3, 0, -28, 1, -22, 0, -18, 99};
    const float jaw = dn_.jaw, e = dn_.ph == 2u ? 0.0f : msm((dn_.e - 0.30f) / 0.35f); int m; pt_t p; uint16_t in = dcol(2);
    dantlers(in, 0.0f);
    dfig(A, 1.0f, jaw); if (dn_.z * dq_.c * dq_.c + dn_.z * dq_.s * dq_.s > 0.3f) dfig(B, 1.0f, jaw);
    { float g = fm_maxf(e, dn_.lp), o = 1.0f + 4.0f * e * (0.5f + 0.5f * dn_.k); pt_t q[4]; g = fm_maxf(g, dn_.hp);
      q[0] = DL(0, -22 - o); q[1] = DL(4.5f, -19); q[2] = DL(0, -16 + o); q[3] = DL(-4.5f, -19); poly(q, 4, T_BG);      /* the third eye, a cut that opens */
      if (e > 0.1f || dn_.lp + dn_.hp > 0.1f) { q[0] = DL(0, -21 - 0.6f * o); q[1] = DL(2.6f, -19); q[2] = DL(0, -17 + 0.6f * o); q[3] = DL(-2.6f, -19); poly(q, 4, T_ACC); }
      if (g > 0.05f) for (m = -1; m <= 1; m += 2) { float w = g * (1.0f + 0.5f * fm_maxf(dn_.lp, dn_.hp)); q[0] = DL(m * (9.5f - 3.5f * w), -8.4f); q[1] = DL(m * (9.5f + 2.5f * w), -8.4f - 4.0f * w); q[2] = DL(m * (9.5f + 2.5f * w), -8.4f - 0.5f * w); q[3] = DL(m * (9.5f - 1.5f * w), -8.4f + 3.0f * w); poly(q, 4, T_ACC); } }
    if (dn_.z > 0.42f) for (m = -1; m <= 1; m += 2) { float sw = 40.0f * (dsp_[Q_SX].x - dp_[DP_SK].x) * 0.02f - dsp_[Q_SR].v * 1.2f; uint32_t i; for (i = 3; i < 6u; i += 2u) { float x = m * (DTIN[i][1] - 1), y = DTIN[i][2] + 8; p = DL(m * DTIN[i][1], DTIN[i][2]); { pt_t a = DL(x + dlim(sw, -5, 5), y + 3); al(p.x, p.y, a.x, a.y, dcol(3)); disc(a.x, a.y, 1.5f * dn_.z + 0.4f, in); } } }      /* small bones hang from its antlers */
}
/* a long bone of fibres, wound a little; two knuckles at each end */
static void dbone(float l, float w, uint32_t n)
{
    uint32_t i, j; pt_t p[5]; int m; float zz = dn_.z * fm_sqrtf(dq_.c * dq_.c + dq_.s * dq_.s);
    if (zz * l < 5.0f) { dbar(-l, 0, l, 0, w * 0.9f, dcol(1)); for (m = -1; m <= 1; m += 2) { pt_t a = DL(m * l, 0); disc(a.x, a.y, 0.62f * w * zz + 0.4f, dcol(1)); } return; }
    if ((zz < 0.55f || dtale_) && n > 3u) n = 3;
    for (j = 0; j < n; j++) { for (i = 0; i < 5u; i++) { float q = 0.5f * (float)i - 1.0f; p[i] = DL(q * l, fm_sin_turns((float)j / (float)n + 0.023f * q * l) * w * (0.62f + 0.36f * q * q)); } tline(p, 5, 0, dcol(j % 3u == 2u ? 3u : 1u), 0); }
    for (m = -1; m <= 1; m += 2) { pt_t a = DL(m * l, -w * 0.42f), b = DL(m * l, w * 0.42f); disc(a.x, a.y, 0.5f * w * zz + 0.3f, dcol(1)); disc(b.x, b.y, 0.5f * w * zz + 0.3f, dcol(1)); if (zz > 0.6f) { a = DL(m * l, 0); disc(a.x, a.y, 1.0f, T_BG); } }
}
static float dwake_;                                   /* the intro: he comes with his arms thrown up, and lowers them */
static float dopen_;                                   /* how far its fingers are spread */
static void dhand(uint16_t c, float g)
{
    uint32_t i; const float o = dopen_;
    for (i = 0; i < 4u; i++) { float e = (float)i - 1.5f, a = e * 3.2f, s = e * (5.0f + 5.0f * o), x1 = a + s * 0.75f, x2 = a + s * 1.15f, y2 = -18.0f + fm_fabsf(e); dbar(a, -1, x1, -10, 2.3f + g, c); dbar(x1, -10, x2, y2, 2.1f + g, c); if (g > 0.0f) dbar(x2, y2, a + s * 0.7f, y2 - 9.0f, 1.0f + g, c); else dthorn(x2, y2, a + s * 0.7f, y2 - 10.0f, 2.5f, c); if (g == 0.0f && dn_.z > 0.5f) { pt_t p = DL(x1, -10); disc(p.x, p.y, 1.7f * dn_.z * 0.9f, c); } }
    dbar(-5, 0, -14, -6, 2.4f + g, c); dbar(-14, -6, -14, -15, 1.6f + g, c); dbar(0, -5, 0, 4, 10.0f + g, c);
}
static void drib(uint32_t i, uint16_t c1, uint16_t c2)
{
    static const uint8_t W[6] = {21, 27, 30, 29, 25, 19}; static const float C[7][2] = {{0.10f, 0.0f}, {0.55f, -3.2f}, {0.92f, -1.4f}, {1.02f, 2.6f}, {0.95f, 6.8f}, {0.80f, 9.4f}, {0.60f, 9.6f}};
    float m = i & 1u ? -1.0f : 1.0f, w = 0.84f * (float)W[i >> 1] * (1.0f + 0.30f * dn_.k + 0.012f * dn_.jaw); uint32_t j, k, n = dn_.z * dn_.z * (dq_.c * dq_.c + dq_.s * dq_.s) > 0.25f && !dtale_ ? 3u : 2u; pt_t p[7];
    for (k = 0; k < n; k++) { for (j = 0; j < 7u; j++) p[j] = DL(m * (C[j][0] * w - 12.0f), C[j][1] - 4.0f * dn_.k * (j > 0u && j < 4u) + ((float)k - 1.0f) * 1.3f); tline(p, 7, 0, k == 2u ? c2 : c1, 0); }
}
static void dstern(void)
{
    static const int8_t A[] = {6, 1, 4, 2, -22, 12, -27, 20, -25, 28, -29, 4, 3, 3, 18, -24, 28, -25, 25, -14, 99}; uint32_t i; int m;
    dfig(A, 1.0f, 0);
    for (i = 0; i < 7u; i++) dbar(-2.6f, -25.0f + 8.4f * (float)i, 2.6f, -25.0f + 8.4f * (float)i, 5.0f, dcol(1));
    if (dn_.ph == 2u || dn_.z < 0.4f || dtale_) return;
    for (m = -1; m <= 1; m += 2) for (i = 0; i < 6u; i++) { float g = 0.25f + 0.26f * (float)i + 0.12f * dn_.k2 * (i & 1u ? 1.0f : -1.0f) + 0.10f * vz.lv[T_PERC] * (i & 1u ? -1.0f : 1.0f), l = (20.0f + 7.0f * eh(i + 3u)) * (0.8f + 0.35f * dn_.e), x = m * (16.0f + 2.4f * (float)i); dthorn(x, -26, x + m * dsn(g) * l, -26.0f - dcs(g) * l * 0.75f, 2.6f, dcol(i % 3u ? 3u : 2u)); }      /* thorns on its shoulders */
    for (i = 0; i < 7u; i++) { float x = 5.4f * ((float)i - 3.0f), y = -21.0f + 0.55f * (16.0f - 0.06f * x * x); dthorn(x, y, x, y + 8.0f, 3.0f, dcol(i == 3u ? 4u : 2u)); }      /* its necklace */
    for (m = -1; m <= 1; m += 2) for (i = 0; i < 3u; i++) {      /* mushrooms */
        static const float AT[3][4] = {{21, -27, 15, 0.95f}, {30, -24, 10, 0.70f}, {37, -19, 6, 0.55f}}; float z = 0.55f + 0.6f * dn_.e + 0.12f * dn_.k2 + 0.15f * vz.lv[T_STAB] * dn_.on[T_STAB], a = m * AT[i][0], b = AT[i][1], h = AT[i][2] * z, s = AT[i][3] * z * 1.15f; pt_t q[7];
        dbar(a, b, a + m, b - h, 2.0f, dcol(2)); q[0] = DL(a, b - h - 9 * s); q[1] = DL(a + 5 * s, b - h - 5 * s); q[2] = DL(a + 8 * s, b - h + 2 * s); q[3] = DL(a, b - h); q[4] = DL(a - 8 * s, b - h + 2 * s); q[5] = DL(a - 5 * s, b - h - 5 * s); poly(q, 6, dcol(2));
    }
}
static void dpelvis(void)
{
    static const int8_t A[] = {0, 1, 13, -25, -11, -14, -9, -6, -4, 6, -4, 14, -9, 25, -11, 24, 0, 13, 9, 6, 8, 0, 15, -6, 8, -13, 9, -24, 0, 4, 3, 4, 10, -5, 20, -7, 18, -1, 11, 1, 4, 0, 4, 5, 2, 10, 1, 9, 6, 6, 6, 1, 0, 2, 0, -3, 0, 11, 99};
    dfig(A, 1.0f, 0);
}
static void dfoot(float m)
{
    static const int8_t A[] = {-3, -4, 4, -4, 8, 1, -5, 4, -5, 0}; pt_t p[5]; uint32_t i;
    for (i = 0; i < 5u; i++) p[i] = DL(m * A[2u * i], A[2u * i + 1u]); poly(p, 5, dcol(1));
    for (i = 0; i < 3u; i++) dthorn(m * (4 + (float)i), (float)i - 1, m * (18 - 3 * (float)i), 4, 2.8f, dcol(1));
}
static void dpart(uint32_t i, const dpart_t *p)
{
    float m = i & 1u ? 1.0f : -1.0f; dat(p);
    if (i == DP_SK) dskull(); else if (i == DP_ST) dstern(); else if (i == DP_PEL) dpelvis();
    else if (i < DP_V) drib(i - DP_R, dcol(1), dcol(2));
    else if (i < DP_TH) { dbar(0, -3.5f, 0, 3.5f, 5.5f, dcol(1)); dthorn(1, -1, 8, -3.5f, 2.4f, dcol(2)); dthorn(-1, -1, -8, -3.5f, 2.4f, dcol(2)); }
    else if (i >= DP_FT) dfoot((i - DP_FT) & 1u ? 1.0f : -1.0f);
    else if (i >= DP_HA) dhand(dcol(1), 0.0f);
    else { static const float W[4] = {5.4f, 4.6f, 4.6f, 4.0f}; uint32_t k = (i - DP_TH) >> 1; (void)m; dbone(p->l, W[k], k & 1u ? 5u : 4u); }
}
/* ---- the whole of it as one plate: its outline, its shadow, the night round it. g: so much wider all round, in the moodboard's pixels ------- */
static void dsil(const dpart_t *q, float g, uint16_t c, int fine)
{
    uint32_t i; float G = 2.0f * g; pt_t p[12]; dpart_t z;
#define BALL(X, Y, R) { pt_t o_ = DL(X, Y); disc(o_.x, o_.y, ((R) + g) * dn_.z, c); }
    for (i = DP_TH; i < DP_HA; i++) { static const float W[4] = {11.0f, 10.0f, 10.0f, 8.5f}; float w = W[(i - DP_TH) >> 1]; dat(&q[i]); dbar(-q[i].l, 0, q[i].l, 0, w + G, c); BALL(-q[i].l, 0, w * 0.5f) if (g > 0.5f || !fine) BALL(q[i].l, 0, w * 0.5f) }
    for (i = DP_FT; i < NDP; i++) { float m = i & 1u ? -1.0f : 1.0f; m = i == DP_FT ? -1.0f : 1.0f; dat(&q[i]); dbar(-m * (5 + g), 0, m * (15 + g), 1, 8.0f + G, c); }
    z = q[DP_PEL]; dat(&z); dbar(-25 - g, -1, 25 + g, -1, 17.0f + G, c); dbar(0, 0, 0, 15 + g, 14 + G, c);
    { pt_t a, b; dat(&q[DP_ST]); a = DL(0, -20); dat(&q[DP_PEL]); b = DL(0, 0); bar_(a.x, a.y, b.x, b.y, (12.0f + G) * dn_.z, c); }
    dat(&q[DP_ST]); { static const int8_t T[10][2] = {{-20, -28}, {20, -28}, {27, -14}, {29, 4}, {24, 22}, {14, 32}, {-14, 32}, {-24, 22}, {-29, 4}, {-27, -14}}; for (i = 0; i < 10u; i++) p[i] = DL(T[i][0] * (1.0f + g * 0.036f), 2.0f + (T[i][1] - 2) * (1.0f + g * 0.034f)); poly(p, 10, c); }
    { pt_t a, b; dat(&q[DP_ST]); a = DL(0, -22); dat(&q[DP_SK]); b = DL(0, 10); bar_(a.x, a.y, b.x, b.y, (15.0f + G) * dn_.z, c); }
    { static const int8_t S[8][2] = {{-8, -28}, {8, -28}, {18, -14}, {15, 2}, {8, 31}, {-8, 31}, {-15, 2}, {-18, -14}}; float jw = dn_.jaw; for (i = 0; i < 8u; i++) p[i] = DL(S[i][0] * (1.0f + g * 0.066f), 2.0f + (S[i][1] - 2 + (S[i][1] > 20 ? jw : 0.0f)) * (1.0f + g * 0.036f)); poly(p, 8, c); }
    dantlers(c, G + 0.6f);
    for (i = DP_HA; i < DP_FT; i++) { dat(&q[i]); if (fine) dhand(c, G + 0.6f); else { BALL(0, -9, 10.0f) } }
#undef BALL
}
/* ---- how it moves --------------------------------------------------------------------------------------------------------------- */
#define datan an_atan
ONCE_ static float dturn(float a, float b, float q) { float d = (b - a) * 0.1591549f; d -= fm_floorf(d + 0.5f); return a + d * 6.2831853f * q; }      /* from a towards b the short way */
ONCE_ static float dspring(uint32_t i, float to, float w, float z)
{
    uint32_t n; float h = dn_.dt * 0.25f; if (dn_.fresh) { dsp_[i].x = to; dsp_[i].v = 0.0f; }
    for (n = 0; n < 4u; n++) { dsp_[i].v += (w * w * (to - dsp_[i].x) - 2.0f * z * w * dsp_[i].v) * h; dsp_[i].x += dsp_[i].v * h; }
    return dsp_[i].x;
}
ONCE_ static float dstamp(float q, float d) { float f = dfr(q); return msm(f / 0.17f) * fm_expf(-d * fm_maxf(0.0f, f - 0.17f)) * (1.0f - msm((f - 0.8f) / 0.2f)) * dn_.on[T_KICK]; }
static uint32_t dbtw(float *f) { float s = playing ? fx_ph : 0.0f; *f = dfr(s); return (uint32_t)s; }
static float dsoon(uint32_t t)                         /* sixteenths until this track is struck next, 9: not soon */
{
    const trk_t *k = &cur.t[t]; uint32_t i, l = k->len ? k->len : 1u; float f; (void)dbtw(&f);
    if (!playing || !k->on) return 9.0f;
    for (i = 0; i < 5u; i++) if (k->vel[(tpos[t] + i) % l]) return (float)i + 1.0f - f;      /* (tpos: the step that comes) */
    return 9.0f;
}
static void dlisten(void)
{
    uint32_t t, now = plat_ms(), f = fx_now(); float d = (float)(now - dn_.was) * 0.001f, beat = bpm_now / 60.0f, n = 0.0f, a; const uint8_t *x = pj.fx;
    dn_.fresh = d > 0.6f || dn_.was == 0u; dn_.was = now; dn_.dt = d = dn_.fresh ? 0.0f : fm_minf(d, 0.05f); if (!set.motion) dn_.dt = 0.0f;
    dn_.b += d * beat * (set.motion ? 1.0f : 0.0f);
    if (playing) { a = dfr(fx_ph * 0.25f - dn_.b + 0.5f) - 0.5f; dn_.b += a * (dn_.fresh ? 1.0f : fm_minf(1.0f, 9.0f * d)); }
    if (dn_.b > 4096.0f) dn_.b -= 4096.0f;
    for (t = 0; t < NT; t++) {
        int on; dn_.since[t] = fm_minf(99.0f, dn_.since[t] + d * beat * 4.0f);
        if (hits[t] != dn_.seen[t]) { dn_.seen[t] = hits[t]; dn_.since[t] = 0.0f; }
        on = playing && dn_.since[t] < (t == T_KICK ? 7.0f : t == T_DRONE ? 34.0f : 18.0f) && (cur.t[t].on || dn_.since[t] < 2.0f);
        a = d * beat * 0.5f; if (dn_.fresh) a = 1.0f; dn_.on[t] = dlim(dn_.on[t] + (on ? a : -a), 0.0f, 1.0f); n += dn_.on[t];
    }
    dn_.e += (fm_minf(1.0f, 0.16f * n) - dn_.e) * fm_minf(1.0f, 3.0f * d);
#define GO_(V, TO) { float to_ = (TO); dn_.V += (to_ - dn_.V) * fm_minf(1.0f, 7.0f * d); if (dn_.V < 0.004f) dn_.V = 0.0f; }
    GO_(lp, f >> FX_LOW & 1u ? 1.0f : dlim((46.0f - (float)x[FP_FILTER]) / 38.0f, 0, 1)) GO_(hp, f >> FX_HIGH & 1u ? 1.0f : dlim(((float)x[FP_FILTER] - 54.0f) / 38.0f, 0, 1))
    GO_(stut, f & (FX_STUTS | 1u << FX_GT8 | 1u << FX_GT16 | 1u << FX_GT32) || gs.on == GS_COIL ? 1.0f : 0.0f) GO_(echo, f >> FX_ECHO & 1u ? 1.0f : dlim(((float)x[FP_ECHO] - 56.0f) / 40.0f, 0, 1)) GO_(rev, gs.on == GS_SINK ? 1.0f : dlim(((float)x[FP_REVERB] - 56.0f) / 40.0f, 0, 1))
    GO_(crush, f & (1u << FX_CRUSH | 1u << FX_BITS | 1u << FX_DECI) ? 0.8f : (float)x[FP_CRUSH] * 0.01f) GO_(drive, (float)x[FP_DRIVE] * 0.01f) GO_(tape, f & (1u << FX_TAPE | 1u << FX_TAPE2) || gs.on == GS_DIVE ? 1.0f : 0.0f) GO_(flan, f & (1u << FX_FLANG | 1u << FX_PHSL | 1u << FX_PH32 | 1u << FX_COMB) ? 1.0f : dlim((float)x[FP_PHASER] * 0.012f, 0, 1)) GO_(trip, (float)pj.trip * 0.01f)
#undef GO_
}
ONCE_ static void dlimb(uint32_t i, float ax, float ay, float bx, float by) { float dx = bx - ax, dy = by - ay; dp_[i].x = 0.5f * (ax + bx); dp_[i].y = 0.5f * (ay + by); dp_[i].r = datan(dy, dx); dp_[i].l = 0.5f * fm_sqrtf(dx * dx + dy * dy); dp_[i].s = 1.0f; }
ONCE_ static void dput(uint32_t i, float x, float y, float r, float s) { dp_[i].x = x; dp_[i].y = y; dp_[i].r = r; dp_[i].s = s; dp_[i].l = 1.0f; }
static void dpose(void)                                /* where every bone is, dancing */
{
    float b = dn_.b, bb = b + 0.13f, f = dfr(bb), A = 0.45f + 0.55f * dn_.e, kk = dn_.on[T_KICK], sl = -dcs(0.5f * bb * 6.2831853f), ant, k3, ba, sw, br, hx_, hy_, tx_, ty_, tr_, sx, sy, sr, sg = ((int32_t)fm_floorf(bb)) & 1 ? 1.0f : -1.0f, on3 = dn_.on[T_BASS], c = 0.0f, up, cq = dcs(tr_ = 0.0f);
    int32_t i, m; (void)cq; (void)k3;
    ant = f > 0.48f && f < 0.97f ? fm_sin_turns((f - 0.48f) / 0.98f) : 0.0f; ant *= ant * kk;
    dn_.k = dstamp(bb - 0.09f, 3.6f); dn_.k2 = dstamp(bb - 0.18f, 3.2f); up = dstamp(bb, 4.2f);
    ba = on3 * fm_expf(-0.35f * dn_.since[T_BASS]);
    dn_.cl = dn_.on[T_CLAP] * fm_expf(-0.75f * dn_.since[T_CLAP]);
    c = dsoon(T_CLAP); c = dn_.on[T_CLAP] * fm_maxf(msm((2.0f - c) / 1.9f), 1.0f - msm((dn_.since[T_CLAP] - 0.3f) / 2.6f));      /* the hands meet before it is heard */
    { float v = (float)trip_n[T_ACID]; if (dn_.on[T_ACID] < 0.05f && dn_.on[T_STAB] > 0.3f) v = (float)trip_n[T_STAB]; if (dn_.fresh || dn_.hi < dn_.lo) { dn_.lo = v - 4.0f; dn_.hi = v + 4.0f; } dn_.lo += (fm_minf(v, dn_.hi - 5.0f) - dn_.lo) * (v < dn_.lo ? 1.0f : 0.25f * dn_.dt); dn_.hi += (fm_maxf(v, dn_.lo + 5.0f) - dn_.hi) * (v > dn_.hi ? 1.0f : 0.25f * dn_.dt); v = 0.2f + 0.8f * (v - dn_.lo) / (dn_.hi - dn_.lo); dn_.lead += (v - dn_.lead) * fm_minf(1.0f, 9.0f * dn_.dt); }
    sw = on3 * dsn(b * 1.570796f) * (20.0f * A + 5.0f * ba); br = 2.0f * dsn(b * 0.9f) * (1.0f - kk);
    { float w = dn_.ph == 0u && (drop_st != DR_OFF || gs.on) ? 1.0f : 0.0f; dn_.luft += (w - dn_.luft) * fm_minf(1.0f, 5.0f * dn_.dt); br += 6.0f * dn_.luft; }
    hx_ = dspring(Q_HX, 120.0f + sw + 4.0f * sl * A * kk, 20, 0.6f); hy_ = fm_minf(200.0f, dspring(Q_HY, 166.0f + (29.0f * up - 13.0f * ant) * A + 7.0f * c + 0.4f * br, 30, 0.42f));
    tx_ = dspring(Q_TX, 120.0f + on3 * dsn((b - 0.1f) * 1.570796f) * 6.0f * A - 5.0f * sl * A * kk, 15, 0.42f); ty_ = hy_ - 73.0f + dspring(Q_TY, 4.0f * up + br, 22, 0.35f);
    tr_ = dspring(Q_TR, -on3 * dsn(b * 1.570796f) * 0.2f * A + 0.07f * sl * kk * A, 13, 0.38f);
    sx = dspring(Q_SX, tx_ + 34.0f * dsn(tr_) + 4.0f * on3 * dsn((b - 0.3f) * 1.570796f), 12, 0.8f); sy = ty_ - 33.0f - 0.22f * (ty_ - 93.0f);      /* the head stays calm */
    { static const float L[8] = {-0.2f, 0.14f, -0.08f, 0.22f, -0.18f, 0.1f, 0.18f, -0.12f}; sr = dspring(Q_SR, 0.45f * L[hits[T_HAT] & 7u] * dn_.on[T_HAT] + 0.1f * dsn(bb * 3.14159f) * kk * A + 0.4f * tr_ + 0.14f * fm_maxf(0.0f, 1.0f - 4.0f * dn_.e), 10, 0.8f); }
    dn_.jaw = dspring(Q_JAW, 2.5f + 2.5f * dn_.k + 11.0f * fm_maxf(vox_on() ? 0.5f + 0.5f * fm_sin_turns(1.7f * b) : 0.0f, dn_.on[T_DRONE] * fm_expf(-0.12f * dn_.since[T_DRONE])) + 3.0f * dn_.luft, 16, 0.85f);
#define TP(X, Y) P_(tx_ + (X) * ct - (Y) * st, ty_ + (X) * st + (Y) * ct)
    { float ct = dcs(tr_), st = dsn(tr_); pt_t p;
      for (m = -1; m <= 1; m += 2) {                   /* legs: the foot is put, the knee follows */
        uint32_t s = m > 0; int lift = (float)m == sg; float l = kk * (lift ? 34.0f * A * dsn(3.14159f * msm((f - 0.12f) / 0.88f)) : 0.0f), fx_ = 120.0f + (float)m * (23.0f + 10.0f * A * kk + 6.0f * dn_.luft) + (lift ? 0.25f * (float)m * l : 0.0f), fy = DFL - 4.0f - l, px = hx_ + 12.0f * (float)m, py = hy_ + 3.0f, dx = fx_ - px, dy = fy - py, n = fm_sqrtf(dx * dx + dy * dy) + 0.01f, d = fm_minf(67.5f, n), h = fm_sqrtf(34.0f * 34.0f - 0.25f * d * d), kx, ky;
        kx = px + 0.5f * dx + dy / n * h * (float)m; ky = py + 0.5f * dy - dx / n * h * (float)m;
        dlimb(DP_TH + s, px, py, kx, ky); dlimb(DP_SH + s, kx, ky, fx_, fy); dput(DP_FT + s, fx_, fy, 0.012f * l * (float)m, 1);
      }
      dput(DP_PEL, hx_, hy_, 0.012f * sw, 1);
      p = TP(0, 62); for (i = 0; i < 4; i++) { float q = ((float)i + 0.5f) * 0.25f; dput((uint32_t)(DP_V + i), p.x + (hx_ - p.x) * q * 0.9f, p.y - 8.0f + (hy_ - p.y + 2.0f) * q, 0, 1); }
      for (i = 0; i < 12; i++) { p = TP(i & 1 ? -12.0f : 12.0f, 2.0f + 8.6f * (float)(i >> 1)); dput((uint32_t)(DP_R + i), p.x, p.y, tr_, 1); }
      p = TP(0, 24); dput(DP_ST, p.x, p.y, tr_, 1);
      for (m = -1; m <= 1; m += 2) {                   /* arms, by two angles */
        uint32_t s = m > 0; float a = 0.32f + 0.5f * dn_.k2 * A, v = 0.05f + 0.9f * dn_.k2 * A, n = dn_.lead, q = dn_.on[T_ACID] > dn_.on[T_STAB] * 0.6f ? dn_.on[T_ACID] : dn_.on[T_STAB] * 0.6f, z = b * 3.14159f + (m > 0 ? 1.3f : 0.0f), ex, ey; pt_t S = TP(26 * m, -2);
        a += (0.8f + 1.1f * n - a) * q + q * 0.3f * dsn(z); v += (1.5f + 1.5f * n - v) * q + q * 0.65f * dsn(z - 1.1f);
        a += (0.42f - a) * c; v += (4.3f - v) * c; a += 0.7f * dn_.luft; v += 1.2f * dn_.luft; a = mixf(a, 1.45f, dwake_); v = mixf(v, 2.75f, dwake_);
        a = dspring(m > 0 ? Q_AR : Q_AL, a, 17, 0.45f); v = dspring(m > 0 ? Q_CR : Q_CL, v, 13, 0.36f);
        ex = S.x + (float)m * dsn(a) * 33.0f; ey = S.y + dcs(a) * 33.0f; dlimb(DP_UA + s, S.x, S.y, ex, ey);
        { float hx2 = ex + (float)m * dsn(v) * 31.0f, hy2 = ey + dcs(v) * 31.0f; dlimb(DP_FA + s, ex, ey, hx2, hy2); dput(DP_HA + s, hx2, hy2, 3.14159f - (float)m * v + (float)m * q * 0.35f * dsn(z - 2.0f) - 0.5f * (float)m * c, 1); }
      }
      dput(DP_SK, sx, sy, sr, 1);
    }
#undef TP
    dopen_ = 0.4f + 0.7f * dn_.k2 + 0.3f * dn_.on[T_ACID] + 0.9f * vz.lv[T_STAB] * dn_.on[T_STAB] + 0.5f * dn_.luft;
}
static void dhair(int new_)                            /* mane, the fringe of its arms, shreds at its hips */
{
    uint32_t i, j, k; float h = 0.5f * dn_.dt; pt_t p[4]; const float L[3] = {27, 16, 26};
    for (i = 0; i < DSTR; i++) {
        uint32_t w = i < 10u ? 0u : i < 18u ? 1u : 2u; float l = L[w] * (0.8f + 0.4f * eh(i + 50u)) * 0.3333f, X, Y;
        if (w == 0u) { float x = 2.5f * ((float)i - 4.5f); x += x > 0 ? 2.0f : -2.0f; X = dp_[DP_SK].x + x; Y = dp_[DP_SK].y - 6.0f + fm_fabsf(x); }
        else if (w == 1u) { const dpart_t *a = &dp_[DP_FA + (i & 1u)]; float q = 7.0f * ((float)((i - 10u) >> 1) - 1.5f); X = a->x + q * dcs(a->r); Y = a->y + q * dsn(a->r); }
        else { float x = 4.6f * ((float)i - 21.5f); X = dp_[DP_PEL].x + x; Y = dp_[DP_PEL].y + 7.0f - 0.35f * fm_fabsf(x); l *= 1.0f - 0.012f * fm_fabsf(x); }
        if (new_ || dn_.fresh) for (j = 0; j < 4u; j++) { dh_[i][j].x = dh_[i][j].px = X; dh_[i][j].y = dh_[i][j].py = Y + (float)j * l; }
        if (dn_.dt > 0.0f) for (k = 0; k < 2u; k++) {
            for (j = 1; j < 4u; j++) { float vx = (dh_[i][j].x - dh_[i][j].px) * 0.97f, vy_ = (dh_[i][j].y - dh_[i][j].py) * 0.97f; dh_[i][j].px = dh_[i][j].x; dh_[i][j].py = dh_[i][j].y; dh_[i][j].x += dlim(vx, -9, 9); dh_[i][j].y += dlim(vy_, -9, 9) + 900.0f * h * h; }
            dh_[i][0].x += (X - dh_[i][0].x) * (k ? 1.0f : 0.5f); dh_[i][0].y += (Y - dh_[i][0].y) * (k ? 1.0f : 0.5f);
            { uint32_t it; for (it = 0; it < 2u; it++) for (j = 1; j < 4u; j++) { float dx = dh_[i][j].x - dh_[i][j - 1u].x, dy = dh_[i][j].y - dh_[i][j - 1u].y, g = fm_sqrtf(dx * dx + dy * dy) + 0.01f, q = (g - l) / g; if (j > 1u) { dh_[i][j - 1u].x += 0.4f * dx * q; dh_[i][j - 1u].y += 0.4f * dy * q; } dh_[i][j].x -= (j > 1u ? 0.6f : 1.0f) * dx * q; dh_[i][j].y -= (j > 1u ? 0.6f : 1.0f) * dy * q; if (dh_[i][j].y > DFL) dh_[i][j].y = DFL; } }
        }
        for (j = 0; j < 4u; j++) p[j] = DS(dh_[i][j].x, dh_[i][j].y);
        tline(p, 4, 0, dcol(i % 3u ? 3u : 2u), 0);
    }
}
ONCE_ static void dsinew(uint32_t a, uint32_t c, uint32_t n, float sag, float wide)      /* threads between two bones */
{
    uint32_t i; const dpart_t *p = &dp_[a], *q = &dp_[c]; float dx = q->x - p->x, dy = q->y - p->y; if (dx * dx + dy * dy > 140.0f * 140.0f) return; if (dn_.z < 0.55f) n = (n + 1u) / 2u;
    for (i = 0; i < n; i++) { float o = ((float)i - 0.5f * (float)(n - 1u)) * wide; pt_t w[3]; w[0] = DS(p->x + 0.6f * o, p->y); w[1] = DS(0.5f * (p->x + q->x) + 1.4f * o, 0.5f * (p->y + q->y) + 0.5f * sag); w[2] = DS(q->x + 0.5f * o, q->y); tline(w, 3, 0, dcol(i % 3u ? 3u : 2u), 0); }
}
/* ---- behind it: what plays lays its pattern ----------------------------------------------------------------------------------- */
static float dax_, day_, daz_, dat_;                   /* its middle, its size, how bright */
ONCE_ static uint16_t dag(float a) { return blend(T_BG, T_FG, a * dat_); }
ONCE_ static uint16_t dac(float a) { return blend(T_BG, T_ACC, a * dat_); }
static void daura(void)
{
    uint32_t i, j; float b = dn_.b, z = daz_, X = dax_, Y = day_, q; pt_t p[40]; const float *on = dn_.on;
    if (dat_ < 0.03f) return;
    if (on[T_DRONE] > 0.02f) for (i = 0; i < 6u; i++) { for (j = 0; j < 14u; j++) { float u = (float)j / 13.0f, a = -0.45f * b + 1.0472f * (float)i + 3.4f * u, r = 190.0f * z * on[T_DRONE] * u * (0.35f + 0.65f * u); p[j] = P_(X + r * dcs(a), Y + r * dsn(a)); } tline(p, 14, 0, i % 3u ? dag(0.22f) : dac(0.9f), 0); }
    q = fm_maxf(on[T_ACID], 0.0f); if (q > 0.02f) { int m; float u = dn_.since[T_ACID] * 1.6f; for (m = -1; m <= 1; m += 2) for (i = 0; i < 7u; i++) { float a = -0.5f + 0.2f * (float)i - 0.3f * dn_.lead, r = (62.0f + 46.0f * dsn((float)(i + 1u) * 0.3927f)) * q * z, x = X + (float)m * 20.0f * z, y = Y - 6.0f * z; p[0] = P_(x, y); p[1] = P_(x + (float)m * 0.55f * r * dcs(a - 0.12f), y + 0.55f * r * dsn(a - 0.12f)); p[2] = P_(x + (float)m * r * dcs(a), y + r * dsn(a)); p[3] = P_(x + (float)m * 0.6f * r * dcs(a + 0.14f), y + 0.6f * r * dsn(a + 0.14f)); tline(p, 4, 0, fm_fabsf((float)i - 6.0f + u) < 0.8f ? dac(1.0f) : dag(0.5f), 1); } }
    if (on[T_BASS] > 0.02f) for (i = 0; i < 2u; i++) { float w = 3.0f + 7.0f * fm_expf(-0.35f * dn_.since[T_BASS]); for (j = 0; j < 36u; j++) { float a = 0.17453f * (float)j, r = (82.0f + 7.0f * (float)i + w * dsn(9.0f * a + 2.0f * b * (i ? 1.0f : -1.0f))) * on[T_BASS] * z; p[j] = P_(X + r * dcs(a), Y + r * dsn(a)); } tline(p, 36, 0, dag(i ? 0.5f : 0.25f), 1); }
    if (on[T_CLAP] > 0.02f) { float r = (70.0f + 16.0f * dn_.cl) * on[T_CLAP] * z; for (j = 0; j < 12u; j++) { float a = 0.5235988f * (float)(j * 5u) + 0.12f * b; p[j] = P_(X + r * dcs(a), Y + r * dsn(a)); } tline(p, 12, 0, dag(dn_.cl > 0.4f ? 0.8f : 0.23f), 1); for (j = 0; j < 12u; j++) { float a = 0.5235988f * (float)j + 0.12f * b; p[j] = P_(X + r * dcs(a), Y + r * dsn(a)); } tline(p, 12, 0, dag(dn_.cl > 0.5f ? 1.0f : 0.5f), 1); }
    if (on[T_HAT] > 0.02f) for (i = 0; i < 32u; i++) { float a = 0.19635f * (float)i - 1.5708f, w = fm_fabsf(dfr(((float)(i % 16u) - 4.0f * b) / 16.0f) * 16.0f - 8.0f), l; w = fm_maxf(0.0f, 1.0f - 0.5f * w); l = ((i & 3u ? 5.0f : 9.0f) + 8.0f * w) * on[T_HAT]; bar_(X + 101.0f * z * dcs(a), Y + 101.0f * z * dsn(a), X + (101.0f + l) * z * dcs(a), Y + (101.0f + l) * z * dsn(a), fm_maxf(1.2f, (1.6f + 2.4f * w) * z), w > 0.35f ? dac(1.0f) : dag(0.5f)); }
    if (on[T_PERC] > 0.02f) for (i = 0; i < 12u; i++) { float a = 0.5235988f * (float)i - 0.22f * b, r = 94.0f * z * on[T_PERC], l = 2.0f + 3.0f * vz.lv[T_PERC] * (i % 3u == hits[T_PERC] % 3u ? 1.0f : 0.2f); disc(X + r * dcs(a), Y + r * dsn(a), fm_maxf(0.9f, l * z * 0.7f), dag(0.55f)); }
    if (on[T_STAB] > 0.02f) { float v = vz.lv[T_STAB] * on[T_STAB]; for (i = 0; i < 16u; i++) { float a = 0.392699f * ((float)i + 0.5f), r0 = 50.0f * z, r1 = r0 + (12.0f + 52.0f * v) * z * (i & 1u ? 1.0f : 0.6f) * on[T_STAB]; al(X + r0 * dcs(a), Y + r0 * dsn(a), X + r1 * dcs(a), Y + r1 * dsn(a), dag(0.25f + 0.6f * v)); } }
    q = on[T_KICK] * fm_minf(1.0f, dn_.e * 3.0f); if (q > 0.03f) for (i = 0; i < 4u; i++) { float v = dfr(0.5f * b + 0.25f * (float)i); tring(X, Y, (40.0f + 110.0f * v) * z, (40.0f + 110.0f * v) * z, 36, 0, 0, dag(0.55f * q * dsn(v * 3.14159f))); }
    if (dn_.e > 0.3f) for (i = 0; i < 26u; i++) { float v = dfr(eh(i) + 0.045f * b * (0.5f + eh(i + 60u))), x = X + (eh(i + 20u) - 0.5f) * 240.0f + 7.0f * dsn(0.7f * b + (float)i), y = Y + (92.0f - 185.0f * v) * z; disc(x, y, i % 5u ? 0.8f : 1.4f, i % 6u ? dag(fm_minf(1.0f, 2.0f * (dn_.e - 0.3f)) * dsn(v * 3.14159f)) : dac(dsn(v * 3.14159f))); }      /* dust that rises */
}
/* ---- the figures ------------------------------------------------------------------------------------------------------------------- */
enum { FG_SPIRAL, FG_FLOWER, FG_STAR, FG_TUNNEL, FG_LOTUS, FG_MERKABA, FG_TORUS, FG_SUN, FG_YANTRA, FG_KNOT, NFG };
static const uint8_t FGN[NFG] = {4, 3, 6, 6, 4, 3, 5, 4, 4, 4}, FGSET[3][3] = {{FG_SPIRAL, FG_FLOWER, FG_STAR}, {FG_LOTUS, FG_MERKABA, FG_TORUS}, {FG_SUN, FG_YANTRA, FG_KNOT}};      /* how many of each bone; the sets */
#define GX_ 120.0f
#define GY_ 112.0f
static pt_t dcurve(uint32_t n, float i, float t)       /* the line of a figure, i: 0..1 all along it */
{
    float a; i = dfr(i); a = 6.2831853f * i;
    switch (n) {
    case FG_LOTUS: { int o = i >= 0.5f; float v = 2.0f * a, R = o ? 34.0f - 15.0f * dcs(8.0f * v) : 62.0f + 24.0f * dcs(8.0f * v); v += o ? -t : t; return P_(R * dcs(v), R * dsn(v)); }
    case FG_MERKABA: { static const int8_t V[4][3] = {{1, 1, 1}, {1, -1, -1}, {-1, 1, -1}, {-1, -1, 1}}; static const uint8_t E[6][2] = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}}; float e = 12.0f * i, q = dfr(e), w[3], x, y, z, ca = dcs(2.2f * t), sa = dsn(2.2f * t), tl = 0.5f + 0.3f * dsn(t); uint32_t k = (uint32_t)e % 12u, d; float g = k < 6u ? 50.0f : -50.0f; for (d = 0; d < 3u; d++) w[d] = g * mixf(V[E[k % 6u][0]][d], V[E[k % 6u][1]][d], q); x = w[0] * ca + w[2] * sa; z = w[2] * ca - w[0] * sa; y = w[1] * dcs(tl) - z * dsn(tl); return P_(x, y); }
    case FG_TORUS: { float q = 21.0f * a, R = 56.0f + 28.0f * dcs(q), x = R * dcs(a + t), y = 28.0f * dsn(q), z = R * dsn(a + t), tl = 0.95f + 0.35f * dsn(1.3f * t); return P_(x, y * dcs(tl) - z * dsn(tl)); }
    case FG_YANTRA: { static const uint8_t R_[9] = {86, 82, 70, 62, 54, 46, 38, 31, 24}; static const int8_t O[9] = {0, 0, 5, -5, 4, -4, 3, -3, 0}; float e = 27.0f * i, q = dfr(e), o, A, B; uint32_t k = (uint32_t)e % 27u, m = k / 3u; o = m & 1u ? 1.5708f : -1.5708f; A = o + 2.0944f * (float)(k % 3u); B = A + 2.0944f; return P_(R_[m] * mixf(dcs(A), dcs(B), q), O[m] + R_[m] * mixf(dsn(A), dsn(B), q)); }
    default: { float R = 57.0f + 28.0f * dcs(7.0f * a); return P_(R * dcs(3.0f * a + t), R * dsn(3.0f * a + t)); }
    }
}
static dpart_t dplace(uint32_t n, uint32_t id, uint32_t c, float u)      /* where bone id, its copy c, lies in figure n; from the middle of it */
{
    dpart_t p; float t = 0.3f * u + 0.012f * u * u, d, a, g = 0.0f, z = 1.0f; uint32_t N = FGN[n], limb = id >= DP_TH && id < DP_HA, rib = id >= DP_R && id < DP_V, j = (id * 7u) % NDP; float l = dp_[id].l;
    c %= N;
    if (n >= FG_LOTUS && n != FG_SUN) { float i = ((float)(j + NDP * c) + 0.5f) / (float)(NDP * N), len; pt_t A = dcurve(n, i, t), B = dcurve(n, i + 0.12f / (float)(NDP * N) * 1.0f, t); float dx = B.x - A.x, dy = B.y - A.y; len = fm_sqrtf(dx * dx + dy * dy) / 0.12f; p.x = A.x; p.y = A.y; p.r = datan(dy, dx) - (rib ? 0.8f : 0.0f); p.s = dlim(len / (limb ? 42.0f : rib ? 36.0f : 60.0f), 0.16f, limb ? 0.62f : 0.42f); p.l = l; return p; }
    { float ca = 6.2831853f * (float)c / (float)N, q = (float)(j + 1u) / (float)(NDP + 1u);
      if (n == FG_SUN) { float i = (float)(j + NDP * c) / (float)(NDP * N); d = 22.0f + 66.0f * fm_sqrtf(i); a = 2.399963f * (float)(j + NDP * c) + t; g = 0.5f; z = 0.22f + 0.32f * i; ca = 0.0f; }
      else if (n == FG_SPIRAL) { d = 24.0f + 64.0f * q; a = 5.2f * q + 1.5f * t; g = 0.95f; z = 0.26f + 0.5f * q; if (!limb && !rib) z *= 0.6f; }
      else if (n == FG_FLOWER) { if (limb) { uint32_t k = id - DP_TH; if (k < 4u) { d = 36; a = 0.5236f * (float)k + t; g = 1.5708f + (k & 1u ? 0.55f : -0.55f); z = 0.6f; } else { d = 60; a = 0.5236f * ((float)k - 3.5f) - 0.7f * t; g = 0.0f; z = 0.68f; } } else if (rib) { d = 77.0f - 13.0f * (float)(id & 1u); a = 0.17453f * (float)(id - DP_R) + 0.6f * t; g = -1.5708f; z = 0.6f; } else { d = 47; a = 0.19f * (float)(id < DP_R ? id : id - 20u) - t; g = 1.5708f; z = 0.26f; } }
      else if (n == FG_STAR) { if (limb) { uint32_t k = id - DP_TH; float R = k < 4u ? 84.0f : 46.0f, m = k < 4u ? 4.0f : 2.0f, L = R * 1.732f, x0 = ((float)(k < 4u ? k : k & 1u) + 0.5f) / m * L - 0.5f * L, y0 = 0.5f * R, o = k < 4u ? 0.5f * t : -t + (k < 6u ? 0.0f : 0.5236f); if (k >= 4u) ca = 6.2831853f * (float)(c % 3u) / 3.0f + (c > 2u ? 1.0472f : 0.0f); d = fm_sqrtf(x0 * x0 + y0 * y0); a = datan(y0, x0) + o; g = o - a; z = L / m / 34.0f; if (z > 1.1f) z = 1.1f; } else if (rib) { d = 80; a = 0.08727f * (float)(id - DP_R) - 0.5f * t; g = -1.5708f; z = 0.3f; } else { d = 57; a = 0.095f * (float)(id < DP_R ? id : id - 20u) + t; z = 0.22f; } }
      else { float f = dfr(0.55f * u), k = (float)(j % 5u) - 5.0f * f; k = dfr(k * 0.2f) * 5.0f; d = 17.0f * fm_exp2f(0.536f * k); a = ((float)(j / 5u) / 7.0f + 0.07f * (float)(j % 5u)) * 0.785f + t * (j & 1u ? 0.8f : -0.8f) + 0.35f * k; g = rib ? -1.5708f : limb ? 2.07f : 0.0f; z = d / 88.0f * (limb ? 0.95f : rib ? 1.0f : 0.7f) * fm_minf(1.0f, 2.5f * (5.0f - k)) * fm_minf(1.0f, 2.5f * k + 0.05f); }
      a += ca; p.x = d * dcs(a); p.y = d * dsn(a); p.r = a + g; p.s = z; p.l = l; }
    return p;
}
static uint8_t dfix_;                                  /* (for photographs: only this figure) */
static uint32_t dfg_(float u, uint32_t *was, float *q)      /* which figure after u beats, which before it, how far over */
{
    const uint8_t *S = FGSET[dn_.set % 3u]; uint32_t n, a; if (dfix_) { *q = 1.0f; *was = (uint32_t)dfix_ - 1u; return *was; } n = (uint32_t)(u * 0.3333f); if (n > 3u) { n = 3; } a = n ? S[n - 1u] : S[0]; *q = n ? msm((u - 3.0f * (float)n) / 1.5f) : 1.0f; *was = a; return n > 2u ? (uint32_t)FG_TUNNEL : S[n];
}
static dpart_t dgeo(uint32_t id, uint32_t c, float u)
{
    uint32_t a, b; float q; dpart_t p, r; b = dfg_(u, &a, &q);
    if (id == DP_SK) { p.x = GX_; p.y = GY_ + 5.0f; p.r = 0.0f; p.s = 0.64f; p.l = 1.0f; return p; }
    p = dplace(b, id, c, u);
    if (q < 0.99f) { r = dplace(a, id, c, u); p.x = mixf(r.x, p.x, q); p.y = mixf(r.y, p.y, q); p.r = dturn(r.r, p.r, q); p.s = mixf(r.s, p.s, q); }
    p.x += GX_; p.y += GY_; return p;
}
static void dsmall(uint32_t id, const dpart_t *p)      /* a bone among a hundred: as little as still says which it is */
{
    static const int8_t RB[] = {2, 1, 5, -11, 1, 0, -4, 9, -2, 13, 4, 8, 9, 99}, PV[] = {0, 1, 8, -25, -11, -6, -4, 6, -4, 25, -11, 22, 4, 6, 7, -6, 7, -22, 4, 99}; uint32_t i;
    dat(p);
    if (id >= DP_TH && id < DP_HA) { int m; pt_t a; dbar(-p->l, 0, p->l, 0, 4.4f, dcol(1)); for (m = -1; m <= 1; m += 2) { a = DL(m * p->l, 0); disc(a.x, a.y, fm_maxf(0.9f, 4.2f * p->s * dn_.z), dcol(1)); } }
    else if (id >= DP_R && id < DP_V) dfig(RB, 1.0f, 0);
    else if (id == DP_PEL) dfig(PV, 1.0f, 0);
    else if (id >= DP_HA && id < DP_FT) { for (i = 0; i < 5u; i++) { float e = (float)i - 2.0f; dthorn(1.6f * e, 0, 7.0f * e, -26.0f + 2.0f * fm_fabsf(e), 4.5f, dcol(1)); } }
    else if (id == DP_ST) { dthorn(0, 20, 0, -30, 9, dcol(1)); dbar(-22, -20, 22, -20, 4, dcol(1)); }
    else dthorn(-6, 0, 16, 2, 7, dcol(1));
}
static void dguide(uint32_t n, float t, float a, pt_t c, float z)      /* the thin lines the bones lie along */
{
    uint32_t i, j; uint16_t q = blend(T_BG, T_FG, 0.42f * a); pt_t p[14];
    if (a < 0.05f) return;
    if (n >= FG_LOTUS && n != FG_SUN) { pt_t was = {0, 0}; uint32_t N = n == FG_TORUS ? 168u : 108u; for (i = 0; i <= N; i++) { pt_t v = dcurve(n, (float)i / (float)N, t); v.x = c.x + v.x * z; v.y = c.y + v.y * z; if (i && fm_fabsf(v.x - was.x) + fm_fabsf(v.y - was.y) < 40.0f * z) al(was.x, was.y, v.x, v.y, q); was = v; } }
    else if (n == FG_FLOWER) { tring(c.x, c.y, 29 * z, 29 * z, 24, 0, 0, q); for (i = 0; i < 6u; i++) { float A = 1.0472f * (float)i + t; for (j = 0; j < 3u; j++) { static const uint8_t R[3] = {29, 58, 50}; float B = A + (j == 2u ? 0.5236f : 0.0f); tring(c.x + R[j] * z * dcs(B), c.y + R[j] * z * dsn(B), 29 * z, 29 * z, 24, 0, 0, q); } } }
    else if (n == FG_STAR) for (i = 0; i < 3u; i++) { float R = i < 2u ? 86.0f : 46.0f; for (j = 0; j < 3u; j++) { float A = 2.0944f * (float)j + 1.0472f * (float)i + (i < 2u ? 0.5f * t : -t) + 0.5236f; p[j] = P_(c.x + R * z * dcs(A), c.y + R * z * dsn(A)); } tline(p, 3, 0, q, 1); }
    else if (n == FG_TUNNEL) for (i = 0; i < 6u; i++) { float k = dfr(((float)i - 0.55f * 1.0f * dn_.u) / 6.0f) * 6.0f, R = 15.0f * fm_exp2f(0.536f * k); if (R < 88.0f) tring(c.x, c.y, R * z, R * z, 8, 0.056f * k + 0.16f * t, 0, q); }
    else for (i = 0; i < 8u; i++) { for (j = 0; j < 12u; j++) { float v = (float)j / 11.0f, A = 0.7854f * (float)i + (n == FG_SUN ? (i & 1u ? 2.1f : -3.4f) : 3.4f) * v + t; p[j] = P_(c.x + (18 + 70 * v) * z * dcs(A), c.y + (18 + 70 * v) * z * dsn(A)); } tline(p, 12, 0, q, 0); }
}
static void dwheel(float u, float a)                    /* the wheel of days round it */
{
    static const int8_t G[4][15] = {{1, 1, 2, -8, -3, -8, 3, 99}, {1, 1, 6, -7, 4, -7, -3, 7, -3, 7, 4, -3, 4, -3, 1}, {1, 1, 2, -6, -4, 6, 4, 99}, {1, 1, 5, -6, 0, 0, -4, 6, 0, 0, 4, -6, 0}}; uint32_t i, j; float z = a, b = dn_.b, t; pt_t c = DS(GX_, GY_), p[6];
    if (z < 0.03f) return; z *= dn_.z;
    for (i = 0; i < 16u; i++) { float A = 0.392699f * (float)i + 0.09f * u, o = 115.0f + 14.0f * (1.0f - msm((u - 0.6f) * 0.6f)), l = (i & 1u ? 20.0f : 30.0f) + 4.0f * dsn(1.5708f * b + 1.5708f * (float)i); p[0] = P_(c.x + o * z * dcs(A - 0.15f), c.y + o * z * dsn(A - 0.15f)); p[1] = P_(c.x + (o + l) * z * dcs(A), c.y + (o + l) * z * dsn(A)); p[2] = P_(c.x + o * z * dcs(A + 0.15f), c.y + o * z * dsn(A + 0.15f)); if (!(i & 1u)) poly(p, 3, blend(T_BG, T_FG, 0.2f)); tline(p, 3, 0, i & 1u ? i % 4u == 1u ? T_ACC : blend(T_BG, T_ACC, 0.36f) : blend(T_BG, T_FG, 0.55f), 0); }
    tring(c.x, c.y, 90 * z, 90 * z, 48, 0, dn_.z > 0.6f, dcol(1)); tring(c.x, c.y, 112 * z, 112 * z, 48, 0, dn_.z > 0.6f, dcol(1));
    for (i = 0; i < 18u; i++) {                        /* eighteen days, the one that is struck is alight */
        float A = 0.349066f * (float)i - 0.12f * u, x = c.x + 101.0f * z * dcs(A), y = c.y + 101.0f * z * dsn(A), cc = -dsn(A) * z, ss = dcs(A) * z; uint16_t col = i == ((uint32_t)(2.0f * b)) % 18u ? T_ACC : dcol(1); static const int8_t F[7][2] = {{-13, -4}, {-9, -8}, {9, -8}, {13, -4}, {12, 7}, {-12, 7}, {-13, -4}}; const int8_t *g = G[i & 3u];
        pt_t w[7]; for (j = 0; j < 7u; j++) w[j] = P_(x + F[j][0] * cc - F[j][1] * ss, y + F[j][0] * ss + F[j][1] * cc); tline(w, 7, 0, col, 0);
        for (j = 0; j < (uint32_t)g[2]; j++) w[j] = P_(x + g[3u + 2u * j] * cc - g[4u + 2u * j] * ss, y + g[3u + 2u * j] * ss + g[4u + 2u * j] * cc); tline(w, (uint32_t)g[2], 0, col, 0);
        if (!(i & 3u)) for (t = 0.0f; t < 9.0f; t += 8.0f) al(x + t * cc + 4 * ss, y + t * ss - 4 * cc, x + t * cc - 4 * ss, y + t * ss + 4 * cc, col);
    }
    for (i = 0; i < 2u; i++) { float v = dfr(0.25f * b + 0.5f * (float)i); tring(c.x, c.y, (26 + 60 * v) * z, (26 + 60 * v) * z, 36, 0, 0, blend(T_BG, T_ACC, v < 0.55f ? 0.8f : 0.36f)); }
    { uint32_t a_, n; float q, tt = 0.3f * u + 0.012f * u * u; n = dfg_(u, &a_, &q); dguide(n, tt, q * a, c, z); if (q < 0.95f) dguide(a_, tt, (1.0f - q) * a, c, z); }
}
/* ---- one picture of it ------------------------------------------------------------------------------------------------------------- */
static void dphase(void)                               /* dancing, winding up, a figure, coming together again */
{
    int wind = playing && (drop_st != DR_OFF || gs.on); float d = dn_.dt * bpm_now / 60.0f; uint32_t i;
    dn_.u += d; if (!playing && dn_.ph != 3u) dn_.ph = 0;
    if (landed != dn_.land) {
        dn_.land = landed;
        if (dn_.ph == 2u && dn_.u > 0.8f) { for (i = 0; i < NDP; i++) { float dx = dp_[i].x - GX_, dy = dp_[i].y - GY_, l = fm_sqrtf(dx * dx + dy * dy) + 1.0f, F = i == DP_SK ? 60.0f : 240.0f + 260.0f * eh(i + 40u); df_[i].x = dp_[i].x; df_[i].y = dp_[i].y; df_[i].r = dp_[i].r; df_[i].vx = dx / l * F; df_[i].vy = dy / l * F - 170.0f; df_[i].vr = 16.0f * (eh(i + 3u) - 0.5f); } dn_.ph = 3; dn_.set++; }
        else dn_.ph = 0;
        dn_.u = 0.0f; dn_.side = 1;
    }
    if (wind && dn_.ph == 0u) { dn_.ph = 1; dn_.u = 0.0f; }
    else if (!wind && (dn_.ph == 1u || dn_.ph == 2u)) { dn_.ph = 0; dn_.u = 0.0f; }
    else if (dn_.ph == 1u && dn_.u > 2.0f) { dn_.ph = 2; dn_.u = 0.0f; }
    else if (dn_.ph == 3u && dn_.u > 2.8f) { dn_.ph = 0; dn_.u = 2.8f; }
    if (dn_.side && dn_.ph == 0u && dn_.u > 16.0f) dn_.side = 0;
}
static void dbones(void)                               /* .. and what that does to them */
{
    uint32_t i, k; float u = dn_.u, b = dn_.b, h = dn_.dt * 0.25f;
    if (dn_.ph == 0u) return;
    for (i = 0; i < NDP; i++) {
        dpart_t *p = &dp_[i]; float r1 = eh(i + 3u) - 0.5f, r2 = eh(i + 40u);
        if (dn_.ph == 1u) { float t = 1.5f * u; p->x += (dsn(19 * b + 2 * (float)i) + dsn(31 * b + (float)i)) * t * 0.5f; p->y += (dsn(23 * b + 3 * (float)i) + dsn(29 * b + 5 * (float)i)) * t * 0.5f; if (i != DP_SK) { p->x += r1 * 6.0f * u; p->y -= r2 * 3.0f * u; p->r += 0.15f * r1 * u; } }
        else if (dn_.ph == 2u) { dpart_t g = dgeo(i, 0, u); float c = msm((u - 0.25f * r2) / 1.4f), w = c * (1.0f - c) * 4.0f, t = 3.0f * (1.0f - c); p->x += (dsn(19 * b + 2 * (float)i) + dsn(31 * b + (float)i)) * t * 0.5f; p->x = mixf(p->x, g.x, c) + 26.0f * r1 * w; p->y = mixf(p->y, g.y, c) - 14.0f * w * r2; p->r = dturn(p->r, g.r, c); p->s = mixf(1.0f, g.s, c); }
        else {                                         /* thrown out, down on the floor, and back to its place */
            float g3 = msm((u - 0.35f) / 1.7f), K = 2.0f + 30.0f * g3, z = 0.32f + 0.4f * g3, m = msm((u - 1.4f) / 1.2f);
            for (k = 0; k < 4u; k++) { df_[i].vx += (K * K * (p->x - df_[i].x) - 2 * z * K * df_[i].vx) * h; df_[i].vy += (K * K * (p->y - df_[i].y) - 2 * z * K * df_[i].vy + 820.0f * (1.0f - g3)) * h; df_[i].vr += (K * K * (dturn(df_[i].r, p->r, 1.0f) - df_[i].r) - 2 * z * K * df_[i].vr) * h; df_[i].x += df_[i].vx * h; df_[i].y += df_[i].vy * h; df_[i].r += df_[i].vr * h; if (df_[i].y > DFL - 4.0f) { df_[i].y = DFL - 4.0f; df_[i].vy *= -0.5f; df_[i].vx *= 0.8f; df_[i].vr *= -0.6f; } }
            p->x = mixf(df_[i].x, p->x, m); p->y = mixf(df_[i].y, p->y, m); p->r = dturn(df_[i].r, p->r, m); p->s = mixf(i == DP_SK ? 0.64f : 0.6f, 1.0f, msm(u / 0.9f));
        }
    }
}
static void dkeep(void)                                 /* the poses gone by, eight a beat */
{
    uint32_t i; dht_ += dn_.dt * bpm_now / 60.0f * 4.0f; if (dht_ < 1.0f && !dn_.fresh) return; dht_ = dn_.fresh ? 0.0f : dht_ - 1.0f; if (dht_ > 1.0f) dht_ = 0.0f;
    dhw_ = (dhw_ + 1u) % 6u; for (i = 0; i < NDP; i++) { dhist_[dhw_][i][0] = (int16_t)(dp_[i].x * 8.0f); dhist_[dhw_][i][1] = (int16_t)(dp_[i].y * 8.0f); dhist_[dhw_][i][2] = (int16_t)(dturn(0.0f, dp_[i].r, 1.0f) * 1000.0f); }
}
static const dpart_t *dpast(uint32_t n)                 /* n quarters of a beat ago */
{
    static dpart_t q[NDP]; uint32_t i, w = (dhw_ + 6u - n % 6u) % 6u; for (i = 0; i < NDP; i++) { q[i] = dp_[i]; q[i].x = dhist_[w][i][0] * 0.125f; q[i].y = dhist_[w][i][1] * 0.125f; q[i].r = dhist_[w][i][2] * 0.001f; q[i].s = 1.0f; } return q;
}
static void ddraw(void)                                 /* into the list */
{
    uint32_t i, c; float lp = dn_.lp, hp = dn_.hp * (1.0f - lp), z = dn_.z, u = dn_.u, away = 1.0f, k = dn_.k; pt_t H; const int body = dn_.ph != 2u || u < 0.4f;
    dn_.tone = 1.0f; dn_.yq = 1.0f - 0.38f * dn_.tape; dn_.wob = 5.0f * dn_.stut + 4.0f * dn_.flan; dn_.wph = dn_.stut > dn_.flan ? 2.0f * dn_.b : 0.4f * dn_.b; dox_ = 0.0f;
    away = dn_.ph == 2u ? 1.0f - msm(u / 1.2f) : dn_.ph == 3u ? msm((u - 0.4f) / 1.5f) : 1.0f;
    dat_ = (1.0f - 0.92f * lp) * away; dax_ = 120.0f; day_ = dn_.fy - 114.0f * z; daz_ = z * 1.12f;
    if (!dtale_) daura();
    if (dn_.ph == 3u) for (i = 0; i < 4u; i++) { float r = (150.0f * u - 24.0f * (float)i) * z; if (r > 3.0f && r < 260.0f) tring(120, dn_.fy - 114.0f * z, r, r, 12, 0.05f * (float)i + 0.1f * u, 1, i ? dcol(3) : T_ACC); }      /* the blow goes out */
    if (dn_.ph == 2u) dwheel(u, msm(u / 1.8f)); else if (dn_.ph == 3u && u < 0.8f) { dn_.tone = 1.0f - msm(u / 0.8f); dwheel(16.0f, 1.0f + 1.6f * u * u); dn_.tone = 1.0f; }
    if (dn_.ph == 0u && playing && !dtale_) { float g = 0.55f * dn_.on[T_KICK]; pt_t a = DS(120.0f - 56.0f - 30.0f * k, DFL), b = DS(120.0f + 56.0f + 30.0f * k, DFL); if (g > 0.05f) al(a.x, a.y, b.x, b.y, blend(T_BG, T_FG, g * (0.4f + 0.6f * k))); if (k > 0.12f) for (i = 0; i < 8u; i++) { float m = i & 1u ? 1.0f : -1.0f; dq_.x = 120; dq_.y = DFL; dq_.c = 1; dq_.s = 0; dthorn(m * (34 + 7 * (float)i), 0, m * (46 + 11 * (float)i + 26 * k), -13.0f * eh(i) * k, 3 * k + 1, dcol(1)); } }
    /* those who dance with it */
    if (body && dtale_) dsil(dp_, 2.4f, T_BG, 0);
    else if (body) {
        if (dn_.side) { float w = dn_.ph ? 0.0f : msm((u - 2.8f) / 2.5f) * (1.0f - msm((u - 13.5f) / 2.5f)); if (w > 0.03f) { float zz = dn_.z; int m; const dpart_t *q = dpast(1); for (m = -1; m <= 1; m += 2) { dn_.z = zz * (1.0f - 0.2f * w); dox_ = (float)m * 88.0f * zz * w; dsil(q, 1.0f, blend(T_BG, T_FG, 0.34f), 1); dsil(q, 0.0f, blend(T_BG, T_FG, 0.14f), 1); } dn_.z = zz; dox_ = 0.0f; } }
        if (dn_.echo > 0.04f && dn_.ph == 0u) { float zz = dn_.z; for (i = 5; i < 6u; i -= 2u) { const dpart_t *q = dpast(i); dn_.z = zz * (1.0f + 0.075f * (float)i * dn_.echo); dsil(q, 1.4f, blend(T_BG, T_FG, i > 3u ? 0.24f : i > 1u ? 0.45f : 0.8f), 0); dsil(q, 0.0f, T_BG, 0); } dn_.z = zz; }
        if (dn_.rev > 0.04f && dn_.ph == 0u) for (i = 3; i; i--) { float v = ((float)(i - 1u) + dfr(0.5f * dn_.b)) / 3.0f, g = 2.0f + 30.0f * v * dn_.rev; dsil(dp_, g, blend(T_BG, T_FG, 0.75f * (1.0f - v) + 0.08f), 0); dsil(dp_, g - 1.6f / z, T_BG, 0); }
        if (dn_.flan > 0.05f && dn_.ph == 0u) { dox_ = -11.0f * dn_.flan * z * (1.3f + dsn(0.8f * dn_.b)); dsil(dp_, 0.0f, blend(T_BG, T_FG, 0.35f), 0); dox_ = -dox_; dsil(dp_, 0.0f, blend(T_BG, T_ACC, 0.36f), 0); dox_ = 0.0f; }
        if (dn_.drive > 0.03f && dn_.ph == 0u) for (i = DP_TH; i < DP_HA; i++) { dat(&dp_[i]); for (c = 0; c < 4u; c++) { float a = 6.2831853f * eh(i * 4u + c), l = (14.0f + 34.0f * eh(i + 7u * c)) * dn_.drive * (0.55f + 0.6f * k); dthorn(6.0f * ((float)c - 1.5f), 0, 6.0f * ((float)c - 1.5f) + dcs(a) * l, dsn(a) * l, 3.6f, c ? dcol(1) : T_ACC); } }
        if (dn_.ph < 2u) dsil(dp_, 2.4f, T_BG, 0);
    }
    /* its heart; the light lies under the ribs */
    { float s = dn_.ph == 2u ? msm(u / 1.5f) : dn_.ph == 3u ? 1.0f - msm(u / 1.7f) : 0.0f, R; dat(&dp_[DP_ST]); H = DL(0, -4); { pt_t g = DS(GX_, GY_ - 2.0f); if (s > 0.0f) { H.x = mixf(H.x, g.x, s); H.y = mixf(H.y, g.y, s); } }
      R = (21.0f + 10.0f * k + 1.5f * dsn(1.4f * dn_.b)) * z; if (!dtale_) { t_dark(0); t_lamp(H.x, H.y - (float)TOFF, 1.9f * R, 1.9f * R, 1.15f, T_ACC); if (lp + hp > 0.05f) { pt_t e; dat(&dp_[DP_SK]); e = DL(0, -12); t_lamp(e.x, e.y - (float)TOFF, 34 * z, 26 * z, (0.9f + 0.3f * k) * fm_maxf(lp, hp), T_ACC); }
      t_put(TO_LIGHT, 0, 1, 0); }
      if (dtale_) { disc(H.x, H.y, 1.15f * R, blend(T_BG, T_ACC, 0.22f)); disc(H.x, H.y, 0.85f * R, blend(T_BG, T_ACC, 0.45f)); disc(H.x, H.y, 0.55f * R, T_ACC); }
      disc(H.x, H.y, (4.0f + 2.0f * k) * z, T_FG); tring(H.x, H.y, 0.42f * R, 0.42f * R, 14, 0.03f * dn_.b, 0, blend(T_BG, T_ACC, 0.36f)); for (i = 0; i < 12u; i++) { float a = 0.5236f * (float)i - 0.1f * dn_.b, l = R * (0.75f + 0.45f * eh(i) + 0.35f * k); al(H.x + 0.62f * R * dcs(a), H.y + 0.62f * R * dsn(a), H.x + l * dcs(a), H.y + l * dsn(a), i & 1u ? T_ACC : blend(T_BG, T_ACC, 0.4f)); } }
    if (dn_.ph == 2u || (dn_.ph == 3u && u < 1.0f)) {   /* the figure's other bones */
        float gu = dn_.ph == 2u ? u : 16.0f, q; uint32_t a, n = dfg_(gu, &a, &q), N = FGN[n] > FGN[a] && q < 0.99f ? FGN[n] : q < 0.99f ? FGN[a] : FGN[n];
        for (c = 1; c < N; c++) { float zz = dn_.ph == 2u ? msm((u - 0.6f - 0.12f * (float)c) / 0.6f) : 1.0f - msm(u); if (c >= FGN[n]) zz *= 1.0f - q; else if (c >= FGN[a]) zz *= q; if (zz < 0.05f) continue; for (i = 0; i < NDP; i++) { dpart_t p; if (i == DP_SK || (i >= DP_V && i < DP_TH)) continue; p = dgeo(i, c, gu); if (dn_.ph == 3u) { p.x += (p.x - GX_) * 1.1f * u * u; p.y += (p.y - GY_) * 1.1f * u * u; p.r += 1.5f * u * u; } p.s *= zz; if (p.s > 0.06f) dsmall(i, &p); } }
    }
    if (hp > 0.05f && body) { dsil(dp_, 1.3f / z, dcol(1), 1); dsil(dp_, 0.0f, T_BG, 1); }
    dn_.tone = dlim(1.0f - 0.90f * lp - (hp > 0.05f ? 1.0f - (1.0f - hp) * 0.55f : 0.0f) - 0.62f * dn_.rev, hp > 0.05f ? 0.0f : 0.10f, 1.0f);
    if (hp > 0.05f) { t_put(TO_LIGHT, 0, 1, 0); }
    if (away > 0.05f && dn_.ph < 2u && !dtale_) {                 /* what holds it together */
        for (i = 0; i < 2u; i++) { dsinew(DP_ST, DP_UA + i, 3, -6, 4); dsinew(DP_PEL, DP_TH + i, 3, 0, 5); dsinew(DP_PEL, DP_SH + i, 3, 4, 6); dsinew(DP_UA + i, DP_HA + i, 3, 5, 3); }
        dsinew(DP_SK, DP_ST, 6, 0, 5); dsinew(DP_V, DP_PEL, 3, 6, 4);
        if (dn_.ph == 0u) dhair(dn_.u < 0.05f);
    }
    if ((dn_.ph == 2u && u > 1.2f) || (dtale_ && z < 0.5f)) { for (i = 0; i < NDP; i++) if (i != DP_SK && (dtale_ || !(i >= DP_V && i < DP_TH))) { if (i >= DP_V && i < DP_TH) { dat(&dp_[i]); dbar(0, -3.5f, 0, 3.5f, 5, dcol(1)); } else dsmall(i, &dp_[i]); } dpart(DP_SK, &dp_[DP_SK]); dn_.wob = 0.0f; return; }
    for (i = 0; i < 4u; i++) dpart(DP_V + i, &dp_[DP_V + i]);
    for (i = DP_TH; i < DP_UA; i++) { dpart(i, &dp_[i]); }
    dpart(DP_FT, &dp_[DP_FT]); dpart(DP_FT + 1u, &dp_[DP_FT + 1u]); dpart(DP_PEL, &dp_[DP_PEL]);
    dpart(DP_ST, &dp_[DP_ST]);
    for (i = 0; i < 12u; i++) dpart(DP_R + 11u - i, &dp_[DP_R + 11u - i]);
    for (i = 0; i < 2u; i++) {                         /* the arms before the trunk, night round them */
        if (body && dn_.tone > 0.05f) { for (c = DP_UA; c < DP_HA; c += 2u) { dat(&dp_[c + i]); dbar(-dp_[c + i].l, 0, dp_[c + i].l, 0, 10, T_BG); } dat(&dp_[DP_HA + i]); dhand(T_BG, 3.0f); }
        dpart(DP_UA + i, &dp_[DP_UA + i]); dpart(DP_FA + i, &dp_[DP_FA + i]); dpart(DP_HA + i, &dp_[DP_HA + i]);
    }
    if (dn_.cl > 0.08f && dn_.ph == 0u) { float w = fm_minf(1.0f, 0.5f * dn_.since[T_CLAP]), v = dn_.cl; pt_t p; dat(&dp_[DP_ST]); p = DL(0, -8); for (i = 0; i < 12u; i++) { float a = 0.5236f * (float)i + 0.2f, r0 = (13 + 34 * w) * z, l = r0 + (9 + 9 * eh(i)) * v * z; bar_(p.x + 1.25f * r0 * dcs(a), p.y + 0.8f * r0 * dsn(a), p.x + 1.25f * l * dcs(a), p.y + 0.8f * l * dsn(a), i & 1u ? 1.0f : 2.0f * z, i % 3u ? T_FG : T_ACC); } }
    dpart(DP_SK, &dp_[DP_SK]);
    dn_.tone = 1.0f; dn_.wob = 0.0f;
}
static void drecord(int32_t h) { int32_t v0 = vy; uint32_t hh = cv_h; vy = 0; cv_h = (uint32_t)h; tra_ = 0.0f; trb_ = (float)h; tl_n_ = 0; trec_ = 1; tclip_ = 0; ddraw(); trec_ = 0; cv_h = hh; vy = v0; }
/* the end of the intro: the rift closes behind him and he goes, growing smaller, to where he stands over the tracks. e: 0 as the climb left him, 1 there to the dot */
static void new_land(float e)
{
    float zr = 1.0f - msm(1.25f * e), yr = mixf(158.0f, 136.0f, e), z = mz_, y = my_;
    if (mfirst_) { dlisten(); dn_.fresh = 1; dn_.ph = 0; dwake_ = 1.0f - msm(1.1f * e); dpose(); dwake_ = 0.0f; dn_.z = mixf(1.0f, DROOM(114.0f), e); dn_.fy = mixf(222.0f, 136.0f - DAIR, e); drecord(240); }
    mz_ = fm_maxf(0.02f, zr); my_ = yr - 158.0f * mz_; mdeep_ = 158.0f + 110.0f / mz_;
    if (zr > 0.02f) m_rift(0);
    t_replay();
    if (zr > 0.02f) m_rift(1); else { int32_t q = clamp((int32_t)yr - vy, 0, (int32_t)cv_h); if (q < (int32_t)cv_h) cv_rect(0, q, 240, (int32_t)cv_h - q, T_BG); }
    mz_ = z; my_ = y; mdeep_ = 180.0f;
}
static void m_land(float e) { if (OLD_BODY) old_land(e); else new_land(e); }
/* the being in the wheel of days (tale.h), its heart at (x, y): into the list under way */
static float dbeing(float z, float x, float y, int draw)
{
    if (!draw) { uint32_t t; dlisten(); for (t = 0; t < NT; t++) if (t == T_KICK || t == T_BASS || t == T_ACID) dn_.on[t] = fm_maxf(dn_.on[t], 0.85f); dn_.e = fm_maxf(dn_.e, 0.8f); dn_.ph = 0; dpose(); return (7.0f + 6.0f * dn_.k) * z; }
    (void)x; dn_.z = z; dn_.fy = y + (DFL - dp_[DP_ST].y + 4.0f) * z; dtale_ = 1; ddraw(); dtale_ = 0; return 0.0f;
}
/* w x h with its floor near the lower edge; all of it at the first strip */
static void the_dancer(int32_t w, int32_t h, int32_t ahead)
{
    static uint8_t ready;
    if (ahead || (vy <= 0 && !ready)) {
        dlisten(); dphase(); dpose(); dkeep(); dbones();
        dn_.z = DROOM((float)h); dn_.fy = (float)h - DAIR;
        drecord(h); ready = 1;
        if (ahead) return;
    }
    (void)w; ready = 0; t_replay();
    if (dn_.crush > 0.06f) {                           /* large pixels */
        int32_t n = 1 + (int32_t)(5.0f * dn_.crush), x, y, i; if (n > 1) for (y = 0; y < (int32_t)cv_h; y += n) { uint16_t *q = &cv_px[y * 240]; for (x = 0; x < 240; x += n) { uint16_t c = q[x + (x + n / 2 < 240 ? n / 2 : 0)]; for (i = x; i < x + n && i < 240; i++) q[i] = c; } for (i = 1; i < n && y + i < (int32_t)cv_h; i++) { px2_t *o = (px2_t *)(void *)&cv_px[(y + i) * 240]; const px2_t *a = (const px2_t *)(const void *)q; for (x = 0; x < 120; x++) o[x] = a[x]; } }
    }
}
static int dbusy(void) { return dn_.ph != 0u; }        /* a drop winds up or has just landed */
