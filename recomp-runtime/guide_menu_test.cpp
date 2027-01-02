/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The guide's pages fit their panel, its keys turn them, and the game gets no
   input while it is open. Built with guide_menu.cpp to reach its layout. */
#include "guide_menu.cpp"

#include <vector>

static int failures;
static bool backdrop, panel;
static unsigned buttons, chosen;
static std::vector<std::string> texts;
static float right, lowest;

// About the width of the game's font, whose measures are not public.
extern "C" float recomp_guide_text_width(float scale, const char *text)
{
    return 13.0f * scale * static_cast<float>(std::strlen(text));
}

extern "C" void recomp_guide_paint_backdrop(void) { backdrop = true; }

extern "C" void recomp_guide_paint_text(float x, float y, RecompGuideAlign align, float scale, std::uint32_t argb,
    const char *text)
{
    (void)argb;
    texts.emplace_back(text);
    if (align != RECOMP_GUIDE_LEFT) return;
    right = std::max(right, x + recomp_guide_text_width(scale, text));
    if (y < PanelTop) lowest = std::max(lowest, y);
}

extern "C" void recomp_guide_paint_button(float x, float y, bool is_chosen, const char *label)
{
    (void)x;
    if (is_chosen) chosen = buttons;
    ++buttons;
    lowest = std::max(lowest, y);
    texts.emplace_back(label);
}

extern "C" void recomp_guide_paint_panel(float x, float y, float width, float height)
{
    (void)x, (void)y, (void)width, (void)height;
    panel = true;
}

static void check(bool condition, const char *what)
{
    if (condition) return;
    std::fprintf(stderr, "guide menu test failed: %s (page %u)\n", what, guide.page + 1u);
    ++failures;
}

// Draws a frame; false when the guide leaves it to the menu.
static bool shown()
{
    backdrop = panel = false;
    buttons = chosen = 0u;
    texts.clear();
    right = lowest = 0.0f;
    return recomp_guide_menu_paint();
}

static RecompInputGamepad press(std::uint16_t buttons, int analog = -1)
{
    RecompInputGamepad pad{};
    pad.buttons = buttons;
    if (analog >= 0) pad.analog_buttons[analog] = 0xffu;
    return pad;
}

static bool idle(const RecompInputGamepad &pad)
{
    const RecompInputGamepad none{};
    return std::memcmp(&pad, &none, sizeof pad) == 0;
}

// One press and release on port 0, with a frame after each; true when the game saw neither.
static bool tap(RecompInputGamepad pad)
{
    recomp_guide_menu_filter(0u, &pad);
    bool kept = idle(pad);
    recomp_guide_menu_frame(true);
    RecompInputGamepad released{};
    recomp_guide_menu_filter(0u, &released);
    recomp_guide_menu_frame(true);
    return kept;
}

static void checkPages()
{
    std::string chapters;
    for (guide.page = 0u; guide.page < recomp_guide_page_count; ++guide.page) {
        const RecompGuidePage &page = recomp_guide_pages[guide.page];
        if (startsChapter(guide.page)) {
            const std::string name = std::string("|") + page.chapter + "|";
            check(chapters.find(name) == std::string::npos, "a chapter's pages follow each other");
            chapters += name;
        }
        unsigned stars = 0u;
        bool ascii = true, markup = true;
        for (const char *c = page.body; *c != '\0'; ++c) {
            if (*c == '\n') check(stars % 2u == 0u, "a highlight ends in its paragraph");
            stars += *c == '*';
            ascii = ascii && (*c == '\n' || (*c >= ' ' && *c <= '~'));
            // The game's text routine reads @ and ] as markup.
            if (*c == '@') markup = markup && c[1] != '\0' && std::strchr("ABXY", c[1]) != nullptr;
            markup = markup && *c != ']';
        }
        check(stars % 2u == 0u, "a highlight ends");
        check(ascii, "the font has every character");
        check(markup, "@ only names a button");
        check(shown() && backdrop && panel && buttons == 0u, "a page is drawn on the backdrop, with its help");
        check(texts.size() >= 3u && texts[0] == page.chapter && texts[2] == page.title, "the page is titled");
        check(lowest <= TextBottom, "the text ends above the panel");
        check(right <= TitleRight, "the text ends at the margin");
    }
    guide.page = 0u;
}

