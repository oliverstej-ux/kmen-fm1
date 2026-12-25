/* SPDX-License-Identifier: MPL-2.0 */
/* Who and what lives in the sounds, on the sound's page: dancers under horned skulls, singing skulls, vermin in the web, masks, fungi, the
 * substances, beasts of bone, stars, and the things of the rite: drums, dolls with pins, altars, candles, hands that see, veves, serpents,
 * smoke, hearts, coffins, thrown bones. Every sound has its own (CAST), and its name says which. All of one hand: white, scratched, not well. */
/* What the knobs have been turned to, -1 to 1 (0: as the sound was made), and an effect that is on, 0 to 1. Everybody here answers to
 * them in a way of its own, and always the same knob: TONE opens and lights, LENGTH draws out, DIRT hurts */
static float kT, kL, kD, kF;
static float grown;                      /* how far the green universe has come out: nothing while a sound only plays; an effect, TONE, a held key, a build bring it, slowly */
static uint16_t IN_CV(uint16_t c) { return (uint16_t)(c >> 8 | c << 8); }      /* a colour as it lies in the canvas: its bytes changed over */
static float over(float v) { return v > 0.0f ? v : 0.0f; }
static float hg_x, hg_y, hg_s, hg_t;     /* the head: where, how large, how it leans. Drawn as on an upright one; the bare skull is 13 wide each way, from -17 to 15 */
static float gx_(float x, float y) { return hg_x + x * hg_s - y * hg_s * hg_t; }
static float gy_(float x, float y) { return hg_y + y * hg_s + x * hg_s * hg_t; }
static void hb(float ax, float ay, float bx, float by, float w, uint16_t c) { bar_(gx_(ax, ay), gy_(ax, ay), gx_(bx, by), gy_(bx, by), fm_maxf(1.0f, w * hg_s), c); }
static void hb2(float ax, float ay, float bx, float by, float w, uint16_t c) { hb(ax, ay, bx, by, w, c); hb(-ax, ay, -bx, by, w, c); }
static void hd(float x, float y, float r, uint16_t c) { disc(gx_(x, y), gy_(x, y), r * hg_s, c); }
static void hd2(float x, float y, float r, uint16_t c) { hd(x, y, r, c); hd(-x, y, r, c); }
static void ht(float ax, float ay, float bx, float by, float cx, float cy, uint16_t c) { pt_t q[3] = {{gx_(ax, ay), gy_(ax, ay)}, {gx_(bx, by), gy_(bx, by)}, {gx_(cx, cy), gy_(cx, cy)}}; poly(q, 3, c); }
static void ht2(float ax, float ay, float bx, float by, float cx, float cy, uint16_t c) { ht(ax, ay, bx, by, cx, cy, c); ht(-ax, ay, -bx, by, -cx, cy, c); }
static void ho(float x, float y, float rx, float ry, uint32_t n, float w, uint16_t c)      /* an outline of n sides */
{
    uint32_t i;
    for (i = 0; i < n; i++) { float a = (float)i / (float)n, b = (float)(i + 1u) / (float)n; hb(x + rx * fm_sin_turns(a), y + ry * fm_sin_turns(a + 0.25f), x + rx * fm_sin_turns(b), y + ry * fm_sin_turns(b + 0.25f), w, c); }
}
static void hs_(const int8_t *v, uint32_t n)      /* a head in place of his own: cut out of the night first */
{
    mpoly(v, n, hg_x, hg_y, hg_s * 1.18f, hg_t, T_BG);
    mpoly(v, n, hg_x, hg_y, hg_s, hg_t, T_FG);
}
static void sockets(float x, float y, float r, float k)      /* two holes and what burns in them */
{
    ht2(x - r, y - r * 0.2f, x + r * 1.1f, y - r, x + r * 0.6f, y + r, T_BG);
    ht2(x - r, y - r * 0.2f, x + r * 0.6f, y + r, x - r * 0.3f, y + r * 0.9f, T_BG);
    if (k > 0.25f) hd2(x, y, 1.2f + 1.6f * k, T_ACC);
}
static void oculus(float x, float y, float r, uint32_t how, float k)      /* a wide eye: rings, a slit, a spiral, a star; it follows the playhead */
{
    uint32_t i;
    hd(x, y, r + 2.0f, T_BG); hd(x, y, r, T_FG); hd(x, y, r * 0.74f, T_BG);
    if (playing) { x += r * 0.16f * fm_sin_turns((float)step_no / 16.0f); y += r * 0.07f * fm_sin_turns((float)step_no / 16.0f + 0.25f); }
    r *= 0.92f;
    if (how == 0u) { hd(x, y, r * 0.5f, T_FG); hd(x, y, r * 0.3f, k > 0.3f ? T_ACC : T_BG); }
    else if (how == 1u) { float w = r * (0.16f + 0.3f * k); ht(x - w, y, x + w, y, x, y - r * 0.8f, T_ACC); ht(x - w, y, x + w, y, x, y + r * 0.8f, T_ACC); }
    else if (how == 2u) { float px = x, py = y; for (i = 1; i <= 12u; i++) { float a = (float)i / 6.0f + da.b * 0.25f, q = r * 0.06f * (float)i, X = x + q * fm_sin_turns(a), Y = y + q * fm_sin_turns(a + 0.25f); hb(px, py, X, Y, r * 0.13f, k > 0.3f ? T_ACC : T_FG); px = X; py = Y; } }
    else for (i = 0; i < 6u; i++) { float a = (float)i / 6.0f + da.b * 0.03f; hb(x, y, x + r * 0.7f * fm_sin_turns(a), y + r * 0.7f * fm_sin_turns(a + 0.25f), r * 0.15f, k > 0.3f ? T_ACC : T_FG); }
}
static void horn(float x, float y, float a, float len, float curl, float w, uint32_t twigs)      /* both sides; a: where it sets out (0 up, 0.25 out), curl: turns on its way */
{
    float px = x, py = y;
    uint32_t i;
    for (i = 0; i < 6u; i++) {
        float X = px + len / 6.0f * fm_sin_turns(a), Y = py - len / 6.0f * fm_sin_turns(a + 0.25f);
        hb2(px, py, X, Y, w * (1.0f - 0.13f * (float)i), T_FG);
        if (i && i <= twigs) hb2(X, Y, X + len * 0.2f * fm_sin_turns(a - 0.16f), Y - len * 0.2f * fm_sin_turns(a + 0.09f), w * 0.5f, T_FG);
        a += curl / 6.0f; px = X; py = Y;
    }
}

static const int8_t S_BULL[] = {0, -18, 13, -15, 12, 0, 8, 15, 7, 22, 0, 24}, S_GOAT[] = {0, -16, 10, -12, 9, 2, 4, 22, 0, 25}, S_CROW[] = {0, -16, 12, -12, 12, 1, 5, 10, 0, 37},
    S_HOOD[] = {0, -34, 10, -25, 20, 0, 27, 26, 13, 21, 0, 30}, S_LONG[] = {0, -34, 12, -29, 16, -4, 10, 22, 0, 28}, S_SHIELD[] = {0, -26, 21, -21, 18, 6, 8, 20, 0, 27},
    S_DIAM[] = {0, -36, 20, -5, 16, 7, 9, 17, 0, 31}, S_ROUND[] = {0, -21, 14, -17, 20, -3, 15, 13, 0, 19}, S_WIDE[] = {0, -13, 14, -17, 26, -8, 17, 8, 0, 14};

/* ---- KICK: horned skulls. Four skulls; with every round of them the horns grow, branch, and at last burn */
static void kin_beast(uint32_t i, float k)
{
    uint32_t gen = i >> 2, j;
    float l = (30.0f + 9.0f * (float)gen + 5.0f * k) * (1.0f + 0.5f * kD);
    switch (i & 3u) {
    case 0: horn(9, -12, 0.20f - 0.03f * (float)gen, l * 0.9f, -0.18f - 0.05f * (float)gen, 6, gen); break;                         /* a man's skull, horns straight up */
    case 1: horn(10, -11, 0.28f, l, -0.32f - 0.06f * (float)gen, 7, 0); if (gen > 1u) horn(8, -14, 0.10f, l * 0.6f, 0.12f, 4, 0); hs_(S_BULL, 6); break;      /* a bull */
    case 2: horn(6, -13, 0.06f, l * 1.25f, 0.42f + 0.22f * (float)gen, 6, 0); hs_(S_GOAT, 5); break;                                  /* a goat: they coil */
    default: horn(6, -13, 0.10f, l * 1.15f, 0.03f, 4.6f, 2u + gen); hs_(S_CROW, 5); break;                                             /* a crow under antlers */
    }
    if (i & 3u) { sockets((i & 3u) == 3u ? 6.5f : 6.0f, -4, 5, k); if ((i & 3u) == 1u) hd2(3, 17, 1.6f, T_BG); }
    if (gen >= 1u) { ht(-2, -14, 2, -14, 0, -7, T_BG); }
    if (gen >= 2u) oculus(0, -12, 4.4f, 0, k);
    if (gen >= 3u) for (j = 0; j < 5u; j++) { float x = ((float)j - 2.0f) * 7.0f; ht(x - 4, -17, x + 4, -17, x + 5 * fm_sin_turns(vz.bt + 0.3f * (float)j), -30 - 10 * k - 5 * fm_sin_turns(vz.bt * 1.4f + 0.21f * (float)j), j & 1u ? T_FG : T_ACC); }
}
/* ---- THE SINGERS: a skull and its throat. The jaw drops as far as the voice is open, the rings of the throat part for a low note and close
 * for a high one, and the one green thing is the voice itself, a string across the mouth. TONE opens the mouth, DIRT cracks the bone */
