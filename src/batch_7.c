#include "batch.h"
#include <string.h>

sint32 surface_tree_height_group_native(XportMemoryRef position, XportMemoryRef surface, uint32 index_output, uint32 flags, uint32 group_address)
{
    uint32 group, nodes, faces, node, list, split, boundary, origin_x, origin_z;
    uint32 flag1 = flags & 1, flag2 = flags & 2;
    sint32 x, z, left, right;
    sint16 count;
    sint16 component;
    if (position.kind == XPORT_MEMORY_REF_GUEST) x = r_s16(position.guest_address);
    else { memcpy(&component, position.host_pointer, sizeof(component)); x = component; }
    group = r_u32(group_address);
    if (position.kind == XPORT_MEMORY_REF_GUEST) z = r_s16(position.guest_address + 4);
    else { memcpy(&component, (const uint8 *)position.host_pointer + 4, sizeof(component)); z = component; }
    origin_x = r_s16(group); origin_z = r_s16(group + 2);
    nodes = r_u32(group + 0x14); faces = r_u32(group + 0x24); node = nodes;
    /* the original tree and child indices are unchecked */
    for (;;) {
        left = r_s16(node);
        if (left < 0) {
            split = r_u16(node + 6);
            if (surface.kind == XPORT_MEMORY_REF_GUEST) w_u32(surface.guest_address, split);
            else memcpy(surface.host_pointer, &split, sizeof(split));
            group = r_u32(group_address);
            list = (uint32)r_s16(node + 2) * 2;
            count = (sint16)~r_u16(node);
            list += r_u32(group + 0x18);
            return surface_faces_height_group_native(position, faces, list, count, index_output, flag1, flag2, group_address);
        }
        right = r_s16(node + 2); split = r_u16(node + 4);
        if (right >= 0) {
            boundary = origin_x + split;
            if (x < (sint32)boundary) node = nodes + (uint32)left * 8;
            else { origin_x = boundary; node = nodes + (uint32)right * 8; }
        } else {
            boundary = origin_z + split;
            if (z < (sint32)boundary) node = nodes + (uint32)left * 8;
            else { origin_z = boundary; node = nodes + ~(uint32)right * 8; }
        }
    }
}

sint32 surface_tree_height_native(XportMemoryRef position, XportMemoryRef surface, uint32 index_output, uint32 flags)
{
    return surface_tree_height_group_native(position, surface, index_output, flags, 0x800AB8F8);
}

sint32 sub_8003DABC(uint32 position, uint32 surface, uint32 index_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DABC, "LEVEL.BIN");
    return surface_tree_height_native(xport_guest_ref(position), xport_guest_ref(surface), index_output, flags);
}
