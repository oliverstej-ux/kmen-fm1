/* SPDX-License-Identifier: MPL-2.0 */
/* The sound as a creature on an anatomical plate, drawn three ways at once: X-ray (white bones in grey flesh), anatomy (organs, a living core,
 * a thin lead from each knob to the part it changes) and contours (the flesh in layers; a blow goes through them from the skin to the core).
 * A creature is only data: bones with flesh round them, plates, organs, lines. The skin is worked out from that every picture, so whatever
 * moves or grows is grown over. One creature a track, sixteen bodies of it by the genome (gene, alive.h); the organs shake with the wave. */
#define AN_B 224u                        /* bones, plates and lines, points of them */
#define AN_S 48u
#define AN_P 560u
#define GS 3                             /* the net the skin is worked out on, pixels; its values: fifths of a pixel, inside below nothing */
#define GW 81
#define GH 46
#define GP 84                            /* .. how long a row of it is kept: whole words */
#define GU 5.0f
enum { B_FAR = 1, B_VEIN = 2, B_SPUR = 4, B_FLESH = 8, B_HORN = 16, B_RED = 32 };      /* on the far side, a thin line, grown of dirt, flesh without a bone, smooth and pointed, a tongue */
enum { S_BODY, S_BONE, S_ORGAN, S_LINE, S_HOLE, S_EYE };      /* a plate of skin, of bone, an organ, a line, a hole, a hole with a rim */
typedef struct { float x0, y0, x1, y1, r1, r2, w; uint16_t f, key; } abone_t;
typedef struct { uint16_t at, n, key; uint8_t kind, rsv; } ashape_t;
typedef struct __attribute__((may_alias)) {
    abone_t b[AN_B + 1u];
    ashape_t s[AN_S];
    pt_t p[AN_P];
    pt_t lead[4];
    float cx, cy, cr, thin, dirt;        /* the core; how much flesh there is; the knob, -1..1 */
    uint32_t nb, ns, np, sec, cb, cs;    /* .. and which part is being told, how many of its bones and shapes so far */
} abody_t;
static abody_t an PLAT_POOL;
static struct { uint32_t of; int8_t f[GH][GP]; } an_kept PLAT_POOL __attribute__((aligned(4)));      /* the net with the first plate alone in it: one that stands still (the cauldron) is worked out once */
#define OLD_ ((abody_t *)(void *)sd)     /* two bodies between which it changes: where the carved figures keep their distances (cast.h), they are never drawn together */
_Static_assert(2u * sizeof(abody_t) <= sizeof sd, "two bodies fit");
typedef struct __attribute__((may_alias)) { int16_t d[GH][GP]; int8_t f[GH][GP]; } anet_t;
#define ne (*(anet_t *)(void *)sd)       /* the net lies there too: it is worked out once the two bodies have become one */
_Static_assert(sizeof(anet_t) <= sizeof sd, "the net fits");
/* Each part of a body has a number (SEC), its bones and shapes are counted in it: so the same finger is found in two bodies */
static void SEC(uint32_t n) { an.sec = n; an.cb = an.cs = 0; }
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
/* the creatures are drawn on a sheet of 240 x 160; the stage is lower */
static uint32_t an_s0;                              /* the genome of the kind: what all sixteen have in common */
static float an_z = 1.0f, an_y = 150.0f;            /* how large it is now, and the height of the sheet that stays where it is: its ground, or its middle */
static float an_x = 120.0f;                          /* .. and where its middle stands */
static float shx(float x) { return an_x + (x - 120.0f) * 0.95f * an_z; }
static float shy(float y) { return 32.0f + (an_y - 6.0f + (y - an_y) * an_z) * 0.86f; }
static pt_t pt_(float x, float y) { pt_t p; p.x = x; p.y = y; return p; }
static void bn(float x0, float y0, float x1, float y1, float w, float r1, float r2, uint32_t f)
{
    abone_t *b = &an.b[an.nb];
    if (an.nb >= AN_B - 20u) return;                 /* the last twenty are for what dirt grows */
    an.nb++;
    b->x0 = shx(x0); b->y0 = shy(y0); b->x1 = shx(x1); b->y1 = shy(y1); b->w = w * (0.42f + 0.6f * an_z); b->r1 = r1 * 0.92f * an.thin * an_z; b->r2 = r2 * 0.92f * an.thin * an_z; b->f = (uint16_t)f; b->key = (uint16_t)(an.sec * 64u + an.cb++);
}
static void chain(const pt_t *p, uint32_t n, float w0, float w1, float r1, float r2, uint32_t f)      /* bone after bone, thinning */
{
    uint32_t i;
    for (i = 1; i < n; i++) { float a = (float)(i - 1u) / (float)(n - 1u), b = (float)i / (float)(n - 1u); bn(p[i - 1u].x, p[i - 1u].y, p[i].x, p[i].y, mixf(w0, w1, a), mixf(r1, r2, a), mixf(r1, r2, b), f); }
}
#define CH(W0, W1, R1, R2, F, ...) { const pt_t q_[] = {__VA_ARGS__}; chain(q_, sizeof q_ / sizeof q_[0], W0, W1, R1, R2, F); }
/* a shape through these points, n more between two of them */
static void shape(uint32_t kind, const pt_t *p, uint32_t m, uint32_t n)
{
    uint32_t i, j, open = kind == S_LINE, sharp = n & 16u;      /* 16: with corners */
    n &= 15u;
    if (an.ns >= AN_S || an.np + m * n + 1u > AN_P) return;
    an.s[an.ns].at = (uint16_t)an.np; an.s[an.ns].kind = (uint8_t)kind; an.s[an.ns].key = (uint16_t)(an.sec * 64u + an.cs++);
    for (i = 0; i < (open ? m - 1u : m); i++) {
        pt_t a = p[open ? (i ? i - 1u : 0u) : (i + m - 1u) % m], b = p[i], c = p[(i + 1u) % m], d = p[open ? (i + 2u < m ? i + 2u : m - 1u) : (i + 2u) % m];
        for (j = 0; j < n; j++) {
            float t = (float)j / (float)n, t2 = t * t, t3 = t2 * t;
            if (sharp) { an.p[an.np++] = pt_(shx(mixf(b.x, c.x, t)), shy(mixf(b.y, c.y, t))); continue; }
            an.p[an.np++] = pt_(shx(0.5f * (2.0f * b.x + (c.x - a.x) * t + (2.0f * a.x - 5.0f * b.x + 4.0f * c.x - d.x) * t2 + (3.0f * b.x - a.x - 3.0f * c.x + d.x) * t3)),
                                shy(0.5f * (2.0f * b.y + (c.y - a.y) * t + (2.0f * a.y - 5.0f * b.y + 4.0f * c.y - d.y) * t2 + (3.0f * b.y - a.y - 3.0f * c.y + d.y) * t3)));
        }
    }
    if (open) an.p[an.np++] = pt_(shx(p[m - 1u].x), shy(p[m - 1u].y));
    an.s[an.ns].n = (uint16_t)(an.np - an.s[an.ns].at);
    an.ns++;
}
#define SH(KIND, N, ...) { const pt_t q_[] = {__VA_ARGS__}; shape(KIND, q_, sizeof q_ / sizeof q_[0], N); }
static void blob(uint32_t kind, float x, float y, float rx, float ry, float amp, uint32_t lobes)
{
    pt_t q[8];
    uint32_t i;
    for (i = 0; i < 8u; i++) { float a = (float)i / 8.0f, r = 1.0f + amp * fm_sin_turns((float)lobes * a + a_ph * 2.0f); q[i] = pt_(x + rx * r * fm_sin_turns(a), y + ry * r * fm_sin_turns(a + 0.25f)); }
    shape(kind, q, 8, 2);
}
static void core_(float x, float y, float r, float tone) { an.cx = shx(x); an.cy = shy(y); an.cr = (r * (1.0f + 0.42f * tone) + 2.6f * a_k) * (0.35f + 0.65f * an_z); }
static void lead_(uint32_t i, float x, float y) { an.lead[i] = pt_(shx(x), shy(y)); }
static float pol(float a, float r, float *y) { *y = r * fm_sin_turns(a); return r * fm_sin_turns(a + 0.25f); }      /* a in turns, 0: to the right, down is more */
/* a hand of bone: wrist, where it points (turns), how large, how far it closes; m mirrors it */
static float an_atan(float y, float x)                 /* near enough for a drawing */
{
    float a = fm_fabsf(x) + 0.0001f, b = fm_fabsf(y), q = b < a ? b / a : a / b, v = q * (1.05f - 0.265f * q); if (b >= a) v = 1.5708f - v; if (x < 0.0f) v = 3.14159f - v; return y < 0.0f ? -v : v;
}
static uint32_t an_nth;                              /* the how manieth of its kind it is, all tracks counted: no two of a kind are the same */
static void bone_hand(float x, float y, float ang, float s, float curl, float m, float flesh, float spread, uint32_t fingers)
{
    static const float L[4] = {0.42f, 0.27f, 0.19f, 0.14f};
    uint32_t i, j;
    float an_, px, py, dx, dy;
    for (i = 0; i < fingers; i++) {
        float u = fingers > 1u ? 2.0f * (float)i / (float)(fingers - 1u) - 1.0f : 0.0f, l = 1.02f - 0.24f * u * u - 0.06f * u;
        an_ = ang + 0.062f * u * m * spread; dx = pol(ang + 0.25f, s * 0.17f * u * m, &dy); px = x + dx; py = y + dy;
        for (j = 0; j < 4u; j++) { dx = pol(an_, s * l * L[j], &dy); bn(px, py, px + dx, py + dy, j ? 2.0f : 2.4f, flesh * (1.0f - 0.12f * (float)j), flesh * (0.88f - 0.12f * (float)j), 0); px += dx; py += dy; an_ += curl * (0.019f + 0.032f * (float)j) * m; }
    }
    an_ = ang + 0.16f * m * spread; px = x; py = y;
    for (j = 0; j < 3u; j++) { dx = pol(an_, s * (0.30f - 0.06f * (float)j), &dy); bn(px, py, px + dx, py + dy, 2.4f, flesh, flesh, 0); px += dx; py += dy; an_ -= 0.045f * m; }
}
/* what grows on a head, at (x, y), to the side m: antlers, a bull's horns, a ram's, a crown of spikes */
static void horns(uint32_t kind, float x, float y, float m, float A, uint32_t f, uint32_t tip)
{
#define HN(X, Y) pt_(x + m * (X) * A, y + (Y) * A)
    pt_t t = HN(21, -19);
    uint32_t i;
    if (kind == 0u) {
        CH(2.6f, 1.4f, 0, 0, f, HN(0, 0), HN(8, -7), HN(15, -10), HN(21, -19))
        CH(1.6f, 1.6f, 0, 0, f, HN(8, -7), HN(7, -17)) CH(1.4f, 1.4f, 0, 0, f, HN(15, -10), HN(27, -11)) CH(1.3f, 1.3f, 0, 0, f, HN(15, -10), HN(14, -21))
    } else if (kind == 1u) { CH(6.4f, 0.8f, 0, 0, f | B_HORN, HN(0, 0), HN(9, 0), HN(17, -5), HN(20, -13), HN(17, -21)) t = HN(17, -21); }
    else if (kind == 2u) { CH(6.6f, 1.0f, 0, 0, f | B_HORN, HN(0, 0), HN(7, -8), HN(16, -8), HN(20, 0), HN(16, 6), HN(11, 3)) t = HN(20, 0); }
    else { for (i = 0; i < 4u; i++) { float yy, xx = pol(0.98f - 0.066f * (float)i, i & 1u ? 17.0f : 25.0f, &yy); CH(1.8f, 1.8f, 0, 0, f, HN(1, 0), HN(xx, yy)) } t = HN(24, -9); }
    if (tip < 4u) lead_(tip, t.x, t.y);
#undef HN
}
#define P_ pt_
/* The sixteen sounds of a track are one creature growing up: small and plain at the first, and with each something more grows on it.
 * gr: how far what comes with sound number from has grown, fully after n more */
static float gr(uint32_t v, uint32_t from, uint32_t n) { return v < from ? 0.0f : fm_minf(1.0f, (float)(v - from + 1u) / (float)n); }
/* ---- who lives where. T L D U: the knobs, -1..1; k: the blow; w: a slow sway ---------------------------------------- */
static void c_kick(uint32_t v, float T, float L, float U, float k, float w)      /* the shaman stamps; LENGTH: his horns, TUNE: his neck */
{
    float side = (a_hit >> 2) & 1u ? -1.0f : 1.0f, hop = -3.0f * k, nk = 6.0f * U, hx = 120.0f + 2.5f * w, hy = 38.0f - nk, A = (0.62f + 0.030f * (float)v) * (1.0f + 0.38f * L), arms = gr(v, 8, 6), wd = 0.82f + 0.014f * (float)v + 0.14f * gene(1), up = 20.0f * gene(2), kn = 14.0f * gene(3);
    uint32_t i;
#define X(x) (120.0f + side * ((x) - 120.0f))
#define Q(x, y) P_(X(x), (y) + hop)
    CH(3, 3, 13.0f * wd, 9.0f * wd, 0, Q(120, 58), Q(121, 72), Q(119, 86), Q(120, 100))
    bn(hx, hy + 14.0f + hop, X(120), 60.0f + hop, 2.6f, 5, 7, 0);
    CH(2, 2, 7, 6, 0, Q(120, 60), Q(103, 63)) CH(2, 2, 7, 6, 0, Q(120, 60), Q(138, 61))
    { pt_t e1 = P_(84, 79 + 3 * k), h1 = P_(70, 58 - 5 * k + up * 0.4f), e2 = P_(158, 73 + 4 * k), h2 = P_(170, 50 - 6 * k + up);
      CH(3, 3, 5, 3.2f, 0, Q(103, 63), Q(e1.x, e1.y), Q(h1.x, h1.y)) CH(3, 3, 5, 3.2f, 0, Q(138, 61), Q(e2.x, e2.y), Q(h2.x, h2.y))
      for (i = 0; i < 3u; i++) { float z = i == 1u ? 3.0f : 0.0f; CH(1.4f, 1.4f, 1.8f, 1.8f, 0, Q(h1.x, h1.y), Q(h1.x - 8 + 5 * (float)i, h1.y - 11 - z)) CH(1.4f, 1.4f, 1.8f, 1.8f, 0, Q(h2.x, h2.y), Q(h2.x - 4 + 6 * (float)i, h2.y - 12 - z)) } }
    if (arms > 0.0f) { SEC(2); CH(2.6f, 2.4f, 4.6f, 3, 0, Q(120, 72), Q(120 - 22 * arms, 72 + 12 * arms), Q(120 - 40 * arms, 72 + (26 + 4 * k) * arms), Q(120 - 54 * arms, 72 + (18 - 3 * k) * arms)) CH(2.6f, 2.4f, 4.6f, 3, 0, Q(120, 72), Q(120 + 23 * arms, 72 + 12 * arms), Q(120 + 42 * arms, 72 + (24 + 4 * k) * arms), Q(120 + 56 * arms, 72 + (14 - 3 * k) * arms)) }
    SEC(3);      /* some have four arms */
    CH(2.6f, 2.6f, 8, 8, 0, Q(120, 100), Q(112, 104)) CH(2.6f, 2.6f, 8, 8, 0, Q(120, 100), Q(128, 104))
    CH(3.6f, 3.6f, 8, 4, 0, Q(112, 104), Q(105, 126), Q(109, 149 - hop)) CH(2, 2, 3, 2, 0, Q(109, 149 - hop), Q(97, 152 - hop))
    CH(3.6f, 3.6f, 8, 4, 0, Q(128, 104), Q(152, 109 - 5 * k + kn), Q(146, 133 - 7 * k + 0.6f * kn)) CH(2, 2, 3, 2, 0, Q(146, 133 - 7 * k + 0.6f * kn), Q(157, 139 - 7 * k + 0.6f * kn))
    SH(S_BONE, 1, Q(108, 97), Q(120, 101), Q(132, 97), Q(127, 109), Q(120, 112), Q(113, 109))
    SH(S_BONE, 1, P_(hx - 9, hy - 10 + hop), P_(hx, hy - 12 + hop), P_(hx + 9, hy - 10 + hop), P_(hx + 8, hy - 1 + hop), P_(hx + 4, hy + 9 + hop), P_(hx + 3, hy + 15 + hop), P_(hx - 3, hy + 15 + hop), P_(hx - 4, hy + 9 + hop), P_(hx - 8, hy - 1 + hop))
    for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f; SH(S_HOLE, 1, P_(hx + m * 2.4f, hy - 4 + hop), P_(hx + m * 7, hy - 6 + hop), P_(hx + m * 6, hy - 1 + hop)) SEC(4 + i); horns(3u - v / 4u, hx + m * 5, hy - 10 + hop, m, A, 0, i ? 1u : 9u); }
    SEC(6);
    for (i = 0; i < 10u; i++) { static const uint8_t RW[5] = {20, 24, 25, 22, 16}; float m = i & 1u ? 1.0f : -1.0f, y = 64.0f + 5.4f * (float)(i / 2u) + hop, z = 0.5f * (float)RW[i / 2u] * wd; SH(S_LINE, 2, P_(120, y), P_(120 + m * z * 0.8f, y - 1.5f), P_(120 + m * z, y + 4), P_(120 + m * z * 0.45f, y + 7)) }
    SH(S_ORGAN, 2, Q(115, 88), Q(124, 87), Q(128, 92), Q(121, 96), Q(114, 95))
    core_(X(122), 74 + hop, 5, T); lead_(0, X(122), 74 + hop); lead_(2, X(152), 109 - 5 * k + kn + hop); lead_(3, hx, hy + 19 + hop);
