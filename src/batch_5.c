#include "batch.h"
#include <string.h>

sint32 face_height_group_native(uint32 face, XportMemoryRef position, uint32 group_address)
{
    uint32 group, normal, vertex, normal_base, vertex_base, sum;
    sint32 vertex_index, normal_index, divisor, magnitude, nx, px, nz, pz, distance, numerator;
    sint16 component;
    vertex_index = r_s16(face);
    group = r_u32(group_address);
    normal_index = r_s16(face + 6);
    normal_base = r_u32(group + 0x20); vertex_base = r_u32(group + 0x1C);
    normal = normal_base + (uint32)normal_index * 8;
    vertex = vertex_base + (uint32)vertex_index * 8;
    divisor = r_s16(normal + 2); magnitude = divisor < 0 ? -divisor : divisor;
    if (magnitude <= 256) return r_s16(vertex + 2);
    nx = r_s16(normal);
    if (position.kind == XPORT_MEMORY_REF_GUEST) px = r_s16(position.guest_address);
    else { memcpy(&component, position.host_pointer, sizeof(component)); px = component; }
    nz = r_s16(normal + 4);
    if (position.kind == XPORT_MEMORY_REF_GUEST) pz = r_s16(position.guest_address + 4);
    else { memcpy(&component, (const uint8 *)position.host_pointer + 4, sizeof(component)); pz = component; }
    distance = r_s16(face + 8);
    sum = (uint32)nx * (uint32)px + (uint32)nz * (uint32)pz + ((uint32)distance << 15);
    numerator = (sint32)(0u - sum);
    /* magnitude admission excludes both original division traps */
    return (sint16)(numerator / divisor);
}

sint32 surface_face_height_native(uint32 face, XportMemoryRef position)
{
    return face_height_group_native(face, position, 0x800AB8F8);
}

sint32 ground_face_height_native(uint32 image, uint32 face, XportMemoryRef point)
{
    if (image > 1) draft_fail_fast("Unknown native ground image", image);
    return face_height_group_native(face, point, image ? 0x800AADE8 : 0x800AB960);
}

sint32 sub_8003D864(uint32 face, uint32 position)
{
    FUNCTION_MARKER(0x8003D864, "LEVEL.BIN");
    return surface_face_height_native(face, xport_guest_ref(position));
}
