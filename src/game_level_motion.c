#include <string.h>
#include <stdlib.h>
#include "game_draft_signatures.h"
#include "game_level_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include "psx_gte.h"

sint32 route_planar_distance(uint32 x, uint32 z)
{
    sint32 dx = (sint16)x, dz = (sint16)z, swap;
    if (dx < 0) dx = -dx;
    if (dz < 0) dz = -dz;
    if (dx < dz) { swap = dx; dx = dz; dz = swap; }
    return dx + (dz >> 2);
}

void sub_80040A0C(uint32 object)
{
    uint32 extra, table, route, points, point, previous, first, second, raw_count;
    uint32 dx, dz, flags, dot;
    sint32 count, movement, distance, index, prior_index, mode, x, z, node_y, node_z, lower, swap;
    sint16 direction[4], forward[3];
    FUNCTION_MARKER(0x80040A0C, "LEVEL.BIN");
    extra = r_u32(object + 0x38C);
    table = r_u32(0x8009E290);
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
                0xC0, (uint32)distance, 0x3C8, level_sub_8003FFA4);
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

void level_sub_80040DF4(uint32 object)
{
    uint32 data, flags, old_flags, value, movement, current, target, property, threshold;
    FUNCTION_MARKER(0x80040DF4u, "LEVEL.BIN");
    data = r_u32(object + 0x38Cu);
    value = r_u32(object + 0x20Cu);
    w_u32(data + 0x94u, value);
    value = r_u32(object + 0x210u);
    flags = r_u32(data + 4u);
    w_u32(data + 0x98u, value);
    old_flags = r_u32(data + 8u);
    value = r_u32(object + 0x214u);
    movement = r_u32(data + 4u);
    w_u32(data + 8u, old_flags & 0xFFFFFFFCu);
    w_u32(data + 0x9Cu, value);
    if (!(movement & 4u)) w_u32(data + 8u, old_flags & 0xFFFFFFE0u);
    if (flags & 1u) {
        target = r_u32(data + 0x10u);
        property = r_u32(data + 0x50u);
        sub_800404E8(object, target, property, 0u);
    }
    if (flags & 0x4000u) {
        target = r_u32(data + 0x10u);
        property = r_u32(data + 0x50u);
        sub_800404E8(object, target, property, 1u);
    }
    if (flags & 0x1000u) {
        current = r_u32(object + 0x38Cu);
        property = r_u32(data + 0x80u);
        target = r_u32(current + 0x40u);
        threshold = (uint32)(sint32)r_s16(current + 0xA8u);
        sub_800408B4(object, target, property, threshold);
    }
    if (flags & 0x800u) {
        target = r_u32(data + 0x3Cu);
        property = r_u32(data + 0x7Cu);
        threshold = (uint32)(sint32)r_s16(data + 0xA8u);
        sub_80040618(object, target, property, threshold);
    }
    if ((flags & 4u) && !(flags & 0x5C03u)) {
        (void)r_u32(data + 0x18u);
        (void)r_s16(data + 0xC0u);
        level_sub_8003FFA4(object);
    }
    if (flags & 2u) level_sub_80040A0C(object);
    current = r_u32(object + 0x38Cu);
    value = r_u32(current + 8u);
    w_u32(current + 8u, value & 0xFFFFFFDFu);
}
static uint32 collision_square(uint32 x, uint32 y, uint32 *second)
{
    VECTOR input, output;
    input.vx = (sint16)x; input.vy = (sint16)y; input.vz = 0; input.pad = 0;
    /* TODO: Original third SQR input is unspecified; its result is not consumed */
    Square0(&input, &output); if (second) *second = (uint32)output.vy;
    return (uint32)output.vx;
}