#undef Q
#undef X
}
/* a snake's skull from the side: flat, the jaw hung far back, fangs; at (x, y), a: where it looks (turns), m -1 the other way up, z its size */
static void snake_head(float x, float y, float a, float m, float z, float gape)
{
    float fx, fy, nx, ny;
    fx = pol(a, z, &fy); nx = fy * m; ny = -fx * m;      /* forward, and up */
#define SK(F, N) P_(x + fx * (F) + nx * (N), y + fy * (F) + ny * (N))
    CH(2.6f, 1.8f, 2.2f * z, 1.4f * z, 0, SK(-6, 0), SK(-8, -3), SK(4, -5 - 5 * gape), SK(15, -5 - 9 * gape), SK(23, -3 - 11 * gape))
    CH(3.2f, 0.8f, 0, 0, B_HORN, SK(20, 0), SK(19, -4), SK(16, -8))
    if (gape > 0.45f) { CH(1.3f, 1.3f, 0, 0, B_RED, SK(9, -3 - 3 * gape), SK(24, -3 - 3 * gape), SK(31, -1 - 3 * gape)) CH(1.3f, 1.3f, 0, 0, B_RED, SK(24, -3 - 3 * gape), SK(31, -6 - 3 * gape)) }
    SH(S_BONE, 1, SK(-10, 1), SK(-8, 5), SK(-1, 7), SK(6, 7.4f), SK(12, 5.6f), SK(21, 4), SK(25, 1.4f), SK(24, -1), SK(10, -1), SK(4, -3), SK(-4, -1.4f), SK(-9, -4))
    SH(S_HOLE, 1, SK(3, 5), SK(9, 4.6f), SK(10, 2), SK(5, 0.6f))
#undef SK
}
#define NV 31u                           /* its vertebrae */
static void c_bass(uint32_t v, float T, float L, float U, float k, float w)      /* a snake: thin, ribbed, winding; its back is the wave. LENGTH: how much of it there is, TUNE: how high the head */
{
    /* fifteen of them, and each lies, hangs or stands in its own way: ten points of its back, the tail first (up to 1.11 four ways, one growing into the next: neighbours looked the same) */
    static const uint8_t WAY[15][10][2] = {{{30, 58}, {62, 38}, {88, 62}, {60, 92}, {30, 112}, {52, 138}, {92, 132}, {118, 104}, {152, 88}, {184, 84}},          /* it strikes */
        {{44, 128}, {62, 112}, {80, 124}, {92, 140}, {110, 128}, {120, 110}, {136, 118}, {146, 134}, {160, 128}, {174, 112}},      /* on the ground */
        {{52, 136}, {108, 148}, {172, 140}, {174, 116}, {122, 114}, {74, 106}, {84, 82}, {124, 78}, {144, 62}, {158, 48}},         /* a loose coil */
        {{52, 26}, {88, 18}, {126, 26}, {160, 20}, {176, 40}, {150, 62}, {112, 70}, {100, 94}, {120, 116}, {146, 128}},            /* it hangs down */
        {{50, 148}, {100, 154}, {160, 148}, {168, 132}, {112, 136}, {78, 128}, {104, 112}, {124, 88}, {116, 58}, {132, 32}},       /* a cobra on its guard */
        {{26, 148}, {36, 104}, {62, 58}, {104, 34}, {148, 42}, {172, 78}, {160, 116}, {124, 124}, {108, 100}, {128, 82}},          /* an arch, curling in */
        {{18, 112}, {44, 138}, {92, 126}, {138, 150}, {200, 142}, {206, 108}, {158, 100}, {108, 98}, {94, 56}, {128, 28}},         /* the great one */
        {{36, 84}, {60, 132}, {122, 148}, {182, 126}, {194, 76}, {154, 36}, {100, 34}, {70, 72}, {96, 108}, {138, 92}},            /* SWAMP GOD: a whirl, the head in its middle */
        {{150, 36}, {186, 62}, {190, 100}, {160, 134}, {112, 142}, {66, 122}, {50, 82}, {68, 46}, {104, 28}, {138, 30}},           /* SOUL EATER: it has its own tail */
        {{118, 152}, {146, 140}, {150, 122}, {104, 112}, {84, 98}, {112, 84}, {150, 74}, {144, 54}, {104, 46}, {118, 24}},         /* BLACK SMOKE: straight up, as smoke goes */
        {{120, 152}, {92, 142}, {84, 118}, {108, 102}, {144, 94}, {168, 72}, {160, 50}, {150, 42}, {160, 34}, {178, 30}},          /* two heads */
        {{40, 60}, {66, 100}, {88, 56}, {108, 104}, {130, 58}, {148, 104}, {166, 64}, {176, 84}, {186, 72}, {198, 66}},            /* it rattles */
        {{34, 120}, {84, 132}, {136, 112}, {150, 72}, {116, 48}, {84, 74}, {104, 114}, {154, 130}, {188, 104}, {182, 66}},         /* a knot */
        {{84, 150}, {60, 120}, {46, 84}, {64, 50}, {100, 48}, {120, 78}, {138, 50}, {170, 46}, {194, 74}, {186, 108}},             /* two arches */
        {{120, 84}, {92, 54}, {54, 56}, {40, 86}, {62, 116}, {98, 110}, {130, 76}, {164, 54}, {198, 76}, {190, 108}}};             /* without an end */
    static const struct { uint8_t fat, hood, rib, head; } HOW[15] = {{100, 0, 0, 130}, {72, 0, 0, 105}, {90, 0, 0, 120}, {105, 0, 2, 125}, {78, 150, 0, 120}, {120, 0, 1, 120}, {100, 60, 0, 135}, {128, 0, 0, 145}, {84, 0, 2, 125}, {62, 0, 0, 110}, {92, 0, 0, 115}, {64, 0, 0, 105}, {86, 0, 2, 120}, {104, 0, 1, 115}, {80, 0, 0, 115}};      /* hundredths; rib 1: long and bare, no skin; 2: thorns, only on the outside */
    const uint32_t me = an_nth % 15u; float x[NV], y[NV], gape = 0.25f + 0.75f * k, two = me == 10u ? 1.0f : 0.0f, hood = 0.01f * (float)HOW[me].hood; const uint32_t rib = HOW[me].rib;
    uint32_t i, j;
    pt_t c[10]; (void)v;
    for (i = 0; i < 10u; i++) c[i] = P_((float)WAY[me][i][0], (float)WAY[me][i][1] - (i > 6u ? (float)(i - 6u) * 4.0f * U : 0.0f) + (i > 7u ? 2.0f * w - 3.0f * k : 0.0f));
    for (i = 0; i < NV; i++) {
        float u = (0.13f - 0.13f * over(L) + 0.22f * over(-L)), q, t, t2, t3;
        pt_t A, B, C, D;
        u += (1.0f - u) * (float)i / (float)(NV - 1u); q = u * 9.0f; j = (uint32_t)q; if (j > 8u) j = 8u;
        t = q - (float)j; t2 = t * t; t3 = t2 * t;
        A = c[j ? j - 1u : 0u]; B = c[j]; C = c[j + 1u]; D = c[j < 8u ? j + 2u : 9u];
        x[i] = 0.5f * (2 * B.x + (C.x - A.x) * t + (2 * A.x - 5 * B.x + 4 * C.x - D.x) * t2 + (3 * B.x - A.x - 3 * C.x + D.x) * t3);
        y[i] = 0.5f * (2 * B.y + (C.y - A.y) * t + (2 * A.y - 5 * B.y + 4 * C.y - D.y) * t2 + (3 * B.y - A.y - 3 * C.y + D.y) * t3) + 6.0f * awave(0, i * 3u) * (1.0f - u);
    }
    for (i = 1; i < NV; i++) {
        float u = (float)i / (float)(NV - 1u), nk = fm_maxf(0.0f, 1.0f - fm_fabsf(u - 0.86f) * 8.0f), rad = 1.5f + (8.6f + 1.6f * gene(1)) * fm_sin_turns(0.43f * u + 0.03f) * 0.01f * (float)HOW[me].fat + hood * nk * (10.0f + 5.0f * k), dx = x[i] - x[i - 1u], dy = y[i] - y[i - 1u], l = 1.0f / fm_maxf(0.5f, fm_sqrtf(dx * dx + dy * dy)), rb = rad * 0.92f;
        dx *= l; dy *= l;
        SEC(1);  an.cb = i;
        bn(x[i - 1u], y[i - 1u], x[i], y[i], 2.3f, rib == 1u ? 0.0f : rad, rib == 1u ? 0.0f : rad, 0);
        if (i > 2u && i < NV - 1u) for (j = 0; j < 2u; j++) {      /* a pair of ribs on each, swept back */
            if (rib == 2u) { if (j && (i & 1u)) bn(x[i], y[i], x[i] + (dy * 1.5f - dx * 0.5f) * rad, y[i] + (-dx * 1.5f - dy * 0.5f) * rad, 3.0f, 0, 0, B_HORN); if (j) continue; }
            float m = j ? 1.0f : -1.0f, bx = x[i] - dx * rb * 0.16f - dy * m * rb * 0.60f, by = y[i] - dy * rb * 0.16f + dx * m * rb * 0.60f;
            SEC(2 + j); an.cb = 2u * i;
            bn(x[i], y[i], bx, by, 1.3f, 0, 0, 0); bn(bx, by, x[i] - dx * rb * 0.62f - dy * m * rb * 0.94f, y[i] - dy * rb * 0.62f + dx * m * rb * 0.94f, 1.3f, 0, 0, u > 0.25f ? 0u : (uint32_t)B_VEIN);
        }
        if (i == 3u) lead_(1, x[i], y[i]);
        if (i == 11u) lead_(2, x[i] - dy * rad, y[i] + dx * rad);
        if (i == 17u) { core_(x[i], y[i], 5.0f, T); lead_(0, x[i], y[i]); }
    }
    {   float hx = x[NV - 1u], hy = y[NV - 1u], dx = hx - x[NV - 5u], dy = hy - y[NV - 5u], a = 0.1591549f * an_atan(dy, dx), m = dx < 0.0f ? -1.0f : 1.0f, g = m > 0.0f ? 0.0f : 0.5f, f_, n_;
        SEC(4); a -= g; a -= fm_floorf(a + 0.5f); a = g + 0.55f * a + (0.01f * w - 0.02f * U) * m; f_ = pol(a, 5, &n_);      /* it looks where its neck leads, though not as steeply */
        snake_head(hx + f_, hy + n_, a, m, 0.01f * (float)HOW[me].head, gape);
        lead_(3, hx, hy); }
    if (two > 0.0f) {                                /* and at last a second head, out of its neck */
        float X = x[NV - 8u], Y = y[NV - 8u], px = X, py = Y;
        SEC(5);
        for (i = 1; i < 7u; i++) { float t = (float)i / 6.0f, X1 = X - two * (44.0f * t), Y1 = Y - two * (30.0f * t * t + 10.0f * fm_sin_turns(0.5f * t)) - 2.0f * w * t; bn(px, py, X1, Y1, 2.6f, 9.0f * two, 7.5f * two, 0); if (i < 6u) { bn(X1, Y1, X1 + 3 * two, Y1 - 5 * two, 1.2f, 0, 0, 0); bn(X1, Y1, X1 + 5 * two, Y1 + 4 * two, 1.2f, 0, 0, 0); } px = X1; py = Y1; }
        SEC(6);
        snake_head(px - 5 * two, py, 0.49f, -1, 1.12f * two, gape);
    }
}
static void c_hat(uint32_t v, float T, float L, float U, float k, float w)      /* the moth: LENGTH: the tails of its wings, TUNE: its feelers */
{
    float fl = 0.90f + 0.07f * w - 0.24f * k, tl = 16.0f * over(L), s = 0.93f + 0.12f * gene(1), hs = 0.86f + 0.24f * gene(2), A = (0.75f + 0.02f * (float)v) * (1.0f + 0.42f * U), tip = 8.0f * gene(3), fe = gr(v, 5, 6);
    static const uint8_t KIN[12] = {1, 6, 0, 4, 2, 7, 5, 3, 6, 4, 1, 5};
    uint32_t i, j, kin = KIN[an_nth % 12u], pat = an_nth & 3u, late = an_nth > 7u;      /* .. a wasp, a hawk moth with a skull on its back, a moon moth, one that sits with its wings shut */
              /* a dragonfly, a moth, a swallowtail, one with ragged wings */
    static const uint8_t FW[8][9][2] = {{{5, 60}, {26, 38}, {58, 20}, {86, 14}, {90, 24}, {80, 48}, {62, 68}, {34, 76}, {8, 72}}, {{5, 60}, {30, 45}, {64, 34}, {92, 31}, {101, 38}, {92, 48}, {64, 55}, {32, 64}, {8, 68}},
                                       {{5, 60}, {18, 38}, {38, 22}, {64, 16}, {74, 23}, {68, 43}, {56, 62}, {32, 76}, {8, 72}}, {{5, 60}, {22, 44}, {50, 14}, {72, 22}, {94, 18}, {74, 42}, {78, 64}, {42, 66}, {8, 72}},
        {{5, 60}, {28, 46}, {66, 38}, {100, 44}, {108, 52}, {88, 62}, {58, 70}, {30, 74}, {8, 72}}, {{5, 60}, {24, 40}, {54, 26}, {84, 28}, {88, 36}, {70, 50}, {52, 62}, {30, 72}, {8, 72}}, {{5, 60}, {20, 62}, {46, 78}, {68, 106}, {72, 124}, {58, 122}, {38, 104}, {18, 86}, {7, 72}}, {{5, 52}, {30, 70}, {58, 100}, {80, 130}, {72, 138}, {48, 134}, {28, 126}, {12, 114}, {4, 90}}},
                        HW[8][9][2] = {{{7, 74}, {34, 80}, {56, 84}, {64, 100}, {56, 114}, {46, 122}, {38, 115}, {22, 104}, {9, 88}}, {{7, 72}, {34, 74}, {66, 82}, {90, 96}, {92, 106}, {82, 108}, {56, 98}, {30, 90}, {9, 82}},
                                       {{7, 74}, {32, 78}, {52, 86}, {56, 104}, {48, 118}, {52, 140}, {40, 124}, {24, 110}, {9, 90}}, {{7, 74}, {36, 76}, {62, 78}, {52, 94}, {66, 112}, {42, 108}, {40, 128}, {20, 104}, {9, 88}},
        {{7, 74}, {30, 76}, {54, 80}, {62, 90}, {50, 100}, {34, 104}, {24, 100}, {14, 94}, {9, 86}}, {{7, 74}, {26, 80}, {40, 92}, {38, 112}, {50, 134}, {46, 150}, {32, 134}, {20, 112}, {9, 90}}, {{7, 74}, {16, 84}, {30, 98}, {40, 114}, {38, 122}, {28, 118}, {18, 104}, {10, 92}, {8, 84}}, {{4, 92}, {14, 106}, {28, 120}, {38, 130}, {30, 136}, {20, 136}, {12, 132}, {6, 124}, {4, 110}}};
    if (kin == 1u) hs = 0.9f + 0.1f * gene(2);
    if (kin > 3u) { s = late ? 0.84f : 1.0f; hs = late ? 1.12f : 0.96f; }
    if (kin == 4u) { SEC(8); SH(S_BONE, 1, P_(111, 58), P_(120, 54), P_(129, 58), P_(128, 68), P_(124, 73), P_(123, 79), P_(117, 79), P_(116, 73), P_(112, 68)) SH(S_HOLE, 1, P_(113, 64), P_(118, 65), P_(116, 69)) SH(S_HOLE, 1, P_(127, 64), P_(122, 65), P_(124, 69)) SEC(0); }
    if (kin == 6u) { SEC(8); for (i = 0; i < 5u; i++) { float y0 = 84.0f + 11.0f * (float)i, z = 9.0f - 1.4f * (float)i + 2 * k; bn(120 - z, y0, 120 + z, y0, 3.4f, 5, 5, 0); } bn(120, 134, 120, 152 + 8 * L, 3.6f, 0, 0, B_HORN); for (i = 0; i < 6u; i++) { float m_ = i & 1u ? 1.0f : -1.0f, y0 = 62.0f + 6.0f * (float)(i / 2u); CH(1.8f, 1.2f, 0, 0, 0, P_(120 + m_ * 6, y0), P_(120 + m_ * (24 + 4 * (float)(i / 2u)), y0 - 8 + 9 * (float)(i / 2u)), P_(120 + m_ * (30 + 5 * (float)(i / 2u)), y0 + 12 + 10 * (float)(i / 2u))) } SEC(0); }
    CH(3, 3, 5, 7, 0, P_(120, 48), P_(120, 58)) CH(4, 4, 9, 8, 0, P_(120, 58), P_(120, 76)) CH(3, 3, 8, 2.5f, 0, P_(120, 78), P_(120, 96), P_(121, 112), P_(120, 126 + 6 * L))
    for (i = 0; i < 2u; i++) {
        float m = i ? 1.0f : -1.0f;
#define F_(X, Y) P_(120 + m * (X) * fl * s, 65 + ((Y) - 65) * s + (1 - fl) * (X) * 0.18f)
#define H_(X, Y) P_(120 + m * (X) * fl * hs, 78 + ((Y) - 78) * hs + (1 - fl) * (X) * 0.18f)
        pt_t q[9];
        for (j = 0; j < 9u; j++) q[j] = F_((float)FW[kin][j][0], (float)FW[kin][j][1] - (j > 1u && j < 5u ? tip * 0.5f : 0.0f));
        shape(S_BODY, q, 9, kin == 3u ? 18u : 2u);
        for (j = 0; j < 9u; j++) q[j] = H_((float)HW[kin][j][0] + (kin == 1u && j > 1u && j < 7u ? 8.0f * L : 0.0f), (float)HW[kin][j][1] + (kin == 1u ? 0.0f : j == 5u ? tl + 4.0f * L : j == 4u || j == 6u ? 0.3f * tl : 0.0f));
        shape(S_BODY, q, 9, kin == 3u ? 18u : 2u);
        for (j = 3; j < 8u; j++) { pt_t a = F_(6, 65), b = F_((float)FW[kin][j][0] * 0.97f, (float)FW[kin][j][1] - (j < 5u ? tip * 0.4f : 0.0f)); bn(a.x, a.y, b.x, b.y, 1.3f, 0, 0, B_VEIN); }
        for (j = 2; j < 8u; j++) { pt_t a = H_(7, 78), b = H_((float)HW[kin][j][0] * 0.96f, (float)HW[kin][j][1] + (j == 5u && kin != 1u ? tl : 0.0f)); bn(a.x, a.y, b.x, b.y, 1.3f, 0, 0, B_VEIN); }
        if (pat == 1u) for (j = 0; j < 3u; j++) { pt_t a = F_(0.36f * (float)(FW[kin][2][0] + FW[kin][6][0]) + 15.0f * (float)j - 8, 0.5f * (float)(FW[kin][2][1] + FW[kin][6][1]) - 3.0f * (float)j); blob(S_ORGAN, a.x, a.y, (7.0f - 1.8f * (float)j) * fl, 7.0f - 1.8f * (float)j, 0.1f, 3); }
        else if (pat == 2u) for (j = 1; j < 4u; j++) { float g = 0.25f * (float)j + 0.12f; pt_t a = F_(g * (float)FW[kin][2][0], 65 + g * ((float)FW[kin][2][1] - 65)), b = F_(g * (float)FW[kin][4][0] * 1.05f, 65 + g * ((float)FW[kin][4][1] - 65)), d = F_(g * (float)FW[kin][6][0], 65 + g * ((float)FW[kin][6][1] - 65)); SH(S_LINE, 2, a, b, d) }      /* bars across */
        else if (pat == 3u) { pt_t a = F_(0.62f * (float)FW[kin][3][0], 65 + 0.62f * ((float)FW[kin][3][1] - 63)); SH(S_HOLE, 1, P_(a.x - 6, a.y - 4), P_(a.x + 5, a.y - 5), P_(a.x + 7, a.y + 3), P_(a.x - 3, a.y + 5)) }      /* a hole eaten into it */
        else { pt_t a = F_(56, 42), b = H_(40, 98); if (kin > 3u) { a = F_(0.58f * (float)(FW[kin][2][0] + FW[kin][6][0]) * 0.9f, 0.5f * (float)(FW[kin][2][1] + FW[kin][6][1])); b = H_(0.5f * (float)(HW[kin][2][0] + HW[kin][6][0]), 0.5f * (float)(HW[kin][2][1] + HW[kin][6][1])); } float z = kin == 1u ? 0.45f : 1.0f; blob(S_ORGAN, a.x, a.y, 9 * fl * z, 9 * z, 0.1f, 3); blob(S_ORGAN, b.x, b.y, 6 * fl * z, 6 * z, 0.1f, 3); }
#define N_(X, Y) P_(120 + m * (3 + (X) * A), 46 + (Y) * A)
        CH(1.4f, 1.4f, 0, 0, 0, N_(0, 0), N_(7, -12), N_(16, -21), N_(24, -25))
        SEC(2 + 2 * i);
        if (fe > 0.0f) for (j = 1; j < 5u; j++) { static const int8_t V[5][2] = {{0, 0}, {5, -8}, {10, -15}, {15, -20}, {20, -23}}; pt_t a = N_((float)V[j][0], (float)V[j][1]); bn(a.x, a.y, a.x + m * 5 * fe, a.y + fe, 1.2f, 0, 0, 0); bn(a.x, a.y, a.x - m * 2 * fe, a.y - 5 * fe, 1.2f, 0, 0, 0); }
        SEC(3 + 2 * i);
        if (i) { pt_t a = N_(24, -25), b = kin == 1u ? H_(90 + 8 * L, 104) : H_((float)HW[kin][5][0], (float)HW[kin][5][1] + tl); lead_(3, a.x, a.y); lead_(1, b.x, b.y); } else { pt_t a = F_((float)FW[kin][6][0] * 0.85f, (float)FW[kin][6][1] - 5); lead_(2, a.x, a.y); }
#undef N_
#undef H_
#undef F_
    }
    core_(120, 67, 4.2f, T); lead_(0, 120, 67);
}
static void c_clap(uint32_t v, float T, float L, float U, float k, float w)      /* the hand: it shuts at a blow. LENGTH: its fingers, TUNE: how wide it spreads */
{
    uint32_t i, j, n = v < 5u ? 3u : v < 11u ? 4u : 5u;     /* it gets more fingers */
    float th = gr(v, 11, 4), cl = gr(v, 7, 5), S = 1.0f + 0.32f * U, G = 1.0f + 0.24f * L, dx, dy;
    for (i = 0; i < n; i++) {
        static const float SEG[3] = {0.46f, 0.31f, 0.23f};
        float u = 2.0f * (float)i / (float)(n - 1u) - 1.0f, a = 0.75f + 0.064f * u * S, len = (51.0f - 10.0f * u * u - 1.5f * u) * (0.94f + 0.14f * gene(i + 1u)), px = 120.0f + 20.0f * u, py = 78.0f + 6.0f * u * u, bend = (0.010f + 0.034f * k) * (u < 0.0f ? 1.0f : -1.0f) + 0.008f * w * (i & 1u ? 1.0f : -1.0f);
        SEC(1 + i);
        if (n == 3u) len *= 1.16f;
        bn(120.0f + 7.0f * u, 118, px, py, 3, 9, n == 5u ? 6.2f : 7.5f, 0);
        for (j = 0; j < 3u; j++) { float r = (n == 5u ? 5.6f : 7.0f) - (float)j; dx = pol(a, len * G * SEG[j], &dy); bn(px, py, px + dx, py + dy, 3.0f - 0.3f * (float)j, r, r - 1.0f, 0); px += dx; py += dy; a += bend; }
        if (cl > 0.0f) { dx = pol(a, 10 * cl, &dy); bn(px, py, px + dx, py + dy, 1.6f, 0, 0, 0); }      /* .. and claws */
        SH(S_LINE, 3, P_(120 + 4 * u, 150), P_(120 + 9 * u, 116), P_(120 + 20 * u + 3, 86), P_(120 + 24 * u + 2.5f, 66))
        if (i == 1u) lead_(1, px, py);
        if (i == n - 1u) lead_(3, px, py);
    }
    for (i = 0; i < (th > 0.0f ? 2u : 1u); i++) { float m = i ? -1.0f : 1.0f, g = i ? th : 1.0f, px = 120 - 12 * m, py = 122, a = 0.099f - 0.032f * U; for (j = 0; j < 3u; j++) { dx = -m * pol(a, (22.0f - 4.0f * (float)j) * g, &dy); dy = -dy; if (!j) SEC(8 + i); bn(px, py, px + dx, py + dy, 3.2f, (8.0f - (float)j) * g, (7.0f - (float)j) * g, 0); px += dx; py += dy; a += 0.054f + 0.018f * k; } }      /* .. and a second thumb */
    SEC(10);
    bn(113, 126, 111, 162, 3.4f, 11, 9, 0); bn(127, 126, 130, 162, 3.4f, 11, 9, 0);
    bn(112, 96, 116, 118, 0, 14, 12, B_FLESH); bn(130, 96, 125, 118, 0, 14, 12, B_FLESH);
    blob(S_ORGAN, 120, 104, 15, 12, 0.08f, 3);
    core_(120, 104, 6, T); lead_(0, 120, 104); lead_(2, 98, 116);
}
static void c_perc(uint32_t v, float T, float L, float U, float k, float w)      /* a spider from above: its legs strike. LENGTH: its legs, TUNE: how it stands on them */
{
    static const int8_t LG[4][5][2] = {{{6, -9}, {22, -32}, {31, -42}, {41, -58}, {36, -76}}, {{9, -5}, {35, -25}, {47, -31}, {68, -33}, {86, -22}},      /* hip, knee, shin, heel, tip */
                                       {{9, 2}, {30, 5}, {40, 9}, {56, 24}, {66, 40}}, {{6, 7}, {28, 18}, {38, 27}, {50, 52}, {52, 76}}};
    static const struct { uint8_t lx, ly, body, thick; int8_t lift, front; } HOW[7] = {{100, 100, 100, 100, 0, 0}, {58, 128, 92, 80, -6, 0}, {124, 62, 120, 125, 6, 0}, {112, 112, 52, 62, 26, 0}, {94, 88, 132, 180, 0, 0}, {104, 96, 100, 110, 0, 34}, {52, 60, 84, 100, 16, 0}};      /* at rest; it hangs; a crab; long legs, hardly a body; a fat one; it threatens; dead, its legs drawn in */
    const uint32_t me = an_nth % 7u; const float tk = 0.01f * (float)HOW[me].thick;
    float e = (float)v / 15.0f, A = (0.72f + 0.30f * e) * (1.0f + 0.20f * L), cy = 74.0f - 5.0f * U + 3.0f * k, rx = 13.0f + 12.0f * e + 3.0f * gene(1), ry = 17.0f + 13.0f * e, ay = cy + 11.0f + ry, hair = gr(v, 3, 8), mark = gr(v, 5, 6), sp = me == 2u || me == 4u ? 1.0f : 0.0f, sx = (1.0f - 0.14f * U) * 0.01f * (float)HOW[me].lx, sy = (1.0f + 0.16f * U) * 0.01f * (float)HOW[me].ly;
    rx *= 0.01f * (float)HOW[me].body; ry *= 0.01f * (float)HOW[me].body; ay = cy + 11.0f + ry;
    if (me == 1u) { SEC(14); bn(120, ay + ry, 120, ay + ry + 26, 1.0f, 0, 0, B_VEIN); }
    uint32_t i, j;
#define A_(X, Y) P_(120 + rx * (X), ay + ry * (Y))
    for (i = 0; i < 8u; i++) {
        float m = i & 1u ? 1.0f : -1.0f, hit = ((a_hit + i) % 4u) == 0u ? k : 0.0f, le = A * (0.94f + 0.12f * gene(2u + i / 2u));
        pt_t q[5];
        for (j = 0; j < 5u; j++) { float g = j ? le : 1.0f, d = j > 2u ? hit * (float)(j - 2u) : 0.0f; q[j] = P_(120 + m * (float)LG[i / 2u][j][0] * g * sx * (1.0f - 0.07f * d) + (j > 2u ? w * 0.8f : 0.0f), cy + (float)LG[i / 2u][j][1] * g * sy + 5.0f * d - (j == 1u || j == 2u ? (float)HOW[me].lift : 0.0f) - (i < 4u && j ? (float)HOW[me].front * 0.25f * (float)j * (i < 2u ? 1.0f : 0.4f) : 0.0f)); }
        SEC(1 + i);
        bn(q[0].x, q[0].y, q[1].x, q[1].y, 3.2f * tk, 4.4f * tk, 3.8f * tk, 0); bn(q[1].x, q[1].y, q[2].x, q[2].y, 2.6f * tk, 3.6f * tk, 3.2f * tk, 0); bn(q[2].x, q[2].y, q[3].x, q[3].y, 2.4f * tk, 3.2f * tk, 2.2f * tk, 0); bn(q[3].x, q[3].y, q[4].x, q[4].y, 2.6f, 2.0f, 1.0f, B_HORN);
        if (hair > 0.0f) for (j = 0; j < 4u; j++) {   /* bristles */
            uint32_t a = 1u + j / 2u; float t = j & 1u ? 0.75f : 0.3f, X = mixf(q[a].x, q[a + 1u].x, t), Y = mixf(q[a].y, q[a + 1u].y, t), dx = q[a + 1u].x - q[a].x, dy = q[a + 1u].y - q[a].y, l = 6.5f * hair / fm_maxf(1.0f, fm_sqrtf(dx * dx + dy * dy));
            bn(X, Y, X + (dy * m + 0.5f * dx) * l, Y + (-dx * m + 0.5f * dy) * l, 1.2f, 0, 0, B_VEIN);
        }
        if (i == 3u) lead_(1, q[4].x, q[4].y);
        if (i == 7u) lead_(3, q[1].x, q[1].y);
    }
    SEC(9);
    SH(S_BODY, 2, P_(120, cy - 15), P_(127, cy - 13), P_(131, cy - 4), P_(129, cy + 7), P_(123, cy + 12), P_(117, cy + 12), P_(111, cy + 7), P_(109, cy - 4), P_(113, cy - 13))      /* the shield */
    for (i = 0; i < 6u; i++) { float yy, xx = pol(0.09f + (float)i * 0.164f, 9, &yy); SH(S_LINE, 1, P_(120 + 0.3f * xx, cy + 0.3f * yy), P_(120 + 0.95f * xx, cy + yy)) }
    SH(S_BODY, 2, A_(0, -1), A_(0.62f, -0.82f), A_(1, -0.1f), A_(0.86f, 0.55f), A_(0.3f, 1), A_(-0.3f, 1), A_(-0.86f, 0.55f), A_(-1, -0.1f), A_(-0.62f, -0.82f))      /* .. and the sack behind it */
    SH(S_LINE, 3, A_(0, -0.92f), A_(0.06f, -0.5f), A_(-0.05f, 0), A_(0.04f, 0.5f), A_(0, 0.9f))      /* the heart of a spider is a tube along its back */
    for (i = 0; i < 2u; i++) {
        float m = i ? 1.0f : -1.0f, o = 1.0f - k;
        SEC(10 + i);
        CH(4.4f, 3.4f, 2.6f, 2.2f, 0, P_(120 + m * 4, cy - 14), P_(120 + m * 5, cy - 22)) CH(3.4f, 0.8f, 0, 0, B_HORN, P_(120 + m * 5, cy - 22), P_(120 + m * (5 + 2 * o), cy - 27), P_(120 + m * (1 + 2 * o), cy - 32))      /* fangs */
        CH(2.0f, 1.8f, 2, 1.4f, 0, P_(120 + m * 8, cy - 12), P_(120 + m * 15, cy - 23), P_(120 + m * 13, cy - 33 - 2 * k))
        blob(S_ORGAN, 120 + m * 0.5f * rx, ay - 0.42f * ry, 0.20f * rx, 0.22f * ry, 0.08f, 3);
        CH(2.4f, 1.0f, 0, 0, B_HORN, A_(m * 0.16f, 0.98f), P_(120 + m * (0.24f * rx + 1), ay + ry + 6))      /* where the thread comes out */
        if (mark > 0.0f) for (j = 0; j < 3u; j++) { float y = -0.15f + 0.33f * (float)j; SH(S_LINE, 1, A_(0, y - 0.12f), A_(m * 0.42f * mark, y + 0.10f), A_(m * (0.78f - 0.12f * (float)j) * mark, y - 0.02f)) }
        if (sp > 0.0f) { SEC(12 + i);                 /* and in the end horns, as the horned weavers have */
            CH(5.4f, 1.0f, 3 * sp, 1, B_HORN, A_(m * 0.86f, 0.45f), P_(120 + m * (0.86f * rx + 16 * sp), ay + 0.45f * ry + 3 * sp), P_(120 + m * (0.86f * rx + 29 * sp), ay + 0.45f * ry + 14 * sp), P_(120 + m * (0.86f * rx + 33 * sp), ay + 0.45f * ry + 29 * sp))
            CH(4.0f, 1.0f, 2 * sp, 1, B_HORN, A_(m * 0.94f, -0.3f), P_(120 + m * (0.94f * rx + 8 * sp), ay - 0.3f * ry - 3 * sp), P_(120 + m * (0.94f * rx + 14 * sp), ay - 0.3f * ry - 10 * sp)) }
    }
    SEC(14);
    { float px = 120, py = ay + ry + 3; for (i = 1; i < 7u; i++) { float X = 120 + 3.0f * awave(0, i * 9u), Y = mixf(ay + ry + 3, 159, (float)i / 6.0f); if (Y > py) bn(px, py, X, Y, 1.2f, 0, 0, B_VEIN); px = X; py = Y; } }      /* the thread */
    core_(120, ay, 5.4f, T); lead_(0, 120, ay); lead_(2, 120 - 0.8f * rx, ay + 0.5f * ry);
#undef A_
}
static void c_acid(uint32_t v, float T, float L, float U, float k, float w)      /* the mask between two hands: it sings. LENGTH: its chin, TUNE: how far the hands are */
{
    float G = 11.0f * L, e = 5.0f + 5.0f * k + 3.0f * T, off = 60.0f + 7.0f * U - 6.0f * k, wd = 0.90f + 0.014f * (float)v + 0.06f * gene(1), br = 7.0f * gene(5) * gene(5), cw = gr(v, 3, 5), hr = gr(v, 8, 6);
    uint32_t i, j;
#define M_(X, Y) P_(120 + m * (X) * wd, (Y))
    { float m = 1; SH(S_BODY, 2, M_(0, 9 - br), M_(19, 17), M_(27 - br, 44), M_(22, 80 + 0.4f * G), M_(11, 112 + G), M_(0, 120 + G), M_(-11, 112 + G), M_(-22, 80 + 0.4f * G), M_(-27 + br, 44), M_(-19, 17)) }
    CH(3, 3, 7, 9, 0, P_(120, 124 + G), P_(120, 140 + 0.5f * G), P_(120, 160))
    for (i = 0; i < 2u; i++) {
        float m = i ? 1.0f : -1.0f, hx = 120.0f + m * off;
        SH(S_EYE, 2, M_(6, 55), M_(14, 50), M_(23 - 0.6f * br, 51), M_(20 - 0.5f * br, 57), M_(12, 59))
        SH(S_LINE, 4, M_(2, 22), M_(3, 48), M_(5, 74), M_(10, 82)) SH(S_LINE, 4, M_(6, 43), M_(15, 40), M_(25 - br, 44)) SH(S_LINE, 4, M_(23 - 0.6f * br, 64), M_(17, 80), M_(14, 96 + 0.6f * G))
        for (j = 0; j < 3u; j++) SH(S_LINE, 3, M_(4, 18 + 7 * (float)j), M_(12, 21 + 6 * (float)j), M_(19 + (float)j - 0.5f * br, 27 + 4 * (float)j))
        if (hr > 0.0f) { SEC(2 + 4 * i); horns(v < 12u ? 2u : 1u, 120 + m * 14 * wd, 19, m, 0.9f * hr, 0, 9); }
        if (cw > 0.0f && v < 12u) { SEC(3 + 4 * i); for (j = 0; j < 4u; j++) { float yy, xx = pol(0.985f - 0.06f * (float)j, 1, &yy); bn(120 + m * 33 * xx * wd, 46 + 38 * yy, 120 + m * mixf(33, j & 1u ? 45 : 52, cw) * xx * wd, 46 + mixf(38, j & 1u ? 46 : 54, cw) * yy, 1.7f, 0, 0, 0); } }
        SEC(4 + 4 * i);
        bone_hand(hx, 94, 0.75f + m * 0.01f, 42, 0.4f + 1.2f * k + 0.18f * w, -m, 3.4f, 0.85f + 0.4f * gene(2), 4);
        bn(hx - 3, 98, hx - 3 + m * 2, 150, 2.6f, 5, 5, 0); bn(hx + 3, 98, hx + 4 + m * 2, 150, 2.6f, 5, 5, 0);
        if (i) lead_(3, hx, 102); else lead_(2, 120 - 22 * wd, 34);
    }
    blob(S_ORGAN, 120, 98 + 0.7f * G, 11, 4 + e, 0.05f, 2);
    core_(120, 98 + 0.7f * G, 3.4f + 0.3f * e, 0.4f * T); lead_(0, 120, 98 + 0.7f * G); lead_(1, 124, 117 + G);
#undef M_
}
/* threads in the ground: they fork at every knot, and dirt feeds them */
static void root_(float x, float y, float a, float len, uint32_t n, uint32_t forks, uint32_t s)
{
    uint32_t i;
    len *= 1.0f + 0.22f * an.dirt;
    for (i = 0; i < n; i++) {
        float dy, dx = pol(a, len * (0.7f + 0.6f * eh(s + i)), &dy), X = x + dx, Y = fm_clampf(y + 0.7f * dy, 128.0f, 159.0f);
        bn(x, y, X, Y, 1.2f, 0, 0, i || !forks ? B_VEIN : 0u);
        if (forks) root_(X, Y, a + (eh(s * 3u + i) > 0.5f ? 0.09f : -0.09f), len * 0.62f, 2, forks - 1u, s * 5u + i + 1u);
        x = X; y = Y; a += (eh(s + i * 7u + 1u) - 0.5f) * 0.13f;
    }
}
static float pw(float a, float b) { return a <= 0.0001f ? 0.0f : fm_expf(FM_LN2 * b * fm_log2f(a)); }
/* a mushroom cut through: the flesh of its cap, the gills under it like ribs, a stem of fibres, a ragged ring, the sheath it came out of.
 * m: a toadstool, a pointed cap, a funnel, an ink cap that runs; z its size, lean how far it bends; u -1..1 runs across the cap */
