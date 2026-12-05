#include "batch.h"
#include "psx.h"
#include <string.h>

uint32 face_contains_group_native(XportMemoryRef position, uint32 face, uint32 group_address)
{
    uint32 group, vertices, first, second, third, normal, normals;
    uint32 point_xy, first_xy, second_xy, third_xy;
    sint32 first_index, second_index, third_index, normal_index, normal_y;
    sint32 x, z, first_x, second_x, third_x, first_z, second_z, third_z, minimum_z, maximum_z;
    sint16 component;
    first_index = r_s16(face); group = r_u32(group_address);
    second_index = r_s16(face + 2);
    if (position.kind == XPORT_MEMORY_REF_GUEST) x = r_s16(position.guest_address);
    else { memcpy(&component, position.host_pointer, sizeof(component)); x = component; }
    vertices = r_u32(group + 0x1C);
    first = vertices + (uint32)first_index * 8; second = vertices + (uint32)second_index * 8;
    third_index = r_s16(face + 4); third = vertices + (uint32)third_index * 8;
    normal_index = r_s16(face + 6); normals = r_u32(group + 0x20);
    normal = normals + (uint32)normal_index * 8;
    normal_y = r_s16(normal + 2);
    if (position.kind == XPORT_MEMORY_REF_GUEST) z = r_s16(position.guest_address + 4);
    else { memcpy(&component, (const uint8 *)position.host_pointer + 4, sizeof(component)); z = component; }
    if (normal_y > 0) return 0;
    first_x = r_s16(first);
    if (x < first_x) return 0;
    third_x = r_s16(third); second_x = r_s16(second);
    if (x > (third_x > second_x ? third_x : second_x)) return 0;
    second_z = r_s16(second + 4); first_z = r_s16(first + 4); third_z = r_s16(third + 4);
    minimum_z = first_z < second_z ? first_z : second_z;
    if (third_z < minimum_z) minimum_z = third_z;
    if (z < minimum_z) return 0;
    maximum_z = first_z > second_z ? first_z : second_z;
    if (third_z > maximum_z) maximum_z = third_z;
    if (z > maximum_z) return 0;
    first_x = r_s16(first); first_z = r_s16(first + 4);
    second_x = r_s16(second); second_z = r_s16(second + 4);
    point_xy = (uint32)(uint16)x | ((uint32)(uint16)z << 16);
    first_xy = (uint32)(uint16)first_x | ((uint32)(uint16)first_z << 16);
    second_xy = (uint32)(uint16)second_x | ((uint32)(uint16)second_z << 16);
    xport_gte_write_data(12, first_xy); xport_gte_write_data(13, second_xy); xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    third_x = r_s16(third); third_z = r_s16(third + 4);
    third_xy = (uint32)(uint16)third_x | ((uint32)(uint16)third_z << 16);
    if ((sint32)xport_gte_read_data(24) > 0) return 0;
    xport_gte_write_data(12, second_xy); xport_gte_write_data(13, third_xy); xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0) return 0;
    xport_gte_write_data(12, third_xy); xport_gte_write_data(13, first_xy); xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    return (sint32)xport_gte_read_data(24) <= 0;
}

uint32 surface_face_contains_native(XportMemoryRef position, uint32 face)
{
    return face_contains_group_native(position, face, 0x800AB8F8);
}

uint32 ground_face_contains_native(uint32 image, XportMemoryRef point, uint32 face)
{
    if (image > 1) draft_fail_fast("Unknown native ground image", image);
    return face_contains_group_native(point, face, image ? 0x800AADE8 : 0x800AB960);
}

uint32 sub_8003D698(uint32 position, uint32 face)
{
    FUNCTION_MARKER(0x8003D698, "LEVEL.BIN");
    return surface_face_contains_native(xport_guest_ref(position), face);
}

sint32 surface_faces_height_group_native(XportMemoryRef position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2, uint32 group_address)
{
    uint32 face, group, normals;
    sint32 iteration, index, normal_index, normal_y, best = -32767, distance = 32767, selected = -1, candidate, delta, y;
    sint16 component;
    for (iteration = 0; iteration < count; ++iteration, indices += 2) {
        if (flag1) {
            index = r_s16(indices); face = faces + (uint32)index * 10;
            group = r_u32(group_address); normal_index = r_s16(face + 6);
            normals = r_u32(group + 0x20);
            normal_y = r_s16(normals + (uint32)normal_index * 8 + 2);
            if (normal_y >= -23168) continue;
        }
        index = r_s16(indices); face = faces + (uint32)index * 10;
        if (!face_contains_group_native(position, face, group_address)) continue;
        index = r_s16(indices); face = faces + (uint32)index * 10;
        candidate = (sint16)face_height_group_native(face, position, group_address);
        if (position.kind == XPORT_MEMORY_REF_GUEST) y = r_s16(position.guest_address + 2);
        else { memcpy(&component, (const uint8 *)position.host_pointer + 2, sizeof(component)); y = component; }
        delta = candidate + 16 - y;
        if (delta < 0) delta = -delta;
        if (delta < distance && (!flag2 || candidate >= y)) {
            distance = delta; best = candidate; selected = r_s16(indices);
        }
    }
    w_u32(index_output, (uint32)selected);
    return best;
}

sint32 surface_faces_height_native(XportMemoryRef position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2)
{
    return surface_faces_height_group_native(position, faces, indices, count, index_output, flag1, flag2, 0x800AB8F8);
}

sint32 sub_8003D938(uint32 position, uint32 faces, uint32 indices, sint16 count, uint32 index_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003D938, "LEVEL.BIN");
    return surface_faces_height_native(xport_guest_ref(position), faces, indices, count, index_output, flag1, flag2);
}
