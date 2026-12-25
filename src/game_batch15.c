#include "batch.h"
#include <string.h>


#include "game_level2p_signatures.h"
#include "xport_trace.h"
#include "psx.h"

static uint32 movement_dot_native(XportMemoryRef point, uint32 plane);

static uint32 contact_corner_native(uint32 first_axis, uint32 first_other, uint32 second_axis, uint32 second_other, uint32 point_axis, uint32 point_other, uint32 radius_axis, uint32 radius_other, uint32 nonnegative)
{
    uint32 axis, other, descending_other, descending_axis;
    descending_other = (sint32)first_other > (sint32)second_other;
    descending_axis = (sint32)first_axis > (sint32)second_axis;
    axis = descending_other == nonnegative ? point_axis + radius_axis : point_axis - radius_axis;
    other = descending_axis == nonnegative ? point_other - radius_other : point_other + radius_other;
    return (axis & 0xFFFF) | (other << 16);
}

static void contact_edge_native(uint32 first, uint32 second, uint32 corner)
{
    xport_gte_write_data(12, first); xport_gte_write_data(13, second); xport_gte_write_data(14, corner);
    xport_gte_execute(0x1400006);
}

uint32 vertical_contact_refs_native(XportMemoryRef point, uint32 radius, uint32 height, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane)
{
    uint32 half_height, middle, axis, nonnegative, point_axis;
    sint32 nx, nz, ax, az;
    uint32 first_axis, first_other, second_axis, second_other, third_axis, third_other, first, second, third, corner, result;
    sint16 coordinate;
    half_height = (sint32)height >> 1;
    if (point.kind == XPORT_MEMORY_REF_GUEST) middle = r_s16(point.guest_address + 2) + half_height;
    else { memcpy(&coordinate, (const uint8 *)point.host_pointer + 2, 2); middle = (uint32)coordinate + half_height; }
    nx = r_s16(plane); nz = r_s16(plane + 4);
    ax = nx < 0 ? -nx : nx; az = nz < 0 ? -nz : nz;
    axis = ax < az ? 0 : 4;
    nonnegative = !axis ? nz < 0 : nx > 0;
    /* keep full32 radius and half-height until the original short packing */
    first_axis = r_s16(first_vertex + axis); first_other = r_s16(first_vertex + 2);
    if (point.kind == XPORT_MEMORY_REF_GUEST) point_axis = r_s16(point.guest_address + axis);
    else { memcpy(&coordinate, (const uint8 *)point.host_pointer + axis, 2); point_axis = coordinate; }
    second_axis = r_s16(second_vertex + axis); second_other = r_s16(second_vertex + 2);
    first = (first_axis & 0xFFFF) | (first_other << 16); second = (second_axis & 0xFFFF) | (second_other << 16);
    corner = contact_corner_native(first_axis, first_other, second_axis, second_other, point_axis, middle, radius, half_height, nonnegative);
    contact_edge_native(first, second, corner);
    third_axis = r_s16(third_vertex + axis); third_other = r_s16(third_vertex + 2);
    third = (third_axis & 0xFFFF) | (third_other << 16);
    result = xport_gte_read_data(24);
    if (nonnegative ? (sint32)result < 0 : (sint32)result > 0) return 0;
    third_other = r_s16(third_vertex + 2); third_axis = r_s16(third_vertex + axis);
    corner = contact_corner_native(second_axis, second_other, third_axis, third_other, point_axis, middle, radius, half_height, nonnegative);
    contact_edge_native(second, third, corner);
    first_other = r_s16(first_vertex + 2); third_other = r_s16(third_vertex + 2);
    first_axis = r_s16(first_vertex + axis); third_axis = r_s16(third_vertex + axis);
    corner = contact_corner_native(third_axis, third_other, first_axis, first_other, point_axis, middle, radius, half_height, nonnegative);
    result = xport_gte_read_data(24);
    if (nonnegative ? (sint32)result < 0 : (sint32)result > 0) return 0;
    contact_edge_native(third, first, corner); result = xport_gte_read_data(24);
    return nonnegative ? (sint32)result >= 0 : (sint32)result <= 0;
}

uint32 sub_80071CCC(uint32 point, uint32 radius, uint32 height, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane)
{
    FUNCTION_MARKER(0x80071CCCu, "LEVEL2P.BIN");
    return vertical_contact_refs_native(xport_guest_ref(point), radius, height, first_vertex, second_vertex, third_vertex, plane);
}

uint32 cylinder_triangle_refs_native(XportMemoryRef point, uint32 radius, uint32 height, uint32 mode, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane)
{
    uint16 work_x, work_y;
    sint16 coordinate;
    uint32 selected[3];
    uint32 px, pz, x, y, first_x, first_y, second_x, second_y, third_x, third_y;
    uint32 minimum, maximum, bottom, top, nx, ny, nz, wall, magnitude, square, first, second, third, value, result;
    uint32 index, count = 0, mask = 0, vertex, nonnegative, corner;
    if (point.kind == XPORT_MEMORY_REF_GUEST) { px = r_s16(point.guest_address); pz = r_s16(point.guest_address + 4); }
    else {
        memcpy(&coordinate, point.host_pointer, 2); px = coordinate;
        memcpy(&coordinate, (const uint8 *)point.host_pointer + 4, 2); pz = coordinate;
    }
    first_x = r_s16(first_vertex);
    if ((sint32)(px + radius) < (sint32)first_x) return 0;
    third_x = r_s16(third_vertex); second_x = r_s16(second_vertex);
    maximum = (sint32)second_x < (sint32)third_x ? third_x : second_x;
    if ((sint32)maximum < (sint32)(px - radius)) return 0;
    second_y = r_s16(second_vertex + 4); first_y = r_s16(first_vertex + 4);
    third_y = r_s16(third_vertex + 4);
    minimum = (sint32)first_y < (sint32)second_y ? first_y : second_y;
    if ((sint32)third_y < (sint32)minimum) minimum = third_y;
    if ((sint32)(pz + radius) < (sint32)minimum) return 0;
    maximum = (sint32)first_y < (sint32)second_y ? second_y : first_y;
    if ((sint32)maximum < (sint32)third_y) maximum = third_y;
    if ((sint32)maximum < (sint32)(pz - radius)) return 0;
    first_y = r_s16(first_vertex + 2); second_y = r_s16(second_vertex + 2);
    if (point.kind == XPORT_MEMORY_REF_GUEST) bottom = r_s16(point.guest_address + 2);
    else { memcpy(&coordinate, (const uint8 *)point.host_pointer + 2, 2); bottom = coordinate; }
    minimum = (sint32)first_y < (sint32)second_y ? first_y : second_y;
    maximum = (sint32)first_y < (sint32)second_y ? second_y : first_y;
    third_y = r_s16(third_vertex + 2);
    if ((sint32)third_y < (sint32)minimum) minimum = third_y;
    if ((sint32)maximum < (sint32)third_y) maximum = third_y;
    if ((sint32)maximum < (sint32)bottom) return 0;
    top = bottom + height;
    if ((sint32)top < (sint32)minimum) return 0;
    magnitude = (sint32)radius < 0 ? 0u - radius : radius;
    work_x = magnitude; work_y = magnitude >> 16;
    x = work_x; y = work_y;
    /* legacy repair: define only the unproduced third SQR input */
    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, 0); xport_gte_execute(0xA00428);
    square = xport_gte_read_data(25);
    nz = r_s16(plane + 4); nx = r_s16(plane);
    if ((sint32)nz < 0) nz = 0 - nz;
    ny = r_s16(plane + 2);
    if ((sint32)nx < 0) nx = 0 - nx;
    if ((sint32)ny < 0) ny = 0 - ny;
    maximum = (sint32)nx < (sint32)nz ? nz : nx; wall = (sint32)ny < (sint32)maximum;
    first_y = r_s16(first_vertex + 2);
    if ((sint32)first_y < (sint32)top && (sint32)bottom < (sint32)first_y) mask |= 1;
    second_y = r_s16(second_vertex + 2);
    if ((sint32)second_y < (sint32)top && (sint32)bottom < (sint32)second_y) mask |= 2;
    third_y = r_s16(third_vertex + 2);
    if ((sint32)third_y < (sint32)top && (sint32)bottom < (sint32)third_y) mask |= 4;
    /* the seven original targets visit admitted vertices in first/second/third order */
    if (mask & 1) selected[count++] = first_vertex;
    if (mask & 2) selected[count++] = second_vertex;
    if (mask & 4) selected[count++] = third_vertex;
    if (count) {
        value = r_u16(selected[0]); work_x = value - px;
        value = r_u16(selected[0] + 4); work_y = value - pz;
        for (index = 0; index < count; ++index) {
            x = work_x; y = work_y;
            xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, 0); xport_gte_execute(0xA00428);
            if (index + 1 < count) {
                vertex = selected[index + 1]; value = r_u16(vertex); work_x = value - px;
                value = r_u16(vertex + 4); work_y = value - pz;
            }
            first = xport_gte_read_data(25); second = xport_gte_read_data(26); value = first + second;
            if (value < square) {
                if (wall || !mode) return 1;
                value = r_s16(plane + 2); return (sint32)value >= 0;
            }
        }
    }
    if (wall) return vertical_contact_refs_native(point, radius, height, first_vertex, second_vertex, third_vertex, plane);
    if (mode) { value = r_s16(plane + 2); if ((sint32)value < 0) return 0; }
    first_x = r_s16(first_vertex); first_y = r_s16(first_vertex + 4);
    second_x = r_s16(second_vertex); second_y = r_s16(second_vertex + 4);
    first = (first_x & 0xFFFF) | (first_y << 16); second = (second_x & 0xFFFF) | (second_y << 16);
    value = r_s16(plane + 2); nonnegative = (sint32)value >= 0;
    second_y = r_s16(second_vertex + 4); first_y = r_s16(first_vertex + 4);
    second_x = r_s16(second_vertex); first_x = r_s16(first_vertex);
    corner = contact_corner_native(first_x, first_y, second_x, second_y, px, pz, radius, radius, nonnegative);
    contact_edge_native(first, second, corner);
    third_x = r_s16(third_vertex); third_y = r_s16(third_vertex + 4);
    third = (third_x & 0xFFFF) | (third_y << 16); result = xport_gte_read_data(24);
    if (nonnegative ? (sint32)result < 0 : (sint32)result > 0) return 0;
    third_y = r_s16(third_vertex + 4); second_y = r_s16(second_vertex + 4);
    third_x = r_s16(third_vertex); second_x = r_s16(second_vertex);
    corner = contact_corner_native(second_x, second_y, third_x, third_y, px, pz, radius, radius, nonnegative);
    contact_edge_native(second, third, corner);
    first_y = r_s16(first_vertex + 4); third_y = r_s16(third_vertex + 4);
    first_x = r_s16(first_vertex); third_x = r_s16(third_vertex);
    corner = contact_corner_native(third_x, third_y, first_x, first_y, px, pz, radius, radius, nonnegative);
    result = xport_gte_read_data(24);
    if (nonnegative ? (sint32)result < 0 : (sint32)result > 0) return 0;
    contact_edge_native(third, first, corner); result = xport_gte_read_data(24);
    return nonnegative ? (sint32)result >= 0 : (sint32)result <= 0;
}

uint32 sub_80072270(uint32 point, uint32 radius, uint32 height, uint32 mode, uint32 first_vertex, uint32 second_vertex, uint32 third_vertex, uint32 plane)
{
    FUNCTION_MARKER(0x80072270u, "LEVEL2P.BIN");
    return cylinder_triangle_refs_native(xport_guest_ref(point), radius, height, mode, first_vertex, second_vertex, third_vertex, plane);
}

void level2p_sub_80071C58(void)
{
    uint32 count, excluded, index, output, record;
    FUNCTION_MARKER(0x80071C58, "LEVEL2P.BIN");
    count = compartments.slot_count; w_u32(0x800B60C0, 0);
    if ((sint32)count <= 0) return;
    excluded = compartments.reading; record = 0x8008D0B8;
    for (index = 0; (sint32)index < (sint32)count; ++index, record += 0x28) {
        if (index != excluded) {
            output = r_u32(0x800B60C0);
            w_u32(0x800B60D0 + output * 4, record); w_u32(0x800B60C0, output + 1);
        }
    }
}

uint32 level2p_sub_8007377C(uint32 plane, uint32 position, uint32 height, uint32 radius)
{
    uint32 value, component, total, normal;
    FUNCTION_MARKER(0x8007377C, "LEVEL2P.BIN");
    value = r_u32(position); normal = r_s16(plane);
    total = normal * ((sint32)value >> 15);
    value = r_u32(position + 8); normal = r_s16(plane + 4);
    total += normal * ((sint32)value >> 15);
    normal = r_s16(plane + 2);
    value = r_u32(position + 4); component = (sint32)value >> 15;
    if ((sint32)normal >= 0) component -= height << 1;
    normal = r_s16(plane + 2);
    component *= normal; value = r_s16(plane + 6);
    return total + component + (value << 16) - (radius << 16);
}

