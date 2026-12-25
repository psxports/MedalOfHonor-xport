#include "batch.h"

void level_show_return_screen(uint32 mode)
{
    PSX_RECT area = {0, 0, 512, 240}, rectangle;
    uint32 result = 0, red, green, blue;
    FUNCTION_MARKER(0x8006463C, "LEVEL.BIN");
    DrawSync(0);
    sub_8008B35C(512, 240, 5, 1, 0, 0);
    mode &= 0xFF;
    if (mode == 2) {
        result = level_load_return_image("\\return.tim");
        loading_colors.to_shell[0] = 0x4F;
        loading_colors.to_shell[1] = 0x4C;
        loading_colors.to_shell[2] = 0x5E;
    } else if (mode == 4) {
        if (!r_u32(0x80098624)) {
            result = level_load_return_image("\\failure.tim");
            loading_colors.to_shell[0] = 0xA3;
            loading_colors.to_shell[1] = 0x3F;
            loading_colors.to_shell[2] = 0x30;
        } else if (r_u32(0x800939F4) == 9 && r_u32(0x800939F8) == 4) {
            result = level_load_return_image("\\victory.tim");
            loading_colors.to_shell[0] = 0x9B;
            loading_colors.to_shell[1] = 0x60;
            loading_colors.to_shell[2] = 0x27;
        } else {
            result = level_load_return_image("\\success.tim");
            loading_colors.to_shell[0] = 0xC5;
            loading_colors.to_shell[1] = 0x58;
            loading_colors.to_shell[2] = 10;
        }
    }
    if ((sint32)result <= 0)
        return;
    red = loading_colors.to_shell[0];
    green = loading_colors.to_shell[1];
    blue = loading_colors.to_shell[2];
    rectangle.x = 142;
    rectangle.y = 207;
    rectangle.w = 30;
    rectangle.h = 6;
    ClearImage(&rectangle, red, green, blue);
    MoveImage(&area, 0, 240);
    MoveImage(&area, 512, 0);
    DrawSync(0);
}

void sub_8006488C(uint32 object, uint32 property)
{
    uint32 offset, slot, value;
    FUNCTION_MARKER(0x8006488C, "LEVEL.BIN");
    switch (property) {
    case 0: offset = 0x28; break;
    case 1: offset = 0x2A; break;
    case 2: offset = 0x2C; break;
    case 3: offset = 0x2E; break;
    case 4: offset = 0x32; break;
    case 5: offset = 0x34; break;
    case 13: case 14: case 15: case 16: case 17:
        offset = 0;
        break;
    case 18: offset = 0x36; break;
    default: return;
    }
    slot = 0x800AD260 + r_u32(0x8009D5A8) * 8;
    w_u32(slot, property == 13 ? 11 : 10);
    if (property == 13)
        value = r_u32(object + 0x54);
    else if (property == 14)
        value = r_u8(object + 0x30) & 1;
    else if (property >= 15 && property <= 17)
        value = (r_u32(object + 0x30) >> (property - 14)) & 1;
    else
        value = (uint32)(sint32)r_s16(object + offset);
    w_u32(slot + 4, value);
}
