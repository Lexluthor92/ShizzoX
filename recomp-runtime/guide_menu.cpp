/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "guide_menu.h"

#include "guide_paint.h"
#include "guide_text.h"
#include "input_pulse_source.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace {

enum Key : std::uint16_t { Up = 1u, Down = 2u, Left = 4u, Right = 8u, Confirm = 0x10u, Back = 0x20u };

// Pixels of the menu's 720 x 480 screen, after its Controller Settings screen.
constexpr float TitleLeft = 56.0f, TitleRight = 664.0f, TitleTop = 45.0f, SubtitleLeft = 80.0f, SubtitleTop = 78.0f;
constexpr float ListCenter = 194.0f, ListTop = 116.0f, ListStep = 38.0f;
constexpr float AsideLeft = 370.0f, AsideStep = 30.0f;
constexpr float PanelLeft = 56.0f, PanelTop = 400.0f, PanelWidth = 608.0f, PanelHeight = 44.0f;
constexpr float HelpLeft = 72.0f, HelpTop = 421.0f;
constexpr float TextLeft = 80.0f, TextRight = 664.0f, TextTop = 110.0f, TextBottom = 386.0f;
constexpr float TitleScale = 1.6f, SubtitleScale = 0.875f, HelpScale = 0.9f, TextScale = 0.84f;
constexpr float LineStep = 21.0f, HeadingGap = 6.0f;

struct Guide {
    std::mutex lock; // the game may sample pads on another guest thread than it presents from
    bool installed = false, open = false, contents = true;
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

// A page's wrapped lines, measured with the game's font once per page.
struct Run {
    float x;
    std::uint32_t color;
    std::string text;
};
struct Line {
    float y;
    std::vector<Run> runs;
};

std::vector<Line> layOut(const char *body)
{
    std::vector<Line> lines;
    const float space = recomp_guide_text_width(TextScale, "n n") - recomp_guide_text_width(TextScale, "nn");
    float y = TextTop;
    const std::string text = body;
    for (std::size_t start = 0u; start <= text.size();) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string paragraph = text.substr(start, end - start);
        start = end + 1u;
        const bool heading = paragraph.compare(0u, 2u, "# ") == 0;
        if (heading) {
            paragraph.erase(0u, 2u);
            if (!lines.empty()) y += HeadingGap;
        }
        bool highlight = false;
        float x = TextLeft;
        lines.push_back({y, {}});
        for (std::size_t at = 0u; at < paragraph.size();) {
            std::size_t gap = paragraph.find(' ', at);
            if (gap == std::string::npos) gap = paragraph.size();
            // One word, in runs: *stars* switch the highlight.
            std::vector<Run> word;
            float width = 0.0f;
            for (std::size_t from = at; from < gap;) {
                const std::size_t star = std::min(paragraph.find('*', from), gap);
                if (star > from) {
                    const std::string piece = paragraph.substr(from, star - from);
                    word.push_back({width, heading ? RECOMP_GUIDE_GREEN : highlight ? RECOMP_GUIDE_YELLOW
                        : RECOMP_GUIDE_WHITE, piece});
                    width += recomp_guide_text_width(TextScale, piece.c_str());
                }
                if (star == gap) break;
                highlight = !highlight;
                from = star + 1u;
            }
            at = gap + 1u;
            if (x > TextLeft && x + width > TextRight) {
                y += LineStep;
                x = TextLeft;
                lines.push_back({y, {}});
            }
            for (Run &run : word) {
                run.x += x;
                lines.back().runs.push_back(std::move(run));
            }
            x += width + space;
        }
        y += LineStep;
    }
    return lines;
}

void paintContents()
{
    recomp_guide_paint_text(TitleLeft, TitleTop, RECOMP_GUIDE_LEFT, TitleScale, RECOMP_GUIDE_GREEN, "GUIDE");
    unsigned chapter = 0u, aside = 0u;
    for (unsigned page = 0u; page < recomp_guide_page_count; ++page) {
        if (startsChapter(page)) {
            recomp_guide_paint_button(ListCenter, ListTop + ListStep * static_cast<float>(chapter),
                chapter == guide.chapter, recomp_guide_pages[page].chapter);
            ++chapter;
        }
        if (chapterOf(page) == guide.chapter)
            recomp_guide_paint_text(AsideLeft, ListTop + AsideStep * static_cast<float>(aside++), RECOMP_GUIDE_LEFT,
                HelpScale, RECOMP_GUIDE_WHITE, recomp_guide_pages[page].title);
    }
    recomp_guide_paint_panel(PanelLeft, PanelTop, PanelWidth, PanelHeight);
    recomp_guide_paint_text(HelpLeft, HelpTop, RECOMP_GUIDE_LEFT, HelpScale, RECOMP_GUIDE_WHITE,
        "@A Read   @B Main menu");
}

void paintPage()
{
    static unsigned laidOut = ~0u;
    static std::vector<Line> lines;
    const RecompGuidePage &page = recomp_guide_pages[guide.page];
    if (laidOut != guide.page) {
        lines = layOut(page.body);
        laidOut = guide.page;
        if (lines.back().y > TextBottom)
            std::fprintf(stderr, "recomp guide: page %u ends at %.0f, past %.0f\n", guide.page + 1u,
                lines.back().y, TextBottom);
    }
    char number[16];
    std::snprintf(number, sizeof number, "%u/%u", guide.page + 1u, recomp_guide_page_count);
    recomp_guide_paint_text(TitleLeft, TitleTop, RECOMP_GUIDE_LEFT, TitleScale, RECOMP_GUIDE_GREEN, page.chapter);
    recomp_guide_paint_text(TitleRight, TitleTop, RECOMP_GUIDE_RIGHT, SubtitleScale, RECOMP_GUIDE_WHITE, number);
    recomp_guide_paint_text(SubtitleLeft, SubtitleTop, RECOMP_GUIDE_LEFT, SubtitleScale, RECOMP_GUIDE_YELLOW,
        page.title);
    for (const Line &line : lines)
        for (const Run &run : line.runs)
            recomp_guide_paint_text(run.x, line.y, RECOMP_GUIDE_LEFT, TextScale, run.color, run.text.c_str());
    recomp_guide_paint_panel(PanelLeft, PanelTop, PanelWidth, PanelHeight);
    recomp_guide_paint_text(HelpLeft, HelpTop, RECOMP_GUIDE_LEFT, HelpScale, RECOMP_GUIDE_WHITE,
        "Left, Right: turn the page   @B Contents");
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

bool recomp_guide_menu_is_open(void)
{
    std::lock_guard<std::mutex> guard(guide.lock);
    return guide.open;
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
}

bool recomp_guide_menu_paint(void)
{
    std::lock_guard<std::mutex> guard(guide.lock);
    if (!guide.open) return false;
    recomp_guide_paint_backdrop();
    if (guide.contents) paintContents();
    else paintPage();
    return true;
}

void recomp_guide_menu_filter(std::uint32_t port, RecompInputGamepad *pad)
{
    if (!guide.installed || port >= RECOMP_INPUT_PORT_COUNT) return;
    std::lock_guard<std::mutex> guard(guide.lock);
    if (pad == nullptr) {
        guide.held[port] = 0u;
        return;
    }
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