void level2p_sub_800737FC(uint32 plane, uint32 position, uint32 previous_position, uint32 height, uint32 radius)
{
    uint32 distance, normal, move_x, move_z, x, z, previous;
    FUNCTION_MARKER(0x800737FC, "LEVEL2P.BIN");
    distance = level2p_sub_8007377C(plane, position, height, radius); distance = (sint32)distance >> 8;
    normal = r_u16(plane); normal <<= 16; move_x = ((sint32)normal >> 23) * distance;
    normal = r_u16(plane + 4); normal <<= 16; move_z = ((sint32)normal >> 23) * distance;
    x = r_u32(position); previous = r_u32(previous_position); x -= previous; x -= move_x;
    z = r_u32(position + 8); previous = r_u32(previous_position + 8); z -= previous; z -= move_z;
    previous = r_u32(previous_position); w_u32(position, x + previous);
    previous = r_u32(previous_position + 8); w_u32(position + 8, z + previous);
}

sint32 collision_select_refs_native(uint32 peer_overlay, uint32 first, uint32 count, uint32 previous, uint32 position, uint32 radius, uint32 lower_height, XportMemoryRef planes, XportMemoryRef distances)
{
    uint32 selected = 0xFFFFFFFF, closest = 0x7FFFFFFF, plane, value, result;
    uint16 tag;
    if (peer_overlay > 1) draft_fail_fast("Unknown native collision selector image", peer_overlay);
    while ((sint32)first < (sint32)count) {
        if (planes.kind == XPORT_MEMORY_REF_GUEST) plane = r_u32(planes.guest_address + first * 4);
        else memcpy(&plane, (const uint8 *)planes.host_pointer + first * 4, sizeof(plane));
        if (plane) {
            if (distances.kind == XPORT_MEMORY_REF_GUEST) value = r_u16(distances.guest_address + first * 2);
            else { memcpy(&tag, (const uint8 *)distances.host_pointer + first * 2, sizeof(tag)); value = tag; }
            w_u16(plane + 6, value);
            result = peer_overlay ? level2p_sub_8007377C(plane, position, lower_height, radius) :
                level_sub_80078BCC(plane, position, lower_height, radius);
            if ((sint32)result < 0) {
                result = peer_overlay ? level2p_sub_8007377C(plane, previous, lower_height, 0) :
                    level_sub_80078BCC(plane, previous, lower_height, 0);
                if ((sint32)result < (sint32)closest) { closest = result; selected = first; }
            }
        }
        ++first;
    }
    return (sint32)selected;
}

sint32 collision_select_buffers_native(uint32 peer_overlay, uint32 first, uint32 count, uint32 previous, uint32 position, uint32 radius, uint32 lower_height, const uint32 planes[32], const uint16 distances[32])
{
    if (count > 32 || first > count) draft_fail_fast("Native collision selector array bounds", count);
    return collision_select_refs_native(peer_overlay, first, count, previous, position, radius, lower_height,
        xport_host_ref((void *)planes), xport_host_ref((void *)distances));
}

uint32 level2p_sub_800738CC(uint32 begin, uint32 count, uint32 previous_position, uint32 position, uint32 radius, uint32 height, uint32 planes, uint32 distances)
{
    FUNCTION_MARKER(0x800738CC, "LEVEL2P.BIN");
    return (uint32)collision_select_refs_native(1, begin, count, previous_position, position, radius, height,
        xport_guest_ref(planes), xport_guest_ref(distances));
}

uint32 collision_region_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, XportMemoryRef normal, XportMemoryRef auxiliary, XportMemoryRef planes, XportMemoryRef distances, uint32 capacity, uint32 parameter9, uint32 parameter10, uint32 output_base)
{
    struct { sint16 node, left, right, near_z, far_z; } pending[8];
    uint32 record, nodes, node, faces, count = 0u, depth = 0u, index, leaf_offset;
    sint32 x, z, left, right, near_z, far_z, split, child, added;
    sint16 component;
    if (peer_overlay > 1) draft_fail_fast("Unknown native collision region image", peer_overlay);
    if (point.kind == XPORT_MEMORY_REF_GUEST) x = r_s16(point.guest_address);
    else { memcpy(&component, point.host_pointer, sizeof(component)); x = component; }
    record = r_u32(peer_overlay ? 0x800B60E0 : 0x800B7848);
    if (point.kind == XPORT_MEMORY_REF_GUEST) z = r_s16(point.guest_address + 4);
    else { memcpy(&component, (const uint8 *)point.host_pointer + 4, sizeof(component)); z = component; }
    left = r_s16(record); right = r_s16(record + 4u);
    near_z = r_s16(record + 2u); far_z = r_s16(record + 6u);
    nodes = r_u32(record + 0x14u); faces = r_u32(record + 0x24u); node = nodes;
    for (;;) {
        if (r_s16(node) < 0) {
            record = r_u32(peer_overlay ? 0x800B60E0 : 0x800B7848);
            leaf_offset = r_s16(node + 2u);
            index = r_u32(record + 0x18u) + leaf_offset * 2u;
            child = (sint16)~r_u16(node);
            added = (sint32)collision_leaf_refs_native(peer_overlay, point, radius, height, faces, index, child, normal,
                parameter9, auxiliary, planes, distances, capacity, count, parameter10, output_base);
            if (added > 0) { count += added; if ((sint32)count >= (sint32)capacity) return count; }
            if (!depth) return count;
            --depth; left = pending[depth].left; right = pending[depth].right;
            near_z = pending[depth].near_z; far_z = pending[depth].far_z; child = pending[depth].node;
        } else {
            child = r_s16(node + 2u);
            if (child >= 0) {
                split = (sint32)((uint32)left + r_u16(node + 4u));
                if ((sint32)((uint32)x - radius) < split) {
                    if (split < (sint32)((uint32)x + radius) && depth < 8u) {
                        pending[depth].left = (sint16)split; pending[depth].right = (sint16)right;
                        pending[depth].near_z = (sint16)near_z; pending[depth].far_z = (sint16)far_z;
                        pending[depth].node = r_s16(node + 2u); ++depth;
                    }
                    child = r_s16(node); right = (sint32)((uint32)split - 1u);
                } else left = split;
            } else {
                split = (sint32)((uint32)near_z + r_u16(node + 4u));
                if ((sint32)((uint32)z - radius) < split) {
                    if (split < (sint32)((uint32)z + radius) && depth < 8u) {
                        pending[depth].left = (sint16)left; pending[depth].right = (sint16)right;
                        pending[depth].near_z = (sint16)split; pending[depth].far_z = (sint16)far_z;
                        pending[depth].node = (sint16)~r_u16(node + 2u); ++depth;
                    }
                    child = r_s16(node); far_z = (sint32)((uint32)split - 1u);
                } else { near_z = split; child = ~child; }
            }
        }
        node = nodes + (uint32)child * 8;
    }
}
uint32 level2p_sub_80073370(uint32 point, uint32 radius, uint32 height, uint32 normal, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 parameter9, uint32 parameter10)
{
    FUNCTION_MARKER(0x80073370, "LEVEL2P.BIN");
    return collision_region_refs_native(1, xport_guest_ref(point), radius, height, xport_guest_ref(normal), xport_guest_ref(auxiliary_output),
        xport_guest_ref(plane_output), xport_guest_ref(distance_output), capacity, parameter9, parameter10, 0);
}

uint32 level2p_sub_800735E8(uint32 x, uint32 z, uint32 index)
{
    uint32 record, minimum, maximum;
    FUNCTION_MARKER(0x800735E8, "LEVEL2P.BIN");
    record = r_u32(0x800B60D0 + index * 4);
    minimum = r_s16(record); maximum = r_s16(record + 4);
    if ((sint32)x < (sint32)minimum || (sint32)maximum < (sint32)x) return 0;
    minimum = r_s16(record + 2); maximum = r_s16(record + 6);
    if ((sint32)z < (sint32)minimum || (sint32)maximum < (sint32)z) return 0;
    return record;
}

uint32 level2p_sub_80073654(uint32 x, uint32 z, uint32 radius, uint32 index)
{
    uint32 record, minimum_x, maximum_x, minimum_z, maximum_z, near_x, near_z, first, second, sum, square;
    FUNCTION_MARKER(0x80073654, "LEVEL2P.BIN");
    record = level2p_sub_800735E8(x, z, index);
    if (record) return record;
    record = r_u32(0x800B60D0 + index * 4);
    minimum_x = r_s16(record); maximum_x = r_s16(record + 4);
    minimum_z = r_s16(record + 2); maximum_z = r_s16(record + 6);
    near_x = minimum_x;
    if ((sint32)minimum_x < (sint32)x) {
        near_x = maximum_x;
        if ((sint32)x < (sint32)maximum_x) {
            first = x - minimum_x; second = maximum_x - x;
            if ((sint32)second >= (sint32)first) near_x = minimum_x;
        }
    }
    near_z = minimum_z;
    if ((sint32)minimum_z < (sint32)z) {
        near_z = maximum_z;
        if ((sint32)z < (sint32)maximum_z) {
            first = z - minimum_z; second = maximum_z - z;
            if ((sint32)second >= (sint32)first) near_z = minimum_z;
        }
    }
    first = z - near_z; second = x - near_x; sum = first * first + second * second; square = radius * radius;
    return (sint32)sum < (sint32)square ? record : 0;
}

uint32 collision_candidates_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, XportMemoryRef normal, XportMemoryRef auxiliary, XportMemoryRef planes, XportMemoryRef distances, uint32 capacity, uint32 parameter9, uint32 parameter10)
{
    uint32 total = 0, index = 0, count, x, z, record, result;
    uint32 count_address, region_address;
    sint16 component;
    if (peer_overlay > 1) draft_fail_fast("Unknown native collision collection image", peer_overlay);
    count_address = peer_overlay ? 0x800B60C0 : 0x800B7828;
    region_address = peer_overlay ? 0x800B60E0 : 0x800B7848;
    count = r_u32(count_address);
    if ((sint32)count <= 0) return 0;
    do {
        if (point.kind == XPORT_MEMORY_REF_GUEST) {
            x = r_s16(point.guest_address); z = r_s16(point.guest_address + 4);
        } else {
            memcpy(&component, point.host_pointer, sizeof(component)); x = component;
            memcpy(&component, (const uint8 *)point.host_pointer + 4, sizeof(component)); z = component;
        }
        record = peer_overlay ? level2p_sub_80073654(x, z, radius, index) : level_sub_80078AA4(x, z, radius, index);
        w_u32(region_address, record);
        if (record) {
            result = collision_region_refs_native(peer_overlay, point, radius, height, normal, auxiliary, planes, distances,
                capacity - total, parameter9, parameter10, total);
            if (result) total += result;
        }
        if ((sint32)total >= (sint32)capacity) break;
        count = r_u32(count_address); ++index;
    } while ((sint32)index < (sint32)count);
    return total;
}

uint32 collision_candidates_buffers_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, XportMemoryRef normal, uint16 auxiliary[32], uint32 planes[32], uint16 distances[32], uint32 capacity, uint32 parameter9, uint32 parameter10)
{
    if (capacity > 32) draft_fail_fast("Native collision candidate capacity", capacity);
    return collision_candidates_refs_native(peer_overlay, point, radius, height, normal, xport_host_ref(auxiliary),
        xport_host_ref(planes), xport_host_ref(distances), capacity, parameter9, parameter10);
}

uint32 level2p_sub_800739DC(uint32 point, uint32 radius, uint32 height, uint32 normal, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 parameter9, uint32 parameter10)
{
    FUNCTION_MARKER(0x800739DC, "LEVEL2P.BIN");
    return collision_candidates_refs_native(1, xport_guest_ref(point), radius, height, xport_guest_ref(normal), xport_guest_ref(auxiliary_output),
        xport_guest_ref(plane_output), xport_guest_ref(distance_output), capacity, parameter9, parameter10);
}