static void kin_singer(uint32_t i, float k, uint32_t row)
{
    static const int8_t MAN[] = {0, -41, 12, -39, 21, -30, 24, -17, 21, -7, 16, -3, 14, 5, 0, 7}, BUL[] = {0, -38, 17, -36, 21, -26, 17, -14, 13, -2, 12, 6, 0, 8}, GOA[] = {0, -39, 12, -36, 17, -26, 14, -12, 9, 2, 8, 9, 0, 11}, BRD[] = {0, -36, 15, -33, 21, -20, 17, -8, 8, 0, 4, 12, 0, 20};
    static const int8_t *const H[4] = {MAN, BUL, GOA, BRD};
    static const uint8_t N[4] = {8, 7, 7, 7};
    const voice_t *v = &vc[row % 5u];
    float amp = fm_clampf(fm_maxf(v->amp * v->atk, k), 0.0f, 1.0f), low = fm_clampf((62.0f - v->note) / 36.0f, 0.0f, 1.0f), op = 2.0f + 13.0f * amp * (0.7f + 0.3f * fm_sin_turns(v->lfo)) + 5.0f * over(kT), jy = 8.0f + op, px, py;
    uint32_t h = i & 3u, j;
    if (i == 1u || i == 5u) horn(17, -28, 0.27f, 40, -0.36f, 7, 0);
    if (i == 2u) horn(8, -36, 0.05f, 46, 0.62f, 6, 0);
    if (i == 3u || i == 4u) horn(9, -36, 0.10f, 34, 0.03f, 4, 3);
    if (i == 6u) for (j = 0; j < 7u; j++) { float a = 0.32f + 0.06f * (float)j; hb(24 * fm_sin_turns(a), -20 + 24 * fm_sin_turns(a + 0.25f), 42 * fm_sin_turns(a), -20 + 42 * fm_sin_turns(a + 0.25f), 3.4f, T_FG); }
    for (j = 0; j < 5u; j++) {                        /* the throat */
        float y = jy + 7 + (4.2f + 2.6f * low) * (float)j, w = 7.0f + 4.5f * low + (j & 1u ? 0.0f : 1.4f) + 1.5f * amp * fm_sin_turns(vz.t * 7.0f + 0.3f * (float)j);
        if (y < 47) { hb(-w, y, w, y, 2.6f, T_FG); hb2(w, y, w - 2, y + 3, 1.8f, T_FG); }
    }
    hs_(H[h], N[h]);
    hb2(14, -4, 15, jy - 4, 4, T_FG); hb2(15, jy - 4, 9, jy + 2, 4.4f, T_FG); hb(-9, jy + 2, 9, jy + 2, 5, T_FG);      /* the jaw */
    ht2(4, -16, 15, -22, 14, -12, T_BG); ht2(4, -16, 14, -12, 7, -10, T_BG);
    ht2(0, -9, 3, -3, 0, -2, T_BG);
    for (j = 0; j < 5u; j++) { float x = ((float)j - 2) * 4.2f; if (h != 3u) hb(x, 2, x, 7, 1, T_BG); hb(x, jy, x, jy + 3, 1, T_BG); }
    hb(-2, -40, 1, -33, 1, T_BG); hb(1, -33, -2, -28, 1, T_BG);
    for (j = 0; j < (uint32_t)(6.0f * over(kD)); j++) { float x = (eh(j + 4u) - 0.5f) * 32, y = -37 + 22 * eh(j * 3u + 2u); hb(x, y, x + 3, y + 5, 1, T_BG); hb(x + 3, y + 5, x - 1, y + 9, 1, T_BG); }
    px = -11; py = 8 + op * 0.45f;                    /* the voice */
    for (j = 1; j <= 12u; j++) { float u = (float)j / 12.0f, X = -11 + 22 * u, Y = 8 + op * 0.45f + op * 0.30f * amp * fm_sin_turns(u * (1.0f + 3.0f * (1.0f - low)) + vz.t * 3.0f) * fm_sin_turns(0.5f * u); hb(px, py, X, Y, 1.6f, T_ACC); px = X; py = Y; }
}
/* ---- HAT: what crawls in the web; the web shivers when it is touched */
static void web(uint32_t i, float x, float y, float r, float k)
{
    uint32_t n = 6u + (i & 3u) * 2u, rings = (uint32_t)(3.5f + (float)(i >> 2) + 2.0f * kT), j, q;
    float sh = 5.0f * k * fm_sin_turns(vz.t * 9.0f);
    for (j = 0; j < n; j++) {
        float a = (float)j / (float)n + 0.03f, b = (float)(j + 1u) / (float)n + 0.03f, sa = fm_sin_turns(a), ca = fm_sin_turns(a + 0.25f), sb = fm_sin_turns(b), cb = fm_sin_turns(b + 0.25f);
        cv_line((int32_t)x, (int32_t)y - vy, (int32_t)(x + r * 1.35f * sa), (int32_t)(y + r * ca) - vy, T_LOW);
        for (q = 1; q <= rings; q++) {                /* each thread sags to the middle */
            float u = r * (float)q / (float)rings + (q & 1u ? sh : -sh), m = u * 0.84f, mx = x + m * 1.35f * (sa + sb) * 0.5f, my = y + m * (ca + cb) * 0.5f;
            uint16_t c = k > 0.5f && q == 1u + (uint32_t)((1.0f - k) * 2.0f * (float)rings) ? T_ACC : T_LOW;
            cv_line((int32_t)(x + u * 1.35f * sa), (int32_t)(y + u * ca) - vy, (int32_t)mx, (int32_t)my - vy, c);
            cv_line((int32_t)mx, (int32_t)my - vy, (int32_t)(x + u * 1.35f * sb), (int32_t)(y + u * cb) - vy, c);
        }
    }
}
static void leg(float x, float y, float a, float l, float k, uint16_t c)      /* up from the body, then down: both sides */
{
    l *= 1.0f + 0.35f * kL;
    float jx = x + l * 0.62f * fm_sin_turns(a), jy = y - l * 0.62f * fm_sin_turns(a + 0.25f) - 4 * k;
    hb2(x, y, jx, jy, 2.6f, c); hd2(jx, jy, 1.9f, c);
    hb2(jx, jy, jx + l * 0.34f, jy + l * 0.72f, 1.9f, c);
}
static void kin_crawler(uint32_t i, float k)          /* a spider, a moth, a scorpion, a beetle; each round of them has more eyes, and more on its back */
{
    uint32_t gen = i >> 2, j;
    float w = 1.0f + 0.06f * k, f;
    switch (i & 3u) {
    case 0:
        for (j = 0; j < 4u; j++) leg(6, 2, 0.10f + 0.085f * (float)j + 0.012f * fm_sin_turns(da.b * 0.5f + 0.27f * (float)j), 46.0f + 3.0f * (float)gen, k, T_FG);
        ho(0, 18, 1, 1, 6, 1, T_FG); hd(0, 20, (15 + (float)gen) * w, T_FG); hd(0, 0, 10, T_FG);
        if (gen == 0u) { ht(-5, 14, 5, 14, 0, 22, T_BG); ht(-5, 30, 5, 30, 0, 22, T_BG); }      /* an hourglass */
        else if (gen == 1u) { hd2(5, 18, 4, T_BG); hb2(1.6f, 24, 1.6f, 31, 1.6f, T_BG); }      /* a skull */
        else if (gen == 2u) oculus(0, 20, 11, 2, k); else { hd(0, 20, 12, T_BG); star(gx_(0, 20), gy_(0, 20), 10 * hg_s, 4 * hg_s, 5, vz.t * 0.05f, T_FG); }
        break;
    case 1:
        f = 6 * fm_sin_turns(vz.t * (2.0f + 3.0f * k)) - 8 * k;      /* wings that beat */
        ht2(4, -8, 50, -34 + f, 40, 6, T_FG); ht2(4, 2, 40, 8, 24, 36 - f * 0.5f, T_MID); ht2(12, -8, 40, -24 + f, 34, -2, T_BG);
        hd2(28, -8 + f * 0.4f, 6 + 2 * k, T_FG); hd2(28, -8 + f * 0.4f, 3, k > 0.3f ? T_ACC : T_BG);
        for (j = 0; j <= gen; j++) hd2(22 - 3.0f * (float)j, 12 + 6.0f * (float)j, 2, T_BG);
        for (j = 0; j < 6u; j++) hd(0, -4 + 7.0f * (float)j, 7 - (float)j * 0.8f, j & 1u ? T_MID : T_FG);
        hb2(3, -14, 14, -32 - 3 * k, 1.8f, T_FG); if (gen > 1u) hb2(9, -23, 18, -23, 1.4f, T_FG); hd(0, -10, 7, T_FG);
        break;
    case 2:
        for (j = 0; j < 3u; j++) leg(6, 10 + 5.0f * (float)j, 0.17f + 0.07f * (float)j + 0.01f * fm_sin_turns(da.b * 0.5f + 0.3f * (float)j), 30, k, T_FG);
        { float px = 0, py = 26; for (j = 0; j < 9u + gen; j++) { float a = 0.5f - 0.105f * (float)j + 0.01f * fm_sin_turns(da.b * 0.25f), X = px + 9 * fm_sin_turns(a + 0.02f), Y = py - 9 * fm_sin_turns(a + 0.27f); if (j > 7u) { X = px - 6; Y = py + 5 + 3 * k; } hb(px, py, X, Y, 5, T_FG); hd(X, Y, 3.6f, j & 1u ? T_FG : T_MID); px = X; py = Y; } ht(px - 3, py, px + 3, py, px - 4, py + 12 + 6 * k, T_ACC); }      /* the sting */
        hb2(8, 0, 28, -10, 4, T_FG); hb2(28, -10, 32, -26, 4, T_FG); ht2(28, -24, 37, -26, 26, -42 + 5 * k, T_FG); ht2(34, -24, 41, -24, 42, -38 + 5 * k, T_FG);
        for (j = 0; j < 5u; j++) hb(-10 + (float)j, 4 + 5.0f * (float)j, 10 - (float)j, 4 + 5.0f * (float)j, 4, j & 1u ? T_MID : T_FG);
        hd(0, -2, 10, T_FG);
        break;
    default:
        for (j = 0; j < 3u; j++) leg(10, 4 + 6.0f * (float)j, 0.18f + 0.10f * (float)j + 0.012f * fm_sin_turns(da.b * 0.5f + 0.3f * (float)j), 34, k, T_FG);
        ho(0, 14, 10, 12, 10, 16, T_FG); hd(0, 14, 18, T_FG); hb(0, -4, 0, 33, 1.6f + 6 * k, T_BG);      /* its shell opens */
        for (j = 0; j < 2u + gen; j++) hb2(4, 4 + 6.0f * (float)j, 14 - (float)j, 1 + 6.0f * (float)j, 1.6f, k > 0.4f ? T_ACC : T_BG);
        hd(0, -8, 9, T_FG); hb2(3, -14, 8, -30, 3, T_FG); hb2(8, -30, 2 + 3 * k, -38, 2.4f, T_FG);
        break;
    }
    for (j = 0; j < 2u + gen + (uint32_t)(4.0f * over(kD)); j++) hd2(2.6f + 2.0f * (float)(j & 1u), -4 - 2.6f * (float)j - ((i & 3u) == 0u ? -4.0f : 4.0f), 1.3f, k > 0.25f ? T_ACC : T_BG);
}
/* ---- CLAP: masks of the tribe, carved. Four cuts, four paintings; plumes and hair of grass in the later ones. A blow opens the mouth */
static void rim(const int8_t *v, uint32_t n, float z, float w, uint16_t c)      /* the edge of a head again, a little inside it */
{
    uint32_t i;
    for (i = 0; i + 1u < n; i++) hb2((float)v[2 * i] * z, (float)v[2 * i + 1] * z, (float)v[2 * i + 2] * z, (float)v[2 * i + 3] * z, w, c);
}
static void kin_mask(uint32_t i, float k)
{
    static const int8_t M_LONG[] = {0, -38, 8, -36, 14, -27, 16, -12, 14, 4, 10, 18, 5, 27, 0, 30}, M_OWL[] = {0, -20, 7, -23, 17, -31, 21, -14, 20, 0, 14, 14, 6, 23, 0, 27},
        M_SPEAR[] = {0, -42, 5, -32, 13, -18, 19, -4, 15, 6, 11, 16, 5, 29, 0, 38}, M_MOON[] = {0, -25, 10, -24, 19, -16, 24, -3, 21, 10, 13, 19, 6, 22, 0, 23};
    static const int8_t *const H[4] = {M_LONG, M_OWL, M_SPEAR, M_MOON};
    uint32_t h = i & 3u, gen = i >> 2, j;
    uint16_t c = k > 0.35f ? T_ACC : T_BG;
    float ey = h == 0u ? -13.0f : h == 2u ? -6.0f : -7.0f, mo = 3.0f + 6.0f * k + 5.0f * over(kT), my = h == 3u ? 12.0f : 15.0f;
    if (gen & 1u) for (j = 0; j < 9u; j++) {          /* plumes */
        float a = 0.30f + 0.05f * (float)j, r = 45 + (j & 1u ? 0 : 6) + 7 * k + 2 * fm_sin_turns(da.b * 0.5f + 0.14f * (float)j), sn = fm_sin_turns(a), co = fm_sin_turns(a + 0.25f);
        hb(18 * sn, -10 + 18 * co, r * sn, -10 + r * co, 3.6f, j & 1u ? T_MID : T_FG); hb(24 * sn, -10 + 24 * co, (r - 4) * sn, -10 + (r - 4) * co, 0.7f, T_BG);
    }
    for (j = 0; j < 5u + 2u * gen; j++) {             /* grass */
        float x = ((float)j - 0.5f * (float)(4u + 2u * gen)) * 4.0f, l = 12 + 4.0f * (float)gen + 4 * fm_sin_turns(da.b * 0.5f + 0.2f * (float)j);
        hb(x * 0.7f, 14, x + 2 * fm_sin_turns(da.b * 0.25f + 0.1f * (float)j), 26 + l, 1.3f, j & 1u ? T_MID : T_LOW);
    }
    if (h == 0u) { hb2(15, -10, 21, -6, 2.4f, T_FG); hd2(22, -1, 4.4f, T_FG); hd2(22, -1, 2.4f, T_BG); }      /* rings in the ears */
    if (h == 3u) { hb2(10, -21, 22, -34 - 2 * k, 3.4f, T_FG); hb2(22, -34 - 2 * k, 20, -43 - 2 * k, 2, T_FG); }      /* small horns */
    hs_(H[h], 8);
    rim(H[h], 8, 0.88f, 0.8f, T_BG);
    hb2(2, ey - 3, 7, ey - 7, 2, T_BG); hb2(7, ey - 7, 14, ey - 3, 2, T_BG);      /* the brows run down into the nose */
    hb2(2, ey - 3, 1.6f, ey + 11, 0.9f, T_BG); hb2(1.6f, ey + 11, 4, ey + 14, 1.2f, T_BG);
    ht2(3.6f, ey + 1, 13, ey - 1, 9, ey + 5 + 2 * k, T_BG); ht2(3.6f, ey + 1, 13, ey - 1, 8, ey - 2 - 2 * k, T_BG);      /* hollow eyes, and what looks out of them */
    hb2(6, ey + 1, 10.6f, ey + 0.6f, 0.9f + 2.2f * k, k > 0.25f ? T_ACC : T_FG);
    for (j = 0; j < 8u; j++) { float a = (float)j / 8.0f + 0.0625f; hd(5.4f * fm_sin_turns(a), my + (mo - 1) * fm_sin_turns(a + 0.25f), 2.2f, T_BG); }      /* the mouth */
    hb(-4, my, 4, my, mo, T_BG); if (k > 0.3f) hd(0, my + mo * 0.3f, 2.4f, T_ACC);
    if (kD > 0.1f) for (j = 0; j < (uint32_t)(1.0f + 5.0f * kD); j++) { float X = (j & 1u ? 1.0f : -1.0f) * (3 + 9 * eh(j + 3u)), Y = -20 + 34 * eh(j * 3u + 1u); hb(X - 4, Y - 5, X + 4, Y + 5, 1.6f, T_AC2); }      /* DIRT cuts it */
    switch (gen) {                                    /* what is painted on it */
    case 0: hb(0, ey - 18, 0, ey - 7, 1, c); break;
    case 1: for (j = 0; j < 3u; j++) hb2(6 + (float)j, ey + 9 + 3.4f * (float)j, 13.5f - 1.6f * (float)j, ey + 7 + 3.4f * (float)j, 1, c); break;
    case 2: for (j = 0; j < 4u; j++) { hd2(7 + 2.0f * (float)(j & 1u), ey + 9 + 3.0f * (float)j, 1.1f, c); hd((float)j * 3.6f - 5.4f, ey - 10 - (j == 1u || j == 2u ? 2 : 0), 1.1f, c); } break;
    default: for (j = 0; j < 3u; j++) hb2(0, ey - 8 - 4.6f * (float)j, 7 - 1.4f * (float)j, ey - 12 - 4.6f * (float)j, 1, c);
        { float px = 9, py = ey + 11; uint32_t q; for (q = 1; q <= 8u; q++) { float a = (float)q / 6.0f, r = 0.55f * (float)q, X = 9 + r * fm_sin_turns(a), Y = ey + 11 + r * fm_sin_turns(a + 0.25f); hb2(px, py, X, Y, 0.9f, c); px = X; py = Y; } } break;      /* spirals on the cheeks */
    }
}
static void palm(float d, float x, float y, float z)      /* a hand of bone, d: which way its thumb is */
{
    static const int8_t F[4][2] = {{-9, -30}, {-3, -37}, {4, -36}, {11, -29}};
    uint32_t j;
    hb(x, y + 24 * z, x + d * 3 * z, y + 50 * z, 5 * z, T_FG); hb(x + d * 7 * z, y + 24 * z, x + d * 11 * z, y + 50 * z, 4 * z, T_FG);
    for (j = 0; j < 4u; j++) {
        float bx = x + d * (float)F[j][0] * 0.62f * z, tx = x + d * (float)F[j][0] * z;
        hb(x + d * 3 * z, y + 18 * z, bx, y, 3.4f * z, T_FG); hd(bx, y, 2.6f * z, T_FG);
        hb(bx, y - 3 * z, (bx + tx) * 0.5f, y + (float)F[j][1] * 0.5f * z, 3.2f * z, T_FG); hd((bx + tx) * 0.5f, y + (float)F[j][1] * 0.5f * z, 2.2f * z, T_FG);
        hb((bx + tx) * 0.5f, y + (float)F[j][1] * 0.55f * z, tx, y + (float)F[j][1] * z, 2.6f * z, T_FG);
    }
    hb(x - d * 2 * z, y + 16 * z, x - d * 15 * z, y + 3 * z, 3.4f * z, T_FG); hb(x - d * 15 * z, y + 3 * z, x - d * 18 * z, y - 9 * z, 2.8f * z, T_FG);
}
/* ---- PERC: fungi that have grown through him. Eight kinds, then the same with the whole body taken */
static void mush(float x, float y, uint32_t kind, float z, float k)      /* its foot at (x, y) */
{
    static const int8_t CAP[5][20] = {
        {0, -34, 2, -29, 4, -20, 8, -10, 13, -1, 12, 3, 6, 1, 0, 2},                      /* the liberty cap: a bell with a nipple */
        {0, -13, 7, -12, 14, -8, 20, -2, 22, 3, 14, 1, 6, 0, 0, 1},                       /* cubensis */
        {0, -17, 9, -15, 17, -9, 22, -1, 22, 3, 12, 1, 5, 0, 0, 1},                       /* fly agaric */
        {0, -30, 5, -27, 9, -18, 10, -7, 8, 2, 4, 5, 2, 4, 0, 5},                         /* a morel */
        {0, -27, 6, -24, 10, -15, 12, -3, 14, 5, 10, 1, 7, 7, 3, 2, 0, 5}};              /* the ink cap: its rim runs */
    static const uint8_t CN[5] = {8, 8, 8, 8, 9};
    float h = 21.0f * z * (1.0f + 0.3f * kL), bend = (2.5f + 2.0f * k) * z * fm_sin_turns(da.b * 0.25f + x * 0.013f), px = x, py = y, tx_, ty_;
    uint16_t c = T_FG;
    int32_t i, q;
    if (kind == 5u || kind == 7u) {                   /* a bundle on long thin necks; the devil's fingers, out of their egg */
        int32_t n = kind == 5u ? 7 : 5;
        if (kind == 7u) hd(x, y - 5 * z, 8 * z, T_MID);
        for (i = 0; i < n; i++) {
            float u = (float)i - 0.5f * (float)(n - 1), a = u * (kind == 5u ? 0.035f : 0.06f), X, Y;
            px = x + u * 1.6f * z; py = y - (kind == 7u ? 6 : 0) * z;
            for (q = 1; q <= 6; q++) {
                a += (kind == 5u ? 0.008f : 0.034f + 0.02f * k) * u / 2.0f + 0.012f * fm_sin_turns(da.b * 0.25f + 0.3f * (float)i + 0.12f * (float)q);
                X = px + 7.4f * z * fm_sin_turns(a); Y = py - (7.8f - (float)(i & 1) * 1.4f) * z * fm_sin_turns(a + 0.25f);
                hb(px, py, X, Y, kind == 5u ? 1.8f * z : (5.2f - 0.7f * (float)q) * z, kind == 5u ? T_MID : q & 1 ? T_FG : T_MID);
                if (kind == 7u && q > 1) hd(X, Y, 0.9f * z, k > 0.3f ? T_ACC : T_BG);
                px = X; py = Y;
            }
            if (kind == 5u) { mpoly(CAP[1], 8, gx_(px, py), gy_(px, py), hg_s * z * 0.36f, 0.04f * u, T_FG); if (k > 0.3f) hd(px, py - 2 * z, 1.2f * z, T_ACC); }
        }
        return;
    }
    for (q = 1; q <= 5; q++) {                        /* a crooked foot, thicker below */
        float u = (float)q / 5.0f, X = x + bend * u * u + 1.6f * z * fm_sin_turns(0.5f * u + x * 0.1f), Y = y - h * u;
        hb(px, py, X, Y, (kind == 3u ? 8.0f : 5.4f - 2.0f * u) * z, T_FG);
        px = X; py = Y;
    }
    tx_ = px; ty_ = py;
    if (kind == 6u) {                                 /* a trumpet, veined, open to the sky */
        static const int8_t TR[] = {0, -8, 9, -13, 20, -20, 24, -17, 15, -6, 7, 6, 4, 18, 0, 19};
        mpoly(TR, 8, gx_(tx_, ty_), gy_(tx_, ty_), hg_s * z, 0, T_FG);
        for (i = 0; i < 4; i++) { float u = (float)i * 4.6f; hb(tx_ + (1 + u * 0.2f) * z, ty_ + 14 * z, tx_ + (3 + u * 1.15f) * z, ty_ - (3 + u * 0.85f) * z, 0.6f * z, T_BG); hb(tx_ - (1 + u * 0.2f) * z, ty_ + 14 * z, tx_ - (3 + u * 1.15f) * z, ty_ - (3 + u * 0.85f) * z, 0.6f * z, T_BG); }
        ht(tx_ - 9 * z, ty_ - 13 * z, tx_ + 9 * z, ty_ - 13 * z, tx_, ty_ - (18 + 12 * k) * z, k > 0.3f ? T_ACC : T_MID);
        return;
    }
    if (kind == 1u || kind == 2u) { ht(tx_ - 2 * z, ty_ + 5 * z, tx_ + 2 * z, ty_ + 5 * z, tx_ - 6 * z, ty_ + 11 * z, T_FG); ht(tx_ - 2 * z, ty_ + 5 * z, tx_ + 2 * z, ty_ + 5 * z, tx_ + 6 * z, ty_ + 11 * z, T_FG); ht(tx_ - 6 * z, ty_ + 11 * z, tx_ + 6 * z, ty_ + 11 * z, tx_, ty_ + 5 * z, T_FG); }      /* its skirt */
    mpoly(CAP[kind], CN[kind], gx_(tx_, ty_), gy_(tx_, ty_), hg_s * z, 0.05f * fm_sin_turns(da.b * 0.25f + x * 0.013f), c);
    if (kind < 3u) for (i = -4; i <= 4; i++) { float w = (kind ? 4.6f : 2.6f) * (float)i; hb(tx_ + (float)i * 0.9f * z, ty_ + 1.6f * z, tx_ + w * z, ty_ - (kind ? 1.8f : 2.6f) * z, 0.55f * z, T_BG); }      /* gills */
    if (kind == 2u) { static const int8_t W[7][3] = {{0, -12, 3}, {-9, -8, 2}, {9, -7, 2}, {-15, -3, 2}, {16, -3, 2}, {4, -5, 1}, {-4, -5, 1}}; for (i = 0; i < 7; i++) hd(tx_ + (float)W[i][0] * z, ty_ + (float)W[i][1] * z, (float)W[i][2] * z, i ? T_BG : k > 0.3f ? T_ACC : T_BG); }
    if (kind == 3u) for (q = 0; q < 5; q++) for (i = 0; i < 3; i++) { float w = (6.6f - (float)((q - 2) * (q - 2)) * 0.7f) * ((float)i - 1.0f + (q & 1 ? 0.45f : 0.0f)); if (w < 8.6f) hd(tx_ + w * z, ty_ + (1 - 6.2f * (float)q) * z, 1.9f * z, k > 0.4f && (q + i) % 3 == 0 ? T_ACC : T_BG); }
    if (kind == 4u) for (i = -3; i <= 3; i++) {       /* ink */
        float u = vz.bt * (0.25f + 0.05f * (float)(i & 1)) + 0.29f * (float)i, X = tx_ + 4.0f * (float)i * z;
        u -= fm_floorf(u);
        hb(X, ty_ + 2 * z, X, ty_ + (4 + 9 * u) * z, 0.9f * z, T_FG);
        hd(X, ty_ + (5 + 13 * u + 6 * k) * z, (1.6f - u) * z, i & 1 ? T_ACC : T_FG);
    }
    if (kind == 0u) for (i = -2; i <= 2; i++) hb(tx_ + (float)i * 1.2f * z, ty_ - 22 * z, tx_ + (float)i * 4.4f * z, ty_ - 3 * z, 0.45f * z, T_BG);
}
static void kin_fungus(uint32_t i, float k)            /* on the ground of the stage; the later eight have grown out of the dead */
{
    uint32_t j, n = i & 7u, old = i >> 3;
    float sq = 1.0f - 0.10f * k, s0 = hg_s;
    if (n != 5u) { hg_s = s0 * sq; mush(-39, 48 / sq, n, 0.85f + 0.15f * (float)(i & 1u), k); mush(37, 48 / sq, n, 1.15f - 0.25f * (float)(i & 1u), k); if (n != 7u && n != 5u) mush(56, 48 / sq, n, 0.55f, k); hg_s = s0; }
    if (old) {                                        /* a skull for a foot: it grew through it */
        mush(0, 26 + 3 * k, n, 1.45f * sq, k);
        hg_y += 32 * hg_s; hg_s *= 1.15f; hs_(S_BULL, 6); sockets(6, -3, 5.4f, k); ht(-2, 6, 2, 6, 0, 1, T_BG); for (j = 0; j < 3u; j++) hb((float)j * 3 - 3, 13, (float)j * 3 - 3, 19, 1, T_BG);
        hg_y -= 32 * s0; hg_s = s0;
    } else {
        mush(0, 48, n, (n == 0u || n == 3u || n == 4u ? 1.85f : 2.05f) * sq, k);
        if (n == 1u) oculus(0, 48 - 56 * sq, 6 + 2 * k, 1, k);      /* it looks back */
    }
    for (j = 0; j < 3u + (uint32_t)(24.0f * over(kD)); j++) {      /* spores: DIRT; over the caps only, never on them */
        float u = vz.bt * (0.16f + 0.14f * eh(j + 40u)) + eh(j + 9u), a = eh(j + 3u);
        u -= fm_floorf(u);
        hd((a - 0.5f) * (80 + 90 * u), -18 - 34 * u, 0.9f + 1.0f * k, T_LOW);
    }
}
/* ---- ACID: the substances. The formula stands behind him as a sign, its bonds as the chemists draw them; the corners beat green.
 * Points on a net of unit bonds in tenths; a bond is two points, + 32 on the second: double. Letters where it is not carbon */
