#include "batch.h"
#include "xport_trace.h"

static uint32 option_find_named(uint32 node, uint32 name, uint32 next_offset)
{
    while (node != 0u) {
        uint32 left = node, offset = 0u;
        sint32 order = 0;
        while (r_u8(left) != 0u) {
            uint32 input = r_u8(left);
            uint32 a = draft_missing_call(0x8001E2ACu, input) & 0xFFu;
            uint32 other = r_u8(name + offset);
            uint32 b = draft_missing_call(0x8001E2ACu, other) & 0xFFu;
            if (b < a) { order = 1; break; }
            if (a < b) { order = -1; break; }
            order = 0;
            ++left;
            ++offset;
        }
        if (r_u8(name + offset) != 0u) order = -1;
        if (order == 0) return node;
        node = r_u32(node + next_offset);
    }
    return 0u;
}

static void option_sound(uint32 data, sint32 sample)
{
    uint32 bank = r_u32(data);
    uint32 voice, table, left, right, rate, variation;
    sint32 bank_id;
    if (bank == 0u) {
        w_u32(0x8007C218u, 0xFFFFFFFEu);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0xCu);
    w_u32(0x8007C374u, voice);
    w_u32(table + (uint32)sample * 4u, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10u);
    right = r_u8(bank + 0x11u);
    rate = r_u32(bank + 4u);
    variation = r_u32(bank + 8u);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

static void option_move_selection(uint32 screen, uint32 link, uint32 endpoint)
{
    sint32 count;
    uint32 selected, i = 0u;
    if (screen == 0u || r_u32(screen + endpoint) == 0u) return;
    count = r_s32(screen + 0x28u);
    selected = r_u32(screen + 0x1Cu);
    if (count <= 0) return;
    do {
        selected = r_u32(selected + link);
        if (selected == 0u) selected = r_u32(screen + endpoint);
        ++i;
        if (r_u8(selected + 0x51u) == 0u) {
            uint32 binding = r_u32(screen + 0x2Cu);
            w_u32(screen + 0x1Cu, selected);
            if (binding != 0u) w_u32(binding, r_u32(selected + 0x38u));
            return;
        }
        count = r_s32(screen + 0x28u);
    } while ((sint32)i < count);
}

void sub_800564AC(uint32 screen)
{
    uint32 data = r_u32(screen + 0x50u);
    uint32 group;
    FUNCTION_MARKER(0x800564ACu, "SHELL.BIN");
    shell_sub_8004E0BC(data, 0x8003A6B0u);
    w_u8(data + 0x14u, 0u);
    group = option_find_named(r_u32(screen + 0x20u), 0x8003A6C8u, 0xB4u);
    w_u8(group + 0x51u, 1u);
    w_u8(group + 0x50u, 1u);
}

void sub_800565D8(uint32 screen)
{
    FUNCTION_MARKER(0x800565D8u, "SHELL.BIN");
    shell_sub_8004E16C(r_u32(screen + 0x50u));
}

void sub_800565FC(uint32 screen)
{
    FUNCTION_MARKER(0x800565FCu, "SHELL.BIN");
    sub_800565D8(screen);
    shell_sub_80045328(r_u32(screen + 0x50u));
}

void sub_8005662C(uint32 screen, uint32 event)
{
    uint32 gate = r_u8(0x8007BB10u);
    uint32 data = r_u32(screen + 0x50u);
    FUNCTION_MARKER(0x8005662Cu, "SHELL.BIN");
    if (gate == 0u) return;
    if (r_u32(0x8007BB14u) == 2u) {
        uint32 next;
        w_u8(screen + 0x75u, 1u);
        if (r_u8(data + 0x14u) == 0u) {
            uint32 selected = r_u32(screen + 0x1Cu);
            next = r_u32(selected + 0x3Cu);
        } else {
            next = option_find_named(r_u32(0x8007BA6Cu), 0x8003A6D8u, 0x80u);
        }
        w_u32(0x8007BA68u, next);
        return;
    }
    if (event == 2u) {
        uint32 selected = r_u32(screen + 0x1Cu);
        uint32 id = r_u32(selected + 0x38u);
        sint32 sample = id == 0u ? 21 : id == 1u ? 31 : 20;
        option_sound(data, sample);
        shell_sub_8004DE14();
    } else if (event == 7u) {
        w_u8(data + 0x14u, 1u);
        shell_sub_8004DE14();
    } else if (event == 3u) {
        option_move_selection(screen, 0xB0u, 0x24u);
    } else if (event == 4u) {
        option_move_selection(screen, 0xB4u, 0x20u);
    }
}

void sub_80056A04(uint32 screen)
{
    FUNCTION_MARKER(0x80056A04u, "SHELL.BIN");
    shell_sub_8004E1B8(r_u32(screen + 0x50u), 0u);
}