uint32 collision_plane_query_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, uint32 plane)
{
    uint32 first, second, normal_x, normal_y, normal_z, constant;
    uint32 mac, product, first_distance, second_distance, step, x, y, z;
    sint32 normal;
    uint16 component;
    if (peer_overlay > 1) draft_fail_fast("Unknown native collision plane image", peer_overlay);
    if (point.kind == XPORT_MEMORY_REF_GUEST) {
        first = r_u32(point.guest_address);
        second = r_u32(point.guest_address + 4);
    } else {
        memcpy(&first, point.host_pointer, sizeof(first));
        memcpy(&second, (const uint8 *)point.host_pointer + 4, sizeof(second));
    }
    xport_gte_write_control(0, first);
    xport_gte_write_control(1, second);
    normal_x = r_u16(plane);
    normal_y = r_u16(plane + 2);
    normal_z = r_u16(plane + 4);
    xport_gte_write_data(9, normal_x);
    xport_gte_write_data(10, normal_y);
    xport_gte_write_data(11, normal_z);
    xport_gte_execute(0x41E012);
    mac = xport_gte_read_data(25);
    normal = r_s16(plane + 2);
    product = height * (uint32)normal;
    constant = (uint32)(sint32)r_s16(plane + 6);
    first_distance = (uint32)((sint32)mac >> 15) + constant;
    step = (uint32)((sint32)product >> 15);
    if ((sint32)(first_distance ^ (first_distance + step)) < 0)
        return 1;
    if ((sint32)first_distance < 0)
        return 0;
    normal = r_s16(plane);
    if (point.kind == XPORT_MEMORY_REF_GUEST) x = r_s16(point.guest_address + 0);
    else {
        memcpy(&component, (const uint8 *)point.host_pointer + 0, sizeof(component));
        x = (sint16)component;
    }
    x = normal > 0 ? x - radius : x + radius;
    if (point.kind == XPORT_MEMORY_REF_GUEST) y = r_u16(point.guest_address + 2);
    else {
        memcpy(&component, (const uint8 *)point.host_pointer + 2, sizeof(component));
        y = component;
    }
    normal = r_s16(plane + 4);
    if (point.kind == XPORT_MEMORY_REF_GUEST) z = r_s16(point.guest_address + 4);
    else {
        memcpy(&component, (const uint8 *)point.host_pointer + 4, sizeof(component));
        z = (sint16)component;
    }
    z = normal > 0 ? z - radius : z + radius;
    xport_gte_write_control(0, (y << 16) | (uint16)x);
    /* approved legacy repair: only unproduced private R21 is zero; first input row remains intact */
    xport_gte_write_control(1, (uint16)z);
    normal_x = r_u16(plane);
    normal_y = r_u16(plane + 2);
    normal_z = r_u16(plane + 4);
    xport_gte_write_data(9, normal_x);
    xport_gte_write_data(10, normal_y);
    xport_gte_write_data(11, normal_z);
    xport_gte_execute(0x41E012);
    mac = xport_gte_read_data(25);
    normal = r_s16(plane + 2);
    product = height * (uint32)normal;
    constant = (uint32)(sint32)r_s16(plane + 6);
    second_distance = (uint32)((sint32)mac >> 15) + constant;
    step = (uint32)((sint32)product >> 15);
    return (sint32)(second_distance ^ (second_distance + step)) < 0 ||
        (sint32)(second_distance ^ first_distance) < 0;
}

uint32 sub_80072F00(uint32 point, uint32 radius, uint32 height, uint32 plane)
{
    FUNCTION_MARKER(0x80072F00, "LEVEL2P.BIN");
    return collision_plane_query_refs_native(1, xport_guest_ref(point), radius, height, plane);
}

static uint32 contact_word_load_native(uint32 address)
{
    uint32 high, low, shift;
    high = r_u32((address + 3) & 0xFFFFFFFC); low = r_u32(address & 0xFFFFFFFC); shift = (address & 3) * 8;
    return shift ? (low >> shift) | (high << (32 - shift)) : low;
}

static void contact_word_store_native(uint32 address, uint32 value)
{
    uint32 aligned, index, mask, previous;
    aligned = (address + 3) & 0xFFFFFFFC; index = (address + 3) & 3;
    if (index == 3) w_u32(aligned, value);
    else {
        mask = (1 << ((index + 1) * 8)) - 1;
        previous = r_u32(aligned); w_u32(aligned, (previous & ~mask) | (value >> (24 - index * 8)));
    }
    aligned = address & 0xFFFFFFFC; index = address & 3;
    if (!index) w_u32(aligned, value);
    else {
        mask = 0xFFFFFFFF << (index * 8);
        previous = r_u32(aligned); w_u32(aligned, (previous & ~mask) | (value << (index * 8)));
    }
}

uint32 collision_leaf_refs_native(uint32 peer_overlay, XportMemoryRef point, uint32 radius, uint32 height, uint32 triangles, uint32 indices, uint32 index_count, XportMemoryRef normal, uint32 mode, XportMemoryRef auxiliary, XportMemoryRef planes, XportMemoryRef distances, uint32 capacity, uint32 previous_count, uint32 filter, uint32 output_base)
{
    uint32 total = previous_count, item = 0, index, triangle, region, vertices, plane_table, plane_index, plane, tag;
    uint32 first_vertex, second_vertex, third_vertex, first_index, second_index, third_index, result, found, cursor, value, first, second;
    uint32 geometry, native_outputs;
    uint16 component;
    if (peer_overlay > 1) draft_fail_fast("Unknown native collision leaf image", peer_overlay);
    native_outputs = auxiliary.kind == XPORT_MEMORY_REF_HOST || planes.kind == XPORT_MEMORY_REF_HOST || distances.kind == XPORT_MEMORY_REF_HOST;
    if (native_outputs && (output_base > 32 || capacity > 32 - output_base || previous_count > capacity))
        draft_fail_fast("Native collision leaf array bounds", previous_count);
    index_count = (sint16)index_count;
    while ((sint32)item < (sint32)index_count) {
        index = r_s16(indices); triangle = triangles + index * 10;
        plane_index = r_s16(triangle + 6); region = r_u32(peer_overlay ? 0x800B60E0 : 0x800B7848);
        first_index = r_s16(triangle); second_index = r_s16(triangle + 2);
        third_index = r_s16(triangle + 4); tag = r_u16(triangle + 8);
        vertices = r_u32(region + 0x1C); plane_table = r_u32(region + 0x20);
        plane = plane_table + plane_index * 8;
        first_vertex = vertices + first_index * 8; second_vertex = vertices + second_index * 8; third_vertex = vertices + third_index * 8;
        w_u16(plane + 6, tag);
        result = cylinder_triangle_refs_native(point, radius, height, mode, first_vertex, second_vertex, third_vertex, plane);
        if (!result) goto next_leaf_triangle;
        result = 1;
        if (filter) { value = movement_dot_native(normal, plane); result = value >> 31; }
        if (!result) goto next_leaf_triangle;
        result = collision_plane_query_refs_native(peer_overlay, point, radius, height, plane);
        if (!result) goto next_leaf_triangle;
        found = 0;
        if ((sint32)total > 0) {
            index = r_s16(indices);
            while ((sint32)found < (sint32)total) {
                cursor = output_base + found;
                if (auxiliary.kind == XPORT_MEMORY_REF_GUEST) value = r_s16(auxiliary.guest_address + cursor * 2);
                else { memcpy(&component, (const uint8 *)auxiliary.host_pointer + cursor * 2, sizeof(component)); value = (sint16)component; }
                if (value == index) break;
                ++found;
            }
            if ((sint32)found < (sint32)total) goto next_leaf_triangle;
        }
        /* keep every accepted write within the remaining regional capacity */
        if (total >= capacity || output_base > 0xFFFFFFFF - total)
            draft_fail_fast("Collision candidate capacity before write", total);
        cursor = output_base + total;
        if (native_outputs && cursor >= 32)
            draft_fail_fast("Native collision geometry slot before write", cursor);
        if (!filter) {
            geometry = (peer_overlay ? 0x8009A220 : 0x8009E430) + cursor * 32;
            first = contact_word_load_native(first_vertex); second = contact_word_load_native(first_vertex + 4);
            contact_word_store_native(geometry, first); contact_word_store_native(geometry + 4, second);
            first = contact_word_load_native(second_vertex); second = contact_word_load_native(second_vertex + 4);
            contact_word_store_native(geometry + 8, first); contact_word_store_native(geometry + 12, second);
            first = contact_word_load_native(third_vertex); second = contact_word_load_native(third_vertex + 4);
            contact_word_store_native(geometry + 16, first); contact_word_store_native(geometry + 20, second);
            first = contact_word_load_native(plane); second = contact_word_load_native(plane + 4);
            contact_word_store_native(geometry + 24, first); contact_word_store_native(geometry + 28, second);
        }
        if (planes.kind == XPORT_MEMORY_REF_GUEST) w_u32(planes.guest_address + cursor * 4, plane);
        else memcpy((uint8 *)planes.host_pointer + cursor * 4, &plane, sizeof(plane));
        value = r_u16(triangle + 8); ++total;
        if (distances.kind == XPORT_MEMORY_REF_GUEST) w_u16(distances.guest_address + cursor * 2, value);
        else { component = value; memcpy((uint8 *)distances.host_pointer + cursor * 2, &component, sizeof(component)); }
        value = r_u16(indices);
        if (auxiliary.kind == XPORT_MEMORY_REF_GUEST) w_u16(auxiliary.guest_address + cursor * 2, value);
        else { component = value; memcpy((uint8 *)auxiliary.host_pointer + cursor * 2, &component, sizeof(component)); }
        if ((sint32)total >= (sint32)capacity) return total - previous_count;
next_leaf_triangle:
        indices += 2; ++item;
    }
    return total - previous_count;
}

uint32 level2p_sub_8007303C(uint32 point, uint32 radius, uint32 height, uint32 triangles, uint32 indices, uint32 index_count, uint32 normal, uint32 mode, uint32 auxiliary_output, uint32 plane_output, uint32 distance_output, uint32 capacity, uint32 previous_count, uint32 filter)
{
    FUNCTION_MARKER(0x8007303C, "LEVEL2P.BIN");
    return collision_leaf_refs_native(1, xport_guest_ref(point), radius, height, triangles, indices, index_count, xport_guest_ref(normal), mode,
        xport_guest_ref(auxiliary_output), xport_guest_ref(plane_output), xport_guest_ref(distance_output), capacity, previous_count, filter, 0);
}

static uint32 movement_dot_native(XportMemoryRef point, uint32 plane)
{
    uint32 words[2], x, y, z;
    if (point.kind == XPORT_MEMORY_REF_GUEST) {
        words[0] = r_u32(point.guest_address); words[1] = r_u32(point.guest_address + 4);
    } else memcpy(words, point.host_pointer, sizeof(words));
    xport_gte_write_control(0, words[0]); xport_gte_write_control(1, words[1]);
    x = r_u16(plane); y = r_u16(plane + 2); z = r_u16(plane + 4);
    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
    xport_gte_execute(0x41E012);
    return xport_gte_read_data(25);
}