static void level_contact_load_matrix(uint32 matrix, uint32 translation)
{
    uint32 first, second, third;
    first = r_u32(matrix); second = r_u32(matrix + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(matrix + 8); second = r_u32(matrix + 12); third = r_u32(matrix + 16);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    if (translation) {
        first = r_u32(matrix + 20); second = r_u32(matrix + 24);
        xport_gte_write_control(5, first); third = r_u32(matrix + 28);
        xport_gte_write_control(6, second); xport_gte_write_control(7, third);
    }
}

static uint32 level_contact_plane_dot(uint32 row, const SVECTOR *vector)
{
    uint32 first, second, x, y, z;
    first = r_u32(row); second = r_u32(row + 4);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    x = (uint16)vector->vx; y = (uint16)vector->vy; z = (uint16)vector->vz;
    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
    xport_gte_execute(0x41E012);
    return xport_gte_read_data(25);
}

static void level_contact_transform_vector(const SVECTOR *vector)
{
    xport_gte_write_data(0, (uint16)vector->vx | ((uint32)(uint16)vector->vy << 16));
    xport_gte_write_data(1, (uint16)vector->vz);
    xport_gte_execute(0x486012);
}

uint32 convex_contact_refs_native(uint32 object, uint32 other, XportMemoryRef normal_out, uint32 mode, uint32 peer_overlay)
{
    SVECTOR center, top, bottom, movement, work;
    MATRIX matrix;
    uint32 rotation[3], correction[3], predicted[3];
    sint32 distances[16], edges[16];
    uint16 normal[3];
    uint32 planes, plane, index, bit, near_mask = 0, inside_mask = 0, edge_mask = 0, result = 0;
    uint32 value, first, second, third, x, y, z, product, numerator, flags;
    uint32 threshold = peer_overlay ? 0x3CC : 0x3C8;
    uint32 original_address = peer_overlay ? 0x8004C134 : 0x8004B6DC;
    sint32 signed_value, signed_other, largest, lower, last, penetration, divisor, quotient;
    if (!r_u16(other + 0x2EE)) return 0;
    value = r_u16(object + 0x2E0);
    planes = r_u32(other + 0x300);
    center.vx = (sint16)value; bottom.vx = (sint16)value; top.vx = (sint16)value;
    signed_value = r_s16(object + 0x212);
    top.vy = (sint16)signed_value;
    center.vy = (sint16)r_u16(object + 0x2E2);
    signed_other = r_s16(object + 0x2D6);
    bottom.vy = (sint16)(signed_value - signed_other);
    value = r_u16(object + 0x2E4);
    center.vz = (sint16)value; bottom.vz = (sint16)value; top.vz = (sint16)value;
    first = r_s16(object + 0x21A); second = r_u16(object + 0x27C);
    movement.vx = (sint16)(first + second);
    first = r_s16(object + 0x21E); second = r_u16(object + 0x27E);
    movement.vy = (sint16)(first + second);
    first = r_u32(object + 0x200); second = r_u32(object + 0x220);
    value = first + second;
    third = r_u16(object + 0x280);
    movement.vz = (sint16)(third + (uint32)((sint32)value >> 16));
    inverse_object_points_native(other, xport_host_ref(&center), xport_host_ref(&center),
        xport_host_ref(&top), xport_host_ref(&top), xport_host_ref(&bottom), xport_host_ref(&bottom));
    if (!movement.vx && !movement.vy && !movement.vz) {
        first = r_s16(object + 0x20E); second = r_s16(object + 0x25A);
        movement.vx = (sint16)(first - second);
        first = r_s16(object + 0x212); second = r_s16(object + 0x25E);
        movement.vy = (sint16)(first - second);
        first = r_s16(object + 0x216); second = r_s16(object + 0x262);
        movement.vz = (sint16)(first - second);
    } else {
        flags = r_u32(object + 0xC);
        if (flags & 1) {
            rotation[0] = 0;
            rotation[1] = r_u32(object + 0x22C);
            rotation[2] = r_u32(object + 0x230);
            level_scaled_matrix_inputs_native(object + 0x20C, rotation, object + 0x270, &matrix);
            gte_SetRotMatrix(&matrix); gte_SetTransMatrix(&matrix);
        } else level_contact_load_matrix(object + 0x340, 1);
        level_contact_transform_vector(&movement);
        x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
        movement.vx = (sint16)x; movement.vy = (sint16)y; movement.vz = (sint16)z;
    }
    inverse_object_vector_native(other, xport_host_ref(&movement), xport_host_ref(&movement));
    if (r_u32(object + 0x18) & 1) return 0;
    for (index = 0, plane = planes; index < r_u16(other + 0x2EE); ++index, plane += 28) {
        /* legacy repair: reject the original fixed-array overflow */
        if (index >= 16) draft_fail_fast("contact plane count exceeds native capacity16", original_address);
        value = level_contact_plane_dot(plane + 4, &center);
        signed_value = r_s16(plane + 10);
        distances[index] = (sint32)((uint32)((sint32)value >> 15) - (uint32)signed_value);
        signed_value = r_s16(plane + 6);
        if (signed_value < 0) value = level_contact_plane_dot(plane + 4, &bottom);
        else value = level_contact_plane_dot(plane + 4, &top);
        signed_value = r_s16(plane + 10);
        edges[index] = (sint32)((uint32)((sint32)value >> 15) - (uint32)signed_value);
        bit = 1 << index;
        if (distances[index] < 0) {
            near_mask |= bit;
            inside_mask |= bit;
        } else {
            value = r_u16(object + 0x2E8);
            first = 1;
            if ((sint32)value < distances[index]) {
                signed_value = movement.vx;
                signed_other = movement.vz;
                if (signed_value < 0) signed_value = -signed_value;
                if (signed_other < 0) signed_other = -signed_other;
                lower = movement.vy;
                if (lower < 0) lower = -lower;
                largest = signed_value;
                if (largest < lower) { largest = lower; lower = signed_value; }
                last = signed_other;
                if (largest < signed_other) { last = largest; largest = signed_other; }
                largest += (lower + last) >> 2;
                if (distances[index] - largest > 0) first = 0;
            }
            if (first) near_mask |= bit;
        }
        signed_value = r_s16(object + threshold);
        if (edges[index] <= signed_value) edge_mask |= bit;
    }
    for (index = 0, plane = planes; index < r_u16(other + 0x2EE); ++index, plane += 28) {
        if (index >= 16) draft_fail_fast("contact plane count exceeds native capacity16", original_address);
        bit = 1 << index;
        signed_value = (sint32)r_u32(object + 0x21C);
        if (signed_value >= 0) {
            flags = r_u32(plane);
            if ((flags & 1) && (near_mask & bit)) {
                first = r_u32(plane + 12); second = r_u32(plane + 16);
                if ((inside_mask & first) == second) {
                    first = r_u32(plane + 20); second = r_u32(plane + 24);
                    if ((near_mask & first) == second) {
                        first = r_s16(plane + 4);
                        product = first * center.vx;
                        first = r_s16(plane + 8);
                        second = first * center.vz;
                        third = r_s16(plane + 10);
                        numerator = (third << 15) - (product + second);
                        divisor = r_s16(plane + 6);
                        if (!divisor || (divisor == -1 && numerator == 0x80000000))
                            draft_fail_fast("contact plane signed division trap", original_address);
                        quotient = (sint32)numerator / divisor;
                        value = r_u32(other + 0x210);
                        w_u32(object + 0x210, value + ((uint32)quotient << 16));
                        value = r_u32(other + 0x18); w_u32(other + 0x18, value | 8);
                        value = r_u32(object + 0x18);
                        w_u32(object + 0x21C, 0); w_u32(object + 0x18, value | 1);
                        if (peer_overlay) level2p_sub_80068A04(object + 0x2C, other);
                        else level_sub_8006D84C(object + 0x2C, other);
                        value = r_u32(object + 0x18); first = r_u32(object + 0x284);
                        w_u32(object + 0x18, value | 4);
                        if (!first) result |= 1;
                        w_u32(object + 0x284, 1);
                    }
                }
            }
        }
        if (!mode && !(movement.vx || movement.vy || movement.vz)) continue;
        flags = r_u32(plane);
        if (!(flags & 2) || !(near_mask & bit)) continue;
        if (distances[index] < 0) continue;
        first = r_u32(plane + 12); second = r_u32(plane + 16);
        if ((inside_mask & first) != second) continue;
        first = r_u32(plane + 20); second = r_u32(plane + 24);
        third = near_mask & first;
        if (third != second || (edge_mask & first) != third) continue;
        signed_value = r_s16(object + threshold);
        penetration = signed_value - edges[index];
        if (penetration <= 0 && !mode) continue;
        signed_value = r_s16(other + 0x2F2);
        if (center.vy < signed_value) continue;
        value = r_s16(plane + 4);
        product = value * penetration;
        work.vy = 0;
        work.vx = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        value = r_s16(plane + 8);
        product = value * penetration;
        work.vz = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        level_contact_load_matrix(other + 0x340, 0);
        level_contact_transform_vector(&work);
        value = r_s16(plane + 4);
        first = r_s16(object + threshold);
        product = (0 - value) * first;
        work.vx = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        value = r_s16(plane + 8);
        first = r_s16(object + threshold);
        product = (0 - value) * first;
        work.vz = (sint16)((sint32)((product << 1) + 0x8000) >> 16);
        correction[0] = xport_gte_read_data(25);
        correction[1] = xport_gte_read_data(26);
        correction[2] = xport_gte_read_data(27);
        level_contact_transform_vector(&work);
        if (!mode) {
            value = r_u32(object + 0x20C);
            w_u32(object + 0x20C, value + (correction[0] << 16));
            value = r_u32(object + 0x214);
            w_u32(object + 0x214, value + (correction[2] << 16));
        }
        correction[0] = xport_gte_read_data(25);
        correction[1] = xport_gte_read_data(26);
        correction[2] = xport_gte_read_data(27);
        value = r_u32(object + 0x20C);
        predicted[0] = value + (correction[0] << 16);
        first = r_u32(object + 0x2D4); second = r_u32(object + 0x210);
        predicted[1] = second - (uint32)((sint32)first >> 1);
        value = r_u32(object + 0x214);
        predicted[2] = value + (correction[2] << 16);
        if (!mode) {
            first = (uint16)movement.vx | ((uint32)(uint16)movement.vy << 16);
            xport_gte_write_control(0, first);
            /* approved legacy repair: define only the private matrix row R21 */
            xport_gte_write_control(1, (uint16)movement.vz);
            x = r_u16(plane + 4); y = r_u16(plane + 6); z = r_u16(plane + 8);
            xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
            xport_gte_execute(0x41E012);
            value = xport_gte_read_data(25);
            if ((sint32)value >= 0) continue;
        }
        flags = r_u32(plane);
        if (!(flags & 8)) {
            value = r_u32(object + 0x38); w_u32(object + 0x38, value | 0x8000);
        } else {
            value = r_u32(object + 0x38); first = r_u32(object + 0x48);
            w_u32(object + 0x38, value | 0x40);
            if ((sint32)first <= 0) {
                flags = r_u32(object + 0xC);
                if (flags & 5) {
                    value = r_u32(other + 0xF8);
                    if (peer_overlay) level2p_sub_8004B60C(object, value, other);
                    else sub_8004AC58(object, value, other);
                }
            }
        }
        signed_value = r_s16(plane + 6);
        if (signed_value > 0 && (sint32)r_u32(object + 0x21C) <= 0) {
            if (!r_u32(object + 0x284)) {
                product = (uint32)signed_value * penetration;
                value = r_u32(object + 0x1F4);
                w_u32(object + 0x1F4, value + (((product << 1) + 0x8000) & 0xFFFF0000));
            }
            w_u32(object + 0x21C, 0);
            value = r_u32(other + 0x18); w_u32(other + 0x18, value | 0x10);
        }
        result |= 2;
        w_u32(object + 0x200, 0); w_u32(object + 0x218, 0); w_u32(object + 0x220, 0);
        level_contact_load_matrix(other + 0x340, 0);
        value = r_u32(plane + 4); xport_gte_write_data(0, value);
        value = r_u32(plane + 8); xport_gte_write_data(1, value);
        xport_gte_execute(0x486012);
        x = xport_gte_read_data(9); y = xport_gte_read_data(10); z = xport_gte_read_data(11);
        if (normal_out.kind == XPORT_MEMORY_REF_GUEST) {
            w_u16(normal_out.guest_address, x);
            w_u16(normal_out.guest_address + 2, y);
            w_u16(normal_out.guest_address + 4, z);
        } else {
            normal[0] = (uint16)x; normal[1] = (uint16)y; normal[2] = (uint16)z;
            memcpy(normal_out.host_pointer, normal, sizeof(normal));
        }
    }
    (void)predicted;
    return result;
}

uint32 sub_8004B6DC(uint32 object, uint32 other, uint32 normal_out, uint32 mode)
{
    FUNCTION_MARKER(0x8004B6DC, "LEVEL.BIN");
    return convex_contact_refs_native(object, other, xport_guest_ref(normal_out), mode, 0);
}

uint32 level_contact_native_normal(uint32 moving, uint32 owner, SVECTOR *normal_output, uint32 force)
{
    return convex_contact_refs_native(moving, owner, xport_host_ref(normal_output), force, 0);
}

void level_sub_80042524(uint32 object)
{
    uint32 index, record = 0x80091190, current;
    FUNCTION_MARKER(0x80042524, "LEVEL.BIN");
    /* native-local adapter TODO: permitted readonly four-byte boundary */
    
    for (index = 1; index < 24; ++index, record += 52) {
        if (object_handle_equals_refs_native(record + 4, xport_host_ref(&object), 0)) {
            current = object;
            w_u16(record + 0x2C, r_u16(current + 0x20E));
            w_u16(record + 0x2E, r_u16(current + 0x212));
            w_u16(record + 0x30, r_u16(current + 0x216));
            level_sub_8006D84C(record + 4, 0);
        }
    }
}

void level_sub_8006B89C(uint32 object)
{
    uint32 current, next;
    FUNCTION_MARKER(0x8006B89Cu, "LEVEL.BIN");
    if (!object) return;
    current = r_u32(0x8009D64Cu);
    if (current == object) { w_u32(0x8009D64Cu, r_u32(object + 4u)); return; }
    while (current) {
        next = r_u32(current + 4u);
        if (next == object) { w_u32(current + 4u, r_u32(next + 4u)); return; }
        current = next;
    }
}

void level_sub_8006DA50(uint32 object)
{
    uint32 index;
    FUNCTION_MARKER(0x8006DA50, "LEVEL.BIN");
    index = sub_8006D898(object);
    w_u32(0x8009DE78 + index * 4, 1);
}

void sub_8006A318(uint32 object)
{
    uint32 state;
    FUNCTION_MARKER(0x8006A318, "LEVEL.BIN");
    sub_800665FC(object, 0);
    state = r_u32(object + 0x38C);
    if (state) sub_80036E44(state);
    sub_8008A4F8(object, 2);
}

void sub_8006A37C(uint32 object)
{
    uint32 render;
    FUNCTION_MARKER(0x8006A37Cu, "LEVEL.BIN");
    render = r_u32(object + 0x100u);
    if (render) sub_8006B234(render, object, 2u);
    sub_8006A318(object);
}

void sub_80066918(uint32 message)
{
    uint32 head;
    FUNCTION_MARKER(0x80066918u, "LEVEL.BIN");
    head = r_u32(0x8009D5B4u); w_u32(0x8009D5B4u, message); w_u32(message + 0x20u, head);
}

uint32 level_message_owner_matches(uint32 handle, uint32 owner)
{
    uint32 reference, object = 0;
    if (sub_8006D8AC(handle)) return owner == 0;
    reference = r_u32(handle);
    if (reference) object = r_u32(0x8009D678 + (reference & 0xFFFF) * 4);
    return owner == object;
}

void sub_800665FC(uint32 owner, uint32 instance)
{
    uint32 data, count = 0, index, offset = 0, node, previous, next, heads, matched;
    FUNCTION_MARKER(0x800665FC, "LEVEL.BIN");
    data = r_u32(owner + 0x1C);
    if (data && r_u32(r_u32(data + 4) + 0xC)) level_sub_800664A0(owner, 0, 0x1A);
    data = r_u32(0x8009D5AC);
    if (data) count = r_u32(data);
    for (index = 0; index < count; ++index, offset += 4) {
        previous = 0;
        heads = r_u32(0x8009D5B0);
        node = r_u32(heads + offset);
        while (node) {
            matched = 0;
            if (owner) {
                matched = level_message_owner_matches(node, owner);
                if (!matched) matched = level_message_owner_matches(node + 0xC, owner);
            }
            if (!matched && instance) {
                matched = instance == r_u32(node + 4);
                if (!matched) matched = instance == r_u32(node + 0x10);
            }
            if (matched) {
                if (!previous) {
                    heads = r_u32(0x8009D5B0);
                    next = r_u32(node + 0x20);
                    w_u32(heads + offset, next);
                } else {
                    next = r_u32(node + 0x20);
                    w_u32(previous + 0x20, next);
                }
                next = r_u32(node + 0x20);
                sub_80066918(node);
                node = next;
            } else {
                previous = node;
                node = r_u32(node + 0x20);
            }
        }
    }
}

uint32 level_sub_8007C030(uint32 object, uint32 other)
{
    SVECTOR direction;
    SVECTOR collision_normal;
    uint32 kind, result, product, old, delta;
    sint32 first, second, dx, dz, abs_x, abs_z, maximum, minimum, overlap;
    FUNCTION_MARKER(0x8007C030, "LEVEL.BIN");
    kind = r_u32(other + 8);
    if ((kind == 0x1402 || kind == 0x1405) && r_u32(r_u32(other + 0x100) + 0x6C) == 0x80) {
        first = r_s16(other + 0x20E); second = r_s16(object + 0x20E);
        dx = (sint16)(first - second);
        first = r_s16(other + 0x216); second = r_s16(object + 0x216);
        dz = (sint16)(first - second);
        direction.vx = dx; direction.vy = 0; direction.vz = dz; direction.pad = 0;
        abs_x = dx < 0 ? -dx : dx; abs_z = dz < 0 ? -dz : dz;
        maximum = abs_x; minimum = abs_z;
        if (maximum < minimum) { maximum = abs_z; minimum = abs_x; }
        first = r_s16(other + 0x2EC); second = r_s16(object + 0x2EC);
        overlap = first + second - (maximum + (minimum >> 2));
        if (overlap <= 0) return 0;
        VectorNormalSS(&direction, &direction);
        if (overlap > 0x41) overlap = 0x41;
        delta = 0u - (uint32)direction.vx; product = delta * (uint32)overlap;
        old = r_u32(object + 0x1F0);
        w_u32(object + 0x1F0, old + ((uint32)((sint32)product >> 12) << 16));
        delta = 0u - (uint32)direction.vz; product = delta * (uint32)overlap;
        old = r_u32(object + 0x1F8);
        w_u32(object + 0x200, 0); w_u32(object + 0x218, 0); w_u32(object + 0x220, 0);
        w_u32(object + 0x1F8, old + ((uint32)((sint32)product >> 12) << 16));
    } else {
        result = level_contact_native_normal(object, other, &collision_normal, 0);
        if (!result) return 0;
        sub_8006A76C(object);
    }
    return 1;
}

uint32 level_region_sphere_refs_native(XportMemoryRef point, uint32 extra, uint32 center, uint32 radius)
{
    const uint8 *host = NULL;
    sint16 component;
    sint32 px, cx, py, pz, cy, cz;
    uint32 sum, combined;
    if (point.kind == XPORT_MEMORY_REF_HOST) {
        if (!xport_memory_readable(point.host_pointer, 6))
            draft_fail_fast("Invalid native region point", 0x80083988);
        host = point.host_pointer;
    } else if (point.kind != XPORT_MEMORY_REF_GUEST)
        draft_fail_fast("Invalid region point reference", 0x80083988);
    if (host) { memcpy(&component, host, 2); px = component; }
    else px = r_s16(point.guest_address);
    cx = r_s16(center);
    if (host) { memcpy(&component, host + 2, 2); py = component; }
    else py = r_s16(point.guest_address + 2);
    if (host) { memcpy(&component, host + 4, 2); pz = component; }
    else pz = r_s16(point.guest_address + 4);
    cy = r_s16(center + 2); cz = r_s16(center + 4);
    xport_gte_write_data(9, (uint32)(px - cx));
    xport_gte_write_data(10, (uint32)(py - cy));
    xport_gte_write_data(11, (uint32)(pz - cz));
    xport_gte_execute(0xA00428);
    combined = extra + radius;
    {
        uint32 first, second, third;
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        sum = first + second + third;
    }
    return (sint32)(combined * combined - sum) > 0;
}

uint32 level_sub_80083988(uint32 point, uint32 extra, uint32 center, uint32 radius)
{
    FUNCTION_MARKER(0x80083988, "LEVEL.BIN");
    return level_region_sphere_refs_native(xport_guest_ref(point), extra, center, radius);
}

uint32 sub_8004CB18(uint32 owner, uint32 target)
{
    sint32 tx, ox, ty, tz, oy, oz;
    uint32 radius, other_radius, first, second, third, metric;
    FUNCTION_MARKER(0x8004CB18, "LEVEL.BIN");
    if (!r_u16(target + 0x2E8)) return 0;
    if (!r_u16(owner + 0x2E8)) return 0;
    tx = r_s16(target + 0x2E0);
    ox = r_s16(owner + 0x2E0);
    ty = r_s16(target + 0x2E2);
    tz = r_s16(target + 0x2E4);
    oy = r_s16(owner + 0x2E2);
    oz = r_s16(owner + 0x2E4);
    xport_gte_write_data(9, tx - ox);
    xport_gte_write_data(10, ty - oy);
    xport_gte_write_data(11, tz - oz);
    xport_gte_execute(0xA00428);
    radius = r_u16(target + 0x2E8);
    other_radius = r_u16(owner + 0x2E8);
    radius += other_radius;
    metric = radius * radius;
    first = xport_gte_read_data(25);
    second = xport_gte_read_data(26);
    third = xport_gte_read_data(27);
    metric -= first + second + third;
    return (sint32)metric > 0;
}

uint32 sub_8004C990(uint32 object, uint32 first_out, uint32 other, uint32 second_out)
{
    FUNCTION_MARKER(0x8004C990u, "LEVEL.BIN");
    return level2p_shape_pair_refs_native(object, xport_guest_ref(first_out), other, xport_guest_ref(second_out));
}

uint32 level_region_cylinder_refs_native(XportMemoryRef point, uint32 center, uint32 radius, uint32 lower, uint32 upper)
{
    const uint8 *host = NULL;
    sint16 component;
    uint32 swap, dx, dz, sum;
    sint32 first, second, x, z, dy;
    if (point.kind == XPORT_MEMORY_REF_HOST) {
        if (!xport_memory_readable(point.host_pointer, 6))
            draft_fail_fast("Invalid native region point", 0x800839F0);
        host = point.host_pointer;
    } else if (point.kind != XPORT_MEMORY_REF_GUEST)
        draft_fail_fast("Invalid region point reference", 0x800839F0);
    lower = 0u - lower; upper = 0u - upper;
    if ((sint32)upper < (sint32)lower) { swap = upper; upper = lower; lower = swap; }
    if (host) { memcpy(&component, host + 2, 2); first = component; }
    else first = r_s16(point.guest_address + 2);
    second = r_s16(center + 2); dy = first - second;
    if (dy < (sint32)lower || (sint32)upper < dy) return 0u;
    if (host) { memcpy(&component, host, 2); first = component; }
    else first = r_s16(point.guest_address);
    second = r_s16(center);
    if (host) { memcpy(&component, host + 4, 2); x = component; }
    else x = r_s16(point.guest_address + 4);
    z = r_s16(center + 4);
    dx = (uint32)(first - second); dz = (uint32)(x - z);
    if ((sint32)radius < (sint32)(0u - dx) || (sint32)radius < (sint32)dx ||
        (sint32)radius < (sint32)(0u - dz) || (sint32)radius < (sint32)dz) return 0u;
    sum = dx * dx + dz * dz;
    return (sint32)(radius * radius - sum) > 0;
}

uint32 level_sub_800839F0(uint32 point, uint32 center, uint32 radius, uint32 lower, uint32 upper)
{
    FUNCTION_MARKER(0x800839F0, "LEVEL.BIN");
    return level_region_cylinder_refs_native(xport_guest_ref(point), center, radius, lower, upper);
}

uint32 level_region_contains_refs_native(XportMemoryRef point, uint32 extra, uint32 descriptor)
{
    uint32 data, result;
    sint32 type, first, second, third;
    data = r_u32(descriptor + 4); type = r_s16(data + 0x28);
    if (type == 0) {
        first = r_s16(data + 0x2A);
        result = level_region_sphere_refs_native(point, extra, data + 0x10, first);
    } else if (type == 1) {
        first = r_s16(data + 0x2A); second = r_s16(data + 0x2C); third = r_s16(data + 0x2E);
        result = level_region_cylinder_refs_native(point, data + 0x10, first, second, third);
    }
    else if (type == 2) result = level_region_box_refs_native(point, descriptor);
    else return 0u;
    return result != 0u;
}

uint32 level_sub_80083D30(uint32 point, uint32 extra, uint32 descriptor)
{
    FUNCTION_MARKER(0x80083D30, "LEVEL.BIN");
    return level_region_contains_refs_native(xport_guest_ref(point), extra, descriptor);
}

void level_sub_800840E0(uint32 object)
{
    uint32 identity, old_identity, lists, list, old_list, state, table, cursor, old_cursor;
    uint32 end, old_end, bits, incoming, changed, bit, old_bit, value, old_value;
    FUNCTION_MARKER(0x800840E0u, "LEVEL.BIN");
    identity = r_u32(object + 0x390u); lists = r_u32(0x8009EC5Cu); old_identity = r_u32(object + 0x398u);
    list = r_u32(lists + identity * 4u); state = r_u32(0x8009D648u);
    old_list = r_u32(lists + old_identity * 4u); state = r_u32(state + 0x388u);
    table = r_u32(state + 0x14u); cursor = list + 2u;
    if (identity == 0xFFFFu) {
        if (old_identity == identity) return;
        bits = r_u32(object + 0x39Cu); old_cursor = old_list + 2u;
        while (bits) {
            if (bits & 1u) level_sub_8008406C(object, table + (uint32)r_s16(old_cursor) * 8u);
            bits >>= 1; old_cursor += 2u;
        }
        return;
    }
    if (old_identity == 0xFFFFu) {
        bits = r_u32(object + 0x394u);
        while (bits) {
            if (bits & 1u) level_sub_80083EF0(object, table + (uint32)r_s16(cursor) * 8u);
            bits >>= 1; cursor += 2u;
        }
        return;
    }
    if (identity == old_identity) {
        incoming = r_u32(object + 0x394u); bits = r_u32(object + 0x39Cu);
        changed = incoming ^ bits; incoming &= changed; bits &= changed; old_cursor = cursor;
        while (bits) {
            if (bits & 1u) level_sub_8008406C(object, table + (uint32)r_s16(old_cursor) * 8u);
            bits >>= 1; old_cursor += 2u;
        }
        while (incoming) {
            if (incoming & 1u) level_sub_80083EF0(object, table + (uint32)r_s16(cursor) * 8u);
            incoming >>= 1; cursor += 2u;
        }
        return;
    }
    bit = old_bit = 1u; old_cursor = old_list + 2u;
    end = cursor + (0xFFu - r_u8(list)) * 2u; old_end = old_cursor + (0xFFu - r_u8(old_list)) * 2u;
    for (;;) {
        value = (uint32)r_s16(cursor); old_value = (uint32)r_s16(old_cursor);
        if (cursor == end || old_cursor == old_end) break;
        if (value == old_value) {
            incoming = (r_u32(object + 0x394u) & bit) != 0u; bits = (r_u32(object + 0x39Cu) & old_bit) != 0u;
            if (incoming != bits) {
                if (bits) level_sub_8008406C(object, table + value * 8u);
                else level_sub_80083EF0(object, table + value * 8u);
            }
        }
        if (value <= old_value) { cursor += 2u; bit <<= 1; }
        if (old_value <= value) { old_cursor += 2u; old_bit <<= 1; }
    }
    if (cursor == end) {
        while (old_cursor != old_end) {
            if (r_u32(object + 0x39Cu) & old_bit) level_sub_8008406C(object, table + (uint32)r_s16(old_cursor) * 8u);
            old_cursor += 2u; old_bit <<= 1;
        }
    }
    while (cursor != end) {
        if (r_u32(object + 0x394u) & bit) level_sub_80083EF0(object, table + (uint32)r_s16(cursor) * 8u);
        cursor += 2u; bit <<= 1;
    }
}

void level_sub_80083EF0(uint32 object, uint32 descriptor)
{
    uint32 flags;
    FUNCTION_MARKER(0x80083EF0u, "LEVEL.BIN");
    flags = r_u32(object + 12u);
    if (flags & 1u) {
        if (!r_u32(r_u32(descriptor + 4u) + 12u)) level_sub_80074E10(descriptor);
        else level_sub_80083DE8(object, descriptor);
    } else if (flags & 0x50u) sub_80083E6C(object, descriptor);
}

void level_sub_80083DE8(uint32 object, uint32 descriptor)
{
    uint32 list, count, message;
    FUNCTION_MARKER(0x80083DE8u, "LEVEL.BIN");
    list = r_u32(r_u32(descriptor + 4u) + 0x38u);
    if (!list) return;
    count = r_u32(list); list += 4u;
    while (count) {
        --count; message = r_u32(list); list += 4u;
        sub_800662CC(message, 0u, descriptor, object);
    }
}

void level_sub_80074E10(uint32 descriptor)
{
    uint32 data, identity;
    FUNCTION_MARKER(0x80074E10u, "LEVEL.BIN");
    data = r_u32(descriptor + 4u); identity = r_u32(data);
    if (identity == 0x4D078F23u) sub_80054378(data);
    else if (identity < 0x4D078F24u) {
        if (identity != 0x271BD574u && identity == 0x3011B913u) level_sub_80074BB8(0x4Cu, descriptor);
    } else if (identity == 0xD1BA7D1Eu) w_u32(0x8009C840u, r_u32(0x8009C840u) | 0x24u);
}

uint32 sub_80066EA0(uint32 event, uint32 owner, uint32 instance, uint32 payload, uint32 receiver)
{
    uint32 data, registration, filter, match, target, handle, other_owner, other_instance, category;
    sint32 target_category;
    FUNCTION_MARKER(0x80066EA0, "LEVEL.BIN");
    data = r_u32(0x8009D5AC);
    if (data ? (sint32)event >= r_s32(data) : (sint32)event >= 0) {
        printf("SendMesssage: Invalid messageID! (%d)\n", (sint32)event);
        return 0;
    }
    registration = r_u32(r_u32(0x8009D5B0) + (event << 2));
    while (registration) {
        filter = r_u32(registration + 8);
        match = 0;
        switch (filter) {
        case 0: match = 1; break;
        case 1:
        case 4:
            target = instance ? instance : r_u32(owner + 0x1C);
            if (target) {
                target = r_u32(target + 4);
                target_category = r_s16(target + 0x34);
                category = r_u32(registration + 0x14);
                match = category == (uint32)target_category;
            }
            break;
        case 2:
            category = r_u32(registration + 0x14);
            match = sub_8005351C(owner, instance, category) != 0;
            break;
        case 3:
            if (owner) match = level_message_owner_matches(registration + 0xC, owner);
            if (!match && instance) match = instance == r_u32(registration + 0x10);
            break;
        case 5:
            handle = r_u32(registration + 0xC);
            other_owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
            category = r_u32(registration + 0x14);
            other_instance = r_u32(registration + 0x10);
            match = sub_8005359C(owner, instance, other_owner, other_instance, category) != 0;
            break;
        default:
            printf("Fatal Error: Unhandled FilterType(%d) for SendMesssage.\n", (sint32)filter);
            return 0;
        }
        if (match && (!receiver || receiver == r_u32(registration + 4))) {
            sub_80064858(0x8003CBF4, 0);
            sub_800670E8(registration, owner, instance, payload, event);
        }
        registration = r_u32(registration + 0x20);
    }
    return 1;
}

uint32 sub_800662CC(uint32 message, uint32 actor, uint32 trigger, uint32 sender)
{
    FUNCTION_MARKER(0x800662CCu, "LEVEL.BIN");
    return sub_80066EA0(message, actor, trigger, sender, 0u);
}

uint32 sub_8005359C(uint32 left_owner, uint32 left_instance, uint32 right_owner, uint32 right_instance, uint32 category)
{
    uint32 left_object = 0, right_object = 0, left, right, left_count, right_count;
    uint32 left_end, right_end, left_value, right_value;
    FUNCTION_MARKER(0x8005359C, "LEVEL.BIN");
    if (left_owner) left_instance = r_u32(left_owner + 0x1C);
    if (left_instance) left_object = r_u32(left_instance + 4);
    if (right_owner) right_instance = r_u32(right_owner + 0x1C);
    if (right_instance) right_object = r_u32(right_instance + 4);
    left = r_u32(left_object + 0x48);
    if (!left) return 0;
    right = r_u32(right_object + 0x48);
    if (!right) return 0;
    left_count = r_u32(left);
    right_count = r_u32(right);
    if (!left_count || !right_count) return 0;
    left += 4;
    right += 4;
    left_end = left + (left_count << 2);
    right_end = right + (right_count << 2);
    while (left < left_end && r_u16(left + 2) < category) left += 4;
    while (right < right_end && r_u16(right + 2) < category) right += 4;
    while (left < left_end && right < right_end)
    {
        left_value = r_u32(left);
        if ((left_value >> 16) != category) return 0;
        right_value = r_u32(right);
        if ((right_value >> 16) != category) return 0;
        if (left_value < right_value) left += 4;
        else
        {
            right += 4;
            if (left_value == right_value) return 1;
        }
    }
    return 0;
}

uint32 sub_80064870(uint32 object)
{
    FUNCTION_MARKER(0x80064870u, "LEVEL.BIN");
    return object ? r_u32(object + 12u) & 0x80000u : 1u;
}

uint32 level_sub_800830BC(uint32 object, uint32 other)
{
    uint32 state, other_state, identity, index = 0u, stats, count, mask, text;
    sint32 amount, capacity;
    FUNCTION_MARKER(0x800830BCu, "LEVEL.BIN");
    if (r_u32(other + 12u) & 0x20180000u) return 0u;
    state = r_u32(object + 0x388u); identity = r_u32(state); other_state = r_u32(other + 0x388u);
    count = r_u32(0x8009E874u);
    identity = r_u16(0x8009E8F2u + identity * 20u); stats = other_state;
    if ((sint32)count > 0) {
        do {
            if (r_u8(0x8009E878u + index) == identity) {
                amount = r_s16(stats + 0x56u);
                capacity = r_s16(stats + 0x5Eu);
                if (amount < capacity) {
                    sub_8005F60C(2u);
                    mask = 1u << (r_u8(other_state + 0x152u) & 31u);
                    text = r_u32(0x8009367Cu + identity * 68u);
                    sub_8005F3E8(text, 10u, 0x46u, 0u, 0u, 0u, 1u, 0x28u, 2u,
                        mask, 0x28u, 11u, 10u, 8u, 4u, 0u);
                    level_sub_80041CE8(0u, 0x20, other, 0x10000u, 0u, 0x10000u, 0x3333u, 0u, 0u, 0u, 0u);
                    level_sub_8004301C(other, index, r_u32(state + 0x14u));
                    level_sub_8006B8F0(object);
                }
                return 1u;
            }
            ++index; stats += 2u;
        } while ((sint32)index < (sint32)r_u32(0x8009E874u));
    }
    if ((sint32)index >= 4) sub_80089B04(2u, 8u);
    return 0u;
}

void sub_8005F60C(uint32 type)
{
    uint32 index = 0u, record = 0x80099F4Cu;
    FUNCTION_MARKER(0x8005F60Cu, "LEVEL.BIN");
    type &= 0xFFu;
    while ((sint32)index < (sint32)r_u32(0x80099ED0u)) {
        if (r_u8(record + 31u) == type) sub_8005F5A0(index);
        else { record += 32u; ++index; }
    }
}

void level_sub_8004301C(uint32 object, uint32 index, uint32 amount)
{
    uint32 state, field, entry, active, flags, resource;
    sint32 current, maximum, sum, kind_index, sample, bank;
    FUNCTION_MARKER(0x8004301C, "LEVEL.BIN");
    state = r_u32(object + 0x388); field = state + index * 2;
    current = r_s16(field + 0x56);
    if (current < 0) w_u16(field + 0x56, amount);
    else {
        maximum = r_s16(field + 0x5E); sum = (sint32)((uint32)current + amount);
        w_u16(field + 0x56, sum < maximum ? sum : maximum);
    }
    sub_800467EC(object);
    kind_index = r_s8(0x8009E878 + index); entry = 0x80093640 + (uint32)kind_index * 68;
    sample = r_s16(entry + 0x20);
    if (sample < 0) return;
    active = r_u8(state + 0x55); flags = r_u16(0x80093640 + active * 68 + 0x2A);
    bank = r_s16(entry + 0x22); flags = (flags >> 3) & 2;
    if (bank < 0) { resource = r_u32(entry + 0x40); bank = (sint16)r_u16(resource + 0xC8); }
    level_sub_80041CE8(bank, sample, object, 0x10000, 0, 0x7FFF, 0, 0, 0, 0, flags);
}

uint32 sub_8005F3E8(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 kind, uint32 size, uint32 identifier, uint32 mask, uint32 tag, uint32 duration, uint32 red_step, uint32 green_step, uint32 blue_step, uint32 output)
{
    uint32 index, magnitude, record;
    sint32 blue_duration, green_duration, red_duration;
    FUNCTION_MARKER(0x8005F3E8, "LEVEL.BIN");
    red &= 255;
    green &= 255;
    blue &= 255;
    kind &= 255;
    identifier &= 255;
    red_step &= 255;
    green_step &= 255;
    blue_step &= 255;
    index = sub_8005F28C(text, x, y, red, green, blue, kind, size, identifier, mask, output) & 255;
    /* original byte truncation makes the word sentinel check unreachable */
    if ((sint32)duration < 0)
    {
        magnitude = 0 - duration;
        if (!blue_step)
        {
            draft_fail_fast("original division BREAK 0x1c00", 0x8005F49C);
            return index;
        }
        blue_duration = (sint32)(magnitude - blue) / (sint32)blue_step;
        if (!green_step)
        {
            draft_fail_fast("original division BREAK 0x1c00", 0x8005F4D0);
            return index;
        }
        green_duration = (sint32)(magnitude - green) / (sint32)green_step;
        if (!red_step)
        {
            draft_fail_fast("original division BREAK 0x1c00", 0x8005F504);
            return index;
        }
        red_duration = (sint32)(magnitude - red) / (sint32)red_step;
        if (green_duration < blue_duration) blue_duration = green_duration;
        if (red_duration < blue_duration) blue_duration = red_duration;
        duration = blue_duration;
    }
    record = 0x80099F4C + (index << 5);
    w_u32(record + 0x14, duration);
    w_u8(record + 0x1C, red_step);
    w_u8(record + 0x1D, green_step);
    w_u8(record + 0x1E, blue_step);
    w_u32(record + 0x10, tag);
    return index;
}

uint32 sub_800670E8(uint32 registration, uint32 owner, uint32 instance, uint32 sender, uint32 event)
{
    uint32 next, consumer, handle, object = 0, index, message, value;
    FUNCTION_MARKER(0x800670E8, "LEVEL.BIN");
    next = r_u32(0x8009D5BC) + 1;
    consumer = r_u32(0x8009D5B8);
    if (consumer == ((sint32)next < 128 ? next : 0)) {
        printf("QueueMessage: Event queue is full!\n");
        return 0;
    }
    handle = r_u32(registration);
    if (handle) object = r_u32(0x8009D678 + ((handle & 0xFFFF) << 2));
    if (object) {
        handle = r_u32(registration);
        object = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
        if (sub_80064870(object)) return 1;
    }
    if (owner && sub_80064870(owner)) owner = 0;
    if (sender && sub_80064870(sender)) sender = 0;
    index = r_u32(0x8009D5BC);
    value = r_u32(registration + 0x18);
    message = 0x800B6460 + (index << 5);
    w_u32(message, value);
    value = r_u32(registration);
    w_u32(message + 4, value);
    value = r_u32(registration + 4);
    w_u32(message + 0x10, value);
    level_sub_8006D84C(message + 8, owner);
    index = r_u32(0x8009D5BC);
    message = 0x800B6460 + (index << 5);
    w_u32(message + 0x14, instance);
    level_sub_8006D84C(message + 0xC, sender);
    index = r_u32(0x8009D5BC);
    value = r_u32(registration + 0x1C);
    message = 0x800B6460 + (index << 5);
    w_u32(message + 0x1C, value);
    next = index + 1;
    w_u32(message + 0x18, event);
    w_u32(0x8009D5BC, (sint32)next < 128 ? next : 0);
    return 1;
}

static sint32 collision_edge(uint32 first, uint32 second, uint32 corner)
{
    xport_gte_write_data(12u, first); xport_gte_write_data(13u, second); xport_gte_write_data(14u, corner);
    xport_gte_execute(0x1400006u); return (sint32)xport_gte_read_data(24u);
}

static uint32 collision_pair(sint32 horizontal, sint32 vertical)
{
    return (uint16)horizontal | ((uint32)(uint16)vertical << 16);
}

uint32 sky_step(uint32 color, uint32 divisor)
{
    switch (divisor) {
    case 2u: return color >> 1;
    case 3u: return (color * 0x555u) >> 12;
    case 4u: return color >> 2;
    case 5u: return (color * 0x333u) >> 12;
    case 6u: return (color * 0x2ABu) >> 12;
    case 7u: return (color * 0x249u) >> 12;
    case 8u: return color >> 3;
    default: return 0u;
    }
}

void sky_band(uint32 packet, uint32 red, uint32 green, uint32 blue, uint32 dr, uint32 dg, uint32 db)
{
    w_u8(packet + 20u, (uint8)red); w_u8(packet + 28u, (uint8)red);
    w_u8(packet + 21u, (uint8)green); w_u8(packet + 29u, (uint8)green);
    w_u8(packet + 22u, (uint8)blue); w_u8(packet + 30u, (uint8)blue);
    w_u8(packet + 4u, (uint8)(red + dr)); w_u8(packet + 5u, (uint8)(green + dg)); w_u8(packet + 6u, (uint8)(blue + db));
    w_u8(packet + 12u, (uint8)(red + dr)); w_u8(packet + 13u, (uint8)(green + dg)); w_u8(packet + 14u, (uint8)(blue + db));
}

void level_sub_80088A5C(uint32 buffer_index)
{
    uint32 packet, horizon, index, dr = 0, dg = 0, db = 0, red = 0, green = 0, blue = 0, count;
    uint32 full_red, full_green, full_blue, half_red, half_green, half_blue;
    sint32 angle, band;
    FUNCTION_MARKER(0x80088A5C, "LEVEL.BIN");
    packet = 0x800B7850 + buffer_index * 0x120;
    angle = r_s16(r_u32(r_u32(0x8009D654) + 0x388) + 0x17A) >> 2;
    if (angle > 0x7F) angle = 0x7F;
    if (angle < -0x7F) angle = -0x80;
    band = (angle + 1) >> 5;
    horizon = (band >= 0 ? 4 : 3) - band;
    w_u8(0x8009EC92, horizon);
    if (horizon) {
        if (horizon == 1 || horizon == 3 || horizon == 7) {
            half_red = r_u8(0x800B7A94);
            half_blue = r_u8(0x800B7A96);
            half_green = r_u8(0x800B7A95);
        } else {
            half_red = r_u8(0x800B7A94);
            half_green = r_u8(0x800B7A95);
            half_blue = r_u8(0x800B7A96);
        }
        dr = sky_step(half_red, horizon + 1);
        dg = sky_step(half_green, horizon + 1);
        db = sky_step(half_blue, horizon + 1);
        index = 0;
        do {
            sky_band(packet, red, green, blue, dr, dg, db);
            red += dr; green += dg; blue += db;
            ++index;
            packet += 36;
        } while (index <= r_u8(0x8009EC92));
    }
    horizon = r_u8(0x8009EC92);
    if (horizon < 7) {
        if (horizon == 0 || horizon == 4 || horizon == 6) {
            full_red = r_u8(0x800B7A91);
            half_red = r_u8(0x800B7A94);
            full_green = r_u8(0x800B7A92);
            half_green = r_u8(0x800B7A95);
            half_blue = r_u8(0x800B7A96);
            full_blue = r_u8(0x800B7A93);
        } else if (horizon == 2) {
            full_red = r_u8(0x800B7A91);
            half_red = r_u8(0x800B7A94);
            half_green = r_u8(0x800B7A95);
            full_blue = r_u8(0x800B7A93);
            full_green = r_u8(0x800B7A92);
            half_blue = r_u8(0x800B7A96);
        } else {
            full_red = r_u8(0x800B7A91);
            half_red = r_u8(0x800B7A94);
            half_green = r_u8(0x800B7A95);
            full_green = r_u8(0x800B7A92);
            full_blue = r_u8(0x800B7A93);
            half_blue = r_u8(0x800B7A96);
        }
        dr = sky_step(full_red - half_red, 8 - horizon);
        dg = sky_step(full_green - half_green, 8 - horizon);
        db = sky_step(full_blue - half_blue, 8 - horizon);
    }
    red = r_u8(0x800B7A94);
    green = r_u8(0x800B7A95);
    blue = r_u8(0x800B7A96);
    count = 7 - r_u8(0x8009EC92);
    for (index = 0; (sint32)index < (sint32)count; ++index) {
        sky_band(packet, red, green, blue, dr, dg, db);
        red += dr; green += dg; blue += db;
        packet += 36;
    }
}

void sub_80064550(void)
{
    uint32 index, item, bank, ordering, packet, slot, first, second;
    sint32 depth;
    FUNCTION_MARKER(0x80064550, "LEVEL.BIN");
    for (index = 0; index < 12; ++index) {
        item = 0x8009C844 + index * 88;
        if (!r_u8(item + 4) || (r_u32(item) & 8))
            continue;
        bank = r_u32(0x8009C83C);
        ordering = r_u32(0x8009C838);
        depth = r_s8(item + 7);
        packet = item + 8 + bank * 40;
        slot = ordering + (uint32)depth * 4;
        first = r_u32(packet);
        second = r_u32(slot);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        depth = r_s8(item + 7);
        ordering = r_u32(0x8009C838);
        bank = r_u32(0x8009C83C);
        slot = ordering + (uint32)depth * 4;
        packet = item + 8 + bank * 40;
        first = r_u32(slot);
        w_u32(slot, (first & 0xFF000000) | (packet & 0xFFFFFF));
    }
}

static uint32 collision_corner_native(uint32 first_axis, uint32 first_other, uint32 second_axis, uint32 second_other, uint32 point_axis, uint32 point_other, uint32 radius_axis, uint32 radius_other, uint32 nonnegative)
{
    uint32 axis, other, descending_other, descending_axis;
    descending_other = (sint32)first_other > (sint32)second_other;
    descending_axis = (sint32)first_axis > (sint32)second_axis;
    axis = descending_other == nonnegative ? point_axis + radius_axis : point_axis - radius_axis;
    other = descending_axis == nonnegative ? point_other - radius_other : point_other + radius_other;
    return (axis & 0xFFFF) | (other << 16);
}

static void collision_edge_begin(uint32 first, uint32 second, uint32 corner)
{
    xport_gte_write_data(12, first);
    xport_gte_write_data(13, second);
    xport_gte_write_data(14, corner);
    xport_gte_execute(0x1400006);
}

uint32 sub_8007711C(uint32 point, uint32 radius, uint32 height, uint32 first, uint32 second, uint32 third, uint32 plane)
{
    FUNCTION_MARKER(0x8007711Cu, "LEVEL.BIN");
    return vertical_contact_refs_native(xport_guest_ref(point), radius, height, first, second, third, plane);
}

uint32 sub_800776C0(uint32 point, uint32 radius, uint32 height, uint32 mode, uint32 first, uint32 second, uint32 third, uint32 plane)
{
    FUNCTION_MARKER(0x800776C0u, "LEVEL.BIN");
    return cylinder_triangle_refs_native(xport_guest_ref(point), radius, height, mode, first, second, third, plane);
}







sint32 level_sub_8007848C(uint32 point, uint32 radius, uint32 height, uint32 faces, uint32 indices, uint32 face_count, uint32 movement, uint32 filter, uint32 auxiliary, uint32 planes, uint32 distances, uint32 capacity, uint32 initial_count, uint32 mode)
{
    FUNCTION_MARKER(0x8007848C, "LEVEL.BIN");
    return (sint32)collision_leaf_refs_native(0, xport_guest_ref(point), radius, height, faces, indices, face_count, xport_guest_ref(movement), filter,
        xport_guest_ref(auxiliary), xport_guest_ref(planes), xport_guest_ref(distances), capacity, initial_count, mode, 0);
}

sint32 level_sub_800787C0(uint32 point, uint32 radius, uint32 height, uint32 movement, uint32 auxiliary, uint32 planes, uint32 distances, uint32 capacity, uint32 filter, uint32 mode)
{
    FUNCTION_MARKER(0x800787C0, "LEVEL.BIN");
    return (sint32)collision_region_refs_native(0, xport_guest_ref(point), radius, height, xport_guest_ref(movement), xport_guest_ref(auxiliary),
        xport_guest_ref(planes), xport_guest_ref(distances), capacity, filter, mode, 0);
}

void level_sub_80089A0C(uint32 view)
{
    uint32 buffer_index, packet, ordering_table, frozen, index, header, head;
    FUNCTION_MARKER(0x80089A0C, "LEVEL.BIN");
    buffer_index = r_u32(view + 0x221C);
    if (r_u32(0x8009EC88) == buffer_index) return;
    packet = 0x800B7850 + buffer_index * 0x120;
    frozen = r_u32(0x8009A5E0);
    ordering_table = r_u32(view + 0x2218);
    w_u32(0x8009EC88, buffer_index);
    if (!frozen) {
        if (r_u32(0x800939F4) == 2 && r_u32(0x800939F8) == 3)
            level_sub_80089174(buffer_index);
        else
            level_sub_80088A5C(buffer_index);
    }
    for (index = 0; index < 8; ++index, packet += 36) {
        header = r_u32(packet);
        head = r_u32(ordering_table + 0x7FC);
        w_u32(packet, (header & 0xFF000000) | (head & 0xFFFFFF));
        head = r_u32(ordering_table + 0x7FC);
        w_u32(ordering_table + 0x7FC, (head & 0xFF000000) | (packet & 0xFFFFFF));
    }
}

uint32 sub_80053BD4(uint32 buffer_index, uint32 *end_out)
{
    FUNCTION_MARKER(0x80053BD4u, "LEVEL.BIN");
    *end_out = r_u32(0x8009895Cu); return r_u32(0x80098958u);
}

void sub_80053BF4(uint32 cursor)
{
    FUNCTION_MARKER(0x80053BF4u, "LEVEL.BIN");
    w_u32(0x80098958u, cursor);
}

void level_sub_80088280(uint32 view, uint32 buffer_index, uint32 ordering_table)
{
    uint32 axis, packet, x1, y1, x2, y3, header, head;
    FUNCTION_MARKER(0x80088280, "LEVEL.BIN");

    for (axis = 0; axis < 6; ++axis)
        xport_gte_write_data(axis, r_u32(0x800B7AF0 + axis * 4));
    xport_gte_execute(0x280030);
    if ((sint32)xport_gte_read_control(31) < 0) return;
    packet = 0x800B7AA0 + buffer_index * 40;
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 16, xport_gte_read_data(13));
    w_u32(packet + 24, xport_gte_read_data(14));
    x1 = r_u16(packet + 8); y1 = r_u16(packet + 10);
    x2 = r_u16(packet + 16); y3 = r_u16(packet + 26);
    w_u16(packet + 18, y1);
    header = r_u32(packet);
    w_u16(packet + 32, x2); w_u16(packet + 24, x1); w_u16(packet + 34, y3);
    head = r_u32(ordering_table + 0x7F8);
    w_u32(packet, (header & 0xFF000000) | (head & 0xFFFFFF));
    head = r_u32(ordering_table + 0x7F8);
    w_u32(ordering_table + 0x7F8, (head & 0xFF000000) | (packet & 0xFFFFFF));
}

