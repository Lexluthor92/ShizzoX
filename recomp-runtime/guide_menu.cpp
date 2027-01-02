/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "guide_menu.h"

extern "C" {
#include "d3d_draw_adapter.h"
}
#include "guide_text.h"
#include "input_pulse_source.h"
#include "overlay_screen.h"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace {

enum Key : std::uint16_t { Up = 1u, Down = 2u, Left = 4u, Right = 8u, Confirm = 0x10u, Back = 0x20u };

constexpr std::uint32_t White = 0xffffffffu, Gray = 0xffb4bcc8u, Yellow = 0xffffd040u, Blue = 0xff2878c8u,
    Shade = 0x50000000u, Panel = 0xd80a1830u, Rule = 0xff486080u;

// The overlay's 640 x 480 space (overlay_screen.h).
constexpr float PanelLeft = 24.0f, PanelTop = 20.0f, PanelWidth = 592.0f, PanelHeight = 440.0f;
constexpr float TextLeft = 44.0f, TextTop = 106.0f;
constexpr float Scale = 2.0f, Advance = 6.0f * Scale, LineStep = 20.0f, ParagraphGap = 6.0f;
constexpr std::size_t LineCharacters = 46u;

// The menu's logo and list are 2D quads on its 720 x 480 screen and the island
// behind them is not. A quad that covers the screen, such as a fade, is not
// wholly inside this and still draws.
constexpr float MenuMask[1][4] = {{1.0f, 1.0f, 719.0f, 479.0f}};

struct Guide {
    std::mutex lock; // the game may sample pads on another guest thread than it presents from
    bool installed = false, open = false, contents = true, drawn = false;
    bool swallow = false; // after closing, the game waits until every button is up
    unsigned chapter = 0u, page = 0u, repeat = 0u;
    std::uint16_t held[RECOMP_INPUT_PORT_COUNT]{};
    std::uint16_t pressed = 0u;
} guide;

std::uint16_t keysOf(const RecompInputGamepad &pad)
{
    std::uint16_t keys = pad.buttons & 0x0fu; // the d-pad bits match Up, Down, Left, Right
    if (pad.thumb_ly > 16000) keys |= Up;
    if (pad.thumb_ly < -16000) keys |= Down;
    if (pad.thumb_lx < -16000) keys |= Left;
    if (pad.thumb_lx > 16000) keys |= Right;
    if (pad.analog_buttons[RECOMP_INPUT_ANALOG_A] > 0x40u || (pad.buttons & 0x10u) != 0u) keys |= Confirm; // or START
    if (pad.analog_buttons[RECOMP_INPUT_ANALOG_B] > 0x40u || (pad.buttons & 0x20u) != 0u) keys |= Back;
    return keys;
}

bool startsChapter(unsigned page)
{
    return page == 0u || std::strcmp(recomp_guide_pages[page].chapter, recomp_guide_pages[page - 1u].chapter) != 0;
}

unsigned chapterCount()
{
    unsigned count = 0u;
    for (unsigned page = 0u; page < recomp_guide_page_count; ++page) count += startsChapter(page);
    return count;
}

unsigned firstPage(unsigned chapter)
{
    for (unsigned page = 0u; page < recomp_guide_page_count; ++page)
        if (startsChapter(page) && chapter-- == 0u) return page;
    return 0u;
}

unsigned chapterOf(unsigned page)
{
    unsigned chapter = 0u;
    for (unsigned at = 1u; at <= page; ++at) chapter += startsChapter(at);
    return chapter;
}

void update(std::uint16_t keys)
{
    if (guide.contents) {
        const unsigned count = chapterCount();
        if (keys & Up) guide.chapter = (guide.chapter + count - 1u) % count;
        if (keys & Down) guide.chapter = (guide.chapter + 1u) % count;
        if (keys & Back) {
            guide.open = false;
            guide.swallow = true;
        } else if (keys & Confirm) {
            guide.page = firstPage(guide.chapter);
            guide.contents = false;
        }
        return;
    }
    if (keys & Back) {
        guide.chapter = chapterOf(guide.page);
        guide.contents = true;
    } else if ((keys & (Right | Confirm)) && guide.page + 1u < recomp_guide_page_count) {
        ++guide.page;
    } else if ((keys & Left) && guide.page > 0u) {
        --guide.page;
    }
}

// One wrapped line; *stars* switch the highlight, which carries over to the next line.
void drawLine(float y, const std::string &line, std::uint32_t color, bool &highlight)
{
    float x = TextLeft;
    std::size_t start = 0u;
    for (;;) {
        const std::size_t star = line.find('*', start);
        const std::string run = line.substr(start, star == std::string::npos ? star : star - start);
        recomp_overlay_prose(x, y, Scale, highlight ? Yellow : color, run.c_str());
        x += Advance * static_cast<float>(run.size());
        if (star == std::string::npos) return;
        highlight = !highlight;
        start = star + 1u;
    }
}

std::size_t visible(const std::string &text)
{
    std::size_t count = 0u;
    for (const char c : text) count += c != '*';
    return count;
}