static void fungus(uint32_t m, float x, float base, float top, float z, float wd, float lean, uint32_t s, float k)
{
    static const float HW[4] = {60, 41, 58, 29};
    float cx = x + lean, hw = HW[m] * wd * z, tilt = lean * 0.35f + 3.0f * z * (eh(s) - 0.5f), y0, sy_[2][11], st = (m == 3u ? 5.5f : m == 1u ? 4.6f : 8.0f) * z, stem;
    uint32_t sec = an.sec, i, big = z > 0.7f, ng = big ? 15u : 7u;
    pt_t q[24];
#define TOP_(A) (m == 0u ? 41.0f * pw(A, 2.2f) : m == 1u ? 52.0f * pw(A, 1.75f) - 10.0f * fm_expf(-60.0f * (A) * (A)) : m == 2u ? 20.0f - 26.0f * pw(A, 1.5f) + 40.0f * over((A) - 0.84f) : 60.0f * pw(A, 4.0f))
#define UND_(A) (m == 0u ? 19.0f + 24.0f * pw(A, 1.8f) : m == 1u ? 18.0f + 36.0f * pw(A, 1.6f) : m == 2u ? 35.0f - 33.0f * pw(A, 1.2f) : 15.0f + 47.0f * (A) * (A))
#define EDGE_(U, I) (tilt * (U) + z * 2.4f * fm_sin_turns(0.21f * (float)(I) + eh(s + 5u)) * (0.35f + 0.65f * (U) * (U)))      /* nothing that grows is even */
    for (i = 0; i < 11u; i++) {
        float u = (float)i * 0.2f - 1.0f, a = fm_fabsf(u), X = cx + hw * (u + 0.05f * u * (1.0f - a) * 4.0f);
        sy_[0][i] = top + z * TOP_(a) + EDGE_(u, i); sy_[1][i] = top + z * UND_(a) + EDGE_(u, i);
        q[i] = P_(X, sy_[0][i]); q[21u - i] = P_(X * 0.985f + cx * 0.015f, fm_maxf(sy_[1][i], sy_[0][i] + 2.5f * z));
    }
    shape(S_BODY, q, 22, 1);
    y0 = top + z * UND_(0.0f); stem = base - y0;
    for (i = 0; i < ng; i++) {                       /* the gills */
        float u = (2.0f * (float)i / (float)(ng - 1u) - 1.0f) * 0.90f, a = fm_fabsf(u), X = cx + hw * (u + 0.2f * u * (1.0f - a)), Y = top + z * UND_(a) + EDGE_(u, (u + 1.0f) * 5.0f), g = z * (m == 0u ? 21.0f * (1.0f - 0.72f * pw(a, 4)) : m == 1u ? 18.0f * (1.0f - 0.5f * pw(a, 4)) : m == 2u ? 0.0f : 8.0f) + 2.0f * k * z, sx = cx + (u < 0.0f ? -st : st), ex, ey;
        if (hw * a < st * 1.15f) continue;
        SEC(sec + 1u + i);
        if (m == 2u) { ex = sx + (X - sx) * 0.10f; ey = y0 + z * (10.0f + 24.0f * (1.0f - a)); } else { ex = X + (sx - X) * 0.24f; ey = Y + g; if (m == 3u) ey = fm_maxf(ey, Y + 0.5f * (top + 64.0f * z - Y)); }
        if (big) { bn(X, Y + 1, mixf(X, ex, 0.4f), mixf(Y, ey, m == 2u ? 0.72f : 0.6f), 1.5f, 0, 0, i & 1u ? B_VEIN : 0u); bn(mixf(X, ex, 0.4f), mixf(Y, ey, m == 2u ? 0.72f : 0.6f), ex, ey, 1.5f, 0, 0, i & 1u ? B_VEIN : 0u); }
        else bn(X, Y + 1, ex, ey, 1.2f, 0, 0, B_VEIN);
    }
    SEC(sec + 17u);
    for (i = 0; i < 6u; i++) {                        /* the stem, swollen at the foot */
        static const float WS[4][6] = {{1.0f, 0.92f, 0.95f, 1.1f, 1.75f, 1.35f}, {1.0f, 0.8f, 0.85f, 0.95f, 1.1f, 1.5f}, {1.5f, 1.0f, 0.85f, 0.85f, 1.0f, 1.3f}, {1.0f, 1.0f, 1.05f, 1.15f, 1.4f, 1.7f}};
        float v = (float)i / 5.0f, X = mixf(cx, x, v * v * (3.0f - 2.0f * v)) + z * 5.0f * (eh(s + 3u) - 0.5f) * fm_sin_turns(v * 0.5f), Y = y0 + stem * v, r = st * WS[m][i];
        q[i] = P_(X - r, Y); q[11u - i] = P_(X + r, Y + 1.5f);
    }
    if (big) {
        uint32_t j;
        for (j = 0; j < 4u; j++) { float f = 0.17f + 0.22f * (float)j; pt_t h[6]; for (i = 0; i < 6u; i++) h[i] = P_(mixf(q[i].x, q[11u - i].x, f + 0.03f * fm_sin_turns(0.3f * (float)i + 0.2f * (float)j)), q[i].y + (i == 5u ? -3.0f : 2.0f)); shape(S_LINE, h, 6, 2); }
        for (i = 0; i < 5u; i++) bn(0.5f * (q[i].x + q[11u - i].x), q[i].y, 0.5f * (q[i + 1u].x + q[10u - i].x), q[i + 1u].y, 0, st * 0.8f, st * 0.8f, B_FLESH);
    }
    shape(S_BODY, q, 12, 2);
    SEC(sec + 18u);
    if (m == 0u || m == 3u) {                         /* the ring: a torn skirt */
        float Y = y0 + stem * 0.26f, X = mixf(cx, x, 0.16f), w = st * (2.1f + 0.25f * k);
        SH(S_LINE, 2, P_(X - st, Y - 3 * z), P_(X - w * 0.8f, Y + 3 * z), P_(X - w, Y + 9 * z), P_(X - w * 0.72f, Y + 6 * z), P_(X - w * 0.45f, Y + 11 * z), P_(X, Y + 8 * z), P_(X + w * 0.4f, Y + 12 * z), P_(X + w * 0.7f, Y + 6 * z), P_(X + w * 1.05f, Y + 8 * z), P_(X + w * 0.8f, Y + 2 * z), P_(X + st, Y - 3 * z))
    }
    SEC(sec + 19u);
    if (m == 0u) for (i = 0; i < (big ? 3u : 1u); i++) { float Y = base - 4.0f * z - 6.5f * z * (float)i, w = st * (1.95f - 0.24f * (float)i); SH(S_LINE, 3, P_(x - w, Y - 4 * z), P_(x - w * 0.4f, Y + z), P_(x + w * 0.4f, Y), P_(x + w, Y - 3 * z)) }      /* the sheath */
    SEC(sec + 20u);
    if (m == 0u && big) for (i = 0; i < 6u; i++) { static const uint8_t WA[6] = {1, 3, 4, 6, 8, 9}; uint32_t j = WA[i]; float X = cx + hw * ((float)j * 0.2f - 1.0f) * 0.97f, Y = sy_[0][j], w = 2.6f + 2.4f * eh(s + i + 20u); SH(S_BONE, 1, P_(X - w, Y + 1.5f), P_(X - w * 0.5f, Y - 3), P_(X + w * 0.6f, Y - 3.6f), P_(X + w, Y + 1.5f)) }      /* what is left of it on the cap */
    SEC(sec + 21u);
    if (m == 3u) for (i = 0; i < (big ? 8u : 4u); i++) { float u = 2.0f * (float)i / (big ? 7.0f : 3.0f) - 1.0f, l = z * (5.0f + 17.0f * eh(s + i + 9u) + 7.0f * k), X = cx + hw * u, Y = top + z * 60.0f + tilt * u; bn(X, Y - 3, X, Y + l, 1.2f, 0, 0, 0); if (big) bn(X, Y + l, X, Y + l + 3, 2.2f, 1.6f, 1.6f, 0); }      /* it runs */
#undef TOP_
#undef UND_
#undef EDGE_
}
static void egg_(float x, float base, float z)       /* one not yet out: cap and stem folded up in their skin */
{
    SH(S_BODY, 2, P_(x, base - 31 * z), P_(x + 11 * z, base - 25 * z), P_(x + 15 * z, base - 12 * z), P_(x + 10 * z, base - z), P_(x, base + 2 * z), P_(x - 11 * z, base - z), P_(x - 15 * z, base - 11 * z), P_(x - 10 * z, base - 25 * z))
    SH(S_ORGAN, 3, P_(x, base - 26 * z), P_(x + 9 * z, base - 19 * z), P_(x + 8 * z, base - 11 * z), P_(x + 3 * z, base - 13 * z), P_(x + 3 * z, base - 4 * z), P_(x - 3 * z, base - 4 * z), P_(x - 3 * z, base - 13 * z), P_(x - 8 * z, base - 11 * z), P_(x - 9 * z, base - 19 * z))
}
static void c_stab(uint32_t v, float T, float L, float U, float k, float w)      /* mushrooms: LENGTH: how tall, TUNE: how wide the cap, DIRT feeds what is under them */
{
    static const float TOPY[4] = {30, 32, 36, 26}, COREY[4] = {9, 7, 28, 9};
    static const uint8_t KIN[16] = {1, 1, 0, 1, 3, 0, 2, 2, 0, 0, 0, 0, 2, 2, 1, 3};
    uint32_t i, m = KIN[v & 15u];
    float sd_ = 1.0f, b2 = gr(v, 2, 6), b3 = gr(v, 7, 6), wd = (1.0f + 0.24f * U + 0.05f * k) * (0.92f + 0.16f * gene(1)), top = TOPY[m] + 1.6f * (float)(15u - v) - 12.0f * L + 2.5f * k, x = 120.0f - 12.0f * sd_, base = 129.0f, lean = sd_ * (-4.0f - 7.0f * gene(2)) + 1.6f * w, x2 = x + 68.0f * sd_, cy = top + COREY[m];
    fungus(m, x, base, top, 1.0f, wd, lean, an_s0 * 7u, k);
    if (b2 > 0.0f) { SEC(30); fungus(m, x2, base + 1, base + 1 - b2 * (46.0f + 6.0f * L), 0.16f + 0.28f * b2, 1.0f + 0.12f * U, sd_ * (5.0f + 6.0f * gene(4)) * b2, an_s0 * 7u + 50u, k); }
    SEC(60);
    egg_(x + 38 * sd_, base + 1, 0.35f + 0.022f * (float)v);
    if (b3 > 0.0f) { SEC(61); egg_(x - 58 * sd_, base, 0.25f + 0.7f * b3); }
    SEC(62);
    { static const float RA[6] = {0.47f, 0.40f, 0.31f, 0.20f, 0.11f, 0.04f}; for (i = 0; i < 6u; i++) root_(x + 14.0f * fm_sin_turns(RA[i] + 0.25f), base + 1, RA[i], 15, an.dirt < -0.5f ? 3u : 4u, an.dirt < -0.5f ? 0u : i % 2u ? 1u : 2u, i * 3u + an_s0); }
    SEC(63);
    if (b2 > 0.0f) { root_(x2, base + 2, 0.36f, 9 * b2, 3, 1, 60u + an_s0); root_(x2, base + 2, 0.12f, 9 * b2, 3, 1, 61u + an_s0); }
    core_(x + lean, cy, 4.8f, T); lead_(0, x + lean, cy); lead_(1, x + 0.3f * lean, 100); lead_(2, x + 30 * sd_, 146); lead_(3, x + lean + (m == 1u ? 41 : m == 3u ? 29 : 58) * wd * sd_, top + (m == 0u ? 42 : m == 1u ? 53 : m == 2u ? 0 : 60));
}
static void leg_(float x, float y, float d, int fore, float len, uint32_t far)
{
    float w = far ? 2.4f : 3.2f;
    if (fore) CH(w, w, 7, 2.4f, far, P_(x, y), P_(x - 5 + d * 0.5f, y + 28 * len), P_(x + 2 + d, y + 60 * len))
    else CH(w, w, 7, 2.4f, far, P_(x, y), P_(x - 9 + d * 0.4f, y + 24 * len), P_(x + 3 + d * 0.8f, y + 40 * len), P_(x - 2 + d, y + 60 * len))
}
static void c_drone(uint32_t v, float T, float L, float U, float k, float w)      /* the stag, slow. LENGTH: what grows on its head, TUNE: how high it holds it */
{
    float wing = gr(v, 10, 5), n = 9.0f * U - 26.0f + 2.1f * (float)v + 4.0f * gene(1), hx = 182.0f - 0.5f * (float)v, hy = 48.0f - n - 2.0f * k, st = 5.0f * w, hump = 2.0f + 8.0f * gene(2), ln = 0.96f, A = (0.55f + 0.035f * (float)v) * (1.0f + 0.38f * L);
    uint32_t i;
    leg_(134, 92, -st - 12, 1, ln, B_FAR); leg_(94, 90, st + 14, 0, ln, B_FAR); bn(134, 74, 134, 92, 2.4f, 6, 6, B_FAR); bn(92, 70, 94, 90, 2.4f, 6, 6, B_FAR);
    CH(3.4f, 3.4f, 9, 8, 0, P_(148, 74), P_(128, 69 - hump), P_(106, 72 - 0.7f * hump), P_(84, 68), P_(70, 72)) bn(140, 84, 88, 82, 0, 19, 14, B_FLESH);
    CH(3, 3, 12, 7, 0, P_(148, 74), P_(160, 66 - 0.4f * n), P_(hx - 4, hy + 4)) CH(1.8f, 1.8f, 3.5f, 1.6f, 0, P_(70, 72), P_(60, 78 + 2 * w), P_(56, 88 + 3 * w))
    leg_(150, 92, st + 4, 1, ln, 0); leg_(80, 90, -st - 3, 0, ln, 0); bn(148, 74, 150, 92, 3.2f, 7, 7, 0); bn(80, 70, 80, 90, 3.2f, 8, 8, 0);
    SH(S_BONE, 1, P_(hx - 8, hy - 5), P_(hx + 2, hy - 7), P_(hx + 14, hy - 1), P_(hx + 29, hy + 8), P_(hx + 28, hy + 12), P_(hx + 12, hy + 10), P_(hx + 2, hy + 9), P_(hx - 7, hy + 5))
    SH(S_HOLE, 1, P_(hx + 1, hy - 2), P_(hx + 8, hy + 1), P_(hx + 3, hy + 4))
    if (wing > 0.0f) for (i = 0; i < 2u; i++) {      /* .. and in the end it has wings of bone */
        float z = 9.0f * w - 12.0f * k, X = i ? -8.0f : 0.0f; uint32_t f = i ? (uint32_t)B_FAR : 0u, j;
#define WG(X_, Y_) P_(136 + X + wing * ((X_) - 136), 70 + wing * ((Y_) - 70))
        SEC(4 + i);
        CH(3, 3, 4, 3, f, P_(136 + X, 70), WG(122, 46 + 0.4f * z), WG(108, 26 + z))
        for (j = 0; j < 4u; j++) { pt_t a = WG(108, 26 + z), b = WG(82 - 14 * (float)j + 7 * (float)(j * j) * 0.6f, 14 + 13 * (float)j + 1.6f * z); bn(a.x, a.y, b.x, b.y, 1.9f, 1.4f, 0.8f, f); }
#undef WG
    }
    SEC(2); horns(3u - v / 4u, hx - 9, hy - 5, -1.0f, A * 1.05f, B_FAR, 9); SEC(3); horns(3u - v / 4u, hx - 2, hy - 6, -1.0f, A * 1.1f, 0, 1);
    SEC(6);
    for (i = 0; i < 7u; i++) { float x = 142.0f - 7.0f * (float)i, z = (i > 2u ? (float)(i - 2u) : (float)(2u - i)), d = 26.0f - 2.4f * z, y = 71.0f - hump * 0.8f; SH(S_LINE, 2, P_(x, y), P_(x + 4, y + d * 0.45f), P_(x - 1, y + d * 0.85f), P_(x - 7, y + d)) }
    SH(S_ORGAN, 2, P_(100, 82), P_(92, 78), P_(84, 82), P_(84, 91), P_(93, 94), P_(101, 90)) SH(S_ORGAN, 2, P_(118, 78), P_(108, 80), P_(106, 90), P_(114, 95), P_(122, 88))
    core_(135, 86, 5, T); lead_(0, 135, 86); lead_(2, 84, 92); lead_(3, 162, 62 - 0.5f * n);
}
/* STAB is evolution itself: one skeleton with a backbone from the tadpole to the shaman, sixteen sets of numbers. LENGTH: the tail, TUNE: how high the head */
typedef struct { uint8_t px, py, sx, sy, hx, hy, tx, ty, fx, fy, gx, gy, len, high, body, horn, wing, fin, arch; } evo_t;      /* pelvis, shoulders, head, tip of the tail, hind foot, fore foot; the skull; how thick; in tenths: horns, wings, fins; how the back bends */
static const evo_t EVO[NSND] = {
    {112, 108, 130, 106, 144, 104,  48, 112, 112, 108, 130, 106, 13, 12, 11,  0,  0,  5,  2},      /* tadpole */
    { 88, 112, 138, 110, 166, 104,  22, 124,  88, 112, 138, 110, 19,  8,  8,  0,  0,  2,  6},      /* eel */
    { 90, 104, 138, 100, 158, 100,  48, 104,  90, 104, 138, 100, 21, 13, 18,  0,  0, 10,  5},      /* fish */
    { 90, 124, 140, 116, 163, 110,  36, 134,  82, 148, 148, 149, 22, 11, 13,  0,  0,  6,  4},      /* what first walked out of the mud */
    { 84, 124, 138, 122, 166, 114,  18, 142,  70, 150, 150, 150, 20,  9,  9,  0,  0,  3,  2},      /* newt */
    { 84, 116, 138, 110, 170,  94,  12, 146,  66, 150, 152, 150, 25, 10, 11,  0,  0,  0,  5},      /* lizard */
    { 80, 122, 136, 120, 162, 116,  10, 142,  70, 150, 146, 150, 45, 10, 14,  0,  0,  0,  4},      /* crocodile */
    { 98,  88, 134,  78, 156,  46,  18,  82,  98, 150, 152,  98, 30, 13, 14,  0,  0,  0,  3},      /* raptor */
    {104,  96, 134,  80, 150,  50,  62, 122, 110, 150, 134,  80, 22, 13, 15,  0,  6,  0,  4},      /* parrot */
    {114, 100, 124,  74, 140,  52, 104, 118, 110, 128, 124,  74, 15, 12, 11,  0, 10,  0,  2},      /* bat */
    { 84, 112, 136, 116, 164, 108,  16, 118,  90, 150, 142, 150, 24, 12, 17,  0,  0,  0, 12},      /* rat */
    { 90,  94, 138,  80, 166,  62,  48, 118,  90, 150, 154, 150, 29, 13, 15,  0,  0,  0,  7},      /* werewolf */
    { 82,  78, 144,  76, 174,  44,  64,  92,  80, 150, 150, 150, 30, 11, 17, 10,  0,  0,  3},      /* stag */
    { 92, 108, 124,  76, 142,  54,  40,  66, 106, 150, 152, 142, 17, 15, 14,  0,  0,  0,  9},      /* monkey */
    {106, 100, 120,  62, 134,  42, 100, 108, 104, 150, 148, 112, 16, 17, 14,  0,  0,  0,  6},      /* the missing link */
    {114, 102, 118,  60, 124,  34, 112, 106, 110, 150, 162,  56, 14, 18, 13, 10,  0,  0,  1},      /* the shaman */
    /* and what comes after him: the dead, the crossed, the old ones */
    {108, 102, 128,  66, 148,  58, 104, 108, 112, 150, 168,  84, 14, 17, 12,  0,  0,  0, 10},      /* zombie */
    {112,  98, 124,  66, 138,  44,  92, 124, 108, 150, 124,  66, 16, 14, 13,  0,  9,  0,  3},      /* harpy */
    {106,  98, 122,  58, 142,  42,  88, 124, 104, 150, 158, 104, 23, 16, 19, 10,  0,  0,  5},      /* minotaur */
    { 78, 104, 126,  88, 132,  40,  40, 122,  72, 150, 134, 150, 14, 16, 16,  0,  0,  0,  3},      /* centaur */
    { 84, 100, 136,  92, 160,  62,  22,  92,  80, 150, 148, 150, 24, 14, 17, 10,  7,  0,  5},      /* chimera */
    { 82, 104, 132,  92, 162,  84,  28,  90,  76, 150, 146, 150, 26, 13, 19,  0,  0,  0,  6},      /* cerberus */
    {116, 104, 120,  62, 126,  34, 114, 110, 112, 150, 166,  70, 13, 19, 10,  8,  0,  0,  0},      /* lich */
    { 96, 110, 140,  92, 170,  76,  16, 132,  96, 110, 140,  92, 34, 15, 20, 10,  0,  9,  9}};     /* leviathan */
