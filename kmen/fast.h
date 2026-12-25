/* SPDX-License-Identifier: MPL-2.0 */
/* fm1-base's canvas calls (device/gfx.c) again, the same pixels in a third of the time: on the FM-1 a jump back costs as
 * much as four additions, so what fills goes two pixels a write and eight a round. From here on KMEN draws with these. */
static uint16_t *const cv_base_ = cv_px;
static uint16_t *cvb_ = cv_px;                           /* the canvas that is drawn into now */
static uint8_t cvn_;                                     /* .. which of the two halves it is */
#define cv_px cvb_
typedef uint32_t __attribute__((may_alias)) px2_t;       /* two pixels at once */
#define ROUND4 _Pragma("clang loop unroll_count(4)")
static inline __attribute__((always_inline)) void fill_in(uint16_t *p, uint32_t n, uint32_t two)      /* .. said without a jump back for anything short */
{
    px2_t *q;
    if (n && ((uintptr_t)p & 2u)) { *p++ = (uint16_t)two; n--; }
    if (n & 1u) p[n - 1u] = (uint16_t)two;
    q = (px2_t *)(void *)p;
    for (n >>= 1; n >= 16u; n -= 16u, q += 16) { q[0] = two; q[1] = two; q[2] = two; q[3] = two; q[4] = two; q[5] = two; q[6] = two; q[7] = two; q[8] = two; q[9] = two; q[10] = two; q[11] = two; q[12] = two; q[13] = two; q[14] = two; q[15] = two; }
    if (n & 8u) { q[0] = two; q[1] = two; q[2] = two; q[3] = two; q[4] = two; q[5] = two; q[6] = two; q[7] = two; q += 8; }
    if (n & 4u) { q[0] = two; q[1] = two; q[2] = two; q[3] = two; q += 4; }
    if (n & 2u) { q[0] = two; q[1] = two; q += 2; }
    if (n & 1u) q[0] = two;
}
static void fill_(uint16_t *p, uint32_t n, uint16_t sc) { fill_in(p, n, (uint32_t)sc << 16 | sc); }      /* n pixels, the colour as it lies in the canvas */
static void kv_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    uint32_t n = w * h > CV_MAX ? CV_MAX / w : h;
    cvb_ = cv_base_; cvn_ = 0;
    if (n != h) { cv_begin(w, h, bg); return; }          /* (too tall: it counts that) */
    cv_begin(w, 0, bg);                                  /* waits for the panel, clears nothing */
    cv_h = h;
    cv_y1 = (int32_t)h;
    fill_(cv_px, w * h, swap16(bg));
}
/* the next strip of a large picture, 240 x 80, in the other half of the canvas: the panel still takes the last one (lcd_blit waits for it), and nobody waits
 * for the panel here. Before, a large picture stood still for the 21 ms the panel takes */
static void kv_next(uint16_t bg)
{
    cvn_ ^= 1u; cvb_ = cv_base_ + (cvn_ ? 240u * 80u : 0u);
    cv_w = 240; cv_h = 80; cv_oy = cv_y0 = 0; cv_y1 = 80;
    fill_(cvb_, 240u * 80u, swap16(bg));
}
static void kv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w, y1 = y + h + cv_oy;
    uint16_t sc = swap16(c);
    y += cv_oy;
    if (x < 0) x = 0;
    if (y < cv_y0) y = cv_y0;
    if (x1 > (int32_t)cv_w) x1 = (int32_t)cv_w;
    if (y1 > cv_y1) y1 = cv_y1;
    if (x1 <= x) return;
    for (; y < y1; y++) fill_(&cv_px[(uint32_t)y * cv_w + (uint32_t)x], (uint32_t)(x1 - x), sc);
}
/* (KMEN's own letters, KF_*, have a box of their own kind: tools/gen_kmen_font.py; fm1.toml font_trim is for the base's) */
static int32_t kv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u, i;
    uint16_t sc = swap16(c), on[16], is[16];             /* what an alpha made of the ground it met last */
    if (y + cv_oy >= cv_y1 || y + cv_oy + (int32_t)f->h <= cv_y0) { for (; *s; s++) x += f->adv[glyph(f, (uint8_t)*s)]; return x; }      /* not in this strip: only how long it is */
    for (i = 0; i < 16u; i++) { on[i] = 0; is[i] = swap16(((r * i / 15u) << 11) | ((g * i / 15u) << 5) | (b * i / 15u)); }      /* over black, to begin with */
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s);
        const uint8_t *gd = f->data + f->off[gi] + 4;     /* its lit box: left, top, rows, bytes a row (gen_kmen_font.py) */
        uint32_t bpr = gd[-1], w = bpr * 2u;
        int32_t x0 = x - f->pad + gd[-4], a0 = x0 < 0 ? -x0 : 0, a1 = x0 + (int32_t)w > (int32_t)cv_w ? (int32_t)cv_w - x0 : (int32_t)w, yy = y + cv_oy + gd[-3], j, k,
                j0 = yy < cv_y0 ? cv_y0 - yy : 0, j1 = yy + (int32_t)gd[-2] > cv_y1 ? cv_y1 - yy : (int32_t)gd[-2];
        x += f->adv[gi];
        if (a0 >= a1) continue;
        for (j = j0; j < j1; j++) {
            const uint8_t *q = gd + (uint32_t)j * bpr;
            uint16_t *p = &cv_px[(uint32_t)(yy + j) * cv_w] + x0;
            for (k = a0; k < a1; k++) {
                uint32_t a = q[k >> 1];
                if (!(k & 1)) {
                    if (!a) { k++; continue; }           /* two at once, mostly nothing */
                    if (a == 255u && k + 1 < a1) { p[k] = p[k + 1] = sc; k++; continue; }
                    a >>= 4;
                } else a &= 15u;
                if (!a) continue;
                if (a == 15u) p[k] = sc;
                else {
                    if (on[a] != p[k]) {
                        uint32_t bg = swap16(p[k]), n = 15u - a;
                        on[a] = p[k];
                        is[a] = swap16((((r * a + (bg >> 11) * n) / 15u) << 11) | (((g * a + ((bg >> 5) & 63u) * n) / 15u) << 5) | ((b * a + (bg & 31u) * n) / 15u));
                    }
                    p[k] = is[a];
                }
            }
        }
    }
    return x;
}
#define cv_text kv_text
/* a line, the same pixels as cv_line's. Along its longer way every step is a dot; after i of them it has gone (2 i d + D) / 2 D the other way, D and d how long it
 * is this way and that: so where it comes into the strip and where it leaves is worked out and not walked, and what lies between needs no question at all */
