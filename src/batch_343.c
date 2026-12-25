#include "batch.h"

uint32 sub_8005D32C(uint32 object, uint32 contact)
{
    uint32 flags, collider, damage, axis_x, axis_z, dx, dz;
    uint32 x, y, z, center_x, center_y, center_z, radius, square;
    uint32 shape, record, counter, effect, hash;
    sint32 first, second, sample;
    FUNCTION_MARKER(0x8005D32C, "LEVEL.BIN");
    flags = r_u32(contact + 0xC);
    if (!(flags & 0x101) && r_u32(contact + 8) != 0x31)
        return 0;
    if (!(flags & 4) || r_u32(contact + 8) == 0x31) {
        if (flags & 1) {
            collider = r_u32(contact + 0x304);
            if (r_u32(collider + 8) != 5)
                return 0;
            first = r_s16(contact + 0x20E);
            second = r_s16(object + 0x20E);
            dx = (uint16)(first - second);
            first = r_s16(contact + 0x216);
            second = r_s16(object + 0x216);
            dz = (uint16)(first - second);
            axis_x = r_u16(contact + 0x344);
            axis_z = r_u16(contact + 0x350);
            xport_gte_write_control(0, dx);
            /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
            xport_gte_write_control(1, dz);
            xport_gte_write_data(9, axis_x);
            xport_gte_write_data(10, 0);
            xport_gte_write_data(11, axis_z);
            xport_gte_execute(0x41E012);
            if ((sint32)xport_gte_read_data(25) >= 0)
                return 0;
            collider = r_u32(contact + 0x304);
            x = (uint32)(sint32)r_s16(object + 0x2E0);
            y = (uint32)(sint32)r_s16(object + 0x2E2);
            center_x = r_u32(collider + 0x20);
            z = (uint32)(sint32)r_s16(object + 0x2E4);
            center_y = r_u32(collider + 0x24);
            center_z = r_u32(collider + 0x28);
            xport_gte_write_data(9, x - center_x);
            xport_gte_write_data(10, y - center_y);
            xport_gte_write_data(11, z - center_z);
            xport_gte_execute(0xA00428);
            radius = r_u16(object + 0x2E8);
            radius += r_u32(collider + 0x34);
            square = radius * radius;
            x = xport_gte_read_data(25);
            y = xport_gte_read_data(26);
            z = xport_gte_read_data(27);
            if ((sint32)(square - (x + y + z)) <= 0)
                return 0;
            damage = r_u32(collider + 0x10);
        } else {
            damage = r_u32(contact + 0xF8);
        }
        level_apply_damage(object, damage, contact);
        level_sub_800664A0(object, 0, 1);
        flags = r_u32(object + 0xC);
        if ((flags & 0x20000000) && !(flags & 0x100000)) {
            w_u32(object + 0xC, flags | 0x100000);
            shape = r_u32(object + 0x1C);
            record = r_u32(shape + 4);
            counter = mission_stats.objects_destroyed;
            effect = r_u32(record + 0x68);
            mission_stats.objects_destroyed = counter + 1;
            if (effect)
                sub_800838AC(object, 0xFFFFFFFF);
        }
        if (r_u32(contact + 8) == 0x31)
            return 1;
    }
    sample = -1;
    shape = r_u32(object + 0x100);
    if (shape) {
        record = r_u32(shape + 8);
        hash = r_u32(record);
        switch (hash) {
        case 0x69960D1C:
        case 0x4D682091:
        case 0x5C8D7E20:
            sample = 0x23;
            break;
        case 0x4A4B9B8A:
        case 0xA1EBF698:
        case 0xD2E7F597:
        case 0xE68BC914:
        case 0xEBF2A379:
            sample = 0x25;
            break;
        case 0x5151A6DA:
            sample = 0x27;
            break;
        }
    }
    if (sample != -1)
        level_play_voice(0, sample, object, 0x20000, 0, 0x10000, 0x4000, 0, 0, 1, 0);
    return 1;
}
