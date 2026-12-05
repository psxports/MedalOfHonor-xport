#include "batch.h"

uint32 sub_8005291C(uint32 owner, uint32 target)
{
    SVECTOR normal;
    sint16 facing_x, facing_z, relative_x, relative_z, cross_y;
    uint32 result, flags, first, second, y, angle, resource;
    FUNCTION_MARKER(0x8005291C, "LEVEL.BIN");
    result = level_contact_native_normal(owner, target, &normal, 0);
    if (!result) return 0;
    if (result & 1) {
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x200, 0);
        w_u32(owner + 0x38, flags | 2);
    } else if (result & 2) {
        flags = r_u32(owner + 0x3C);
        w_u32(owner + 0x3C, flags | 2);
    }
    resource = r_u32(owner + 0x38C);
    flags = r_u32(resource + 4);
    /* legacy repair: ground-only contact does not produce a normal */
    if (!(flags & 4) || !(result & 2)) return 1;
    facing_x = (sint16)r_u16(owner + 0x344);
    facing_z = (sint16)r_u16(owner + 0x350);
    first = r_s16(target + 0x20E);
    second = r_s16(owner + 0x20E);
    relative_x = (sint16)(first - second);
    first = r_s16(target + 0x216);
    second = r_s16(owner + 0x216);
    relative_z = (sint16)(first - second);
    xport_gte_write_control(0, facing_x);
    xport_gte_write_control(2, 0);
    xport_gte_write_control(4, facing_z);
    xport_gte_write_data(9, relative_x);
    xport_gte_write_data(10, 0);
    xport_gte_write_data(11, relative_z);
    xport_gte_execute(0x178000C);
    (void)xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    (void)xport_gte_read_data(11);
    cross_y = (sint16)y;
    angle = ratan2(normal.vx, normal.vz);
    resource = r_u32(owner + 0x38C);
    flags = r_u32(resource + 8);
    if (cross_y < 0) {
        if (flags & 0x10) angle += 0x400;
        else angle -= 0x400;
    } else {
        if (flags & 8) angle -= 0x400;
        else angle += 0x400;
    }
    w_u32(owner + 0x22C, angle << 16);
    sub_8006A76C(owner);
    resource = r_u32(owner + 0x38C);
    flags = r_u32(resource + 8);
    w_u32(resource + 8, flags | 0x20);
    return 1;
}