uint32 level_sub_80088368(uint32 view)
{
    uint32 buffer_index, result, ordering_table, end, packet, group, group_byte, index, axis, offset, base;
    uint32 vector = 0x8009EC94, color = 0x8009F48C, group_count = 0;
    uint32 first, second, third, header, head, red, green, blue, value;
    FUNCTION_MARKER(0x80088368, "LEVEL.BIN");
    buffer_index = r_u32(view + 0x221C);
    result = r_u32(0x8009EC8C);
    if (result == buffer_index) return result;
    ordering_table = r_u32(view + 0x2218);
    packet = sub_80053BD4(buffer_index, &end);
    group = packet;
    offset = r_u32(0x8009D320);
    base = 0x8009D324 + offset;
    w_u32(0x8009EC8C, buffer_index);
    for (axis = 0; axis < 8; axis += 2) {
        first = xport_gte_read_control(axis);
        second = xport_gte_read_control(axis + 1);
        w_u32(base + axis * 4, first);
        w_u32(base + (axis + 1) * 4, second);
    }
    w_u32(0x8009D320, offset + 32);
    first = r_u32(0x8009C804); second = r_u32(0x8009C808);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    first = r_u32(0x8009C80C); second = r_u32(0x8009C810); third = r_u32(0x8009C814);
    xport_gte_write_control(2, first); xport_gte_write_control(3, second); xport_gte_write_control(4, third);
    xport_gte_write_control(5, 0); xport_gte_write_control(6, 0); xport_gte_write_control(7, 0);
    result = end < packet + 0xBF4;
    /* original capacity failure retains the saved matrix and marker */
    if (result) return result;
    group_byte = packet + 3;
    for (index = 0; index < 255; ++index, vector += 8, color += 4) {
        xport_gte_write_data(0, r_u32(vector));
        xport_gte_write_data(1, r_u32(vector + 4));
        xport_gte_execute(0x180001);
        if (xport_gte_read_control(31) & 0x01806000) continue;
        w_u8(0x8009EC84, (r_u8(0x8009EC84) + 1) & 7);
        w_u8(packet + 3, 2); w_u8(packet + 7, 0x68);
        red = r_u8(color); green = r_u8(color + 1); blue = r_u8(color + 2);
        if (sub_8001552C() & 3) {
            if (red > 32) red -= 32;
            if (green > 32) green -= 32;
            if (blue > 32) blue -= 32;
        }
        w_u32(packet + 8, xport_gte_read_data(14));
        w_u8(packet + 4, red); w_u8(packet + 5, green); w_u8(packet + 6, blue);
        if (group_count) {
            value = r_u8(group_byte);
            w_u32(packet, 0);
            w_u8(group_byte, (uint8)(value + 3));
            if (group_count == 4) {
                group_count = 0xFFFFFFFF;
                group_byte += 60;
                header = r_u32(group);
                head = r_u32(ordering_table + 0x7FC);
                w_u32(group, (header & 0xFF000000) | (head & 0xFFFFFF));
                value = group & 0xFFFFFF;
                head = r_u32(ordering_table + 0x7FC);
                group += 60;
                w_u32(ordering_table + 0x7FC, (head & 0xFF000000) | value);
            }
        }
        ++group_count;
        packet += 12;
    }
    if (group_count) {
        header = r_u32(group);
        head = r_u32(ordering_table + 0x7FC);
        w_u32(group, (header & 0xFF000000) | (head & 0xFFFFFF));
        head = r_u32(ordering_table + 0x7FC);
        w_u32(ordering_table + 0x7FC, (head & 0xFF000000) | (group & 0xFFFFFF));
    }
    sub_80053BF4(packet);
    if (r_u32(0x8009EC68)) level_sub_80088280(view, buffer_index, ordering_table);
    offset = r_u32(0x8009D320) - 32;
    base = 0x8009D324 + offset;
    second = r_u32(base + 4);
    w_u32(0x8009D320, offset);
    first = r_u32(base);
    xport_gte_write_control(0, first); xport_gte_write_control(1, second);
    for (axis = 2; axis < 8; axis += 2) {
        second = r_u32(base + (axis + 1) * 4);
        first = r_u32(base + axis * 4);
        xport_gte_write_control(axis, first);
        xport_gte_write_control(axis + 1, second);
        if (axis == 6) result = first;
    }
    return result;
}

