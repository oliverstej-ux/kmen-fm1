/* SPDX-License-Identifier: MPL-2.0 */
/* THE RADIO: an old set that catches a voice from somewhere else. It says one short line, and is cut off by the landing of a drop.
 * It is tuned in at once and clean, only its small speaker is old. The voice is worked out: a buzz or a breath through three resonances that glide from sound to sound; no recording lies in the flash */
enum { X_, AA, AE, AH, AO, EH, ER, IH, IY, UH, UW, L_, R_, W_, Y_, M_, N_, NG, V_, DH, Z_, S_, SH, F_, TH, HH, P__, T__, K__, B__, D__, G__, NPHO };
typedef struct { uint8_t f1, f2, f3, av, an, nf, dur; } pho_t;      /* three resonances (10, 20, 20 Hz), how much voice, how much breath (0..15), where the breath lies (20 Hz), how long (5 ms) */
static const pho_t PHO[NPHO] = {
    [X_] = {50, 75, 125, 0, 0, 90, 14},
    [AA] = {73, 55, 122, 15, 0, 90, 30}, [AE] = {68, 86, 122, 15, 0, 90, 28}, [AH] = {62, 60, 122, 15, 0, 90, 17}, [AO] = {57, 42, 120, 15, 0, 90, 28}, [EH] = {53, 92, 125, 15, 0, 90, 23},
    [ER] = {48, 67, 83, 14, 0, 90, 27}, [IH] = {39, 99, 128, 14, 0, 90, 17}, [IY] = {28, 114, 150, 14, 0, 90, 25}, [UH] = {44, 51, 112, 14, 0, 90, 18}, [UW] = {31, 44, 112, 14, 0, 90, 27},
    [L_] = {36, 52, 135, 11, 0, 90, 15}, [R_] = {33, 56, 74, 11, 0, 90, 15}, [W_] = {29, 33, 107, 11, 0, 90, 15}, [Y_] = {27, 108, 150, 11, 0, 90, 12},
    [M_] = {25, 48, 110, 8, 0, 90, 16}, [N_] = {25, 78, 128, 8, 0, 90, 15}, [NG] = {26, 105, 135, 8, 0, 90, 17},
    [V_] = {25, 55, 108, 7, 4, 110, 13}, [DH] = {27, 66, 126, 8, 3, 130, 10}, [Z_] = {25, 80, 126, 6, 9, 185, 17},
    [S_] = {30, 80, 126, 0, 15, 205, 27}, [SH] = {30, 90, 126, 0, 15, 125, 23}, [F_] = {30, 55, 108, 0, 7, 150, 20}, [TH] = {30, 66, 126, 0, 6, 165, 19}, [HH] = {50, 75, 125, 0, 7, 75, 13},
    [P__] = {30, 45, 105, 0, 11, 45, 17}, [T__] = {30, 88, 130, 0, 15, 180, 17}, [K__] = {30, 95, 118, 0, 14, 98, 18}, [B__] = {25, 45, 105, 5, 8, 45, 14}, [D__] = {25, 85, 130, 5, 11, 170, 13}, [G__] = {25, 98, 118, 5, 10, 95, 15}};
