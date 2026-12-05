#include "batch.h"

static void video_select_sequence(uint32 descriptor)
{
    uint32 row = r_u32(descriptor + 0x38), sequence = 0;
    if (row < 4) {
        uint32 image = r_u32(descriptor + 0x74);
        uint32 id = r_u32(image + 0xD8);
        sequence = r_u32(0x8007E81C + row * 8 + id * 4);
    }
    w_u32(0x8007E834, sequence);
    w_u32(0x8007E838, 0);
}

static void video_cycle_item(uint32 screen, uint8 reverse)
{
    uint32 item, count, index = 0, binding;
    uint32 head_offset = reverse ? 0x20 : 0x24;
    uint32 link_offset = reverse ? 0xB4 : 0xB0;
    if (!screen || !r_u32(screen + head_offset)) return;
    count = r_u32(screen + 0x28);
    item = r_u32(screen + 0x1C);
    if ((sint32)count > 0) do {
        item = r_u32(item + link_offset);
        if (!item) item = r_u32(screen + head_offset);
        ++index;
        if (!r_u8(item + 0x51)) {
            binding = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, item);
            if (binding) w_u32(binding, r_u32(item + 0x38));
            return;
        }
        count = r_u32(screen + 0x28);
    } while ((sint32)index < (sint32)count);
}

static uint8 video_cycle_image(uint32 descriptor, uint8 reverse)
{
    uint32 image, count, index = 0, binding;
    uint32 head_offset = reverse ? 0x7C : 0x78;
    uint32 link_offset = reverse ? 0xCC : 0xD0;
    if (!r_u32(descriptor + head_offset)) return 0;
    count = r_u32(descriptor + 0x80);
    image = r_u32(descriptor + 0x74);
    if ((sint32)count > 0) do {
        image = r_u32(image + link_offset);
        if (!image) image = r_u32(descriptor + head_offset);
        ++index;
        if (!r_u8(image + 0x3A)) {
            binding = r_u32(descriptor + 0x84);
            w_u32(descriptor + 0x74, image);
            if (binding) w_u32(binding, r_u32(image + 0xD8));
            return 1;
        }
        count = r_u32(descriptor + 0x80);
    } while ((sint32)index < (sint32)count);
    return 0;
}

static void video_advance_animations(uint32 descriptor, uint8 reverse)
{
    uint32 current = r_u32(descriptor + 0x8C), binding;
    if (current) {
        current = r_u32(current + (reverse ? 0x134 : 0x138));
        w_u32(descriptor + 0x8C, current);
        if (!current) w_u32(descriptor + 0x8C, r_u32(descriptor + (reverse ? 0x94 : 0x90)));
    }
    binding = r_u32(descriptor + 0x9C);
    if (binding) {
        current = r_u32(descriptor + 0x8C);
        w_u32(binding, r_u32(current + 0x130));
    }
    current = r_u32(descriptor + 0x60);
    if (current) {
        current = r_u32(current + (reverse ? 0x7C : 0x80));
        w_u32(descriptor + 0x60, current);
        if (!current) w_u32(descriptor + 0x60, r_u32(descriptor + (reverse ? 0x68 : 0x64)));
    }
}

void sub_80066E08(uint32 screen)
{
    uint32 data, descriptor;
    FUNCTION_MARKER(0x80066E08, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E0BC(data, 0x8003B3C4);
    w_u8(data + 0x14, 0);
    descriptor = r_u32(screen + 0x1C);
    video_select_sequence(descriptor);
}

void sub_80066EA4(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80066EA4, "SHELL.BIN");
    data = r_u32(screen + 0x50);
    shell_sub_8004E16C(data);
}

void sub_80066EC8(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x80066EC8, "SHELL.BIN");
    sub_80066EA4(screen);
    data = r_u32(screen + 0x50);
    shell_sub_80045328(data);
}

void sub_80066EF8(uint32 screen, uint32 event)
{
    uint8 enabled;
    uint32 data, descriptor, target;
    FUNCTION_MARKER(0x80066EF8, "SHELL.BIN");
    enabled = r_u8(0x8007BB10);
    data = r_u32(screen + 0x50);
    if (!enabled) return;
    if (r_u32(0x8007BB14) == 2) {
        w_u8(screen + 0x75, 1);
        if (!r_u8(data + 0x14)) {
            descriptor = r_u32(screen + 0x1C);
            target = r_u32(descriptor + 0x3C);
        } else target = shell_title_find_screen(0x8003B3DC, NULL);
        w_u32(0x8007BA68, target);
        return;
    }
    if (event == 2) {
        shell_sub_8004DE14();
        return;
    }
    if (event == 3) video_cycle_item(screen, 0);
    if (event == 4) video_cycle_item(screen, 1);
    if (event == 5 || event == 6) {
        descriptor = r_u32(screen + 0x1C);
        if (descriptor && !video_cycle_image(descriptor, event == 6)) {
            if (event == 5) {
                uint32 binding = r_u32(descriptor + 0x84);
                if (binding) {
                    uint32 image = r_u32(descriptor + 0x74);
                    w_u32(binding, r_u32(image + 0xD8));
                }
            }
            video_advance_animations(descriptor, event == 6);
        }
    }
    if (event - 3 < 4) {
        descriptor = r_u32(screen + 0x1C);
        video_select_sequence(descriptor);
    }
}

void sub_8006743C(uint32 screen)
{
    uint32 group, sequence, data, index, id, selected = 0, timer, bound, image;
    FUNCTION_MARKER(0x8006743C, "SHELL.BIN");
    group = r_u32(screen + 0x40);
    sequence = r_u32(0x8007E834);
    data = r_u32(screen + 0x50);
    if (sequence) {
        index = r_u32(0x8007E838);
        id = r_u32(sequence + index * 4);
        if (group && (sint32)id >= 0) {
            bound = r_u32(group + 0x80) - 1;
            if ((sint32)bound >= (sint32)id) {
                image = r_u32(group + 0x78);
                while (image) {
                    if (r_u32(image + 0xD8) == id) { selected = image; break; }
                    image = r_u32(image + 0xD0);
                }
            }
        }
        if (selected) w_u8(selected + 0x39, 0);
        timer = r_u32(0x8007E814);
        if (!timer) {
            w_u32(0x8007E814, 3);
            index = r_u32(0x8007E838);
            sequence = r_u32(0x8007E834);
            ++index;
            w_u32(0x8007E838, index);
            if (r_u32(sequence + index * 4) == 0xFFFFFFFF) w_u32(0x8007E838, 0);
        } else w_u32(0x8007E814, timer - 1);
    } else w_u32(0x8007E814, 3);
    shell_sub_8004E1B8(data, 0);
    if (r_u32(0x8007E834) && selected) w_u8(selected + 0x39, 1);
}
