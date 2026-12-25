/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN's grooves: eight ready patterns a track, and the three generators. Main loop only. */
/* a row: x hit, X accent; 0..9 a degree, a..j the same accented, A..J accented with a slide; . rest */
static const char *const PATS[NT][8] = {
    {"X...X...X...X...", "X...X...X...X.x.", "X...X...X..xX...", "X...X...X...X.xx",
     "X..xX...X..xX...", "X.x.X...X.x.X...", "X..x..X...X..x..", "X.......X......."},
    {"..0...0...0...0.", "..00..00..00..00", ".000.000.000.000", "..0...0...0..00.",
     "..0..00...0..02.", ".00..00..00..01.", "0.0.0.0.0.0.0.0.", "..0...0...2...1."},
    {"..X...X...X...X.", "x.X.x.X.x.X.x.X.", "xxXxxxXxxxXxxxXx", "..X...X...X..xXx",
     ".xX..xX..xX..xX.", "X.xX.xX.xX.xX.x.", "..x.X...x.X...x.", "xxxxxxxxxxxxxxxx"},
    {"....X.......X...", "....X.......X..x", "....X..x....X...", "............X...",
     "..x.X.....x.X.x.", "X..X..X...X..X..", "....X.x...x.X...", ".......x.......X"},
    {"0..2..4..2..0.4.", "..0..0..2..0..4.", "4.2.0..4.2.0..2.", ".0.0..2..0.0..4.",
     "0.00.0.22.0.4.0.", "...0..2....0..4.", "7..4..2..0..2.4.", ".22.0..22.0.4..."},
    {"0.0a0.1.0.0b0.3.", "a..0..C..0..b.0.", "0000a000000Ca010", "a.B.0.a.C.0.7.0.",
     "0..a..0..b..0..h", "a0h0a0h0b0h0c0h0", "..0a..0b..0a..0c", "a.......B...0..."},
    {"..0.....0.....0.", "0..0..0..0..0...", "......a.......b.", "..a..a....a..b..",
     "a...............", ".0..2..0..4..2..", "a..a..b...a..c..", "0.4.7.4.0.4.7.4."},
    {"a...............", "a.......b.......", "a...a...a...a...", "a.....b.....a...",
     "..a...a...a...a.", "a.........c.....", "a..a..a..a..a.a.", "h.......a......."},
};
static void pat_load(trk_t *k, uint32_t t, uint32_t p)
{
    const char *s = PATS[t][p & 7u];
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        char c = s[i];
        k->vel[i] = 0;
        k->note[i] = 0;
        if (c == 'x') k->vel[i] = 1;
        else if (c == 'X') k->vel[i] = 2;
        else if (c >= '0' && c <= '9') { k->vel[i] = 1; k->note[i] = (int8_t)(c - '0'); }
        else if (c >= 'a' && c <= 'j') { k->vel[i] = 2; k->note[i] = (int8_t)(c - 'a'); }
        else if (c >= 'A' && c <= 'J') { k->vel[i] = 6; k->note[i] = (int8_t)(c - 'A'); }
    }
    k->len = 16;
    k->pat = (uint8_t)p;
}

static uint32_t rs = 0xBEEF23u;
static uint32_t rnd(uint32_t n)
{
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return (rs >> 8) % n;
}
static int chance(uint32_t pct) { return rnd(100) < pct; }
static uint8_t pick(const char *l)     /* one of a list of sounds, each a digit: 0..9, a..n */
{
    uint32_t n = 0;
    char c;
    while (l[n]) n++;
    c = l[rnd(n)];
    return (uint8_t)(c <= '9' ? c - '0' : c - 'a' + 10);
}

enum { ST_TRIBE, ST_HYPNO, ST_HARD, ST_PSY, NST };          /* | 4: the harder twin */
static const char *const STYLE[2 * NST] = {"TRIBE", "HYPNOTIC", "HARD", "PSY", "TRIBECORE", "MENTAL", "HARDCORE", "DARKPSY"};
static const uint8_t STYLE_BPM[2 * NST] = {155, 148, 172, 142, 168, 160, 195, 156};

static void clear_trk(trk_t *k)
{
    uint32_t i;
    for (i = 0; i < 16u; i++)
        k->vel[i] = 0, k->note[i] = 0;
    k->len = 16;
    k->pat = 8;
}
static void euclid(trk_t *k, uint32_t hitn, uint32_t len, uint32_t rot)   /* hitn hits spread evenly over len steps */
{
    uint32_t i;
    for (i = 0; i < len; i++)
        if (((i + rot) * hitn) % len < hitn)
            k->vel[i] = 1;
    k->len = (uint8_t)len;
}

