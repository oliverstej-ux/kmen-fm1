/* SPDX-License-Identifier: MPL-2.0 */
/* how much louder DIRT makes each sound, from the middle to all the way right (BS.1770 weighting, the loudest 0.3 s): dirt.h takes nine tenths of it off.
 * echo 'static const uint8_t LOUDER[NT][NSND];' > /tmp/x/dirt.h ; cc -O2 -Ibase/include kmen/tools/cal_dirt.c -o cal_dirt -lm && ./cal_dirt > dirt.h
 * ./cal_dirt check : with the table in use, what is left at 75 and at 100, in decibels */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define PLAT_POOL
#include "../dsp.h"
#define N 44100
static float x[N];
static void play(int t, int s, const uint8_t *KB)
{
    uint32_t i;
    memset(&kk, 0, sizeof kk); memset(&hh, 0, sizeof hh); memset(&cl, 0, sizeof cl); memset(vc, 0, sizeof vc);
    for (i = 0; i < 5; i++) live_t[i] = -1;
    for (i = 0; i < N; i += 32) {
        uint32_t n = N - i < 32 ? N - i : 32;
        if (i == 0 || i == 20672) { if (t == T_KICK) kick_hit(s, KB, 0, 1, .35f); else if (t == T_HAT) hat_hit(s, KB, 0, 1, 0); else if (t == T_CLAP) clap_hit(s, KB, 0, 1); else syn_hit(syn_row(t), s, KB, 0, 1, 0, .35f, 0); }
        beat_ = (float)i / step_fr;
        if (syn_row(t) >= 0) syn_run(&vc[syn_row(t)], x + i, n); else if (t == T_KICK) kick_block(x + i, n, 1); else if (t == T_HAT) hat_block(x + i, n, 1); else clap_block(x + i, n, 1);
    }
}
static double loud(void)
{
    double s1 = 0, s2 = 0, t1 = 0, t2 = 0, e = 0, best = 0; static double w[N]; int i;
    for (i = 0; i < N; i++) {
        double v = x[i], y = 1.5308412300498355 * v + s1, z;
        s1 = -2.6509799951536985 * v + 1.6636551132560204 * y + s2; s2 = 1.1690790799210682 * v - .7125954280732254 * y;
        z = .9995600645425144 * y + t1; t1 = -1.9991201290850289 * y + 1.9891696736297957 * z + t2; t2 = .9995600645425144 * y - .9891990357870394 * z;
        w[i] = z * z; e += w[i]; if (i >= 13230) e -= w[i - 13230]; if (e > best) best = e;
    }
    return 10 * log10(best / 13230 + 1e-9);
}
static void tape_fill(void)
{
    static const uint8_t K[4] = {50, 50, 50, 50}; static float y[SUB], z[SUB]; uint32_t i, j;
    for (i = 0; i < RING_N; i += SUB) {
        if (i % 17088u < SUB) { kick_hit(2, K, 0, 1, .35f); syn_hit(3, 1, K, (float)(i / 17088u), 1, 0, .35f, 0); }
        kick_block(y, SUB, .9f); syn_run(&vc[3], z, SUB);
        for (j = 0; j < SUB; j++) tape_ring[i + j] = (int16_t)(clip1((y[j] + z[j] * .5f) * .6f) * 32000.0f);
    }
    ring_w = RING_N;
}
int main(int c, char **v)
{
    int t, s; double worst = 0, w75 = 0; tape_fill(); (void)v;
    if (c < 2) puts("/* made by tools/cal_dirt.c: do not edit. In quarters of a decibel */\nstatic const uint8_t LOUDER[NT][NSND] = {");
    for (t = 0; t < NT; t++) {
        if (c < 2) printf("    {");
        for (s = 0; s < NSND; s++) {
            uint8_t a[4] = {50, 50, 50, 50}, b[4] = {50, 50, 100, 50}, m[4] = {50, 50, 75, 50}; double l, h, q;
            play(t, s, a); l = loud(); play(t, s, b); h = loud() - l; play(t, s, m); q = loud() - l;
            if (c < 2) printf("%s%d", s ? ", " : "", h > 0 ? (int)(h * .9 * 4 + .5) : 0);
            else { if (h > worst) worst = h; if (q > w75) w75 = q; if (h > 2.5 || q > 2.5) printf("%s %.1f %.1f\n", snd_name_of(t, s), q, h); }
        }
        if (c < 2) puts("},");
    }
    if (c < 2) puts("};"); else printf("at 75: %.1f dB at most, at 100: %.1f\n", w75, worst);
    return 0;
}
