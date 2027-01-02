# The main menu's guide

The main menu has a **GUIDE** item above QUIT. It opens a guide to the game
in the look of the game's own settings screens: the controls, the rules, the
vacation, the island's places, the Casino, Exhibition and a few tips, in 19
short pages.

## Use

| Where | Keys |
|---|---|
| Contents | Up and Down choose a chapter, A or START opens it, B or BACK returns to the main menu |
| A page | Left and Right turn the pages, through every chapter; A also goes on; B or BACK returns to the contents |

The keyboard and the controller of any port turn the pages;
[`recomp-controls.md`](recomp-controls.md) says which controllers were tried.
GUIDE is there in ordinary
offline runs. A netplay session, a replay and SyncTest leave it out, so both
sides of a session keep the same menu.

## The text

The pages are in `recomp-runtime/guide_text.c`, in English. They are written
for this project. The printed manual is copyrighted like the rest of the
game, so nothing may be copied from it: explain the game in new words, and do
not add pictures or screenshots of it. The button names follow the Digital
controls the port starts with, where X and Y replace a light press of A and
B.

In a page, a line that starts with `# ` is a heading, `*stars*` highlight,
and `@A`, `@B`, `@X` and `@Y` are the game's button pictures.

## How it works

`viewer_menu_adapter.c` adds the item the way it adds MODEL VIEWER and QUIT;
see [`model-viewer.md`](model-viewer.md). The game's own update does nothing
for it, and the adapter opens the guide.

`guide_menu.cpp` runs it. `netplay_launch.cpp` passes it each controller
sample before the online menu sees it, and calls it once a frame. While it is
open, the game gets an idle controller, and after closing it gets none of the
input until every button is up. If the game leaves the main menu by itself,
the guide closes.

`guide_paint.c` draws it with the game's own menu routines, so its font,
buttons, glass panel and blurred scenery are the ones of Controller Settings,
at any resolution. Nothing of the game is copied here: the routines read
their pictures from the player's own disc. These are seams into generated
code, described in
[`game-ui-construction.md`](wayfinder/research/game-ui-construction.md):

| Routine | Use |
|---|---|
| `0x0008DD10` | Draws a list widget. While the guide is open, the guide draws in place of the main menu's list, list 0 |
| `0x0008B7F0` | Draws the logo over the main menu; left out while the guide is open |
| `0x00094FD0`, `0x0008C910` | Blur the frame so far and dim it, as the settings screens do |
| `0x000982E0` | A frame: style 4 is a list's button, style 0 the message panel |
| `0x00093A80`, `0x000962C0` | Draw a line of text and measure one |
| `0x00037F80` | Resets the drawing state between them |

The two widget draws are called through pointers, so
`recomp_guide_paint_lookup_manual()` takes them over without a change to the
generated program.

Lines are wrapped by the font's own widths, which only a game copy has. If a
page runs past the help panel, the runner's log says so
(`recomp guide: page ...`).

## Checks

`guide_menu_test.cpp` checks that every page fits with a stand-in for the
font's widths, the keys, the input kept from the game and the closing.
`guide_paint_test.c` checks what is asked of the game's routines, and
`viewer_menu_test.c` the menu's rows with and without MODEL VIEWER and GUIDE,
on synthetic guest memory.

In a Linux run with Mesa's software Vulkan driver, every page fitted, the
guide stayed open for almost three minutes without input, closing it brought the
menu back, and it drew at 720 x 480 and at 1920 x 1080. An AArch64 Linux
run showed the same pages. The main menu's four rows now leave the logo
clear; with MODEL VIEWER there are five, and the first button's edge still
touches the logo's name.

Not yet checked: this look on a player's machine, and Windows and macOS.
