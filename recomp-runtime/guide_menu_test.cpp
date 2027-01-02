/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The guide's pages fit their panel, its keys turn them, and the game gets no
   input while it is open. Built with guide_menu.cpp to reach its layout. */
#include "guide_menu.cpp"

#include <vector>

// Above the footer's rule.
constexpr float TextBottom = 418.0f;

static int failures;
static std::uint32_t masks;

extern "C" void recomp_d3d_draw_set_screen_mask(const float rects[][4], std::uint32_t count)
{
    (void)rects;
    masks = count;
}

static void check(bool condition, const char *what)
{
    if (condition) return;
    std::fprintf(stderr, "guide menu test failed: %s (page %u)\n", what, guide.page + 1u);
    ++failures;
}

static std::uint32_t shown()
{
    static std::vector<RecompOverlayQuad> quads(RECOMP_OVERLAY_MAX_QUADS);
    return recomp_overlay_screen_take(quads.data(), RECOMP_OVERLAY_MAX_QUADS);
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
        check(recomp_overlay_text_width(page.title, 3.0f) <= 552.0f, "the title fits");
        unsigned stars = 0u;
        bool ascii = true;
        for (const char *c = page.body; *c != '\0'; ++c) {
            if (*c == '\n') check(stars % 2u == 0u, "a highlight ends in its paragraph");
            stars += *c == '*';
            ascii = ascii && (*c == '\n' || (*c >= ' ' && *c <= '~'));
        }
        check(stars % 2u == 0u, "a highlight ends");
        check(ascii, "the font has every character");
        check(drawBody(page.body) <= TextBottom, "the text ends above the footer");
        recomp_overlay_screen_publish();
        const std::uint32_t text = shown();
        draw();
        recomp_overlay_screen_publish();
        check(shown() > text && shown() < RECOMP_OVERLAY_MAX_QUADS, "the page fits the overlay's quads");
    }
    guide.page = 0u;
    check(118.0f + 40.0f * static_cast<float>(chapterCount()) <= 426.0f, "the contents fit");
    recomp_overlay_screen_publish();
}

int main()
{
    guide.contents = false;
    checkPages();
    guide.contents = true;

    recomp_guide_menu_open();
    recomp_guide_menu_frame(true);
    check(!recomp_guide_menu_installed() && shown() == 0u, "a run without it never opens");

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
    check(shown() > 0u && masks == 1u, "open, it draws and hides the menu's list");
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
    check(!guide.open && shown() == 0u && masks == 0u, "B closes it and the menu shows again");
    b = press(0u, RECOMP_INPUT_ANALOG_B);
    recomp_guide_menu_filter(0u, &b);
    check(idle(b), "the B that closed it does not reach the menu");
    none = RecompInputGamepad{};
    recomp_guide_menu_filter(0u, &none);
    b = press(0u, RECOMP_INPUT_ANALOG_B);
    recomp_guide_menu_filter(0u, &b);
    check(!idle(b), "the next press does");

    recomp_guide_menu_open();
    recomp_guide_menu_frame(true);
    recomp_guide_menu_frame(false);
    check(!guide.open && shown() == 0u && masks == 0u, "leaving the main menu closes it");

    if (failures != 0) return 1;
    std::printf("guide menu test passed\n");
    return 0;
}