typedef struct { const char *name; int8_t p[24][2]; uint8_t b[27][2]; char a[24]; } mol_t;
#define DB 32
#define INDOLE {0,0},{9,-5},{17,0},{17,10},{9,15},{0,10},{-10,-3},{-16,5},{-10,13}      /* 0-5 the six, 6 7 8 the five: 8 its N, 6 the one with the chain */
#define INDOLE_B {0,1+DB},{1,2},{2,3+DB},{3,4},{4,5+DB},{5,0},{0,6},{6,7+DB},{7,8},{8,5}
#define ETH {-15,-12},{-25,-12},{-30,-21}                                               /* 9 10 the chain, 11 its N */
#define ETH_B {6,9},{9,10},{10,11}
#define RING {0,0},{9,-5},{17,0},{17,10},{9,15},{0,10}
#define RING_B {0,1+DB},{1,2},{2,3+DB},{3,4},{4,5+DB},{5,0}
static const mol_t MOL[16] = {
    {"DMT", {INDOLE, ETH, {-40,-21}, {-25,-30}}, {INDOLE_B, ETH_B, {11,12}, {11,13}}, "........N..N"},
    {"PSILOCIN", {INDOLE, ETH, {-40,-21}, {-25,-30}, {9,-15}}, {INDOLE_B, ETH_B, {11,12}, {11,13}, {1,14}}, "........N..N..O"},
    {"PSILOCYBIN", {INDOLE, ETH, {-40,-21}, {-25,-30}, {9,-15}, {18,-20}, {27,-25}, {13,-29}, {23,-11}}, {INDOLE_B, ETH_B, {11,12}, {11,13}, {1,14}, {14,15}, {15,16}, {15,17}, {15,18+DB}}, "........N..N..OPOOO"},
    {"BUFOTENIN", {INDOLE, ETH, {-40,-21}, {-25,-30}, {26,-5}}, {INDOLE_B, ETH_B, {11,12}, {11,13}, {2,14}}, "........N..N..O"},
    {"5-MEO-DMT", {INDOLE, ETH, {-40,-21}, {-25,-30}, {26,-5}, {35,0}}, {INDOLE_B, ETH_B, {11,12}, {11,13}, {2,14}, {14,15}}, "........N..N..O"},
    {"MESCALINE", {RING, {-9,-5}, {-18,0}, {-27,-5}, {26,-5}, {35,0}, {26,15}, {35,10}, {9,25}, {18,30}}, {RING_B, {0,6}, {6,7}, {7,8}, {2,9}, {9,10}, {3,11}, {11,12}, {4,13}, {13,14}}, "........NO.O.O"},
    {"MDMA", {RING, {26,-4}, {32,5}, {26,14}, {-9,-5}, {-18,0}, {-18,10}, {-27,-5}, {-36,0}}, {RING_B, {2,6}, {6,7}, {7,8}, {8,3}, {0,9}, {9,10}, {10,11}, {10,12}, {12,13}}, "......O.O...N"},
    {"2C-B", {RING, {-9,-5}, {-18,0}, {-27,-5}, {26,15}, {9,-15}, {18,-20}, {9,25}, {0,30}}, {RING_B, {0,6}, {6,7}, {7,8}, {3,9}, {1,10}, {10,11}, {4,12}, {12,13}}, "........NBO.O"},
    {"DOM", {RING, {-9,-5}, {-18,0}, {-27,-5}, {26,15}, {9,-15}, {18,-20}, {9,25}, {0,30}, {-18,10}}, {RING_B, {0,6}, {6,7}, {7,8}, {3,9}, {1,10}, {10,11}, {4,12}, {12,13}, {7,14}}, "........N.O.O"},
    {"MUSCIMOL", {{0,-9}, {9,-3}, {6,8}, {-6,8}, {-9,-3}, {19,-8}, {28,-2}, {-14,15}}, {{0,1}, {1,2+DB}, {2,3}, {3,4+DB}, {4,0}, {1,5}, {5,6}, {3,7}}, "O...N.NO"},
    {"HARMINE", {{0,0}, {9,-5}, {17,0}, {17,10}, {9,15}, {0,10}, {-10,-3}, {-16,5}, {-10,13}, {-13,-13}, {-24,-14}, {-30,-5}, {-26,4}, {26,15}, {35,10}, {-34,12}}, {INDOLE_B, {6,9}, {9,10+DB}, {10,11}, {11,12+DB}, {12,7}, {3,13}, {13,14}, {12,15}}, "........N..N.O"},
    {"CAFFEINE", {{0,0}, {9,-5}, {17,0}, {17,10}, {9,15}, {0,10}, {-10,-3}, {-16,5}, {-10,13}, {9,-15}, {26,-5}, {26,15}, {9,25}, {-14,-12}}, {{0,1}, {1,2}, {2,3}, {3,4}, {4,5}, {5,0+DB}, {0,6}, {6,7}, {7,8+DB}, {8,5}, {1,9+DB}, {2,10}, {3,11+DB}, {4,12}, {6,13}}, "..N.N.N.NO.O"},
    {"KETAMINE", {RING, {-9,-5}, {-18,0}, {-27,-5}, {-27,-15}, {-18,-20}, {-9,-15}, {0,-20}, {-9,6}, {-18,11}, {0,20}}, {RING_B, {0,6}, {6,7}, {7,8}, {8,9}, {9,10}, {10,11}, {11,6}, {11,12+DB}, {6,13}, {13,14}, {5,15}}, "............ON.C"},
    {"THC", {{0,0}, {9,-5}, {17,0}, {17,10}, {9,15}, {0,10}, {-9,-5}, {-18,0}, {-18,10}, {-9,15}, {-9,-15}, {-18,-20}, {-27,-15}, {-27,-5}, {-23,18}, {-28,8}, {9,-15}, {26,15}, {35,10}, {44,15}, {-18,-30}}, {RING_B, {0,6}, {6,7}, {7,8}, {8,9}, {9,5}, {6,10}, {10,11+DB}, {11,12}, {12,13}, {13,7}, {8,14}, {8,15}, {1,16}, {3,17}, {17,18}, {18,19}, {11,20}}, ".........O......O"},
    {"LSD", {{0,0}, {9,-5}, {17,0}, {17,10}, {9,15}, {0,10}, {9,-15}, {0,-20}, {-9,-15}, {-9,-5}, {25,17}, {19,26}, {9,25}, {0,-30}, {9,-35}, {18,-30}, {18,-20}, {27,-35}, {27,-45}, {36,-30}, {45,-35}, {36,-20}, {9,-45}}, {{0,1+DB}, {1,2}, {2,3+DB}, {3,4}, {4,5+DB}, {5,0}, {1,6}, {6,16+DB}, {16,15}, {15,14}, {14,13}, {13,7}, {7,6}, {7,8}, {8,9}, {9,0}, {3,10}, {10,11}, {11,12}, {12,4}, {15,17}, {17,18+DB}, {17,19}, {19,20}, {19,21}, {14,22}}, "...........N..N...ON"},
    {"IBOGA", {INDOLE, {-26,4}, {-33,13}, {-29,23}, {-18,25}, {-20,-8}, {-31,-13}, {-39,-5}, {-43,6}, {26,-5}, {35,0}, {-31,-23}}, {INDOLE_B, {7,9}, {9,10}, {10,11}, {11,12}, {12,8}, {6,13}, {13,14}, {14,15}, {15,16}, {16,10}, {2,17}, {17,18}, {14,19}}, "........N......N.O"},
};
static void formula(uint32_t i, float x, float y, float z, float k, float turn, uint16_t col, int full)
{
    const mol_t *m = &MOL[i % 16u];
    float lx = 99, hx_ = -99, ly = 99, hy_ = -99, sw = turn + 0.05f * fm_sin_turns(vz.t * 0.12f), wd = full ? 3.0f : 1.4f;
    float X[24], Y[24];
    uint32_t j, np = 0;
    for (j = 0; j < 27u && (m->b[j][0] || (m->b[j][1] & 31u)); j++) {      /* as many points as the bonds name */
        uint32_t a = m->b[j][0], b = m->b[j][1] & 31u;
        if (a >= np) np = a + 1u;
        if (b >= np) np = b + 1u;
    }
    for (j = 0; j < np; j++) { lx = fm_minf(lx, m->p[j][0]); hx_ = fm_maxf(hx_, m->p[j][0]); ly = fm_minf(ly, m->p[j][1]); hy_ = fm_maxf(hy_, m->p[j][1]); }
    z = fm_minf(170.0f / (hx_ - lx), 88.0f / (hy_ - ly)) * z;
    for (j = 0; j < np; j++) {                        /* it breathes, each corner by itself */
        float u = (float)m->p[j][0] - (lx + hx_) * 0.5f, v = (float)m->p[j][1] - (ly + hy_) * 0.5f, w = (1.2f + 2.6f * k + 5.0f * over(kD)) * fm_sin_turns(vz.t * 0.3f + 0.17f * (float)j);
        X[j] = x + z * (u - v * sw) + w; Y[j] = y + z * (v + u * sw) + w * 0.6f;
    }
    for (j = 0; j < 27u && (m->b[j][0] || (m->b[j][1] & 31u)); j++) {
        uint32_t a = m->b[j][0], b = m->b[j][1] & 31u;
        float dx = X[b] - X[a], dy = Y[b] - Y[a], l = fm_sqrtf(dx * dx + dy * dy + 0.01f), ox = -dy / l * 4.5f, oy = dx / l * 4.5f;
        bar_(X[a], Y[a], X[b], Y[b], wd, col);
        if (m->b[j][1] & DB) bar_(X[a] + ox + dx * 0.15f, Y[a] + oy + dy * 0.15f, X[b] + ox - dx * 0.15f, Y[b] + oy - dy * 0.15f, wd * 0.6f, col);
    }
    for (j = 0; full && j < np; j++) {
        char c[2] = {j < 24u ? m->a[j] : 0, 0};
        if (c[0] && c[0] != '.') {
            disc(X[j], Y[j], 7.0f + 2.0f * k, T_BG);
            txc((int32_t)X[j] - 6, 13, (int32_t)Y[j] - 7, &FONT_XS, c, k > 0.25f ? T_ACC : T_FG);
        } else disc(X[j], Y[j], 2.4f + 2.4f * k, k > 0.25f ? T_ACC : T_FG);
    }
}
/* ---- STAB: shamans. Four kinds of a crown, four of what they hold */
static void kin_shaman(uint32_t i, float k)
{
    uint32_t j, gen = i >> 2, n = 7u + 2u * gen;
    if ((i & 3u) == 0u) for (j = 0; j < n; j++) { float a = 0.29f + 0.42f * (float)j / (float)(n - 1u), r = 42 + 4.0f * (float)gen + 7 * k + 2 * fm_sin_turns(da.b * 0.5f + 0.14f * (float)j); hb(15 * fm_sin_turns(a), -4 + 15 * fm_sin_turns(a + 0.25f), r * fm_sin_turns(a), -4 + r * fm_sin_turns(a + 0.25f), 5.4f, j & 1u ? T_MID : T_FG); hd(r * fm_sin_turns(a), -4 + r * fm_sin_turns(a + 0.25f), 2.6f, k > 0.35f ? T_ACC : T_FG); }      /* plumes */
    else if ((i & 3u) == 1u) for (j = 0; j < 3u + gen; j++) { float x = ((float)j - 0.5f * (float)(2u + gen)) * 9.0f, h = -18 - 12 + 0.06f * x * x; hb(x * 0.8f, -13, x, h, 4.6f, T_FG); ht(x - 3, h - 2, x + 3, h - 2, x + 3 * fm_sin_turns(vz.bt + 0.2f * (float)j), h - 13 - 7 * k, T_ACC); }      /* candles on the skull */
    else if ((i & 3u) == 2u) { ho(0, -4, 25 + 3 * k, 25 + 3 * k, 18, 2.4f, T_FG); for (j = 0; j < 8u + 4u * gen; j++) { float a = (float)j / (float)(8u + 4u * gen) + da.b * 0.008f, r = 34 + (j & 1u ? 0 : 6) + 8 * k; ht(26 * fm_sin_turns(a - 0.018f), -4 + 26 * fm_sin_turns(a + 0.232f), 26 * fm_sin_turns(a + 0.018f), -4 + 26 * fm_sin_turns(a + 0.268f), r * fm_sin_turns(a), -4 + r * fm_sin_turns(a + 0.25f), k > 0.35f && !(j & 1u) ? T_ACC : T_FG); } }      /* the black sun */
    else for (j = 0; j < 5u + gen; j++) {             /* serpents */
        float a = 0.30f + 0.40f * (float)j / (float)(4u + gen), px = 12 * fm_sin_turns(a), py = -4 + 12 * fm_sin_turns(a + 0.25f);
        uint32_t q;
        for (q = 1; q <= 5u; q++) { float r = 12 + 6.4f * (float)q, b = a + 0.035f * fm_sin_turns(da.b * 0.25f + 0.21f * (float)q + 0.3f * (float)j) * (float)q * 0.5f, X = r * fm_sin_turns(b), Y = -4 + r * fm_sin_turns(b + 0.25f); hb(px, py, X, Y, 4.2f - 0.4f * (float)q, T_FG); px = X; py = Y; }
        hd(px, py, 3.6f, T_FG); hd(px, py, 1.4f, k > 0.3f ? T_ACC : T_BG);
    }
    if (gen & 1u) { hs_(S_LONG, 5); sockets(7, -8, 5, k); hb(0, -4, 0, 5, 2, T_BG); hb(-5, 14, 5, 14, 2.6f, T_BG); hb2(9, 2, 6, 12, 1.6f, T_BG); }
    if (gen >= 2u) hb2(4, 6, 8, 12, 1.6f, k > 0.3f ? T_ACC : T_BG);
}
static void in_hands(uint32_t h, const body_t *o, float s, float k)      /* a bone, a flame, a knife, a drum */
{
    int32_t m;
    for (m = -1; m <= 1; m += 2) {
        float x = m < 0 ? o->lx : o->rx, y = m < 0 ? o->ly : o->ry, d = (float)m * s;
#define XB(a, b, c, e, w, q) bar_(x + d * (a), y + (b) * s, x + d * (c), y + (e) * s, fm_maxf(1.0f, (w) * s), q)
#define XD(a, b, r, q) disc(x + d * (a), y + (b) * s, (r) * s, q)
        switch (h) {
        case 0: XB(-6, 7, 8, -19, 4.4f, T_FG); XD(7, -22, 4, T_FG); XD(12, -18, 4, T_FG); XD(-9, 6, 4, T_FG); XD(-5, 10, 4, T_FG); break;
        case 1: XB(0, 4, 0, -10, 6, T_FG); XD(0, -17, 5 + 2 * k, T_ACC); XB(0, -17, 4 * fm_sin_turns(vz.bt), -30 - 8 * k, 4, T_ACC); break;
        case 2: XB(0, 6, 0, -3, 5, T_FG); XB(-7, -4, 7, -4, 3.4f, T_FG); XB(0, -4, 0, -26, 6, T_FG); XB(0, -26, -3, -40, 3, T_FG); break;
        default: XD(3, -4, 14 + 3 * k, T_FG); XD(3, -4, 10.5f + 2 * k, T_BG); XB(-7, -4, 13, -4, 2, k > 0.4f ? T_ACC : T_FG); XB(3, -14, 3, 6, 2, k > 0.4f ? T_ACC : T_FG); break;
        }
#undef XB
#undef XD
    }
}
/* ---- DRONE: constellations. Every sound has its own stars, joined as the old maps join them; he floats among them, his head one of them */
static void sky(uint32_t i, float k)
{
    uint32_t n = 5u + (i & 7u), j;
    float px = 0, py = 0;
    for (j = 0; j < (uint32_t)(60.0f * grown + 30.0f * over(kD)); j++) { float x = 240.0f * eh(j * 3u + 1u), y = 32 + 100.0f * eh(j * 3u + 2u), t = fm_sin_turns(vz.t * (0.1f + 0.3f * eh(j)) + eh(j + 7u)); rc((int32_t)x, (int32_t)y, 1 + (t > 0.6f), 1 + (t > 0.6f), t > 0.2f ? T_MID : T_DIM); }
    for (j = 0; j < n; j++) {
        uint32_t h = i * 17u + j * 5u;
        float a = (float)j / (float)n + 0.09f * eh(h + 2u), r = 0.62f + 0.38f * eh(h + 11u), x = 120 + 104 * r * fm_sin_turns(a), y = 86 + 48 * r * fm_sin_turns(a + 0.25f), u = fm_maxf(0.0f, fm_sin_turns(vz.t * 0.2f + (float)j / (float)n));
        if (j && (j % 5u || i & 1u)) cv_line((int32_t)px, (int32_t)py - vy, (int32_t)x, (int32_t)y - vy, T_LOW);
        { int32_t q = 2 + (u > 0.6f) + (k > 0.5f); rc((int32_t)x - q / 2, (int32_t)y - q / 2, q, q, grown > 0.25f && (u > 0.8f || k > 0.6f) ? T_ACC : T_FG); }      /* points: nothing twinkles here */
        px = x; py = y;
    }
}
static void kin_star(uint32_t i, float k)
{
    uint32_t j;
    float px = 0, py = 0;
    switch (i & 3u) {
    case 0: hd(0, 0, 19, T_BG); ho(0, 0, 17 + 2 * k, 17 + 2 * k, 16, 3, T_FG); hd(0, 0, 5 + 0.7f * (float)i + 3 * k, k > 0.3f ? T_ACC : T_FG); break;      /* an eclipse */
    case 1: hd(0, 0, 18, T_BG); for (j = 1; j <= 24u; j++) { float a = (float)j / (8.0f + 0.5f * (float)(i >> 2)) - vz.t * 0.15f, r = 0.95f * (float)j, x = r * fm_sin_turns(a), y = r * fm_sin_turns(a + 0.25f); hb(px, py, x, y, 3, j < 7u && k > 0.2f ? T_ACC : T_FG); px = x; py = y; } break;      /* a galaxy */
    case 2:                                           /* a sickle of a moon, and it runs out */
        for (j = 0; j < 9u; j++) { float x = -15.0f + 3.3f * (float)j, y0 = 17.5f - 0.045f * (x + 2) * (x + 2), l = (7 + 26 * eh(j * 3u + i)) * (0.75f + 0.25f * fm_sin_turns(vz.t * 0.13f + eh(j))) * (1.0f + 0.5f * k); hb(x, y0 - 2, x, y0 + l, 1.0f, (j + i) % 4u == 1u ? T_ACC : T_FG); }
        hd(0, 0, 21, T_FG); hd(4.5f + 1.2f * (float)(i >> 2) - 1.5f * k, -5, 18.5f, T_BG);
        hb(-12, -4, -19, -2, 1.1f, T_BG); hb(-10, 6, -17, 9, 1.1f, T_BG); hb(-4, 13, -7, 20, 1.1f, T_BG);
        break;
    default:                                          /* a black sun: a hole, and needles round it */
        for (j = 0; j < 32u; j++) { float a = (float)j / 32.0f + vz.t * 0.006f, r0 = 13.5f, l = (j & 1u ? 5.0f : 11.0f + 11.0f * eh(j + i)) * (1.0f + 0.35f * k), sx = fm_sin_turns(a), sy = fm_sin_turns(a + 0.25f); hb(r0 * sx, r0 * sy, (r0 + l) * sx, (r0 + l) * sy, j & 1u ? 0.8f : 1.4f, T_FG); }
        ho(0, 0, 12, 12, 20, 2.2f, T_FG); { float w = 1.6f + 4.5f * k; ht2(0, -9, w, 0, 0, 9, k > 0.2f || (i & 4u) ? T_ACC : T_FG); }
        break;
    }
}

