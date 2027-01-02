/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "guide_paint.h"

#include <string.h>

#ifdef RECOMP_FULL_PROGRAM
#include "guide_menu.h"
#include "kernel_abi.h"

/* Seams into generated code, all of it the game's own menu drawing
   (docs/wayfinder/research/game-ui-construction.md):

   - 0x0008DD10 draws a list widget. Its widget record is the first argument;
     0x5C5888 is list 0, the one the main menu uses. While the guide is open
     the guide is drawn in its place, at the same point of the menus' pass,
     so what it queues is drawn and cleared with the rest of that frame.
   - 0x0008B7F0 draws the logo over the main menu, another widget of the same
     pass. Nothing is drawn for it while the guide is open.
   - 0x00037F80 resets the drawing offset, opacity and scale kept from
     0xEB6660.
   - 0x00094FD0 copies the frame so far, blurs it and queues it on a layer:
     EDI is an options block, the arguments the layer and two zeros.
   - 0x0008C910 queues a full-screen quad of the color in ECX on a layer.
     Controller Settings and the other settings screens start with these two.
   - 0x000982E0 queues a frame from a 20-byte descriptor. Style 4 is the lists'
     button and style 0 the message panel's glass.
   - 0x00093A80 queues a line of text from a 24-byte descriptor, and
     0x000962C0 measures one (EDI is its font block, ST0 the answer). */
enum {
    LIST_DRAW = 0x0008DD10u,
    LOGO_DRAW = 0x0008B7F0u,
    MAIN_LIST = 0x005C5888u,
    DRAW_RESET = 0x00037F80u,
    BLUR = 0x00094FD0u,
    SHADE = 0x0008C910u,
    SHADE_COLOR = 0xff808080u,
    FRAME = 0x000982E0u,
    TEXT = 0x00093A80u,
    TEXT_WIDTH = 0x000962C0u,
    LAYER_BACKDROP = 5,
    STYLE_PANEL = 0,
    STYLE_BUTTON = 4,
    /* The lists' own numbers: a button and its text at full size, the size of
       those not chosen, and the text shadows of both. */
    BUTTON_WIDTH = 0x10A,
    BUTTON_HEIGHT = 0x2A,
    TEXT_SIZE = 0x51,
    SHADOW_CHOSEN = 0x2A26,
    SHADOW = 0x261A,
    FONT = 3,
    LANGUAGE_ENGLISH = 1,
    BLOCK_TEXT = 0x40u,
    BLOCK_SIZE = 0x140u,
};
static const float BUTTON_SMALL = 0.875f;

void sub_0008DD10(void);
void sub_0008B7F0(void);

static uint32_t block; /* descriptors, then the text, for the guest to read */

typedef struct GuestCall {
    uint32_t eax, ecx, edx, edi;
    uint32_t arguments[4];
} GuestCall;

/* Calls a cdecl guest function and leaves every register as it was; returns
   what it left in ST0. */
static double call_guest(uint32_t address, GuestCall call)
{
    const RecompRegisters registers = recomp_runtime.registers;
    RecompFpuContext fpu;
    recomp_fpu_context_save(&fpu);
    recomp_runtime.registers.esp -= 20u;
    *recomp_memory_u32(recomp_runtime.registers.esp) = 0u;
    for (uint32_t i = 0u; i < 4u; ++i) {
        *recomp_memory_u32(recomp_runtime.registers.esp + 4u + i * 4u) = call.arguments[i];
    }
    recomp_runtime.registers.eax = call.eax;
    recomp_runtime.registers.ecx = call.ecx;
    recomp_runtime.registers.edx = call.edx;
    recomp_runtime.registers.edi = call.edi;
    (void)recomp_dispatch(address);
    double result = recomp_runtime.fpu_stack[recomp_runtime.fpu_top & 7u];
    recomp_runtime.registers = registers;
    recomp_fpu_context_restore(&fpu);
    return result;
}

static uint32_t bits(float value)
{
    uint32_t word;
    memcpy(&word, &value, sizeof word);
    return word;
}

static uint32_t guest_block(const char *text)
{
    if (block == 0u) block = recomp_kernel_allocate_pool(BLOCK_SIZE);
    if (block != 0u && text != NULL) {
        char copy[BLOCK_SIZE - BLOCK_TEXT] = {0};
        strncpy(copy, text, sizeof copy - 1u);
        recomp_guest_store(block + BLOCK_TEXT, copy, sizeof copy);
    }
    return block;
}

static uint16_t sixteenths(float pixels)
{
    return (uint16_t)(int16_t)(pixels * 16.0f);
}

/* A descriptor's text size, where 128 is the font's own. */
static uint32_t text_size(float scale)
{
    return (uint32_t)(scale * TEXT_SIZE + 0.5f);
}

