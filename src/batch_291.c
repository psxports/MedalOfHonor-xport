#include "batch.h"

void sub_80070F24(uint32 object, uint32 render)
{
    uint16 texture[12];
    uint8 color[3], *bytes;
    uint32 state, buffer, first_array, packet, end, bank, group, record, status, index, kind;
    uint32 value, scale, result;
    sint32 brightness, angle;
    FUNCTION_MARKER(0x80070F24, "LEVEL.BIN");
    state = r_u32(object + 0x388);
    buffer = r_u32(render + 0x221C);
    first_array = r_u32(state + 0x34);
    packet = sub_80053BD4(buffer, &end);
    end -= 40;
    if (packet > end)
        return;
    bytes = (uint8 *)texture;
    for (bank = 0; bank < 2; ++bank)
    {
        if (!bank)
        {
            group = state + 0xC;
            record = first_array;
            status = r_u32(state);
        }
        else
        {
            if (packet > end)
                break;
            group = state + 0x38;
            status = r_u32(state + 4);
            record = r_u32(group + 0x28);
        }
        if (status)
            continue;
        texture[0] = 0;
        texture[3] = r_u16(group + 0x18);
        texture[4] = r_u16(group + 0x1A);
        texture[5] = r_u16(group + 0x24);
        texture[6] = r_u16(group + 0x1C);
        texture[7] = r_u16(group + 0x1E);
        texture[8] = r_u16(group + 0x20);
        texture[9] = r_u16(group + 0x22);
        value = r_u8(group + 0x26);
        bytes[21] = 1;
        bytes[22] = 0;
        bytes[23] = 0;
        bytes[20] = (uint8)value;
        for (index = 0; (sint32)index < r_s16(group + 4); ++index, record += 60)
        {
            kind = r_u8(record);
            if (kind == 6)
                continue;
            if (r_s16(record + 6) > 0)
                continue;
            brightness = r_s16(record + 0x22);
            color[0] = (uint8)brightness;
            if (!bank && kind == 5)
            {
                color[1] = (uint8)(brightness - 10);
                if (color[1] > 128)
                    color[1] = 0;
                color[2] = (uint8)(brightness - 15);
                if (color[2] > 128)
                    color[2] = 0;
            }
            else
            {
                color[1] = (uint8)brightness;
                color[2] = (uint8)brightness;
            }
            texture[1] = r_u16(record + 12);
            texture[2] = r_u16(record + 14);
            scale = (uint32)(r_s32(group + 12) >> 4);
            angle = r_s16(record + 10);
            result = level_effect_quad_native_texture(record + 0x24, scale, angle,
                color, bytes, render, packet, 4, 0, 0, 1);
            if (result)
            {
                packet += 40;
                if (end < packet)
                    goto commit;
            }
        }
    }
commit:
    sub_80053BF4(packet);
}