/* the sounds each style draws from, a row a track */
static const char *const SOUNDS[2 * NST][NT] = {
    {"1122l7", "0267fgi", "01359il", "012579bij", "012689bdhil", "013789ch", "125579fjl", "02459d8hi"},   /* TRIBE */
    {"1137cl", "112689gjn", "02359aehn", "2265bem", "256ad3egkl", "347be8hil", "2345679fgilm", "126479cdhln"},  /* HYPNOTIC */
    {"44567gi", "03459fhk", "1467ck", "1347b8gk", "0347cfim", "0265dgj", "0177echk", "0357bgn"},         /* HARD */
    {"8889k", "88999am", "9903a8elm", "a92e4i", "5cd9f2bekm", "88b9a3jl", "9adf46jm", "1a478f9jl"},     /* PSY */
    {"42c1hj", "05bfaln", "1467bk", "138bchm", "03478bjn", "269bcn", "0717cgn", "0358bin"},             /* TRIBECORE */
    {"3c7l", "3cf5agn", "278cfjn", "4c67en", "37af6gmk", "2bcfehin", "245a7bgm", "15bcefkj"},              /* MENTAL */
    {"aabef5gin", "3bcf5hk", "1c74fjl", "8f8d3kmn", "7f47jk", "26dfgjm", "00e17hi", "5baegin"},                /* HARDCORE */
    {"8c9kg", "8af9clm", "98c6efgj", "ea4cdl", "fcb5a3kmn", "bcf98aknm", "a6f97bkjh", "fabe57jkl"},           /* DARKPSY */
};
static const int8_t HOOK[NST][8] = {{0, 0, 2, 4, 0, 3, 7, 4}, {0, 0, 0, 1, 0, 4, 0, 7}, {0, 0, 1, 0, 7, 2, 0, 5}, {0, 1, 0, 7, 4, 1, 0, 5}};

/* a step with conditions: hit how (1 soft, 2 hard), struck so many times, and when (engine.h WHEN: 4 the first of two rounds,
 * 5 the second, 6 the first of four, 7 the last of four). A bar that says something, a bar that answers */
static void say(trk_t *k, uint32_t i, uint32_t how, uint32_t strikes, uint32_t when) { k->vel[i & 15u] = (uint8_t)(how | (strikes - 1u) << 3 | when << 5); }

