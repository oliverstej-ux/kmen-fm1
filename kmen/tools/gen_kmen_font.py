#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""KMEN's own lettering, drawn here and nowhere else: every letter is cut from blades and sickles, as the name on the intro.

    python3 gen_kmen_font.py OUT.h

Stems are blades, broad at the head and narrower at the foot; what is round in other faces is a sickle, thick at the belly and
sharp where it ends; O is an eye stood upright and 0 has its slit. Two drawings: CUT, for MEDIUM and LARGE, with the taper and the
points, and SMALL, plainer, heavier and wider open, laid out on the pixels of a capital nine high.

Standard library only. Output: KF_XS (line 13, capital 9), KF_B (line 17, capital 13), KF_L (line 31, capital 24) as
felucca_font_t, but each bitmap is only its lit box (kv_text in fast.h reads it, the base's cv_text cannot): left, top, rows, bytes a
row, then 4 bits a pixel, high nibble first, rows top to bottom; the full box starts FONT_PAD left of the pen.
ASCII 32-95; the text engine folds lower case to capitals by itself."""
import sys

PAD = 2
SS = 10                                  # samples a pixel, each way
FIRST, LAST = 32, 95


# ------------------------------------------------------------------ shapes ---
def bez(p0, p1, p2, p3, n=14):
    out = []
    for i in range(n + 1):
        u = i / n
        v = 1 - u
        out.append(tuple(v * v * v * a + 3 * v * v * u * b + 3 * v * u * u * c + u * u * u * d for a, b, c, d in zip(p0, p1, p2, p3)))
    return out


def bow(x, y0, y1, bx, t0, t1, w, full=0.10):
    """a sickle: from (x, y0) to (x, y1), its belly reaching bx; t0, t1 how thick at the ends (downwards / upwards), w at the belly"""
    d, h = (bx - x) / 0.75, y1 - y0
    s = 1 if bx > x else -1
    di = (bx - s * w - x) / 0.75
    a, b = y0 + t0, y1 - t1
    o = bez((x, y0), (x + d, y0 + full * h), (x + d, y1 - full * h), (x, y1))
    i = bez((x, a), (x + di, a + full * (b - a)), (x + di, b - full * (b - a)), (x, b))
    return o + i[::-1]


def seg(x0, y0, x1, y1, w0, w1=None):
    """a straight stroke; steep: its width is measured across, flat: up and down, so its ends lie clean on the line"""
    w1 = w0 if w1 is None else w1
    if abs(y1 - y0) >= abs(x1 - x0):
        return [(x0 - w0 / 2, y0), (x0 + w0 / 2, y0), (x1 + w1 / 2, y1), (x1 - w1 / 2, y1)]
    return [(x0, y0 - w0 / 2), (x1, y1 - w1 / 2), (x1, y1 + w1 / 2), (x0, y0 + w0 / 2)]


# --------------------------------------------------- CUT: MEDIUM and LARGE ---
class Cut:
    """H the capital, S a stem's head, E its foot, T a bar where it starts, t where it ends, W the width of H, N; drop: how far
    the last stem's point falls under the line"""
    def __init__(self, H, W, S, E, T, t, drop, space, flick=0.0):
        self.__dict__.update(locals())

    # stems: the outer edge stands straight, the inner one tapers
    def L(self, x=0.0, y0=0.0, y1=None, k=1.0):
        y1 = self.H if y1 is None else y1
        f = self.flick * self.S          # the head of the blade: a small tooth to the left, where the knife went in
        return [(x - f, y0), (x + self.S * k, y0), (x + self.E * k, y1), (x, y1), (x, y0 + f * 1.6)]

    def R(self, x, y0=0.0, y1=None, point=True):
        y1 = self.H if y1 is None else y1
        if point and self.drop:
            return [(x - self.S, y0), (x, y0), (x, y1 + self.drop), (x - self.E, y1 - self.drop * 0.6)]
        return [(x - self.S, y0), (x, y0), (x, y1), (x - self.E, y1)]

    def bar(self, x0, x1, y, up=0.0, k=1.0):
        """a bar whose top (up 0) or foot (up 1) or middle (.5) lies at y; it thins to the right, and its end is cut aslant"""
        a, b = self.T * k, self.t * k
        c = b * 0.5
        return [(x0, y - a * up), (x1, y - b * up), (x1 - c, y - b * up + b), (x0, y - a * up + a)]

    def glyph(self, ch):
        H, W, S, E, T, t, L, R, bar = self.H, self.W, self.S, self.E, self.T, self.t, self.L, self.R, self.bar
        m = H * 0.5
        c = S * 0.5
        if ch == "A":
            w = W * 1.06
            return [[(w / 2 - S * .35, 0), (w / 2 + S * .5, 0), (E, H), (0, H)][0:4],
                    [(w / 2 - S * .5, 0), (w / 2 + S * .35, 0), (w, H + self.drop * .6), (w - S * 1.05, H - self.drop * .3)],
                    [(w * .2, H * .64), (w * .82, H * .64), (w * .84, H * .64 + t * 1.1), (w * .18, H * .64 + T * .85)]], w
        if ch == "B":
            j = H * .46
            return [L(), bow(S * .4, 0, j + t * .6, W * .92, T, t, S * .92), bow(S * .4, j - t * .4, H, W, t, T, S)], W
        if ch == "C":
            w = W * .95
            x = w * .60
            return [bow(x, 0, H, 0, T * .9, T * .9, S * 1.05), self.horn(x, w, 0, H * .23), self.horn(x, w, H, H * .77)], w
        if ch == "D":
            return [L(), bow(S * .3, 0, H, W, T, T, S)], W
        if ch == "E":
            w = W * .84
            return [L(), bar(c, w, 0), bar(c, w * .86, m - T * .1, .5), bar(c, w * 1.02, H, 1)], w
        if ch == "F":
            w = W * .82
            return [L(y1=H + self.drop * .8), bar(c, w, 0), bar(c, w * .86, m, .5)], w
        if ch == "G":
            w = W * 1.0
            x = w * .58
            return [bow(x, 0, H, 0, T * .9, T * .9, S * 1.05), self.horn(x, w * .97, 0, H * .22),
                    [(w - S, H * .53), (w, H * .53), (w, H * .93), (x, H), (x, H - T), (w - S, H * .84)], [(w * .52, H * .53), (w, H * .53), (w, H * .53 + T * .8), (w * .60, H * .53 + T * .8)]], w
        if ch == "H":
            return [L(), R(W), [(c, m - T / 2), (W - c, m - T / 2), (W - c, m + T / 2), (c, m + T / 2)]], W
        if ch == "I":
            return [L(y1=H, k=1.04)], S * 1.04
        if ch == "J":
            w = W * .74
            return [[(w - S, 0), (w, 0), (w, H * .72), (w - S * .98, H * .74)], self.arc([(w, H * .70), (w, H * .93), (w * .66, H), (0, H)], [(w - S, H * .70), (w - S, H * .84), (w * .5, H - T * .95), (0, H - t * .6)])], w
        if ch == "K":
            w = W * 1.02
            return [L(), [(w - S * 1.05, 0), (w, 0), (S * .95, H * .60), (S * .6, H * .46)],
                    [(w * .34, H * .40), (w * .34 + S * .75, H * .30), (w * 1.02, H + self.drop), (w - S * 1.05, H)]], w
        if ch == "L":
            w = W * .80
            return [L(), bar(c, w, H, 1, 1.05)], w
        if ch == "M":
            w = W * 1.34
            y = H * .72
            return [L(k=.95), R(w), [(0, 0), (S * 1.02, 0), (w / 2 + S * .22, y), (w / 2 - S * .30, y)],
                    [(w - S * 1.02, 0), (w, 0), (w / 2 + S * .30, y), (w / 2 - S * .22, y)]], w
        if ch == "N":
            w = W * 1.04
            return [L(k=.92), [(w - S * .92, 0), (w, 0), (w, H), (w - E * .8, H)], [(0, 0), (S * 1.05, 0), (w, H + self.drop * .8), (w - S * .9, H * .98)]], w
        if ch == "O":
            w = W * 1.02
            return [bow(w / 2, 0, H, 0, T, T, S), bow(w / 2, 0, H, w, T, T, S)], w
        if ch == "P":
            return [L(y1=H + self.drop * .5), bow(S * .4, 0, H * .60, W * .98, T, T * .9, S)], W * .98
        if ch == "Q":
            w = W * 1.02
            return [bow(w / 2, 0, H, 0, T, T, S), bow(w / 2, 0, H, w, T, T, S), [(w * .48, H * .66), (w * .48 + S * .8, H * .62), (w * 1.06, H + max(1.0, self.drop)), (w * .80, H)]], w * 1.04
        if ch == "R":
            w = W * 1.0
            return [L(), bow(S * .4, 0, H * .56, w * .96, T, T * .9, S), [(w * .32, H * .5), (w * .32 + S * 1.0, H * .5), (w * 1.02, H + self.drop), (w - S * 1.0, H)]], w
        if ch == "S":
            return self.ess(W * .96)
        if ch == "T":
            w = W * .94
            return [[(w / 2 - S / 2, 0), (w / 2 + S / 2, 0), (w / 2 + E * .4, H + self.drop), (w / 2 - S * .42, H)], [(0, 0), (w, 0), (w - t * .4, T), (t * .4, T)]], w
        if ch == "U":
            b = H * .68
            return [[(0, 0), (S, 0), (S, b), (0, b)], [(W - S, 0), (W, 0), (W, b), (W - S, b)],
                    self.arc([(0, b - .02), (0, H * .95), (W * .28, H), (W / 2, H)], [(S, b - .02), (S, H * .86), (W * .36, H - T), (W / 2, H - T)]),
                    self.arc([(W, b - .02), (W, H * .95), (W * .72, H), (W / 2, H)], [(W - S, b - .02), (W - S, H * .86), (W * .64, H - T), (W / 2, H - T)])], W
        if ch == "V":
            w = W * 1.04
            y = H + self.drop * .8
            return [[(0, 0), (S * 1.08, 0), (w / 2 + S * .42, y), (w / 2 - S * .3, y)], [(w - S * .95, 0), (w, 0), (w / 2 + S * .3, y), (w / 2 - S * .42, y)]], w
        if ch == "W":
            w = W * 1.48
            y = H + self.drop * .5
            a, b = w * .28, w * .72
            return [[(0, 0), (S, 0), (a + S * .36, y), (a - S * .36, y)], [(w - S * .92, 0), (w, 0), (b + S * .36, y), (b - S * .36, y)],
                    [(w / 2 - S * .34, H * .22), (w / 2 + S * .34, H * .22), (a + S * .36, y), (a - S * .36, y)], [(w / 2 - S * .34, H * .22), (w / 2 + S * .34, H * .22), (b + S * .36, y), (b - S * .36, y)]], w
        if ch == "X":
            w = W * 1.02
            return [[(0, 0), (S * 1.12, 0), (w * 1.0, H + self.drop * .7), (w - S * 1.12, H)], [(w - S * .95, 0), (w, 0), (S * .85, H), (0, H)]], w
        if ch == "Y":
            w = W * 1.0
            return [[(0, 0), (S * 1.1, 0), (w / 2 + S * .4, H * .58), (w / 2 - S * .5, H * .58)], [(w - S * .98, 0), (w, 0), (w / 2 + S * .5, H * .58), (w / 2 - S * .4, H * .58)],
                    [(w / 2 - S / 2, H * .48), (w / 2 + S / 2, H * .48), (w / 2 + E * .4, H + self.drop), (w / 2 - S * .45, H)]], w
        if ch == "Z":
            w = W * .92
            return [[(0, 0), (w, 0), (w, T * .9), (t * .4, T)], [(w - S * 1.15, T * .5), (w, 0), (w, T * .9), (S * 1.15, H - T * .5), (0, H), (0, H - T * .9)], bar(0, w * 1.02, H, 1, 1.05)], w
        return self.figure(ch)

    def horn(self, x0, x1, y0, y1):
        """what a C ends in: from the bow's thick end out to a cut tip"""
        s = 1 if y1 > y0 else -1
        T, S = self.T, self.S
        return [(x0 - .3, y0), (x1 - S * .55, y0 + s * self.H * .035), (x1, y1 - s * self.H * .03), (x1 - S * .75, y1), (x1 - S * 1.05, y0 + s * T * 1.15), (x0 - .3, y0 + s * T * .9)]

    @staticmethod
    def arc(o, i):
        return bez(*o) + bez(*i)[::-1]

    def ess(self, w):
        H, S, T, t = self.H, self.S, self.T, self.t
        x = w * .52
        m = H * .5
        return [bow(x, 0, m + T * .55, 0, T * .95, T, S * .98), bow(x * .95, m - T * .55, H, w, T, T * .95, S * .98),
                [(x - .3, 0), (w * .90, H * .02), (w * .96, H * .19), (w * .96 - S * .7, H * .20), (x - .3, T * .95)],
                [(x + .3, H), (w * .06, H * .98), (0, H * .80), (S * .7, H * .79), (x + .3, H - T * .95)],
                [(w * .3, m - T * .62), (w * .60, m - T * .45), (w * .7, m + T * .62), (w * .4, m + T * .45)]], w

    # figures: all of one width
    def figure(self, ch):
        H, S, E, T, t = self.H, self.S, self.E, self.T, self.t
        w = self.W * .94
        m = H * .5
        x = w / 2
        if ch == "0":
            return [bow(x, 0, H, 0, T, T, S * .96), bow(x, 0, H, w, T, T, S * .96), [(x, H * .30), (x + S * .30, m), (x, H * .70), (x - S * .30, m)]], w
        if ch == "1":
            o = w * .56
            return [[(o - S * .42, 0), (o + S * .58, 0), (o + S * .5, H), (o - S * .42, H)], [(o + S * .3, 0), (o + S * .3, H * .13), (w * .02, H * .27), (w * .02, H * .20)], [(w * .10, H - T * .85), (w * .96, H - T * .85), (w * .96, H), (w * .10, H)]], w
        if ch == "2":
            return [self.arc([(0, H * .25), (w * .02, -H * .07), (w, -H * .10), (w, H * .27)], [(S * .85, H * .26), (S * 1.0, H * .07), (w - S, H * .06), (w - S, H * .28)]),
                    self.arc([(w, H * .26), (w, H * .46), (w * .52, H * .62), (S * 1.2, H - T * .6)], [(w - S, H * .26), (w - S, H * .44), (w * .22, H * .62), (0, H - T * .4)]),
                    [(0, H - T * .95), (w, H - T * .95), (w * 1.0, H), (0, H)]], w
        if ch == "3":
            return [bow(w * .40, 0, m + T * .5, w * .95, T * .95, T * .9, S * .95), bow(w * .40, m - T * .5, H, w, T * .9, T * .95, S),
                    [(w * .42, 0), (w * .42, T * .95), (S * .6, H * .20), (0, H * .17), (w * .12, H * .02)], [(w * .42, H), (w * .42, H - T * .95), (S * .6, H * .80), (0, H * .83), (w * .12, H * .98)]], w
        if ch == "4":
            o = w * .80
            return [[(o - S * .92, 0), (o, 0), (o, H + self.drop), (o - E, H)], [(o - S * .9, 0), (o - S * .1, 0), (S * .55, H * .68), (0, H * .68), (0, H * .60)], [(0, H * .62), (w * 1.03, H * .62), (w, H * .62 + T * .95), (0, H * .62 + T * .95)]], w
        if ch == "5":
            return [[(w * .06, 0), (w * .06 + S * .85, 0), (w * .05 + S * .62, m), (w * .02, m)], [(w * .06, 0), (w * .96, 0), (w * .90, T), (w * .06, T)],
                    bow(w * .38, H * .38, H, w, T * .95, T * .95, S), [(w * .02, H * .42), (w * .40, H * .38), (w * .40, H * .38 + T * .95), (w * .02, m)], [(w * .40, H), (w * .40, H - T * .95), (S * .6, H * .81), (0, H * .84), (w * .10, H * .98)]], w
        if ch in "69":
            p = [bow(x, H * .38, H, 0, T * .9, T, S * .96), bow(x, H * .38, H, w, T * .9, T, S * .96),
                 self.arc([(w * .72, 0), (w * .20, H * .14), (0, H * .42), (0, H * .72)], [(w * .72 + S * .5, H * .03), (w * .5, H * .16), (S * .96, H * .42), (S * .96, H * .72)])]
            if ch == "9":
                p = [[(w - a, H - b) for a, b in q] for q in p]
            return p, w
        if ch == "7":
            return [[(0, 0), (w, 0), (w, T * .9), (0, T * 1.05)], [(w - S * 1.1, T * .4), (w, 0), (w, T * .9), (w * .28 + S * .75, H + self.drop), (w * .28 - S * .1, H)]], w
        if ch == "8":
            j = H * .455
            return [bow(x, 0, j + T * .45, w * .04, T * .95, T * .8, S * .92), bow(x, 0, j + T * .45, w * .96, T * .95, T * .8, S * .92), bow(x, j - T * .45, H, 0, T * .8, T * .95, S), bow(x, j - T * .45, H, w, T * .8, T * .95, S)], w
        d = max(S * .62, 1.0)                 # a dot is a diamond with body
        dot = lambda a, b: [(a, b - d), (a + d * .8, b), (a, b + d), (a - d * .8, b)]
        if ch == " ":
            return [], self.space
        if ch == ".":
            return [dot(d * .8, H - d)], d * 1.6
        if ch == ",":
            return [[(d * .8, H - 2 * d), (d * 1.6, H - d), (d * .4, H + d * 1.1), (0, H - d)]], d * 1.6
        if ch == ":":
            return [dot(d * .8, H - d), dot(d * .8, H * .36)], d * 1.6
        if ch == "-":
            return [[(0, m), (T * .5, m - T / 2), (w * .62, m - T * .4), (w * .62 - T * .4, m + T / 2), (T * .3, m + T / 2)]], w * .62
        if ch == "+":
            return [[(0, m - T / 2), (w * .9, m - T / 2), (w * .9, m + T / 2), (0, m + T / 2)], seg(w * .45, m - w * .45, w * .45, m + w * .45, S * .8, S * .7)], w * .9
        if ch == "/":
            return [[(w * .62, -H * .04), (w * .62 + S * .8, -H * .04), (S * .55, H * 1.06), (0, H * 1.06)]], w * .62 + S * .8
        if ch == "%":
            v = w * 1.2
            r = H * .19
            ring = lambda a, b: [(a, b - r), (a + r * .78, b), (a, b + r), (a - r * .78, b)]
            return [[(v * .74, 0), (v * .74 + S * .7, 0), (v * .22 + S * .3, H), (v * .22 - S * .3, H)], ring(r * .8, r), ring(v - r * .8, H - r)], v
        if ch in "<>":
            q = [[(0, H * .16), (w * .8, m - T * .2), (w * .8, m + T * .3), (w * .42, m)], [(w * .8, m - T * .3), (w * .8, m + T * .2), (0, H * .84), (w * .42, m)]]
            return ([[(w * .8 - a, b) for a, b in p] for p in q] if ch == "<" else q), w * .8
        if ch in "([":
            return [bow(w * .46, -H * .06, H * 1.08, 0, t * .5, t * .5, S * .85, .04)], w * .46
        if ch in ")]":
            return [bow(0, -H * .06, H * 1.08, w * .46, t * .5, t * .5, S * .85, .04)], w * .46
        if ch == "!":
            return [[(0, 0), (S * 1.1, 0), (S * .72, H * .68), (S * .38, H * .68)], dot(S * .55, H - d)], S * 1.1
        if ch == "'":
            return [[(0, 0), (S, 0), (S * .5, H * .34)]], S
        if ch == '"':
            return [[(0, 0), (S, 0), (S * .5, H * .34)], [(S * 1.6, 0), (S * 2.6, 0), (S * 2.1, H * .34)]], S * 2.6
        if ch == "=":
            return [self.bar(0, w * .8, H * .34, .5), self.bar(0, w * .8, H * .66, .5)], w * .8
        if ch == "_":
            return [self.bar(0, w, H, 1)], w
        if ch == "*":
            return [seg(x, H * .1, x, H * .66, S * .6), seg(0, H * .24, w, H * .52, T * .9), seg(0, H * .52, w, H * .24, T * .9)], w
        # ? and whatever has no sign of its own
        return [self.arc([(0, H * .25), (w * .02, -H * .07), (w, -H * .10), (w, H * .27)], [(S * .85, H * .26), (S * 1.0, H * .07), (w - S, H * .06), (w - S, H * .28)]),
                self.arc([(w, H * .26), (w, H * .46), (x + S * .4, H * .46), (x + S * .25, H * .70)], [(w - S, H * .26), (w - S, H * .40), (x - S * .5, H * .42), (x - S * .35, H * .70)]), dot(x, H - d)], w


def raster(polys, w_px, h_px, ox, oy):
    """coverage 0..15 of the union of the polygons, SS x SS samples a pixel"""
    W, Hh = w_px * SS, h_px * SS
    grid = [bytearray(W) for _ in range(Hh)]
    for p in polys:
        q = [((x + ox) * SS, (y + oy) * SS) for x, y in p]
        ys = [b for _, b in q]
        for j in range(max(0, int(min(ys)) - 1), min(Hh, int(max(ys)) + 2)):
            yc = j + .5
            xs = []
            for (ax, ay), (bx, by) in zip(q, q[1:] + q[:1]):
                if (ay <= yc) != (by <= yc):
                    xs.append((ax + (yc - ay) * (bx - ax) / (by - ay), 1 if by > ay else -1))
            xs.sort()
            n = 0
            for (a, d), (b, _) in zip(xs, xs[1:]):
                n += d
                if n:
                    i0, i1 = max(0, int(a + .5)), min(W, int(b + .5))
                    if i1 > i0:
                        grid[j][i0:i1] = b"\1" * (i1 - i0)
    out = []
    for y in range(h_px):
        for x in range(w_px):
            s = sum(sum(grid[y * SS + k][x * SS:(x + 1) * SS]) for k in range(SS))
            out.append(min(15, int(s * 15 / (SS * SS) + .5)))
    return out


# ------------------------------------------------------------------- SMALL ---
class Small(Cut):
    """nine pixels high there is no room for a taper: one weight, wide counters, every edge that can stand on a pixel's line does"""
    def glyph(self, ch):
        H, W, S, T = self.H, self.W, self.S, self.T
        m = H * .5
        if ch == "M":
            w = 7.0
            return [seg(.72, 0, .72, H, 1.45), seg(w - .72, 0, w - .72, H, 1.45), seg(1.0, 0, w / 2, 5.6, 1.5, 1.2), seg(w - 1.0, 0, w / 2, 5.6, 1.5, 1.2)], w
        if ch == "N":
            w = 5.6
            return [seg(.7, 0, .7, H, 1.4), seg(w - .7, 0, w - .7, H, 1.4), seg(.85, 0, w - .85, H, 1.7)], w
        if ch == "W":
            w = 7.6
            return [seg(.75, 0, 2.1, H, 1.5, 1.3), seg(w - .75, 0, w - 2.1, H, 1.5, 1.3), seg(w / 2, 1.6, 2.1, H, 1.2, 1.2), seg(w / 2, 1.6, w - 2.1, H, 1.2, 1.2)], w
        if ch == "0":
            w = 5.0
            return [bow(w / 2, 0, H, 0, T, T, 1.5), bow(w / 2, 0, H, w, T, T, 1.5), [(w / 2 - .5, 3.6), (w / 2 + .5, 3.6), (w / 2 + .5, 5.4), (w / 2 - .5, 5.4)]], w
        return super().glyph(ch)


# ------------------------------------------------------------------- faces ---
#            name  line top  drawing                                                                                      gap between letters
FACES = [("XS", 13, 2, Small(H=9, W=5.0, S=1.6, E=1.5, T=1.45, t=1.25, drop=0.0, space=3.0), 1.0),
         ("B", 17, 2, Cut(H=13, W=6.9, S=2.35, E=1.7, T=1.9, t=1.3, drop=1.2, space=4.0), 1.25),
         ("L", 31, 2, Cut(H=24, W=12.0, S=4.2, E=2.1, T=2.7, t=1.3, drop=3.6, space=7.0, flick=.28), 2.0)]
STEM_L, STEM_R = "BDEFHIKLMNPRU", "HIJMNU"       # letters that stand straight on that side want a little more air there
OPEN_L, OPEN_R = "AJTVWXY47", "AFKLPRTVWXY"        # and these, which lean away, less


def face(name, line, top, cut, gap):
    """-> [(advance, bitmap width, alphas)] for FIRST..LAST"""
    out = []
    figs = max(cut.glyph(c)[1] for c in "0123456789")
    for code in range(FIRST, LAST + 1):
        ch = chr(code)
        polys, w = cut.glyph(ch)
        a = gap / 2 * (1.25 if ch in STEM_L else .55 if ch in OPEN_L else 1)
        b = gap / 2 * (1.25 if ch in STEM_R else .55 if ch in OPEN_R else 1)
        adv = max(1, int(a + w + b + .5)) if polys else int(cut.space)
        if ch.isdigit():                 # every figure as wide as the widest: a number that runs does not shake
            adv = int(figs + gap + .5)
            a = b = 1
        ox = (adv - w) * a / (a + b)
        if ch in STEM_L:                 # its edge on the pixel's line: sharp
            ox = int(ox + .5)
        if cut.H < 12:                   # SMALL: every letter starts on a pixel, and one is left free behind it
            ox, adv = 0, 6 if ch.isdigit() else int(w + 1.35) if polys else int(cut.space)
        bw = adv + 2 * PAD
        out.append((adv, bw, raster(polys, bw, line, PAD + ox, top)))
    return out


def header():
    o = ["/* SPDX-License-Identifier: MPL-2.0 */", "/* generated by gen_kmen_font.py: KMEN's own lettering */", ""]
    total = 0
    for name, line, top, cut, gap in FACES:
        g = face(name, line, top, cut, gap)
        data, off = [], []
        seen = {}                        # each glyph is its lit box: left column (even), top row, rows, bytes a row, then the rows; the same drawing is kept once
        for _, bw, px in g:
            rows = [px[y * bw:(y + 1) * bw] + [0] for y in range(line)]
            rows = [[r[x] << 4 | r[x + 1] for x in range(0, bw, 2)] for r in rows]
            lit = [y for y in range(line) if any(rows[y])]
            col = [x for x in range(len(rows[0])) if any(r[x] for r in rows)]
            one = [0, 0, 0, 0]
            if lit:
                one = [col[0] * 2, lit[0], lit[-1] + 1 - lit[0], col[-1] + 1 - col[0]]
                for r in rows[lit[0]:lit[-1] + 1]:
                    one += r[col[0]:col[-1] + 1]
            if tuple(one) not in seen:
                seen[tuple(one)] = len(data)
                data += one
            off.append(seen[tuple(one)])
        assert len(data) < 65536
        total += len(data)
        o.append(f"static const uint8_t KF_{name}_DATA[{len(data)}] = {{")
        o += ["    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 24]) + "," for i in range(0, len(data), 24)]
        o += ["};", f"static const uint16_t KF_{name}_OFF[{len(g)}] = {{" + ", ".join(map(str, off)) + "};",
              f"static const uint8_t KF_{name}_ADV[{len(g)}] = {{" + ", ".join(str(a) for a, _, _ in g) + "};",
              f"static const felucca_font_t KF_{name} = {{ {line}, {PAD}, {FIRST}, {LAST}, KF_{name}_ADV, 0, KF_{name}_OFF, KF_{name}_DATA }};", ""]
        caps = [g[ord(c) - FIRST][0] for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ"]
        print(f"KF_{name}: line {line}, capital {cut.H}, average capital {sum(caps) / 26:.2f}, figure {g[16][0]}, {len(data)} B")
    print(f"together {total} B")
    return "\n".join(o)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    text = header()
    with open(sys.argv[1], "w") as f:
        f.write(text)