uint32 movement_contact_refs_native(uint32 peer_overlay, uint32 owner, XportMemoryRef normal, uint32 previous_position, XportMemoryRef contact_output)
{
    SVECTOR point, facing, movement;
    uint16 auxiliary[32], distances[32];
    uint32 planes[32], words[2];
    uint32 radius, height, resource, lower_height, query_height, value, second, flags, mode, offset, bound;
    uint32 count, index, plane, tag, x, y, z, first, cross_y, magnitude, distance, second_dot;
    uint32 best[3] = { 0x7FFFFFFFu, 0x7FFFFFFFu, 0x7FFFFFFFu };
    uint32 category, field, applied, remaining, selected, result, facing_produced = 0;
    uint32 identity = peer_overlay ? 0x80073B10u : 0x80078F60u;
    radius = r_s16(owner + 0x2EC); height = r_s16(owner + 0x2D6);
    resource = r_u32(owner + 0x38C); lower_height = height - 16; query_height = height - 20;
    /* legacy repair: define only the private fourth halfwords */
    point.pad = 0; facing.pad = 0; movement.pad = 0;
    point.vx = r_s16(owner + 0x20E);
    value = r_s16(owner + 0x212); point.vy = (sint16)(value - lower_height);
    point.vz = r_s16(owner + 0x216);
    value = 0;
    if (contact_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(contact_output.guest_address, value);
    else memcpy(contact_output.host_pointer, &value, sizeof(value));
    if (peer_overlay) level2p_sub_80071C58(); else level_sub_800770A8();
    mode = 1; bound = radius;
    if (resource) {
        flags = r_u32(resource + 8); value = r_u32(resource + 4); w_u32(resource + 8, flags & 0xFFFFFFE3);
        if (value & 4) {
            offset = r_s16(resource + 0xC0); value = r_u32(resource + 0xD8);
            bound = r_s16(resource + offset * 2 + 0xCC);
            x = r_u16(owner + 0x344); facing.vy = 0;
            if (value) x = 0 - x;
            facing.vx = (sint16)x; z = r_u16(owner + 0x350);
            if (value) z = 0 - z;
            facing.vz = (sint16)z; facing_produced = 1;
            offset = r_s16(resource + 0xC0); offset = resource + offset * 2;
            value = r_u16(offset + 0xD0); w_u16(offset + 0xCC, value);
            if ((sint32)bound < (sint32)radius) bound = radius;
            mode = 0;
        }
    }
    count = collision_candidates_buffers_native(peer_overlay, xport_host_ref(&point), bound, query_height,
        normal, auxiliary, planes, distances, 32, 1, mode);
    if (count > 32) draft_fail_fast("native collision candidate capacity", identity);
    if (!count) return 0;
    if (resource && (r_u32(resource + 4) & 4)) {
        if (!facing_produced) draft_fail_fast("collision facing has no producer", identity);
        for (index = 0; index < count; ++index) {
            plane = planes[index];
            if (!plane) continue;
            value = r_s16(plane + 2); tag = distances[index];
            magnitude = (sint32)value < 0 ? 0 - value : value; w_u16(plane + 6, tag);
            if ((sint32)magnitude < 0x5A80) {
                value = movement_dot_native(xport_host_ref(&facing), plane);
                if (((sint32)value >> 12) < 12000) {
                    x = facing.vx; y = facing.vy;
                    xport_gte_write_control(0, x); z = facing.vz;
                    xport_gte_write_control(2, y); xport_gte_write_control(4, z);
                    x = r_s16(plane); y = r_s16(plane + 2); z = r_s16(plane + 4);
                    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z); xport_gte_execute(0x178000C);
                    (void)xport_gte_read_data(25); cross_y = xport_gte_read_data(26); (void)xport_gte_read_data(27);
                    value = movement_dot_native(xport_host_ref(&point), plane); tag = (sint16)distances[index];
                    second_dot = movement_dot_native(xport_host_ref(&point), plane); distance = second_dot + tag;
                    if ((sint32)(value + tag) < 0) distance = 0 - distance;
                    magnitude = (sint32)cross_y < 0 ? 0 - cross_y : cross_y;
                    category = 3;
                    if ((sint32)magnitude < 0x5001) category = 0;
                    else if ((sint32)cross_y >= 0x5001) category = 1;
                    else if ((sint32)cross_y < -0x5000) category = 2;
                    if (category < 3 && (sint32)distance < (sint32)best[category]) {
                        field = 0xF4 + category * 16;
                        memcpy(words, &facing, sizeof(words));
                        contact_word_store_native(resource + 0xEC, words[0]); contact_word_store_native(resource + 0xF0, words[1]);
                        first = contact_word_load_native(plane); second = contact_word_load_native(plane + 4);
                        contact_word_store_native(resource + field, first); contact_word_store_native(resource + field + 4, second);
                        w_u32(resource + field + 8, distance); flags = r_u32(resource + 8); best[category] = distance;
                        w_u32(resource + field + 12, cross_y); w_u32(resource + 8, flags | (4u << category));
                    }
                }
            }
            offset = (peer_overlay ? 0x8009A220u : 0x8009E430u) + index * 32;
            result = cylinder_triangle_refs_native(xport_host_ref(&point), radius, query_height, 1, offset, offset + 8, offset + 16, plane);
            if (result) {
                value = movement_dot_native(normal, plane);
                if ((sint32)value < 0) {
                    result = collision_plane_query_refs_native(peer_overlay, xport_host_ref(&point), radius, query_height, plane);
                    if (result) continue;
                }
            }
            planes[index] = 0;
        }
    }
    applied = 0; remaining = count;
    for (;;) {
        selected = collision_select_buffers_native(peer_overlay, 0, count, previous_position, owner + 0x20C, radius, lower_height, planes, distances);
        if ((sint32)selected < 0) break;
        if (selected >= count) draft_fail_fast("native collision selected index", identity);
        applied = 1; remaining -= 1; plane = planes[selected];
        value = distances[selected]; w_u16(plane + 6, value);
        if (peer_overlay) level2p_sub_800737FC(plane, owner + 0x20C, previous_position, lower_height, radius + 4);
        else level_sub_80078C4C(plane, owner + 0x20C, previous_position, lower_height, radius + 4);
        if ((sint32)remaining < 0) break;
    }
    value = r_s16(owner + 0x20E); second = r_s16(previous_position + 2); movement.vx = (sint16)(value - second);
    value = r_s16(owner + 0x212); second = r_s16(previous_position + 6); movement.vy = (sint16)(value - second);
    value = r_s16(owner + 0x216); second = r_s16(previous_position + 10); movement.vz = (sint16)(value - second);
    if (!applied) {
        value = 2;
        if (contact_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(contact_output.guest_address, value);
        else memcpy(contact_output.host_pointer, &value, sizeof(value));
        return 0;
    }
    point.vx = r_s16(owner + 0x20E); point.vy = r_s16(owner + 0x212); point.vz = r_s16(owner + 0x216);
    count = collision_candidates_buffers_native(peer_overlay, xport_host_ref(&point), radius, query_height,
        xport_host_ref(&movement), auxiliary, planes, distances, 32, 1, 1);
    if (count > 32) draft_fail_fast("native collision candidate capacity", identity);
    value = 2;
    if (count) {
        selected = collision_select_buffers_native(peer_overlay, 0, count, previous_position, owner + 0x20C, radius, lower_height, planes, distances);
        if ((sint32)selected >= 0 && selected >= count) draft_fail_fast("native collision selected index", identity);
        value = (sint32)selected < 0 ? 2 : 1;
    }
    if (contact_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(contact_output.guest_address, value);
    else memcpy(contact_output.host_pointer, &value, sizeof(value));
    return count;
}

uint32 sub_80073B10(uint32 owner, uint32 normal, uint32 previous_position, uint32 contact_output)
{
    FUNCTION_MARKER(0x80073B10u, "LEVEL2P.BIN");
    return movement_contact_refs_native(1, owner, xport_guest_ref(normal), previous_position, xport_guest_ref(contact_output));
}

uint32 level_movement_buffers_native(uint32 object, uint32 movement[2], uint32 previous, uint32 *mode_output)
{
    return movement_contact_refs_native(0, object, xport_host_ref(movement), previous, xport_host_ref(mode_output));
}

uint32 level2p_movement_buffers_native(uint32 object, uint32 movement[2], uint32 previous, uint32 *mode_output)
{
    return movement_contact_refs_native(1, object, xport_host_ref(movement), previous, xport_host_ref(mode_output));
}

void level2p_sub_800678F0(uint32 owner)
{
    uint32 x, y, z, pitch, yaw, roll;
    FUNCTION_MARKER(0x800678F0, "LEVEL2P.BIN");
    x = r_u32(owner + 0x20C); y = r_u32(owner + 0x210); z = r_u32(owner + 0x214);
    pitch = r_u32(owner + 0x228); yaw = r_u32(owner + 0x22C); roll = r_u32(owner + 0x230);
    w_u32(owner + 0x258, x); w_u32(owner + 0x25C, y); w_u32(owner + 0x260, z);
    w_u32(owner + 0x264, pitch); w_u32(owner + 0x268, yaw); w_u32(owner + 0x26C, roll);
}

void level2p_angle_matrix_output_native(uint32 object, MATRIX *output)
{
    object_angle_matrix_native(object, xport_host_ref(output));
}

void level2p_sub_80065B2C(uint32 owner, uint32 output)
{
    FUNCTION_MARKER(0x80065B2C, "LEVEL2P.BIN");
    object_angle_matrix_native(owner, xport_guest_ref(output));
}

uint32 sub_80067924(uint32 object)
{
    FUNCTION_MARKER(0x80067924u, "LEVEL2P.BIN");
    return physics_owner_native(object, 1);
}

void sub_80067404(uint32 head)
{
    SVECTOR direction;
    uint32 distance, owner_shape, target_shape;
    uint32 *distance_output;
    uint32 owner = head, next_owner, target, next_target, flags, roles, value, mask, callback, result;
    uint32 x, y, z, previous, first, second, third, squared_length, first_shape, second_shape;
    FUNCTION_MARKER(0x80067404, "LEVEL2P.BIN");
    if (!head) return;
    while (owner) {
        flags = r_u32(owner + 0xC); next_owner = r_u32(owner + 4);
        if (flags & 0x80000) goto next_collision_owner;
        roles = r_u32(owner + 0x10);
        if (roles & 2) goto next_collision_owner;
        if (!(roles & 4)) {
            target = next_owner;
            while (target) {
                flags = r_u32(target + 0xC); next_target = r_u32(target + 4);
                if (flags & 0x80000) goto next_pair;
                value = r_u32(target + 0x10);
                if (value & 6) goto next_pair;
                mask = r_u32(owner + 0x14);
                if (!(mask & flags)) goto next_pair;
                result = sub_8004D63C(owner, target);
                if (!result) goto next_pair;
                callback = r_u32(owner + 0x37C);
                if (callback) level2p_object_touch_native(callback, owner, target);
                callback = r_u32(target + 0x37C);
                if (callback) level2p_object_touch_native(callback, target, owner);
                level2p_sub_8004DFBC(owner); level2p_sub_8004DFBC(target);
                result = level2p_shape_pair_native(owner, &owner_shape, target, &target_shape);
                if (!result) goto next_pair;
                callback = r_u32(owner + 0x374);
                if (callback) {
                    first_shape = owner_shape; second_shape = target_shape;
                    level2p_object_contact_native(callback, owner, first_shape, target, second_shape);
                }
                callback = r_u32(target + 0x374);
                if (callback) {
                    second_shape = target_shape; first_shape = owner_shape;
                    level2p_object_contact_native(callback, target, second_shape, owner, first_shape);
                }
                flags = r_u32(owner + 0xC);
                if (flags & 0x80000) goto next_collision_owner;
next_pair:
                target = next_target;
            }
            goto next_collision_owner;
        }
        distance_output = roles & 0x80000 ? &distance : NULL;
        x = r_u32(owner + 0x20C); previous = r_u32(owner + 0x258); x -= previous;
        direction.vx = (sint16)((sint32)x >> 16);
        y = r_u32(owner + 0x210); previous = r_u32(owner + 0x25C); y -= previous;
        direction.vy = (sint16)((sint32)y >> 16);
        z = r_u32(owner + 0x214); previous = r_u32(owner + 0x260); z -= previous;
        direction.vz = (sint16)((sint32)z >> 16);
        x = (uint16)direction.vx; y = (uint16)direction.vy; z = (uint16)direction.vz;
        xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
        xport_gte_execute(0xA00428);
        first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
        squared_length = first + second + third;
        (void)VectorNormalSS(&direction, &direction);
        x = (uint32)(sint32)direction.vx;
        if (!x) {
            y = (uint32)(sint32)direction.vy;
            if (!y) {
                z = (uint32)(sint32)direction.vz;
                if (!z) {
                    value = r_u16(owner + 0x344); direction.vx = (sint16)value;
                    value = r_u16(owner + 0x34A); direction.vy = (sint16)value;
                    value = r_u16(owner + 0x350); direction.vz = (sint16)value;
                }
            }
        }
        target = head;
        while (target) {
            flags = r_u32(target + 0xC); next_target = r_u32(target + 4);
            if (flags & 0x80000) goto next_projectile_pair;
            value = r_u32(target + 0x10);
            if (value & 6) goto next_projectile_pair;
            mask = r_u32(owner + 0x14);
            if (!(mask & flags) || target == owner) goto next_projectile_pair;
            result = level2p_sphere_line_refs_native(xport_guest_ref(owner + 0x258), target, xport_host_ref(&direction), xport_host_ref(distance_output));
            if (!result) goto next_projectile_pair;
            callback = r_u32(owner + 0x37C);
            if (callback) level2p_object_touch_native(callback, owner, target);
            level2p_sub_8004DFBC(owner); level2p_sub_8004DFBC(target);
            result = level2p_shape_line_native(owner, &direction, squared_length, target, &target_shape);
            if (!result) goto next_projectile_pair;
            callback = r_u32(owner + 0x374);
            if (callback) {
                second_shape = target_shape;
                level2p_object_contact_native(callback, owner, 0xFFFFFFFF, target, second_shape);
            }
            callback = r_u32(target + 0x374);
            if (callback) {
                second_shape = target_shape;
                level2p_object_contact_native(callback, target, second_shape, owner, 0xFFFFFFFF);
            }
            flags = r_u32(owner + 0xC);
            if (flags & 0x80000) goto next_collision_owner;
next_projectile_pair:
            target = next_target;
        }
        flags = r_u32(owner + 0xC);
        if (!(flags & 0x80000)) {
            roles = r_u32(owner + 0x10);
            if (roles & 8) {
                callback = r_u32(owner + 0x378); level2p_object_events_native(callback, owner, 0);
            }
        }
next_collision_owner:
        owner = next_owner;
    }
}

void level2p_sub_80070378(uint32 player, uint32 axis, uint32 source, uint32 inverted)
{
    uint32 record;
    FUNCTION_MARKER(0x80070378, "LEVEL2P.BIN");
    record = 0x800B5D48 + player * 0xA0 + axis * 0x28;
    w_u32(record, source); w_u32(record + 0x24, inverted);
}

void level2p_sub_8006FED0(uint32 player, uint32 axis, uint32 positive, uint32 negative, uint32 inverted)
{
    uint32 record;
    FUNCTION_MARKER(0x8006FED0, "LEVEL2P.BIN");
    record = 0x800B5E88 + player * 0xD0 + axis * 0x34;
    w_u32(record, positive); w_u32(record + 4, negative); w_u32(record + 0x20, inverted);
}

uint32 level2p_sub_800717E4(uint32 player, uint32 layout, uint32 inverted, uint32 mode)
{
    uint32 first = 0xFFFFFFFF, second = 0xFFFFFFFF, third = 0xFFFFFFFF, fourth = 0xFFFFFFFF;
    uint32 first_positive = 0xFFFFFFFF, first_negative = 0xFFFFFFFF, second_positive = 0xFFFFFFFF, second_negative = 0xFFFFFFFF;
    uint32 third_positive = 0xFFFFFFFF, third_negative = 0xFFFFFFFF, fourth_positive = 0xFFFFFFFF, fourth_negative = 0xFFFFFFFF;
    uint32 common_inverted = 0, third_inverted = inverted;
    FUNCTION_MARKER(0x800717E4, "LEVEL2P.BIN");
    if (mode == 2) {
        third_inverted = random_next() & 1; common_inverted = random_next() & 1;
        first = random_next() & 3;
        do { second = random_next() & 3; } while (second == first);
        do { third = random_next() & 3; } while (third == first || third == second);
        do { fourth = random_next() & 3; } while (fourth == first || fourth == second || fourth == third);
        if (first == 1 || first == 3) { first_positive = 0x1000; first_negative = 0x4000; }
        else { first_positive = 0x8000; first_negative = 0x2000; }
        third_positive = first_positive; third_negative = first_negative;
        if (second < 2) { second_positive = 4; second_negative = 8; }
        else if (second == 2) { second_positive = 0x8000; second_negative = 0x2000; }
        else { second_positive = 0x1000; second_negative = 0x4000; }
        if (fourth == 1 || fourth == 3) { fourth_positive = 0x1000; fourth_negative = 0x4000; }
        else { fourth_positive = 0x8000; fourth_negative = 0x2000; }
    } else {
        if (mode == 1) { third_inverted = !inverted; common_inverted = 1; }
        if (layout == 0xFFFFFFFF) {
            return level2p_sub_80070980(player, r_s8(0x8008FE58 + player) ? 3 : 2, 0);
        }
        if (layout < 6) {
            first = 3; third = 1;
            second = layout == 1 || layout == 2 ? 0 : 2;
            fourth = layout == 1 || layout == 2 ? 2 : 0;
            first_positive = 0x1000; first_negative = 0x4000;
            third_positive = 0x1000; third_negative = 0x4000;
            if (layout == 1 || layout == 5) { second_positive = 4; second_negative = 8; }
            else { second_positive = 0x8000; second_negative = 0x2000; }
            if (layout == 4) { fourth_positive = 4; fourth_negative = 8; }
            else { fourth_positive = 0x8000; fourth_negative = 0x2000; }
        }
    }
    level2p_sub_80070378(player, 0, first, common_inverted);
    level2p_sub_80070378(player, 1, second, common_inverted);
    level2p_sub_80070378(player, 2, third, third_inverted);
    level2p_sub_80070378(player, 3, fourth, common_inverted);
    level2p_sub_8006FED0(player, 0, first_positive, first_negative, common_inverted);
    level2p_sub_8006FED0(player, 1, second_positive, second_negative, common_inverted);
    level2p_sub_8006FED0(player, 2, third_positive, third_negative, third_inverted);
    level2p_sub_8006FED0(player, 3, fourth_positive, fourth_negative, common_inverted);
    return 0;
}

void level2p_sub_8007045C(uint32 player, uint32 axis, uint32 value, uint32 mode)
{
    uint32 record, saved, low, middle, high, denominator, first_scale, second_scale;
    FUNCTION_MARKER(0x8007045C, "LEVEL2P.BIN");
    record = 0x800B5D48 + player * 0xA0 + axis * 0x28;
    switch (mode) {
    case 2: value = r_u32(record + 0x1C); break;
    case 3: saved = r_u32(record + 0x1C); value *= saved; break;
    case 4: saved = r_u32(record + 0x1C); value = (uint32)((sint32)saved >> (value & 31)); break;
    case 5: saved = r_u32(record + 0x1C); value = saved << (value & 31); break;
    default: break;
    }
    low = r_u8(record + 0xC); middle = r_u8(record + 0xE); denominator = (middle - low) & 0xFF;
    if (!denominator) denominator = 1;
    first_scale = 0x7FFF / denominator;
    high = r_u8(record + 0xD); middle = r_u8(record + 0xE); denominator = (high - middle) & 0xFF;
    w_u32(record + 0x14, first_scale);
    if (!denominator) denominator = 1;
    second_scale = 0x7FFF / denominator; w_u32(record + 0x18, second_scale);
    if (!mode) w_u32(record + 0x1C, value);
    w_u32(record + 0x20, value);
}

void level2p_sub_8006FFC0(uint32 player, uint32 axis, uint32 value, uint32 mode)
{
    uint32 record, saved, orientation, negative;
    FUNCTION_MARKER(0x8006FFC0, "LEVEL2P.BIN");
    record = 0x800B5E88 + player * 0xD0 + axis * 0x34;
    switch (mode) {
    case 2: value = r_u32(record + 0x18); break;
    case 3: saved = r_u32(record + 0x18); value *= saved; break;
    case 4: saved = r_u32(record + 0x18); value = (uint32)((sint32)saved >> (value & 31)); break;
    case 5: saved = r_u32(record + 0x18); value = saved << (value & 31); break;
    default: break;
    }
    orientation = r_u32(record + 0x20); negative = 0 - value;
    if (orientation) { w_u32(record + 0x10, value); w_u32(record + 0x14, negative); }
    else { w_u32(record + 0x10, negative); w_u32(record + 0x14, value); }
    if (!mode) w_u32(record + 0x18, value);
    w_u32(record + 0x1C, value);
}

uint32 level2p_sub_800700F8(uint32 player, uint32 axis)
{
    FUNCTION_MARKER(0x800700F8, "LEVEL2P.BIN");
    return r_u32(0x800B5EA4 + player * 0xD0 + axis * 0x34);
}

void level2p_sub_800742C8(uint32 owner, uint32 player)
{
    uint32 state, flags, height, port, denominator, quotient;
    FUNCTION_MARKER(0x800742C8, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); flags = r_u32(state); height = r_u32(state + 0x34);
    w_u32(state, flags & 0xFFFFFFED); w_u32(owner + 0x2D4, height); w_u16(owner + 0x2DA, 0xFF9C);
    if ((sint32)player < 0) return;
    level2p_sub_8007045C(player, 0, 0, 2); level2p_sub_8007045C(player, 1, 0, 2);
    level2p_sub_8006FFC0(player, 0, 0, 2); level2p_sub_8006FFC0(player, 1, 0, 2);
    port = r_u8(state + 0x726); denominator = level2p_sub_800700F8(port, 1) + 1;
    if (!denominator) { draft_fail_fast("MIPS BREAK division by zero", 0x8007437C); return; }
    quotient = 0x10000000 / (sint32)denominator;
    port = r_u8(state + 0x726);
    w_u32(state + 0x4B4, 0); w_u32(state + 0x4C0, 0); w_u32(state + 0x4B0, quotient); w_u32(state + 0x4BC, 0 - quotient);
    denominator = level2p_sub_800700F8(port, 0) + 1;
    if (!denominator) { draft_fail_fast("MIPS BREAK division by zero", 0x800743CC); return; }
    quotient = 0x10000000 / (sint32)denominator;
    port = r_u8(state + 0x726);
    w_u32(state + 0x4C8, 0); w_u32(state + 0x4D4, 0); w_u32(state + 0x4B8, quotient); w_u32(state + 0x4C4, 0 - quotient);
    denominator = level2p_sub_800700F8(port, 3) + 1;
    if (!denominator) { draft_fail_fast("MIPS BREAK division by zero", 0x8007441C); return; }
    quotient = 0x10000000 / (sint32)denominator; flags = r_u32(state);
    w_u32(state + 0x4D0, 0); w_u32(state + 0x4DC, 0); w_u32(state + 0x4CC, quotient); w_u32(state + 0x4D8, 0 - quotient);
    w_u32(state + 0x3C, flags & 2 ? 0xFFFFFF6A : 0xFFFFFF10);
}

void level2p_sub_80081A70(uint32 owner)
{
    uint32 state, port, tag, index = 0, count, record, timer, raw_timer, color, x = 80, y = 18, mask;
    FUNCTION_MARKER(0x80081A70, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); port = r_u8(state + 0x726); tag = (port + 6) & 0xFF;
    sub_8005AF7C(tag); count = (uint32)(sint32)r_s16(state + 0x760);
    /* TODO: Original live count and signed low16 record index are unchecked */
    while ((sint32)(sint16)index < (sint32)count) {
        record = state + (uint32)(sint32)(sint16)index * 12;
        timer = (uint32)(sint32)r_s16(record + 0x734); raw_timer = r_u16(record + 0x734);
        port = r_u8(state + 0x726);
        /* Unsigned shift retains the original bit31 player mask */
        mask = 1u << (port & 31);
        if ((sint32)timer < 0 || (sint32)timer > 200) {
            color = (sint32)timer < 0 ? 32 : 200;
            sub_8005ABFC(record + 0x738, x, y, color, color, color, 0, 0xFFFFFFFF, tag, mask, 0);
        } else {
            color = raw_timer & 0xFF;
            sub_8005AD58(record + 0x738, x, y, color, color, color, 1, timer, tag, mask, 0, 0, 1, 1, 1, 0);
        }
        x += 10; index += 1; count = (uint32)(sint32)r_s16(state + 0x760); y += 10;
    }
}

void level2p_sub_80082300(uint32 owner)
{
    uint32 state, index = 0, count, record, timer, raw_timer, changed = 0;
    FUNCTION_MARKER(0x80082300, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); count = (uint32)(sint32)r_s16(state + 0x760);
    /* TODO: Original signed count and low16 record index are unchecked */
    while ((sint32)(sint16)index < (sint32)count) {
        record = state + (uint32)(sint32)(sint16)index * 12;
        timer = (uint32)(sint32)r_s16(record + 0x734); raw_timer = r_u16(record + 0x734);
        if ((sint32)timer < 0) { w_u16(record + 0x734, 0 - raw_timer); changed = 1; }
        index += 1; count = (uint32)(sint32)r_s16(state + 0x760);
    }
    if (changed) level2p_sub_80081A70(owner);
}

void level2p_sub_80082394(uint32 owner, uint32 force)
{
    uint32 state, index = 0, count, record, timer, raw_timer, changed = 0, item, last, first, second, third;
    FUNCTION_MARKER(0x80082394, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); count = (uint32)(sint32)r_s16(state + 0x760);
    /* TODO: Original count, signed low16 cursor and compacted record spans are unchecked */
    while ((sint32)(sint16)index < (sint32)count) {
        record = state + (uint32)(sint32)(sint16)index * 12;
        timer = (uint32)(sint32)r_s16(record + 0x734); raw_timer = r_u16(record + 0x734);
        if ((sint32)timer >= 0) {
            timer = raw_timer - 1; w_u16(record + 0x734, timer);
            if (force || !(timer & 0xFFFF)) {
                changed = 1; item = r_u32(record + 0x730); level2p_sub_80082138(owner, state, item);
                count = r_u16(state + 0x760); count -= 1; w_u16(state + 0x760, count);
                last = state + (uint32)(sint32)(sint16)count * 12;
                first = r_u32(last + 0x730); second = r_u32(last + 0x734); third = r_u32(last + 0x738);
                w_u32(record + 0x730, first); w_u32(record + 0x734, second); w_u32(record + 0x738, third);
                index -= 1;
            } else if ((sint16)timer == 200) level2p_sub_80081A70(owner);
        }
        index += 1; count = (uint32)(sint32)r_s16(state + 0x760);
    }
    if (changed) level2p_sub_80081A70(owner);
}

void level2p_sub_80082138(uint32 owner, uint32 state, uint32 kind)
{
    uint32 mask, flags, player, other_state, first, second, port;
    FUNCTION_MARKER(0x80082138, "LEVEL2P.BIN");
    switch (kind) {
    case 3: mask = 0xFFFFFFF7; break;
    case 4: mask = 0xFFFFFFEF; break;
    case 5: mask = 0xFFFFFFDF; break;
    case 6: mask = 0xFFFFFFBF; break;
    case 7: mask = 0xFFFFFF7F; break;
    case 8: mask = 0xFFFFFEFF; break;
    case 10: mask = 0xFFFFFBFF; break;
    case 11: mask = 0xFFFFF7FF; break;
    case 12: case 13:
        port = r_u8(state + 0x726); first = (uint32)(sint32)r_s16(state + 0x76C); second = (uint32)(sint32)r_s16(state + 0x76E);
        level2p_sub_800717E4(port, first, second, 0); return;
    case 14:
        flags = r_u32(state + 0x72C); player = r_u32(0x8009943C); w_u32(state + 0x72C, flags & 0xFFFFBFFF);
        if (owner == player) player = r_u32(0x80099440);
        /* TODO: Original other-player pointer is unchecked */
        other_state = r_u32(player + 0x388); flags = r_u32(other_state + 0x72C);
        if (!(flags & 0x4000)) level2p_sub_80068974(0);
        return;
    case 15: mask = 0xFFFF7FFF; break;
    default: return;
    }
    flags = r_u32(state + 0x72C); w_u32(state + 0x72C, flags & mask);
}

void level2p_sub_8006921C(uint32 output, uint32 parameter2, uint32 parameter3, uint32 parameter4, uint32 parameter5, uint32 parameter6, uint32 parameter7, uint32 parameter8, uint32 parameter9, uint32 parameter10)
{
    FUNCTION_MARKER(0x8006921C, "LEVEL2P.BIN");
    w_u16(output, 0); w_u16(output + 0x10, parameter4); w_u16(output + 2, parameter4);
    w_u16(output + 6, parameter2); w_u16(output + 8, parameter3);
    w_u8(output + 0x16, 0); w_u8(output + 0x17, 0);
    w_u16(output + 0x12, parameter5); w_u16(output + 4, parameter5);
    w_u16(output + 0xA, parameter6); w_u16(output + 0xC, parameter7); w_u16(output + 0xE, parameter8);
    w_u8(output + 0x14, parameter9); w_u8(output + 0x15, parameter10);
}

void level2p_sub_80068E64(uint32 effect, uint32 owner, uint32 mode, uint32 kind, uint32 parameters)
{
    uint32 words[2], index, address, tail, shift, high, low;
    FUNCTION_MARKER(0x80068E64, "LEVEL2P.BIN");
    w_u16(effect, kind);
    w_u16(effect + 2, 0);
    /* retain both unaligned loads before either destination word */
    for (index = 0; index < 2; ++index) {
        address = parameters + index * 4;
        tail = (address + 3) & 3;
        high = r_masked_u32((address + 3) & 0xFFFFFFFC, (1 << (tail + 1)) - 1);
        shift = (address & 3) * 8;
        low = r_masked_u32(address & 0xFFFFFFFC, (15 << (address & 3)) & 15);
        words[index] = shift ? (low >> shift) | (high << (32 - shift)) : low;
    }
    for (index = 0; index < 2; ++index) {
        address = effect + 4 + index * 4;
        tail = (address + 3) & 3;
        w_masked_u32((address + 3) & 0xFFFFFFFC, words[index] >> (24 - tail * 8), (1 << (tail + 1)) - 1);
        shift = (address & 3) * 8;
        w_masked_u32(address & 0xFFFFFFFC, words[index] << shift, (15 << (address & 3)) & 15);
    }
    level2p_sub_80068A04(effect + 0x18, owner);
    w_u32(effect + 0x1C, mode);
    level2p_sub_8006921C(effect + 0x70, 0x3F0, 0x80, 0x1F, 0x1F, 8, 0x3E0, 0xF9, 2, 1);
}

void level2p_sub_80078060(uint32 owner, uint32 state, uint32 target_state)
{
    uint32 first, second, minimum, measure, sine, cosine, numerator, quotient, offset;
    sint32 angle;
    FUNCTION_MARKER(0x80078060, "LEVEL2P.BIN");

    first = r_s16(target_state + 0x26); second = r_s16(target_state + 0x2E);
    angle = r_s16(state + 0x7F6);
    if ((sint32)first < 0) first = 0 - first;
    if ((sint32)second < 0) second = 0 - second;
    minimum = (sint32)first < (sint32)second ? first : second;
    measure = first + second - (minimum >> 1);
    sine = rsin(angle); cosine = rcos(angle);
    numerator = 0 - measure * sine;
    if (!cosine) { draft_fail_fast("MIPS BREAK division by zero", 0x800780E8); return; }
    if (cosine == 0xFFFFFFFF && numerator == 0x80000000) { draft_fail_fast("MIPS BREAK signed division overflow", 0x80078100); return; }
    quotient = (sint32)numerator / (sint32)cosine; offset = r_u32(target_state + 0x98);
    w_u32(0x800A94B0, 250); w_u32(target_state + 0x28, (quotient + offset) << 16); w_u32(0x800A94AC, 1);
}

void level2p_sub_80078148(uint32 owner, uint32 bind_player)
{
    uint32 state, flags, value, player, live_state, handle, target, target_state;
    FUNCTION_MARKER(0x80078148, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); w_u32(owner + 0xC, 0x29); w_u32(owner + 0x10, 0x20000);
    player = r_u8(state + 0x726); w_u32(owner + 0x10, player ? 0x22000 : 0x21000);
    w_u32(state + 0x8C, 1); flags = r_u32(state); w_u8(state + 0x54, 0);
    flags &= 0x480000; w_u32(state, flags); w_u32(state + 4, flags);
    value = r_s16(0x8008F924); w_u32(state + 0x40, value);
    player = 0xFFFFFFFF;
    if (bind_player) player = r_u8(state + 0x726);
    level2p_sub_800742C8(owner, player);
    w_u32(state + 0x710, 0); w_u32(state + 0x700, 0); w_u32(state + 0x50, 0); w_u32(state + 0x4C, 0);
    w_u32(state + 0x840, 0); w_u32(state + 0x83C, 0xFFFFFFFF);
    live_state = r_u32(owner + 0x388);
    w_u16(owner + 0x2DA, 0xFF9C); w_u16(owner + 0x2E8, 200); w_u16(owner + 0x2EC, 100); w_u16(owner + 0x3CC, 0x80);
    handle = r_u32(live_state + 0xA0); target = 0;
    /* TODO: Original nonzero handle uses an unchecked low16 table index */
    if (handle) target = r_u32(0x80099460 + (handle & 0xFFFF) * 4);
    if (target) {
        target_state = r_u32(target + 0x388);
        w_u32(owner + 0x228, 0); w_u32(state + 0x7F4, 0); w_u32(state + 0x7F8, 0); w_u32(state + 0x7FC, 0);
        level2p_sub_80078060(owner, state, target_state);
    }
    level2p_sub_80082394(owner, 1); level2p_sub_80082300(owner);
    player = r_u32(0x8009943C);
    if (owner == player) player = r_u32(0x80099440);
    if (player) level2p_sub_80082300(player);
    level2p_sub_8007D0A4(owner, state); w_u32(state + 0x674, 0);
}

void level2p_sub_8007A898(uint32 owner)
{
    uint32 state, flags, value, index, weapon, row, model, resource, unavailable, sound, bank, sound_flags, parameters, kind, shape;
    FUNCTION_MARKER(0x8007A898, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388); flags = r_u32(state);
    if (flags & 0x200040) {
        value = r_u32(state + 0x678); value >>= 2; w_u32(state + 0x678, value);
        if (value < 400) w_u32(state + 0x678, 400);
        w_u32(0x800A94B0, 250); w_u32(0x800A94AC, 1);
        flags = r_u32(state); w_u32(state, flags & 0xFFDFFFBF);
    }
    flags = r_u32(state); w_u32(state, flags & 0xFFFFFFDF);
    /* TODO: Original signed slot index, weapon tables and model pointers are unchecked */
    index = (uint32)(sint32)r_s8(state + 0x54); weapon = r_u8(0x8009AB8C + index); w_u8(state + 0x55, weapon);
    model = r_u32(owner + 0x100); level2p_sub_800665BC(model, owner, 0);
    weapon = r_u8(state + 0x55); row = 0x8008F920 + weapon * 0x44;
    value = r_u16(row + 0x28); w_u16(state + 0x72A, value);
    value = (uint32)(sint32)r_s16(row + 4); w_u32(state + 0x40, value);
    model = r_u32(owner + 0x100); resource = r_u32(row);
    level2p_sub_8006654C(model, resource, 0x147, owner);
    level2p_sub_8003F764(owner, 2, 1, 0); level2p_sub_8003FC00(owner); level2p_sub_8004696C(owner);
    level2p_sub_80078320(owner, state, 1);
    index = (uint32)(sint32)r_s8(state + 0x54); value = (uint32)(sint32)r_s16(state + index * 2 + 0x66);
    unavailable = 0;
    if (!value) {
        weapon = r_u8(0x8009AB8C + index); flags = r_u16(0x8008F94A + weapon * 0x44);
        if (!(flags & 1)) unavailable = 1;
    }
    sub_8005A1B8(owner, 0x10, unavailable); multiplayer_fade_object_voices(owner, 10);
    weapon = r_u8(state + 0x55); row = 0x8008F920 + weapon * 0x44;
    flags = r_u16(row + 0x2A); sound = (uint32)(sint32)r_s16(row + 0x18); sound_flags = (flags >> 3) & 2;
    if ((sint32)sound >= 0) {
        bank = (uint32)(sint32)r_s16(row + 0x1A);
        if ((sint32)bank < 0) { model = r_u32(owner + 0x100); resource = r_u32(model + 8); bank = r_u16(resource + 0xC8); }
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, 0x10000, 0, 0x8000, 0x3334, 0, 0, 0, sound_flags);
    }
    sub_8005A1B8(owner, 0x11, 0);
    flags = r_u32(state); w_u32(state + 0x710, 0);
    if (flags & 2) w_u32(owner + 0x2D4, 0x960000);
    weapon = r_u8(state + 0x55); row = 0x8008F920 + weapon * 0x44;
    kind = r_u16(row + 0x34); parameters = row + 0x36;
    level2p_sub_80068E64(state + 0x850, owner, 0, kind, parameters);
    weapon = r_u8(state + 0x55);
    if (weapon == 3 || weapon == 10) { w_u16(state + 0x664, 0); w_u16(state + 0x666, 0); }
    shape = r_u32(owner + 0x304); w_u32(shape + 0x10, 0x80000);
    shape = r_u32(owner + 0x304); w_u32(shape + 0x14, 0x80000);
}

void sub_8005D0DC(uint32 owner, uint32 state)
{
    uint32 first = 0xFFFFFFFF, first_special = 0xFFFFFFFF, value, count, index, cursor, weapon, row, flags, amount;
    FUNCTION_MARKER(0x8005D0DC, "LEVEL2P.BIN");
    level2p_reset_statistics();
    value = r_u32(owner + 0xF0);
    w_u32(owner + 0x38, 0); w_u32(owner + 0x3C, 0); w_u32(owner + 0x40, 0); w_u32(owner + 0x284, 0);
    w_u32(owner + 0xF4, value); level2p_sub_80078148(owner, 1);
    count = r_u32(0x8009A664); cursor = state;
    /* original count, weapon indices and state span have no range guards */
    for (index = 0; (sint32)index < (sint32)count; ++index, cursor += 2) {
        weapon = r_u8(0x8009AB8C + index); row = 0x8008F920 + weapon * 0x44; flags = r_u16(row + 0x2A);
        if (flags & 1) {
            w_u16(row + 6, 0);
            weapon = r_u8(0x8009AB8C + index); w_u16(0x8008F928 + weapon * 0x44, 0);
        }
        flags = player_progress.active_cheats;
        weapon = r_u8(0x8009AB8C + index); amount = r_u16(0x8008F928 + weapon * 0x44);
        w_u16(cursor + 0x5E, amount);
        if (!(flags & 0x40)) { weapon = r_u8(0x8009AB8C + index); amount = r_u16(0x8008F926 + weapon * 0x44); }
        w_u16(cursor + 0x56, amount); value = (uint32)(sint32)r_s16(cursor + 0x56); w_u16(cursor + 0x66, 0);
        if ((sint32)value != -1) {
            if ((sint16)first == -1) first = index;
            if ((sint16)first_special == -1) {
                weapon = r_u8(0x8009AB8C + index); flags = r_u16(0x8008F94A + weapon * 0x44);
                if (flags & 8) first_special = index;
            }
        }
    }
    if ((sint16)first_special == -1) {
        count = r_u32(0x8009A664);
        for (index = 0; (sint32)index < (sint32)count; ++index) {
            weapon = r_u8(0x8009AB8C + index); flags = r_u16(0x8008F94A + weapon * 0x44);
            if (flags & 8) { w_u16(state + index * 2 + 0x56, 0); break; }
        }
    }
    if ((sint16)first == -1) { w_u16(state + 0x56, 0); w_u8(state + 0x54, 0); }
    else w_u8(state + 0x54, first);
    level2p_sub_800782D4(owner);
    flags = r_u32(owner + 0x38); w_u32(owner + 0x38, flags | 0x20000);
    level2p_sub_8003FF0C(owner); level2p_sub_8003FC00(owner);
    w_u32(owner + 0x288, 1); w_u32(owner + 0x28C, 1); w_u32(owner + 0x21C, 0);
    level2p_sub_8007A898(owner); level2p_sub_8007D310(owner, 0);
}

void level2p_reset_statistics(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8005CFDC, "LEVEL2P.BIN");
    mission_stats = (MISSION_STATS){0};
    for (index = 0; index < 13; ++index)
    {
        w_u16(0x8008FC80 - index * 0x44, 0);
    }
}

