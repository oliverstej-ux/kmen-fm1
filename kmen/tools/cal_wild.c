/* SPDX-License-Identifier: MPL-2.0 */
/* how loud and how sharp (over 1.5 kHz) every sound is with its knobs at rest, as the leash in dsp.h hears it: struck hard, POWER 35, a low and a higher note. wild.h
 * gets from where on the leash holds it: LOUD_ over that, or as far as the track's sounds usually go. cc -O2 -DKM_WILD -I../../base/include cal_wild.c -o cal_wild -lm && ./cal_wild > ../wild.h */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define PLAT_POOL
static const unsigned char WILD_H[8][24], WILD_A[8][24];
#include "../dsp.h"
#define N 26000
static const float G[NT] = {0.98f, 1, 0.80f, 0.85f, 1, 1, 1, 1};      /* the drums come to it at their level in the mix, the voices before it (engine.h, TBUF) */
/* how far over the middle of its track a sound may always go, dB: sharp, loud */
static const float FAR_H[NT] = {4, 2, 2, 2, 2, 1, 2, 2}, FAR_A[NT] = {0, -1, -1, -1, -1, -1, -1, -1};
static void tape_fill(void)
{
    static const uint8_t K[4] = {50, 50, 50, 50};
    static float y[SUB], z[SUB];
    uint32_t i, j;
    for (i = 0; i < RING_N; i += SUB) {
        if (i % 17088u < SUB) { kick_hit(2, K, 0, 1, .35f); syn_hit(3, 1, K, (float)(i / 17088u), 1, 0, .35f, 0); }
        kick_block(y, SUB, .9f); syn_run(&vc[3], z, SUB);
        for (j = 0; j < SUB; j++) tape_ring[i + j] = (int16_t)(clip1((y[j] + z[j] * .5f) * .6f) * 32000.0f);
    }
    ring_w = RING_N;
}
int main(void)
{
    static const uint8_t KB[4] = {50, 50, 50, 50};
    static float x[SUB];
    static double H[NT][NSND], A[NT][NSND], H0[NT][NSND], A0[NT][NSND];      /* .. and of the plain note alone */
    int t, s, w, p, i;
    tape_fill();
    for (t = 0; t < NT; t++) for (s = 0; s < NSND; s++) {
        double h = 0, a = 0;
        for (p = 0; p < 2; p++) {
            float hard = 0.35f, note = p & 1 ? 9.0f : 0.0f;
            memset(&kk, 0, sizeof kk); memset(&hh, 0, sizeof hh); memset(&cl, 0, sizeof cl); memset(vc, 0, sizeof vc); memset(ls_, 0, sizeof ls_); memset(str_buf, 0, sizeof str_buf);
            for (i = 0; i < N; i += (int)SUB) {
                if (i == 0 || i == 4256 * 3 / 32 * 32) { if (t == T_KICK) kick_hit(s, KB, 0, 1, hard); else if (t == T_HAT) hat_hit(s, KB, 0, 1, p & 1); else if (t == T_CLAP) clap_hit(s, KB, 0, 1); else syn_hit(syn_row(t), s, KB, note, 1, 0, hard, 0); }
                beat_ = (float)i / step_fr;
                if (t == T_KICK) kick_block(x, SUB, G[t]); else if (t == T_HAT) hat_block(x, SUB, G[t]); else if (t == T_CLAP) clap_block(x, SUB, G[t]); else syn_run(&vc[syn_row(t)], x, SUB);
                leash_hear(t, x, SUB);
                if (ls_[t].eh > h) h = ls_[t].eh;
                if (ls_[t].ea > a) a = ls_[t].ea;
            }
            if (!p) { H0[t][s] = 10 * log10(h + 1e-9); A0[t][s] = 10 * log10(a + 1e-9); }
        }
        H[t][s] = 10 * log10(h + 1e-9); A[t][s] = 10 * log10(a + 1e-9);
    }
    puts("/* made by tools/cal_wild.c: do not edit. From where on the leash holds a sound, in half decibels below full: what lies over 1.5 kHz; all of it */");
    for (w = 0; w < 2; w++) {
        printf("static const uint8_t %s[NT][NSND] = {\n", w ? "WILD_A" : "WILD_H");
        for (t = 0; t < NT; t++) {
            double m = 0; const double *v = w ? A[t] : H[t];
            for (s = 0; s < NSND; s++) m += v[s] / NSND;
            fprintf(stderr, "%d %s mean %.1f\n", t, w ? "loud" : "sharp", m);
            printf("    {");
            for (s = 0; s < NSND; s++) { double q = fmax(v[s] + (w ? 1.5 : 1.5), m + (w ? FAR_A[t] : FAR_H[t])); if (syn_row(t) >= 0) q = fmax(fmin(q, m + (w ? 2 : 5)), (w ? A0 : H0)[t][s] + 1);      /* (no sound of a track stands far above the others) */
                q = floor(-q * 2); printf("%s%d", s ? ", " : "", (int)(q < 0 ? 0 : q > 255 ? 255 : q)); }
            puts("},");
        }
        puts("};");
    }
    return 0;
}
