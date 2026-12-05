#include "batch.h"
#include <string.h>

uint32 record_bearing_state_refs_native(uint32 peer_overlay, uint32 owner, XportMemoryRef state, uint32 index)
{
    sint16 difference[3];
    sint32 x, z, abs_x, abs_z, shift_x = 0, shift_z = 0, distance;
    uint32 resource, entry, mode, kind, point[2], word, address, lane, left, right;
    uint32 point_x, point_y, point_z, value, result;
    uint16 output;
    resource = r_u32(peer_overlay ? 0x80099430 : 0x8009D648);
    resource = r_u32(resource + 0x388); resource = r_u32(resource + 8);
    entry = resource + index * 0x34;
    x = r_s16(entry + 0x24); z = r_s16(entry + 0x28);
    mode = r_u32(entry + 0x10); kind = r_u32(entry + 0xC);
    for (word = 0; word < 2; ++word) {
        address = entry + 0x14 + word * 4; lane = address & 3;
        left = r_masked_u32((address + 3) & ~3U, (1U << (((address + 3) & 3) + 1)) - 1);
        right = r_masked_u32(address & ~3U, (15U << lane) & 15);
        point[word] = lane ? (right >> (lane * 8)) | (left << ((4 - lane) * 8)) : right;
    }
    point_x = point[0] & 0xFFFF; point_y = point[0] >> 16; point_z = point[1] & 0xFFFF;
    difference[0] = point_x - r_s16(owner + 0x20E);
    difference[1] = point_y - r_s16(owner + 0x212);
    difference[2] = point_z - r_s16(owner + 0x216);
    result = 1; output = 0;
    if (state.kind == XPORT_MEMORY_REF_GUEST) {
        w_u32(state.guest_address + 0x8C, result);
        w_u16(state.guest_address + 0xAC, output);
        w_u16(state.guest_address + 0xAE, output);
    } else {
        memcpy((uint8 *)state.host_pointer + 0x8C, &result, sizeof(result));
        memcpy((uint8 *)state.host_pointer + 0xAC, &output, sizeof(output));
        memcpy((uint8 *)state.host_pointer + 0xAE, &output, sizeof(output));
    }
    abs_x = x < 0 ? -x : x; abs_z = z < 0 ? -z : z;
    if (mode == 4) {
        result = 0;
        if (state.kind == XPORT_MEMORY_REF_GUEST) w_u32(state.guest_address + 0x8C, result);
        else memcpy((uint8 *)state.host_pointer + 0x8C, &result, sizeof(result));
    }
    else if (abs_z < abs_x) {
        if (x && (mode == 1 || mode == 2)) {
            if ((x < 0 && mode == 1) || (x > 0 && mode == 2)) {
                output = 100;
                if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xAE, output);
                else memcpy((uint8 *)state.host_pointer + 0xAE, &output, sizeof(output));
                shift_z = -40;
            } else {
                output = (uint16)-100;
                if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xAE, output);
                else memcpy((uint8 *)state.host_pointer + 0xAE, &output, sizeof(output));
                shift_z = 40;
            }
        } else {
            result = 0;
            if (state.kind == XPORT_MEMORY_REF_GUEST) w_u32(state.guest_address + 0x8C, result);
            else memcpy((uint8 *)state.host_pointer + 0x8C, &result, sizeof(result));
        }
    } else {
        if (z && (mode == 1 || mode == 2)) {
            if ((z < 0 && mode == 2) || (z > 0 && mode == 1)) {
                output = 100;
                if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xAC, output);
                else memcpy((uint8 *)state.host_pointer + 0xAC, &output, sizeof(output));
                shift_x = -40;
            } else {
                output = (uint16)-100;
                if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xAC, output);
                else memcpy((uint8 *)state.host_pointer + 0xAC, &output, sizeof(output));
                shift_x = 40;
            }
        } else {
            result = 0;
            if (state.kind == XPORT_MEMORY_REF_GUEST) w_u32(state.guest_address + 0x8C, result);
            else memcpy((uint8 *)state.host_pointer + 0x8C, &result, sizeof(result));
        }
    }
    distance = vector_magnitude_native(xport_host_ref(difference));
    if (distance < 250) {
        result = 0;
        if (state.kind == XPORT_MEMORY_REF_GUEST) w_u32(state.guest_address + 0x8C, result);
        else memcpy((uint8 *)state.host_pointer + 0x8C, &result, sizeof(result));
    }
    if (kind == 8) {
        for (word = 0; word < 2; ++word) {
            if (state.kind == XPORT_MEMORY_REF_HOST) {
                memcpy((uint8 *)state.host_pointer + 0xA0 + word * 4, &point[word], sizeof(point[word]));
                continue;
            }
            address = state.guest_address + 0xA0 + word * 4;
            lane = (address + 3) & 3;
            w_masked_u32((address + 3) & ~3U, point[word] >> ((3 - lane) * 8), (1U << (lane + 1)) - 1);
            lane = address & 3;
            w_masked_u32(address & ~3U, point[word] << (lane * 8), (15U << lane) & 15);
        }
    } else {
        output = point_x + shift_x - (x * 5 >> 10);
        if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xA0, output);
        else memcpy((uint8 *)state.host_pointer + 0xA0, &output, sizeof(output));
        output = point_y;
        if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xA2, output);
        else memcpy((uint8 *)state.host_pointer + 0xA2, &output, sizeof(output));
        output = point_z + shift_z - (z * 5 >> 10);
        if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xA4, output);
        else memcpy((uint8 *)state.host_pointer + 0xA4, &output, sizeof(output));
        if (state.kind == XPORT_MEMORY_REF_GUEST) value = r_u16(state.guest_address + 0xAC);
        else { memcpy(&output, (const uint8 *)state.host_pointer + 0xAC, sizeof(output)); value = output; }
        output = value + point_x + shift_x - (x * 25 >> 12);
        if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xAC, output);
        else memcpy((uint8 *)state.host_pointer + 0xAC, &output, sizeof(output));
        if (state.kind == XPORT_MEMORY_REF_GUEST) value = r_u16(state.guest_address + 0xAE);
        else { memcpy(&output, (const uint8 *)state.host_pointer + 0xAE, sizeof(output)); value = output; }
        output = value + point_z + shift_z - (z * 25 >> 12);
        if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xAE, output);
        else memcpy((uint8 *)state.host_pointer + 0xAE, &output, sizeof(output));
    }
    if (state.kind == XPORT_MEMORY_REF_GUEST) result = r_u32(state.guest_address + 0x8C);
    else memcpy(&result, (const uint8 *)state.host_pointer + 0x8C, sizeof(result));
    output = index;
    if (state.kind == XPORT_MEMORY_REF_GUEST) w_u16(state.guest_address + 0xB6, output);
    else memcpy((uint8 *)state.host_pointer + 0xB6, &output, sizeof(output));
    return result;
}

uint32 sub_80057474(uint32 owner, uint32 state, uint32 index)
{
    FUNCTION_MARKER(0x80057474, "LEVEL.BIN");
    return record_bearing_state_refs_native(0, owner, xport_guest_ref(state), index);
}