/* ---- STAB: the beasts of bone, one line of descent: the tadpole gets a spine, fins, legs, comes out of the water, learns to fly, to hunt,
 * climbs a tree and stands up. The last two are the dancer: the link that was missing, and the shaman */
typedef struct { uint8_t spine, legs, leg, tail, snout, horn, wing, fin; int8_t neck, wave; uint8_t head, rise; } beast_t;      /* vertebrae; pairs of legs, how long; where the ribs begin; the jaw; ..; how large the head; how far the back stands up */
#define NBEAST 15
static const beast_t BEAST[NBEAST] = {
    {8, 0, 0, 9, 0, 0, 0, 0, 0, 13, 17, 0}, {16, 0, 0, 7, 9, 0, 0, 1, 0, 12, 9, 0}, {11, 0, 0, 3, 7, 0, 0, 3, 0, 5, 10, 0}, {12, 2, 5, 4, 10, 0, 0, 2, 1, 6, 9, 0},            /* a tadpole, an eel, a fish, one that crawls ashore */
    {13, 2, 9, 3, 7, 0, 0, 1, 2, 7, 9, 0}, {14, 2, 13, 4, 12, 0, 0, 0, 4, 5, 9, 0}, {13, 2, 11, 3, 22, 0, 0, 1, 2, 3, 9, 0}, {13, 1, 33, 6, 17, 0, 0, 0, 24, 3, 10, 0},          /* a newt, a lizard, a crocodile, a raptor */
    {8, 1, 30, 3, 19, 0, 1, 0, 24, 2, 9, 0}, {8, 1, 14, 2, 7, 1, 2, 0, 10, 3, 9, 0}, {10, 2, 20, 2, 9, 0, 0, 0, 5, 3, 9, 0}, {10, 2, 31, 1, 15, 0, 0, 0, 14, 2, 10, 0},         /* a bird, a bat, a rat, a wolf */
    {9, 2, 33, 0, 15, 3, 0, 0, 30, 2, 9, 0}, {8, 2, 25, 0, 5, 0, 0, 0, 8, 2, 13, 24}, {10, 0, 0, 5, 16, 0, 0, 2, 4, 6, 10, 0}};                                                  /* a stag, an ape; and the pike of the bass */
