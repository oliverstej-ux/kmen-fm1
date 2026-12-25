/* SPDX-License-Identifier: MPL-2.0 */
/* a note that slides, or a held one struck again, while its sound has just been changed for another: every sound of a track into every other. Nothing may be read
 * from outside a table, grow past bounds or stop being a number. cc -O1 -fsanitize=address,undefined -fno-sanitize=shift-base -Ibase/include kmen/tools/prechod.c -o prechod -lm && ./prechod */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define PLAT_POOL
#include "../dsp.h"
int main(void)
{
    static const uint8_t KB[2][4] = {{50, 50, 50, 50}, {100, 100, 100, 100}};
    static float x[SUB];
    int t, a, b, q, i, j, bad = 0;
    float worst = 0.0f;
    for (i = 0; i < (int)RING_N; i++) tape_ring[i] = (int16_t)(12000.0f * fm_sin_turns((float)(i % 441) / 441.0f));
    ring_w = RING_N;
    for (t = 0; t < NT; t++) if (syn_row(t) >= 0) for (a = 0; a < NSND; a++) for (b = 0; b < NSND; b++) for (q = 0; q < 4; q++) {
        voice_t *v = &vc[syn_row(t)];
        float top = 0.0f;
        memset(vc, 0, sizeof vc);
        syn_hit((uint32_t)syn_row(t), (uint32_t)a, KB[q & 1], 0, 1, 0, .35f, 0);
        for (i = 0; i < 1600 + 2400; i += (int)SUB) {
            if (i == 1600) syn_hit((uint32_t)syn_row(t), (uint32_t)b, KB[q & 1], 7, 1, q >> 1, .35f, 0);
            syn_run(v, x, SUB);
            for (j = 0; j < (int)SUB; j++) { float y = fabsf(x[j]); if (!(y <= top)) top = y; }
        }
        if (top > worst) worst = top;
        if (!(top < 6.0f) && bad++ < 12) printf("%s > %s, slide %d: %g\n", snd_name_of(t, a), snd_name_of(t, b), q >> 1, top);
    }
    printf("prechod: %d outside, the loudest %.2f\n", bad, worst);
    return bad != 0;
}