void sub_80053B8C(uint32 buffer)
{
    uint32 resource, size, base, cursor;
    FUNCTION_MARKER(0x80053B8C, "LEVEL.BIN");
    resource = r_u32(0x8009CC64); size = r_u32(resource + 0x98);
    base = r_u32(0x80098980); cursor = base + size * buffer;
    w_u32(0x80098958, cursor);
    size = r_u32(resource + 0x98); w_u32(0x8009895C, cursor + size - 1);
}

void sub_80050548(uint32 view)
{
    uint32 data, source, destination, offset, word, words[4], elapsed, previous, maximum, ordering_table;
    FUNCTION_MARKER(0x80050548, "LEVEL.BIN");
    data = r_u32(r_u32(r_u32(0x8009D654) + 0x388) + 0xA4);
    w_u32(0x8009A628, data); SetGeomScreen((sint32)data);
    source = r_u32(view + 0x388) + 0xE4; destination = 0x8009C7E8;
    for (offset = 0; offset < 48; offset += 16) {
        for (word = 0; word < 4; ++word) words[word] = r_u32(source + offset + word * 4);
        for (word = 0; word < 4; ++word) w_u32(destination + offset + word * 4, words[word]);
    }
    for (word = 0; word < 3; ++word) words[word] = r_u32(source + 48 + word * 4);
    for (word = 0; word < 3; ++word) w_u32(destination + 48 + word * 4, words[word]);
    ordering_table = 0x8009A7C8 + (r_u32(0x8009C824) << 12);
    w_u32(0x8009C838, ordering_table); ClearOTagRNativePSX(psx_addr(ordering_table, 0x800), 0x200, 0x8002DFD8, 0x8002DFC4);
    elapsed = r_u32(0x80098958); previous = r_u32(0x80097FC4); maximum = r_u32(0x80097FD8);
    elapsed -= previous;
    if ((sint32)maximum < (sint32)elapsed) w_u32(0x80097FD8, elapsed);
    data = r_u32(0x8009C83C) == 0; w_u32(0x8009C83C, data);
    sub_80053B8C(data); w_u32(0x80097FC4, r_u32(0x80098958));
}

