#include <string.h>
#include "batch.h"
#include "psx.h"

static void level_instance_box_bounds_refs_native(uint32 owner, XportMemoryRef lower, XportMemoryRef upper, uint32 padding)
{
    uint32 template[42], low[2], high[2], values[2];
    uint32 copied, index, face, destination, axis, side, value;
    uint32 address, alignment, left, right, word, shift;
    sint16 width[3], halfword;
    XportMemoryRef input;
    sint32 difference, component, maximum, half;
    copied = padding != 0xFFFFFFFFu;
    for (index = 0; index < 42; ++index) template[index] = r_u32(0x8003A238u + index * 4);
    w_u16(owner + 0x2EE, 6);
    for (axis = 0; axis < 3; ++axis)
    {
        if (upper.kind == XPORT_MEMORY_REF_GUEST)
            difference = r_s16(upper.guest_address + axis * 2);
        else {
            memcpy(&halfword, (const uint8 *)upper.host_pointer + axis * 2, sizeof(halfword));
            difference = halfword;
        }
        if (lower.kind == XPORT_MEMORY_REF_GUEST)
            component = r_s16(lower.guest_address + axis * 2);
        else {
            memcpy(&halfword, (const uint8 *)lower.host_pointer + axis * 2, sizeof(halfword));
            component = halfword;
        }
        difference -= component;
        if (difference < 0) difference = -difference;
        width[axis] = (sint16)difference;
    }
    if (copied)
    {
        for (side = 0; side < 2; ++side)
        {
            for (word = 0; word < 2; ++word)
            {
                input = side ? upper : lower;
                if (input.kind == XPORT_MEMORY_REF_GUEST) {
                    address = input.guest_address + word * 4;
                    alignment = address & 3;
                    left = r_masked_u32((address + 3) & ~3u, (1u << (((address + 3) & 3) + 1)) - 1);
                    right = r_masked_u32(address & ~3u, (15u << alignment) & 15);
                    value = alignment ? (right >> (alignment * 8)) | (left << ((4 - alignment) * 8)) : right;
                } else {
                    memcpy(&value, (const uint8 *)input.host_pointer + word * 4, sizeof(value));
                }
                if (side) high[word] = value;
                else low[word] = value;
            }
        }
        half = (sint32)padding >> 1;
        if (width[0] < width[2])
        {
            width[0] = (sint16)((uint32)(sint32)width[0] + padding);
            low[0] = (low[0] & 0xFFFF0000u) | ((low[0] - (uint32)half) & 0xFFFF);
            high[0] = (high[0] & 0xFFFF0000u) | ((high[0] + (uint32)half) & 0xFFFF);
        }
        else if (width[0] != width[2])
        {
            width[2] = (sint16)((uint32)(sint32)width[2] + padding);
            low[1] = (low[1] & 0xFFFF0000u) | ((low[1] - (uint32)half) & 0xFFFF);
            high[1] = (high[1] & 0xFFFF0000u) | ((high[1] + (uint32)half) & 0xFFFF);
        }
    }
    maximum = width[1];
    if (maximum <= width[0]) maximum = width[0];
    if (maximum <= width[2]) maximum = width[2];
    w_u16(owner + 0x2E8, (uint32)((maximum + 30) >> 1));
    for (axis = 0; axis < 3; ++axis)
    {
        if (copied)
            value = (uint16)(low[axis >> 1] >> ((axis & 1) * 16));
        else if (lower.kind == XPORT_MEMORY_REF_GUEST)
            value = r_u16(lower.guest_address + axis * 2);
        else {
            memcpy(&halfword, (const uint8 *)lower.host_pointer + axis * 2, sizeof(halfword));
            value = (uint16)halfword;
        }
        w_u16(owner + 0x2D8 + axis * 2, value + (uint32)(width[axis] >> 1));
    }
    for (face = 0; face < 6; ++face)
    {
        destination = r_u32(owner + 0x300) + face * 28;
        for (index = 0; index < 7; ++index) w_u32(destination + index * 4, template[face * 7 + index]);
    }
    for (face = 0; face < 6; ++face)
    {
        axis = face < 2 ? 1 : (face < 4 ? 0 : 2);
        side = face & 1;
        if (copied) difference = (sint16)((side ? high[axis >> 1] : low[axis >> 1]) >> ((axis & 1) * 16));
        else {
            input = side ? upper : lower;
            if (input.kind == XPORT_MEMORY_REF_GUEST)
                difference = r_s16(input.guest_address + axis * 2);
            else {
                memcpy(&halfword, (const uint8 *)input.host_pointer + axis * 2, sizeof(halfword));
                difference = halfword;
            }
        }
        destination = r_u32(owner + 0x300);
        if (difference < 0) difference = -difference;
        w_u16(destination + face * 28 + 10, (uint32)difference - 1);
    }
    for (side = 0; side < 2; ++side)
    {
        if (copied)
        {
            values[0] = side ? high[0] : low[0];
            values[1] = side ? high[1] : low[1];
        }
        else
        {
            for (word = 0; word < 2; ++word)
            {
                input = side ? upper : lower;
                if (input.kind == XPORT_MEMORY_REF_GUEST) {
                    address = input.guest_address + word * 4;
                    alignment = address & 3;
                    left = r_masked_u32((address + 3) & ~3u, (1u << (((address + 3) & 3) + 1)) - 1);
                    right = r_masked_u32(address & ~3u, (15u << alignment) & 15);
                    values[word] = alignment ? (right >> (alignment * 8)) | (left << ((4 - alignment) * 8)) : right;
                } else {
                    memcpy(&values[word], (const uint8 *)input.host_pointer + word * 4, sizeof(values[word]));
                }
            }
        }
        for (word = 0; word < 2; ++word)
        {
            destination = owner + 0x2F0 + side * 8 + word * 4;
            address = destination + 3;
            shift = (3 - (address & 3)) * 8;
            w_masked_u32(address & ~3u, values[word] >> shift, (1u << ((address & 3) + 1)) - 1);
            alignment = destination & 3;
            w_masked_u32(destination & ~3u, values[word] << (alignment * 8), (15u << alignment) & 15);
        }
    }
}

void level_instance_box_bounds_native(uint32 owner, const sint16 lower[4], const sint16 upper[4], uint32 padding)
{
    level_instance_box_bounds_refs_native(owner, xport_host_ref((void *)lower), xport_host_ref((void *)upper), padding);
}

void sub_8004A8F8(uint32 owner, uint32 lower, uint32 upper, uint32 padding)
{
    FUNCTION_MARKER(0x8004A8F8, "LEVEL.BIN");
    level_instance_box_bounds_refs_native(owner, xport_guest_ref(lower), xport_guest_ref(upper), padding);
}