#define EY EH, IY
#define AY AA, IH, IY
#define OW AO, UH
#define AW AA, UH
#define CH T__, SH
#define JH D__, Z_
#define NVOX 26u                          /* the last four are sung */
#define NSONG 4u
typedef struct { const char *says; const uint8_t *p; } line_t;
#define LINE(...) (const uint8_t[]){__VA_ARGS__, NPHO}
static const line_t VOX[NVOX] = {
    {"DO YOU HEAR THE DRUM", LINE(D__, UW, X_, Y_, UW, X_, HH, IY, R_, X_, DH, AH, X_, D__, R_, AH, AH, M_)},
    {"THE DOOR IS OPEN", LINE(DH, AH, X_, D__, AO, AO, R_, X_, IH, Z_, X_, AO, UH, P__, HH, EH, N_, N_)},
    {"WE ARE THE RITUAL", LINE(W_, IY, X_, AA, R_, X_, DH, AH, X_, X_, R_, IH, IH, CH, UW, W_, AH, L_)},
    {"LET GO OF TIME", LINE(L_, EH, EH, T__, X_, X_, G__, AO, UH, X_, AH, V_, X_, T__, HH, AA, AA, IH, IH, M_)},
    {"THE SPIRITS ARE WITH YOU", LINE(DH, AH, X_, S_, P__, IH, IH, R_, IH, T__, S_, X_, AA, R_, X_, W_, IH, TH, X_, Y_, UW, UW)},
    {"NOBODY IS DRIVING", LINE(N_, OW, B__, AA, D__, IY, X_, IH, Z_, X_, D__, R_, AY, V_, IH, NG)},
    {"THEY ARE HERE", LINE(DH, DH, EH, EH, IY, X_, AA, AA, R_, X_, HH, HH, IY, IY, ER)},
    {"WE COME FROM THE SOUND", LINE(W_, IY, X_, K__, AH, M_, X_, F_, R_, AH, M_, X_, DH, AH, X_, S_, S_, AA, AA, UH, UH, N_, D__)},
    {"REMEMBER THE FIRE", LINE(R_, IH, M_, EH, EH, M_, B__, ER, X_, DH, AH, X_, F_, AA, IH, IH, ER)},
    {"THIS IS NOT A DREAM", LINE(DH, IH, S_, X_, IH, Z_, X_, N_, AA, T__, X_, AH, X_, D__, R_, IY, IY, M_)},
    {"THE DEAD ARE DANCING", LINE(DH, AH, X_, D__, EH, D__, X_, AA, R_, X_, D__, AE, N_, S_, IH, NG)},
    {"FIND THE OTHERS", LINE(F_, AA, IH, IH, N_, D__, X_, DH, AH, X_, X_, AH, AH, DH, DH, ER, Z_)},                                                   /* (a nod to Leary) */
    {"LOVE COURAGE", LINE(L_, AH, V_, X_, K__, ER, IH, JH)},
    {"KUKULKAN IS RISING", LINE(K__, HH, UH, UW, K__, HH, UH, L_, L_, X_, K__, HH, AA, AA, N_, X_, X_, IH, Z_, X_, R_, R_, AA, IH, IH, Z_, IH, NG)},
    {"FEED THE GODS", LINE(F_, F_, IY, IY, D__, X_, DH, AH, X_, X_, G__, AO, AA, AA, D__, X_, Z_)},
    {"THE NIGHT GODS ARE AWAKE", LINE(DH, AH, X_, N_, AA, AA, IH, T__, X_, G__, AA, AA, D__, Z_, X_, AA, R_, X_, AH, W_, EH, EH, IY, X_, K__, HH)},
    {"GIVE YOUR HEART TO THE FIRE", LINE(G__, IH, V_, X_, Y_, AO, R_, X_, HH, AA, AA, R_, T__, X_, T__, HH, UW, X_, DH, AH, X_, F_, AA, IH, IH, ER)},
    /* in the spirit of McKenna, not his words */
    {"LISTEN TO THE PLANTS", LINE(L_, IH, IH, S_, AH, N_, X_, T__, UW, X_, DH, AH, X_, P__, L_, AE, N_, T__, S_)},
    {"TIME IS A SPIRAL", LINE(T__, HH, AA, AA, IH, IH, M_, X_, IH, Z_, X_, AH, X_, S_, P__, AA, AA, IH, R_, AH, L_)},
    {"LANGUAGE IS ALIVE", LINE(L_, AE, AE, NG, G__, W_, IH, JH, X_, IH, Z_, X_, AH, L_, AA, AA, IH, V_)},
    {"THE OTHER IS CALLING", LINE(DH, AH, X_, AH, AH, DH, DH, ER, X_, IH, Z_, X_, K__, HH, AO, AO, L_, IH, NG)},
    {"THE MUSHROOM REMEMBERS", LINE(DH, AH, X_, M_, AH, SH, R_, UW, UW, M_, X_, R_, IH, M_, EH, EH, M_, B__, ER, Z_)},
    /* sung: a consonant and a vowel make a syllable, a syllable lasts a beat; the notes come from the key (SONG) */
    {"HEY YA HEY YA HO", LINE(HH, EH, Y_, AA, HH, EH, Y_, AA, HH, EH, Y_, AA, HH, AO, HH, AO)},
    {"KU KUL KAN", LINE(K__, UW, K__, UW, L_, UW, K__, AA, N_, AA, HH, EH, Y_, AA, HH, AO)},
    {"O MA YA E", LINE(HH, AO, M_, AA, Y_, AA, HH, EH, HH, AO, M_, AA, Y_, AA, HH, UW)},
    {"I TZAM NA HO", LINE(HH, IY, T__, AA, M_, AA, N_, AA, HH, EH, Y_, AA, N_, AA, HH, AO)}};