typedef struct { int32_t D, d, sx, sy, i0, i1; int up; } run_t;      /* up: its longer way is down the rows */
static inline __attribute__((always_inline)) int run_cut(run_t *l, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, int32_t t, int32_t b)      /* the part of it in the columns 0 to w - 1 and the rows t to b - 1; 0: nothing */
{
    int32_t dx = x1 - x0, dy = y1 - y0, p0, p1, q0, q1, D, d, i0 = 0, i1;
    l->sx = 1; l->sy = 1; b--; w--;
    if (dx < 0) { dx = -dx; l->sx = -1; p0 = x0 - w; p1 = x0; } else { p0 = -x0; p1 = w - x0; }      /* steps to the first column in it and to the last */
    if (dy < 0) { dy = -dy; l->sy = -1; q0 = y0 - b; q1 = y0 - t; } else { q0 = t - y0; q1 = b - y0; }
    if (p0 > dx || q0 > dy || p1 < 0 || q1 < 0 || b < t) return 0;
    l->up = dy > dx;
    if (l->up) { D = dy; d = dx; i1 = p0; p0 = q0; q0 = i1; i1 = p1; p1 = q1; q1 = i1; } else { D = dx; d = dy; }
    i1 = D;
    if (p0 > 0) i0 = p0;
    if (p1 < i1) i1 = p1;
    if (q0 > 0) { int32_t i = ((2 * q0 - 1) * D + 2 * d - 1) / (2 * d); if (i > i0) i0 = i; }
    if (q1 < d) { int32_t i = ((2 * q1 + 1) * D + 2 * d - 1) / (2 * d) - 1; if (i < i1) i1 = i; }
    l->D = D; l->d = d; l->i0 = i0; l->i1 = i1;
    return i0 <= i1;
}
static inline __attribute__((always_inline)) void run_dots(uint16_t *p, int32_t n, int32_t E, int32_t D, int32_t d, int32_t s1, int32_t s2, uint16_t sc)      /* n dots; E < 0: straight on, else aside too */
{
    int32_t A = 2 * (d - D), B = 2 * D, P = s1 + s2, Q = -s2, m;
#define DOT_ m = E >> 31; *p = sc; E += A + (B & m); p += P + (Q & m);
    for (; n >= 8; n -= 8) { DOT_ DOT_ DOT_ DOT_ DOT_ DOT_ DOT_ DOT_ }
    while (n-- > 0) { DOT_ }
#undef DOT_
}
static void kv_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t w = (int32_t)cv_w, oy = cv_oy, t = cv_y0, b = cv_y1, dx, dy, Y = 0, i = 0, n; uint16_t sc = swap16(c), *p; run_t l;
    y0 += oy; y1 += oy;
    if ((y0 < t && y1 < t) || (y0 >= b && y1 >= b)) return;
    dx = x1 - x0; dy = y1 - y0;
    if (!dy && (x0 >= 0 || x1 >= 0)) { if (dx < 0) { i = x0; x0 = x1; x1 = i; } if (x0 < 0) x0 = 0; if (x1 >= w) x1 = w - 1; if (x0 <= x1) fill_(&cv_px[y0 * w + x0], (uint32_t)(x1 - x0) + 1u, sc); return; }
    if ((uint32_t)x0 < (uint32_t)w && (uint32_t)x1 < (uint32_t)w && y0 >= t && y1 >= t && y0 < b && y1 < b) {      /* all of it */
        l.sx = 1; l.sy = 1; if (dx < 0) { dx = -dx; l.sx = -1; } if (dy < 0) { dy = -dy; l.sy = -1; }
        l.up = dy > dx; if (l.up) { l.D = dy; l.d = dx; } else { l.D = dx; l.d = dy; }
        n = l.D + 1;
    } else {
        if (!run_cut(&l, x0, y0, x1, y1, w, t, b)) return;
        i = l.i0; n = l.i1 - i + 1; if (i) Y = (2 * i * l.d + l.D) / (2 * l.D);
    }
    p = &cv_px[l.up ? (y0 + l.sy * i) * w + x0 + l.sx * Y : (y0 + l.sy * Y) * w + x0 + l.sx * i];
    dx = l.sx; dy = l.sy * w; if (l.up) { int32_t h = dx; dx = dy; dy = h; }
    run_dots(p, n, 2 * l.d - l.D + 2 * i * l.d - 2 * Y * l.D, l.D, l.d, dx, dy, sc);
}
#define cv_line kv_line
#define cv_begin kv_begin
#define cv_rect kv_rect