void sub_800503D4(void)
{
    uint32 table, buffer, object;
    FUNCTION_MARKER(0x800503D4, "LEVEL.BIN");
    sub_80050548(r_u32(0x8009D638));
    if (r_u8(r_u32(0x8009CC64) + 0x58F)) level_sub_80088368(0x8009A620);
    if (r_u32(r_u32(0x8009CC64) + 0x58C) & 0xFFFFFF) level_sub_80089A0C(0x8009A620);
    sub_80064550();
    table = r_u32(0x8009C838); buffer = r_u32(0x8009C83C);
    sub_8005F86C(table, buffer, 0);
    object = r_u32(0x8009D64C);
    level_sub_8006C714(0x8009A620, object);
    object = r_u32(0x8009D654);
    level_sub_8008019C(object, 0x8009A620);
    sub_800504F8();
    w_u32(0x80097FB0, 1);
}

void sub_8005F5A0(uint32 index)
{
    uint32 count, source, destination, offset, words[4];
    FUNCTION_MARKER(0x8005F5A0u, "LEVEL.BIN");
    count = r_u32(0x80099ED0u) - 1u; w_u32(0x80099ED0u, count);
    source = 0x80099F4Cu + count * 32u; destination = 0x80099F4Cu + index * 32u;
    for (offset = 0u; offset < 4u; ++offset) words[offset] = r_u32(source + offset * 4u);
    for (offset = 0u; offset < 4u; ++offset) w_u32(destination + offset * 4u, words[offset]);
    for (offset = 0u; offset < 4u; ++offset) words[offset] = r_u32(source + 16u + offset * 4u);
    for (offset = 0u; offset < 4u; ++offset) w_u32(destination + 16u + offset * 4u, words[offset]);
}

void sub_8005F69C(void)
{
    uint32 index = 0, record, timer, hold, first, second;
    sint32 red, green, blue;
    FUNCTION_MARKER(0x8005F69C, "LEVEL.BIN");
    if (r_s32(0x80099ED0) > 0)
    {
        do
        {
            record = 0x80099F4C + (index << 5);
            timer = r_u32(record + 12);
            if (timer == 0xFFFFFFFF) index++;
            else
            {
                timer--;
                w_u32(record + 12, timer);
                if ((sint32)timer > 0) index++;
                else sub_8005F5A0(index);
            }
        } while ((sint32)index < r_s32(0x80099ED0));
    }
    index = 0;
    record = 0x80099F4C;
    while ((sint32)index < r_s32(0x80099ED0))
    {
        timer = r_u32(record + 16);
        if ((sint32)timer < 0) goto next_record;
        if ((sint32)timer > 0)
        {
            hold = r_u32(record + 20);
            w_u32(record + 16, timer - 1);
            if ((sint32)hold <= 0) goto next_record;
            if (hold != 0x7FFF) w_u32(record + 20, hold - 1);
            first = r_u8(record + 8);
            second = r_u8(record + 28);
            red = first + second;
            if (red > 255) red = 255;
            first = r_u8(record + 9);
            second = r_u8(record + 29);
            w_u8(record + 8, red);
            green = first + second;
            if (green > 255) green = 255;
            first = r_u8(record + 10);
            second = r_u8(record + 30);
            blue = first + second;
            w_u8(record + 9, green);
            if (blue > 255) blue = 255;
        }
        else
        {
            first = r_u8(record + 8);
            second = r_u8(record + 28);
            red = (sint32)first - (sint32)second;
            if (red <= 0) red = 0;
            first = r_u8(record + 9);
            second = r_u8(record + 29);
            w_u8(record + 8, red);
            green = (sint32)first - (sint32)second;
            if (green <= 0) green = 0;
            first = r_u8(record + 10);
            second = r_u8(record + 30);
            blue = (sint32)first - (sint32)second;
            w_u8(record + 9, green);
            if (blue <= 0) blue = 0;
        }
        w_u8(record + 10, blue);
next_record:
        record += 32;
        index++;
    }
}

void level_sub_8006C08C(uint32 head)
{
    uint32 object = head, next, other, following, flags, callback;
    uint32 first_out, second_out, distance_out;
    uint32 selected, selected_index, total, record, index, candidate, tag, distance_squared;
    uint32 first_result, second_result, callback_result, closest_tag, closest_object;
    sint32 closest, distance, chosen_distance;
    SVECTOR direction;
    const sint16 *normalization_profile;
    uint32 x, y, z, square_x, square_y, square_z, first_index, second_index;
    FUNCTION_MARKER(0x8006C08C, "LEVEL.BIN");
    if (!head) return;
    /* native borrows: TODO bind direction6 and output4 without guest CPU locals */
    /* request the actual hit distance even when callbacks later change collision mode */
    direction.pad = 0;
    while (object) {
        flags = r_u32(object + 12); next = r_u32(object + 4);
        if (flags & 0x80000) goto next_object;
        flags = r_u32(object + 0x10);
        if (flags & 2) goto next_object;
        if (!(flags & 4)) {
            other = next;
            while (other) {
                flags = r_u32(other + 12); following = r_u32(other + 4);
                if (!(flags & 0x80000) && !(r_u32(other + 0x10) & 6) && (r_u32(object + 0x14) & flags) &&
                    sub_8004CB18(object, other)) {
                    callback = r_u32(object + 0x37C); if (callback) level_object_touch_native(callback, object, other);
                    callback = r_u32(other + 0x37C); if (callback) level_object_touch_native(callback, other, object);
                    if (level2p_shape_pair_native(object, &first_out, other, &second_out)) {
                        callback = r_u32(object + 0x374);
                        if (callback) {
                            first_index = first_out; second_index = second_out;
                            level_object_contact_native(callback, object, first_index, other, second_index);
                        }
                        callback = r_u32(other + 0x374);
                        if (callback) {
                            second_index = second_out; first_index = first_out;
                            level_object_contact_native(callback, other, second_index, object, first_index);
                        }
                        if (r_u32(object + 12) & 0x80000) break;
                    }
                }
                other = following;
            }
            goto next_object;
        }
        closest = 999999999; tag = 0xFFFFFFFF; selected = 0; total = 0; selected_index = 0;
        x = r_u32(object + 0x20C); y = r_u32(object + 0x258); direction.vx = (sint16)((x - y) >> 16);
        x = r_u32(object + 0x210); y = r_u32(object + 0x25C); direction.vy = (sint16)((x - y) >> 16);
        x = r_u32(object + 0x214); y = r_u32(object + 0x260); direction.vz = (sint16)((x - y) >> 16);
        x = (uint16)direction.vx; y = (uint16)direction.vy; z = (uint16)direction.vz;
        xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
        xport_gte_execute(0xA00428);
        square_x = xport_gte_read_data(25); square_y = xport_gte_read_data(26); square_z = xport_gte_read_data(27);
        distance_squared = square_x + square_y + square_z;
        normalization_profile = psx_addr(0x8002DCBC, 512);
        if (!normalization_profile) abort();
        xport_gte_bind_normalization_profile(normalization_profile, -64, 256, 0);
        VectorNormalSS(&direction, &direction);
        if (!direction.vx && !direction.vy && !direction.vz) {
            direction.vx = r_s16(object + 0x344); direction.vy = r_s16(object + 0x34A); direction.vz = r_s16(object + 0x350);
        }
        other = head;
        while (other) {
            flags = r_u32(other + 12); following = r_u32(other + 4);
            if ((flags & 0x80000) || (r_u32(other + 0x10) & 6) || !(r_u32(object + 0x14) & flags) || other == object ||
                !sphere_line_native_direction(object, other, &direction, &distance_out)) goto next_candidate;
            if (!(r_u32(object + 0x10) & 0x80000)) {
                callback = r_u32(object + 0x37C); if (callback) level_object_touch_native(callback, object, other);
                if (level_shape_line_native(object, &direction, distance_squared, other, &second_out)) {
                    callback = r_u32(object + 0x374);
                    if (callback) level_object_contact_native(callback, object, 0xFFFFFFFF, other, second_out);
                    callback = r_u32(other + 0x374);
                    if (callback) level_object_contact_native(callback, other, second_out, object, 0xFFFFFFFF);
                    if (r_u32(object + 12) & 0x80000) break;
                }
            } else if (total < 159) {
                if (r_u16(other + 0x36)) {
                    if (!level_shape_line_native(object, &direction, distance_squared, other, &second_out)) goto next_candidate;
                    distance = (sint32)distance_out;
                    if (distance < closest) { closest = distance; tag = second_out; selected = other; selected_index = total; }
                    record = r_u32(0x8009D620) + total * 12; ++total;
                    distance = (sint16)distance_out; candidate = (uint16)second_out;
                    w_u32(record, other); w_u16(record + 4, distance); w_u32(record + 8, 0); w_u16(record + 6, candidate);
                } else {
                    distance = (sint32)distance_out;
                    if (distance < closest) { closest = distance; tag = 0xFFFFFFFF; selected = other; selected_index = total; }
                    record = r_u32(0x8009D620) + total * 12; ++total; distance = (sint16)distance_out;
                    w_u16(record + 4, distance); w_u32(record, other); w_u32(record + 8, 0); w_u16(record + 6, 0xFFFF);
                }
            }
next_candidate:
            other = following;
        }
        if (selected && (r_u32(object + 0x10) & 0x80000)) {
            first_result = 0; second_result = 0; closest_tag = 0;
            for (;;) {
                w_u32(r_u32(0x8009D620) + selected_index * 12 + 8, 1);
                callback = r_u32(object + 0x37C); callback_result = callback ? level_object_touch_native(callback, object, selected) : 0;
                if (!r_u16(selected + 0x36) || tag == 0xFFFFFFFF) { first_result = 0; second_result = 0; }
                else {
                    callback = r_u32(object + 0x374);
                    if (callback) first_result = level_object_contact_native(callback, object, 0xFFFFFFFF, selected, tag);
                    callback = r_u32(selected + 0x374);
                    if (callback) second_result = level_object_contact_native(callback, selected, tag, object, 0xFFFFFFFF);
                }
                if (callback_result || first_result || second_result) break;
                chosen_distance = 999999999; closest_object = 0;
                record = r_u32(0x8009D620);
                for (index = 0; index < total; ++index, record += 12) {
                    if (r_u32(record + 8)) continue;
                    distance = r_s16(record + 4);
                    if (distance < (sint16)closest || distance >= chosen_distance) continue;
                    candidate = r_u32(record); if (candidate == selected) continue;
                    closest_object = candidate; closest_tag = r_u16(record + 6); chosen_distance = distance; selected_index = index;
                }
                selected = closest_object; if (!selected) break;
                closest = chosen_distance; tag = (sint16)closest_tag;
            }
        }
        if (!(r_u32(object + 12) & 0x80000) && (r_u32(object + 0x10) & 8))
            level_object_events_native(r_u32(object + 0x378), object, 0);
next_object:
        object = next;
    }
}