static void beast_draw(uint32_t i, float x, float y, float z, float k, uint16_t fg, uint16_t md)      /* from the side, on the ground at y, z times as large */
{
    const beast_t *b = &BEAST[i % NBEAST];
    float n = (float)b->spine, st = 9.0f * z, x0 = x - st * n * 0.5f - 6.0f * z, px = 0, py = 0, base = y - (b->legs ? (float)b->leg * 1.15f + 11.0f : 48.0f) * z, hx_ = 0, hy_ = 0, up = 5.0f * k * z;
    int small = z < 0.5f;
    uint32_t j;
    for (j = 0; j < b->spine; j++) {                  /* the spine, from the tail; a wave runs through it */
        float u = (float)j / (n - 1.0f), fw = u > 0.72f ? (u - 0.72f) / 0.28f : 0.0f, w = (float)b->wave * z * (b->legs ? 1.0f - 0.5f * u : 1.0f) * fm_sin_turns(da.b * 0.5f - 1.3f * u), X = x0 + st * (float)j, Y = base + w - ((float)b->neck * fw * fw + (float)b->rise * u) * z - up * (1.0f - fw), th_ = fm_maxf(1.2f, (1.6f + 3.2f * fm_minf(1.0f, u * n / (float)(b->tail + 1u))) * z);
        if (j) bar_(px, py, X, Y, th_, fg);
        if (!small) disc(X, Y, th_ * 0.85f, fg);
        if (j > b->tail && fw < 0.35f) {              /* ribs, hanging */
            float l = (21.0f * fm_sin_turns(0.5f * fm_clampf((float)(j - b->tail) / (n * 0.72f - (float)b->tail), 0.05f, 0.95f)) + 4.0f) * z;
            if (small) bar_(X, Y, X, Y + l, 1.0f, md); else { bar_(X, Y, X + 4.0f * z, Y + l * 0.6f, 1.8f, fg); bar_(X + 4.0f * z, Y + l * 0.6f, X, Y + l, 1.5f, md); }
        }
        if ((b->fin || (kD > 0.1f && !small)) && (j % 2u) == 0u && j > 2u && fw == 0.0f) bar_(X, Y, X - 5.0f * z, Y - (5.0f + 3.0f * (float)b->fin + 4.0f * k + 13.0f * over(kD)) * z, 1.4f, k > 0.4f ? T_ACC : md);
        if (b->fin == 3u && j == 0u) { bar_(X, Y, X - 13.0f * z, Y - 14.0f * z, 2.0f * z + 0.6f, fg); bar_(X, Y, X - 13.0f * z, Y + 14.0f * z, 2.0f * z + 0.6f, fg); }
        if (b->legs && (j == b->tail + 1u || (b->legs > 1u && u > 0.70f && u - 1.0f / (n - 1.0f) <= 0.70f))) {      /* legs: two and two, stepping; the ape's arms */
            uint32_t q;
            float len = ((float)b->leg + (u > 0.5f ? (float)b->rise * 0.7f : 0.0f)) * z;
            for (q = small ? 1u : 0u; q < 2u; q++) {
                float a = fm_sin_turns(da.b * 0.5f + (q ? 0.5f : 0.0f) + (u > 0.5f ? 0.25f : 0.0f)), fx = X + 11.0f * a * z, fy = y - fm_maxf(0.0f, fm_sin_turns(da.b * 0.5f + 0.25f + (q ? 0.5f : 0.0f) + (u > 0.5f ? 0.25f : 0.0f))) * 0.25f * len;
                limb(X, Y + 2.0f * z, fx, fy, len * 0.70f + 4.0f * z, len * 0.70f + 4.0f * z, u > 0.5f ? 1.0f : -1.0f, fm_maxf(1.0f, 3.4f * z), q ? fg : md);
                bar_(fx, fy, fx + 6.0f * z, fy + 1.0f * z, fm_maxf(1.0f, 2.2f * z), q ? fg : md);
            }
        }
        if (b->wing && u > 0.55f && u - 1.0f / (n - 1.0f) <= 0.55f) {
            float f = -0.06f + 0.10f * fm_sin_turns(da.b * 0.5f) - 0.06f * k, len = (b->wing == 2u ? 62.0f : 52.0f) * z, ex = X - 16.0f * z, ey = Y - 30.0f * z;
            uint32_t q;
            bar_(X, Y, ex, ey, fm_maxf(1.0f, 3.4f * z), fg);
            for (q = 0; q < (small ? 3u : 5u); q++) { float a = 0.80f + 0.055f * (float)q + f, wx = ex + len * (1.0f - 0.09f * (float)q) * fm_sin_turns(a), wy = ey - len * 0.8f * fm_sin_turns(a + 0.25f); bar_(ex, ey, wx, fm_maxf(wy, 33.0f), fm_maxf(1.0f, 2.2f * z), q & 1u ? md : fg); }
        }
        px = X; py = Y; hx_ = X; hy_ = Y;
    }
    if (!small && b->spine > 8u) {                    /* a heart between the ribs */
        float X = x0 + st * n * 0.52f, Y = base + (b->legs ? 9.0f : 6.0f) * z - up, r = 2.6f + 4.0f * k;
        disc(X, Y, r + 1.6f, T_BG); disc(X, Y, r, T_ACC); if (r > 4.0f) disc(X, Y, r * 0.4f, T_FG);
    }
    {                                                 /* the skull, and the jaw that snaps */
        float R = (float)b->head * z, L = ((float)b->snout * 1.2f + (float)b->head * 0.9f) * z, jaw = (3.0f + 9.0f * k + 7.0f * over(kT)) * z, X = hx_ + R * 0.7f, Y = hy_ - 3.0f * z;
        if (!small) disc(X, Y, R + 1.4f, T_BG);
        disc(X, Y, R, fg);
        tri3(X, Y - R * 0.9f, X + L, Y + 1.0f * z, X, Y + R * 0.65f, fg);
        if (small) { disc(X + 0.5f, Y - 0.5f, 1.0f, T_BG); return; }
        tri3(X - 3.0f * z, Y + R * 0.5f, X + 1.0f, Y + R * 0.6f + jaw * 0.3f, X + L * 0.85f, Y + 3.0f * z + jaw, fg);
        tri3(X - R * 0.3f, Y - R * 0.3f, X + R * 0.5f, Y - R * 0.42f, X + R * 0.2f, Y + R * 0.32f, T_BG); if (k > 0.2f) disc(X + 1.4f, Y - 1.4f, 1.7f, T_ACC);
        for (j = 0; j < 4u && b->snout > 4u; j++) rc((int32_t)(X + (5.0f + (float)j * L * 0.17f) * z), (int32_t)Y + 3, 1, 3, T_BG);
        for (j = 0; j < b->horn; j++) {               /* ears; antlers */
            float a = -0.06f - 0.05f * (float)j, l = (b->horn == 3u ? 30.0f : 19.0f) * z, ax = X - (2.0f + 3.0f * (float)j) * z, ay = Y - 6.0f * z, bx = ax + l * fm_sin_turns(a), by = ay - l * 0.8f * fm_sin_turns(a + 0.25f);
            bar_(ax, ay, bx, by, 2.8f * z, fg);
            if (b->horn == 3u) { bar_((ax + bx) * 0.5f, (ay + by) * 0.5f, (ax + bx) * 0.5f + 9.0f * z, (ay + by) * 0.5f - 10.0f * z, 2, fg); bar_(bx, by, bx + 7.0f * z, by - 7.0f * z, 1.8f, fg); bar_(bx, by, bx - 8.0f * z, by - 5.0f * z, 1.8f, fg); }
        }
    }
}
/* ==== the things of the rite. The ground is 45 under the middle, k how hard they have just been struck, v which of them */
static float wob(float n) { return fm_sin_turns(da.b * 0.25f + n); }
static void fire(float x, float y, float z, float n, float k)
{
    float w = 2.2f * fm_sin_turns(vz.bt * 1.2f + n), h = (9.0f + 2.5f * fm_sin_turns(vz.bt * 1.9f + n * 3.0f) + 9.0f * k) * z * (1.0f + 1.3f * over(kT) + 0.9f * kF + 0.45f * (kT - over(kT)));      /* TONE and any effect: it flares */
    ht(x - 2.6f * z, y, x + 2.6f * z, y, x + w * z, y - h, T_ACC); hd(x, y - 1.6f * z, 2.6f * z, T_ACC); hd(x, y - 1.4f * z, 1.1f * z, T_BG);
}
static void skull_at(float x, float y, float z, float k)
{
    hd(x, y - 6 * z, 9.4f * z, T_BG); hd(x, y - 6 * z, 8.4f * z, T_FG); hb(x - 4 * z, y + 2 * z, x + 4 * z, y + 2 * z, 6 * z, T_FG);
    ht(x - 6 * z, y - 7 * z, x - 1.4f * z, y - 6 * z, x - 3.4f * z, y - 2.4f * z, T_BG); ht(x + 6 * z, y - 7 * z, x + 1.4f * z, y - 6 * z, x + 3.4f * z, y - 2.4f * z, T_BG);
    ht(x - 1.2f * z, y, x + 1.2f * z, y, x, y - 2.4f * z, T_BG);
    hb(x - 2 * z, y + 2 * z, x - 2 * z, y + 5 * z, 0.7f, T_BG); hb(x, y + 2 * z, x, y + 5 * z, 0.7f, T_BG); hb(x + 2 * z, y + 2 * z, x + 2 * z, y + 5 * z, 0.7f, T_BG);
    if (k > 0.25f) { hd(x - 3.4f * z, y - 5.4f * z, 1.5f * z, T_ACC); hd(x + 3.4f * z, y - 5.4f * z, 1.5f * z, T_ACC); }
}
static void a_bone(float x, float y, float a, float l, uint16_t c)
{
    float sx = fm_sin_turns(a), sy = fm_sin_turns(a + 0.25f), nx = -sy, ny = sx;
    int32_t m;
    hb(x - sx * l, y - sy * l, x + sx * l, y + sy * l, 3.0f, c);
    for (m = -1; m <= 1; m += 2) { hd(x + (float)m * sx * l + nx * 1.8f, y + (float)m * sy * l + ny * 1.8f, 2.7f, c); hd(x + (float)m * sx * l - nx * 1.8f, y + (float)m * sy * l - ny * 1.8f, 2.7f, c); }
}
static void th_drum(uint32_t v, float k)               /* a goblet, a barrel, an hourglass, a pot; two bones that beat it */
{
    static const int8_t D0[] = {0, -10, 33, -10, 32, 0, 12, 24, 13, 34, 22, 45, 0, 45}, D1[] = {0, -8, 27, -8, 33, 6, 34, 20, 30, 34, 24, 45, 0, 45}, D2[] = {0, -10, 30, -10, 28, -2, 11, 14, 11, 22, 28, 38, 30, 45, 0, 45}, D3[] = {0, -6, 22, -6, 26, 2, 38, 18, 36, 34, 20, 45, 0, 45};
    static const int8_t *const D[4] = {D0, D1, D2, D3};
    static const uint8_t N[4] = {7, 7, 8, 7};
    float top = v == 3u ? -6.0f : v == 1u ? -8.0f : -10.0f, rx = v == 0u ? 33.0f : v == 1u ? 27.0f : v == 2u ? 30.0f : 22.0f, up = 1.0f - fm_minf(1.0f, k * 1.4f);
    uint32_t j;
    mpoly(D[v & 3u], N[v & 3u], hg_x, hg_y, hg_s, 0, T_FG);
    for (j = 0; j < 9u; j++) { float x = ((float)j - 4.0f) * rx * 0.21f; hb(x, top + 5, x + rx * 0.105f, top + 17, 0.9f, T_BG); hb(x + rx * 0.105f, top + 17, x + rx * 0.21f, top + 5, 0.9f, T_BG); }      /* its cords */
    if (kD > 0.1f) for (j = 0; j < (uint32_t)(1.0f + 6.0f * kD); j++) { float X = (eh(j + 5u) - 0.5f) * 30, Y = 10 + 24 * eh(j * 3u); hb(X, Y, X + 5, Y + 6, 1.1f, T_BG); hb(X + 5, Y + 6, X + 1, Y + 12, 1.1f, T_BG); }      /* DIRT cracks it */
    if (v & 1u) { oculus(0, 25, 9 + 2 * k, v >> 1, k); } else skull_at(0, v ? 30 : 38, 0.7f, k);
    { pt_t q[16]; for (j = 0; j < 16u; j++) { q[j].x = gx_(rx * 1.05f * fm_sin_turns((float)j / 16.0f), 0); q[j].y = gy_(0, top + (7 + 2 * k) * fm_sin_turns((float)j / 16.0f + 0.25f)); } poly(q, 16, T_FG); }
    ho(0, top, rx * 0.94f, 5.4f + 2 * k, 16, 0.9f, T_BG);
    if (k > 0.15f) for (j = 1; j < 3u; j++) ho(0, top - 1, rx * (1.0f - k) * 0.5f * (float)j, 3.0f * (1.0f - k) * (float)j, 14, 1.0f, T_ACC);
    a_bone(-24 - 6 * up, top - 12 - 16 * up, 0.12f + 0.10f * up, 13, T_FG); a_bone(24 + 6 * wob(0.3f), top - 14 - 14 * (1.0f - up * up) - 4 * wob(0.0f), 0.36f - 0.06f * up, 13, T_FG);
}
static void doll(float x, float y, float z, uint32_t v, float k)      /* an effigy: a long body bound and hung up, no face but a hole, nails driven right through */
{
    static const int8_t B[] = {0, -44, 5, -42, 7, -34, 4, -26, 3, -22, 12, -18, 15, -8, 11, 10, 7, 30, 3, 44, 0, 46};
    float ox = hg_x, oy = hg_y, os = hg_s, w = 1.6f * wob(0.13f * (float)v), dr = 1.0f + 0.12f * kL;
    uint32_t j;
    hg_x = gx_(x, y); hg_y = gy_(x, y); hg_s = os * z;
    hb(0, -90, 0, -42, 0.8f, T_MID);                  /* what it hangs on */
    hb2(12, -17, 19 + w, 6, 2.6f, T_FG); hb2(19 + w, 6, 16 - w, 28 * dr, 2.0f, T_FG);
    for (j = 0; j < 4u; j++) hb2(16 - w, 27 * dr, 10 + 3.6f * (float)j - w, (38 + 5 * eh(j + v)) * dr, 0.9f, T_FG);      /* arms too long, and too many fingers */
    mpoly(B, 11, hg_x, hg_y, hg_s * 1.10f, hg_t, T_BG); mpoly(B, 11, hg_x, hg_y, hg_s, hg_t, T_FG);
    for (j = 0; j < 8u; j++) { float Y = -15.0f + 7.2f * (float)j, l = (j + v) & 1u ? 2.4f : -1.6f; hb(-18, Y - l, 18, Y + l, 1.2f + 0.8f * over(kD), T_BG); }      /* tied, turn after turn */
    { float h = 3.5f + 6.0f * k + 2.5f * over(kT); ht2(0, -35 - h, 2.6f + 1.2f * k, -35, 0, -35 + h, T_BG); if (k > 0.3f) ht2(0, -35 - h * 0.6f, 1.1f, -35, 0, -35 + h * 0.6f, T_ACC); }      /* the hole in its head */
    ht2(0, -14, 1.5f + 2.6f * k, -4, 0, 12, k > 0.25f || (v & 1u) ? T_ACC : T_BG);      /* it is open in front */
    for (j = 0; j < (uint32_t)fm_clampf(2.0f + (float)(v & 1u) + 9.0f * over(kD), 0.0f, 10.0f); j++) {      /* DIRT: more nails */
        float a = eh(j * 3u + v * 7u + 2u) - 0.5f, Y = -28.0f + 52.0f * eh(j * 5u + v + 1u), l = 24.0f + 10.0f * eh(j + 9u) - 6.0f * k, d = j & 1u ? 1.0f : -1.0f;
        hb(-l * 0.7f * d, Y - 9 * a, l * d, Y + 13 * a, 2.6f, T_BG); hb(-l * 0.7f * d, Y - 9 * a, l * d, Y + 13 * a, 1.0f, j ? T_FG : T_AC2);
    }
    hg_x = ox; hg_y = oy; hg_s = os;
}
static void th_doll(uint32_t v, float k)
{
    hg_t = 0.05f * wob(0.0f);
    if (v < 4u) doll(0, 1, 1.02f, v, k); else { doll(-24, 0, 0.92f, v, k); doll(24, 4, 0.92f, v + 1u, k * 0.6f); hb(-22, -2, 22, 2, 0.9f, T_ACC); }
}
static void a_candle(float x, float y, float h, float w, float n, float k)
{
    uint32_t j;
    h *= 1.0f + 0.4f * kL;
    hb(x, y, x, y - h, w, T_FG);
    for (j = 0; j < 4u; j++) { float dx = ((float)j / 3.0f - 0.5f) * w * 1.15f, l = fm_minf(h, h * (0.18f + 0.45f * eh(j + (uint32_t)(n * 97.0f)) + 0.6f * over(kD))); hb(x + dx, y - h, x + dx, y - h + l, 2.0f, T_FG); hd(x + dx, y - h + l, 1.5f, T_FG); if (j == 1u || j == 2u) hb(x + dx * 0.4f, y - h + 3, x + dx * 0.4f, y - h + l, 0.6f, T_BG); }
    hb(x, y - h, x, y - h - 4, 0.9f, T_MID);
    fire(x, y - h - 3, 1.0f, n, k);
}
static void th_candles(uint32_t v, float k)
{
    uint32_t j, n = 3u + v;
    for (j = 0; j < 14u; j++) { float a = (float)j / 14.0f; hb(66 * fm_sin_turns(a), 42 + 5 * fm_sin_turns(a + 0.25f), 66 * fm_sin_turns(a + 0.035f), 42 + 5 * fm_sin_turns(a + 0.285f), 0.9f, T_LOW); }      /* a ring on the ground */
    for (j = 0; j < n; j++) { float u = (float)j - 0.5f * (float)(n - 1u); a_candle(u * (96.0f / (float)n), 44 - 0.4f * u * u, 24 + 42 * eh(j * 5u + v * 11u) + (j == n / 2u ? 14.0f : 0.0f), 7 + 4 * eh(j + v), 0.17f * (float)j, k); }
}
static void th_altar(uint32_t v, float k)
{
    uint32_t j, n = 1u + v / 2u;
    for (j = 0; j < 3u; j++) { hb(-30 - 12.0f * (float)j, 26 + 8.0f * (float)j, 30 + 12.0f * (float)j, 26 + 8.0f * (float)j, 6.6f, j == 1u ? T_MID : T_FG); }
    if (v & 1u) for (j = 0; j < 9u; j++) hb((float)j * 7 - 28, 24, (float)j * 7 - 28 + 2, 29, 0.8f, T_BG);
    a_candle(-36, 22, 24, 6, 0.1f, k); a_candle(36, 22, 20 + 3.0f * (float)v, 6, 0.6f, k);
    if (n > 1u) { skull_at(-15, 17, 1.0f, k * 0.6f); skull_at(15, 17, 1.0f, k * 0.6f); }
    if (n > 2u) skull_at(0, 18, 1.0f, k * 0.6f);
    skull_at(0, (n > 1u ? 0 : 14) - 3 * k, 1.5f, k);
    if (v == 1u || v == 4u) horn(9, (n > 1u ? -17.0f : -3.0f) - 3 * k, 0.24f, 34, -0.4f, 5, 0);
    if (v == 2u || v == 5u) for (j = 0; j < 7u; j++) { float a = 0.32f + 0.06f * (float)j; hb(16 * fm_sin_turns(a), -8 + 16 * fm_sin_turns(a + 0.25f), (28 + 7 * k) * fm_sin_turns(a), -8 + (28 + 7 * k) * fm_sin_turns(a + 0.25f), 1.4f, T_ACC); }
}
static void th_hand(uint32_t v, float k)               /* seen through: long bones, now and then a finger more than there should be, and something in the palm that looks */
{
    uint32_t j, q, n = v & 1u ? 6u : 5u;
    float sp = 1.0f + 0.12f * k + 0.35f * over(kD), fl = 1.0f + 0.22f * kL;
    hg_t = 0.05f * wob(0.1f * (float)v);
    hb(-5, 27, -7, 52, 3.8f, T_FG); hb(5, 27, 6, 52, 3.0f, T_FG);      /* the arm */
    for (j = 0; j < n; j++) {
        static const float Y[5] = {22, 4, -15, -30, -41}, W[4] = {3.4f, 3.0f, 2.5f, 1.8f};
        float u = (float)j - 0.5f * (float)(n - 1u) + 0.25f, len = 1.0f - 0.055f * u * u, px = u * 3.2f, py = Y[0], bend = 0.6f * wob(0.17f * (float)j);
        for (q = 1; q < 5u; q++) {                    /* each bone a slab of its own, with a gap where it turns */
            float X = u * (3.2f + (5.0f + 1.1f * (float)q) * sp * (q == 1u ? 0.75f : 1.0f)) + bend * (float)q, y_ = Y[0] + (Y[q] - Y[0]) * len * fl - (q > 2u ? 4 * k : 0), dx = X - px, dy = y_ - py;
            hb(px + 0.10f * dx, py + 0.10f * dy, X - 0.06f * dx, y_ - 0.06f * dy, W[q - 1u], v == 4u && q > 2u ? T_AC2 : v == 1u && q == 2u ? T_ACC : T_FG);
            px = X; py = y_;
        }
        if (kD > 0.15f) hb(px, py, px + u, py - 5 - 9 * kD, 1.0f, T_FG);      /* DIRT: they grow */
    }
    hb(-10, 22, -25 * sp, 10, 3.4f, T_FG); hb(-27 * sp, 8, -35 * sp, -4 - 3 * k, 2.6f, T_FG);
    { float r = 8.0f + 2.5f * k + 2 * kT, w = r * (0.55f + 0.30f * k); ht2(0, 10 - r * 1.7f, w + 2.5f, 10, 0, 10 + r * 1.7f, T_BG); ht2(0, 10 - r * 1.3f, w, 10, 0, 10 + r * 1.3f, T_FG); ht2(0, 10 - r * 0.95f, w * 0.38f, 10, 0, 10 + r * 0.95f, k > 0.25f || (v & 1u) ? T_ACC : T_BG); }
    if (v == 3u) for (j = 0; j < 5u; j++) { float u = vz.bt * 0.35f + 0.23f * (float)j; u -= fm_floorf(u); hb(((float)j - 2) * 9, 24 + 26 * u, ((float)j - 2) * 9, 30 + 30 * u, 0.9f, T_ACC); }      /* it runs off */
}
static void curl(float x, float y, float r, float a, float dir, uint16_t c)      /* a line that winds into itself */
{
    float px = x, py = y;
    uint32_t q;
    for (q = 0; q < 9u; q++) { float u = 1.0f - (float)q / 9.0f, X = px + r * 0.55f * u * fm_sin_turns(a), Y = py - r * 0.55f * u * fm_sin_turns(a + 0.25f); hb2(px, py, X, Y, 1.4f, c); a += dir * (0.09f + 0.05f * (1.0f - u)); px = X; py = Y; }
}
static void th_veve(uint32_t v, float k)               /* a sign strewn on the ground in flour, one stroke after another as the bar goes by */
{
    float part = playing ? ((float)(step_no & 15u) + 1.0f) / 12.0f : 1.0f;
    uint32_t j, n = 0;
    uint16_t c = k > 0.4f ? T_ACC : T_FG;
#define ST(...) if ((float)n++ < part * 11.0f) { __VA_ARGS__; }
    ST(hb(0, -44, 0, 44, 1.8f, c))
    ST(hb2(0, 2, 46, 2, 1.8f, c))
    ST(if (v & 1u) { hb2(0, -22, 24, 2, 1.4f, c); hb2(24, 2, 0, 26, 1.4f, c); } else ho(0, 2, 24, 22, 14, 1.4f, c))
    ST(curl(0, -40, 15, 0.12f, 1, c))
    ST(curl(0, 40, 15, 0.38f, -1, c))
    ST(curl(46, 2, 14, 0.05f, 1, c); curl(46, 2, 14, 0.45f, -1, c))
    ST(for (j = 0; j < 4u; j++) hb2(4 + 5.0f * (float)j, -18 + 5.0f * (float)j, 4 + 5.0f * (float)j, 22 - 5.0f * (float)j, 0.8f, T_MID))
    ST(if (v % 3u == 0u) { hb2(14, -30, 32, -44, 1.4f, c); hb2(32, -44, 38, -26, 1.4f, c); hb2(38, -26, 14, -30, 1.4f, c); } else if (v % 3u == 1u) { hb2(34, -22, 34, -42, 1.6f, c); hb2(28, -34, 40, -34, 1.6f, c); } else { ho(34, -30, 7, 7, 8, 1.3f, c); ho(-34, -30, 7, 7, 8, 1.3f, c); })
    ST(if (v % 3u == 1u) { star(gx_(34, 32), gy_(34, 32), 9 * hg_s, 3.6f * hg_s, 5, 0, c); star(gx_(-34, 32), gy_(-34, 32), 9 * hg_s, 3.6f * hg_s, 5, 0, c); } else { hb2(26, 24, 42, 40, 1.4f, c); hb2(42, 24, 26, 40, 1.4f, c); })
    ST(curl(12, 30, 11, 0.2f, 1, c))
    ST(oculus(0, 2, 6 + 3 * k, v & 3u, k))
#undef ST
    if (playing) for (j = 0; j < 5u + (uint32_t)(70.0f * over(kD)); j++) { float x = (eh(j + (uint32_t)(vz.t * 9.0f)) - 0.5f) * 90, y = (eh(j * 3u + (uint32_t)(vz.t * 9.0f)) - 0.5f) * 84; rc((int32_t)gx_(x, y), (int32_t)gy_(x, y), 1, 1, T_FG); }      /* the flour */
}
static void th_serpent(uint32_t v, float k)            /* one raised out of its coils, one that eats itself, one that winds in eights, one up a staff */
{
    uint32_t q, how = v & 3u, n = 30u + (uint32_t)(10.0f * over(kL));
    float px = 0, py = 0, X = 0, Y = 0, a = 0;
    if (how == 3u) { hb(0, -46, 0, 46, 3.4f, T_MID); hd(0, -44, 5, T_MID); }
    for (q = 0; q <= n; q++) {
        float u = (float)q / (float)n, w = (3.2f + 4.6f * fm_sin_turns(0.5f * (0.08f + 0.86f * u))) * (1.0f + 0.12f * k), t = u - da.b * 0.03125f;
        if (how == 0u) { if (u < 0.62f) { float z = u / 0.62f; X = (44 - 20 * z) * fm_sin_turns(2.2f * z + 0.1f); Y = 40 - 22 * z + 5 * fm_sin_turns(2.2f * z + 0.35f); } else { float z = (u - 0.62f) / 0.38f; X = 10 * fm_sin_turns(0.5f * z + 0.06f * wob(0)) * (1 - z) + 8 * wob(0.2f) * z; Y = 18 - 52 * z - 6 * k * z; w *= 1.0f + 0.5f * z * (1 - z) * 3.0f; } }
        else if (how == 1u) { a = u * 0.94f + da.b * 0.03125f; X = 38 * fm_sin_turns(a); Y = 36 * fm_sin_turns(a + 0.25f); }
        else if (how == 2u) { X = 52 * fm_sin_turns(t); Y = 30 * fm_sin_turns(2.0f * t); }
        else { X = 17 * fm_sin_turns(2.5f * u + 0.02f * wob(0)) * (1.0f - 0.2f * u); Y = 44 - 82 * u; }
        if (q) { hb(px, py, X, Y, w + 2.4f, T_BG); hb(px, py, X, Y, w, (q + v) & 1u ? T_FG : T_MID); if (v > 3u && q % 3u == 0u) hd(X, Y, w * 0.22f, k > 0.35f ? T_ACC : T_BG); if (kD > 0.1f && q % 2u) { float ex = Y - py, ey = px - X, el = fm_sqrtf(ex * ex + ey * ey + 0.01f); hb(X, Y, X + ex / el * (w * 0.5f + 9 * kD), Y + ey / el * (w * 0.5f + 9 * kD), 1.2f, T_FG); } }      /* DIRT: thorns */
        if (q < n) { px = X; py = Y; }
    }
    {                                                 /* the head, the way it goes; the tongue */
        float dx = X - px, dy = Y - py, l = fm_sqrtf(dx * dx + dy * dy + 0.01f), nx, ny;
        dx /= l; dy /= l; nx = -dy; ny = dx;
        ht(X - 7 * nx, Y - 7 * ny, X + 7 * nx, Y + 7 * ny, X + 15 * dx, Y + 15 * dy, T_FG); ht(X - 7 * nx, Y - 7 * ny, X + 7 * nx, Y + 7 * ny, X - 9 * dx, Y - 9 * dy, T_FG);
        hd(X + 2 * dx + 3.4f * nx, Y + 2 * dy + 3.4f * ny, 1.8f, k > 0.2f ? T_ACC : T_BG); hd(X + 2 * dx - 3.4f * nx, Y + 2 * dy - 3.4f * ny, 1.8f, k > 0.2f ? T_ACC : T_BG);
        l = 5 + 14 * k + 10 * over(kT); hb(X + 14 * dx, Y + 14 * dy, X + (14 + l) * dx, Y + (14 + l) * dy, 1, T_AC2); hb(X + (14 + l) * dx, Y + (14 + l) * dy, X + (18 + l) * dx + 4 * nx, Y + (18 + l) * dy + 4 * ny, 1, T_AC2); hb(X + (14 + l) * dx, Y + (14 + l) * dy, X + (18 + l) * dx - 4 * nx, Y + (18 + l) * dy - 4 * ny, 1, T_AC2);
    }
}
static void th_smoke(uint32_t v, float k)              /* somebody made of nothing but level cuts; every blow pulls them apart */
{
    static const uint8_t W[2][25] = {{3, 6, 8, 9, 10, 10, 9, 8, 6, 4, 9, 17, 22, 24, 23, 21, 18, 15, 12, 10, 8, 6, 4, 3, 2}, {2, 4, 6, 7, 8, 8, 7, 5, 4, 8, 14, 18, 27, 30, 26, 19, 24, 16, 19, 11, 13, 7, 8, 3, 2}};
    uint32_t j, h, heads = v == 2u ? 2u : v == 4u ? 3u : 1u;
    for (h = 0; h < heads; h++) {
        float cx = heads == 1u ? 0.0f : ((float)h - 0.5f * (float)(heads - 1u)) * 27.0f, sc = heads == 1u ? 1.0f : heads == 2u ? 0.72f : 0.55f;
        for (j = 0; j < 25u; j++) {
            float y = -46.0f + 3.8f * (float)j * (1.0f + 0.08f * kL), t = (float)j / 24.0f, off = (1.2f + 5.5f * t + 3.0f * over(kD)) * fm_sin_turns(0.045f * (float)j - vz.t * 0.22f + 0.31f * (float)h),
                  r = (float)W[v & 1u][j] * sc * (1.0f + 0.10f * over(kT)), tear = k > 0.05f ? (eh(j * 7u + v + (uint32_t)(vz.bt * 2.0f)) - 0.5f) * 26.0f * k * (0.4f + over(kD)) : 0.0f, x = cx * (1.0f - 0.75f * t) + off + tear;
            hb(x - r, y, x + r, y, 2.1f, t > 0.86f ? T_ACC : t > 0.68f ? T_MID : T_FG);
            if (j > 2u && j < 7u) { float e = (0.30f + 0.10f * k) * r; hb(x - e - 1.6f, y, x - e + 1.0f, y, 3.2f, T_BG); hb(x + e - 1.0f, y, x + e + 1.6f, y, 3.2f, T_BG); if (k > 0.35f && j == 5u) { hb(x - e - 1.0f, y, x - e + 0.6f, y, 1.6f, T_ACC); hb(x + e - 0.6f, y, x + e + 1.0f, y, 1.6f, T_ACC); } }      /* where eyes would be */
        }
    }
}
static void th_heart(uint32_t v, float k)              /* taken out, cut in half, hung on threads, and still going */
{
    static const int8_t H[] = {-5, -26, 5, -31, 16, -27, 22, -13, 19, 6, 9, 25, -7, 41, -17, 24, -22, 5, -20, -14, -13, -25};
    float z = 1.0f + 0.10f * k + 0.06f * kL, s0 = hg_s;
    uint32_t j;
    hg_t = 0.03f * wob(0);
    hb(-13, -90, -13, -40, 0.7f, T_MID); hb(5, -90, 5, -48, 0.7f, T_MID); hb(21, -90, 21, -38, 0.7f, T_MID);
    hg_s *= z;
    hb(4, -26, 5, -49, 8, T_FG); hb(-10, -22, -13, -42, 5.6f, T_FG); hb(14, -24, 21, -40, 4.6f, T_FG);      /* its pipes, cut level */
    hb(1, -49, 9, -49, 1.6f, T_BG); hb(5, -46, 5, -34, 2.4f, T_BG); hb(-13, -40, -12, -30, 1.6f, T_BG);
    side_poly(H, 11, hg_x, hg_y, hg_s, hg_t, 1.0f, T_FG);
    for (j = 0; j < 4u; j++) {                        /* ring in ring, as in a tree: how often it has been hurt */
        float q = 0.80f - 0.17f * (float)j - 0.03f * k * (float)j, x = 1.5f * (float)j;
        side_poly(H, 11, gx_(x, 2), gy_(x, 2), hg_s * q, hg_t, 1.0f, T_BG);
        side_poly(H, 11, gx_(x, 2), gy_(x, 2), hg_s * (q - 0.075f - 0.02f * kD), hg_t, 1.0f, j == 3u ? k > 0.2f || (v & 1u) ? T_ACC : T_BG : T_FG);
    }
    for (j = 0; j < (uint32_t)fm_clampf(1.0f + 2.0f * (float)v + 8.0f * over(kD), 0.0f, 9.0f); j++) {      /* DIRT: needles, right through */
        static const float AT_[9] = {0.19f, 0.36f, 0.08f, 0.29f, 0.43f, 0.14f, 0.33f, 0.23f, 0.40f};
        float a = AT_[j], sx = fm_sin_turns(a), sy = -fm_sin_turns(a + 0.25f), l = 44 - 7 * k;
        hb(-sx * l, -sy * l, sx * l, sy * l, 2.6f, T_BG); hb(-sx * l, -sy * l, sx * l, sy * l, 0.9f, T_FG);
    }
    hg_s = s0;
    for (j = 0; j < 3u; j++) { float u = vz.bt * 0.25f + 0.37f * (float)j; u -= fm_floorf(u); hb(-9 + 3.5f * (float)j, 38, -9 + 3.5f * (float)j, 40 + (6 + 9 * eh(j + v)) * u, 1.0f, T_AC2); }      /* straight down */
}
static void th_coffin(uint32_t v, float k)             /* somebody in there; a blow moves the lid */
{
    static const int8_t C[] = {0, -46, 14, -44, 26, -24, 17, 44, 0, 46};
    float op = 26.0f * fm_minf(1.3f, k * 1.2f + 0.9f * over(kT)), x0 = hg_x;
    uint32_t j;
    mpoly(C, 5, hg_x, hg_y, hg_s * 1.06f, 0, T_MID); mpoly(C, 5, hg_x, hg_y, hg_s * 0.96f, 0, T_BG);
    if (op > 3.0f) { skull_at(-7, -14, 1.25f, 1.0f); for (j = 0; j < 4u; j++) hb(-21, 4 + 5.0f * (float)j, -7, 6 + 5.0f * (float)j, 1.8f, T_FG); }
    hg_x += op * hg_s; hg_t = 0.10f * k;
    mpoly(C, 5, hg_x, hg_y, hg_s, hg_t, T_FG); rim(C, 5, 0.86f, 0.9f, T_BG);
    if (kD > 0.1f) for (j = 0; j < (uint32_t)(2.0f + 12.0f * kD); j++) { float X = (eh(j + 2u) - 0.5f) * 26, Y = -30 + 60 * eh(j * 3u + 1u); hb(X, Y, X + 2, Y + 9, 0.9f, T_BG); }      /* DIRT: scratched from inside */
    if (v == 0u || v == 3u) { hb(0, -32, 0, 24, 3, T_BG); hb(-10, -16, 10, -16, 3, T_BG); if (v) { for (j = 0; j < 3u; j++) hb(-8 + 5.0f * (float)j, 8, -6 + 5.0f * (float)j, 26, 0.9f, T_BG); } }      /* a cross; scratches */
    else if (v == 1u) { oculus(0, -18, 10 + 2 * k, 1, k); hb(0, 0, 0, 32, 1.4f, T_BG); hb2(0, 6, 9, 14, 1.4f, T_BG); hb2(0, 14, 8, 22, 1.4f, T_BG); }
    else if (v == 2u) { hd(0, -18, 8, T_BG); hd(3, -20, 7, T_FG); for (j = 0; j < 4u; j++) star(gx_((j & 1u ? 7.0f : -7.0f), 2 + 9.0f * (float)j), gy_((j & 1u ? 7.0f : -7.0f), 2 + 9.0f * (float)j), 3.6f * hg_s, 1.4f * hg_s, 5, 0, T_BG); }
    else { for (j = 0; j < 14u; j++) { float y = -36 + 6.0f * (float)j, w = y < -24 ? 18.0f : 22 - 0.12f * (y + 24); hb(-w, y + 3 * (eh(j) - 0.5f), w, y + 5 * (eh(j + 9u) - 0.5f), 0.9f, T_BG); } ht2(3, -21, 13, -23, 9, -16, T_BG); if (k > 0.2f) hd2(8, -20, 1.8f, T_ACC); }      /* swathed */
    hg_x = x0; hg_t = 0;
}
static void th_bones(uint32_t v, float k, uint32_t t)  /* thrown anew at every blow: read them */
{
    uint32_t j, n = 6u + 2u * v + (uint32_t)(10.0f * over(kD)), h = (uint32_t)hits[t] * 13u + v * 5u;
    float out = (1.0f - 0.55f * k * k) * (1.0f + 0.2f * kL);
    for (j = 0; j < 20u; j++) { float a = (float)j / 20.0f; hb(74 * fm_sin_turns(a), 6 + 38 * fm_sin_turns(a + 0.25f), 74 * fm_sin_turns(a + 0.03f), 6 + 38 * fm_sin_turns(a + 0.28f), 1, k > 0.5f ? T_ACC : T_LOW); }
    for (j = 0; j < n; j++) {
        float a = ((float)j + 0.7f * eh(h + j)) / (float)n, r = (20 + 38 * eh(h + j * 7u + 3u)) * out;
        if (j == 0u) skull_at(r * 0.3f * fm_sin_turns(a), 6 - 26 * k, 1.35f, k);
        else a_bone(r * 1.25f * fm_sin_turns(a), 6 + r * 0.55f * fm_sin_turns(a + 0.25f) - 24 * k * eh(h + j + 40u), eh(h + j * 3u) + 0.7f * k, 8 + 5 * eh(j + v), j & 1u ? T_FG : T_MID);
    }
}
/* THE WHEELS along his spine, from the ground up: the kick, the bass, the percussion, the clap, the acid in his throat, the stab between
 * his eyes, the hat over his head. Each turns with its track, burns when it strikes, and is a mere scar while it is silent */
