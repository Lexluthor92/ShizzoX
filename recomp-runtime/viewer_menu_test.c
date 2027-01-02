/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The main menu's added rows, on synthetic guest memory; no retail data or
   generated code. */
#define RECOMP_FULL_PROGRAM
#include "viewer_menu_adapter.c"

#include <setjmp.h>
#include <stdarg.h>

RecompRuntime recomp_runtime;
static uint8_t memory[RECOMP_XBOX_RAM_SIZE];
uint8_t *recomp_fast_ram;

uint8_t *recomp_memory(uint32_t address, size_t size)
{
    if (address > sizeof memory || size > sizeof memory - address) {
        fprintf(stderr, "viewer menu memory out of bounds: address=%u size=%zu\n", address, size);
        abort();
    }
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

enum { TEST_STACK = 0x00600000u, TEST_POOL = 0x00700000u, TEST_TEXT = 0x00720000u };

static uint32_t pool = TEST_POOL;
uint32_t recomp_kernel_allocate_pool(uint32_t size)
{
    uint32_t block = pool;
    pool += (size + 15u) & ~15u;
    return block;
}

static bool guide;
static unsigned guide_opened, updates;
static jmp_buf stopped;
static uint32_t list_rows, list_y;
bool recomp_guide_menu_installed(void) { return guide; }
void recomp_guide_menu_open(void) { ++guide_opened; }
void recomp_stop(int fallback_code, const char *stop_id_format, ...)
{
    (void)fallback_code;
    (void)stop_id_format;
    longjmp(stopped, 1);
}

bool recomp_dispatch(uint32_t address)
{
    if (address != LIST_CREATE) return false;
    list_rows = *recomp_memory_u32(recomp_runtime.registers.esp + 4u);
    list_y = *recomp_memory_u32(recomp_runtime.registers.esp + 8u);
    return true;
}

/* The game's own setup: its two items. */
void sub_000F3B30(void)
{
    *recomp_memory_u32(ITEM_COUNT) = 2u;
    *recomp_memory_u32(ITEM_TEXTS) = TEST_TEXT;
    *recomp_memory_u32(ITEM_TEXTS + 4u) = TEST_TEXT + 16u;
    strcpy((char *)recomp_memory(TEST_TEXT, 16u), "VACATION");
    strcpy((char *)recomp_memory(TEST_TEXT + 16u, 16u), "MATCH");
}
void sub_000F3E40(void) { ++updates; }

void recomp_d3d_draw_set_screen_mask(const float rects[][4], uint32_t count) { (void)rects; (void)count; }
void recomp_d3d_draw_set_hidden_buffers(uint32_t first, uint32_t end) { (void)first; (void)end; }
void recomp_d3d_frame_adapter_hold_present(uint32_t reason, bool hold) { (void)reason; (void)hold; }
void recomp_d3d_frame_adapter_reset(void) {}
void recomp_actor_pose_choose(uint32_t actor) { (void)actor; }
void recomp_actor_pose_set_hidden(uint32_t mask) { (void)mask; }
void recomp_suit_switch_frame(uint32_t frame) { (void)frame; }
void recomp_free_camera_set_active(bool active) { (void)active; }
bool recomp_free_camera_active(void) { return false; }
void recomp_free_camera_frame_character(void) {}
void recomp_free_camera_overlay(bool viewer) { (void)viewer; }
void recomp_scene_freeze_set(bool frozen) { (void)frozen; }
void recomp_scene_freeze_set_overlay_hidden(bool hidden) { (void)hidden; }
void recomp_scene_freeze_set_tick_hook(RecompSceneFreezeFrameHook hook) { (void)hook; }
bool recomp_input_host_key(RecompInputHostKey key) { (void)key; return false; }

static int failures;
static void check(bool condition, const char *what)
{
    if (condition) return;
    fprintf(stderr, "viewer menu test failed: %s (viewer %d, guide %d)\n", what, enabled, guide);
    ++failures;
}

static bool row_is(uint32_t row, const char *text)
{
    return strcmp((const char *)recomp_memory(*recomp_memory_u32(ITEM_TEXTS + row * 4u), 16u), text) == 0;
}

static void confirm(uint32_t row)
{
    *recomp_memory_u32(MAIN_MENU_CURSOR) = row;
    main_menu_update();
}

static void run(bool viewer_on, bool guide_on)
{
    enabled = viewer_on;
    guide = guide_on;
    *recomp_memory_u32(MAIN_MENU_CURSOR) = 0u;
    main_menu_setup();
    const uint32_t rows = 3u + viewer_on + guide_on;
    check(list_rows == rows && *recomp_memory_u32(ITEM_COUNT) == rows, "the list has its rows");
    check(list_y == (rows > 4u ? 280u : 320u), "the list starts below the logo while its last row fits");
    check(row_is(0u, "VACATION") && row_is(1u, "MATCH"), "the game's own items come first");
    check(!viewer_on || row_is(2u, "MODEL VIEWER"), "MODEL VIEWER is third");
    check(!guide_on || row_is(rows - 2u, "GUIDE"), "GUIDE is above QUIT");
    check(row_is(rows - 1u, "QUIT"), "QUIT is last");

    guide_opened = updates = 0u;
    if (setjmp(stopped) == 0) {
        for (uint32_t row = 0u; row + 1u < rows; ++row) {
            confirm(row);
            check(guide_opened == (guide_on && row + 2u == rows), "only GUIDE opens the guide");
            check(requested == (viewer_on && row >= 2u), "only MODEL VIEWER asks for the viewer");
        }
        check(updates == rows - 1u, "the game's update always runs");
        confirm(rows - 1u);
        check(false, "QUIT stops the run");
    }
    requested = false;
    session = VIEWER_IDLE;
}

int main(void)
{
    recomp_runtime.registers.esp = TEST_STACK;
    *recomp_memory_u32(MENU_PHASE) = MENU_PHASE_RUNNING;
    *recomp_memory(MENU_PORTS + 1u, 1u) = 1u;
    *recomp_memory(PORT_ACTIVE, 1u) = 1u;
    *recomp_memory_u32(PORT_PRESSED) = 0x10u;
    for (int i = 0; i < 4; ++i) run((i & 1) != 0, (i & 2) != 0);
    if (failures != 0) return 1;
    printf("viewer menu test passed\n");
    return 0;
}