void level_sub_8007D5C8(uint32 object, uint32 yaw, uint32 pitch, uint32 enabled)
{
    uint32 state, model, resource, first = 0u, second = 0u, mode = 0u, spawned = 0u;
    uint32 kind, row, data, volume = 0x17FFFu, value, ammunition, count, amount, magnitude, shift;
    sint32 sample, bank, rate;
    FUNCTION_MARKER(0x8007D5C8u, "LEVEL.BIN");
    state = r_u32(object + 0x388u);
    if (!(enabled & 0xFFu)) return;
    model = r_u32(object + 0x100u);
    if (r_u32(model + 0x84u)) {
        resource = r_u32(model + 8u); first = resource + 0xD8u; second = resource + 0xE0u;
        yaw = (uint32)(sint32)(sint16)r_u16(resource + 0xD4u); pitch = (uint32)(sint32)(sint16)r_u16(resource + 0xD6u);
    }
    ammunition = state + (uint32)(sint32)(sint8)r_u8(state + 0x54u) * 2u + 0x66u;
    if ((sint16)r_u16(ammunition) <= 0) return;
    value = r_u32(state + 0x1C8u);
    if (value == 0u || value == 1u || value == 7u || value == 8u) mode = 1u;
    w_u32(0x80039CA8u, r_u32(0x80039CA8u) + 1u);
    kind = r_u8(state + 0x55u); row = 0x80093640u + kind * 68u; data = r_u32(row + 0x2Cu);
    switch (kind) {
    case 0u: case 5u: case 8u: case 9u: case 12u:
        spawned = level_sub_80045A78(object, yaw, pitch, 0u, 0u, first, second,
            kind == 12u ? 0x28000u : data, 0u, mode, 0x13F6u, 0x2000u, 0x20u, 0x08000450u);
        sub_8004D8DC(r_u8(state + 0x152u), 0u, 100u, 3u, 0u);
        break;
    case 1u: case 6u: case 11u:
        spawned = level_sub_80045A78(object, yaw, pitch, 0u, 0u, first, second,
            data, 11u, mode, 0x13F7u, 0x2000u, 0x20u, 0x08000450u);
        value = r_u32(state + 0x50u) + 0x10000u; w_u32(state + 0x50u, value);
        if ((sint32)value > 0x10000) w_u32(state + 0x50u, 0x10000u);
        sub_8004D8DC(r_u8(state + 0x152u), 0u, 100u, 3u, 0u);
        break;
    case 2u:
        spawned = sub_80045CA0(object, yaw, pitch, 0u, first, second, mode,
            0x13F1u, 0x2000u, 0u, 0x08000450u);
        sub_8004D8DC(r_u8(state + 0x152u), 0u, 100u, 7u, 0u);
        break;
    case 4u:
        spawned = sub_80045F14(object, yaw, pitch, 0u, 0u, first, second, mode,
            0x13F7u, 0x2000u, 0u, 0x08000450u);
        volume = 0x20000u;
        if (spawned) w_u16(spawned + 0x3CAu, r_u8(state + 0x55u));
        for (count = 1u; count < 6u; ++count) {
            spawned = sub_80045F14(object, yaw, pitch, 0u, 0u, first, second, mode,
                0x13F7u, 0x2000u, 0u, 0x08000450u);
            if (count < 5u && spawned) w_u16(spawned + 0x3CAu, r_u8(state + 0x55u));
        }
        sub_8004D8DC(r_u8(state + 0x152u), 0u, 100u, 7u, 0u);
        break;
    default:
        break;
    }
    if (spawned) w_u16(spawned + 0x3CAu, r_u8(state + 0x55u));
    if (!(r_u32(state) & 0x200040u)) level_sub_8006DCA0(state + 0x1D4u);
    kind = r_u8(state + 0x55u); row = 0x80093640u + kind * 68u; sample = (sint16)r_u16(row + 0x14u);
    if (sample >= 0) {
        value = (r_u16(row + 0x2Au) >> 3) & 2u; bank = (sint16)r_u16(row + 0x16u);
        if (bank < 0) bank = (sint16)r_u16(r_u32(r_u32(object + 0x100u) + 8u) + 0xC8u);
        if (kind == 5u || kind == 11u) volume = 0x20000u;
        level_sub_80041CE8((uint32)bank, sample, object, volume,
            0u, 0x10000u, 0x1800u, 0u, 0u, 0u, value);
    }
    if (r_u8(state + 0x55u) != 7u) {
        row = 0x80093640u + r_u8(state + 0x55u) * 68u;
        if (!(r_u16(row + 0x2Au) & 0x10u)) {
            value = sub_8001552C();
            if (((sint32)(value * 100u) >> 15) > 50) level_sub_80088040(object, object + 0x20Cu, 0x14000u);
        }
    }
    ammunition = state + (uint32)(sint32)(sint8)r_u8(state + 0x54u) * 2u + 0x66u;
    value = (uint16)(r_u16(ammunition) - 1u); w_u16(ammunition, (uint16)value);
    if (!value) sub_8005C97C(object, 0x10u, 1u);
    if (!(r_u32(0x800386A4u) & 0x10u)) {
        amount = r_u32(state + 0x40u); magnitude = (sint32)amount < 0 ? 0u - amount : amount;
        w_u32(state + 0x44u, amount); w_u32(state + 0x48u, magnitude);
    } else {
        rate = (sint32)r_u32(0x80039D88u) >> 6;
        if (rate < 20) value = r_u32(state + 0x40u) << 2;
        else {
            shift = rate < 30 ? 0u : rate < 35 ? 1u : 2u;
            amount = r_u32(state + 0x40u); magnitude = (sint32)amount < 0 ? 0u - amount : amount;
            value = (uint32)((sint32)amount >> shift);
            if ((sint32)magnitude <= (sint32)(1u << shift)) value = (sint32)amount > 0 ? 1u : 0xFFFFFFFFu;
        }
        w_u32(state + 0x44u, value); value = r_u32(state + 0x44u);
        w_u32(state + 0x48u, (sint32)value < 0 ? 0u - value : value);
    }
    sub_800467EC(object);
}

void level_sub_8007B350(uint32 object)
{
    uint32 state, kind, value, row, flags, first, second, parameter;
    FUNCTION_MARKER(0x8007B350u, "LEVEL.BIN");
    flags = r_u32(object + 0x38u);
    state = r_u32(object + 0x388u);
    if (!(flags & 0x4000u)) {
        kind = r_u8(state + 0x55u);
        if (kind == 3u || kind == 10u) {
            value = level_sub_8005CBA8(1u, object);
            row = 0x80093640u + r_u8(state + 0x55u) * 68u;
            first = r_s16(row + 12u); second = r_s16(row + 14u); parameter = r_u32(state + 0x11Cu);
            level_sub_8007CF4C(object, first, second, value & 0xFFu, parameter);
        } else if (kind == 7u) {
            if (level_sub_8005CBA8(1u, object)) {
                value = r_u32(state + 0x40u); w_u32(state + 0x44u, value);
                w_u32(state + 0x48u, (sint32)value < 0 ? 0u - value : value);
            }
        } else {
            row = 0x80093640u + r_u8(0x8009E878u + r_s8(state + 0x54u)) * 68u;
            if (!(r_u16(row + 0x2Au) & 1u)) {
                value = level_sub_8005CBA8(1u, object);
                row = 0x80093640u + r_u8(state + 0x55u) * 68u;
                first = r_s16(row + 12u); second = r_s16(row + 14u);
                level_sub_8007D5C8(object, first, second, value & 0xFFu);
            }
        }
    }
    sub_8005C97C(object, 1u, 0u);
}

void level_sub_80084400(uint32 object)
{
    sint16 coordinates[3], first_coordinate;
    uint32 identity, player, table, cursor, end, bit, mask = 0u, descriptor, data, value, call;
    FUNCTION_MARKER(0x80084400u, "LEVEL.BIN");
    first_coordinate = r_s16(object + 0x20E);
    identity = r_u32(object + 0x390); player = r_u32(object + 12) & 1;
    coordinates[0] = first_coordinate;
    coordinates[1] = r_s16(object + 0x212); coordinates[2] = r_s16(object + 0x216);
    table = r_u32(r_u32(r_u32(0x8009D648u) + 0x388u) + 0x14u);
    if (identity != 0xFFFFu) {
        data = r_u32(r_u32(0x8009EC5Cu) + identity * 4u); cursor = data + 2u;
        value = 0xFFu - r_u8(data); end = cursor + value * 2u; bit = 1u << (value & 31u);
        while (cursor != end) {
            descriptor = table + (uint32)(sint32)(sint16)r_u16(cursor) * 8u; data = r_u32(descriptor + 4u);
            call = 0u;
            if (player) {
                if (!r_u32(data + 12u) || r_u32(data + 0x38u) || r_u32(data + 0x3Cu) || r_u32(data + 0x4Cu)) call = 1u;
            } else if (r_u32(data + 12u)) {
                if (r_u32(data + 0x40u) || r_u32(data + 0x44u)) call = 1u;
            }
            if (call) {
                if (level_region_contains_refs_native(xport_host_ref(coordinates), 0, descriptor)) mask |= bit;
            }
            cursor += 2u; mask >>= 1;
        }
    }
    w_u32(object + 0x394u, mask); level_sub_800840E0(object);
    identity = r_u32(object + 0x390u); mask = r_u32(object + 0x394u);
    w_u32(object + 0x398u, identity); w_u32(object + 0x39Cu, mask);
}

void level_sub_800845A8(uint32 object)
{
    FUNCTION_MARKER(0x800845A8u, "LEVEL.BIN");
    if (r_u32(object + 12u) & 0x51u) level_sub_80084400(object);
}

uint32 level_sub_80078A38(uint32 x, uint32 z, uint32 index)
{
    uint32 bounds = r_u32(0x800B7838u + index * 4u);
    sint32 left, right, near_z, far_z;
    FUNCTION_MARKER(0x80078A38u, "LEVEL.BIN");
    left = r_s16(bounds); right = r_s16(bounds + 4u);
    if ((sint32)x < left || right < (sint32)x) return 0u;
    near_z = r_s16(bounds + 2u); far_z = r_s16(bounds + 6u);
    return (sint32)z >= near_z && (sint32)z <= far_z ? bounds : 0u;
}

uint32 level_sub_80078AA4(uint32 x, uint32 z, uint32 radius, uint32 index)
{
    uint32 result, bounds, dx, dz;
    sint32 left, right, near_z, far_z, nearest_x, nearest_z;
    FUNCTION_MARKER(0x80078AA4u, "LEVEL.BIN");
    result = level_sub_80078A38(x, z, index);
    if (result) return result;
    bounds = r_u32(0x800B7838u + index * 4u);
    left = r_s16(bounds); right = r_s16(bounds + 4u);
    near_z = r_s16(bounds + 2u); far_z = r_s16(bounds + 6u);
    nearest_x = left;
    if (left < (sint32)x && ((sint32)x >= right ||
        (sint32)(right - x) < (sint32)(x - left))) nearest_x = right;
    nearest_z = near_z;
    if (near_z < (sint32)z && ((sint32)z >= far_z ||
        (sint32)(far_z - z) < (sint32)(z - near_z))) nearest_z = far_z;
    dx = x - nearest_x; dz = z - nearest_z;
    return (sint32)(dz * dz + dx * dx) < (sint32)(radius * radius) ? bounds : 0u;
}