int main()
{
    guide.open = true;
    guide.contents = false;
    checkPages();
    guide.contents = true;
    for (guide.chapter = 0u; guide.chapter < chapterCount(); ++guide.chapter) {
        check(shown() && backdrop && panel && buttons == chapterCount() && chosen == guide.chapter,
            "the contents list the chapters");
        check(lowest + ListStep / 2.0f <= PanelTop && right <= TitleRight, "the contents fit");
    }
    guide.chapter = 0u;
    guide.open = false;

    recomp_guide_menu_open();
    recomp_guide_menu_frame(true);
    check(!recomp_guide_menu_installed() && !shown(), "a run without it never opens");

    recomp_guide_menu_install();
    RecompInputGamepad a = press(0u, RECOMP_INPUT_ANALOG_A);
    recomp_guide_menu_filter(0u, &a);
    check(!idle(a), "closed, the game gets its input");
    recomp_guide_menu_open();
    recomp_guide_menu_frame(true);
    a = press(0u, RECOMP_INPUT_ANALOG_A);
    recomp_guide_menu_filter(0u, &a);
    recomp_guide_menu_frame(true);
    check(guide.contents && idle(a), "the A that opened it, still held, chooses nothing");
    check(shown() && recomp_guide_menu_is_open(), "open, it draws in place of the menu's list");
    RecompInputGamepad none{};
    recomp_guide_menu_filter(0u, &none);

    check(tap(press(Up)) && guide.chapter == chapterCount() - 1u, "Up wraps to the last chapter");
    tap(press(Down));
    tap(press(Down));
    check(guide.chapter == 1u, "Down moves on");
    check(tap(press(0u, RECOMP_INPUT_ANALOG_A)) && !guide.contents && guide.page == firstPage(1u),
        "A opens the chapter");
    tap(press(Left));
    check(guide.page == firstPage(1u) - 1u, "Left turns back into the chapter before");
    for (unsigned i = 0u; i < recomp_guide_page_count + 3u; ++i) tap(press(Right));
    check(guide.page == recomp_guide_page_count - 1u, "Right stops at the last page");
    check(tap(press(0u, RECOMP_INPUT_ANALOG_B)) && guide.contents && guide.chapter == chapterCount() - 1u,
        "B goes back to the chapter in the contents");

    RecompInputGamepad b = press(0u, RECOMP_INPUT_ANALOG_B);
    recomp_guide_menu_filter(0u, &b);
    recomp_guide_menu_frame(true);
    check(!guide.open && !shown(), "B closes it and the menu shows again");
    b = press(0u, RECOMP_INPUT_ANALOG_B);
    recomp_guide_menu_filter(0u, &b);
    check(idle(b), "the B that closed it does not reach the menu");
    none = RecompInputGamepad{};
    recomp_guide_menu_filter(0u, &none);
    b = press(0u, RECOMP_INPUT_ANALOG_B);
    recomp_guide_menu_filter(0u, &b);
    check(!idle(b), "the next press does");

    none = RecompInputGamepad{};
    recomp_guide_menu_filter(0u, &none);
    recomp_guide_menu_open();
    RecompInputGamepad down = press(Down);
    recomp_guide_menu_filter(1u, &down);
    recomp_guide_menu_frame(true);
    check(guide.chapter == 1u, "a second pad moves too");
    recomp_guide_menu_filter(1u, nullptr);
    for (unsigned i = 0u; i < 40u; ++i) recomp_guide_menu_frame(true);
    check(guide.chapter == 1u, "a pad unplugged with a direction held moves no further");
    down = press(Down);
    recomp_guide_menu_filter(1u, &down);
    tap(press(0u, RECOMP_INPUT_ANALOG_B));
    recomp_guide_menu_filter(1u, nullptr);
    b = press(0u, RECOMP_INPUT_ANALOG_B);
    recomp_guide_menu_filter(0u, &b);
    recomp_guide_menu_filter(0u, &none);
    b = press(0u, RECOMP_INPUT_ANALOG_B);
    recomp_guide_menu_filter(0u, &b);
    check(!guide.open && !idle(b), "nor keeps the input from the game once the guide is closed");
    none = RecompInputGamepad{};
    recomp_guide_menu_filter(0u, &none);

    recomp_guide_menu_open();
    recomp_guide_menu_frame(true);
    recomp_guide_menu_frame(false);
    check(!guide.open && !shown(), "leaving the main menu closes it");

    if (failures != 0) return 1;
    std::printf("guide menu test passed\n");
    return 0;
}
