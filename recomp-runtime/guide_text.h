/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef DOAXBV_RECOMP_GUIDE_TEXT_H
#define DOAXBV_RECOMP_GUIDE_TEXT_H

#ifdef __cplusplus
extern "C" {
#endif

/* The pages of the main menu's GUIDE, in reading order; guide_menu.cpp draws
   them. Pages of one chapter follow each other, and the contents screen lists
   each chapter once.

   The text is written for this project. The retail manual is copyrighted:
   explain the game in new words, and never paste from it.

   A newline ends a paragraph, "# " starts a heading and *stars* highlight a
   button or a name. Only printable ASCII draws. */
typedef struct RecompGuidePage {
    const char *chapter;
    const char *title;
    const char *body;
} RecompGuidePage;

extern const RecompGuidePage recomp_guide_pages[];
extern const unsigned recomp_guide_page_count;

#ifdef __cplusplus
}
#endif

#endif