static void limb_(float x, float y, float X, float Y, float bend, float hock, uint32_t f)      /* hip, foot; how far the knee goes out, and the heel */
{
    float dx = X - x, dy = Y - y, l = fm_sqrtf(dx * dx + dy * dy), w = f ? 2.2f : 3.0f, z = fm_minf(1.0f, l * 0.05f);
    pt_t a = P_(mixf(x, X, 0.42f) + bend * l, mixf(y, Y, 0.42f) - 0.15f * bend * dx), b = P_(mixf(x, X, 0.80f) + hock * l, mixf(y, Y, 0.80f));
    bn(x, y, a.x, a.y, w * z, 7 * z, 5 * z, f); bn(a.x, a.y, b.x, b.y, w * 0.85f * z, 4.4f * z, 2.8f * z, f); bn(b.x, b.y, X, Y, w * 0.7f * z, 2.6f * z, 2.2f * z, f);
    bn(X, Y, X + 7 * z, Y + z, 1.7f, 1.6f * z, 1, f); bn(X, Y, X + 6 * z, Y - 3 * z, 1.4f, 1.4f * z, 1, f);
}
static void c_beast(uint32_t v, float T, float L, float U, float k, float w)
{
    const evo_t *b = &EVO[v % NSND];
    float hop = v > 2u ? -4.0f * k : -2.0f * w, st = v > 2u ? 4.0f * w : 0.0f, px = b->px, py = (float)b->py + hop, sx = b->sx, sy = (float)b->sy + hop, hx = b->hx, hy = (float)b->hy + hop - 8.0f * U, tl = 1.0f + 0.30f * L, tx = px + ((float)b->tx - px) * tl, ty = py + ((float)b->ty - (float)b->py) * tl, R = b->body, fin = 0.1f * (float)b->fin, wing = 0.1f * (float)b->wing, x, y, ox, oy;
    uint32_t i;
    SEC(1);                                           /* the far legs, a step behind */
    { float z = b->fy > b->py ? 1.0f : 0.0f, q = b->gy > b->sy || b->gx > b->sx ? 1.0f : 0.0f; limb_(px + 5, py + 4, (float)b->fx + z * (11 - st), (float)b->fy, 0.20f * z, -0.13f * z, B_FAR); limb_(sx - 5, sy + 6, (float)b->gx - q * (12 - st), (float)b->gy, -0.15f * q, 0.05f * q, B_FAR); }
    SEC(2);                                           /* the tail: the wave runs down it */
    for (ox = px, oy = py, i = 1; i < 9u; i++) { float u = (float)i / 8.0f, l = 0.35f * (tx - px) * u; x = mixf(px, tx, u); y = mixf(py, ty, u) + 7.0f * u * awave(0, i * 5u) + (v == 13u ? 26.0f : v < 3u ? 6.0f : -5.0f) * fm_sin_turns(u * (v < 3u ? 1.0f : 0.5f)) + 0.0f * l; bn(ox, oy, x, y, 2.8f - 1.2f * u, R * 0.72f * (1.05f - u), R * 0.72f * (0.97f - u) + 0.6f, 0); ox = x; oy = y; }
    if (fin > 0.0f) { SEC(3); for (i = 0; i < 3u; i++) { float d = ((float)i - 1.0f) * 15.0f * fin; bn(ox, oy, ox - 15.0f * fin, oy + d + 2 * w, 1.4f, 2.0f, 3.2f * fin, 0); } for (i = 0; i < 4u; i++) { x = mixf(px, sx, 0.15f + 0.22f * (float)i); y = mixf(py, sy, 0.15f + 0.22f * (float)i) - R * 0.7f; bn(x, y, x - 6 * fin, y - 14 * fin, 1.3f, 2, 2.6f * fin, B_VEIN); bn(x, y + 1.5f * R, x - 6 * fin, y + 1.5f * R + 9 * fin, 1.3f, 1.6f, 1.6f, B_VEIN); } }
    SEC(4);                                           /* the back, and its ribs */
    for (ox = px, oy = py, i = 1; i < 9u; i++) {
        float u = (float)i / 8.0f, a = (float)b->arch * 1.6f * fm_sin_turns(0.5f * u), dx = sx - px, dy = sy - py, l = 1.0f / fm_maxf(1.0f, fm_sqrtf(dx * dx + dy * dy)), nx = -dy * l, ny = dx * l;
        x = mixf(px, sx, u) - nx * a; y = mixf(py, sy, u) - ny * a;
        SEC(4); an.cb = i; bn(ox, oy, x, y, 3.0f, 5, 5, 0);
        if (i > 1u) { float q = R * (1.05f + 0.35f * fm_sin_turns(0.5f * u)), bx = x + nx * q * 0.75f + dx * l * q * 0.28f, by = y + ny * q * 0.75f + dy * l * q * 0.28f; SEC(5); an.cb = 2u * i; bn(x, y, bx, by, 1.6f, 0, 0, 0); bn(bx, by, x + nx * q * 1.45f - dx * l * q * 0.10f, y + ny * q * 1.45f - dy * l * q * 0.10f, 1.4f, 0, 0, 0); SEC(6); an.cb = i; bn(x, y, x + nx * R * 0.8f, y + ny * R * 0.8f, 0, R * 0.72f, R * 0.92f, B_FLESH); }
        ox = x; oy = y;
        if (i == 5u) { core_(x + nx * R * 0.8f + 3, y + ny * R * 0.8f, 4.8f, T); lead_(0, x + nx * R * 0.8f + 3, y + ny * R * 0.8f); }
        if (i == 3u) lead_(2, x + nx * R * 1.2f, y + ny * R * 1.2f);
    }
    SEC(7);                                           /* the neck */
    for (ox = sx, oy = sy, i = 1; i < 5u; i++) { float u = (float)i * 0.25f; x = mixf(sx, hx, u) + 3.0f * fm_sin_turns(0.5f * u); y = mixf(sy, hy, u) + 5.0f * fm_sin_turns(0.5f * u); bn(ox, oy, x, y, 2.6f, mixf(R * 0.85f, (float)b->high * 0.6f, u), mixf(R * 0.7f, (float)b->high * 0.55f, u), 0); ox = x; oy = y; }
    SEC(8);
    limb_(px, py + 2, (float)b->fx + (b->fy > b->py ? st : 0.0f), (float)b->fy, b->fy > b->py ? 0.20f : 0.0f, b->fy > b->py ? -0.13f : 0.0f, 0); limb_(sx, sy + 4, (float)b->gx - st, (float)b->gy, -0.15f, 0.05f, 0);
    if (wing > 0.0f) for (i = 0; i < 2u; i++) {
        float z = 10.0f * w - 16.0f * k, X = i ? -9.0f : 0.0f, ex = sx + X - 22 * wing, ey = sy - 30 * wing + 0.4f * z, wx = sx + X + 4 * wing, wy = sy - 52 * wing + z; uint32_t f = i ? 0u : (uint32_t)B_FAR, j;
        SEC(9u + (i ? 0u : 1u));
        bn(sx + X, sy, ex, ey, 2.8f, 3.4f, 2.8f, f); bn(ex, ey, wx, wy, 2.4f, 2.6f, 2, f);
        for (j = 0; j < 4u; j++) bn(wx, wy, wx - (24 + 24 * (float)j) * wing, wy + (4 + 17 * (float)j) * wing + 0.8f * z, 1.8f, 1.5f, 1, f);
    }
    {   float l = b->len, h = b->high, g = (2.0f + 9.0f * k) * fm_minf(1.0f, l * 0.05f), q = (v > 12u && v < 17u) || v == 19u || v == 22u ? 0.45f : 0.0f;      /* the skull; from the monkey on the brow rises over the face; the dog of hell has three */
        uint32_t j_, heads = v == 21u ? 3u : 1u;
        float HX = hx, HY = hy;
        for (j_ = 0; j_ < heads; j_++) {
        SEC(j_ ? 14u + j_ : 11u);
        if (j_) { hx = HX + (j_ == 1u ? -10.0f : -24.0f); hy = HY + (j_ == 1u ? -27.0f : -48.0f) - 3.0f * w; bn(sx, sy, hx - 6, hy + 5, 2.6f, 7, 6, 0); }
        SH(S_BONE, 1, P_(hx - 0.45f * h, hy + 0.1f * h), P_(hx - 0.40f * h, hy - 0.45f * h), P_(hx + 0.1f * h, hy - (0.62f + 0.2f * q) * h), P_(hx + 0.55f * h, hy - (0.5f + 0.4f * q) * h), P_(hx + 0.45f * h + 0.2f * l, hy - 0.22f * h), P_(hx + l, hy + 0.12f * h), P_(hx + l, hy + 0.34f * h), P_(hx + 0.5f * l, hy + 0.32f * h), P_(hx, hy + 0.36f * h))
        SH(S_HOLE, 1, P_(hx + 0.18f * h, hy - 0.30f * h), P_(hx + 0.50f * h, hy - 0.22f * h), P_(hx + 0.44f * h, hy + 0.04f * h), P_(hx + 0.16f * h, hy + 0.02f * h))
        bn(hx - 0.2f * h, hy + 0.42f * h, hx + 0.3f * l, hy + 0.62f * h + 0.5f * g, 2.0f, 2, 2, 0); bn(hx + 0.3f * l, hy + 0.62f * h + 0.5f * g, hx + 0.92f * l, hy + 0.5f * h + g, 1.9f, 2, 1.4f, 0);
        }
        hx = HX; hy = HY; }
    if (b->horn) { uint32_t hk = v == 18u ? 1u : v == 20u ? 2u : v == 22u ? 3u : 0u; SEC(12); horns(hk, hx - 5, hy - 0.5f * (float)b->high, -1, 0.95f, B_FAR, 9); SEC(13); horns(hk, hx + 2, hy - 0.6f * (float)b->high, v == 15u || v == 18u || v == 22u ? 1.0f : -1.0f, 1.15f, 0, 9); }
    if (v == 5u || v == 6u) { SEC(14); for (i = 0; i < 6u; i++) { x = mixf(px - 14, sx + 8, 0.2f * (float)i); y = mixf(py, sy, 0.2f * (float)i) - 6; bn(x, y, x - 3, y - (v == 5u ? 11 : 6), 1.4f, 0, 0, 0); } }      /* a comb */
    lead_(1, tx, ty); lead_(3, hx, hy);
}
/* ---- and what lies on the altar. e: how far in the sixteen, 0..1 ---------------------------------------------------- */
static void curl_(float x, float y, float r, float a, float m, float turns, float w)      /* a line that rolls itself up */
{
    uint32_t i; float px = x, py = y;
    for (i = 1; i <= 7u; i++) { float u = (float)i / 7.0f, dy, dx = pol(a + m * turns * u, r * (1.0f - 0.75f * u) * 0.62f, &dy); bn(px, py, px + dx, py + dy, w, 0, 0, 0); px += dx; py += dy; }
}
static void o_drum(uint32_t v, float T, float L, float U, float k, float w)      /* the skin gives at the blow, and two bones beat it */
{
    float h = 58.0f + 16.0f * L, wd = 1.0f + 0.18f * U, top = 150.0f - h, g = 5.0f * k, a = v & 1u ? 1.0f : 0.55f; uint32_t i;
    SH(S_BODY, 2, P_(120 - 40 * wd, top), P_(120 - 37 * wd, top + 0.32f * h), P_(120 - 20 * wd * a, top + 0.66f * h), P_(120 - 27 * wd, 150), P_(120 + 27 * wd, 150), P_(120 + 20 * wd * a, top + 0.66f * h), P_(120 + 37 * wd, top + 0.32f * h), P_(120 + 40 * wd, top))
    SH(S_LINE, 3, P_(120 - 40 * wd, top), P_(120 - 20 * wd, top + 7 + g), P_(120, top + 9 + 1.6f * g), P_(120 + 20 * wd, top + 7 + g), P_(120 + 40 * wd, top)) SH(S_LINE, 3, P_(120 - 40 * wd, top), P_(120 - 20 * wd, top - 7), P_(120, top - 9), P_(120 + 20 * wd, top - 7), P_(120 + 40 * wd, top))
    SEC(1); for (i = 0; i < 9u; i++) { float u = -36.0f + 9.0f * (float)i; bn(120 + u * wd, top + 6, 120 + (u + 4.5f) * wd * 0.9f, top + 0.30f * h, 1.3f, 0, 0, i & 1u ? B_VEIN : 0u); if (i < 8u) bn(120 + (u + 4.5f) * wd * 0.9f, top + 0.30f * h, 120 + (u + 9) * wd, top + 6, 1.3f, 0, 0, B_VEIN); }      /* the lacing */
    SEC(2); { float s = a_hit & 1u ? k : 0.3f * k, q = a_hit & 1u ? 0.3f * k : k; bn(66, top - 44 + 5 * w, 100 - 4 * s, top - 26 + 18 * s, 5.0f, 5, 5, 0); bn(174, top - 44 - 5 * w, 140 + 4 * q, top - 26 + 18 * q, 5.0f, 5, 5, 0); }
    blob(S_ORGAN, 120, top + 0.36f * h, 22 * wd, 0.18f * h, 0.08f, 4);
    core_(120, top + 0.36f * h, 6, T); lead_(0, 120, top + 0.36f * h); lead_(1, 120 - 24 * wd, 146); lead_(2, 120 + 24 * wd * a, top + 0.7f * h); lead_(3, 120 + 40 * wd, top + 2);
}
static void o_doll(uint32_t v, float T, float L, float U, float k, float w)      /* the voodoo doll: straw, stitches, pins that go in at the blow */
{
    float A = 1.0f + 0.25f * L, hy = 42.0f - 6.0f * U, sw = 3.0f * w; uint32_t i;
    static const int8_t PIN[6][4] = {{44, 18, 14, 8}, {-50, -4, -10, 4}, {-40, -46, -9, -30}, {46, 52, 16, 30}, {-46, 44, -14, 26}, {34, -52, 7, -36}};      /* the head of each, its point, from the heart */
    bn(120, hy + 4, 120, hy + 14, 0, 14, 7, B_FLESH); bn(120, 72, 120, 104, 0, 15, 14, B_FLESH);
    bn(110, 70, 110 - 30 * A, 76 + sw, 0, 8, 7, B_FLESH); bn(130, 70, 130 + 30 * A, 76 - sw, 0, 8, 7, B_FLESH); bn(113, 108, 104, 108 + 36 * A, 0, 9, 8, B_FLESH); bn(127, 108, 137, 108 + 36 * A, 0, 9, 8, B_FLESH);
    SEC(1); bn(120, hy - 34, 120 + sw, hy - 10, 1.4f, 0, 0, B_VEIN);      /* it hangs */
    for (i = 0; i < 5u; i++) { float u = (float)i - 2.0f; bn(120 + 4 * u, hy - 8, 120 + 8 * u + sw, hy - 21 + u * u, 1.3f, 0, 0, 0); }
    SEC(2); bn(120, 62, 120, 112, 1.8f, 0, 0, 0); for (i = 0; i < 6u; i++) bn(115, 65 + 8.5f * (float)i, 125, 67 + 8.5f * (float)i, 1.6f, 0, 0, 0);      /* sewn up */
    for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f, X = 120 + m * 6, Y = hy + 1; bn(X - 3, Y - 3, X + 3, Y + 3, 1.7f, 0, 0, 0); bn(X + 3, Y - 3, X - 3, Y + 3, 1.7f, 0, 0, 0); bn(120 + m * (12 + 18 * A), 72, 120 + m * (12 + 16 * A), 82, 1.6f, 0, 0, 0); bn(120 + m * (8 + 7 * A), 108 + 26 * A, 120 + m * (18 + 5 * A), 108 + 24 * A, 1.6f, 0, 0, 0); }
    bn(113, hy + 9, 127, hy + 9, 1.6f, 0, 0, 0); for (i = 0; i < 4u; i++) bn(114.5f + 3.6f * (float)i, hy + 7, 114.5f + 3.6f * (float)i, hy + 11, 1.4f, 0, 0, 0);
    SEC(3); for (i = 0; i < 3u + v / 5u; i++) { float o = 1.0f + 0.35f * (1.0f - k), X = 124 + (float)PIN[i][0] * o, Y = 80 + (float)PIN[i][1] * o; bn(X, Y, 124 + (float)PIN[i][2], 80 + (float)PIN[i][3], 3.0f, 0, 0, B_HORN); bn(X, Y, X + 2, Y + 1, 5.0f, 3, 3, 0); }
    core_(124, 80, 5, T); lead_(0, 124, 80); lead_(1, 120 - 14 - 28 * A, 78); lead_(2, 137, 104 + 36 * A); lead_(3, 120, hy + 14);
}
static void front_skull(float x, float y, float z, uint32_t kind, float A, float k)      /* a beast's skull from the front */
{
    uint32_t i;
    SH(S_BONE, 1, P_(x - 13 * z, y - 13 * z), P_(x, y - 17 * z), P_(x + 13 * z, y - 13 * z), P_(x + 12 * z, y), P_(x + 7 * z, y + 10 * z), P_(x + 5 * z, y + 20 * z), P_(x - 5 * z, y + 20 * z), P_(x - 7 * z, y + 10 * z), P_(x - 12 * z, y))
    for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f; SH(S_HOLE, 1, P_(x + m * 3 * z, y - 4 * z), P_(x + m * 9.5f * z, y - 7 * z), P_(x + m * 8 * z, y + 1 * z)) SH(S_HOLE, 1, P_(x + m * 1.2f * z, y + 9 * z), P_(x + m * 3.4f * z, y + 13 * z), P_(x + m * 1.2f * z, y + 14 * z)) horns(kind, x + m * 9 * z, y - 12 * z, m, A * z, 0, 9); }
    bn(x - 4 * z, y + (23 + 5 * k) * z, x + 4 * z, y + (23 + 5 * k) * z, 2.4f, 2, 2, 0);
}
static void candle_(float x, float base, float h, float r, float k, float w, uint32_t s)
{
    float t = base - h, f = 13.0f + 5.0f * k + 2.0f * w;
    SH(S_BODY, 1, P_(x - r, base), P_(x - r, t + 5), P_(x - r * 1.35f, t + 13 + 9 * eh(s)), P_(x - r * 0.9f, t + 2), P_(x - 0.3f * r, t + 1), P_(x + r * 0.8f, t), P_(x + r, t + 4), P_(x + r * 1.3f, t + 17 + 9 * eh(s + 1u)), P_(x + r, t + 13), P_(x + r, base))
    SH(S_LINE, 2, P_(x - 0.3f * r, t + 4), P_(x - 0.1f * r, t + 0.5f * h), P_(x - 0.35f * r, base - 3)) bn(x, t + 1, x + w, t - 5, 1.6f, 0, 0, 0);
    SH(S_ORGAN, 2, P_(x, t - 3), P_(x + 4, t - 7), P_(x + 2 + w, t - 0.6f * f - 3), P_(x + 2 * w, t - f - 3), P_(x - 2 + w, t - 0.6f * f - 3), P_(x - 4, t - 7))
}
static void o_altar(uint32_t v, float T, float L, float U, float k, float w)      /* steps, a skull on them, candles; what is lit is its brow */
{
    float y = 98.0f - 8.0f * U; uint32_t i;
    for (i = 0; i < 3u; i++) { float r = 34.0f + 17.0f * (float)i, t = 122.0f + 11.0f * (float)i; SH(S_BODY, 1, P_(120 - r, t), P_(120 + r, t), P_(120 + r + 2, t + 9), P_(120 - r - 2, t + 9)) }
    SEC(1); for (i = 0; i < 7u; i++) bn(92 + 9.3f * (float)i, 124, 94 + 9.3f * (float)i, 129, 1.4f, 0, 0, B_VEIN);
    SEC(2); front_skull(120, y, 1.15f, 3u - v / 4u, (1.0f + 0.4f * L) * 1.05f, k);
    SEC(3); candle_(70, 133, 34, 5, k, w, 3); candle_(170, 133, 28, 5, k, -w, 7); if (v > 6u) { candle_(54, 144, 24, 4.4f, k, w, 9); candle_(186, 144, 30, 4.4f, k, -w, 11); }
    core_(120, y - 9, 4.0f, T); lead_(0, 120, y - 9); lead_(1, 120 + 34, y - 36); lead_(2, 160, 138); lead_(3, 120, y + 18);
}
static void o_candles(uint32_t v, float T, float L, float U, float k, float w)
{
    uint32_t i, n = v < 6u ? 3u : 5u; float A = 1.0f + 0.35f * L;
    for (i = 0; i < n; i++) { float u = (float)i - 0.5f * (float)(n - 1u), h = (66.0f - 13.0f * fm_fabsf(u) - 9.0f * eh(i + 3u)) * A, x = 120 + u * (n == 3u ? 30 : 24) * (1.0f + 0.12f * U); SEC(i); candle_(x, 146 + 2.0f * fm_fabsf(u), h, 7.4f - 0.7f * fm_fabsf(u), k, w * (i & 1u ? 1.0f : -1.0f), i * 5u);
        if (i == n / 2u) { core_(x, 146 - h - 9, 4.4f, T); lead_(0, x, 146 - h - 9); } if (!i) lead_(1, x, 146 - h); if (i == n - 1u) { lead_(2, x + 5, 140); lead_(3, x, 120); } }
    SEC(8); SH(S_LINE, 4, P_(48, 150), P_(84, 156), P_(120, 153), P_(158, 157), P_(194, 150))
}
static void o_veve(uint32_t v, float T, float L, float U, float k, float w)      /* a sign strewn in flour: a cross of the ways, hearts at its ends, curls between */
{
    float A = 1.0f + 0.16f * L, B = 1.0f + 0.16f * U, wl = 2.0f; uint32_t i;
    bn(120, 80 - 62 * A, 120, 80 + 62 * A, wl + 0.6f, 0, 0, 0); bn(120 - 74 * B, 80, 120 + 74 * B, 80, wl + 0.6f, 0, 0, 0);
    { pt_t c[4] = {P_(120, 48), P_(152, 80), P_(120, 112), P_(88, 80)}; shape(S_BODY, c, 4, v & 1u ? 4u : 17u); }
    blob(S_ORGAN, 120, 80, 21, 21, 0.10f, 4);
    for (i = 0; i < 4u; i++) {
        float m = i & 1u ? 1.0f : -1.0f, n = i & 2u ? 1.0f : -1.0f;
        SEC(1 + i);
        curl_(120, 80 + n * 60 * A, 17, m > 0 ? 0.5f : 0.0f, -m * n, 0.95f, wl); curl_(120 + m * 72 * B, 80, 15, m > 0 ? 0.25f * n : 0.5f - 0.25f * n, -m * n, 0.95f, wl);
        curl_(120 + m * 20, 80 + n * 20, 19, m > 0 ? 0.125f * n : 0.5f - 0.125f * n, (v & 2u ? m : -m) * n, 0.8f, wl);
        { float X = 120 + m * 58, Y = 80 + n * 47, z = 5.0f + 2.0f * k; bn(X - z, Y, X + z, Y, 1.8f, 0, 0, 0); bn(X, Y - z, X, Y + z, 1.8f, 0, 0, 0); if (v > 9u) { bn(X - 0.7f * z, Y - 0.7f * z, X + 0.7f * z, Y + 0.7f * z, 1.6f, 0, 0, 0); bn(X - 0.7f * z, Y + 0.7f * z, X + 0.7f * z, Y - 0.7f * z, 1.6f, 0, 0, 0); } }
    }
    (void)w; core_(120, 80, 6, T); lead_(0, 120, 80); lead_(1, 120, 80 + 62 * A); lead_(2, 98, 102); lead_(3, 120 + 74 * B, 80);
}
static void o_heart(uint32_t v, float T, float L, float U, float k, float w)      /* a real one, cut out; it beats, and there are daggers in it */
{
    static const int8_t DG[5][4] = {{-1, 0, -14, 4}, {1, 0, 18, 10}, {1, -22, 20, -8}, {-1, 26, -8, 22}, {1, 30, 12, 26}};
    float z = 1.0f + 0.10f * k, A = 1.0f + 0.3f * L; uint32_t i;
#define E_(X, Y) P_(120 + (X) * z, 88 + (Y) * z)
    SH(S_BODY, 3, E_(-10, -34), E_(6, -36), E_(26, -30), E_(38, -8), E_(32, 20), E_(10, 50), E_(-2, 54), E_(-20, 36), E_(-34, 8), E_(-30, -18))
    SEC(1); CH(0, 0, 8, 7, B_FLESH, E_(-4, -28), E_(-6, -50 - 6 * U), E_(8, -62 - 6 * U), E_(24, -54 - 6 * U), E_(28, -38)) CH(0, 0, 6, 5, B_FLESH, E_(-20, -22), E_(-28, -44)) CH(0, 0, 6, 5, B_FLESH, E_(16, -30), E_(6, -46), E_(-16, -52)) CH(0, 0, 3.6f, 3, B_FLESH, E_(0, -58 - 6 * U), E_(-2, -72 - 6 * U)) CH(0, 0, 3.6f, 3, B_FLESH, E_(12, -60 - 6 * U), E_(14, -74 - 6 * U))
    SH(S_LINE, 3, E_(8, -30), E_(4, -6), E_(10, 20), E_(4, 46)) SH(S_LINE, 3, E_(5, -4), E_(20, 2), E_(28, 16)) SH(S_LINE, 3, E_(8, 12), E_(-8, 18), E_(-18, 30)) SH(S_LINE, 3, E_(-24, -14), E_(-14, -2), E_(-26, 8)) SH(S_LINE, 2, E_(20, 2), E_(24, -10), E_(33, -12))
    SH(S_ORGAN, 3, E_(14, -14), E_(26, -4), E_(20, 16), E_(9, 30), E_(8, 6)) SH(S_ORGAN, 3, E_(-20, -10), E_(-6, -14), E_(-2, 8), E_(-8, 26), E_(-20, 10))
    SEC(2); for (i = 0; i < 2u + v / 5u; i++) { float m = DG[i][0], y = DG[i][1], o = (1.0f - k) * 9.0f, X = 120 + (float)DG[i][2], Y = 88 + (float)DG[i][3], hx = 120 + m * (58 + o) * A, hy = 88 + y * 1.25f, dx = X - hx, dy = Y - hy, l = 1.0f / fm_maxf(1.0f, fm_sqrtf(dx * dx + dy * dy)); dx *= l; dy *= l;
        bn(hx, hy, X, Y, 5.4f, 0, 0, B_HORN); bn(hx - dy * 7, hy + dx * 7, hx + dy * 7, hy - dx * 7, 2.6f, 2, 2, 0); bn(hx, hy, hx - dx * 14, hy - dy * 14, 3.2f, 3, 3, 0); }
    (void)w; core_(120, 90, 6.4f, T); lead_(0, 120, 90); lead_(1, 120 - 58 * A, 88); lead_(2, 120 + 4, 140); lead_(3, 120 + 8, 88 - 66 - 6 * U);
#undef E_
}
static void o_coffin(uint32_t v, float T, float L, float U, float k, float w)      /* seen through: who lies in it, and how they press the lid at the blow */
{
    float A = 1.0f + 0.12f * L, B = 1.0f + 0.14f * U, y0 = 82 - 66 * A, y1 = 82 + 70 * A, q = 3.0f * k; uint32_t i;
    SH(S_BODY, 1, P_(120 - 17 * B, y0), P_(120 + 17 * B, y0), P_(120 + 38 * B, 54), P_(120 + 22 * B, y1), P_(120 - 22 * B, y1), P_(120 - 38 * B, 54))
    SH(S_LINE, 1, P_(120 - 14 * B, y0 + 5), P_(120 + 14 * B, y0 + 5), P_(120 + 32 * B, 55), P_(120 + 18 * B, y1 - 5), P_(120 - 18 * B, y1 - 5), P_(120 - 32 * B, 55), P_(120 - 14 * B, y0 + 5))
    SEC(1); CH(3, 3, 0, 0, 0, P_(120, 54), P_(120 + w, 66), P_(120 + w, 78), P_(120, 92)) CH(2.2f, 2.2f, 0, 0, 0, P_(104, 56), P_(120, 54), P_(136, 56))
    for (i = 0; i < 5u; i++) { float y = 58 + 6 * (float)i, r = 11.5f - 0.5f * (float)(i * i) * 0.5f + 0.5f * q; bn(120, y, 120 - r, y + 4, 1.6f, 0, 0, 0); bn(120, y, 120 + r, y + 4, 1.6f, 0, 0, 0); }
    if (v & 1u) { CH(2.6f, 2.2f, 0, 0, 0, P_(104, 56), P_(97, 76), P_(126, 70 - q)) CH(2.6f, 2.2f, 0, 0, 0, P_(136, 56), P_(143, 76), P_(114, 72 - q)) }      /* folded, or pushing */
    else { CH(2.6f, 2.2f, 0, 0, 0, P_(104, 56), P_(95, 50 - q), P_(101, 34 - 2 * q)) CH(2.6f, 2.2f, 0, 0, 0, P_(136, 56), P_(145, 50 - q), P_(139, 34 - 2 * q)) }
    CH(3, 2.4f, 0, 0, 0, P_(114, 97), P_(111, 118), P_(113, 140)) CH(3, 2.4f, 0, 0, 0, P_(126, 97), P_(129, 118), P_(127, 140))
    SH(S_BONE, 1, P_(110, 92), P_(120, 95), P_(130, 92), P_(126, 102), P_(120, 104), P_(114, 102))
    SEC(2); front_skull(120, 36, 0.72f, 3u - v / 4u, 0.7f, k);
    core_(121, 66, 5, T); lead_(0, 121, 66); lead_(1, 120 - 22 * B, y1); lead_(2, 129, 118); lead_(3, 120 + 38 * B, 54);
}
static void o_pot(uint32_t v, float T, float L, float U, float k, float w)      /* the cauldron, and what boils in it */
{
    uint32_t i, j; float wd = 1.0f + 0.14f * U;
    SH(S_BODY, 2, P_(120 - 42 * wd, 78), P_(120 - 52 * wd, 98), P_(120 - 44 * wd, 124), P_(120 - 20 * wd, 138), P_(120 + 20 * wd, 138), P_(120 + 44 * wd, 124), P_(120 + 52 * wd, 98), P_(120 + 42 * wd, 78))
    { pt_t q[8]; for (i = 0; i < 8u; i++) { float a = 0.125f * (float)i; q[i] = P_(120 + 47 * wd * fm_sin_turns(a), 78 + 9 * fm_sin_turns(a + 0.25f)); } shape(S_ORGAN, q, 8, 3); }
    SH(S_LINE, 4, P_(120 - 49 * wd, 92), P_(120 - 24 * wd, 95 + 3 * w), P_(120, 91 - 2 * w), P_(120 + 24 * wd, 95 + 2 * w), P_(120 + 49 * wd, 92))
    SEC(1); CH(5, 2, 0, 0, B_HORN, P_(120 - 34 * wd, 131), P_(120 - 44 * wd, 153)) CH(5, 2, 0, 0, B_HORN, P_(120 + 34 * wd, 131), P_(120 + 44 * wd, 153))
    SEC(2); bn(96, 118, 88 - w, 56, 4.2f, 0, 0, 0); bn(140, 122, 156 + w, 62, 4.2f, 0, 0, 0); front_skull(122, 112 + 2 * w, 0.62f, v / 4u, 0.6f, k);
    for (i = 0; i < 5u; i++) blob(S_ORGAN, 120 + 34 * wd * (2.0f * eh(i + 2u) - 1.0f), 104 + 24 * (1.0f - (eh(i + 9u) + 0.25f * vz.t - fm_floorf(eh(i + 9u) + 0.25f * vz.t))), 3 + 3 * eh(i), 3 + 3 * eh(i), 0.05f, 2);
    SEC(3); for (j = 0; j < 3u; j++) { float px = 96 + 24 * (float)j, py = 70; for (i = 1; i < 8u; i++) { float X = 96 + 24 * (float)j + (3 + 1.6f * (float)i) * fm_sin_turns(0.16f * (float)i - 0.35f * vz.t + 0.3f * (float)j) + 4 * awave(0, i * 7u + j), Y = 70 - 8.0f * (1.0f + 0.35f * L) * (float)i; bn(px, py, X, Y, i < 5u ? 1.5f : 1.3f, 0, 0, i < 4u ? 0u : (uint32_t)B_VEIN); px = X; py = Y; } }
    core_(120, 86, 6, T); lead_(0, 120, 86); lead_(1, 120, 28); lead_(2, 120 - 42 * wd, 122); lead_(3, 120 + 50 * wd, 96);
}
static void o_mol(uint32_t v, float T, float L, float U, float k, float w)      /* the formula, grown over with flesh: atoms are joints, bonds are bones */
{
    static const uint8_t WHICH[16] = {0, 3, 2, 0, 13, 6, 7, 9, 14, 8, 11, 12, 4, 10, 15, 5};
    const mol_t *m = &MOL[WHICH[v & 15u]];
    float lx = 99, hx = -99, ly = 99, hy = -99, z, X[27], Y[27], cx = 0, cy = 0;
    uint32_t j, np = 0, nb;
    for (nb = 0; nb < 27u && (m->b[nb][0] || (m->b[nb][1] & 31u)); nb++) { uint32_t a = m->b[nb][0], b = m->b[nb][1] & 31u; if (a >= np) np = a + 1u; if (b >= np) np = b + 1u; }
    if (np > 27u) np = 27u;
    for (j = 0; j < np; j++) { lx = fm_minf(lx, m->p[j][0]); hx = fm_maxf(hx, m->p[j][0]); ly = fm_minf(ly, m->p[j][1]); hy = fm_maxf(hy, m->p[j][1]); }
    z = fm_minf(170.0f / (hx - lx), 112.0f / (hy - ly));
    for (j = 0; j < np; j++) { float q = (1.5f + 3.5f * k) * fm_sin_turns(vz.t * 0.3f + 0.17f * (float)j); X[j] = 120 + z * (1.0f + 0.12f * L) * ((float)m->p[j][0] - 0.5f * (lx + hx)) + q; Y[j] = 82 + z * (1.0f + 0.12f * U) * ((float)m->p[j][1] - 0.5f * (ly + hy)) + 0.7f * q; }
    for (j = 0; j < nb; j++) {
        uint32_t a = m->b[j][0], b = m->b[j][1] & 31u; float dx = X[b] - X[a], dy = Y[b] - Y[a], l = 1.0f / fm_maxf(1.0f, fm_sqrtf(dx * dx + dy * dy));
        SEC(0); an.cb = j; bn(X[a], Y[a], X[b], Y[b], 4.0f, 7.5f, 7.5f, 0);
        if (m->b[j][1] & DB) { SEC(1); an.cb = j; bn(X[a] + dx * 0.2f + dy * l * 5.5f, Y[a] + dy * 0.2f - dx * l * 5.5f, X[b] - dx * 0.2f + dy * l * 5.5f, Y[b] - dy * 0.2f - dx * l * 5.5f, 1.7f, 0, 0, 0); }
    }
    for (j = 0; j < 6u && j < np; j++) { cx += X[j] / 6.0f; cy += Y[j] / 6.0f; }
    (void)w; core_(cx, cy, 5.4f, T); lead_(0, cx, cy); lead_(1, X[np - 1u], Y[np - 1u]); lead_(2, X[2], Y[2]); lead_(3, X[np > 9u ? 9u : np - 1u], Y[np > 9u ? 9u : np - 1u]);
}
/* THE DARK SEVEN (1.12). Up to 1.11 one sun with a ring stood for all of these eleven sounds, and the player saw five times the same picture */
static void o_void(uint32_t v, float T, float L, float U, float k, float w)      /* a hole that somebody holds open from within */
{
    pt_t q[14]; uint32_t i; const float R = 36.0f + 6.0f * L + 4.0f * k; (void)v;
    for (i = 0; i < 14u; i++) { float a = (float)i / 14.0f, z = R * (i & 1u ? 0.86f : 1.08f + 0.12f * gene(i)) + 5.0f * awave(0, i * 4u); q[i] = P_(120 + 1.15f * z * fm_sin_turns(a), 80 + 0.86f * z * fm_sin_turns(a + 0.25f)); }
    shape(S_BODY, q, 14, 1);
    for (i = 0; i < 4u; i++) { float z = R * (0.80f - 0.17f * (float)i); blob(S_ORGAN, 120 + (3 * w + 2) * (float)i, 80 + (3.0f + 2.0f * U) * (float)i, 1.15f * z, 0.86f * z, 0.07f + 0.10f * a_e, 3 + i); }      /* it goes down, and not straight */
    for (i = 0; i < 5u; i++) {
        float a = 0.2f * (float)i + 0.07f + 0.012f * w * (i & 1u ? 1.0f : -1.0f), c = fm_sin_turns(a + 0.25f), n = fm_sin_turns(a), x = 120 + 1.22f * (R + 17) * c, y = 80 + 0.95f * (R + 17) * n;
        SEC(1u + i); bone_hand(x, y, a + 0.5f, 29.0f, 0.75f + 0.5f * k, i & 1u ? 1.0f : -1.0f, 1.4f, 1.3f, 4);
        CH(3.4f, 2.0f, 2.4f, 0.6f, 0, P_(x, y), P_(x + 15 * c + 4 * n, y + 13 * n - 4 * c), P_(x + 31 * c, y + 27 * n))
    }
    core_(128, 92, 4.0f, T); lead_(0, 120, 80); lead_(1, 120 - R, 80); lead_(2, 120, 80 + R); lead_(3, 120 + R, 80);
}
static void o_spiral(uint32_t v, float T, float L, float U, float k, float w)      /* a spine that winds down into nothing, and the one who falls at its end */
{
    uint32_t i; float px = 0, py = 0; const float tr = -0.03f * vz.t; (void)v;
    for (i = 0; i < 40u; i++) {
        float a = tr + (0.064f + 0.012f * U) * (float)i, z = (74.0f + 8.0f * L) * fm_exp2f(-0.082f * (float)i) + 3.0f * awave(0, i) * (1.0f - 0.02f * (float)i), c = fm_sin_turns(a + 0.25f), n = fm_sin_turns(a), x = 120 + 1.12f * z * c, y = 80 + 0.86f * z * n, l = z * (0.17f + 0.05f * k);
        if (i) { SEC(0); bn(px, py, x, y, 0.4f + 0.062f * z, 0.09f * z, 0.09f * z, 0); }
        SEC(1); bn(x, y, x + l * c - 0.35f * l * n, y + 0.8f * (l * n + 0.35f * l * c), 0.4f + 0.030f * z, 0, 0, B_HORN); if (i < 30u) { SEC(2); bn(x, y, x - 0.75f * l * c - 0.3f * l * n, y - 0.6f * l * n, 0.4f + 0.022f * z, 0, 0, B_HORN | B_FAR); }
        px = x; py = y;
    }
    SEC(3); { float z = 0.52f, X = 120 + 2 * w, Y = 80; SH(S_BONE, 1, P_(X - 13 * z, Y - 13 * z), P_(X, Y - 17 * z), P_(X + 13 * z, Y - 13 * z), P_(X + 12 * z, Y), P_(X + 6 * z, Y + 18 * z), P_(X - 6 * z, Y + 18 * z), P_(X - 12 * z, Y)) SH(S_HOLE, 1, P_(X - 9 * z, Y - 6 * z), P_(X - 2 * z, Y - 3 * z), P_(X - 6 * z, Y + 2 * z)) SH(S_HOLE, 1, P_(X + 9 * z, Y - 6 * z), P_(X + 2 * z, Y - 3 * z), P_(X + 6 * z, Y + 2 * z)) SH(S_HOLE, 1, P_(X - 3 * z, Y + (8 - 3 * k) * z), P_(X + 3 * z, Y + (8 - 3 * k) * z), P_(X + 2 * z, Y + (14 + 3 * k) * z), P_(X - 2 * z, Y + (14 + 3 * k) * z)) }
    core_(120, 80, 3.2f, T); lead_(0, 120, 80); lead_(1, 40, 80); lead_(2, 120, 140); lead_(3, 200, 80);
}
static void o_black(uint32_t v, float T, float L, float U, float k, float w)      /* a black sun: a skull, and its light is arms that feel about. A dead star: most of them are broken off */
{
    uint32_t i, dead = v < 8u, n = 13; const float R = 33.0f + 3.0f * k; pt_t q[10];
    for (i = 0; i < 10u; i++) { float a = 0.1f * (float)i; q[i] = P_(120 + 1.08f * R * fm_sin_turns(a), 80 + 0.92f * R * fm_sin_turns(a + 0.25f)); } shape(S_BODY, q, 10, 2);
    for (i = 0; i < n; i++) {
        float a = (float)i / (float)n + 0.008f * w, l = (0.75f + 0.5f * gene(i)) * (30.0f + 9.0f * L) * (dead && i % 3u ? 0.30f : 1.0f), b = 0.035f * fm_sin_turns(0.23f * vz.t + 0.37f * (float)i) + 0.05f * (i & 1u ? 1.0f : -1.0f), x = 120, y = 80, z = R + 3; uint32_t j; pt_t c[5];
        for (j = 0; j < 5u; j++) { float g = a + b * (float)(j * j) * 0.35f * (dead ? 0.4f : 1.0f); (void)x; (void)y; c[j] = P_(120 + 1.08f * z * fm_sin_turns(g + 0.25f), 80 + 0.92f * z * fm_sin_turns(g)); z += 0.25f * l; }
        SEC(1); chain(c, 5, dead ? 4.6f : 5.2f, dead && i % 3u ? 3.6f : 0.7f, 1.4f, 0.3f, B_HORN);
    }
    SEC(2); front_skull(120, 78 - 3 * U, 1.28f, dead ? 1u : 3u, 0.0f, k);
    if (dead) { SEC(3); SH(S_LINE, 1, P_(108, 52), P_(114, 62), P_(110, 68), P_(117, 76)) SH(S_LINE, 1, P_(114, 62), P_(121, 65)) }
    core_(120, 62 - 3 * U, 3.0f, T); lead_(0, 120, 62); lead_(1, 60, 80); lead_(2, 120, 130); lead_(3, 180, 80);
}
static void o_moon(uint32_t v, float T, float L, float U, float k, float w)      /* a moon that bleeds; in an eclipse something has bitten into it */
{
    uint32_t i, ecl = v < 6u; const float R = 46.0f, y = 70.0f + 1.5f * w - 4.0f * U; pt_t q[16];
    for (i = 0; i < 9u; i++) { float a = 0.10f + 0.10f * (float)i; q[i] = P_(120 + R * fm_sin_turns(a + 0.5f) * 1.05f, y + 0.94f * R * fm_sin_turns(a + 0.75f)); }      /* its back, from horn to horn */
    for (i = 0; i < 7u; i++) { float a = 0.86f - 0.12f * (float)i, z = R * 0.74f; q[9u + i] = P_(120 + (ecl ? 3.0f : 17.0f) + (z * fm_sin_turns(a + 0.5f)) * 1.05f, y - 1 + 0.94f * z * fm_sin_turns(a + 0.75f)); }
    shape(S_BONE, q, 16, 1);
    SEC(1); for (i = 0; i < 6u; i++) { static const int8_t C[6][3] = {{-36, -10, 4}, {-28, 20, 5}, {-38, 8, 2}, {-14, 36, 3}, {-20, -32, 3}, {4, 39, 2}}; blob(S_HOLE, 120 + C[i][0], y + C[i][1], C[i][2], C[i][2] * 0.8f, 0.1f, 3); }
    if (!ecl) { SEC(2); SH(S_HOLE, 1, P_(84, y - 1), P_(91, y - 6), P_(99, y - 4), P_(92, y + 1)) SEC(3); for (i = 0; i < 8u; i++) { float x = 86.0f + 9.5f * (float)i, t = x - 120, y0 = y + 0.92f * fm_sqrtf(fm_maxf(0.0f, R * R - t * t)), f = 0.11f * vz.t + gene(i); f -= fm_floorf(f); { float l = (10.0f + 30.0f * gene(i + 9u)) * (1.0f + 0.4f * L) + 6 * k; bn(x, y0 - 3, x, y0 + l, 3.4f, 0.6f, 0.6f, B_HORN); bn(x, y0 + l + 4 + 16 * f, x, y0 + l + 7 + 18 * f, 2.6f * (1.0f - f) + 0.6f, 0, 0, 0); } } }      /* it runs down and drips */
    else { SEC(2); for (i = 0; i < 9u; i++) { float a = 0.10f + 0.20f * (float)i / 1.8f, z = R * 0.66f; bn(123 + z * 1.05f * fm_sin_turns(a + 0.5f), y + 0.94f * z * fm_sin_turns(a + 0.75f), 123 + (z - 11 - 5 * k) * 1.05f * fm_sin_turns(a + 0.51f), y + 0.94f * (z - 11 - 5 * k) * fm_sin_turns(a + 0.76f), 4.0f, 0, 0, B_HORN); }      /* teeth on the edge of the shadow */
        SEC(3); for (i = 0; i < 22u; i++) { float a = (float)i / 22.0f + 0.006f * w, z = R + 5, l = 5.0f + 15.0f * (1.0f + 0.5f * L) * gene(i) + 6.0f * fm_fabsf(awave(0, i * 2u)); bn(120 + 1.05f * z * fm_sin_turns(a), y + 0.94f * z * fm_sin_turns(a + 0.25f), 120 + 1.05f * (z + l) * fm_sin_turns(a), y + 0.94f * (z + l) * fm_sin_turns(a + 0.25f), 1.2f, 0, 0, i & 1u ? (uint32_t)B_FAR : 0u); } }
    core_(125, y, 4.0f, T); lead_(0, 125, y); lead_(1, 90, 130); lead_(2, 80, y); lead_(3, 160, y - 20);
}
static void o_quake(uint32_t v, float T, float L, float U, float k, float w)      /* the ground has torn, and something underneath has felt it */
{
    static const int8_t Z[7] = {0, 9, -5, 8, -7, 5, 0}; uint32_t i, j; const float op = 13.0f + 7.0f * L + 8.0f * k; (void)v;
    for (i = 0; i < 2u; i++) {
        const float m = i ? 1.0f : -1.0f, dy = m * (5.0f + 3.0f * k + 4.0f * U); pt_t e[7]; SEC(1u + i);
        for (j = 0; j < 7u; j++) e[j] = P_(120 + Z[j] + m * op * (1.0f - 0.145f * (float)j), 62 + 13.5f * (float)j + dy);
        shape(S_LINE, e, 7, 1); SH(S_LINE, 1, e[0], P_(120 + m * 44, 58 + dy), P_(120 + m * 62, 63 + dy), P_(120 + m * 92, 60 + dy))
        for (j = 1; j < 5u; j++) { float y = e[j].y + 3, x = e[j].x + m * 7; SH(S_LINE, 2, P_(x, y), P_(x + m * 20, y - 3 + 5 * gene(j)), P_(x + m * 42, y + 3 * awave(j, 20)), P_(x + m * (64 - 7 * (float)j), y + 2)) }      /* what lies on what */
        for (j = 0; j < 6u; j++) bn(e[j].x, e[j].y + 5, e[j].x - m * (6 + 5 * gene(j + 6u * i)), e[j].y + 9, 4.0f, 0, 0, B_HORN);      /* it has teeth */
        for (j = 0; j < 4u; j++) { float h = 18.0f + 13.0f * (float)j, x = 120 + m * h * 1.25f, y = 50 - 9 * gene(j + 11u) - 10 * k * gene(j + 3u) + dy; SH(S_BONE, 1, P_(x, y), P_(x + 5, y + 3), P_(x + 2, y + 8)) }
    }
    SEC(3); bone_hand(120 + 2 * w, 66 - 5 * k, -0.25f + 0.01f * w, 48, 0.35f + 0.6f * k, 1, 1.2f, 1.6f, 4);
    CH(3.8f, 4.6f, 2, 2, 0, P_(120 + 2 * w, 66 - 5 * k), P_(119, 92), P_(122, 122))
    core_(121, 134, 4.0f, T); lead_(0, 121, 134); lead_(1, 100, 62); lead_(2, 120, 100); lead_(3, 150, 60);
}
static void o_maw(uint32_t v, float T, float L, float U, float k, float w)      /* a mouth with no beast: ring in ring of teeth, and each turns the other way */
{
    uint32_t i, j; const int worm = v < 12u; const float X = 120 + 2 * w; (void)U;
    for (i = 0; i < 4u; i++) {
        const float R = (62.0f - 14.5f * (float)i) * (1.0f + 0.05f * (float)i * k) + 3.0f * L, x = X + (worm ? 5.0f : 1.5f) * (float)i, y = 80 + (worm ? 3.5f : 0.0f) * (float)i, tr = (i & 1u ? -0.02f : 0.02f) * vz.t; const uint32_t n = 17u - 3u * i; const float l = (13.0f - 1.6f * (float)i) * (1.0f + 0.3f * k);
        blob(i ? S_ORGAN : S_BODY, x, y, 1.1f * R, 0.86f * R, 0.035f + 0.08f * a_e, 5 + i);
        SEC(1u + i); for (j = 0; j < n; j++) { float a = (float)j / (float)n + tr, c = fm_sin_turns(a + 0.25f), s_ = fm_sin_turns(a), g = l * (j & 1u ? 0.7f : 1.0f); bn(x + 1.1f * (R - 1) * c, y + 0.86f * (R - 1) * s_, x + 1.1f * (R - g) * c - 2.0f * s_, y + 0.86f * (R - g) * s_ + 2.0f * c, 5.2f - 0.7f * (float)i, 0, 0, B_HORN); }
    }
    if (worm) { SEC(6); for (i = 0; i < 9u; i++) { float a = 0.02f + 0.052f * (float)i + 0.27f, z = 74 + 2.4f * (float)i; SH(S_LINE, 2, P_(X + 1.05f * z * fm_sin_turns(a), 80 + 0.80f * z * fm_sin_turns(a + 0.25f)), P_(X + 1.05f * (z + 7) * fm_sin_turns(a + 0.014f), 80 + 0.80f * (z + 7) * fm_sin_turns(a + 0.264f)), P_(X + 1.05f * (z + 13) * fm_sin_turns(a - 0.01f), 80 + 0.80f * (z + 13) * fm_sin_turns(a + 0.24f))) } }
    core_(X + (worm ? 17 : 5), 80 + (worm ? 12 : 0), 3.4f, T); lead_(0, X, 80); lead_(1, 60, 80); lead_(2, 120, 130); lead_(3, 180, 80);
}
static void o_burst(uint32_t v, float T, float L, float U, float k, float w)      /* somebody has flown to pieces: bones, splinters, and the skull still looks */
{
    uint32_t i; const int up = v > 13u ? 0 : 1; const float g = 1.0f + 0.22f * k + 0.18f * L;      /* GUNPOWDER goes up out of the ground, a SUPERNOVA to all sides */
    for (i = 0; i < 11u; i++) {
        float a = up ? 0.53f + 0.044f * (float)i + 0.02f * gene(i) : (float)i / 11.0f + 0.05f * gene(i), c = fm_sin_turns(a + 0.25f), n = fm_sin_turns(a), z = (up ? 34.0f + 38.0f * gene(i + 4u) : 38.0f + 22.0f * gene(i + 4u)) * g, l = 9.0f + 8.0f * gene(i + 15u), b = a + 0.25f * (gene(i + 30u) - 0.5f) + 0.02f * vz.t * (i & 1u ? 1.0f : -1.0f), y0 = up ? 124.0f : 80.0f, x = 120 + 1.12f * z * c, y = y0 + (up ? 1.25f : 0.9f) * z * n, dx = l * fm_sin_turns(b + 0.25f), dy = l * fm_sin_turns(b);
        SEC(1); bn(x - dx, y - dy, x + dx, y + dy, 3.4f, 1.2f, 1.2f, 0); bn(x - dx - 0.22f * dy, y - dy + 0.22f * dx, x - dx + 0.22f * dy, y - dy - 0.22f * dx, 4.2f, 0, 0, 0); bn(x + dx - 0.22f * dy, y + dy + 0.22f * dx, x + dx + 0.22f * dy, y + dy - 0.22f * dx, 4.2f, 0, 0, 0);
        SEC(2); bn(120 + 1.1f * 0.42f * z * c, y0 + 0.42f * z * n, 120 + 1.1f * 0.76f * z * c, y0 + 0.76f * z * n, 1.8f, 0, 0, B_HORN);
        SEC(3); { float q = 1.36f * z, X = 120 + 1.12f * q * fm_sin_turns(a + 0.29f), Y = y0 + (up ? 1.1f : 0.86f) * q * fm_sin_turns(a + 0.04f); SH(S_BONE, 1, P_(X, Y), P_(X + 4, Y + 2), P_(X + 1, Y + 6)) }
    }
    SEC(4); front_skull(120 + 2 * w, (up ? 124.0f : 78.0f) - 4 * U, up ? 0.9f : 1.0f, 1u, 0.0f, k);
    core_(120 + 2 * w, (up ? 112.0f : 65.0f) - 4 * U, 3.0f, T); lead_(0, 120, 80); lead_(1, 60, 60); lead_(2, 180, 60); lead_(3, 120, 120);
}
static void o_skull(uint32_t v, float T, float L, float U, float k, float w)      /* a beast's skull on what is left of its neck: what it sees with now is its brow. LENGTH: its horns */
{
    float z = 1.95f, x = 120.0f + 2.0f * w, y = 84.0f - 7.0f * U - 2.0f * k; uint32_t i;
    SEC(1); for (i = 0; i < 4u; i++) { float Y = y + 34 + 8.5f * (float)i, X = x + 2.6f * (float)i * w; bn(X - 9 + (float)i, Y, X + 9 - (float)i, Y, 3.4f, 4, 4, 0); bn(X, Y - 5, X, Y + 4, 2.4f, 7, 6, 0); }
    SEC(2); front_skull(x, y, z, 3u - (v / 2u & 3u) == 3u ? 1u : 3u - (v / 2u & 3u), 0.92f * (1.0f + 0.30f * L), k);
    SEC(3); SH(S_LINE, 2, P_(x - 1, y + 2), P_(x + 1.5f, y + 14), P_(x - 1, y + 26), P_(x + 1, y + 37)) SH(S_LINE, 2, P_(x + 12, y - 27), P_(x + 9, y - 18), P_(x + 14, y - 13)) SH(S_LINE, 2, P_(x - 14, y + 17), P_(x - 11, y + 24), P_(x - 11, y + 33))
    bn(x - 20, y - 4, x - 26, y + 12, 0, 6, 4, B_FLESH); bn(x + 20, y - 4, x + 26, y + 12, 0, 6, 4, B_FLESH);
    core_(x, y - 21, 5.0f, T); lead_(0, x, y - 21); lead_(1, x - 48 - 12 * L, y - 38); lead_(2, x + 10, y + 46); lead_(3, x + 22, y + 4);
}
static void o_bell(uint32_t v, float T, float L, float U, float k, float w)      /* cracked, on its yoke; the tongue in it is a thigh bone. LENGTH: the tongue, TUNE: how wide it opens */
{
    float W = 1.0f + 0.20f * U, a = 0.035f * w + ((a_hit & 1u) ? 0.045f : -0.045f) * k, sa = fm_sin_turns(a), ca = fm_sin_turns(a + 0.25f), H = 88.0f; uint32_t i;
#define E_(X, Y) P_(120 + (X) * ca - (Y) * sa, 44 + (X) * sa + (Y) * ca)
    SH(S_BODY, 3, E_(-10, 2), E_(-20 * W, 12), E_(-24 * W, 40), E_(-29 * W, 64), E_(-44 * W, H), E_(0, H + 6), E_(44 * W, H), E_(29 * W, 64), E_(24 * W, 40), E_(20 * W, 12), E_(10, 2))
    SEC(1); bn(76, 36, 164, 36, 4.2f, 5, 5, 0); bn(108, 36, 114, 48, 2.6f, 3, 3, 0); bn(132, 36, 126, 48, 2.6f, 3, 3, 0);
    SEC(2); SH(S_LINE, 3, E_(-24 * W, 40), E_(-10, 45), E_(10, 45), E_(24 * W, 40)) SH(S_LINE, 3, E_(-29 * W, 64), E_(-12, 71), E_(12, 71), E_(29 * W, 64)) SH(S_LINE, 3, E_(-41 * W, H - 5), E_(-15, H + 1), E_(15, H + 1), E_(41 * W, H - 5))
    for (i = 0; i < 5u; i++) { float u = -16.0f + 8.0f * (float)i; pt_t p = E_(u * W, 50), q = E_((u + 4) * W, 57), o = E_((u + (v & 1u ? 0.0f : 8.0f)) * W, 64); bn(p.x, p.y, q.x, q.y, 1.4f, 0, 0, B_VEIN); bn(q.x, q.y, o.x, o.y, 1.4f, 0, 0, B_VEIN); }
    SEC(3); { pt_t p = E_(34 * W, H), q = E_(25 * W, 74), o = E_(29 * W, 62), z = E_(19 * W, 48); bn(p.x, p.y, q.x, q.y, 2.4f, 0, 0, 0); bn(q.x, q.y, o.x, o.y, 1.9f, 0, 0, 0); bn(o.x, o.y, z.x, z.y, 1.4f, 0, 0, 0); }      /* the crack */
    SEC(4); { float b = -1.1f * a, l = 84.0f + 14.0f * L, X = 120 + l * fm_sin_turns(b), Y = 52 + l * fm_sin_turns(b + 0.25f); bn(120, 52, X, Y, 4.6f, 3, 4, 0); core_(X, Y + 6, 6.0f, T); lead_(0, X, Y + 6); lead_(1, mixf(120, X, 0.6f), mixf(52, Y, 0.6f)); }
    { pt_t p = E_(28 * W, 70), q = E_(44 * W, H); an.lead[2] = pt_(shx(p.x), shy(p.y)); an.lead[3] = pt_(shx(q.x), shy(q.y)); }
#undef E_
}
static void o_ribs(uint32_t v, float T, float L, float U, float k, float w)      /* a chest, open; it breathes, and what beats hangs in it. LENGTH: how far down the ribs go, TUNE: how wide the breath */
{
    float br = 1.0f + 0.16f * U + 0.05f * w + 0.07f * k, y0 = 48.0f; uint32_t i, n = 7u;
    for (i = 0; i < 9u; i++) bn(120, y0 - 8 + 10.0f * (float)i, 120, y0 + 1 + 10.0f * (float)i, 4.0f, 6, 6, 0);
    SEC(1); for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f; CH(3.0f, 2.4f, 5, 4, 0, P_(120 + m * 4, y0 - 2), P_(120 + m * 22 * br, y0 - 8), P_(120 + m * 46 * br, y0 - 5 - 3 * k)) CH(2.6f, 2.2f, 5, 3, 0, P_(120 + m * 46 * br, y0 - 5 - 3 * k), P_(120 + m * 54 * br, y0 + 22), P_(120 + m * (60 + 3 * w) * br, y0 + 48)) }
    for (i = 0; i < 2u * n; i++) {
        static const uint8_t RW[7] = {25, 33, 38, 41, 40, 36, 28};
        float m = i & 1u ? 1.0f : -1.0f, q = (float)(i / 2u), y = y0 + 4 + 10.5f * q, z = (float)RW[i / 2u] * br, d = (12.0f + 2.2f * q) * (1.0f + 0.45f * L), in = i / 2u < 5u ? 5.0f : 15.0f;
        SEC(2u + (i & 1u)); an.cb = 8u * (i / 2u);
        CH(2.7f, 1.8f, 3.4f, 2.6f, 0, P_(120 + m * 4, y), P_(120 + m * z * 0.72f, y - 3), P_(120 + m * z, y + 0.42f * d), P_(120 + m * z * 0.82f, y + 0.86f * d), P_(120 + m * (z * 0.45f + in * 0.4f), y + d))
    }
    SEC(4); blob(S_ORGAN, 104 - 4 * br, 86, 11 * br, 19, 0.06f, 3); blob(S_ORGAN, 138 + 4 * br, 88, 11 * br, 18, 0.06f, 4 + v % 3u);
    core_(124, 82, 7.0f, T); lead_(0, 124, 82); lead_(1, 120 - 28 * br, y0 + 68 + 14 * L); lead_(2, 142, 100); lead_(3, 120 + 41 * br, y0 + 40);
}
static void o_eye(uint32_t v, float T, float L, float U, float k, float w)      /* an eye with its nerve; it looks about, and at the blow at you. LENGTH: the nerve, TUNE: where it looks */
{
    float R = 40.0f, x = 104.0f, y = 80.0f, g = 1.0f - k, lx = (9.0f * w + 7.0f * (gene(3) - 0.5f)) * g - 5.0f * (1.0f - g), ly = (-13.0f * U) * g, l = 1.0f + 0.35f * L, a; uint32_t i, j;
    blob(S_BODY, x, y, R, R * 0.96f, 0.012f, 3);
    SEC(1); CH(0, 0, 11, 6, B_FLESH, P_(x + 34, y + 12), P_(x + 34 + 22 * l, y + 26 + 4 * w), P_(x + 34 + 40 * l, y + 48 - 3 * w), P_(x + 34 + 62 * l, y + 52)) CH(1.6f, 1.4f, 0, 0, 0, P_(x + 34, y + 12), P_(x + 34 + 22 * l, y + 26 + 4 * w), P_(x + 34 + 40 * l, y + 48 - 3 * w), P_(x + 34 + 62 * l, y + 52))
    SEC(2); for (i = 0; i < 9u; i++) {                /* the veins, from behind towards what sees */
        float X, Y, r = R * 0.95f, dx, dy; a = 0.04f + 0.115f * (float)i + 0.03f * gene(i); X = x + r * fm_sin_turns(a + 0.25f); Y = y + r * fm_sin_turns(a);
        for (j = 0; j < 3u; j++) { r -= 6.5f; a += 0.022f * (eh(i * 5u + j + a_seed) - 0.5f) * 2.0f; dx = x + r * fm_sin_turns(a + 0.25f); dy = y + r * fm_sin_turns(a); bn(X, Y, dx, dy, 1.3f, 0, 0, B_VEIN); X = dx; Y = dy; } }
    SEC(3); blob(S_ORGAN, x + lx, y + ly, 20, 19.5f, 0.02f, 5); blob(S_ORGAN, x + lx, y + ly, 17, 16.5f, 0.04f, 7);
    for (i = 0; i < 14u; i++) { float ra = 0.5f * (10.0f + 5.0f * T); a = (float)i / 14.0f; bn(x + lx + (ra + 4) * fm_sin_turns(a), y + ly + (ra + 4) * fm_sin_turns(a + 0.25f), x + lx + 16.0f * fm_sin_turns(a + 0.012f), y + ly + 15.5f * fm_sin_turns(a + 0.262f), 1.5f, 0, 0, 0); }
    SEC(4); for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f, o = 1.0f - 0.12f * w; CH(2.2f, 1.4f, 4, 2, 0, P_(x + 30, y + m * 27), P_(x + 52, y + m * (38 + 4 * o)), P_(x + 78, y + m * 40 * (i ? 0.72f : 1.0f) - 4)) }      /* what turned it */
    core_(x + lx, y + ly, 7.0f + (float)(v & 1u), T); lead_(0, x + lx, y + ly); lead_(1, x + 34 + 40 * l, y + 48 - 3 * w); lead_(2, x - 26, y + 24); lead_(3, x + lx + 14, y + ly - 10);
}
static void o_plant(uint32_t v, float T, float L, float U, float k, float w)      /* a mandrake: the root is a man, asleep; over the ground trumpets that open at the blow. LENGTH: the stem, TUNE: how wide they open */
{
    float gy = 92.0f, top = 54.0f - 13.0f * L, sw = 4.0f * w, op = (1.0f + 0.35f * U) * (1.0f + 0.22f * k); uint32_t i, j, n = 3u + v % 3u;
    SH(S_LINE, 4, P_(44, gy + 3), P_(82, gy - 1), P_(120, gy), P_(158, gy - 1), P_(196, gy + 3))      /* the ground */
    SEC(1); CH(2.6f, 2.0f, 9, 8, 0, P_(120, gy), P_(121, gy + 12), P_(119, gy + 26)) CH(2.4f, 1.4f, 7, 2, 0, P_(119, gy + 26), P_(108, gy + 40), P_(104 - 3 * gene(1), gy + 58)) CH(2.4f, 1.4f, 7, 2, 0, P_(119, gy + 26), P_(132, gy + 39), P_(134 + 4 * gene(2), gy + 58))
    CH(2.0f, 1.2f, 5, 1.6f, 0, P_(119, gy + 7), P_(100, gy + 14), P_(88, gy + 27 + 3 * k)) CH(2.0f, 1.2f, 5, 1.6f, 0, P_(121, gy + 7), P_(141, gy + 13), P_(154, gy + 24 - 3 * k))
    SEC(2); for (i = 0; i < 7u; i++) { static const uint8_t AT[7][2] = {{104, 58}, {134, 58}, {88, 27}, {154, 24}, {108, 40}, {132, 39}, {119, 26}}; root_((float)AT[i][0], gy + (float)AT[i][1], i & 1u ? 0.10f : 0.38f, 12, 3, i < 4u ? 1u : 0u, a_seed + i * 3u); }
    SEC(3); CH(2.6f, 1.8f, 2.6f, 2, 0, P_(120, gy), P_(118 + 0.4f * sw, mixf(gy, top, 0.5f)), P_(121 + sw, top))
    for (i = 0; i < n; i++) {                         /* leaves with a rib, and the flowers */
        float m = i & 1u ? 1.0f : -1.0f, u = 0.12f + 0.24f * (float)i, X = 119 + sw * u, Y = mixf(gy, top, u), l = 30.0f - 3.0f * (float)i;
        SEC(4u + i);
        SH(S_BODY, 2, P_(X, Y), P_(X + m * l * 0.45f, Y - 12), P_(X + m * l, Y - 7 + sw * m), P_(X + m * l * 0.55f, Y + 2))
        bn(X, Y, X + m * l * 0.9f, Y - 6.5f + sw * m, 1.5f, 0, 0, 0);
    }
    for (i = 0; i < 3u; i++) {
        float a = 0.75f + 0.15f * ((float)i - 1.0f) + 0.012f * w, c = fm_sin_turns(a + 0.25f), s = fm_sin_turns(a), l = i == 1u ? 30.0f : 37.0f, q = 12.0f * op, X = 121 + sw, Y = top, ex = X + c * l, ey = Y + s * l;
        SEC(8u + i);
        SH(S_BODY, 2, P_(X, Y), P_(X + c * l * 0.55f - s * 3.4f, Y + s * l * 0.55f + c * 3.4f), P_(ex - s * q, ey + c * q), P_(ex + c * 4, ey + s * 4), P_(ex + s * q, ey - c * q), P_(X + c * l * 0.55f + s * 3.4f, Y + s * l * 0.55f - c * 3.4f))
        for (j = 0; j < 3u; j++) { float d = ((float)j - 1.0f) * 0.72f; bn(X + c * l * 0.3f, Y + s * l * 0.3f, ex - s * q * d, ey + c * q * d, 1.5f, 0, 0, 0); }
    }
    core_(120, gy + 15, 5.4f, T); lead_(0, 120, gy + 15); lead_(1, 119 + 0.4f * sw, mixf(gy, top, 0.45f)); lead_(2, 134, gy + 56); lead_(3, 121 + sw + 26, top - 26);
}
/* Who lives in which sound. Most of a track is one kind that grows from sound to sound; where a name asks for it, a thing of the rite stands in its way */
enum { A_SHAMAN, A_SNAKE, A_MOTH, A_HAND, A_SPIDER, A_MASK, A_FUNGI, A_STAG, A_BEAST, O_DRUM, O_DOLL, O_ALTAR, O_CANDLES, O_VEVE, O_HEART, O_COFFIN, O_POT, O_MOL, O_VOID, O_SKULL, O_BELL, O_RIBS, O_EYE, O_PLANT, O_SPIRAL, O_BLACK, O_MOON, O_QUAKE, O_MAW, O_BURST };
/* GREEN is what lives or burns: hearts, eyes, flames, what boils. In all the others the light is only there while they sound (the player: it stood in many pictures only for the sake of it) */
#define LIVES (1u << A_SHAMAN | 1u << A_SNAKE | 1u << A_MOTH | 1u << A_SPIDER | 1u << A_STAG | 1u << A_BEAST | 1u << O_DOLL | 1u << O_CANDLES | 1u << O_HEART | 1u << O_POT | 1u << O_SKULL | 1u << O_RIBS | 1u << O_EYE)
static float an_live = 1.0f;
static const struct { void (*draw)(uint32_t, float, float, float, float, float); uint8_t z0, z1, y; } FIGS[] = {      /* its size at the first sound and at the last, in hundredths; the height of the sheet that stays where it is */
    [A_SHAMAN] = {c_kick, 68, 88, 152}, [A_SNAKE] = {c_bass, 84, 92, 150}, [A_MOTH] = {c_hat, 62, 86, 84}, [A_HAND] = {c_clap, 68, 86, 158}, [A_SPIDER] = {c_perc, 66, 85, 88}, [A_MASK] = {c_acid, 66, 84, 154},
    [A_FUNGI] = {c_stab, 76, 86, 152}, [A_STAG] = {c_drone, 66, 85, 152}, [A_BEAST] = {c_beast, 72, 90, 150}, [O_DRUM] = {o_drum, 70, 84, 152}, [O_DOLL] = {o_doll, 72, 82, 90}, [O_ALTAR] = {o_altar, 74, 86, 152},
    [O_CANDLES] = {o_candles, 74, 88, 152}, [O_VEVE] = {o_veve, 74, 86, 82}, [O_HEART] = {o_heart, 76, 86, 90}, [O_COFFIN] = {o_coffin, 74, 84, 86}, [O_POT] = {o_pot, 76, 86, 150}, [O_MOL] = {o_mol, 76, 88, 84}, [O_VOID] = {o_void, 78, 86, 82}, [O_SPIRAL] = {o_spiral, 80, 86, 82}, [O_BLACK] = {o_black, 78, 86, 82}, [O_MOON] = {o_moon, 78, 86, 82}, [O_QUAKE] = {o_quake, 78, 86, 90}, [O_MAW] = {o_maw, 78, 86, 82}, [O_BURST] = {o_burst, 78, 86, 86},
    [O_SKULL] = {o_skull, 74, 88, 90}, [O_BELL] = {o_bell, 74, 88, 88}, [O_RIBS] = {o_ribs, 74, 90, 90}, [O_EYE] = {o_eye, 74, 90, 88}, [O_PLANT] = {o_plant, 74, 86, 92}};