void level_sub_800770A8(void)
{
    uint32 index = 0u, count = r_u32(0x80098984u), excluded, record = 0x80090DE8u, destination;
    FUNCTION_MARKER(0x800770A8u, "LEVEL.BIN");
    w_u32(0x800B7828u, 0u);
    if ((sint32)count <= 0) return;
    excluded = r_u32(0x800AA184u);
    do {
        if (index != excluded) {
            destination = r_u32(0x800B7828u); w_u32(0x800B7838u + destination * 4u, record);
            w_u32(0x800B7828u, destination + 1u);
        }
        ++index; record += 40u;
    } while ((sint32)index < (sint32)count);
}

sint32 level_sub_80078E2C(uint32 point, uint32 radius, uint32 height, uint32 movement, uint32 auxiliary, uint32 planes, uint32 distances, uint32 capacity, uint32 filter, uint32 mode)
{
    FUNCTION_MARKER(0x80078E2C, "LEVEL.BIN");
    return (sint32)collision_candidates_refs_native(0, xport_guest_ref(point), radius, height, xport_guest_ref(movement), xport_guest_ref(auxiliary),
        xport_guest_ref(planes), xport_guest_ref(distances), capacity, filter, mode);
}

sint32 level_sub_80078D1C(uint32 start, uint32 count, uint32 previous, uint32 position, uint32 radius, uint32 height, uint32 planes, uint32 distances)
{
    FUNCTION_MARKER(0x80078D1C, "LEVEL.BIN");
    return collision_select_refs_native(0, start, count, previous, position, radius, height, xport_guest_ref(planes), xport_guest_ref(distances));
}

void level_sub_80078C4C(uint32 plane, uint32 position, uint32 previous, uint32 height, uint32 radius)
{
    uint32 distance, move_x, move_z, x, z, prior;
    sint32 normal;
    FUNCTION_MARKER(0x80078C4C, "LEVEL.BIN");
    distance = level_sub_80078BCC(plane, position, height, radius);
    distance = (sint32)distance >> 8;
    normal = r_s16(plane); move_x = (normal >> 7) * distance;
    normal = r_s16(plane + 4); move_z = (normal >> 7) * distance;
    x = r_u32(position); prior = r_u32(previous); x -= prior; x -= move_x;
    z = r_u32(position + 8); prior = r_u32(previous + 8); z -= prior; z -= move_z;
    prior = r_u32(previous); w_u32(position, x + prior);
    prior = r_u32(previous + 8); w_u32(position + 8, z + prior);
}



sint32 sub_80078F60(uint32 object, uint32 movement, uint32 previous, uint32 mode_out)
{
    FUNCTION_MARKER(0x80078F60u, "LEVEL.BIN");
    return movement_contact_refs_native(0, object, xport_guest_ref(movement), previous, xport_guest_ref(mode_out));
}

static uint32 motion_product(uint32 left, uint32 right)
{
    return (uint32)((sint32)(left * right) >> 12);
}

uint32 sub_800165D8(uint32 matrix, uint32 scale)
{
    uint32 factors[3], word, low, high, index;
    FUNCTION_MARKER(0x800165D8u, "SLUS_009.74");
    for (index = 0u; index < 3u; ++index) factors[index] = r_u32(scale + index * 4u);
    for (index = 0u; index < 4u; ++index) {
        word = r_u32(matrix + index * 4u);
        low = motion_product((uint32)(sint32)(sint16)word, factors[(index * 2u) % 3u]);
        high = motion_product((uint32)((sint32)word >> 16), factors[(index * 2u + 1u) % 3u]);
        w_u32(matrix + index * 4u, (low & 0xFFFFu) | (high << 16));
    }
    /* Original final word store also writes the matrix padding halfword */
    w_u32(matrix + 16u, motion_product((uint32)(sint32)(sint16)r_u32(matrix + 16u), factors[2]));
    return matrix;
}

uint32 sub_8001AF98(uint32 rotation, uint32 matrix)
{
    uint32 angle, packed, sx, cx, sy, cy, sz, cz, mixed, other, value;
    FUNCTION_MARKER(0x8001AF98u, "SLUS_009.74");
    /* TODO Unverified C uses the original packed trigonometry table */
    angle = (uint32)(sint32)(sint16)r_u16(rotation);
    packed = r_u32(0x8003040Cu + (((sint32)angle < 0 ? 0u - angle : angle) & 0xFFFu) * 4u);
    sx = (uint32)(sint32)(sint16)packed; if ((sint32)angle < 0) sx = 0u - sx; cx = (uint32)((sint32)packed >> 16);
    angle = (uint32)(sint32)(sint16)r_u16(rotation + 2u);
    packed = r_u32(0x8003040Cu + (((sint32)angle < 0 ? 0u - angle : angle) & 0xFFFu) * 4u);
    sy = (uint32)(sint32)(sint16)packed; if ((sint32)angle < 0) sy = 0u - sy; cy = (uint32)((sint32)packed >> 16);
    angle = (uint32)(sint32)(sint16)r_u16(rotation + 4u);
    w_u16(matrix + 10u, (uint16)(0u - sx)); w_u16(matrix + 4u, (uint16)motion_product(sy, cx));
    w_u16(matrix + 16u, (uint16)motion_product(cy, cx));
    packed = r_u32(0x8003040Cu + (((sint32)angle < 0 ? 0u - angle : angle) & 0xFFFu) * 4u);
    sz = (uint32)(sint32)(sint16)packed; if ((sint32)angle < 0) sz = 0u - sz; cz = (uint32)((sint32)packed >> 16);
    w_u16(matrix + 6u, (uint16)motion_product(sz, cx)); w_u16(matrix + 8u, (uint16)motion_product(cz, cx));
    mixed = motion_product(sy, sx);
    value = motion_product(mixed, sz) + motion_product(cy, cz); w_u16(matrix, (uint16)value);
    value = 0u - motion_product(cy, sz) + motion_product(mixed, cz); w_u16(matrix + 2u, (uint16)value);
    other = motion_product(cy, sx);
    value = motion_product(other, cz) + motion_product(sy, sz); w_u16(matrix + 14u, (uint16)value);
    value = 0u - motion_product(sy, cz) + motion_product(other, sz); w_u16(matrix + 12u, (uint16)value);
    return matrix;
}

void level_sub_8006C808(uint32 object)
{
    uint32 values[6], axis;
    FUNCTION_MARKER(0x8006C808u, "LEVEL.BIN");
    for (axis = 0u; axis < 3u; ++axis) values[axis] = r_u32(object + 0x20Cu + axis * 4u);
    for (axis = 0u; axis < 3u; ++axis) values[axis + 3u] = r_u32(object + 0x228u + axis * 4u);
    for (axis = 0u; axis < 6u; ++axis) w_u32(object + 0x258u + axis * 4u, values[axis]);
}

void object_angle_matrix_native(uint32 object, XportMemoryRef output)
{
    SVECTOR angles = {0};
    VECTOR translation = {0};
    MATRIX *matrix;
    PsxGteContext context;

    angles.vx = r_s16(object + 0x22A);
    angles.vy = r_s16(object + 0x22E);
    angles.vz = r_s16(object + 0x232);
    if (output.kind == XPORT_MEMORY_REF_GUEST)
        matrix = (MATRIX *)psx_addr(output.guest_address, sizeof(MATRIX));
    else if (output.kind == XPORT_MEMORY_REF_HOST)
        matrix = (MATRIX *)output.host_pointer;
    else
        abort();
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, matrix);
    psx_gte_restore_context(&context);
    TransMatrix(matrix, &translation);
}

void level_angle_matrix_output_native(uint32 object, MATRIX *output)
{
    object_angle_matrix_native(object, xport_host_ref(output));
}

void level_sub_8006A870(uint32 object, uint32 matrix)
{
    FUNCTION_MARKER(0x8006A870, "LEVEL.BIN");
    object_angle_matrix_native(object, xport_guest_ref(matrix));
}

void scaled_matrix_refs_native(XportMemoryRef position, XportMemoryRef rotation, XportMemoryRef scale, XportMemoryRef output)
{
    SVECTOR angles = {0};
    VECTOR vector = {0};
    MATRIX *matrix;
    PsxGteContext context;
    sint16 component;
    sint32 scale_component;
    if (rotation.kind != XPORT_MEMORY_REF_GUEST && rotation.kind != XPORT_MEMORY_REF_HOST)
        abort();
    if (rotation.kind == XPORT_MEMORY_REF_HOST && !xport_memory_readable(rotation.host_pointer, 12))
        abort();
    if (rotation.kind == XPORT_MEMORY_REF_GUEST) {
        angles.vx = r_s16(rotation.guest_address + 2);
        angles.vy = r_s16(rotation.guest_address + 6);
        angles.vz = r_s16(rotation.guest_address + 10);
    } else {
        memcpy(&component, (const uint8 *)rotation.host_pointer + 2, sizeof(component));
        angles.vx = component;
        memcpy(&component, (const uint8 *)rotation.host_pointer + 6, sizeof(component));
        angles.vy = component;
        memcpy(&component, (const uint8 *)rotation.host_pointer + 10, sizeof(component));
        angles.vz = component;
    }
    matrix = output.kind == XPORT_MEMORY_REF_GUEST ? (MATRIX *)psx_addr(output.guest_address, sizeof(MATRIX)) : (MATRIX *)output.host_pointer;
    /* retain the scalar SDK's lack of GTE effects */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, matrix);
    psx_gte_restore_context(&context);
    if (position.kind == XPORT_MEMORY_REF_GUEST) {
        vector.vx = r_s16(position.guest_address + 2);
        vector.vy = r_s16(position.guest_address + 6);
        vector.vz = r_s16(position.guest_address + 10);
    } else {
        memcpy(&component, (const uint8 *)position.host_pointer + 2, sizeof(component));
        vector.vx = component;
        memcpy(&component, (const uint8 *)position.host_pointer + 6, sizeof(component));
        vector.vy = component;
        memcpy(&component, (const uint8 *)position.host_pointer + 10, sizeof(component));
        vector.vz = component;
    }
    TransMatrix(matrix, &vector);
    if (scale.kind == XPORT_MEMORY_REF_GUEST) {
        vector.vx = r_s32(scale.guest_address) >> 4;
        vector.vy = r_s32(scale.guest_address + 4) >> 4;
        vector.vz = r_s32(scale.guest_address + 8) >> 4;
    } else if (scale.kind == XPORT_MEMORY_REF_HOST) {
        if (!xport_memory_readable(scale.host_pointer, 12))
            abort();
        memcpy(&scale_component, scale.host_pointer, sizeof(scale_component));
        vector.vx = scale_component >> 4;
        memcpy(&scale_component, (const uint8 *)scale.host_pointer + 4, sizeof(scale_component));
        vector.vy = scale_component >> 4;
        memcpy(&scale_component, (const uint8 *)scale.host_pointer + 8, sizeof(scale_component));
        vector.vz = scale_component >> 4;
    } else {
        abort();
    }
    /* retain the reviewed packed-column SDK boundary */
    attachment_scale_native(matrix, &vector);
}

void level_matrix_native(XportMemoryRef position, uint32 rotation, uint32 scale, XportMemoryRef output)
{
    scaled_matrix_refs_native(position, xport_guest_ref(rotation), xport_guest_ref(scale), output);
}

void level_scaled_matrix_inputs_native(uint32 position, const uint32 *rotation, uint32 scale, MATRIX *output)
{
    scaled_matrix_refs_native(xport_guest_ref(position), xport_host_ref((void *)rotation), xport_guest_ref(scale), xport_host_ref(output));
}

void level_matrix_vectors_native(uint32 position, const VECTOR *rotation, const VECTOR *scale, MATRIX *output)
{
    scaled_matrix_refs_native(xport_guest_ref(position), xport_host_ref((void *)rotation), xport_host_ref((void *)scale), xport_host_ref(output));
}

void sub_8008D918(uint32 position, uint32 rotation, uint32 scale, uint32 output)
{
    FUNCTION_MARKER(0x8008D918, "LEVEL.BIN");
    level_matrix_native(xport_guest_ref(position), rotation, scale, xport_guest_ref(output));
}

static void motion_restore_position(uint32 object, uint32 previous)
{
    uint32 x = r_u32(previous), y = r_u32(previous + 4), z = r_u32(previous + 8);
    w_u32(object + 0x20Cu, x); w_u32(object + 0x210u, y); w_u32(object + 0x214u, z);
}

