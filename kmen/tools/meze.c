/* SPDX-License-Identifier: MPL-2.0 */
/* every sound at every corner of its four knobs, from low to high notes, struck hard: nothing may grow past bounds or
 * stop being a number. cc -O2 -Ibase/include kmen/tools/meze.c -o meze && ./meze : one line, and 0 when all is well */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define PLAT_POOL
#include "../dsp.h"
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
int main(void)
{
    static const float NOTE[5] = {-24, 0, 7, 24, 35};
    static float x[SUB];
    float worst = 0.0f;
    int bad = 0, t, s, c, k, i;
    tape_fill();
    for (t = 0; t < NT; t++) for (s = 0; s < NSND; s++) for (c = 0; c < 16; c++) for (k = 0; k < 5; k++) {
        uint8_t kb[4] = {c & 1 ? 100 : 0, c & 2 ? 100 : 0, c & 4 ? 100 : 0, c & 8 ? 100 : 0};
        float top = 0.0f;
        memset(&kk, 0, sizeof kk); memset(&hh, 0, sizeof hh); memset(&cl, 0, sizeof cl); memset(vc, 0, sizeof vc);
        for (i = 0; i < 14000; i += (int)SUB) {
            uint32_t j, n = i & 32 ? SUB : 1u + (uint32_t)(i / 32) % SUB;      /* (short pieces too) */
            if (i == 0 || i == 8000) {
                if (t == T_KICK) kick_hit(s, kb, NOTE[k], 1, 1); else if (t == T_HAT) hat_hit(s, kb, NOTE[k], 1, i == 0);
                else if (t == T_CLAP) clap_hit(s, kb, NOTE[k], 1); else syn_hit(syn_row(t), s, kb, NOTE[k], 1, i != 0, 1, 0);
            }
            if (t == T_KICK) kick_block(x, n, 1); else if (t == T_HAT) hat_block(x, n, 1); else if (t == T_CLAP) clap_block(x, n, 1); else syn_run(&vc[syn_row(t)], x, n);
            for (j = 0; j < n; j++) { float a = fabsf(x[j]); if (!(a <= top)) top = a; }
        }
        if (top > worst) worst = top;
        if (!(top < 6.0f)) { if (bad++ < 12) printf("%s, knobs %d %d %d %d, note %+.0f: %g\n", snd_name_of(t, s), kb[0], kb[1], kb[2], kb[3], NOTE[k], top); }
    }
    printf("meze: %d outside, the loudest %.2f\n", bad, worst);
    return bad != 0;
}
