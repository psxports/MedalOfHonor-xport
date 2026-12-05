#include "batch.h"

static uint32 mission_event_find(uint32 node, uint32 name)
{
    uint32 offset, left, right;
    sint32 comparison;
    while (node)
    {
        offset = 0;
        comparison = 0;
        while (r_u8(node + offset))
        {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(name + offset)) comparison = -1;
        if (!comparison) return node;
        node = r_u32(node + 0x80);
    }
    return 0;
}

static uint32 mission_event_find_group(uint32 node, uint32 name)
{
    uint32 offset, left, right;
    sint32 comparison;
    while (node)
    {
        offset = 0;
        comparison = 0;
        while (r_u8(node + offset))
        {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(name + offset)) comparison = -1;
        if (!comparison) return node;
        node = r_u32(node + 0xB4);
    }
    return 0;
}

static uint32 mission_event_cycle_image(uint32 group, uint32 forward)
{
    uint32 node, attempts = 0, binding, disabled;
    sint32 count;
    if (!r_u32(group + (forward ? 0x78 : 0x7C))) return 0;
    count = r_s32(group + 0x80);
    node = r_u32(group + 0x74);
    if (count <= 0) return 0;
    do
    {
        node = r_u32(node + (forward ? 0xD0 : 0xCC));
        if (!node) node = r_u32(group + (forward ? 0x78 : 0x7C));
        disabled = r_u8(node + 0x3A);
        ++attempts;
        if (!disabled)
        {
            binding = r_u32(group + 0x84);
            w_u32(group + 0x74, node);
            if (binding) w_u32(binding, r_u32(node + 0xD8));
            return 1;
        }
    } while ((sint32)attempts < r_s32(group + 0x80));
    return 0;
}

static void mission_event_fallback(uint32 group, uint32 forward)
{
    uint32 node, next, binding;
    if (forward)
    {
        binding = r_u32(group + 0x84);
        if (binding)
        {
            node = r_u32(group + 0x74);
            w_u32(binding, r_u32(node + 0xD8));
        }
    }
    node = r_u32(group + 0x8C);
    if (node)
    {
        next = r_u32(node + (forward ? 0x138 : 0x134));
        w_u32(group + 0x8C, next);
        if (!next) w_u32(group + 0x8C, r_u32(group + (forward ? 0x90 : 0x94)));
    }
    binding = r_u32(group + 0x9C);
    if (binding)
    {
        node = r_u32(group + 0x8C);
        w_u32(binding, r_u32(node + 0x130));
    }
    node = r_u32(group + 0x60);
    if (node)
    {
        next = r_u32(node + (forward ? 0x80 : 0x7C));
        w_u32(group + 0x60, next);
        if (!next) w_u32(group + 0x60, r_u32(group + (forward ? 0x64 : 0x68)));
    }
}

void sub_8004FF60(uint32 screen, uint32 event)
{
    uint32 node, image, head, mission, level, value, forward;
    char name[64];
    FUNCTION_MARKER(0x8004FF60, "SHELL.BIN");
    if (!r_u8(0x8007BB10)) return;
    if (r_u32(0x8007BB14) == 2)
    {
        w_u8(screen + 0x75, 1);
        if (!r_u8(0x8007BB28))
        {
            node = r_u32(screen + 0x1C);
            value = r_u32(node + 0x3C);
            w_u32(0x8007BA68, value);
            return;
        }
        if (!r_u32(0x8007BB30))
        {
            value = r_u32(0x8007BB34);
            snprintf(name, sizeof(name), (const char *)draft_guest_pointer(0x8003A440, 12), (sint32)(value + 1u));
            node = shell_title_find_screen(0, name);
            w_u32(0x8007BA68, node);
            w_u8(0x8007BFD0, 0);
        }
        else
        {
            node = mission_event_find(r_u32(0x8007BA6C), 0x8003A44C);
            w_u32(0x8007BA68, node);
        }
        mission = r_u32(0x8007BB34);
        w_u32(0x80038674, mission);
        if (mission == 6) w_u32(0x80038674, 7);
        mission = r_u32(0x80038674);
        level = r_u32(0x8007BB30);
        w_u32(0x80038D94 + mission * 12, level);
        shell_sub_80062108(1);
        return;
    }
    if (event == 2)
    {
        shell_sub_8004DE14();
        return;
    }
    if (event == 5)
    {
        node = mission_event_find_group(r_u32(screen + 0x20), 0x8003A428);
        image = r_u32(node + 0x74);
        head = r_u32(screen + 0x20);
        value = r_u32(image + 0xD8);
        w_u32(0x8007BB34, value);
        node = mission_event_find_group(head, 0x8003A454);
        image = r_u32(node + 0x74);
        w_u8(0x8007BB28, 1);
        value = r_u32(image + 0xD8);
        w_u32(0x8007BB30, value);
        shell_sub_8004DE14();
        return;
    }
    if (event == 3 || event == 4)
    {
        node = r_u32(screen + 0x1C);
        if (node)
        {
            forward = event == 4;
            if (!mission_event_cycle_image(node, forward))
                mission_event_fallback(node, forward);
        }
        return;
    }
    if (event == 6)
        draft_missing_call(0x800519EC, screen, (uint32)1, (uint32)0);
    if (event == 7)
    {
        node = r_u32(screen + 0x1C);
        image = r_u32(node + 0x74);
        value = r_u32(image + 0xD8);
        draft_missing_call(0x800519EC, screen, (uint32)2, value + 1);
    }
}
