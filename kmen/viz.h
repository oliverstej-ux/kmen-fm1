/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN's pictures: cut like a stencil, in the theme's six colours. Everything is drawn with filled shapes into the
 * strip under way (vy: the strip's top on the picture), so one scene serves the small window and the whole screen. */
static int32_t vy;                       /* rows of the picture above this strip */
typedef struct { const char *name; uint16_t c[6]; uint8_t many; } theme_t;   /* ground, ink, dim, middle, two that glow; many: the echoes take the whole wheel */
#define NTHEME 10
static const theme_t THEMES[NTHEME] = {
    {"KMEN",      {0x0000, 0xFFFF,             RGB(46, 46, 46),  RGB(140, 140, 140), RGB(172, 255, 0),   RGB(255, 24, 48)}, 0},      /* black and white; poison green and red, rarely */
    {"MONO",      {0x0000, 0xFFFF,             RGB(66, 66, 66),  RGB(150, 150, 150), RGB(255, 255, 255), RGB(150, 150, 150)}, 0},
    {"LIGHT",     {RGB(238, 236, 226), 0x0000, RGB(196, 194, 184), RGB(112, 110, 104), RGB(210, 30, 50), RGB(30, 80, 200)}, 0},
    {"CONTRAST",  {0x0000, 0xFFFF,             RGB(80, 80, 80),  RGB(200, 200, 200), RGB(255, 240, 0),   RGB(0, 240, 255)}, 0},
    {"BLOOD",     {0x0000, RGB(255, 232, 220), RGB(64, 18, 18),  RGB(170, 90, 80),   RGB(255, 30, 20),   RGB(255, 150, 20)}, 0},
    {"ULTRAVIOLET", {RGB(10, 0, 26), RGB(245, 230, 255), RGB(52, 30, 86), RGB(150, 110, 200), RGB(255, 40, 220), RGB(60, 230, 255)}, 1},
    {"ACID",      {RGB(255, 230, 0), 0x0000,   RGB(222, 190, 0), RGB(120, 100, 0),   RGB(220, 0, 90),    RGB(0, 110, 60)}, 0},
    {"AYA",       {RGB(0, 16, 14), RGB(255, 240, 200), RGB(16, 60, 56), RGB(120, 160, 120), RGB(255, 130, 20), RGB(20, 230, 160)}, 1},
    {"ICE",       {RGB(0, 8, 24), RGB(230, 246, 255), RGB(24, 48, 84), RGB(110, 150, 190), RGB(60, 200, 255), RGB(255, 255, 255)}, 0},
    {"PSYCHO",    {0x0000, 0xFFFF,             RGB(50, 40, 60),  RGB(160, 150, 170), 0, 0}, 1},   /* the glow walks round the wheel */
};
static uint16_t th[6];
#define T_BG th[0]
#define T_FG th[1]
#define T_DIM th[2]
#define T_MID th[3]
#define T_ACC th[4]
#define T_AC2 th[5]
static uint16_t wheel(float h)           /* a pure colour, h in turns */
{
    float r = fm_clampf(0.5f + fm_sin_turns(h + 0.25f), 0.0f, 1.0f), g = fm_clampf(0.5f + fm_sin_turns(h - 0.0833f), 0.0f, 1.0f),
          b = fm_clampf(0.5f + fm_sin_turns(h - 0.4167f), 0.0f, 1.0f);
    return RGB((uint32_t)(r * 255.0f), (uint32_t)(g * 255.0f), (uint32_t)(b * 255.0f));
}

typedef struct { float x, y; } pt_t;
/* the tale's list: a picture is worked out once, while the panel still takes the last one, into lines, plates and discs; the strips only draw them (tale.h) */
static uint8_t trec_;                     /* what is drawn now goes into the list */
static uint32_t tl_n_, tl_lost_;          /* halfwords in it; how much found no room (never: the tests ask) */
#define TLIST 11600u
static int16_t tlist_[TLIST] PLAT_POOL;
enum { TO_LINE, TO_POLY, TO_DISC, TO_FLESH, TO_WINDOW, TO_INNER, TO_OPEN, TO_ROWS, TO_LIGHT, TO_BOX, TO_PATH, TO_THICK };
static float tra_ = -36.0f, trb_ = 204.0f;            /* the rows of the stage that are on the screen */
static uint8_t tthick_;                   /* the next line is two dots wide */
static int16_t *tput(uint32_t op, uint32_t n) { int16_t *q = &tlist_[tl_n_]; if (tl_n_ + n + 1u > TLIST) { tl_lost_ += n; return 0; } q[0] = (int16_t)(op | n << 4); tl_n_ += n + 1u; return q + 1; }
static uint8_t tclip_;                    /* the tale only: what is drawn stays within these spans of the strip's rows */
static int16_t tcl_[120][2] PLAT_POOL;
static void hline(int32_t x0, int32_t x1, int32_t y, uint16_t c)      /* cv_rect's one row, two pixels a write */
{
    if (tclip_) { if ((uint32_t)y >= 120u) return; if (x0 < tcl_[y][0]) x0 = tcl_[y][0]; if (x1 > tcl_[y][1]) x1 = tcl_[y][1]; }
    y += cv_oy;
    if (x0 < 0) x0 = 0;
    if (x1 > (int32_t)cv_w - 1) x1 = (int32_t)cv_w - 1;
    if (x1 < x0 || y < cv_y0 || y >= cv_y1) return;
    fill_(&cv_px[(uint32_t)y * cv_w + (uint32_t)x0], (uint32_t)(x1 - x0) + 1u, swap16(c));
}

#define POLY_E 32u                       /* the most corners any shape here has */
#define POLY_H 120                       /* .. and the most rows of the quick way */
static void poly(const pt_t *p, uint32_t n, uint16_t c)     /* filled, even-odd; at most 24 crossings a row */
{
    struct { float x, y, k, y2; } e[POLY_E];
    float y0 = 1e9f, y1 = -1e9f, xs[24];
    int32_t y, a, b;
    uint32_t i, j, k, m;
    if (trec_) {                                       /* sixteenths of a pixel; its highest and lowest row first */
        int16_t *q; float x0 = 1e9f, x1 = -1e9f;
        for (i = 0; i < n; i++) { y0 = fm_minf(y0, p[i].y); y1 = fm_maxf(y1, p[i].y); x0 = fm_minf(x0, p[i].x); x1 = fm_maxf(x1, p[i].x); }
        if (y1 < tra_ || y0 > trb_ || x1 < 0.0f || x0 > 240.0f || !(q = tput(TO_POLY, 3u + 2u * n))) return;
        q[0] = (int16_t)c; q[1] = (int16_t)fm_maxf(y0 - 1.0f, -300.0f); q[2] = (int16_t)fm_minf(y1 + 1.0f, 300.0f); q += 3;
        for (i = 0; i < n; i++) { *q++ = (int16_t)(fm_clampf(p[i].x, -2000.0f, 2000.0f) * 16.0f); *q++ = (int16_t)(fm_clampf(p[i].y, -2000.0f, 2000.0f) * 16.0f); }
        return;
    }
    for (i = 0; i < n; i++) {
        y0 = fm_minf(y0, p[i].y);
        y1 = fm_maxf(y1, p[i].y);
    }
    a = (int32_t)fm_maxf(y0 - (float)vy, 0.0f);
    b = (int32_t)fm_minf(y1 - (float)vy + 1.0f, (float)cv_h - 1.0f);
    if (a < cv_y0 - cv_oy) a = cv_y0 - cv_oy;
    if (b > cv_y1 - 1 - cv_oy) b = cv_y1 - 1 - cv_oy;
    if (a > b) return;
    if (b - a < POLY_H) {                  /* most of them, and quicker: each edge goes once down the rows it crosses, instead of each row asking all the edges. The same dots as below */
        static int32_t row[POLY_H][4]; static uint8_t in_[POLY_H];
        uint32_t over_ = 0;
        for (y = a; y <= b; y++) in_[y - a] = 0;
        for (i = 0, j = n - 1u; i < n; j = i++) {
            float A = p[i].y, B = p[j].y, lo = A < B ? A : B, hi = A < B ? B : A, K, X = p[i].x; int32_t r = (int32_t)fm_maxf(lo - (float)vy - 1.0f, (float)a), z;
            if (A == B) continue;
            K = (p[j].x - X) / (B - A);
            while (r <= b && (float)(r + vy) + 0.5f < lo) r++;
            if (r > b) continue;                       /* it lies below the strip */
            { int32_t e_ = r; int32_t v_, k_, *w = &row[r - a][0]; uint8_t *i_ = &in_[r - a];
              e_ = (int32_t)hi - vy - 1; if (e_ < r) e_ = r; while ((float)(e_ + vy) + 0.5f < hi) e_++;      /* the first row it does not cross any more */
              if (e_ > b + 1) e_ = b + 1;
              z = e_ - r; if (z <= 0) continue;
              v_ = (int32_t)(fm_clampf(X + ((float)(r + vy) + 0.5f - A) * K, -30000.0f, 30000.0f) * 65536.0f); k_ = z > 1 ? (int32_t)(K * 65536.0f) : 0;      /* down it goes in whole numbers, 1/65536 of a dot */
              do { uint32_t c_ = *i_; if (c_ < 4u) w[c_] = v_; else over_ = 1; *i_++ = (uint8_t)(c_ + 1u); v_ += k_; w += 4; } while (--z); }
        }
        if (!over_) {
            const uint32_t two = (uint32_t)swap16(c) << 16 | swap16(c); int32_t *x = row[0]; const uint8_t *i_ = in_; const int32_t w = (int32_t)cv_w, clip = tclip_; uint16_t *px = &cv_px[(a + cv_oy) * w]; const int16_t *cl = tcl_[clip ? a : 0];
            if (clip && b > 119) b = 119;
            for (y = b - a; y >= 0; y--, x += 4, px += w, cl += 2) {
                int32_t t; k = *i_++;
                if (k < 2u) continue;
                if (k == 2u) { if (x[0] > x[1]) { t = x[0]; x[0] = x[1]; x[1] = t; } }
                else for (i = 1; i < k; i++) for (j = i; j && x[j - 1] > x[j]; j--) { t = x[j]; x[j] = x[j - 1]; x[j - 1] = t; }
                for (i = 0; i + 1u < k; i += 2u) {       /* (hline, here) */
                    int32_t p0 = (x[i] + 0x8000) >> 16, p1 = (x[i + 1u] - 0x8000) >> 16;
                    if (clip) { if (p0 < cl[0]) p0 = cl[0]; if (p1 > cl[1]) p1 = cl[1]; }
                    if (p0 < 0) p0 = 0;
                    if (p1 >= w) p1 = w - 1;
                    if (p1 >= p0) fill_in(px + p0, (uint32_t)(p1 - p0) + 1u, two);
                }
            }
            return;
        }
    }
    y0 = (float)(a + vy) + 0.5f;                       /* only the edges that cross a row of this strip */
    y1 = (float)(b + vy) + 0.5f;
    for (i = 0, m = 0, j = n - 1u; i < n; j = i++)
        if (!((p[i].y > y1 && p[j].y > y1) || (p[i].y <= y0 && p[j].y <= y0)) && m < POLY_E) {
            e[m].x = p[i].x; e[m].y = p[i].y; e[m].y2 = p[j].y; e[m].k = p[j].y != p[i].y ? (p[j].x - p[i].x) / (p[j].y - p[i].y) : 0.0f; m++;
        }
    for (y = a; y <= b; y++) {
        float yy = (float)(y + vy) + 0.5f;
        for (i = 0, k = 0; i < m; i++)
            if ((e[i].y <= yy) != (e[i].y2 <= yy) && k < 24u)
                xs[k++] = e[i].x + (yy - e[i].y) * e[i].k;
        for (i = 1; i < k; i++)
            for (j = i; j && xs[j - 1] > xs[j]; j--) {
                float t = xs[j];
                xs[j] = xs[j - 1];
                xs[j - 1] = t;
            }
        for (i = 0; i + 1u < k; i += 2u)
            hline((int32_t)(xs[i] + 0.5f), (int32_t)(xs[i + 1] - 0.5f), y, c);
    }
}
static void disc(float x, float y, float r, uint16_t c)
{
    int32_t yy, a = (int32_t)(y - r) - vy, b = (int32_t)(y + r) - vy;
    if (r < 0.5f)
        return;
    if (trec_) { int16_t *q; if (y + r < tra_ || y - r > trb_ || x + r < 0.0f || x - r > 240.0f || !(q = tput(TO_DISC, 4))) return; q[0] = (int16_t)c; q[1] = (int16_t)(fm_clampf(x, -2000, 2000) * 16.0f); q[2] = (int16_t)(fm_clampf(y, -2000, 2000) * 16.0f); q[3] = (int16_t)(fm_minf(r, 2000) * 16.0f); return; }
    if (a < 0) a = 0;
    if (b > (int32_t)cv_h - 1) b = (int32_t)cv_h - 1;
    for (yy = a; yy <= b; yy++) {
        float d = (float)(yy + vy) - y, w = r * r - d * d;
        if (w > 0.0f) {
            w = fm_sqrtf(w);
            hline((int32_t)(x - w + 0.5f), (int32_t)(x + w - 0.5f), yy, c);
        }
    }
}
static void star(float x, float y, float r, float r2, uint32_t n, float a, uint16_t c);
/* nothing here is round: a disc is cut from straight edges, a small one is a square on its tip */
/* a loudspeaker, and an eye: rings in rings, the one round thing in the picture; push 0..1 drives the cone out */
static void speaker(float x, float y, float r, float push, uint16_t fg)
{
    disc(x, y, r, fg);
    disc(x, y, r * 0.88f, T_BG);
    disc(x, y, r * (0.72f + 0.12f * push), fg);
    disc(x, y, r * (0.60f + 0.12f * push), T_BG);
    disc(x, y, r * (0.26f + 0.20f * push), fg);
    disc(x, y, r * 0.10f, T_BG);
}

/* levels the pictures move to: main loop, from hits[] */
static struct { float lv[NT], spin, warp, flash, t, loud, chi, turn, cost, hold, walk, bt, crawl; uint8_t seen[NT], land, held, stage, big; uint32_t beat; } vz;
static void sparks_step(float dt);
static void eye_step(float dt);
static void dance_step(float dt);
static void viz_step(float dt)
{
    static const float SPEED[3] = {0.45f, 1.0f, 1.9f};
    float mo = SPEED[set.motion % 3u];
    uint32_t i;
    for (i = 0; i < 6u; i++)
        th[i] = THEMES[set.theme % NTHEME].c[i];
    if (set.theme == NTHEME - 1) {
        th[4] = wheel(vz.t * 0.05f);
        th[5] = wheel(vz.t * 0.05f + 0.45f);
    }
    for (i = 0; i < NT; i++) {
        vz.lv[i] *= fm_expf(-dt * (i == T_DRONE ? 1.5f : i == T_HAT ? 16.0f : 9.0f));
        if (hits[i] != vz.seen[i]) {
            vz.seen[i] = hits[i];
            vz.lv[i] = 1.0f;
        }
    }
    if (landed != vz.land) {
        vz.land = landed;
        vz.flash = 1.0f;
    }
    vz.flash = fm_maxf(0.0f, vz.flash - dt * 2.2f);
    vz.t += dt * mo;
    if (vz.t > 1000.0f)
        vz.t -= 1000.0f;
    {                                                 /* a key held: they come alive; let go, they slow down and stand */
        float to = vz.held ? 1.0f : 0.0f;
        vz.hold += (to - vz.hold) * fm_minf(1.0f, dt * (vz.held ? 7.0f : 4.0f));
        vz.walk += dt * vz.hold;
        if (vz.walk > 1000.0f) vz.walk -= 1000.0f;
        if (vz.held) { vz.crawl += dt * 0.42f; if (vz.crawl > 0.5f) vz.crawl -= 1.0f; }      /* off to the right, in from the left */
        else vz.crawl *= fm_maxf(0.0f, 1.0f - 6.0f * dt);                                       /* and home to the middle */
        vz.bt += dt * mo * (0.35f + 1.9f * vz.hold);
        if (vz.bt > 1000.0f) vz.bt -= 1000.0f;
    }
    vz.spin += dt * mo * (playing ? (drop_st ? 0.9f : 0.16f) * bpm_now / 60.0f : 0.03f);
    vz.spin -= fm_floorf(vz.spin);
    {                                                 /* how loud it is out there: the sound's peak, times MASTER */
        int32_t pk = 0;
        for (i = 0; i < 128u; i++) {
            int32_t v = scope[i] < 0 ? -scope[i] : scope[i];
            if (v > pk) pk = v;
        }
        vz.loud += (fm_minf(1.0f, (float)pk / 100.0f) * (float)plat_master() / 4096.0f - vz.loud) * 0.25f;
    }
    {                                                 /* the life force: how loud, how far the effects are turned, how much is being turned */
        float f = (float)(pj.fx[FP_PHASER] + pj.fx[FP_CRUSH] + pj.fx[FP_DRIVE]) / 300.0f + fm_fabsf((float)pj.fx[FP_FILTER] - 50.0f) / 160.0f + (float)pj.fx[FP_ECHO] / 700.0f;
        float to = fm_minf(1.0f, 0.38f * vz.loud * (float)(playing != 0) + 0.7f * f + 0.25f * (float)pj.inten / 100.0f * vz.loud + vz.turn);
        if (vz.flash > 0.0f) to = 1.0f;
        vz.turn = fm_maxf(0.0f, vz.turn - dt * 0.22f);
        vz.chi += (to - vz.chi) * (to > vz.chi ? 0.25f : 0.05f);
    }
    eye_step(dt);
    dance_step(dt);
    sparks_step(dt);
    vz.warp += ((float)pj.kb[T_KICK][2] / 100.0f * mo - vz.warp) * 0.1f;
}

static float ease3(float u) { u = 1.0f - u; return 1.0f - u * u * u; }
static void quad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, uint16_t c)
{
    pt_t q[4] = {{ax, ay}, {bx, by}, {cx, cy}, {dx, dy}};
    poly(q, 4, c);
}
static void bar_(float x0, float y0, float x1, float y1, float w, uint16_t c)      /* a thick line */
{
    float dx = x1 - x0, dy = y1 - y0, l = fm_sqrtf(dx * dx + dy * dy + 0.01f), nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f;
    quad(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}
static void star(float x, float y, float r, float r2, uint32_t n, float a, uint16_t c)   /* n points; r2 = r: a polygon */
{
    pt_t q[24];
    uint32_t i;
    if (n > 12u) n = 12u;
    for (i = 0; i < 2u * n; i++) {
        float t = a + (float)i / (float)(2u * n), rr = i & 1u ? r2 : r;
        q[i].x = x + rr * fm_sin_turns(t + 0.25f);
        q[i].y = y + rr * fm_sin_turns(t);
    }
    poly(q, 2u * n, c);
}

/* KMEN's own head: a skull built from a sound system. Half a shape is listed; the other half is its mirror. */
static float hx, hy, hs, hj;             /* where it is, its scale, the jaw's drop */
#define H(c, dy, ...) do { static const int8_t v_[] = {__VA_ARGS__}; mirror_poly(v_, sizeof v_ / 2u, dy, c); } while (0)


/* ------------------------------------------------------ the inhabitants --- */
/* one for each of the 128 sounds, by the track they belong to: demons (kick), serpents (bass), aliens (hat), witches
 * (clap), shamans (perc), potions (acid), prophets (stab), portals (drone). i picks horns, eyes, plumes..., k is the hit. */
static uint32_t cs;                      /* the seed of the one being drawn */
#define R(c, dy, ...) do { static const int8_t v_[] = {__VA_ARGS__}; shp(v_, sizeof v_ / 2u, dy, c, 1); } while (0)







#include "beings.h"
static void creature(uint32_t t, uint32_t i, float x, float y, float s, float k);
/* KMEN's grid: a lattice of small marks behind whoever is on stage. Every hit sends a wave through it, out from the middle:
 * the marks swell, light up and sink back. Each track has its own mark, so the ground alone says where you are. */
/* the figure torn by the dirt: slabs of it pushed aside, for as long as the knob says so; only between columns xa and xb */
static void rip(int32_t xa, int32_t xb, int32_t ya, int32_t yb, float amp)
{
    int32_t y, x, w = xb - xa, d;
    uint32_t beat = (uint32_t)hits[T_KICK] + (uint32_t)(vz.bt * 1.5f);
    if (amp < 1.0f) return;
    for (y = ya - vy < 0 ? 0 : ya - vy; y < yb - vy && y < (int32_t)cv_h; y++) {
        uint32_t h = ((uint32_t)((y + vy) / 7) * 2654435761u) ^ (beat * 40503u);
        uint16_t *p = &cv_px[y * (int32_t)cv_w + xa];
        h ^= h >> 13;
        d = h % 3u ? 0 : (int32_t)(amp * (float)((int32_t)(h >> 5 & 31u) - 15) / 15.0f);
        if (d > 0) { for (x = w - 1; x >= d; x--) p[x] = p[x - d]; for (; x >= 0; x--) p[x] = T_BG; }
        else if (d < 0) { for (x = 0; x < w + d; x++) p[x] = p[x - d]; for (; x < w; x++) p[x] = T_BG; }
    }
}
/* the sigil: a thin circle round the one who is called, ticks like a dial, and the track's own star turning in it. The bar
 * runs round it, a tick a step, so the plate keeps time */
/* one of them on stage: clean on black; the hit throws their outline off in one or two hard bands. A held key moves them,
 * each kind in its own way */
/* the picture cut into slabs: on the kick some of them jump aside, whole pixels, and snap back */
/* ---- sparks: thrown off by the sound, as many and as fast as it is loud (what plays, times MASTER) */
#define NSPARK 72u
static struct { float x, y, vx, vy, life; uint8_t kind, hue; } sp[NSPARK];
static uint32_t sp_w, sp_seed = 77u;
static uint32_t sr_(uint32_t n) { sp_seed ^= sp_seed << 13; sp_seed ^= sp_seed >> 17; sp_seed ^= sp_seed << 5; return (sp_seed >> 7) % n; }
static void sparks_step(float dt)
{
    static float owe;
    uint32_t i;
    float e = vz.loud;
    owe += dt * (e * e * 34.0f * (set.motion == 0 ? 0.3f : 1.0f) + (playing ? 2.0f : 0.0f)) + (vz.lv[T_KICK] > 0.95f ? 2.0f * e * e : 0.0f);
    while (owe >= 1.0f) {
        float a = (float)sr_(1000u) / 1000.0f, v = (30.0f + 230.0f * e) * (0.5f + (float)sr_(100u) / 100.0f);
        i = sp_w++ % NSPARK;
        owe -= 1.0f;
        sp[i].x = 46.0f * fm_sin_turns(a);
        sp[i].y = 46.0f * fm_sin_turns(a + 0.25f);
        sp[i].vx = v * fm_sin_turns(a + 0.04f);
        sp[i].vy = v * fm_sin_turns(a + 0.29f);
        sp[i].life = 1.0f;
        sp[i].kind = (uint8_t)sr_(5u);
        sp[i].hue = (uint8_t)sr_(24u);
    }
    for (i = 0; i < NSPARK; i++)
        if (sp[i].life > 0.0f) {                      /* they swirl, slow down and go out */
            float w = 1.6f * dt, x = sp[i].vx, y = sp[i].vy;
            sp[i].vx = (x - y * w) * (1.0f - 0.7f * dt);
            sp[i].vy = (y + x * w) * (1.0f - 0.7f * dt);
            sp[i].x += sp[i].vx * dt;
            sp[i].y += sp[i].vy * dt;
            sp[i].life -= dt * 0.75f;
        }
}
/* what stands right of the axis stands left of it too: the picture folded once, to the pixel */

/* ------------------------------------------------------------- the mark --- */
/* KMEN's mark: the shaman who is also the totem. The skull is his face; feathers and a third eye over it, mushrooms in the
 * lifted hands, a rib cage for a drum, roots for feet. open 0..1: how far he has unfolded (the intro) */
/* the name as it is sprayed on a sound system's tarp: blades, not letters. Strokes end in long points, the outer ones run on
 * into wings that mirror each other, a spine falls from the middle; and it never quite holds still: slabs of it slip on the
 * hit. h is the height of the letters; show 0..1 grows it from the middle out */
static void blade(float cx, float y, float s, float x0, float y0, float x1, float y1, float w, float u, uint16_t c)      /* a stroke, fat where it starts, a point where it ends */
{
    float dx = (x1 - x0) * u, dy = (y1 - y0) * u, l = fm_sqrtf(dx * dx + dy * dy) + 0.01f, nx = -dy / l * w, ny = dx / l * w;
    pt_t q[4] = {{cx + s * (x0 + nx), y + s * (y0 + ny)}, {cx + s * (x0 + 0.30f * dx + nx * 0.9f), y + s * (y0 + 0.30f * dy + ny * 0.9f)}, {cx + s * (x0 + dx), y + s * (y0 + dy)}, {cx + s * (x0 - nx), y + s * (y0 - ny)}};
    poly(q, 4, c);
}
static void name_cut(float cx, float y, float h, float show, float hit)
{
    /* x0 y0 x1 y1 width*10, in units of 1/20 of the height, x from the middle; when it grows */
    static const int8_t S[][6] = {
        /* K */ {-51,-3, -51,31, 28, 2}, {-51,23, -51,-9, 24, 2}, {-47,11, -29,-8, 24, 2}, {-47,8, -27,29, 26, 2}, {-42,10, -35,10, 14, 2},
        /* M */ {-23,-3, -23,30, 26, 1}, {-23,-1, -12,17, 28, 1}, {-1,-1, -12,17, 28, 1}, {-1,-3, -1,30, 26, 1}, {-12,10, -12,37, 18, 0},
        /* E */ {6,1, 24,-4, 24, 1}, {6,10, 21,10, 20, 1}, {6,19, 24,24, 24, 1}, {6,-2, 6,30, 26, 1}, {6,22, 6,-9, 20, 1},
        /* N */ {31,23, 31,-9, 26, 2}, {31,-1, 48,20, 28, 2}, {49,-3, 49,31, 28, 2}, {49,23, 49,-9, 22, 2}, {31,-2, 31,29, 20, 2},
        /* wings */ {-55,4, -84,-5, 20, 3}, {-55,11, -92,9, 22, 3}, {-55,18, -80,24, 18, 3}, {53,4, 82,-5, 20, 3}, {53,11, 90,9, 22, 3}, {53,18, 78,24, 18, 3},
        /* thorns */ {-37,21, -39,34, 10, 3}, {-18,26, -17,36, 9, 3}, {12,21, 14,34, 10, 3}, {38,14, 40,33, 11, 3}, {-68,8, -72,17, 8, 3}, {66,8, 70,17, 8, 3}, {-36,-3, -34,-13, 9, 3}, {36,3, 37,-13, 9, 3}, {-12,3, -12,-11, 11, 3}, {15,-2, 15,-12, 9, 3}};
    float s = h / 20.0f;
    uint32_t i, g;
    for (g = 0; g < 2u; g++)                          /* first its own shadow, a little aside, then itself */
        for (i = 0; i < sizeof S / sizeof S[0]; i++) {
            float u = fm_clampf(show * 2.6f - 0.42f * (float)S[i][5], 0.0f, 1.0f);
            if (u <= 0.0f || (!g && S[i][5] == 3)) continue;
            blade(cx + (g ? 0.0f : 2.0f + 3.0f * hit), y + (g ? 0.0f : 1.6f), s, S[i][0], S[i][1], S[i][2], S[i][3], (float)S[i][4] * 0.1f, 1.0f - (1.0f - u) * (1.0f - u), g ? T_FG : T_DIM);
        }
}

/* ------------------------------------------------------------- pictures --- */

#include "eye.h"
#include "dance.h"
enum { VZ_AUTO, VZ_DIM, VZ_KMEN, VZ_RITUAL, VZ_PARTY, VZ_OOZE, VZ_MANDALA, VZ_EYES, VZ_SPIRAL, VZ_TUNNEL, VZ_WALL, VZ_CHAKRA, VZ_LAB, VZ_EYE, VZ_DANCE, VZ_FIRE, VZ_BEING, VZ_TRIBE, VZ_BODY, VZ_POT, VZ_TALE, NVZ };
static const char *const VIZ_NAME[NVZ] = {[VZ_AUTO] = "AUTO", [VZ_EYE] = "THE EYE", [VZ_FIRE] = "AYA SHAMAN", [VZ_BEING] = "LIVING X-RAY", [VZ_TRIBE] = "BODY + CAULDRON", [VZ_BODY] = "ONE BODY",
                                          [VZ_POT] = "CAULDRON", [VZ_TALE] = "THE TALE"};
static void xray_fire(int32_t w, int32_t h);
static void being_now(int32_t w, int32_t h);         /* (anatomy.h) */
static void pict_ahead(int32_t w, int32_t h, int32_t top);
static int myth_; static void myth(int32_t w, int32_t h);      /* (myth.h) */
static void tribe(int32_t w, int32_t h, int risen);  /* (shaman.h) */
#define IS_TRIBE(P) ((P) >= VZ_TRIBE && (P) <= VZ_POT)
#define RISEN(P, H) ((P) == VZ_POT || ((P) == VZ_TRIBE && (H) > 130))      /* the body over the tracks, large the cauldron */
static void tale(int32_t w, int32_t h);              /* (tale.h) */
static uint8_t saver_;                                /* nobody has touched it for a while: the large picture tells its tale, whatever was chosen */
static uint32_t viz_now(int small)                    /* AUTO: over the tracks always the one body; large, another picture every eight bars */
{
    static const uint8_t TOUR[8] = {VZ_POT, VZ_BEING, VZ_EYE, VZ_FIRE, VZ_BODY, VZ_EYE, VZ_BEING, VZ_FIRE};
    if ((saver_ && !small) || (set.pict == VZ_TALE && !small)) return VZ_TALE;
    if (set.pict == VZ_TALE) return VZ_BODY;
    return set.pict == VZ_AUTO ? small ? (uint32_t)VZ_BODY : TOUR[(bar_no / 8u) % 8u] : set.pict;
}
#define NROW 8u
static const uint8_t VIZ_ROW[NROW] = {VZ_AUTO, VZ_TRIBE, VZ_BODY, VZ_POT, VZ_TALE, VZ_FIRE, VZ_BEING, VZ_EYE};      /* the old ones the user threw out in 1.05 (fractals, chakras, totem, mandala ..) keep their numbers, unused */
static int viz_kept(uint32_t p) { uint32_t i; for (i = 0; i < NROW; i++) if (VIZ_ROW[i] == p) return 1; return 0; }
static uint32_t viz_turn(uint32_t p, int32_t d)       /* the picture d further on, in the order they are shown to the player */
{
    uint32_t i;
    for (i = 0; i < NROW && VIZ_ROW[i] != p; i++) {}
    return VIZ_ROW[(uint32_t)((int32_t)(i % NROW) + d + 8 * (int32_t)NROW) % NROW];
}
static void viz(int32_t w, int32_t h)                 /* the picture, w x h, into the strip at vy */
{
    uint32_t t = viz_now(h <= 130);
    if (myth_ && h > 130) { myth(w, h); return; }
    if (IS_TRIBE(t)) tribe(w, h, RISEN(t, h));
    else if (t == VZ_TALE) tale(w, h);
    else if (t == VZ_EYE) the_eye(w, h);
    else if (t == VZ_BEING) being_now(w, h);
    else if (LOOK_) shaman_dance(w, h);
    else xray_fire(w, h);
}