static void wheels(const body_t *o, float s)
{
    static const uint8_t T[7] = {T_KICK, T_BASS, T_PERC, T_CLAP, T_ACID, T_STAB, T_HAT}, PETAL[7] = {4, 6, 5, 7, 8, 3, 9};
    static const float AT_[5] = {-0.05f, 0.20f, 0.45f, 0.72f, 1.03f};
    uint32_t i, j;
    for (i = 0; i < 7u; i++) {
        int on = playing && cur.t[T[i]].on;
        float l = on ? vz.lv[T[i]] : 0.0f, r = 5.4f * (0.8f + 0.55f * l), x, y, a0 = da.b * (i & 1u ? 0.0625f : -0.0625f);
        if (i < 5u) { x = o->px + (o->nx - o->px) * AT_[i]; y = o->py + (o->ny - o->py) * AT_[i]; }
        else { float up = i == 5u ? 13.0f : 34.0f; x = o->hx + up * 1.15f * s * o->tilt; y = o->hy - up * 1.15f * s; }
        if (i == 6u && l < 0.15f) continue;
        if (i == 5u) { if (l > 0.12f) { disc(x, y, 3.0f + l, T_BG); disc(x, y, 1.6f + 1.2f * l, T_ACC); } continue; }
        if (!on || l < 0.06f) { disc(x, y, 1.6f, on ? T_ACC : T_BG); continue; }
        disc(x, y, r + 1.2f, T_BG);
        for (j = 0; j < PETAL[i]; j++) {              /* scratched petals, no two of a length */
            float a = a0 + (float)j / (float)PETAL[i], q = r * (j & 1u ? 1.15f : 0.9f);
            bar_(x + r * 0.35f * fm_sin_turns(a), y + r * 0.35f * fm_sin_turns(a + 0.25f), x + q * fm_sin_turns(a + 0.03f), y + q * fm_sin_turns(a + 0.28f), 1.5f, l > 0.12f ? T_ACC : T_FG);
        }
        disc(x, y, 1.2f + 1.6f * l, l > 0.6f ? T_FG : T_ACC);
        if (l > 0.35f) for (j = 0; j < 10u; j++) { float a = (float)j / 10.0f + 0.02f, q = r + 3.0f + 12.0f * (1.0f - l); rc((int32_t)(x + q * fm_sin_turns(a)), (int32_t)(y + q * fm_sin_turns(a + 0.25f)), 1, 1, T_ACC); }      /* and a ring of sparks runs out of it */
    }
}

