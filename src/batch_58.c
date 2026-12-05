#include "batch.h"

static void step_query_load_matrix(uint32 matrix)
{
    uint32 first, second, third;
    first = r_u32(matrix); second = r_u32(matrix + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(matrix + 8); second = r_u32(matrix + 12); third = r_u32(matrix + 16);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    first = r_u32(matrix + 20); second = r_u32(matrix + 24);
    xport_gte_write_control(5, first); third = r_u32(matrix + 28);
    xport_gte_write_control(6, second); xport_gte_write_control(7, third);
}

uint32 sub_80057768(uint32 owner, uint32 kind)
{
    sint16 difference[3];
    sint32 vertical;
    uint32 current, best = 0x7FFF, selected = 0, first, second, distance;
    FUNCTION_MARKER(0x80057768, "LEVEL.BIN");
    current = r_u32(0x8009D64C);
    while (current) {
        if (r_u32(current + 8) == kind && current != owner && !(r_u32(current + 0xC) & 0x20080000)) {
            first = r_u32(owner + 0x20C); second = r_u32(current + 0x20C);
            difference[0] = (sint32)(first - second) >> 16;
            first = r_u32(owner + 0x210); second = r_u32(current + 0x210);
            difference[1] = (sint32)(first - second) >> 16;
            first = r_u32(owner + 0x214); second = r_u32(current + 0x214);
            difference[2] = (sint32)(first - second) >> 16;
            /* pending adapter TODO: readonly six-byte difference */
            distance = vector_magnitude_native(xport_host_ref(difference));
            if ((uint16)distance < (uint16)best) {
                vertical = difference[1];
                if (vertical < 0) vertical = -vertical;
                if (vertical < 1000) { selected = current; best = distance; }
            }
        }
        current = r_u32(current + 4);
    }
    return selected;
}

uint32 sub_8005788C(uint32 owner, uint32 first_mask, uint32 second_mask)
{
    sint16 difference[3];
    sint32 vertical;
    uint32 current, best = 0x7FFF, selected = 0, first, second, distance;
    FUNCTION_MARKER(0x8005788C, "LEVEL.BIN");
    current = r_u32(0x8009D64C);
    while (current) {
        first = first_mask == 0xFFFFFFFF ? 1 : r_u32(current + 0xC) & first_mask;
        second = second_mask == 0xFFFFFFFF ? 1 : r_u32(current + 0x10) & second_mask;
        if (first && second && current != owner && !(r_u32(current + 0xC) & 0x20080000)) {
            first = r_u32(owner + 0x20C); second = r_u32(current + 0x20C);
            difference[0] = (sint32)(first - second) >> 16;
            first = r_u32(owner + 0x210); second = r_u32(current + 0x210);
            difference[1] = (sint32)(first - second) >> 16;
            first = r_u32(owner + 0x214); second = r_u32(current + 0x214);
            difference[2] = (sint32)(first - second) >> 16;
            /* pending adapter TODO: readonly six-byte difference */
            distance = vector_magnitude_native(xport_host_ref(difference));
            if ((uint16)distance < (uint16)best) {
                vertical = difference[1];
                if (vertical < 0) vertical = -vertical;
                if (vertical < 1000) { selected = current; best = distance; }
            }
        }
        current = r_u32(current + 4);
    }
    return selected;
}

uint32 sub_800579F4(uint32 owner, uint32 flags, uint32 step)
{
    SVECTOR vector = {0};
    uint32 start[3], end[3], normal[2], impact[2], fraction = 0;
    uint32 height, y, z, x, result;
    sint32 floor;
    FUNCTION_MARKER(0x800579F4, "LEVEL.BIN");
    switch (flags & 0xF) {
    case 1: vector.vx = 0 - step; break;
    case 2: vector.vx = step; break;
    case 4: vector.vz = step; break;
    case 8: vector.vz = 0 - step; break;
    default: return 0;
    }
    step_query_load_matrix(owner + 0x340);
    xport_gte_write_data(0, (uint32)(uint16)vector.vx | ((uint32)(uint16)vector.vy << 16));
    xport_gte_write_data(1, (uint16)vector.vz);
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
    vector.vx = x; vector.vy = y; vector.vz = z;
    xport_gte_read_control(31);
    height = r_u32(owner + 0x2D4);
    if (!(flags & 0x10)) height = (uint32)((sint32)height >> 1);
    end[0] = r_u32(owner + 0x20C);
    y = r_u32(owner + 0x210); y -= height;
    end[1] = y;
    z = r_u32(owner + 0x214);
    start[0] = (uint32)(sint32)vector.vx << 16;
    start[1] = y;
    start[2] = (uint32)(sint32)vector.vz << 16;
    end[2] = z;
    result = level_ray_query_native(xport_host_ref(start), xport_host_ref(end),
        xport_host_ref(normal), xport_host_ref(impact), xport_host_ref(&fraction),
        xport_guest_ref(owner + 0x318), 0);
    if ((sint32)result >= 0) return 0;
    if (r_u32(owner + 0x10) & 0x200000) {
        floor = surface_floor_point_refs_native(xport_host_ref(start), xport_guest_ref(0),
            1, xport_guest_ref(0), 0, 1);
        w_u16(0x800AB938, floor);
        if (r_s16(owner + 0x212) - (sint16)floor < -400) return 0;
    }
    return step + 1;
}
