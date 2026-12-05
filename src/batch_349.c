#include "batch.h"
#include "xport_trace.h"

void sub_80040D1C(uint32 object)
{
    uint32 extra, table, route, points, point, previous, first, second, raw_count;
    uint32 dx, dz, flags, dot;
    sint32 count, movement, distance, index, prior_index, mode, x, z, node_y, node_z, lower, swap;
    sint16 direction[4], forward[3];
    FUNCTION_MARKER(0x80040D1C, "LEVEL2P.BIN");
    extra = r_u32(object + 0x38C);
    table = r_u32(0x8009A080);
    index = r_s16(extra + 0xB8);
    x = r_s16(object + 0x25A);
    route = table + (uint32)index * 8;
    points = r_u32(route + 4);
    z = r_s16(object + 0x20E);
    raw_count = r_u16(route + 2);
    dx = (uint16)(z - x);
    x = r_s16(object + 0x216);
    z = r_s16(object + 0x262);
    dz = (uint16)(x - z);
    movement = route_planar_distance(dx, dz);
    count = (sint16)raw_count;
    for (;;) {
        index = r_s16(extra + 0xBC);
        point = points + (uint32)index * 20;
        x = r_s16(object + 0x20E);
        first = r_u16(point);
        dx = (uint16)(first - (uint32)x);
        distance = (sint16)dx;
        if (distance < 0) distance = -distance;
        x = r_s16(object + 0x216);
        first = r_u16(point + 4);
        dz = (uint16)(first - (uint32)x);
        first = r_u16(point + 2);
        second = r_u16(point + 4);
        /* the original metric uses node Y/Z, not the planar delta components */
        node_y = (sint16)first;
        node_z = (sint16)second;
        if (node_y < 0) node_y = -node_y;
        if (node_z < 0) node_z = -node_z;
        lower = node_y;
        if (distance < node_y) { lower = distance; distance = node_y; }
        if (distance < node_z) { swap = distance; distance = node_z; node_z = swap; }
        x = r_s16(extra + 0xBE);
        distance += (lower + node_z) >> 2;
        prior_index = index - x;
        if (prior_index < 0) prior_index = 1;
        else if (prior_index >= count) prior_index = count - 2;
        previous = points + (uint32)prior_index * 20;
        first = r_u16(point); second = r_u16(previous);
        forward[0] = (sint16)(first - second);
        forward[1] = 0;
        first = r_u16(point + 4); second = r_u16(previous + 4);
        forward[2] = (sint16)(first - second);
        direction[0] = (sint16)dx; direction[1] = 0; direction[2] = (sint16)dz;
        /* approved legacy repair: define only the unproduced private R21 halfword */
        direction[3] = 0;
        xport_gte_write_control(0, dx);
        xport_gte_write_control(1, dz);
        xport_gte_write_data(9, (uint16)forward[0]);
        xport_gte_write_data(10, 0);
        xport_gte_write_data(11, (uint16)forward[2]);
        xport_gte_execute(0x41E012);
        dot = xport_gte_read_data(25);
        if (movement < distance && distance >= 76 && (sint32)dot > 0) {
            first = r_u16(object + 0x344);
            forward[1] = 0;
            forward[0] = (sint16)first;
            forward[2] = (sint16)r_u16(object + 0x350);
            steer_vectors_native(object, xport_host_ref(forward), xport_host_ref(direction),
                0xC0, (uint32)distance, 0x3CC, level2p_sub_800402B4);
            return;
        }
        mode = r_s16(extra + 0xBA);
        if (mode == 0) {
            index = r_s16(extra + 0xBC);
            if (index < count - 1) {
                flags = r_u32(object + 0x38);
                w_u32(object + 0x38, flags | 0x400000);
                first = r_u16(extra + 0xBC);
                w_u16(extra + 0xBC, (uint16)(first + 1));
            } else {
                flags = r_u32(object + 0x38);
                w_u32(object + 0x38, flags | 0x1000000);
                w_u16(extra + 0xBC, 0);
            }
        } else if (mode == 1) {
            index = r_s16(extra + 0xBC);
            if (index > 0) {
                flags = r_u32(object + 0x38);
                w_u32(object + 0x38, flags | 0x400000);
                first = r_u16(extra + 0xBC);
                w_u16(extra + 0xBC, (uint16)(first - 1));
            } else {
                flags = r_u32(object + 0x38);
                w_u32(object + 0x38, flags | 0x800000);
                w_u16(extra + 0xBC, (uint16)(raw_count - 1));
            }
        } else if (mode == 2) {
            index = r_s16(extra + 0xBC);
            if (index <= 0) {
                flags = r_u32(object + 0x38);
                w_u32(object + 0x38, flags | 0x800000);
                w_u16(extra + 0xBC, 1);
                w_u16(extra + 0xBE, 1);
            } else if (index < count - 1) {
                flags = r_u32(object + 0x38);
                w_u32(object + 0x38, flags | 0x400000);
                first = r_u16(extra + 0xBC);
                second = r_u16(extra + 0xBE);
                w_u16(extra + 0xBC, (uint16)(first + second));
            } else {
                flags = r_u32(object + 0x38);
                w_u32(object + 0x38, flags | 0x1000000);
                w_u16(extra + 0xBC, (uint16)(raw_count - 2));
                w_u16(extra + 0xBE, 0xFFFF);
            }
        }
    }
}
