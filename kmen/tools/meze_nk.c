/* SPDX-License-Identifier: MPL-2.0 */
/* the four new shaping knobs (engine.h nk: BITE, SNAP, SUB, SWELL) at every corner on every sound: bounds, and how much louder than at rest, after the leash.
 * cc -O2 -w -Ibase/include kmen/tools/meze_nk.c -o meze_nk -lm */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define PLAT_POOL
#include "../dsp.h"
int main(void)
{
    static float x[SUB];
    static const char *N[4] = {"BITE", "SNAP", "SUB", "SWELL"};
    int t, s, c, i, bad = 0; float worst = 0;
    for (i = 0; i < (int)RING_N; i++) tape_ring[i] = (int16_t)(9000 * sin(i * .02) + 6000 * sin(i * .11));
    ring_w = RING_N;
    for (t = 1; t < NT; t++) {
        double mean[9] = {0}, hi[9], lo[9];
        for (i = 0; i < 9; i++) hi[i] = -99, lo[i] = 99;
        for (s = 0; s < NSND; s++) {
            double base = 0;
            for (c = 0; c < 9 + 81 * 2; c++) {
                float q[4] = {0}, top = 0; double e = 0; int far_ = c >= 9, r = syn_row(t), w = (c - 9) % 81, n = 0;
                uint8_t kb[4] = {50, 50, 50, 50};
                if (!far_ && c) q[(c - 1) / 2] = c & 1 ? 1 : -1;
                if (far_) { q[0] = w % 3 - 1; q[1] = w / 3 % 3 - 1; q[2] = w / 9 % 3 - 1; q[3] = w / 27 - 1; if (c >= 90) kb[0] = kb[1] = kb[2] = 100; }
                memset(&hh, 0, sizeof hh); memset(&cl, 0, sizeof cl); memset(vc, 0, sizeof vc); memset(nx, 0, sizeof nx); memset(ls_, 0, sizeof ls_);
                if (r >= 0) { nx[r].res = q[0]; nx[r].env = 3.5f * q[1]; nx[r].sub = nx[r].g = q[2]; nx[r].swell = q[3] > 0 ? .164f : 0; nx[r].knock = q[3] < 0 ? 1.6f : 0; }
                for (i = 0; i < 24000; i += (int)SUB) {
                    uint32_t j;
                    if (i % 8000 < (int)SUB) {
                        if (t == T_HAT) { hat_hit(s, kb, 0, 1, 0); if (c) hat_form(q[0], q[1], q[2], q[3]); }
                        else if (t == T_CLAP) { clap_hit(s, kb, 0, 1); if (c) clap_form(q[0], q[1], q[2], q[3]); }
                        else syn_hit(r, s, kb, 0, 1, 0, .35f, 0);
                    }
                    if (t == T_HAT) hat_block(x, SUB, 1); else if (t == T_CLAP) clap_block(x, SUB, 1); else syn_run(&vc[r], x, SUB);
                    leash(t, s, x, SUB, 1, 1);
                    for (j = 0; j < SUB; j++) { float a = fabsf(x[j]); if (!(a <= top)) top = a; e += x[j] * x[j]; n++; }
                }
                e = 10 * log10(e / n + 1e-9);
                if (!c) base = e;
                if (c < 9) { double d = e - base; mean[c] += d / NSND; if (d > hi[c]) hi[c] = d; if (d < lo[c]) lo[c] = d; if (c && (d > 7 || d < -14) && c < 7) printf("  %s %s%c %+.1f\n", snd_name_of(t, s), N[(c - 1) / 2], c & 1 ? '+' : '-', d); }
                else if (e - base > worst) worst = e - base;
                if (!(top < 4.0f)) { if (bad++ < 12) printf("OUT %s c%d %g\n", snd_name_of(t, s), c, top); }
            }
        }
        printf("track %d:", t); for (c = 1; c < 9; c++) printf(" %s%c %+.1f (%+.1f..%+.1f)", N[(c - 1) / 2], c & 1 ? '+' : '-', mean[c], lo[c], hi[c]); printf("\n");
    }
    printf("meze_nk: %d outside, the loudest combination %+.1f dB over rest\n", bad, worst);
    return bad != 0;
}
