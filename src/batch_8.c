#include "batch.h"
#include <string.h>
#include <stdlib.h>

sint32 surface_height_copy_native(uint32 position, XportMemoryRef surface, uint32 index_output, uint32 flags, uint32 group_address)
{
    sint16 coordinates[3];
    coordinates[0] = (sint16)r_u16(position);
    coordinates[1] = (sint16)r_u16(position + 2);
    coordinates[2] = (sint16)r_u16(position + 4);
    return surface_tree_height_group_native(xport_host_ref(coordinates), surface, index_output, flags, group_address);
}

sint32 sub_8003DBD0(uint32 position, uint32 surface, uint32 index_output, uint32 flags)
{
    FUNCTION_MARKER(0x8003DBD0, "LEVEL.BIN");
    return surface_height_copy_native(position, xport_guest_ref(surface), index_output, flags, 0x800AB8F8);
}

sint32 surface_normal_native(uint32 image, XportMemoryRef position, XportMemoryRef surface, uint32 mode, XportMemoryRef info, uint32 flag1, uint32 flag2)
{
    uint32 flags, index, group, faces, normals, normal, offset, address, shift, high, low, mask, old, words[2];
    sint32 result, normal_index, y, x, z, divisor;
    sint16 component;
    uint16 output;
    uint32 group_address, point_address, index_address, alias_address;
    if (image > 1) abort();
    group_address = image ? 0x800AAC38 : 0x800AB8F8;
    point_address = image ? 0x8008D15C : 0x80090E8C;
    index_address = image ? 0x8008D164 : 0x80090E94;
    alias_address = image ? 0x8008D168 : 0x80090E98;
    if (position.kind != XPORT_MEMORY_REF_GUEST && position.kind != XPORT_MEMORY_REF_HOST) abort();
    if (position.kind == XPORT_MEMORY_REF_HOST && !xport_memory_readable(position.host_pointer, 12u)) abort();
    /* native locals have no guest address to retain after the call */
    w_u32(alias_address, position.kind == XPORT_MEMORY_REF_GUEST ? position.guest_address : 0u);
    for (offset = 0u; offset < 3u; ++offset) {
        if (position.kind == XPORT_MEMORY_REF_GUEST) output = r_u16(position.guest_address + offset * 4u + 2u);
        else memcpy(&output, (const uint8 *)position.host_pointer + offset * 4u + 2u, sizeof(output));
        w_u16(point_address + offset * 2u, output);
    }
    flags = flag1 != 0; if (flag2) flags |= 2;
    /* mode selects only private guest stack placement */

    result = surface_height_copy_native(point_address, surface, index_address, flags, group_address);
    if ((info.kind == XPORT_MEMORY_REF_GUEST ? !info.guest_address : !info.host_pointer) || result == -32767) return result;
    index = r_u32(index_address); group = r_u32(group_address);
    faces = r_u32(group + 0x24);
    normal_index = r_s16(faces + index * 10 + 6);
    normals = r_u32(group + 0x20); normal = normals + (uint32)normal_index * 8;
    for (offset = 0; offset < 8; offset += 4) {
        address = normal + offset; shift = (address & 3) * 8;
        high = r_u32((address + 3) & ~3u); low = r_u32(address & ~3u);
        words[offset / 4] = shift ? (high << (32 - shift)) | (low >> shift) : low;
    }
    for (offset = 0; offset < 8; offset += 4) {
        if (info.kind == XPORT_MEMORY_REF_HOST) {
            memcpy((uint8 *)info.host_pointer + offset, &words[offset / 4], sizeof(words[offset / 4]));
            continue;
        }
        address = info.guest_address + offset; shift = (address & 3) * 8;
        if (shift) {
            mask = 0xFFFFFFFFu >> (32 - shift);
            old = r_u32((address + 3) & ~3u);
            w_u32((address + 3) & ~3u, (old & ~mask) | (words[offset / 4] >> (32 - shift)));
            old = r_u32(address & ~3u);
            w_u32(address & ~3u, (old & mask) | (words[offset / 4] << shift));
        } else {
            w_u32(address, words[offset / 4]);
            w_u32(address, words[offset / 4]);
        }
    }
    if (info.kind == XPORT_MEMORY_REF_GUEST) y = r_s16(info.guest_address + 2);
    else { memcpy(&component, (const uint8 *)info.host_pointer + 2, sizeof(component)); y = component; }
    output = 0;
    if (info.kind == XPORT_MEMORY_REF_GUEST) w_u16(info.guest_address + 6, output);
    else memcpy((uint8 *)info.host_pointer + 6, &output, sizeof(output));
    if (y >= 0) return result;
    if (info.kind == XPORT_MEMORY_REF_GUEST) {
        z = r_s16(info.guest_address + 4); x = r_s16(info.guest_address);
    } else {
        memcpy(&component, (const uint8 *)info.host_pointer + 4, sizeof(component)); z = component;
        memcpy(&component, info.host_pointer, sizeof(component)); x = component;
    }
    if (z < 0) z = -z;
    if (x < 0) x = -x;
    divisor = (sint16)(z > x ? z : x);
    /* positive truncated divisor excludes both original division traps */
    if (divisor > 0 && (-y * 16) / divisor < 28) {
        output = 1;
        if (info.kind == XPORT_MEMORY_REF_GUEST) w_u16(info.guest_address + 6, output);
        else memcpy((uint8 *)info.host_pointer + 6, &output, sizeof(output));
    }
    return result;
}