static const uint8_t FIG[NT][NSND] = {
    {O_DRUM, A_SHAMAN, A_SHAMAN, O_ALTAR, A_SHAMAN, A_SHAMAN, A_SHAMAN, O_COFFIN, O_EYE, A_MASK, O_SKULL, A_SHAMAN, A_SNAKE, O_DRUM, O_HEART, A_SHAMAN, A_HAND, A_SHAMAN, O_VEVE, O_RIBS, O_BELL, A_STAG, O_COFFIN, O_MAW},
    {A_SNAKE, A_SNAKE, A_SNAKE, O_DOLL, A_SNAKE, A_SNAKE, O_HEART, A_SNAKE, O_VEVE, O_MAW, A_SNAKE, A_SNAKE, A_SNAKE, O_CANDLES, O_COFFIN, A_SNAKE, O_SKULL, A_STAG, O_BELL, O_ALTAR, O_DRUM, A_MASK, A_SPIDER, O_COFFIN},
    {A_MOTH, A_MOTH, O_MOON, A_SNAKE, O_CANDLES, A_SPIDER, A_MOTH, A_MOTH, A_MOTH, A_MOTH, A_MOTH, O_BLACK, A_MOTH, O_ALTAR, O_DOLL, A_MOTH, O_SKULL, A_STAG, O_PLANT, O_COFFIN, A_MASK, A_MOTH, O_EYE, O_CANDLES},
    {A_HAND, O_DRUM, O_COFFIN, A_MASK, O_DOLL, O_ALTAR, A_HAND, A_SNAKE, A_MASK, A_HAND, A_MASK, A_HAND, O_VEVE, A_HAND, A_MOTH, O_BURST, O_COFFIN, A_MASK, O_EYE, O_PLANT, O_BURST, A_SNAKE, A_HAND, A_HAND},
    {O_DRUM, A_FUNGI, A_FUNGI, A_FUNGI, A_FUNGI, A_FUNGI, A_FUNGI, A_HAND, A_FUNGI, O_ALTAR, O_MOON, O_DOLL, A_FUNGI, O_CANDLES, A_FUNGI, A_FUNGI, O_BELL, O_RIBS, O_SKULL, A_MASK, O_HEART, O_DRUM, A_FUNGI, O_SKULL},
    {O_MOL, A_MASK, O_MOL, O_POT, A_SNAKE, A_MASK, O_MOL, O_MOL, O_MOL, A_HAND, A_MASK, O_MOL, A_MASK, A_MASK, O_MOL, O_MOL, O_PLANT, O_PLANT, O_MOL, A_FUNGI, O_POT, O_EYE, O_PLANT, O_PLANT},
    {A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST, A_BEAST},
    {O_VOID, O_SPIRAL, O_ALTAR, A_MOTH, A_SPIDER, O_BLACK, A_SPIDER, A_STAG, A_SPIDER, O_COFFIN, A_SPIDER, O_VEVE, A_SPIDER, A_STAG, O_CANDLES, A_SHAMAN, O_QUAKE, O_BELL, O_POT, A_MASK, O_EYE, O_RIBS, O_CANDLES, O_SKULL}};