uint32 physics_owner_native(uint32 object, uint32 peer_overlay)
{
    uint32 mode_out, old_ground, result = 0;
    uint32 collision_words[2], hit_words[2], fraction;
    uint32 point_produced = 0;
    uint32 origin_words[3];
    MATRIX native_matrix;
    uint32 rotation_words[3], matrix_words[8];
    uint32 movement_words[2];
    uint32 material, pose, x, y, z, value, flags, hit_result = 0, offset, mask;
    sint32 frame, clip, pose_component;
    sint32 vertical, floor_height, current_height, difference, threshold;
    uint32 grounded_before_height;
    uint32 player_collision = 0u, actor_collision = 0u, line_collision = 0u;
    uint32 previous = object + (peer_overlay ? 0x3C0u : 0x3BCu);
    uint32 floor_global = peer_overlay ? 0x800B5CF8u : 0x800B7460u;
    if (peer_overlay) level2p_sub_800678F0(object);
    else level_sub_8006C808(object);
    origin_words[0] = r_u32(object + 0x20C);
    origin_words[1] = r_u32(object + 0x210);
    origin_words[2] = r_u32(object + 0x214);
    x = r_u32(object + 0x228); y = r_u32(object + 0x234); z = r_u32(object + 0x238); value = r_u32(object + 0x23C);
    old_ground = r_u32(object + 0x284);
    x += y; y = r_u32(object + 0x230); w_u32(object + 0x228, x);
    x = r_u32(object + 0x22C); w_u32(object + 0x230, y + value);
    material = r_u32(object + 0x100); w_u32(object + 0x22C, x + z);
    if (material && (frame = r_s16(material + 0x5E)) >= 0 && (clip = r_s16(material + 0x5C)) >= 0) {
        if (r_u32(material + 0x74)) pose = r_u32(r_u32(r_u32(material + 0x78) + clip * 4) + 4) + frame * 20 + 8;
        else pose = r_u32(r_u32(r_u32(material + 8) + 0x98) + clip * 16 + 8) + frame * 24 + 16;
        offset = r_u32(object + 8) == 1 ? 0x240 : 0x228;
        mask = offset == 0x240 ? 0x0FFFFFFF : 0x0FFF0000;
        pose_component = r_s16(pose); x = r_u32(object + offset);
        w_u32(object + offset, x + ((uint32)pose_component << 16));
        pose_component = r_s16(pose + 2); value = r_u32(object + offset + 4);
        value += (uint32)pose_component << 16;
        x = r_u32(object + offset); w_u32(object + offset + 4, value);
        pose_component = r_s16(pose + 4); w_u32(object + offset, x & mask);
        x = r_u32(object + offset + 8); w_u32(object + offset + 8, x + ((uint32)pose_component << 16));
        x = r_u32(object + offset + 4); y = r_u32(object + offset + 8);
        w_u32(object + offset + 4, x & mask); w_u32(object + offset + 8, y & mask);
    }
    value = r_u32(object + 0x1FCu);
    if (value) {
        value += r_u32(object + 0x200u); x = r_u32(object + 0x204u);
        if ((sint32)value > (sint32)x) value = x;
        w_u32(object + 0x200u, value);
    }
    value = r_u32(object + 0x200);
    if (peer_overlay) {
        uint32 impulse, admitted = 0, player;
        impulse = r_u32(0x80099400u); w_u32(object + 0x220, value);
        if (impulse) {
            player = r_u32(0x8009943Cu);
            flags = r_u32(r_u32(player + 0x388u) + 0x72Cu);
            if ((flags & 0x4000u) && (object == player || (r_u32(object + 0x10u) & 0x1000u))) admitted = 1;
            player = r_u32(0x80099440u);
            flags = r_u32(r_u32(player + 0x388u) + 0x72Cu);
            if ((flags & 0x4000u) && (object == player || (r_u32(object + 0x10u) & 0x2000u))) admitted = 1;
            if (admitted) {
                impulse = r_u32(0x80099400u);
                switch (impulse) {
                case 2: value = r_u32(object + 0x1F0u); w_u32(object + 0x1F0u, value + 0xA0000u); break;
                case 3: value = r_u32(object + 0x1F0u); w_u32(object + 0x1F0u, value - 0xA0000u); break;
                case 4: value = r_u32(object + 0x1F8u); w_u32(object + 0x1F8u, value + 0xA0000u); break;
                case 5: value = r_u32(object + 0x1F8u); w_u32(object + 0x1F8u, value - 0xA0000u); break;
                default: break;
                }
            }
        }
        flags = r_u32(object + 0x284);
    } else {
        flags = r_u32(object + 0x284); w_u32(object + 0x220, value);
    }
    if (!flags) {
        flags = r_u32(object + 0xC);
        if (flags & 0x20) {
            if ((flags & 1) && (r_u32(r_u32(object + 0x388) + (peer_overlay ? 0x72Cu : 0u)) & (peer_overlay ? 0x100u : 0x10000000u))) {
                value = r_u32(object + 0x21C) + 0x2000; x = 0x4B000;
            } else { value = r_u32(object + 0x21C) + 0x20000; x = 0x4B0000; }
            w_u32(object + 0x21C, value);
            if ((sint32)value > (sint32)x) w_u32(object + 0x21C, x);
        }
    }
    value = r_u32(object + 0x224u);
    if (value == 0x10000u) { x = r_u32(object + 0x218u) >> 12; z = r_u32(object + 0x220u) >> 12; y = r_u32(object + 0x21Cu) >> 12; }
    else {
        x = ((uint32)r_s16(object + 0x21A) * value) >> 12;
        y = ((uint32)r_s16(object + 0x21E) * value) >> 12;
        z = ((uint32)r_s16(object + 0x222) * value) >> 12;
    }
    movement_words[0] = (x & 0xFFFF) | (y << 16);
    /* gte data1 consumes only VZ16 here; the later ground output defines all8 bytes */
    movement_words[1] = z & 0xFFFF;
    memset(&native_matrix, 0, sizeof(native_matrix));
    if (r_u32(object + 12) & 1) {
        rotation_words[0] = 0;
        value = r_u32(object + 0x388); rotation_words[1] = r_u32(value + (peer_overlay ? 0x800u : 0x184u));
        rotation_words[2] = r_u32(object + 0x230);
        level_scaled_matrix_inputs_native(object + 0x20C, rotation_words, object + 0x270, &native_matrix);
    } else if (peer_overlay) level2p_angle_matrix_output_native(object, &native_matrix);
    else level_angle_matrix_output_native(object, &native_matrix);
    memcpy(matrix_words, &native_matrix, sizeof(matrix_words));
    x = matrix_words[0]; y = matrix_words[1];
    xport_gte_write_control(0, x); xport_gte_write_control(1, y);
    x = matrix_words[2]; y = matrix_words[3]; z = matrix_words[4];
    xport_gte_write_control(2, x); xport_gte_write_control(3, y); xport_gte_write_control(4, z);
    x = matrix_words[5]; y = matrix_words[6];
    xport_gte_write_control(5, x); z = matrix_words[7];
    xport_gte_write_control(6, y); xport_gte_write_control(7, z);
    xport_gte_write_data(0, movement_words[0]); xport_gte_write_data(1, movement_words[1]); xport_gte_execute(0x486012);
    x = xport_gte_read_data(25u); y = xport_gte_read_data(26u); z = xport_gte_read_data(27u);
    value = r_u32(object + 0x1F0); flags = r_u32(object + 0x20C);
    w_u32(object + 0x20C, flags + (x << 12) + value);
    value = r_u32(object + 0x1F4); flags = r_u32(object + 0x210);
    w_u32(object + 0x210, flags + (y << 12) + value);
    value = r_u32(object + 0x1F8); flags = r_u32(object + 0x214);
    w_u32(object + 0x214, flags + (z << 12) + value);
    vertical = (sint32)y >> 4;
    value = r_u32(peer_overlay ? 0x80099430u : 0x8009D648u); flags = r_u32(object + 0x14); value = r_u32(value + 12);
    if (!(flags & value)) goto finish;
    x = r_s16(object + 0x20E); y = r_s16(previous + 2);
    collision_words[0] = (uint16)(x - y);
    x = r_s16(object + 0x212); y = r_s16(previous + 6);
    collision_words[0] |= (uint32)(uint16)(x - y) << 16;
    x = r_s16(object + 0x216); y = r_s16(previous + 10);
    /* legacy repair: define the private halfword later copied into the actor normal */
    collision_words[1] = (uint16)(x - y);
    flags = r_u32(object + 0xC); mode_out = 0;
    if (flags & 8) {
        if (flags & 1) player_collision = 1;
        else {
            value = r_u32(object + 0x10);
            if (!(value & 1)) {
                if (!(value & 0x44)) actor_collision = 1;
                else line_collision = 1;
            }
        }
    }
    if (player_collision || actor_collision) {
        if (peer_overlay) value = level2p_movement_buffers_native(object, collision_words, previous, &mode_out);
        else value = level_movement_buffers_native(object, collision_words, previous, &mode_out);
        hit_result = (sint32)value > 0;
    }
    else if (line_collision) {
        if (peer_overlay) value = level2p_ray_query_native(xport_guest_ref(object + 0x20C), xport_host_ref(origin_words),
            xport_host_ref(collision_words), xport_host_ref(hit_words), xport_host_ref(&fraction), xport_guest_ref(object + 0x318), 0);
        else value = level_ray_query_native(xport_guest_ref(object + 0x20C), xport_host_ref(origin_words),
            xport_host_ref(collision_words), xport_host_ref(hit_words), xport_host_ref(&fraction), xport_guest_ref(object + 0x318), 0);
        hit_result = (sint32)value >= 0;
        point_produced = hit_result;
    }
    value = mode_out;
    if (player_collision && value == 1) {
        motion_restore_position(object, previous); w_u32(object + 0x284, old_ground);
    } else if (value == 2) {
        flags = r_u32(object + 0x38); result |= 2; w_u32(object + 0x38, flags | 0x8000);
    }
    if (hit_result) {
        if ((sint16)(collision_words[0] >> 16) > 0x800 && vertical < 0 && r_s32(object + 0x21C) > 0) {
            value = r_u32(previous + 4); w_u32(object + 0x21C, 0); w_u32(object + 0x210, value);
        }
        if (!player_collision) result |= 2;
        w_u32(object + 0x218, 0); w_u32(object + 0x220, 0);
        x = collision_words[0]; y = collision_words[1];
        resource_swl_swr(object + 0x364, x); resource_swl_swr(object + 0x368, y);
        flags = r_u32(object + 0x38);
        if (player_collision) result |= 2;
        else value = r_u32(object + 0xC);
        w_u32(object + 0x38, flags | 0x8000);
        if (!player_collision) {
            if (!(value & 0x80)) {
                if (r_u32(object + 0x10) & 0x44) {
                    /* legacy repair: preserve position when this query did not produce a hit point */
                    if (point_produced) {
                        value = (sint16)hit_words[0]; w_u32(object + 0x20C, value << 16);
                        value = (sint16)(hit_words[0] >> 16); w_u32(object + 0x210, value << 16);
                        value = (sint16)hit_words[1]; w_u32(object + 0x214, value << 16);
                    }
                } else if ((sint32)mode_out < 0) {
                    motion_restore_position(object, previous); w_u32(object + 0x284, old_ground);
                }
            } else {
                x = (sint16)collision_words[0];
                w_u32(object + 0x20C, origin_words[0] + ((x * 32 + 0x8000) & 0xFFFF0000));
                z = (sint16)collision_words[1];
                w_u32(object + 0x214, origin_words[2] + ((z * 32 + 0x8000) & 0xFFFF0000));
            }
        }
    }
    if ((r_u32(object + 0x18u) & 1u) || (r_u32(object + 0x10u) & 0x10u) || (!r_u32(object + 0x284u) && !(r_u32(object + 12u) & 8u))) goto finish;
    if (peer_overlay) floor_height = (sint16)level2p_ground_owner_native(object, movement_words);
    else floor_height = (sint16)level_ground_owner_native(object, movement_words);
    w_u16(floor_global, floor_height);
    if (floor_height == -0x7FFF) {
        if ((r_u32(object + 12u) & 7u) && !(r_u32(object + 0x10u) & 0x10000u)) {
            motion_restore_position(object, previous); if (!old_ground) w_u32(object + 0x210u, r_u32(object + 0x208u));
            result |= 2; flags = r_u32(object + 0x38); w_u32(object + 0x284, 1); w_u32(object + 0x38, flags | 0x80008000);
        }
        goto finish;
    }
    current_height = r_s16(object + 0x212); grounded_before_height = r_u32(object + 0x284);
    w_u32(object + 0x208, (uint32)floor_height << 16); difference = current_height - floor_height;
    if (grounded_before_height) {
        if ((uint32)difference + 0x20u < 0x121u || difference >= 0) { w_u32(object + 0x210u, (uint32)floor_height << 16); goto finish; }
        if (!(r_u32(object + 0x10u) & 0x200000u) || difference > -0x3A) {
            flags = r_u32(object + 0x38); w_u32(object + 0x284, 0); w_u32(object + 0x38, flags | 1);
        } else {
            result |= 0x80u; w_u32(object + 0x220u, 0u); w_u32(object + 0x21Cu, 0u); w_u32(object + 0x218u, 0u); w_u32(object + 0x200u, 0u);
            motion_restore_position(object, previous); flags = r_u32(object + 0x38); w_u32(object + 0x284, old_ground); w_u32(object + 0x38, flags | 0x80000000);
        }
        goto finish;
    }
    if (!(r_u32(object + 12u) & 0x20u)) goto finish;
    if (difference < 0) { threshold = vertical < 0x30 ? vertical + 16 : 64; if (threshold < -difference) goto finish; }
    flags = r_u32(object + 12u);
    if (flags & 1u) { if (vertical < 0) goto finish; }
    else if (flags & 0x80u) {
        if ((uint32)(vertical < 0 ? -vertical : vertical) >= 8u) {
            if (!hit_result) { x = movement_words[0]; y = movement_words[1]; resource_swl_swr(object + 0x364, x); resource_swl_swr(object + 0x368, y); }
            floor_height = r_s16(floor_global); value = r_u32(object + 0x21Cu);
            result |= 1u; w_u32(object + 0x284u, 0u); if ((sint32)value < 0) value = 0u - value;
            w_u32(object + 0x210u, (uint32)floor_height << 16); w_u32(object + 0x21Cu, 0u - value); goto finish;
        }
    }
    result |= 1u; floor_height = r_s16(floor_global); w_u32(object + 0x284u, 1u);
    w_u32(object + 0x210u, (uint32)floor_height << 16); flags = r_u32(object + 0x38u);
    w_u32(object + 0x1F4u, 0u); w_u32(object + 0x21Cu, 0u); w_u32(object + 0x38u, flags & 0xFFFFFFFEu);
finish:
    w_u32(object + 0x1F4u, 0u); w_u32(object + 0x1F0u, 0u); w_u32(object + 0x1F8u, 0u);
    x = r_u32(object + 0x20Cu); y = r_u32(object + 0x210u); z = r_u32(object + 0x214u);
    w_u32(previous, x); w_u32(previous + 4, y); w_u32(previous + 8, z); return result;
}

uint32 sub_8006C83C(uint32 object)
{
    FUNCTION_MARKER(0x8006C83Cu, "LEVEL.BIN");
    return physics_owner_native(object, 0);
}