static uint32 level2p_shape_query_native(XportMemoryRef point, XportMemoryRef direction,
    uint32 squared_length, uint32 target, XportMemoryRef shape_output)
{
    uint32 flags, state, resource, shapes, count;
    flags = r_u32(target + 0xC);
    if (flags & 1) {
        state = r_u32(target + 0x388);
        resource = r_u32(state + 0xAC);
        shapes = r_u32(resource + 0xC0);
        count = r_u16(resource + 0xBE);
    } else {
        shapes = r_u32(target + 0x304);
        count = r_u16(target + 0x36);
    }
    return shape_line_refs_native(point, direction, squared_length, target, shape_output, shapes, count);
}

uint32 sub_8004D268(uint32 point, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output)
{
    FUNCTION_MARKER(0x8004D268, "LEVEL2P.BIN");
    return level2p_shape_query_native(xport_guest_ref(point), xport_guest_ref(direction),
        squared_length, target, xport_guest_ref(shape_output));
}

uint32 level2p_shape_line_native(uint32 owner, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output)
{
    return level2p_shape_query_native(xport_guest_ref(owner + 0x258), xport_host_ref((void *)direction),
        squared_length, target, xport_host_ref(shape_output));
}

uint32 sub_8004D48C(uint32 owner, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output)
{
    FUNCTION_MARKER(0x8004D48C, "LEVEL2P.BIN");
    return level2p_sub_8004D268(owner + 0x258, direction, squared_length, target, shape_output);
}