/* one body of the sixteen: v its number. Small at the first, large at the last */
static void an_make(uint32_t t, uint32_t v, float tone, float len, float tune, float k, float w)
{
    uint32_t f = FIG[t][v], i;
    for (an_nth = 0, i = 0; i < t * NSND + v; i++) an_nth += FIG[i / NSND][i % NSND] == f;
    an.nb = an.ns = an.np = 0;
    an_z = 0.01f * mixf((float)FIGS[f].z0, (float)FIGS[f].z1, v < 15u ? (float)v / 15.0f : 1.0f); an_y = (float)FIGS[f].y; a_seed = snd_seed(t, v);
    if (v > 15u && f != A_BEAST) v -= 8u;            /* grown up, and with a genome of its own */
    SEC(0);
    FIGS[f].draw(v, tone, len, tune, k, w);
}
static void an_copy(abody_t *o, const abody_t *b)
{
    uint32_t i, j;
    for (i = 0; i < b->nb; i++) { for (j = i; j && o->b[j - 1u].key > b->b[i].key; j--) o->b[j] = o->b[j - 1u]; o->b[j] = b->b[i]; }      /* in the order of their keys */
    for (i = 0; i < b->ns; i++) o->s[i] = b->s[i];
    for (i = 0; i < b->np; i++) o->p[i] = b->p[i];
    for (i = 0; i < 4u; i++) o->lead[i] = b->lead[i];
    o->cx = b->cx; o->cy = b->cy; o->cr = b->cr; o->nb = b->nb; o->ns = b->ns; o->np = b->np;
}
static int an_has(const abody_t *b, uint32_t sec) { uint32_t i; for (i = 0; i < b->nb; i++) if (b->b[i].key / 64u == sec) return 1; return 0; }
/* a between b, u 0..1: what both have goes from one to the other; what only one has grows out of where it holds on, or back into it */
static void an_rows(const abody_t *b, uint8_t *o)     /* its bones, part after part from the top down, and in each part as they hang together: a limb turns into a limb and never falls to pieces (up to 1.11 bone by bone by their height: half way there was only a cloud) */
{
    uint32_t i, j, n = 0, k = 0; uint8_t from[40], to[40]; float y[40];
    for (i = 0; i < b->nb && n < 40u; i = j) { float v = 0; for (j = i; j < b->nb && (b->b[j].key / 64u == b->b[i].key / 64u || n == 39u); j++) v += b->b[j].y0 + b->b[j].y1; v /= (float)(j - i); { uint32_t g; for (g = n; g && y[g - 1u] > v; g--) { y[g] = y[g - 1u]; from[g] = from[g - 1u]; to[g] = to[g - 1u]; } y[g] = v; from[g] = (uint8_t)i; to[g] = (uint8_t)j; } n++; }
    for (i = 0; i < n; i++) for (j = from[i]; j < to[i]; j++) o[k++] = (uint8_t)j;
}
static float an_area(const pt_t *p, uint32_t n) { float a = 0; uint32_t i, j = n - 1u; for (i = 0; i < n; j = i++) a += p[j].x * p[i].y - p[i].x * p[j].y; return a; }
static uint32_t an_sort(const abody_t *b, uint32_t kind, uint8_t *o)      /* its plates of one sort, from the top down */
{
    uint32_t i, n = 0, j; float y[AN_S];
    for (i = 0; i < b->ns; i++) { uint32_t k = b->s[i].kind; float v = 0; if (k == S_EYE) k = S_HOLE; if (k != kind || b->s[i].n < 3u) continue; for (j = 0; j < b->s[i].n; j += 2u) v += b->p[b->s[i].at + j].y; v /= (float)((b->s[i].n + 1u) / 2u); for (j = n; j && y[j - 1u] > v; j--) { y[j] = y[j - 1u]; o[j] = o[j - 1u]; } y[j] = v; o[j] = (uint8_t)i; n++; }
    return n;
}
static void an_other(const abody_t *A, const abody_t *B, float u)      /* another kind: each bone of one becomes the bone of the other that lies nearest to it, top to top, feet to feet */
{
    static uint8_t ra[AN_B + 1u], rb[AN_B + 1u];
    uint32_t n = A->nb > B->nb ? A->nb : B->nb, i, q;
    float few = 1.0f;
    an.nb = an.ns = an.np = 0;
    if (n > AN_B - 20u) n = AN_B - 20u;
    an_rows(A, ra); an_rows(B, rb);
    for (i = 0; i < n && A->nb && B->nb; i++) {
        uint32_t ia = i * A->nb / n, ib = i * B->nb / n, xa = i && (i - 1u) * A->nb / n == ia, xb = i && (i - 1u) * B->nb / n == ib;      /* the same bone taken again: it splits */
        const abone_t *a = &A->b[ra[ia]], *b = &B->b[rb[ib]];
        abone_t *o = &an.b[an.nb++];
        float wa = xa ? 0.0f : 1.0f, wb = xb ? 0.0f : 1.0f, sx = 0.0f, sy = 0.0f;
        if (fm_fabsf(a->x0 - b->x0) + fm_fabsf(a->y0 - b->y0) > fm_fabsf(a->x0 - b->x1) + fm_fabsf(a->y0 - b->y1)) { o->x0 = mixf(a->x0, b->x1, u) + sx; o->y0 = mixf(a->y0, b->y1, u) + sy; o->x1 = mixf(a->x1, b->x0, u) + sx; o->y1 = mixf(a->y1, b->y0, u) + sy; o->r1 = mixf(a->r1, b->r2, u); o->r2 = mixf(a->r2, b->r1, u); o->w = mixf(a->w * wa, b->w * wb, u); o->f = u < 0.5f ? a->f : b->f; o->key = 0; continue; }      /* (it does not turn over on the way) */
        o->x0 = mixf(a->x0, b->x0, u) + sx; o->y0 = mixf(a->y0, b->y0, u) + sy; o->x1 = mixf(a->x1, b->x1, u) + sx; o->y1 = mixf(a->y1, b->y1, u) + sy;
        o->r1 = mixf(a->r1, b->r1, u); o->r2 = mixf(a->r2, b->r2, u); o->w = mixf(a->w * wa, b->w * wb, u); o->f = u < 0.5f ? a->f : b->f; o->key = 0;
    }
    {                                                /* the plates: only what is of one sort turns into one another (bone, skin, organ, line, hole), from the top down; what finds no partner shrinks into its middle or grows out of it. So nothing changes its sort half way, which was a jerk */
        uint32_t c, na, nb, all = 0; uint8_t la[AN_S], lb[AN_S];
        for (i = 0; i < A->ns; i++) all += A->s[i].n; for (i = 0; i < B->ns; i++) all += B->s[i].n;
        few = all > AN_P ? (float)(AN_P - 100u) / (float)all : 1.0f;
        for (c = 0; c < 5u; c++) {
            static const uint8_t ORDER[5] = {S_BODY, S_ORGAN, S_LINE, S_BONE, S_HOLE};
            na = an_sort(A, ORDER[c], la); nb = an_sort(B, ORDER[c], lb);
            for (i = 0; i < na || i < nb; i++) {
                const ashape_t *a = i < na ? &A->s[la[i]] : 0, *b = i < nb ? &B->s[lb[i]] : 0, *z = a ? a : b; ashape_t *o = &an.s[an.ns]; uint32_t m = a && b ? a->n > b->n ? a->n : b->n : z->n, off = 0; int back = 0, open = z->kind == S_LINE;
                if (few < 1.0f) { m = (uint32_t)((float)m * few); if (m < 3u) m = 3u; }
                if (an.ns >= AN_S || an.np + m > AN_P) break;
                o->at = (uint16_t)an.np; o->n = (uint16_t)m; o->key = 0; o->kind = b && u > 0.5f ? b->kind : z->kind; an.ns++;
                if (a && b) {
                    const pt_t *p = &A->p[a->at], *r = &B->p[b->at]; float best = 1e9f;
                    if (!open) { back = an_area(p, a->n) * an_area(r, b->n) < 0.0f; for (q = 0; q < b->n; q++) { float dx = (r[q].x - B->cx) - (p[0].x - A->cx), dy = (r[q].y - B->cy) - (p[0].y - A->cy), d = dx * dx + dy * dy; if (d < best) { best = d; off = q; } } }      /* the corner nearest to its first one, and the same way round: it does not twist */
                    else back = fm_fabsf(p[0].x - r[0].x) + fm_fabsf(p[0].y - r[0].y) > fm_fabsf(p[0].x - r[b->n - 1u].x) + fm_fabsf(p[0].y - r[b->n - 1u].y);
                    for (q = 0; q < m; q++) { uint32_t g = open ? q * (b->n - 1u) / (m - 1u) : q * b->n / m; const pt_t *P = &p[open ? q * (a->n - 1u) / (m - 1u) : q * a->n / m], *R = &r[open ? back ? b->n - 1u - g : g : (off + (back ? b->n - g : g)) % b->n]; an.p[an.np++] = pt_(mixf(P->x, R->x, u), mixf(P->y, R->y, u)); }
                } else {
                    const pt_t *p = &(a ? A : B)->p[z->at]; float g = a ? 1.0f - fm_minf(1.0f, 1.5f * u) : fm_maxf(0.0f, 1.5f * u - 0.5f), x = 0, y = 0;
                    for (q = 0; q < z->n; q++) { x += p[q].x; y += p[q].y; } x /= (float)z->n; y /= (float)z->n;
                    for (q = 0; q < m; q++) an.p[an.np++] = pt_(mixf(x, p[q * z->n / m].x, g), mixf(y, p[q * z->n / m].y, g));
                }
            }
        }
    }
    for (i = 0; i < 4u; i++) an.lead[i] = pt_(mixf(A->lead[i].x, B->lead[i].x, u), mixf(A->lead[i].y, B->lead[i].y, u));
    an.cx = mixf(A->cx, B->cx, u); an.cy = mixf(A->cy, B->cy, u); an.cr = mixf(A->cr, B->cr, u);
}
static void an_between(const abody_t *A, const abody_t *B, float u)
{
    uint32_t i = 0, j = 0, q, was = 9999u, whole = 0;
    float ax = 0, ay = 0;
    an.nb = an.ns = an.np = 0;
    while ((i < A->nb || j < B->nb) && an.nb < AN_B - 20u) {
        uint32_t ka = i < A->nb ? A->b[i].key : 65535u, kb = j < B->nb ? B->b[j].key : 65535u;
        abone_t *o = &an.b[an.nb++];
        if (ka == kb) {
            const abone_t *a = &A->b[i++], *b = &B->b[j++];
            o->x0 = mixf(a->x0, b->x0, u); o->y0 = mixf(a->y0, b->y0, u); o->x1 = mixf(a->x1, b->x1, u); o->y1 = mixf(a->y1, b->y1, u);
            o->r1 = mixf(a->r1, b->r1, u); o->r2 = mixf(a->r2, b->r2, u); o->w = mixf(a->w, b->w, u); o->f = u < 0.5f ? a->f : b->f; o->key = a->key;
        } else {
            int old = ka < kb;
            const abone_t *a = old ? &A->b[i++] : &B->b[j++];
            float g = old ? fm_maxf(0.0f, 1.0f - 2.2f * u) : fm_maxf(0.0f, 2.0f * u - 1.0f);      /* first the one is gone, then the other comes: nothing hangs in the air */
            uint32_t sec = a->key / 64u;
            if (sec != was) { was = sec; whole = !an_has(old ? B : A, sec); ax = a->x0; ay = a->y0; }      /* a part the other has not at all: it goes as one piece */
            if (!whole) { ax = a->x0; ay = a->y0; }
            o->x0 = mixf(ax, a->x0, g); o->y0 = mixf(ay, a->y0, g); o->x1 = mixf(ax, a->x1, g); o->y1 = mixf(ay, a->y1, g);
            o->r1 = a->r1 * g; o->r2 = a->r2 * g; o->w = a->w * g; o->f = a->f; o->key = a->key;
        }
    }
    i = j = 0;
    while ((i < A->ns || j < B->ns) && an.ns < AN_S) {
        uint32_t ka = i < A->ns ? A->s[i].key : 65535u, kb = j < B->ns ? B->s[j].key : 65535u;
        const ashape_t *a = ka <= kb ? &A->s[i] : &B->s[j], *b = &B->s[j];
        const pt_t *p = ka <= kb ? &A->p[a->at] : &B->p[a->at], *r = &B->p[b->at];
        ashape_t *o = &an.s[an.ns];
        if (an.np + a->n > AN_P) break;
        if (ka <= kb) i++;
        if (kb <= ka) j++;
        o->at = (uint16_t)an.np; o->n = a->n; o->key = a->key; o->kind = a->kind; an.ns++;
        if (ka == kb && a->n == b->n) { for (q = 0; q < a->n; q++) an.p[an.np++] = pt_(mixf(p[q].x, r[q].x, u), mixf(p[q].y, r[q].y, u)); if (u >= 0.5f) o->kind = b->kind; }
        else {
            float x = 0, y = 0, g = ka <= kb ? 1.0f - u : u;
            for (q = 0; q < a->n; q++) { x += p[q].x; y += p[q].y; }
            x /= (float)a->n; y /= (float)a->n;
            for (q = 0; q < a->n; q++) an.p[an.np++] = pt_(mixf(x, p[q].x, g), mixf(y, p[q].y, g));
        }
    }
    for (i = 0; i < 4u; i++) an.lead[i] = pt_(mixf(A->lead[i].x, B->lead[i].x, u), mixf(A->lead[i].y, B->lead[i].y, u));
    an.cx = mixf(A->cx, B->cx, u); an.cy = mixf(A->cy, B->cy, u); an.cr = mixf(A->cr, B->cr, u);
}
/* what dirt does to a body: it grows on it; and MUTATE: every part a little further from where it belongs, another way every bar */
static void an_grow(float D, float mu)
{
    uint32_t i, n0 = an.nb, s = bar_no * 9u + an_s0;
    if (mu > 0.0f) {
#define MV(X, Y) { float x_ = (X), y_ = (Y); (X) = x_ + mu * (13.0f * (eh((uint32_t)(y_ * 0.06f) + s) - 0.5f) + 5.0f * fm_sin_turns(y_ * 0.026f + 0.13f * (float)(s % 97u))); (Y) = y_ + mu * 7.0f * fm_sin_turns(x_ * 0.011f + 0.29f * (float)(s % 89u)); }
        for (i = 0; i < an.nb; i++) { abone_t *b = &an.b[i]; MV(b->x0, b->y0) MV(b->x1, b->y1) b->r1 *= 1.0f + mu * 0.5f * (eh(i + s) - 0.3f); }
        for (i = 0; i < an.np; i++) MV(an.p[i].x, an.p[i].y)
        MV(an.cx, an.cy)
        for (i = 0; i < 4u; i++) MV(an.lead[i].x, an.lead[i].y)
#undef MV
    }
    for (i = 0; i < 90u && D > 0.02f && n0 && an.nb < n0 + 20u; i++) {
        uint32_t k = (uint32_t)(eh(i * 3u + an_s0) * (float)n0) % n0;
        abone_t skin, *b = &an.b[k], *o = &an.b[an.nb];
        float z = eh(i + 40u), g, dy, dx;
        if (i & 1u) {                                /* every other one on the rim of a plate */
            const ashape_t *q = &an.s[(uint32_t)(eh(i * 5u + an_s0) * (float)an.ns) % (an.ns ? an.ns : 1u)];
            const pt_t *e = &an.p[q->at + (uint32_t)(eh(i * 11u + an_s0) * (float)(q->n - 1u)) % q->n];
            if (!an.ns || q->kind != S_BODY) continue;
            skin.x0 = skin.x1 = e->x; skin.y0 = skin.y1 = e->y; skin.r1 = 2.0f; skin.f = 0; b = &skin;
        }
        if (an.nb >= AN_B || b->r1 < 1.5f || (b->f & B_FAR)) continue;      /* only on flesh */
        g = b->r1 * 0.9f * fm_minf(1.0f, 3.0f * D) + (4.0f + 13.0f * eh(i + 9u)) * D;
        dx = pol(eh(i + 77u + an_s0), g, &dy);
        o->x0 = mixf(b->x0, b->x1, z); o->y0 = mixf(b->y0, b->y1, z); o->x1 = o->x0 + dx; o->y1 = o->y0 + dy; o->r1 = 1.5f + 1.5f * D; o->r2 = 1.0f + 5.5f * D * eh(i + 12u); o->w = 1.4f; o->f = B_SPUR;
        an.nb++;
    }
}
/* HOW THEY DANCE. Each creature has ten ways, every four bars another, and one melts into the next: the whole body is bent, bones, plates and leads alike, with its
 * feet on the ground. Two of the ways go from side to side with the blows of its own track, the others with the bar; in the last four the limbs move on their own. Nothing of it while nothing plays */