static void frame(float x, float y, float width, float height, uint8_t align, uint32_t style)
{
    uint32_t at = guest_block(NULL);
    if (at == 0u) return;
    *recomp_memory_u16(at) = sixteenths(x);
    *recomp_memory_u16(at + 2u) = sixteenths(y);
    *recomp_memory_u16(at + 4u) = sixteenths(width);
    *recomp_memory_u16(at + 6u) = sixteenths(height);
    *recomp_memory_u32(at + 8u) = (uint32_t)align << 8 | 0x00ff0000u; /* layer 0, opaque */
    *recomp_memory_u32(at + 0xCu) = 0xffu;
    *recomp_memory_u32(at + 0x10u) = style;
    call_guest(FRAME, (GuestCall){.arguments = {at}});
}

static void line(float x, float y, RecompGuideAlign align, float scale, uint32_t argb, uint32_t limit,
    uint16_t shadow, const char *text)
{
    uint32_t at = guest_block(text);
    if (at == 0u) return;
    *recomp_memory_u32(at) = 0x01070018u;
    *recomp_memory_u32(at + 4u) = at + BLOCK_TEXT;
    *recomp_memory_u32(at + 8u) = 0xff000000u; /* opaque; the place is in the arguments */
    *recomp_memory_u32(at + 0xCu) = argb;
    /* Vertically centered; 0x1000 kerns. */
    *recomp_memory_u32(at + 0x10u) =
        limit << 20 | FONT << 16 | 0x1000u | LANGUAGE_ENGLISH << 8 | 4u | (uint32_t)align;
    *recomp_memory_u32(at + 0x14u) = (uint32_t)shadow << 16 | text_size(scale) * 0x101u;
    call_guest(TEXT, (GuestCall){.arguments = {at, sixteenths(x), sixteenths(y), 0u}});
}

void recomp_guide_paint_backdrop(void)
{
    uint32_t at = guest_block(NULL);
    if (at == 0u) return;
    for (uint32_t i = 0u; i < 0x10u; i += 4u) *recomp_memory_u32(at + i) = 0u;
    *recomp_memory_u32(at) = 0x00010101u;
    call_guest(BLUR, (GuestCall){.edi = at, .arguments = {LAYER_BACKDROP}});
    call_guest(SHADE, (GuestCall){.ecx = SHADE_COLOR, .arguments = {LAYER_BACKDROP}});
    call_guest(DRAW_RESET, (GuestCall){0});
}

void recomp_guide_paint_text(float x, float y, RecompGuideAlign align, float scale, uint32_t argb, const char *text)
{
    line(x, y, align, scale, argb, 0u, SHADOW, text);
}

float recomp_guide_text_width(float scale, const char *text)
{
    uint32_t at = guest_block(text);
    if (at == 0u) return 0.0f;
    *recomp_memory_u32(at) = FONT;
    *recomp_memory_u32(at + 4u) = at + BLOCK_TEXT;
    *recomp_memory_u32(at + 8u) = 0x00010000u | LANGUAGE_ENGLISH; /* kerned */
    return (float)call_guest(TEXT_WIDTH,
        (GuestCall){.edi = at, .arguments = {bits((float)text_size(scale) / 128.0f)}});
}

void recomp_guide_paint_button(float x, float y, bool chosen, const char *label)
{
    float size = chosen ? 1.0f : BUTTON_SMALL;
    frame(x, y, BUTTON_WIDTH * size, BUTTON_HEIGHT * size, 5u, STYLE_BUTTON);
    line(x, y, RECOMP_GUIDE_CENTER, size, chosen ? RECOMP_GUIDE_YELLOW : RECOMP_GUIDE_WHITE,
        (uint32_t)((BUTTON_WIDTH - 0x1E) * size), chosen ? SHADOW_CHOSEN : SHADOW, label);
}

void recomp_guide_paint_panel(float x, float y, float width, float height)
{
    frame(x, y, width, height, 0u, STYLE_PANEL);
}

/* Returns to the caller the way a widget's draw does. */
static void drawn(void)
{
    recomp_runtime.registers.eax = 1u;
    recomp_runtime.registers.esp += 4u;
}

static void draw_list(void)
{
    if (*recomp_memory_u32(recomp_runtime.registers.esp + 4u) == MAIN_LIST && recomp_guide_menu_paint()) drawn();
    else sub_0008DD10();
}

static void draw_logo(void)
{
    if (recomp_guide_menu_is_open()) drawn();
    else sub_0008B7F0();
}

RecompFunction recomp_guide_paint_lookup_manual(uint32_t guest_address)
{
    switch (guest_address) {
    case LIST_DRAW: return draw_list;
    case LOGO_DRAW: return draw_logo;
    default: return NULL;
    }
}
#else
RecompFunction recomp_guide_paint_lookup_manual(uint32_t guest_address)
{
    (void)guest_address;
    return NULL;
}
#endif
