#include "batch.h"

static uint32 control_visibility_find(uint32 node, uint32 name)
{
    while (node) {
        uint32 offset = 0, left, right;
        sint32 comparison = 0;
        while (r_u8(node + offset)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(name + offset))
            comparison = -1;
        if (!comparison)
            return node;
        node = r_u32(node + 0xB4);
    }
    return 0;
}

static uint32 control_visibility_image(uint32 screen, sint32 id)
{
    uint32 group = r_u32(screen + 0x40), image;
    if (!group || (sint32)(r_u32(group + 0x80) - 1) < id)
        return 0;
    for (image = r_u32(group + 0x78); image; image = r_u32(image + 0xD0))
        if (r_u32(image + 0xD8) == id)
            return image;
    return 0;
}

void sub_80044284(uint32 screen)
{
    uint32 device, calibration_disabled, vibration_disabled, item;
    uint32 image6, image7, image3, image4, image5;
    uint32 selected, output, vibration;
    sint32 count, visited;
    FUNCTION_MARKER(0x80044284, "SHELL.BIN");
    device = r_u32(0x8007BE48 + (r_u32(0x8007A258) << 2));
    calibration_disabled = device != 1;
    vibration_disabled = device != 2;

    item = control_visibility_find(r_u32(screen + 0x20), 0x8003A210);
    w_u8(r_u32(item + 0x70) + 0x39, 0);
    image6 = control_visibility_image(screen, 6);
    image7 = control_visibility_image(screen, 7);
    w_u8(image6 + 0x39, 1);
    w_u8(image7 + 0x39, 1);

    item = control_visibility_find(r_u32(screen + 0x20), 0x8003A23C);
    w_u8(item + 0x50, calibration_disabled);
    w_u8(item + 0x51, calibration_disabled);
    item = control_visibility_find(r_u32(screen + 0x20), 0x8003A228);
    w_u8(item + 0x50, vibration_disabled);
    w_u8(item + 0x51, vibration_disabled);

    image3 = control_visibility_image(screen, 3);
    w_u8(image3 + 0x39, !vibration_disabled || !calibration_disabled);
    image4 = control_visibility_image(screen, 4);
    image5 = control_visibility_image(screen, 5);
    if (vibration_disabled) {
        w_u8(image4 + 0x39, 1);
        w_u8(image5 + 0x39, 1);
    } else {
        if (!r_u32(0x8007A258))
            vibration = r_u32(0x800386B0);
        else
            vibration = r_u32(0x800386C4);
        if (vibration == 1) {
            w_u8(image4 + 0x39, 0);
            w_u8(image5 + 0x39, 1);
        } else {
            w_u8(image4 + 0x39, 1);
            w_u8(image5 + 0x39, 0);
        }
    }

    selected = r_u32(screen + 0x1C);
    if (!r_u8(selected + 0x51) || !screen || !r_u32(screen + 0x24))
        return;
    count = r_s32(screen + 0x28);
    if (count <= 0)
        return;
    visited = 0;
    do {
        selected = r_u32(selected + 0xB0);
        if (!selected)
            selected = r_u32(screen + 0x24);
        ++visited;
        if (!r_u8(selected + 0x51)) {
            output = r_u32(screen + 0x2C);
            w_u32(screen + 0x1C, selected);
            if (output)
                w_u32(output, r_u32(selected + 0x38));
            return;
        }
    } while (visited < r_s32(screen + 0x28));
}
