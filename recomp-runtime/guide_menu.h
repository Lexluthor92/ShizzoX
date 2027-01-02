/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef DOAXBV_RECOMP_GUIDE_MENU_H
#define DOAXBV_RECOMP_GUIDE_MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "input_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The guide the main menu's GUIDE item opens, drawn over the menu's own
   scenery: a contents screen and the pages of guide_text.c. See docs/guide.md. */

/* Offline runs install it; without it the main menu has no GUIDE item. */
void recomp_guide_menu_install(void);
bool recomp_guide_menu_installed(void);
void recomp_guide_menu_open(void);
bool recomp_guide_menu_is_open(void);
/* Once a frame, on the game's thread: turns the pages. The guide closes if
   the game leaves its main menu. */
void recomp_guide_menu_frame(bool main_menu);
/* Draws the guide with the game's menu parts (guide_paint.h); false while it
   is closed. */
bool recomp_guide_menu_paint(void);
/* Sees each sampled pad; while the guide is open the game gets an idle pad.
   NULL says that the port has no pad, which lets go of what it held. */
void recomp_guide_menu_filter(uint32_t port, RecompInputGamepad *pad);

#ifdef __cplusplus
}
#endif

#endif