typedef struct { float lean, press, wave, ph, turn, side, hop, arms, step, limb, lift, nod, reach; } pose_t;
/* .. and what follows after: the middle of the body comes after the feet and the head after the middle, as a whip does; the arms (whatever reaches far to the side) and
 * the legs move on their own, one side against the other; the gestures (engine.h) wind it up, and where they land it leaps */
static struct { float l1, l2, s1, s2, up, upv, g, tw, r[4]; uint8_t seen, kind; } fo;      /* r: how far each limb reaches out: below and above on the left, then on the right */
static struct { float side, v, k, act, u, ox, oy, sc, dt; uint32_t ms, t, way, from; int fresh; } dn;
static uint8_t dn_way1_;
static float an_soft(uint32_t t)                     /* once a picture: the blow, coming on in two or three pictures and not in one */
{
    uint32_t now = plat_ms(), w; float dt = 0.001f * (float)(now - dn.ms > 50u ? 50u : now - dn.ms), to = hits[t] & 1u ? 1.0f : -1.0f;
    dn.fresh = now - dn.ms > 400u;      /* it was not here a moment ago: it stands in its place at once */
    dn.ms = now; dn.dt = dt;
    if (dn.fresh || dn.t > NT) { dn.side = to; dn.v = dn.k = 0.0f; dn.u = 1.0f; dn.way = dn.from = 99u; }
    dn.t = t;
    if (!set.motion) { dn.act = 0.0f; return 0.0f; }
    dn.v += ((to - dn.side) * 170.0f - 21.0f * dn.v) * dt; dn.side += dn.v * dt;      /* a spring that does not ring */
    dn.k += (a_k - dn.k) * fm_minf(1.0f, dt * 38.0f);
    dn.act = fm_clampf(dn.act + (playing && cur.t[t].on ? 1.6f : -2.2f) * dt, 0.0f, 1.0f);
    w = ((uint32_t)(eh(t * 31u + cur.t[t].snd * 7u) * 10.0f) + bar_no / 4u * 7u + t) % 10u;
    if (dn_way1_) w = dn_way1_ - 1u;                 /* (tests) */
    if (dn.way == 99u) dn.way = dn.from = w;
    if (w != dn.way && dn.u >= 1.0f) { dn.from = dn.way; dn.way = w; dn.u = 0.0f; }
    dn.u = fm_minf(1.0f, dn.u + 1.1f * dt);
    return dn.k;
}
static void an_way(uint32_t n, float g, pose_t *o)      /* g: how much of it */
{
    float p = fx_ph * 0.25f;                         /* beats, 0..32 */
    if (n == 0u) { o->lean += g * 12.0f * fm_sin_turns(p * 0.25f); o->arms += g * 5.0f * fm_sin_turns(p * 0.25f - 0.12f); }
    else if (n == 1u) { o->arms -= g * 7.0f * dn.side; o->step += g * 5.0f * dn.side; o->lean += g * 11.0f * dn.side; o->press += g * 0.03f * dn.k; }
    else if (n == 2u) { o->press += g * 0.13f * dn.k; o->lean += g * 3.0f * fm_sin_turns(p * 0.125f); o->arms += g * 4.0f * fm_sin_turns(p * 0.5f); }
    else if (n == 3u) { o->wave += g * 8.0f; o->arms += g * 6.0f * fm_sin_turns(p * 0.25f); }
    else if (n == 4u) { o->turn += g * fm_sin_turns(p * 0.125f); o->step += g * 4.0f * fm_sin_turns(p * 0.5f); }
    else if (n == 6u) { o->reach += g * 24.0f; o->lean += g * 3.0f * fm_sin_turns(p * 0.125f); }      /* one limb after the other: a hand, the foot across, the other hand */
    else if (n == 7u) { o->limb += g * 9.0f; o->side += g * 3.0f * fm_sin_turns(p * 0.125f); }      /* they go round, each at another point of its circle */
    else if (n == 8u) { float u = 0.5f - 0.5f * fm_sin_turns(p * 0.25f + 0.25f); o->lift += g * (24.0f * u * u * (3.0f - 2.0f * u) - 7.0f); o->press += g * 0.05f * dn.k; }      /* both arms up, once a bar, and down again */
    else if (n == 9u) { o->nod += g * 14.0f * dn.k; o->arms += g * 3.0f * dn.side; o->press += g * 0.03f * dn.k; }      /* only the head, to each blow */
    else { o->step += g * 8.0f * dn.side; o->arms += g * 5.0f * dn.side; o->side += g * 8.0f * dn.side; o->hop += g * 7.0f * fm_maxf(0.0f, 1.0f - dn.side * dn.side); o->lean -= g * 3.0f * dn.side; }
}
/* it stands in the middle of the room it has, with as much air over its head as under its feet; as it grows or changes, its place follows slowly. Then it dances */
static void an_wound(pose_t *q)                      /* once a picture, whatever dances: a gesture under way (or a drop), and the leap when it lands */
{
    uint32_t now_ = drop_st != DR_OFF ? (uint32_t)GS_DROP : gs.on;
    float dt = dn.dt, to = !now_ ? 0.0f : drop_st != DR_OFF ? fm_minf(1.0f, (float)drop_steps / 64.0f) : gs.u, w;
    if (now_) fo.kind = (uint8_t)now_;
    fo.g += (to - fo.g) * fm_minf(1.0f, dt * (now_ ? 5.0f : 14.0f));
    if (landed != fo.seen) { fo.seen = landed; if (playing) fo.upv = 210.0f; }
    fo.upv += (-fo.up * 260.0f - 11.0f * fo.upv) * dt; fo.up += fo.upv * dt;      /* it leaps, comes down into its knees, and stands */
    if (fo.up > 0.0f) q->hop += fm_minf(fo.up, 16.0f); else q->press += fm_minf(0.16f, -0.012f * fo.up);
    w = fo.g;
    if (w < 0.004f) return;
    fo.tw += dt * (1.0f + 7.0f * w * w); if (fo.tw > 64.0f) fo.tw -= 64.0f;
    switch (fo.kind) {
    case GS_CLIMB: q->hop += 9.0f * w * fm_fabsf(fm_sin_turns(fo.tw)); q->press -= 0.10f * w; q->arms += 12.0f * w * fm_sin_turns(fo.tw); break;      /* it runs on the spot, ever taller */
    case GS_COIL: q->turn += w * fm_sin_turns(fo.tw * 0.7f); q->lean += 7.0f * w * fm_sin_turns(fo.tw * 0.7f + 0.25f); break;
    case GS_DIVE: q->press += 0.24f * w; q->wave += 5.0f * w; break;
    case GS_SINK: q->wave += 11.0f * w; q->hop += 6.0f * w; break;                /* it floats */
    case GS_HALF: q->lean += 9.0f * w * fm_sin_turns(fo.tw * 0.12f); q->arms += 8.0f * w * fm_sin_turns(fo.tw * 0.12f + 0.2f); break;
    case GS_CHOKE: q->side += 3.0f * w * (fm_sin_turns(fo.tw * 2.3f) > 0.0f ? 1.0f : -1.0f); q->press += 0.08f * w; break;
    case GS_HUSH: q->press += 0.05f * w; break;
    default: q->press += 0.13f * w; q->side += 1.8f * w * fm_sin_turns(fo.tw * 1.9f); break;      /* DROP: it crouches and trembles */
    }
}
static float an_room = 116.0f;                       /* how high the room is that it may fill */
static void an_dance(void)
{
    pose_t q = {0}; float e = dn.u * dn.u * (3.0f - 2.0f * dn.u), a = dn.act * dn.act * (3.0f - 2.0f * dn.act), G = shy(150.0f), c = 120.0f, tq, sx, top = 999.0f, low = -999.0f, lx = 999.0f, hx = -999.0f, T; uint32_t i;
    for (i = 0; i < an.nb; i++) { const abone_t *b = &an.b[i]; float r = fm_maxf(b->r1, 0.5f * b->w); if (b->f & B_FAR) continue; top = fm_minf(top, fm_minf(b->y0, b->y1) - r); low = fm_maxf(low, fm_maxf(b->y0, b->y1) + r); lx = fm_minf(lx, fm_minf(b->x0, b->x1) - r); hx = fm_maxf(hx, fm_maxf(b->x0, b->x1) + r); }
    for (i = 0; i < an.np; i++) { top = fm_minf(top, an.p[i].y); low = fm_maxf(low, an.p[i].y); lx = fm_minf(lx, an.p[i].x); hx = fm_maxf(hx, an.p[i].x); }
    if (top < low) {
        float x = 120.0f - 0.5f * (lx + hx), y = 98.0f - 0.5f * (top + low), g = dn.fresh || !set.motion ? 1.0f : fm_minf(1.0f, dn.dt * 5.0f);
        x = fm_clampf(x, -30.0f, 30.0f); y = fm_clampf(y, -40.0f, 30.0f);
        float fit = fm_minf(an_room / fm_maxf(20.0f, low - top), 176.0f / fm_maxf(20.0f, hx - lx)), z = fit < 1.0f ? fm_maxf(0.5f, fit) : fm_minf(1.55f, 1.0f + 0.55f * (fit - 1.0f)), zw;      /* the small ones fill their room better; the larger one stays the larger one */
        dn.ox += (x - dn.ox) * g; dn.oy += (y - dn.oy) * g; dn.sc = dn.fresh || !set.motion ? z : dn.sc + (z - dn.sc) * 0.6f * g; dn.fresh = 0; z = dn.sc; zw = 1.0f + 0.7f * (z - 1.0f);
#define PX(V) (120.0f + ((V) + dn.ox - 120.0f) * z)
#define PY_(V) (98.0f + ((V) + dn.oy - 98.0f) * z)
        for (i = 0; i < an.nb; i++) { abone_t *b = &an.b[i]; b->x0 = PX(b->x0); b->x1 = PX(b->x1); b->y0 = PY_(b->y0); b->y1 = PY_(b->y1); b->w *= zw; b->r1 *= z; b->r2 *= z; }
        for (i = 0; i < an.np; i++) { an.p[i].x = PX(an.p[i].x); an.p[i].y = PY_(an.p[i].y); }
        an.cx = PX(an.cx); an.cy = PY_(an.cy); an.cr *= zw; G = PY_(G); top = PY_(top);
#undef PX
#undef PY_
    }
    if (a < 0.01f) { fo.l1 = fo.l2 = fo.s1 = fo.s2 = fo.g = fo.up = fo.upv = fo.r[0] = fo.r[1] = fo.r[2] = fo.r[3] = 0.0f; fo.seen = landed; return; }
    top = fm_clampf(G - top, 56.0f, 130.0f); T = 1.0f / top;      /* how tall it is: a small one bends as much for its size, nearly */
    a *= 0.55f + 0.0045f * top;
    an_way(dn.from, a * (1.0f - e), &q); an_way(dn.way, a * e, &q);
    if (an.nb < 40u) { q.lift *= 0.55f; q.limb *= 0.6f; q.reach *= 0.7f; }      /* an eye, a heart: there is little on it that could reach out */
    an_wound(&q);
    { float g = fm_minf(1.0f, dn.dt * 13.0f); fo.l1 += (q.lean - fo.l1) * g; fo.l2 += (fo.l1 - fo.l2) * g; fo.s1 += (q.arms - fo.s1) * g; fo.s2 += (fo.s1 - fo.s2) * g; }
    q.ph = fx_ph * (1.0f / 16.0f);
    { static const uint8_t R[4] = {1, 2, 3, 0}; float g_ = fm_minf(1.0f, dn.dt * 16.0f), ph_ = frac(fx_ph * 0.125f); int own; uint32_t j_ = R[hits[dn.t] & 3u]; for (i = 0; i < 4u; i++) fo.r[i] += ((i == j_ ? q.reach * dn.k : 0.0f) - fo.r[i]) * g_; q.reach = ph_; own = q.limb > 0.05f || q.lift > 0.05f || q.lift < -0.05f || q.nod > 0.05f || fo.r[0] + fo.r[1] + fo.r[2] + fo.r[3] > 0.05f;
    tq = 0.0024f * q.turn; sx = 1.0f + 0.7f * q.press - 0.10f * fm_fabsf(q.turn);
#define DN(X, Y) { float h_ = (G - (Y)) * T, x_ = (X) - c, r_ = fm_clampf((fm_fabsf(x_) - 12.0f) * 0.018f, 0.0f, 1.0f), s_ = x_ < 0.0f ? -1.0f : 1.0f, l_ = h_ < 0.5f ? q.lean + (fo.l1 - q.lean) * 2.0f * h_ : fo.l1 + (fo.l2 - fo.l1) * fm_minf(1.0f, 2.0f * h_ - 1.0f), up_; \
        up_ = q.hop + s_ * r_ * r_ * fo.s2 * fm_clampf(4.0f * h_ - 1.0f, 0.0f, 1.0f) + fm_maxf(0.0f, s_ * q.step) * fm_clampf(1.0f - 3.0f * h_, 0.0f, 1.0f) * fm_minf(1.0f, 0.1f * fm_fabsf(x_)); if (own) { float d_ = fm_clampf((fm_fabsf(x_) - 9.0f) * 0.032f, 0.0f, 1.0f), a_ = fm_clampf(3.0f * h_ - 1.0f, 0.0f, 1.0f), v_ = d_ * mixf(fo.r[s_ < 0.0f ? 0 : 2], fo.r[s_ < 0.0f ? 1 : 3], a_), p_ = q.reach + 0.55f * h_ + (s_ > 0.0f ? 0.5f : 0.0f); \
            x_ += s_ * (v_ - 0.35f * d_ * a_ * q.lift); up_ += v_ * (1.5f * h_ - 0.3f) + d_ * a_ * q.lift - q.nod * fm_clampf(3.2f * h_ - 2.1f, 0.0f, 1.0f); if (q.limb > 0.05f) { x_ += d_ * q.limb * fm_sin_turns(p_); up_ += d_ * q.limb * fm_sin_turns(p_ + 0.25f); } } \
        if (q.wave > 0.05f) x_ += q.wave * fm_minf(1.0f, fm_maxf(0.0f, 1.6f * h_)) * fm_sin_turns(0.8f * h_ - q.ph); (X) = c + x_ * (sx + tq * x_) + l_ * h_ + q.side; (Y) = G - (G - (Y)) * (1.0f - q.press) - up_; }
    for (i = 0; i < an.nb; i++) { abone_t *b = &an.b[i]; DN(b->x0, b->y0) DN(b->x1, b->y1) }
    for (i = 0; i < an.np; i++) DN(an.p[i].x, an.p[i].y)
    DN(an.cx, an.cy) }
