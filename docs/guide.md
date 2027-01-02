# The main menu's guide

The main menu has a **GUIDE** item above QUIT. It opens a guide to the game
over the menu's own scenery: the controls, the rules, the vacation, the
island's places, the Casino, Exhibition and a few tips, in 19 short pages.

## Use

| Where | Keys |
|---|---|
| Contents | Up and Down choose a chapter, A or START opens it, B or BACK returns to the main menu |
| A page | Left and Right turn the pages, through every chapter; A also goes on; B or BACK returns to the contents |

Any controller works, and so does the keyboard (see
[`recomp-controls.md`](recomp-controls.md)). GUIDE is there in ordinary
offline runs. A netplay session, a replay and SyncTest leave it out, so both
sides of a session keep the same menu.

## The text

The pages are in `recomp-runtime/guide_text.c`, in English. They are written
for this project. The printed manual is copyrighted like the rest of the
game, so nothing may be copied from it: explain the game in new words, and do
not add pictures or screenshots of it. The button names follow the Digital
controls the port starts with, where X and Y replace a light press of A and
B.

`guide_menu_test.cpp` fails if a page does not fit its panel.

## How it works

`viewer_menu_adapter.c` adds the item the way it adds MODEL VIEWER and QUIT;
see [`model-viewer.md`](model-viewer.md). The game's own update does nothing
for it, and the adapter opens the guide.

`guide_menu.cpp` runs it. `netplay_launch.cpp` passes it each controller
sample before the online menu sees it, and calls it once a frame. While it is
open:

- the game gets an idle controller, and after closing it gets none of the
  input until every button is up;
- the menu's logo and list are left out of the picture with the draw
  adapter's screen mask (`recomp_d3d_draw_set_screen_mask`), which drops the
  2D quads that do not cover the whole screen, so the island stays visible;
- the page is drawn with the overlay the online menu uses
  (`overlay_screen.h`). `recomp_overlay_prose` is that overlay's font with
  lower case added.

If the game leaves the main menu by itself, the guide closes.

## Checks

`guide_menu_test.cpp` checks that every page fits, the keys, the input kept
from the game and the closing. `viewer_menu_test.c` checks the menu's rows
with and without MODEL VIEWER and GUIDE, on synthetic guest memory.

Not yet checked in the game: how five rows sit against the logo, what the
screen mask leaves of the menu's picture, whether the main menu stays up by
itself for as long as someone reads, and Windows and macOS builds.