/* a new part for track t in a style: always on the beat's grid and in the scale, the rest is dice */
static void gen_trk(trk_t *k, uint32_t t, uint32_t style)
{
    uint32_t i, st = style & 3u, x = style >> 2 & 1u;
    uint8_t on = k->on;
    clear_trk(k);
    k->on = on;
    k->snd = pick(SOUNDS[style & 7u][t]);
    switch (t) {
    case T_KICK:
        for (i = 0; i < 16u; i += 4u)
            k->vel[i] = 2;
        if (st == ST_TRIBE && !x) {           /* the pendulum: a soft kick leaning into beat two or four, often only every other bar */
            if (chance(55)) say(k, chance(60) ? 11 : 3, 1, 1, chance(60) ? 5 : 0);
            if (chance(35)) say(k, 14, 1, 1, 7);
        }
        if (st == ST_TRIBE && x) {            /* the broken beat: a push before two and four */
            k->vel[3] = (uint8_t)chance(70); k->vel[11] = (uint8_t)chance(85); k->vel[14] = 0;
            if (chance(50)) say(k, 15, 1, 2 + rnd(2), 7);                      /* a roll into every fourth bar's end */
        }
        if (st == ST_HYPNO && x && chance(50)) k->vel[10] = 1;
        if (st == ST_HARD) {
            if (chance(60)) k->vel[14] = 1;
            if (chance(x ? 60 : 35)) k->vel[14] = k->vel[15] = 1;
            if (chance(30)) k->vel[7] = 1;
            if (chance(35)) k->note[12] = 2, k->note[14] = 2;
            if (x && chance(35)) k->vel[2] = k->vel[10] = 1;
            if (chance(x ? 70 : 40)) say(k, 14, 2, x ? 3 + rnd(2) : 2, 7);     /* the fourth bar runs */
        }
        break;
    case T_BASS: {
        uint32_t r = rnd(4);
        for (i = 0; i < 16u; i++) {
            uint32_t q = i & 3u;
            int h = st == ST_PSY ? q != 0 : st == ST_HYPNO ? (r == 3 ? q == 2 : q != 0) : st == ST_HARD ? (r & 1u ? q >= 2 : q == 2)
                                : (r == 0 ? q == 2 : r == 1 ? q >= 2 : r == 2 ? q == 2 || i == 15u : q != 0);      /* tribe's last: the gallop, all three between the kicks */
            if (x && st == ST_TRIBE) h = q == 1u || q == 2u;                       /* close behind the kick */
            if (x && st == ST_HYPNO) h = i % 3u == 2u && q;                        /* threes over four */
            if (x && st == ST_HARD) h = i == 6u || i == 14u || ((r & 1u) && i == 10u);   /* the kick is the bass */
            if (x && st == ST_PSY) h = q && !((i >> 2) == 1u + r % 3u && q != 3u);  /* a hole: one beat keeps only its last note */
            if (h) k->vel[i] = st == ST_PSY ? (q == 3 ? 2 : 1) : q == 2 ? 2 : 1;
        }
        if (st == ST_PSY) {                        /* kick-bass-bass-bass: one note, a turn at the end */
            if (chance(55)) k->note[13] = k->note[14] = k->note[15] = HOOK[st][1 + rnd(7)];
            if (x && chance(50)) k->note[7] = 7;
        } else {
            if (st != ST_HYPNO && chance(50)) k->note[14] = (int8_t)(1 + rnd(3)), k->note[15] = k->note[14];
            if (chance(25)) k->note[6] = k->note[7] = 2;
        }
        break; }
    case T_HAT:
        for (i = 0; i < 16u; i++) {
            if ((i & 3u) == 2u) k->vel[i] = 2;
            else if (x) { if (st == ST_HYPNO ? i % 3u == 0u : chance(st == ST_TRIBE ? 85 : st == ST_HARD ? 95 : 25)) k->vel[i] = 1; }
            else if (chance(st == ST_HYPNO ? 55 : st == ST_PSY ? 65 : st == ST_HARD ? 40 : 35)) k->vel[i] = 1;
        }
        break;
    case T_CLAP:
        if (st == ST_TRIBE && chance(60)) {       /* the snare gallops: threes against the kick, answered in the second bar */
            static const uint16_t G[5] = {0x1490, 0x2448, 0x5410, 0x1290, 0x4890};      /* bit i: step i */
            uint32_t g = G[rnd(5)];
            for (i = 0; i < 16u; i++) if (g >> i & 1u) k->vel[i] = i == 4u || i == 12u ? 2 : 1;
            say(k, 14 + rnd(2), 1, 1 + rnd(2), 5);
            break;
        }
        if (chance(80)) k->vel[4] = k->vel[12] = 2;
        else k->vel[12] = 2;
        if (chance(35)) k->vel[7 + 2 * rnd(4)] = 1;
        if (chance(45)) say(k, 14 + rnd(2), 1, 2 + rnd(2), 7);        /* a rattle that closes four bars */
        if (st == ST_HARD && chance(40)) k->vel[15] = 1;
        break;
    case T_PERC: {
        static const uint8_t HN[5] = {5, 7, 5, 3, 6};
        uint32_t len = st == ST_HYPNO || (x && chance(50)) ? 11u + rnd(5) : 16u;
        euclid(k, HN[rnd(5)] + (uint32_t)(x ? 1 : 0), len, rnd(len));
        for (i = 0; i < len; i++) {
            k->note[i] = HOOK[st][rnd(8)];
            if (k->vel[i] && chance(30)) k->vel[i] = 2;
        }
        if (len == 16u) {                          /* question and answer: the end of the figure is not the same twice running */
            uint32_t a = 9u + rnd(3), b = 13u + rnd(3);
            say(k, a, 1, 1, 4); say(k, b, 2, st == ST_TRIBE && chance(50) ? 2 : 1, 5);
        }
        break; }
    case T_ACID: case T_STAB: {                   /* a motif (melody.h), one bar of it; the hypnotic ones a little short, so they drift */
        uint32_t len = st == ST_HYPNO || (t == T_STAB && st == ST_PSY && chance(50)) ? (chance(50) ? 14u : 12u) : 16u;
        compose(motif_for(t, style, rnd(32)), k->vel, k->note, 1);
        if (t == T_STAB) for (i = 0; i < 16u; i++) k->vel[i] &= 3u;
        else if (x) for (i = 0; i < 16u; i++) if (k->vel[i] == 1u && chance(25)) k->vel[i] = 2;
        if (t == T_ACID) for (i = 1; i < 16u; i++) if (k->vel[i]) {      /* the silver box: neighbours slide into one another, now and then a hard one leaps an octave */
            if (k->vel[i - 1u] && k->note[i] != k->note[i - 1u] && chance(45)) k->vel[i] |= 4u;
            if ((k->vel[i] & 3u) == 2u && chance(16)) { k->note[i] = note_fit((int32_t)k->note[i] + SCALES[set.scale % NSCALE].n); k->vel[i] |= (uint8_t)(chance(50) ? 4u : 0u); }
        }
        for (i = 0; i < len; i++) if (k->vel[i]) break;
        if (i == len) k->vel[2] = 2;
        k->len = (uint8_t)len;
        break; }
    default:
        k->vel[0] = 2;
        if (chance(50)) { k->vel[8] = 2; k->note[8] = (int8_t)(chance(50) ? 1 : 4); }
        break;
    }
}

