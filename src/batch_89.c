#include "batch.h"

uint32 sub_800624CC(uint32 controller)
{
    uint32 value, previous;
    FUNCTION_MARKER(0x800624CC, "LEVEL.BIN");
    value = sub_80075FB4(controller, 1, 1);
    if ((sint32)value > 0) {
        previous = r_u32(0x8009A610);
        if ((sint32)previous <= 0) {
            w_u32(0x8009A610, value);
            return 1;
        }
    } else if ((sint32)value < 0) {
        previous = r_u32(0x8009A610);
        if ((sint32)previous >= 0) {
            w_u32(0x8009A610, value);
            return 1;
        }
    } else {
        w_u32(0x8009A610, 0);
    }
    return 0;
}

uint32 sub_80062544(uint32 controller)
{
    uint32 value, previous;
    FUNCTION_MARKER(0x80062544, "LEVEL.BIN");
    value = sub_80075FB4(controller, 3, 1);
    if ((sint32)value > 0) {
        previous = r_u32(0x8009A614);
        if ((sint32)previous <= 0) {
            w_u32(0x8009A614, value);
            return 1;
        }
    } else if ((sint32)value < 0) {
        previous = r_u32(0x8009A614);
        if ((sint32)previous >= 0) {
            w_u32(0x8009A614, value);
            return 1;
        }
    } else {
        w_u32(0x8009A614, 0);
    }
    return 0;
}

uint32 sub_80075E7C(uint32 controller, uint32 record, uint32 source, uint32 gated)
{
    uint32 mask, mode, value, threshold, scale, product, curve, gain, result;
    FUNCTION_MARKER(0x80075E7C, "LEVEL.BIN");
    if (gated) {
        mask = r_u32(record + 4);
        if (mask) {
            mode = r_u32(record + 8);
            if (!sub_8004D590(controller, mask, 0, mode == 0))
                return 0;
        }
    }
    value = r_u8(0x80093B70 + source + controller * 4);
    threshold = r_u8(record + 0xE);
    if (value < threshold) {
        threshold = r_u8(record + 0xE);
        scale = r_u32(record + 0x14);
        product = (threshold - value) * scale;
        product = (uint32)((sint32)product >> 8);
        curve = r_u8(0x8009E3AC + product);
        gain = r_u32(record + 0x20);
        gain = (uint32)((sint32)gain >> 8);
        result = (0u - curve) * gain;
    } else if (value < 0xA6) {
        result = 0;
    } else {
        threshold = r_u8(record + 0xE);
        scale = r_u32(record + 0x18);
        product = (value - threshold) * scale;
        product = (uint32)((sint32)product >> 8);
        gain = r_u32(record + 0x20);
        curve = r_u8(0x8009E3AC + product);
        gain = (uint32)((sint32)gain >> 8);
        result = curve * gain;
    }
    return r_u32(record + 0x24) ? 0u - result : result;
}
