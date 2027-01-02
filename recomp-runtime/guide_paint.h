/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef DOAXBV_RECOMP_GUIDE_PAINT_H
#define DOAXBV_RECOMP_GUIDE_PAINT_H

#include <stdbool.h>
#include <stdint.h>

#include "runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The parts the guide's screens are made of, drawn by the game's own menu
   routines so that they look like its other screens: its font, its buttons,
   its glass panel and its blurred scenery. Positions are pixels of the
   menu's 720 x 480 screen and text is placed by its vertical center. Only
   for use during recomp_guide_menu_paint(). See docs/guide.md. */

typedef enum RecompGuideAlign { RECOMP_GUIDE_LEFT, RECOMP_GUIDE_CENTER, RECOMP_GUIDE_RIGHT } RecompGuideAlign;

enum {
    RECOMP_GUIDE_WHITE = 0xffffffffu,
    RECOMP_GUIDE_YELLOW = 0xffffff80u, /* the chosen button's text */
    RECOMP_GUIDE_GREEN = 0xff00ff80u,  /* the screens' titles */
};

/* Blurs and dims what the frame shows so far. */
void recomp_guide_paint_backdrop(void);
/* One line; "@A", "@B", "@X" and "@Y" are the button pictures. */
void recomp_guide_paint_text(float x, float y, RecompGuideAlign align, float scale, uint32_t argb, const char *text);
float recomp_guide_text_width(float scale, const char *text);
/* A list button around its center. */
void recomp_guide_paint_button(float x, float y, bool chosen, const char *label);
/* The glass panel messages are shown in. */
void recomp_guide_paint_panel(float x, float y, float width, float height);

/* The list widget's draw, which the guide takes over while it is open. */
RecompFunction recomp_guide_paint_lookup_manual(uint32_t guest_address);

#ifdef __cplusplus
}
#endif

#endif