/* ==== HOW IT IS DRAWN. The figures above are only cut out; the picture itself is made here, from how far each point lies from the edge of
 * the cut (sd: inside above nothing, outside below, two to a pixel). The rule: white, one thing on it green or one green line round it, a soft
 * light, and nothing else about: no second white outline, no grain. Left as cut; carved, lines that swell in the light (the masks alone: anywhere else it looked smeared); with the green line;
 * and while a key is held, in six mirrors */
enum { P_CUT, P_WOOD, P_LINE, P_MIRROR };
#define PTOP 30                                      /* the stage: these rows of the screen */
#define PH 134
#define PY (PTOP - vy)                               /* .. and where it begins in the canvas */
static int8_t sd[PH][240] PLAT_POOL __attribute__((aligned(4)));
/* Only where he is, and as far round him as his light goes: bx0..by1, whoever asks for more finds -126. (On the chip the whole stage took 22 ms of
 * a picture's 45.) lim: how far it has to be right, two to a pixel; wood: inside him as well */
static int32_t bx0, bx1, by0, by1;
enum { CB, CL, CD, CA, CR };                           /* the ground, the two dark ones, the green, the red, as they lie in the canvas: what runs from RAM may call nothing */
static __attribute__((noinline)) PLAT_RAM_CODE void far_of(int32_t lim, int wood, const uint16_t *col, const uint16_t *cv, int32_t W, int32_t py)
{
    int32_t x, y, m, v, X0 = 240, X1 = -1, Y0 = PH, Y1 = -1, far = lim / 2 + 2;
    uint16_t bg = col[CB], lo = col[CL], di = col[CD];
    uint32_t bb = bg | (uint32_t)bg << 16;
    for (y = 0; y < PH; y++) {                        /* who stands here; what is dark is behind him: a web, a ring on the ground */
        const uint16_t *p = &cv[(y + py) * W];
        int8_t *r = sd[y];
        int any = 0;
        px2_t *r4 = (px2_t *)(void *)r;
        const px2_t *p2 = (const px2_t *)(const void *)p;
        int pairs = !((uintptr_t)p & 2u);
        ROUND4 for (x = 0; x < 60; x++) r4[x] = 0x82828282u;      /* -126, four at a time */
        for (x = 0; x < 240; x++) {
            uint16_t c;
            if (pairs && !(x & 1)) {                      /* the empty stage, eight by eight, then two by two */
                const px2_t *z = p2 + (x >> 1);
                while (x < 233 && !((z[0] ^ bb) | (z[1] ^ bb) | (z[2] ^ bb) | (z[3] ^ bb))) { z += 4; x += 8; }
                while (x < 240 && *z == bb) { z++; x += 2; }
            }
            if (x >= 240) break;
            c = p[x];
            if (c == bg || c == lo || c == di) continue;
            r[x] = 0;
            if (x < X0) X0 = x;
            if (x > X1) X1 = x;
            any = 1;
        }
        if (any) { if (y < Y0) Y0 = y; Y1 = y; }
    }
    bx0 = X0 - far < 1 ? 1 : X0 - far; bx1 = X1 + far > 238 ? 238 : X1 + far; by0 = Y0 - far < 0 ? 0 : Y0 - far; by1 = Y1 + far > PH - 1 ? PH - 1 : Y1 + far;
    if (Y1 < 0) { bx0 = 1; bx1 = 0; by0 = 1; by1 = 0; return; }
#define MOST(q, w) { v = (q) - (w); if (v > m) m = v; }
#define FAR4 0x82828282u                              /* four of -126: too far off to matter, passed over at once */
    lim = -lim;
    for (y = by0; y <= by1; y++) {
        int8_t *r = sd[y];
        const int8_t *u = y ? sd[y - 1] : 0;
        const px2_t *r4 = (const px2_t *)(const void *)r, *u4 = (const px2_t *)(const void *)u;
        m = r[bx0 - 1];
        for (x = bx0; x <= bx1; x++) {
            if (!(x & 3) && m == -126 && r4[x >> 2] == FAR4 && (!u || (u4[x >> 2] == FAR4 && u[x - 1] == -126 && (x > 235 || u[x + 4] == -126)))) { x += 3; continue; }
            if (!r[x]) { m = 0; continue; }
            m -= 2;
            if (u) { MOST(u[x], 2) MOST(u[x - 1], 3) MOST(u[x + 1], 3) }
            if (m < lim) m = -126;
            r[x] = (int8_t)m;
        }
    }
    for (y = by1; y >= by0; y--) {
        int8_t *r = sd[y];
        const int8_t *u = y < PH - 1 ? sd[y + 1] : 0;
        const px2_t *r4 = (const px2_t *)(const void *)r, *u4 = (const px2_t *)(const void *)u;
        int32_t n = r[bx1 + 1];
        for (x = bx1; x >= bx0; x--) {
            if ((x & 3) == 3 && n == -126 && r4[x >> 2] == FAR4 && (!u || (u4[x >> 2] == FAR4 && (x > 238 || u[x + 1] == -126) && (x < 4 || u[x - 4] == -126)))) { x -= 3; continue; }
            if (!r[x]) { n = 0; continue; }
            m = r[x];
            n -= 2;
            if (n > m) m = n;
            if (u) { MOST(u[x], 2) MOST(u[x - 1], 3) MOST(u[x + 1], 3) }
            if (m < lim) m = -126;
            r[x] = (int8_t)m;
            n = m;
        }
    }
#undef MOST
    if (!wood) return;
#define NEAR(q, w) { v = (q); v = (v > 0 ? v : 0) + (w); if (v < m) m = v; }
    X0 = X0 < 1 ? 1 : X0; X1 = X1 > 238 ? 238 : X1;
    for (y = Y0; y <= Y1; y++) for (x = X0; x <= X1; x++) {
        if (sd[y][x]) continue;
        m = 126;
        NEAR(sd[y][x - 1], 2) if (y) { NEAR(sd[y - 1][x], 2) NEAR(sd[y - 1][x - 1], 3) NEAR(sd[y - 1][x + 1], 3) }
        sd[y][x] = (int8_t)m;
    }
    for (y = Y1; y >= Y0; y--) for (x = X1; x >= X0; x--) {
        if ((m = sd[y][x]) <= 0) continue;
        NEAR(sd[y][x + 1], 2) if (y < PH - 1) { NEAR(sd[y + 1][x], 2) NEAR(sd[y + 1][x - 1], 3) NEAR(sd[y + 1][x + 1], 3) }
        sd[y][x] = (int8_t)m;
    }
#undef NEAR
}
/* THE EMBERS: thrown off the edge of whoever stands there, as many and as fast as he is struck; white, green, then ever darker till they are gone */
#define NEMB 110u
static struct { float x, y, vx, vy, l; } em[NEMB];
static uint32_t em_w;
static void embers(float k)
{
    static float owe, last;
    uint16_t g[8];
    uint32_t i, j;
    float dt = fm_clampf(vz.t - last, 0.0f, 0.05f);
    last = vz.t;
    for (i = 0; i < 8u; i++) g[i] = i < 6u ? blend(T_BG, T_ACC, 0.10f + 0.16f * (float)i) : blend(T_ACC, T_FG, 0.5f * (float)(i - 5u));
    owe += set.motion ? dt * grown * (20.0f + 90.0f * k * k) : 0.0f;
    for (; owe >= 1.0f; owe -= 1.0f) {
        for (j = 0; j < 14u; j++) {
            int32_t x = 4 + (int32_t)sr_(232u), y = 2 + (int32_t)sr_(PH - 4u);
            if (sd[y][x] <= -1 && sd[y][x] >= -4) {
                uint32_t e = em_w++ % NEMB;
                float dx = (float)(sd[y][x - 1] - sd[y][x + 1]), dy = (float)(sd[y - 1][x] - sd[y + 1][x]), v = 7.0f + 26.0f * k;
                em[e].x = (float)x; em[e].y = (float)(y + PTOP);
                em[e].vx = v * 0.5f * dx + (float)sr_(14u) - 7.0f; em[e].vy = v * 0.4f * dy - 8.0f - (float)sr_(12u);
                em[e].l = 0.55f + 0.45f * (float)sr_(100u) / 100.0f;
                break;
            }
        }
    }
    for (i = 0; i < NEMB; i++) if (em[i].l > 0.0f) {
        float a = vz.t * 0.7f + em[i].y * 0.02f;
        int32_t x, y, c;
        em[i].l -= dt * 0.75f;
        em[i].vx += dt * (34.0f * fm_sin_turns(a) - em[i].vx * 1.5f); em[i].vy += dt * (-16.0f - em[i].vy * 1.1f);      /* they rise, and wind */
        em[i].x += em[i].vx * dt; em[i].y += em[i].vy * dt;
        x = (int32_t)em[i].x; y = (int32_t)em[i].y; c = (int32_t)(em[i].l * 8.0f);
        if (em[i].l <= 0.0f || x < 2 || x > 236 || y < PTOP || y > PTOP + PH - 3) continue;
        c = c > 7 ? 7 : c;
        rc(x, y, em[i].l > 0.55f ? 2 : 1, em[i].l > 0.55f ? 2 : 1, g[c]);
    }
}
/* .. and the points themselves (both from RAM: they are most of a picture's time) */
static __attribute__((noinline)) PLAT_RAM_CODE void dots(uint32_t how, int lit, int32_t lim, int32_t ring, int below, int32_t more, const uint16_t *glow, const uint16_t *col, uint16_t *cv, int32_t W, int32_t py)
{
    int32_t x, y;
    uint16_t bg = col[CB], lo = col[CL], di = col[CD], ac = col[CA], rd = col[CR];
    for (y = by0 < 1 ? 1 : by0; y <= by1 && y < PH - 1; y++) {
        uint16_t *p = &cv[(y + py) * W];
        const int8_t *r = sd[y];
        int32_t v = y < PH - 1 - y ? y : PH - 1 - y, edge = v < 22 ? (22 - v) * 3 / 2 : 0;
        for (x = bx0 < 2 ? 2 : bx0; x <= bx1 && x < 238; x++) {
            uint16_t c;
            int32_t d, q;
            if (!(x & 3) && *(const px2_t *)(const void *)(r + x) == FAR4) { x += 3; continue; }
            c = p[x]; d = r[x];
            if (c == lo || c == di) continue;
            if (d >= 0) {                         /* the one who stands there is as he was cut; only a mask is carved: an edge, a gap, and inside it lines that swell where the light falls: from the left above, from below when it is struck */
                if (how != P_WOOD || c == ac || c == rd || d <= 3) continue;
                q = 4 - (r[x - 2] - r[x + 2] + (below ? sd[y + 1][x] - sd[y - 1][x] : sd[y - 1][x] - sd[y + 1][x])) / 2 + more;
                if (d <= 5 || (y * 2 + x + d / 2) % 8 >= (q < 2 ? 2 : q > 7 ? 7 : q)) p[x] = bg;
                continue;
            }
            d = -d;
            if (d > lim) continue;
            if (how == P_LINE && lit && d >= ring && d < ring + 3) { p[x] = ac; continue; }      /* white, and one green line round it, that the sound pushes away */
            q = x < 239 - x ? x : 239 - x;
            q = (d >> 1) + edge + (q < 40 ? (40 - q) / 2 : 0);
            if (q < 64) p[x] = glow[q];
        }
    }
}
static void paint(uint32_t how, float k)               /* the stage lies in the canvas, its first row the canvas's row PY */
{
    int32_t x, y, W = (int32_t)cv_w, ring = 9 + (int32_t)(1.5f * fm_sin_turns(vz.t * 0.5f) + 16.0f * k + 6.0f * over(kT));
    uint16_t bg = IN_CV(T_BG), lo = IN_CV(T_LOW), di = IN_CV(T_DIM), ac = IN_CV(T_ACC), rd = IN_CV(T_AC2);
    uint16_t glow[64];
    int lit = k > 0.35f || grown > 0.15f;            /* the green line is there only at a blow, or when things have begun to grow: at rest all is plain white */
    if (how == P_MIRROR) {                            /* the picture, a colour a number, so that it can be read while it is painted over */
        const uint16_t C[7] = {bg, IN_CV(T_FG), IN_CV(T_MID), lo, di, ac, rd};
        float cs_ = fm_sin_turns(0.25f + 0.02f * vz.t), sn_ = fm_sin_turns(0.02f * vz.t);
        for (y = 0; y < PH; y++) {
            const uint16_t *p = &cv_px[(y + PY) * W];
            for (x = 0; x < 240; x++) { int32_t n = 0; uint16_t c = p[x]; if (c != bg) { n = 6; while (n && C[n] != c) n--; } sd[y][x] = (int8_t)n; }
        }
        for (y = 0; y < 67; y++) {                    /* six mirrors that turn; the four quarters of it are one */
            float b0 = (float)y * 1.1f;
            uint16_t *up = &cv_px[(67 - y + PY) * W], *dn = &cv_px[(67 + y + PY) * W];
            for (x = 0; x < 118; x++) {
                float a = (float)x, b = b0, f = a * 0.8660254f - b * 0.5f;
                int32_t X, Y;
                uint16_t c;
                if (f < 0.0f) { a -= 2.0f * f * 0.8660254f; b += f; }      /* folded over sixty degrees */
                X = 120 + (int32_t)((a * cs_ - b * sn_) * 0.82f); Y = 58 + (int32_t)((a * sn_ + b * cs_) * 0.62f);
                c = X > 0 && X < 239 && Y > 0 && Y < PH - 1 ? C[sd[Y][X]] : bg;
                dn[120 + x] = dn[120 - x] = c;
                up[120 + x] = up[120 - x] = c;
            }
        }
        return;
    }
    {
        float reach = 8.0f + 6.0f * k + 44.0f * grown;
        int32_t lim = 2 * (int32_t)reach + 3;
        const uint16_t col[5] = {bg, lo, di, ac, rd};
        for (x = 0; x < 64; x++) { float u = 1.0f - (float)x / reach; glow[x] = u > 0.0f ? IN_CV(blend(T_BG, T_ACC, u * u * (0.10f + 0.30f * grown + (0.05f + 0.25f * grown) * k))) : bg; }      /* the light that comes off it: green, and out into the dark */
        if (how == P_LINE && lit && ring + 3 > lim) lim = ring + 3;
        if (lim > 126) lim = 126;
        PLAT_FAR(far_of)(lim, how == P_WOOD, col, cv_px, W, (int32_t)PY);
        PLAT_FAR(dots)(how, lit, lim, ring, k > 0.4f, (int32_t)(3.0f * k), glow, col, cv_px, W, (int32_t)PY);
    }
    embers(k);
}