sint32 sub_8003E908(uint32 position, uint32 surface, uint32 mode, uint32 info, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003E908, "LEVEL.BIN");
    return surface_normal_native(0, xport_guest_ref(position), xport_guest_ref(surface), mode, xport_guest_ref(info), flag1, flag2);
}

sint32 surface_floor_native(uint32 position, XportMemoryRef surface_output, uint32 mode, XportMemoryRef normal_output, uint32 flag1, uint32 flag2)
{
    return surface_floor_point_refs_native(xport_guest_ref(position), surface_output, mode, normal_output, flag1, flag2);
}

sint32 surface_floor_image_refs_native(uint32 image, XportMemoryRef position, XportMemoryRef surface_output, uint32 mode, XportMemoryRef normal_output, uint32 flag1, uint32 flag2)
{
    uint32 index = 0, group, surface, info[2];
    uint32 offset, address, shift, mask, old, words[2];
    sint32 x, z, best = -32767, candidate;
    sint16 component;
    uint32 count_address, group_address;
    if (image > 1) abort();
    count_address = image ? 0x800AAC3C : 0x800AB8FC;
    group_address = image ? 0x800AAC38 : 0x800AB8F8;
    if (image) level2p_sub_8003EF14(); else level_sub_8003EC04();
    while ((sint32)index < r_s32(count_address)) {
        if (position.kind == XPORT_MEMORY_REF_GUEST) {
            x = r_s16(position.guest_address + 2); z = r_s16(position.guest_address + 10);
        } else {
            if (position.kind != XPORT_MEMORY_REF_HOST || !xport_memory_readable(position.host_pointer, 12u)) abort();
            memcpy(&component, (const uint8 *)position.host_pointer + 2, sizeof(component)); x = component;
            memcpy(&component, (const uint8 *)position.host_pointer + 10, sizeof(component)); z = component;
        }
        group = image ? level2p_sub_8003EF88(x, z, index) : level_sub_8003EC78(x, z, index);
        w_u32(group_address, group);
        if (group) {
            candidate = (sint16)surface_normal_native(image, position, xport_host_ref(&surface), mode, xport_host_ref(info), flag1, flag2);
            if (best < candidate) {
                if (surface_output.kind == XPORT_MEMORY_REF_GUEST) {
                    if (surface_output.guest_address) w_u32(surface_output.guest_address, surface);
                } else if (surface_output.host_pointer) memcpy(surface_output.host_pointer, &surface, sizeof(surface));
                best = candidate;
                if (normal_output.kind == XPORT_MEMORY_REF_GUEST ? normal_output.guest_address != 0 : normal_output.host_pointer != 0) {
                    words[0] = info[0]; words[1] = info[1];
                    for (offset = 0; offset < 8; offset += 4) {
                        if (normal_output.kind == XPORT_MEMORY_REF_HOST) {
                            memcpy((uint8 *)normal_output.host_pointer + offset, &words[offset / 4], sizeof(words[offset / 4]));
                            continue;
                        }
                        address = normal_output.guest_address + offset; shift = (address & 3) * 8;
                        if (shift) {
                            mask = 0xFFFFFFFFu >> (32 - shift);
                            old = r_u32((address + 3) & ~3u);
                            w_u32((address + 3) & ~3u, (old & ~mask) | (words[offset / 4] >> (32 - shift)));
                            old = r_u32(address & ~3u);
                            w_u32(address & ~3u, (old & mask) | (words[offset / 4] << shift));
                        } else {
                            w_u32(address, words[offset / 4]);
                            w_u32(address, words[offset / 4]);
                        }
                    }
                }
            }
        }
        ++index;
    }
    return best;
}

sint32 surface_floor_point_refs_native(XportMemoryRef position, XportMemoryRef surface_output, uint32 mode, XportMemoryRef normal_output, uint32 flag1, uint32 flag2)
{
    return surface_floor_image_refs_native(0, position, surface_output, mode, normal_output, flag1, flag2);
}

sint32 sub_8003EE30(uint32 position, uint32 surface_output, uint32 mode, uint32 normal_output, uint32 flag1, uint32 flag2)
{
    FUNCTION_MARKER(0x8003EE30, "LEVEL.BIN");
    return surface_floor_native(position, xport_guest_ref(surface_output), mode, xport_guest_ref(normal_output), flag1, flag2);
}