static const int8_t SONG[NSONG][8] = {{0, 0, 3, 0, -2, 0, -5, -5}, {0, 0, 0, 7, 7, 5, 3, 0}, {0, -2, 0, 3, 0, -2, -5, -5}, {7, 7, 5, 3, 3, 0, -2, 0}};      /* semitones over the key: those that all its scales can bear */                                              /* (.. and to McKenna) */
static volatile uint8_t vox_want, vox_cut;           /* a line + 1; cut it off */
static struct { const uint8_t *p; float left, f1, f2, f3, av, an, nf, ph, y1, fade, hold, crk, lp, hp1, hp2; uint32_t t, age; uint8_t st, song, syl; float pit; svf_t a, b, c, n, o1, o2; } vx;      /* st: 1 tuned in, 2 it speaks, 3 away */
static svfc_t bw_(float hz, float bw)                /* a resonance so wide */
{
    svfc_t c; hz = fm_clampf(hz, 60.0f, 9000.0f); c.g = fm_tanf(3.14159265f * hz / SR); c.k = bw / hz; c.d = 1.0f / (1.0f + c.g * (c.g + c.k)); return c;
}
static int32_t key7_(void);                          /* the key, semitones (engine.h key_semis over G) */
static int vox_on(void) { return vx.st != 0; }
/* WHO speaks (1.12): not always the same man. How high, how large the throat, how much of the voice is breath, how much goes into the echo, how far the line of the speech rises and falls */
enum { VW_RADIO, VW_DEMON, VW_WHISPER, VW_GHOST, VW_ROBOT, NVW };
static const struct { float pit, thr, air, echo, sway; } VW[NVW] = {{1.0f, 1.0f, 0.0f, 0.24f, 1.0f}, {0.56f, 0.88f, 0.10f, 0.34f, 0.5f}, {1.0f, 1.04f, 0.92f, 0.55f, 0.0f}, {1.62f, 1.13f, 0.28f, 0.60f, 1.8f}, {0.0f, 1.0f, 0.0f, 0.38f, 0.0f}};      /* (0: on the key of the set) */
static uint8_t vw_, vw_test;                          /* who it is now; the tests ask for one: + 1 */
static float vx_loud;                                 /* how much it says just now, 0..1: so far the music makes room */
static void vox_run(float *mix, float *send, uint32_t n)
{
    svfc_t a, b, c, nc, hc, lc; float k, f0, w, stat, lo, bp, hi; uint32_t i;
    if (vox_want && !vx.st && playing && ((uint32_t)fx_ph & 3u)) return;      /* it comes in on the beat */
    if (vox_want) { vw_ = (uint8_t)(vw_test ? vw_test - 1u : (vw_ + 1u + (nz_state >> 9) % (NVW - 1u)) % NVW); if (vox_want > NVOX - NSONG && (vw_ == VW_WHISPER || vw_ == VW_ROBOT)) vw_ = VW_DEMON; }
    if (vox_want) { uint32_t l_ = (vox_want - 1u) % NVOX; vx.p = VOX[l_].p; vx.song = l_ >= NVOX - NSONG ? (uint8_t)(l_ - (NVOX - NSONG) + 1u) : 0u; vx.syl = 0; vx.pit = 0.0f; vox_want = 0; vx.st = 1; vx.t = vx.age = 0; vx.left = 0.0f; vx.av = vx.an = 0.0f; vx.f1 = 500; vx.f2 = 1500; vx.f3 = 2500; vox_cut = 0; }
    if (!vx.st) return;
    if (vox_cut) { vox_cut = 0; vx.st = 0; vx.fade = 0.0f; return; }      /* the blow lands: it is gone in the middle of a word */
    vx.t += n; vx.age += n;
    if (vx.st == 1u && vx.t > (uint32_t)(0.03f * SR)) { vx.st = 2; vx.t = 0; }
    if (vx.st == 3u && vx.t > (uint32_t)(0.10f * SR)) { vx.st = 0; vx.fade = 0.0f; return; }
    k = 1.0f - fm_expf(-(float)n / (0.011f * SR));
    if (vx.st == 2u) {
        const pho_t *q = &PHO[*vx.p]; int stop = *vx.p >= P__; float d = (float)q->dur * 0.005f * SR * 1.30f, at;
        if (vx.song) { float beat = 4.0f * step_fr; d = (vx.syl & 1u) ? beat - 0.075f * SR : 0.075f * SR; }      /* (sung: in time) */
        if (vx.left <= 0.0f) vx.left += d;
        at = d - vx.left;                            /* a stop: silence, then a burst that leans into the next sound */
        { float av = (float)q->av / 15.0f, an = (float)q->an / 15.0f; if (stop) { int open = at > 0.62f * d; an = open ? an : 0.0f; if (!open) av *= 0.5f; } vx.av += (av - vx.av) * k; vx.an += (an - vx.an) * (stop ? fm_minf(1.0f, 3.0f * k) : k); }
        vx.f1 += (10.0f * (float)q->f1 - vx.f1) * k * 0.75f; vx.f2 += (20.0f * (float)q->f2 - vx.f2) * k * 0.75f; vx.f3 += (20.0f * (float)q->f3 - vx.f3) * k * 0.75f; vx.nf = 20.0f * (float)q->nf;
        if (*vx.p == HH && vx.p[1] < NPHO) vx.nf = 20.0f * (float)PHO[vx.p[1]].f2;
        if (*vx.p == K__ || *vx.p == G__) { const uint8_t *z_ = vx.p + 1; float f_; if (*z_ == HH) z_++; f_ = *z_ < NPHO ? 20.0f * (float)PHO[*z_].f2 : 1900.0f; vx.nf = fm_clampf(1.12f * f_, 950.0f, 2500.0f); }      /* its burst lies where the next sound will be */
        vx.left -= (float)n;
        if (vx.left <= 0.0f && (vx.syl++, *++vx.p == NPHO)) { vx.st = 3; vx.t = 0; }
    } else { vx.av *= 1.0f - k; vx.an *= 1.0f - k; }
    { float to = vx.st == 2u ? fm_minf(1.0f, 1.3f * vx.av + 0.6f * vx.an) : 0.0f; vx_loud += (to - vx_loud) * (to > vx_loud ? 0.10f : 0.012f); }      /* up at once, down over a syllable: between the words the set comes forward */
    a = bw_(vx.f1 * VW[vw_].thr, 90.0f); b = bw_(vx.f2 * VW[vw_].thr, 110.0f); c = bw_(vx.f3 * VW[vw_].thr, 170.0f); nc = bw_(vx.nf, 0.45f * vx.nf);
    hc = svf_set(260.0f, 0.3f); lc = svf_set(5200.0f, 0.3f);
    w = (float)vx.age / SR;
    f0 = VW[vw_].pit > 0.0f ? VW[vw_].pit * (122.0f - 8.0f * fm_minf(w, 3.0f) + 9.0f * VW[vw_].sway * fm_sin_turns(0.62f * w)) / SR : midi_hz(48.0f + (float)key7_()) / SR;
    if (vx.song) {                                   /* a man alone, low, from the throat; each note is reached from below and trembles as it lasts */
        float to = 48.0f + (float)(key7_() + SONG[vx.song - 1u][(vx.syl >> 1) & 7u]);
        if (vx.pit <= 0.0f) vx.pit = to - 4.0f;
        vx.pit += (to - vx.pit) * (1.0f - fm_expf(-(float)n / (0.045f * SR)));
        f0 = midi_hz(vx.pit + (vw_ == VW_GHOST ? 12.0f : 0.0f) + 0.35f * fm_sin_turns(5.6f * w) * (vx.syl & 1u ? 1.0f : 0.0f)) / SR;
    }
    stat = 0.004f;                                   /* (up to the first 1.04 it was tuned in through whistles and static: nobody understood a word) */
    vx.fade = 0.93f + 0.07f * fm_sin_turns(1.7f * w);
    for (i = 0; i < n; i++) {
        float e, x, z = noise(), y;
        vx.ph += f0; if (vx.ph >= 1.0f) vx.ph -= 1.0f;
        e = vx.ph < 0.55f ? r_sin1(0.909f * vx.ph) : vx.ph < 0.62f ? (0.55f - vx.ph) * 14.0f : 0.0f;      /* the throat opens slowly and shuts at once */
        x = e - vx.y1; vx.y1 = e;                    /* (its edge is what rings) */
        x = (3.0f * x * (1.0f - VW[vw_].air) + 0.05f * e + (0.05f + 0.55f * VW[vw_].air) * z) * vx.av;
        svf_run(&vx.a, &a, x, &lo, &bp, &hi); y = 1.00f * bp;
        svf_run(&vx.b, &b, x, &lo, &bp, &hi); y -= 0.95f * bp;
        svf_run(&vx.c, &c, x, &lo, &bp, &hi); y += 0.75f * bp;
        svf_run(&vx.n, &nc, z * vx.an, &lo, &bp, &hi); y = 1.3f * y + 0.62f * bp;
        if (noise() > 0.99990f) vx.crk = 0.22f * noise();      /* dust and lightning */
        vx.crk *= 0.90f;
        y += stat * z + vx.crk;
        svf_run(&vx.o1, &hc, y, &lo, &bp, &hi); svf_run(&vx.o2, &lc, hi, &lo, &bp, &hi);      /* a small speaker in a wooden box */
        y = sat(1.5f * lo) * 0.70f * vx.fade;
        mix[i] += y; send[i] += VW[vw_].echo * y;
    }
}
#undef EY
#undef AY
#undef OW
#undef AW
#undef CH
#undef JH
