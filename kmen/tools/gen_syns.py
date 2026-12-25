"""gen_syns.py: tools/syns_src.h (as the sounds are written) -> syns_z.h (as they lie in the firmware): each sound its four ways, a bit for every number that is not 0,
and for each of those its place in one table of all the numbers used. Checks itself: the C program lays every sound out again and compares."""
import re, subprocess, tempfile, os
K = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = open(K + '/dsp.h').read()
en = D[D.index('enum { SAW, SQR'):D.index('typedef struct {\n    uint8_t w1, w2, w3, flt;')]; st = D[D.index('typedef struct {\n    uint8_t w1, w2, w3, flt;'):]; st = st[:st.index('} syn_t;')]
st = st.replace('typedef struct {', 'typedef struct {\n    const char *name;', 1) + '    const char *kind;\n} syn_t;\n'
nsnd = re.search(r'#define NSND (\w+)', D + open(K + '/engine.h').read())[1]
C = '#include <stdint.h>\n#include <stdio.h>\n#include <string.h>\n#include <stddef.h>\n#define NSND ' + nsnd + '\n' + en + st + open(K + '/tools/syns_src.h').read() + r"""
int main(void) { for (int r = 0; r < 5; r++) for (unsigned i = 0; i < NSND; i++) { const syn_t *p = &SYNS[r][i]; const uint32_t *w = (const uint32_t *)&p->s2; unsigned n = (offsetof(syn_t, chp) - offsetof(syn_t, s2)) / 4 + 1, k;
 printf("%s|%s|%u %u %u %u|", p->name, p->kind ? p->kind : "", p->w1, p->w2, p->w3, p->flt); for (k = 0; k < n; k++) printf("%08x ", w[k]); puts(""); } }"""
with tempfile.TemporaryDirectory() as t:
    open(t + '/g.c', 'w').write(C); subprocess.run(['cc', '-w', '-o', t + '/g', t + '/g.c'], check=True); L = subprocess.run([t + '/g'], capture_output=True, text=True, check=True).stdout.splitlines()
R = []
for l in L: n, k, w, f = l.split('|'); R.append((n, k, [int(x) for x in w.split()], [int(x, 16) for x in f.split()]))
assert len(R) == 5 * int(nsnd.rstrip('u')); cnt = {}
for _, _, _, f in R:
    for x in f:
        if x: cnt[x] = cnt.get(x, 0) + 1
W = sorted(cnt, key=lambda x: (-cnt[x], x)); at = {x: i for i, x in enumerate(W)}; NF = len(R[0][3]); Z, A = [], []
for _, _, w, f in R:
    A.append(len(Z)); Z += w
    for i in range(0, NF, 8):
        g = f[i:i + 8]; Z.append(sum(1 << j for j, x in enumerate(g) if x))
        for x in g:
            if x: Z += [at[x]] if at[x] < 240 else [240 + (at[x] >> 8), at[x] & 255]
assert len(W) < 16 * 256
def back(q):                                         # the same way syn_get goes
    w = Z[q:q + 4]; q += 4; o = []
    for i in range(NF):
        if not i & 7: m = Z[q]; q += 1
        if m & 1:
            k = Z[q]; q += 1
            if k >= 240: k = (k - 240) << 8 | Z[q]; q += 1
            o.append(W[k])
        else: o.append(0)
        m >>= 1
    return w, o
for (_, _, w, f), a in zip(R, A): assert back(a) == (w, f)
rows = lambda v, n, f: ',\n    '.join(', '.join(f(x) for x in v[i:i + n]) for i in range(0, len(v), n)); q = lambda s: '"' + s + '"' if s else '0'
open(K + '/syns_z.h', 'w').write(f"""/* SPDX-License-Identifier: MPL-2.0 */
/* made by tools/gen_syns.py from tools/syns_src.h: change it there */
#define SYN_NF {NF}u
static const char *const SYN_NAME[5 * NSND] = {{
    {rows([r[0] for r in R], 8, q)}}};
static const char *const SYN_KIND[5 * NSND] = {{
    {rows([r[1] for r in R], 12, q)}}};
static const uint32_t SYN_W[{len(W)}] = {{
    {rows(W, 12, lambda x: f"0x{x:08X}u")}}};
static const uint16_t SYN_AT[5 * NSND] = {{{', '.join(map(str, A))}}};
static const uint8_t SYN_Z[{len(Z)}] = {{
    {rows(Z, 40, str)}}};
""")
print(f'gen_syns: {len(R)} sounds, {len(W)} numbers, {len(Z) + 4 * len(W) + 2 * len(A) + 8 * len(A)} B')