enum { F_BEAST, F_CYC, F_VERMIN, F_MASK, F_FUNGI, F_MOL, F_BONES, F_SHAMAN, F_SKY, F_DRUM, F_DOLL, F_ALTAR, F_CANDLES, F_HAND, F_VEVE, F_SERPENT, F_SMOKE, F_HEART, F_COFFIN, F_THROW, F_POT, F_LINK };
static const uint8_t CAST[NT][16][2] = {
    {{F_DRUM, 0}, {F_BEAST, 1}, {F_BEAST, 2}, {F_ALTAR, 1}, {F_BEAST, 6}, {F_COFFIN, 0}, {F_BEAST, 3}, {F_COFFIN, 1}, {F_HAND, 0}, {F_SMOKE, 0}, {F_BEAST, 9}, {F_BEAST, 11}, {F_SERPENT, 0}, {F_DRUM, 2}, {F_HEART, 1}, {F_BEAST, 15}},
    {{F_CYC, 0}, {F_SERPENT, 2}, {F_BONES, 14}, {F_DOLL, 4}, {F_HAND, 1}, {F_CYC, 1}, {F_HEART, 0}, {F_CYC, 4}, {F_VEVE, 0}, {F_SKY, 1}, {F_CYC, 3}, {F_CYC, 5}, {F_SMOKE, 2}, {F_CANDLES, 0}, {F_COFFIN, 2}, {F_SERPENT, 7}},
    {{F_VERMIN, 3}, {F_VERMIN, 1}, {F_SKY, 0}, {F_SERPENT, 4}, {F_CANDLES, 2}, {F_VERMIN, 0}, {F_HAND, 3}, {F_DOLL, 0}, {F_VERMIN, 7}, {F_VERMIN, 4}, {F_SERPENT, 3}, {F_SKY, 3}, {F_VERMIN, 9}, {F_ALTAR, 0}, {F_DOLL, 2}, {F_VERMIN, 6}},
    {{F_MASK, 0}, {F_DRUM, 1}, {F_COFFIN, 3}, {F_MASK, 3}, {F_DOLL, 1}, {F_ALTAR, 4}, {F_SMOKE, 1}, {F_SERPENT, 1}, {F_MASK, 8}, {F_THROW, 0}, {F_MASK, 6}, {F_HAND, 4}, {F_VEVE, 1}, {F_MASK, 13}, {F_VERMIN, 11}, {F_SKY, 11}},
    {{F_DRUM, 3}, {F_FUNGI, 1}, {F_FUNGI, 2}, {F_FUNGI, 3}, {F_FUNGI, 4}, {F_FUNGI, 5}, {F_FUNGI, 6}, {F_FUNGI, 7}, {F_THROW, 1}, {F_THROW, 2}, {F_SKY, 2}, {F_DOLL, 3}, {F_SMOKE, 3}, {F_CANDLES, 1}, {F_FUNGI, 8}, {F_FUNGI, 10}},
    {{F_MOL, 0}, {F_MOL, 3}, {F_MOL, 2}, {F_POT, 0}, {F_SERPENT, 6}, {F_MOL, 13}, {F_MOL, 7}, {F_MOL, 9}, {F_MOL, 14}, {F_HAND, 2}, {F_MOL, 11}, {F_MOL, 12}, {F_MOL, 4}, {F_CYC, 6}, {F_MOL, 15}, {F_MOL, 5}},
    {{F_BONES, 0}, {F_BONES, 1}, {F_BONES, 2}, {F_BONES, 3}, {F_BONES, 4}, {F_BONES, 5}, {F_BONES, 6}, {F_BONES, 7}, {F_BONES, 8}, {F_BONES, 9}, {F_BONES, 10}, {F_BONES, 11}, {F_BONES, 12}, {F_BONES, 13}, {F_LINK, 0}, {F_SHAMAN, 12}},
    {{F_SKY, 8}, {F_SKY, 5}, {F_ALTAR, 5}, {F_VERMIN, 13}, {F_SMOKE, 4}, {F_SKY, 7}, {F_SKY, 6}, {F_CYC, 2}, {F_VEVE, 4}, {F_COFFIN, 4}, {F_VERMIN, 15}, {F_VEVE, 5}, {F_SKY, 12}, {F_SKY, 13}, {F_CANDLES, 4}, {F_SHAMAN, 11}}};
static const uint8_t HAND_OF[] = {[F_BEAST] = P_CUT, [F_CYC] = P_CUT, [F_VERMIN] = P_CUT, [F_MASK] = P_WOOD, [F_FUNGI] = P_LINE, [F_MOL] = P_LINE, [F_BONES] = P_CUT, [F_SHAMAN] = P_CUT, [F_SKY] = P_CUT,
    [F_DRUM] = P_CUT, [F_DOLL] = P_CUT, [F_ALTAR] = P_CUT, [F_CANDLES] = P_CUT, [F_HAND] = P_LINE, [F_VEVE] = P_CUT, [F_SERPENT] = P_LINE, [F_SMOKE] = P_CUT, [F_HEART] = P_LINE, [F_COFFIN] = P_CUT, [F_THROW] = P_CUT, [F_POT] = P_CUT, [F_LINK] = P_CUT};
static int32_t paint_as = -1;
/* the one of the sound on the stage, on the ground at y. s: its size, 0.5 is usual; k: how hard it has just been struck; hold 0..1: a key is held */
static float cast_x = 120.0f;                          /* the middle of what is before it: the stage's */
static int cast_small;                                 /* one of a company: no web, no sky about it */
static void cast_dance(uint32_t t, uint32_t snd, float x, float y, float s, float k, float hold)
{
    float on[NT], hit[NT], kk_ = da.k, tips = da.tips, mid = cast_small ? y - 128.0f * s : y - 65.0f, q_ = s / 0.49f;
    uint32_t j, f = CAST[t % NT][snd % 16u][0], i = CAST[t % NT][snd % 16u][1], gen = i >> 2;
    int32_t n, dancer_ = f == F_BEAST || f == F_SHAMAN || f == F_LINK;
    body_t o;
    k = fm_maxf(k, 0.6f * hold);
    {                                                 /* the tall ones a little smaller: there is always air about them */
        static const uint8_t FIT[] = {[F_BEAST] = 112, [F_MASK] = 90, [F_VEVE] = 90, [F_SHAMAN] = 88, [F_COFFIN] = 93, [F_HAND] = 95, [F_CYC] = 95, [F_SERPENT] = 95, [F_LINK] = 100};
        if (f < sizeof FIT && FIT[f]) s *= 0.01f * (float)FIT[f];
        if (f == F_BONES && i == 12u) s *= 0.86f;
        if (f == F_BEAST && i == 15u) s *= 0.93f;
        if (!dancer_) mid += 2.0f;
    }
    if (dancer_) {
        for (j = 0; j < NT; j++) { on[j] = da.on[j]; hit[j] = da.hit[j]; da.on[j] = 0.0f; da.hit[j] = 0.0f; }
        da.tips = 0.0f;
        da.on[T_KICK] = t == T_KICK ? 1.5f : 0.45f;    /* he steps a little; the kick stamps */
        da.on[T_BASS] = 0.4f;
        da.on[T_PERC] = t == T_KICK ? 0.45f : 1.0f;    /* the arms */
        if (t != T_KICK) da.hit[t] = k;
        if (hold > da.hit[T_STAB]) da.hit[T_STAB] = hold;
        da.k = t == T_KICK ? k : 0.0f;
        if (set.motion && playing && !cast_small) for (n = kD > 0.3f ? 3 : 2; n >= 1; n--) {      /* where he has just been: his outlines come after him, larger and darker */
            float d = (float)n * (1.0f + 2.0f * hold);
            da.fat = 0.01f;
            dancer(x + 7.0f * d * fm_sin_turns(vz.t * 0.31f + 0.2f * (float)n), y, s * (1.0f + 0.035f * d + 0.03f * k), da.b - 0.16f * d + 32.0f, 0, n > 1 ? T_DIM : T_LOW);
            da.fat = 0.0f;
        }
        if (set.motion && !cast_small && (k > 0.35f || grown > 0.15f)) {      /* his aura: it trembles, and is thrown off him */
            float w = 6.0f + 8.0f * k + 4.0f * over(kT) + 0.8f * fm_sin_turns(vz.t * 1.5f), q = 0.0f;
            da.fat = w; dancer(x + q, y, s, da.b, 0, T_ACC); da.fat = w - 2.2f; dancer(x + q, y, s, da.b, 0, T_BG); da.fat = 0.0f;
        }
        o = dancer(x, y, s, da.b, 0, T_FG);
        hg_x = o.hx; hg_y = o.hy; hg_s = s * 1.15f; hg_t = o.tilt;
        if (f == F_LINK) { sockets(6, -3, 5.4f, k); hb(-9, -9, 9, -9, 3, T_FG); } else if (f == F_BEAST) kin_beast(i, k); else { kin_shaman(i, k); in_hands(i == 12u ? 3u : 1u, &o, s, k); }
        if (!cast_small) wheels(&o, s);
        for (j = 0; j < NT; j++) { da.on[j] = on[j]; da.hit[j] = hit[j]; }
        da.k = kk_; da.tips = tips;
        return;
    }
    hg_x = x; hg_y = mid; hg_t = 0.0f;
    hg_s = s * 2.12f;
    switch (f) {
    case F_CYC: hg_y = mid + 1.0f; hg_s = s * 2.3f; hg_t = 0.05f * fm_sin_turns(da.b * 0.25f); kin_singer(i, k, (uint32_t)(syn_row(t) < 0 ? 0 : syn_row(t))); break;
    case F_VERMIN: {                                     /* at every blow it is somewhere else */
        float jx = 26.0f * (eh((uint32_t)hits[t] % 61u) - 0.5f), jy = 12.0f * (eh((uint32_t)hits[t] % 53u + 7u) - 0.5f);
        if (!cast_small) web(i, 120.0f, 98.0f, 86.0f, k); else { jx *= 0.4f; jy *= 0.4f; }
        hg_x = x + jx; hg_y = mid - 4.0f + jy; hg_t = 0.004f * jx; hg_s = s * 1.85f;
        kin_crawler(i, k);
        break; }
    case F_MASK: {                                    /* the hands come together in front of its face */
        float d = 78.0f - 60.0f * ease3(fm_minf(1.0f, k * 1.25f));
        hg_y = mid + (gen & 1u ? 8.0f : 2.0f); hg_s = s * (gen & 1u ? 2.5f : 2.9f);
        kin_mask(i, k);
        hg_s = s * 1.75f; hg_y = mid + 2.0f;
        palm(1.0f, -d, 8 - 4 * k, 1.0f); palm(-1.0f, d, 8 - 4 * k, 1.0f);
        break; }
    case F_FUNGI: hg_x = cast_x; kin_fungus(i, k); break;
    case F_MOL:                                       /* the sign itself, and what it does to the one who looks */
        formula(i, x, mid, s * 1.9f, cast_small ? 0.0f : k, 0.0f, T_FG, 1);
        break;
    case F_BONES: {
        float gy = y - 1.0f, z = s * 2.1f;
        if (set.motion && k > 0.25f) beast_draw(i, x - 9.0f * k, gy - 5.0f * k, z, 0.0f, T_LOW, T_DIM);      /* where it was */
        beast_draw(i, x, gy, z, k, T_FG, T_MID);
        break; }
    case F_DRUM: th_drum(i, k); break;
    case F_DOLL: hg_y = mid - 2.0f; th_doll(i, k); break;
    case F_ALTAR: th_altar(i, k); break;
    case F_CANDLES: th_candles(i, k); break;
    case F_HAND: th_hand(i, k); break;
    case F_VEVE: hg_s = s * 2.2f; th_veve(i, k); break;
    case F_SERPENT: th_serpent(i, k); break;
    case F_SMOKE: th_smoke(i, k); break;
    case F_HEART: hg_y = mid + 3.0f; th_heart(i, k); break;
    case F_COFFIN: hg_x = cast_x; th_coffin(i, k); break;
    case F_THROW: hg_x = cast_x; th_bones(i, k, t); break;
    case F_POT: if (!cast_small) q_ = 1.0f; steam(cast_x, y - 77.0f * q_, 1.24f * q_, (54.0f + 24.0f * k) * q_); cauldron(cast_x, y - 2.0f * q_, 1.3f * q_); flames(cast_x, y - 2.0f * q_, 1.24f * q_); break;
    default:
        if (!cast_small) sky(i, k);
        hg_s = s * 3.3f * (1.0f + 0.08f * k);
        for (j = 0; j < gen + (kL > 0.3f); j++) {      /* what circles it */
            float r = (25 + 5.0f * (float)j) * (1.0f + 0.25f * kL), a = vz.t * (0.11f - 0.03f * (float)j) + 0.37f * (float)j;
            ho(0, 0, r * 1.25f, r * 0.42f, 20, 0.5f, T_LOW); hd(r * 1.25f * fm_sin_turns(a), r * 0.42f * fm_sin_turns(a + 0.25f), 2.2f, T_FG);
        }
        kin_star(i, k);
        break;
    }
}

/* the same one, small, wherever the whole company is shown: about 170 * s high, its middle at (x, y) */
static void creature(uint32_t t, uint32_t i, float x, float y, float s, float k)
{
    float a = kT, b = kL, c = kD, d = kF, g = grown;
    kT = kL = kD = kF = grown = 0.0f;
    cast_x = x; cast_small = 1;
    cast_dance(t, i, x, y + 80.0f * s, 0.70f * s, k, 0.0f);
    cast_x = 120.0f; cast_small = 0;
    kT = a; kL = b; kD = c; kF = d; grown = g;
}
/* how far the knobs have taken a sound from what it was */
static int mutated(uint32_t t)
{
    uint32_t k, n = t == T_KICK ? 3u : 4u;
    for (k = 0; k < n; k++) if (pj.kb[t][k] != 50u) return 1;
    return pj.mut[t] != 0;
}
