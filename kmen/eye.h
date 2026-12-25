/* SPDX-License-Identifier: MPL-2.0 */
/* THE EYE, KMEN's main picture: one huge eye that looks about in time, loses its mind a little more every two bars, and
 * whose lids have teeth. Since 1.05 in the X-ray's hand: contours in contours, the iris a tunnel without an end (the_eye, tale.h). The kick opens the pupil and makes the lids bite; a build opens eyes all over the picture, and when
 * the drop lands every one of them looks at you. Few and large shapes: it has to be read on a small panel at arm's length. */
enum { EY_ROUND, EY_SLIT, EY_SPIRAL, EY_THREE, NEY };
static struct { float gx, gy, tx, ty, open, many, rot, pup; uint32_t key, mode, bar; uint8_t land; } ey;
static float eh(uint32_t n) { n = (n + 11u) * 2654435761u; n ^= n >> 15; n *= 2246822519u; n ^= n >> 13; return (float)(n & 1023u) / 1023.0f; }
static void eye_step(float dt)
{
    uint32_t key = playing ? bar_no * 8u + step_no / 2u : (uint32_t)(vz.t * 1.1f), want = playing ? (bar_no / 2u) % NEY : (uint32_t)(vz.t / 6.0f) % NEY;
    float to, k = vz.lv[T_KICK];
    if (key != ey.key) {                              /* it looks somewhere else; now and then straight at you */
        ey.key = key;
        ey.tx = (key & 7u) > 5u ? 0.0f : 2.0f * eh(key) - 1.0f;
        ey.ty = (key & 7u) > 5u ? 0.0f : 2.0f * eh(key + 77u) - 1.0f;
    }
    if (landed != ey.land) { ey.land = landed; ey.bar = bar_no; }
    to = drop_st != DR_OFF ? fm_minf(1.0f, 0.15f + (float)drop_steps / 40.0f) : playing && landed && ey.bar == bar_no ? 1.0f : 0.0f;
    ey.many += (to - ey.many) * fm_minf(1.0f, dt * 6.0f);
    if (drop_st == DR_OFF && to > 0.5f) ey.tx = ey.ty = 0.0f;
    ey.gx += (ey.tx - ey.gx) * fm_minf(1.0f, dt * 20.0f);
    ey.gy += (ey.ty - ey.gy) * fm_minf(1.0f, dt * 20.0f);
    to = want == ey.mode ? 1.0f : 0.0f;               /* it changes behind closed lids */
    ey.open += (to - ey.open) * fm_minf(1.0f, dt * (to > 0.5f ? 13.0f : 30.0f));
    if (ey.open < 0.10f) ey.mode = want;
    ey.pup += (k - ey.pup) * fm_minf(1.0f, dt * (k > ey.pup ? 45.0f : 11.0f));
    ey.rot += dt * (0.25f + 0.9f * vz.lv[T_BASS] + 0.8f * vz.lv[T_ACID]);
    if (ey.rot > 64.0f) ey.rot -= 64.0f;
}
static void slit(float x, float y, float rx, float ry, uint16_t c)
{
    pt_t q[16];
    uint32_t i;
    for (i = 0; i < 16u; i++) { q[i].x = x + rx * fm_sin_turns((float)i / 16.0f); q[i].y = y + ry * fm_sin_turns((float)i / 16.0f + 0.25f); }
    poly(q, 16, c);
}
#define EL 14u                                        /* a lid's straight runs */
static float lid_f(float u, float lean) { return (1.0f - u * u) * (1.0f + lean * u); }
static void lens(float cx, float cy, float w, float h, uint16_t c)
{
    pt_t q[20];
    uint32_t i;
    for (i = 0; i < 10u; i++) {
        float u = -1.0f + 0.2f * (float)i;
        q[i].x = cx + u * w; q[i].y = cy - h * lid_f(u, 0.08f);
        q[i + 10u].x = cx - u * w; q[i + 10u].y = cy + h * lid_f(-u, -0.08f);
    }
    poly(q, 20, c);
}
static void eye_small(float x, float y, float w, float h, float open, uint32_t i)
{
    float hh = h * open, k = ey.pup, r = fm_minf(h * 0.74f, hh * 0.92f), gx = ey.gx * w * 0.16f;
    if (hh < 1.2f) return;
    lens(x, y, w + 3.0f, hh + 2.6f, T_FG);
    lens(x, y, w - 1.0f, hh, T_BG);
    disc(x + gx, y, r, T_FG);
    disc(x + gx, y, r - 2.0f, T_BG);
    if (i % 3u) { disc(x + gx, y, r * (0.40f + 0.25f * k) + 2.0f, T_ACC); disc(x + gx, y, r * (0.40f + 0.25f * k), T_BG); }
    else { slit(x + gx, y, r * (0.20f + 0.25f * k), r * 0.74f, T_ACC); slit(x + gx, y, r * (0.05f + 0.2f * k), r * 0.60f, T_BG); }
}
static void the_eye(int32_t w, int32_t h);           /* (tale.h) */
