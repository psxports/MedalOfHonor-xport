#include "batch.h"

/* the caller has already checked a positive image count */
static uint32 mpname_choose_image(uint32 group, uint32 image, uint32 forward)
{
    uint32 visited = 0;
    uint32 link_offset = forward ? 0xD0 : 0xCC;
    uint32 head_offset = forward ? 0x78 : 0x7C;
    for (;;)
    {
        uint8 disabled;
        image = r_u32(image + link_offset);
        if (image == 0)
            image = r_u32(group + head_offset);
        disabled = r_u8(image + 0x3A);
        ++visited;
        if (disabled == 0)
        {
            uint32 binding = r_u32(group + 0x84);
            w_u32(group + 0x74, image);
            if (binding != 0)
                w_u32(binding, r_u32(image + 0xD8));
            return 1;
        }
        if ((sint32)visited >= r_s32(group + 0x80))
            return 0;
    }
}

/* some vertical branches retain an image read before the group checks */
static void mpname_cycle_group(uint32 group, uint32 forward, uint32 image, uint32 image_loaded)
{
    uint32 head_offset = forward ? 0x78 : 0x7C;
    uint32 widget_link = forward ? 0x138 : 0x134;
    uint32 widget_head = forward ? 0x90 : 0x94;
    uint32 animation_link = forward ? 0x80 : 0x7C;
    uint32 animation_head = forward ? 0x64 : 0x68;
    uint32 binding;
    uint32 node;
    uint32 next;
    if (group == 0)
        return;
    if (r_u32(group + head_offset) != 0)
    {
        sint32 count = r_s32(group + 0x80);
        if (image_loaded == 0)
            image = r_u32(group + 0x74);
        if (count > 0 && mpname_choose_image(group, image, forward) != 0)
            return;
    }
    if (forward != 0)
    {
        binding = r_u32(group + 0x84);
        if (binding != 0)
        {
            node = r_u32(group + 0x74);
            w_u32(binding, r_u32(node + 0xD8));
        }
    }
    node = r_u32(group + 0x8C);
    if (node != 0)
    {
        next = r_u32(node + widget_link);
        w_u32(group + 0x8C, next);
        if (next == 0)
            w_u32(group + 0x8C, r_u32(group + widget_head));
    }
    binding = r_u32(group + 0x9C);
    if (binding != 0)
    {
        node = r_u32(group + 0x8C);
        w_u32(binding, r_u32(node + 0x130));
    }
    node = r_u32(group + 0x60);
    if (node != 0)
    {
        next = r_u32(node + animation_link);
        w_u32(group + 0x60, next);
        if (next == 0)
            w_u32(group + 0x60, r_u32(group + animation_head));
    }
}

/* full shell MIPS and Ghidra baseline: 880 words */
void sub_80075160(uint32 screen, uint32 event)
{
    uint32 group;
    uint32 image;
    uint32 at_end;
    uint32 index;
    FUNCTION_MARKER(0x80075160, "SHELL.BIN");
    if (r_u8(0x8007BB10) == 0)
        return;
    if (r_u32(0x8007BB14) == 2)
    {
        uint32 next;
        w_u8(screen + 0x75, 1);
        if (r_u8(0x8007E9BC) == 0)
        {
            group = r_u32(screen + 0x1C);
            next = r_u32(group + 0x3C);
            w_u32(0x8007BA68, next);
            return;
        }
        if (r_u8(0x8007E859) != 0)
        {
            next = shell_title_find_screen(0x8003BBC4, 0);
            w_u32(0x8007BA68, next);
            w_u8(0x8007E859, 0);
        }
        else
        {
            next = shell_title_find_screen(0x8003BBD0, 0);
            w_u32(0x8007BA68, next);
        }
        return;
    }
    if (event == 11)
    {
        w_u8(0x8007E9BC, 1);
        shell_sub_8004DE14();
        return;
    }
    if (event == 5)
    {
        group = r_u32(screen + 0x1C);
        mpname_cycle_group(group, 1, 0, 0);
        return;
    }
    if (event == 6)
    {
        group = r_u32(screen + 0x1C);
        mpname_cycle_group(group, 0, 0, 0);
        return;
    }
    if (event == 8)
    {
        group = r_u32(screen + 0x1C);
        image = r_u32(group + 0x74);
        at_end = r_u32(image + 0xD0) == 0;
        for (index = 0; index < 9; ++index)
        {
            group = r_u32(screen + 0x1C);
            mpname_cycle_group(group, 1, 0, 0);
        }
        if (at_end != 0)
            return;
        group = r_u32(screen + 0x1C);
        image = r_u32(group + 0x74);
        if (r_s32(image + 0xD8) < 9)
        {
            mpname_cycle_group(group, 1, image, 1);
            return;
        }
        if (r_u32(image + 0xD0) == 0)
            mpname_cycle_group(group, 1, image, 1);
        return;
    }
    if (event == 10)
    {
        sub_80075F20(screen);
        return;
    }
    if (event != 7)
        return;
    group = r_u32(screen + 0x1C);
    image = r_u32(group + 0x74);
    at_end = r_u32(image + 0xD0) == 0;
    if (at_end != 0)
    {
        for (index = 0; index < 9; ++index)
        {
            group = r_u32(screen + 0x1C);
            mpname_cycle_group(group, 0, 0, 0);
        }
        group = r_u32(screen + 0x1C);
        mpname_cycle_group(group, 0, 0, 0);
        return;
    }
    if (r_s32(image + 0xD8) < 9)
        mpname_cycle_group(group, 0, image, 1);
    for (index = 0; index < 9; ++index)
    {
        group = r_u32(screen + 0x1C);
        mpname_cycle_group(group, 0, 0, 0);
    }
}
