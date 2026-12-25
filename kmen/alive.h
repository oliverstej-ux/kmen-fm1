/* SPDX-License-Identifier: MPL-2.0 */
/* The sound as living tissue. Nothing here is a picture of something: every line is worked out from the wave the lit track has just made
 * (tw_, engine.h), from what its knobs are turned to and from a genome of its own. Each track lives in a world of its own: the kick in shock
 * waves, the bass in ridges of its wave, the hat in needles, the clap in cracks, the drums in cells that divide, the acid in the loop its
 * wave runs when it is set against itself, mirrored; the stab in two ripples that meet, the drone in strata that turn. */
#define AW 64u                           /* points of a wave kept, of AH waves: the last pictures' */
#define AH 24u
static int8_t ah_[AH][AW];
static uint32_t ah_n, a_hit, a_t = 99, a_seed;
static float a_e, a_k, a_age[6], a_ph;   /* how loud; the last blow, falling; how long ago the last six blows were, s */
static float awave(uint32_t j, uint32_t i) { return (float)ah_[(ah_n - j) % AH][i % AW] * (1.0f / 127.0f); }      /* j pictures ago */
static void al_clip(int32_t x, int32_t y, int32_t x1, int32_t y1, uint16_t c)      /* in the window: whole, if both its ends lie well inside (there is no hollow in a window); else point by point */
{
    int32_t i, n, Y = 0, E, D, d, s1, s2, X0, Y0, X1, Y1; uint16_t sc = swap16(c), *p; const int16_t *w; run_t l;
    if (!run_cut(&l, x, y, x1, y1, 240, 0, (int32_t)cv_h)) return;
    D = l.D; d = l.d; i = l.i0; n = l.i1 - i + 1;
    if (i) Y = (2 * i * d + D) / (2 * D);
    if (l.up) { X0 = x + l.sx * Y; Y0 = y + l.sy * i; } else { X0 = x + l.sx * i; Y0 = y + l.sy * Y; }
    if (l.i1 == D) { X1 = x1; Y1 = y1; } else { int32_t Z = (2 * l.i1 * d + D) / (2 * D); if (l.up) { X1 = x + l.sx * Z; Y1 = y + l.sy * l.i1; } else { X1 = x + l.sx * l.i1; Y1 = y + l.sy * Z; } }
    p = &cv_px[Y0 * 240 + X0]; E = 2 * d - D + 2 * i * d - 2 * Y * D;
    { const int16_t *u = tcl_[Y0], *v = tcl_[Y1];
      if (X0 >= u[0] + 2 && X0 <= u[1] - 2 && X1 >= v[0] + 2 && X1 <= v[1] - 2) { s1 = l.sx; s2 = l.sy * 240; if (l.up) { i = s1; s1 = s2; s2 = i; } run_dots(p, n, E, D, d, s1, s2, sc); return; }
      if ((X0 < u[0] && X1 < u[0] && X0 < v[0] && X1 < v[0] && Y0 == Y1) || (X0 > u[1] && X1 > u[1] && Y0 == Y1)) return; }
    w = tcl_[Y0]; p -= X0;
    for (; n > 0; n--) {
        if (X0 >= w[0] && X0 <= w[1]) p[X0] = sc;
        if (l.up) { w += 2 * l.sy; p += 240 * l.sy; if (E >= 0) { X0 += l.sx; E -= 2 * D; } }
        else { X0 += l.sx; if (E >= 0) { w += 2 * l.sy; p += 240 * l.sy; E -= 2 * D; } }
        E += 2 * d;
    }
}
static void al(float x0, float y0, float x1, float y1, uint16_t c)
{
    if ((x0 < 0 && x1 < 0) || (x0 > 239 && x1 > 239) || (y0 < (float)vy && y1 < (float)vy) || (y0 > (float)(vy + (int32_t)cv_h) && y1 > (float)(vy + (int32_t)cv_h))) return;
    x0 = fm_clampf(x0, -300, 540); x1 = fm_clampf(x1, -300, 540); y0 = fm_clampf(y0, -300, 540); y1 = fm_clampf(y1, -300, 540);
    if (trec_) { int16_t *q = tput(tthick_ ? TO_THICK : TO_LINE, 5); if (q) { q[0] = (int16_t)c; q[1] = (int16_t)x0; q[2] = (int16_t)y0; q[3] = (int16_t)x1; q[4] = (int16_t)y1; } return; }
    if (tclip_) { al_clip((int32_t)x0, (int32_t)y0 - vy, (int32_t)x1, (int32_t)y1 - vy, c); return; }
    cv_line((int32_t)x0, (int32_t)y0 - vy, (int32_t)x1, (int32_t)y1 - vy, c);
}
static uint32_t snd_seed(uint32_t t, uint32_t snd) { return snd < 16u ? t * 16u + snd : 128u + t * 8u + snd - 16u; }      /* the first sixteen keep the genome they had */
static float gene(uint32_t n) { return eh(a_seed * 31u + n * 7u + 3u); }      /* 0..1, always the same for a sound */
static void alive_step(uint32_t t, uint32_t snd, float dt)      /* once a picture: listen */
{
    uint32_t i, z = 0, best = 0;
    float e = 0.0f;
    int32_t was = 0;
    if (a_t != t) { a_t = t; for (i = 0; i < sizeof ah_; i++) ((int8_t *)ah_)[i] = 0; a_e = a_k = 0.0f; for (i = 0; i < 6u; i++) a_age[i] = 9.0f; a_hit = hits[t]; }
    a_seed = snd_seed(t, snd);
    tw_t = (uint8_t)t;
    for (i = 0; i < 96u; i++) { int32_t v = tw_[(tw_w + i) & 255u]; if (was < 0 && v >= 0 && !best) { z = i; best = 1; } was = v; }      /* from where it rises through nothing: it stands still */
    ah_n++;
    for (i = 0; i < AW; i++) { int32_t v = tw_[(tw_w + z + i * 2u) & 255u]; ah_[ah_n % AH][i] = (int8_t)v; e = fm_maxf(e, fm_fabsf((float)v) * (1.0f / 127.0f)); }
    a_e += (e - a_e) * (e > a_e ? 0.7f : 0.18f);
    a_k *= fm_expf(-dt * 7.0f);
    for (i = 0; i < 6u; i++) a_age[i] += dt;
    if (hits[t] != a_hit) { a_hit = hits[t]; a_k = 1.0f; for (i = 5; i; i--) a_age[i] = a_age[i - 1u]; a_age[0] = 0.0f; }
    a_ph += dt * (0.05f + 0.35f * a_e);
}
/* a closed line round (cx, cy): r of the angle from f, n points */
#define ROUND_(N, CX, CY, SX, SY, R, C) { float px_ = 0, py_ = 0; uint32_t q_; for (q_ = 0; q_ <= (N); q_++) { float a = (float)(q_ % (N)) / (float)(N), r = (R), x_ = (CX) + (SX) * r * fm_sin_turns(a), y_ = (CY) + (SY) * r * fm_sin_turns(a + 0.25f); if (q_) al(px_, py_, x_, y_, C); px_ = x_; py_ = y_; } }
static void alive(uint32_t t, float cy, float tone, float len, float dirt, float tune, int asleep)      /* the knobs -1..1 */
{
    uint32_t i, j, n;
    uint16_t hi = asleep ? T_LOW : T_FG, mi = asleep ? T_DIM : T_MID, lo = asleep ? T_DIM : T_LOW, ac = asleep ? T_LOW : T_ACC;
    float cx = 120.0f, rough = 0.10f + 0.5f * over(dirt), L = 1.0f + 0.35f * len;
    switch (t) {
    case T_KICK:                                      /* every blow goes out as a ring through the whole of it; between them the ground stands in folds */
        n = 2u + (uint32_t)(gene(1) * 6.0f) + (uint32_t)(3.0f * over(tune));
        for (j = 0; j < 13u; j++) {
            float u = ((float)j + a_ph * 2.0f - fm_floorf(a_ph * 2.0f)) / 13.0f, R = 18.0f + 170.0f * u * fm_sqrtf(u), w = 0.05f + 0.16f * gene(2) + 0.12f * over(tone), sh = 0.0f;
            uint32_t b;
            for (b = 0; b < 4u; b++) { float d = R - 420.0f * a_age[b] / L; sh += (1.0f - fm_minf(1.0f, a_age[b] * 1.6f)) * 26.0f / (1.0f + 0.006f * d * d); }
            ROUND_(56u, cx, cy, 1.15f, 0.92f, R + sh + R * w * fm_sin_turns((float)n * a + 0.11f * (float)j * (gene(3) - 0.5f) * 4.0f) + rough * 40.0f * awave(j / 2u, q_), sh > 13.0f ? ac : u > 0.72f ? lo : u > 0.4f ? mi : hi)
        }
        { pt_t p[24]; float R = 9.0f + 22.0f * a_k * L + 8.0f * a_e; for (i = 0; i < 24u; i++) { float a = (float)i / 24.0f, r = R * (1.0f + (0.12f + 0.3f * gene(2)) * fm_sin_turns((float)n * a) + rough * awave(0, i * 2u)); p[i].x = cx + 1.1f * r * fm_sin_turns(a); p[i].y = cy + r * fm_sin_turns(a + 0.25f); } poly(p, 24, hi); }
        break;
    case T_BASS: {                                    /* ridge behind ridge, each the wave a moment earlier; what is in front hides what is behind */
        int16_t top[121];
        uint32_t rows = 17u;
        for (i = 0; i < 121u; i++) top[i] = 999;
        for (j = 0; j < rows; j++) {
            float y0 = cy + 62.0f - 6.4f * (float)j, amp = (10.0f + 30.0f * gene(1) + 16.0f * over(tone)) * (1.0f - 0.03f * (float)j) * L, m = 0.36f + 0.28f * gene(2), px = 0, py = 0;
            int seen = 0;
            for (i = 0; i < 121u; i++) {
                float u = (float)i / 120.0f, q = (u - m) * (3.2f + 3.0f * gene(3)), w = 1.0f / (1.0f + q * q * q * q), f = u * (float)(AW - 1u) * (0.5f + 0.5f * gene(4)), x = 2.0f * (float)i, y;
                uint32_t k = (uint32_t)f;
                f -= (float)k;
                y = y0 - w * amp * fm_fabsf(awave(j, k) + (awave(j, k + 1u) - awave(j, k)) * f) * 1.6f - w * 3.0f * fm_sin_turns(u * (5.0f + 9.0f * gene(5)) + 0.2f * (float)j + a_ph) - rough * 9.0f * (eh(i * 3u + j * 11u + (uint32_t)(vz.t * 12.0f)) - 0.5f);
                if ((int16_t)y < top[i]) { if (seen) al(px, py, x, y, j < 1u && a_k > 0.4f ? ac : j < 8u ? hi : j < 13u ? mi : lo); seen = 1; top[i] = (int16_t)y; } else seen = 0;
                px = x; py = y;
            }
        }
        break; }
    case T_HAT:                                       /* needles round a hole; the wave runs through them */
        n = 64u + 8u * (uint32_t)(5.0f * gene(1));
        for (i = 0; i < n; i++) {
            float a = (float)i / (float)n + a_ph * 0.3f, w = fm_fabsf(awave(0, i)), g = 0.5f + 0.5f * fm_sin_turns((float)(2u + (uint32_t)(6.0f * gene(2))) * (float)i / (float)n), r0 = 12.0f + 14.0f * gene(3) + 6.0f * a_k, l = (10.0f + 46.0f * g * (0.4f + gene(4)) + 80.0f * w + 30.0f * a_k * eh(i)) * L * (i & 1u ? 0.55f : 1.0f), b = 0.10f * (gene(5) - 0.5f) + 0.06f * tune + rough * 0.08f * (eh(i + 40u) - 0.5f), r1 = r0 + 0.55f * l, r2 = r0 + l;
            float x1 = cx + 1.25f * r1 * fm_sin_turns(a + b * 0.4f), y1 = cy + r1 * fm_sin_turns(a + b * 0.4f + 0.25f);
            al(cx + 1.25f * r0 * fm_sin_turns(a), cy + r0 * fm_sin_turns(a + 0.25f), x1, y1, hi);
            al(x1, y1, cx + 1.25f * r2 * fm_sin_turns(a + b), cy + r2 * fm_sin_turns(a + b + 0.25f), w > 0.35f || (a_k > 0.5f && i % 5u == 0u) ? ac : mi);
        }
        break;
    case T_CLAP:                                      /* it cracks: from another point at every blow, and closes again */
        n = 7u + (uint32_t)(6.0f * gene(1));
        for (j = 0; j < 3u; j++) {
            uint32_t s0 = (a_hit - j) * 13u + a_seed;
            float ox = 60.0f + 120.0f * eh(s0), oy = cy - 30.0f + 60.0f * eh(s0 + 1u), grow = fm_minf(1.0f, a_age[j] * 14.0f), fade = fm_maxf(0.0f, 1.0f - a_age[j] * (0.9f - 0.3f * len));
            if (fade <= 0.0f || a_age[j] > 8.0f) continue;
            for (i = 0; i < n; i++) {
                float a = ((float)i + 0.7f * eh(s0 + i)) / (float)n, x = ox, y = oy;
                uint32_t q;
                for (q = 0; q < 9u && (float)q < 9.0f * grow * (0.35f + 0.65f * fade); q++) {
                    float l = (8.0f + 16.0f * eh(s0 + i * 9u + q)) * (1.0f + 0.3f * tone), X, Y;
                    a += (0.10f + 0.25f * rough + 0.12f * gene(2)) * (eh(s0 + i * 17u + q * 5u) - 0.5f);
                    X = x + l * fm_sin_turns(a); Y = y + l * fm_sin_turns(a + 0.25f);
                    al(x, y, X, Y, j ? lo : q < 3u && a_k > 0.45f ? ac : fade > 0.45f ? hi : mi);
                    if (!j && q < 2u) al(x + 1, y, X + 1, Y, hi);
                    if (eh(s0 + i * 5u + q * 3u) > 0.55f) { float b = a + (eh(s0 + q + i) > 0.5f ? 0.13f : -0.13f); al(X, Y, X + 0.8f * l * fm_sin_turns(b), Y + 0.8f * l * fm_sin_turns(b + 0.25f), j ? T_DIM : mi); }      /* and a side crack */
                    x = X; y = Y;
                }
            }
        }
        break;
    case T_PERC: {                                    /* cells: contours round so many hearts; a blow drives them apart until they part */
        float ph;
        n = 2u + (uint32_t)(4.99f * gene(1));
        ph = a_ph * (gene(2) - 0.5f) * 2.0f;
        for (j = 0; j < 11u; j++) {
            float A = 30.0f + 22.0f * a_k * L + 10.0f * tone, b = A * (0.62f + 0.115f * (float)j + 0.04f * fm_sin_turns(a_ph)), px = 0, py = 0, nn = (float)n, an = fm_expf(nn * (FM_LN2 * fm_log2f(b / A)));
            int on = 0;
            for (i = 0; i <= 96u; i++) {
                float a = (float)i / 96.0f, c = fm_sin_turns(nn * a + 0.25f), s = fm_sin_turns(nn * a), d = an * an - s * s, r, x, y;
                if (d < 0.0f || (r = c + fm_sqrtf(d)) <= 0.0f) { on = 0; continue; }
                r = A * fm_expf((FM_LN2 * fm_log2f(r)) / nn) * (1.0f + rough * 0.6f * awave(j, i));
                x = cx + 1.2f * r * fm_sin_turns(a + ph); y = cy + r * fm_sin_turns(a + ph + 0.25f);
                if (on) al(px, py, x, y, j < 3u && a_k > 0.25f ? ac : j < 6u ? hi : j < 9u ? mi : lo);
                on = 1; px = x; py = y;
            }
        }
        break; }
    case T_ACID:                                      /* the wave against itself a moment later, and its mirror: what looks back is only the sound */
        for (j = 9u; j-- > 0u;) {
            float z = (1.0f - 0.05f * (float)j) * (62.0f + 26.0f * a_k) * L, px = 0, py = 0;
            uint32_t d = 3u + (uint32_t)(11.0f * gene(1)) + (uint32_t)(4.0f * over(tune));
            for (i = 0; i <= AW - d - 1u; i++) {
                float u = awave(j, i), w = awave(j, i + d), x = 8.0f + (0.55f + 0.45f * gene(2)) * z * (0.55f + u) + 3.0f * (float)j * gene(3), y = cy - z * (0.75f * w + 0.35f * (gene(4) - 0.5f) * u) + (float)j * (2.0f + 3.0f * tone) - 6.0f;
                if (i) { uint16_t c = !j ? (a_k > 0.3f ? ac : hi) : j < 4u ? hi : j < 7u ? mi : lo; al(cx + px, py, cx + x, y, c); al(cx - px, py, cx - x, y, c); }
                px = x; py = y;
            }
        }
        break;
    case T_STAB: {                                    /* two ripples: where they meet, a third thing appears that nobody drew */
        float o = 16.0f + 30.0f * gene(1) + 22.0f * a_k, s = 0.7f + 0.5f * gene(2);
        for (j = 0; j < 19u; j++) {
            float R = 5.0f + (6.0f + 1.6f * tone) * (float)j;
            ROUND_(40u, cx - o, cy + 9.0f * fm_sin_turns(a_ph), 1.0f, s * L, R + (3.0f + 26.0f * a_e) * awave(j / 2u, q_ + j) + rough * 6.0f * fm_sin_turns(7.0f * a + a_ph * 3.0f), j == (uint32_t)(a_age[0] * 40.0f) ? ac : j < 13u ? hi : mi)
            ROUND_(40u, cx + o, cy - 9.0f * fm_sin_turns(a_ph), 1.0f, s * L, R + (3.0f + 26.0f * a_e) * awave(j / 2u, q_ + j), j == (uint32_t)(a_age[0] * 40.0f) ? ac : j < 13u ? mi : lo)
        }
        break; }
    default:                                          /* strata: skin in skin, each turned a little against the last, breathing as slowly as it sounds */
        n = 3u + (uint32_t)(5.99f * gene(1));
        for (j = 0; j < 17u; j++) {
            float R = (6.0f + 6.6f * (float)j) * (1.0f + 0.10f * fm_sin_turns(vz.t * 0.07f + 0.05f * (float)j)), tw = (0.02f + 0.06f * gene(2)) * (float)j * fm_sin_turns(vz.t * 0.03f + gene(3)), f = (0.10f + 0.28f * gene(4) + 0.15f * over(tone));
            ROUND_(60u, cx, cy, 1.25f * L, 0.85f, R * (1.0f + f * fm_sin_turns((float)n * (a + tw)) + 0.5f * f * fm_sin_turns((float)(n * 2u + 1u) * (a - tw) + a_ph)) + (2.0f + 30.0f * a_e * rough + 10.0f * a_e) * awave(j, q_), j == (uint32_t)(a_ph * 9.0f) % 17u ? ac : j < 9u ? hi : j < 13u ? mi : lo)
        }
        break;
    }
}