uint32 level2p_shape_pair_refs_native(uint32 owner, XportMemoryRef owner_shape_output, uint32 target, XportMemoryRef target_shape_output)
{
    uint32 owner_index = 0, owner_offset = 0, found = 0, target_index, target_offset;
    uint32 count, base, shape, other, radius, value, first, second, third, x, y, z, coordinate, metric;
    count = r_u16(owner + 0x36);
    if (!count) return 0;
    do {
        base = r_u32(owner + 0x304); shape = base + owner_offset; value = r_u32(shape + 8);
        if (value != 7) {
            target_index = 0; target_offset = 0;
            count = r_u16(target + 0x36); radius = r_u32(shape + 0x34);
            if (count) do {
                base = r_u32(target + 0x304); other = base + target_offset; value = r_u32(other + 8);
                if (value != 7) {
                    x = r_u32(other + 0x20); coordinate = r_u32(shape + 0x20); x -= coordinate;
                    y = r_u32(other + 0x24); coordinate = r_u32(shape + 0x24);
                    z = r_u32(other + 0x28); value = r_u32(shape + 0x28); y -= coordinate; z -= value;
                    xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
                    xport_gte_execute(0xA00428);
                    value = r_u32(other + 0x34); value += radius; metric = value * value;
                    first = xport_gte_read_data(25); second = xport_gte_read_data(26); third = xport_gte_read_data(27);
                    metric -= first + second + third;
                    if ((sint32)metric > 0) {
                        base = r_u32(owner + 0x304); w_u32(base + owner_offset, 1);
                        base = r_u32(target + 0x304); w_u32(base + target_offset, 1);
                        w_u32(owner + 0x314, metric); w_u32(target + 0x314, metric);
                        if (!found) {
                            found = 1;
                            if (owner_shape_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(owner_shape_output.guest_address, owner_index);
                            else memcpy(owner_shape_output.host_pointer, &owner_index, sizeof(owner_index));
                            if (target_shape_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(target_shape_output.guest_address, target_index);
                            else memcpy(target_shape_output.host_pointer, &target_index, sizeof(target_index));
                        }
                    }
                }
                count = r_u16(target + 0x36); target_index += 1; target_offset += 0x48;
            } while ((sint32)target_index < (sint32)count);
        }
        count = r_u16(owner + 0x36); owner_index += 1; owner_offset += 0x48;
    } while ((sint32)owner_index < (sint32)count);
    return found;
}

uint32 sub_8004D4B4(uint32 owner, uint32 owner_shape_output, uint32 target, uint32 target_shape_output)
{
    FUNCTION_MARKER(0x8004D4B4, "LEVEL2P.BIN");
    return level2p_shape_pair_refs_native(owner, xport_guest_ref(owner_shape_output), target, xport_guest_ref(target_shape_output));
}

uint32 level2p_shape_pair_native(uint32 owner, uint32 *owner_shape_output, uint32 target, uint32 *target_shape_output)
{
    return level2p_shape_pair_refs_native(owner, xport_host_ref(owner_shape_output), target, xport_host_ref(target_shape_output));
}

uint32 sub_8004D63C(uint32 owner, uint32 target)
{
    sint32 tx, ox, ty, tz, oy, oz;
    uint32 radius, other_radius, first, second, third, metric;
    FUNCTION_MARKER(0x8004D63C, "LEVEL2P.BIN");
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

uint32 level2p_sphere_line_refs_native(XportMemoryRef point, uint32 target, XportMemoryRef direction, XportMemoryRef distance_output)
{
    sint32 px, py, pz, dx, dy, dz, x, y, z, largest, temporary;
    uint32 radius, first, second, third, sum;
    sint16 component, native_direction[3];
    if (!r_u16(target + 0x2E8)) return 0;
    if (point.kind == XPORT_MEMORY_REF_GUEST) px = r_s16(point.guest_address + 2);
    else { memcpy(&component, (const uint8 *)point.host_pointer + 2, sizeof(component)); px = component; }
    if (point.kind == XPORT_MEMORY_REF_GUEST) py = r_s16(point.guest_address + 6);
    else { memcpy(&component, (const uint8 *)point.host_pointer + 6, sizeof(component)); py = component; }
    if (point.kind == XPORT_MEMORY_REF_GUEST) pz = r_s16(point.guest_address + 10);
    else { memcpy(&component, (const uint8 *)point.host_pointer + 10, sizeof(component)); pz = component; }
    x = (sint16)r_u16(target + 0x2E0);
    y = (sint16)r_u16(target + 0x2E2);
    z = (sint16)r_u16(target + 0x2E4);
    dx = x - px;
    dy = y - py;
    dz = z - pz;
    xport_gte_write_control(0, (sint16)dx);
    xport_gte_write_control(2, (sint16)dy);
    xport_gte_write_control(4, (sint16)dz);
    if (direction.kind == XPORT_MEMORY_REF_GUEST) {
        x = r_s16(direction.guest_address);
        y = r_s16(direction.guest_address + 2);
        z = r_s16(direction.guest_address + 4);
    } else {
        memcpy(native_direction, direction.host_pointer, sizeof(native_direction));
        x = native_direction[0]; y = native_direction[1]; z = native_direction[2];
    }
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x178000C);
    first = xport_gte_read_data(9);
    second = xport_gte_read_data(10);
    third = xport_gte_read_data(11);
    xport_gte_write_data(9, first & 0xFFFF);
    xport_gte_write_data(10, second & 0xFFFF);
    xport_gte_write_data(11, third & 0xFFFF);
    xport_gte_execute(0xA00428);
    radius = r_u16(target + 0x2E8);
    radius *= radius;
    first = xport_gte_read_data(25);
    second = xport_gte_read_data(26);
    third = xport_gte_read_data(27);
    sum = first + second + third;
    if ((sint32)radius < (sint32)sum) return 0;
    if ((distance_output.kind == XPORT_MEMORY_REF_GUEST && distance_output.guest_address) ||
        (distance_output.kind == XPORT_MEMORY_REF_HOST && distance_output.host_pointer)) {
        if (dx < 0) dx = -dx;
        if (dz < 0) dz = -dz;
        if (dy < 0) dy = -dy;
        largest = dx;
        if (largest < dy) { temporary = largest; largest = dy; dy = temporary; }
        if (largest < dz) { temporary = largest; largest = dz; dz = temporary; }
        sum = largest + ((dy + dz) >> 2);
        if (distance_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(distance_output.guest_address, sum);
        else memcpy(distance_output.host_pointer, &sum, sizeof(sum));
    }
    return 1;
}

uint32 sub_8004D6EC(uint32 point, uint32 target, uint32 direction, uint32 distance_output)
{
    FUNCTION_MARKER(0x8004D6EC, "LEVEL2P.BIN");
    return level2p_sphere_line_refs_native(xport_guest_ref(point), target, xport_guest_ref(direction), xport_guest_ref(distance_output));
}

uint32 sphere_line_native_points(const uint32 *point, uint32 target, const SVECTOR *direction, uint32 *distance_output)
{
    return level2p_sphere_line_refs_native(xport_host_ref((void *)point), target, xport_host_ref((void *)direction), xport_host_ref(distance_output));
}

uint32 sphere_line_native_direction(uint32 owner, uint32 target, const SVECTOR *direction, uint32 *distance_output)
{
    return level2p_sphere_line_refs_native(xport_guest_ref(owner + 0x258), target,
        xport_host_ref((void *)direction), xport_host_ref(distance_output));
}

uint32 sub_8004D8B4(uint32 owner, uint32 target, uint32 direction, uint32 distance_output)
{
    FUNCTION_MARKER(0x8004D8B4, "LEVEL2P.BIN");
    return sub_8004D6EC(owner + 0x258, target, direction, distance_output);
}

void sub_8004E5D4(uint32 player, uint32 small_motor, uint32 strength, uint32 ticks, uint32 shift)
{
    uint32 level;
    FUNCTION_MARKER(0x8004E5D4, "LEVEL2P.BIN");
    level = r_u8(0x8008FCE4);
    switch (level) {
    case 1: strength = (uint32)((sint32)strength >> 1); break;
    case 2: strength -= (uint32)((sint32)strength >> 2); break;
    case 3: break;
    default: return;
    }
    w_u8(0x8008FEC8 + player * 2, small_motor);
    w_u8(0x8008FEC9 + player * 2, strength);
    w_u32(0x8008FEDC + player * 4, ticks);
    /* unsigned shift retains the original bit31 result */
    w_u32(0x8008FED4 + player * 4, (1u << (shift & 31)) - 1);
}

uint32 level2p_sub_80087920(uint32 owner, uint32 point, uint32 parameter)
{
    uint32 count, object, coordinate, random, state;
    FUNCTION_MARKER(0x80087920, "LEVEL2P.BIN");
    count = r_u32(0x8009DFA0);
    if (count >= 5) return 0;
    object = level2p_sub_80066934(1, 12, 0xFFFFFFFF, 0, 0, 0, 0, 0);
    if (!object) return 0;
    w_u32(object + 8, 0x66);
    w_u32(object + 0xC, 0x07020000);
    w_u32(object + 0x10, 0x213);
    w_u32(object + 0x36C, 0x80087880);
    w_u32(object + 0x374, 0);
    w_u32(object + 0x370, 0);
    w_u32(object + 0x378, 0);
    w_u32(object + 0x37C, 0);
    w_u32(object + 0x384, 0x800653D8);
    w_u32(object + 0x14, 0);
    coordinate = r_u32(point);
    w_u32(object + 0x20C, coordinate);
    coordinate = r_u32(point + 4);
    w_u32(object + 0x210, coordinate);
    coordinate = r_u32(point + 8);
    state = r_u32(object + 0x388);
    w_u32(object + 0x214, coordinate);
    random = random_next();
    w_u32(state, (random & 15) + 8);
    level2p_sub_80068A04(state + 4, owner);
    count = r_u32(0x8009DFA0);
    w_u32(state + 8, parameter);
    w_u32(0x8009DFA0, count + 1);
    level2p_sub_80066BA8(object);
    return object;
}

void level2p_sub_80079AC0(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger, uint32 parameter5)
{
    SVECTOR impact, direction;
    uint8 normal[8], hit[40];
    uint32 end[3], distance;
    uint32 state, player, value, counter, limit, weapon, flags, original, magnitude, model, asset, projectile;
    uint32 first_parameter = 0, second_parameter = 0, resource, floor, height;
    uint32 axis_x, axis_y, axis_z, x, y, z, dx, dz, largest, smaller, product, result;
    uint32 current, candidate, nearest, row, sound, bank;
    FUNCTION_MARKER(0x80079AC0, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    /* TODO: original player, state, model and resource indices are unchecked */
    if (trigger & 0xFF) {
        player = (uint32)(sint32)r_s8(state + 0x54);
        value = (uint32)(sint32)r_s16(state + player * 2 + 0x66);
        if (value) {
            counter = r_u32(state + 0x6F8);
            if (counter) goto advance_throw;
            sub_8005A1B8(owner, 0x10, 1);
            if ((sint32)parameter5 < 12) {
                level2p_sub_8003F764(owner, 12, 1, 0);
                weapon = r_u8(state + 0x55);
                w_u32(state + 0x6F4, weapon == 10 ? 18 : 8);
                w_u16(state + 0x664, 30); w_u16(state + 0x666, 48);
            } else {
                level2p_sub_8003F764(owner, 14, 1, 0);
                weapon = r_u8(state + 0x55);
                w_u32(state + 0x6F4, weapon == 10 ? 15 : 8);
                value = r_u16(state + 0x666);
                w_u16(state + 0x666, 48); w_u16(state + 0x664, value);
            }
            original = r_u32(state + 0x40); w_u32(state + 0x6F8, 1);
            magnitude = (sint32)original < 0 ? 0 - original : original;
            w_u32(state + 0x44, original); w_u32(state + 0x48, magnitude);
            level2p_sub_80046BE4(owner);
        }
    }
    counter = r_u32(state + 0x6F8);
    if (!counter) return;
advance_throw:
    limit = r_u32(state + 0x6F4);
    w_u32(state + 0x6F8, counter + 1);
    if ((sint32)counter < (sint32)limit) return;
    weapon = r_u8(state + 0x55); resource = weapon == 10 ? 0x61282777 : 0x55A51DAB;
    model = r_u32(owner + 0x100); value = r_u32(model + 0x84);
    if (value) {
        asset = r_u32(model + 8); first_parameter = asset + 0xD8; second_parameter = asset + 0xE0;
        first_bone = (uint32)(sint32)r_s16(asset + 0xD4);
        second_bone = (uint32)(sint32)r_s16(asset + 0xD6);
    }
    projectile = level2p_sub_80045BF8(owner, resource, first_bone, second_bone, 90, parameter5 * 2 + 55, 0, first_parameter, second_parameter);
    if (projectile) {
        weapon = r_u8(state + 0x55); w_u32(projectile + 8, 0x13F3);
        flags = r_u32(projectile + 0xC);
        w_u32(projectile + 0x14, 0x08000451); w_u16(projectile + 0x3CE, weapon);
        w_u32(projectile + 0xC, flags | 0x80000000);
        floor = r_u32(owner + 0x208); height = r_u32(projectile + 0x210);
        if ((sint32)floor < (sint32)height) {
            w_u32(projectile + 0x210, floor - 0x200000);
            value = r_u32(projectile + 0x21C);
            if ((sint32)value > 0x370000) w_u32(projectile + 0x21C, 0x370000);
        }
        axis_x = r_u16(projectile + 0x344); axis_y = r_u16(projectile + 0x34A); axis_z = r_u16(projectile + 0x350);
        /* query output padding is not consumed by this owner */
        x = (uint32)(sint32)r_s16(projectile + 0x20E); value = (uint32)(sint32)r_s16(owner + 0x20E);
        impact.vy = 0; dx = x - value; impact.vx = (sint16)dx;
        dx = (uint32)(sint32)(sint16)dx;
        z = (uint32)(sint32)r_s16(projectile + 0x216); value = (uint32)(sint32)r_s16(owner + 0x216);
        if ((sint32)dx < 0) dx = 0 - dx;
        dz = z - value; value = (uint32)(sint32)(sint16)dz;
        if ((sint32)value < 0) value = 0 - value;
        largest = dx; impact.vz = (sint16)dz;
        smaller = value;
        if (largest < value) { smaller = largest; largest = value; }
        largest += smaller >> 2;
        distance = largest;
        product = (0 - (uint32)(sint32)(sint16)axis_x) * largest;
        value = (uint32)((sint32)product >> 12); x = r_u32(projectile + 0x20C);
        end[0] = x + (value << 16);
        product = (0 - (uint32)(sint32)(sint16)axis_y) * largest;
        value = (uint32)((sint32)product >> 12); y = r_u32(projectile + 0x210);
        end[1] = y + (value << 16);
        z = r_u32(projectile + 0x214);
        product = (0 - (uint32)(sint32)(sint16)axis_z) * largest;
        value = (uint32)((sint32)product >> 12); end[2] = z + (value << 16);
        result = level2p_ray_native_outputs(projectile + 0x20C, end, normal, &impact, &distance, hit, 0);
        if ((sint32)result >= 0) {
            product = (0 - (uint32)(sint32)(sint16)axis_x) * 5;
            x = (uint32)(sint32)impact.vx;
            w_u32(projectile + 0x20C, (x + (uint32)((sint32)product >> 10)) << 16);
            product = (0 - (uint32)(sint32)(sint16)axis_y) * 5;
            y = (uint32)(sint32)impact.vy;
            w_u32(projectile + 0x210, (y + (uint32)((sint32)product >> 10)) << 16);
            product = (0 - (uint32)(sint32)(sint16)axis_z) * 5;
            z = (uint32)(sint32)impact.vz;
            w_u32(projectile + 0x214, (z + (uint32)((sint32)product >> 10)) << 16);
            floor = r_u32(owner + 0x208); height = r_u32(projectile + 0x210);
            if ((sint32)floor < (sint32)height) w_u32(projectile + 0x210, floor - 0x200000);
        }
        x = end[0]; y = end[1]; z = end[2];
        w_u32(projectile + 0x258, x); w_u32(projectile + 0x25C, y); w_u32(projectile + 0x260, z);
        x = r_u32(projectile + 0x20C); value = r_u32(projectile + 0x258); x -= value;
        direction.vx = (sint16)((sint32)x >> 16);
        y = r_u32(projectile + 0x210); value = r_u32(projectile + 0x25C); y -= value;
        direction.vy = (sint16)((sint32)y >> 16);
        z = r_u32(projectile + 0x214); value = r_u32(projectile + 0x260); z -= value;
        direction.vz = (sint16)((sint32)z >> 16);
        x = (uint16)direction.vx; y = (uint16)direction.vy; z = (uint16)direction.vz;
        xport_gte_write_data(9, x); xport_gte_write_data(10, y); xport_gte_write_data(11, z);
        xport_gte_execute(0xA00428);
        (void)xport_gte_read_data(25); (void)xport_gte_read_data(26); (void)xport_gte_read_data(27);
        direction.pad = 0;
        xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
        VectorNormalSS(&direction, &direction);
        nearest = 999999999; candidate = 0; current = r_u32(0x80099434);
        /* TODO: original actor list assumes no cycles */
        while (current) {
            flags = r_u32(current + 0xC);
            if (!(flags & 0x20080000)) {
                value = r_u32(current + 0x10);
                if (!(value & 6)) {
                    value = r_u32(projectile + 0x14);
                    if ((value & flags) && current != projectile && current != owner && !(flags & 0x08000000)) {
                        result = sphere_line_native_direction(projectile, current, &direction, &distance);
                        if (result) {
                            value = distance;
                            if ((sint32)value < (sint32)nearest) { nearest = value; candidate = current; }
                        }
                    }
                }
            }
            current = r_u32(current + 4);
        }
        if (candidate) {
            value = end[0]; w_u32(projectile + 0x20C, value);
            value = end[1]; w_u32(projectile + 0x210, value);
            value = end[2]; w_u32(projectile + 0x214, value);
            sub_8006591C(projectile); level2p_sub_8004DFBC(projectile);
        }
    }
    flags = player_progress.active_cheats;
    if (!(flags & 0x40)) {
        player = (uint32)(sint32)r_s8(state + 0x54);
        value = r_u16(state + player * 2 + 0x66);
        w_u16(state + player * 2 + 0x66, value - 1);
    }
    weapon = r_u8(state + 0x55); row = 0x8008F920 + weapon * 0x44;
    sound = (uint32)(sint32)r_s16(row + 0x14);
    if ((sint32)sound >= 0) {
        bank = (uint32)(sint32)r_s16(row + 0x16);
        if ((sint32)bank < 0) { model = r_u32(owner + 0x100); asset = r_u32(model + 8); bank = r_u16(asset + 0xC8); }
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, 0x20000, 0, 0x10000, 0x1800, 0, 0, 0, 0);
    }
    w_u32(state + 0x6F8, 0);
}

void level2p_sub_8007A150(uint32 owner, uint32 first_bone, uint32 second_bone, uint32 trigger)
{
    uint32 state, model, asset, mode, player, sound_parameter, flags, weapon, damage;
    uint32 first_parameter = 0, second_parameter = 0, timed = 0, projectile = 0;
    uint32 value, port, row, sound, bank, sound_flags, ammunition, original, magnitude, shift, threshold;
    FUNCTION_MARKER(0x8007A150, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    if (!(trigger & 0xFF)) return;
    /* TODO: Original model, player and weapon table indices are unchecked */
    model = r_u32(owner + 0x100); mode = r_u32(model + 0x84);
    if (mode) {
        asset = r_u32(model + 8);
        first_parameter = asset + 0xD8; second_parameter = asset + 0xE0;
        first_bone = (uint32)(sint32)r_s16(asset + 0xD4);
        second_bone = (uint32)(sint32)r_s16(asset + 0xD6);
    }
    player = (uint32)(sint32)r_s8(state + 0x54);
    value = (uint32)(sint32)r_s16(state + player * 2 + 0x66);
    if ((sint32)value <= 0) return;
    mode = r_u32(state + 0x844); sound_parameter = 0x17FFF;
    switch (mode) {
    case 0: case 1: case 7: case 8: timed = 1; break;
    default: break;
    }
    flags = r_u32(state); weapon = r_u8(state + 0x55);
    w_u32(state, flags | 0x40000);
    damage = r_u32(0x8008F94C + weapon * 0x44);
    switch (weapon) {
    case 0: case 5: case 8: case 9:
        projectile = level2p_sub_80045E68(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, damage, 0, timed, 0x13F6, 0x2000, 0x20, 0x08000451);
        port = r_u8(state + 0x726);
        sub_8004E5D4(port, 0, 100, 3, 0);
        break;
    case 12:
        projectile = level2p_sub_80045E68(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, 0x28000, 0, timed, 0x13F6, 0x2000, 0x20, 0x08000451);
        port = r_u8(state + 0x726);
        sub_8004E5D4(port, 0, 100, 3, 0);
        break;
    case 1: case 6: case 11:
        projectile = level2p_sub_80045E68(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, damage, 11, timed, 0x13F7, 0x2000, 0x20, 0x08000451);
        value = r_u32(state + 0x50); value += 0x10000; w_u32(state + 0x50, value);
        if ((sint32)value > 0x10000) w_u32(state + 0x50, 0x10000);
        port = r_u8(state + 0x726);
        sub_8004E5D4(port, 0, 100, 3, 0);
        break;
    case 2:
        projectile = level2p_sub_8004609C(owner, first_bone, second_bone, 0, first_parameter, second_parameter, timed, 0x13F1, 0x2000, 0, 0x08000451);
        port = r_u8(state + 0x726);
        sub_8004E5D4(port, 0, 100, 7, 0);
        break;
    case 4:
        /* TODO: Original first five pellet results are stored through without null checks */
        projectile = level2p_sub_80046318(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, timed, 0x13F7, 0x2000, 0, 0x08000451);
        value = r_u8(state + 0x55); sound_parameter = 0x20000; w_u16(projectile + 0x3CE, value);
        projectile = level2p_sub_80046318(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, timed, 0x13F7, 0x2000, 0, 0x08000451);
        value = r_u8(state + 0x55); w_u16(projectile + 0x3CE, value);
        projectile = level2p_sub_80046318(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, timed, 0x13F7, 0x2000, 0, 0x08000451);
        value = r_u8(state + 0x55); w_u16(projectile + 0x3CE, value);
        projectile = level2p_sub_80046318(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, timed, 0x13F7, 0x2000, 0, 0x08000451);
        value = r_u8(state + 0x55); w_u16(projectile + 0x3CE, value);
        projectile = level2p_sub_80046318(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, timed, 0x13F7, 0x2000, 0, 0x08000451);
        value = r_u8(state + 0x55); w_u16(projectile + 0x3CE, value);
        projectile = level2p_sub_80046318(owner, first_bone, second_bone, 0, 0, first_parameter, second_parameter, timed, 0x13F7, 0x2000, 0, 0x08000451);
        port = r_u8(state + 0x726);
        sub_8004E5D4(port, 0, 100, 7, 0);
        break;
    default: break;
    }
    if (projectile) { value = r_u8(state + 0x55); w_u16(projectile + 0x3CE, value); }
    flags = r_u32(state);
    if (!(flags & 0x200040)) level2p_sub_80068E58(state + 0x850);
    weapon = r_u8(state + 0x55); row = 0x8008F920 + weapon * 0x44;
    sound = (uint32)(sint32)r_s16(row + 0x14);
    if ((sint32)sound >= 0) {
        flags = r_u16(row + 0x2A); bank = (uint32)(sint32)r_s16(row + 0x16);
        sound_flags = (flags >> 3) & 2;
        if ((sint32)bank < 0) {
            model = r_u32(owner + 0x100); asset = r_u32(model + 8); bank = r_u16(asset + 0xC8);
        }
        if (weapon == 5 || weapon == 11) sound_parameter = 0x20000;
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, sound_parameter, 0, 0x10000, 0x1800, 0, 0, 0, sound_flags);
    }
    weapon = r_u8(state + 0x55);
    if (weapon != 7) {
        weapon = r_u8(state + 0x55); flags = r_u16(0x8008F94A + weapon * 0x44);
        if (!(flags & 0x10)) {
            value = random_next(); value *= 100;
            if (((sint32)value >> 15) >= 51) level2p_sub_80087920(owner, owner + 0x20C, 0x14000);
        }
    }
    player = (uint32)(sint32)r_s8(state + 0x54); ammunition = state + player * 2 + 0x66;
    value = r_u16(ammunition); value -= 1; w_u16(ammunition, value);
    if (!(value & 0xFFFF)) sub_8005A1B8(owner, 0x10, 1);
    flags = r_u32(state + 0x72C);
    if (flags & 8) {
        original = r_u32(state + 0x40); shift = (uint32)(sint32)r_s16(state + 0x762);
        magnitude = (sint32)original < 0 ? 0 - original : original;
        /* Unsigned shift permits bit31 before the original signed comparison */
        threshold = 1u << (shift & 31);
        if ((sint32)magnitude > (sint32)threshold) {
            w_u32(state + 0x44, (uint32)((sint32)original >> (shift & 31)));
            magnitude = (sint32)original < 0 ? 0 - original : original;
            w_u32(state + 0x48, (uint32)((sint32)magnitude >> (shift & 31)));
        } else {
            w_u32(state + 0x44, (sint32)original > 0 ? 1 : 0xFFFFFFFF);
            w_u32(state + 0x48, 1);
        }
    } else {
        original = r_u32(state + 0x40);
        magnitude = (sint32)original < 0 ? 0 - original : original;
        w_u32(state + 0x44, original); w_u32(state + 0x48, magnitude);
    }
    level2p_sub_80046BE4(owner);
}

uint32 shape_line_native_points(const uint32 *point, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output)
{
    return level2p_shape_query_native(xport_host_ref((void *)point), xport_host_ref((void *)direction),
        squared_length, target, xport_host_ref(shape_output));
}