// Draws a page's text wrapped to the panel; returns where the last line ends.
float drawBody(const char *body)
{
    float y = TextTop, bottom = TextTop;
    const std::string text = body;
    for (std::size_t start = 0u; start <= text.size();) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string paragraph = text.substr(start, end - start);
        start = end + 1u;
        const bool heading = paragraph.compare(0u, 2u, "# ") == 0;
        if (heading) {
            paragraph.erase(0u, 2u);
            if (y > TextTop) y += ParagraphGap;
        }
        const std::uint32_t color = heading ? Yellow : White;
        bool highlight = false;
        std::string line;
        for (std::size_t at = 0u; at < paragraph.size();) {
            std::size_t space = paragraph.find(' ', at);
            if (space == std::string::npos) space = paragraph.size();
            const std::string word = paragraph.substr(at, space - at);
            at = space + 1u;
            if (!line.empty() && visible(line) + 1u + visible(word) > LineCharacters) {
                drawLine(y, line, color, highlight);
                y += LineStep;
                line.clear();
            }
            line += (line.empty() ? "" : " ") + word;
        }
        drawLine(y, line, color, highlight);
        bottom = y + 9.0f * Scale;
        y += LineStep + (heading ? 0.0f : ParagraphGap);
    }
    return bottom;
}

void draw()
{
    // Past the edges, to shade a wide window too.
    recomp_overlay_rect(-1000.0f, 0.0f, 2640.0f, 480.0f, Shade);
    recomp_overlay_rect(PanelLeft, PanelTop, PanelWidth, PanelHeight, Panel);
    recomp_overlay_rect(PanelLeft, PanelTop, PanelWidth, 4.0f, Blue);
    recomp_overlay_rect(TextLeft, 92.0f, 552.0f, 2.0f, Rule);
    recomp_overlay_rect(TextLeft, 426.0f, 552.0f, 2.0f, Rule);
    if (guide.contents) {
        recomp_overlay_text(TextLeft, 46.0f, 4.0f, White, "GUIDE");
        unsigned chapter = 0u;
        for (unsigned page = 0u; page < recomp_guide_page_count; ++page) {
            if (!startsChapter(page)) continue;
            const float y = 118.0f + 40.0f * static_cast<float>(chapter);
            const bool selected = chapter++ == guide.chapter;
            if (selected) recomp_overlay_rect(TextLeft, y - 8.0f, 552.0f, 37.0f, Blue);
            recomp_overlay_text(TextLeft + 16.0f, y, 3.0f, selected ? White : Gray, recomp_guide_pages[page].chapter);
        }
        recomp_overlay_text(TextLeft, 438.0f, Scale, Gray, "UP/DOWN CHOOSE   A READ   B MAIN MENU");
        return;
    }
    const RecompGuidePage &page = recomp_guide_pages[guide.page];
    char number[16];
    std::snprintf(number, sizeof number, "%u/%u", guide.page + 1u, recomp_guide_page_count);
    recomp_overlay_text(TextLeft, 36.0f, Scale, Gray, page.chapter);
    recomp_overlay_text(596.0f - recomp_overlay_text_width(number, Scale), 36.0f, Scale, Gray, number);
    recomp_overlay_text(TextLeft, 60.0f, 3.0f, White, page.title);
    drawBody(page.body);
    recomp_overlay_text(TextLeft, 438.0f, Scale, Gray, "LEFT/RIGHT TURN THE PAGE   B CONTENTS");
}

} // namespace

void recomp_guide_menu_install(void)
{
    guide.installed = true;
}

bool recomp_guide_menu_installed(void)
{
    return guide.installed;
}

void recomp_guide_menu_open(void)
{
    std::lock_guard<std::mutex> guard(guide.lock);
    if (!guide.installed) return;
    guide.open = true;
    guide.contents = true;
    guide.chapter = 0u;
    guide.pressed = 0u;
    guide.repeat = 0u;
}

void recomp_guide_menu_frame(bool main_menu)
{
    std::lock_guard<std::mutex> guard(guide.lock);
    if (guide.open && !main_menu) {
        guide.open = false;
        guide.swallow = true;
    }
    if (guide.open) {
        std::uint16_t down = 0u;
        for (const std::uint16_t held : guide.held) down |= held;
        std::uint16_t keys = guide.pressed;
        guide.pressed = 0u;
        // In the contents a held direction repeats after 300 ms, then every 67 ms, as in the online menu.
        const std::uint16_t directions = guide.contents ? down & (Up | Down) : 0u;
        if (directions == 0u || (keys & directions) != 0u) guide.repeat = 0u;
        else if (++guide.repeat >= 18u && (guide.repeat - 18u) % 4u == 0u) keys |= directions;
        update(keys);
    }
    if (guide.open) {
        if (!guide.drawn) recomp_d3d_draw_set_screen_mask(MenuMask, 1u);
        draw();
        recomp_overlay_screen_publish();
        guide.drawn = true;
    } else if (guide.drawn) {
        recomp_d3d_draw_set_screen_mask(nullptr, 0u);
        recomp_overlay_screen_publish(); // nothing queued: clears the screen
        guide.drawn = false;
    }
}

void recomp_guide_menu_filter(std::uint32_t port, RecompInputGamepad *pad)
{
    if (!guide.installed || pad == nullptr || port >= RECOMP_INPUT_PORT_COUNT) return;
    std::lock_guard<std::mutex> guard(guide.lock);
    const std::uint16_t keys = keysOf(*pad);
    const std::uint16_t edges = keys & ~guide.held[port];
    guide.held[port] = keys;
    if (guide.open) {
        guide.pressed |= edges;
    } else {
        if (!guide.swallow) return;
        std::uint16_t down = 0u;
        for (const std::uint16_t held : guide.held) down |= held;
        if (down == 0u) {
            guide.swallow = false;
            return;
        }
    }
    *pad = RecompInputGamepad{};
}
