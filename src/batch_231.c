#include "batch.h"

uint32 level2p_sub_8006C004(uint32 position, uint32 direction, uint32 scale, uint32 count, uint32 lifetime, uint32 parameter, uint32 start_color, uint32 end_color)
{
    FUNCTION_MARKER(0x8006C004, "LEVEL2P.BIN");
    return particle_burst_refs_native(1, position, direction, scale, (sint32)count, lifetime, parameter,
        xport_guest_ref(start_color), xport_guest_ref(end_color));
}

void level2p_sub_8006C13C(uint32 owner, uint32 render)
{
    uint16 texture[12];
    uint8 color[3];
    uint8 *texture_bytes = (uint8 *)texture;
    uint32 state, group, first_record, record, kind, packet, limit, bank, index, result, scale;
    sint32 brightness, angle;
    FUNCTION_MARKER(0x8006C13C, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    kind = r_u32(render + 0x221C);
    first_record = r_u32(state + 0xC + 0x28);
    packet = sub_8005365C(kind, &limit);
    limit -= 40;
    if (limit < packet) return;
    for (bank = 0; bank < 2; ++bank)
    {
        if (bank)
        {
            if (limit < packet) goto finish;
            group = state + 0x38;
            record = r_u32(group + 0x28);
        }
        else { group = state + 0xC; record = first_record; }
        if (r_u32(state + bank * 4)) continue;
        texture[0] = 0;
        texture[3] = r_u16(group + 0x18);
        texture[4] = r_u16(group + 0x1A);
        texture[5] = r_u16(group + 0x24);
        texture[6] = r_u16(group + 0x1C);
        texture[7] = r_u16(group + 0x1E);
        texture[8] = r_u16(group + 0x20);
        texture[9] = r_u16(group + 0x22);
        texture_bytes[20] = r_u8(group + 0x26);
        texture_bytes[21] = 1; texture_bytes[22] = 0; texture_bytes[23] = 0;
        for (index = 0; (sint32)index < r_s16(group + 4); ++index, record += 60)
        {
            kind = r_u8(record);
            if (kind == 6) continue;
            if (r_s16(record + 6) > 0) continue;
            brightness = r_s16(record + 0x22);
            color[0] = (uint8)brightness;
            if (!bank && kind == 5)
            {
                color[1] = (uint8)(brightness - 10);
                if (color[1] > 128) color[1] = 0;
                color[2] = (uint8)(brightness - 15);
                if (color[2] > 128) color[2] = 0;
            }
            else { color[1] = color[0]; color[2] = color[0]; }
            texture[1] = r_u16(record + 0xC);
            texture[2] = r_u16(record + 0xE);
            scale = r_s32(group + 0xC) >> 4;
            angle = r_s16(record + 0xA);
            result = effect_quad_native_texture(record + 0x24, scale, angle, color, texture_bytes, render, packet, 4, 0, 0, 1);
            if (result)
            {
                packet += 40;
                if (limit < packet) goto finish;
            }
        }
    }
finish:
    sub_8005367C(packet);
}
