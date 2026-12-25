/* SPDX-License-Identifier: MPL-2.0 */
/* One of the tribe, whole and large, who dances to what plays: a skeleton with real joints. The feet keep the beat, the hips
 * swing over two of them, the arms go from one gesture to the next on every beat, and a kick drops the whole weight.
 * Two scenes: the wheels along the spine, each lit by a track of its own; and the shaman going round the fire. */
static struct { float b, k, a0, step; uint32_t n;
                float on[NT], hit[NT];               /* which of the band is there, and how hard each has just struck, with soft edges: each moves one part of him */
                float drop, tips, fat, ghost; uint32_t drops; uint8_t land; } da;   /* how far a build has come; the drops of this set, lit on his antlers; .. */      /* beats, smoothly; the kick with a soft edge; how far into the gesture */
static void dance_step(float dt)
{
    float k = vz.lv[T_KICK], to = playing ? fx_ph * 0.25f : da.b, d = to - da.b;
    da.b += dt * bpm_now / 60.0f * (playing ? 1.0f : 0.28f);
    if (playing) {                                    /* in step with the music, without a jump: 32 beats round */
        d = to - da.b;
        d -= 32.0f * fm_floorf(d / 32.0f + 0.5f);
        da.b += d * (fm_fabsf(d) > 0.5f ? 1.0f : fm_minf(1.0f, dt * 10.0f));
    }
    da.b -= 32.0f * fm_floorf(da.b / 32.0f);
    for (uint32_t i = 0; i < NT; i++) {
        float there = !playing || (cur.t[i].on && !trk_empty(&cur.t[i])) ? 1.0f : 0.0f, h = playing ? fm_clampf((vz.lv[i] - 0.25f) * 1.8f, 0.0f, 1.0f) : 0.0f;
        da.on[i] += (there - da.on[i]) * fm_minf(1.0f, dt * 7.0f);
        da.hit[i] += (h - da.hit[i]) * fm_minf(1.0f, dt * (h > da.hit[i] ? 34.0f : 10.0f));
    }
    if (landed != da.land) { da.land = landed; if (playing) da.drops++; }
    if (!playing) da.drops = 0;
    da.tips += (fm_minf(5.0f, (float)da.drops) - da.tips) * fm_minf(1.0f, dt * 5.0f);
    {
        float p = playing && drop_st != DR_OFF ? fm_minf(1.0f, (float)drop_steps / 64.0f) : 0.0f;
        da.drop += (p - da.drop) * fm_minf(1.0f, dt * (p > da.drop ? 8.0f : 14.0f));
    }
    { float g = playing && gh_on ? 1.0f : 0.0f; da.ghost += (g - da.ghost) * fm_minf(1.0f, dt * (g > 0.0f ? 24.0f : 6.0f)); }      /* it comes at once and goes slowly */
    da.k += (k - da.k) * fm_minf(1.0f, dt * (k > da.k ? 40.0f : 10.0f));
}
static void jbone(float ax, float ay, float bx, float by, float w, uint16_t c)      /* thin, with two knuckles at each end */
{
    float dx = bx - ax, dy = by - ay, l = fm_sqrtf(dx * dx + dy * dy + 0.01f), nx = -dy / l * w * 0.55f, ny = dx / l * w * 0.55f, r = w * 0.62f;
    bar_(ax, ay, bx, by, w, c);
    if (w < 2.2f) return;
    disc(ax + nx, ay + ny, r, c); disc(ax - nx, ay - ny, r, c);
    disc(bx + nx, by + ny, r, c); disc(bx - nx, by - ny, r, c);
}
static void limb(float ax, float ay, float bx, float by, float l1, float l2, float side, float w, uint16_t c)     /* two bones and the joint they need */
{
    float dx = bx - ax, dy = by - ay, d = fm_sqrtf(dx * dx + dy * dy + 0.01f), a, h, m = l1 + l2 - 0.5f, jx, jy;
    if (d > m) { bx = ax + dx * m / d; by = ay + dy * m / d; dx = bx - ax; dy = by - ay; d = m; }
    a = (l1 * l1 - l2 * l2 + d * d) / (2.0f * d);
    h = fm_sqrtf(fm_maxf(0.0f, l1 * l1 - a * a));
    jx = ax + dx * a / d - dy / d * h * side;
    jy = ay + dy * a / d + dx / d * h * side;
    jbone(ax, ay, jx, jy, w, c);
    jbone(jx, jy, bx, by, w * 0.85f, c);
}
static void mpoly(const int8_t *v, uint32_t n, float x, float y, float s, float tilt, uint16_t c)      /* half a shape and its mirror, leaning */
{
    pt_t q[24];
    uint32_t i;
    for (i = 0; i < n; i++) {
        float px = (float)v[2 * i] * s, py = (float)v[2 * i + 1] * s;
        q[i].x = x + px - py * tilt; q[i].y = y + py + px * tilt;
        q[2u * n - 1u - i].x = x - px - py * tilt; q[2u * n - 1u - i].y = y + py - px * tilt;
    }
    poly(q, 2u * n, c);
}
static void side_poly(const int8_t *v, uint32_t n, float x, float y, float s, float tilt, float m, uint16_t c)
{
    pt_t q[12];
    uint32_t i;
    for (i = 0; i < n; i++) {
        float px = (float)v[2 * i] * s * m, py = (float)v[2 * i + 1] * s;
        q[i].x = x + px - py * tilt; q[i].y = y + py + px * tilt;
    }
    poly(q, n, c);
}
typedef struct { float px, py, nx, ny, hx, hy, tilt; float lx, ly, rx, ry; } body_t;      /* hips, neck, head, its lean, the hands */
/* s 1: about 175 high, the feet at y; horned: antlers. fig is given back for whatever hangs on it */
static body_t dancer(float x, float y, float s, float b, int horned, uint16_t c)
{
    static const int8_t SKULL[] = {0, -17, 8, -16, 13, -10, 13, -2, 9, 3, 8, 9, 5, 14, 0, 15}, SOCK[] = {2, -3, 6, -6, 10, -4, 8, 1, 4, 2}, NOSE[] = {0, 2, 2, 7, 0, 7},
                        HIPS[] = {0, -5, 8, -9, 17, -8, 15, 1, 7, 7, 3, 3, 0, 9};
    /* four gestures, a beat each: where the hands go from the neck (left x, y, right x, y) */
    static const int8_t G[4][4] = {{-44, -46, 44, -46}, {-52, -8, 34, -58}, {-30, 34, 30, 34}, {-34, -58, 52, -8}};
    uint32_t i, n = (uint32_t)b, g0 = (n + 3u) & 3u, g1 = n & 3u;
    float f = b - (float)n, e = ease3(fm_minf(1.0f, f * 1.9f)), sw = fm_sin_turns(b * 0.5f) * (0.12f + 0.88f * da.on[T_BASS]), k = da.k, w = fm_maxf(1.8f, 5.0f * s) + da.fat, bt = -0.13f * sw;
    float up = 4.0f * f * (1.0f - f) * da.on[T_KICK];     /* off the ground between two beats: the kick's own */
    float arms = fm_maxf(fm_maxf(da.on[T_HAT], da.on[T_CLAP]), fm_maxf(da.on[T_PERC], fm_maxf(da.on[T_ACID], da.on[T_STAB]))), sway = playing ? 6.0f * da.on[T_DRONE] * fm_sin_turns(b * 0.125f) : 0.0f;
    body_t o;
    o.px = x + 9.0f * sw * s; o.py = y - (74.0f + 4.0f * up - 9.0f * k) * s;
    o.nx = x + (sway - 3.0f * sw) * s; o.ny = o.py - (52.0f - 2.0f * k) * s;
    o.tilt = bt + 0.20f * da.hit[T_ACID] * fm_sin_turns(b * 0.5f + 0.25f);      /* the acid turns his head */
    o.hx = o.nx - 5.0f * sw * s; o.hy = o.ny - (21.0f - 3.0f * k) * s;
    {                                                 /* the legs: one foot stands, the other comes up on its beat */
        float li = n & 1u ? up : 0.0f, re = n & 1u ? 0.0f : up;
        limb(o.px - 11.0f * s, o.py, x - (22.0f + 9.0f * li) * s, y - 27.0f * li * s, 39.0f * s, 38.0f * s, 1.0f, w, c);
        limb(o.px + 11.0f * s, o.py, x + (22.0f + 9.0f * re) * s, y - 27.0f * re * s, 39.0f * s, 38.0f * s, -1.0f, w, c);
        bar_(x - (22.0f + 9.0f * li) * s, y - 27.0f * li * s, x - (34.0f + 9.0f * li) * s, y - (27.0f * li - 2.0f) * s, w * 0.9f, c);
        bar_(x + (22.0f + 9.0f * re) * s, y - 27.0f * re * s, x + (34.0f + 9.0f * re) * s, y - (27.0f * re - 2.0f) * s, w * 0.9f, c);
    }
    bar_(o.px, o.py, o.nx, o.ny, w * 0.9f, c);        /* the spine, the hips, five pairs of ribs */
    mpoly(HIPS, 7, o.px, o.py, s, -bt, c);
    for (i = 0; i < 5u; i++) {
        float u = 0.36f + 0.125f * (float)i, rx = o.px + (o.nx - o.px) * u, ry = o.py + (o.ny - o.py) * u, rw = (12.5f + 2.6f * (float)i - 0.35f * (float)(i * i)) * s, dy = 5.0f * s, t = bt * rw;
        bar_(rx, ry - dy, rx - rw, ry - dy * 0.3f - t, w * 0.62f, c); bar_(rx - rw, ry - dy * 0.3f - t, rx - rw * 0.55f, ry + dy * 0.9f, w * 0.5f, c);
        bar_(rx, ry - dy, rx + rw, ry - dy * 0.3f + t, w * 0.62f, c); bar_(rx + rw, ry - dy * 0.3f + t, rx + rw * 0.55f, ry + dy * 0.9f, w * 0.5f, c);
    }
    {                                                 /* shoulders and arms */
        float sx = 21.0f * s, sy = o.ny + 2.0f * s, t = bt * sx + 5.0f * s * da.hit[T_PERC] * fm_sin_turns(b * 0.5f), op = da.hit[T_STAB], cl = da.hit[T_CLAP];
        float ga[4], lx, ly, rx, ry;
        static const int8_t HANG[4] = {-27, 46, 27, 46}, OPEN_[4] = {-74, -22, 74, -22}, MEET[4] = {-3, -64, 3, -64};
        for (i = 0; i < 4u; i++) {                    /* the gesture of the beat; a stab throws the arms open, a clap brings the hands together over him; nobody to move them: they hang */
            ga[i] = (float)G[g0][i] + (float)(G[g1][i] - G[g0][i]) * e;
            ga[i] = (float)HANG[i] + (ga[i] - (float)HANG[i]) * arms;
            ga[i] += ((float)OPEN_[i] - ga[i]) * op;
            ga[i] += ((float)MEET[i] - ga[i]) * cl;
        }
        lx = o.nx + ga[0] * s; ly = o.ny + (ga[1] + 6.0f * k) * s;
        rx = o.nx + ga[2] * s; ry = o.ny + (ga[3] + 6.0f * k) * s;
        bar_(o.nx - sx, sy - t, o.nx + sx, sy + t, w * 0.8f, c);
        limb(o.nx - sx, sy - t, lx, ly, 30.0f * s, 29.0f * s, ly < sy ? 1.0f : -1.0f, w * 0.85f, c);
        limb(o.nx + sx, sy + t, rx, ry, 30.0f * s, 29.0f * s, ry < sy ? -1.0f : 1.0f, w * 0.85f, c);
        for (i = 0; i < 3u; i++) {                    /* three fingers, open */
            float a = ((float)i - 1.0f) * (5.0f + 3.0f * da.hit[T_HAT]) * s, fl = (8.0f + 6.0f * da.hit[T_HAT]) * s, u = ly < sy ? -fl : fl, v = ry < sy ? -fl : fl;
            bar_(lx, ly, lx + a - 2.0f * s, ly + u, w * 0.45f, c); bar_(rx, ry, rx + a + 2.0f * s, ry + v, w * 0.45f, c);
        }
        o.lx = lx; o.ly = ly; o.rx = rx; o.ry = ry;
    }
    if (horned) {
        static const int8_t H[7][4] = {{6, -13, 16, -30}, {16, -30, 15, -48}, {16, -30, 32, -38}, {32, -38, 36, -54}, {32, -38, 46, -39}, {11, -21, 4, -36}, {24, -34, 25, -49}};
        for (i = 0; i < 14u; i++) {
            const int8_t *q = H[i / 2u];
            float m = i & 1u ? 1.0f : -1.0f, ax = m * (float)q[0] * s, ay = (float)q[1] * s, bx = m * (float)q[2] * s, by = (float)q[3] * s;
            bar_(o.hx + ax - ay * o.tilt, o.hy + ay + ax * o.tilt, o.hx + bx - by * o.tilt, o.hy + by + bx * o.tilt, (i < 6u ? 4.2f : 3.0f) * fm_maxf(s, 0.5f) + da.fat, c);
        }
        for (i = 0; i < 10u && da.fat == 0.0f; i++) {  /* every drop that has landed since PLAY lights a pair of tips */
            static const uint8_t TIP[5] = {1, 3, 4, 6, 5};
            const int8_t *q = H[TIP[i / 2u]];
            float m = i & 1u ? 1.0f : -1.0f, r = 3.4f * fm_maxf(s, 0.6f) * fm_clampf(da.tips - (float)(i / 2u), 0.0f, 1.0f), bx = m * (float)q[2] * s, by = (float)q[3] * s;
            if (r > 0.6f) disc(o.hx + bx - by * o.tilt, o.hy + by + bx * o.tilt, r, T_ACC);
        }
    }
    mpoly(SKULL, 8, o.hx, o.hy, s * 1.15f, o.tilt, c);
    side_poly(SOCK, 5, o.hx, o.hy, s * 1.15f, o.tilt, 1.0f, T_BG); side_poly(SOCK, 5, o.hx, o.hy, s * 1.15f, o.tilt, -1.0f, T_BG);
    mpoly(NOSE, 3, o.hx, o.hy, s * 1.15f, o.tilt, T_BG);
    if (s > 0.55f) for (i = 0; i < 4u; i++) bar_(o.hx + ((float)i - 1.5f) * 3.0f * s, o.hy + 11.0f * s, o.hx + ((float)i - 1.5f) * 3.0f * s, o.hy + 16.0f * s, 1.0f, T_BG);
    return o;
}
/* a ring that runs out from the middle after every kick, and what the bass and the loudness hold open behind it */
static void flames(float x, float y, float s)          /* low, licking round the pot */
{
    static const int8_t AT_[8] = {-30, 30, -21, 21, -11, 12, -3, 4}, HI[8] = {24, 26, 30, 28, 20, 22, 13, 11};
    uint32_t i;
    float k = da.k, p = 0.60f + 0.35f * vz.loud + 0.75f * k + 0.6f * vz.flash + 0.9f * da.drop;
    for (i = 0; i < 8u; i++) {
        float a = vz.bt * (1.1f + 0.23f * (float)i) + 0.37f * (float)i + da.b * 0.5f, l = fm_sin_turns(a), h = (float)HI[i] * s * p * (0.86f + 0.14f * fm_sin_turns(a * 1.7f)), w = 8.0f * s, bx = x + (float)AT_[i] * s, tx = bx + 5.0f * s * l + (float)AT_[i] * 0.10f * s;
        pt_t q[7] = {{bx - w * 0.7f, y}, {bx - w, y - h * 0.22f}, {bx - w * 0.45f + 2.0f * s * l, y - h * 0.58f}, {tx, y - h}, {bx + w * 0.38f + 2.0f * s * l, y - h * 0.52f}, {bx + w, y - h * 0.20f}, {bx + w * 0.7f, y}};
        poly(q, 7, i > 5u ? T_AC2 : (i / 2u) & 1u ? T_FG : T_ACC);
    }
    for (i = 0; i < 4u; i++) {                        /* the wood under it */
        float m = i & 1u ? 1.0f : -1.0f, q = i < 2u ? 36.0f : 24.0f;
        bar_(x - m * q * s, y + 5.0f * s, x + m * q * 0.6f * s, y - (i < 2u ? 2.0f : 4.0f) * s, 4.5f * s, i < 2u ? T_MID : T_DIM);
    }
}
static void ring_flat(float x, float y, float rx, float ry, uint16_t c)      /* the pot's mouth, seen from a little above */
{
    pt_t q[16];
    uint32_t i;
    for (i = 0; i < 16u; i++) { q[i].x = x + rx * fm_sin_turns((float)i / 16.0f); q[i].y = y + ry * fm_sin_turns((float)i / 16.0f + 0.25f); }
    poly(q, 16, c);
}
static void cauldron(float x, float ground, float s)   /* the vine boils: green, and the kick throws it up */
{
    static const int8_t POT[] = {0, -44, 26, -44, 33, -34, 35, -22, 30, -9, 18, -2, 0, 0};
    float k = da.k, y = ground - 15.0f * s, top = y - 44.0f * s;
    uint32_t i;
    for (i = 0; i < 2u; i++) { float m = i ? 1.0f : -1.0f; bar_(x + m * 22.0f * s, y - 8.0f * s, x + m * 33.0f * s, ground + 3.0f * s, 5.0f * s, T_FG); }
    mpoly(POT, 7, x, y, s, 0.0f, T_FG);
    {                                                 /* a sign cut into its belly: an eye */
        static const int8_t CUT[] = {0, -31, 9, -28, 18, -21, 9, -14, 0, -11};
        float z = 1.0f + 0.8f * da.drop;               /* a build opens it */
        mpoly(CUT, 5, x, y + 21.0f * s * (z - 1.0f), s * z, 0.0f, T_BG);
        disc(x, y - 21.0f * s, (4.6f + 2.5f * k + 8.0f * da.drop) * s, T_ACC);
        disc(x, y - 21.0f * s, (2.0f + 2.0f * k + 2.0f * da.drop) * s, T_BG);
    }
    ring_flat(x, top, 33.0f * s, 8.5f * s, T_FG);
    ring_flat(x, top, 28.5f * s, 5.8f * s, T_BG);
    ring_flat(x, top + 0.6f * s, 27.0f * s, 5.0f * s, T_ACC);
    for (i = 0; i < 5u; i++) {                        /* bubbles: they swell, and are gone */
        float t = vz.bt * (0.9f + 0.5f * eh(i)) + eh(i + 5u) + da.b * 0.25f, u = t - fm_floorf(t), r = (2.0f + 5.5f * u + 2.0f * k) * s, bx = x + (eh(i + 11u) - 0.5f) * 42.0f * s;
        if (u > 0.9f) continue;
        disc(bx, top - r * 0.5f - 7.0f * s * k, r, T_ACC);
        disc(bx, top - r * 0.5f - 7.0f * s * k, r - fm_maxf(1.5f, 1.8f * s), T_BG);
    }
}
static void steam(float x, float y, float s, float high)      /* three strands that wind up out of the pot */
{
    uint32_t i, j;
    for (i = 0; i < 3u; i++) {
        float px = x + ((float)i - 1.0f) * 12.0f * s, py = y, a0 = (float)i * 0.33f - da.b * 0.25f;
        for (j = 1; j <= 9u; j++) {
            float u = (float)j / 9.0f, nx = x + ((float)i - 1.0f) * (12.0f + 26.0f * u) * s + (3.0f + 11.0f * u) * s * fm_sin_turns(a0 + u * 1.15f), ny = y - high * u;
            bar_(px, py, nx, ny, (4.4f * (1.0f - u) + 0.8f) * fm_maxf(s, 0.7f), u < 0.35f ? T_ACC : u < 0.7f ? T_MID : T_DIM);
            px = nx; py = ny;
        }
    }
}
static void cut_dancer(float x, float y, float s, int big)      /* with a dark edge, so he stands out from what is behind him */
{
    if (playing && set.motion && vz.cost < 40.0f) {  /* his aura: it trembles, and the kick throws it off him */
        float e = (big ? 1.0f : 0.55f), w = (7.0f + 9.0f * da.k + 1.6f * fm_sin_turns(vz.t * 6.0f)) * e, j = 1.6f * e * fm_sin_turns(vz.t * 9.0f);
        da.fat = w; dancer(x + j, y, s, da.b, 1, T_ACC);
        da.fat = w - 2.6f * (big ? 1.0f : 0.8f); dancer(x + j, y, s, da.b, 1, T_BG);
        da.fat = 0.0f;
    }
    if (big) { da.fat = 4.0f; dancer(x, y, s, da.b, 1, T_BG); da.fat = 0.0f; }
    dancer(x, y, s, da.b, 1, T_FG);
}
static uint16_t blend(uint16_t a, uint16_t b, float u)      /* from a to b */
{
    int32_t k = (int32_t)(fm_clampf(u, 0.0f, 1.0f) * 32.0f), r = a >> 11, g = a >> 5 & 63, l = a & 31;
    return (uint16_t)((uint32_t)(r + (((b >> 11) - r) * k >> 5)) << 11 | (uint32_t)(g + (((b >> 5 & 63) - g) * k >> 5)) << 5 | (uint32_t)(l + (((b & 31) - l) * k >> 5)));
}
static void shaman_dance(int32_t w, int32_t h)
{
    int big = h > 130;
    float s0 = (float)h / 225.0f, cx = (float)w * 0.5f, gy = (float)h - (big ? 34.0f : 13.0f), a = da.b * 0.125f;      /* round the pot in eight beats */
    float si = fm_sin_turns(a), co = fm_sin_turns(a + 0.25f), x = cx + si * (big ? 68.0f : 74.0f), y = gy + (co + 0.2f) * (big ? 17.0f : 5.0f), s = s0 * (0.90f + 0.10f * co) * (big ? 1.0f : 1.08f);
    float lv = vz.lv[T_KICK], u = lv > 0.003f ? fm_minf(1.0f, -fm_logf(lv) / 9.0f * 2.6f) : 1.0f, ps = s0 * (big ? 1.0f : 0.92f);
    uint32_t i;
    for (i = 0; i < 16u; i++) {                       /* a circle of stones: the bar runs round it */
        float sa = fm_sin_turns((float)i / 16.0f), ca = fm_sin_turns((float)i / 16.0f + 0.25f), px = cx + 110.0f * sa, py = gy + (big ? 24.0f : 8.0f) * ca + 3.0f, z = (2.6f + 1.2f * ca) * (big ? 1.3f : 0.8f);
        quad(px - z * 1.5f, py + z, px - z * 0.6f, py - z, px + z * 0.8f, py - z * 0.8f, px + z * 1.5f, py + z, (playing && step_no == i) || (float)i < 16.0f * da.drop - 0.2f ? T_ACC : T_MID);      /* a build lights them one after another */
    }
    if (u < 1.0f && big) for (i = 0; i < 24u; i++) {  /* the stamp of his foot runs out over the ground */
        float q = 44.0f + 66.0f * u, t0 = (float)i / 24.0f, t1 = ((float)i + 0.6f) / 24.0f;
        bar_(cx + q * fm_sin_turns(t0), gy + q * 0.22f * fm_sin_turns(t0 + 0.25f), cx + q * fm_sin_turns(t1), gy + q * 0.22f * fm_sin_turns(t1 + 0.25f), 3.0f * (1.0f - u) + 0.6f, T_ACC);
    }
    if (vz.flash > 0.03f && playing) {                /* the drop lands: one ring runs out of the pot over everything */
        float r = 20.0f + 160.0f * (1.0f - vz.flash), r1 = r + 12.0f * vz.flash + 1.5f, py = gy - 30.0f * ps;
        for (i = 0; i < 32u; i++) {
            float t0 = (float)i / 32.0f, t1 = t0 + 1.0f / 32.0f, s0_ = fm_sin_turns(t0), c0 = fm_sin_turns(t0 + 0.25f), s1 = fm_sin_turns(t1), c1 = fm_sin_turns(t1 + 0.25f);
            quad(cx + r * s0_, py + r * c0, cx + r * s1, py + r * c1, cx + r1 * s1, py + r1 * c1, cx + r1 * s0_, py + r1 * c0, T_ACC);
        }
    }
    steam(cx, gy - 61.0f * ps, ps, big ? 100.0f : 44.0f);
    if (da.ghost > 0.06f) {                           /* the ghost at the pads: his double across the fire, a beat behind, his feet off the ground */
        da.fat = 0.01f;                               /* (no lights on its antlers) */
        dancer(cx - si * (big ? 68.0f : 74.0f), gy - (co - 0.2f) * (big ? 17.0f : 5.0f) - (big ? 9.0f : 5.0f), s0 * (0.90f - 0.10f * co) * (big ? 1.0f : 1.08f), da.b + 1.0f, 1, blend(T_BG, T_MID, da.ghost * 0.8f));
        da.fat = 0.0f;
    }
    if (co < 0.0f) cut_dancer(x, y, s, big);
    cauldron(cx, gy, ps);
    flames(cx, gy, ps);
    if (co >= 0.0f) cut_dancer(x, y, s, big);
}
