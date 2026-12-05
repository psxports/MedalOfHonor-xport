#include "batch.h"

void sub_80040B78(uint32 screen, uint32 axis, uint32 output_x, uint32 output_y)
{
    uint32 descriptor, group, bounds, marker, input, x, y, upper, lower_x, lower_y;
    uint32 product, position_x, position_y;
    sint32 converted_x, converted_y;
    FUNCTION_MARKER(0x80040B78u, "SHELL.BIN");

    descriptor = r_u32(screen + 0x48u);
    group = r_u32(screen + 0x40u);
    bounds = r_u32(descriptor + 4u);
    marker = 0u;
    if (group && (sint32)(r_u32(group + 0x80u) - 1u) >= 4) {
        marker = r_u32(group + 0x78u);
        while (marker && r_u32(marker + 0xD8u) != 4u)
            marker = r_u32(marker + 0xD0u);
    }
    w_u8(marker + 0x39u, 0u);
    input = r_u32(0x8007A258u) ? 0x8007BCCCu : 0x8007BCC8u;
    if (axis) input += 2u;
    x = r_u8(input);
    y = r_u8(input + 1u);
    w_u8(output_x, x);
    w_u8(output_y, y);

    upper = r_u32(bounds + 8u);
    lower_x = r_u32(bounds);
    product = x * (upper - lower_x);
    converted_x = __fixsfsi(__divsf3(__floatsisf((sint32)product), 255.0f));
    upper = r_u32(bounds + 0x0Cu);
    lower_y = r_u32(bounds + 4u);
    product = y * (upper - lower_y);
    position_x = (uint32)converted_x + lower_x;
    converted_y = __fixsfsi(__divsf3(__floatsisf((sint32)product), 255.0f));
    position_y = (uint32)converted_y + lower_y;
    w_u16(marker + 0x2Eu, position_x);
    w_u16(marker + 0x30u, position_y);
}

