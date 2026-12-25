/* SPDX-License-Identifier: MPL-2.0 */
/* What is left of the first inhabitants: their shorthands and the formulas, which cast.h still uses */
#define W_ T_FG
#define K_ T_BG
#define G_ T_MID
#define HW(...) H(T_FG, 0, __VA_ARGS__)
#define HK(...) H(T_BG, 0, __VA_ARGS__)
#define HG(...) H(T_MID, 0, __VA_ARGS__)
#define SN(x) fm_sin_turns(x)
#define VT vz.bt                         /* their own time: slow at rest, quick while a key is held */

/* molecules: the skeleton formulas, turning in the room. Points in twentieths of a bond, bonds as pairs (| 0x40: double) */
static const int8_t DMT_P[] = {0,-20, 17,-10, 17,10, 0,20, -17,10, -17,-10, 36,-16, 48,0, 36,16, 43,-35, 62,-39, 68,-58, 55,-73, 88,-62};
static const uint8_t DMT_B[] = {0,0x41, 1,2, 2,0x43, 3,4, 4,0x45, 5,0, 1,6, 6,0x47, 7,8, 8,2, 6,9, 9,10, 10,11, 11,12, 11,13};
static const int8_t PSI_P[] = {0,-20, 17,-10, 17,10, 0,20, -17,10, -17,-10, 36,-16, 48,0, 36,16, 43,-35, 62,-39, 68,-58, 55,-73, 88,-62, 0,-40, -8,-59, -28,-57, -12,-79, 10,-66};
static const uint8_t PSI_B[] = {0,0x41, 1,2, 2,0x43, 3,4, 4,0x45, 5,0, 1,6, 6,0x47, 7,8, 8,2, 6,9, 9,10, 10,11, 11,12, 11,13, 0,14, 14,15, 15,0x50, 15,17, 15,18};
static const int8_t LSD_P[] = {0,-20, 17,-10, 17,10, 0,20, -17,10, -17,-10, 36,-16, 48,0, 36,16, 40,-36, 22,-50, 3,-40, 24,-70, 7,-82, -12,-74, -15,-54, 42,-79, -28,-87, -26,-106, -47,-80, -52,-61, -70,-54, -62,-94, -80,-87};
static const uint8_t LSD_B[] = {0,0x41, 1,2, 2,0x43, 3,4, 4,0x45, 5,0, 1,6, 6,0x47, 7,8, 8,2, 6,9, 9,10, 10,11, 11,0, 10,12, 12,13, 13,14, 14,15, 15,0x4B, 12,16, 14,17, 17,0x52, 17,19, 19,20, 20,21, 19,22, 22,23};

