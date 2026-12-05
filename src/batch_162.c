#include "batch.h"

static uint32 medals_find_named(uint32 item, uint32 name)
{
    while (item) {
        uint32 index = 0, equal = 1;
        uint8 left, right;
        while (r_u8(item + index)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(item + index));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + index));
            if (left != right) { equal = 0; break; }
            ++index;
        }
        right = r_u8(name + index);
        if (equal && !right) return item;
        item = r_u32(item + 0xB4);
    }
    return 0;
}

static uint32 medals_find_id(uint32 screen, uint32 id)
{
    uint32 count, item;
    if (!screen || (sint32)id < 0) return 0;
    count = r_u32(screen + 0x28) - 1;
    if ((sint32)count < (sint32)id) return 0;
    item = r_u32(screen + 0x20);
    while (item) {
        if (r_u32(item + 0x38) == id) return item;
        item = r_u32(item + 0xB4);
    }
    return 0;
}

static void medals_cycle_item(uint32 screen, uint32 reverse)
{
    uint32 item, count, visited = 0, binding;
    uint32 head = reverse ? 0x20 : 0x24;
    uint32 next = reverse ? 0xB4 : 0xB0;
    if (!screen || !r_u32(screen + head)) return;
    count = r_u32(screen + 0x28);
    item = r_u32(screen + 0x1C);
    if ((sint32)count <= 0) return;
    do {
        item = r_u32(item + next);
        if (!item) item = r_u32(screen + head);
        ++visited;
        if (!r_u8(item + 0x51)) {
            binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, item);
            if (binding) w_u32(binding, r_u32(item + 0x38));
            return;
        }
        count = r_u32(screen + 0x28);
    } while ((sint32)visited < (sint32)count);
}

void sub_80069EE4(uint32 screen)
{
    uint32 data, id, mask = 1, item, flags, disabled, head;
    FUNCTION_MARKER(0x80069EE4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003B4D8);
    w_u8(data + 0x14, 0);
    for (id = 0; id < 11; ++id) {
        if (id == 6) mask <<= 1;
        item = medals_find_id(screen, id);
        flags = r_u32(0x8003869C);
        disabled = (flags & mask) == 0;
        w_u8(item + 0x51, disabled);
        w_u8(item + 0x50, disabled);
        mask <<= 1;
    }
    flags = r_u32(0x8003869C);
    if (flags & 0x800) {
        head = r_u32(screen + 0x20);
        item = medals_find_named(head, 0x8003B4F0);
        w_u8(item + 0x51, 1);
        w_u8(item + 0x50, 1);
        head = r_u32(screen + 0x20);
        item = medals_find_named(head, 0x8003B500);
        w_u8(item + 0x51, 1);
        w_u8(item + 0x50, 1);
    } else if (flags & 0x400) {
        head = r_u32(screen + 0x20);
        item = medals_find_named(head, 0x8003B4F0);
        w_u8(item + 0x51, 1);
        w_u8(item + 0x50, 1);
    }
    item = r_u32(screen + 0x20);
    while (item) {
        if (!r_u8(item + 0x51)) break;
        item = r_u32(item + 0xB4);
    }
    if (!item) item = r_u32(screen + 0x20);
    w_u32(screen + 0x1C, item);
}

void sub_8006A2D8(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006A2D8, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_8006A2FC(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006A2FC, "SHELL.BIN");
    sub_8006A2D8(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_8006A32C(uint32 screen, uint32 event)
{
    uint32 active, data, target, item;
    FUNCTION_MARKER(0x8006A32C, "SHELL.BIN");
    active = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!active) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (r_u8(data + 0x14)) target = shell_title_find_screen(0x8003B510, NULL);
        else {
            item = r_u32(screen + 0x1C);
            target = r_u32(item + 0x3C);
        }
        w_u32(0x8007BA68, target);
        return;
    }
    if (event == 2) {
        shell_sub_8004DE14();
        return;
    }
    if (event == 7) {
        w_u8(data + 0x14, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3) medals_cycle_item(screen, 0);
    if (event == 4) medals_cycle_item(screen, 1);
}

void sub_8006A5DC(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8006A5DC, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E1B8(data, 0);
}
