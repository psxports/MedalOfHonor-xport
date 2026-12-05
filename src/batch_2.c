#include "batch.h"
#include "psx.h"
#include <stdlib.h>
#include <string.h>

uint32 level_region_box_refs_native(XportMemoryRef point, uint32 descriptor)
{
    const uint8 *host = NULL;
    uint16 point_word;
    SVECTOR angles = {0};
    MATRIX matrix = {0};
    PsxGteContext context;
    uint32 data, first, second, third;
    uint16 center_x, center_y, center_z, angle_x, angle_y, angle_z, x_word, y_word, z_word;
    sint32 extent_x, extent_y, extent_z, point_x, point_y, point_z, x, y, z;
    if (point.kind == XPORT_MEMORY_REF_HOST) {
        if (!xport_memory_readable(point.host_pointer, 6))
            draft_fail_fast("Invalid native region point", 0x80083AB8);
        host = point.host_pointer;
    } else if (point.kind != XPORT_MEMORY_REF_GUEST)
        draft_fail_fast("Invalid region point reference", 0x80083AB8);
    data = r_u32(descriptor + 4);
    extent_x = r_s16(data + 0x2A); extent_y = r_s16(data + 0x2C); extent_z = r_s16(data + 0x2E);
    center_x = r_u16(data + 0x10);
    data = r_u32(descriptor + 4); center_y = r_u16(data + 0x12);
    data = r_u32(descriptor + 4); center_z = r_u16(data + 0x14);
    if (host) { memcpy(&point_word, host + 2, 2); point_y = (sint16)point_word; }
    else point_y = r_s16(point.guest_address + 2);
    if (host) { memcpy(&point_word, host + 4, 2); point_z = (sint16)point_word; }
    else point_z = r_s16(point.guest_address + 4);
    if (host) { memcpy(&point_word, host, 2); point_x = (sint16)point_word; }
    else point_x = r_s16(point.guest_address);
    x = abs(point_x - (sint16)center_x);
    y = abs(point_y - (sint16)center_y); z = abs(point_z - (sint16)center_z);
    extent_x = abs(extent_x) >> 1; extent_y = abs(extent_y) >> 1; extent_z = abs(extent_z) >> 1;
    if (x > extent_x || y > extent_y || z > extent_z) return 0;
    data = r_u32(descriptor + 4); angle_x = (uint16)(0 - r_u16(data + 0x18));
    data = r_u32(descriptor + 4); angle_y = (uint16)(0 - r_u16(data + 0x1A));
    data = r_u32(descriptor + 4); angle_z = (uint16)(0 - r_u16(data + 0x1C));
    if (!(angle_x || angle_y || angle_z)) return 1;
    angles.vx = (sint16)angle_x; angles.vy = (sint16)angle_y; angles.vz = (sint16)angle_z;
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    SetRotMatrix(&matrix);
    if (host) memcpy(&point_word, host, 2);
    else point_word = r_u16(point.guest_address);
    x_word = (uint16)(center_x - point_word);
    if (host) memcpy(&point_word, host + 2, 2);
    else point_word = r_u16(point.guest_address + 2);
    y_word = (uint16)(center_y - point_word);
    if (host) memcpy(&point_word, host + 4, 2);
    else point_word = r_u16(point.guest_address + 4);
    z_word = (uint16)(center_z - point_word);
    xport_gte_write_data(0, (uint32)x_word | ((uint32)y_word << 16));
    xport_gte_write_data(1, z_word);
    xport_gte_execute(0x486012);
    first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
    /* sf12 bounds these MACs to786432, so abs cannot receive INT_MIN */
    x = abs((sint32)first); y = abs((sint32)second); z = abs((sint32)third);
    return x <= extent_x && y <= extent_y && z <= extent_z;
}

uint32 sub_80083AB8(uint32 point, uint32 descriptor)
{
    FUNCTION_MARKER(0x80083AB8, "LEVEL.BIN");
    return level_region_box_refs_native(xport_guest_ref(point), descriptor);
}
