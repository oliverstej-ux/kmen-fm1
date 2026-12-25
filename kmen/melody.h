/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN's melodies: sixty-four motifs, eight kinds of eight, always the same under the same number, so a knob can walk through
 * them and come back. Each is one bar, written by hand: a few notes, off the beat, where the kick leaves room, no two with the
 * same rhythm in a kind. compose() makes four bars of it: said, said again with an open end, said again, and answered. What
 * moves for the rest of the night is the sound. Main loop only. */
#define NMOTIF 64u
static const char *const KIND[8] = {"PULSE", "CLIMB", "FALL", "ARCH", "SWING", "CALL", "GALLOP", "SPARSE"};
/* a row: 0..7 a degree, a..h the same struck hard, n the note under home, m the fifth under it; . rest */
static const char MOTIFS[NMOTIF][17] = {
    /* PULSE: one note that insists, and turns at the end */
    "..0a..0a..0a..2b", ".0a0.0a0.0a0.0d0", "..a..0..a..0..b.", "..00..b0..00..h0", ".a.0.a.0.a.0.c.b", "..a0.0a...a0.0ge", ".00a.00a.00a.nna", "..a...a0..a...n0",
    /* CLIMB */
    "..a..2..3..e..7.", ".0.2.e...0.2.4.h", "..02..24..e7..7e", "a..1..2.a..1..e.", "..01.c....01.e..", ".n0..0c..23..4e.", "..a..0.2..a..2.e", "...0..c...e..7..",
    /* FALL */
    "..h..4..c..0....", "..e2.0....e2.0..", ".h.6.e.2.a......", "..c1.0..c1.0..c.", "..e3..c1..b0....", "h..4..2.h..4..a.", "..4.c.b...0.....", "...e..3..c..0..n",
    /* ARCH: up, and back again */
    "..0.2.e...2.0...", ".0.2.4.h.4.2.0..", "..02..e7..h4..20", "..01..c...10....", "...0..3..e..3..0", ".0.1..c..1.0....", "..n0..2c..20..n.", "a..2..4.h..4..2.",
    /* SWING: a pedal, and a note over it */
    "..0c..0c..0e..0c", ".b0..e0..b0..d0.", "..0b.0..0e.0..0b", ".c.0.c.0.e.0.c.0", "..h0..h0..g0..e0", "..0h..0h..0h..0g", "...0.c...0.e....", ".n.a.n.a.n.c.n.b",
    /* CALL: a few words, and silence; in the second bar they come back as an echo */
    "..cc.a..........", "..a..cb.........", ".e.e..3a........", "..h..h.e........", ".abc............", "...e..c..a......", "..aa.aa.b.......", "..n0.c..........",
    /* GALLOP: it runs, and the hard ones draw the tune */
    ".00a.00b.00a.00e", ".a12.a12.a14.a10", "..0a0.0b0.0a0.0c", ".0a..0a..0a..0cb", ".a00.c00.a00.e00", "..0c0a..0c0a..0e", ".h07.h07.g06.e04", ".0na.0na.0nc.0nb",
    /* SPARSE: two or three notes a bar; the echo has room */
    "..a.......e.....", "......a.......h.", "...a.........c..", "..h....e........", ".......a......cb", "......c...a.....", "..a..........n0.", "...e..a........."};
static int32_t deg_fit(int32_t d)                    /* a scale of five notes: the fifth stays the fifth, the octave the octave */
{
    static const int8_t FIVE[7] = {0, 1, 1, 2, 3, 4, 4};
    int32_t n = SCALES[set.scale % NSCALE].n, o = 0;
    if (n == 7) return d;
    while (d < 0) { d += 7; o -= n; }
    while (d >= 7) { d -= 7; o += n; }
    return FIVE[d] + o;
}
/* motif m into bars bars (1 or 4) of sixteen steps */
static void compose(uint32_t m, uint8_t *vel, int8_t *note, uint32_t bars)
{
    static const int8_t OPEN[4] = {4, 2, -1, 1}, ASIDE[4] = {1, -1, 0, 2};      /* how the second bar ends; where the answer stands */
    const char *r = MOTIFS[m % NMOTIF];
    uint32_t kind = m / 8u % 8u, i, b, c = 0, at[16], end;
    int32_t a[16];
    int run;
    for (i = 0; i < 16u; i++) {
        char q = r[i];
        if (q == '.') continue;
        at[c] = i;
        a[c++] = q == 'n' ? -1 : q == 'm' ? -3 : q >= 'a' ? q - 'a' : q - '0';
    }
    run = c >= 7u;                                    /* one that hardly stops: its answer stops, to breathe */
    for (i = 0; i < bars * 16u; i++) vel[i] = 0, note[i] = 0;
    for (b = 0; b < bars; b++) {
        end = c;
        if (b == 3u && run && (m & 1u)) while (end > 3u && at[end - 1u] > 11u) end--;
        for (i = 0; i < end; i++) {
            uint32_t s = b * 16u + at[i];
            int32_t n = a[i];
            if (b == 1u && i + 1u == c) n = n ? n + (n > 4 ? -1 : 1) : OPEN[m & 3u];      /* open: it does not come home */
            if (b == 3u && kind == 5u) n = a[c - 1u - i];                                 /* the call is answered the other way round */
            else if (b == 3u && n > 0 && !run) n += ASIDE[(m + kind) & 3u];
            if (b == 3u && i + 1u == end) n = 0;                                           /* closed: it does */
            vel[s] = (uint8_t)(r[at[i]] >= 'a' && r[at[i]] <= 'h' ? 2 : 1);
            if (i && at[i] - at[i - 1u] <= 2u && kind >= 2u && kind <= 5u && a[i] != a[i - 1u] && (i + m + b) % 3u == 0) vel[s] |= 4u;
            note[s] = (int8_t)deg_fit(n);
        }
    }
    if (bars > 3u && kind == 5u)
        for (i = 0; i < c; i++) if (at[i] + 8u < 16u && !vel[16u + at[i] + 8u]) { vel[16u + at[i] + 8u] = 1; note[16u + at[i] + 8u] = note[at[i]]; }
}
static uint32_t motif_for(uint32_t t, uint32_t style, uint32_t dice)      /* one that suits the track and the style */
{
    static const char *const K[2][4] = {{"5346", "0474", "0615", "6124"}, {"7517", "7075", "7061", "5714"}};      /* the acid's kinds, the stab's */
    return 8u * (uint32_t)(K[t == T_STAB][style & 3u][dice & 3u] - '0') + (dice >> 2 & 7u);
}