static void gen_scene(scene_t *s, uint32_t style)
{
    uint32_t t, st = style & 3u;
    for (t = 0; t < NT; t++) {
        gen_trk(&s->t[t], t, style);
        s->t[t].on = (uint8_t)(t <= T_HAT);
    }
    s->t[T_CLAP].on = (uint8_t)chance(st == ST_HYPNO ? 35 : 75);
    s->t[T_PERC].on = (uint8_t)chance(st == ST_HARD ? 55 : 85);
    s->t[T_ACID].on = (uint8_t)chance(st == ST_PSY ? 75 : 55);
    s->t[T_STAB].on = (uint8_t)(chance(st == ST_HYPNO ? 90 : 50) || !s->t[T_ACID].on);   /* never without a hook */
    s->t[T_DRONE].on = (uint8_t)chance(st == ST_HYPNO ? 75 : 35);
    s->style = (uint8_t)(style & 7u);
    s->swing = (uint8_t)(st == ST_TRIBE ? 4u + rnd(8) : st == ST_HYPNO ? rnd(6) : 0u);
    s->used = 1;
    s->id = (uint8_t)rnd(256);
}

/* a small change that keeps the part itself: the ear knows it and still hears something new */
static void vary_trk(trk_t *k, uint32_t t, uint32_t style, uint32_t amount)
{
    uint32_t n, i, st = style & 3u;
    if (!k->len) return;
    for (n = 0; n < amount; n++) {
        i = rnd(k->len);
        if (t == T_KICK) {                         /* the four beats stay; the ghosts around them move */
            static const uint8_t GH[5] = {14, 11, 7, 15, 6};
            i = GH[rnd(st == ST_HARD ? 5 : 3)];
            k->vel[i] = k->vel[i] ? 0 : 1;
            if (st == ST_HARD || style >= 4u) k->note[12] = (int8_t)(chance(40) ? 1 + rnd(3) : 0);
        } else if (t == T_BASS) {
            static const int8_t N[6] = {0, 0, 1, 2, 4, 7};
            i = 8u + rnd(8);
            if (i < k->len && k->vel[i]) k->note[i] = N[rnd(6)];
        } else if (t == T_HAT || t == T_CLAP) {
            if (i & 3u) k->vel[i] = k->vel[i] == 1 ? 0 : k->vel[i] ? 2 : 1;
        } else if (t == T_DRONE) {
            k->note[8 % k->len] = HOOK[st][rnd(8)];
            k->vel[8 % k->len] = 2;
        } else if (k->vel[i] && (t == T_ACID || t == T_STAB)) {      /* a melody: one of its notes leans to its neighbour, or goes home */
            int32_t d = k->note[i] + (chance(50) ? 1 : -1) * (1 + (int32_t)rnd(2));
            k->note[i] = (int8_t)(chance(30) || d < 0 ? 0 : d > 9 ? 7 : d);
            if (t == T_ACID && i && chance(35)) k->vel[i] ^= 4u;      /* (a slide comes or goes) */
        } else if (k->vel[i]) {
            k->note[i] = HOOK[st][rnd(8)];
            if (chance(25)) k->vel[i] ^= 4u;
        } else if (chance(60)) {
            k->vel[i] = 1;
            k->note[i] = HOOK[st][rnd(8)];
        }
    }
}

/* fills for one track: the FILL key goes round them */
static void fill_trk(trk_t *k, uint32_t n)
{
    static const uint16_t M[5] = {0x1111, 0x4444, 0x5555, 0xCCCC, 0xFFFF};   /* beats, offbeats, eighths, gallop, all */
    uint32_t i;
    for (i = 0; i < 16u; i++)
        k->vel[i] = (uint8_t)(M[n % 5u] >> i & 1u ? ((i & 3u) == 0 || (i & 3u) == 2u ? 2 : 1) : 0);
    k->len = 16;
    k->pat = 8;
}
