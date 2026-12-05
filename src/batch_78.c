#include "batch.h"
#include <string.h>

uint32 sub_8005D678(uint32 instance, uint32 data)
{
    uint32 normal[2];
    uint32 resource, identifier, owner, kind, counter, intensity, value, model;
    sint32 floor, difference;
    FUNCTION_MARKER(0x8005D678, "LEVEL.BIN");
    resource = r_u32(instance + 4);
    identifier = r_u32(data);
    owner = level_sub_8006B5B8(3, 0, identifier, 0x157, 0, 0, 6, data);
    if (!owner) return 0;
    kind = r_u32(data + 0xFC);
    counter = r_u8(0x80099EC8);
    w_u32(owner + 8, kind);
    value = r_s16(resource + 0x5E);
    w_u32(owner + 0x294, value);
    w_u32(owner + 0x290, value);
    intensity = r_u8(resource + 0x5C);
    w_u8(0x80099EC8, counter + 1);
    w_u8(owner + 0x35, counter);
    w_u32(owner + 0xF0, intensity << 16);
    w_u32(owner + 0xF4, intensity << 16);
    value = r_s16(resource + 0x10);
    w_u32(owner + 0x20C, value << 16);
    value = r_s16(resource + 0x12);
    w_u32(owner + 0x210, value << 16);
    value = r_s16(resource + 0x14);
    w_u32(owner + 0x214, value << 16);
    floor = level_ground_owner_native(owner, normal);
    difference = r_s16(resource + 0x12) - floor;
    if (difference < 0) difference = -difference;
    if (difference < 55) w_u16(resource + 0x12, floor);
    value = r_s16(resource + 0x18);
    w_u32(owner + 0x264, value << 16);
    value = r_s16(resource + 0x1A);
    w_u32(owner + 0x268, value << 16);
    value = r_s16(resource + 0x1C);
    w_u32(owner + 0x26C, value << 16);
    value = r_s16(resource + 0x10);
    w_u32(owner + 0x258, value << 16);
    value = r_s16(resource + 0x12);
    w_u32(owner + 0x25C, value << 16);
    value = r_s16(resource + 0x14);
    w_u32(owner + 0x370, 0x8006A5B4);
    w_u32(owner + 0x384, 0x8006A37C);
    w_u32(owner + 0x260, value << 16);
    kind = r_u32(owner + 8);
    w_u16(owner + 0x2EC, 0);
    w_u16(owner + 0x36, 0);
    w_u32(owner + 0x36C, 0);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    if (kind == 0x1778) {
        model = r_u32(owner + 0x100);
        w_u32(owner + 0x14, 0);
        w_u32(owner + 12, 0x13028000);
        w_u32(owner + 16, 0x00040213);
        model = r_u32(model + 8);
        sub_8005D238(owner, model + 0x44, model + 0x7C);
        w_u32(owner + 0x37C, 0);
        w_u16(owner + 0x2EE, 0);
    } else {
        w_u32(owner + 16, 0x00044011);
        w_u32(owner + 12, 0x13028400);
        model = r_u32(owner + 0x100);
        w_u32(owner + 0x14, 0x88214051);
        w_u32(owner + 0x37C, 0x8005D32C);
        model = r_u32(model + 8);
        sub_8004A8F8(owner, model + 0x44, model + 0x7C, 0xFFFFFFFF);
    }
    return owner;
}

void sub_8005D8B0(uint32 owner, uint32 render_context)
{
    SVECTOR point = {0};
    uint32 saved[8];
    uint32 position[3], rotation[3];
    uint32 matrix, first, second, third, x, y, z, value, base;
    uint32 effect;
    FUNCTION_MARKER(0x8005D8B0, "LEVEL.BIN");
    point.vz = r_u16(owner + 0x78);
    matrix = owner + 0x340;
    first = r_u32(matrix);
    second = r_u32(matrix + 4);
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    first = r_u32(matrix + 8);
    second = r_u32(matrix + 12);
    third = r_u32(matrix + 16);
    xport_gte_write_control(2, first);
    xport_gte_write_control(3, second);
    xport_gte_write_control(4, third);
    first = r_u32(matrix + 20);
    second = r_u32(matrix + 24);
    xport_gte_write_control(5, first);
    third = r_u32(matrix + 28);
    xport_gte_write_control(6, second);
    xport_gte_write_control(7, third);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, (uint16)point.vz);
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    point.vx = x; point.vy = y; point.vz = z;
    xport_gte_read_control(31);
    value = point.vx;
    position[0] = value << 16;
    value = point.vz;
    position[2] = value << 16;
    value = point.vy;
    position[1] = value << 16;
    value = r_u32(owner + 0x7C);
    base = r_u32(owner + 0x228);
    rotation[0] = base + (value << 16);
    value = r_u32(owner + 0x80);
    base = r_u32(owner + 0x22C);
    rotation[2] = 0;
    rotation[1] = base + (value << 16);
    memcpy(saved, draft_guest_pointer(matrix, sizeof(saved)), sizeof(saved));
    scaled_matrix_refs_native(xport_host_ref(position), xport_host_ref(rotation),
        xport_guest_ref(owner + 0x270), xport_guest_ref(matrix));
    sub_8006A5B4(owner, render_context);
    memcpy(draft_guest_pointer(matrix, sizeof(saved)), saved, sizeof(saved));
    effect = r_u32(owner + 0x388);
    level_sub_8006DD54(effect, render_context);
}