#undef DN
}
/* how far every knot of the net is from the skin */
static inline __attribute__((always_inline)) float an_root(float x)      /* a root good to a thousandth: the net is no finer */
{
    union { float f; uint32_t u; } b;
    float y;
    b.f = x + 1e-6f;
    b.u = 0x5F375A86u - (b.u >> 1);
    y = b.f;
    return x * y * (1.5f - 0.5f * x * y * y);
}
static void an_field(void)
{
    uint32_t i, j, kept = 0;
    int32_t gx, gy;
#define KNOT(D, K) { int32_t a_ = ne.f[gy][gx], b_ = (int32_t)fm_clampf((D) * GU, -127.0f, 127.0f), h_ = (K) - (a_ > b_ ? a_ - b_ : b_ - a_); a_ = a_ < b_ ? a_ : b_; if (h_ > 0) a_ -= h_ * h_ / (4 * (K)); ne.f[gy][gx] = (int8_t)(a_ < -127 ? -127 : a_); }
#define BOX(X0, Y0, X1, Y1) int32_t x0 = clamp((int32_t)(X0) / GS, 0, GW - 1), x1 = clamp((int32_t)(X1) / GS + 1, 0, GW - 1), y0 = clamp((int32_t)((Y0) - PTOP) / GS, 0, GH - 1), y1 = clamp((int32_t)((Y1) - PTOP) / GS + 1, 0, GH - 1);
    ROUND4 for (i = 0; i < sizeof ne.f / 4u; i++) ((px2_t *)(void *)ne.f)[i] = 0x64646464u;
    for (i = 0; i < an.ns; i++) {
        const ashape_t *s = &an.s[i];
        const pt_t *p = &an.p[s->at];
        float ax = 999, ay = 999, bx = -999, by = -999, m;
        uint32_t n = s->n;
        if (s->kind > S_BONE || n < 3u) continue;
        if (!i) {
            uint32_t h = 2166136261u;
            for (j = 0; j < 2u * n; j++) h = (h ^ ((const px2_t *)(const void *)p)[j]) * 16777619u;
            h |= 1u;
            if (h == an_kept.of) { ROUND4 for (j = 0; j < sizeof ne.f / 4u; j++) ((px2_t *)(void *)ne.f)[j] = ((const px2_t *)(const void *)an_kept.f)[j]; continue; }
            kept = h;
        }
        for (j = 0; j < n; j++) { ax = fm_minf(ax, p[j].x); bx = fm_maxf(bx, p[j].x); ay = fm_minf(ay, p[j].y); by = fm_maxf(by, p[j].y); }
        m = fm_clampf(0.5f * fm_minf(bx - ax, by - ay), 6.0f, 15.0f);      /* nothing in it lies deeper than this */
        { BOX(ax - 6, ay - 6, bx + 6, by + 6)
          for (gy = y0; gy <= y1; gy++) for (gx = x0; gx <= x1; gx++) ne.d[gy][gx] = 32767;
          for (j = 0; j < n; j++) {                  /* each edge tells only the knots near it (squares of the distance, 1/64) */
              const pt_t *e = &p[j], *q = &p[(j + 1u) % n];
              float ex = q->x - e->x, ey = q->y - e->y, l = 1.0f / fm_maxf(0.01f, ex * ex + ey * ey);
              int32_t u0 = clamp((int32_t)(fm_minf(e->x, q->x) - m) / GS, x0, x1), u1 = clamp((int32_t)(fm_maxf(e->x, q->x) + m) / GS + 1, x0, x1), v0 = clamp((int32_t)(fm_minf(e->y, q->y) - m - (float)PTOP) / GS, y0, y1), v1 = clamp((int32_t)(fm_maxf(e->y, q->y) + m - (float)PTOP) / GS + 1, y0, y1);
              for (gy = v0; gy <= v1; gy++) {
                  int16_t *o = &ne.d[gy][u0];
                  float wy = (float)(PTOP + gy * GS) - e->y, wx = (float)(u0 * GS) - e->x, t = (wx * ex + wy * ey) * l, dt = (float)GS * ex * l;
                  for (gx = u0; gx <= u1; gx++, o++, wx += (float)GS, t += dt) {
                      float h = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t, qx = wx - ex * h, qy = wy - ey * h, d = (qx * qx + qy * qy) * 64.0f;
                      if (d < (float)*o) *o = (int16_t)d;
                  }
              }
          }
          for (gy = y0; gy <= y1; gy++) {            /* where the row goes in and out of it */
              float Y = (float)(PTOP + gy * GS) + 0.01f, xs[16];
              uint32_t k = 0, c = 0, z;
              for (j = 0; j < n && k < 16u; j++) { const pt_t *e = &p[j], *q = &p[(j + 1u) % n]; if ((e->y > Y) != (q->y > Y)) { float X = e->x + (Y - e->y) * (q->x - e->x) / (q->y - e->y); for (z = k++; z && xs[z - 1u] > X; z--) xs[z] = xs[z - 1u]; xs[z] = X; } }
              for (gx = x0; gx <= x1; gx++) {
                  int32_t v = ne.d[gy][gx];
                  while (c < k && xs[c] < (float)(gx * GS)) c++;
                  if (v == 32767) { if (c & 1u) KNOT(-m, 15) continue; }
                  { float d = an_root((float)v) * 0.125f; if (!(c & 1u) && d - 1.2f >= (float)(ne.f[gy][gx] + 15) * (1.0f / GU)) continue; KNOT((c & 1u ? -d : d) - 1.2f, 15) }
              }
          } }
        if (kept) { an_kept.of = kept; kept = 0; ROUND4 for (j = 0; j < sizeof ne.f / 4u; j++) ((px2_t *)(void *)an_kept.f)[j] = ((const px2_t *)(const void *)ne.f)[j]; }
    }
    for (i = 0; i < an.nb; i++) {
        const abone_t *b = &an.b[i];
        float R = fm_maxf(b->r1, b->r2) + 6.0f, dx = b->x1 - b->x0, dy = b->y1 - b->y0, l = 1.0f / fm_maxf(0.01f, dx * dx + dy * dy), dr = b->r2 - b->r1;
        if (b->r1 <= 0.0f) continue;
        { BOX(fm_minf(b->x0, b->x1) - R, fm_minf(b->y0, b->y1) - R, fm_maxf(b->x0, b->x1) + R, fm_maxf(b->y0, b->y1) + R)
          float ady = fm_fabsf(dy), slope = 0.0f, half = 0.0f, dh = (float)GS * dx * l;
          int lean = ady > 4.0f && fm_fabsf(dx) > 4.0f;      /* a slanting bone: of its box only the band along it */
          if (lean) { slope = dx / dy; half = R * fm_sqrtf(dx * dx + dy * dy) / ady; }
          for (gy = y0; gy <= y1; gy++) {
              float y = (float)(PTOP + gy * GS) - b->y0, x, h0;
              int32_t u0 = x0, u1 = x1;
              int8_t *o;
              if (lean) {
                  float m = b->x0 + y * slope, g0 = (m - half) * (1.0f / (float)GS), g1 = (m + half) * (1.0f / (float)GS);
                  if (g0 > (float)u0) u0 = (int32_t)g0;
                  if (g1 < (float)u1) u1 = (int32_t)(g1 + 1.0f);
                  if (u0 > u1 || g1 < 0.0f) continue;
              }
              x = (float)(u0 * GS) - b->x0;
              h0 = (x * dx + y * dy) * l;
              o = &ne.f[gy][u0];
              for (gx = u0; gx <= u1; gx++, o++, x += (float)GS, h0 += dh) {
                  float h = h0 < 0.0f ? 0.0f : h0 > 1.0f ? 1.0f : h0, qx = x - dx * h, qy = y - dy * h, q = qx * qx + qy * qy, r = b->r1 + dr * h, T = r + (float)(*o + 20) * (1.0f / GU);
                  int32_t a_, b_, h_;
                  if (T <= 0.0f || q >= T * T) continue;      /* so far off that it changes nothing here */
                  a_ = *o; b_ = (int32_t)((an_root(q) - r) * GU);
                  if (b_ < -127) b_ = -127;
                  h_ = 20 - (a_ > b_ ? a_ - b_ : b_ - a_);
                  if (b_ < a_) a_ = b_;
                  if (h_ > 0) a_ -= h_ * h_ / 80;
                  *o = (int8_t)(a_ < -127 ? -127 : a_);
              }
          } }
    }
#undef BOX
#undef KNOT
}
static void an_flesh(uint16_t c)                     /* everything inside the skin, row by row; four knots at once where nothing changes */
{
    int32_t y, i, k, at = -1, k0 = 0, k1 = 0;
    for (y = vy > PTOP ? vy - PTOP : 0; y < PH && y + PTOP < vy + (int32_t)cv_h; y++) {      /* only what lies in this strip */
        int32_t j = y / GS, m = y % GS, on = -1, was = 1;
        const int8_t *a = ne.f[j], *b = ne.f[j + 1 < GH ? j + 1 : j];
        if (j != at) {                                 /* from where to where there is anything in these rows: night on both sides of it is not walked */
            at = j; k0 = GW; k1 = -4;
            for (k = 0; k < GW; k += 4) if ((*(const px2_t *)(const void *)(a + k) | *(const px2_t *)(const void *)(b + k)) & 0x80808080u) { if (k < k0) k0 = k; k1 = k; }
            k0 = k0 > 4 ? k0 - 4 : 0; k1 = k1 + 4 < GW ? k1 + 4 : GW - 1;
        }
        for (k = k0; k <= k1; k += 4) {
            uint32_t A = *(const px2_t *)(const void *)(a + k), B = *(const px2_t *)(const void *)(b + k);
            if (was >= 0 ? !((A | B) & 0x80808080u) : (A & B & 0x80808080u) == 0x80808080u && k + 4 <= GW) { was = a[k + 3] * (GS - m) + b[k + 3] * m; if (k) continue; }
            for (i = k; i < k + 4 && i < GW; i++) {
                int32_t r = a[i] * (GS - m) + b[i] * m;
                if (!i) { if (r < 0) on = 0; }
                else if ((r < 0) != (was < 0)) {
                    int32_t x = (i - 1) * GS + (GS * was * 2 + (was - r)) / (2 * (was - r));
                    if (on >= 0) { hline(on, x - 1, y + PTOP - vy, c); on = -1; } else on = x;
                }
                was = r;
            }
        }
        if (on >= 0) hline(on, 239, y + PTOP - vy, c);
    }
}
/* the contours: n of them, each its depth (fifths of a pixel) and its colour; the last lies on top */
static void an_rings(const int32_t *lv, const uint16_t *col, uint32_t n)
{
    int32_t x, y;
    uint32_t q;
    for (y = vy > PTOP ? (vy - PTOP) / GS : 0; y < GH - 1 && PTOP + y * GS < vy + (int32_t)cv_h; y++) for (x = 0; x < GW - 1; x++) {
        int32_t a, b, c, d, lo, hi;
        while (!(x & 3) && x < GW - 5 && !((*(const px2_t *)(const void *)&ne.f[y][x] | *(const px2_t *)(const void *)&ne.f[y + 1][x]) & 0x80808080u) && ne.f[y][x + 4] >= 0 && ne.f[y + 1][x + 4] >= 0) x += 4;
        a = ne.f[y][x]; b = ne.f[y][x + 1]; c = ne.f[y + 1][x + 1]; d = ne.f[y + 1][x]; lo = a < b ? a : b; hi = a < b ? b : a;
        if (c < lo) lo = c;
        if (c > hi) hi = c;
        if (d < lo) lo = d;
        if (d > hi) hi = d;
        if (lo > 0) continue;
        for (q = 0; q < n; q++) {
            float px[4], py[4], X = (float)(x * GS), Y = (float)(PTOP + y * GS);
            int32_t L = lv[q];
            uint32_t k = 0;
            if (lo >= L || hi < L) continue;
            if ((a < L) != (b < L)) { px[k] = X + (float)GS * (float)(L - a) / (float)(b - a); py[k++] = Y; }
            if ((b < L) != (c < L)) { px[k] = X + (float)GS; py[k++] = Y + (float)GS * (float)(L - b) / (float)(c - b); }
            if ((c < L) != (d < L)) { px[k] = X + (float)GS * (float)(L - d) / (float)(c - d); py[k++] = Y + (float)GS; }
            if ((d < L) != (a < L)) { px[k] = X; py[k++] = Y + (float)GS * (float)(L - a) / (float)(d - a); }
            if (k > 1u) cv_line((int32_t)(px[0] + 0.5f), (int32_t)(py[0] + 0.5f) - vy, (int32_t)(px[1] + 0.5f), (int32_t)(py[1] + 0.5f) - vy, col[q]);
            if (k > 3u) cv_line((int32_t)(px[2] + 0.5f), (int32_t)(py[2] + 0.5f) - vy, (int32_t)(px[3] + 0.5f), (int32_t)(py[3] + 0.5f) - vy, col[q]);
        }
    }
}
static void an_line(const ashape_t *s, uint16_t c, float shake)      /* closed, but for a line; shaken by the wave */
{
    const pt_t *p = &an.p[s->at];
    uint32_t i, n = s->n;
    float x0 = 0, y0 = 0, fx = 0, fy = 0;
    for (i = 0; i < n; i++) {
        const pt_t *q = &p[(i + 1u) % n];
        float x = p[i].x + 0.5f, y = p[i].y + 0.5f;
        if (shake > 0.0f) { float dx = q->x - p[i].x, dy = q->y - p[i].y, v = shake * awave(0, i * 4u) / fm_maxf(1.0f, fm_sqrtf(dx * dx + dy * dy)); x -= dy * v; y += dx * v; }
        if (i) al(x0, y0, x, y, c); else { fx = x; fy = y; }
        x0 = x; y0 = y;
    }
    if (s->kind != S_LINE) al(x0, y0, fx, fy, c);
}
/* a bone: slender, its ends knobbed; the night round it keeps it off the flesh */
static void an_bone(const abone_t *b, uint16_t c, float grow)
{
    float dx = b->x1 - b->x0, dy = b->y1 - b->y0, l = fm_sqrtf(dx * dx + dy * dy), w = b->w * 0.71f + grow, e, q, n = w * 0.52f + 0.5f * grow, h = w * 1.25f, g = grow > 0.0f ? 0.0f : fm_minf(1.6f, l * 0.08f);
    pt_t p[8];
    if (l < 1.0f || b->w <= 0.0f) return;
    if (b->f & B_HORN) {                             /* each piece ends as thick as the next begins */
        float a = 0.5f * b->w + grow, z = fm_maxf(0.5f, 0.5f * ((b[1].f & B_HORN) && b[1].x0 == b->x1 ? b[1].w : 0.3f * b->w)) + grow;
        dx /= l; dy /= l;
        p[0] = pt_(b->x0 - dy * a, b->y0 + dx * a); p[1] = pt_(b->x1 - dy * z + dx * 0.6f, b->y1 + dx * z + dy * 0.6f); p[2] = pt_(b->x1 + dy * z + dx * 0.6f, b->y1 - dx * z + dy * 0.6f); p[3] = pt_(b->x0 + dy * a, b->y0 - dx * a);
        poly(p, 4, c);
        return;
    }
    if (b->w < 1.8f) { if (grow <= 0.0f) al(b->x0 + 0.5f, b->y0 + 0.5f, b->x1 + 0.5f, b->y1 + 0.5f, c); return; }
    dx /= l; dy /= l; e = l - g; q = fm_minf(4.0f, l * 0.25f);
#define AT(S, V) pt_(b->x0 + dx * (S) - dy * (V), b->y0 + dy * (S) + dx * (V))
    p[0] = AT(g, -h); p[1] = AT(g + q, -n); p[2] = AT(e - q, -n); p[3] = AT(e, -h); p[4] = AT(e, h); p[5] = AT(e - q, n); p[6] = AT(g + q, n); p[7] = AT(g, h);
#undef AT
    if (grow <= 0.0f && n < 1.0f) al(b->x0 + 0.5f, b->y0 + 0.5f, b->x1 + 0.5f, b->y1 + 0.5f, c);      /* never thinner than a pixel */
    poly(p, 8, c);
}
static const uint8_t LEAD_X[4] = {31, 90, 149, 208};      /* the middle of each knob's place */
static void an_marks(uint16_t ac)                    /* a knob that dances: a dot over its name runs from left to right as the taught movement goes round; red while it is being taught (up to 1.01 a lead ran from each knob to a limb: the user did not want them) */
{
    uint32_t k, i, j;
    for (k = 0; k < 4u; k++) for (i = 0; i < NHAND; i++) if (hnd[i].at == ui.sel * 4u + k + 1u && playing) {
        float u = fx_ph / (16.0f * (float)hnd[i].bars); uint32_t red = 0; u -= fm_floorf(u);
        for (j = 0; j < 4u; j++) red |= hr_at[j] == ui.sel * 4u + k + 1u;
        disc((float)LEAD_X[k] - 24.0f + 48.0f * u, 163.0f, 2.6f, red ? T_AC2 : ac);
    }
    for (j = 0; j < 4u; j++) if (hr_at[j] > ui.sel * 4u && hr_at[j] <= ui.sel * 4u + 4u) disc((float)LEAD_X[hr_at[j] - ui.sel * 4u - 1u], 163.0f, 3.4f, T_AC2);
}
static void an_core(uint16_t ac)                     /* what is alive in it is the wave itself */
{
    uint32_t i, n;
    disc(an.cx, an.cy, an.cr * 1.35f + 1.0f, T_BG);  /* the core: what is alive in it is the wave itself */
    for (n = 0; n < 3u; n++) {
        float z = an.cr * (1.35f - 0.42f * (float)n), x0 = 0, y0 = 0;
        for (i = 0; i <= 16u; i++) { float a = (float)(i & 15u) / 16.0f, r = z * (1.0f + (0.10f + 0.55f * a_e) * awave(n, (i & 15u) * 4u)), x = an.cx + r * fm_sin_turns(a) + 0.5f, y = an.cy + r * fm_sin_turns(a + 0.25f) + 0.5f; if (i) al(x0, y0, x, y, ac); x0 = x; y0 = y; }
    }
    disc(an.cx, an.cy, fm_maxf(1.6f, 0.38f * an.cr), ac);
}
static void an_draw(int asleep, int leads)           /* the body in an, on the stage */
{
    uint16_t f1 = blend(T_BG, T_FG, asleep ? 0.06f : 0.12f), f2 = blend(T_BG, T_FG, asleep ? 0.12f : 0.25f), lo = blend(T_BG, T_FG, 0.30f), mi = asleep ? f2 : T_MID, hi = asleep ? T_LOW : T_FG, ac = asleep ? T_LOW : T_ACC, col[10];
    int32_t lv[10];
    uint32_t i, n = 0;
    float go = a_age[0] * 62.0f;
    if (an_z < 1.2f) an_flesh(f1);                   /* (as near as in the intro only the bones) */
    for (i = 1; i < 8u; i++) { lv[n] = -18 * (int32_t)i; if (lv[n] < -126) break; col[n++] = f2; }
    if (go < 25.0f && !asleep) { lv[n] = -(int32_t)(go * GU); col[n++] = go < 14.0f ? hi : mi; }      /* the blow, on its way in */
    lv[n] = 0; col[n++] = mi;
    if (an_z < 1.2f) an_rings(lv, col, n);
    for (i = 0; i < an.nb; i++) if (an.b[i].f & B_FAR) an_bone(&an.b[i], lo, 0.0f); else if (an.b[i].f & B_VEIN) an_bone(&an.b[i], mi, 0.0f); else if (an.b[i].f & B_RED && !asleep) an_bone(&an.b[i], T_AC2, 0.0f);
    for (i = 0; i < an.ns; i++) { const ashape_t *s = &an.s[i]; if (s->kind == S_LINE) an_line(s, mi, 0.0f); else if (s->kind == S_ORGAN) an_line(s, mi, 1.0f + 5.0f * a_e); else if (s->kind == S_BODY) an_line(s, hi, 0.0f); }
    for (i = 0; i < an.nb; i++) if (!(an.b[i].f & (B_FAR | B_VEIN | B_FLESH | B_SPUR | B_RED))) an_bone(&an.b[i], T_BG, 1.4f);
    for (i = 0; i < an.nb; i++) if (!(an.b[i].f & (B_FAR | B_VEIN | B_FLESH | B_RED))) an_bone(&an.b[i], an.b[i].f & B_SPUR ? mi : hi, 0.0f);
    for (i = 0; i < an.ns; i++) { const ashape_t *s = &an.s[i]; const pt_t *p = &an.p[s->at]; if (s->kind == S_BONE) poly(p, s->n, hi); }
    for (i = 0; i < an.ns; i++) { const ashape_t *s = &an.s[i]; const pt_t *p = &an.p[s->at]; if (s->kind >= S_HOLE) poly(p, s->n, T_BG); if (s->kind == S_EYE) an_line(s, hi, 0.0f); }
    if (leads) an_marks(ac);
    { float g = fm_maxf(an_live, asleep ? 0.0f : fm_minf(1.0f, 1.7f * a_k)); if (g > 0.05f) an_core(blend(T_BG, ac, g)); }
}
/* FROM ONE TO THE OTHER (1.12): what is on the screen, whatever it is just then, turns straight into what has been chosen. Up to 1.11 it went through every sound that lies between, stopped a
 * little at each, and worked out three bodies a picture. The one it leaves is kept small, behind the two in sd (nothing else on these pages reaches as far) */
typedef struct { int16_t x0, y0, x1, y1; uint8_t r1, r2, w, f; uint16_t key; } kbone_t;
typedef struct __attribute__((may_alias)) { kbone_t b[AN_B - 19u]; ashape_t s[AN_S]; int16_t p[AN_P][2]; float cx, cy, cr; uint16_t nb, ns, np; } kbody_t;
#define KEPT_ (*(kbody_t *)(void *)((uint8_t *)sd + ((2u * sizeof(abody_t) + 7u) & ~7u)))
_Static_assert(((2u * sizeof(abody_t) + 7u) & ~7u) + sizeof(kbody_t) <= sizeof sd, "the one it leaves fits behind them");
static void an_keep(const abody_t *a)
{
    kbody_t *o = &KEPT_; uint32_t i;
    o->nb = (uint16_t)(a->nb < AN_B - 19u ? a->nb : AN_B - 19u); o->ns = (uint16_t)a->ns; o->np = (uint16_t)a->np; o->cx = a->cx; o->cy = a->cy; o->cr = a->cr;
#define S8(V) (int16_t)(fm_clampf(V, -900.0f, 900.0f) * 32.0f)
#define U8(V) (uint8_t)fm_clampf((V) * 6.0f + 0.5f, 0.0f, 255.0f)
    for (i = 0; i < o->nb; i++) { const abone_t *b = &a->b[i]; kbone_t *k = &o->b[i]; k->x0 = S8(b->x0); k->y0 = S8(b->y0); k->x1 = S8(b->x1); k->y1 = S8(b->y1); k->r1 = U8(b->r1); k->r2 = U8(b->r2); k->w = U8(b->w); k->f = (uint8_t)b->f; k->key = b->key; }
    for (i = 0; i < o->ns; i++) o->s[i] = a->s[i];
    for (i = 0; i < o->np; i++) { o->p[i][0] = S8(a->p[i].x); o->p[i][1] = S8(a->p[i].y); }
#undef S8
#undef U8
}
static void an_back(abody_t *a)
{
    const kbody_t *o = &KEPT_; uint32_t i; const float q = 1.0f / 32.0f, z = 1.0f / 6.0f;
    a->nb = o->nb; a->ns = o->ns; a->np = o->np; a->cx = o->cx; a->cy = o->cy; a->cr = o->cr;
    for (i = 0; i < o->nb; i++) { abone_t *b = &a->b[i]; const kbone_t *k = &o->b[i]; b->x0 = q * k->x0; b->y0 = q * k->y0; b->x1 = q * k->x1; b->y1 = q * k->y1; b->r1 = z * k->r1; b->r2 = z * k->r2; b->w = z * k->w; b->f = k->f; b->key = k->key; }
    for (i = 0; i < o->ns; i++) a->s[i] = o->s[i];
    for (i = 0; i < o->np; i++) { a->p[i].x = q * o->p[i][0]; a->p[i].y = q * o->p[i][1]; }
    for (i = 0; i < 4u; i++) a->lead[i] = pt_(120, 80);
}
static void anatomy(uint32_t t, uint32_t snd, float tone, float len, float dirt, float tune, float mu)      /* the knobs -1..1. Only worked out here, while the panel still takes the last picture; an_draw draws it */
{
    static uint32_t of_t = 99, of_v, ms; static float go_ = 1.0f, gv_; static uint8_t pure = 1, same;      /* how far it has come, 0..1, and how fast; what it leaves was a whole creature; both are of one kind */
    uint32_t now = plat_ms(); float dt = 0.001f * (float)(now - ms > 50u ? 50u : now - ms), w = set.motion ? fm_sin_turns(vz.t * 0.22f) : 0.0f, k = an_soft(t); const uint32_t v = snd % NSND;
    if (of_t >= NT || now - ms > 400u || !set.motion) { go_ = 1.0f; gv_ = 0.0f; dn.fresh = 1; }
    else if (of_t != t || of_v != v) {                /* from here on: as it stands on the screen */
        an_copy(&OLD_[0], &an); an_keep(&OLD_[0]); pure = go_ > 0.97f || (same && pure); same = FIG[of_t][of_v] == FIG[t][v]; if (!pure) same = 0;
        gv_ = go_ < 0.97f ? fm_minf(4.5f, 0.75f * gv_ + 1.2f) : 1.2f; go_ = 0.0f; dn.fresh = 1;      /* turned on in the middle of its way it does not stop */
    }
    of_t = t; of_v = v; ms = now;
    an.dirt = dirt; an_s0 = t * 16u;
    an.thin = 1.0f + 0.34f * fm_minf(0.0f, dirt);    /* clean: dried to the bone */
    an_make(t, v, tone, len, tune, k, w);
    { float to = LIVES >> FIG[t][v] & 1u ? 1.0f : 0.0f; an_live = set.motion ? an_live + (to - an_live) * fm_minf(1.0f, 7.0f * dt) : to; }
    a_seed = snd_seed(t, snd);
    an_grow(over(dirt), mu);
    an_room = 102.0f; an_dance();
    if (go_ < 1.0f) {
        uint32_t q; for (q = 0; q < 4u; q++) { gv_ += (81.0f * (1.0f - go_) - 18.0f * gv_) * 0.25f * dt; go_ += gv_ * 0.25f * dt; }      /* it sets off softly and comes to rest softly, and never goes past */
        if (go_ > 0.996f) go_ = 1.0f;
        else { an_copy(&OLD_[1], &an); an_back(&OLD_[0]); (same ? an_between : an_other)(&OLD_[0], &OLD_[1], fm_clampf(go_, 0.0f, 1.0f)); }
    }
    an_field();
}
/* the blow goes out of (x, y) through the night as rings, each shaken by the wave it was struck with */
static void rings_out(float x, float y, float reach)
{
    uint32_t b;
    for (b = 0; b < 5u; b++) {
        float R = 14.0f + 210.0f * a_age[b], f = 1.0f - R / reach;
        if (f <= 0.0f || a_age[b] > 5.0f) continue;
        ROUND_(48u, x, y, 1.12f, 0.94f, R + (4.0f + 0.10f * R) * awave(b, q_), blend(T_BG, T_FG, 0.05f + 0.30f * f))
    }
}
static void tale_ahead(void);                /* (tale.h) */
static void tribe_ahead(int32_t w, int32_t h, int32_t top, int risen);      /* (shaman.h) */
static void hear(uint32_t t, uint32_t snd) { static uint32_t was; uint32_t now = plat_ms(), d = now - was; was = now; alive_step(t, snd, 0.001f * (float)(d > 60u ? 60u : d)); }
/* the picture over the tracks: he dances at his fire, seen through; what he has in him is what boils */
static uint8_t an_ready;                 /* the body of this picture is worked out already (pict_ahead) */
static void xray_fire(int32_t w, int32_t h)
{
    int32_t v0 = vy, big = h > 130, off = big ? 21 : -44;
    float k = set.motion ? vz.lv[T_KICK] : 0.0f, sw = set.motion ? fm_sin_turns(vz.bt * 0.25f) : 0.0f, z = big ? 1.0f : 0.79f;
    static pt_t c, own;
    static float r, own_r;
    (void)w;
    if (vy <= 0 && !an_ready) hear(T_KICK, cur.t[T_KICK].snd);     /* once a picture, not once a strip */
    vy = v0 - off;                                    /* the stage of the creatures (30..164) where the picture wants it */
    if (big && set.motion && an_ready != 2u) rings_out(84.0f, 126.0f, 230.0f);
    if (v0 <= 0 && an_ready != 1u) {                                    /* the second strip draws the same body */
        an.nb = an.ns = an.np = 0; an.thin = 1.0f; an.dirt = 0.0f; an_s0 = 0; a_seed = 15;
        SEC(0);
        an_x = 76.0f; an_y = 150.0f; an_z = 0.80f * z; o_pot(0, 0.0f, 0.2f * k, 0.0f, k, sw);
        c = pt_(an.cx, an.cy); r = an.cr;
        SEC(20);
        an_x = 162.0f + 5.0f * sw; an_y = 152.0f; an_z = 0.92f * z; c_kick(15, 0.0f, 0.0f, 0.0f, k, sw);
        an_x = 120.0f;
        own = pt_(an.cx, an.cy); own_r = an.cr;
        an_field();
        if (an_ready == 2u) { an_ready = 1; vy = v0; return; }
    }
    an_ready = 0;
    an.cx = own.x; an.cy = own.y; an.cr = own_r;
    an_draw(0, 0);
    an.cx = c.x; an.cy = c.y; an.cr = r; an_core(T_ACC);
    vy = v0;
}
/* another picture: the creature of the lit track; another track, and its bones become the next one */
static void being_now(int32_t w, int32_t h)
{
    static uint32_t t0, v0_, t1 = 99, v1;
    static float u = 1.0f;
    int32_t v0 = vy, big = h > 130, off = big ? 22 : -42; float step = 0.0f;
    uint32_t t = ui.sel, v = cur.t[t].snd % NSND;
    float k = dn.k, sw = set.motion ? fm_sin_turns(vz.t * 0.22f) : 0.0f;
    (void)w;
    if (vy <= 0 && an_ready != 1u) {
        hear(t, v);
        { uint32_t ms = dn.ms; k = an_soft(t); ms = dn.ms - ms; step = 0.0026f * (float)(ms > 50u ? 50u : ms); }
        if (t1 == 99u) { t0 = t1 = t; v0_ = v1 = v; }
        if ((t != t1 || v != v1) && u >= 1.0f) { t0 = t1; v0_ = v1; t1 = t; v1 = v; u = 0.0f; }
        u = set.motion ? fm_minf(1.0f, u + step) : 1.0f;
    }
    vy = v0 - off;
    if (big && set.motion && an_ready != 2u) rings_out(120.0f, 98.0f, 230.0f);
    if (v0 > 0 || an_ready == 1u) { an_ready = 0; an_draw(playing && !cur.t[t].on, 0); vy = v0; return; }
    an.thin = 1.0f; an.dirt = 0.0f; an_s0 = t1 * 16u;
    an_make(t1, v1, 0.0f, 0.0f, 0.0f, k, sw);
    if (u < 1.0f) { float e = u * u * (3.0f - 2.0f * u); an_copy(&OLD_[1], &an); an_make(t0, v0_, 0.0f, 0.0f, 0.0f, k, sw); an_copy(&OLD_[0], &an); (t0 == t1 && FIG[t0][v0_] == FIG[t1][v1] ? an_between : an_other)(&OLD_[0], &OLD_[1], e); }
    an_room = big ? 126.0f : 90.0f; an_dance();
    an_field();
    if (an_ready == 2u) { an_ready = 1; vy = v0; return; }
    an_draw(playing && !cur.t[t].on, 0);
    vy = v0;
}
/* before a page waits for the panel: the body of the picture that comes, worked out meanwhile */
static void pict_ahead(int32_t w, int32_t h, int32_t top)
{
    uint32_t p = viz_now(h <= 130);
    if (myth_ && h > 130) return;
    if (IS_TRIBE(p)) { tribe_ahead(w, h, top, RISEN(p, h)); return; }
    if (p == VZ_TALE) { tale_ahead(); return; }
    if (!((p == VZ_FIRE && !(LOOK_)) || p == VZ_BEING)) return;
    if (p == VZ_FIRE) hear(T_KICK, cur.t[T_KICK].snd);
    vy = top;
    an_ready = 2;
    if (p == VZ_FIRE) xray_fire(w, h); else being_now(w, h);
}
#ifdef KM_INTRO_OLD
/* a word that stands in the canvas in white, rows a to b of it, x0 to x1: its letters made of contours. At first only waves are there: they swing
 * less and less and run together into the letters (e 0..1), and then the rings go through them */
static void word_waves(int32_t a, int32_t b, int32_t x0, int32_t x1, float e, float ph)
{
    int32_t x, y, h = b - a, w = x1 - x0;
    int8_t *m = (int8_t *)sd;
    uint16_t c[9], bg = swap16(T_BG);
    if (w * h > (int32_t)sizeof sd || a < 0 || b > (int32_t)cv_h || x0 < 1 || x1 > 239) return;
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) m[y * w + x] = cv_px[(a + y) * 240 + x0 + x] != bg ? 8 : 0;
#define ND(I, D) { int32_t q_ = m[I] + (D); if (q_ < v) v = q_; }
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) { int32_t i = y * w + x, v = m[i]; if (!v) continue; if (x) ND(i - 1, 1) if (y) ND(i - w, 1) if (!x || !y) v = 1; m[i] = (int8_t)v; }      /* how deep in the letter */
    for (y = h - 1; y >= 0; y--) for (x = w - 1; x >= 0; x--) { int32_t i = y * w + x, v = m[i]; if (!v) continue; if (x < w - 1) ND(i + 1, 1) if (y < h - 1) ND(i + w, 1) if (x == w - 1 || y == h - 1) v = 1; m[i] = (int8_t)v; }
#undef ND
    for (x = 0; x < 9; x++) { float z = (float)x * 0.25f - ph; z -= fm_floorf(z); c[x] = swap16(x < 2 ? T_FG : blend(T_BG, T_FG, z < 0.30f ? 0.10f : 0.55f + 0.45f * e)); }
    for (y = 0; y < h; y++) {
        uint16_t *p = &cv_px[(a + y) * 240 + x0];
        float o = (1.0f - e) * (1.0f - e);
        int32_t s = (int32_t)(74.0f * o * fm_sin_turns(0.031f * (float)y + 0.6f * ph) + 26.0f * o * fm_sin_turns(0.117f * (float)y - 1.3f * ph));
        int on = e > 0.97f || ((uint32_t)y * 2654435761u >> 24) < (uint32_t)(60.0f + 250.0f * e);      /* the lines come one after another */
        for (x = 0; x < w; x++) { int32_t q = x - s, d = on && q >= 0 && q < w ? m[y * w + q] : 0; p[x] = d ? c[d] : bg; }
    }
}
#endif
/* light round a word that stands in the canvas, rows a to b of it, and is as far as x0 to x1: green at the letters, dying away R pixels off; it lies on
 * the rows from top on, but only on the night there. g 0..1: how strong; from the half on the letters are green themselves */
static void word_glow(int32_t top, int32_t a, int32_t b, int32_t x0, int32_t x1, float g, float R)
{
    int32_t x, y, h = b - top, w = x1 - x0, i, ya = 999, yb = -1, xa = 999, xb = -1;
    uint8_t *m = (uint8_t *)sd;                      /* how far from the letters, thirds of a pixel */
    uint16_t c[64], bg = swap16(T_BG), in = swap16(blend(T_FG, T_ACC, fm_minf(1.0f, 2.2f * g)));
    if (g <= 0.01f || w * h > (int32_t)sizeof sd || top < 0 || b > (int32_t)cv_h || x0 < 0 || x1 > 240) return;
    for (i = 0; i < 64; i++) { float u = 1.0f - (float)i / (3.0f * R); c[i] = u > 0.0f ? swap16(blend(T_BG, T_ACC, 0.75f * g * u * u)) : bg; }
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) { int is = y >= a - top && cv_px[(top + y) * 240 + x0 + x] != bg; m[y * w + x] = is ? 0 : 63; if (is) { if (ya > y) ya = y; yb = y; if (xa > x) xa = x; if (xb < x) xb = x; } }
    if (yb < 0) return;
    xa = clamp(xa - 21, 1, w - 1); xb = clamp(xb + 22, 1, w - 1);      /* the light goes no farther than 21 dots: only there is it asked for, and downwards only from the first letter on, upwards from the last */
#define FAR_(Y0, Y1) for (y = (Y0); y < (Y1); y++)
#define ND(I, D) { int32_t q_ = m[I] + (D); if (q_ < v) v = q_; }
    FAR_(ya > 1 ? ya : 1, h < yb + 22 ? h : yb + 22) for (x = xa; x < xb; x++) { i = y * w + x; { int32_t v = m[i]; if (v) { ND(i - 1, 3) ND(i - w, 3) ND(i - w - 1, 4) ND(i - w + 1, 4) m[i] = (uint8_t)v; } } }
#undef FAR_
    for (y = h - 2 < yb + 21 ? h - 2 : yb + 21; y >= 0 && y >= ya - 21; y--) for (x = xb - 1; x >= xa; x--) { i = y * w + x; { int32_t v = m[i]; if (v) { ND(i + 1, 3) ND(i + w, 3) ND(i + w + 1, 4) ND(i + w - 1, 4) m[i] = (uint8_t)v; } } }
#undef ND
    for (y = 0; y < h; y++) { uint16_t *p = &cv_px[(top + y) * 240 + x0]; for (x = 0; x < w; x++) { int32_t v = m[y * w + x]; if (!v) p[x] = in; else if (p[x] == bg) p[x] = c[v]; } }
}
#undef P_
