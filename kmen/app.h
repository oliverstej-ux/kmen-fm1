/* SPDX-License-Identifier: MPL-2.0 */
/* KMEN: a live tekno machine for the M-VAVE FM-1. The app's half of the contract with fm1-base. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "KMEN"
#define KM_VER "1.0"                     /* what the world sees: the first release */
#define KM_BUILD "1.12"                  /* which of our own builds it is: in the menu, and in the name of the package */
#define APP_BIG_FONT FONT_B                /* only the panel's own screens (calibration) write in it: the base's large face stays out of the image (7 KB) */
#define APP_SPLASH                        /* app_splash: a dark screen while it starts, not the base's white one with the name */
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 160u)       /* two strips of 80 rows: one is drawn while the other goes to the panel (fast.h, kv_next) */

#define NSLOT 16                         /* saved projects: one on each white key */
enum { OBJ_PROJECT, OBJ_PANEL, OBJ_SET, OBJ_SLOT0, OBJ_SHELF = OBJ_SLOT0 + NSLOT, OBJ_NOBJ };      /* OBJ_SHELF: the player's own sounds (since 5.1) */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0xBC000u, 0xBE000u, 0xC0000u, 0xC2000u, 0xC4000u, 0xC6000u, 0xC8000u, 0xCA000u, \
                       0xCC000u, 0xCE000u, 0xD0000u, 0xD2000u, 0xD4000u, 0xD6000u, 0xD8000u, 0xDA000u, 0xBA000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_splash(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
