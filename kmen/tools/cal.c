/* SPDX-License-Identifier: MPL-2.0 */
/* every sound played alone at its middle setting and measured: levels.h gets the gain that makes a track's sixteen
 * sounds equally loud. cc -O2 -DKM_CAL -I../base/include cal.c -o cal && ./cal > levels.h ; "./cal wav DIR" writes WAVs */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define PLAT_POOL
#include "../dsp.h"
#define N (44100)
static float x[N];
static const uint8_t KB[4] = {50, 50, 50, 50};
static void play(int t, int s)
{
    uint32_t i;
    memset(&kk, 0, sizeof kk); memset(&hh, 0, sizeof hh); memset(&cl, 0, sizeof cl); memset(vc, 0, sizeof vc);
    if (t == T_KICK) kick_hit(s, KB, 0, 1, .35f); else if (t == T_HAT) hat_hit(s, KB, 0, 1, 0);
    else if (t == T_CLAP) clap_hit(s, KB, 0, 1); else syn_hit(syn_row(t), s, KB, 0, 1, 0, .35f, 0);
    for (i = 0; i < N; i += 32) {
        uint32_t k, n = N - i < 32 ? N - i : 32;
        beat_ = (float)i / step_fr;
        if (syn_row(t) >= 0) syn_run(&vc[syn_row(t)], x + i, n);
        else { (void)k; if (t == T_KICK) kick_block(x + i, n, 1.0f); else if (t == T_HAT) hat_block(x + i, n, 1.0f); else clap_block(x + i, n, 1.0f); }
    }
}
/* the tape as a mix would leave it, for the sounds that eat it (GRN): a kick and a saw chord, at the mix's level */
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
int main(int c, char **v)
{
    int t, s, i;
    tape_fill();
    if (c < 3) puts("/* made by tools/cal.c: do not edit */\nstatic const float LEVEL[NT][NSND] = {");
    for (t = 0; t < NT; t++) {
        if (c < 3) printf("    {");
        for (s = 0; s < NSND; s++) {
            /* loudness: the loudest 60 ms, its deep bass counted less, as the ear does; the peak capped */
            double hp = 0, best = 0, pk = 0, e = 0; static float w[N];
            play(t, s);
            for (i = 0; i < N; i++) { hp += (x[i] - hp) * (t == T_KICK || t == T_BASS ? .004 : .02); w[i] = (float)(x[i] - .8 * hp); if (fabs(x[i]) > pk) pk = fabs(x[i]); if (!isfinite(x[i])) { fprintf(stderr, "NaN %d %d\n", t, s); return 1; } }
            for (i = 0; i < N; i++) { e += w[i] * w[i]; if (i >= 2646) e -= w[i - 2646] * w[i - 2646]; if (e > best) best = e; }
            best = sqrt(best / 2646);
            { double tgt = t == T_KICK ? .50 : t == T_HAT ? .16 : t == T_CLAP ? .22 : .28, g = tgt / (best + 1e-9), cap = 1.0 / (pk + 1e-9);
              if (g > cap) g = cap;
              if (c < 3) printf("%s%.3ff", s ? ", " : "", g);
              else fprintf(stderr, "%s %-9s rms %.3f peak %.2f gain %.2f%s\n", (const char *[]){"KICK","BASS","HAT ","CLAP","PERC","ACID","STAB","DRON"}[t], snd_name_of(t, s), best, pk, g, g == cap ? " (peak)" : ""); }
        }
        if (c < 3) puts("},");
    }
    if (c < 3) puts("};");
    return 0;
}
