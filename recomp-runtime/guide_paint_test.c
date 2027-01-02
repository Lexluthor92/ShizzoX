/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the guide asks of the game's menu routines, on synthetic guest memory;
   no retail data or generated code. */
#define RECOMP_FULL_PROGRAM
#include "guide_paint.c"

#include <stdio.h>
#include <stdlib.h>

RecompRuntime recomp_runtime;
static uint8_t memory[RECOMP_XBOX_RAM_SIZE];
uint8_t *recomp_fast_ram;

uint8_t *recomp_memory(uint32_t address, size_t size)
{
    if (address > sizeof memory || size > sizeof memory - address) abort();
    return memory + address;
}
uint32_t *recomp_memory_u32_checked(uint32_t address) { return (uint32_t *)recomp_memory(address, 4); }
uint16_t *recomp_memory_u16(uint32_t address) { return (uint16_t *)recomp_memory(address, 2); }
void recomp_guest_store(uint32_t address, const void *source, size_t size)
{
    memcpy(recomp_memory(address, size), source, size);
}
void recomp_fpu_context_save(RecompFpuContext *context) { (void)context; }
void recomp_fpu_context_restore(const RecompFpuContext *context) { (void)context; }

enum { TEST_STACK = 0x00600000u, TEST_BLOCK = 0x00700000u };
uint32_t recomp_kernel_allocate_pool(uint32_t size) { return size == BLOCK_SIZE ? TEST_BLOCK : 0u; }

static struct {
    uint32_t address, ecx, edi, arguments[4];
} calls[8];
static unsigned count, lists, logos, painted;
static bool open;

bool recomp_dispatch(uint32_t address)
{
    if (count == 8u) abort();
    calls[count].address = address;
    calls[count].ecx = recomp_runtime.registers.ecx;
    calls[count].edi = recomp_runtime.registers.edi;
    for (uint32_t i = 0u; i < 4u; ++i) {
        calls[count].arguments[i] = *recomp_memory_u32(recomp_runtime.registers.esp + 4u + i * 4u);
    }
    ++count;
    recomp_runtime.registers.eax = 0xDEADu;
    recomp_runtime.registers.esp += 4u;
    recomp_runtime.fpu_stack[recomp_runtime.fpu_top & 7u] = 42.0;
    return true;
}

void sub_0008DD10(void) { ++lists; }
void sub_0008B7F0(void) { ++logos; }
bool recomp_guide_menu_is_open(void) { return open; }
bool recomp_guide_menu_paint(void)
{
    painted += open;
    return open;
}

static int failures;
static void check(bool condition, const char *what)
{
    if (condition) return;
    fprintf(stderr, "guide paint test failed: %s\n", what);
    ++failures;
}

static void widget(uint32_t address, uint32_t record)
{
    recomp_runtime.registers.esp = TEST_STACK;
    *recomp_memory_u32(TEST_STACK + 4u) = record;
    recomp_guide_paint_lookup_manual(address)();
}

int main(void)
{
    widget(LIST_DRAW, MAIN_LIST);
    widget(LOGO_DRAW, 0u);
    check(lists == 1u && logos == 1u && painted == 0u, "closed, the menu draws itself");
    open = true;
    widget(LIST_DRAW, MAIN_LIST);
    check(painted == 1u && lists == 1u && recomp_runtime.registers.eax == 1u &&
        recomp_runtime.registers.esp == TEST_STACK + 4u, "open, the guide takes the list's place and returns");
    widget(LIST_DRAW, MAIN_LIST + 0xD0u);
    check(painted == 1u && lists == 2u, "another list is left alone");
    widget(LOGO_DRAW, 0u);
    check(logos == 1u && recomp_runtime.registers.esp == TEST_STACK + 4u, "the logo is left out");
    check(recomp_guide_paint_lookup_manual(0x1234u) == NULL, "nothing else is taken over");

    recomp_runtime.registers.esp = TEST_STACK;
    recomp_runtime.registers.eax = 7u;
    recomp_guide_paint_backdrop();
    check(count == 3u && calls[0].address == BLUR && calls[0].edi == TEST_BLOCK &&
        calls[0].arguments[0] == LAYER_BACKDROP && calls[1].address == SHADE && calls[1].ecx == SHADE_COLOR &&
        calls[2].address == DRAW_RESET, "the backdrop is blurred, dimmed and the drawing state reset");
    check(recomp_runtime.registers.eax == 7u && recomp_runtime.registers.esp == TEST_STACK,
        "the registers are kept");

    count = 0u;
    recomp_guide_paint_text(56.0f, 45.5f, RECOMP_GUIDE_RIGHT, 1.0f, RECOMP_GUIDE_GREEN, "@A Read");
    check(count == 1u && calls[0].address == TEXT && calls[0].arguments[0] == TEST_BLOCK &&
        calls[0].arguments[1] == 56u * 16u && calls[0].arguments[2] == 45u * 16u + 8u, "text is placed in sixteenths");
    check(*recomp_memory(TEST_BLOCK + 0xBu, 1u) == 0xFFu &&
        *recomp_memory_u32(TEST_BLOCK + 0xCu) == RECOMP_GUIDE_GREEN &&
        (*recomp_memory_u32(TEST_BLOCK + 0x10u) & 0xFFu) == 6u &&
        *recomp_memory(TEST_BLOCK + 0x14u, 1u) == TEXT_SIZE &&
        strcmp((const char *)recomp_memory(*recomp_memory_u32(TEST_BLOCK + 4u), 8u), "@A Read") == 0,
        "its descriptor has the opacity, color, alignment, size and text");
    check(recomp_guide_text_width(1.0f, "Read") == 42.0f && calls[1].edi == TEST_BLOCK, "a width comes back");

    count = 0u;
    recomp_guide_paint_button(194.0f, 116.0f, false, "TIPS");
    check(count == 2u && calls[0].address == FRAME && calls[1].address == TEXT, "a button is a frame and a label");
    static char longest[2u * BLOCK_SIZE];
    memset(longest, 'a', sizeof longest - 1u);
    recomp_guide_paint_text(0.0f, 0.0f, RECOMP_GUIDE_LEFT, 1.0f, RECOMP_GUIDE_WHITE, longest);
    check(*recomp_memory(TEST_BLOCK + BLOCK_SIZE - 1u, 1u) == 0u && *recomp_memory(TEST_BLOCK + BLOCK_SIZE, 1u) == 0u,
        "a long text stays in its block");

    if (failures != 0) return 1;
    printf("guide paint test passed\n");
    return 0;
}
